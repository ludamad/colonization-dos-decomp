/* Readable standalone C99 source for overlay 26 (startup, menu and
* save-game handling, resource and rule initialization).
* Original module payload: 17,216 bytes at file offset 0x72090.
* Keep thunk labels and module-relative offsets stable. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* Serialized DOS record sizes are independent of host struct alignment.
 * The saved header starts at DS:5380, 16 bytes past head_base (DS:5370). */
enum Ovl26SaveLayout {
  SAVE_HEADER_OFFSET = 16,
  SAVE_HEADER_BYTES = 142,
  SAVE_PLAYER_BYTES = 208,
  SAVE_NATION_BYTES = 1264,
  NATION_STATE_STRIDE = 316
};

enum Ovl26LoadStatus {
  SAVE_READ_OK = 0,
  SAVE_READ_IO_ERROR = 1,
  SAVE_READ_UNRECOGNIZED_FORMAT = 2,
  SAVE_READ_OLD_VERSION = 3,
  SAVE_READ_WRONG_MAP_SIZE = 4,
  SAVE_READ_NO_MEMORY = 5
};

/* Word-sized bounds, as in overlay 20's alias of this resident call. */
/* @casm-stub addr=0x181F:0x04D4 cc=far-caller */
extern int16_t ovl26_random_in_range_words(int16_t min_val, int16_t max_val);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void save_append_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x42E5 seg=0x0000 cc=far-caller */
extern int16_t inspect_save_header_local(uint8_t *filename, uint8_t *header, uint8_t *details);
/* @casm-mem addr=0x20EE */
extern uint8_t startup_empty_slot_label[];
/* @casm-mem addr=0x9CD2 */
extern uint8_t last_save_filename[];

/* Startup resource and save-file views use observed DS offsets.
* The *_at_offset byte projections describe pre-scaled record fields rather
* than independent arrays; the original BX/SI byte offset remains live.
* Segmented calls with explicit offset/segment arguments preserve the original ABI. */

/* @casm-mem addr=0x0896 */
extern uint16_t menu_dialog_offset;
/* @casm-mem addr=0x0898 */
extern uint16_t menu_dialog_segment;
/* @casm-mem addr=0x089E */
extern uint16_t menu_font_offset;
/* @casm-mem addr=0x08A0 */
extern uint16_t menu_font_segment;
/* @casm-mem addr=0x1F4A */
extern int16_t intro_text_x;
/* @casm-mem addr=0x1F50 */
extern int16_t intro_text_y;
/* @casm-mem addr=0x1F4E */
extern int16_t intro_text_right;
/* @casm-mem addr=0x1F4C */
extern int16_t intro_text_width;
/* @casm-mem addr=0x1F40 */
extern int16_t intro_style_primary;
/* @casm-mem addr=0x1F42 */
extern int16_t intro_style_secondary;
/* @casm-mem addr=0x1F44 */
extern int16_t intro_style_accent;
/* @casm-mem addr=0x1F46 */
extern int16_t intro_style_border;
/* @casm-mem addr=0x1F48 */
extern int16_t intro_style_background;
/* @casm-mem addr=0x1F52 */
extern int16_t intro_text_bottom;
/* @casm-mem addr=0x1F64 */
extern int16_t intro_display_restore;
/* @casm-mem addr=0x1F6C */
extern uint16_t dialog_font_offset;
/* @casm-mem addr=0x015A */
extern int16_t save_format_selector;
/* @casm-mem addr=0x081A */
extern int16_t save_format_version;
/* @casm-mem addr=0x853A */
extern uint8_t save_map_dimensions[4];
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern uint8_t *read_resource_line(void);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern int16_t open_resource_section(uint8_t *filename, uint8_t *section);
/* @casm-stub addr=0x1A1F:0x088A cc=far-caller */
extern int16_t read_resource_number(void);
/* @casm-stub addr=0x1A1F:0x0B22 cc=far-caller */
extern int16_t read_resource_token_string(void);
/* @casm-stub addr=0x1A1F:0x0B16 cc=far-caller */
extern int16_t read_resource_line_string(void);
/* @casm-stub addr=0x11D6 seg=0x0000 cc=far-caller */
extern void format_save_filename_local(uint8_t *buffer, int16_t slot);
/* @casm-stub addr=0x42EA seg=0x0000 cc=far-caller */
extern int16_t read_save_game_local(int16_t filename);
/* @casm-stub addr=0x42F4 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern void set_building_link_record_local(int16_t record_id, int16_t parent, int16_t flags, int16_t category, int16_t successor);
/* @casm-mem addr=0x2192 */
extern uint8_t nation_leader_key[];
/* @casm-mem addr=0x219D */
extern uint8_t nation_intro_key[];
/* @casm-mem addr=0x21A6 */
extern uint8_t nation_multi_key[];
/* @casm-mem addr=0x1F54 */
extern uint16_t nation_multi_select_mask;
/* @casm-stub addr=0x191F:0x0120 cc=far-callee reg-args=bx,ax,dx */
extern int16_t nation_read_leader(uint8_t *section, uint8_t *key, uint8_t *leader, int16_t length);
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint32_t open_resource_dialog_words(uint8_t *section, uint8_t *key, int16_t flags);
/* @casm-stub addr=0x181F:0x0A24 cc=far-caller */
extern int16_t nation_type_value(int16_t index);
/* @casm-stub addr=0x1A1F:0x0AFE cc=far-caller */
extern void nation_add_choice(uint16_t offset, uint16_t segment, uint8_t far *text, int16_t id, int16_t mode);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t run_resource_dialog_words(uint16_t offset, uint16_t segment);

/* @casm-stub addr=0x191F:0x0FDE cc=far-caller */
extern void royal_prepare_sprite(void);
/* @casm-stub addr=0x191F:0x0FD0 cc=far-caller reg-args=bx,ax */
extern uint32_t royal_load_sprite(uint8_t *key, int16_t variant);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=ax,dx,bx */
extern void royal_draw_sprite(int16_t id, int16_t y, uint8_t *surface, int16_t scale, int16_t x, uint16_t off, uint16_t seg);
/* @casm-mem addr=0x839E */
extern uint8_t royal_background_surface[];
/* @casm-mem addr=0x232B */
extern uint8_t royal_font_key[];
/* @casm-stub addr=0x181F:0x03FE cc=far-caller reg-args=bx */
extern void royal_dialog(uint8_t *key);

/* @casm-stub addr=0x42F9 seg=0x0000 cc=far-caller */
extern int16_t choose_starting_nation_local(void);
/* @casm-stub addr=0x4303 seg=0x0000 cc=far-caller */
extern void restore_game_dialog_style_local(void);
/* @casm-stub addr=0x430D seg=0x0000 cc=far-caller */
extern void set_intro_dialog_style_local(void);
/* @casm-stub addr=0x4317 seg=0x0000 cc=far-caller */
extern void restore_game_screen_local(void);
/* @casm-stub addr=0x431C seg=0x0000 cc=far-caller */
extern void restore_intro_screen_local(void);
/* @casm-stub addr=0x4321 seg=0x0000 cc=far-caller */
extern int16_t show_opening_menu_local(void);
/* @casm-stub addr=0x4326 seg=0x0000 cc=far-caller */
extern int16_t choose_file_from_directory_local(int16_t resource_name, int16_t entry_count, int16_t selected, int16_t mode);
/* @casm-stub addr=0x4330 seg=0x0000 cc=far-caller */
extern int16_t initialize_new_game_local(int16_t scenario);
/* @casm-mem addr=0x00A4 */
extern uint16_t startup_resource_counter_c_word;
/* @casm-mem addr=0x0104 */
extern uint16_t startup_ds_0104_word;
/* @casm-mem addr=0x0158 */
extern uint16_t map_generation_error_code;
/* @casm-mem addr=0x015C */
extern uint16_t map_terrain_layer_offset;
/* @casm-mem addr=0x015E */
extern uint16_t map_terrain_layer_segment;
/* @casm-mem addr=0x0160 */
extern uint16_t map_mask_layer_offset;
/* @casm-mem addr=0x0162 */
extern uint16_t map_mask_layer_segment;
/* @casm-mem addr=0x0164 */
extern uint16_t map_visitor_layer_offset;
/* @casm-mem addr=0x0166 */
extern uint16_t map_visitor_layer_segment;
/* @casm-mem addr=0x016C */
extern uint16_t terrain_sprite_sheet_offset;
/* @casm-mem addr=0x016E */
extern uint16_t terrain_sprite_sheet_segment;
/* @casm-mem addr=0x017C */
extern uint16_t startup_map_scroll_rows_word;
/* @casm-mem addr=0x017E */
extern uint16_t startup_map_scroll_cols_word;
/* @casm-mem addr=0x0180 */
extern uint16_t map_layer_bytes_low;
/* @casm-mem addr=0x0182 */
extern uint16_t map_layer_bytes_high;
/* @casm-mem addr=0x0184 */
extern uint8_t startup_map_overlay_count_buffer[];
/* @casm-mem addr=0x018C */
extern uint16_t startup_ds_018c_word;
/* @casm-mem addr=0x0336 */
extern uint8_t save_block_0336[];
/* @casm-mem addr=0x0372 */
extern uint16_t startup_colony_flag_state_word;
/* @casm-mem addr=0x0822 */
extern uint16_t startup_error_code;
/* @casm-mem addr=0x0828 */
extern uint8_t startup_autoplay_flag_byte;
/* @casm-mem addr=0x0829 */
extern uint8_t startup_end_turn_flag_byte;
/* @casm-mem addr=0x082A */
extern uint8_t skip_intro_video;
/* @casm-mem addr=0x082C */
extern uint16_t startup_gfx_state_ptrs_word;
/* @casm-mem addr=0x082E */
extern uint16_t startup_ds_082e_word;
/* @casm-mem addr=0x0830 */
extern uint8_t startup_dialog_default_left_byte;
/* @casm-mem addr=0x0831 */
extern uint8_t startup_dialog_default_right_byte;
/* @casm-mem addr=0x0832 */
extern uint8_t startup_dialog_default_width_byte;
/* @casm-mem addr=0x0833 */
extern uint8_t dialog_default_y;
/* @casm-mem addr=0x0834 */
extern uint8_t startup_dialog_default_bottom_byte;
/* @casm-mem addr=0x0835 */
extern uint8_t startup_dialog_default_primary_byte;
/* @casm-mem addr=0x0837 */
extern uint8_t startup_dialog_default_accent_byte;
/* @casm-mem addr=0x0838 */
extern uint8_t startup_dialog_default_border_byte;
/* @casm-mem addr=0x0839 */
extern uint8_t startup_dialog_default_background_byte;
/* @casm-mem addr=0x083A */
extern uint16_t startup_ds_083a_word;
/* @casm-mem addr=0x0846 */
extern uint16_t pedia_misc_count;
/* @casm-mem addr=0x0848 */
extern uint8_t country_flags[];
/* @casm-mem addr=0x084C */
extern uint8_t tribe_colors[];
/* @casm-mem addr=0x0882 */
extern uint8_t startup_key_names[];
/* @casm-mem addr=0x0888 */
extern uint8_t startup_key_labels[];
/* @casm-mem addr=0x14A4 */
extern uint16_t startup_ds_14a4_word;
/* @casm-mem addr=0x14A8 */
extern uint16_t startup_ds_14a8_word;
/* @casm-mem addr=0x14AE */
extern uint16_t startup_ds_14ae_word;
/* @casm-mem addr=0x14B0 */
extern uint16_t startup_ds_14b0_word;
/* @casm-mem addr=0x14B2 */
extern uint16_t startup_ds_14b2_word;
/* @casm-mem addr=0x14B4 */
extern uint16_t startup_ds_14b4_word;
/* @casm-mem addr=0x14B6 */
extern uint16_t startup_ds_14b6_word;
/* @casm-mem addr=0x14B8 */
extern uint16_t startup_ds_14b8_word;
/* @casm-mem addr=0x14BA */
extern uint16_t startup_ds_14ba_word;
/* @casm-mem addr=0x1E7E */
extern uint16_t startup_word_table_1e7e[];
/* @casm-mem addr=0x1F56 */
extern uint8_t startup_ds_1f56_byte;
/* @casm-mem addr=0x1F9E */
extern uint16_t startup_ds_1f9e_word;
/* @casm-mem addr=0x1FA0 */
extern uint16_t startup_ds_1fa0_word;
/* @casm-mem addr=0x2098 */
extern uint8_t startup_key_game[];
/* @casm-mem addr=0x209D */
extern uint8_t startup_key_menu[];
/* @casm-mem addr=0x20A6 */
extern uint8_t startup_key_view[];
/* @casm-mem addr=0x20AF */
extern uint8_t startup_key_orders_20af[];
/* @casm-mem addr=0x20BA */
extern uint8_t startup_key_reports[];
/* @casm-mem addr=0x20C5 */
extern uint8_t startup_key_trade[];
/* @casm-mem addr=0x20CB */
extern uint8_t startup_key_cheat[];
/* @casm-mem addr=0x20D3 */
extern uint8_t startup_key_pedia_20d3[];
/* @casm-mem addr=0x2166 */
extern uint8_t startup_key_amer2_mp[];
/* @casm-mem addr=0x2174 */
extern uint16_t custom_map_flag;
/* @casm-mem addr=0x2176 */
extern uint8_t save_write_mode[];
/* @casm-mem addr=0x2183 */
extern uint8_t save_inspect_mode[];
/* @casm-mem addr=0x2186 */
extern uint8_t save_read_mode[];
/* @casm-mem addr=0x21AC */
extern uint8_t startup_key_seasons[];
/* @casm-mem addr=0x21B4 */
extern uint8_t startup_key_unforested[];
/* @casm-mem addr=0x21CE */
extern uint8_t startup_key_other_names[];
/* @casm-mem addr=0x21DA */
extern uint8_t startup_key_resource[];
/* @casm-mem addr=0x21E3 */
extern uint8_t startup_key_country[];
/* @casm-mem addr=0x21EB */
extern uint8_t startup_key_nationality[];
/* @casm-mem addr=0x21F7 */
extern uint8_t startup_key_nationabbrev[];
/* @casm-mem addr=0x2204 */
extern uint8_t startup_key_homeport[];
/* @casm-mem addr=0x220D */
extern uint8_t startup_key_colonyname[];
/* @casm-mem addr=0x2218 */
extern uint8_t startup_key_leadername_2218[];
/* @casm-mem addr=0x2223 */
extern uint8_t startup_key_mission[];
/* @casm-mem addr=0x222B */
extern uint8_t startup_key_difficulty[];
/* @casm-mem addr=0x2236 */
extern uint8_t startup_key_class[];
/* @casm-mem addr=0x223C */
extern uint8_t startup_key_building[];
/* @casm-mem addr=0x2245 */
extern uint8_t startup_key_scenario[];
/* @casm-mem addr=0x224E */
extern uint8_t startup_key_professions[];
/* @casm-mem addr=0x2252 */
extern uint8_t startup_key_cargo[];
/* @casm-mem addr=0x2258 */
extern uint8_t startup_key_unit[];
/* @casm-mem addr=0x225D */
extern uint8_t startup_key_orders_225d[];
/* @casm-mem addr=0x2264 */
extern uint8_t startup_key_actions[];
/* @casm-mem addr=0x226C */
extern uint8_t startup_key_values[];
/* @casm-mem addr=0x2273 */
extern uint8_t startup_key_attitude[];
/* @casm-mem addr=0x227C */
extern uint8_t startup_key_attitudinal[];
/* @casm-mem addr=0x2288 */
extern uint8_t startup_key_levels[];
/* @casm-mem addr=0x228F */
extern uint8_t startup_key_tribes[];
/* @casm-mem addr=0x2296 */
extern uint8_t startup_key_founding[];
/* @casm-mem addr=0x229F */
extern uint8_t startup_key_fathers[];
/* @casm-mem addr=0x22A7 */
extern uint8_t startup_key_colors[];
/* @casm-mem addr=0x22AE */
extern uint8_t startup_key_info[];
/* @casm-mem addr=0x22B3 */
extern uint8_t startup_key_misc[];
/* @casm-mem addr=0x22B8 */
extern uint8_t startup_key_route[];
/* @casm-mem addr=0x22BE */
extern uint8_t startup_key_cmisc[];
/* @casm-mem addr=0x22C4 */
extern uint8_t startup_key_ctitle[];
/* @casm-mem addr=0x22CB */
extern uint8_t startup_key_cmessage[];
/* @casm-mem addr=0x22D4 */
extern uint8_t startup_key_eurolabel[];
/* @casm-mem addr=0x22DE */
extern uint8_t startup_key_miscellaneous[];
/* @casm-mem addr=0x22EC */
extern uint8_t startup_key_pedia_22ec[];
/* @casm-mem addr=0x22F2 */
extern uint8_t startup_key_kinglss[];
/* @casm-mem addr=0x2334 */
extern uint8_t startup_key_viceroy[];
/* @casm-mem addr=0x260A */
extern uint16_t startup_ds_260a_word;
/* @casm-mem addr=0x268A */
extern uint16_t startup_backbuffer_offset_word;
/* @casm-mem addr=0x268C */
extern uint16_t startup_backbuffer_segment_word;
/* @casm-mem addr=0x2DAC */
extern uint16_t startup_display_ptr_lo_word;
/* @casm-mem addr=0x2DAE */
extern uint16_t startup_display_ptr_hi_word;
/* @casm-mem addr=0x2DB0 */
extern uint16_t startup_other_terrain_names_table[];
/* @casm-mem addr=0x2DBA */
extern uint16_t misc_resource_names[];
/* @casm-mem addr=0x2F76 */
extern uint8_t terrain_movement_at_offset[];
/* @casm-mem addr=0x2F77 */
extern uint8_t terrain_defense_at_offset[];
/* @casm-mem addr=0x2F78 */
extern uint8_t terrain_rule_04_at_offset[];
/* @casm-mem addr=0x2F79 */
extern uint8_t terrain_rule_05_at_offset[];
/* @casm-mem addr=0x2F7A */
extern uint8_t startup_table_2f7a_byte[];
/* @casm-mem addr=0x5232 */
extern uint8_t startup_table_5232_byte[];
/* @casm-mem addr=0x5234 */
extern uint8_t unittypeprops_move_budget_at_offset[];
/* @casm-mem addr=0x5235 */
extern uint8_t unittypeprops_combat_defense_base_at_offset[];
/* @casm-mem addr=0x5236 */
extern uint8_t unittypeprops_combat_attack_base_at_offset[];
/* @casm-mem addr=0x5238 */
extern uint8_t startup_table_5238_byte[];
/* @casm-mem addr=0x5239 */
extern uint8_t unittypeprops_construction_hammer_base_at_offset[];
/* @casm-mem addr=0x523A */
extern uint8_t unittypeprops_construction_tool_base_at_offset[];
/* @casm-mem addr=0x523B */
extern uint8_t startup_table_523b_byte[];
/* @casm-mem addr=0x523C */
extern uint8_t startup_table_523c_byte[];
/* @casm-mem addr=0x523D */
extern uint8_t startup_table_523d_byte[];
/* @casm-mem addr=0x5380 */
extern uint16_t startup_head_flags_lo_word;
/* @casm-mem addr=0x5381 */
extern uint8_t startup_head_flags_hi_byte;
/* @casm-mem addr=0x5382 */
extern uint8_t game_options_low_byte;
/* @casm-mem addr=0x5383 */
extern uint8_t cheat_options_byte;
/* @casm-mem addr=0x5386 */
extern uint16_t startup_sound_options_word;
/* @casm-mem addr=0x5388 */
extern uint16_t startup_head_save_slot_word;
/* @casm-mem addr=0x5394 */
extern uint16_t active_nation_word;
/* @casm-mem addr=0x5396 */
extern uint16_t view_nation_word;
/* @casm-mem addr=0x53A2 */
extern uint16_t startup_show_all_nations_word;
/* @casm-mem addr=0x53A4 */
extern uint16_t startup_forced_view_nation_word;
/* @casm-mem addr=0x53A7 */
extern uint8_t startup_indian_nation_count_byte;
/* @casm-mem addr=0x53A8 */
extern uint8_t startup_european_power_count_byte;
/* @casm-mem addr=0x53C2 */
extern uint16_t game_active_word;
/* @casm-mem addr=0x53C8 */
extern uint16_t startup_nation_relations_table[];
/* @casm-mem addr=0x53D0 */
extern uint16_t rebel_sentiment_pct_word;
/* @casm-mem addr=0x53D4 */
extern uint16_t startup_last_colony_viewed_word;
/* @casm-mem addr=0x53D6 */
extern uint16_t startup_last_unit_viewed_word;
/* @casm-mem addr=0x53D8 */
extern uint16_t startup_last_tribe_viewed_word;
/* @casm-mem addr=0x53DA */
extern uint16_t startup_expeditionary_force_table[];
/* @casm-mem addr=0x53DC */
extern uint16_t startup_expedition_man_o_war_word;
/* @casm-mem addr=0x53E0 */
extern uint16_t startup_artillery_count_total_word;
/* @casm-mem addr=0x53EA */
extern uint16_t startup_price_accumulators_table[];
/* @casm-mem addr=0x54DE */
extern uint8_t order_hotkeys[];
/* @casm-mem addr=0x5AD6 */
extern uint8_t save_block_5ad6[];
/* @casm-mem addr=0x8334 */
extern uint16_t startup_ds_8334_word;
/* @casm-mem addr=0x8336 */
extern uint16_t startup_ds_8336_word;
/* @casm-mem addr=0x838C */
extern uint16_t home_port_names[];
/* @casm-mem addr=0x8394 */
extern uint16_t difficulty_names[];
/* @casm-mem addr=0x839E */
extern uint16_t background_height;
/* @casm-mem addr=0x83A0 */
extern uint16_t background_stride;
/* @casm-mem addr=0x83A2 */
extern uint16_t background_offset;
/* @casm-mem addr=0x83A4 */
extern uint16_t background_segment;
/* @casm-mem addr=0x83A6 */
extern uint16_t game_random_seed;
/* @casm-mem addr=0x83A8 */
extern uint16_t startup_ds_83a8_word;
/* @casm-mem addr=0x83AA */
extern uint16_t saved_video_mode;
/* @casm-mem addr=0x83AC */
extern uint16_t mouse_enabled;
/* @casm-mem addr=0x853E */
extern uint8_t startup_visible_cols_buffer[];
/* @casm-mem addr=0x8540 */
extern uint8_t startup_visible_rows_buffer[];
/* @casm-mem addr=0x85A4 */
extern uint16_t startup_map_cursor_offset_word;
/* @casm-mem addr=0x85A6 */
extern uint16_t startup_map_cursor_layer_word;
/* @casm-mem addr=0x883B */
extern uint8_t startup_table_883b_byte[];
/* @casm-mem addr=0x8CFC */
extern uint8_t save_block_8cfc[];
/* @casm-mem addr=0x8D42 */
extern uint16_t startup_country_names_table[];
/* @casm-mem addr=0x8D80 */
extern uint16_t startup_ds_8d80_word;
/* @casm-mem addr=0x8F84 */
extern uint8_t buildingrecord_unclassified_code_02_at_offset[];
/* @casm-mem addr=0x8F85 */
extern uint8_t buildingrecord_prerequisite_flag_at_offset[];
/* @casm-mem addr=0x8F86 */
extern uint8_t buildingrecord_next_flag_at_offset[];
/* @casm-mem addr=0x8F87 */
extern uint8_t startup_table_8f87_byte[];
/* @casm-mem addr=0x8F88 */
extern uint8_t buildingrecord_cargo_map_index_at_offset[];
/* @casm-mem addr=0x8F89 */
extern uint8_t buildingrecord_tool_cost_base_at_offset[];
/* @casm-mem addr=0x8F8A */
extern uint8_t buildingrecord_minimum_population_at_offset[];
/* @casm-mem addr=0x8F8B */
extern uint8_t startup_table_8f8b_byte[];
/* @casm-mem addr=0x917A */
extern uint16_t startup_ds_917a_word;
/* @casm-mem addr=0x9180 */
extern uint8_t save_block_9180[];
/* @casm-mem addr=0x9184 */
extern uint8_t save_block_9184[];
/* @casm-mem addr=0x918C */
extern uint8_t save_block_918c[];
/* @casm-mem addr=0x91CC */
extern uint8_t save_block_91cc[];
/* @casm-mem addr=0x924C */
extern uint8_t save_block_924c[];
/* @casm-mem addr=0x930C */
extern uint16_t startup_resource_names_table[];
/* @casm-mem addr=0x932A */
extern uint16_t action_names[];
/* @casm-mem addr=0x9340 */
extern uint16_t value_names[];
/* @casm-mem addr=0x9348 */
extern uint16_t attitude_names[];
/* @casm-mem addr=0x9352 */
extern uint16_t attitudinal_names[];
/* @casm-mem addr=0x935C */
extern uint16_t pedia_misc_names[];
/* @casm-mem addr=0x9398 */
extern uint16_t colony_misc_names[];
/* @casm-mem addr=0x939E */
extern uint16_t colony_title_names[];
/* @casm-mem addr=0x93B2 */
extern uint16_t colony_message_names[];
/* @casm-mem addr=0x93D8 */
extern uint16_t europe_label_names[];
/* @casm-mem addr=0x93DE */
extern uint16_t route_resource_names[];
/* @casm-mem addr=0x93F4 */
extern uint16_t startup_gfx_rect_a_flags_word;
/* @casm-mem addr=0x93F6 */
extern uint16_t startup_gfx_rect_a_ptr_word;
/* @casm-mem addr=0x9400 */
extern uint16_t startup_ds_9400_word;
/* @casm-mem addr=0x9402 */
extern uint16_t startup_ds_9402_word;
/* @casm-mem addr=0x9404 */
extern uint16_t startup_ds_9404_word;
/* @casm-mem addr=0x9406 */
extern uint16_t startup_ds_9406_word;
/* @casm-mem addr=0x9408 */
extern uint8_t save_block_9408[];
/* @casm-mem addr=0x940C */
extern uint8_t save_block_940c[];
/* @casm-mem addr=0x9410 */
extern uint8_t save_block_9410[];
/* @casm-mem addr=0x9414 */
extern uint8_t save_block_9414[];
/* @casm-mem addr=0x9418 */
extern uint8_t save_block_9418[];
/* @casm-mem addr=0x941C */
extern uint8_t save_block_941c[];
/* @casm-mem addr=0x9424 */
extern uint8_t save_block_9424[];
/* @casm-mem addr=0x9428 */
extern uint8_t save_block_9428[];
/* @casm-mem addr=0x942C */
extern uint8_t save_block_942c[];
/* @casm-mem addr=0x944E */
extern uint8_t save_block_944e[];
/* @casm-mem addr=0x947E */
extern uint8_t save_block_947e[];
/* @casm-mem addr=0x948E */
extern uint8_t save_block_948e[];
/* @casm-mem addr=0x94A6 */
extern uint8_t save_block_94a6[];
/* @casm-mem addr=0x94E6 */
extern uint8_t save_block_94e6[];
/* @casm-mem addr=0x9526 */
extern uint8_t save_block_9526[];
/* @casm-mem addr=0x9566 */
extern uint8_t nation_personality_at_offset[];
/* @casm-mem addr=0x9567 */
extern uint8_t nation_personality_second_at_offset[];
/* @casm-mem addr=0x9568 */
extern uint8_t nation_personality_third_at_offset[];
/* @casm-mem addr=0x9572 */
extern uint8_t save_block_9572[];
/* @casm-mem addr=0x95B2 */
extern uint8_t save_block_95b2[];
/* @casm-mem addr=0x95F2 */
extern uint8_t save_block_95f2[];
/* @casm-mem addr=0x9622 */
extern uint8_t save_block_9622[];
/* @casm-mem addr=0x962A */
extern uint8_t save_block_962a[];
/* @casm-mem addr=0x9654 */
extern uint8_t startup_table_9654_byte[];
/* @casm-mem addr=0x9655 */
extern uint8_t startup_table_9655_byte[];
/* @casm-mem addr=0x9656 */
extern uint8_t startup_table_9656_byte[];
/* @casm-mem addr=0x9657 */
extern uint8_t startup_table_9657_byte[];
/* @casm-mem addr=0x96E8 */
extern uint16_t father_category_names[];
/* @casm-mem addr=0x96F4 */
extern uint16_t info_resource_names[];
/* @casm-mem addr=0x96FC */
extern uint8_t startup_table_96fc_byte[];
/* @casm-mem addr=0x96FD */
extern uint8_t startup_table_96fd_byte[];
/* @casm-mem addr=0x96FE */
extern uint8_t startup_table_96fe_byte[];
/* @casm-mem addr=0x96FF */
extern uint8_t startup_table_96ff_byte[];
/* @casm-mem addr=0x9700 */
extern uint8_t startup_table_9700_byte[];
/* @casm-mem addr=0x9701 */
extern uint8_t startup_table_9701_byte[];
/* @casm-mem addr=0x9702 */
extern uint8_t startup_table_9702_byte[];
/* @casm-mem addr=0x9703 */
extern uint8_t startup_table_9703_byte[];
/* @casm-mem addr=0x9704 */
extern uint8_t startup_table_9704_byte[];
/* @casm-mem addr=0x978C */
extern uint8_t rule_link_kind_at_offset[];
/* @casm-mem addr=0x978D */
extern uint8_t rule_link_flags_at_offset[];
/* @casm-mem addr=0x978E */
extern uint8_t rule_link_successor_at_offset[];
/* @casm-mem addr=0x978F */
extern uint8_t rule_link_category_at_offset[];
/* @casm-mem addr=0x97B2 */
extern uint8_t resource_weights[];
/* @casm-mem addr=0x97C0 */
extern uint16_t cargo_resource_names[];
/* @casm-mem addr=0x97F0 */
extern uint16_t nation_abbreviation_names[];
/* @casm-mem addr=0x97F8 */
extern uint16_t mission_names[];
/* @casm-mem addr=0x9800 */
extern uint16_t startup_season_names_table[];
/* @casm-mem addr=0x9804 */
extern uint16_t order_names[];
/* @casm-mem addr=0x9820 */
extern uint8_t default_nation_name[];
/* @casm-mem addr=0xA60C */
extern uint8_t save_slot_occupied[];
/* @casm-stub addr=0x1A1F:0x02D2 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t create_menu_dialog_words(int16_t arg1, int16_t arg2, int16_t arg3);
/* @casm-stub addr=0x191F:0x045C cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t set_menu_group_disabled_words(int16_t arg1, int16_t arg2, int16_t arg3, int16_t arg4);
/* @casm-stub addr=0x1A1F:0x07C4 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t set_dialog_font_words_result(int16_t arg1, int16_t arg2, int16_t arg3);
/* @casm-stub addr=0x1A1F:0x0CF6 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t write_save_game_far(int16_t arg1);
/* @casm-stub addr=0x1A1F:0x0D12 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t read_save_game_far(int16_t arg1);
/* @casm-stub addr=0x0D1D:0x0E63 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t find_first_matching_file(int16_t arg1, int16_t arg2, int16_t arg3);
/* @casm-stub addr=0x0D1D:0x0E58 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t find_next_matching_file(int16_t arg1);
/* @casm-stub addr=0x181F:0x04CA cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t seed_game_random_result(int16_t arg1);
/* @casm-stub addr=0x181F:0x04DE cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t acquire_music_lock_result(int16_t arg1);
/* @casm-stub addr=0x191F:0x087A cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t load_resource_table_words(int16_t arg1, int16_t arg2, int16_t arg3, int16_t arg4, int16_t arg5, int16_t arg6);
/* @casm-stub addr=0x181F:0x000E cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t startup_call_181f_000e_2_result(int16_t arg1, int16_t arg2);
/* @casm-stub addr=0x0D1D:0x08F6 cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t startup_call_0d1d_08f6_1_result(int16_t arg1);
/* @casm-stub addr=0x181F:0x048E cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t request_music_track_result(int16_t arg1);
/* @casm-stub addr=0x1A1F:0x083E cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t generate_starting_map_result(int16_t arg1);
/* @casm-stub addr=0x1A1F:0x0CDA cc=far-caller note="Observed stack argument words and relocated entry." */
extern void format_save_filename_far(int16_t arg1, int16_t arg2);
/* @casm-stub addr=0x191F:0x0F8E cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t show_report_resource_result(int16_t arg1);
/* @casm-stub addr=0x1A1F:0x0E1E cc=far-caller note="Observed stack argument words and relocated entry." */
extern int16_t set_display_and_screen_result(void);

/* @casm-stub addr=0x1A1F:0x033E cc=far-caller */
extern int16_t append_menu_item_words_6_result(uint16_t arg1, uint16_t arg2, uint16_t arg3, uint16_t arg4, uint16_t arg5, uint16_t arg6);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern int16_t release_far_resource_words_2_result(uint16_t arg1, uint16_t arg2);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern int16_t startup_far_words_191f_0176_5_result(uint16_t arg1, uint16_t arg2, uint16_t arg3, uint16_t arg4, uint16_t arg5);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern int16_t upload_vga_palette_words_2_result(uint16_t arg1, uint16_t arg2);

/* @casm-mem addr=0x20A2 */
extern uint8_t menu_separator_a2[];
/* @casm-mem addr=0x20A3 */
extern uint8_t menu_separator_a3[];
/* @casm-mem addr=0x1FA2 */
extern uint16_t dialog_font_kind;
/* @casm-mem addr=0x538A */
extern uint16_t game_year;
/* @casm-mem addr=0x21BF */
extern uint8_t startup_forested_21bf[];
/* @casm-mem addr=0x21C8 */
extern uint8_t startup_other_21c8[];
/* @casm-stub addr=0x42E0 seg=0x0000 cc=far-callee */
extern void render_resource_local(int16_t mode, int16_t flag, uint8_t *resource_key);
/* These aliases preserve the observed left-to-right AX/DX/BX setup of
* the far block-transfer ABI. The low/high item size words are distinct
* from the stack count and buffer address. */
/* @casm-stub addr=0x1A1F:0x0C9C cc=far-callee reg-args=ax,dx,bx */
extern uint32_t save_far_block(uint16_t item_size_lo, uint16_t item_size_hi, uint16_t stream, uint16_t count_lo, uint16_t count_hi, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x1A1F:0x0CB4 cc=far-callee reg-args=ax,dx,bx */
extern uint32_t read_far_block(uint16_t item_size_lo, uint16_t item_size_hi, uint16_t stream, uint16_t count_lo, uint16_t count_hi, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-mem addr=0x0168 */
extern uint16_t startup_map_fourth_layer_offset;
/* @casm-mem addr=0x016A */
extern uint16_t startup_map_fourth_layer_segment;
/* @casm-stub addr=0x42EF seg=0x0000 cc=far-caller */
extern void read_terrain_properties_local(int16_t terrain);
/* @casm-mem addr=0x2345 */
extern uint8_t startup_beginmenu_2345[];
/* @casm-mem addr=0x234F */
extern uint8_t startup_america_234f[];
/* @casm-mem addr=0x20E2 */
extern uint8_t startup_colony_prefix[];
/* @casm-mem addr=0x20E9 */
extern uint8_t startup_save_extension[];
/* @casm-stub addr=0x181F:0x0E9A cc=far-callee reg-args=ax,dx */
extern uint8_t far *format_save_slot_number(int16_t slot, int16_t digit_count, uint8_t far *buffer);
/* @casm-stub addr=0x0BE2 seg=0x0000 cc=far-caller */
extern uint32_t load_terrain_sheet_local(uint8_t *key);
/* @casm-mem addr=0x20DA */
extern uint8_t startup_terrain_key[];
/* @casm-stub addr=0x432B seg=0x0000 cc=far-caller */
extern void reload_vga_palette_local(void);
/* @casm-stub addr=0x4312 seg=0x0000 cc=far-caller */
extern void load_game_text_and_rules_local(void);
/* @casm-stub addr=0x4308 seg=0x0000 cc=far-caller */
extern void initialize_building_and_rule_links_local(void);
/* @casm-mem addr=0x20F6 */
extern uint8_t startup_savegame_key[];
/* @casm-stub addr=0x11DB seg=0x0000 cc=far-caller */
extern uint32_t build_save_slot_dialog_local(uint8_t *dialog_key, int16_t mode);
/* @casm-mem addr=0x211A */
extern uint8_t startup_loadgame_key[];
/* @casm-mem addr=0x239B */
extern uint8_t startup_cursor_key[];
/* @casm-stub addr=0x1A1F:0x0372 cc=far-caller reg-args=bx,ax */
extern uint32_t load_sprite_resource_key(uint8_t *key, uint16_t size);
/* @casm-mem addr=0x23A2 */
extern uint8_t startup_woodtile_key[];
/* @casm-mem addr=0x217A */
extern uint8_t startup_save_signature_text[];
/* @casm-stub addr=0x1A1F:0x0DE4 cc=far-caller reg-args=bx,ax */
extern uint16_t write_save_signature(uint8_t *text, uint16_t stream);
/* Typed resource, save-dialog and record views used by complete C89 functions. */
/* @casm-stub addr=0x181F:0x027C cc=far-caller */
extern uint32_t allocate_terrain_sprite_sheet(int16_t count);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void draw_terrain_sprite(int16_t sprite_index, int16_t *descriptor, int16_t x, int16_t y, uint16_t source_offset, uint16_t source_segment);
/* @casm-mem addr=0x20FF */
extern uint8_t save_good_key[];
/* @casm-mem addr=0x2108 */
extern uint8_t save_memory_key[];
/* @casm-mem addr=0x2110 */
extern uint8_t save_error_key[];
/* @casm-mem addr=0x543F */
extern uint8_t save_player_control_at_offset[];
/* @casm-mem addr=0x8394 */
extern uint8_t difficulty_format_bytes[];
/* @casm-mem addr=0x8D0A */
extern uint8_t owner_format_bytes[];
/* @casm-mem addr=0x9800 */
extern uint8_t season_format_bytes[];
/* @casm-mem addr=0x2DE0 */
extern uint16_t save_summary_format_id;
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t show_save_load_result_message(uint8_t *section, uint8_t *key, int16_t variant);
/* @casm-mem addr=0x087C */
extern uint8_t startup_game_section[];
/* @casm-mem addr=0x2123 */
extern uint8_t load_good_key[];
/* @casm-mem addr=0x212C */
extern uint8_t load_not_key[];
/* @casm-mem addr=0x2134 */
extern uint8_t load_old_key[];
/* @casm-mem addr=0x213C */
extern uint8_t load_size_key[];
/* @casm-mem addr=0x2145 */
extern uint8_t save_mem_key[];
/* @casm-mem addr=0x214D */
extern uint8_t load_error_key[];
/* @casm-stub addr=0x1A1F:0x0DEE cc=far-callee reg-args=bx,ax */
extern int16_t read_save_signature(uint8_t *buffer, int16_t stream);
/* @casm-mem addr=0x2F74 */
extern uint8_t terrain_name_at_offset[];
/* @casm-mem addr=0x2F7B */
extern uint8_t terrain_cost_by_offset[];
/* @casm-mem addr=0x9790 */
extern uint8_t rule_link_extra_at_offset[];
/* @casm-stub addr=0x42FE seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern void set_rule_link_record_local(int16_t kind, int16_t flags, int16_t extra, int16_t record_id, int16_t category, int16_t successor);
/* @casm-stub addr=0x1A1F:0x0A78 cc=far-callee */
extern void read_vga_palette(uint8_t far *buffer);
/* @casm-stub addr=0x1A1F:0x0A6A cc=far-callee reg-args=ax */
extern void apply_vga_palette(int16_t first_color, uint8_t far *buffer);
/* @casm-mem addr=0x8D62 */
extern uint8_t building_category_slots[];

/* @casm-mem addr=0x8554 */
extern uint8_t startup_map_filename_8554[];
/* @casm-mem addr=0x53DE */
extern uint16_t startup_ds_53de_word;
/* @casm-mem addr=0x53E2 */
extern uint16_t startup_expeditionary_force_2_table[];
/* @casm-mem addr=0x85A8 */
extern uint16_t startup_map_surface_rows;
/* @casm-mem addr=0x85AA */
extern uint16_t startup_map_surface_stride;
/* @casm-mem addr=0x85AC */
extern uint16_t startup_map_surface_offset;
/* @casm-mem addr=0x85AE */
extern uint16_t startup_map_surface_segment;
/* @casm-mem addr=0x883A */
extern uint8_t startup_table_883a_byte[];
/* @casm-mem addr=0x883C */
extern uint8_t startup_table_883c_byte[];
/* @casm-mem addr=0x3146 */
extern uint8_t unit_type_at_offset[];
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_at_offset[];
/* @casm-mem addr=0x314D */
extern uint8_t unit_goto_x_at_offset[];
/* @casm-mem addr=0x314E */
extern uint8_t unit_goto_y_at_offset[];
/* @casm-mem addr=0x315B */
extern uint8_t unit_cargo_at_offset[];
/* @casm-mem addr=0x5440 */
extern uint8_t player_start_word_at_offset[];
/* @casm-mem addr=0x540A */
extern uint8_t extra_game_flags[];
/* @casm-mem addr=0x53A9 */
extern uint8_t father_owners[];
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void startup_fill_rect_solid(int16_t x, int16_t y, int16_t width, int16_t color, int16_t height, uint16_t rows, uint16_t stride, uint16_t off, uint16_t seg);

/* Opening menu drawing veneers and display descriptor words. */
/* @casm-mem addr=0x2DA8 */
extern uint16_t opening_display_rows;
/* @casm-mem addr=0x2DAA */
extern uint16_t opening_display_stride;
/* @casm-stub addr=0x181F:0x053C cc=far-caller */
extern void opening_prepare(void);
/* @casm-stub addr=0x181F:0x040A cc=far-caller */
extern void opening_prepare_load(void);
/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void opening_fill_background(uint8_t color, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern void opening_blit(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t h1, uint16_t stride1, uint16_t off1, uint16_t seg1, uint16_t h2, uint16_t stride2, uint16_t off2, uint16_t seg2);
/* @casm-stub addr=0x1A1F:0x0DF8 cc=far-callee reg-args=ax,dx,bx */
extern void opening_replace_color(int16_t x, int16_t y, int16_t w, int16_t old_color, int16_t new_color, int16_t h, uint16_t rows, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void opening_restore_clip(int16_t x, int16_t y, int16_t mode, int16_t h, int16_t w, int16_t flags);

/* @casm-stub addr=0x0D1D:0x0FB2 cc=far-caller */
extern void opening_copy_palette(uint8_t far *dst, uint16_t src_off, uint16_t src_seg, uint16_t count);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern int16_t opening_upload_palette(uint8_t far *palette);

/* Menu construction uses the observed split far-pointer ABI. */
/* @casm-stub addr=0x1A1F:0x02D2 cc=far-caller */
extern uint32_t menu_allocate(int16_t size, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x1A1F:0x031A cc=far-caller */
extern void append_menu_group_words(uint16_t dialog_off, uint16_t dialog_seg, uint8_t far *label, int16_t id, int16_t align);
/* @casm-stub addr=0x1A1F:0x033E cc=far-caller */
extern void append_menu_item_words(uint16_t dialog_off, uint16_t dialog_seg, int16_t group, uint8_t far *label, int16_t id);
/* @casm-stub addr=0x1A1F:0x033E cc=far-caller */
extern uint32_t menu_append_item_pair(uint16_t dialog_off, uint16_t dialog_seg, uint16_t group, uint8_t far *label, uint16_t id);

/* Startup resource/surface calls use the original register and stack ABI. */
/* @casm-mem addr=0x8D82 */
extern uint16_t startup_timer_high;
/* @casm-mem addr=0x083C */
extern uint16_t startup_cursor_segment;
/* @casm-mem addr=0x237D */
extern uint8_t startup_palette_key[];
/* @casm-mem addr=0x2389 */
extern uint8_t startup_font_intro[];
/* @casm-mem addr=0x2392 */
extern uint8_t startup_font_tiny[];
/* @casm-mem addr=0x23AB */
extern uint8_t startup_parch_key[];
/* @casm-mem addr=0x23B1 */
extern uint8_t startup_opentile_key[];
/* @casm-mem addr=0x23BA */
extern uint8_t startup_sound_key[];
/* @casm-mem addr=0x8330 */
extern uint8_t startup_surface_8330[];
/* @casm-mem addr=0x93F0 */
extern uint8_t startup_gfx_rect_a[];
/* @casm-mem addr=0x93F8 */
extern uint8_t startup_gfx_rect_b[];
/* @casm-mem addr=0x2608 */
extern uint8_t startup_sound_mode;
/* @casm-stub addr=0x1A1F:0x0E36 cc=far-caller reg-args=ax */
extern void startup_video_prepare(int16_t mode);
/* @casm-stub addr=0x1A1F:0x0E28 cc=far-callee reg-args=bx */
extern int16_t startup_read_palette(uint8_t *key, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x0E02 cc=far-callee reg-args=bx,ax,dx */
extern void startup_allocate_surface(uint8_t *surface, int16_t width, int16_t height);
/* @casm-stub addr=0x1A1F:0x0A86 cc=far-callee reg-args=bx */
extern uint32_t startup_load_font(uint8_t *key);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void startup_draw_sprite(int16_t id, uint8_t *surface, int16_t x, int16_t y, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x08DC cc=far-caller */
extern void startup_prepare_audio(void);
/* @casm-stub addr=0x1A1F:0x0E6A cc=far-callee reg-args=bx,ax,dx */
extern void startup_load_audio(uint8_t *key, uint8_t mode, uint16_t options, uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t f);
/* @casm-stub addr=0x1A1F:0x0E5C cc=far-caller */
extern void startup_enter_game(void);
/* @casm-stub addr=0x181F:0x0398 cc=far-caller */
extern void startup_prepare_turn(void);
/* @casm-mem addr=0x260C */
extern uint16_t startup_sound_word_260c;
/* @casm-mem addr=0x260E */
extern uint16_t startup_sound_word_260e;
/* @casm-mem addr=0x2610 */
extern uint16_t startup_sound_word_2610;
/* @casm-mem addr=0x2612 */
extern uint16_t startup_sound_word_2612;
/* @casm-mem addr=0x2614 */
extern uint16_t startup_sound_word_2614;
/* @casm-mem addr=0x2616 */
extern uint16_t startup_sound_word_2616;

/* @casm-stub addr=0x1A1F:0x0C9C cc=far-callee reg-args=ax,dx,bx */
extern uint32_t save_far_block_pointer(uint16_t size_lo, uint16_t size_hi, uint16_t stream, uint16_t count_lo, uint16_t count_hi, uint8_t far *buffer);

/* @casm-stub addr=0x1A1F:0x0CB4 cc=far-callee reg-args=ax,dx,bx */
extern uint32_t read_far_block_pointer(uint16_t size_lo, uint16_t size_hi, uint16_t stream, uint16_t count_lo, uint16_t count_hi, uint8_t far *buffer);
/* @casm-mem addr=0x5386 */
extern uint8_t startup_sound_options_byte;

/* Text/rule initialization projections at observed DS field offsets. */
/* @casm-stub addr=0x1A1F:0x0B2E cc=far-caller */
extern int16_t rules_read_number_alternate(void);
/* @casm-mem addr=0x9602 */
extern uint8_t class_name_id_at_offset[];
/* @casm-mem addr=0x9604 */
extern uint8_t class_value_at_offset[];
/* @casm-mem addr=0x8F82 */
extern uint8_t building_name_id_at_offset[];
/* @casm-mem addr=0x8F8C */
extern uint8_t building_hammer_cost_at_offset[];
/* @casm-mem addr=0x8EA2 */
extern uint8_t profession_name_a_at_offset[];
/* @casm-mem addr=0x8EA4 */
extern uint8_t profession_name_b_at_offset[];
/* @casm-mem addr=0x8EA6 */
extern uint8_t profession_field_04_at_offset[];
/* @casm-mem addr=0x8EA8 */
extern uint8_t profession_field_06_at_offset[];
/* @casm-mem addr=0x5230 */
extern uint8_t unit_type_name_id_at_offset[];
/* @casm-mem addr=0x9632 */
extern uint8_t level_name_a_at_offset[];
/* @casm-mem addr=0x9634 */
extern uint8_t level_name_b_at_offset[];
/* @casm-mem addr=0x9636 */
extern uint8_t level_name_c_at_offset[];
/* @casm-mem addr=0x8D12 */
extern uint8_t tribe_name_a_at_offset[];
/* @casm-mem addr=0x8D14 */
extern uint8_t tribe_name_b_at_offset[];
/* @casm-mem addr=0x8D16 */
extern uint8_t tribe_name_c_at_offset[];
/* @casm-mem addr=0x9652 */
extern uint8_t father_name_id_at_offset[];

/* Save dialog's original register ABI and far text argument words. */
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern uint32_t save_slot_open_dialog(uint8_t *file, int16_t key, int16_t flags);
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t save_slot_pixel_width(int16_t mode, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void save_slot_append_entry(uint16_t dialog_off, uint16_t dialog_seg, uint8_t far *text, int16_t id);

/* Build the Game, View, Orders, Reports, Trade, Cheat, and Pedia menu groups from resources. */
/* @casm-func addr=0x0000 seg=0x0000 size=2826 cc=far-caller save-regs=di,si locals="int16_t menu_segment, uint8_t frame_reserved_02[2]" label=ovl_26_thunk_05A8 */
int16_t initialize_game_menu(void) {
  int16_t menu_segment;
  uint8_t frame_reserved_02[2];
  int16_t working_value;
  int16_t menu_group_id;
  int16_t menu_cursor;

  menu_group_id = 1;
  uint32_t dialog = (menu_allocate(4000, menu_font_offset, menu_font_segment));
  menu_dialog_offset = (uint16_t)dialog;
  menu_dialog_segment = (uint16_t)(dialog >> 16);
  working_value = (uint16_t)(dialog >> 16);
  working_value |= menu_dialog_offset;
  if (working_value == 0) {
    /* @casm branch=near */ goto finish_menu_init;
  }
  working_value = open_resource_section(startup_key_menu, startup_key_game);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), menu_group_id, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), menu_group_id));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 2));
#ifdef __CASM__
  working_value = (append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint16_t)menu_separator_a2, dos_get_ds(), 0));
#else
  working_value = (append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint16_t)(uintptr_t)menu_separator_a2, dos_get_ds(), 0));
#endif
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 3));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 4));
#ifdef __CASM__
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint16_t)menu_separator_a3, dos_get_ds(), 0));
#else
  working_value = (append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint16_t)(uintptr_t)menu_separator_a3, dos_get_ds(), 0));
#endif
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 26));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 27));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, 8356, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 28));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, menu_group_id, 8357, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 30));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, menu_group_id, (uint8_t __far *)read_resource_line(), 31));
  working_value = open_resource_section(0, startup_key_view);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 2, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 32));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 33));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 34));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 2, 8363, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 35));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 2, 8364, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 36));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 37));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 2, 8365, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 38));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 39));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 40));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 41));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 2, 8366, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 42));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 2, (uint8_t __far *)read_resource_line(), 43));
  working_value = open_resource_section(0, startup_key_orders_20af);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 3, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x300));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x301));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x302));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x303));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x304));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 3, 8374, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x310));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x311));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x312));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x313));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x314));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x315));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x316));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x317));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 3, 8375, dos_get_ds(), 255));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x320));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x321));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x322));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x323));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 3, 8376, dos_get_ds(), 256));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x330));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 3, 8377, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x331));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 3, (uint8_t __far *)read_resource_line(), 0x332));
  working_value = open_resource_section(0, startup_key_reports);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 4, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 64));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 4, 8386, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 65));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 66));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 67));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 68));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 4, 8387, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 69));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 70));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 71));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 72));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 4, 8388, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 4, (uint8_t __far *)read_resource_line(), 73));
  working_value = open_resource_section(0, startup_key_trade);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 5, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 5, (uint8_t __far *)read_resource_line(), 80));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 5, (uint8_t __far *)read_resource_line(), 81));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 5, (uint8_t __far *)read_resource_line(), 82));
  working_value = open_resource_section(0, startup_key_cheat);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 6, working_value));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 98));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 99));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 6, 8399, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 101));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 102));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 6, 8400, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 103));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 104));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 6, 8401, dos_get_ds(), 0));
  {
    uint32_t item = (/* @casm order=rtl */ menu_append_item_pair(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 105));
    menu_cursor = (uint16_t)item;
    menu_segment = (uint16_t)(item >> 16);
  }
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 106));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 6, 8402, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 107));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 108));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 6, (uint8_t __far *)read_resource_line(), 111));
  dos_set_es(menu_segment);
  dos_es_store16((uint16_t)(menu_cursor + 2), 19);
  if ((cheat_options_byte & 32) == 0) {
    working_value = set_menu_group_disabled_words(menu_dialog_offset, menu_dialog_segment, 6, menu_group_id);
  }
  working_value = open_resource_section(0, startup_key_pedia_20d3);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_menu_init;
  (/* @casm order=rtl */ append_menu_group_words(menu_dialog_offset, menu_dialog_segment, (uint8_t __far *)read_resource_line(), 7, menu_group_id));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 112));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 113));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 114));
  working_value = (/* @casm order=rtl */ append_menu_item_words_6_result(menu_dialog_offset, menu_dialog_segment, 7, 8409, dos_get_ds(), 0));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 115));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 116));
  (/* @casm order=rtl */ append_menu_item_words(menu_dialog_offset, menu_dialog_segment, 7, (uint8_t __far *)read_resource_line(), 117));
  /* @casm form=sub-zero */ menu_group_id = 0;
finish_menu_init:
  ovl_24_thunk_1FB8__far_191F_0FB8();
  working_value = menu_group_id;
  return working_value;
}

/* Render the twelve terrain sprites into a packed tile sheet. */
/* @casm-func addr=0x0B0A seg=0x0000 size=180 cc=far-caller save-regs=di,si locals="uint8_t frame_reserved_00[4], int16_t sprite_count, uint8_t frame_reserved_06[2], int16_t tile_offset, uint8_t frame_reserved_0A[6], int16_t result_segment, int16_t result_offset, int16_t source_segment, int16_t source_offset, int16_t sheet_segment, int16_t sheet_offset, int16_t tile_descriptor[4]" label=ovl_26_thunk_2CCC */
uint32_t load_terrain_sprite_sheet(uint8_t *resource_key) {
  uint8_t frame_reserved_00[4];
  int16_t sprite_count;
  uint8_t frame_reserved_06[2];
  int16_t tile_offset;
  uint8_t frame_reserved_0A[6];
  int16_t result_segment;
  int16_t result_offset;
  int16_t source_segment;
  int16_t source_offset;
  int16_t sheet_segment;
  int16_t sheet_offset;
  int16_t tile_descriptor[4]; /* Height, stride, destination offset, segment. */
  /* @casm loc=ax form=sub-zero */ int16_t value = 0;
  int16_t index;
  int16_t destination;
  result_segment = value;
  result_offset = value;
  value = 12;
  sprite_count = value;
  {
    uint32_t sheet = allocate_terrain_sprite_sheet(value);
    index = (uint16_t)sheet;
    sheet_segment = (uint16_t)(sheet >> 16);
    {
      /* @casm loc=dx */ uint16_t high = (uint16_t)(sheet >> 16);
      high |= (uint16_t)sheet;
      if (high != 0) goto load_resource;
    }
  }
  startup_error_code = 801;
  /* @casm branch=short pad=nop2 */ goto done;
load_resource:
  {
    uint8_t *key = resource_key;
    uint32_t source = load_sprite_resource_key(key, 16384);
    source_offset = (uint16_t)source;
    source_segment = (uint16_t)(source >> 16);
    {
      /* @casm loc=dx */ uint16_t high = (uint16_t)(source >> 16);
      high |= (uint16_t)source;
      if (high != 0) goto render_sheet;
    }
  }
  startup_error_code = 802;
  /* @casm branch=short pad=nop */ goto done;
render_sheet:
  sheet_offset = index;
  value = 16;
  tile_descriptor[1] = value;
  tile_descriptor[0] = value;
  /* @casm form=sub-zero */ index = 0;
  {
    /* @casm loc=cx */ int16_t first_tile = sheet_offset;
    value = sheet_segment;
    destination = first_tile;
    tile_offset = value;
  }
  do {
    value = tile_offset;
    tile_descriptor[2] = destination;
    tile_descriptor[3] = value;
    {
      /* @casm loc=ax form=lea */ int16_t sprite = index + 1;
      draw_terrain_sprite(sprite, tile_descriptor, 0, 0, source_offset, source_segment);
    }
    destination += 256;
    value = (/* @casm form=lea */ index + 1);
    index = value;
  } while (index < 12);
  release_far_resource_words_2_result(source_offset, source_segment);
  value = sheet_offset;
  {
    int16_t segment = sheet_segment;
    result_offset = value;
    result_segment = segment;
  }
done:
  return ((uint32_t)(uint16_t)result_segment << 16) | (uint16_t)result_offset;
}

/* Load the terrain sheet and publish its segmented address. */
/* @casm-func addr=0x0BBE seg=0x0000 size=35 cc=far-caller no-prologue save-regs=si label=ovl_26_thunk_2CBE */
int16_t initialize_terrain_graphics(void) {
  int16_t status = 1;
  uint32_t sheet = (load_terrain_sheet_local(startup_terrain_key));
  terrain_sprite_sheet_offset = (uint16_t)sheet;
  terrain_sprite_sheet_segment = (uint16_t)(sheet >> 16);
  {
    uint16_t high = (uint16_t)(sheet >> 16);
    high |= terrain_sprite_sheet_offset;
    if (high == 0) goto done;
  }
  /* @casm form=sub-zero */ status = 0;
done:
  return status;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x1a1f:0xccc label=loc_0BE2 */
/* @casm-pad bytes=1 byte=0x00 */

/* Construct the COLONY save filename for a numbered slot. */
/* @casm-func addr=0x0BE8 seg=0x0000 size=44 cc=far-caller label=ovl_26_thunk_2CDA */
void format_save_filename(uint8_t *buffer, int16_t slot) {
  (/* @casm form=reset-sp */ crt_strcpy(buffer, startup_colony_prefix));
  format_save_slot_number(slot, 2, (uint8_t far *)buffer);
  crt_strcat(buffer, startup_save_extension);
  return;
}

/* Format a slot filename and write the current game. */
/* @casm-func addr=0x0C14 seg=0x0000 size=29 cc=far-caller locals="uint8_t filename[80]" label=ovl_26_thunk_05B6 */
int16_t save_game_to_slot(int16_t slot) {
  uint8_t filename[80];
  format_save_filename_local(filename, slot);
  return ovl_26_thunk_2CF6__far_1A1F_0CF6(filename);
}
/* @casm-pad bytes=1 byte=0x90 */

/* Read save headers and format each occupied slot for the save/load dialog. */
/* @casm-func addr=0x0C32 seg=0x0000 size=696 cc=far-caller save-regs=si locals="uint8_t frame_reserved_00[102], uint8_t saved_difficulty, uint8_t frame_reserved_68[24], int16_t saved_season, int16_t save_year, uint8_t frame_reserved_84[62], uint8_t description[80], int16_t dialog_segment, int16_t dialog_offset, int16_t nation, int16_t owner, int16_t slot, int16_t pass, int16_t has_save, uint8_t frame_reserved_120[52], uint8_t formatted_text[80], uint8_t save_summary[208], uint8_t frame_reserved_274[2]" label=ovl_26_thunk_2CE8 */
uint32_t build_save_slot_dialog(int16_t dialog_key, int16_t mode) {
  uint8_t frame_reserved_00[102];
#ifdef __CASM__
  /* @casm init=uninit */ uint8_t saved_difficulty;
#else
  /* The DOS frame overlaps the save header; host C needs its own buffer.
     Offsets below match the portable Ovl26GameHead layout. */
  uint8_t save_header[142];
  uint8_t saved_difficulty;
#endif
  uint8_t frame_reserved_68[24];
#ifdef __CASM__
  /* @casm init=uninit */ int16_t saved_season;
  /* @casm init=uninit */ int16_t save_year;
#else
  int16_t saved_season;
  int16_t save_year;
#endif
  uint8_t frame_reserved_84[62];
  uint8_t description[80];
  int16_t dialog_segment;
  int16_t dialog_offset;
  int16_t nation;
  int16_t owner;
  int16_t slot;
  int16_t pass;
  int16_t has_save;
  uint8_t frame_reserved_120[52];
  uint8_t formatted_text[80];
  uint8_t save_summary[208];
  uint8_t frame_reserved_274[2];
  int16_t working_value;
  int16_t table_offset;

  pass = 0;
  /* @casm form=sub-zero */ working_value = 0;
  dialog_segment = working_value;
  dialog_offset = working_value;
  working_value = set_dialog_font_words_result(menu_font_offset, menu_font_segment, dialog_font_kind);
open_slot_dialog_pass:
  {
    /* @casm loc=dx form=sub-zero */ int16_t flags = 0;
    has_save = flags;
    {
      uint32_t opened = (/* @casm form=lea */ save_slot_open_dialog(startup_game_section, dialog_key, flags));
      dialog_offset = (uint16_t)opened;
      dialog_segment = (uint16_t)(opened >> 16);
      working_value = (uint16_t)opened;
      {
        uint16_t high = (uint16_t)(opened >> 16);
        high |= working_value;
        if (high != 0) goto initialize_slot_entries;
      }
    }
  }
  /* @casm branch=near */ goto restore_slot_dialog_font;
initialize_slot_entries:
  {
    uint16_t ptr = dialog_offset;
    dos_set_es(dialog_segment);
    dos_es_store8((uint16_t)(ptr + 10), dos_es_load8((uint16_t)(ptr + 10)) | 1);
  }
  slot = 0;
  goto inspect_next_slot;
describe_saved_game:
  {
    int16_t record_offset = slot;
    save_slot_occupied[(uint16_t)record_offset] = 1;
    owner = 0xffff;
    nation = 0;
    /* @casm branch=short pad=nop */ goto check_for_human_owner;
  }
inspect_player_control:
  {
    if (nation >= EUROPEAN_NATION_COUNT) goto default_to_first_owner;
    int16_t selected_record = nation * PLAYER_STRIDE;
    if (*(save_summary + 49 + (uint16_t)selected_record) != 0) goto advance_player;
    working_value = nation;
    owner = working_value;
  }
advance_player:
  /* @casm form=inc */ ++nation;
check_for_human_owner:
  if (owner < 0) goto inspect_player_control;
default_to_first_owner:
  if (owner < 0) {
    owner = 0;
  }
  {
    description[0] = 0;
    {
      int16_t record_offset = (uint8_t)saved_difficulty;
      record_offset <<= 1;
      (/* @casm order=rtl */ save_append_format(description, *(uint16_t *)&difficulty_format_bytes[(uint16_t)record_offset]));
    }
#ifdef __CASM__
    working_value = (uint16_t)&description;
    working_value = (uint16_t)ovl_dispatch_50((uint8_t *)working_value);
#else
    working_value = (uint16_t)(uintptr_t)ovl_dispatch_50(description);
#endif
    /* @casm loc=si form=imul */ int16_t selected_record = owner * PLAYER_STRIDE;
    crt_strcpy(formatted_text, &save_summary[(uint16_t)selected_record]);
    goto check_player_name_length;
  }
measure_player_name:
  working_value = (/* @casm order=rtl form=sub-zero */ save_slot_pixel_width(0, (uint8_t far *)formatted_text, menu_font_offset, menu_font_segment));
  if (working_value <= 100) goto append_save_details;
#ifdef __CASM__
  working_value = (uint16_t)&formatted_text;
  working_value = crt_memcpy_near((uint8_t *)working_value);
#else
  working_value = crt_memcpy_near(formatted_text);
#endif
  table_offset = working_value;
  *(&formatted_text[table_offset] - 1) = 0;
check_player_name_length:
#ifdef __CASM__
  working_value = (uint16_t)&formatted_text;
  working_value = crt_memcpy_near((uint8_t *)working_value);
#else
  working_value = crt_memcpy_near(formatted_text);
#endif
  if (/* @casm form=or */ working_value != 0) goto measure_player_name;
append_save_details:
  {
    crt_strcat(description, formatted_text);
#ifdef __CASM__
    working_value = (uint16_t)&description;
    working_value = (uint16_t)ovl_dispatch_50((uint8_t *)working_value);
#else
    working_value = (uint16_t)(uintptr_t)ovl_dispatch_50(description);
#endif
    save_append_format(description, save_summary_format_id);
#ifdef __CASM__
    working_value = (uint16_t)&description;
    working_value = (uint16_t)ovl_dispatch_50((uint8_t *)working_value);
#else
    working_value = (uint16_t)(uintptr_t)ovl_dispatch_50(description);
#endif
    int16_t record_offset = owner;
    record_offset <<= 1;
    (/* @casm order=rtl */ save_append_format(description, *(uint16_t *)&owner_format_bytes[(uint16_t)record_offset]));
#ifdef __CASM__
    working_value = (uint16_t)&description;
    ovl_dispatch_52((uint8_t *)working_value);
#else
    ovl_dispatch_52(description);
#endif
    record_offset = saved_season;
    record_offset <<= 1;
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)description, find_nth_string_in_buf(*(uint16_t *)&season_format_bytes[(uint16_t)record_offset])));
    ovl_dispatch_50(description);
    append_int_to_buf((uint8_t far *)description, save_year);
  }
append_slot_description:
  working_value = slot;
  /* @casm form=inc */ ++working_value;
  save_slot_append_entry(dialog_offset, dialog_segment, (uint8_t far *)description, working_value);
  working_value = (save_slot_pixel_width(1, (uint8_t far *)description, startup_ds_1f9e_word, startup_ds_1fa0_word));
  if (working_value > 304) {
    has_save = 1;
  }
  /* @casm form=inc */ ++slot;
inspect_next_slot:
  if (has_save != 0) goto finish_slot_entries;
  working_value = mode;
  if (slot >= working_value) goto finish_slot_entries;
  format_save_filename_local(formatted_text, slot);
#ifdef __CASM__
  working_value = (/* @casm order=rtl */ ovl_26_thunk_2D04__far_1A1F_0D04(formatted_text, &frame_reserved_84[52], save_summary));
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto describe_saved_game;
#else
  working_value = ovl_26_thunk_2D04__far_1A1F_0D04(formatted_text, save_header, save_summary);
  if (working_value == 0) {
    saved_difficulty = save_header[0x26];
    crt_memcpy((uint8_t *)&saved_season, save_header + 0x0C, 2);
    crt_memcpy((uint8_t *)&save_year, save_header + 0x0A, 2);
    goto describe_saved_game;
  }
#endif
  {
    crt_strcpy(description, startup_empty_slot_label);
    int16_t record_offset = slot;
    save_slot_occupied[(uint16_t)record_offset] = 0;
    goto append_slot_description;
  }
finish_slot_entries:
  if (has_save != 0) {
    working_value = release_far_resource_words_2_result(dialog_offset, dialog_segment);
    /* @casm form=sub-zero */ working_value = 0;
    dialog_segment = working_value;
    dialog_offset = working_value;
  }
  /* @casm form=inc */ ++pass;
  if (has_save == 0) goto restore_slot_dialog_font;
  /* @casm branch=near */ if (pass <= 1) goto open_slot_dialog_pass;
restore_slot_dialog_font:
  working_value = set_dialog_font_words_result(startup_backbuffer_offset_word, startup_backbuffer_segment_word, dialog_font_kind);
  return casm_make32(dialog_segment, dialog_offset);
}

/* Choose a destination slot, confirm overwrites, and report save failures. */
/* @casm-func addr=0x0EEA seg=0x0000 size=478 cc=far-caller locals="uint8_t filename[80], int16_t slot, int16_t dialog_segment, int16_t dialog_offset, int16_t nation, int16_t result, int16_t owner" label=ovl_26_thunk_132E */
void show_save_game_dialog(void) {
  uint8_t filename[80];
  int16_t slot;
  int16_t dialog_segment;
  int16_t dialog_offset;
  int16_t nation;
  int16_t result;
  int16_t owner;
  int16_t value;
  uint8_t *section;
  uint8_t *message;
  {
    uint32_t dialog = (build_save_slot_dialog_local(startup_savegame_key, 8));
    dialog_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    {
      uint16_t high = (uint16_t)(dialog >> 16);
      high |= (uint16_t)dialog;
      /* @casm branch=near */ if (high == 0) goto cleanup;
    }
#ifdef __CASM__
    value = ovl_23_thunk_116A__far_191F_016A((struct Ovl23Dialog far *)(((uint32_t)(uint16_t)dialog_segment << 16) | (uint16_t)dialog));
#else
    value = ovl_23_thunk_116A__far_191F_016A((struct Ovl23Dialog *)dos_make_far_ptr(dialog_segment, (uint16_t)dialog));
#endif
  }
  /* @casm form=dec */ --value;
  slot = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto cleanup;
  release_far_resource_words_2_result(dialog_offset, dialog_segment);
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = value;
  dialog_offset = value;
  format_save_filename_local(filename, slot);
#ifdef __CASM__
  value = write_save_game_far((int16_t)filename);
#else
  value = write_save_game_far((int16_t)(uintptr_t)filename);
#endif
  result = value;
  crt_far_strcpy((uint8_t far *)last_save_filename, (uint8_t far *)filename);
  /* @casm branch=near */ if (result != 0) goto save_failed;
  owner = -1;
  nation = 0;
  /* @casm branch=short pad=nop */ goto check_owner;
check_nation:
  if (nation >= EUROPEAN_NATION_COUNT) goto owner_selected;
  {
    int16_t player_offset = nation * PLAYER_STRIDE;
    if (save_player_control_at_offset[(uint16_t)player_offset] != 0) goto next_nation;
  }
  value = nation;
  owner = value;
next_nation:
  /* @casm form=inc */ ++nation;
check_owner:
  if (owner < 0) goto check_nation;
owner_selected:
  if (owner < 0) {
    owner = 0;
  }
  filename[0] = 0;
  {
    /* @casm loc=bl */ uint8_t difficulty_byte = difficulty;
    uint16_t format_offset = difficulty_byte;
    format_offset <<= 1;
    (/* @casm order=rtl */ save_append_format(filename, *(uint16_t *)(difficulty_format_bytes + format_offset)));
  }
  ovl_dispatch_50(filename);
  value = owner * PLAYER_STRIDE;
#ifdef __CASM__
  value += (uint16_t)((uint8_t *)Player);
  crt_far_strcat((uint8_t far *)filename, (uint8_t far *)(uint8_t *)value);
#else
  value += (uint16_t)(uintptr_t)((uint8_t *)Player);
  crt_far_strcat(filename, ((uint8_t *)Player) + (uint16_t)(value - (uint16_t)(uintptr_t)((uint8_t *)Player)));
#endif
  ovl_dispatch_50(filename);
  save_append_format(filename, save_summary_format_id);
  ovl_dispatch_50(filename);
  {
    int16_t format_offset = owner;
    format_offset <<= 1;
    (/* @casm order=rtl */ save_append_format(filename, *(uint16_t *)(owner_format_bytes + (uint16_t)format_offset)));
  }
  ovl_dispatch_50(filename);
  ovl_dispatch_5E(filename);
  {
    int16_t season_offset = autumn;
    season_offset <<= 1;
    {
      uint8_t far *season = (/* @casm order=rtl */ find_nth_string_in_buf(*(uint16_t *)(season_format_bytes + (uint16_t)season_offset)));
      crt_far_strcat((uint8_t far *)filename, season);
    }
  }
  ovl_dispatch_50(filename);
  append_int_to_buf((uint8_t far *)filename, game_year);
  ovl_dispatch_60(filename);
  draw_display_viewport_inner_18606(1, (uint8_t far *)filename);
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = save_good_key;
  /* @casm branch=short pad=nop */ goto show_result;
save_failed:
  if (result == 2) {
    /* @casm form=lea */ section = startup_game_section;
    /* @casm form=lea */ message = save_memory_key;
    goto show_result;
  }
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = save_error_key;
show_result:
  (/* @casm form=sub-zero */ show_save_load_result_message(section, message, 0));
cleanup:
  value = dialog_segment;
  value |= dialog_offset;
  if (value != 0) {
    release_far_resource_words_2_result(dialog_offset, dialog_segment);
  }
  return;
}

/* Choose an occupied slot and report any load-format error. */
/* @casm-func addr=0x10C8 seg=0x0000 size=270 cc=far-caller locals="uint8_t filename[80], int16_t slot, int16_t status, int16_t dialog_segment, int16_t dialog_offset, int16_t loaded" label=ovl_26_thunk_1320 */
int16_t show_load_game_dialog(void) {
  uint8_t filename[80];
  int16_t slot;
  int16_t status;
  int16_t dialog_segment;
  int16_t dialog_offset;
  int16_t loaded;
  int16_t value;
  uint8_t *section;
  uint8_t *message;
  status = 1;
  {
    uint32_t dialog = (build_save_slot_dialog_local(startup_loadgame_key, 10));
    dialog_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    {
      uint16_t high = (uint16_t)(dialog >> 16);
      high |= (uint16_t)dialog;
      /* @casm branch=near */ if (high == 0) goto cleanup;
    }
#ifdef __CASM__
    value = ovl_23_thunk_116A__far_191F_016A((struct Ovl23Dialog far *)(((uint32_t)(uint16_t)dialog_segment << 16) | (uint16_t)dialog));
#else
    value = ovl_23_thunk_116A__far_191F_016A((struct Ovl23Dialog *)dos_make_far_ptr(dialog_segment, (uint16_t)dialog));
#endif
  }
  /* @casm form=dec */ --value;
  slot = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto cleanup;
  {
    int16_t offset = value;
    /* @casm branch=near */ if (save_slot_occupied[(uint16_t)offset] == 0) goto cleanup;
  }
  release_far_resource_words_2_result(dialog_offset, dialog_segment);
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = value;
  dialog_offset = value;
  format_save_filename_local(filename, slot);
#ifdef __CASM__
  value = read_save_game_far((int16_t)filename);
#else
  value = read_save_game_far((int16_t)(uintptr_t)filename);
#endif
  loaded = value;
  crt_far_strcpy((uint8_t far *)last_save_filename, (uint8_t far *)filename);
  if (loaded == 0) {
    /* @casm form=lea */ section = startup_game_section;
    /* @casm form=lea */ message = load_good_key;
    (/* @casm form=sub-zero */ show_save_load_result_message(section, message, 0));
    status = 0;
    /* @casm branch=short pad=nop */ goto cleanup;
  }
  value = loaded;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value != 0) {
    /* @casm form=dec */ --value;
    if (value == 0) goto old_version;
    /* @casm form=dec */ --value;
    if (value == 0) goto wrong_size;
    /* @casm form=dec */ --value;
    if (value == 0) goto no_memory;
    goto unknown_error;
  }
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = load_not_key;
show_error:
  (/* @casm form=sub-zero */ show_save_load_result_message(section, message, 0));
  /* @casm branch=short pad=nop */ goto cleanup;
old_version:
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = load_old_key;
  goto show_error;
wrong_size:
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = load_size_key;
  goto show_error;
no_memory:
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = save_mem_key;
  goto show_error;
unknown_error:
  /* @casm form=lea */ section = startup_game_section;
  /* @casm form=lea */ message = load_error_key;
  (/* @casm form=sub-zero */ show_save_load_result_message(section, message, 0));
  status = 2;
cleanup:
  value = dialog_segment;
  value |= dialog_offset;
  if (value != 0) {
    release_far_resource_words_2_result(dialog_offset, dialog_segment);
  }
  return status;
}
/* @casm-thunk target=0x1a1f:0xcda label=loc_11D6 */
/* @casm-thunk target=0x1a1f:0xce8 label=loc_11DB */

/* Enumerate DOS directory entries and present a paged file picker. */
/* @casm-func addr=0x11E0 seg=0x0000 size=515 cc=far-caller save-regs=di,si locals="int16_t page, int16_t entry_end, int16_t row, int16_t page_start, int16_t page_index, uint8_t frame_reserved_0A[4], int16_t selection, int16_t first_entry, int16_t dialog_segment, int16_t dialog_offset, uint8_t frame_reserved_16[4], uint8_t entry_text[40], uint8_t frame_reserved_42[2], uint8_t resource_buffer[128]" label=ovl_26_thunk_2DBA */
int16_t choose_file_from_directory(uint8_t *dialog_file, uint8_t *dialog_key, uint8_t *file_pattern, uint8_t *selected_filename) {
  int16_t page, entry_end, row, page_start, page_index;
  uint8_t frame_reserved_0A[4];
  int16_t selection, first_entry, dialog_segment, dialog_offset;
  uint8_t frame_reserved_16[4], entry_text[40], frame_reserved_42[2], resource_buffer[128];
  int16_t working_value;
  int16_t table_offset;
  int16_t saved_offset;
  selection = -1;
  /* @casm form=sub-zero */ working_value = 0;
  dialog_segment = working_value;
  dialog_offset = working_value;
  page_index = working_value;
  page = working_value;
#ifdef __CASM__
  working_value = (uint16_t)&entry_text;
  working_value = find_first_matching_file((uint16_t)file_pattern, 0, working_value);
#else
  working_value = (uint16_t)(uintptr_t)&entry_text;
  working_value = find_first_matching_file((uint16_t)(uintptr_t)file_pattern, 0, working_value);
#endif
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto no_matching_files;
  table_offset = page;
  do {
    /* @casm form=inc */ ++table_offset;
#ifdef __CASM__
    working_value = (uint16_t)&entry_text;
#else
    working_value = (uint16_t)(uintptr_t)&entry_text;
#endif
    working_value = find_next_matching_file(working_value);
  } while (/* @casm form=or */ working_value == 0);
calculate_page_count:
  /* @casm branch=near */ if (/* @casm form=or */ table_offset == 0) goto no_file_dialog;
  working_value = (/* @casm form=lea */ table_offset + 9);
  {
    /* @casm loc=cx */ int16_t divisor = 10;
    working_value = working_value / divisor;
  }
  first_entry = working_value;
collect_file_page:
  page = -1;
  row = 0;
  table_offset = page_index;
  working_value = table_offset;
  table_offset <<= 2;
  table_offset += working_value;
  table_offset <<= 1;
  working_value = (/* @casm form=lea */ table_offset + 9);
  entry_end = working_value;
#ifdef __CASM__
  working_value = (uint16_t)&entry_text;
  working_value = find_first_matching_file((uint16_t)file_pattern, 0, working_value);
#else
  working_value = (uint16_t)(uintptr_t)&entry_text;
  working_value = find_first_matching_file((uint16_t)(uintptr_t)file_pattern, 0, working_value);
#endif
  if (/* @casm form=or */ working_value != 0) goto no_files_on_page;
  page_start = table_offset;
  table_offset = row;
  saved_offset = page;
inspect_file_entry:
  /* @casm form=inc */ ++saved_offset;
  if (page_start > saved_offset) goto advance_directory_search;
  if (entry_end < saved_offset) goto advance_directory_search;
  {
    /* @casm loc=cx */ uint16_t auxiliary_value;
#ifdef __CASM__
    (/* @casm order=rtl */ crt_strcpy((uint8_t *)((/* @casm form=shift-add anchor=here */ (table_offset++ * 13)) + (auxiliary_value = (uint16_t)&resource_buffer)), entry_text + 30));
#else
    crt_strcpy(resource_buffer + table_offset++ * 13, entry_text + 30);
#endif
  }
advance_directory_search:
#ifdef __CASM__
  working_value = (uint16_t)&entry_text;
#else
  working_value = (uint16_t)(uintptr_t)&entry_text;
#endif
  working_value = find_next_matching_file(working_value);
  if (/* @casm form=or */ working_value != 0) goto check_page_entries;
  if (table_offset < 10) goto inspect_file_entry;
check_page_entries:
  if (/* @casm form=or */ table_offset != 0) goto open_file_dialog;
  page = table_offset;
  saved_offset = dialog_offset;
  goto finish_file_page;
no_matching_files:
  table_offset = page;
  goto calculate_page_count;
no_files_on_page:
  table_offset = row;
  /* @casm branch=short pad=nop */ goto check_page_entries;
open_file_dialog:
  {
    uint8_t *section = dialog_file;
    uint8_t *key = dialog_key;
    uint32_t dialog = (/* @casm form=sub-zero */ open_resource_dialog_words(section, key, 0));
    saved_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    /* @casm loc=dx */ uint16_t high = (uint16_t)(dialog >> 16);
    high |= (uint16_t)dialog;
    if (high != 0) goto populate_file_dialog;
  }
  dialog_offset = saved_offset;
no_file_dialog:
  table_offset = dialog_offset;
  /* @casm branch=near pad=nop */ goto release_remaining_dialog;
populate_file_dialog:
  if (page_index != 0) {
    working_value = (/* @casm order=rtl */ startup_far_words_191f_0176_5_result(saved_offset, dialog_segment, 8536, dos_get_ds(), 98));
  }
  {
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    if (/* @casm form=or */ table_offset <= 0) goto check_next_page;
    row = table_offset;
    dialog_offset = saved_offset;
    {
#ifdef __CASM__
      /* @casm loc=cx */ uint16_t buffer_offset = (uint16_t)&resource_buffer;
#else
      uint16_t buffer_offset = (uint16_t)(uintptr_t)&resource_buffer;
#endif
      page = buffer_offset;
      entry_end = zero;
      saved_offset = zero;
      table_offset = buffer_offset;
    }
  }
  do {
    working_value = (/* @casm form=lea */ saved_offset + 1);
    working_value = (/* @casm order=rtl */ startup_far_words_191f_0176_5_result(dialog_offset, dialog_segment, table_offset, dos_get_ss(), working_value));
    table_offset += 13;
    working_value = (/* @casm form=lea */ saved_offset + 1);
    saved_offset = working_value;
  } while (saved_offset < row);
  saved_offset = dialog_offset;
check_next_page:
  working_value = first_entry;
  /* @casm form=dec */ --working_value;
  if (working_value > page_index) {
    working_value = (/* @casm order=rtl */ startup_far_words_191f_0176_5_result(saved_offset, dialog_segment, 8543, dos_get_ds(), 99));
  }
  page = 0;
  working_value = run_resource_dialog_words(saved_offset, dialog_segment);
  /* @casm form=dec */ --working_value;
  selection = working_value;
  if (working_value != 97) goto check_next_page_choice;
  /* @casm form=dec */ --page_index;
request_page_redraw:
  page = 1;
  goto release_file_dialog;
check_next_page_choice:
  if (working_value != 98) goto release_file_dialog;
  /* @casm form=inc */ ++page_index;
  goto request_page_redraw;
release_file_dialog:
  working_value = release_far_resource_words_2_result(saved_offset, dialog_segment);
  /* @casm form=sub-zero */ working_value = 0;
  {
    int32_t sign_extended = (int32_t)working_value;
    saved_offset = (int16_t)sign_extended;
    dialog_segment = (int16_t)(sign_extended >> 16);
  }
finish_file_page:
  dialog_offset = saved_offset;
  /* @casm branch=near */ if (page != 0) goto collect_file_page;
  table_offset = saved_offset;
  if (selection < 0) goto release_remaining_dialog;
  saved_offset = selection;
  working_value = saved_offset;
  saved_offset <<= 1;
  saved_offset += working_value;
  saved_offset <<= 2;
  saved_offset += working_value;
#ifdef __CASM__
  working_value = (uint16_t)(resource_buffer + saved_offset);
  crt_strcpy(selected_filename, (uint8_t *)working_value);
#else
  working_value = (uint16_t)(uintptr_t)(resource_buffer + saved_offset);
  crt_strcpy(selected_filename, resource_buffer + saved_offset);
#endif
release_remaining_dialog:
  working_value = dialog_segment;
  working_value |= table_offset;
  if (working_value != 0) {
    working_value = dialog_segment;
    working_value = release_far_resource_words_2_result(table_offset, working_value);
  }
  working_value = selection;
  return working_value;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Restore the ordinary game dialog colors, bounds, and font. */
/* @casm-func addr=0x13E4 seg=0x0000 size=72 cc=far-caller no-prologue label=ovl_26_thunk_2D58 */
void restore_game_dialog_style(void) {
  int16_t value = dialog_default_y;
  intro_text_y = value;
  value = startup_dialog_default_bottom_byte;
  intro_text_bottom = value;
  value = startup_dialog_default_left_byte;
  intro_text_x = value;
  value = startup_dialog_default_right_byte;
  intro_text_right = value;
  value = startup_dialog_default_width_byte;
  intro_text_width = value;
  value = startup_dialog_default_primary_byte;
  intro_style_secondary = value;
  intro_style_primary = value;
  value = startup_dialog_default_accent_byte;
  intro_style_accent = value;
  value = startup_dialog_default_border_byte;
  intro_style_border = value;
  value = startup_dialog_default_background_byte;
  intro_style_background = value;
  dialog_font_offset = 0x93f0;
  intro_display_restore = 1;
  return;
}

/* Set the title-screen dialog style. */
/* @casm-func addr=0x142C seg=0x0000 size=60 cc=far-caller no-prologue label=ovl_26_thunk_2D74 */
void set_intro_dialog_style(void) {
  intro_text_x = 254;
  intro_text_right = 252;
  intro_text_width = 8;
  intro_style_accent = 46;
  {
      int16_t border_color = 253;
      intro_text_y = border_color;
      intro_style_border = border_color;
  }
  {
      int16_t background_color = 55;
      intro_style_secondary = background_color;
      intro_style_primary = background_color;
      intro_style_background = background_color;
  }
  dialog_font_offset = 0x9400;
  {
      /* @casm loc=ax form=sub-zero */ int16_t clear = 0;
      intro_text_bottom = clear;
      intro_display_restore = clear;
  }
  return;
}

/* Serialize DOS game records and map layers in their on-disk order. */
/* @casm-func addr=0x1468 seg=0x0000 size=1464 cc=far-caller save-regs=di,si locals="int16_t save_version, uint8_t frame_reserved_02[4]" label=ovl_26_thunk_2CF6 */
int16_t write_save_game(uint8_t *filename) {
  int16_t save_version;
  uint8_t frame_reserved_02[4];
  int16_t working_value;
#ifdef __CASM__
  int16_t save_stream_offset;
#else
  uintptr_t save_stream_offset;
#endif
  int16_t save_status;

  save_status = 1;
  if (save_format_selector != 0) {
    save_status = 2;
  }
#ifdef __CASM__
  working_value = (uint16_t)fwd_04AE_with_zero(filename, (int8_t *)save_write_mode);
  save_stream_offset = working_value;
#else
  save_stream_offset = (uintptr_t)fwd_04AE_with_zero(filename, (int8_t *)save_write_mode);
  working_value = save_stream_offset != 0;
#endif
  /* @casm branch=near */ if (/* @casm form=or */ save_stream_offset == 0) goto save_failed;
  working_value = (/* @casm form=lea */ write_save_signature(startup_save_signature_text, save_stream_offset));
  working_value = save_format_version;
  save_version = working_value;
  working_value = (/* @casm order=rtl */ crt_fwrite((uint8_t *)&save_version, 2, 1, (struct CrtStream *)save_stream_offset));
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_map_dimensions, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite((head_base + SAVE_HEADER_OFFSET), SAVE_HEADER_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(((uint8_t *)Player), SAVE_PLAYER_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_948e, 24, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  if (colony_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fwrite(((uint8_t *)Colony), (colony_count * COLONY_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto save_failed;
  }
  if (unit_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fwrite(((uint8_t *)Unit), (unit_count * UNIT_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto save_failed;
  }
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(((uint8_t *)Nation), SAVE_NATION_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  if (tribe_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fwrite(((uint8_t *)Tribe), (tribe_count * TRIBE_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto save_failed;
  }
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_5ad6, 624, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(nation_personality_at_offset, 12, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_8cfc, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(wagon_train_limit_by_nation, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9408, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_940c, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9410, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9180, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9414, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9418, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_941c, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9424, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9428, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_942c, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_924c, 76, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_947e, 16, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_95f2, 16, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_94a6, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_94e6, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_95b2, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9526, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_918c, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9572, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_944e, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_0336, 1, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9184, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_9622, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_962a, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(save_block_91cc, 128, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(startup_visible_rows_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(startup_visible_cols_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite(startup_map_overlay_count_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite((uint8_t *)&startup_map_scroll_rows_word, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fwrite((uint8_t *)&startup_map_scroll_cols_word, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto save_failed;
  {
    uint32_t written = save_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_terrain_layer_offset, map_terrain_layer_segment);
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = save_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_mask_layer_offset, map_mask_layer_segment);
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = save_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_visitor_layer_offset, map_visitor_layer_segment);
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = save_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, startup_map_fourth_layer_offset, startup_map_fourth_layer_segment);
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(270, 0, save_stream_offset, 1, 0, 0x86f6, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(270, 0, save_stream_offset, 1, 0, 0x85e8, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(32, 0, save_stream_offset, 1, 0, 0x945e, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(32, 0, save_stream_offset, 1, 0, 0x85c8, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    if (high == 0) goto save_failed;
  }
  seed_game_random_result(game_random_seed);
  {
    uint32_t written = (save_far_block_pointer(4, 0, save_stream_offset, 1, 0, (uint8_t far *)frame_reserved_02));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(4, 0, save_stream_offset, 1, 0, 0x8d80, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (/* @casm order=rtl */ save_far_block(2, 0, save_stream_offset, 1, 0, 0x190, dos_get_ds()));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    if (high == 0) goto save_failed;
  }
  {
    uint32_t written = (save_far_block(888, 0, save_stream_offset, 1, 0, (/* @casm form=imm16 */ 0), 0x1b22));
    uint16_t high = (uint16_t)(written >> 16);
    working_value = (uint16_t)written;
    high |= working_value;
    if (high == 0) goto save_failed;
  }
#if defined(NATIVE39_BUILD) && (defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED))
  {
    extern int8_t col_patch_unit_route[COL_PATCH_MAX_UNITS];
    extern uint8_t col_patch_unit_auto[COL_PATCH_MAX_UNITS];
    int16_t need_ua = 0, i;
    if (trade_route_count > 12) {
      uint8_t magic[4] = {'C', 'R', '6', '5'};
      crt_fwrite(magic, 4, 1, (struct CrtStream *)save_stream_offset);
      save_far_block(3848, 0, save_stream_offset, 1, 0, 888, 0x1b22);
      crt_fwrite((uint8_t *)col_patch_unit_route, COL_PATCH_MAX_UNITS, 1, (struct CrtStream *)save_stream_offset);
      need_ua = 1;
    }
    for (i = 0; i < COL_PATCH_MAX_UNITS && !need_ua; ++i) {
      if (col_patch_unit_auto[i] != 0) need_ua = 1;
    }
    for (i = 0; i < (int16_t)colony_count && !need_ua; ++i) {
      if ((((uint8_t *)&Colony[i])[0x8F] & 0x40) != 0) need_ua = 1;
    }
    if (need_ua) {
      uint8_t ua_magic[4] = {'U', 'A', '0', '2'};
      crt_fwrite(ua_magic, 4, 1, (struct CrtStream *)save_stream_offset);
      crt_fwrite(col_patch_unit_auto, COL_PATCH_MAX_UNITS, 1, (struct CrtStream *)save_stream_offset);
    }
  }
#endif
  /* @casm form=sub-zero */ save_status = 0;
save_failed:
  if (/* @casm form=or */ save_stream_offset == 0) goto return_save_status;
  working_value = file_close_impl((struct CrtStream *)save_stream_offset);
  if (/* @casm form=or */ save_status == 0) goto return_save_status;
  working_value = crt_delete_dos_path(filename);
return_save_status:
  working_value = save_status;
  return working_value;
}

/* Read a save signature, version, dimensions, and summary without loading the game. */
/* @casm-func addr=0x1A20 seg=0x0000 size=256 cc=far-caller save-regs=di,si locals="int16_t map_area_high, int16_t map_area_low, int16_t save_version, uint32_t map_dimensions, uint8_t signature[80]" label=ovl_26_thunk_2D04 */
int16_t inspect_save_header(uint8_t *filename, uint8_t *header, uint8_t *details) {
  int16_t map_area_high;
  int16_t map_area_low;
  int16_t save_version;
  uint32_t map_dimensions;
  uint8_t signature[80];
  int16_t status = SAVE_READ_IO_ERROR;
  /* @casm loc=di */ struct CrtStream *stream;
  int16_t value;
  if (save_format_selector != 0) {
    status = SAVE_READ_NO_MEMORY;
  }
  stream = fwd_04AE_with_zero(filename, (int8_t *)save_inspect_mode);
  /* @casm branch=near */ if (/* @casm form=or */ stream == 0) goto done;
#ifdef __CASM__
  value = read_save_signature(signature, (int16_t)stream);
#else
  value = read_save_signature(signature, (int16_t)(uintptr_t)stream);
#endif
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  value = crt_strcmp(startup_save_signature_text, signature);
  if (/* @casm form=or */ value == 0) goto read_version;
bad_version:
  status = SAVE_READ_UNRECOGNIZED_FORMAT;
  goto done;
read_version:
  value = (/* @casm order=rtl */ crt_fread((uint8_t *)&save_version, 2, 1, stream));
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  {
    /* @casm loc=dx */ int16_t version = save_format_version;
    if (save_version > version) goto bad_version;
    if (save_version >= version) goto read_dimensions;
  }
  status = SAVE_READ_OLD_VERSION;
  /* @casm branch=short pad=nop2 */ goto done;
read_dimensions:
  value = (/* @casm order=rtl */ crt_fread((uint8_t *)&map_dimensions, 4, 1, stream));
  if (/* @casm form=or */ value == 0) goto done;
  {
    int16_t height = (int16_t)(map_dimensions >> 16);
    int32_t area = (int32_t)height * (int16_t)map_dimensions;
    map_area_low = (uint16_t)area;
    map_area_high = (uint16_t)((uint32_t)area >> 16);
    {
      int16_t area_high = (uint16_t)((uint32_t)area >> 16);
      value = map_layer_bytes_high;
      value |= map_layer_bytes_low;
      if (value == 0) goto read_header;
      value = map_area_low;
      if (/* @casm form=dir-rm */ map_layer_bytes_low != value) goto bad_size;
      if (/* @casm form=dir-rm */ map_layer_bytes_high == area_high) goto read_header;
    }
  }
bad_size:
  status = SAVE_READ_WRONG_MAP_SIZE;
  goto done;
read_header:
  value = crt_fread(header, SAVE_HEADER_BYTES, 1, stream);
  if (/* @casm form=or */ value == 0) goto done;
  {
    /* @casm loc=cx */ uint8_t *detail_buffer = details;
    if (/* @casm form=or */ detail_buffer == 0) goto success;
    value = crt_fread(detail_buffer, SAVE_PLAYER_BYTES, 1, stream);
    if (/* @casm form=or */ value == 0) goto done;
  }
success:
  /* @casm form=sub-zero */ status = SAVE_READ_OK;
done:
  if (/* @casm form=or */ stream != 0) {
    file_close_impl(stream);
  }
  return status;
}

/* Validate and read the save file, then restore the map and game presentation. */
/* @casm-func addr=0x1B20 seg=0x0000 size=1901 cc=far-caller locals="uint8_t signature[80], int16_t map_area_high, int16_t map_area_low, int16_t load_status, int16_t map_height_local, int16_t map_width_local, int16_t header_valid, int16_t save_version, uint8_t frame_reserved_5E[4], int16_t save_stream_offset" label=ovl_26_thunk_2D12 */
int16_t read_save_game(uint8_t *filename) {
  uint8_t signature[80];
  int16_t map_area_high;
  int16_t map_area_low;
  int16_t load_status;
#ifdef __CASM__
  /* @casm init=uninit */ int16_t map_height_local;
  int16_t map_width_local;
#else
  /* The 4-byte read spans two adjacent words in the DOS stack frame. */
  int16_t map_dimensions_local[2];
#endif
  int16_t header_valid;
  int16_t save_version;
  uint8_t frame_reserved_5E[4];
#ifdef __CASM__
  int16_t save_stream_offset;
#else
  uintptr_t save_stream_offset;
#endif
  int16_t working_value;

  load_status = SAVE_READ_IO_ERROR;
  save_stream_offset = 0;
  header_valid = 0;
  if (save_format_selector != 0) {
    load_status = SAVE_READ_NO_MEMORY;
  }
#ifdef __CASM__
  working_value = (uint16_t)fwd_04AE_with_zero(filename, (int8_t *)save_read_mode);
  save_stream_offset = working_value;
#else
  save_stream_offset = (uintptr_t)fwd_04AE_with_zero(filename, (int8_t *)save_read_mode);
  working_value = save_stream_offset != 0;
#endif
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
  working_value = read_save_signature(signature, save_stream_offset);
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
#ifdef __CASM__
  working_value = (uint16_t)&signature;
  working_value = crt_strcmp((uint8_t *)8570, (uint8_t *)working_value);
#else
  working_value = crt_strcmp(startup_save_signature_text, signature);
#endif
  if (/* @casm form=or */ working_value == 0) goto read_version;
invalid_save_signature:
  load_status = SAVE_READ_UNRECOGNIZED_FORMAT;
  goto close_save_stream;
read_version:
  working_value = (/* @casm order=rtl */ crt_fread((uint8_t *)&save_version, 2, 1, (struct CrtStream *)save_stream_offset));
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
  working_value = save_format_version;
  if (save_version > working_value) goto invalid_save_signature;
  if (save_version < working_value) {
    load_status = SAVE_READ_OLD_VERSION;
    goto close_save_stream;
  }
#ifdef __CASM__
  working_value = (/* @casm order=rtl */ crt_fread((uint8_t *)&map_width_local, 4, 1, (struct CrtStream *)save_stream_offset));
#else
  working_value = crt_fread((uint8_t *)map_dimensions_local, 4, 1, (struct CrtStream *)save_stream_offset);
#endif
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
#ifdef __CASM__
  working_value = map_height_local;
  int32_t map_area = (int32_t)working_value * map_width_local;
#else
  working_value = map_dimensions_local[1];
  int32_t map_area = (int32_t)working_value * map_dimensions_local[0];
#endif
  map_area_low = (uint16_t)map_area;
  map_area_high = (uint16_t)((uint32_t)map_area >> 16);
  working_value = (uint16_t)map_area;
  {
    uint16_t high = (uint16_t)((uint32_t)map_area >> 16);
    /* @casm loc=cx */ int16_t auxiliary_value = map_layer_bytes_high;
    auxiliary_value |= map_layer_bytes_low;
    if (auxiliary_value == 0) goto validate_map_dimensions;
    if (working_value != map_layer_bytes_low) goto reject_map_size;
    if (high == map_layer_bytes_high) goto read_game_header;
  }
reject_map_size:
  load_status = SAVE_READ_WRONG_MAP_SIZE;
  goto close_save_stream;
validate_map_dimensions:
#ifdef __CASM__
  (/* @casm order=rtl */ crt_memcpy(save_map_dimensions, (uint8_t *)&map_width_local, 4));
#else
  crt_memcpy(save_map_dimensions, (uint8_t *)map_dimensions_local, 4);
#endif
  /* @casm form=sub-zero */ working_value = 0;
  working_value = ovl_25_thunk_2C72__far_1A1F_0C72(working_value);
  if (/* @casm form=or */ working_value != 0) {
    load_status = SAVE_READ_IO_ERROR;
    goto close_save_stream;
  }
  header_valid = 1;
read_game_header:
#ifdef __CASM__
  (/* @casm order=rtl */ crt_memcpy(save_map_dimensions, (uint8_t *)&map_width_local, 4));
#else
  crt_memcpy(save_map_dimensions, (uint8_t *)map_dimensions_local, 4);
#endif
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread((head_base + SAVE_HEADER_OFFSET), SAVE_HEADER_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(((uint8_t *)Player), SAVE_PLAYER_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_948e, 24, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  if (colony_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fread(((uint8_t *)Colony), (colony_count * COLONY_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
  }
  if (unit_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fread(((uint8_t *)Unit), (unit_count * UNIT_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
  }
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(((uint8_t *)Nation), SAVE_NATION_BYTES, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  if (tribe_count != 0) {
    working_value = (/* @casm order=rtl */ crt_fread(((uint8_t *)Tribe), (tribe_count * TRIBE_STRIDE), 1, (struct CrtStream *)save_stream_offset));
    /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto close_save_stream;
  }
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_5ad6, 624, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(nation_personality_at_offset, 12, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_8cfc, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(wagon_train_limit_by_nation, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9408, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_940c, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9410, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9180, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9414, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9418, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_941c, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9424, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9428, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_942c, 4, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_924c, 76, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_947e, 16, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_95f2, 16, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_94a6, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_94e6, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_95b2, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9526, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_918c, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9572, 64, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_944e, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_0336, 1, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9184, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_9622, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_962a, 8, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(save_block_91cc, 128, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(startup_visible_rows_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(startup_visible_cols_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread(startup_map_overlay_count_buffer, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread((uint8_t *)&startup_map_scroll_rows_word, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  /* @casm branch=near */ if (/* @casm form=or */ crt_fread((uint8_t *)&startup_map_scroll_cols_word, 2, 1, (struct CrtStream *)save_stream_offset) == 0) goto close_save_stream;
  {
    uint32_t read_count = read_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_terrain_layer_offset, map_terrain_layer_segment);
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = read_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_mask_layer_offset, map_mask_layer_segment);
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = read_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, map_visitor_layer_offset, map_visitor_layer_segment);
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = read_far_block(map_layer_bytes_low, map_layer_bytes_high,
          save_stream_offset, 1, 0, startup_map_fourth_layer_offset, startup_map_fourth_layer_segment);
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(270, 0, save_stream_offset, 1, 0, 0x86f6, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(270, 0, save_stream_offset, 1, 0, 0x85e8, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(32, 0, save_stream_offset, 1, 0, 0x945e, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(32, 0, save_stream_offset, 1, 0, 0x85c8, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (read_far_block_pointer(4, 0, save_stream_offset, 1, 0, (uint8_t far *)frame_reserved_5E));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(4, 0, save_stream_offset, 1, 0, 0x8d80, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (/* @casm order=rtl */ read_far_block(2, 0, save_stream_offset, 1, 0, 0x190, dos_get_ds()));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
  {
    uint32_t read_count = (read_far_block(888, 0, save_stream_offset, 1, 0, (/* @casm form=imm16 */ 0), 0x1b22));
    uint16_t high = (uint16_t)(read_count >> 16);
    working_value = (uint16_t)read_count;
    high |= working_value;
    /* @casm branch=near */ if (high == 0) goto close_save_stream;
  }
#if defined(NATIVE39_BUILD) && (defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED))
  {
    extern int8_t col_patch_unit_route[COL_PATCH_MAX_UNITS];
    extern uint8_t col_patch_unit_route_inited;
    extern uint8_t col_patch_unit_auto[COL_PATCH_MAX_UNITS];
    uint8_t magic[4] = {0, 0, 0, 0};
    int16_t got = crt_fread(magic, 4, 1, (struct CrtStream *)save_stream_offset);
    int16_t is_patched_save = 0;
    int16_t i;
    for (i = 0; i < COL_PATCH_MAX_UNITS; ++i) {
      col_patch_unit_route[i] = -1;
      col_patch_unit_auto[i] = 0;
    }
    col_patch_unit_route_inited = 1;
    if (got == 1 && magic[0] == 'C' && magic[1] == 'R' && magic[2] == '6' && (magic[3] == '4' || magic[3] == '5')) {
      int16_t rlen = (magic[3] == '5') ? COL_PATCH_MAX_UNITS : 300;
      read_far_block(3848, 0, save_stream_offset, 1, 0, 888, 0x1b22);
      crt_fread((uint8_t *)col_patch_unit_route, rlen, 1, (struct CrtStream *)save_stream_offset);
      is_patched_save = 1;
      /* Check for optional UA01/UA02 unit-automation trailer immediately following CR64/CR65 */
      magic[0] = magic[1] = magic[2] = magic[3] = 0;
      got = crt_fread(magic, 4, 1, (struct CrtStream *)save_stream_offset);
      if (got == 1 && magic[0] == 'U' && magic[1] == 'A' && magic[2] == '0' && (magic[3] == '1' || magic[3] == '2')) {
        int16_t ulen = (magic[3] == '2') ? COL_PATCH_MAX_UNITS : 300;
        crt_fread(col_patch_unit_auto, ulen, 1, (struct CrtStream *)save_stream_offset);
      }
    } else if (got == 1 && magic[0] == 'U' && magic[1] == 'A' && magic[2] == '0' && (magic[3] == '1' || magic[3] == '2')) {
      int16_t ulen = (magic[3] == '2') ? COL_PATCH_MAX_UNITS : 300;
      crt_fread(col_patch_unit_auto, ulen, 1, (struct CrtStream *)save_stream_offset);
      is_patched_save = 1;
    }
    if (!is_patched_save) {
      /* Vanilla save: ensure human colonies start with all automation flags OFF (opt-in). */
      for (i = 0; i < (int16_t)colony_count; ++i) {
        if (Colony[i].nation < EUROPEAN_NATION_COUNT && player_array[Colony[i].nation].control == 0) {
          ((uint8_t *)&Colony[i])[0x8F] = 0;
        }
      }
    }
  }
#endif
  working_value = (uint16_t)startup_sound_options_byte & 2;
  audio_paused = working_value;
  {
    /* @casm loc=cl */ uint8_t sound_flags = startup_sound_options_byte;
    /* @casm loc=cx */ int16_t sound_enabled = (uint16_t)sound_flags & 4;
    audio_enabled = sound_enabled;
    int16_t music_enabled = (uint16_t)startup_sound_options_byte & 8;
    startup_resource_counter_c_word = music_enabled;
    if (/* @casm form=or */ sound_enabled == 0) goto restore_music_lock;
    if (/* @casm form=or */ working_value == 0) goto restore_music_lock;
    if (/* @casm form=or */ music_enabled != 0) goto restore_random_seed;
  }
restore_music_lock:
  working_value = acquire_music_lock_result(1);
restore_random_seed:
  working_value = seed_game_random_result(game_random_seed);
  if ((game_options_low_byte & 1) != 0) {
    ovl_06_thunk_20D2__far_1A1F_00D2();
    goto refresh_game_state;
  }
  ovl_06_thunk_20E0__far_1A1F_00E0();
refresh_game_state:
  working_value = menu_dialog_segment;
  working_value |= menu_dialog_offset;
  if (working_value != 0) {
    working_value = ((uint16_t)cheat_options_byte << 8) & 8192;
    working_value = ((uint16_t)working_value < 1);
    working_value = set_menu_group_disabled_words(menu_dialog_offset, menu_dialog_segment, 6, working_value);
  }
  load_status = SAVE_READ_OK;
close_save_stream:
  if (save_stream_offset != 0) {
    working_value = file_close_impl((struct CrtStream *)save_stream_offset);
  }
  if (header_valid == 0) goto return_load_status;
  if (load_status == SAVE_READ_OK) goto return_load_status;
  working_value = release_far_resource_words_2_result(map_terrain_layer_offset, map_terrain_layer_segment);
  working_value = release_far_resource_words_2_result(map_mask_layer_offset, map_mask_layer_segment);
  working_value = release_far_resource_words_2_result(map_visitor_layer_offset, map_visitor_layer_segment);
  /* @casm form=sub-zero */ working_value = 0;
  map_layer_bytes_high = working_value;
  map_layer_bytes_low = working_value;
return_load_status:
  working_value = load_status;
  return working_value;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Choose the difficulty, nation, and player control settings. */
/* @casm-func addr=0x228E seg=0x0000 size=722 cc=far-caller save-regs=di,si locals="int16_t background_loaded, int16_t control_offset, uint8_t frame_reserved_04[4], int16_t nation_index, int16_t result, int16_t dialog_segment, int16_t selected_nation, uint8_t nation_name[80]" label=ovl_26_thunk_2D3C */
int16_t choose_starting_nation(void) {
  int16_t background_loaded, control_offset;
  uint8_t frame_reserved_04[4];
  int16_t nation_index, result, dialog_segment, selected_nation;
  uint8_t nation_name[80];
  int16_t working_value;
  int16_t table_offset;
  int16_t saved_offset;
  result = 1;
  if (startup_autoplay_flag_byte == 0) {
    working_value = ovl_25_thunk_2B66__far_1A1F_0B66();
    if (/* @casm form=or */ working_value == 0) goto apply_difficulty_options;
    goto return_nation_status;
  }
  difficulty = DIFFICULTY_CONQUISTADOR;
apply_difficulty_options:
  if (difficulty == 0) {
    game_options_low_byte |= 128;
  }
  if (startup_autoplay_flag_byte == 0) {
    working_value = ovl_25_thunk_2B74__far_1A1F_0B74();
    if (/* @casm form=or */ working_value == 0) goto initialize_nation_selection;
    goto return_nation_status;
  }
  working_value = random_in_range(0, 3);
  display_lookup_primary_index = working_value;
initialize_nation_selection:
  working_value = display_lookup_primary_index;
  nation_index = working_value;
  if (working_value > 3) {
    display_lookup_primary_index = 0;
  }
  /* @casm branch=near */ if (startup_autoplay_flag_byte != 0) goto initialize_nation_control;
  working_value = load_resource_table_words(8585, background_height, background_stride, background_offset, background_segment, 0);
  working_value = ((uint16_t)working_value < 1);
  background_loaded = working_value;
  if (/* @casm form=or */ working_value != 0) {
    opening_prepare_load();
    opening_blit(0, 0, 320, 200, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
    {
      /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
      opening_restore_clip(0, 0, clip_mode, 200, 320, 0);
    }
  }
  {
    int16_t leader_offset = display_lookup_primary_index * 52;
    leader_offset += 21518;
#ifdef __CASM__
    working_value = (/* @casm order=rtl form=lea */ nation_read_leader(startup_game_section, nation_leader_key, (uint8_t *)leader_offset, 23));
#else
    working_value = (nation_read_leader(startup_game_section, nation_leader_key, (uint8_t *)(uintptr_t)(uint16_t)leader_offset, 23));
#endif
  }
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto return_nation_status;
  crt_strcpy(nation_name, default_nation_name);
  {
    /* @casm loc=cx */ int16_t scaled;
    /* @casm loc=cx */ uint8_t *leader;
#ifdef __CASM__
    (/* @casm order=rtl */ crt_far_strcpy((uint8_t far *)(leader = (uint8_t *)((scaled = (display_lookup_primary_index * 52)) + 21518)), (uint8_t far *)nation_name));
#else
    crt_far_strcpy((uint8_t far *)(leader = (uint8_t *)(uintptr_t)(uint16_t)((scaled = (display_lookup_primary_index * 52)) + 21518)), (uint8_t far *)nation_name);
#endif
  }
  crt_strcpy(nation_name, nation_intro_key);
  {
    uint8_t primary = (uint8_t)display_lookup_primary_index;
    nation_name[6] += primary;
  }
  if (background_loaded != 0) {
    opening_prepare_load();
    opening_blit(0, 0, 320, 200, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
    {
      /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
      opening_restore_clip(0, 0, clip_mode, 200, 320, 0);
    }
  }
  working_value = runtime_thunk_far_call(nation_name);
  /* @casm form=inc */ ++nation_name[7];
  if (background_loaded != 0) {
    opening_prepare_load();
    opening_blit(0, 0, 320, 200, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
    {
      /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
      opening_restore_clip(0, 0, clip_mode, 200, 320, 0);
    }
  }
  working_value = runtime_thunk_far_call(nation_name);
initialize_nation_control:
  table_offset = 21567;
  saved_offset = 0x8832;
  do {
#ifdef __CASM__
    *(uint8_t *)(uint16_t)table_offset = 1;
#else
    dos_ds_store8((uint16_t)table_offset, 1);
#endif
    saved_offset += 316;
    /* @casm form=sub-zero */ working_value = 0;
#ifdef __CASM__
    *(uint16_t *)(uint16_t)(saved_offset + (-314)) = working_value;
    *(uint16_t *)(uint16_t)(saved_offset + (-316)) = working_value;
    *(uint8_t *)(uint16_t)(table_offset + (-1)) = 0;
#else
    dos_ds_store16((uint16_t)(saved_offset + (-314)), working_value);
    dos_ds_store16((uint16_t)(saved_offset + (-316)), working_value);
    dos_ds_store8((uint16_t)(table_offset + (-1)), 0);
#endif
    table_offset += 52;
  } while ((uint16_t)saved_offset < 0x8d22);
  int16_t record_offset = nation_index;
  /* @casm branch=near */ if (record_offset != 4) goto update_nation_selection;
  {
    /* @casm loc=bx form=lea */ uint8_t *section = startup_game_section;
    /* @casm loc=ax form=lea */ uint8_t *key = nation_multi_key;
    uint32_t dialog = (/* @casm form=sub-zero */ open_resource_dialog_words(section, key, 0));
    saved_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    /* @casm loc=dx */ uint16_t high = (uint16_t)(dialog >> 16);
    high |= (uint16_t)dialog;
    /* @casm branch=near */ if (high == 0) goto return_nation_status;
  }
  /* @casm form=sub-zero */ table_offset = 0;
  selected_nation = saved_offset;
  do {
    (/* @casm order=rtl */ nation_add_choice(saved_offset, dialog_segment, (find_nth_string_in_buf((nation_type_value(table_offset)))), (/* @casm form=lea */ table_offset + 1), 1));
    working_value = (/* @casm form=lea */ table_offset + 1);
    table_offset = working_value;
  } while (table_offset < 4);
  working_value = dialog_segment;
  table_offset = working_value;
  (/* @casm order=rtl stage=after-push */ run_resource_dialog_words(saved_offset, working_value));
  working_value = release_far_resource_words_2_result(saved_offset, table_offset);
  /* @casm form=sub-zero */ table_offset = 0;
  background_loaded = table_offset;
  control_offset = 21567;
  {
    int16_t index = table_offset;
    uint16_t control = control_offset;
    nation_index = table_offset;
    saved_offset = table_offset;
apply_nation_selection:
    {
      int16_t shift = index;
      working_value = 1;
      working_value <<= shift;
      if ((nation_multi_select_mask & working_value) == 0) goto advance_nation_choice;
    }
    /* @casm form=inc */ ++saved_offset;
    display_lookup_primary_index = index;
#ifdef __CASM__
    *(uint8_t *)control = 0;
#else
    dos_ds_store8((uint16_t)control, 0);
#endif
advance_nation_choice:
    /* @casm form=inc */ ++index;
    control += 52;
    if (control < 0x550f) goto apply_nation_selection;
  }
  if (/* @casm form=or */ saved_offset == 0) {
    display_lookup_primary_index = saved_offset;
    save_player_control_at_offset[0] = 0;
  }
  if (saved_offset <= 1) goto mark_nation_success;
  startup_head_flags_hi_byte |= 128;
  goto mark_nation_success;
update_nation_selection:
  {
    record_offset = (record_offset * 52);
    save_player_control_at_offset[(uint16_t)record_offset] = 0;
  }
mark_nation_success:
  result = 0;
return_nation_status:
  working_value = result;
  return working_value;
}

/* Read the movement, defense, and resource yields of one terrain type. */
/* @casm-func addr=0x2560 seg=0x0000 size=91 cc=far-caller save-regs=di,si label=ovl_26_thunk_2D20 */
void read_terrain_properties(int16_t terrain) {
  int16_t terrain_id = terrain;
  int16_t value;
  int16_t record_offset;
  int16_t offset;
  read_resource_line();
  value = read_resource_token_string();
  record_offset = terrain_id;
  record_offset <<= 4;
  *(uint16_t *)&terrain_name_at_offset[(uint16_t)record_offset] = value;
  offset = record_offset;
  value = read_resource_number();
  terrain_movement_at_offset[(uint16_t)offset] = (uint8_t)value;
  value = read_resource_number();
  terrain_defense_at_offset[(uint16_t)offset] = (uint8_t)value;
  value = read_resource_number();
  terrain_rule_04_at_offset[(uint16_t)offset] = (uint8_t)value;
  value = read_resource_number();
  terrain_rule_05_at_offset[(uint16_t)offset] = (uint8_t)value;
  /* @casm form=sub-zero */ offset = 0;
  do {
    {
      uint8_t cost = (uint8_t)read_resource_number();
      record_offset = terrain_id;
      record_offset <<= 4;
      terrain_cost_by_offset[record_offset + offset] = cost;
    }
    /* @casm form=inc */ ++offset;
  } while (offset < 9);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Populate one building prerequisite/upgrade link. */
/* @casm-func addr=0x25BC seg=0x0000 size=60 cc=far-callee reg-args=ax,dx,bx spill-args=flags save-regs=si label=ovl_26_thunk_2D2E */
void set_building_link_record(int16_t record_id, int16_t parent, int16_t flags, int16_t category, int16_t successor) {
  /* @casm loc=cx */ int16_t auxiliary_value = category;
  int16_t table_offset = record_id;
  record_id = parent;
  parent = table_offset;
  table_offset <<= 1;
  table_offset += parent;
  table_offset <<= 2;
  buildingrecord_prerequisite_flag_at_offset[(uint16_t)table_offset] = (uint8_t)record_id;
  {
    uint8_t value = (uint8_t)flags;
    buildingrecord_unclassified_code_02_at_offset[(uint16_t)table_offset] = value;
  }
  {
    uint8_t value = (uint8_t)successor;
    buildingrecord_next_flag_at_offset[(uint16_t)table_offset] = value;
  }
  {
    int16_t cat_copy = auxiliary_value;
    buildingrecord_cargo_map_index_at_offset[(uint16_t)table_offset] = (uint8_t)auxiliary_value;
    (void)cat_copy;
  }
  {
    /* @casm loc=bx */ int16_t cat_index = auxiliary_value;
    uint8_t flag_byte = startup_table_8f87_byte[(uint16_t)table_offset];
    building_category_slots[(uint16_t)cat_index] = flag_byte;
  }
  return;
}

/* Populate one rule link and its associated category. */
/* @casm-func addr=0x25F8 seg=0x0000 size=52 cc=far-callee reg-args=ax,dx,bx spill-args=extra save-regs=si label=ovl_26_thunk_2D4A */
void set_rule_link_record(int16_t kind, int16_t flags, int16_t extra, int16_t record_id, int16_t category, int16_t successor) {
  int16_t flag_value = flags;
  /* @casm loc=si */ int16_t offset = record_id;
  flags = offset;
  offset <<= 1;
  offset += flags;
  offset <<= 1;
  rule_link_kind_at_offset[(uint16_t)offset] = (uint8_t)kind;
  {
    /* @casm loc=cl */ uint8_t flags_byte = (uint8_t)flag_value;
    rule_link_flags_at_offset[(uint16_t)offset] = flags_byte;
  }
  {
    uint8_t value = (uint8_t)successor;
    rule_link_successor_at_offset[(uint16_t)offset] = value;
  }
/* Reload the entry spill rather than forwarding BX at this boundary. */
store_extra:
  {
    int16_t extra_value = extra;
    *(uint16_t *)&rule_link_extra_at_offset[(uint16_t)offset] = extra_value;
  }
  {
    uint8_t value = (uint8_t)category;
    rule_link_category_at_offset[(uint16_t)offset] = value;
  }
  return;
}

/* Initialize the fixed building and rule dependency records. */
/* @casm-func addr=0x262C seg=0x0000 size=804 cc=far-caller no-prologue label=ovl_26_thunk_2D66 */
void initialize_building_and_rule_links(void) {
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_building_link_record_local(kind, -1, -1, 0, 1);
  }
  set_building_link_record_local(1, 0, -1, 0, 2);
  set_building_link_record_local(2, 1, -1, 0, -1);
  set_building_link_record_local(3, -1, -1, 1, 4);
  set_building_link_record_local(4, 3, -1, 1, 5);
  set_building_link_record_local(5, 4, -1, 1, -1);
  set_building_link_record_local(6, -1, -1, 2, 7);
  set_building_link_record_local(7, 6, -1, 2, 8);
  set_building_link_record_local(8, 7, -1, 2, -1);
  set_building_link_record_local(9, -1, -1, 3, -1);
  set_building_link_record_local(10, 9, -1, 3, 11);
  set_building_link_record_local(11, 10, -1, 3, -1);
  set_building_link_record_local(30, 11, -1, 3, 31);
  set_building_link_record_local(31, 30, -1, 3, -1);
  set_building_link_record_local(12, -1, -1, 4, 13);
  set_building_link_record_local(13, 12, -1, 4, 14);
  set_building_link_record_local(14, 13, -1, 4, -1);
  set_building_link_record_local(15, -1, -1, 5, 16);
  set_building_link_record_local(16, 15, -1, 5, -1);
  set_building_link_record_local(17, -1, -1, 5, -1);
  set_building_link_record_local(18, -1, -1, 6, -1);
  set_building_link_record_local(19, -1, -1, 7, 20);
  set_building_link_record_local(20, 19, -1, 7, -1);
  set_building_link_record_local(21, -1, -1, 8, 22);
  set_building_link_record_local(22, 21, -1, 8, 23);
  set_building_link_record_local(23, 22, -1, 8, -1);
  set_building_link_record_local(24, -1, -1, 9, 25);
  set_building_link_record_local(25, 24, -1, 9, 26);
  set_building_link_record_local(26, 25, -1, 9, -1);
  set_building_link_record_local(27, -1, -1, 10, 28);
  set_building_link_record_local(28, 27, -1, 10, 29);
  set_building_link_record_local(29, 28, -1, 10, -1);
  set_building_link_record_local(32, -1, -1, 11, 33);
  set_building_link_record_local(33, 32, -1, 11, 34);
  set_building_link_record_local(34, 33, -1, 11, -1);
  set_building_link_record_local(35, -1, -1, 12, 36);
  set_building_link_record_local(36, 35, -1, 12, -1);
  set_building_link_record_local(37, -1, -1, 13, 38);
  set_building_link_record_local(38, 37, -1, 13, -1);
  set_building_link_record_local(39, -1, -1, 14, 40);
  set_building_link_record_local(40, 39, -1, 14, 41);
  set_building_link_record_local(41, 40, -1, 14, -1);
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 11, 500, 0, -1, 2);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 13, 1000, 1, -1, 2);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 14, 2000, 2, -1, 4);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 15, 3000, 3, -1, 6);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 16, 2000, 4, -1, 3);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t kind = 0;
    set_rule_link_record_local(kind, 17, 5000, 5, -1, 8);
  }
  return;
}

/* Load names, rule tables, and display labels from the game resources. */
/* @casm-func addr=0x2950 seg=0x0000 size=2417 cc=far-caller save-regs=di,si locals="uint8_t frame_reserved_00[2], int16_t record_type, int16_t nation, int16_t index, int16_t maximum, int16_t cursor_segment, int16_t cursor_offset" label=ovl_26_thunk_2D82 */
void load_game_text_and_rules(void) {
  uint8_t frame_reserved_00[2];
  int16_t record_type;
  int16_t nation;
  int16_t index;
  int16_t maximum;
  int16_t cursor_segment;
  int16_t cursor_offset;
  int16_t working_value;
  int16_t table_offset;
  int16_t saved_offset;
  int16_t cursor_register;

  working_value = startup_call_181f_000e_2_result(6700, 0);
  working_value = open_resource_section(startup_key_names, startup_key_seasons);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    startup_season_names_table[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 2);
  working_value = open_resource_section(0, startup_key_unforested);
  index = 0;
  do {
    read_terrain_properties_local(index);
    /* @casm form=inc */ ++index;
  } while (index < 8);
  working_value = open_resource_section(0, startup_forested_21bf);
  index = 0x0;
  do {
    working_value = index;
    working_value += 8;
    read_terrain_properties_local(working_value);
    /* @casm loc=bx */ int16_t record_offset = index;
    record_offset <<= 4;
    /* @casm loc=di form=lea */ uint16_t dst_off = (uint16_t)(record_offset + 0x3074);
    /* @casm loc=si form=lea */ uint16_t src_off = (uint16_t)(record_offset + 0x2ff4);
    working_value = dos_get_ds();
    dos_set_es(working_value);
#ifdef __CASM__
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)dst_off, (uint16_t *)src_off, 8);
#else
    casm_memcpy_words((uint16_t *)(uintptr_t)(uint16_t)dst_off, (uint16_t *)(uintptr_t)(uint16_t)src_off, 8);
#endif
    /* @casm form=inc */ ++index;
  } while (index < 8);
  working_value = open_resource_section(0, startup_other_21c8);
  index = 0x0;
  do {
    working_value = index;
    working_value += 24;
    read_terrain_properties_local(working_value);
    /* @casm form=inc */ ++index;
  } while (index < 5);
  working_value = open_resource_section(0, startup_key_other_names);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    startup_other_terrain_names_table[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 5);
  working_value = open_resource_section(0, startup_key_resource);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    startup_resource_names_table[index] = working_value;
    working_value = read_resource_number();
    int16_t record_offset = index;
    resource_weights[(uint16_t)record_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 14);
  working_value = open_resource_section(0, startup_key_country);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    startup_country_names_table[index] = working_value;
    working_value = read_resource_number();
    int16_t record_offset = index;
    country_flags[(uint16_t)record_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_nationality);
  index = 0;
  do {
    working_value = read_resource_line_string();
    nation_display_words[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_nationabbrev);
  index = 0;
  do {
    working_value = read_resource_line_string();
    nation_abbreviation_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_homeport);
  index = 0;
  do {
    working_value = read_resource_line_string();
    home_port_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_colonyname);
  index = 0;
  do {
#ifdef __CASM__
    (/* @casm order=rtl */ crt_far_strcpy((uint8_t far *)(uint8_t *)(working_value = (index * PLAYER_STRIDE) + 21542), (uint8_t far *)read_resource_line()));
#else
    crt_far_strcpy((uint8_t far *)(uint8_t *)(uintptr_t)(uint16_t)(working_value = (index * PLAYER_STRIDE) + 21542), (uint8_t far *)read_resource_line());
#endif
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_leadername_2218);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
    (/* @casm order=rtl */ crt_far_strcpy((uint8_t far *)(uint8_t *)(working_value = (index * PLAYER_STRIDE) + 21518), (uint8_t far *)ovl_24_thunk_1FC4__far_191F_0FC4()));
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
    crt_far_strcpy((uint8_t far *)(uint8_t *)(uintptr_t)(uint16_t)(working_value = (index * PLAYER_STRIDE) + 21518), (uint8_t far *)ovl_24_thunk_1FC4__far_191F_0FC4());
#endif
    working_value = read_resource_number();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    nation_personality_at_offset[(uint16_t)record_offset] = (uint8_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    nation_personality_second_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    nation_personality_third_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_mission);
  index = 0;
  do {
    working_value = read_resource_line_string();
    mission_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_difficulty);
  index = 0;
  do {
    working_value = read_resource_line_string();
    difficulty_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < DIFFICULTY_COUNT);
  working_value = open_resource_section(0, startup_key_class);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    record_offset <<= 2;
    *(uint16_t *)&class_name_id_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    *(uint16_t *)&class_value_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 8);
  working_value = open_resource_section(0, startup_key_building);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 2;
    *(uint16_t *)&building_name_id_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    *(uint16_t *)&building_hammer_cost_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_number();
    buildingrecord_tool_cost_base_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_8f87_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    buildingrecord_minimum_population_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_8f8b_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 42);
  working_value = open_resource_section(0, startup_key_scenario);
#ifdef __CASM__
  working_value = (uint16_t)read_resource_line();
  working_value = (uint16_t)ovl_24_thunk_1FC4__far_191F_0FC4();
#else
  working_value = (uint16_t)(uintptr_t)read_resource_line();
  working_value = (uint16_t)(uintptr_t)ovl_24_thunk_1FC4__far_191F_0FC4();
#endif
  nation = 0;
  do {
    working_value = read_resource_number();
    int16_t nation_record_offset = nation * NATION_STATE_STRIDE;
    startup_table_883a_byte[(uint16_t)nation_record_offset] = (uint8_t)working_value;
    table_offset = nation_record_offset;
    working_value = read_resource_number();
    startup_table_883b_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++nation;
  } while (nation < EUROPEAN_NATION_COUNT);
  working_value = open_resource_section(0, startup_key_professions);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    record_offset <<= 3;
    *(uint16_t *)&profession_name_a_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_token_string();
    *(uint16_t *)&profession_name_b_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_number();
    working_value = (uint8_t)working_value;
    *(uint16_t *)&profession_field_04_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_number();
    *(uint16_t *)&profession_field_06_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 28);
  working_value = open_resource_section(0, startup_key_cargo);
  index = 0;
read_cargo_records:
  {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    cargo_resource_names[index] = working_value;
    if (index >= 16) goto advance_cargo_record;
    working_value = read_resource_number();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 3;
    record_offset += auxiliary_value;
    startup_table_96fc_byte[(uint16_t)record_offset] = (uint8_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    startup_table_96fd_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_96fe_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_96ff_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9700_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9701_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9702_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9703_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9704_byte[(uint16_t)table_offset] = (uint8_t)working_value;
  }
advance_cargo_record:
  /* @casm form=inc */ ++index;
  if (index < 20) goto read_cargo_records;
  index = 0;
calculate_terrain_yield:
  maximum = 0;
  record_type = 1;
calculate_weighted_yield:
  {
    int16_t record_offset = record_type;
    working_value = record_offset;
    record_offset <<= 3;
    record_offset += working_value;
    working_value = (int8_t)startup_table_96fd_byte[(uint16_t)record_offset];
    /* @casm loc=cx */ int16_t auxiliary_value = working_value;
    table_offset = index;
    table_offset <<= 4;
    record_offset = record_type;
    working_value = (uint8_t)terrain_cost_by_offset[(uint16_t)record_offset + (uint16_t)table_offset];
    {
      int32_t product = (int32_t)working_value * auxiliary_value;
      working_value = (int16_t)product;
    }
    if (working_value <= maximum) goto advance_yield_type;
    maximum = working_value;
  }
advance_yield_type:
  /* @casm form=inc */ ++record_type;
  if (record_type < 9) goto calculate_weighted_yield;
  {
    uint8_t low = (uint8_t)maximum;
    int16_t record_offset = index;
    record_offset <<= 4;
    startup_table_2f7a_byte[(uint16_t)record_offset] = low;
  }
  /* @casm form=inc */ ++index;
  if (index < 29) goto calculate_terrain_yield;
  working_value = open_resource_section(0, startup_key_unit);
  index = 0;
read_unit_records:
  {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    *(uint16_t *)&unit_type_name_id_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    startup_table_5232_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    {
      /* @casm loc=cx */ int16_t move_count = working_value;
      /* @casm loc=cl */ uint8_t move_count_low = (uint8_t)move_count;
      uint8_t speed = (uint8_t)working_value;
      speed <<= 1;
      speed += move_count_low;
      unittypeprops_move_budget_at_offset[(uint16_t)table_offset] = speed;
    }
    working_value = read_resource_number();
    unittypeprops_combat_attack_base_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    unittypeprops_combat_defense_base_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    pop_score_table[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_5238_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    unittypeprops_construction_hammer_base_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    unittypeprops_construction_tool_base_at_offset[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_523b_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_523c_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = rules_read_number_alternate();
    startup_table_523d_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
    /* @casm branch=near */ if (index < 23) goto read_unit_records;
  }
  working_value = open_resource_section(startup_key_names, startup_key_orders_225d);
  index = 0;
  goto check_next_order;
check_order_hotkey_space:
  if (dos_es_load8((uint16_t)cursor_register) != 32) goto store_order_hotkey;
  /* @casm form=inc */ ++cursor_offset;
advance_order_cursor:
  cursor_register = cursor_offset;
  dos_set_es(cursor_segment);
  if (dos_es_load8((uint16_t)cursor_register) != 0) goto check_order_hotkey_space;
store_order_hotkey:
  {
    uint8_t character = dos_es_load8((uint16_t)cursor_register);
    int16_t record_offset = index;
    order_hotkeys[(uint16_t)record_offset] = character;
  }
  /* @casm form=inc */ ++index;
check_next_order:
  if (index < 13) {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    order_names[index] = working_value;
#ifdef __CASM__
    working_value = (uint16_t)ovl_24_thunk_1FC4__far_191F_0FC4();
#else
    working_value = (uint16_t)(uintptr_t)ovl_24_thunk_1FC4__far_191F_0FC4();
#endif
    cursor_offset = working_value;
    cursor_segment = dos_get_ds();
    /* @casm branch=short pad=nop */ goto advance_order_cursor;
  }
  working_value = open_resource_section(0, startup_key_actions);
  index = 0;
  do {
    working_value = read_resource_line_string();
    action_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 10);
  working_value = open_resource_section(0, startup_key_values);
  index = 0;
  do {
    working_value = read_resource_line_string();
    value_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_attitude);
  index = 0;
  do {
    working_value = read_resource_line_string();
    attitude_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 5);
  working_value = open_resource_section(0, startup_key_attitudinal);
  index = 0;
  do {
    working_value = read_resource_line_string();
    attitudinal_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 5);
  working_value = open_resource_section(0, startup_key_levels);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    *(uint16_t *)&level_name_a_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_token_string();
    *(uint16_t *)&level_name_b_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_token_string();
    *(uint16_t *)&level_name_c_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 5);
  working_value = open_resource_section(0, startup_key_tribes);
  index = 0;
  do {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    *(uint16_t *)&tribe_name_a_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_token_string();
    *(uint16_t *)&tribe_name_b_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_token_string();
    *(uint16_t *)&tribe_name_c_at_offset[(uint16_t)table_offset] = (uint16_t)working_value;
    working_value = read_resource_number();
    working_value = read_resource_number();
    record_offset = index;
    tribe_colors[(uint16_t)record_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
  } while (index < 8);
  working_value = open_resource_section(0, startup_key_founding);
  index = 0;
  do {
    working_value = read_resource_line_string();
    father_category_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 6);
  working_value = open_resource_section(0, startup_key_fathers);
  index = 0;
read_father_records:
  {
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_token_string();
    int16_t record_offset = index;
    /* @casm loc=cx */ int16_t auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    *(uint16_t *)&father_name_id_at_offset[(uint16_t)record_offset] = (uint16_t)working_value;
    table_offset = record_offset;
    working_value = read_resource_number();
    startup_table_9654_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9655_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9656_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_table_9657_byte[(uint16_t)table_offset] = (uint8_t)working_value;
    /* @casm form=inc */ ++index;
    if (index < 25) goto read_father_records;
    working_value = open_resource_section(0, startup_key_colors);
    if (/* @casm form=or */ working_value != 0) goto read_info_section;
#ifdef __CASM__
    working_value = (uint16_t)read_resource_line();
#else
    working_value = (uint16_t)(uintptr_t)read_resource_line();
#endif
    working_value = read_resource_number();
    startup_dialog_default_left_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_right_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_width_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    dialog_default_y = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_bottom_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_primary_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_accent_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_border_byte = (uint8_t)working_value;
    working_value = read_resource_number();
    startup_dialog_default_background_byte = (uint8_t)working_value;
  }
read_info_section:
  working_value = open_resource_section(startup_key_labels, startup_key_info);
  index = 0;
  do {
    working_value = read_resource_line_string();
    info_resource_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = open_resource_section(0, startup_key_misc);
  index = 0;
  do {
    working_value = read_resource_line_string();
    misc_resource_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 221);
  working_value = open_resource_section(0, startup_key_route);
  index = 0;
  do {
    working_value = read_resource_line_string();
    route_resource_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 9);
  working_value = open_resource_section(0, startup_key_cmisc);
  index = 0;
  do {
    working_value = read_resource_line_string();
    colony_misc_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 3);
  working_value = open_resource_section(0, startup_key_ctitle);
  index = 0;
  do {
    working_value = read_resource_line_string();
    colony_title_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 10);
  working_value = open_resource_section(0, startup_key_cmessage);
  index = 0;
  do {
    working_value = read_resource_line_string();
    colony_message_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 19);
  working_value = open_resource_section(0, startup_key_eurolabel);
  index = 0;
  do {
    working_value = read_resource_line_string();
    europe_label_names[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 3);
  working_value = open_resource_section(startup_key_pedia_22ec, startup_key_miscellaneous);
#ifdef __CASM__
  working_value = (uint16_t)read_resource_line();
  working_value = startup_call_0d1d_08f6_1_result(33596);
#else
  working_value = (uint16_t)(uintptr_t)read_resource_line();
  working_value = startup_call_0d1d_08f6_1_result((int16_t)33596);
#endif
  pedia_misc_count = working_value;
  index = 0;
  /* @casm branch=short pad=nop */ goto advance_pedia_entry;
read_pedia_entry:
  working_value = read_resource_line_string();
  pedia_misc_names[index] = working_value;
  /* @casm form=inc */ ++index;
advance_pedia_entry:
  working_value = pedia_misc_count;
  if (index < working_value) goto read_pedia_entry;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Display the monarch and outcome artwork with its text and music. */
/* @casm-func addr=0x32C2 seg=0x0000 size=578 cc=far-caller save-regs=di,si locals="int16_t sprite_segment, uint8_t frame_reserved_02[2], int16_t input, int16_t previous_display_mode, int16_t portrait_segment, int16_t portrait_offset, uint8_t resource_key[20], uint8_t palette[768]" label=ovl_26_thunk_1ABA */
void show_royal_outcome(int16_t nation, int16_t won, uint8_t *outcome_message) {
  int16_t sprite_segment;
  uint8_t frame_reserved_02[2];
  int16_t input, previous_display_mode, portrait_segment, portrait_offset;
  uint8_t resource_key[20], palette[768];
  /* @casm loc=ax form=sub-zero */ int16_t working_value = 0;
  int16_t table_offset;
  int16_t saved_offset;
  portrait_segment = working_value;
  portrait_offset = working_value;
  working_value = startup_colony_flag_state_word;
  previous_display_mode = working_value;
  working_value -= working_value;
  startup_colony_flag_state_word = working_value;
  intro_display_restore = working_value;
  crt_strcpy(resource_key, startup_key_kinglss);
  append_int_to_buf(resource_key, nation);
#ifdef __CASM__
  working_value = (uint16_t)&palette;
  working_value = (/* @casm order=rtl */ draw_display_viewport_inner_1863E((uint16_t)resource_key, background_height, background_stride, background_offset, background_segment, 0, working_value, dos_get_ss()));
#else
  working_value = (uint16_t)(uintptr_t)&palette;
  working_value = (draw_display_viewport_inner_1863E((uint16_t)(uintptr_t)resource_key, background_height, background_stride, background_offset, background_segment, 0, working_value, dos_get_ss()));
#endif
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto release_royal_portrait;
  working_value = display_lookup_primary_index;
  if (/* @casm form=or */ working_value != 0) {
    /* @casm form=dec */ --working_value;
    if (working_value == 0) goto select_french_king;
    /* @casm form=dec */ --working_value;
    if (working_value == 0) goto select_spanish_king;
    /* @casm form=dec */ --working_value;
    if (working_value == 0) goto select_dutch_king;
    goto append_outcome_nation;
  }
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x22fa));
  /* @casm branch=short pad=nop */ goto append_outcome_nation;
select_french_king:
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x2301));
  /* @casm branch=short pad=nop */ goto append_outcome_nation;
select_spanish_king:
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x2308));
  /* @casm branch=short pad=nop */ goto append_outcome_nation;
select_dutch_king:
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x230e));
append_outcome_nation:
  append_int_to_buf(resource_key, nation);
  royal_prepare_sprite();
  {
    uint8_t *key = resource_key;
    uint32_t sprite = (/* @casm form=sub-zero */ royal_load_sprite(key, 0));
    table_offset = (uint16_t)sprite;
    sprite_segment = (uint16_t)(sprite >> 16);
    /* @casm loc=dx */ uint16_t high = (uint16_t)(sprite >> 16);
    high |= (uint16_t)sprite;
    if (high == 0) goto choose_royal_portrait;
  }
  working_value = sprite_segment;
  {
    /* @casm loc=dx */ int16_t y;
#ifdef __CASM__
    (/* @casm order=rtl form=lea */ royal_draw_sprite(1, (y = ((uint16_t far *)(((uint32_t)(uint16_t)working_value << 16) | (uint16_t)table_offset))[35]), royal_background_surface, 100, ((uint16_t far *)(((uint32_t)(uint16_t)working_value << 16) | (uint16_t)table_offset))[36], table_offset, working_value));
#else
    royal_draw_sprite(1, (y = ((uint16_t *)dos_make_far_ptr((uint16_t)working_value, (uint16_t)table_offset))[35]), royal_background_surface, 100, ((uint16_t *)dos_make_far_ptr((uint16_t)working_value, (uint16_t)table_offset))[36], table_offset, working_value);
#endif
  }
choose_royal_portrait:
  if (nation != NATION_FRENCH) goto choose_other_portrait;
  if (won == 1) {
    crt_strcpy(resource_key, (uint8_t *)0x2314);
    working_value = request_music_track_result(62);
    /* @casm branch=short pad=nop */ goto load_royal_portrait;
  }
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x231a));
  /* @casm branch=short pad=nop */ goto load_royal_portrait;
choose_other_portrait:
  (/* @casm form=shared-call order=rtl */ crt_strcpy(resource_key, (uint8_t *)0x2323));
load_royal_portrait:
  royal_prepare_sprite();
  {
    uint8_t *key = resource_key;
    uint32_t sprite = (/* @casm form=sub-zero */ royal_load_sprite(key, 0));
    table_offset = (uint16_t)sprite;
    sprite_segment = (uint16_t)(sprite >> 16);
    /* @casm loc=dx */ uint16_t high = (uint16_t)(sprite >> 16);
    high |= (uint16_t)sprite;
    if (high == 0) goto draw_royal_screen;
  }
  working_value = sprite_segment;
  {
    /* @casm loc=dx */ int16_t y;
#ifdef __CASM__
    (/* @casm order=rtl form=lea */ royal_draw_sprite(1, (y = ((uint16_t far *)(((uint32_t)(uint16_t)working_value << 16) | (uint16_t)table_offset))[35]), royal_background_surface, 100, ((uint16_t far *)(((uint32_t)(uint16_t)working_value << 16) | (uint16_t)table_offset))[36], table_offset, working_value));
#else
    royal_draw_sprite(1, (y = ((uint16_t *)dos_make_far_ptr((uint16_t)working_value, (uint16_t)table_offset))[35]), royal_background_surface, 100, ((uint16_t *)dos_make_far_ptr((uint16_t)working_value, (uint16_t)table_offset))[36], table_offset, working_value);
#endif
  }
draw_royal_screen:
  clear_screen_and_set_viewport();
#ifdef __CASM__
  working_value = (uint16_t)&palette;
#else
  working_value = (uint16_t)(uintptr_t)&palette;
#endif
  working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)working_value)));
  opening_blit(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
  {
    /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
    opening_restore_clip(0, 0, clip_mode, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  }
  {
    uint32_t font = (/* @casm form=lea */ startup_load_font(royal_font_key));
    portrait_offset = (uint16_t)font;
    portrait_segment = (uint16_t)(font >> 16);
    uint16_t high = (uint16_t)(font >> 16);
    high |= (uint16_t)font;
    if (high == 0) goto select_menu_font;
    uint16_t font_offset = (uint16_t)font;
    high = portrait_segment;
    goto apply_royal_font;
select_menu_font:
    font_offset = menu_font_offset;
    high = menu_font_segment;
apply_royal_font:
    startup_ds_1f9e_word = font_offset;
    startup_ds_1fa0_word = high;
  }
  table_offset = intro_text_x;
  saved_offset = intro_text_y;
  working_value = intro_text_bottom;
  input = working_value;
  intro_text_x = 242;
  intro_text_y = 47;
  intro_text_bottom = 0;
  startup_ds_1f56_byte |= 24;
  royal_dialog(outcome_message);
  intro_text_x = table_offset;
  intro_text_y = saved_offset;
  working_value = input;
  intro_text_bottom = working_value;
  working_value = clear_screen_and_set_viewport();
  working_value = upload_vga_palette_words_2_result(0xfc00, 0xa000);
release_royal_portrait:
  working_value = portrait_segment;
  working_value |= portrait_offset;
  if (working_value != 0) {
    working_value = release_far_resource_words_2_result(portrait_offset, portrait_segment);
  }
  working_value = startup_backbuffer_offset_word;
  {
    int16_t secondary_value = startup_backbuffer_segment_word;
    startup_ds_1f9e_word = working_value;
    startup_ds_1fa0_word = secondary_value;
  }
  intro_display_restore = 1;
  working_value = previous_display_mode;
  startup_colony_flag_state_word = working_value;
  return;
}

/* Load the Viceroy artwork resource. */
/* @casm-func addr=0x3504 seg=0x0000 size=55 cc=far-caller locals="uint8_t resource_key[20]" label=ovl_26_thunk_2DC8 */
void load_viceroy_resource(void) {
  uint8_t resource_key[20];
  crt_strcpy(resource_key, startup_key_viceroy);
  if (display_lookup_primary_index == 3) {
    append_int_to_buf(resource_key, 2);
  }
  render_resource_local(1, 1, resource_key);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Initialize game state, generate the map, and place the starting forces. */
/* @casm-func addr=0x353C seg=0x0000 size=1020 cc=far-caller save-regs=si locals="int16_t status, uint8_t frame_reserved_02[2], int16_t nation, int16_t has_start, int16_t index, int16_t unit_index, uint8_t frame_reserved_0C[2]" label=ovl_26_thunk_2DD6 */
int16_t initialize_new_game(int16_t scenario) {
  int16_t status;
  uint8_t frame_reserved_02[2];
  int16_t nation;
  int16_t has_start;
  int16_t index;
  int16_t unit_index;
  uint8_t frame_reserved_0C[2];
  int16_t working_value;
  int16_t table_offset;

  crt_strcpy(startup_map_filename_8554, startup_key_amer2_mp);
  working_value = scenario;
  startup_head_save_slot_word = working_value;
  game_options = 0xc600;
  startup_sound_options_word = 14;
  working_value = 1;
  status = working_value;
  audio_paused = working_value;
  audio_enabled = working_value;
  startup_resource_counter_c_word = working_value;
  working_value = (int16_t)0xffff;
  startup_forced_view_nation_word = working_value;
  display_lookup_secondary_index = working_value;
  startup_last_colony_viewed_word = working_value;
  startup_last_unit_viewed_word = working_value;
  /* @casm form=sub-zero */ working_value = 0;
  active_nation_word = working_value;
  view_nation_word = working_value;
  trade_route_count = working_value;
  startup_show_all_nations_word = working_value;
  startup_head_flags_lo_word = working_value;
  rebel_sentiment_pct_word = working_value;
  startup_last_tribe_viewed_word = working_value;
  index = working_value;
  /* @casm branch=short pad=nop */ goto advance_nation_relation;
initialize_nation_relations:
  startup_nation_relations_table[index] = 0xffff;
  /* @casm form=inc */ ++index;
advance_nation_relation:
  if (index < 4) goto initialize_nation_relations;
  index = 0;
  do {
    working_value = ovl26_random_in_range_words(600, 1000);
    startup_price_accumulators_table[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 16);
  index = 0;
  do {
    /* @casm form=sub-zero */ working_value = 0;
    startup_expeditionary_force_table[index] = working_value;
    startup_expeditionary_force_2_table[index] = working_value;
    /* @casm form=inc */ ++index;
  } while (index < 4);
  crt_memset_and_labs(extra_game_flags, working_value, 4);
  working_value = (choose_starting_nation_local());
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto new_game_failed;
  working_value = (uint8_t)difficulty;
  {
    int16_t auxiliary_value = working_value;
    working_value <<= 3;
    working_value += 15;
    startup_expeditionary_force_table[0] = working_value;
    working_value = auxiliary_value;
    /* @casm form=inc */ ++auxiliary_value;
    {
      /* @casm loc=dx */ int16_t secondary_value = auxiliary_value;
      auxiliary_value <<= 2;
      auxiliary_value += secondary_value;
      startup_expedition_man_o_war_word = auxiliary_value;
    }
  }
  {
    int16_t secondary_value = working_value;
    int16_t auxiliary_value = working_value;
    working_value <<= 1;
    working_value += auxiliary_value;
    working_value <<= 1;
    /* @casm form=inc */ ++working_value;
    /* @casm form=inc */ ++working_value;
    startup_artillery_count_total_word = working_value;
    working_value = secondary_value;
    secondary_value <<= 1;
    secondary_value += working_value;
    /* @casm form=inc */ ++secondary_value;
    /* @casm form=inc */ ++secondary_value;
    startup_ds_53de_word = secondary_value;
  }
  if (startup_autoplay_flag_byte == 0) {
    reload_vga_palette_local();
  }
  hide_mouse_cursor();
  working_value = 57;
  working_value = decode_sound_flags(working_value);
  working_value = process_intro_screen_events();
  status = 2;
  if (scenario == 0) {
    startup_ds_018c_word = 1;
    map_size_x = 58;
    map_size_y = 72;
    startup_map_cursor_offset_word = 4176;
    startup_map_cursor_layer_word = 0;
  }
  /* @casm form=sub-zero */ working_value = 0;
  working_value = ovl_25_thunk_2C80__far_1A1F_0C80(working_value);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto new_game_failed;
  working_value = process_intro_screen_events();
  if (scenario == 0) goto poll_map_generation;
  working_value = ovl_25_thunk_2C8E__far_1A1F_0C8E();
  if (/* @casm form=or */ working_value != 0) {
    working_value = map_generation_error_code;
    startup_error_code = working_value;
    /* @casm branch=near pad=nop */ goto new_game_failed;
  }
  startup_fill_rect_solid(
    0, 0, map_size_x, 24, 1,
    startup_map_surface_rows, startup_map_surface_stride,
    startup_map_surface_offset, startup_map_surface_segment);
  {
    int16_t y = map_size_y;
    /* @casm form=dec */ --y;
    /* @casm loc=ax form=sub-zero */ int16_t x = 0;
    int16_t w = map_size_x;
    startup_fill_rect_solid(
      x, y, w, 24, 1,
      startup_map_surface_rows, startup_map_surface_stride,
      startup_map_surface_offset, startup_map_surface_segment);
  }
poll_map_generation:
  working_value = process_intro_screen_events();
  working_value = seed_game_random_result(game_random_seed);
  working_value = generate_starting_map_result(scenario);
  working_value = process_intro_screen_events();
  ovl_21_thunk_2976__far_1A1F_0976();
  ovl_04_thunk_1B6C__far_191F_0B6C();
  ovl_20_thunk_27EA__far_1A1F_07EA();
  ovl_20_thunk_27F8__far_1A1F_07F8();
  working_value = process_intro_screen_events();
  crt_memset_and_labs(father_owners, -1, 25);
  startup_indian_nation_count_byte = 0;
  working_value = random_in_range(1, 8);
  startup_european_power_count_byte = (uint8_t)working_value;
  year = 1492;
  /* @casm form=sub-zero */ working_value = 0;
  turn = working_value;
  autumn = working_value;
  working_value = display_lookup_primary_index;
  active_nation_word = working_value;
  view_nation_word = working_value;
  if ((int16_t)startup_forced_view_nation_word >= 0) {
    working_value = startup_forced_view_nation_word;
    view_nation_word = working_value;
  }
  working_value = seed_game_random_result(game_random_seed);
  nation = 0;
  /* @casm branch=near pad=nop */ goto check_starting_nations;
advance_starting_nation:
  has_start = 0;
reset_start_location:
  index = 0;
  do {
    table_offset = nation * NATION_STATE_STRIDE;
    {
      /* @casm loc=bx */ int16_t record_offset = index;
      startup_table_883c_byte[(uint16_t)table_offset + (uint16_t)record_offset] = 0;
    }
    /* @casm form=inc */ ++index;
  } while (index < 12);
  working_value = nation;
  working_value -= 28;
  working_value = create_unit(13, nation, working_value, working_value);
  unit_index = working_value;
  {
    int16_t unit_off = working_value * 28;
    unit_order_at_offset[(uint16_t)unit_off] = 0;
    table_offset = nation * NATION_STATE_STRIDE;
    {
      uint8_t start_x = startup_table_883a_byte[(uint16_t)table_offset];
      unit_goto_x_at_offset[(uint16_t)unit_off] = start_x;
    }
    {
      uint8_t start_y = startup_table_883b_byte[(uint16_t)table_offset];
      unit_goto_y_at_offset[(uint16_t)unit_off] = start_y;
    }
    if (nation != 3) goto check_starting_ship;
    unit_type_at_offset[(uint16_t)unit_off] = 14;
  }
check_starting_ship:
  working_value = nation;
  working_value -= 28;
  working_value = create_unit(2, nation, working_value, working_value);
  unit_index = working_value;
  {
    int16_t unit_off = working_value * 28;
    unit_order_at_offset[(uint16_t)unit_off] = 1;
    table_offset = nation * NATION_STATE_STRIDE;
    {
      uint8_t start_x = startup_table_883a_byte[(uint16_t)table_offset];
      unit_goto_x_at_offset[(uint16_t)unit_off] = start_x;
    }
    {
      uint8_t start_y = startup_table_883b_byte[(uint16_t)table_offset];
      unit_goto_y_at_offset[(uint16_t)unit_off] = start_y;
    }
    if (nation != 1) goto create_starting_colonist;
    unit_cargo_at_offset[(uint16_t)unit_off] = 20;
  }
create_starting_colonist:
  working_value = nation;
  working_value -= 28;
  working_value = create_unit(1, nation, working_value, working_value);
  unit_index = working_value;
  {
    int16_t unit_off = working_value * 28;
    unit_order_at_offset[(uint16_t)unit_off] = 1;
    table_offset = nation * NATION_STATE_STRIDE;
    {
      uint8_t start_x = startup_table_883a_byte[(uint16_t)table_offset];
      unit_goto_x_at_offset[(uint16_t)unit_off] = start_x;
    }
    {
      uint8_t start_y = startup_table_883b_byte[(uint16_t)table_offset];
      unit_goto_y_at_offset[(uint16_t)unit_off] = start_y;
    }
  }
  if (has_start != 0) {
    if (difficulty <= DIFFICULTY_EXPLORER) goto check_spanish_profession;
  }
  if (nation != NATION_SPANISH) goto finish_starting_unit;
check_spanish_profession:
  Unit[unit_index].profession = 21;
finish_starting_unit:
  {
    int16_t nation_record_offset = nation * NATION_STATE_STRIDE;
    working_value = (uint8_t)startup_table_883a_byte[(uint16_t)nation_record_offset];
    startup_map_scroll_rows_word = working_value;
    viewport_target_x = working_value;
    working_value = (uint8_t)startup_table_883b_byte[(uint16_t)nation_record_offset];
    startup_map_scroll_cols_word = working_value;
    viewport_target_y = working_value;
  }
  {
    int16_t record_offset_389c = nation * PLAYER_STRIDE;
    *(uint16_t *)&player_start_word_at_offset[(uint16_t)record_offset_389c] = 0;
  }
finish_starting_nation:
  /* @casm form=inc */ ++nation;
check_starting_nations:
  if (nation >= EUROPEAN_NATION_COUNT) goto finalize_starting_nations;
  if (Player[nation].control == 2) goto finish_starting_nation;
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto advance_starting_nation;
  if (Player[nation].control != 0) {
    /* @casm branch=near */ goto advance_starting_nation;
  }
  has_start = 1;
  /* @casm branch=near pad=nop */ goto reset_start_location;
finalize_starting_nations:
  ovl_20_thunk_287C__far_1A1F_087C();
  do {
    working_value = process_intro_screen_events();
  } while (/* @casm form=or */ working_value == 0);
  working_value = ovl_27_thunk_1AAC__far_191F_0AAC();
  ovl_22_thunk_2A5C__far_1A1F_0A5C();
  working_value = upload_vga_palette_words_2_result(0xfc00, 0xa000);
  if (startup_autoplay_flag_byte != 0) goto select_game_music;
  if (mouse_enabled == 0) goto select_game_music;
  working_value = show_mouse_cursor();
select_game_music:
  working_value = request_music_track_result(37);
  status = 0;
new_game_failed:
  if (startup_autoplay_flag_byte != 0) goto return_new_game_status;
  if (mouse_enabled == 0) goto return_new_game_status;
  working_value = show_mouse_cursor();
return_new_game_status:
  working_value = status;
  return working_value;
}

/* Restore the ordinary gameplay screen and dialog state. */
/* @casm-func addr=0x3938 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_26_thunk_2D90 */
void restore_game_screen(void) {
  clear_screen_and_set_viewport();
  upload_vga_palette_words_2_result(0xFC00, 0xA000);
  restore_game_dialog_style_local();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Restore the title-screen presentation. */
/* @casm-func addr=0x394E seg=0x0000 size=10 cc=far-caller no-prologue label=ovl_26_thunk_2D9E */
void restore_intro_screen(void) {
  clear_screen_and_set_viewport();
  set_intro_dialog_style_local();
  return;
}

/* Show the opening menu and handle new games, scenarios, and loaded games. */
/* @casm-func addr=0x3958 seg=0x0000 size=1455 cc=far-caller locals="uint8_t frame_reserved_00[62], uint8_t save_summary[80], uint8_t filename[80], int16_t choice, int16_t result, int16_t redraw, int16_t load_result, int16_t sprite_index, int16_t screen_segment, int16_t screen_offset, int16_t screen_stride, int16_t screen_height, int16_t show_menu, int16_t nation, uint8_t palette[768]" label=ovl_26_thunk_2DAC */
int16_t show_opening_menu(void) {
  uint8_t frame_reserved_00[62];
  uint8_t save_summary[80];
  uint8_t filename[80];
  int16_t choice;
  int16_t result;
  int16_t redraw;
  int16_t load_result;
  int16_t sprite_index;
  int16_t screen_segment;
  int16_t screen_offset;
  int16_t screen_stride;
  int16_t screen_height;
  int16_t show_menu;
  int16_t nation;
  uint8_t palette[768];
  int16_t working_value;

  working_value = 1;
  result = working_value;
  redraw = working_value;
  screen_height = VGA_SCREEN_HEIGHT;
  screen_stride = VGA_SCREEN_WIDTH;
  screen_offset = 0;
  screen_segment = 0xa000;
  opening_prepare();
  if (startup_ds_0104_word == 0) goto check_autoplay_load;
  set_word_009A(3);
#ifdef __CASM__
  format_save_filename_far((uint16_t)filename, 10);
  working_value = (uint16_t)&filename;
#else
  format_save_filename_far((uint16_t)(uintptr_t)filename, 10);
  working_value = (uint16_t)(uintptr_t)&filename;
#endif
  working_value = (read_save_game_local(working_value));
  if (/* @casm form=or */ working_value != 0) goto check_autoplay_load;
  if (/* @casm form=dir-rm */ mouse_enabled == working_value) goto check_autoplay_status;
  working_value = show_mouse_cursor();
  /* @casm branch=short pad=nop */ goto check_autoplay_status;
check_autoplay_load:
  if (startup_autoplay_flag_byte == 0) goto prepare_opening_screen;
#ifdef __CASM__
  format_save_filename_far((uint16_t)filename, 5);
#else
  format_save_filename_far((uint16_t)(uintptr_t)filename, 5);
#endif
  working_value = (inspect_save_header_local(filename, save_summary, 0));
  if (/* @casm form=or */ working_value != 0) goto start_autoplay_game;
  if (*(int16_t *)&save_summary[10] >= 1700) goto start_autoplay_game;
#ifdef __CASM__
  working_value = (uint16_t)&filename;
#else
  working_value = (uint16_t)(uintptr_t)&filename;
#endif
  working_value = (read_save_game_local(working_value));
  if (/* @casm form=or */ working_value != 0) goto start_autoplay_game;
check_autoplay_status:
  startup_end_turn_flag_byte = 1;
  /* @casm branch=near pad=nop */ goto exit_opening_menu;
start_autoplay_game:
  working_value = (initialize_new_game_local(0));
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto restore_game_display;
  nation = working_value;
  do {
    Player[nation].control = 1;
    /* @casm form=inc */ ++nation;
  } while (nation < EUROPEAN_NATION_COUNT);
  goto exit_opening_menu;
prepare_opening_screen:
#ifdef __EMSCRIPTEN__
  {
    extern int dos_hal_consume_instant_load_slot(void);
    extern int16_t read_save_game(uint8_t *filename);
    int fast_slot = dos_hal_consume_instant_load_slot();
    if (fast_slot >= 0 && fast_slot <= 9) {
      format_save_filename_local(filename, (int16_t)fast_slot);
      if (read_save_game(filename) == 0) {
        crt_far_strcpy((uint8_t far *)last_save_filename, (uint8_t far *)filename);
        acquire_music_lock_result(51);
        if (mouse_enabled != 0) {
          show_mouse_cursor();
        }
        startup_end_turn_flag_byte = 1;
        if ((game_options_low_byte & 1) != 0) {
          set_music_track_with_notify(3);
        } else {
          set_music_track_with_notify(1);
          set_word_0098(2);
        }
        goto exit_opening_menu;
      }
    }
  }
#endif
#ifdef __CASM__
  working_value = (uint16_t)&palette;
#else
  working_value = (uint16_t)(uintptr_t)&palette;
#endif
  working_value = (/* @casm order=rtl */ draw_display_viewport_inner_1863E(9020, background_height, background_stride, background_offset, background_segment, 0, working_value, dos_get_ss()));
  if (/* @casm form=or */ working_value != 0) {
    (/* @casm form=sub-zero */ opening_fill_background(0, background_height, background_stride, background_offset, background_segment));
    restore_game_screen_local();
    {
      uint8_t *palette_ptr = palette;
#ifdef __CASM__
      (/* @casm order=rtl */ opening_copy_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)palette_ptr), 0xfc00, 0xa000, VGA_PALETTE_BYTES));
#else
      opening_copy_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr), 0xfc00, 0xa000, VGA_PALETTE_BYTES);
#endif
    }
    show_menu = 1;
    goto enter_opening_menu;
  }
  if (skip_intro_video != 0) {
    opening_blit(0, 0, VGA_SCREEN_WIDTH, 176, background_height, background_stride, background_offset, background_segment, screen_height, screen_stride, screen_offset, screen_segment);
    /* @casm branch=short pad=nop */ goto draw_opening_backdrop;
  }
  {
    uint8_t *palette_ptr = palette;
#ifdef __CASM__
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)palette_ptr)));
#else
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)));
#endif
  }
draw_opening_backdrop:
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 6, 7, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 9, 8, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 14, 15, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_blit(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
  {
    /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
    opening_restore_clip(0, 0, clip_mode, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  }
  {
    uint8_t *palette_ptr = palette;
#ifdef __CASM__
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)palette_ptr)));
#else
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)));
#endif
  }
  show_menu = 0;
enter_opening_menu:
  working_value = acquire_music_lock_result(51);
  ovl_01_thunk_0F3C();
  if (startup_autoplay_flag_byte != 0) goto display_opening_menu;
  if (mouse_enabled == 0) goto display_opening_menu;
  working_value = show_mouse_cursor();
display_opening_menu:
  if (show_menu == 0) {
    set_intro_dialog_style_local();
  }
  ovl_01_thunk_0F3C();
  redraw = 0;
  working_value = (/* @casm form=lea */ runtime_thunk_far_call(startup_beginmenu_2345));
  choice = working_value;
  /* @casm form=dec */ --working_value;
  /* @casm branch=short flags=reuse */ if (working_value < 0) {
    /* @casm branch=near */ goto restore_game_display;
  }
  /* @casm form=dec */ --working_value;
  /* @casm form=dec */ --working_value;
  /* @casm branch=short flags=reuse */ if (working_value <= 0) goto initialize_new_game_choice;
  /* @casm form=dec */ --working_value;
  if (working_value == 0) {
    /* @casm branch=near */ goto load_existing_game;
  }
  /* @casm form=dec */ --working_value;
  if (working_value == 0) {
    /* @casm branch=near */ goto return_to_opening_menu;
  }
  /* @casm branch=near */ goto restore_game_display;
initialize_new_game_choice:
  nation = 0;
  goto advance_game_option;
randomize_game_option:
  working_value = random_in_range(0, 3);
  startup_word_table_1e7e[nation] = working_value;
store_game_option:
  /* @casm form=inc */ ++nation;
advance_game_option:
  if (nation < 5) {
    if (choice != 3) goto randomize_game_option;
    startup_word_table_1e7e[nation] = 1;
    goto store_game_option;
  }
  if (choice != 3) goto prepare_new_game_choice;
  working_value = ovl_25_thunk_2BE4__far_1A1F_0BE4();
  if (/* @casm form=or */ working_value == 0) goto prepare_new_game_choice;
  redraw = 1;
prepare_new_game_choice:
  restore_game_screen_local();
  if (choice != 2) goto start_selected_game;
  working_value = (/* @casm form=lea */ runtime_thunk_far_call(startup_america_234f));
  load_result = working_value;
  if (working_value >= 1) goto check_loaded_scenario;
check_scenario_load_result:
  redraw = 1;
  /* @casm branch=short pad=nop */ goto start_selected_game;
check_loaded_scenario:
  if (working_value <= 1) goto start_selected_game;
#ifdef __CASM__
  working_value = (uint16_t)&filename;
#else
  working_value = (uint16_t)(uintptr_t)&filename;
#endif
  working_value = (choose_file_from_directory_local(9062, 9052, 9047, working_value));
  load_result = working_value;
  if (/* @casm form=or */ working_value < 0) goto check_scenario_load_result;
  working_value = (crt_strcmp(filename, startup_key_amer2_mp));
  if (/* @casm form=or */ working_value == 0) goto start_selected_game;
  custom_map_flag = 1;
#ifdef __CASM__
  working_value = (uint16_t)&filename;
  crt_strcpy(startup_key_amer2_mp, (uint8_t *)working_value);
#else
  working_value = (uint16_t)(uintptr_t)&filename;
  crt_strcpy(startup_key_amer2_mp, filename);
#endif
start_selected_game:
  if (redraw != 0) goto check_redraw;
  if (choice == 2) {
    working_value = 1;
    /* @casm branch=short pad=nop */ goto initialize_selected_game;
  }
  /* @casm form=sub-zero */ working_value = 0;
initialize_selected_game:
  working_value = (initialize_new_game_local(working_value));
  load_result = working_value;
  /* @casm form=dec */ --working_value;
  if (working_value == 0) {
    redraw = 1;
  }
  /* @casm branch=near */ if (load_result > 1) goto restore_game_display;
check_redraw:
  /* @casm branch=near */ if (redraw == 0) goto check_opening_redraw;
#ifdef __CASM__
  working_value = (uint16_t)&palette;
#else
  working_value = (uint16_t)(uintptr_t)&palette;
#endif
  working_value = (/* @casm order=rtl */ draw_display_viewport_inner_1863E(9076, background_height, background_stride, background_offset, background_segment, 0, working_value, dos_get_ss()));
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto rebuild_opening_backdrop;
  (/* @casm form=sub-zero */ opening_fill_background(0, background_height, background_stride, background_offset, background_segment));
  restore_game_screen_local();
  {
    uint8_t *palette_ptr = palette;
#ifdef __CASM__
    (/* @casm order=rtl */ opening_copy_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)palette_ptr), 0xfc00, 0xa000, VGA_PALETTE_BYTES));
#else
    opening_copy_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr), 0xfc00, 0xa000, VGA_PALETTE_BYTES);
#endif
  }
  goto check_opening_redraw;
load_existing_game:
  restore_game_screen_local();
  working_value = load_resource_table_words(9067, background_height, background_stride, background_offset, background_segment, 0);
  working_value = ((uint16_t)working_value < 1);
  sprite_index = working_value;
  if (/* @casm form=or */ working_value != 0) {
    opening_prepare_load();
    opening_blit(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
    {
      /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
      opening_restore_clip(0, 0, clip_mode, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
    }
  }
  working_value = ovl_26_thunk_1320__far_191F_0320();
  load_result = working_value;
  if (/* @casm form=or */ working_value != 0) goto check_loaded_game_result;
  startup_end_turn_flag_byte = 1;
  if ((game_options_low_byte & 1) != 0) {
    (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(3));
    /* @casm branch=short pad=nop */ goto finish_music_setup;
  }
  working_value = set_music_track_with_notify(1);
  (/* @casm form=shared-call order=rtl */ set_word_0098(2));
finish_music_setup:
check_loaded_game_result:
  if (load_result == 1) {
    redraw = 1;
  }
  /* @casm branch=near */ if (load_result <= 1) goto check_redraw;
  goto restore_game_display;
return_to_opening_menu:
  redraw = 1;
  restore_game_screen_local();
  working_value = show_report_resource_result(0);
  /* @casm branch=near pad=nop */ goto check_redraw;
rebuild_opening_backdrop:
  restore_intro_screen_local();
  {
    uint8_t *palette_ptr = palette;
#ifdef __CASM__
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)palette_ptr)));
#else
    working_value = (opening_upload_palette(dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)palette_ptr)));
#endif
  }
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 6, 7, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 9, 8, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_replace_color(0, 0, VGA_SCREEN_WIDTH, 14, 15, VGA_SCREEN_HEIGHT, background_height, background_stride, background_offset, background_segment);
  opening_blit(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word, background_height, background_stride, background_offset, background_segment);
  {
    /* @casm loc=bx form=sub-zero */ int16_t clip_mode = 0;
    opening_restore_clip(0, 0, clip_mode, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  }
check_opening_redraw:
  /* @casm branch=near */ if (redraw != 0) goto display_opening_menu;
exit_opening_menu:
  result = 0;
restore_game_display:
  restore_game_screen_local();
  working_value = result;
  return working_value;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Reload the saved VGA palette. */
/* @casm-func addr=0x3F08 seg=0x0000 size=30 cc=far-caller locals="uint8_t palette[768]" label=ovl_26_thunk_05EC */
void reload_vga_palette(void) {
  uint8_t palette[768];
  read_vga_palette((uint8_t far *)palette);
  (/* @casm form=sub-zero */ apply_vga_palette(0, (uint8_t far *)palette));
  return;
}

/* Initialize graphics, mouse, sound, and game resources; enter the opening menu. */
/* @casm-func addr=0x3F26 seg=0x0000 size=954 cc=far-caller locals="int16_t previous_video_mode, int16_t sprite_segment, int16_t sprite_offset, int16_t video_mode, int16_t logo_segment, int16_t logo_offset" label=ovl_26_thunk_2C38 */
void run_game_startup(void) {
  int16_t previous_video_mode;
  int16_t sprite_segment;
  int16_t sprite_offset;
  int16_t video_mode;
  int16_t logo_segment;
  int16_t logo_offset;
  int16_t working_value;

  video_mode = 19;
  ovl_30_thunk_2E40__far_1A1F_0E40();
  working_value = install_timer_isr();
  working_value = return_zero();
  game_random_seed = working_value;
  working_value = read_key_and_dispatch();
  working_value = return_zero();
  startup_ds_917a_word = working_value;
  working_value = read_key_and_dispatch();
  working_value = return_zero();
  startup_ds_83a8_word = working_value;
  working_value = read_key_and_dispatch();
  {
    uint32_t timer = get_bios_timer_count();
    startup_ds_8d80_word = (uint16_t)timer;
    startup_timer_high = (uint16_t)(timer >> 16);
  }
  working_value = video_mode;
  startup_video_prepare(working_value);
  if (skip_intro_video != 0) goto retain_video_mode;
  if (video_mode != BIOS_VIDEO_MODE_TEXT_80X25) {
    working_value = 1;
    goto apply_video_mode;
  }
  /* @casm form=sub-zero */ working_value = 0;
apply_video_mode:
  set_video_mode(video_mode, working_value);
  goto initialize_mouse;
retain_video_mode:
  working_value = video_mode;
  saved_video_mode = working_value;
initialize_mouse:
  working_value = init_mouse_driver(1, video_mode);
  working_value = (/* @casm form=lea */ startup_read_palette(startup_palette_key, 0xfc00, 0xa000));
  if (/* @casm form=or */ working_value != 0) {
    startup_error_code = 19;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *surface = startup_surface_8330;
    int16_t width = 32;
    int16_t height = width;
    startup_allocate_surface(surface, width, height);
  }
  working_value = startup_ds_8336_word;
  working_value |= startup_ds_8334_word;
  if (working_value != 0) goto allocate_screen_surface;
display_allocation_failed:
  startup_error_code = 20;
  goto shutdown_game;
allocate_screen_surface:
  (/* @casm form=lea */ startup_allocate_surface((uint8_t *)&opening_display_rows, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT));
  working_value = startup_display_ptr_hi_word;
  working_value |= startup_display_ptr_lo_word;
  if (working_value == 0) goto display_allocation_failed;
  (/* @casm form=lea */ startup_allocate_surface((uint8_t *)&background_height, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT));
  working_value = background_segment;
  working_value |= background_offset;
  if (working_value == 0) goto display_allocation_failed;
  working_value = set_display_and_screen_result();
  (/* @casm form=sub-zero */ opening_fill_background(0, opening_display_rows, opening_display_stride, startup_display_ptr_lo_word, startup_display_ptr_hi_word));
  {
    uint32_t font = (/* @casm form=lea */ startup_load_font(startup_font_intro));
    startup_backbuffer_offset_word = (uint16_t)font;
    startup_backbuffer_segment_word = (uint16_t)(font >> 16);
    working_value = (uint16_t)(font >> 16);
    working_value |= startup_backbuffer_offset_word;
  }
  if (working_value == 0) {
    startup_error_code = 21;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  {
    uint32_t font = (/* @casm form=lea */ startup_load_font(startup_font_tiny));
    menu_font_offset = (uint16_t)font;
    menu_font_segment = (uint16_t)(font >> 16);
    working_value = (uint16_t)(font >> 16);
    working_value |= menu_font_offset;
  }
  if (working_value == 0) {
    startup_error_code = 22;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  load_game_text_and_rules_local();
  initialize_building_and_rule_links_local();
  working_value = (uint8_t)(startup_dialog_default_primary_byte);
  startup_ds_14a8_word = working_value;
  startup_ds_14a4_word = working_value;
  working_value = (uint8_t)startup_dialog_default_left_byte;
  startup_ds_14b4_word = working_value;
  startup_ds_14ae_word = working_value;
  working_value = (uint8_t)startup_dialog_default_width_byte;
  startup_ds_14b6_word = working_value;
  startup_ds_14b0_word = working_value;
  working_value = (uint8_t)startup_dialog_default_right_byte;
  startup_ds_14b8_word = working_value;
  startup_ds_14b2_word = working_value;
  working_value = set_dialog_font_words_result(startup_backbuffer_offset_word, startup_backbuffer_segment_word, 4096);
  working_value = ovl_26_thunk_2CBE__far_1A1F_0CBE();
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto shutdown_game;
  {
    uint32_t cursor = (/* @casm form=lea */ load_sprite_resource_key(startup_cursor_key, 16384));
    startup_ds_083a_word = (uint16_t)cursor;
    startup_cursor_segment = (uint16_t)(cursor >> 16);
    working_value = (uint16_t)(cursor >> 16);
    working_value |= startup_ds_083a_word;
  }
  if (working_value == 0) {
    startup_error_code = 23;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  working_value = ovl_27_thunk_2E10__far_1A1F_0E10();
  if (/* @casm form=or */ working_value != 0) {
    startup_error_code = 24;
    goto shutdown_game;
  }
  working_value = ovl_27_thunk_1AAC__far_191F_0AAC();
  if (/* @casm form=or */ working_value != 0) {
    startup_error_code = 25;
    goto shutdown_game;
  }
  (/* @casm form=lea */ startup_allocate_surface((uint8_t *)startup_gfx_rect_a, 32, 24));
  working_value = startup_gfx_rect_a_ptr_word;
  working_value |= startup_gfx_rect_a_flags_word;
  if (working_value == 0) {
    startup_error_code = 26;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  (/* @casm form=lea */ startup_allocate_surface((uint8_t *)startup_gfx_rect_b, 32, 24));
  working_value = startup_gfx_rect_a_ptr_word;
  working_value |= startup_gfx_rect_a_flags_word;
  if (working_value == 0) {
    startup_error_code = 27;
    /* @casm branch=near pad=nop */ goto shutdown_game;
  }
  {
    uint32_t image = (/* @casm form=lea */ load_sprite_resource_key(startup_woodtile_key, 16384));
    logo_offset = (uint16_t)image;
    logo_segment = (uint16_t)(image >> 16);
    working_value = (uint16_t)image;
    {
      uint16_t high = (uint16_t)(image >> 16);
      high |= working_value;
      if (high != 0) goto draw_startup_logo;
    }
  }
  startup_error_code = 28;
  /* @casm branch=near pad=nop */ goto shutdown_game;
draw_startup_logo:
  (/* @casm form=lea */ startup_draw_sprite(1, (uint8_t *)startup_gfx_rect_a, 0, 0, working_value, logo_segment));
  working_value = release_far_resource_words_2_result(logo_offset, logo_segment);
  {
    uint32_t image = (/* @casm form=lea */ load_sprite_resource_key(startup_parch_key, 16384));
    sprite_offset = (uint16_t)image;
    sprite_segment = (uint16_t)(image >> 16);
    working_value = (uint16_t)image;
    {
      uint16_t high = (uint16_t)(image >> 16);
      high |= working_value;
      if (high != 0) goto draw_startup_sprite;
    }
  }
  startup_error_code = 29;
  goto shutdown_game;
draw_startup_sprite:
  (/* @casm form=lea */ startup_draw_sprite(1, (uint8_t *)startup_gfx_rect_b, 0, 0, working_value, sprite_segment));
  working_value = release_far_resource_words_2_result(sprite_offset, sprite_segment);
  {
    uint32_t image = (/* @casm form=lea */ load_sprite_resource_key(startup_opentile_key, 16384));
    sprite_offset = (uint16_t)image;
    sprite_segment = (uint16_t)(image >> 16);
    working_value = (uint16_t)image;
    {
      uint16_t high = (uint16_t)(image >> 16);
      high |= working_value;
      if (high != 0) goto finish_startup_graphics;
    }
  }
  startup_error_code = 30;
  goto shutdown_game;
finish_startup_graphics:
  startup_ds_9402_word = 32;
  startup_ds_9400_word = 24;
  working_value = startup_ds_8334_word;
  {
    int16_t secondary_value = startup_ds_8336_word;
    startup_ds_9404_word = working_value;
    startup_ds_9406_word = secondary_value;
  }
  (/* @casm form=lea */ startup_draw_sprite(1, (uint8_t *)&startup_ds_9400_word, 0, 0, sprite_offset, sprite_segment));
  working_value = release_far_resource_words_2_result(sprite_offset, sprite_segment);
  working_value = 0x93f0;
  dialog_font_offset = working_value;
  startup_ds_14ba_word = working_value;
  startup_gfx_state_ptrs_word = working_value;
  startup_ds_082e_word = 0x93f8;
  startup_prepare_audio();
  {
    /* @casm loc=bx form=lea */ uint8_t *key = startup_sound_key;
    uint8_t mode = startup_sound_mode;
    int16_t options = startup_ds_260a_word;
    startup_load_audio(key, mode, options, startup_sound_word_2616, startup_sound_word_2614, startup_sound_word_2612, startup_sound_word_2610, startup_sound_word_260e, startup_sound_word_260c);
  }
  working_value = (show_opening_menu_local());
  if (/* @casm form=or */ working_value != 0) goto shutdown_game;
  working_value = upload_vga_palette_words_2_result(0xfc00, 0xa000);
  game_active_word = 1;
  startup_enter_game();
  working_value = ((uint16_t)cheat_options_byte << 8) & 256;
  working_value = ((uint16_t)working_value < 1);
  init_timer_slots(working_value);
  startup_prepare_turn();
  working_value = advance_turn();
shutdown_game:
  ovl_30_thunk_2E4E__far_1A1F_0E4E();
  working_value = hide_mouse_cursor();
  working_value = saved_video_mode;
  previous_video_mode = working_value;
  working_value = init_mouse_driver(0, 3);
  if (previous_video_mode != 3) {
    working_value = 1;
    goto set_video_mode;
  }
  /* @casm form=sub-zero */ working_value = 0;
set_video_mode:
  set_video_mode(3, working_value);
  working_value = uninstall_timer_isr();
  return;
}
/* @casm-thunk target=0x191f:0xaba label=loc_42E0 */
/* @casm-thunk target=0x1a1f:0xd04 label=loc_42E5 */
/* @casm-thunk target=0x1a1f:0xd12 label=loc_42EA */
/* @casm-thunk target=0x1a1f:0xd20 label=loc_42EF */
/* @casm-thunk target=0x1a1f:0xd2e label=loc_42F4 */
/* @casm-thunk target=0x1a1f:0xd3c label=loc_42F9 */
/* @casm-thunk target=0x1a1f:0xd4a label=loc_42FE */
/* @casm-thunk target=0x1a1f:0xd58 label=loc_4303 */
/* @casm-thunk target=0x1a1f:0xd66 label=loc_4308 */
/* @casm-thunk target=0x1a1f:0xd74 label=loc_430D */
/* @casm-thunk target=0x1a1f:0xd82 label=loc_4312 */
/* @casm-thunk target=0x1a1f:0xd90 label=loc_4317 */
/* @casm-thunk target=0x1a1f:0xd9e label=loc_431C */
/* @casm-thunk target=0x1a1f:0xdac label=loc_4321 */
/* @casm-thunk target=0x1a1f:0xdba label=loc_4326 */
/* @casm-thunk target=0x1a1f:0xdc8 label=loc_432B */
/* @casm-thunk target=0x1a1f:0xdd6 label=loc_4330 */
/* @casm-pad bytes=11 byte=0x00 */
