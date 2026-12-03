/* Resident segment 1 (seg001, image offsets 0x0326E..0x05FC6) of VICEROY.EXE
 * (Sid Meier's Colonization, 1994, MicroProse).
 *
 * True single-source C99: compiled directly by CASM v2 into byte-identical
 * VICEROY.EXE AND by 64-bit Clang (-std=c99) for native/test targets. */

#ifndef __CASM__
#include "../overlays/portable_casm.h"
#include "../overlays/overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#ifndef __CASM__
#include "../defs/ds_accessors.h"
#endif

#ifdef __CASM__

/* @casm-struct size=2 base=0x8D00 count=2 */
struct FirepowerSideFlags {
  /* @casm-field offset=0 size=1 */
  uint8_t low_flags;
  /* @casm-field offset=1 size=1 */
  uint8_t high_flags;
};
/* @casm-struct size=16 base=0x2F77 count=29 */
struct CombatTerrainCost {
  /* @casm-field offset=0x00 size=1 */
  uint8_t cost;
};
/* @casm-struct size=0x92 */
struct PlayerFlagView {
  /* @casm-field offset=0x8A size=8 */
  uint8_t flags[8];
};
/* @casm-mem addr=0x010F type=uint8[] */
extern uint8_t status_suffix_a[];
/* @casm-mem addr=0x0112 type=uint8[] */
extern uint8_t status_suffix_2606[];
/* @casm-mem addr=0x0114 type=uint8[] */
extern uint8_t status_suffix_exit[];
/* @casm-mem addr=0x0116 type=uint8[] */
extern uint8_t status_suffix_036c[];
/* @casm-mem addr=0x84FE type=uint8[] */
extern uint8_t status_suffix_extra[];
/* @casm-mem addr=0x2606 */
extern uint16_t status_mode_flag;
/* @casm-mem addr=0x0106 type=uint8[] */
extern uint8_t status_a_base_text[];
/* @casm-mem addr=0x0124 type=uint8[] */
extern uint8_t status_b_suffix[];
/* @casm-mem addr=0x0129 type=uint8[] */
extern uint8_t status_b_suffix_2606[];
/* @casm-mem addr=0x012B type=uint8[] */
extern uint8_t status_b_suffix_036c[];
/* @casm-mem addr=0x011B type=uint8[] */
extern uint8_t status_b_base_text[];
/* @casm-mem addr=0x53C2 */
extern uint16_t turn_game_active_word;
/* @casm-mem addr=0x53A2 */
extern uint16_t turn_show_all_nations_word;
/* @casm-mem addr=0x53A4 */
extern int16_t turn_forced_view_nation;
/* @casm-mem addr=0x5396 */
extern int16_t turn_view_nation_word;
/* @casm-mem addr=0x5394 */
extern int16_t turn_active_nation_word;
/* @casm-mem addr=0x0104 */
extern uint16_t turn_independence_pending;
/* @casm-mem addr=0x0829 */
extern uint8_t turn_mode_flag;
/* @casm-mem addr=0x53C6 */
extern uint16_t turn_display_word;
/* @casm-mem addr=0x0826 */
extern uint16_t turn_attack_pending;
/* @casm-mem addr=0x0828 */
extern uint8_t turn_exit_flag;
/* @casm-mem addr=0x082B */
extern uint8_t turn_endgame_flag;
/* @casm-mem addr=0x0150 */
extern int16_t turn_father_count;
/* @casm-mem addr=0x5382 */
extern uint8_t turn_game_options_low;
/* @casm-mem addr=0x5383 */
extern uint8_t turn_game_options_high;
/* @casm-mem addr=0x017C */
extern uint16_t turn_viewport_cache_x;
/* @casm-mem addr=0x017E */
extern uint16_t turn_viewport_cache_y;
/* @casm-mem addr=0x5381 */
extern uint8_t turn_ai_render_flags;
/* @casm-mem addr=0x0130 type=uint8[7] */
extern uint8_t dialog_key_scored[7];
/* @casm-mem addr=0x0141 type=uint8[11] */
extern uint8_t dialog_key_timechange[11];
/* @casm-mem addr=0x84FC */
extern uint8_t *turn_nation_price_state;
/* @casm-mem addr=0x84BC type=uint8[] */
extern uint8_t turn_cargo_price_accum[];
/* @casm-mem addr=0x2DA8 */
extern uint16_t turn_display_rect_0;
/* @casm-mem addr=0x2DAA */
extern uint16_t turn_display_rect_1;
/* @casm-mem addr=0x2DAC */
extern uint16_t turn_display_rect_2;
/* @casm-mem addr=0x2DAE */
extern uint16_t turn_display_rect_3;
/* @casm-mem addr=0x015C */
extern uint16_t screen_a_base_offset;
/* @casm-mem addr=0x015E */
extern uint16_t screen_a_segment;
/* @casm-mem addr=0x0160 */
extern uint16_t screen_b_base_offset;
/* @casm-mem addr=0x0162 */
extern uint16_t screen_b_segment;
/* @casm-mem addr=0x0164 */
extern uint16_t screen_c_base_offset;
/* @casm-mem addr=0x0166 */
extern uint16_t screen_c_segment;
/* @casm-mem addr=0x0168 */
extern uint16_t screen_d_base_offset;
/* @casm-mem addr=0x016A */
extern uint16_t screen_d_segment;
/* @casm-mem addr=0x5D46 type=uint8[] */
extern uint8_t vis_colony_x_bytes[];
/* @casm-mem addr=0x5D47 type=uint8[] */
extern uint8_t vis_colony_y_bytes[];
/* @casm-mem addr=0x5E00 type=uint8[] */
extern uint8_t vis_colony_known_pop[];
/* @casm-mem addr=0x5E04 type=uint8[] */
extern uint8_t vis_colony_known_fort[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t visibility_unit_types[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t explore_unit_type_bytes[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t explore_unit_owner_bytes[];
/* @casm-mem addr=0x087C type=uint8[] */
extern uint8_t missing_unit_title_str[];
/* @casm-mem addr=0x01EA type=uint8[] */
extern uint8_t missing_unit_key_str[];
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t unlink_unit_x_bytes[];
/* @casm-mem addr=0x3145 type=uint8[] */
extern uint8_t unlink_unit_y_bytes[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t evac_unit_type_bytes[];
/* @casm-mem addr=0x5237 type=uint8[] */
extern uint8_t evac_type_cargo_cap[];
/* @casm-mem addr=0x5238 type=uint8[] */
extern uint8_t evac_type_attack[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t defense_unit_owner_bytes[];
/* @casm-mem addr=0x5234 type=uint8[] */
extern uint8_t defense_unit_type_props[];
/* @casm-mem addr=0x01F3 type=uint8[] */
extern uint8_t unit_capacity_warning_key[];
/* @casm-mem addr=0x8CFC type=uint8[] */
extern uint8_t del_nation_unit_counts[];
/* @casm-mem addr=0x314A type=int8[] */
extern int8_t del_unit_home_colony[];
/* @casm-mem addr=0x54EF type=uint8[] */
extern uint8_t del_tribe_dirty_flags[];
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t recall_unit_x_bytes[];
/* @casm-mem addr=0x3145 type=uint8[] */
extern uint8_t recall_unit_y_bytes[];
/* @casm-mem addr=0x0200 */
extern int16_t sea_unit_processing_guard;
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t desu_unit_x[];
/* @casm-mem addr=0x3145 type=uint8[] */
extern uint8_t desu_unit_y[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t desu_unit_type[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t desu_unit_owner[];
/* @casm-mem addr=0x314C type=uint8[] */
extern uint8_t desu_unit_order[];
/* @casm-mem addr=0x3150 type=uint8[] */
extern uint8_t desu_unit_holds[];
/* @casm-mem addr=0x5237 type=uint8[] */
extern uint8_t desu_type_max_holds[];
/* @casm-mem addr=0x5238 type=uint8[] */
extern uint8_t desu_type_cargo_size[];
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t damage_unit_x[];
/* @casm-mem addr=0x3145 type=uint8[] */
extern uint8_t damage_unit_y[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t damage_unit_owner[];
/* @casm-mem addr=0x314C type=uint8[] */
extern uint8_t damage_unit_orders[];
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t vulnerable_unit_x[];
/* @casm-mem addr=0x3148 type=uint8[] */
extern uint8_t vulnerable_unit_flags[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t vulnerable_unit_type[];
/* @casm-mem addr=0x3149 type=uint8[] */
extern uint8_t vulnerable_unit_moves[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t vulnerable_unit_owner[];
/* @casm-mem addr=0x8CF8 */
extern int16_t nearest_unit_distance;
/* @casm-mem addr=0x8D00 type=uint16[2] */
extern uint16_t firepower_side_flags_words[2];
/* @casm-mem addr=0x8D06 type=int16[2] */
extern int16_t firepower_base_by_side[2];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t fp_unit_type[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t fp_unit_owner[];
/* @casm-mem addr=0x3148 type=uint8[] */
extern uint8_t fp_unit_flags[];
/* @casm-mem addr=0x3150 type=uint8[] */
extern uint8_t fp_unit_damage[];
/* @casm-mem addr=0x315B type=uint8[] */
extern uint8_t fp_unit_profession[];
/* @casm-mem addr=0x5235 type=uint8[] */
extern uint8_t fp_type_defense[];
/* @casm-mem addr=0x5236 type=uint8[] */
extern uint8_t fp_type_attack[];
/* @casm-mem addr=0x8D00 */
extern uint8_t combat_context_flags;
/* @casm-mem addr=0x8D02 */
extern uint8_t combat_defense_flags;
/* @casm-mem addr=0x8D03 */
extern uint8_t combat_patrol_flags;
/* @casm-mem addr=0x8D04 */
extern int16_t combat_deferred_terrain_cost;
/* @casm-mem addr=0x1B04 */
extern int16_t combat_native_context;
/* @casm-mem addr=0x1B06 */
extern int16_t combat_target_colony;
/* @casm-mem addr=0x3144 type=uint8[] */
extern uint8_t combat_unit_x[];
/* @casm-mem addr=0x3145 type=uint8[] */
extern uint8_t combat_unit_y[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t combat_unit_type[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t combat_unit_owner[];
/* @casm-mem addr=0x314C type=uint8[] */
extern uint8_t combat_unit_order[];
/* @casm-mem addr=0x54EE type=uint8[] */
extern uint8_t combat_tribe_nation[];
/* @casm-mem addr=0x59D8 type=uint8[] */
extern uint8_t colony_flag_byte_get_high_table[];
/* @casm-mem addr=0x883C type=uint8[] */
extern uint8_t colony_flag_byte_get_low_table[];
/* @casm-mem addr=0x59D8 type=uint8[] */
extern uint8_t colony_flag_byte_set_high_table[];
/* @casm-mem addr=0x883C type=uint8[] */
extern uint8_t colony_flag_byte_set_low_table[];
/* @casm-mem addr=0x2E02 */
extern uint16_t unit_type_default_format;
/* @casm-mem addr=0x8D42 type=uint16[] */
extern uint16_t unit_type_format_ids[];
/* @casm-mem addr=0x5B1C type=uint16[] */
extern uint16_t table_2d_words[];
/* @casm-mem addr=0xA897 */
extern uint8_t selected_colony_is_owned;
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t select_colony_player_ctrl[];
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t rebel_player_control[];
/* @casm-mem addr=0x8542 type=PlayerFlagView* */
extern struct PlayerFlagView *current_player_flag_view;
/* @casm-stub addr=0x0D1D:0x07E4 cc=far-caller */
extern uint8_t *status_copy_text(uint8_t *destination, uint8_t *source);
/* @casm-stub addr=0x030DA cc=far-callee */
extern void status_display_text(uint8_t *text);
/* @casm-stub addr=0x181F:0x05A8 */
extern void turn_overlay_select_display_page_A(void);
/* @casm-stub addr=0x181F:0x059A */
extern void turn_overlay_select_display_page_B(void);
/* @casm-stub addr=0x181F:0x0582 */
extern void turn_overlay_nation_turn_handler(int16_t nation);
/* @casm-stub addr=0x181F:0x0574 */
extern void turn_overlay_process_independence_war(void);
/* @casm-stub addr=0x181F:0x055E */
extern void turn_overlay_init_display(int16_t a, int16_t b);
/* @casm-stub addr=0x181F:0x0550 */
extern void turn_overlay_refresh_map_display(void);
/* @casm-stub addr=0x181F:0x0676 */
extern void turn_overlay_update_viewport(void);
/* @casm-stub addr=0x181F:0x0668 */
extern void turn_overlay_process_nation_colonies(void);
/* @casm-stub addr=0x181F:0x062C */
extern void turn_overlay_update_map_view(void);
/* @casm-stub addr=0x181F:0x0644 */
extern void turn_overlay_run_ai_turn(void);
/* @casm-stub addr=0x181F:0x0638 */
extern void turn_overlay_handle_independence_battle(int16_t nation);
/* @casm-stub addr=0x181F:0x061E */
extern void turn_overlay_process_end_of_turn_events(void);
/* @casm-stub addr=0x181F:0x05B6 */
extern void turn_overlay_show_turn_message_10(int16_t message);
/* @casm-stub addr=0x181F:0x05B6 */
extern void turn_overlay_show_turn_message_5(int16_t message);
/* @casm-stub addr=0x181F:0x05FA */
extern void turn_overlay_spawn_random_event(int16_t nation, int16_t mode);
/* @casm-stub addr=0x029F:0x0318 */
extern void turn_prepare_independence(int16_t mode);
/* @casm-stub addr=0x181F:0x03FE reg-args=bx */
extern int16_t turn_overlay_dialog(uint8_t *descriptor);
/* @casm-stub addr=0x181F:0x0438 */
extern void turn_overlay_set_nation_palette(int16_t mode, int16_t color);
/* @casm-stub addr=0x181F:0x0652 */
extern void turn_overlay_status_text(uint16_t text_offset, int16_t mode);
/* @casm-stub addr=0x181F:0x0608 */
extern void turn_overlay_expeditionary_force(int16_t colony);
/* @casm-stub addr=0x0B8D:0x0004 cc=far-callee reg-args=ax */
extern void turn_fill_display_surface(uint8_t color, uint16_t r0, uint16_t r1, uint16_t r2, uint16_t r3);
/* @casm-stub addr=0x0B70:0x003A cc=far-callee reg-args=ax,dx,bx */
extern void turn_present_display_rect(int16_t x, int16_t y, int16_t flag, int16_t height, int16_t width, int16_t mode);
/* @casm-stub addr=0x181F:0x077E cc=far-caller */
extern void notify_tile_visitor(uint16_t code, int16_t nation, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x05B6 cc=far-caller */
extern void notify_tile_event(int16_t event_id);
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void tile_visitor_event_position_words(uint16_t operation, uint16_t mode, uint16_t event, int32_t y, int32_t x);
/* @casm-stub addr=0x041C4 cc=far-caller reg-args=ax,dx */
extern void reveal_unit_with_radius(int16_t unit_idx, int16_t radius);
/* @casm-stub addr=0x181F:0x09AE */
extern void report_tile_coordinate(int16_t field, int32_t coordinate);
/* @casm-stub addr=0x181F:0x0438 */
extern void report_tile_owner_value(int16_t field, int16_t owner_value);
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=ax,dx,bx */
extern void report_missing_unit_dialog(uint8_t *key, int16_t flags, uint8_t *title);
/* @casm-stub addr=0x037F:0x015E cc=far-caller */
extern void unlink_set_map_layer_bit_byte_x(uint8_t x, uint16_t y, int16_t mask, int16_t flag);
/* @casm-stub addr=0x037F:0x000A cc=far-caller */
extern int16_t link_tile_in_bounds(int16_t x, int16_t y);
/* @casm-stub addr=0x037F:0x015E cc=far-caller */
extern void link_tile_presence(int16_t x, int16_t y, int16_t mask, int16_t flag);
/* @casm-stub addr=0x037F:0x0598 cc=far-caller */
extern int16_t link_tile_has_rumor(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x03FE cc=far-caller reg-args=bx */
extern void show_unit_capacity_warning(uint8_t *msg_key);
/* @casm-stub addr=0x181F:0x09BA */
extern void recall_tile_region(int16_t x, int16_t y, int16_t w, int16_t h, int16_t mode);
/* @casm-stub addr=0x037F:0x000A */
extern int16_t damage_check_bounds_byte_x(uint8_t x, uint16_t y);
/* @casm-stub addr=0x0F580 reg-args=ax */
extern int16_t calc_unit_visibility_range_ax(int16_t unit);
/* @casm-stub addr=0x024C:0x0040 */
extern int16_t nearest_distance_components(int16_t horizontal, int16_t vertical);
/* @casm-stub addr=0x037F:0x0392 */
extern int16_t combat_european_at_tile(int16_t x, int16_t y);
/* @casm-stub addr=0x037F:0x0358 */
extern int16_t combat_indian_nation_at_tile(int16_t x, int16_t y);
/* @casm-stub addr=0x05EB:0x0A76 */
extern int16_t combat_colony_at_coords(int16_t x, int16_t y);
/* @casm-stub addr=0x03E4:0x003A */
extern int16_t combat_terrain_type(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x09F0 */
extern int16_t combat_lookup_native_context(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x077E cc=far-caller */
extern void notify_flag_mirror(uint16_t code, int16_t first, int16_t second, int16_t mask);
/* @casm-stub addr=0x004B:0x00E2 */
extern void append_unit_type_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t rebel_lmul(int32_t a, int32_t b);
/* @casm-stub addr=0x0D1D:0x0EC6 cc=far-callee */
extern int32_t rebel_ldiv(int32_t dividend, int32_t divisor);

#else /* Host 64-bit C99 */

#define status_suffix_a casm_ds_u8_ptr(0x010F)
#define status_suffix_2606 casm_ds_u8_ptr(0x0112)
#define status_suffix_exit casm_ds_u8_ptr(0x0114)
#define status_suffix_036c casm_ds_u8_ptr(0x0116)
#define status_suffix_extra casm_ds_u8_ptr(0x84FE)
#define status_mode_flag CASM_DS_U16(0x2606)
#define status_a_base_text casm_ds_u8_ptr(0x0106)
#define status_b_suffix casm_ds_u8_ptr(0x0124)
#define status_b_suffix_2606 casm_ds_u8_ptr(0x0129)
#define status_b_suffix_036c casm_ds_u8_ptr(0x012B)
#define status_b_base_text casm_ds_u8_ptr(0x011B)
#define turn_game_active_word CASM_DS_U16(0x53C2)
#define turn_show_all_nations_word CASM_DS_U16(0x53A2)
#define turn_forced_view_nation CASM_DS_I16(0x53A4)
#define turn_view_nation_word CASM_DS_I16(0x5396)
#define turn_active_nation_word CASM_DS_I16(0x5394)
#define turn_independence_pending CASM_DS_U16(0x0104)
#define turn_mode_flag CASM_DS_U8(0x0829)
#define turn_display_word CASM_DS_U16(0x53C6)
#define turn_attack_pending CASM_DS_U16(0x0826)
#define turn_exit_flag CASM_DS_U8(0x0828)
#define turn_endgame_flag CASM_DS_U8(0x082B)
#define turn_father_count CASM_DS_I16(0x0150)
#define turn_game_options_low CASM_DS_U8(0x5382)
#define turn_game_options_high CASM_DS_U8(0x5383)
#define turn_viewport_cache_x CASM_DS_U16(0x017C)
#define turn_viewport_cache_y CASM_DS_U16(0x017E)
#define turn_ai_render_flags CASM_DS_U8(0x5381)
#define dialog_key_scored casm_ds_u8_ptr(0x0130)
#define dialog_key_timechange casm_ds_u8_ptr(0x0141)
#define turn_nation_price_state casm_ds_u8_ptr(CASM_DS_U16(0x84FC))
#define turn_cargo_price_accum casm_ds_u8_ptr(0x84BC)
#define turn_display_rect_0 CASM_DS_U16(0x2DA8)
#define turn_display_rect_1 CASM_DS_U16(0x2DAA)
#define turn_display_rect_2 CASM_DS_U16(0x2DAC)
#define turn_display_rect_3 CASM_DS_U16(0x2DAE)
#define screen_a_base_offset CASM_DS_U16(0x015C)
#define screen_a_segment CASM_DS_U16(0x015E)
#define screen_b_base_offset CASM_DS_U16(0x0160)
#define screen_b_segment CASM_DS_U16(0x0162)
#define screen_c_base_offset CASM_DS_U16(0x0164)
#define screen_c_segment CASM_DS_U16(0x0166)
#define screen_d_base_offset CASM_DS_U16(0x0168)
#define screen_d_segment CASM_DS_U16(0x016A)
#define vis_colony_x_bytes (((uint8_t *)(void *)Colony) + 0x0)
#define vis_colony_y_bytes (((uint8_t *)(void *)Colony) + 0x1)
#define vis_colony_known_pop (((uint8_t *)(void *)Colony) + 0xba)
#define vis_colony_known_fort (((uint8_t *)(void *)Colony) + 0xbe)
#define visibility_unit_types (((uint8_t *)(void *)Unit) + 0x2)
#define explore_unit_type_bytes (((uint8_t *)(void *)Unit) + 0x2)
#define explore_unit_owner_bytes (((uint8_t *)(void *)Unit) + 0x3)
#define missing_unit_title_str casm_ds_u8_ptr(0x087C)
#define missing_unit_key_str casm_ds_u8_ptr(0x01EA)
#define unlink_unit_x_bytes (((uint8_t *)(void *)Unit) + 0x0)
#define unlink_unit_y_bytes (((uint8_t *)(void *)Unit) + 0x1)
#define evac_unit_type_bytes (((uint8_t *)(void *)Unit) + 0x2)
#define evac_type_cargo_cap casm_ds_u8_ptr(0x5237)
#define evac_type_attack casm_ds_u8_ptr(0x5238)
#define defense_unit_owner_bytes (((uint8_t *)(void *)Unit) + 0x3)
#define defense_unit_type_props casm_ds_u8_ptr(0x5234)
#define unit_capacity_warning_key casm_ds_u8_ptr(0x01F3)
#define del_nation_unit_counts casm_ds_u8_ptr(0x8CFC)
#define del_unit_home_colony (((int8_t *)(void *)Unit) + 0x6)
#define del_tribe_dirty_flags (((uint8_t *)(void *)Tribe) + 0x3)
#define recall_unit_x_bytes (((uint8_t *)(void *)Unit) + 0x0)
#define recall_unit_y_bytes (((uint8_t *)(void *)Unit) + 0x1)
#define sea_unit_processing_guard CASM_DS_I16(0x0200)
#define desu_unit_x (((uint8_t *)(void *)Unit) + 0x0)
#define desu_unit_y (((uint8_t *)(void *)Unit) + 0x1)
#define desu_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define desu_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define desu_unit_order (((uint8_t *)(void *)Unit) + 0x8)
#define desu_unit_holds (((uint8_t *)(void *)Unit) + 0xc)
#define desu_type_max_holds casm_ds_u8_ptr(0x5237)
#define desu_type_cargo_size casm_ds_u8_ptr(0x5238)
#define damage_unit_x (((uint8_t *)(void *)Unit) + 0x0)
#define damage_unit_y (((uint8_t *)(void *)Unit) + 0x1)
#define damage_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define damage_unit_orders (((uint8_t *)(void *)Unit) + 0x8)
#define vulnerable_unit_x (((uint8_t *)(void *)Unit) + 0x0)
#define vulnerable_unit_flags (((uint8_t *)(void *)Unit) + 0x4)
#define vulnerable_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define vulnerable_unit_moves (((uint8_t *)(void *)Unit) + 0x5)
#define vulnerable_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define nearest_unit_distance CASM_DS_I16(0x8CF8)
#define firepower_side_flags_words casm_ds_u16_ptr(0x8D00)
#define firepower_base_by_side casm_ds_i16_ptr(0x8D06)
#define fp_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define fp_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define fp_unit_flags (((uint8_t *)(void *)Unit) + 0x4)
#define fp_unit_damage (((uint8_t *)(void *)Unit) + 0xc)
#define fp_unit_profession (((uint8_t *)(void *)Unit) + 0x17)
#define fp_type_defense casm_ds_u8_ptr(0x5235)
#define fp_type_attack casm_ds_u8_ptr(0x5236)
#define combat_context_flags CASM_DS_U8(0x8D00)
#define combat_defense_flags CASM_DS_U8(0x8D02)
#define combat_patrol_flags CASM_DS_U8(0x8D03)
#define combat_deferred_terrain_cost CASM_DS_I16(0x8D04)
#define combat_native_context CASM_DS_I16(0x1B04)
#define combat_target_colony CASM_DS_I16(0x1B06)
#define combat_unit_x (((uint8_t *)(void *)Unit) + 0x0)
#define combat_unit_y (((uint8_t *)(void *)Unit) + 0x1)
#define combat_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define combat_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define combat_unit_order (((uint8_t *)(void *)Unit) + 0x8)
#define combat_tribe_nation (((uint8_t *)(void *)Tribe) + 0x2)
#define colony_flag_byte_get_high_table casm_ds_u8_ptr(0x59D8)
#define colony_flag_byte_get_low_table casm_ds_u8_ptr(0x883C)
#define colony_flag_byte_set_high_table casm_ds_u8_ptr(0x59D8)
#define colony_flag_byte_set_low_table casm_ds_u8_ptr(0x883C)
#define unit_type_default_format CASM_DS_U16(0x2E02)
#define unit_type_format_ids casm_ds_u16_ptr(0x8D42)
#define table_2d_words casm_ds_u16_ptr(0x5B1C)
#define selected_colony_is_owned CASM_DS_U8(0xA897)
#define select_colony_player_ctrl (((uint8_t *)(void *)Player) + 0x31)
#define rebel_player_control (((uint8_t *)(void *)Player) + 0x31)
#define current_player_flag_view ((struct PlayerFlagView *)(void *)current_colony)

void build_status_string_a(void);
void build_status_string_b(void);
int16_t advance_turn(void);
int16_t check_bounds_2d(int16_t x, int16_t y);
int16_t check_tile_adjacency(int16_t dx, int16_t dy, int16_t mode);
int16_t check_bounds_viewport(int16_t x, int16_t y);
uint32_t screen_ptr_a(int16_t x, int16_t y);
uint8_t screen_read_a(int16_t x, int16_t y);
uint32_t screen_ptr_b(int16_t x, int16_t y);
uint8_t screen_read_b(int16_t x, int16_t y);
int16_t set_map_layer_bit(int16_t x, int16_t y, int16_t mask, int16_t flag);
uint32_t screen_ptr_c(int16_t x, int16_t y);
uint8_t screen_read_c(int16_t x, int16_t y);
uint8_t screen_read_c_nibble(int16_t x, int16_t y);
int16_t xor_visitor_nibble_lo(int16_t x, int16_t y, int16_t value);
int8_t read_visitor_nibble_hi(int16_t x, int16_t y);
int16_t set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation);
int16_t find_colony_at_tile(int16_t x, int16_t y);
uint32_t screen_ptr_d(int16_t x, int16_t y);
uint8_t screen_read_d(int16_t x, int16_t y);
int16_t get_colony_owner_at_tile(int16_t x, int16_t y);
int16_t get_indian_nation_at_tile(int16_t x, int16_t y);
int16_t get_european_at_tile(int16_t x, int16_t y);
int16_t get_tribe_at_tile(int16_t x, int16_t y);
int16_t check_tile_has_tribe(int16_t x, int16_t y);
int16_t get_nation_diplomacy_target(int16_t x, int16_t y, int16_t nation);
int16_t get_tile_resource_type(int16_t x, int16_t y);
int16_t check_tile_has_rumor(int16_t x, int16_t y);
uint8_t normalize_direction_angle(int16_t angle);
uint16_t decode_packed_byte(int16_t value);
int16_t get_terrain_type_ex(int16_t x, int16_t y);
int16_t check_tile_is_ocean(int16_t x, int16_t y);
int16_t check_direction_in_range(int16_t x, int16_t y);
void set_tile_flag_and_assign_unit(int16_t col, int16_t row, int16_t nation, int16_t flag);
int16_t set_colony_visibility_area(int16_t colony_idx, int16_t nation);
void explore_tiles_around_unit(int16_t center_col, int16_t center_row, int16_t nation, int16_t center_is_ocean, int16_t radius);
static void seg001_explore_unit_visibility_impl(int16_t unit_idx, int16_t radius);
int16_t calc_unit_explore_and_reveal(int16_t unit_idx);
int16_t find_unit_chain_tail_a(int16_t next);
int16_t find_unit_chain_tail_b(int16_t next);
int16_t get_unit_next_link(int16_t input);
int16_t find_or_report_unit_at_tile(int16_t x, int16_t y);
int16_t find_nth_unit_in_chain(int16_t start, int16_t target);
int16_t count_units_in_linked_list(int16_t input);
int16_t find_nth_cargo_unit_in_chain(int16_t start, int16_t target);
int16_t count_units_in_chain(int16_t chain_head);
int16_t count_units_of_type_at_tile(int16_t chain_head, int16_t unit_type);
static void seg001_unlink_unit_from_chain_impl(int16_t unit_idx);
void link_unit_at_tile(int16_t unit_idx, int16_t x, int16_t y);
int16_t move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y);
int16_t place_unit_at_own_coords(int16_t unit_idx);
int16_t relink_unit_to_chain_head(int16_t unit_idx);
int16_t move_and_continue_unit(int16_t chain_head, int16_t x, int16_t y);
int16_t swap_units_in_chain(int16_t unit_a, int16_t unit_b);
int16_t evacuate_units_from_tile(int16_t start_unit, int16_t mode);
int16_t promote_stack_and_find_tail(int16_t unit_index);
uint8_t get_unit_defense_rating(int16_t unit_index);
int16_t create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y);
int16_t delete_unit_from_array(int16_t unit_index);
int16_t recall_unit_to_tile(int16_t unit_idx);
int16_t clear_unit_field1_hi(int16_t unit_index);
int16_t clear_chain_field1_hi(int16_t chain_head);
int16_t set_unit_field1_hi(int16_t unit_index, int16_t shift_count);
int16_t set_chain_field1_hi(int16_t chain_head, int16_t shift_count);
int16_t find_adjacent_colony_owner(int16_t x, int16_t y, int16_t nation);
int16_t find_adjacent_tribe(int16_t x, int16_t y, int16_t nation);
int16_t find_adjacent_nation(int16_t x, int16_t y, int16_t nation);
int16_t check_entity_at_or_adjacent(int16_t x, int16_t y, int16_t nation);
int16_t check_nation_adjacent_to_tile(int16_t x, int16_t y, int16_t nation);
int16_t set_chain_flag_bits(int16_t unit_idx, int16_t flag_mask);
int16_t get_tile_visibility_flags(int16_t x, int16_t y, int16_t visitor_mode);
int16_t mark_unit_chain_for_directions(int16_t unit_idx);
int16_t set_unit_field1_lo(int16_t unit_index, int16_t value);
int16_t get_unit_type_capability(int16_t unit_index, enum UnitChainQuery query);
int16_t get_unit_terrain_region(int16_t unit_idx);
int16_t remove_all_units_in_chain(int16_t chain_head);
int16_t get_unit_field15_lo(int16_t unit_index);
int16_t set_unit_field15_lo(int16_t unit_index, int16_t value);
int16_t get_unit_field15_hi(int16_t unit_index);
int16_t set_unit_field15_hi(int16_t unit_index, int16_t value);
int16_t unit_type_check_a(int16_t unit_index);
int16_t unit_type_check_b(int16_t unit_index);
int16_t assign_and_select_best_unit(int16_t chain_head);
static void seg001_disband_excess_sea_units_impl(int16_t unit_idx);
int16_t chain_has_native_unit(int16_t chain_head);
int16_t set_chain_movement_status(int16_t chain_head, int16_t order_value);
int16_t assign_or_detach_unit(int16_t unit_idx);
static int16_t seg001_check_unit_can_be_damaged_impl(int16_t unit_idx);
static int16_t seg001_check_unit_is_vulnerable_impl(int16_t unit_idx);
static int16_t seg001_check_unit_is_attackable_impl(int16_t unit_idx);
int16_t find_next_visible_unit(int16_t after);
static int16_t seg001_find_nearest_unit_of_nation_impl(int16_t nation, int16_t excluded_unit, int16_t tile_x, int16_t tile_y);
int16_t update_unit_field_02(int16_t unit_index);
int16_t count_active_european_powers(void);
int16_t calc_unit_firepower(int16_t unit_idx, int16_t attack_mode);
int16_t calc_ai_combat_score(int16_t attacker_index, int16_t target_index);
uint16_t colony_flag_byte_get(int16_t colony_id, int16_t flag_byte_index);
int16_t colony_flag_byte_set(int16_t colony_id, int16_t flag_byte_index, int16_t new_value);
int16_t colony_flag_or_set(int16_t colony_id, int16_t field_idx, int16_t mask);
int16_t colony_flag_and_clear(int16_t colony_id, int16_t field_idx, int16_t mask);
void append_unit_type_string(uint16_t unit_type, uint16_t capitalize_flag, uint8_t *buffer);
int16_t get_type_value_a_cached(int16_t type_index);
int16_t get_type_value_b_cached(int16_t type_index);
int16_t get_type_value_a(int16_t type_index);
int16_t get_type_value_b(int16_t type_index);
int16_t get_colony_row_ptr(int16_t colony_id);
int16_t colony_set_current(int16_t colony_id);
int16_t set_colony_by_route(int16_t route_index);
int16_t colony_ship_type_get(int16_t colony_id);
int16_t get_percent_tier(int16_t percent);
uint16_t get_2d_table_word(int16_t row, int16_t col);
int16_t unit_type_check_c(int16_t unit_type);
int16_t select_colony(int16_t colony_id);
int16_t find_best_adjacent_terrain(int16_t x, int16_t y);
int16_t find_nearest_colony(int16_t tile_x, int16_t tile_y, int16_t nation_filter, int16_t region_filter);
int16_t normalize_unit_type(int16_t unit_type);
int16_t get_unit_table_a(int16_t unit_type);
int16_t get_unit_table_b(int16_t unit_type);
int16_t colony_goto_xy(int16_t colony_id);
int16_t calc_colony_rebel_percent(void);
int16_t get_player_flag_bit(int16_t bit_index);
int16_t set_player_flag_bit(int16_t bit_index, int16_t value);
int16_t get_colony_flag_bit(int16_t colony_id, int16_t bit_index);
int16_t get_colony_flag_bit_cur(int16_t bit_index);
int16_t count_colony_flag_chain(int16_t start_bit);

typedef struct FirepowerSideFlags FirepowerSideFlags;
#define FirepowerSideFlags ((struct FirepowerSideFlags *)(void *)casm_ds_u8_ptr(0x8D00))
#define CombatTerrainCost ((struct CombatTerrainCost *)(void *)casm_ds_u8_ptr(0x2F77))

extern int16_t seg001_reg_ax, seg001_reg_dx, seg001_reg_bx, seg001_reg_cx;

/* Cross-segment DS symbols and resident functions not in overlay_stubs.h */
#define format_locale_mode CASM_DS_U16(0x036C)
#define colony_dissolved_flag CASM_DS_U16(0x0348)
#define numeric_prefix_char_class casm_ds_u8_ptr(0x27ED)
#define trade_selected_value CASM_DS_I16(0x8D4C)

extern void display_wrapped_text(uint8_t *text_ptr);
extern void check_game_time(void);
extern int16_t check_unit_is_attackable(void);
#define place_unit_on_tile(u, x, y) link_unit_at_tile((u), (x), (y))
#define mark_unit_chain_flags(u, n) set_chain_field1_hi((u), (n))
#define calc_unit_movement_cost(u, m) calc_unit_firepower((u), (m))
#define count_type_variants() count_active_european_powers()

#define status_copy_text(dst, src) crt_strcpy((dst), (src))
#define status_display_text(text) display_wrapped_text(text)
#define turn_overlay_select_display_page_A() ovl_26_thunk_05A8()
#define turn_overlay_select_display_page_B() ovl_21_thunk_059A()
#define turn_overlay_nation_turn_handler(n) ovl_04_thunk_0582(n)
#define turn_overlay_process_independence_war() ovl_05_thunk_0574()
#define turn_overlay_init_display(a, b) ovl_09_thunk_055E((a), (b))
#define turn_overlay_refresh_map_display() ovl_15_thunk_0550()
#define turn_overlay_update_viewport() ovl_12_thunk_0676()
#define turn_overlay_process_nation_colonies() ovl_06_thunk_0668()
#define turn_overlay_update_map_view() ovl_01_thunk_062C()
#define turn_overlay_run_ai_turn() ovl_03_thunk_0644()
#define turn_overlay_handle_independence_battle(n) ovl_13_thunk_0638(n)
#define turn_overlay_process_end_of_turn_events() ovl_03_thunk_061E()
#define turn_overlay_show_turn_message_10(m) ovl_26_thunk_05B6(m)
#define turn_overlay_show_turn_message_5(m) ovl_26_thunk_05B6(m)
#define turn_overlay_spawn_random_event(n, m) ovl_04_thunk_05FA((n), (m))
#define turn_prepare_independence(m) set_music_track_with_notify(m)
#define turn_overlay_dialog(desc) ovl_23_thunk_03FE(desc)
#define turn_overlay_set_nation_palette(m, c) ovl_23_thunk_0438((m), (c))
#define turn_overlay_status_text(off, m) ovl_23_thunk_0652((off), (m))
#define turn_overlay_expeditionary_force(c) ovl_02_thunk_0608(c)
#define turn_fill_display_surface(c, r0, r1, r2, r3) draw_fill_offscreen(c)
#define turn_present_display_rect(x, y, f, h, w, m) restore_draw_clip((x), (y), (f), (h), (w), (m))
#define notify_tile_visitor(code, nation, x, y) ovl_30_thunk_077E(casm_ds_u8_ptr((uint16_t)(code)), (nation), (x), (y))
#define notify_tile_event(ev) ovl_26_thunk_05B6(ev)
#define tile_visitor_event_position_words(op, mode, ev, y, x) \
    ovl_29_thunk_0772((op), (mode), (ev), (uint16_t)(y), (uint16_t)((uint32_t)(y) >> 16), (uint16_t)(x), (uint16_t)((uint32_t)(x) >> 16))
#define reveal_unit_with_radius(u, r) seg001_explore_unit_visibility_impl((u), (r))
#define report_tile_coordinate(f, coord) ovl_23_thunk_09AE((f), (int32_t)(coord))
#define report_tile_owner_value(f, v) ovl_23_thunk_0438((f), (v))
#define report_missing_unit_dialog(key, flags, title) ovl_23_thunk_0998((key), (uint16_t)(flags), (title))
#define unlink_set_map_layer_bit_byte_x(x, y, mask, flg) set_map_layer_bit((int16_t)(x), (int16_t)(y), (mask), (flg))
#define link_tile_in_bounds(x, y) check_bounds_2d((x), (y))
#define link_tile_presence(x, y, mask, flg) set_map_layer_bit((x), (y), (mask), (flg))
#define link_tile_has_rumor(x, y) check_tile_has_rumor((x), (y))
#define show_unit_capacity_warning(msg_key) ovl_23_thunk_03FE(msg_key)
#define recall_tile_region(x, y, w, h, m) ovl_21_thunk_09BA((x), (y), (w), (h), (m))
#define damage_check_bounds_byte_x(x, y) check_bounds_2d((int16_t)(x), (int16_t)(y))
static inline int16_t calc_unit_visibility_range_ax(int16_t u) { seg001_reg_ax = u; return check_unit_is_attackable(); }
#define nearest_distance_components(h, v) weighted_distance_components((h), (v))
#define combat_european_at_tile(x, y) get_european_at_tile((x), (y))
#define combat_indian_nation_at_tile(x, y) get_indian_nation_at_tile((x), (y))
#define combat_colony_at_coords(x, y) find_colony_at_coords_validated((x), (y))
#define combat_terrain_type(x, y) get_terrain_type_ex((x), (y))
#define combat_lookup_native_context(x, y) ovl_11_thunk_09F0((x), (y))
#define notify_flag_mirror(code, first, second, mask) ovl_30_thunk_077E(casm_ds_u8_ptr((uint16_t)(code)), (first), (second), (mask))
#define append_unit_type_format(buf, fmt_id) call_chain_0062_11B4((uint16_t)(fmt_id), (int16_t)0)
static inline int32_t rebel_lmul(int32_t a, int32_t b) { return a * b; }
static inline int32_t rebel_ldiv(int32_t a, int32_t b) { return b == 0 ? 0 : (a / b); }
#define build_turn_message_a() build_status_string_a()
#define build_turn_message_b() build_status_string_b()
#define find_adjacent_entity_3(x, y, n) find_adjacent_nation((x), (y), (n))
#define find_best_unit_at_tile(ch) assign_and_select_best_unit(ch)

#endif /* __CASM__ */

/* ── build_status_string_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0326E seg=0x0009 size=132 locals="uint8_t status_buffer[276]" note="Builds status string buffer with conditional segments." */
void build_status_string_a(void) {
  /* @casm frame=enter */
  uint8_t status_buffer[276];
  status_copy_text(status_buffer, status_a_base_text);
  crt_strcat(status_buffer, status_suffix_a);
  if (status_mode_flag != 0) {
    crt_strcat(status_buffer, status_suffix_2606);
  }
  if (turn_exit_flag != 0) {
    crt_strcat(status_buffer, status_suffix_exit);
  }
  if (format_locale_mode != 0) {
    crt_strcat(status_buffer, status_suffix_036c);
    crt_strcat(status_buffer, status_suffix_extra);
  }
  status_display_text(status_buffer);
  return;
}

/* ── build_status_string_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x032F2 seg=0x0009 size=110 locals="uint8_t status_buffer[276]" note="Builds status string buffer with conditional segments." */
void build_status_string_b(void) {
  /* @casm frame=enter */
  uint8_t status_buffer[276];
  status_copy_text(status_buffer, status_b_base_text);
  crt_strcat(status_buffer, status_b_suffix);
  if (status_mode_flag != 0) {
    crt_strcat(status_buffer, status_b_suffix_2606);
  }
  if (format_locale_mode != 0) {
    crt_strcat(status_buffer, status_b_suffix_036c);
    crt_strcat(status_buffer, status_suffix_extra);
  }
  status_display_text(status_buffer);
  /* @casm pad=nop */ return;
}

/* ── advance_turn.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x03360 seg=0x02FD size=1178 save-regs=si locals="first_pass, dialog_result, father_id, attack_out1, attack_out2, _pad, cargo_idx, turn_updates, unit_idx, nation_idx, colony_result" note="Main end-of-turn processor: nations, production, year/season, founding fathers, victory." */
void advance_turn(void)
#else
int16_t advance_turn(void)
#endif
{
  /* @casm loc=stack */ int16_t first_pass;
  /* @casm loc=stack */ int16_t dialog_result;
  /* @casm loc=stack */ int16_t father_id;
  /* @casm loc=stack */ int16_t attack_out1;
  /* @casm loc=stack */ int16_t attack_out2;
  /* @casm loc=stack */ int16_t cargo_idx;
  /* @casm loc=stack */ int16_t turn_updates;
  /* @casm loc=stack */ int16_t unit_idx;
  /* @casm loc=stack */ int16_t nation_idx;
  /* @casm loc=stack */ int16_t colony_result;
  first_pass = 0;
  turn_overlay_select_display_page_A();
  (/* @casm form=far */ draw_fill_offscreen(4));
  turn_overlay_select_display_page_B();
  (/* @casm form=far */ draw_fill_offscreen(5));
  (/* @casm form=far */ init_display_and_redraw());
  if (turn_mode_flag == 0) goto turn_independence_check;
  nation_idx = 0;
  /* @casm branch=short pad=nop */
  goto turn_price_outer_test;
turn_price_inner_inc:
  /* @casm form=inc */ ++cargo_idx;
turn_price_inner_test:
  if (cargo_idx >= 16) goto turn_price_next_nation;
  {
    /* @casm loc=bx */ uint8_t *price_state = turn_nation_price_state;
    /* @casm loc=si */ int16_t ci = cargo_idx;
    /* @casm loc=ax */ int16_t price = (int8_t)price_state[ci + 0x4C];
    /* @casm form=dec */ --price;
    /* @casm flags=reuse */ if (price < 0) {
      /* @casm form=sub-zero */ price = 0;
    }
    {
      /* @casm loc=al */ uint8_t clamped = (uint8_t)price;
      /* @casm loc=bx */ int16_t row = nation_idx << 4;
      turn_cargo_price_accum[row + ci] = clamped;
    }
  }
  /* @casm branch=short pad=nop */
  goto turn_price_inner_inc;
turn_price_next_nation:
  /* @casm form=inc */ ++nation_idx;
turn_price_outer_test:
  if (nation_idx >= 4) goto turn_independence_check;
  turn_overlay_nation_turn_handler(nation_idx);
  cargo_idx = 0;
  /* @casm branch=short pad=nop */
  goto turn_price_inner_test;

turn_independence_check:
  if (turn_independence_pending == 0) goto turn_setup;
  (/* @casm form=far */ drain_AE7_queue());
  turn_prepare_independence(3);
  turn_overlay_process_independence_war();
  (/* @casm form=far */ init_display_and_redraw());
  turn_game_active_word = 0;
  turn_show_all_nations_word = 1;
  {
    /* @casm loc=ax */ int16_t response = turn_overlay_dialog(/* @casm form=lea */ dialog_key_scored);
    dialog_result = response;
    if (response == 2) {
      turn_game_active_word = 1;
    }
  }
  turn_game_options_low |= 16;
  turn_independence_pending = 0;
  /* @casm branch=near */
  if (turn_game_active_word == 0) goto turn_exit;

turn_setup:
  turn_updates = 0;
  if (turn_mode_flag == 0) {
    turn_display_word = 0;
  }
  if (first_pass == 0) {
    turn_overlay_init_display(1, 1);
    first_pass = 1;
  }
  if (turn_mode_flag != 0) goto turn_nation_loop;
  turn_overlay_refresh_map_display();
  unit_idx = 0;
  {
    /* @casm loc=ax init=uninit */ int16_t candidate;
    /* @casm branch=short */
    goto turn_unit_test;
turn_unit_body:
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)candidate * 28;
      vulnerable_unit_moves[uoff] = 0;
    }
    /* @casm form=inc */ ++unit_idx;
turn_unit_test:
    candidate = unit_idx;
    if ((int16_t)unit_count > candidate) goto turn_unit_body;
  }
  turn_view_nation_word = display_lookup_primary_index;
  if (turn_forced_view_nation >= 0) {
    turn_view_nation_word = turn_forced_view_nation;
  }
  turn_overlay_update_viewport();

turn_nation_loop:
  nation_idx = 0;
  /* @casm branch=short pad=nop */
  goto turn_nation_test;

turn_nation_body:
  if ((/* @casm form=imul */ Player[nation_idx]).control != 0) goto turn_nation_footer;
  turn_view_nation_word = nation_idx;
  if (turn_forced_view_nation >= 0) {
    turn_view_nation_word = turn_forced_view_nation;
  }
  turn_overlay_init_display(1, 1);
  if (turn_mode_flag == 0 && (turn_game_options_high & 4) != 0) {
    check_game_time();
  }
  turn_overlay_process_nation_colonies();
  turn_overlay_update_map_view();
  /* @casm form=inc */ ++turn_updates;

turn_nation_footer:
  turn_mode_flag = 0;
  turn_display_word = 0;
turn_nation_increment:
  /* @casm form=inc */ ++nation_idx;

turn_nation_test:
  /* @casm branch=near */
  if (turn_game_active_word == 0) goto turn_post_loop;
  /* @casm branch=near */
  if (nation_idx >= 4) goto turn_post_loop;
  if (turn_mode_flag == 0) goto turn_ai_render;
  {
    /* @casm loc=ax */ int16_t candidate = nation_idx;
    if (display_lookup_primary_index > candidate) goto turn_nation_increment;
  }
turn_ai_render:
  {
    /* @casm loc=ax */ int16_t candidate = nation_idx;
    turn_active_nation_word = candidate;
    /* @casm branch=near */
    if ((/* @casm form=imul */ Player[candidate]).control != 0) goto turn_ai_processing;
  }
  /* @casm branch=near */
  if ((turn_ai_render_flags & 128) == 0) goto turn_ai_processing;

  turn_fill_display_surface((/* @casm form=sub-zero */ (uint8_t)0), turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3);
  turn_present_display_rect(0, 0, 0, 200, 320, 0);
  {
    /* @casm loc=ax */ int16_t nation_color = (/* @casm form=far */ get_type_value_b(nation_idx));
    turn_overlay_set_nation_palette(0, nation_color);
  }
  turn_overlay_status_text(0x0137, 2);
  turn_view_nation_word = nation_idx;
  if (turn_forced_view_nation >= 0) {
    turn_view_nation_word = turn_forced_view_nation;
  }
  {
    /* @casm loc=ax */
    int16_t found = (/* @casm form=far order=rtl */ find_nearest_colony((int16_t)map_size_x >> 1, (int16_t)map_size_y >> 1, nation_idx, -1));
    colony_result = found;
    if (/* @casm form=or */ found < 0) goto turn_redraw_ai;
  }
  {
    /* @casm loc=bx */ struct Colony *colony = current_colony;
    /* @casm loc=ax */ uint16_t coordinate = colony->x;
    viewport_target_x = coordinate;
    turn_viewport_cache_x = coordinate;
    coordinate = colony->y;
    viewport_target_y = coordinate;
    turn_viewport_cache_y = coordinate;
  }
turn_redraw_ai:
  (/* @casm form=far */ init_display_and_redraw());

turn_ai_processing:
  if (turn_mode_flag == 0 && (/* @casm form=imul */ Player[nation_idx]).control != 2) {
    turn_overlay_run_ai_turn();
  }
  /* @casm branch=near */
  if ((/* @casm form=imul */ Player[nation_idx]).control != 1) goto turn_nation_body;
  {
    /* @casm loc=ax */ int16_t candidate = nation_idx;
    /* @casm form=dir-rm */ if (turn_view_nation_word == candidate) goto turn_independence_display;
  }
  if (turn_show_all_nations_word == 0) goto turn_post_independence;
turn_independence_display:
  turn_overlay_init_display(1, 1);
turn_post_independence:
  if (turn_mode_flag != 0) goto turn_independence_battle;
  {
    /* @casm loc=ax */ int16_t candidate = nation_idx;
    /* @casm form=dir-rm */ if (display_lookup_primary_index != candidate) goto turn_independence_battle;
  }
  if ((turn_game_options_high & 4) == 0) goto turn_independence_battle;
  check_game_time();
turn_independence_battle:
  turn_overlay_handle_independence_battle(nation_idx);
  /* @casm branch=near */
  goto turn_nation_footer;

turn_post_loop:
  if (turn_attack_pending != 0 && turn_exit_flag == 0 &&
      /* @casm form=or */ (/* @casm form=far order=rtl */ get_cursor_position(&attack_out1, &attack_out2)) != 0) {
    turn_attack_pending = 0;
  }
  if (turn_updates == 0 && turn_attack_pending == 0 && turn_exit_flag == 0) {
    turn_view_nation_word = display_lookup_primary_index;
    if (turn_forced_view_nation >= 0) {
      turn_view_nation_word = turn_forced_view_nation;
    }
    turn_overlay_update_map_view();
  }
  if (turn_game_active_word == 0) goto turn_complete_events;
  /* @casm form=inc */ ++turn;
  if ((int16_t)year < 1600) goto inc_year;
  /* @casm flags=reuse */ if ((int16_t)year != 1600) goto turn_toggle_season;
  if (autumn != 0) goto turn_toggle_season;
  turn_overlay_dialog(/* @casm form=lea */ dialog_key_timechange);
turn_toggle_season:
  /* @casm form=inc */ ++autumn;
  if ((int16_t)autumn <= 1) goto turn_complete_events;
  autumn = 0;
inc_year:
  /* @casm form=inc */ ++year;

turn_complete_events:
  if (turn_exit_flag != 0) goto turn_father_events;
  if (turn_attack_pending != 0) goto turn_father_events;
  if (turn_game_active_word == 0) goto turn_father_events;
  turn_overlay_process_end_of_turn_events();
  if (turn_independence_pending == 0) goto turn_father_events;
  turn_overlay_show_turn_message_10(10);
  turn_game_active_word = 0;
  build_turn_message_b();

turn_father_events:
  /* @casm branch=near */
  if (turn_exit_flag == 0) goto turn_outer_loop_test;
  {
    /* @casm loc=dx */ int16_t remainder = (int16_t)turn % 4;
    /* @casm branch=near */
    if (/* @casm form=or */ remainder != 0) goto turn_victory_check;
  }
  {
    /* @casm loc=ax */ int16_t cur_turn = (int16_t)turn;
    /* @casm loc=cx */ int16_t mod3 = 3;
    {
      /* @casm loc=dx */ int16_t remainder = cur_turn % mod3;
      if (/* @casm form=or */ remainder != 0) goto turn_expeditionary_check;
    }
    if (turn_father_count >= 25) goto turn_victory_check;
turn_add_father:
    /* @casm form=inc */ ++turn_father_count;
    {
      /* @casm loc=ax */ int16_t result = (/* @casm form=far */ dispatch_flag_action(turn_father_count));
      father_id = result;
      if (/* @casm form=or */ result == 0) goto turn_victory_check;
    }
    if (turn_father_count < 25) goto turn_add_father;
    /* @casm branch=short pad=nop */
    goto turn_victory_check;

turn_expeditionary_check:
    {
      /* @casm loc=dx */ int16_t rem = (int16_t)turn % mod3;
      /* @casm form=dec */ --rem;
      /* @casm flags=reuse */ if (rem != 0) goto turn_random_event;
    }
    {
      /* @casm loc=ax */
      int16_t found = (/* @casm form=far order=rtl */ find_nearest_colony(
          (/* @casm form=far */ random_in_range(2, (/* @casm form=dec */ ((int16_t)map_size_x - 2)))),
          (/* @casm form=far */ random_in_range(2, (/* @casm form=dec */ ((int16_t)map_size_y - 2)))),
          display_lookup_primary_index, -1));
      colony_result = found;
      if (/* @casm form=or */ found < 0) goto turn_victory_check;
      turn_overlay_expeditionary_force(found);
    }
    /* @casm branch=short pad=nop */
    goto turn_victory_check;
  }

turn_random_event:
  turn_overlay_spawn_random_event(display_lookup_primary_index, -1);

turn_victory_check:
  if ((turn_game_options_low & 1) != 0) goto turn_set_endgame;
  if ((int16_t)year <= 1725) goto turn_timer_check;
turn_set_endgame:
  turn_endgame_flag = 1;
turn_timer_check:
  {
    /* @casm wide=dx:ax */ uint32_t timer = (/* @casm form=far */ get_timer_count_indirect());
    /* @casm loc=dx */ int16_t timer_hi = (int16_t)(timer >> 16);
    if (/* @casm form=or */ timer_hi > 0) goto turn_endgame_msg;
    /* @casm flags=reuse */ if (timer_hi < 0) goto check_endgame_flag;
    if ((uint16_t)timer >= 0x3840U) goto turn_endgame_msg;
  }
check_endgame_flag:
  if (turn_endgame_flag == 0) goto turn_outer_loop_test;
turn_endgame_msg:
  turn_overlay_show_turn_message_5(5);
  turn_game_active_word = 0;
  build_turn_message_a();

turn_outer_loop_test:
  /* @casm branch=near */
  if (turn_game_active_word != 0) goto turn_setup;

turn_exit:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── check_bounds_2d.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x037FA seg=0x037F size=50 locals=result note="Returns 1 if (x,y) strictly inside screen bounds, 0 otherwise." */
int16_t check_bounds_2d(int16_t x, int16_t y) {
  int16_t result = 1;
  if (x < 1 || y < 1 ||
      (int16_t)(/* @casm form=dec */ (map_size_x - 1)) <= x ||
      (int16_t)(/* @casm form=dec */ (map_size_y - 1)) <= y) {
    result = 0;
  }
  /* @casm pad=nop */
  return result;
}

/* ── check_tile_adjacency.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0382C seg=0x037F size=132 locals=slot_02 returns=ax note="Checks adjacency based on delta coordinates and mode." */
int16_t check_tile_adjacency(int16_t dx, int16_t dy, int16_t mode) {
  /* @casm loc=stack */ int16_t slot_02;
    /* @casm polarity=fallthrough-else */
    if (dx > 0) goto y_magnitude;
    /* @casm loc=ax form=not-inc */
    int16_t abs_x = -dx;
    dx = abs_x;
  y_magnitude:;
    /* @casm polarity=fallthrough-else */
    if (dy > 0) goto tier1;
    /* @casm loc=ax form=not-inc */
    int16_t abs_y = -dy;
    dy = abs_y;
  tier1:;
    /* @casm loc=ax */
    int16_t distance = dy + dx;
    /* @casm polarity=fallthrough-else */
    if (distance > 1) goto tier1_false;
    distance = 1;
    goto tier1_join;
  tier1_false:;
    /* @casm form=sub-zero */
    distance = 0;
  tier1_join:;
    slot_02 = distance;
    /* @casm polarity=fallthrough-else */
    if (mode == 1) goto done;
    /* @casm polarity=fallthrough-else */
    if (dx >= 2) goto tier3;
    /* @casm polarity=fallthrough-else */
    if (dy >= 2) goto tier3;
    slot_02 |= 1;
  tier3:;
    /* @casm polarity=fallthrough-else */
    if (mode == 2) goto done;
    /* @casm loc=ax */
    int16_t distance_at_tier3 = dy + dx;
    /* @casm polarity=fallthrough-else */
    if (distance_at_tier3 > 2) goto tier3_false;
    distance_at_tier3 = 1;
    /* @casm pad=nop */
    goto tier3_join;
  tier3_false:;
    /* @casm form=sub-zero */
    distance_at_tier3 = 0;
  tier3_join:;
    slot_02 |= distance_at_tier3;
    /* @casm polarity=fallthrough-else */
    if (mode == 3) goto done;
    /* @casm polarity=fallthrough-else */
    if (dx < 2) goto accept;
    /* @casm polarity=fallthrough-else */
    if (dy >= 2) goto done;
  accept:;
    slot_02 |= 1;
  done:;
    return slot_02;
}

/* ── check_bounds_viewport.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x038B0 size=54 locals=result note="Returns 1 if (x,y) within viewport bounds, 0 otherwise." */
int16_t check_bounds_viewport(int16_t x, int16_t y) {
  int16_t result = 1;
  int16_t coordinate = x;
  if (viewport_left > coordinate || viewport_right < coordinate) {
    result = 0;
  }
  coordinate = y;
  if (viewport_top > coordinate || viewport_bottom < coordinate) {
    result = 0;
  }
  return result;
}

/* ── screen_ptr_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x038E6 size=24 locals=4 note="Returns far pointer to screen buffer A at y*stride+base+x." */
uint32_t screen_ptr_a(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t offset = y;
  offset *= (int16_t)map_size_x;
  offset += (int16_t)screen_a_base_offset;
  /* @casm loc=dx */
  uint16_t segment = screen_a_segment;
  offset += x;
  return ((uint32_t)segment << 16) | (uint16_t)offset;
}

/* ── screen_read_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x038FE seg=0x037F size=28 locals=4 note="Reads byte from screen buffer A at y*stride+base+x." */
uint8_t screen_read_a(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t stride_product = (int16_t)map_size_x * y;
  /* @casm loc=bx */
  uint16_t byte_offset = (uint16_t)stride_product;
  byte_offset += screen_a_base_offset;
  dos_set_es(screen_a_segment);
  byte_offset += (uint16_t)x;
  return dos_es_load8(byte_offset);
}

/* ── screen_ptr_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0391A size=24 locals=4 note="Returns far pointer to screen buffer B at y*stride+base+x." */
uint32_t screen_ptr_b(int16_t x, int16_t y) {
  /* @casm loc=ax */
  uint16_t offset = (uint16_t)((int16_t)map_size_x * y);
  offset += screen_b_base_offset;
  /* @casm loc=dx */
  uint16_t segment = screen_b_segment;
  offset += (uint16_t)x;
  /* @casm pad=nop */
  return ((uint32_t)segment << 16) | offset;
}

/* ── screen_read_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03932 seg=0x037F size=28 locals=4 note="Reads byte from screen buffer B at y*stride+base+x." */
uint8_t screen_read_b(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t stride_product = (int16_t)map_size_x * y;
  /* @casm loc=bx */
  uint16_t byte_offset = (uint16_t)stride_product;
  byte_offset += screen_b_base_offset;
  dos_set_es(screen_b_segment);
  byte_offset += (uint16_t)x;
  return dos_es_load8(byte_offset);
}

/* ── set_map_layer_bit.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0394E seg=0x037F size=54 locals="uint8_t far *tile_address" note="Sets or clears a bit in screen buffer B at (x,y)." */
void set_map_layer_bit(int16_t x, int16_t y, int16_t mask, int16_t flag)
#else
int16_t set_map_layer_bit(int16_t x, int16_t y, int16_t mask, int16_t flag)
#endif
{
  /* @casm wide=stack */ uint8_t far *tile_address;
  tile_address = casm_far_ptr_from_u32(screen_ptr_b(x, y));
  if (flag == 0) goto clear_bit;
  {
    /* @casm loc=al */ uint8_t bits = (uint8_t)mask;
    *tile_address |= bits;
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
clear_bit:
  {
    /* @casm loc=al */ uint8_t bits = (uint8_t)~(uint8_t)mask;
    *tile_address &= bits;
    #ifdef __CASM__
    /* @casm pad=nop */ return;
    #else
    /* @casm pad=nop */ return 0;
    #endif
  }
}

/* ── screen_ptr_c.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03984 size=24 locals=4 note="Returns far pointer to screen buffer C at y*stride+base+x." */
uint32_t screen_ptr_c(int16_t x, int16_t y) {
  /* @casm loc=ax */
  uint16_t offset = (uint16_t)((int16_t)map_size_x * y);
  offset += screen_c_base_offset;
  /* @casm loc=dx */
  uint16_t segment = screen_c_segment;
  offset += (uint16_t)x;
  /* @casm pad=nop */
  return ((uint32_t)segment << 16) | offset;
}

/* ── screen_read_c.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0399C size=30 locals=4 note="Reads byte from screen buffer C at y*stride+base+x." */
uint8_t screen_read_c(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t stride_product = y;
  stride_product *= (int16_t)map_size_x;
  /* @casm loc=bx */
  uint16_t offset = (uint16_t)stride_product;
  offset += screen_c_base_offset;
  dos_set_es(screen_c_segment);
  offset += (uint16_t)x;
  /* @casm pad=nop */
  return dos_es_load8(offset);
}

/* ── screen_read_c_nibble.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x039BA seg=0x037F size=18 note="Reads low nibble from screen buffer C via screen_read_c." */
uint8_t screen_read_c_nibble(int16_t x, int16_t y) {
  /* @casm pad=nop */
  return (uint8_t)(screen_read_c(x, y) & 15);
}

/* ── xor_visitor_nibble_lo.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x039CC size=36 locals="uint8_t far *pixel" compact=v2 note="XOR low nibble of screen buffer C at (x,y) with value." */
void xor_visitor_nibble_lo(int16_t x, int16_t y, int16_t value)
#else
int16_t xor_visitor_nibble_lo(int16_t x, int16_t y, int16_t value)
#endif
{
  /* @casm frame=enter */
  /* @casm wide=stack */ uint8_t far *pixel;
  pixel = casm_far_ptr_from_u32(screen_ptr_c(x, y));
  /* @casm loc=al */ uint8_t delta = *pixel;
  delta ^= (uint8_t)value;
  delta &= 0x0f;
  *pixel ^= delta;
#ifndef __CASM__
  return 0;
#endif
}

/* ── read_visitor_nibble_hi.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x039F0 seg=0x037F size=40 locals=result note="Reads high nibble from screen buffer C. Returns -1 if 0xF." */
int8_t read_visitor_nibble_hi(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t value = (uint8_t)screen_read_c(x, y) >> 4;
  int16_t result = value;
  if (value == 15) {
    result = (int16_t)0xFFFF;
  }
  return (int8_t)result;
}

/* ── set_tile_visitor_nibble.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x03A18 seg=0x037F size=120 locals="uint8_t far *pixel" note="Sets high nibble of screen buffer C at (x,y) to nation." */
void set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation)
#else
int16_t set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation)
#endif
{
  /* @casm wide=stack */ uint8_t far *pixel;
  if (nation >= 4) goto update_nibble;
  if (/* @casm form=or */ get_european_at_tile(x, y) < 0) goto update_nibble;

  notify_tile_visitor(0x01CC, nation, x, y);
  notify_tile_event(5);
  (/* @casm order=rtl */ tile_visitor_event_position_words(0xffac, 1, 0x002d, (int32_t)y, (int32_t)x));
update_nibble:
  pixel = casm_far_ptr_from_u32(screen_ptr_c(x, y));
  {
    /* @casm loc=al */ uint8_t visitor = *pixel;
    visitor &= 15;
    /* @casm loc=cl */ uint8_t high_nibble = (uint8_t)nation;
    high_nibble <<= 4;
    visitor |= high_nibble;
    /* @casm seg=reuse */ *pixel = visitor;
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── find_colony_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03A90 seg=0x037F size=64 locals=result note="Returns visitor low nibble if in-bounds land; -1 otherwise." */
int16_t find_colony_at_tile(int16_t x, int16_t y) {
  int16_t result = (int16_t)0xFFFF;
  /* @casm form=or */
  if (check_bounds_2d(x, y) != 0) {
    /* @casm form=or */
    if (check_tile_is_ocean(x, y) == 0) {
      uint8_t visitor = (uint8_t)screen_read_c_nibble(x, y);
      /* @casm loc=ax */
      uint16_t extended = visitor;
      result = extended;
    }
  }
  return result;
}

/* ── screen_ptr_d.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03AD0 seg=0x037F size=24 locals=4 note="Returns far pointer to screen buffer D at y*stride+base+x." */
uint32_t screen_ptr_d(int16_t x, int16_t y) {
  /* @casm loc=ax */
  uint16_t offset = (uint16_t)((int16_t)map_size_x * y);
  offset += screen_d_base_offset;
  /* @casm loc=dx */
  uint16_t segment = screen_d_segment;
  offset += (uint16_t)x;
  /* @casm pad=nop */
  return ((uint32_t)segment << 16) | offset;
}

/* ── screen_read_d.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03AE8 seg=0x037F size=28 locals=4 note="Reads byte from screen buffer D at y*stride+base+x." */
uint8_t screen_read_d(int16_t x, int16_t y) {
  /* @casm loc=ax */
  int16_t stride_product = (int16_t)map_size_x * y;
  /* @casm loc=bx */
  uint16_t byte_offset = (uint16_t)stride_product;
  byte_offset += screen_d_base_offset;
  dos_set_es(screen_d_segment);
  byte_offset += (uint16_t)x;
  return dos_es_load8(byte_offset);
}

/* ── get_colony_owner_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03B04 seg=0x037F size=68 locals=result note="Returns European player index at tile, or -1 if none." */
int16_t get_colony_owner_at_tile(int16_t x, int16_t y) {
  int16_t result = (int16_t)0xFFFF;
  /* @casm form=or */
  if (check_bounds_2d(x, y) == 0) {
    /* @casm pad=nop */
    return (int16_t)0xFFFF;
  }
  if (((uint8_t)screen_read_b(x, y) & 1) != 0) {

    /* @casm loc=ax */
    int16_t visitor = (int8_t)read_visitor_nibble_hi(x, y);
    result = visitor;
  }
  return result;
}

/* ── get_indian_nation_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03B48 seg=0x037F size=58 locals=result note="Returns Indian nation index (0-3) at tile, or -1 if none." */
int16_t get_indian_nation_at_tile(int16_t x, int16_t y) {
  int16_t result = (int16_t)0xFFFF;
  if (((uint8_t)screen_read_b(x, y) & 2) != 0) {
    /* @casm loc=ax */
    int16_t nation = (int8_t)read_visitor_nibble_hi(x, y);
    result = nation;
    if (nation >= 4) {
      result = (int16_t)0xFFFF;
    }
  }
  return result;
}

/* ── get_european_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03B82 seg=0x037F size=82 locals=result returns=result note="Returns visitor indices 4-14, or -1; legacy name." */
int16_t get_european_at_tile(int16_t x, int16_t y) {
  int16_t result = (int16_t)0xFFFF;
  /* @casm form=or */
  if (check_bounds_2d(x, y) == 0) {
    /* @casm pad=nop */
    return (int16_t)0xFFFF;
  }
  if (((uint8_t)screen_read_b(x, y) & 2) != 0) {
    /* @casm loc=ax */
    int16_t visitor = (int8_t)read_visitor_nibble_hi(x, y);
    result = visitor;
    if (visitor < 4) {
      result = (int16_t)0xFFFF;
    }
  }
  /* @casm pad=nop */
  return result;
}

/* ── get_tribe_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03BD4 seg=0x037F size=68 locals=result note="Returns tribe index at tile, or -1 if none." */
int16_t get_tribe_at_tile(int16_t x, int16_t y) {
  int16_t result = (int16_t)0xFFFF;
  /* @casm form=or */
  if (check_bounds_2d(x, y) == 0) {
    /* @casm pad=nop */
    return (int16_t)0xFFFF;
  }
  if (((uint8_t)screen_read_b(x, y) & 2) != 0) {

    /* @casm loc=ax */
    int16_t visitor = (int8_t)read_visitor_nibble_hi(x, y);
    result = visitor;
  }
  return result;
}

/* ── check_tile_has_tribe.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03C18 size=34 locals=2 note="Returns tribe or colony owner index at tile, or -1." */
int16_t check_tile_has_tribe(int16_t x, int16_t y) {
  int16_t owner = get_tribe_at_tile(x, y);
  /* @casm form=or */
  if (owner < 0) {
    owner = get_colony_owner_at_tile(x, y);
  }
  /* @casm pad=nop */
  return owner;
}

/* ── get_nation_diplomacy_target.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03C3A size=102 save-regs=si locals="local_1, result" note="Returns diplomacy target nation at tile, or -1." */
int16_t get_nation_diplomacy_target(int16_t x, int16_t y, int16_t nation) {
  /* @casm loc=stack */ int16_t result;
  result = -1;
  if (/* @casm form=or */ check_bounds_2d(x, y) != 0) goto bounds_ok;
  /* @casm pad=nop */
  return -1;
bounds_ok:
  if (((uint8_t)screen_read_b(x, y) & 0x48) == 0) goto finish;
  /* @casm loc=ax */
  int16_t visitor = (int8_t)read_visitor_nibble_hi(x, y);
  if (/* @casm form=or */ visitor < 0) goto finish;
  if (visitor >= 4) goto finish;
  if (visitor == nation) goto finish;
  /* @casm loc=si */ int16_t target_visitor = visitor;
  /* @casm loc=bx form=imul */ int16_t nation_offset = nation * 316;
  if ((colony_flag_byte_get_low_table[nation_offset + target_visitor] & 0x40) == 0) goto finish;
  result = visitor;
finish:
  return result;
}

/* ── get_tile_resource_type.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03CA0 seg=0x037F size=232 locals="terrain_class, scratch1, result, terrain, scratch2" returns=ax note="Returns resource type at tile or -1 if none." */
int16_t get_tile_resource_type(int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t terrain_class;
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=stack */ int16_t terrain;
    result = RESOURCE_NONE;
    /* @casm branch=near polarity=fallthrough-else */
    if (resource_seed == 0) goto done;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ get_european_at_tile(x, y) >= 0) goto done;
    /* @casm loc=al */
    uint8_t raw = screen_read_a(x, y);
    /* @casm loc=ax form=sub-zero */
    int16_t extended = raw;
    terrain = extended;
    terrain &= 63;
    /* @casm polarity=fallthrough-else */
    if (terrain < 8) goto second_range;
    /* @casm polarity=fallthrough-else */
    if (terrain < 16) goto in_range;
  second_range:;
    /* @casm polarity=fallthrough-else */
    if (terrain < 16) goto out_of_range;
    /* @casm polarity=fallthrough-else */
    if (terrain >= 24) goto out_of_range;
  in_range:;
    terrain_class = 1;
    goto hash_position;
  out_of_range:;
    terrain_class = 0;
  hash_position:;
    /* @casm loc=ax */
    int16_t local_position = (uint8_t)x & 3;
    local_position <<= 2;
    /* @casm loc=cl */
    uint8_t y_low = (uint8_t)y;
    /* @casm loc=cx */
    int16_t hash = y_low & 3;
    local_position += hash;
    hash = y;
    hash >>= 2;
    /* @casm form=shift-add */
    hash *= 3;
    /* @casm loc=dx */
    int16_t contribution = x;
    contribution >>= 2;
    /* @casm loc=cl */
    uint8_t low_hash = (uint8_t)hash;
    low_hash += (uint8_t)contribution;
    low_hash -= (uint8_t)terrain_class;
    low_hash += (uint8_t)resource_seed;
    /* @casm loc=cx */
    int16_t masked_hash = (uint8_t)low_hash & 15;
    /* @casm polarity=fallthrough-else */
    if (masked_hash == local_position) goto resource;
    masked_hash ^= 10;
    /* @casm polarity=fallthrough-else */
    if (masked_hash != local_position) goto done;
  resource:;
    /* @casm loc=ax */
    int16_t found = terrain_resource_table[get_terrain_type_ex(x, y)];
    result = found;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ found != RESOURCE_TABLE_FALLBACK) goto check_mask;
    result = RESOURCE_ORE_SILVER;
  check_mask:;
    /* @casm polarity=fallthrough-else */
    if (((uint8_t)screen_read_b(x, y) & 4) == 0) goto done;
    /* @casm polarity=fallthrough-else */
    if (result != RESOURCE_SILVER) goto no_resource;
    result = RESOURCE_DEPLETED;
    return result;
  no_resource:;
    result = RESOURCE_NONE;
  done:;
    return result;
}

/* ── check_tile_has_rumor.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03D88 seg=0x037F size=124 locals="result, scratch1, scratch2, scratch3" note="Returns 1 if tile has rumor marker, 0 otherwise." */
int16_t check_tile_has_rumor(int16_t x, int16_t y) {
  int16_t result = 0;
  do {
  if (resource_seed == 0) break;
  {
    /* @casm loc=ax */
    int16_t terrain_type = get_terrain_type_ex(x, y);
    if (terrain_type == 25 || terrain_type == 26 || terrain_type == 24) break;
  }
  {
    /* @casm loc=ax */
    int16_t visitor = (int8_t)read_visitor_nibble_hi(x, y);
    /* @casm form=or */
    if (visitor >= 0) break;
  }
  {
    /* @casm loc=ax */
    int16_t row_in_block = y & 3;
    /* @casm loc=cx */
    int16_t hash = y;
    hash >>= 2;
    /* @casm form=imul */
    hash *= 19;
    /* @casm loc=dx */
    int16_t contribution = x;
    contribution >>= 2;
    /* @casm form=imul */
    contribution *= 17;

    hash += contribution;

    hash += resource_seed;

    hash += 8;

    hash &= 31;

    contribution = (uint8_t)x & 3;
    contribution <<= 2;

    hash -= contribution;
    if (hash == row_in_block) {
      result = 1;
    }
  }
  } while (0);
  return result;
}

/* ── normalize_direction_angle.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03E04 size=74 note="Normalizes direction angle based on game mode [0x018E]." */
uint8_t normalize_direction_angle(int16_t angle) {
    /* @casm loc=al */
    uint8_t masked = (uint8_t)angle & 31;
    /* @casm loc=ax form=sub-zero */
    int16_t extended = masked;
    angle = extended;
    /* @casm switch=dec-chain branch=short */
    switch (terrain_display_mode) {
      case 2:
        /* @casm polarity=fallthrough-else */
        if (angle >= 24) goto done;
        /* @casm polarity=fallthrough-else */
        if (angle < 8) goto done;
        {
          /* @casm loc=ax */
          int16_t reduced = (uint8_t)angle & 7;
          reduced |= 8;
          angle = reduced;
        }
        return (uint8_t)angle;
      case 3:
        /* @casm polarity=fallthrough-else */
        if (angle >= 24) goto done;
        /* @casm form=imm8 */
        angle &= 7;
        /* @casm pad=nop */
        return (uint8_t)angle;
    }
  done:;
    return (uint8_t)angle;
}

/* ── decode_packed_byte.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03E4E size=44 */
uint16_t decode_packed_byte(int16_t value) {
  /* @casm loc=bx */ uint16_t packed = (uint16_t)value;
  /* @casm loc=dx init=uninit */ uint16_t decoded;
  if (((uint8_t)packed & 0x20) == 0) goto low_bits;
  {
    /* @casm loc=ax */ uint16_t bit = ((uint16_t)(uint8_t)packed & 0x80);
    decoded = (uint16_t)(-(int16_t)(bit < 1));
    decoded &= 1;
    decoded += 27;
    /* @casm pad=nop */
    return decoded;
  }
low_bits:
  decoded = packed;
  {
    /* @casm loc=dl */ uint8_t low = (uint8_t)decoded;
    low &= 0x1F;
    decoded = low;
  }
  /* @casm pad=nop */
  return decoded;
}

/* ── get_terrain_type_ex.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03E7A seg=0x03E4 size=58 save-regs=di,si */
int16_t get_terrain_type_ex(int16_t x, int16_t y) {
  /* @casm loc=di */
  int16_t row = y;
  /* @casm loc=si */
  int16_t terrain = 25;
  /* @casm form=or */
  if (check_bounds_2d(x, row) != 0) {
    terrain = decode_packed_byte((uint8_t)screen_read_a(x, row));
  }
  /* @casm pad=nop */
  return terrain;
}

/* ── check_tile_is_ocean.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03EB4 seg=0x03E4 size=46 save-regs=si returns=ax note="Returns 1 if terrain is ocean (type 25 or 26), 0 otherwise." */
int16_t check_tile_is_ocean(int16_t x, int16_t y) {
  /* @casm loc=al */
  uint8_t raw = (uint8_t)screen_read_a(x, y);
  /* @casm loc=ax form=sub-zero */
  uint16_t extended = raw;
  extended &= 31;
  /* @casm loc=si */
  int16_t terrain_type = extended;
  if (terrain_type != 25 && terrain_type != 26) {
    /* @casm form=sub-zero pad=nop */
    return 0;
  }
  return 1;
}

/* ── check_direction_in_range.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03EE2 size=56 save-regs=si note="Returns 1 if terrain type is in range [8,24), 0 otherwise." */
int16_t check_direction_in_range(int16_t x, int16_t y) {
  /* @casm loc=al */
  uint8_t raw = (uint8_t)screen_read_a(x, y);
  /* @casm loc=ax form=sub-zero */
  uint16_t extended = raw;
  extended &= 31;
  /* @casm loc=si */
  int16_t terrain_type = extended;
  if ((terrain_type >= 8 && terrain_type < 16) || (terrain_type >= 16 && terrain_type < 24)) {
    return 1;
  }
  /* @casm form=sub-zero pad=nop */
  return 0;
}

/* ── set_tile_flag_and_assign_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x03F1A seg=0x03F1 size=156 cc=near-callee reg-args=ax,dx,bx spill-args=nation save-regs=di,si locals=unit note="Sets tile flag and assigns unit; ax=col, dx=row, bx=nation input." */
void set_tile_flag_and_assign_unit(int16_t col, int16_t row, int16_t nation, int16_t flag) {
  /* @casm loc=stack */ int16_t unit;
  /* @casm loc=di */ int16_t y = row;
  /* @casm loc=si */ int16_t x = col;
  {
    /* @casm wide=dx:ax */ uint32_t raw_ptr = (/* @casm form=far */ screen_ptr_d(x, y));
    dos_set_es((uint16_t)(raw_ptr >> 16));
    /* @casm loc=bx */ uint16_t off = (uint16_t)raw_ptr;
    /* @casm loc=cl */ uint8_t shift = (uint8_t)nation;
    shift += 4;
    /* @casm loc=al */ uint8_t bit = (uint8_t)(1 << shift);
    dos_es_store8(off, (uint8_t)(dos_es_load8(off) | bit));
  }
  if (/* @casm form=or */ (int8_t)(/* @casm form=far */ read_visitor_nibble_hi(x, y)) < 0) {
    if (/* @casm form=or */ (/* @casm form=far */ check_tile_has_rumor(x, y)) == 0) {
      (/* @casm form=far */ set_tile_visitor_nibble(x, y, nation));
    }
  }
  {
    /* @casm loc=ax */ int16_t found_unit = (/* @casm form=far */ find_or_report_unit_at_tile(x, y));
    unit = found_unit;
    if (
#ifndef __CASM__
        found_unit >= 0 &&
#endif
        (flag == 0 ||
        ((uint8_t)((/* @casm form=imul loc=bx */ Unit[found_unit]).owner & 15)) < 4)) {
      (/* @casm form=far */ set_chain_field1_hi(unit, nation));
    }
  }
  {
    /* @casm loc=ax */ int16_t colony = (/* @casm form=far */ find_colony_at_coords_validated(x, y));
    if (/* @casm form=or */ colony >= 0) {
      (/* @casm form=far */ reveal_tile_inner_189B8(colony, nation));
    }
  }
  return;
}

/* ── set_colony_visibility_area.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x03FB6 size=178 save-regs=di,si locals="column, center_y, center_x, bottom, scratch" note="Sets visibility map bits around colony in 11x11 area." */
void set_colony_visibility_area(int16_t colony_idx, int16_t nation)
#else
int16_t set_colony_visibility_area(int16_t colony_idx, int16_t nation)
#endif
{
  /* @casm loc=stack */ int16_t column;
  /* @casm loc=stack */ int16_t center_y;
  /* @casm loc=stack */ int16_t center_x;
  /* @casm loc=stack */ int16_t bottom;
  /* @casm loc=si */ int16_t cursor = colony_idx;
  /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)cursor * 202;
  /* @casm loc=ax */ int16_t left = (int16_t)vis_colony_x_bytes[coff];
  center_x = left;
  /* @casm loc=cx */ int16_t cy = (int16_t)vis_colony_y_bytes[coff];
  /* @casm loc=di */ int16_t row_context = cy;
  cy = left;
  /* @casm form=imm16 */ left -= 5;
  column = left;
  /* @casm form=imm8 */ cy += 5;
  if (left > cy) goto done;
  {
    /* @casm loc=ax form=lea */ int16_t bot = row_context + 5;
    bottom = bot;
  }
  center_y = row_context;
outer_loop:
  cursor = center_y;
  /* @casm form=imm8 */ cursor -= 5;
  if (cursor > bottom) goto next_col;
  row_context = nation;
inner_loop:
  if (/* @casm form=or */ (/* @casm form=far */ check_bounds_2d(column, cursor)) != 0) {
    {
      /* @casm wide=dx:ax */ uint32_t ptr = (/* @casm form=far */ screen_ptr_d(column, cursor));
      dos_set_es((uint16_t)(ptr >> 16));
      /* @casm loc=bx */ uint16_t off = (uint16_t)ptr;
      /* @casm loc=cx form=lea */ int16_t shift = row_context + 4;
      /* @casm loc=al */ uint8_t mask = (uint8_t)(1 << shift);
      dos_es_store8(off, dos_es_load8(off) | mask);
    }
    {
      /* @casm loc=ax */ int16_t found = (/* @casm form=far */ find_colony_at_coords_validated(column, cursor));
      colony_idx = found;
      if (/* @casm form=or */ found >= 0) {
        /* @casm loc=bx form=imul */ uint16_t foff = (uint16_t)found * 202;
        foff += (uint16_t)row_context;
        if (vis_colony_known_pop[foff] == 0) {
          vis_colony_known_pop[foff] = 1;
          vis_colony_known_fort[foff] = 0;
        }
      }
    }
  }
  /* @casm form=inc */ ++cursor;
  if (/* @casm form=dir-rm */ bottom >= cursor) goto inner_loop;
next_col:
  {
    /* @casm loc=ax */ int16_t right = center_x;
    /* @casm form=imm16 */ right += 5;
    /* @casm form=inc */ ++column;
    if (right >= column) goto outer_loop;
  }
done:
  #ifdef __CASM__
  /* @casm pad=nop2 */ return;
  #else
  /* @casm pad=nop2 */ return 0;
  #endif
}

/* ── explore_tiles_around_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04068 seg=0x03F1 size=348 cc=near-callee reg-args=ax,dx,bx spill-args=nation,center_row,center_col save-regs=di,si locals="tile_col, scratch04, scratch06, row_delta, is_extended, center_colony" reg-locals=column_cursor=si,row_cursor=di note="Scan a tile square and reveal eligible tiles; extended scope depends on terrain and territory." */
void explore_tiles_around_unit(int16_t center_col, int16_t center_row, int16_t nation, int16_t center_is_ocean, int16_t radius) {
  /* @casm loc=stack */ int16_t tile_col;
  /* @casm loc=stack */ int16_t row_delta;
  /* @casm loc=stack */ int16_t is_extended;
  /* @casm loc=stack */ int16_t center_colony;
  /* @casm loc=si */ int16_t column_cursor;
  /* @casm loc=di */ int16_t row_cursor;
    column_cursor = center_col;
    row_cursor = center_row;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ check_bounds_2d(column_cursor, row_cursor) == 0) goto done;
    /* @casm branch=near polarity=fallthrough-else */
    if (nation >= 4) goto done;
    center_colony = find_colony_at_tile(column_cursor, row_cursor);
    /* @casm loc=ax form=neg */
    int16_t starting_row = -radius;
    row_delta = starting_row;
    /* @casm branch=near polarity=fallthrough-else */
    if (starting_row > radius) goto done;
    center_col = column_cursor;
    center_row = row_cursor;
    /* @casm loc=bx */
    int16_t radius_limit = radius;
    /* @casm loc=dx */
    int16_t axis_delta;
  outer_start:;
    /* @casm loc=ax form=neg */
    int16_t negative_radius = -radius_limit;
    axis_delta = negative_radius;
    /* @casm branch=near polarity=fallthrough-else */
    if (negative_radius > radius_limit) goto outer_increment;
    /* @casm loc=ax */
    int16_t next_row = center_row + row_delta;
    column_cursor = axis_delta;
    row_cursor = next_row;
  inner_start:;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d((tile_col = center_col + column_cursor), center_row + row_delta)) == 0)
      goto next_column;
    /* @casm polarity=fallthrough-else */
    if (row_delta <= 0) goto negative_row;
    axis_delta = row_delta;
    goto row_magnitude;
  negative_row:;
    /* @casm form=not-inc */
    axis_delta = -row_delta;
  row_magnitude:;
    /* @casm polarity=fallthrough-else */
    if (axis_delta > 1) goto extended;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ column_cursor <= 0) goto negative_col;
    axis_delta = column_cursor;
    /* @casm pad=nop */
    goto col_magnitude;
  negative_col:;
    /* @casm form=not-inc */
    axis_delta = -column_cursor;
  col_magnitude:;
    /* @casm polarity=fallthrough-else */
    if (axis_delta > 1) goto extended;
    is_extended = 0;
    /* @casm pad=nop */
    goto classify;
  extended:;
    is_extended = 1;
  classify:;
    /* @casm polarity=fallthrough-else */
    if (is_extended == 0) goto adjacent;
    /* @casm loc=ax */
    int16_t ocean = check_tile_is_ocean(tile_col, row_cursor);
    /* @casm polarity=fallthrough-else */
    if (ocean != center_is_ocean) goto next_column;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ ocean != 0) goto mark_tile;
    /* @casm polarity=fallthrough-else */
    if (find_colony_at_tile(tile_col, row_cursor) == center_colony) goto mark_tile;
    /* @casm pad=nop */
    goto next_column;
  adjacent:;
    /* @casm polarity=fallthrough-else */
    if (ocean_event_flag != 0) goto mark_tile;
    /* @casm polarity=fallthrough-else */
    if (nation >= 4) goto mark_tile;
    /* @casm polarity=fallthrough-else */
    if ((/* @casm form=imul loc=bx */ Player[nation]).control != 0) goto mark_tile;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ check_tile_is_ocean(tile_col, row_cursor) == 0) goto mark_tile;
    /* @casm polarity=fallthrough-else */
    if (((uint8_t)screen_read_b(tile_col, row_cursor) & 0x20) == 0) goto mark_tile;
    ocean_event_flag = 1;
    dispatch_flag_action(6);
  mark_tile:;
    set_tile_flag_and_assign_unit(tile_col, row_cursor, nation, is_extended);
  next_column:;
    /* @casm form=inc */
    ++column_cursor;
    /* @casm branch=near polarity=fallthrough-else */
    if (column_cursor <= radius) goto inner_start;
    radius_limit = radius;
  outer_increment:;
    /* @casm form=inc */
    ++row_delta;
    /* @casm branch=near polarity=fallthrough-else */
    if (row_delta <= radius_limit) goto outer_start;
  done:;
    /* @casm pad=nop */
    return;
}

/* ── explore_unit_visibility.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x041C4 size=68 reg-args=ax,dx save-regs="di, si" locals=offset_slot note="Explores visibility around unit. ax=unit_idx." */
void explore_unit_visibility(int16_t unit_idx, int16_t radius)
#else
static void seg001_explore_unit_visibility_impl(int16_t unit_idx, int16_t radius)
#endif
{
  /* @casm loc=stack */ int16_t offset_slot;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=di init=uninit */ int16_t ship;
  /* @casm loc=bx form=imul */ uint16_t record_offset = (uint16_t)unit * 28;
  offset_slot = (int16_t)record_offset;
  if (visibility_unit_types[record_offset] < 13) goto not_ship;
  if (visibility_unit_types[record_offset] > 18) goto not_ship;
  ship = 1;
  /* @casm branch=short pad=nop */ goto do_explore;
not_ship:
  /* @casm form=sub-zero */ ship = 0;
do_explore:
  {
    /* @casm loc=ax */ uint16_t col = recall_unit_x_bytes[record_offset];
    /* @casm loc=bl */ uint8_t owner_byte = damage_unit_owner[record_offset];
    /* @casm loc=bx */ uint16_t owner = (uint16_t)owner_byte & 15;
    /* @casm loc=si */ uint16_t saved_off = (uint16_t)offset_slot;
    /* @casm loc=dx */ uint16_t row = recall_unit_y_bytes[saved_off];
    explore_tiles_around_unit((int16_t)col, (int16_t)row, (int16_t)owner, ship, radius);
  }
  /* @casm pad=nop */
  return;
}
#ifndef __CASM__
int16_t explore_unit_visibility(void) {
  seg001_explore_unit_visibility_impl(seg001_reg_ax, seg001_reg_dx);
  return 0;
}
#endif

/* ── calc_unit_explore_and_reveal.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04208 seg=0x03F1 size=106 reg-args=ax save-regs="di, si" locals="uint16_t saved_offset" note="Calculates explore radius and reveals tiles. ax=unit_idx." */
void calc_unit_explore_and_reveal(int16_t unit_idx)
#else
int16_t calc_unit_explore_and_reveal(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ uint16_t saved_offset;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=di */ int16_t radius = 1;
  /* @casm loc=bx form=imul */ uint16_t record_offset = (uint16_t)unit * 28;
  saved_offset = record_offset;
  if (explore_unit_type_bytes[record_offset] == 15 ||
      explore_unit_type_bytes[record_offset] == 16 ||
      explore_unit_type_bytes[record_offset] == 17) {
    radius = 2;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_nation_bit_flag(/* @casm form=imm16 */ ((uint16_t)explore_unit_owner_bytes[record_offset] & 15), 7)) != 0) {
    record_offset = saved_offset;
    if (explore_unit_type_bytes[record_offset] < 13 ||
        explore_unit_type_bytes[record_offset] > 18) {
      radius = 2;
    }
  }
  record_offset = saved_offset;
  if (explore_unit_type_bytes[record_offset] == 5) {
    /* @casm form=inc */ ++radius;
  }
  reveal_unit_with_radius(unit, radius);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── find_unit_chain_tail_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04272 size=36 reg-args=ax save-regs=si no-prologue */
int16_t find_unit_chain_tail_a(int16_t next) {
  /* @casm loc=bx */
  int16_t unit = next;
  /* @casm form=or */
  if (unit >= 0) {
    next = Unit[unit].next_unit_idx;
    /* @casm form=or */
    if (next >= 0) {
      do {
        unit = next;
        next = Unit[unit].next_unit_idx;
      } while (/* @casm form=or */ (next >= 0));
    }
  }
  /* @casm pad=nop */
  return unit;
}

/* ── find_unit_chain_tail_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04296 size=36 reg-args=ax save-regs=si no-prologue */
int16_t find_unit_chain_tail_b(int16_t next) {
  /* @casm loc=bx */
  int16_t unit = next;
  /* @casm form=or */
  if (unit >= 0) {
    next = Unit[unit].prev_unit_idx;
    /* @casm form=or */
    if (next >= 0) {
      do {
        unit = next;
        next = Unit[unit].prev_unit_idx;
      } while (/* @casm form=or */ (next >= 0));
    }
  }
  /* @casm pad=nop */
  return unit;
}

/* ── get_unit_next_link.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x042BA seg=0x0427 size=18 reg-args=ax save-regs=si no-prologue */
int16_t get_unit_next_link(int16_t input) {
  /* @casm loc=bx */
  int16_t unit = input;
  if (/* @casm form=or */ unit >= 0) {
          unit = (/* @casm form=imul loc=si */ Unit[unit]).prev_unit_idx;
  }
  return unit;
}

/* ── find_or_report_unit_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x042CC seg=0x0427 size=210 reg-args="ax, dx" spill-args="y, x" save-regs=di,si locals="scratch, result, in_bounds" note="Finds unit at tile or reports error. ax=col, dx=row." */
int16_t find_or_report_unit_at_tile(int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=stack */ int16_t in_bounds;
  /* @casm loc=di */ int16_t tile_y = y;
  /* @casm loc=si */ int16_t tile_x = x;
  result = -1;
  {
    /* @casm loc=ax */ int16_t bounds = (/* @casm form=far */ check_bounds_2d(tile_x, tile_y));
    in_bounds = bounds;
    /* @casm polarity=fallthrough-then */
    if ((/* @casm form=or */ bounds != 0) &&
        (/* @casm form=or */ (/* @casm form=far */ get_colony_owner_at_tile(tile_x, tile_y)) < 0)) {
      tile_y = result;
      /* @casm pad=nop */
      return tile_y;
    }
  }
  y = tile_y;
  {
    /* @casm loc=cx form=sub-zero */ int16_t idx = 0;
    /* @casm loc=dx */ uint8_t *base_ptr = recall_unit_x_bytes;
    x = tile_x;
    {
      /* @casm loc=si */ uint8_t *scan_ptr = base_ptr;
      /* @casm loc=dx */ int16_t target_x_word = x;
      /* @casm loc=dl */ uint8_t target_x = (uint8_t)target_x_word;
      /* @casm loc=di */ int16_t found = result;
scan_limit:
      if ((int16_t)unit_count <= idx) goto scan_done;
      /* @casm form=dir-rm */ if (scan_ptr[0] == target_x) {
        /* @casm loc=al */ uint8_t target_y = (uint8_t)y;
        /* @casm form=dir-rm */ if (scan_ptr[1] == target_y) {
          found = idx;
        }
      }
      scan_ptr += 28;
      /* @casm form=inc */ ++idx;
      if (/* @casm form=or */ found < 0) goto scan_limit;
scan_done:
      tile_y = found;
    }
  }
  tile_x = x;
  tile_y = find_unit_list_tail(tile_y);
  if ((/* @casm form=or */ tile_y < 0) && in_bounds != 0) {
    (/* @casm form=far */ report_tile_coordinate(0, (int32_t)tile_x));
    (/* @casm form=far */ report_tile_coordinate(1, (int32_t)y));
    {
      /* @casm loc=ax */ int16_t owner = (/* @casm form=far */ get_colony_owner_at_tile(tile_x, y));
      /* @casm loc=ax */ int16_t owner_val = (/* @casm form=far */ get_type_value_b_cached(owner));
      (/* @casm form=far */ report_tile_owner_value(0, owner_val));
    }
    {
      /* @casm loc=bx form=lea */ uint8_t *title = missing_unit_title_str;
      /* @casm loc=ax form=lea */ uint8_t *key = missing_unit_key_str;
      /* @casm loc=dx form=sub-zero */ int16_t flags = 0;
      report_missing_unit_dialog(key, flags, title);
    }
  }
  return tile_y;
}

/* ── find_nth_unit_in_chain.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0439E size=54 reg-args="ax, dx" spill-args=target save-regs="di, si" locals=counter note="Returns Nth unit in chain. AX=start, DX=N (saved at [bp-0x04])." */
int16_t find_nth_unit_in_chain(int16_t start, int16_t target) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t counter;
  /* @casm loc=si */ int16_t unit;
  /* @casm loc=di */ int16_t result;
  /* @casm loc=ax */ int16_t target_value;
  result = -1;
  counter = result;
  unit = find_unit_list_tail(start);
visit_unit:
  if (/* @casm form=or */ unit < 0) goto finish;
  target_value = target;
  /* @casm form=inc */ ++counter;
  if (/* @casm form=dir-rm */ counter != target_value) goto advance;
  result = unit;
advance:
  unit = get_unit_prev_idx(unit);
  if (/* @casm form=or */ result < 0) goto visit_unit;
finish:
  return result;
}

/* ── count_units_in_linked_list.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x043D4 size=28 reg-args=ax save-regs="di, si" no-prologue */
int16_t count_units_in_linked_list(int16_t input) {
  /* @casm loc=bx */
  int16_t unit = input;
  /* @casm loc=di */
  int16_t count = -1;
  if (/* @casm form=or */ unit >= 0) {
    do {
      /* @casm form=inc */
      ++count;
              unit = (/* @casm form=imul loc=si */ Unit[unit]).next_unit_idx;
    } while (/* @casm form=or */ unit >= 0);
  }
  return count;
}

/* ── find_nth_cargo_unit_in_chain.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x043F0 size=92 reg-args="ax, dx" spill-args=target save-regs="di, si" locals="counter, result_slot" reg-locals="unit=si, result=di" note="Returns Nth cargo unit in chain. AX=start, DX=target_count (saved at [bp-0x06])." */
int16_t find_nth_cargo_unit_in_chain(int16_t start, int16_t target) {
  /* @casm loc=stack */ int16_t counter;
  /* @casm loc=stack */ int16_t result_slot;
  /* @casm loc=cx */ int16_t preserved_start = start;
  /* @casm loc=ax */ int16_t sentinel = -1;
  counter = sentinel;
  result_slot = sentinel;
  /* @casm loc=si */ int16_t unit_index = find_unit_list_tail(preserved_start);
  /* @casm loc=di */ int16_t cargo_result = result_slot;
  do {
    if (/* @casm form=or */ unit_index < 0) break;
    /* @casm loc=bl */ uint8_t type_byte = (/* @casm form=imul loc=bx */ Unit[unit_index]).type;
    /* @casm loc=bx */ int16_t unit_type = type_byte;
    if ((/* @casm form=shift-add loc=bx */ UnitTypeProps[unit_type]).cargo_capacity == 0) {
      /* @casm loc=ax */ int16_t target_value = target;
      /* @casm form=inc */ ++counter;
      if (counter == target_value) cargo_result = unit_index;
    }
    unit_index = get_unit_prev_idx(unit_index);
  } while (/* @casm form=or */ cargo_result < 0);
  return cargo_result;
}

/* ── count_units_in_chain.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0444C size=40 save-regs="di, si" note="Counts units in a chain starting from chain_head." */
int16_t count_units_in_chain(int16_t chain_head) {
  /* @casm loc=si */ int16_t unit = chain_head;
  /* @casm loc=di form=sub-zero */ int16_t count = 0;
  /* @casm loc=ax */ int16_t link = find_unit_list_tail(unit);
  unit = link;
  if (/* @casm form=or */ unit < 0) goto done;
  do {
    /* @casm form=inc */ ++count;
    link = get_unit_prev_idx(link);
    unit = link;
  } while (/* @casm form=or */ unit >= 0);
done:
  /* @casm pad=nop */
  return count;
}

/* ── count_units_of_type_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04474 size=54 save-regs="di, si" note="Counts units of specific type in chain." */
int16_t count_units_of_type_at_tile(int16_t chain_head, int16_t unit_type) {
  /* @casm frame=bp save=di,si */
  /* @casm loc=si */ int16_t unit = chain_head;
  /* @casm loc=di form=sub-zero */ int16_t count = 0;
  /* @casm loc=al */ uint8_t requested;
  unit = find_unit_list_tail(unit);
  if (/* @casm form=or */ unit < 0) goto done;
scan:
  requested = (uint8_t)unit_type;
  if (/* @casm form=dir-rm */ (/* @casm form=imul */ Unit[unit]).type != requested) goto advance;
  /* @casm form=inc */ ++count;
advance:
  unit = get_unit_prev_idx(unit);
  if (/* @casm form=or */ unit >= 0) goto scan;
done:
  /* @casm pad=nop */ return count;
}

/* ── unlink_unit_from_chain.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x044AA size=144 reg-args=ax save-regs="di, si" locals=record_slot note="Unlinks unit from chain. ax=unit_idx." */
void unlink_unit_from_chain(int16_t unit_idx)
#else
static void seg001_unlink_unit_from_chain_impl(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t record_slot;
  /* @casm loc=si */ int16_t unit_index = unit_idx;
  /* @casm loc=bx form=sub-zero */ int16_t has_neighbor = 0;
  /* @casm loc=di form=cache-index */ uint16_t record_offset = (uint16_t)unit_index * 28;
  record_slot = (int16_t)record_offset;
  /* @casm form=dir-rm */ if (((struct Unit *)(recall_unit_x_bytes + record_offset))->next_unit_idx >= has_neighbor) {
    /* @casm loc=bx */ uint16_t uoff = record_offset;
    /* @casm loc=ax */ int16_t prev_idx = ((struct Unit *)(recall_unit_x_bytes + uoff))->prev_unit_idx;
    /* @casm loc=bx form=imul */ uint16_t next_off = (uint16_t)((struct Unit *)(recall_unit_x_bytes + uoff))->next_unit_idx * 28;
    ((struct Unit *)(recall_unit_x_bytes + next_off))->prev_unit_idx = prev_idx;
    has_neighbor = 1;
  }
  record_offset = (uint16_t)record_slot;
  if (((struct Unit *)(recall_unit_x_bytes + record_offset))->prev_unit_idx >= 0) {
    /* @casm loc=bx */ uint16_t uoff = record_offset;
    /* @casm loc=ax */ int16_t next_idx = ((struct Unit *)(recall_unit_x_bytes + uoff))->next_unit_idx;
    /* @casm loc=bx form=imul */ uint16_t prev_off = (uint16_t)((struct Unit *)(recall_unit_x_bytes + uoff))->prev_unit_idx * 28;
    ((struct Unit *)(recall_unit_x_bytes + prev_off))->next_unit_idx = next_idx;
    has_neighbor = 1;
  }
  if (/* @casm form=or */ has_neighbor == 0) {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)record_slot;
    /* @casm loc=ax */ uint16_t y_coord = unlink_unit_y_bytes[uoff];
    if (/* @casm form=or */ (/* @casm order=rtl */ damage_check_bounds_byte_x(unlink_unit_x_bytes[uoff], y_coord)) != 0) {
      (/* @casm order=rtl */ unlink_set_map_layer_bit_byte_x(
        (/* @casm form=imul loc=bx */ Unit[unit_index]).x,
        (uint16_t)(/* @casm form=imul loc=bx */ Unit[unit_index]).y,
        1, 0));
    }
  }
  {
    /* @casm loc=al */ uint8_t marker = 0xFF;
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)record_slot;
    unlink_unit_x_bytes[uoff] = marker;
    unlink_unit_y_bytes[uoff] = marker;
  }
  /* @casm pad=nop */
  return;
}
#ifndef __CASM__
int16_t unlink_unit_from_chain(void) {
  seg001_unlink_unit_from_chain_impl(seg001_reg_ax);
  return 0;
}
#endif

/* ── link_unit_at_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0453A size=152 reg-args="ax, dx, bx" spill-args="x, unit_idx" save-regs="di, si" locals=record_slot note="Links unit at tile, sets ownership. dx=col, bx=row, [bp-0x06]=unit_idx." */
void link_unit_at_tile(int16_t unit_idx, int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t record_slot;
  /* @casm loc=di */ int16_t tile_y = y;
  /* @casm loc=si */ int16_t old_head = find_or_report_unit_at_tile(x, tile_y);
  {
    /* @casm loc=al */ uint8_t x_byte = (uint8_t)x;
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    record_slot = (int16_t)uoff;
    unlink_unit_x_bytes[uoff] = x_byte;
    {
      /* @casm loc=ax */ int16_t y_word = tile_y;
      unlink_unit_y_bytes[uoff] = (uint8_t)y_word;
    }
    ((struct Unit *)(recall_unit_x_bytes + uoff))->next_unit_idx = -1;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->prev_unit_idx = old_head;
  }
  if (/* @casm form=or */ old_head >= 0) {
    /* @casm loc=ax */ int16_t new_u = unit_idx;
    /* @casm loc=bx form=imul */ uint16_t old_off = (uint16_t)old_head * 28;
    ((struct Unit *)(recall_unit_x_bytes + old_off))->next_unit_idx = new_u;
    return;
  }
  {
    /* @casm loc=si */ int16_t tile_x = x;
    if (/* @casm form=or */ link_tile_in_bounds(tile_x, tile_y) == 0) goto done_link;
    link_tile_presence(tile_x, tile_y, 1, 1);
    {
      /* @casm loc=bx */ uint16_t uoff = (uint16_t)record_slot;
      /* @casm loc=al */ uint8_t owner = damage_unit_owner[uoff];
      owner &= 15;
      if (owner >= 4) {
        if (/* @casm form=or */ link_tile_has_rumor(tile_x, tile_y) != 0) goto done_link;
      }
    }
    {
      /* @casm loc=bx */ uint16_t uoff = (uint16_t)record_slot;
      /* @casm loc=ax */ uint16_t owner_word = (uint16_t)damage_unit_owner[uoff] & 15;
      (/* @casm form=far */ set_tile_visitor_nibble(tile_x, tile_y, (int16_t)owner_word));
    }
  }
done_link:
  /* @casm pad=nop */
  return;
}

/* ── move_unit_to_tile.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x045D2 size=28 save-regs=si note="Moves unit to tile by unlinking then placing." */
void move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y)
#else
int16_t move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y)
#endif
{
  /* @casm frame=bp save=si */
  /* @casm loc=si */
  int16_t unit = unit_idx;
  unlink_unit_from_tile(unit);
  place_unit_on_tile(unit, x, y);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── place_unit_at_own_coords.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x045EE size=34 save-regs=si note="Places unit at its own stored coordinates." */
void place_unit_at_own_coords(int16_t unit_idx)
#else
int16_t place_unit_at_own_coords(int16_t unit_idx)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_idx;
  /* @casm loc=ax */
  uint16_t uy = (/* @casm form=cache-index loc=bx */ Unit[unit]).y;
  (/* @casm order=rtl */ move_unit_to_tile(unit, Unit[unit].x, (int16_t)uy));
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── relink_unit_to_chain_head.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04610 size=108 save-regs="di, si" locals="original_x, original_y, unit_record_offset" note="Relinks unit to head of chain at same tile." */
void relink_unit_to_chain_head(int16_t unit_idx)
#else
int16_t relink_unit_to_chain_head(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t original_x;
  /* @casm loc=stack */ int16_t original_y;
  /* @casm loc=stack */ int16_t unit_record_offset;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=di init=uninit */ int16_t tail;
  /* @casm loc=bx form=imul */ uint16_t record_offset = (uint16_t)unit * 28;
  unit_record_offset = (int16_t)record_offset;
  if (((struct Unit *)(recall_unit_x_bytes + record_offset))->prev_unit_idx < 0) goto done;
  {
    /* @casm loc=ax */ uint16_t coord = recall_unit_x_bytes[record_offset];
    original_x = (int16_t)coord;
    coord = recall_unit_y_bytes[record_offset];
    original_y = (int16_t)coord;
  }
  tail = find_unit_list_tail(unit);
  if (tail == unit) {
    tail = get_unit_prev_idx(unit);
  }
  unlink_unit_from_tile(unit);
  {
    /* @casm loc=ax */ int16_t head = get_unit_list_head(tail);
    (/* @casm form=imul loc=bx */ Unit[head]).prev_unit_idx = unit;
    record_offset = (uint16_t)unit_record_offset;
    ((struct Unit *)((uint8_t *)Unit + record_offset))->next_unit_idx = head;
    ((struct Unit *)((uint8_t *)Unit + record_offset))->prev_unit_idx = -1;
    recall_unit_x_bytes[record_offset] = (uint8_t)original_x;
    recall_unit_y_bytes[record_offset] = (uint8_t)original_y;
  }
done:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── move_and_continue_unit.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0467C size=50 save-regs="di, si" note="Moves all units in chain to tile (x,y)." */
void move_and_continue_unit(int16_t chain_head, int16_t x, int16_t y)
#else
int16_t move_and_continue_unit(int16_t chain_head, int16_t x, int16_t y)
#endif
{
  /* @casm frame=bp save=di,si */
  /* @casm loc=si */
  int16_t unit = find_unit_list_tail(chain_head);
  if (/* @casm form=or */ unit >= 0) {
    do {
      /* @casm loc=di */
      int16_t previous = get_unit_prev_idx(unit);
      move_unit_to_tile(unit, x, y);
      unit = previous;
    } while (/* @casm form=or */ unit >= 0);
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── swap_units_in_chain.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x046AE size=152 save-regs=si locals=unit_a_offset note="Swaps two units in chain by updating prev/next pointers." */
void swap_units_in_chain(int16_t unit_a, int16_t unit_b)
#else
int16_t swap_units_in_chain(int16_t unit_a, int16_t unit_b)
#endif
{
  /* @casm loc=stack */ int16_t unit_a_offset;
  /* @casm loc=si */ int16_t cursor = unit_b;
  if (/* @casm form=or */ cursor < 0) goto found_position;
check_position:
  if (unit_a == cursor) {
    (/* @casm form=far order=rtl */ swap_word_ptrs(&unit_a, &unit_b));
    cursor = -1;
  }
  cursor = get_unit_prev_idx(cursor);
  if (/* @casm form=or */ cursor >= 0) goto check_position;
found_position:
  {
    /* @casm loc=ax */ int16_t other = unit_b;
    /* @casm loc=bx form=imul */ uint16_t a_off = (uint16_t)unit_a * 28;
    unit_a_offset = (int16_t)a_off;
    /* @casm form=dir-rm */ if (((struct Unit *)(recall_unit_x_bytes + a_off))->prev_unit_idx != other) goto non_adjacent;
    {
      /* @casm loc=bx form=imul */ uint16_t b_off = (uint16_t)other * 28;
      /* @casm loc=ax */ int16_t b_prev = ((struct Unit *)(recall_unit_x_bytes + b_off))->prev_unit_idx;
      /* @casm loc=si */ uint16_t a_saved = (uint16_t)unit_a_offset;
      ((struct Unit *)(recall_unit_x_bytes + a_saved))->prev_unit_idx = b_prev;
      /* @casm loc=ax */ int16_t a_next = ((struct Unit *)(recall_unit_x_bytes + a_saved))->next_unit_idx;
      ((struct Unit *)(recall_unit_x_bytes + b_off))->next_unit_idx = a_next;
      ((struct Unit *)(recall_unit_x_bytes + b_off))->prev_unit_idx = unit_a;
      ((struct Unit *)(recall_unit_x_bytes + a_saved))->next_unit_idx = unit_b;
      /* @casm pad=nop */
      #ifdef __CASM__
      return;
      #else
      return 0;
      #endif
    }
non_adjacent:
    {
      /* @casm loc=ax */ uint16_t b_next_ptr = (uint16_t)(/* @casm form=imul */ other * 28) + (uint16_t)(COL_PATCH_UNIT_DS_BASE + 0x18);
      (/* @casm form=far order=rtl */ swap_word_ptrs(casm_ds_i16_ptr((uint16_t)(a_off + (COL_PATCH_UNIT_DS_BASE + 0x18))), casm_ds_i16_ptr(b_next_ptr)));
      (/* @casm form=far order=rtl */ swap_word_ptrs(casm_ds_i16_ptr((uint16_t)(/* @casm form=imul */ unit_a * 28) + (uint16_t)(COL_PATCH_UNIT_DS_BASE + 0x1A)), casm_ds_i16_ptr((uint16_t)(/* @casm form=imul */ unit_b * 28) + (uint16_t)(COL_PATCH_UNIT_DS_BASE + 0x1A))));
      #ifdef __CASM__
      return;
      #else
      return 0;
      #endif
    }
  }
}

/* ── evacuate_units_from_tile.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04746 size=366 save-regs=di,si locals="slot_02, next_link, priority, last_evacuated, tile_y, tile_x" note="Extracted from seg001." */
void evacuate_units_from_tile(int16_t start_unit, int16_t mode)
#else
int16_t evacuate_units_from_tile(int16_t start_unit, int16_t mode)
#endif
{
  /* @casm loc=stack */ int16_t next_link;
  /* @casm loc=stack */ int16_t priority;
  /* @casm loc=stack */ int16_t last_evacuated;
  /* @casm loc=stack */ int16_t tile_y;
  /* @casm loc=stack */ int16_t tile_x;
  /* @casm loc=si */ int16_t evacuation_cursor = start_unit;
  /* @casm loc=di init=uninit */ int16_t evacuation_next;
  last_evacuated = -1;
  /* @casm branch=near */ if (/* @casm form=or */ evacuation_cursor < 0) goto evac_exit;
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)evacuation_cursor * 28;
    /* @casm loc=ax */ uint16_t ux = recall_unit_x_bytes[uoff];
    tile_x = (int16_t)ux;
    ux = recall_unit_y_bytes[uoff];
    tile_y = (int16_t)ux;
  }
  evacuation_cursor = find_unit_list_tail(evacuation_cursor);
  if (/* @casm form=or */ evacuation_cursor < 0) goto evac_treasure_pass;
evac_cargo_loop:
  evacuation_next = get_unit_prev_idx(evacuation_cursor);
  {
    /* @casm loc=bx */ uint16_t type_off = (/* @casm form=imul */ Unit[evacuation_cursor]).type;
    /* @casm loc=ax */ uint16_t copy = type_off;
    type_off <<= 1; type_off += copy;
    type_off <<= 1; type_off += copy;
    type_off <<= 1;
    if (evac_type_cargo_cap[type_off] != 0) {
      last_evacuated = evacuation_cursor;
      move_unit_to_tile(evacuation_cursor, -3, -3);
    }
  }
  evacuation_cursor = evacuation_next;
  if (/* @casm form=or */ evacuation_cursor >= 0) goto evac_cargo_loop;
evac_treasure_pass:
  {
    /* @casm loc=ax */ int16_t found = find_or_report_unit_at_tile(tile_x, tile_y);
    start_unit = found;
    if (/* @casm form=or */ found < 0) goto priority_pass;
    evacuation_cursor = found;
  }
evac_treasure_loop:
  evacuation_next = get_unit_prev_idx(evacuation_cursor);
  if ((/* @casm form=imul */ Unit[evacuation_cursor]).type == 10) {
    last_evacuated = evacuation_cursor;
    move_unit_to_tile(evacuation_cursor, -3, -3);
  }
  evacuation_cursor = evacuation_next;
  if (/* @casm form=or */ evacuation_cursor >= 0) goto evac_treasure_loop;
priority_pass:
  priority = 6;
priority_loop:
  {
    /* @casm loc=ax */ int16_t found = find_or_report_unit_at_tile(tile_x, tile_y);
    start_unit = found;
    if (/* @casm form=or */ found < 0) goto next_priority;
    evacuation_next = found;
  }
evac_priority_loop:
  next_link = get_unit_prev_idx(evacuation_next);
  {
    /* @casm loc=bx */ uint16_t type_off = (/* @casm form=imul */ Unit[evacuation_next]).type;
    /* @casm loc=cx */ uint16_t saved_type = type_off;
    /* @casm loc=ax */ uint16_t copy = saved_type;
    type_off <<= 1; type_off += copy;
    type_off <<= 1; type_off += copy;
    type_off <<= 1;
    /* @casm loc=ax */ uint16_t atk = evac_type_attack[type_off];
    evacuation_cursor = (int16_t)saved_type;
    /* @casm loc=dx init=uninit */ int16_t cls;
    if (mode == 0) {
      cls = (int16_t)atk;
      /* @casm branch=short pad=nop */ goto check_cls;
    }
    if (evacuation_cursor == 5 || evacuation_cursor == 4) goto set_cls_2;
    cls = (int16_t)atk;
    if (evacuation_cursor != 7) goto check_cls_11;
set_cls_2:
    cls = 2;
check_cls_11:
    if (evacuation_cursor == 11) {
      cls = 3;
    }
check_cls:
    if (cls == priority) {
      last_evacuated = evacuation_next;
      move_unit_to_tile(evacuation_next, -3, -3);
    }
  }
  evacuation_next = next_link;
  if (/* @casm form=or */ evacuation_next >= 0) goto evac_priority_loop;
next_priority:
  /* @casm form=dec */ --priority;
  if (priority < 1) goto evac_restore_pass;
  /* @casm branch=near */ goto priority_loop;
evac_restore_pass:
  evacuation_cursor = last_evacuated;
  if (/* @casm form=or */ evacuation_cursor < 0) goto evac_exit;
  evacuation_next = find_unit_list_tail(evacuation_cursor);
  if (/* @casm form=or */ evacuation_next < 0) goto evac_exit;
  start_unit = evacuation_next;
  evacuation_cursor = evacuation_next;
evac_restore_loop:
  evacuation_next = get_unit_prev_idx(evacuation_next);
  move_unit_to_tile(evacuation_cursor, tile_x, tile_y);
  evacuation_cursor = evacuation_next;
  if (/* @casm form=or */ evacuation_cursor >= 0) goto evac_restore_loop;
evac_exit:
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}

/* ── evacuate_units_from_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x048B4 size=22 cc=far-caller reg-args=ax save-regs=si no-prologue */
int16_t promote_stack_and_find_tail(int16_t unit_index) {
  /* @casm loc=si */ int16_t saved_unit = unit_index;
  promote_unit_in_stack(saved_unit, 0);
  /* @casm pad=nop */
  return find_unit_list_tail(saved_unit);
}

/* ── get_unit_defense_rating.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x048CA size=90 save-regs=si locals="uint8_t movement_budget @bp-0x01, uint8_t *type_ptr" note="Returns byte movement budget including Magellan bonus; legacy defense name." */
uint8_t get_unit_defense_rating(int16_t unit_index) {
  /* @casm loc=stack */ uint8_t movement_budget;
  /* @casm loc=stack */ uint8_t *type_ptr;
  /* @casm loc=si */ int16_t unit = unit_index;
  /* @casm loc=bx form=imul */ int16_t unit_offset = unit * 28;
  /* @casm loc=ax */ int16_t saved_offset = unit_offset;
  /* @casm form=imm16 */ unit_offset += (int16_t)(COL_PATCH_UNIT_DS_BASE + 2);
  type_ptr = casm_ds_u8_ptr((uint16_t)unit_offset);
  {
    /* @casm loc=bx */ uint16_t type_offset = *casm_ds_u8_ptr((uint16_t)unit_offset);
    /* @casm loc=cx */ uint16_t type_copy = type_offset;
    type_offset <<= 1;
    type_offset += type_copy;
    type_offset <<= 1;
    type_offset += type_copy;
    type_offset <<= 1;
    /* @casm loc=cl */ uint8_t budget = defense_unit_type_props[type_offset];
    movement_budget = budget;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_nation_bit_flag(/* @casm form=imm16 */ ((uint16_t)defense_unit_owner_bytes[(uint16_t)saved_offset] & 15), 5)) != 0) {
    /* @casm loc=bx */ uint8_t *p = type_ptr;
    if (*p >= 13 && *p <= 18) {
      movement_budget += 3;
    }
  }
  return movement_budget;
}

/* ── create_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04924 seg=0x0427 size=368 save-regs="di, si" locals="colony_at_spawn, unit_offset" note="Extracted from seg001." */
int16_t create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t colony_at_spawn;
  /* @casm loc=stack */ int16_t unit_offset;
  /* @casm loc=di */ int16_t nation = owner;
  /* @casm loc=si */ int16_t new_unit = -1;
  if (nation < 4) {
    /* @casm loc=bx form=imul */ uint16_t nation_off = (uint16_t)nation * 52;
    if (select_colony_player_ctrl[nation_off] == 0) goto check_total_300;
  }
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_NATION_UNIT_CAP) || defined(COL_PATCH_EXPANDED_UNIT_LIMIT)
  /* @casm branch=near */ if ((int16_t)unit_count >= COL_PATCH_AI_UNIT_RESERVE) goto return_unit;
check_total_300:
  /* @casm branch=near */ if ((int16_t)unit_count >= COL_PATCH_MAX_UNITS) goto capacity_full;
  if (nation < 4) {
    int16_t nc = 0, ui;
    for (ui = 0; ui < (int16_t)unit_count; ++ui) {
      if ((Unit[ui].owner & 15) == (uint8_t)nation) ++nc;
    }
    if (nc >= COL_PATCH_MAX_NATION_UNITS) goto capacity_full;
  }
#else
  /* @casm branch=near */ if ((int16_t)unit_count >= 292) goto return_unit;
check_total_300:
  /* @casm branch=near */ if ((int16_t)unit_count >= 300) goto capacity_full;
  if (nation < 4) {
    /* @casm branch=near */ if (del_nation_unit_counts[nation] > 200) goto capacity_full;
  }
#endif
  new_unit = (int16_t)unit_count;
  /* @casm form=inc */ ++unit_count;
#ifndef __CASM__
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER) || defined(COL_PATCH_AUTO_SCOUT)
  {
    extern uint8_t col_patch_unit_auto[COL_PATCH_MAX_UNITS];
    if (new_unit >= 0 && new_unit < COL_PATCH_MAX_UNITS) col_patch_unit_auto[new_unit] = 0;
  }
#endif
#endif
  {
    /* @casm loc=al */ uint8_t utype = (uint8_t)unit_type;
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)new_unit * 28;
    unit_offset = (int16_t)uoff;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->type = utype;
    {
      /* @casm loc=ax */ int16_t own = nation;
      damage_unit_owner[uoff] = (uint8_t)own;
    }
    ((struct Unit *)(recall_unit_x_bytes + uoff))->moves_spent = 0;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->sprite = 0x58;
    {
      /* @casm loc=al form=sub-zero */ uint8_t cleared = 0;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->flags = cleared;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->order = cleared;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->holds_occupied = cleared;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->aux_16 = cleared;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->cargo_hold_0 = cleared;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->cargo_hold_1 = cleared;
    }
    ((struct Unit *)(recall_unit_x_bytes + uoff))->cargo_hold_2 = 0xFF;
  }
  if (nation >= 4) {
    /* @casm loc=ax form=moffs */ int16_t cur_turn = (int16_t)turn;
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->native_turn_stamp = (uint16_t)cur_turn;
  }
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->colony_id = 0xFF;
  }
  {
    /* @casm loc=ax */ int16_t col = (/* @casm form=far */ find_colony_at_coords_validated(x, y));
    colony_at_spawn = col;
    if (/* @casm form=or */ col >= 0) {
      /* @casm loc=al */ uint8_t col_b = (uint8_t)colony_at_spawn;
      /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->colony_id = col_b;
    }
  }
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    /* @casm loc=bl */ uint8_t t = visibility_unit_types[uoff];
    /* @casm loc=bx */ uint16_t type_off = t;
    /* @casm loc=ax */ uint16_t copy = type_off;
    type_off <<= 1; type_off += copy;
    type_off <<= 1; type_off += copy;
    type_off <<= 1;
    if (evac_type_cargo_cap[type_off] == 0) goto noncargo;
  }
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->profession = 0;
    if (visibility_unit_types[uoff] != 12) goto initialized;
  }
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->cargo_hold_4 = 0;
    /* @casm branch=short pad=nop */ goto initialized;
  }
noncargo:
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->profession = 28;
    if (visibility_unit_types[uoff] == 7) goto veteran;
  }
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    if (visibility_unit_types[uoff] != 9) goto initialized;
  }
veteran:
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->profession = 21;
  }
initialized:
  {
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    if (visibility_unit_types[uoff] == 2) {
      ((struct Unit *)(recall_unit_x_bytes + uoff))->cargo_hold_5 = 100;
    }
  }
  {
    /* @casm loc=ax */ int16_t no_link = -1;
    /* @casm loc=bx */ uint16_t uoff = (uint16_t)unit_offset;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->next_unit_idx = no_link;
    ((struct Unit *)(recall_unit_x_bytes + uoff))->prev_unit_idx = no_link;
    {
      /* @casm loc=al */ uint8_t unplaced = 255;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->x = unplaced;
      ((struct Unit *)(recall_unit_x_bytes + uoff))->y = unplaced;
    }
  }
  place_unit_on_tile(new_unit, x, y);
  (/* @casm form=far */ calc_unit_explore_and_reveal(new_unit));
  /* @casm pad=nop */
  return new_unit;
capacity_full:
  if (nation < 4) {
    /* @casm loc=bx form=imul */ uint16_t nation_off = (uint16_t)nation * 52;
    if (select_colony_player_ctrl[nation_off] == 0) {
      /* @casm form=lea */ uint8_t *key = unit_capacity_warning_key;
      show_unit_capacity_warning(key);
    }
  }
return_unit:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (new_unit >= 0 && new_unit < COL_PATCH_MAX_UNITS) {
    extern int8_t col_patch_unit_route[COL_PATCH_MAX_UNITS];
    col_patch_unit_route[new_unit] = -1;
  }
#endif
  return new_unit;
}

/* ── delete_unit_from_array.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04A94 size=198 save-regs="di, si" locals="destination_offset, remaining, _scratch, removed_record_offset" note="Extracted from seg001." */
void delete_unit_from_array(int16_t unit_index)
#else
int16_t delete_unit_from_array(int16_t unit_index)
#endif
{
  /* @casm loc=stack */ int16_t destination_offset;
  /* @casm loc=stack */ int16_t remaining;
  /* @casm loc=stack */ int16_t removed_record_offset;
  /* @casm loc=di */ int16_t removed_index = unit_index;
  /* @casm branch=near */
  if (/* @casm form=or */ removed_index < 0) goto finish;
  {
    /* @casm loc=bx form=imul */ uint16_t rec_off = (uint16_t)removed_index * 28;
    removed_record_offset = (int16_t)rec_off;
    /* @casm loc=bl */ uint8_t owner_byte = damage_unit_owner[rec_off];
    /* @casm loc=bx */ int16_t owner = (int16_t)((uint16_t)owner_byte & 15);
    /* @casm flags=reuse */
    if (owner >= 0) {
      if (owner < 4 && del_nation_unit_counts[owner] != 0) {
        /* @casm form=dec */ --del_nation_unit_counts[owner];
      }
    }
    if (owner >= 4) {
      /* @casm loc=bx */ uint16_t saved_off = (uint16_t)removed_record_offset;
      if (del_unit_home_colony[saved_off] >= 0) {
        /* @casm loc=ax */ int16_t home = del_unit_home_colony[saved_off];
        /* @casm loc=bx form=imul */ uint16_t tribe_off = (uint16_t)home * 18;
        del_tribe_dirty_flags[tribe_off] |= 1;
      }
    }
  }
  unlink_unit_from_tile(removed_index);
  {
    /* @casm loc=si */ int16_t compact_index = removed_index;
    /* @casm loc=ax */ int16_t last_idx = (int16_t)unit_count;
    /* @casm form=dec */ --last_idx;
    if (last_idx <= removed_index) goto decrement_count;
    {
      /* @casm loc=ax */ uint16_t dst_addr = (uint16_t)(/* @casm form=imul */ compact_index * 28) + (uint16_t)COL_PATCH_UNIT_DS_BASE;
      destination_offset = (int16_t)dst_addr;
    }
    {
      /* @casm loc=ax */ int16_t count_after = (int16_t)unit_count - compact_index;
      /* @casm form=dec */ --count_after;
      remaining = count_after;
    }
    {
      /* @casm loc=dx */ uint16_t dst_cursor = (uint16_t)destination_offset;
      do {
        /* @casm loc=bx */ uint16_t base_ptr = dst_cursor;
        /* @casm loc=di */ uint16_t dst_copy = dst_cursor;
        /* @casm loc=si form=lea */ uint16_t src_copy = base_ptr + 28;
        /* @casm loc=ax */ uint16_t ds_val = dos_get_ds();
        dos_set_es(ds_val);
        /* @casm seg=reuse form=no-cld */ casm_memcpy_words(casm_ds_u16_ptr(dst_copy), casm_ds_u16_ptr(src_copy), 14);
        dst_cursor += 28;
        /* @casm form=dec */ --remaining;
      } while (/* @casm flags=reuse */ remaining != 0);
    }
    removed_index = unit_index;
  }
decrement_count:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    extern int8_t col_patch_unit_route[COL_PATCH_MAX_UNITS];
    extern uint8_t col_patch_unit_auto[COL_PATCH_MAX_UNITS];
    int16_t k;
    for (k = unit_index; k + 1 < (int16_t)unit_count && k + 1 < COL_PATCH_MAX_UNITS; ++k) {
      col_patch_unit_route[k] = col_patch_unit_route[k + 1];
      col_patch_unit_auto[k] = col_patch_unit_auto[k + 1];
    }
    if ((int16_t)unit_count > 0 && (int16_t)unit_count <= COL_PATCH_MAX_UNITS) {
      col_patch_unit_route[unit_count - 1] = -1;
      col_patch_unit_auto[unit_count - 1] = 0;
    }
  }
#endif
  {
    /* @casm loc=cx form=sub-zero */ int16_t zero_cx = 0;
    /* @casm loc=ax */ int16_t new_count = (int16_t)unit_count;
    /* @casm form=dec */ --new_count;
    unit_count = (uint16_t)new_count;
    if (/* @casm form=or */ new_count <= 0) goto fix_active;
    {
      /* @casm loc=bx */ int16_t *link_ptr = casm_ds_i16_ptr((uint16_t)(COL_PATCH_UNIT_DS_BASE + 0x18));
      /* @casm loc=dx */ int16_t rem = new_count;
      do {
        if (link_ptr[0] > removed_index) {
          /* @casm form=dec */ --link_ptr[0];
        }
        if (link_ptr[1] > removed_index) {
          /* @casm form=dec */ --link_ptr[1];
        }
        link_ptr = (int16_t *)((uint8_t *)link_ptr + 28);
        /* @casm form=dec */ --rem;
      } while (/* @casm flags=reuse */ rem != 0);
    }
    (void)zero_cx;
  }
fix_active:
  if (active_unit != 0 && removed_index <= active_unit) {
    /* @casm form=dec */ --active_unit;
  }
finish:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── recall_unit_to_tile.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04B5A size=106 save-regs="di, si" locals=saved_y note="Extracted from seg001." */
void recall_unit_to_tile(int16_t unit_idx)
#else
int16_t recall_unit_to_tile(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t saved_y;
  /* @casm loc=si */ int16_t unit = unit_idx;
  if (/* @casm form=or */ unit >= 0) {
    /* @casm loc=bx form=imul */ int16_t unit_offset = unit * 28;
    /* @casm loc=ax */ uint16_t current_x = recall_unit_x_bytes[(uint16_t)unit_offset];
    /* @casm loc=di */ int16_t saved_x = (int16_t)current_x;
    /* @casm loc=cx */ uint16_t current_y = recall_unit_y_bytes[(uint16_t)unit_offset];
    saved_y = (int16_t)current_y;
    move_unit_to_tile(unit, (int16_t)current_x, (int16_t)current_y);
    (/* @casm form=far */ calc_unit_explore_and_reveal(unit));
    if (/* @casm form=or */ check_viewport_scroll(saved_x, saved_y, saved_x, saved_y, 0) == 0) {
      (/* @casm order=rtl */ recall_tile_region(/* @casm form=lea */ (saved_x + (-3)), /* @casm form=imm16 */ (saved_y - 3), 7, 7, 1));
    }
  }
  active_unit = unit;
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}

/* ── clear_unit_field1_hi.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04BC4 size=20 note="Clears high nibble of unit[index].field_1 (at 0x3147)." */
void clear_unit_field1_hi(int16_t unit_index)
#else
int16_t clear_unit_field1_hi(int16_t unit_index)
#endif
{
  /* @casm loc=bx */
  int16_t unit = unit_index;
  /* @casm form=or */
  if (unit >= 0) {
    Unit[unit].owner &= 15;
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── clear_chain_field1_hi.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04BD8 size=42 save-regs=si */
void clear_chain_field1_hi(int16_t chain_head)
#else
int16_t clear_chain_field1_hi(int16_t chain_head)
#endif
{
  /* @casm loc=si */
  int16_t unit = chain_head;
  unit = find_unit_list_tail(unit);
  if (/* @casm form=or */ unit >= 0) {
    do {
      clear_unit_field1_hi(unit);
      unit = get_unit_prev_idx(unit);
    } while (/* @casm form=or */ unit >= 0);
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── set_unit_field1_hi.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04C02 seg=0x0427 size=26 note="Sets a bit in high nibble of unit field 1: OR (0x10 << shift) into byte." */
void set_unit_field1_hi(int16_t unit_index, int16_t shift_count)
#else
int16_t set_unit_field1_hi(int16_t unit_index, int16_t shift_count)
#endif
{
  /* @casm loc=bx */
  int16_t unit = unit_index;
  if (/* @casm form=or */ unit >= 0) {
    /* @casm loc=al */
    uint8_t mask = (uint8_t)(16 << shift_count);
    (/* @casm form=imul */ Unit[unit]).owner |= mask;
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── set_chain_field1_hi.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04C1C seg=0x0427 size=48 save-regs="di, si" */
void set_chain_field1_hi(int16_t chain_head, int16_t shift_count)
#else
int16_t set_chain_field1_hi(int16_t chain_head, int16_t shift_count)
#endif
{
  /* @casm loc=si */
  int16_t unit = chain_head;
  unit = find_unit_list_tail(unit);
  if (/* @casm form=or */ unit >= 0) {
    /* @casm loc=di */
    int16_t shift = shift_count;
    do {
      set_unit_field1_hi(unit, shift);
      unit = get_unit_prev_idx(unit);
    } while (/* @casm form=or */ unit >= 0);
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── find_adjacent_colony_owner.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04C4C size=212 save-regs=di,si locals="neighbor_ocean, idx, base_ocean, base_has_tribe, neighbor_owner" note="Scans adjacent colony or tribe ownership, with terrain-domain matching and tribe-specific base-ocean behavior." */
int16_t find_adjacent_colony_owner(int16_t x, int16_t y, int16_t nation) {
  /* @casm loc=stack */ int16_t neighbor_ocean;
  /* @casm loc=stack */ int16_t idx;
  /* @casm loc=stack */ int16_t base_ocean;
  /* @casm loc=stack */ int16_t base_has_tribe;
  /* @casm loc=stack */ int16_t neighbor_owner;
    /* @casm loc=si */
    int16_t tile_x = x;
    /* @casm loc=di */
    int16_t tile_y = y;
    base_ocean = check_tile_is_ocean(tile_x, tile_y);
    /* @casm loc=ax */
    int16_t tribe = get_tribe_at_tile(tile_x, tile_y);
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ tribe < 0) goto no_tribe;
    tribe = 1;
    goto tribe_done;
  no_tribe:;
    /* @casm form=sub-zero */
    tribe = 0;
  tribe_done:;
    base_has_tribe = tribe;
    /* @casm loc=ax */
    int16_t ocean;
    adjacent_owner = -1;
    idx = 0;
  scan_neighbor:;
    /* @casm polarity=fallthrough-else */
    if (idx >= 8) goto done;
    /* @casm loc=bx */
    int16_t offset = idx;
    /* @casm loc=ax */
    int16_t dx = x_offsets[offset];
    tile_x = dx;
    tile_x += x;
    /* @casm loc=ax */
    int16_t dy = y_offsets[offset];
    tile_y = dy;
    tile_y += y;
    /* @casm polarity=fallthrough-else */
    if (base_has_tribe == 0) goto read_ocean;
    ocean = base_ocean;
    /* @casm pad=nop2 */
    goto ocean_done;
  read_ocean:;
    ocean = check_tile_is_ocean(tile_x, tile_y);
  ocean_done:;
    neighbor_ocean = ocean;
    ocean = get_tribe_at_tile(tile_x, tile_y);
    neighbor_owner = ocean;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ ocean >= 0) goto tribe_owner;
    neighbor_owner = get_colony_owner_at_tile(tile_x, tile_y);
    /* @casm pad=nop */
    goto owner_done;
  tribe_owner:;
    base_ocean = neighbor_ocean;
  owner_done:;
    /* @casm loc=dx */
    int16_t candidate = neighbor_owner;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ candidate < 0) goto next_neighbor;
    /* @casm polarity=fallthrough-else */
    if (nation == candidate) goto next_neighbor;
    ocean = base_ocean;
    /* @casm polarity=fallthrough-else */
    if (neighbor_ocean != ocean) goto next_neighbor;
    adjacent_owner = candidate;
  next_neighbor:;
    /* @casm form=inc */
    ++idx;
    /* @casm branch=near polarity=fallthrough-else */
    if (adjacent_owner < 0) goto scan_neighbor;
  done:;
    if (adjacent_owner >= 0) {
      /* @casm pad=nop */
      return 1;
    }
    /* @casm form=sub-zero */
    return 0;
}

/* ── find_adjacent_tribe.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04D20 size=88 save-regs=di,si note="Finds first adjacent foreign colony owner (legacy name); writes adjacent_owner or -1." */
int16_t find_adjacent_tribe(int16_t x, int16_t y, int16_t nation) {
  adjacent_owner = -1;
  /* @casm loc=si form=sub-zero */
  int16_t idx = 0;
  /* @casm loop=top-test */
  while (idx < 8) {
    /* @casm loc=di */
    int16_t neighbor = /* @casm order=rtl */ get_colony_owner_at_tile(x_offsets[idx] + x, y_offsets[idx] + y);
    if ((/* @casm form=or */ neighbor >= 0) && nation != neighbor) {
      adjacent_owner = neighbor;
    }
    /* @casm form=inc */
    ++idx;
    if (adjacent_owner >= 0) {
      break;
    }
  }
  if (adjacent_owner >= 0) {
    /* @casm pad=nop */
    return 1;
  }
  /* @casm form=sub-zero */
  return 0;
}

/* ── find_adjacent_nation.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04D78 size=198 save-regs=di,si locals="adj_x, neighbor_owner, base_ocean" reg-locals="idx=si, adj_y=di" note="Scan adjacent colony and tribe owners matching center terrain domain; later tribe match overrides same-neighbor colony match." */
int16_t find_adjacent_nation(int16_t x, int16_t y, int16_t nation) {
  /* @casm loc=stack */ int16_t adj_x;
  /* @casm loc=stack */ int16_t neighbor_owner;
  /* @casm loc=stack */ int16_t base_ocean;
  /* @casm loc=si */ int16_t idx;
  /* @casm loc=di */ int16_t adj_y;
    adjacent_owner = -1;
    base_ocean = check_tile_is_ocean(x, y);
    /* @casm form=sub-zero */
    idx = 0;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=dir-rm */ adjacent_owner >= idx) goto done;
  scan_neighbor:;
    /* @casm branch=near polarity=fallthrough-else */
    if (idx >= 8) goto done;
    /* @casm loc=ax */
    int16_t found = /* @casm order=rtl */ get_colony_owner_at_tile((adj_x = x_offsets[idx] + x),
                                              (adj_y = y_offsets[idx] + y));
    neighbor_owner = found;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ found < 0) goto scan_tribe;
    /* @casm loc=ax */
    int16_t searching_nation = nation;
    /* @casm polarity=fallthrough-else */
    if (neighbor_owner == searching_nation) goto scan_tribe;
    /* @casm polarity=fallthrough-else */
    if (check_tile_is_ocean(adj_x, adj_y) != base_ocean) goto scan_tribe;
    adjacent_owner = neighbor_owner;
  scan_tribe:;
    found = get_tribe_at_tile(adj_x, adj_y);
    neighbor_owner = found;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ found < 0) goto next_neighbor;
    /* @casm loc=ax */
    int16_t searching_nation_again = nation;
    /* @casm polarity=fallthrough-else */
    if (neighbor_owner == searching_nation_again) goto next_neighbor;
    /* @casm polarity=fallthrough-else */
    if (check_tile_is_ocean(adj_x, adj_y) != base_ocean) goto next_neighbor;
    adjacent_owner = neighbor_owner;
  next_neighbor:;
    /* @casm form=inc */
    ++idx;
    /* @casm branch=near polarity=fallthrough-else */
    if (adjacent_owner < 0) goto scan_neighbor;
  done:;
    if (adjacent_owner >= 0) {
      return 1;
    }
    /* @casm form=sub-zero */
    return 0;
}

/* ── check_entity_at_or_adjacent.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04E3E size=48 save-regs=di,si note="Returns zero if current tile has tribe; otherwise checks adjacent foreign nation." */
int16_t check_entity_at_or_adjacent(int16_t x, int16_t y, int16_t nation) {
  /* @casm loc=di */
  int16_t row = y;
  /* @casm loc=si form=sub-zero */
  int16_t result = 0;
  /* @casm form=or */
  if (get_tribe_at_tile(x, row) < 0) {
    result = find_adjacent_entity_3(x, row, nation);
  }
  return result;
}

/* ── check_nation_adjacent_to_tile.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04E6E size=116 save-regs=di,si locals="adj_y, adj_x" note="Return whether any of eight adjacent tiles has matching colony owner or Indian visitor index." */
int16_t check_nation_adjacent_to_tile(int16_t x, int16_t y, int16_t nation) {
  /* @casm loc=stack */ int16_t adj_y;
  /* @casm loc=stack */ int16_t adj_x;
    /* @casm loc=di form=sub-zero */
    int16_t result = 0;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ check_bounds_2d(x, y) == 0) goto done;
    /* @casm loc=si form=sub-zero */
    int16_t idx = 0;
  scan_neighbor:;
    /* @casm polarity=fallthrough-else */
    if (idx >= 8) goto done;
    /* @casm polarity=fallthrough-else */
    if ((/* @casm order=rtl */ get_colony_owner_at_tile((adj_x = x_offsets[idx] + x),
                                 (adj_y = y_offsets[idx] + y))) != nation) goto no_colony;
    result = 1;
    /* @casm pad=nop */
    goto colony_done;
  no_colony:;
    /* @casm form=sub-zero */
    result = 0;
  colony_done:;
    /* @casm form=inc */
    ++idx;
    /* @casm loc=ax */
    int16_t indian_match = get_indian_nation_at_tile(adj_x, adj_y);
    /* @casm polarity=fallthrough-else */
    if (indian_match != nation) goto no_indian;
    indian_match = 1;
    /* @casm pad=nop */
    goto indian_done;
  no_indian:;
    /* @casm form=sub-zero */
    indian_match = 0;
  indian_done:;
    result |= indian_match;
    /* @casm polarity=fallthrough-else */
    if (result == 0) goto scan_neighbor;
  done:;
    return result;
}

/* ── set_chain_flag_bits.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04EE2 size=40 save-regs="di, si" */
void set_chain_flag_bits(int16_t unit_idx, int16_t flag_mask)
#else
int16_t set_chain_flag_bits(int16_t unit_idx, int16_t flag_mask)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_idx;
  if (/* @casm form=or */ unit >= 0) {
    /* @casm loc=di */
    int16_t mask = flag_mask;
    do {
      /* @casm loc=ax */
      int16_t mask_word = mask;
      /* @casm loc=al */
      uint8_t flags = (uint8_t)mask_word;
      (/* @casm form=imul */ Unit[unit]).owner |= flags;
      unit = get_unit_prev_idx(unit);
    } while (/* @casm form=or */ unit >= 0);
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_tile_visibility_flags.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04F0A size=76 save-regs=di,si note="Visibility mask from neighboring nation ownership and optional visitor index." */
int16_t get_tile_visibility_flags(int16_t x, int16_t y, int16_t visitor_mode) {
  /* @casm loc=di form=sub-zero */
  int16_t flags = 0;
  if (visitor_mode < 4) {
    flags = (uint16_t)((uint32_t)16 << ((uint8_t)read_visitor_nibble_hi(x, y) & 31));
  }
  /* @casm loc=si form=sub-zero */
  int16_t idx = 0;
  do {
    if (/* @casm form=or */ check_units_match_direction(x, y, idx) != 0) {
      /* @casm loc=cx */
      uint16_t shift = idx;
      /* @casm loc=ax */
      uint16_t mask = (uint16_t)((uint32_t)16 << (shift & 31));
      flags |= mask;
    }
    /* @casm form=inc */
    ++idx;
  } while (idx < 4);
  /* @casm pad=nop */
  return flags;
}

/* ── mark_unit_chain_for_directions.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04F56 size=56 save-regs="di, si" */
void mark_unit_chain_for_directions(int16_t unit_idx)
#else
int16_t mark_unit_chain_for_directions(int16_t unit_idx)
#endif
{
  /* @casm loc=di */
  int16_t unit = unit_idx;
  /* @casm loc=si form=sub-zero */
  int16_t direction = 0;
  do {
    if (/* @casm form=or */ (/* @casm order=rtl */ check_units_match_direction((/* @casm form=imul loc=bx */ Unit[unit]).x, (/* @casm form=imul loc=bx */ Unit[unit]).y, direction)) != 0) {
      mark_unit_chain_flags(unit, direction);
    }
    /* @casm form=inc */
    ++direction;
  } while (direction < 4);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── set_unit_field1_lo.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x04F8E size=26 save-regs=si note="Sets low nibble of unit field 1 via XOR mask trick." */
void set_unit_field1_lo(int16_t unit_index, int16_t value)
#else
int16_t set_unit_field1_lo(int16_t unit_index, int16_t value)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_index;
#ifndef __CASM__
  if (unit >= 0 && (uint16_t)unit < (uint16_t)COL_PATCH_MAX_UNITS) {
#endif
  /* @casm loc=al */
  uint8_t delta = (/* @casm form=imul loc=bx */ Unit[unit]).owner;
  delta ^= (uint8_t)value;
  delta &= 15;
  (/* @casm form=imul loc=bx */ Unit[unit]).owner ^= delta;
#ifndef __CASM__
  }
#endif
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_unit_type_capability.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x04FA8 seg=0x0427 size=470 save-regs=di,si locals="type_or_water, unit_type, @cache unit_offset" reg-locals="unit=si, accumulated=di" note="Accumulate query-specific counts, property totals and maxima along a linked unit chain." */
int16_t get_unit_type_capability(int16_t unit_index, enum UnitChainQuery query) {
  /* @casm loc=stack */ int16_t type_or_water;
  /* @casm loc=stack */ int16_t unit_type;
  /* @casm loc=si */ int16_t unit;
  /* @casm loc=di */ int16_t accumulated;
    /* @casm loc=stack */
    int16_t unit_offset;
    /* @casm loc=bx */
    int16_t scaled_index;
    /* @casm loc=bx */
    int16_t props_index;
    /* @casm loc=al */
    uint8_t contribution_byte;
    /* @casm loc=ax */
    int16_t contribution;
    unit = unit_index;
    /* @casm form=sub-zero */
    accumulated = 0;
    unit = find_unit_list_tail(unit);
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ unit < 0) goto done;
  scan:;
    // Retain the observed stack cache. Typed Unit[unit] accesses define
    // the actual C behavior independently of the target record stride.
    /* @casm form=cache-index */
    scaled_index = unit * 28;
    unit_offset = scaled_index;
    (void)unit_offset;
    {
      /* @casm loc=al */
      uint8_t raw_type = (/* @casm form=imul loc=bx */ Unit[unit]).type;
      /* @casm loc=ax form=sub-zero */
      int16_t kind = raw_type;
      unit_type = kind;
      type_or_water = kind;
    }
    /* @casm switch=dense form=switch-head branch=near pad=nop */
    switch (query) {
      case CHAIN_QUERY_SUM_CONSTRUCTION_BASE: goto sum_construction;
      case CHAIN_QUERY_COUNT_TYPE_2: goto count_type_2;
      case CHAIN_QUERY_COUNT_ALL: goto increment;
      case CHAIN_QUERY_COUNT_COMBAT_CLASS: goto combat_class;
      case CHAIN_QUERY_COUNT_TYPE_5: goto count_type_5;
      case CHAIN_QUERY_VETERAN_WEIGHTED_COUNT: goto veteran_count;
      case CHAIN_QUERY_NONSHIP_ATTACK_COUNT: goto nonship_count;
      case CHAIN_QUERY_TERRAIN_MATCHED_FIREPOWER: goto firepower;
      case CHAIN_QUERY_COUNT_TYPE_11: goto count_type_11;
      case CHAIN_QUERY_SUM_SHIP_CARGO: goto sum_cargo;
      case CHAIN_QUERY_MAX_ACTIVE_SHIP_CARGO: goto max_cargo;
      case CHAIN_QUERY_UNUSED_1:
      case CHAIN_QUERY_UNUSED_7:
      case CHAIN_QUERY_UNUSED_8:
      case CHAIN_QUERY_UNUSED_9:
      default: goto next;
    }
  sum_construction:;
      props_index = unit_type;
      contribution_byte = (/* @casm form=shift-add loc=bx */ UnitTypeProps[props_index]).construction_hammer_base;
  zero_extend:;
      /* @casm form=sub-zero */
      contribution = contribution_byte;
  add_value:;
      accumulated += contribution;
      /* @casm branch=near */
      goto next;
  count_type_2:;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 2) goto increment;
      /* @casm branch=near */
      goto next;
  increment:;
      /* @casm form=inc */
      ++accumulated;
      /* @casm branch=near pad=nop */
      goto next;
  combat_class:;
      /* @casm loc=dx */
      int16_t combat_kind = type_or_water;
      /* @casm polarity=fallthrough-else */
      if (combat_kind == 1) goto combat_bonus;
      /* @casm polarity=fallthrough-else */
      if (combat_kind != 4) goto combat_range;
  combat_bonus:;
      /* @casm form=inc */
      ++accumulated;
  combat_range:;
      /* @casm polarity=fallthrough-else */
      if (combat_kind == 6) goto increment;
      /* @casm polarity=fallthrough-else */
      if (combat_kind == 7) goto increment;
      /* @casm polarity=fallthrough-else */
      if (combat_kind == 8) goto increment;
      /* @casm form=share-tail branch=short polarity=fallthrough-else */
      if (combat_kind == 9) goto increment;
      goto next;
  count_type_5:;
      /* @casm form=share-tail branch=short polarity=fallthrough-else */
      if (type_or_water == 5) goto increment;
      goto next;
  veteran_count:;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 4) goto veteran_bonus;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 1) goto veteran_bonus;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).profession != 21) goto veteran_range;
  veteran_bonus:;
      /* @casm form=inc */
      ++accumulated;
  veteran_range:;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 6) goto increment;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 7) goto increment;
      /* @casm polarity=fallthrough-else */
      if (type_or_water == 8) goto increment;
      /* @casm form=share-tail branch=short polarity=fallthrough-else */
      if (type_or_water == 9) goto increment;
      /* @casm pad=nop */
      goto next;
  nonship_count:;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type < 13) goto non_ship;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type > 18) goto non_ship;
      /* @casm branch=near */
      goto next;
  non_ship:;
      props_index = unit_type;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=shift-add loc=bx */ UnitTypeProps[props_index]).combat_attack_base > 1) goto eligible;
      /* @casm branch=near */
      goto next;
  eligible:;
      /* @casm branch=near */
      goto increment;
  firepower:;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type < 13) goto land;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type > 18) goto land;
      type_or_water = 1;
      goto terrain_check;
  land:;
      type_or_water = 0;
  terrain_check:;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm order=rtl */ check_tile_is_ocean((/* @casm form=imul loc=bx */ Unit[unit]).x,
        (/* @casm form=imul loc=bx */ Unit[unit]).y)) != type_or_water) goto next;
      contribution = calc_unit_firepower(unit, 1);
      /* @casm branch=near pad=nop2 */
      goto add_value;
  count_type_11:;
      /* @casm form=share-tail branch=near polarity=fallthrough-else */
      if (type_or_water == 11) goto increment;
      /* @casm pad=nop */
      goto next;
  sum_cargo:;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type < 13) goto next;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type > 18) goto next;
      props_index = unit_type;
      contribution_byte = (/* @casm form=shift-add loc=bx */ UnitTypeProps[props_index]).cargo_capacity;
      /* @casm branch=near pad=nop */
      goto zero_extend;
  max_cargo:;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type < 13) goto next;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type > 18) goto next;
      /* @casm polarity=fallthrough-else */
      if (((/* @casm form=imul loc=bx */ Unit[unit]).flags & 0x80) == 0) goto capacity_check;
      /* @casm polarity=fallthrough-else */
      if ((/* @casm form=imul loc=bx */ Unit[unit]).type != 11) goto next;
  capacity_check:;
      props_index = unit_type;
      contribution_byte = (/* @casm form=shift-add loc=bx */ UnitTypeProps[props_index]).cargo_capacity;
      /* @casm form=sub-zero */
      contribution = contribution_byte;
      /* @casm polarity=fallthrough-else */
      if (contribution >= accumulated) goto capacity_done;
      contribution = accumulated;
  capacity_done:;
      accumulated = contribution;
  next:;
    unit = get_unit_prev_idx(unit);
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ unit >= 0) goto scan;
  done:;
    /* @casm pad=nop */
    return accumulated;
}

/* ── get_unit_terrain_region.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0517E size=34 save-regs=si note="Returns find_colony_at_tile(Unit[unit_idx].x, Unit[unit_idx].y)." */
int16_t get_unit_terrain_region(int16_t unit_idx) {
  /* @casm frame=bp save=si */
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm pad=nop */ return (/* @casm order=rtl */ find_colony_at_tile(Unit[unit].x, Unit[unit].y));
}

/* ── remove_all_units_in_chain.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x051A0 size=52 save-regs="di, si" */
void remove_all_units_in_chain(int16_t chain_head)
#else
int16_t remove_all_units_in_chain(int16_t chain_head)
#endif
{
  /* @casm loc=di */
  int16_t unit = chain_head;
  unit = find_unit_list_tail(unit);
  /* @casm form=or */
  if (unit >= 0) {
    do {
      /* @casm loc=si */
      int16_t previous = get_unit_prev_idx(unit);
      remove_unit(unit);
      if (unit < previous) {
        /* @casm form=dec */
        --previous;
      }
      unit = previous;
    } while (/* @casm form=or */ unit >= 0);
  }
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
int8_t col_patch_unit_route[COL_PATCH_MAX_UNITS];
uint8_t col_patch_unit_route_inited = 0;

static void col_patch_unit_route_ensure(void) {
  int i;
  if (col_patch_unit_route_inited) return;
  for (i = 0; i < COL_PATCH_MAX_UNITS; ++i) col_patch_unit_route[i] = -1;
  col_patch_unit_route_inited = 1;
}
#endif

/* ── get_unit_field15_lo.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x051D4 size=16 note="Returns low nibble of Unit[unit_index].profession (at 0x315B)." */
int16_t get_unit_field15_lo(int16_t unit_index) {
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  col_patch_unit_route_ensure();
  if (unit_index >= 0 && unit_index < COL_PATCH_MAX_UNITS) {
    int8_t r = col_patch_unit_route[unit_index];
    if (r >= 0 && ((uint8_t)r & 15U) == (Unit[unit_index].profession & 15U)) {
      return (int16_t)r;
    }
  }
#endif
  return Unit[unit_index].profession & 15;
}

/* ── set_unit_field15_lo.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x051E4 size=26 save-regs=si note="Sets low nibble of unit[index].field_15 via XOR trick." */
void set_unit_field15_lo(int16_t unit_index, int16_t value)
#else
int16_t set_unit_field15_lo(int16_t unit_index, int16_t value)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_index;
#ifndef __CASM__
  if (unit >= 0 && (uint16_t)unit < (uint16_t)COL_PATCH_MAX_UNITS) {
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
  col_patch_unit_route_ensure();
  col_patch_unit_route[unit] = (value >= 0 && value < 64) ? (int8_t)value : -1;
#endif
#endif
  /* @casm loc=al */
  uint8_t delta = (/* @casm form=imul loc=bx */ Unit[unit]).profession;
  delta ^= (uint8_t)value;
  delta &= 15;
  (/* @casm form=imul loc=bx */ Unit[unit]).profession ^= delta;
#ifndef __CASM__
  }
#endif
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_unit_field15_hi.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x051FE size=18 note="Returns high nibble of Unit[unit_index].profession, sign-extended." */
int16_t get_unit_field15_hi(int16_t unit_index) {
  /* @casm pad=nop */
  return (int8_t)Unit[unit_index].profession >> 4;
}

/* ── set_unit_field15_hi.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05210 size=32 save-regs=si note="Sets high nibble of unit[index].field_15, preserves low nibble." */
void set_unit_field15_hi(int16_t unit_index, int16_t value)
#else
int16_t set_unit_field15_hi(int16_t unit_index, int16_t value)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_index;
#ifndef __CASM__
  if (unit >= 0 && (uint16_t)unit < (uint16_t)COL_PATCH_MAX_UNITS) {
#endif
  /* @casm loc=al */
  uint8_t prof = (/* @casm form=imul loc=bx */ Unit[unit]).profession;
  prof &= 15;
  /* @casm loc=cl */
  uint8_t hi = (uint8_t)value;
  hi <<= 4;
  prof |= hi;
  (/* @casm form=imul loc=bx */ Unit[unit]).profession = prof;
#ifndef __CASM__
  }
#endif
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── unit_type_check_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05230 size=44 note="Returns 1 if unit type is 4, 5, 21, or 22. Otherwise 0." */
int16_t unit_type_check_a(int16_t unit_index) {
  /* @casm loc=bl */
  uint8_t raw_type = Unit[unit_index].type;
  /* @casm loc=bx */
  int16_t unit_type = raw_type;
  if (unit_type != 4 && unit_type != 5 && unit_type != 21 && unit_type != 22) {
    /* @casm form=sub-zero pad=nop */
    return 0;
  }
  /* @casm pad=nop */
  return 1;
}

/* ── unit_type_check_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0525C size=48 note="Returns 1 if unit type is 1, 4, 11, 20, or 22. Otherwise 0." */
int16_t unit_type_check_b(int16_t unit_index) {
  /* @casm loc=bl */
  uint8_t raw_type = Unit[unit_index].type;
  /* @casm loc=bx */
  int16_t unit_type = raw_type;
  if (unit_type != 1 && unit_type != 4 && unit_type != 11 && unit_type != 20 && unit_type != 22) {
    /* @casm form=sub-zero */
    return 0;
  }
  /* @casm pad=nop */
  return 1;
}

/* ── assign_and_select_best_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0528C size=162 save-regs="di, si" locals="cursor, scan_default, tile_y, tile_x, selected_ship, scratch" note="Promotes starting chain, scans the tile for ships (types 13..18), invokes their assignment helper, and moves the final chain back to the selected tile." */
int16_t assign_and_select_best_unit(int16_t chain_head) {
  /* @casm loc=stack */ int16_t cursor;
  /* @casm loc=stack */ int16_t scan_default;
  /* @casm loc=stack */ int16_t tile_y;
  /* @casm loc=stack */ int16_t tile_x;
  /* @casm loc=stack */ int16_t selected_ship;
  /* @casm loc=si */ int16_t scan_or_result = chain_head;
  /* @casm loc=di init=uninit */ int16_t ship_or_x;
  /* @casm loc=ax init=uninit */ int16_t active_unit;
  selected_ship = -1;
  promote_unit_in_stack(scan_or_result, 0);
  active_unit = find_unit_list_tail(scan_or_result);
  {
    /* @casm loc=bx form=imul */ uint16_t unit_offset = (uint16_t)active_unit * 28;
    /* @casm loc=ax */ uint16_t coord = recall_unit_x_bytes[unit_offset];
    tile_x = (int16_t)coord;
    coord = recall_unit_y_bytes[unit_offset];
    tile_y = (int16_t)coord;
  }
outer_loop:
  scan_default = 0;
  active_unit = find_or_report_unit_at_tile(tile_x, tile_y);
  cursor = active_unit;
  scan_or_result = scan_default;
  ship_or_x = selected_ship;
inner_loop:
  if (/* @casm form=or */ active_unit < 0) goto after_inner;
  {
    /* @casm loc=bx form=imul */ uint16_t unit_offset = (uint16_t)active_unit * 28;
    /* @casm loc=al */ uint8_t utype = visibility_unit_types[unit_offset];
    if (utype >= 13 && utype <= 18) {
      ship_or_x = cursor;
      assign_idle_units_to_work(ship_or_x);
      scan_or_result = 1;
    }
  }
  active_unit = get_unit_prev_idx(cursor);
  cursor = active_unit;
  if (/* @casm form=or */ scan_or_result == 0) goto inner_loop;
after_inner:
  selected_ship = ship_or_x;
  if (/* @casm form=or */ scan_or_result != 0) goto outer_loop;
  ship_or_x = tile_x;
  scan_or_result = find_or_report_unit_at_tile(ship_or_x, tile_y);
  move_and_continue_unit(selected_ship, ship_or_x, tile_y);
  /* @casm pad=nop */
  return scan_or_result;
}

/* ── disband_excess_sea_units.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0532E size=454 save-regs=di,si locals="slot_02, previous_unit, available_capacity, tile_unit_index, check_capacity_flag, saved_processing_guard, cached_unit_offset" note="Extracted from seg001." */
void disband_excess_sea_units(int16_t unit_idx)
#else
static void seg001_disband_excess_sea_units_impl(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t slot_02;
  /* @casm loc=stack */ int16_t previous_unit;
  /* @casm loc=stack */ int16_t available_capacity;
  /* @casm loc=stack */ int16_t tile_unit_index;
  /* @casm loc=stack */ int16_t check_capacity_flag;
  /* @casm loc=stack */ int16_t saved_processing_guard;
  /* @casm loc=stack */ int16_t cached_unit_offset;
  available_capacity = 0;
  {
    /* @casm loc=ax */ int16_t prev_guard = sea_unit_processing_guard;
    saved_processing_guard = prev_guard;
  }
  {
    /* @casm loc=ax */ int16_t one = 1;
    check_capacity_flag = one;
    sea_unit_processing_guard = one;
  }
  {
    /* @casm loc=si */ int16_t current_unit = unit_idx;
    /* @casm branch=near */ if (saved_processing_guard != 0) goto loc_53df;
    promote_unit_in_stack(current_unit, 0);
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)current_unit * 28;
      cached_unit_offset = (int16_t)uoff;
      if (desu_unit_order[uoff] != 2) goto loc_53df;
      check_capacity_flag = 0;
      {
        /* @casm loc=al */ uint8_t owner_delta = desu_unit_owner[uoff];
        owner_delta &= 15;
        owner_delta -= desu_unit_x[uoff];
        if (owner_delta == 20) goto loc_53df;
      }
      if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_tribe_at_tile(
        (/* @casm form=reuse-zero */ (uint16_t)desu_unit_x[uoff]),
        (uint16_t)desu_unit_y[uoff]
      )) >= 0) goto loc_53df;
    }
    {
      /* @casm loc=bx */ uint16_t uoff = (uint16_t)cached_unit_offset;
      /* @casm loc=ax */ uint16_t ux = desu_unit_x[uoff];
      /* @casm loc=di */ int16_t saved_x = (int16_t)ux;
      /* @casm loc=ax form=reuse-zero */ uint16_t uy = desu_unit_y[uoff];
      slot_02 = (int16_t)uy;
      move_unit_to_tile(current_unit, -4, -4);
      tile_unit_index = find_best_unit_at_tile(find_or_report_unit_at_tile(saved_x, slot_02));
      move_unit_to_tile(current_unit, saved_x, slot_02);
      if (tile_unit_index >= 0) {
        check_capacity_flag = 1;
      }
    }
loc_53df:
    if (check_capacity_flag != 0) {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)current_unit * 28;
      /* @casm loc=ax */ uint16_t saved_ax = uoff;
      /* @casm loc=bl */ uint8_t utype8 = desu_unit_type[uoff];
      /* @casm loc=di */ uint16_t uoff_di = saved_ax;
      /* @casm loc=ax */ uint16_t used_holds = desu_unit_holds[uoff_di];
      /* @casm loc=bx */ uint16_t toff = utype8;
      /* @casm loc=cx */ uint16_t tcopy = toff;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      /* @casm loc=cx */ int16_t cap = (int16_t)(uint16_t)desu_type_max_holds[toff];
      cap -= (int16_t)used_holds;
      available_capacity = cap;
    }
    {
      /* @casm loc=ax */ int16_t tail = find_unit_list_tail(current_unit);
      /* @casm loc=di */ int16_t chain_value = tail;
      if (chain_value == current_unit) {
        chain_value = get_unit_prev_idx(tail);
      }
      move_unit_to_tile(current_unit, -2, -2);
      current_unit = chain_value;
      /* @casm branch=near */ if (/* @casm form=or */ current_unit < 0) goto loc_54ea;
    }
loc_5436:
    previous_unit = get_unit_prev_idx(current_unit);
    {
      /* @casm loc=di form=sub-zero */ int16_t eligible = 0;
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)current_unit * 28;
      cached_unit_offset = (int16_t)uoff;
      if (desu_unit_order[uoff] == 1) {
        eligible = 1;
      }
      {
        /* @casm loc=ax */ int16_t check_ocean = (/* @casm form=imm8 */ ((uint16_t)eligible < 1));
        slot_02 = check_ocean;
      }
      if ((/* @casm form=or */ eligible == 0) && (int8_t)desu_unit_x[uoff] < 0) {
        slot_02 = eligible;
        {
          /* @casm loc=al */ uint8_t owner_delta = desu_unit_owner[uoff];
          owner_delta &= 15;
          owner_delta -= desu_unit_x[uoff];
          if (owner_delta != 20 || desu_unit_order[uoff] == 1) {
            eligible = 1;
          }
        }
      }
      if (slot_02 != 0) {
        if (/* @casm form=or */ (/* @casm form=far order=rtl */ check_tile_is_ocean(
          (/* @casm form=reuse-zero */ (uint16_t)desu_unit_x[uoff]),
          (uint16_t)desu_unit_y[uoff]
        )) != 0) {
          eligible = 1;
        }
      }
      {
        /* @casm loc=bx */ uint16_t uoff2 = (uint16_t)cached_unit_offset;
        /* @casm loc=bx */ uint16_t toff = desu_unit_type[uoff2];
        /* @casm loc=ax */ uint16_t tcopy = toff;
        toff <<= 1;
        toff += tcopy;
        toff <<= 1;
        toff += tcopy;
        toff <<= 1;
        /* @casm loc=ax */ int16_t size = (int16_t)(uint16_t)desu_type_cargo_size[toff];
        slot_02 = size;
        if (size <= available_capacity && (/* @casm form=or */ eligible != 0)) {
          available_capacity -= size;
          {
            /* @casm loc=bx */ uint16_t uoff3 = (uint16_t)cached_unit_offset;
            desu_unit_order[uoff3] = 1;
          }
          move_unit_to_tile(current_unit, -2, -2);
        }
      }
    }
    current_unit = previous_unit;
    /* @casm branch=near */ if (/* @casm form=or */ current_unit >= 0) goto loc_5436;
  }
loc_54ea:
  {
    /* @casm loc=ax */ int16_t restored = saved_processing_guard;
    sea_unit_processing_guard = restored;
  }
  return;
}
#ifndef __CASM__
int16_t disband_excess_sea_units(int16_t arg_0) {
  seg001_disband_excess_sea_units_impl(arg_0);
  return 0;
}
#endif

/* ── chain_has_native_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x054F4 size=66 save-regs="di, si" locals="uint8_t unit_type" note="Returns nonzero if chain contains a ship (type 13..18); legacy symbol does not imply native owner." */
int16_t chain_has_native_unit(int16_t chain_head) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ uint8_t unit_type;
  /* @casm loc=si */ int16_t unit;
  /* @casm loc=di */ int16_t found;
  /* @casm loc=al */ uint8_t type;
  unit = chain_head;
  /* @casm form=sub-zero */ found = 0;
  unit = find_unit_list_tail(unit);
  if (/* @casm form=or */ unit < 0) goto finish;
visit_unit:
  if (/* @casm form=or */ found != 0) goto finish;
  type = Unit[unit].type;
  unit_type = type;
  if (type < 13) goto advance;
  if (type > 18) goto advance;
  found = 1;
advance:
  unit = get_unit_prev_idx(unit);
  if (/* @casm form=or */ unit >= 0) goto visit_unit;
finish:
  return found;
}

/* ── set_chain_movement_status.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05536 size=48 save-regs="di, si" */
void set_chain_movement_status(int16_t chain_head, int16_t order_value)
#else
int16_t set_chain_movement_status(int16_t chain_head, int16_t order_value)
#endif
{
  /* @casm loc=si */
  int16_t unit = chain_head;
  unit = find_unit_list_tail(unit);
  /* @casm form=or */
  if (unit >= 0) {
    /* @casm loc=di */
    int16_t order = order_value;
    do {
      /* @casm loc=ax */
      int16_t order_word = order;
      Unit[unit].order = (uint8_t)order_word;
      unit = get_unit_prev_idx(unit);
    } while (/* @casm form=or */ unit >= 0);
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── assign_or_detach_unit.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05566 size=58 save-regs=si locals="uint8_t unit_type" note="Ship-type dispatch to assign_idle_units_to_work; otherwise move to (-2,-2)." */
void assign_or_detach_unit(int16_t unit_idx)
#else
int16_t assign_or_detach_unit(int16_t unit_idx)
#endif
{
  /* @casm frame=enter save=si */
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=al */ uint8_t type;
  /* @casm loc=stack */ uint8_t unit_type;
  if (/* @casm form=or */ unit < 0) goto done;
  type = (/* @casm form=imul */ Unit[unit]).type;
  unit_type = type;
  if (type < 13) goto detach;
  if (type > 18) goto detach;
  assign_idle_units_to_work(unit);
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
detach:
  move_unit_to_tile(unit, -2, -2);
done:
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}

/* ── check_unit_can_be_damaged.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x055A0 size=128 reg-args=ax save-regs="di, si" locals=record_slot note="Extracted from seg001." */
int16_t check_unit_can_be_damaged(int16_t unit_idx)
#else
static int16_t seg001_check_unit_can_be_damaged_impl(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t record_slot;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=di form=sub-zero */ int16_t result_flag = 0;
  /* @casm loc=bx init=uninit */ uint16_t record_offset;
  if (/* @casm form=or */ unit < 0) goto invalid_unit;
  if ((int16_t)unit_count <= unit) goto invalid_unit;
  /* @casm form=imul */ record_offset = (uint16_t)unit * 28;
  record_slot = (int16_t)record_offset;
  {
    /* @casm loc=ax */ uint16_t y_coord = damage_unit_y[record_offset];
    /* @casm loc=ax */
    int16_t in_bounds = (/* @casm order=rtl */ damage_check_bounds_byte_x(damage_unit_x[record_offset], y_coord));
    if (/* @casm form=or */ in_bounds == 0) goto invalid_unit;
  }
  record_offset = (uint16_t)record_slot;
  {
    /* @casm loc=al */ uint8_t owner = damage_unit_owner[record_offset];
    owner &= 15;
    if (owner != active_nation) goto reject_checked;
  }
  if (damage_unit_orders[record_offset] == 1) goto reject_checked;
  if (damage_unit_orders[record_offset] == 6) goto reject_checked;
  if ((vulnerable_unit_flags[record_offset] & 128) == 0) goto check_strength;
  if (vulnerable_unit_type[record_offset] != 11) goto reject_checked;
check_strength:
  {
    /* @casm loc=al */ uint8_t movement_budget = (uint8_t)get_unit_combat_strength(unit);
    record_offset = (uint16_t)record_slot;
    if (vulnerable_unit_moves[record_offset] >= movement_budget) goto reject_checked;
  }
  result_flag = 1;
  /* @casm pad=nop */
  return result_flag;
reject_checked:
  /* @casm form=sub-zero */ result_flag = 0;
invalid_unit:
  return result_flag;
}
#ifndef __CASM__
int16_t check_unit_can_be_damaged(void) {
  return seg001_check_unit_can_be_damaged_impl(seg001_reg_ax);
}
#endif

/* ── check_unit_is_vulnerable.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05620 size=96 reg-args=ax save-regs="di, si" locals="uint16_t saved_offset" note="Extracted from seg001." */
int16_t check_unit_is_vulnerable(int16_t unit_idx)
#else
static int16_t seg001_check_unit_is_vulnerable_impl(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ uint16_t saved_offset;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=bx form=sub-zero */ uint16_t index_or_result = 0;
  /* @casm loc=di init=uninit */ uint16_t record_offset;
  if (/* @casm form=or */ unit < 0) goto invalid_unit;
  if ((int16_t)unit_count <= unit) goto invalid_unit;
  /* @casm form=imul */ record_offset = (uint16_t)unit * 28;
  saved_offset = record_offset;
  if ((int8_t)vulnerable_unit_x[record_offset] < 0) goto invalid_unit;
  index_or_result = record_offset;
  {
    /* @casm loc=al */ uint8_t owner = vulnerable_unit_owner[index_or_result];
    owner &= 15;
    if (owner != active_nation) goto failed;
  }
  if ((vulnerable_unit_flags[index_or_result] & 0x80) == 0) goto check_budget;
  if (vulnerable_unit_type[index_or_result] != 11) goto failed;
check_budget:
  {
    /* @casm loc=al */ uint8_t movement_budget = (uint8_t)get_unit_combat_strength(unit);
    index_or_result = saved_offset;
    if (vulnerable_unit_moves[index_or_result] >= movement_budget) goto failed;
  }
  index_or_result = 1;
  /* @casm pad=nop */
  return index_or_result;
failed:
  /* @casm form=sub-zero */ index_or_result = 0;
invalid_unit:
  return index_or_result;
}
#ifndef __CASM__
int16_t check_unit_is_vulnerable(void) {
  return seg001_check_unit_is_vulnerable_impl(seg001_reg_ax);
}
#endif

/* ── check_unit_is_attackable.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05680 size=144 reg-args=ax save-regs="di, si" locals=record_slot note="Extracted from seg001." */
int16_t check_unit_is_attackable(int16_t unit_idx)
#else
static int16_t seg001_check_unit_is_attackable_impl(int16_t unit_idx)
#endif
{
  /* @casm loc=stack */ int16_t record_slot;
  /* @casm loc=si */ int16_t unit = unit_idx;
  /* @casm loc=di form=sub-zero */ int16_t result_flag = 0;
  /* @casm loc=bx init=uninit */ uint16_t record_offset;
  if (/* @casm form=or */ unit < 0) goto invalid_unit;
  if ((int16_t)unit_count <= unit) goto invalid_unit;
  /* @casm form=imul */ record_offset = (uint16_t)unit * 28;
  record_slot = (int16_t)record_offset;
  {
    /* @casm loc=ax */ uint16_t y_coord = damage_unit_y[record_offset];
    /* @casm loc=ax */
    int16_t in_bounds = (/* @casm order=rtl */ damage_check_bounds_byte_x(damage_unit_x[record_offset], y_coord));
    if (/* @casm form=or */ in_bounds != 0) goto check_owner;
  }
  record_offset = (uint16_t)record_slot;
  if (damage_unit_orders[record_offset] != 2) goto invalid_unit;
  {
    /* @casm loc=al */ uint8_t diff = damage_unit_owner[record_offset];
    diff &= 15;
    diff -= damage_unit_x[record_offset];
    if (diff != 20) goto invalid_unit;
  }
check_owner:
  record_offset = (uint16_t)record_slot;
  {
    /* @casm loc=al */ uint8_t owner = damage_unit_owner[record_offset];
    owner &= 15;
    if (owner != active_nation) goto invalid_unit;
  }
  if (damage_unit_orders[record_offset] == 1) goto invalid_unit;
  if (damage_unit_orders[record_offset] == 6) goto invalid_unit;
  if ((vulnerable_unit_flags[record_offset] & 128) == 0) goto check_strength;
  if (vulnerable_unit_type[record_offset] != 11) goto invalid_unit;
check_strength:
  {
    /* @casm loc=al */ uint8_t movement_budget = (uint8_t)get_unit_combat_strength(unit);
    record_offset = (uint16_t)record_slot;
    if (vulnerable_unit_moves[record_offset] >= movement_budget) goto invalid_unit;
  }
  result_flag = 1;
invalid_unit:
  /* @casm pad=nop */
  return result_flag;
}
#ifndef __CASM__
int16_t check_unit_is_attackable(void) {
  return seg001_check_unit_is_attackable_impl(seg001_reg_ax);
}
#endif

/* ── find_next_visible_unit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05710 size=84 reg-args=ax save-regs="di, si" locals="last_candidate, scratch" note="Scan the unit array circularly after the requested index until a unit has nonzero visibility range, or return -1 after a full rotation." */
int16_t find_next_visible_unit(int16_t after) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t last_candidate;
  /* @casm loc=ax */ int16_t candidate = after;
  /* @casm loc=dx */ int16_t last;
  /* @casm loc=si */ int16_t unit;
  /* @casm loc=di */ int16_t visibility;
  if (/* @casm form=dir-rm */ (int16_t)unit_count <= candidate) goto invalid;
  if (/* @casm form=or */ candidate < 0) goto invalid;
  last = candidate;
  goto scan_start;
invalid:
  candidate = -1;
  last = (int16_t)unit_count;
  /* @casm form=dec */ --last;
  if (unit_count == 0) goto finish;
scan_start:
  last_candidate = last;
  unit = candidate;
scan:
  /* @casm form=inc */ ++unit;
  if (/* @casm form=dir-rm */ (int16_t)unit_count > unit) goto visibility_check;
  /* @casm form=sub-zero */ unit = 0;
visibility_check:
  visibility = calc_unit_visibility_range_ax(unit);
  if (/* @casm form=or */ visibility != 0) goto result_check;
  if (/* @casm form=dir-rm */ last_candidate != unit) goto scan;
result_check:
  if (/* @casm form=or */ visibility == 0) goto not_found;
  return unit;
not_found:
  candidate = -1;
finish:
  /* @casm pad=nop */ return candidate;
}

/* ── find_nearest_unit_of_nation.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05764 size=106 save-regs=di,si locals="slot_02, best_distance, best_unit" note="Extracted from seg001." */
int16_t find_nearest_unit_of_nation(int16_t nation, int16_t excluded_unit, int16_t tile_x, int16_t tile_y)
#else
static int16_t seg001_find_nearest_unit_of_nation_impl(int16_t nation, int16_t excluded_unit, int16_t tile_x, int16_t tile_y)
#endif
{
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t best_distance;
  /* @casm loc=stack */ int16_t best_unit;
  /* @casm loc=si */ int16_t unit_index;
  /* @casm loc=di */ uint8_t *owner_cursor;
  /* @casm loc=al */ uint8_t owner;
  /* @casm loc=ax */ int16_t distance;
  /* @casm loc=ax */ int16_t result;

  best_unit = -1;
  best_distance = 9999;
  /* @casm form=sub-zero */ unit_index = 0;
  if (/* @casm form=dir-rm */ (int16_t)unit_count <= unit_index) goto finish_scan;
  owner_cursor = unit_field_1;

scan_unit:
  owner = *owner_cursor & 15;
  if (owner != (uint8_t)nation) goto next_unit;
  if (excluded_unit == unit_index) goto next_unit;
  distance = (/* @casm order=rtl */ nearest_distance_components(
      -(owner_cursor[-3] - tile_x),
      -(owner_cursor[-2] - tile_y)));
  if (distance > best_distance) goto next_unit;
  best_unit = unit_index;
  best_distance = distance;

next_unit:
  owner_cursor += 28;
  /* @casm form=inc */ ++unit_index;
  if (/* @casm form=dir-rm */ (int16_t)unit_count > unit_index) goto scan_unit;

finish_scan:
  result = best_distance;
  nearest_unit_distance = result;
  result = best_unit;
  /* @casm pad=nop */ return result;
}
#ifndef __CASM__
int16_t find_nearest_unit_of_nation(void) {
  return seg001_find_nearest_unit_of_nation_impl(seg001_reg_ax, seg001_reg_dx, seg001_reg_bx, seg001_reg_cx);
}
#endif

/* ── update_unit_field_02.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x057CE seg=0x0427 size=26 save-regs=si note="Sets the spent movement byte from the unit budget helper at 0x48CA (legacy combat_strength alias)." */
void update_unit_field_02(int16_t unit_index)
#else
int16_t update_unit_field_02(int16_t unit_index)
#endif
{
  /* @casm loc=si */
  int16_t unit = unit_index;
#ifndef __CASM__
  if (unit >= 0 && (uint16_t)unit < (uint16_t)COL_PATCH_MAX_UNITS) {
#endif
  /* @casm loc=al */
  uint8_t spent = (uint8_t)get_unit_combat_strength(unit);
  Unit[unit].moves_spent = spent;
#ifndef __CASM__
  }
#endif
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── count_active_european_powers.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x057E8 size=66 locals=flag_count note="Counts nonzero current-colony flag bits 0,1,2. Legacy routine name is not a nation-count query." */
int16_t count_active_european_powers(void) {
  int16_t flag_count;
  {
    /* @casm loc=ax form=sub-zero */
    int16_t flag = 0;
    flag_count = flag;
    flag = get_colony_flag_bit_cur(flag);
    /* @casm form=or */
    if (flag != 0) {
      flag_count = 1;
    }
  }
  /* @casm form=or */
  if (get_colony_flag_bit_cur(1) != 0) {
    /* @casm form=inc */
    ++flag_count;
  }
  /* @casm form=or */
  if (get_colony_flag_bit_cur(2) != 0) {
    /* @casm form=inc */
    ++flag_count;
  }
  return flag_count;
}

/* ── calc_unit_firepower.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0582A seg=0x057E size=276 locals="firepower, combat_side, base_strength" note="Extracted from seg001." */
int16_t calc_unit_firepower(int16_t unit_idx, int16_t attack_mode) {
  /* @casm loc=stack */ int16_t firepower;
  /* @casm loc=stack */ int16_t combat_side;
  /* @casm loc=stack */ int16_t base_strength;
  {
    /* @casm loc=ax */ uint16_t mode_bit = (/* @casm form=imm8 */ ((uint16_t)attack_mode >= 1));
    /* @casm loc=bx */ uint16_t side = (/* @casm form=imm8 */ ((uint16_t)attack_mode < 1));
    combat_side = (int16_t)side;
    firepower_side_flags_words[side] |= mode_bit;
  }
  {
    /* @casm loc=al init=uninit */ uint8_t raw_strength;
    if (attack_mode == 0) goto defense_strength;
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      /* @casm loc=bx */ uint16_t toff = fp_unit_type[uoff];
      /* @casm loc=ax */ uint16_t tcopy = toff;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      raw_strength = fp_type_attack[toff];
    }
    /* @casm branch=short */ goto save_strength;
defense_strength:
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      /* @casm loc=bx */ uint16_t toff = fp_unit_type[uoff];
      /* @casm loc=ax */ uint16_t tcopy = toff;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      raw_strength = fp_type_defense[toff];
    }
save_strength:
    base_strength = (int16_t)(uint16_t)raw_strength;
  }
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    if (fp_unit_type[uoff] == 11 && (fp_unit_flags[uoff] & 0x80) != 0) {
      base_strength -= 2;
    }
  }
  {
    /* @casm loc=ax */ int16_t cur_fp = base_strength;
    firepower_base_by_side[combat_side] = cur_fp;
    cur_fp <<= 3;
    firepower = cur_fp;
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      if (fp_unit_type[uoff] == 1) goto veteran_check;
      if (fp_unit_type[uoff] != 4) goto drake_check;
    }
veteran_check:
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      if (fp_unit_profession[uoff] != 21) goto drake_check;
    }
    cur_fp >>= 1;
    firepower += cur_fp;
    FirepowerSideFlags[combat_side].low_flags |= 2;
  }
drake_check:
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    if (fp_unit_type[uoff] == 16) {
      if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(
        (/* @casm form=imm16 */ ((uint16_t)fp_unit_owner[uoff] & 15)), 13
      )) != 0) {
        /* @casm loc=ax */ int16_t fp = firepower;
        fp >>= 1;
        firepower += fp;
        FirepowerSideFlags[combat_side].high_flags |= 0x40;
      }
    }
  }
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    if (fp_unit_type[uoff] >= 13 && fp_unit_type[uoff] <= 18) {
      /* @casm loc=al */ uint8_t dmg = fp_unit_damage[uoff];
      /* @casm loc=cl form=wide-copy */ uint8_t saved_dmg = dmg;
      firepower -= (int16_t)(uint16_t)dmg;
      if (/* @casm form=or */ saved_dmg != 0) {
        FirepowerSideFlags[combat_side].low_flags |= 4;
      }
    }
  }
  return firepower;
}

/* ── calc_ai_combat_score.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0593E size=502 locals="target_nation, defer_terrain_bonus, slot_06, slot_08, movement_cost, tile_x, tile_y, native_context, terrain_type, slot_14, slot_16, defense_score" note="Extracted from seg001." */
int16_t calc_ai_combat_score(int16_t attacker_index, int16_t target_index) {
  /* @casm loc=stack */ int16_t target_nation;
  /* @casm loc=stack */ int16_t defer_terrain_bonus;
  /* @casm loc=stack */ int16_t movement_cost;
  /* @casm loc=stack */ int16_t tile_x;
  /* @casm loc=stack */ int16_t tile_y;
  /* @casm loc=stack */ int16_t native_context;
  /* @casm loc=stack */ int16_t terrain_type;
  /* @casm loc=stack */ int16_t defense_score;
  {
    /* @casm loc=bx form=imul */ uint16_t aoff = (uint16_t)attacker_index * 28;
    /* @casm loc=ax */ uint16_t ax0 = combat_unit_x[aoff];
    tile_x = (int16_t)ax0;
    /* @casm form=reuse-zero */ ax0 = combat_unit_y[aoff];
    tile_y = (int16_t)ax0;
  }
  {
    /* @casm loc=bx form=imul */ uint16_t toff = (uint16_t)target_index * 28;
    /* @casm loc=ax */ uint16_t tn = /* @casm form=imm16 */ ((uint16_t)combat_unit_owner[toff] & 15);
    target_nation = (int16_t)tn;
  }
  movement_cost = calc_unit_movement_cost(attacker_index, 0);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    defense_score = zero;
    combat_deferred_terrain_cost = zero;
  }
  if (/* @casm form=or */ combat_european_at_tile(tile_x, tile_y) < 0) goto loc_59e2;
  defense_score = 2;
  {
    /* @casm loc=ax */ int16_t context = combat_lookup_native_context(tile_x, tile_y);
    native_context = context;
    combat_native_context = context;
    /* @casm loc=bx form=imul */ uint16_t troff = (uint16_t)context * 18;
    /* @casm loc=ax */ uint16_t nat = combat_tribe_nation[troff];
    /* @casm form=imm16 */ nat -= 4;
    /* @casm loc=bx form=imul */ uint16_t row = nat * 78;
    if (colony_ship_type[row] >= 2) {
      defense_score = 4;
      combat_defense_flags |= 0x10;
    }
  }
  if (((/* @casm form=imul */ Tribe[native_context]).state & 4) != 0) {
    defense_score <<= 1;
    combat_defense_flags |= 0x20;
  }
  combat_defense_flags |= 0x08;
  /* @casm branch=near pad=nop */ goto loc_5afe;
loc_59e2:
  if (/* @casm form=or */ combat_indian_nation_at_tile(tile_x, tile_y) < 0) goto loc_5a20;
  {
    /* @casm loc=ax */ int16_t colony = combat_colony_at_coords(tile_x, tile_y);
    combat_target_colony = colony;
    (/* @casm form=far */ select_colony(colony));
  }
  {
    /* @casm loc=ax */ int16_t variants = count_type_variants();
    /* @casm form=inc */ ++variants;
    variants <<= 1;
    defense_score += variants;
  }
  combat_defense_flags |= 0x40;
  /* @casm branch=near */ goto loc_5afe;
loc_5a20:
  terrain_type = combat_terrain_type(tile_x, tile_y);
  {
    /* @casm loc=al */ uint8_t owner = (/* @casm form=imul */ Unit[attacker_index]).owner & 15;
    if (owner >= 4) goto loc_5a5d;
  }
  if (target_nation >= 4) goto loc_5a74;
  if (((uint8_t)game_options & 1) == 0) goto loc_5a5d;
  if (target_nation >= 4) goto loc_5a5d;
  if ((/* @casm form=imul */ Player[target_nation]).control == 0) goto loc_5a74;
loc_5a5d:
  defense_score += (/* @casm form=shift */ CombatTerrainCost[terrain_type]).cost;
  combat_defense_flags |= 0x80;
  /* @casm branch=near */ goto loc_5afe;
loc_5a74:
  defer_terrain_bonus = 1;
  if (target_nation >= 4) goto loc_5ad4;
  if ((/* @casm form=imul */ Player[target_nation]).control != 0) goto loc_5ad4;
  if (/* @casm form=or */ combat_indian_nation_at_tile(tile_x, tile_y) >= 0) goto loc_5ab8;
  {
    /* @casm loc=bx form=imul */ uint16_t toff = (uint16_t)target_index * 28;
    if (/* @casm form=or */ (/* @casm order=rtl */ combat_indian_nation_at_tile(/* @casm form=reuse-zero */ (uint16_t)combat_unit_x[toff], (uint16_t)combat_unit_y[toff])) < 0) goto loc_5ae4;
  }
loc_5ab8:
  defer_terrain_bonus = 0;
  defense_score += (/* @casm form=shift */ CombatTerrainCost[terrain_type]).cost;
  combat_defense_flags |= 0x80;
  /* @casm branch=short pad=nop */ goto loc_5ae4;
loc_5ad4:
  if ((/* @casm form=imul */ Unit[attacker_index]).order == 6) {
    defer_terrain_bonus = 0;
  }
loc_5ae4:
  if (defer_terrain_bonus != 0) {
    combat_deferred_terrain_cost = (/* @casm form=shift */ CombatTerrainCost[terrain_type]).cost;
    combat_context_flags |= 0x80;
  }
loc_5afe:
  {
    /* @casm loc=bx form=imul */ uint16_t aoff = (uint16_t)attacker_index * 28;
    if (combat_unit_order[aoff] == 6 &&
        (combat_unit_type[aoff] < 13 || combat_unit_type[aoff] > 18) &&
        defense_score < 5) {
      /* @casm form=imm8 */ defense_score += 2;
      combat_patrol_flags |= 0x20;
    }
  }
  {
    /* @casm loc=ax */ int16_t adjusted_score = defense_score;
    /* @casm form=imm16 */ adjusted_score += 4;
    /* @casm wide=dx:ax */ int32_t product = (int32_t)adjusted_score * (int32_t)movement_cost;
    return (int16_t)product >> 2;
  }
}

/* ── colony_flag_byte_get.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05B34 seg=0x05B3 size=46 save-regs=si locals=2 note="Reads flag byte from dual-stride colony table. colony_id>=4 uses stride 78, else stride 316." */
uint16_t colony_flag_byte_get(int16_t colony_id, int16_t flag_byte_index) {
  if (colony_id >= 4) {
    /* @casm loc=si form=imul */
    int16_t offset = colony_id * 78;
    /* @casm loc=bx */
    int16_t index = flag_byte_index;
    /* @casm pad=nop */
#ifdef __CASM__
    return (uint16_t)colony_flag_byte_get_high_table[offset + index];
#else
    return (uint16_t)CASM_DS_U8((uint16_t)(0x59D8u + (uint16_t)offset + (uint16_t)index));
#endif
  }
  {
    /* @casm loc=si form=imul */
    int16_t offset = colony_id * 316;
    /* @casm loc=bx */
    int16_t index = flag_byte_index;
    /* @casm pad=nop */
#ifdef __CASM__
    return (uint16_t)colony_flag_byte_get_low_table[offset + index];
#else
    return (uint16_t)CASM_DS_U8((uint16_t)(0x883Cu + (uint16_t)offset + (uint16_t)index));
#endif
  }
}

/* ── colony_flag_byte_set.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05B62 size=52 save-regs=si note="Sets flag byte in dual-stride colony table. Returns the written value." */
int16_t colony_flag_byte_set(int16_t colony_id, int16_t flag_byte_index, int16_t new_value) {
  if (colony_id >= 4) {
    /* @casm loc=al */
    uint8_t byte_value = (uint8_t)new_value;
    /* @casm loc=si form=imul */
    int16_t offset = colony_id * 78;
    /* @casm loc=bx */
    int16_t index = flag_byte_index;
#ifdef __CASM__
    colony_flag_byte_set_high_table[offset + index] = byte_value;
#else
    CASM_DS_U8((uint16_t)(0x59D8u + (uint16_t)offset + (uint16_t)index)) = byte_value;
#endif
    return new_value;
  }
  {
    /* @casm loc=al */
    uint8_t byte_value = (uint8_t)new_value;
    /* @casm loc=si form=imul */
    int16_t offset = colony_id * 316;
    /* @casm loc=bx */
    int16_t index = flag_byte_index;
#ifdef __CASM__
    colony_flag_byte_set_low_table[offset + index] = byte_value;
#else
    CASM_DS_U8((uint16_t)(0x883Cu + (uint16_t)offset + (uint16_t)index)) = byte_value;
#endif
    /* @casm pad=nop */
    return new_value;
  }
}

/* ── colony_flag_or_set.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05B96 size=106 locals="result_a, result_b" note="OR bits into colony flag byte (dual-stride write)." */
int16_t colony_flag_or_set(int16_t colony_id, int16_t field_idx, int16_t mask) {
  int16_t result_a;
  int16_t result_b;
  {
    /* @casm loc=ax */
    int16_t bits = colony_flag_byte_get(colony_id, field_idx);
    bits |= mask;
    result_a = colony_flag_byte_set(colony_id, field_idx, bits);
  }
  {
    /* @casm loc=ax */
    int16_t bits = colony_flag_byte_get(field_idx, colony_id);
    bits |= mask;
    bits = colony_flag_byte_set(field_idx, colony_id, bits);
    result_b = bits;
    bits &= mask;
    /* @casm loc=cx */
    int16_t masked = mask;
    masked &= result_a;
    if (bits != masked) notify_flag_mirror(0x0202, result_a, result_b, mask);
  }
  /* @casm pad=nop */
  return result_a;
}

/* ── colony_flag_and_clear.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05C00 size=116 save-regs=si locals="result_a, result_b" note="Clear bits in colony flag byte (dual-stride write)." */
int16_t colony_flag_and_clear(int16_t colony_id, int16_t field_idx, int16_t mask) {
  /* @casm loc=stack */ int16_t result_a;
  /* @casm loc=stack */ int16_t result_b;
  /* @casm loc=ax */ int16_t value_word = (int16_t)colony_flag_byte_get(colony_id, field_idx);
  /* @casm loc=cx */ int16_t inverse = mask;
  inverse = ~inverse;
  value_word &= inverse;
  /* @casm loc=si */ int16_t saved_inverse = inverse;
  result_a = (/* @casm stage=after-push */ colony_flag_byte_set(colony_id, field_idx, value_word));
  value_word = (int16_t)colony_flag_byte_get(field_idx, colony_id);
  saved_inverse &= value_word;
  value_word = colony_flag_byte_set(field_idx, colony_id, saved_inverse);
  result_b = value_word;
  value_word &= mask;
  inverse = result_a;
  inverse &= mask;
  if (value_word != inverse) {
    notify_flag_mirror(0x0212, result_a, result_b, mask);
  }
  /* @casm pad=nop */ return result_a;
}

/* ── append_unit_type_string.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05C74 seg=0x05B3 size=84 save-regs=si */
void append_unit_type_string(uint16_t unit_type, uint16_t capitalize_flag, uint8_t *buffer) {
  /* @casm save=si */
  if (unit_type == 3) {
    append_unit_type_format(buffer, unit_type_default_format);
    ovl_dispatch_50(buffer);
    if (capitalize_flag == 0) {
      /* @casm loc=bx */ uint8_t *first = buffer;
      /* @casm loc=si */ int16_t ch = (int8_t)*first;
      if ((numeric_prefix_char_class[ch] & 1) != 0) *first += 32;
    }
  }
  /* Preserve a direct word push from DS:unit_type_format_ids (0x8D42).
   * BX is a byte offset, and -14687 words is the signed 16-bit displacement. */
  /* @casm loc=bx */ uint16_t format_byte_offset = unit_type;
  format_byte_offset <<= 1;
#ifdef __CASM__
  (/* @casm order=rtl */ call_chain_0062_11B4((uint16_t)buffer, ((uint16_t *)format_byte_offset)[-14687]));
#else
  call_chain_0062_11B4(casm_ptr_to_ds16(buffer), (int16_t)unit_type_format_ids[unit_type]);
#endif
  /* @casm pad=nop */ return;
}

/* ── get_type_value_a_cached.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05CC8 size=72 note="Cached type value lookup (stride-6 at -0x7306, stride-2 at -0x72F6)." */
int16_t get_type_value_a_cached(int16_t type_index) {
  if (type_index >= 4) {
    /* @casm loc=bx */
    int16_t idx = type_index;
    return (/* @casm form=shift-add */ NationDisplayLookup[idx]).value_a;
  }
  if (((uint8_t)game_options & 1) != 0) {
    /* @casm loc=ax */
    int16_t nation = type_index;
    /* @casm form=dir-rm */
    if (display_lookup_primary_index == nation) {
      /* @casm pad=nop */
      return display_lookup_a_primary;
    }
    /* @casm form=dir-rm */
    if (display_lookup_secondary_index == nation) {
      /* @casm pad=nop */
      return display_lookup_a_secondary;
    }
  }
  /* @casm pad=nop */
  return nation_display_words[type_index];
}

/* ── get_type_value_b_cached.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05D10 seg=0x05B3 size=72 note="Cached type value lookup (stride-6 at -0x7304, stride-2 at -0x72F6)." */
int16_t get_type_value_b_cached(int16_t type_index) {
  if (type_index >= 4) {
    /* @casm loc=bx */
    int16_t idx = type_index;
    return (/* @casm form=shift-add */ NationDisplayLookup[idx]).value_b;
  }
  if (((uint8_t)game_options & 1) != 0) {
    /* @casm loc=ax */
    int16_t cached_index = display_lookup_primary_index;
    if (type_index == cached_index) {
      return display_lookup_b_primary;
    }
    cached_index = display_lookup_secondary_index;
    if (type_index == cached_index) {
      /* @casm pad=nop */
      return display_lookup_b_secondary;
    }
  }
  /* @casm pad=nop */
  return nation_display_words[type_index];
}

/* ── get_type_value_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05D58 size=38 note="Returns word from type lookup table (stride-6 for index>=4, stride-2 for index&lt;4)." */
int16_t get_type_value_a(int16_t type_index) {
  if (type_index >= 4) {
    /* @casm loc=bx */
    int16_t index = type_index;
    return (/* @casm form=shift-add */ NationDisplayLookup[index]).value_a;
  }
  /* @casm pad=nop */
  return nation_display_words[type_index];
}

/* ── get_type_value_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05D7E seg=0x05B3 size=38 note="Returns word from type lookup table (stride-6 for index>=4, stride-2 for index&lt;4)." */
int16_t get_type_value_b(int16_t type_index) {
  if (type_index >= 4) {
    /* @casm loc=bx */
    int16_t index = type_index;
    return (/* @casm form=shift-add */ NationDisplayLookup[index]).value_b;
  }
  /* @casm pad=nop */
  return nation_display_words[type_index];
}

/* ── get_colony_row_ptr.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05DA4 size=34 note="Returns colony row pointer: colony_id * 52 + 0x5426." */
int16_t get_colony_row_ptr(int16_t colony_id) {
  /* @casm loc=ax init=uninit */ int16_t offset;
  if (((uint8_t)game_options & 1) == 0) goto fallback;
  offset = display_lookup_secondary_index;
  if (colony_id != offset) goto fallback;
  /* @casm form=imul */ offset = display_lookup_primary_index * 52;
finish:
  offset += 0x5426;
  return offset;
fallback:
  /* @casm form=imul */ offset = colony_id * 52;
  /* @casm branch=short */ goto finish;
}

/* ── colony_set_current.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05DC6 size=44 note="Sets globals [0x8D52], [0x8D50], [0x8D4E] from colony_id. Clamps to [0,8)." */
void colony_set_current(int16_t colony_id)
#else
int16_t colony_set_current(int16_t colony_id)
#endif
{
    /* @casm frame=bp */
    /* @casm loc=ax */ int16_t original_id = colony_id;
    /* @casm form=moffs */ current_colony_id = original_id;
    if (/* @casm form=or */ original_id < 0) goto clamp;
    if (original_id < 8) goto valid;
  clamp:;
    colony_id = 0;
  valid:;
    /* @casm loc=ax */ int16_t row = colony_id;
    row += 4;
    /* @casm form=moffs */ current_colony_id_plus4 = row;
    /* @casm form=imul */ row = colony_id * 78;
    row += 0x5AD6;
    /* @casm form=moffs */ current_colony_row_ptr = row;
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
}

/* ── set_colony_by_route.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05DF2 size=56 note="Sets colony context from route table entry. Calls colony_set_current." */
void set_colony_by_route(int16_t route_index)
#else
int16_t set_colony_by_route(int16_t route_index)
#endif
{
    /* @casm loc=ax */ int16_t requested = route_index;
    /* @casm form=moffs */ trade_selected_value = requested;
    if (/* @casm form=or */ requested < 0) goto finish;
    if (/* @casm form=or */ requested < 0) goto clamp;
    if (/* @casm form=dir-rm */ (int16_t)tribe_count > requested) goto valid;
clamp:
    route_index = 0;
  valid:;
#ifdef __CASM__
    /* @casm loc=bx form=imul */ uint16_t route_offset = route_index * 18;
    route_offset += 0x54ec; /* Tribe array DS base, see types.casm. */
    /* @casm loc=bx */ struct Tribe *tribe = (struct Tribe *)route_offset;
#else
    struct Tribe *tribe = &Tribe[route_index];
    CASM_DS_U16(0x8D4A) = (uint16_t)(0x54ECu + (uint16_t)route_index * 18u);
#endif
    current_tribe = tribe;
    requested = tribe->nation;
    /* @casm form=imm16 */ requested -= 4;
    colony_set_current(requested);
finish:
    #ifdef __CASM__
    /* @casm pad=nop */ return;
    #else
    /* @casm pad=nop */ return 0;
    #endif
}

/* ── colony_ship_type_get.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05E2A seg=0x05DC size=56 locals=result note="Reads ship type byte, maps to tier 1/2/3." */
int16_t colony_ship_type_get(int16_t colony_id) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=ax */ int16_t ship_type = (uint16_t)colony_ship_type[(uint16_t)colony_id * 78];
  if (/* @casm form=or */ ship_type == 0) goto low_tier;
  /* @casm form=dec */ --ship_type;
  if (ship_type == 0) goto low_tier;
  /* @casm form=dec */ --ship_type;
  if (ship_type == 0) goto middle_tier;
  /* @casm branch=short */ goto high_tier;
low_tier:
  result = 1;
  return result;
middle_tier:
  result = 2;
  return result;
high_tier:
  result = 3;
  return result;
}

/* ── get_percent_tier.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05E62 size=62 locals=result returns=result note="Returns tier 0-3 based on percentage quartile boundaries (25,50,75)." */
int16_t get_percent_tier(int16_t percent) {
  /* @casm loc=stack */
  int16_t result;
  if (percent < 25) {
    result = 0;
    return result;
  }
  if (percent < 50) {
    result = 1;
    return result;
  }
  if (percent < 75) {
    result = 2;
    return result;
  }
  result = 3;
  return result;
}

/* ── get_2d_table_word.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05EA0 seg=0x05DC size=18 note="Returns word from 2D table at 0x5B1C, 39 cols per row." */
uint16_t get_2d_table_word(int16_t row, int16_t col) {
  /* @casm loc=bx form=imul */
  int16_t index = row * 39;
  index += col;
#ifdef __CASM__
  return table_2d_words[index];
#else
  return CASM_DS_U16((uint16_t)(0x5B1Cu + (uint16_t)index * 2u));
#endif
}

/* ── unit_type_check_c.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05EB2 size=42 note="Returns 0 for unit types 19,25,26,27,28. Returns 1 otherwise." */
int16_t unit_type_check_c(int16_t unit_type) {
  if (unit_type != 28) {
    if (unit_type != 19) {
      if (unit_type != 25) {
        if (unit_type != 26) {
          if (unit_type != 27) {
            return 1;
          }
        }
      }
    }
  }
  return 0;
}

/* ── select_colony.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x05EDC seg=0x05EB size=118 locals=slot_02 note="Sets game_state_ptr for colony, validates ownership, clears UI state." */
void select_colony(int16_t colony_id)
#else
int16_t select_colony(int16_t colony_id)
#endif
{
  /* @casm loc=stack */ int16_t slot_02;
  slot_02 = 0;
  {
    /* @casm loc=ax */ int16_t requested = colony_id;
    current_colony_flag_id = requested;
    if (/* @casm form=or */ requested < 0) goto clamp_id;
    if (requested < (int16_t)colony_count) goto valid_id;
  }
clamp_id:
  colony_id = 0;
  slot_02 = 1;
valid_id:
  {
    /* @casm loc=al */ uint8_t viewing = view_nation;
#ifdef __CASM__
    /* @casm loc=bx form=imul */ uint16_t col_off = (uint16_t)colony_id * 202;
    /* @casm form=imm16 */ col_off += 0x5D46;
    current_colony = (struct Colony *)col_off;
    if (/* @casm form=dir-rm */ ((struct Colony *)col_off)->nation == viewing) {
      viewing = 1;
    } else {
      /* @casm form=sub-zero */ viewing = 0;
    }
    if (/* @casm form=or */ viewing == 0) goto clear_owned;
    if (((struct Colony *)col_off)->nation >= 4) goto clear_owned;
    {
      /* @casm loc=ax */ uint16_t owner = ((struct Colony *)col_off)->nation;
      /* @casm loc=bx form=imul */ uint16_t player_off = owner * 52;
      if (/* @casm form=dir-rm */ select_colony_player_ctrl[player_off] != (uint8_t)0) goto clear_owned;
    }
#else
    struct Colony *col_ptr = &Colony[colony_id];
    CASM_DS_U16(0x8542) = (uint16_t)(0x5D46u + (uint16_t)colony_id * 202u);
    current_colony = col_ptr;
    if (col_ptr->nation == viewing) {
      viewing = 1;
    } else {
      viewing = 0;
    }
    if (viewing == 0) goto clear_owned;
    if (col_ptr->nation >= 4) goto clear_owned;
    {
      uint16_t owner = col_ptr->nation;
      uint16_t player_off = owner * 52;
      if (select_colony_player_ctrl[player_off] != (uint8_t)0) goto clear_owned;
    }
#endif
  }
  if (slot_02 != 0) goto clear_owned;
  selected_colony_is_owned = 1;
  /* @casm pad=nop */ goto reset_colony_cache;
clear_owned:
  selected_colony_is_owned = 0;
reset_colony_cache:
  colony_dissolved_flag = 0;
  tile_bonus_cache_valid = 0;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── find_best_adjacent_terrain.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05F52 size=160 locals="adj_x, adj_y, found, best_cost, idx, cost" note="Chooses in-bounds adjacent ocean tile with minimum visitor low-nibble cost; zero cost ranks as 16." */
int16_t find_best_adjacent_terrain(int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t adj_x;
  /* @casm loc=stack */ int16_t adj_y;
  /* @casm loc=stack */ int16_t found;
  /* @casm loc=stack */ int16_t best_cost;
  /* @casm loc=stack */ int16_t idx;
  /* @casm loc=stack */ int16_t cost;
    best_cost = -1;
    /* @casm loc=ax form=sub-zero */
    int16_t initial = 0;
    found = initial;
    idx = initial;
    /* @casm pad=nop */
    goto test_neighbor;
  scan_neighbor:;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d((adj_x = x_offsets[idx] + x),
                        (adj_y = y_offsets[idx] + y))) == 0) goto next_neighbor;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ check_tile_is_ocean(adj_x, adj_y) == 0) goto next_neighbor;
    found = 1;
    /* @casm loc=al */
    uint8_t raw_cost = screen_read_c_nibble(adj_x, adj_y);
    /* @casm loc=ax form=sub-zero */
    int16_t candidate = raw_cost;
    cost = candidate;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ candidate != 0) goto compare_cost;
    cost = 16;
  compare_cost:;
    /* @casm polarity=fallthrough-else */
    if (best_cost < 0) goto save_cost;
    /* @casm loc=ax */
    int16_t previous = best_cost;
    /* @casm polarity=fallthrough-else */
    if (cost >= previous) goto next_neighbor;
  save_cost:;
    best_cost = cost;
    best_adjacent_x = adj_x;
    best_adjacent_y = adj_y;
  next_neighbor:;
    /* @casm form=inc */
    ++idx;
  test_neighbor:;
    /* @casm branch=near polarity=fallthrough-else */
    if (idx < 8) goto scan_neighbor;
    /* @casm pad=nop */
    return found;
}

/* ── find_nearest_colony.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x05FF2 seg=0x05EB size=214 locals="best_distance, reserved_04, require_special_colony_flag, candidate_colony, reserved_0a, best_colony" note="Extracted from seg001." */
int16_t find_nearest_colony(int16_t tile_x, int16_t tile_y, int16_t nation_filter, int16_t region_filter) {
  /* @casm loc=stack */ int16_t best_distance;
  /* @casm loc=stack */ int16_t require_special_colony_flag;
  /* @casm loc=stack */ int16_t candidate_colony;
  /* @casm loc=stack */ int16_t best_colony;
    best_colony = -1;
    best_distance = 9999;
    require_special_colony_flag = 0;
    if (region_filter != -2) goto initialize_scan;
    require_special_colony_flag = 1;
    region_filter = /* @casm form=far */ find_colony_at_tile(tile_x, tile_y);
initialize_scan:
    candidate_colony = 0;
    /* @casm branch=near pad=nop */ goto scan_test;
scan_colony:
    if (nation_filter < 0) goto check_region;
    /* @casm loc=al */ uint8_t nation = (uint8_t)nation_filter;
    if (/* @casm form=dir-rm */ Colony[candidate_colony].nation != nation) goto next_colony;
check_region:
    if (region_filter < 0) goto check_required_flag;
    /* @casm loc=ax */ int16_t candidate_region = (/* @casm form=far order=rtl */ find_colony_at_tile(Colony[candidate_colony].x, (/* @casm form=cache-index loc=bx */ Colony[candidate_colony]).y));
    if (candidate_region != region_filter) goto next_colony;
check_required_flag:
    if (require_special_colony_flag == 0) goto score_candidate;
    if ((Colony[candidate_colony].production_bonus_flags & 64) == 0) goto next_colony;
  score_candidate:;
    /* @casm loc=ax */ int16_t distance = (/* @casm order=rtl */ nearest_distance_components(
        -(Colony[candidate_colony].x - tile_x), -((/* @casm form=cache-index loc=bx */ Colony[candidate_colony]).y - tile_y)));
    if (distance > best_distance) goto next_colony;
    /* @casm loc=cx */ int16_t selected = candidate_colony;
    best_colony = selected;
    best_distance = distance;
next_colony:
    /* @casm form=inc */ ++candidate_colony;
  scan_test:;
    /* @casm loc=ax */ int16_t count = colony_count;
    /* @casm branch=near */ if (candidate_colony < count) goto scan_colony;
    /* @casm loc=ax */ int16_t final_distance = best_distance;
    nearest_colony_distance = final_distance;
    select_colony(best_colony);
    /* @casm pad=nop */ return best_colony;
}

/* ── normalize_unit_type.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x060C8 size=20 note="Normalizes unit type: 28 → 19, all others pass through." */
int16_t normalize_unit_type(int16_t unit_type) {
  if (unit_type == 28) {
    unit_type = 19;
  }
  /* @casm pad=nop */
  return unit_type;
}

/* ── get_unit_table_a.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x060DC size=22 note="Looks up the basic profession name resource ID in UnitTypeTable after normalizing the type." */
int16_t get_unit_table_a(int16_t unit_type) {
  /* @casm loc=ax */
  int16_t normalized_type = normalize_unit_type(unit_type);
  /* @casm pad=nop */
  return UnitTypeTable[normalized_type].base_name_resource_index;
}

/* ── get_unit_table_b.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x060F2 size=22 note="Looks up the expert plural profession name resource ID in UnitTypeTable after normalizing the type." */
int16_t get_unit_table_b(int16_t unit_type) {
  /* @casm loc=ax */
  int16_t normalized_type = normalize_unit_type(unit_type);
  /* @casm pad=nop */
  return UnitTypeTable[normalized_type].expert_plural_name_resource_index;
}

/* ── colony_goto_xy.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x06108 size=28 note="Reads colony x,y coordinates and calls find_colony_at_tile." */
int16_t colony_goto_xy(int16_t colony_id) {
  /* @casm loc=bx form=imul */
  int16_t colony_offset = colony_id * 202;
  /* @casm pad=nop */
  return (/* @casm order=rtl */ find_colony_at_tile(unit_x_coords[colony_offset], unit_y_coords[colony_offset]));
}

/* ── calc_colony_rebel_percent.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x06124 size=142 locals="_unused02, _unused04, adjusted_pct, _unused08, raw_pct" compact=v2 note="Read-only signed rebel ratio with a conditional 20-point nation bonus and an upper clamp of 100." */
int16_t calc_colony_rebel_percent(void) {
  /* @casm loc=stack */ int16_t adjusted_pct;
  /* @casm loc=stack */ int16_t raw_pct;
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    raw_pct = zero;
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm wide=dx:ax */ int32_t dividend = col->rebel_dividend;
    if ((int32_t)col->rebel_divisor <= 0) goto divided;
    raw_pct = (int16_t)(/* @casm order=rtl */ rebel_ldiv(
        rebel_lmul(dividend, 100L), (int32_t)col->rebel_divisor));
  divided:;
    adjusted_pct = raw_pct;
    /* @casm loc=cl */ uint8_t owner_byte = current_colony->nation;
    /* @casm loc=cx */ uint16_t owner = owner_byte;
    if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(owner, 18)) == 0) goto finish_pct;
    /* @casm loc=bx */ struct Colony *owner_colony = current_colony;
    if (owner_colony->nation >= 4) goto finish_pct;
    /* @casm loc=ax */ uint16_t nation = owner_colony->nation;
    /* @casm loc=bx */ uint16_t player_offset = /* @casm form=imul */ nation * 52;
    /* @casm form=dir-rm */ if (rebel_player_control[player_offset] != 0) goto finish_pct;
    /* @casm loc=ax */ int16_t bonus = adjusted_pct;
    bonus += 20;
    adjusted_pct = bonus;
  finish_pct:;
    /* @casm loc=ax */ int16_t pct = adjusted_pct;
    if (pct > 100) pct = 100;
    return pct;
}

/* ── get_player_flag_bit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x061B2 size=36 save-regs=si */
int16_t get_player_flag_bit(int16_t bit_index) {
  /* @casm loc=si */
  int16_t byte_index = bit_index >> 3;
  /* @casm loc=bx */
  struct PlayerFlagView *view = current_player_flag_view;
  /* @casm loc=ax */
  int16_t flags = (int8_t)view->flags[byte_index];
  /* @casm loc=cl */
  uint8_t shift = (uint8_t)bit_index;
  /* @casm loc=dx */
  int16_t mask;
  shift &= 7;
  mask = 1 << shift;
  /* @casm pad=nop */
  return flags & mask;
}

/* ── set_player_flag_bit.casm ─────────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x061D6 size=56 locals="uint16_t pad_a, uint16_t stored_mask, uint16_t pad_b" note="Sets/clears bit in player flag array at [game_state_ptr]+0x8A." */
void set_player_flag_bit(int16_t bit_index, int16_t value)
#else
int16_t set_player_flag_bit(int16_t bit_index, int16_t value)
#endif
{
  /* @casm loc=stack */ uint16_t stored_mask;
  /* @casm loc=cl */ uint8_t shift = (uint8_t)bit_index;
  shift &= 7;
  /* @casm loc=ax */ uint16_t bit_mask = 1 << shift;
  stored_mask = bit_mask;
  /* @casm loc=cx */ uint16_t shift_word = (uint16_t)bit_index;
  shift_word = (int16_t)shift_word >> 3;
#ifdef __CASM__
  shift_word += (uint16_t)current_colony;
  /* @casm form=imm16 */ shift_word += 0x8A;
  if (value != 0) {
    /* @casm loc=bx */ uint8_t *target = (uint8_t *)shift_word;
    /* @casm loc=al */ uint8_t mask = (uint8_t)bit_mask;
    *target |= mask;
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
  {
    /* @casm loc=al */ uint8_t inverse = (uint8_t)stored_mask;
    inverse = ~inverse;
    /* @casm loc=bx */ uint8_t *target = (uint8_t *)shift_word;
    *target &= inverse;
    #ifdef __CASM__
    /* @casm pad=nop */ return;
    #else
    /* @casm pad=nop */ return 0;
    #endif
  }
#else
  uint8_t *target = ((uint8_t *)(void *)current_colony) + 0x8Au + ((int16_t)shift_word);
  if (value != 0) {
    *target |= (uint8_t)bit_mask;
    return 0;
  }
  *target &= (uint8_t)~(uint8_t)stored_mask;
  return 0;
#endif
}

/* ── get_colony_flag_bit.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0620E seg=0x05EB size=48 save-regs=si note="Tests bit in colony flag array at colony_id*202+0x5DCA." */
int16_t get_colony_flag_bit(int16_t colony_id, int16_t bit_index) {
  if (bit_index < 0) {
    /* @casm form=sub-zero pad=nop */
    return 0;
  }
  /* @casm loc=bx */
  int16_t byte_index;
  /* @casm loc=ax */
  int16_t flags = (int8_t)(/* @casm form=imul loc=si */ Colony[colony_id]).buildings[(byte_index = bit_index >> 3)];
  /* @casm loc=cl */
  uint8_t shift = (uint8_t)bit_index;
  shift &= 7;
  /* @casm loc=dx */
  int16_t mask = 1 << shift;
  return flags & mask;
}

/* ── get_colony_flag_bit_cur.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0623E seg=0x05EB size=16 note="Tests bit in current colony's flag array via get_colony_flag_bit." */
int16_t get_colony_flag_bit_cur(int16_t bit_index) {
  return get_colony_flag_bit(current_colony_flag_id, bit_index);
}

/* ── count_colony_flag_chain.casm ─────────────────────────────────────────────── */
/* @casm-func addr=0x0624E size=56 locals=count note="Counts set current-colony flags along a stride-12 signed link table." */
int16_t count_colony_flag_chain(int16_t start_bit) {
  int16_t count = 0;
  /* @casm loc=ax */
  int16_t next;
  do {
    /* @casm form=or */
    if (get_colony_flag_bit_cur(start_bit) != 0) {
      /* @casm form=inc */
      ++count;
    }
    /* @casm loc=bx */
    int16_t next_index = start_bit;
    next = (/* @casm form=shift-add */ BuildingRecord[next_index]).next_flag;
    start_bit = next;
  } while (/* @casm form=or */ next >= 0);
  /* @casm pad=nop */
  return count;
}
