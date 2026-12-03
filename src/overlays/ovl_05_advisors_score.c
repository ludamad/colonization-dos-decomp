/* Advisors, reports, scoring and Hall of Fame (VROOMM overlay 05).
* Frame layouts and remaining CASM hints reproduce the original 8086 code.
* Report veneers preserve the original call sites and register ABIs. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#include "../defs/types.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

/* Numbered report artwork in the advisor resource files. */
enum AdvisorReportNumber {
  REPORT_INDIAN = 1,
  REPORT_RELIGIOUS = 2,
  REPORT_CONGRESS = 3,
  REPORT_LABOR = 4,
  REPORT_TRADE = 5,
  REPORT_COLONY = 6,
  REPORT_NAVAL = 7,
  REPORT_FOREIGN = 8
};

/* Report-local data and call interfaces. Distinct views of an address
* remain where Borland accesses a byte, word, far pointer, or staged register
* arguments differently; these details are required for the exact lowering. */
/* @casm-mem addr=0x0070 */
extern int16_t ovl05_scrollbar_flag_0070;
/* @casm-mem addr=0x0346 */
extern int16_t ovl05_input_cancel_flag;
/* @casm-mem addr=0x0372 */
extern int16_t palette_mode;
/* @casm-mem addr=0x0830 */
extern uint8_t ovl05_text_color_normal;
/* @casm-mem addr=0x0831 */
extern uint8_t ovl05_text_color_highlight;
/* @casm-mem addr=0x0833 */
extern uint8_t ovl05_text_color_shadow;
/* @casm-mem addr=0x0835 */
extern uint8_t ovl05_bar_color_bg;
/* @casm-mem addr=0x083E */
extern int16_t ovl05_sprite_table_offset;
/* @casm-mem addr=0x0840 */
extern int16_t ovl05_sprite_table_segment;
/* @casm-mem addr=0x089E address-space=far */
extern uint8_t *ovl05_font_89e;
/* @casm-mem addr=0x11B4 */
extern uint8_t ovl05_currency_suffix;
/* @casm-mem addr=0x11D5 */
extern uint8_t ovl05_zero_digit_str;
/* @casm-mem addr=0x11EF */
extern uint8_t ovl05_hof_read_mode;
/* @casm-mem addr=0x11F2 */
extern uint8_t ovl05_hof_filename;
/* @casm-mem addr=0x121A */
extern uint8_t ovl05_hof_pct_prefix;
/* @casm-mem addr=0x121F */
extern uint8_t ovl05_hof_pct_suffix;
/* @casm-mem addr=0x1224 */
extern uint8_t ovl05_hof_write_mode;
/* @casm-mem addr=0x1227 */
extern uint8_t ovl05_hof_write_filename;
/* @casm-mem addr=0x23F2 */
extern int16_t active_palette_offset;
/* @casm-mem addr=0x23F4 */
extern int16_t active_palette_segment;
/* @casm-mem addr=0x268A address-space=far */
extern uint8_t *ovl05_font_268a;
/* @casm-mem addr=0x2D0E */
extern int16_t report_sprite_x;
/* @casm-mem addr=0x2D10 */
extern int16_t report_sprite_y;
/* @casm-mem addr=0x2DE0 */
extern int16_t ovl05_str_of_2de0;
/* @casm-mem addr=0x2DEE */
extern int16_t ovl05_str_of_2dee;
/* @casm-mem addr=0x2DF2 */
extern int16_t ovl05_str_mission_plural;
/* @casm-mem addr=0x2DF4 */
extern int16_t ovl05_str_indian_title;
/* @casm-mem addr=0x2DF6 */
extern int16_t ovl05_str_religious_title;
/* @casm-mem addr=0x2E04 */
extern int16_t ovl05_str_congress_title;
/* @casm-mem addr=0x2E14 */
extern int16_t ovl05_str_alarm_label;
/* @casm-mem addr=0x2E16 */
extern int16_t ovl05_str_close_button;
/* @casm-mem addr=0x2E1C */
extern int16_t ovl05_str_labor_title;
/* @casm-mem addr=0x2E1E */
extern int16_t ovl05_str_trade_title;
/* @casm-mem addr=0x2E20 */
extern int16_t ovl05_str_colony_title;
/* @casm-mem addr=0x2E22 */
extern int16_t ovl05_str_naval_title;
/* @casm-mem addr=0x2E2A */
extern int16_t ovl05_str_labor_subtitle;
/* @casm-mem addr=0x2E2C */
extern int16_t ovl05_str_thousands_suffix;
/* @casm-mem addr=0x2E2E */
extern int16_t ovl05_str_trade_col_tons;
/* @casm-mem addr=0x2E30 */
extern int16_t ovl05_str_trade_col_gold;
/* @casm-mem addr=0x2E34 */
extern int16_t ovl05_str_naval_col_ship;
/* @casm-mem addr=0x2E36 */
extern int16_t ovl05_str_naval_col_cargo;
/* @casm-mem addr=0x2E38 */
extern int16_t ovl05_str_naval_col_location;
/* @casm-mem addr=0x2E3A */
extern int16_t ovl05_str_naval_col_dest;
/* @casm-mem addr=0x2E48 */
extern int16_t ovl05_str_sentiment_label;
/* @casm-mem addr=0x2E64 */
extern int16_t ovl05_str_ref_title;
/* @casm-mem addr=0x2E6C */
extern int16_t ovl05_str_fathers_title;
/* @casm-mem addr=0x2E74 */
extern int16_t ovl05_str_foreign_title;
/* @casm-mem addr=0x2E76 */
extern int16_t ovl05_str_comma_of;
/* @casm-mem addr=0x2E78 */
extern int16_t ovl05_str_colonies_label;
/* @casm-mem addr=0x2E7A */
extern int16_t ovl05_str_population_label;
/* @casm-mem addr=0x2E7C */
extern int16_t ovl05_str_avg_size_label;
/* @casm-mem addr=0x2E7E */
extern int16_t ovl05_str_military_label;
/* @casm-mem addr=0x2E80 */
extern int16_t ovl05_str_merchant_label;
/* @casm-mem addr=0x2E82 */
extern int16_t ovl05_str_naval_label;
/* @casm-mem addr=0x2E98 */
extern int16_t ovl05_str_continental_title;
/* @casm-mem addr=0x2E9A */
extern int16_t ovl05_str_currently_electing;
/* @casm-mem addr=0x2E9C */
extern int16_t ovl05_str_rebellion_header;
/* @casm-mem addr=0x2E9E */
extern int16_t ovl05_str_score_title;
/* @casm-mem addr=0x2EA0 */
extern int16_t ovl05_str_citizens_label;
/* @casm-mem addr=0x2EA2 */
extern int16_t ovl05_str_independence_word;
/* @casm-mem addr=0x2EA4 */
extern int16_t ovl05_str_villages_burned;
/* @casm-mem addr=0x2EA8 */
extern int16_t ovl05_str_bonus_word;
/* @casm-mem addr=0x2EAC */
extern int16_t ovl05_str_total_score_label;
/* @casm-mem addr=0x2EB6 */
extern int16_t ovl05_str_cheat_no_score;
/* @casm-mem addr=0x2EBE */
extern int16_t ovl05_str_tribe_defeated;
/* @casm-mem addr=0x2EC6 */
extern int16_t ovl05_str_fathers_score_label;
/* @casm-mem addr=0x2ED6 */
extern int16_t ovl05_str_early_indep_label;
/* @casm-mem addr=0x2ED8 */
extern int16_t ovl05_str_other_indep_label;
/* @casm-mem addr=0x2F36 */
extern int16_t ovl05_str_eliminated;
/* @casm-mem addr=0x2F38 */
extern int16_t ovl05_str_independent_prefix;
/* @casm-mem addr=0x2F3A */
extern int16_t ovl05_str_hof_title;
/* @casm-mem addr=0x2F3C */
extern int16_t ovl05_str_hof_in_word;
/* @casm-mem addr=0x2F3E */
extern int16_t ovl05_str_hof_year_word;
/* @casm-mem addr=0x2F40 */
extern int16_t ovl05_str_hof_president_word;
/* @casm-mem addr=0x2F44 */
extern int16_t ovl05_str_hof_viceroy_word;
/* @casm-mem addr=0x2F46 */
extern int16_t ovl05_str_hof_score_word;
/* @casm-mem addr=0x2F48 */
extern int16_t ovl05_str_hof_rating_word;
/* @casm-mem addr=0x2F4E */
extern int16_t ovl05_str_printing_press;
/* @casm-mem addr=0x2F50 */
extern int16_t ovl05_str_trade_col_buy;
/* @casm-mem addr=0x2F52 */
extern int16_t ovl05_str_trade_col_sell;
/* @casm-mem addr=0x2F56 */
extern int16_t ovl05_str_trade_prices_subtitle;
/* @casm-mem addr=0x2F58 */
extern int16_t ovl05_str_trade_stock_subtitle;
/* @casm-mem addr=0x2F5A */
extern int16_t ovl05_str_colony_garrison_subtitle;
/* @casm-mem addr=0x2F5C */
extern int16_t ovl05_str_colony_rebel_subtitle;
/* @casm-mem addr=0x5286 */
extern uint8_t ovl05_sprite_ref_regular;
/* @casm-mem addr=0x5294 */
extern uint8_t ovl05_sprite_cont_cavalry;
/* @casm-mem addr=0x52A2 */
extern uint8_t ovl05_sprite_ref_cavalry;
/* @casm-mem addr=0x52B0 */
extern uint8_t ovl05_sprite_cont_army;
/* @casm-mem addr=0x52CC */
extern uint8_t ovl05_sprite_artillery;
/* @casm-mem addr=0x532E */
extern uint8_t ovl05_sprite_man_o_war;
/* @casm-mem addr=0x5382 */
extern uint8_t ovl05_game_flags_lo;
/* @casm-mem addr=0x5383 */
extern uint8_t ovl05_game_flags_hi;
/* @casm-mem addr=0x53A2 */
extern int16_t ovl05_debug_reveal;
/* @casm-mem addr=0x53A8 */
extern uint8_t ovl05_indep_year_mod100;
/* @casm-mem addr=0x53D0 */
extern int16_t ovl05_rebel_pct_global;
/* @casm-mem addr=0x53D2 */
extern uint8_t ovl05_rebel_nation_id;
/* @casm-mem addr=0x53D4 */
extern int16_t ovl05_congress_nation;
/* @casm-mem addr=0x8DEC */
extern int16_t ovl05_colony_bells_production;
/* @casm-mem addr=0x97DE */
extern int16_t ovl05_str_braves_label;
/* @casm-mem addr=0x97E4 */
extern int16_t ovl05_str_liberty_bonus_label;
/* @casm-mem addr=0x9E38 */
extern int16_t ovl05_congress_skip_flag;
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void report_append_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t report_draw_text(uint8_t far *text, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t report_draw_text_raw(uint16_t text_off, uint16_t text_seg, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void report_draw_centered_text(uint8_t far *text, int16_t x, int16_t width, int16_t row, int16_t color);


/* @casm-stub addr=0x2B13 seg=0x0000 cc=far-caller */
extern void call_report_background(int16_t report_number);
/* @casm-stub addr=0x2AF0 seg=0x0000 cc=far-caller */
extern void call_report_heading(int16_t heading_x, int16_t heading_y);

/* @casm-mem addr=0x2DAC */
extern uint16_t report_surface_offset;
/* @casm-mem addr=0x2DAE */
extern uint16_t report_surface_segment;
/* @casm-mem addr=0x11C6 */
extern uint8_t wood_panel_resource[9];
/* @casm-stub addr=0x191F:0x087A cc=far-caller */
extern uint16_t draw_wood_panel_resource(uint8_t *resource, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment, uint16_t flags);
/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void fill_report_surface(uint8_t color, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment);

/* @casm-stub addr=0x181F:0x0114 cc=far-caller */
extern int16_t report_buffer_pixel_width(uint8_t far *text);
/* @casm-mem addr=0x2D0E */
extern uint8_t sprite_x_low_byte;
/* @casm-mem addr=0x53A6 */
extern uint8_t score_difficulty_byte;
/* @casm-mem addr=0x0000 */
extern uint8_t report_data_0000[];
/* @casm-mem addr=0x087C */
extern uint8_t ovl05_game_section_name[];
/* @casm-mem addr=0x11A2 */
extern uint8_t ovl05_report_bg_prefix[];
/* @casm-mem addr=0x11CF */
extern uint8_t ovl05_score_prefix[];
/* @casm-mem addr=0x11E0 */
extern uint8_t ovl05_exploits_section[];
/* @casm-mem addr=0x11E9 */
extern uint8_t ovl05_score_section[];
/* @casm-mem addr=0x833C */
extern uint8_t ovl05_text_scratch[];

/* @casm-stub addr=0x181F:0x044E cc=far-caller */
extern uint16_t load_report_image(uint8_t *name, int16_t height, int16_t width, uint16_t offset, uint16_t segment, uint16_t flags, uint8_t far *palette);
/* @casm-stub addr=0x0C2E:0x0022 cc=far-callee reg-args=ax,dx */
extern void set_report_palette(uint16_t start_index, uint16_t color_count, uint8_t far *palette);

/* @casm-mem addr=0x11D7 */
extern uint8_t ovl05_woodpan2_name[];

/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller */
extern int16_t format_report_population_counts(uint8_t *buffer, uint8_t *format, int16_t displayed, int16_t total);
/* @casm-mem addr=0x11A9 */
extern uint8_t report_population_count_format[];

/* Local veneers at 0x402A, 0x4034 and 0x402F: observed endgame call-site ABIs. */
/* @casm-stub addr=0x402A seg=0x0000 cc=far-caller */
extern int16_t calculate_endgame_score(int16_t mode);
/* @casm-stub addr=0x4034 seg=0x0000 cc=far-caller */
extern int16_t get_endgame_report_result(int16_t mode, int16_t *result);
/* @casm-stub addr=0x402F seg=0x0000 cc=far-caller */
extern void display_endgame_report(uint8_t *report_record);

/* Same-segment far report veneers (push CS / near call). */
/* @casm-stub addr=0x2AF5 seg=0x0000 cc=far-caller */
extern void call_trade_stock_background(int16_t nation);
/* @casm-stub addr=0x2B09 seg=0x0000 cc=far-caller */
extern void call_trade_stock_report(int16_t nation);
/* @casm-stub addr=0x2AFF seg=0x0000 cc=far-caller */
extern void call_naval_background(int16_t nation);
/* @casm-stub addr=0x2AFA seg=0x0000 cc=far-caller */
extern void call_rebel_background(void);
/* @casm-stub addr=0x2B18 seg=0x0000 cc=far-caller */
extern void call_garrison_background(void);
/* @casm-stub addr=0x2B04 seg=0x0000 cc=far-caller */
extern void call_rebel_report(int16_t nation);
/* @casm-mem addr=0x9072 */
extern uint16_t ovl05_str_newspaper;
struct Ovl05SpriteTable {
  uint8_t reserved_00[818];
  int16_t bell_width;
  int16_t bell_height;
  uint8_t reserved_336[728];
  int16_t rebel_icon_width;
  int16_t rebel_icon_height;
};
/* @casm-mem addr=0x083E address-space=far */
extern struct Ovl05SpriteTable *ovl05_sprite_table;
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void report_render_unit_tile(int16_t unit_ref, int16_t render_flags, int16_t sprite_x, int16_t scale_pct, int16_t surface_width, int16_t y_pos);
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=bx,ax,dx */
extern void report_render_unit_tile_x_first(int16_t sprite_x, int16_t unit_ref, int16_t render_flags, int16_t scale_pct, int16_t surface_width, int16_t y_pos);
/* @casm-stub addr=0x191F:0x0F82 cc=far-caller */
extern void report_format_location(uint8_t *buf, int16_t x, int16_t y, int16_t nation, int16_t mode);
/* @casm-mem addr=0x3144 */
extern uint8_t ovl05_unit_x_by_offset[];
/* @casm-mem addr=0x3145 */
extern uint8_t ovl05_unit_y_by_offset[];
/* @casm-mem addr=0x3146 */
extern uint8_t ovl05_unit_type_by_offset[];
/* @casm-mem addr=0x3147 */
extern uint8_t ovl05_unit_owner_by_offset[];
/* @casm-mem addr=0x314C */
extern uint8_t ovl05_unit_order_by_offset[];
/* @casm-mem addr=0x314D */
extern uint8_t ovl05_unit_goto_x_by_offset[];
/* @casm-mem addr=0x314E */
extern uint8_t ovl05_unit_goto_y_by_offset[];
struct Ovl05UnitTypeEntry {
  uint16_t name_id;
  uint8_t pad[12];
};
/* @casm-mem addr=0x5230 */
extern struct Ovl05UnitTypeEntry ovl05_unit_type_entry[];
/* @casm-mem addr=0x838C */
extern uint16_t ovl05_nation_name_ids[];
struct Ovl05ScoreSprite {
  uint8_t pad[70];
  int16_t x_pos;
  int16_t y_pos;
};
/* @casm-mem addr=0x23F2 */
extern uint8_t far *ovl05_active_palette_ptr;
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void report_upload_vga_palette(uint8_t far *pal);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void report_upload_vga_palette_raw(uint16_t off, uint16_t seg);
/* @casm-stub addr=0x191F:0x0FD0 cc=far-callee reg-args=bx,ax */
extern struct Ovl05ScoreSprite far *report_load_score_sprite(uint8_t *name, int16_t flags);
/* @casm-stub addr=0x0D1D:0x0D1A cc=far-caller */
extern uint8_t *report_strchr(uint8_t *s, int16_t c);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=dx,ax,bx */
extern void report_draw_sprite_scaled(int16_t x, int16_t flags, uint16_t *desc, int16_t scale, int16_t y, struct Ovl05ScoreSprite far *sprite);
/* @casm-stub addr=0x181F:0x04C0 cc=far-callee reg-args=ax */
extern void report_decode_sound(int16_t sound_id);
/* @casm-mem addr=0x0848 */
extern uint8_t ovl05_nation_colors[];
/* @casm-mem addr=0x54EE */
extern uint8_t ovl05_village_owner_by_offset[];
/* @casm-mem addr=0x8D4A */
extern uint8_t *ovl05_village_row_ptr;
struct Ovl05TribeStrings {
  uint16_t title;
  uint16_t singular;
  uint16_t plural;
};
/* @casm-mem addr=0x2DF0 */
extern uint16_t ovl05_str_mission_singular;
/* @casm-mem addr=0x9632 */
extern struct Ovl05TribeStrings ovl05_tribe_strings[];
/* @casm-stub addr=0x181F:0x02A8 cc=far-callee reg-args=dx,ax,bx */
extern void report_render_colony_tile(int16_t tile_x, int16_t colony_index, int16_t tile_y, int16_t name_flag, int16_t population_flag, int16_t scale_pct, uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x181F:0x024A cc=far-callee reg-args=ax,bx,dx */
extern void report_render_unit_tile_parts(int16_t sprite_index, int16_t tile_sprite, int16_t y_offset, int16_t flags);

struct ReportColony {
  uint8_t x;
  uint8_t y;
  uint8_t name[24];
  uint8_t owner;
  uint8_t reserved_1b[4];
  int8_t population;
  uint8_t reserved_20[122];
  int16_t stock[16];
};
/* @casm-mem addr=0x8542 */
extern struct ReportColony *report_colony;
/* @casm-mem addr=0x5236 */
extern uint8_t unit_attack_base_by_offset[];

/* Hall-of-fame report 0x3A66: data names and observed call ABIs. */
/* @casm-mem addr=0x11FF */
extern uint8_t ovl05_woodpanl_name[];
/* @casm-mem addr=0x1208 */
extern uint8_t ovl05_independent_section[];
/* @casm-mem addr=0x1214 */
extern uint8_t ovl05_names_file[];
/* @casm-mem addr=0x8394 */
extern uint16_t ovl05_difficulty_name_ids[];
/* @casm-stub addr=0x181F:0x065E cc=far-caller */
extern uint16_t report_type_format(int16_t type_index);
/* @casm-stub addr=0x181F:0x018C cc=far-caller */
extern int16_t report_draw_dialog_text_colored(uint8_t far *text, int16_t x, int16_t y, int16_t fg, int16_t bg);
/* @casm-stub addr=0x181F:0x01C8 cc=far-caller */
extern void report_draw_centered_dialog_text(uint8_t far *text, int16_t x, int16_t width, int16_t y, int16_t fg, int16_t bg);
/* @casm-mem addr=0x2F42 */
extern int16_t ovl05_str_hof_rebel_word;

/* @casm-mem addr=0x2E24 */
extern uint16_t ovl05_labor_summary_ids[];
/* 0x24A is far-callee (ax,dx,bx + one stack word). Borland pushes that stack word */
/* before evaluating the nested get_sprite_display_index (0x2C6, reg ax) call, so */
/* this view attributes the pushed flags word to the 0x2C6 call; 0x24A pops it. */
/* @casm-stub addr=0x181F:0x02C6 cc=far-callee reg-args=ax */
extern int16_t sprite_index_with_staged_flags(int16_t unit_type, int16_t flags_for_24a);
/* @casm-stub addr=0x181F:0x024A cc=far-callee reg-args=ax,dx,bx */
extern void render_unit_parts_y_first(int16_t sprite_index, int16_t y_offset, int16_t tile_sprite);
/* @casm-mem addr=0x8EA4 */
extern uint8_t profession_names_by_offset[];

struct Ovl05NationStats {
  uint8_t reserved_00[12];
  int16_t liberty_bells;
  uint8_t reserved_0e[4];
  int16_t current_father;
  uint8_t reserved_14[4];
  uint8_t villages_burned;
  uint8_t reserved_19[17];
  int32_t treasury_gold;
  int16_t crosses_displayed;
  int16_t crosses_total;
};
/* @casm-mem addr=0x84FC */
extern struct Ovl05NationStats *ovl05_nation_stats;
/* @casm-stub addr=0x181F:0x0236 cc=far-callee reg-args=dx,bx,ax */
extern void report_scrollbar(int16_t total, int16_t displayed, int16_t style, int16_t flags, int16_t start, int16_t end, int16_t width, int16_t y, int16_t x);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void report_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t mode);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,dx,bx */
extern void report_draw_sprite(int16_t sprite_index, int16_t x_pos, uint16_t *buffer_desc, int16_t y_pos, int16_t dest_off, int16_t dest_seg);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void report_draw_sprite_bd(int16_t sprite_index, uint16_t *buffer_desc, int16_t x_pos, int16_t y_pos, int16_t dest_off, int16_t dest_seg);

/* Load a numbered advisor background and its palette. */
/* @casm-func addr=0x0000 seg=0x0000 size=137 cc=far-caller locals="uint8_t text_buffer[80], int16_t saved_palette_mode, uint8_t palette_buffer[768]" label=ovl_05_thunk_1F4A */
void load_report_background(int16_t report_number) {
  uint8_t text_buffer[80];
  int16_t saved_palette_mode;
  uint8_t palette_buffer[768];
  crt_strcpy(text_buffer, ovl05_report_bg_prefix);
  append_int_to_buf(text_buffer, report_number);
  if (/* @casm form=or */ load_report_image(text_buffer, screen_height, screen_width,
      report_surface_offset, report_surface_segment, 0, (uint8_t __far *)palette_buffer) == 0)
    goto load_palette;
  fill_report_surface(34, screen_height, screen_width, report_surface_offset, report_surface_segment);
  return;
load_palette:
  saved_palette_mode = palette_mode;
  palette_mode = 0;
  set_report_palette(0x98, 100, (uint8_t __far *)palette_buffer);
  palette_mode = saved_palette_mode;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Draw the standard report heading button. */
/* @casm-func addr=0x008A seg=0x0000 size=128 cc=far-caller label=ovl_05_thunk_1EE8 */
void draw_report_heading(int16_t heading_x, int16_t heading_y) {
  if (heading_y < 0) {
    heading_y = 0xb8;
  }
  if (heading_x == -1) {
    heading_x = 0x91;
  }
  if (heading_x == -2) {
    heading_x = 0x11e;
  }
  {
    int16_t left = heading_x;
    draw_rect_outline(left, heading_y, left + 29, 119, (heading_y + 0xd), screen_height, screen_width, report_surface_offset, report_surface_segment);
  }
  {
    int16_t delta = (uint16_t)(uint8_t)ovl05_font_89e[0] >> 1;
    delta -= 7;
    delta = -delta;
    heading_y += delta;
  }
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_close_button), heading_x, 30, heading_y, 0x92));
  return;
}
struct Ovl05NativeNationRow {
  uint8_t pad0[2];
  uint8_t tech_level;
  uint8_t flags;
  uint8_t pad4[3];
  int8_t base_braves;
  int8_t field_08;
};
/* @casm-mem addr=0x8D4E */
extern struct Ovl05NativeNationRow *ovl05_native_row;
/* Byte views of the near native-row pointer held in BX (row + 2 / row + 3). */
/* @casm-mem addr=0x0002 */
extern uint8_t native_tech_level_by_offset[];
/* @casm-mem addr=0x0003 */
extern uint8_t native_flags_by_offset[];
/* @casm-mem addr=0x9632 */
extern uint16_t tribe_title_ids[];
/* @casm-mem addr=0x9634 */
extern uint16_t tribe_singular_ids[];
/* @casm-mem addr=0x9636 */
extern uint16_t tribe_plural_ids[];
/* Indian Advisor: relations, villages, missions and braves. */
/* @casm-func addr=0x010A seg=0x0000 size=1294 cc=far-caller locals="int16_t tribe_nation, uint8_t text_buffer[80], int16_t attitude_tier, int16_t mission_total, int16_t idx, int16_t base_x, int16_t base_y, int16_t village_total, int16_t display_tier, int16_t sub_tier, int16_t tribe_slot, int16_t at_war, int16_t cur_x, int16_t braves_count, int16_t cur_y, uint8_t text_color" label=ovl_05_thunk_141A */
void render_indian_advisor(int16_t nation) {
  /* @casm save=di,si */
  int16_t tribe_nation;
  uint8_t text_buffer[80];
  int16_t attitude_tier, mission_total, idx, base_x, base_y, village_total, display_tier, sub_tier, tribe_slot, at_war, cur_x, braves_count, cur_y;
  uint8_t text_color;
  int16_t si_value;
  int16_t di_value;
  /* @casm loc=bx */ int16_t tribe_bx;
  uint8_t color_al;
  int16_t value;
  int16_t value2;
  /* @casm loc=cx */ uint8_t *row_text;
  call_report_background(REPORT_INDIAN);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_indian_title), 0, VGA_SCREEN_WIDTH, 5, 0x90));
  base_x = 10;
  base_y = 25;
  tribe_slot = 0;
  /* @casm pad=nop */ goto test_tribe;
load_tribe_color:
  tribe_bx = tribe_nation;
  color_al = ovl05_nation_colors[tribe_bx];
apply_tribe_color:
  text_color = color_al;
  if (tribe_bx == 10) {
    text_color = 12;
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, get_type_value_a_cached(tribe_bx));
  ovl_dispatch_55(text_buffer);
  if ((ovl05_native_row->flags & 0x80) != 0) {
    report_append_format(text_buffer, ovl05_str_tribe_defeated);
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), cur_x, (si_value = (value = /* @casm form=inc */ cur_y + 1)), 0));
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), (di_value = (value = /* @casm form=inc */ cur_x + 1)), cur_y, 0));
    (/* @casm form=shared-call order=rtl */ report_draw_text((uint8_t __far *)text_buffer, di_value, si_value, 0));
    /* @casm pad=nop */ goto draw_tribe_name;
  }
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), (si_value = (value = /* @casm form=inc */ cur_x + 1)), cur_y, 0));
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), cur_x, (di_value = (value = /* @casm form=inc */ cur_y + 1)), 0));
  (/* @casm form=shared-call order=rtl */ report_draw_text((uint8_t __far *)text_buffer, si_value, di_value, 0));
draw_tribe_name:
  cur_x = (int16_t)(/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, (uint8_t)(text_color)));
  {
    tribe_bx = (int16_t)(uintptr_t)ovl05_native_row;
    /* @casm branch=near */ if ((native_flags_by_offset[tribe_bx] & 0x80) != 0) goto advance_tribe_row;
    text_buffer[0] = 0;
    {
      tribe_bx = native_tech_level_by_offset[tribe_bx];
      value = tribe_bx;
      tribe_bx <<= 1;
      tribe_bx += value;
      tribe_bx <<= 1;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)tribe_title_ids + tribe_bx)));
    }
  }
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), (si_value = (value2 = /* @casm form=inc */ (cur_x = (value = -((report_buffer_pixel_width((uint8_t __far *)text_buffer) - 310)))) + 1)), cur_y, 0));
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), cur_x, (di_value = (value = /* @casm form=inc */ cur_y + 1)), 0));
  report_draw_text((uint8_t __far *)text_buffer, si_value, di_value, 0);
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, (uint8_t)(text_color)));
  value = base_x;
  value += 0x1e;
  cur_x = value;
  value = (uint8_t)ovl05_font_89e[0];
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  cur_y += value;
  /* @casm form=sub-zero */ value = 0;
  village_total = value;
  mission_total = value;
  idx = value;
  /* @casm pad=nop */ goto test_village_count;
count_village:
  {
    int16_t village_off = value * TRIBE_STRIDE;
    /* @casm loc=cl */ uint8_t owner = (uint8_t)tribe_nation;
    if (/* @casm form=dir-rm */ ovl05_village_owner_by_offset[village_off] != owner) goto next_village;
  }
  set_colony_by_route(value);
  /* @casm form=inc */ ++village_total;
  {
    uint8_t mission = ovl05_village_row_ptr[5] & NATION_INDEX_MASK;
    if (mission != (uint8_t)nation) goto next_village;
  }
  /* @casm form=inc */ ++mission_total;
next_village:
  /* @casm form=inc */ ++idx;
test_village_count:
  value = idx;
  if ((int16_t)tribe_count > value) goto count_village;
  braves_count = ovl05_native_row->base_braves;
  idx = 0;
  /* @casm pad=nop */ goto test_brave_count;
count_brave:
  {
    int16_t unit_off = value * UNIT_STRIDE;
    uint8_t owner = ovl05_unit_owner_by_offset[unit_off] & NATION_INDEX_MASK;
    if (owner != (uint8_t)tribe_nation) goto next_brave;
    if (ovl05_unit_type_by_offset[unit_off] == 20) goto add_brave;
    if (ovl05_unit_type_by_offset[unit_off] != 22) goto next_brave;
  }
add_brave:
  /* @casm form=inc */ ++braves_count;
next_brave:
  /* @casm form=inc */ ++idx;
test_brave_count:
  value = idx;
  if ((int16_t)unit_count > value) goto count_brave;
  value = 50;
  value = value * braves_count;
  braves_count = value;
  text_buffer[0] = 0;
  append_int_to_buf((uint8_t __far *)text_buffer, village_total);
  ovl_dispatch_50(text_buffer);
  if (village_total == 1) {
    {
      tribe_bx = (int16_t)(uintptr_t)ovl05_native_row;
      tribe_bx = native_tech_level_by_offset[tribe_bx];
      value = tribe_bx;
      tribe_bx <<= 1;
      tribe_bx += value;
      tribe_bx <<= 1;
      (/* @casm form=shared-call order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)tribe_singular_ids + tribe_bx)));
    }
    /* @casm pad=nop */ goto draw_village_count;
  }
  {
    tribe_bx = (int16_t)(uintptr_t)ovl05_native_row;
    tribe_bx = native_tech_level_by_offset[tribe_bx];
    value = tribe_bx;
    tribe_bx <<= 1;
    tribe_bx += value;
    tribe_bx <<= 1;
    (/* @casm form=shared-call order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)tribe_plural_ids + tribe_bx)));
  }
draw_village_count:
  report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, 0);
  cur_x += 56;
  if (mission_total == 0) goto draw_braves;
  text_buffer[0] = 0;
  append_int_to_buf((uint8_t __far *)text_buffer, mission_total);
  ovl_dispatch_50(text_buffer);
  if (mission_total == 1) {
    (/* @casm form=shared-call */ report_append_format(text_buffer, ovl05_str_mission_singular));
  } else {
    (/* @casm form=shared-call */ report_append_format(text_buffer, ovl05_str_mission_plural));
  }
  report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, 0);
draw_braves:
  cur_x += 56;
  if (braves_count != 0) {
    text_buffer[0] = 0;
    append_int_to_buf((uint8_t __far *)text_buffer, braves_count);
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_braves_label);
    report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, 0);
  }
  cur_x += 56;
  {
    struct Ovl05NativeNationRow *row = ovl05_native_row;
    if (row->field_08 == 0) goto advance_tribe_row;
    text_buffer[0] = 0;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, row->field_08));
  }
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_alarm_label);
  report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, 0);
advance_tribe_row:
  base_y += 21;
next_tribe:
  /* @casm form=inc */ ++tribe_slot;
test_tribe:
  /* @casm branch=near */ if (tribe_slot < 8) {
    colony_set_current(tribe_slot);
    value = current_colony_id_plus4;
    tribe_nation = value;
    if (((uint8_t)colony_flag_byte_get(nation, value) & 0x20) == 0) {
      if ((ovl05_native_row->flags & 0x80) == 0) goto next_tribe;
    }
    cur_x = base_x;
    cur_y = base_y;
    attitude_tier = get_percent_tier(get_2d_table_word(tribe_slot, nation));
    value = get_2d_table_word(tribe_slot, nation);
    {
      /* @casm loc=cx */ int16_t tier_base = attitude_tier * 25;
      value -= tier_base;
    }
    {
      /* @casm loc=cx */ int16_t divisor = 5;
      value = value / divisor;
    }
    sub_tier = value;
    if (attitude_tier > 0) {
      value = 4;
      value -= sub_tier;
      sub_tier = value;
    }
    sub_tier = clamp_value(value, 0, 4);
    display_tier = attitude_tier;
    at_war = 0;
    if (((uint8_t)colony_flag_byte_get(nation, tribe_nation) & 0x40) == 0) {
      at_war = 1;
      display_tier = 4;
    }
    if ((ovl05_native_row->flags & 0x80) != 0) {
      attitude_tier = 3;
    }
    report_draw_sprite_bd((attitude_tier + 114), /* @casm form=lea */ &screen_height, cur_x, cur_y, ovl05_sprite_table_offset, ovl05_sprite_table_segment);
    cur_x += 20;
    cur_y += 3;
    /* @casm branch=near */ if (tribe_nation < EUROPEAN_NATION_COUNT) goto load_tribe_color;
    tribe_bx = tribe_nation;
    color_al = ovl05_nation_colors[tribe_bx];
    goto apply_tribe_color;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}
/* Religious Advisor: immigration progress. */
/* @casm-func addr=0x0618 seg=0x0000 size=184 cc=far-caller locals="uint8_t text_buffer[40], int16_t bar_x, int16_t bar_y" label=ovl_05_thunk_140C */
void render_religious_advisor(int16_t nation) {
  uint8_t text_buffer[40];
  int16_t bar_x, bar_y;
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_RELIGIOUS);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_religious_title), 0, VGA_SCREEN_WIDTH, 5, 144));
  {
    struct Ovl05NationStats *population = ovl05_nation_stats;
    int16_t total = population->crosses_total;
    int16_t displayed = population->crosses_displayed;
    (/* @casm order=rtl */ report_scrollbar(total, displayed, 57, 1, 0, 0, 300, (bar_y = 25), (bar_x = 10)));
  }
  if ((ovl05_game_flags_hi & 32) != 0) {
    {
      struct Ovl05NationStats *population = ovl05_nation_stats;
      (/* @casm order=rtl */ format_report_population_counts(text_buffer, report_population_count_format, population->crosses_displayed, population->crosses_total));
    }
    report_draw_text(text_buffer, 10, 25, 15);
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}
/* @casm-mem addr=0x9652 */
extern uint8_t father_names_by_offset[];
/* @casm-mem addr=0x9410 */
extern uint8_t ovl05_nation_colonist_count[];
/* @casm-mem addr=0x53DA */
extern int16_t ovl05_ref_forces[4];
/* @casm-mem addr=0x53E2 */
extern int16_t ovl05_continental_forces[4];
/* @casm-stub addr=0x181F:0x0236 cc=far-callee reg-args=ax,dx,bx */
extern void report_scrollbar_style_first(int16_t style, int16_t total, int16_t displayed, int16_t flags, int16_t start, int16_t end, int16_t width, int16_t y, int16_t x);
/* @casm-stub addr=0x181F:0x0222 cc=far-caller reg-args=ax,dx,bx */
extern void append_report_display_entry(uint16_t entry_value, uint16_t incoming_dx, uint16_t incoming_bx);
/* Continental Congress: bell production and founding fathers. */
/* @casm-func addr=0x06D0 seg=0x0000 size=1646 cc=far-caller locals="uint8_t text_buffer[80], int16_t column_index, int16_t needed_bells, int16_t base_x, int16_t ref_total, int16_t base_y, int16_t continental_total, int16_t father_count, uint8_t reserved_60[2], int16_t category_index, int16_t rebel_count, int16_t shown_bells, int16_t cur_x, int16_t cur_y, int16_t tory_count, int16_t total_pop" label=ovl_05_thunk_13FE */
void render_continental_congress(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t column_index, needed_bells, base_x, ref_total, base_y, continental_total, father_count;
  uint8_t reserved_60[2];
  int16_t category_index, rebel_count, shown_bells, cur_x, cur_y, tory_count, total_pop;
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_CONGRESS);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_congress_title), 0, VGA_SCREEN_WIDTH, 5, 144));
  base_x = 4;
  base_y = 25;
  text_buffer[0] = 0;
  if ((ovl05_game_flags_lo & 1) == 0) {
    report_append_format(text_buffer, ovl05_str_currently_electing);
    ovl_dispatch_55(text_buffer);
    {
      struct Ovl05NationStats *stats = ovl05_nation_stats;
      /* @casm branch=near */ if (stats->current_father < 0) goto calculate_required_bells;
    }
    ovl_dispatch_5E(text_buffer);
    {
      struct Ovl05NationStats *stats = ovl05_nation_stats;
      /* @casm loc=bx form=shift-add */ int16_t father_off = stats->current_father * 6;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(father_names_by_offset + father_off)));
    }
    (/* @casm form=shared-call */ ovl_dispatch_60(text_buffer));
    /* @casm pad=nop3 */ goto calculate_required_bells;
  }
  if ((ovl05_game_flags_lo & 2) != 0) goto calculate_required_bells;
  report_append_format(text_buffer, get_type_value_b_cached(ovl05_congress_nation));
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_rebellion_header);
  (/* @casm form=shared-call */ ovl_dispatch_55(text_buffer));
calculate_required_bells:
  needed_bells = (int16_t)ovl_06_thunk_1F66__far_191F_0F66(nation);
  if ((ovl05_game_flags_lo & 2) != 0) {
    {
      struct Ovl05NationStats *stats = ovl05_nation_stats;
      int16_t needed = stats->liberty_bells;
      if (needed < needed_bells) {
        needed = needed_bells;
      }
      needed_bells = needed;
    }
  }
  {
    struct Ovl05NationStats *stats = ovl05_nation_stats;
    int16_t shown = stats->liberty_bells;
    if (shown > needed_bells) {
      shown = needed_bells;
    }
    shown_bells = shown;
  }
  if ((ovl05_game_flags_hi & 32) != 0) {
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_5E(text_buffer);
    (/* @casm order=rtl */ append_int_to_buf(text_buffer, needed_bells - shown_bells));
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_of_2dee);
    ovl_dispatch_50(text_buffer);
    append_int_to_buf(text_buffer, needed_bells);
    ovl_dispatch_60(text_buffer);
  }
  report_draw_text(text_buffer, base_x, base_y, 0x92);
  {
    int16_t bar_y;
    (/* @casm order=rtl */ report_scrollbar_style_first(63, needed_bells, shown_bells, 1, 0, 0, 300, (bar_y = (base_y += (/* @casm form=inc */ (uint8_t)/* @casm seg=es */ ovl05_font_89e[0] + 2))), base_x));
  }
  {
    int16_t y = base_y;
    y += ovl05_sprite_table->bell_height;
    /* @casm form=inc */ ++y;
    /* @casm form=inc */ ++y;
    base_y = y;
  }
  {
    int16_t idx = nation;
    uint8_t count = ovl05_nation_colonist_count[idx];
    count -= 1;
    {
      /* @casm loc=cl */ uint8_t mask = (uint8_t)(-(count >= 255));
      mask = ~mask;
      count &= mask;
    }
    count += 1;
    {
      int16_t widened = count;
      total_pop = widened;
      {
        /* @casm loc=cx */ int16_t saved = widened;
        int16_t share = saved;
        int16_t part = (int16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide((int32_t)widened * ovl05_rebel_pct_global, 100L));
        rebel_count = part;
        share -= part;
        tory_count = share;
      }
    }
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, display_lookup_b_primary);
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_sentiment_label);
  ovl_dispatch_55(text_buffer);
  append_int_to_buf(text_buffer, ovl05_rebel_pct_global);
  ovl_dispatch_5C(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, display_lookup_b_secondary);
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_sentiment_label);
  ovl_dispatch_55(text_buffer);
  {
    int16_t remain = 100;
    remain -= ovl05_rebel_pct_global;
    append_int_to_buf(text_buffer, remain);
  }
  ovl_dispatch_5C(text_buffer);
  {
    int16_t text_y;
    /* @casm loc=cx */ uint8_t *buf;
    (/* @casm order=rtl */ report_draw_text((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(buf = text_buffer)), base_x, (text_y = (base_y += 12)), 0x92));
  }
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    line_height += base_y;
    /* @casm form=inc */ ++line_height;
    /* @casm form=inc */ ++line_height;
    base_y = line_height;
  }
  clear_pen_color();
  (/* @casm form=sub-zero */ append_report_display_entry(124, rebel_count, 0));
  (/* @casm form=sub-zero */ append_report_display_entry(125, tory_count, 0));
  render_scrollbar_list(base_x, base_y, 300, 4);
  {
    int16_t gap = ovl05_sprite_table->rebel_icon_height;
    gap += 14;
    base_y += gap;
  }
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    continental_total = zero;
    ref_total = zero;
    category_index = zero;
  }
  /* @casm pad=nop */ goto test_army_count;
sum_army_counts:
  ref_total += ovl05_ref_forces[category_index];
  continental_total += ovl05_continental_forces[category_index];
  /* @casm form=inc */ ++category_index;
test_army_count:
  if (category_index < 4) { goto sum_army_counts; }
  /* @casm branch=near */ if (ref_total != 0) {
    text_buffer[0] = 0;
    report_append_format(text_buffer, get_type_value_b(nation));
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_ref_title);
    ovl_dispatch_55(text_buffer);
    report_draw_text(text_buffer, base_x, base_y, 0x92);
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      /* @casm form=inc */ ++line_height;
      /* @casm form=inc */ ++line_height;
      base_y += line_height;
    }
    clear_pen_color();
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_ref_regular, ovl05_ref_forces[0], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_ref_cavalry, ovl05_ref_forces[1], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_artillery, ovl05_ref_forces[3], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_man_o_war, ovl05_ref_forces[2], 0));
    ovl05_scrollbar_flag_0070 = 1;
    render_scrollbar_list(base_x, base_y, 300, 4);
    ovl05_scrollbar_flag_0070 = 0;
    {
      int16_t gap = ovl05_sprite_table->rebel_icon_height;
      gap += 14;
      base_y += gap;
    }
  }
  /* @casm branch=near */ if (continental_total != 0) {
    text_buffer[0] = 0;
    report_append_format(text_buffer, get_type_value_b_cached(ovl05_congress_nation));
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_continental_title);
    ovl_dispatch_55(text_buffer);
    report_draw_text(text_buffer, base_x, base_y, 0x92);
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      /* @casm form=inc */ ++line_height;
      /* @casm form=inc */ ++line_height;
      base_y += line_height;
    }
    clear_pen_color();
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_cont_army, ovl05_continental_forces[0], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_cont_cavalry, ovl05_continental_forces[1], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_artillery, ovl05_continental_forces[3], 0));
    (/* @casm form=sub-zero */ append_report_display_entry((uint8_t)ovl05_sprite_man_o_war, ovl05_continental_forces[2], 0));
    ovl05_scrollbar_flag_0070 = 1;
    render_scrollbar_list(base_x, base_y, 300, 4);
    ovl05_scrollbar_flag_0070 = 0;
    {
      int16_t gap = ovl05_sprite_table->rebel_icon_height;
      gap += 14;
      base_y += gap;
    }
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_fathers_title);
  ovl_dispatch_55(text_buffer);
  report_draw_text(text_buffer, base_x, base_y, 0x92);
  cur_x = base_x;
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    /* @casm form=inc */ ++line_height;
    base_y += line_height;
  }
  cur_y = base_y;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    column_index = zero;
    father_count = zero;
    category_index = zero;
  }
  goto test_father;
draw_father:
  if (/* @casm form=or */ get_nation_bit_flag(nation, category_index) == 0) goto next_father;
  text_buffer[0] = 0;
  {
    /* @casm form=shift-add */ int16_t father_off = category_index * 6;
    (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(father_names_by_offset + father_off)));
  }
  report_draw_text(text_buffer, cur_x, cur_y, 97);
  cur_x += 78;
  /* @casm form=inc */ ++column_index;
  if (column_index < 4) goto next_father;
  column_index = 0;
  /* @casm form=inc */ ++father_count;
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  cur_x = base_x;
next_father:
  /* @casm form=inc */ ++category_index;
test_father:
  if (category_index < 25) goto draw_father;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  if (ovl05_input_cancel_flag != 0) goto done;
  if (ovl05_congress_skip_flag != 0) goto done;
  ovl_06_thunk_1F74__far_191F_0F74(nation, -1);
done:
  return;
}
/* Labor Advisor drill-down for a single profession. */
/* @casm-func addr=0x0D3E seg=0x0000 size=921 cc=far-caller locals="int16_t colony_worker_count, uint8_t text_buffer[80], int16_t column_index, int16_t worker_index, int16_t profession, int16_t wanted_profession, int16_t base_x, int16_t outside_count, int16_t base_y, int16_t row_index, int16_t saved_colony_index, int16_t other_count, int16_t cur_x, int16_t cur_y, int16_t saved_unit_index, int16_t colony_units[48], int16_t found_colony" label=ovl_05_thunk_1F3C */
void render_profession_detail(int16_t nation, int16_t unit_type, int16_t total_count) {
  int16_t colony_worker_count;
  uint8_t text_buffer[80];
  int16_t column_index, worker_index, profession, wanted_profession, base_x, outside_count, base_y, row_index, saved_colony_index, other_count, cur_x, cur_y, saved_unit_index;
  int16_t colony_units[48];
  int16_t found_colony;
  int16_t colony_index;
  (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)(uintptr_t)colony_units, other_count = outside_count = colony_worker_count = 0, 0x60));
  {
    int16_t wanted = unit_type;
    wanted_profession = wanted;
    if (wanted != 0x13) goto start_colony_scan;
  }
  wanted_profession = 28;
start_colony_scan:
  saved_colony_index = 0;
  /* @casm pad=nop */ goto test_colony;
next_worker:
  /* @casm form=inc */ ++worker_index;
test_worker:
  {
    struct ReportColony *colony = report_colony;
    if ((int16_t)colony->population <= worker_index) goto next_colony;
  }
  if ((profession = get_player_field_40(worker_index)) != wanted_profession) goto next_worker;
  /* @casm form=inc */ ++other_count;
  {
    /* @casm loc=si */ int16_t si_index = saved_colony_index;
    /* @casm form=inc */ ++colony_units[si_index];
  }
  /* @casm pad=nop */ goto next_worker;
next_colony:
  /* @casm form=inc */ ++saved_colony_index;
test_colony:
  {
    colony_index = saved_colony_index;
    if ((int16_t)colony_count <= colony_index) goto start_unit_scan;
    select_colony(colony_index);
  }
  {
    uint8_t owner = (uint8_t)nation;
    struct ReportColony *colony = report_colony;
    if (/* @casm form=dir-rm */ colony->owner != owner) goto next_colony;
  }
  worker_index = 0;
  goto test_worker;
start_unit_scan:
  saved_unit_index = 0;
  /* @casm pad=nop */ goto test_unit;
scan_colony:
  {
    int16_t unit_offset = saved_unit_index * UNIT_STRIDE;
    int16_t found = find_colony_at_coords_validated(ovl05_unit_x_by_offset[(uint16_t)unit_offset], ovl05_unit_y_by_offset[(uint16_t)unit_offset]);
    found_colony = found;
    if (/* @casm form=or */ found < 0) goto count_outside_worker;
    /* @casm form=inc */ ++other_count;
    {
      int16_t si_index = found;
      /* @casm form=inc */ ++colony_units[si_index];
    }
  }
  /* @casm pad=nop */ goto next_unit;
count_outside_worker:
  /* @casm form=inc */ ++outside_count;
next_unit:
  /* @casm form=inc */ ++saved_unit_index;
test_unit:
  {
    int16_t unit_index = saved_unit_index;
    if ((int16_t)unit_count <= unit_index) goto draw_detail_header;
    {
      int16_t unit_offset = unit_index * UNIT_STRIDE;
      uint8_t owner = ovl05_unit_owner_by_offset[(uint16_t)unit_offset] & NATION_INDEX_MASK;
      if (owner != (uint8_t)nation) goto next_unit;
    }
  }
  if (/* @casm form=or */ colony_owner_is_alive(saved_unit_index) == 0) goto next_unit;
  {
    int16_t unit_offset = saved_unit_index * UNIT_STRIDE;
    int16_t kind = (int8_t)unit_field_15[(uint16_t)unit_offset];
    profession = kind;
    if (kind != wanted_profession) goto next_unit;
  }
  {
    int16_t unit_offset = saved_unit_index * UNIT_STRIDE;
    /* @casm branch=near */ if (/* @casm form=or */ check_bounds_2d(ovl05_unit_x_by_offset[(uint16_t)unit_offset], ovl05_unit_y_by_offset[(uint16_t)unit_offset]) != 0) goto scan_colony;
  }
  /* @casm form=inc */ ++colony_worker_count;
  /* @casm pad=nop */ goto next_unit;
draw_detail_header:
  call_report_background(REPORT_LABOR);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_labor_title), 0, VGA_SCREEN_WIDTH, 5, 0x90));
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    line_height += 6;
    base_y = line_height;
  }
  text_buffer[0] = 0;
  ovl_dispatch_5E(text_buffer);
  {
    int16_t type_name_off;
    {
      int16_t type_off = unit_type << 3;
      type_name_off = type_off;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(profession_names_by_offset + type_off)));
    }
    ovl_dispatch_60(text_buffer);
    report_draw_centered_text(text_buffer, 0, VGA_SCREEN_WIDTH, base_y, 0x91);
    render_unit_parts_y_first(sprite_index_with_staged_flags(unit_type, 3), 2, 24);
    text_buffer[0] = 0;
    (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(profession_names_by_offset + type_name_off)));
  }
  ovl_dispatch_55(text_buffer);
  append_int_to_buf(text_buffer, total_count);
  report_draw_text(text_buffer, 14, 30, 0x92);
  base_x = 0xa0;
  {
    int16_t top = 25;
    base_y = top;
    cur_y = top;
  }
  saved_colony_index = 0;
  goto test_summary_row;
format_colony_workers:
  (/* @casm form=shared-call */ append_int_to_buf(text_buffer, colony_worker_count));
draw_summary_count:
  report_draw_text(text_buffer, cur_x, cur_y, 0x92);
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  /* @casm form=inc */ ++saved_colony_index;
test_summary_row:
  if (saved_colony_index >= 3) goto start_colony_list;
  text_buffer[0] = 0;
  (/* @casm order=rtl */ report_append_format(text_buffer, ovl05_labor_summary_ids[saved_colony_index]));
  ovl_dispatch_55(text_buffer);
  report_draw_text(text_buffer, base_x, cur_y, 0x92);
  {
    int16_t column = base_x;
    column += 0x5f;
    cur_x = column;
  }
  text_buffer[0] = 0;
  {
    int16_t row = saved_colony_index;
    /* @casm branch=near */ if (/* @casm form=or */ row == 0) goto format_colony_workers;
    /* @casm form=dec */ --row;
    if (row == 0) goto row_one;
    /* @casm form=dec */ --row;
    if (row == 0) goto row_two;
  }
  /* @casm pad=nop */ goto draw_summary_count;
row_one:
  (/* @casm form=shared-call */ append_int_to_buf(text_buffer, outside_count));
  goto draw_summary_count;
row_two:
  (/* @casm form=shared-call */ append_int_to_buf(text_buffer, other_count));
  goto draw_summary_count;
start_colony_list:
  {
    int16_t left = 2;
    base_x = left;
    cur_x = left;
  }
  base_y += 40;
  cur_y = base_y;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    column_index = zero;
    row_index = zero;
    saved_colony_index = zero;
  }
  /* @casm pad=nop */ goto test_list_colony;
draw_colony_detail:
  select_colony(colony_index);
  {
    /* @casm loc=si */ int16_t si_index = saved_colony_index;
    if (colony_units[si_index] == 0) goto next_list_colony;
  }
  crt_strcpy(text_buffer, (/* @casm form=inc */ ((uint8_t *)report_colony) + 2));
  ovl_dispatch_55(text_buffer);
  {
    /* @casm loc=si */ int16_t si_index = saved_colony_index;
    (/* @casm order=rtl */ append_int_to_buf(text_buffer, colony_units[si_index]));
  }
  report_draw_text(text_buffer, cur_x, cur_y, 0x61);
  cur_x += 0x69;
  /* @casm form=inc */ ++column_index;
  if (column_index < 3) goto next_list_colony;
  column_index = 0;
  cur_y += 9;
  cur_x = base_x;
  /* @casm form=inc */ ++row_index;
  if (row_index == 10) goto close_detail;
next_list_colony:
  /* @casm form=inc */ ++saved_colony_index;
test_list_colony:
  colony_index = saved_colony_index;
  /* @casm branch=near */ if ((int16_t)colony_count > colony_index) goto draw_colony_detail;
close_detail:
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-stub addr=0x181F:0x024A cc=far-callee reg-args=ax,bx,dx */
extern void render_unit_parts_staged_flags(int16_t sprite_index, int16_t tile_sprite, int16_t y_offset);
/* @casm-mem addr=0x089E */
extern uint16_t ovl05_font_89e_offset;
/* @casm-mem addr=0x08A0 */
extern uint16_t ovl05_font_89e_segment;
/* @casm-stub addr=0x2B0E seg=0x0000 cc=far-caller */
extern void call_profession_detail(int16_t nation, int16_t unit_type, int16_t unit_count);
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t report_text_width(int16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x181F:0x03CA cc=far-caller */
extern int16_t report_mouse_in_rect(int16_t x, int16_t y, int16_t w, int16_t h);
/* Interactive Labor Advisor overview. */
/* @casm-func addr=0x10D8 seg=0x0000 size=864 cc=far-caller locals="int16_t type_x[29], uint8_t text_buffer[80], int16_t type_counts[29], int16_t type_y[29], int16_t input_event, int16_t column_index, int16_t worker_index, int16_t base_x, int16_t base_y, int16_t section_index, int16_t count_column_x, int16_t profession_index, int16_t count_y, int16_t column_width, int16_t profession_offset, int16_t row_height, int16_t cur_x, int16_t unit_index, int16_t cur_y, int16_t sprite_index, int16_t text_row_y" label=ovl_05_thunk_13F0 */
void render_labor_advisor(int16_t nation) {
  /* @casm save=di,si */
  int16_t type_x[29];
  uint8_t text_buffer[80];
  int16_t type_counts[29];
  int16_t type_y[29];
  int16_t input_event, column_index, worker_index, base_x, base_y, section_index, count_column_x, profession_index;
  int16_t count_y, column_width, profession_offset, row_height, cur_x, unit_index, cur_y, sprite_index, text_row_y;
  int16_t column_x;
  int16_t type_off;
  int16_t value;
restart:
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_LABOR);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_labor_title), 0, VGA_SCREEN_WIDTH, 5, 144));
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_labor_subtitle), 0, VGA_SCREEN_WIDTH, ((uint8_t)ovl05_font_89e[0] + 6), 145));
  base_x = 2;
  base_y = 25;
  crt_memset_and_labs((uint8_t *)(uintptr_t)type_counts, 0, 58);
  profession_index = 0;
  do {
    type_off = profession_index;
    type_off <<= 1;
    *(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_x + type_off) = VGA_SCREEN_WIDTH;
    *(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_y + type_off) = 0xc8;
    /* @casm form=inc */ ++profession_index;
  } while (profession_index < 29);
  profession_index = 0;
  goto test_colony;
next_worker:
  /* @casm form=inc */ ++worker_index;
test_worker:
  {
    struct ReportColony *colony = report_colony;
    if ((int16_t)colony->population <= worker_index) goto next_colony;
  }
  type_off = get_player_field_40(worker_index);
  profession_offset = type_off;
  type_off <<= 1;
  /* @casm form=inc */ ++*(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_counts + type_off);
  goto next_worker;
next_colony:
  /* @casm form=inc */ ++profession_index;
test_colony:
  value = profession_index;
  if ((int16_t)colony_count > value) {
    select_colony(value);
    {
      uint8_t owner = (uint8_t)nation;
      struct ReportColony *colony = report_colony;
      if (/* @casm form=dir-rm */ colony->owner != owner) goto next_colony;
    }
    worker_index = 0;
    /* @casm pad=nop */ goto test_worker;
  }
  unit_index = 0;
  goto test_unit;
scan_unit:
  {
    int16_t unit_offset = unit_index * UNIT_STRIDE;
    uint8_t owner = ovl05_unit_owner_by_offset[(uint16_t)unit_offset] & NATION_INDEX_MASK;
    if (owner != (uint8_t)nation) goto next_unit;
  }
  if (/* @casm form=or */ colony_owner_is_alive(unit_index) == 0) goto next_unit;
  {
    int16_t unit_offset = unit_index * UNIT_STRIDE;
    value = (int8_t)unit_field_15[(uint16_t)unit_offset];
    type_off = value;
    type_off <<= 1;
    /* @casm form=inc */ ++*(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_counts + type_off);
  }
next_unit:
  /* @casm form=inc */ ++unit_index;
test_unit:
  value = (int16_t)unit_count;
  if (unit_index < value) goto scan_unit;
  value = type_counts[28];
  type_counts[19] += value;
  cur_y = base_y;
  cur_x = base_x;
  column_width = 105;
  row_height = 18;
  /* @casm form=sub-zero */ value = 0;
  column_index = value;
  section_index = value;
  profession_index = value;
  goto test_profession;
draw_profession:
  value = profession_index;
  unit_index = value;
  /* @casm branch=near */ if (value == 0x13) goto next_profession;
  /* @casm branch=near */ if (value == 0x17) goto next_profession;
  /* @casm branch=near */ if (value == 0x12) goto next_profession;
  if (value == 0x1c) {
    unit_index = 19;
  }
  value = cur_y;
  type_off = unit_index;
  type_off <<= 1;
  *(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_y + type_off) = value;
  {
    int16_t sprite = sprite_index_with_staged_flags(unit_index, 3);
    /* @casm form=dec */ int16_t tile = cur_y - 1;
    int16_t x = cur_x;
    *(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_x + type_off) = x;
    column_x = x;
    render_unit_parts_staged_flags(sprite, tile, x);
  }
  text_buffer[0] = 0;
  {
    int16_t type_name_off = unit_index << 3;
    (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(profession_names_by_offset + type_name_off)));
  }
  value = (/* @casm form=sub-zero */ report_text_width(0, (uint8_t far *)text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment));
  /* @casm form=dec */ --value;
  sprite_index = value;
  {
    /* @casm loc=cx */ int16_t text_x;
    /* @casm loc=cx */ uint8_t *row_text;
    (/* @casm order=rtl stage=after-push */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), (/* @casm form=lea */ (text_x = column_x + 12)), (text_row_y = (value = (/* @casm form=inc */ cur_y + 1))), 0x92));
  }
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    line_height += text_row_y;
    /* @casm form=inc */ ++line_height;
    count_y = line_height;
  }
  text_buffer[0] = 0;
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, *(int16_t *)(uintptr_t)((uint8_t *)(uintptr_t)type_counts + type_off)));
  {
    /* @casm form=lea */ int16_t count_x = column_x + 39;
    count_column_x = count_x;
    report_draw_text((uint8_t __far *)text_buffer, count_x, count_y, 0x61);
  }
  value = row_height;
  cur_y += value;
  {
    int16_t limit = -(int16_t)((uint16_t)section_index < 1);
    /* @casm form=inc */ ++limit;
    limit += 8;
    /* @casm form=inc */ ++column_index;
    if (limit > column_index) goto next_profession;
  }
  if (section_index >= 2) goto next_profession;
  column_index = 0;
  /* @casm form=inc */ ++section_index;
  value = base_y;
  cur_y = value;
  column_x += column_width;
  cur_x = column_x;
next_profession:
  /* @casm form=inc */ ++profession_index;
test_profession:
  /* @casm branch=near */ if (profession_index < 29) goto draw_profession;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  if (/* @casm form=or */ (input_event = wait_for_input_event()) != 0) goto done;
  unit_index = -1;
  if (mouse_x >= 0x11e) {
    if (mouse_y >= 0xb8) goto open_clicked_profession;
  }
  profession_index = 0;
  do {
    if (/* @casm form=or */ (/* @casm order=rtl */ report_mouse_in_rect(type_x[profession_index], type_y[profession_index], column_width, row_height)) != 0) {
      unit_index = profession_index;
    }
    /* @casm form=inc */ ++profession_index;
  } while (profession_index < 29);
open_clicked_profession:
  if (unit_index < 0) goto done;
  (/* @casm order=rtl */ call_profession_detail(nation, unit_index, type_counts[unit_index]));
  /* @casm pad=nop2 */ goto restart;
done:
  return;
}
/* Draw stockpile commodity icons and the report grid. */
/* @casm-func addr=0x1438 seg=0x0000 size=280 cc=far-caller locals="int16_t column_x, int16_t header_y, int16_t grid_index" label=ovl_05_thunk_1EF6 */
void draw_trade_stock_background(int16_t nation) {
  int16_t column_x, header_y, grid_index;
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_TRADE);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_title), 0, VGA_SCREEN_WIDTH, 5, 144));
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_stock_subtitle), 0, VGA_SCREEN_WIDTH, ((uint8_t)ovl05_font_89e[0] + 6), 145));
  column_x = 90;
  header_y = 25;
  draw_vline_clipped(87, 25, 178, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
  grid_index = 0;
  do {
    report_draw_sprite_bd((grid_index + 23), /* @casm form=lea */ &screen_height, column_x, (/* @casm form=inc */ header_y + 2), ovl05_sprite_table_offset, ovl05_sprite_table_segment);
    draw_vline_clipped(((column_x += 14) - 3), 25, 178, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
    /* @casm form=inc */ ++grid_index;
  } while (grid_index < 16);
  grid_index = 0;
  do {
    {
      int16_t row_y = grid_index;
      row_y <<= 3;
      row_y += 42;
      draw_hline_clipped(2, 0x137, row_y, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
    }
    /* @casm form=inc */ ++grid_index;
  } while (grid_index < 18);
  return;
}
/* Trade Advisor: colony stockpiles. */
/* @casm-func addr=0x1550 seg=0x0000 size=447 cc=far-caller locals="uint8_t text_buffer[80], int16_t finished, int16_t stock_count, int16_t base_x, int16_t row_y, int16_t cur_x, int16_t saved_colony_index, uint8_t reserved_5e[2], int16_t commodity_index, int16_t column_x, int16_t row_index, int16_t text_color" label=ovl_05_thunk_1F2E */
void render_trade_stock_report(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t finished, stock_count, base_x, row_y, cur_x, saved_colony_index;
  uint8_t reserved_5e[2];
  int16_t commodity_index, column_x, row_index, text_color;
  int16_t colony_index;
  call_trade_stock_background(nation);
  base_x = 2;
  row_y = 42;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    finished = zero;
    row_index = zero;
    saved_colony_index = zero;
  }
  /* @casm pad=nop */ goto test_stock_colony;
draw_colony_stock:
  select_colony(colony_index);
  {
    uint8_t owner = (uint8_t)nation;
    struct ReportColony *colony = report_colony;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ colony->owner != owner) goto next_stock_colony;
    (/* @casm order=rtl */ report_draw_text((uint8_t far *)(/* @casm form=inc */ colony->name), base_x, (/* @casm form=inc */ row_y + 2), 0x92));
  }
  column_x = 85;
  commodity_index = 0;
draw_commodity_stock:
  {
    int16_t stock_off = commodity_index;
    stock_off <<= 1;
    {
      struct ReportColony *colony = report_colony;
      int16_t stock;
      (/* @casm order=rtl */ crt_format_word_into_buffer(stock_count = stock = ((struct ReportColony *)((uint8_t *)(uintptr_t)colony + stock_off))->stock[0], text_buffer, 10));
    }
  }
  text_color = 0;
  if (stock_count != 0) {
    text_color = 97;
  }
  if (stock_count >= 100) {
    text_color = 0x92;
  }
  {
    int16_t text_x = column_x;
    cur_x = text_x;
    if (stock_count >= 0x3e8) goto align_short_stock;
    text_x += 4;
    cur_x = text_x;
  }
align_short_stock:
  if (stock_count < 100) {
    cur_x += 4;
  }
  if (stock_count < 10) {
    cur_x += 4;
  }
  if (stock_count >= 0x3e8) {
    {
      int16_t stock = stock_count;
      /* @casm loc=cx */ int16_t divisor = 0x3e8;
      (/* @casm order=rtl */ crt_format_word_into_buffer(stock / divisor, text_buffer, 10));
    }
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_thousands_suffix);
    text_color = 14;
    cur_x += 4;
  }
  (/* @casm order=rtl */ report_draw_text((uint8_t far *)text_buffer, cur_x, (/* @casm form=inc */ row_y + 2), text_color));
  column_x += 14;
  /* @casm form=inc */ ++commodity_index;
  /* @casm branch=near */ if (commodity_index < 16) goto draw_commodity_stock;
  row_y += 8;
  /* @casm form=inc */ ++row_index;
  if (row_index < 17) goto next_stock_colony;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  call_trade_stock_background(nation);
  base_x = 2;
  row_y = 42;
  row_index = 0;
  finished = 1;
next_stock_colony:
  /* @casm form=inc */ ++saved_colony_index;
test_stock_colony:
  colony_index = saved_colony_index;
  /* @casm branch=near */ if ((int16_t)colony_count > colony_index) goto draw_colony_stock;
  if (row_index == 0) {
    if (finished != 0) goto finish_stock_report;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
finish_stock_report:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-mem addr=0x8884 */
extern int32_t trade_gold_by_nation[];
/* @casm-mem addr=0x88C4 */
extern int32_t trade_tons_by_nation[];
/* @casm-mem addr=0x97C0 */
extern uint16_t ovl05_cargo_name_ids[];
/* @casm-stub addr=0x0D1D:0x0F92 cc=far-callee */
extern void report_divide_amount(int32_t *dst, int32_t divisor);
/* @casm-stub addr=0x181F:0x01D2 cc=far-caller */
extern void report_append_signed_amount(uint8_t far *text, int32_t value);
/* @casm-stub addr=0x181F:0x00D8 cc=far-caller */
extern void report_append_treasury(uint8_t far *text, int32_t value);
/* Trade Advisor: commodity prices and trade totals. */
/* @casm-func addr=0x1710 seg=0x0000 size=1155 cc=far-caller locals="int32_t amount, uint8_t text_buffer[80], uint8_t reserved_56[2], int16_t base_x, int16_t row_y, uint8_t suffix_buffer[40], int16_t commodity_index, int16_t column_x, int16_t header_y, int16_t text_color, int16_t text_width" label=ovl_05_thunk_13E2 */
void render_trade_prices_report(int16_t nation) {
  int32_t amount;
  uint8_t text_buffer[80];
  uint8_t reserved_56[2];
  int16_t base_x, row_y;
  uint8_t suffix_buffer[40];
  int16_t commodity_index, column_x, header_y, text_color, text_width;
  int16_t text_y;
  int16_t y_value;
  int16_t y2;
  /* @casm loc=cx */ int16_t col;
  /* @casm loc=cx */ int16_t col2;
  /* @casm loc=cx */ int16_t col3;
  /* @casm loc=bx */ int16_t record;
  int32_t loaded;
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_TRADE);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_title), 0, VGA_SCREEN_WIDTH, 5, 0x90));
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_prices_subtitle), 0, VGA_SCREEN_WIDTH, ((uint8_t)ovl05_font_89e[0] + 6), 0x91));
  draw_vline_clipped(67, 25, 161, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_trade_col_tons);
  (/* @casm order=rtl */ report_draw_text(text_buffer, 76, (header_y = row_y = 25), 0x92));
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_trade_col_gold);
  (/* @casm order=rtl */ report_draw_text(text_buffer, -((text_width = (y_value = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ report_text_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment)) - 1))) - 0x90), 25, 0x92));
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_trade_col_buy);
  (/* @casm order=rtl */ report_draw_text(text_buffer, (base_x = 0xaa), 25, 0x92));
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_trade_col_sell);
  (/* @casm order=rtl */ report_draw_text(text_buffer, (column_x = 0xdc), 25, 0x92));
  commodity_index = 0;
  do {
    (/* @casm order=rtl */ draw_hline_clipped(2, 0x138, (record = commodity_index << 3) + 33, 119, screen_height, screen_width, report_surface_offset, report_surface_segment));
    /* @casm form=inc */ ++commodity_index;
  } while (commodity_index < 17);
  base_x = 2;
  row_y = 33;
  commodity_index = 0;
  goto test_commodity;
normalize_tonnage:
  amount = -amount;
  text_color = 4;
format_tonnage:
  suffix_buffer[0] = 0;
  if (amount < 10000) goto draw_tonnage;
  (/* @casm order=rtl */ report_divide_amount(&amount, 1000));
  report_append_format(suffix_buffer, ovl05_str_thousands_suffix);
draw_tonnage:
  text_buffer[0] = 0;
  report_append_signed_amount(text_buffer, amount);
  crt_strcat(text_buffer, suffix_buffer);
  text_color += 8;
  (/* @casm order=rtl */ report_draw_text(text_buffer, ((-((text_width = (y_value = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ report_text_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment)) - 1))) - column_x)) + 0x15), (/* @casm form=inc */ row_y + 2), text_color));
  record = nation * 0x4f;
  record += commodity_index;
  loaded = trade_gold_by_nation[record];
  amount = loaded;
  if (/* @casm form=or */ (int16_t)(loaded >> 16) >= 0) {
    text_color = 2;
    /* @casm pad=nop */ goto format_gold;
  }
  text_color = 4;
  amount = -amount;
format_gold:
  suffix_buffer[0] = 0;
  if (amount < 10000) goto draw_gold;
  (/* @casm order=rtl */ report_divide_amount(&amount, 1000));
  report_append_format(suffix_buffer, ovl05_str_thousands_suffix);
draw_gold:
  text_buffer[0] = 0;
  report_append_signed_amount(text_buffer, amount);
  crt_strcat(text_buffer, suffix_buffer);
  crt_strcat(text_buffer, &ovl05_currency_suffix);
  text_color += 8;
  (/* @casm order=rtl */ report_draw_text(text_buffer, ((-((text_width = (y_value = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ report_text_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment)) - 1))) - column_x)) + 0x4a), (text_y = (y2 = /* @casm form=inc */ row_y + 2)), text_color));
  text_buffer[0] = 0;
  loaded = (int32_t)ovl_04_thunk_19EA__far_191F_09EA(commodity_index);
  report_append_treasury(text_buffer, loaded);
  (/* @casm order=rtl */ report_draw_text(text_buffer, (col2 = (col = (column_x += 100) - (text_width = (y_value = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ report_text_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment)) - 1)))) + 29), text_y, (text_color = 97)));
  text_buffer[0] = 0;
  loaded = (int32_t)ovl_04_thunk_1C3E__far_191F_0C3E(commodity_index);
  report_append_treasury(text_buffer, loaded);
  (/* @casm order=rtl */ report_draw_text(text_buffer, (col3 = (col2 = (column_x = (col = column_x + 50)) - (text_width = (y_value = /* @casm form=dec */ ((/* @casm order=rtl form=sub-zero */ report_text_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment)) - 1)))) + 30), text_y, 97));
  row_y += 8;
  /* @casm form=inc */ ++commodity_index;
test_commodity:
  if (commodity_index < 16) {
    text_buffer[0] = 0;
    (/* @casm order=rtl */ report_append_format(text_buffer, ovl05_cargo_name_ids[commodity_index]));
    (/* @casm order=rtl */ report_draw_text(text_buffer, base_x, (/* @casm form=inc */ row_y + 2), 0x92));
    column_x = 70;
    record = nation * 0x4f;
    record += commodity_index;
    loaded = trade_tons_by_nation[record];
    amount = loaded;
    /* @casm branch=near */ if (/* @casm form=or */ (int16_t)(loaded >> 16) < 0) goto normalize_tonnage;
    text_color = 2;
    goto format_tonnage;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  call_trade_stock_report(nation);
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Draw the rebel sentiment report background. */
/* @casm-func addr=0x1B94 seg=0x0000 size=87 cc=far-caller locals="uint8_t reserved_02[2]" label=ovl_05_thunk_1F04 */
void draw_rebel_report_background(void) {
  uint8_t reserved_02[2];
  call_report_background(REPORT_COLONY);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_title), 0, VGA_SCREEN_WIDTH, 5, 0x90));
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    line_height += 6;
    (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_rebel_subtitle), 0, VGA_SCREEN_WIDTH, line_height, 0x91));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Same ABI as report_render_unit_tile_parts; register parameter order evaluates the nested AX call before BX setup. */
/* @casm-stub addr=0x181F:0x024A cc=far-callee reg-args=bx,dx,ax */
extern void render_unit_parts_tile_first(int16_t tile_sprite, int16_t y_offset, int16_t sprite_index, int16_t flags);
/* Colony Advisor: rebel sentiment, press and liberty bells. */
/* @casm-func addr=0x1BEC seg=0x0000 size=659 cc=far-caller locals="uint8_t text_buffer[80], int16_t finished, int16_t worker_index, int16_t base_x, int16_t row_y, int16_t unit_sprite, int16_t colony_index, int16_t worker_status, int16_t icon_x, uint8_t reserved_62[2], int16_t label_y, int16_t row_index" label=ovl_05_thunk_1F20 */
void render_rebel_report(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t finished, worker_index, base_x, row_y, unit_sprite, colony_index, worker_status, icon_x;
  uint8_t reserved_62[2];
  int16_t label_y, row_index;
  int16_t text_y;
  int16_t value;
  int16_t y7;
  ovl_04_thunk_0582(nation);
  base_x = 2;
  row_y = 20;
  call_rebel_background();
  /* @casm form=sub-zero */ value = 0;
  finished = value;
  row_index = value;
  colony_index = value;
  goto test_colony;
check_printing_press:
  if (/* @casm form=or */ get_colony_flag_bit_cur(19) == 0) goto draw_bells;
  (/* @casm form=shared-call */ report_append_format(text_buffer, ovl05_str_printing_press));
draw_bells:
  {
    /* @casm loc=cx */ int16_t text_x;
    /* @casm loc=cx */ uint8_t *row_text;
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), (text_x = icon_x + 3), (text_y = (y7 = row_y + 7)), 0x92));
  }
  report_draw_sprite_bd(63, /* @casm form=lea */ &screen_height, 0xd2, (/* @casm form=inc */ row_y + 2), ovl05_sprite_table_offset, ovl05_sprite_table_segment);
  {
    int16_t right = ovl05_sprite_table->bell_width;
    right += 0xd4;
    icon_x = right;
  }
  text_buffer[0] = 0;
  append_int_to_buf((uint8_t __far *)text_buffer, ovl05_colony_bells_production);
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, (icon_x + 3), text_y, 0x92));
  icon_x = 0xfa;
  worker_index = 0;
  /* @casm pad=nop */ goto test_worker;
draw_statesman:
  if ((worker_status = get_colony_status_at_rank(worker_index)) == 17) {
    (/* @casm order=rtl */ render_unit_parts_tile_first((/* @casm form=inc */ row_y + 1), icon_x, (unit_sprite = consume_food_for_unit(worker_index)), 7));
    icon_x += 12;
  }
  /* @casm form=inc */ ++worker_index;
test_worker:
  {
    struct ReportColony *colony = report_colony;
    if ((int16_t)colony->population > worker_index) goto draw_statesman;
  }
  row_y += 17;
  /* @casm form=inc */ ++row_index;
  if (row_index < 9) goto next_colony;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  call_rebel_background();
  base_x = 2;
  row_y = 20;
  row_index = 0;
  finished = 1;
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colony:
  value = colony_index;
  /* @casm branch=near */ if ((int16_t)colony_count > value) {
    select_colony(value);
    {
      uint8_t owner = (uint8_t)nation;
      struct ReportColony *colony = report_colony;
      if (/* @casm form=dir-rm */ colony->owner != owner) goto next_colony;
    }
    update_colony_tile_owners();
    init_colony_state_full();
    calc_ai_colony_resource_plan();
    report_render_colony_tile((/* @casm form=inc */ base_x + 2), current_colony_flag_id, row_y, 0, 1, 100, screen_height, screen_width, report_surface_offset, report_surface_segment);
    {
      /* @casm loc=cx */ int16_t text_x;
      /* @casm loc=cx */ uint8_t *col_name;
      (/* @casm order=rtl */ report_draw_text((uint8_t __far *)(col_name = ((uint8_t *)report_colony) + 2), (text_x = base_x + 0x17), (text_y = (y7 = row_y + 7)), 0x92));
    }
    label_y = text_y;
    report_draw_sprite_bd(124, /* @casm form=lea */ &screen_height, 110, (/* @casm form=inc */ row_y + 2), ovl05_sprite_table_offset, ovl05_sprite_table_segment);
    {
      int16_t right = ovl05_sprite_table->rebel_icon_width;
      right += 0x70;
      icon_x = right;
    }
    text_buffer[0] = 0;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, calc_colony_rebel_percent()));
    ovl_dispatch_5C(text_buffer);
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, (icon_x + 3), text_y, 0x92));
    icon_x = 0x96;
    text_buffer[0] = 0;
    /* @casm branch=near */ if (/* @casm form=or */ get_colony_flag_bit_cur(20) == 0) goto check_printing_press;
    {
      (/* @casm form=shared-call */ report_append_format(text_buffer, ovl05_str_newspaper));
      /* @casm pad=nop */ goto draw_bells;
    }
  }
  if (row_index == 0) {
    if (finished != 0) goto finish_rebel_report;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
finish_rebel_report:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Draw the garrison report background. */
/* @casm-func addr=0x1E80 seg=0x0000 size=87 cc=far-caller locals="uint8_t reserved_02[2]" label=ovl_05_thunk_1F58 */
void draw_garrison_report_background(void) {
  uint8_t reserved_02[2];
  call_report_background(REPORT_COLONY);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_title), 0, VGA_SCREEN_WIDTH, 5, 0x90));
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    line_height += 6;
    (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_garrison_subtitle), 0, VGA_SCREEN_WIDTH, line_height, 0x91));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Colony Advisor: garrisons. */
/* @casm-func addr=0x1ED8 seg=0x0000 size=475 cc=far-caller locals="int16_t unit_count, uint8_t reserved_52[80], int16_t finished, int16_t first_unit, int16_t icon_spacing, int16_t base_x, uint8_t reserved_5c[2], int16_t row_y, int16_t colony_index, int16_t icon_x, int16_t unit_index, uint8_t reserved_66[2], int16_t row_index" label=ovl_05_thunk_13D4 */
void render_garrison_report(int16_t nation) {
  int16_t unit_count;
  uint8_t reserved_52[80];
  int16_t finished;
  int16_t first_unit;
  int16_t icon_spacing;
  int16_t base_x;
  uint8_t reserved_5c[2];
  int16_t row_y;
  int16_t colony_index;
  int16_t icon_x;
  int16_t unit_index;
  uint8_t reserved_66[2];
  int16_t row_index;
  int16_t value;
  int16_t record_offset;
  ovl_04_thunk_0582(nation);
  base_x = 2;
  row_y = 20;
  call_garrison_background();
  /* @casm form=sub-zero */ value = 0;
  finished = value;
  row_index = value;
  colony_index = value;
  /* @casm pad=nop */ goto test_colony;
next_garrison_unit:
  value = unit_index;
  value = get_unit_next_link(value);
test_garrison_unit:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) {
    record_offset = value * UNIT_STRIDE;
    record_offset = ovl05_unit_type_by_offset[record_offset];
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if (unit_attack_base_by_offset[record_offset] < 1) goto next_garrison_unit;
    record_offset = unit_index * UNIT_STRIDE;
    if (ovl05_unit_type_by_offset[record_offset] >= 13) {
      if (ovl05_unit_type_by_offset[record_offset] <= 18) goto next_garrison_unit;
    }
    if (icon_x > 0x12c) goto next_garrison_unit;
    report_render_unit_tile(unit_index, 0, icon_x, 100, -1, row_y);
    value = icon_spacing;
    icon_x += value;
    goto next_garrison_unit;
  }
  row_y += 17;
  /* @casm form=inc */ ++row_index;
  if (row_index < 9) goto next_colony;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  call_garrison_background();
  base_x = 2;
  row_y = 20;
  row_index = 0;
  finished = 1;
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colony:
  value = colony_index;
  /* @casm branch=near */ if ((int16_t)colony_count > value) {
    select_colony(value);
    {
      uint8_t owner = (uint8_t)nation;
      struct ReportColony *colony = report_colony;
      if (/* @casm form=dir-rm */ colony->owner != owner) goto next_colony;
    }
    report_render_colony_tile((/* @casm form=inc */ base_x + 2), current_colony_flag_id, row_y, 0, 1, 100, screen_height, screen_width, report_surface_offset, report_surface_segment);
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)(/* @casm form=inc */ report_colony->name), (base_x + 0x17), (row_y + 7), 0x92));
    icon_x = 110;
    first_unit = find_unit_at_tile(report_colony->x, report_colony->y);
    unit_count = (/* @casm order=rtl */ get_unit_type_capability(first_unit, 10));
    evacuate_units_from_tile(first_unit, 1);
    value = first_unit;
    value = find_unit_chain_tail_a(value);
    first_unit = value;
    if (unit_count <= 0) {
      /* @casm form=inc */ ++unit_count;
    }
    {
      int16_t dividend = 0xd2;
      icon_spacing = (/* @casm order=rtl */ clamp_value(dividend / unit_count, 1, 18));
    }
    value = first_unit;
    /* @casm pad=nop */ goto test_garrison_unit;
  }
  if (row_index == 0) {
    if (finished != 0) goto switch_to_rebel_report;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
switch_to_rebel_report:
  call_rebel_report(nation);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Draw Naval Advisor column headings and grid. */
/* @casm-func addr=0x20B4 seg=0x0000 size=344 cc=far-caller locals="uint8_t text_buffer[80], int16_t base_x, int16_t header_y, int16_t column_index, int16_t label_y" label=ovl_05_thunk_1F12 */
void draw_naval_background(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t base_x, header_y, column_index, label_y;
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_NAVAL);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_naval_title), 0, VGA_SCREEN_WIDTH, 5, 144));
  header_y = 25;
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_naval_col_ship);
  (/* @casm order=rtl */ report_draw_centered_text(text_buffer, base_x = 2, 80, label_y = 27, 0x92));
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_naval_col_cargo);
  report_draw_centered_text(text_buffer, 82, 80, 27, 0x92);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_naval_col_location);
  report_draw_centered_text(text_buffer, 0xa2, 80, 27, 0x92);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_naval_col_dest);
  report_draw_centered_text(text_buffer, 0xf2, 76, 27, 0x92);
  column_index = 1;
  do {
    {
      int16_t column_x = column_index * 0x50;
      column_x += base_x;
      draw_vline_clipped(column_x, 25, 0xb4, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
    }
    /* @casm form=inc */ ++column_index;
  } while (column_index <= 3);
  column_index = 0;
  do {
    {
      int16_t row = column_index;
      /* @casm form=inc */ ++row;
      /* @casm form=inc */ ++row;
      int16_t row_y = row * 0x14;
      draw_hline_clipped(2, 0x13a, row_y, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
    }
    /* @casm form=inc */ ++column_index;
  } while (column_index < 8);
  return;
}
/* @casm-stub addr=0x181F:0x0768 cc=far-caller */
extern int16_t report_tile_is_ocean(uint8_t x, int16_t y);
/* @casm-mem addr=0x5426 */
extern uint8_t europe_names_by_nation[];
/* Naval Advisor: ships, cargo, locations and destinations. */
/* @casm-func addr=0x220C seg=0x0000 size=827 cc=far-caller locals="uint8_t text_buffer[80], int16_t finished, int16_t ship_type, int16_t base_x, int16_t row_y, int16_t saved_tile_x, int16_t cargo_index, int16_t saved_tile_y, int16_t cargo_count, int16_t cargo_type, int16_t row_index, int16_t cur_x, int16_t ship_index, int16_t cur_y" label=ovl_05_thunk_13C6 */
void render_naval_advisor(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t finished, ship_type, base_x, row_y, saved_tile_x, cargo_index, saved_tile_y, cargo_count, cargo_type, row_index, cur_x, ship_index, cur_y;
  int16_t value;
  int16_t record_offset;
  uint8_t *type_ptr;
  int16_t unit_off;
  int16_t zero_flags;
  call_naval_background(nation);
  base_x = 2;
  row_y = 42;
  /* @casm form=sub-zero */ value = 0;
  finished = value;
  row_index = value;
  ship_index = value;
  /* @casm pad=nop */ goto test_ship;
draw_ship_icon:
  {
    int16_t tile_x = base_x;
    tile_x += 0x56;
    value = ship_index;
    /* @casm form=sub-zero */ zero_flags = 0;
    (/* @casm form=shared-call */ report_render_unit_tile_x_first(tile_x, value, zero_flags, 100, 0, row_y));
  }
draw_ship_details:
  value = row_y;
  value += 3;
  cur_y = value;
  value = base_x;
  value += 0x56;
  cur_x = value;
  saved_tile_x = value;
  cargo_index = 0;
  /* @casm pad=nop */ goto test_cargo;
small_cargo_icon:
  value = 39;
set_cargo_icon:
  cargo_count = value;
  report_draw_sprite_bd(value + cargo_type, /* @casm form=lea */ &screen_height, saved_tile_x, cur_y, ovl05_sprite_table_offset, ovl05_sprite_table_segment);
  saved_tile_x += 12;
  /* @casm form=inc */ ++cargo_index;
test_cargo:
  record_offset = ship_index * UNIT_STRIDE;
  value = (uint8_t)sorted_list_count[(uint16_t)record_offset];
  if (value > cargo_index) {
    cargo_type = get_sorted_pos(ship_index, cargo_index);
    value = get_nibble(ship_index, cargo_index);
    ship_type = value;
    if (value < 100) goto small_cargo_icon;
    value = 23;
    goto set_cargo_icon;
  }
  value = row_y;
  value += 6;
  cur_y = value;
  {
    /* @casm loc=cx */ int16_t column = base_x;
    column += 0x18;
    cur_x = column;
  }
  text_buffer[0] = 0;
  {
    /* @casm loc=dx */ int16_t type_addr;
    record_offset = ship_index * UNIT_STRIDE;
    /* @casm form=lea */ type_addr = (int16_t)(record_offset + (COL_PATCH_UNIT_DS_BASE + 2));
    record_offset = type_addr;
    record_offset = *(uint8_t *)(uintptr_t)record_offset;
    {
      /* @casm loc=si */ int16_t scale_work = record_offset;
      record_offset <<= 1;
      record_offset += scale_work;
      record_offset <<= 1;
      record_offset += scale_work;
      record_offset <<= 1;
    }
    type_ptr = (uint8_t *)(uintptr_t)type_addr;
    {
      /* @casm loc=bx */ uint8_t *buffer_addr;
      (/* @casm order=rtl */ report_append_format((buffer_addr = text_buffer), *(uint16_t *)((uint8_t *)(uintptr_t)ovl05_unit_type_entry + record_offset)));
    }
  }
  if (*type_ptr < 13) goto draw_shifted;
  if (*type_ptr > 18) goto draw_shifted;
  (/* @casm form=shared-call order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, 0x61));
  goto drawn;
draw_shifted:
  (/* @casm form=shared-call order=rtl */ report_draw_text((uint8_t __far *)text_buffer, (cur_x + 0x56), cur_y, 0x61));
drawn:
  record_offset = ship_index * UNIT_STRIDE;
  {
    int16_t tile_x = ovl05_unit_x_by_offset[(uint16_t)record_offset];
    /* @casm loc=cx */ int16_t tile_y;
    saved_tile_x = tile_x;
    tile_y = ovl05_unit_y_by_offset[(uint16_t)record_offset];
    saved_tile_y = tile_y;
    /* @casm form=dir-rm anchor=first */ text_buffer[0] = 0;
    unit_off = record_offset;
    (/* @casm order=rtl */ report_format_location(text_buffer, tile_x, tile_y, (/* @casm form=imm8 */ ((uint16_t)ovl05_unit_owner_by_offset[(uint16_t)record_offset] & NATION_INDEX_MASK)), 0));
  }
  (/* @casm order=rtl */ report_draw_centered_text((uint8_t __far *)text_buffer, (base_x + 0xa0), 80, cur_y, 0x61));
  value = base_x;
  value += 0xf0;
  cur_x = value;
  if (ovl05_unit_order_by_offset[(uint16_t)unit_off] == 3) goto read_ship_destination;
  if (ovl05_unit_order_by_offset[(uint16_t)unit_off] == 11) goto read_ship_destination;
  if (ovl05_unit_order_by_offset[(uint16_t)unit_off] != 2) goto check_destination;
read_ship_destination:
  record_offset = ship_index * UNIT_STRIDE;
  {
    int16_t tile_x = ovl05_unit_goto_x_by_offset[(uint16_t)record_offset];
    /* @casm loc=cx */ int16_t tile_y;
    saved_tile_x = tile_x;
    tile_y = ovl05_unit_goto_y_by_offset[(uint16_t)record_offset];
    saved_tile_y = tile_y;
    /* @casm form=dir-rm anchor=first */ text_buffer[0] = 0;
    report_format_location(text_buffer, tile_x, tile_y, nation, 1);
  }
  /* @casm pad=nop */ goto draw_destination;
check_destination:
  if (/* @casm form=or */ check_bounds_2d(saved_tile_x, saved_tile_y) != 0) goto next_ship_row;
  text_buffer[0] = 0;
  {
    uint8_t al_work = (uint8_t)nation;
    /* @casm loc=cl */ uint8_t cl_work = (uint8_t)saved_tile_x;
    al_work -= cl_work;
    if (al_work == 24) goto format_europe_destination;
    cl_work -= (uint8_t)nation;
    cl_work = -cl_work;
    if (cl_work != 28) goto check_special_destination;
  }
format_europe_destination:
  {
    int16_t name_offset = nation * PLAYER_STRIDE;
    name_offset += 0x5426;
    (/* @casm form=shared-call */ crt_strcpy(text_buffer, (uint8_t *)(uintptr_t)name_offset));
  }
  /* @casm pad=nop */ goto draw_destination;
check_special_destination:
  {
    uint8_t al_work = (uint8_t)nation;
    /* @casm loc=cl */ uint8_t cl_work = (uint8_t)saved_tile_x;
    al_work -= cl_work;
    if (al_work == 12) goto format_nation_destination;
    cl_work -= (uint8_t)nation;
    cl_work = -cl_work;
    if (cl_work != 16) goto draw_destination;
  }
format_nation_destination:
  (/* @casm form=shared-call order=rtl */ report_append_format(text_buffer, ovl05_nation_name_ids[nation]));
draw_destination:
  report_draw_centered_text((uint8_t __far *)text_buffer, cur_x, 76, cur_y, 0x61);
next_ship_row:
  row_y += 20;
  /* @casm form=inc */ ++row_index;
  if (row_index < 7) goto next_ship;
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  call_naval_background(nation);
  base_x = 2;
  row_y = 42;
  row_index = 0;
  finished = 1;
next_ship:
  /* @casm form=inc */ ++ship_index;
test_ship:
  value = ship_index;
  if ((int16_t)unit_count <= value) goto check_page_empty;
  {
    int16_t unit_offset = value * UNIT_STRIDE;
    uint8_t owner = ovl05_unit_owner_by_offset[(uint16_t)unit_offset] & NATION_INDEX_MASK;
    if (owner != (uint8_t)nation) goto next_ship;
  }
  record_offset = ship_index * UNIT_STRIDE;
  if (ovl05_unit_type_by_offset[(uint16_t)record_offset] >= 13) {
    if (ovl05_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto draw_ship_row;
  }
  record_offset = ship_index * UNIT_STRIDE;
  if (/* @casm form=or */ (/* @casm order=rtl */ report_tile_is_ocean(ovl05_unit_x_by_offset[(uint16_t)record_offset], ovl05_unit_y_by_offset[(uint16_t)record_offset])) == 0) goto next_ship;
draw_ship_row:
  record_offset = ship_index * UNIT_STRIDE;
  /* @casm branch=near */ if (ovl05_unit_type_by_offset[(uint16_t)record_offset] < UNIT_TYPE_SHIP_MIN) goto draw_ship_icon;
  /* @casm branch=near */ if (ovl05_unit_type_by_offset[(uint16_t)record_offset] > UNIT_TYPE_SHIP_MAX) goto draw_ship_icon;
  {
    value = ship_index;
    /* @casm form=sub-zero */ zero_flags = 0;
    record_offset = base_x;
    (/* @casm form=shared-call */ report_render_unit_tile(value, zero_flags, record_offset, 100, 0, row_y));
    /* @casm pad=nop */ goto draw_ship_details;
  }
check_page_empty:
  if (row_index == 0) {
    if (finished != 0) goto finish_naval_report;
  }
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
finish_naval_report:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Foreign-affairs report 0x2548: per-nation DS tables (byte/word lanes indexed by nation). */
/* @casm-mem addr=0x941C */
extern uint8_t nation_attack_total_by_offset[];
/* @casm-mem addr=0x944E */
extern uint8_t nation_avg_colony_pop_by_offset[];
/* @casm-mem addr=0x9414 */
extern uint8_t ovl05_nation_ship_capacity[];
/* @casm-mem addr=0x925C */
extern uint8_t fleet_count_a_by_offset[];
/* @casm-mem addr=0x925D */
extern uint8_t fleet_count_b_by_offset[];
/* @casm-mem addr=0x8808 */
extern uint8_t nation_flags_by_offset[];
/* @casm-mem addr=0x8821 */
extern uint8_t nation_rebel_pct_by_offset[];
/* @casm-mem addr=0x8D42 */
extern uint8_t ovl05_nation_name_raw_8d42[];
/* @casm-mem addr=0x2DBA */
extern uint16_t ovl05_string_table_2dba[];
/* Foreign Affairs Advisor: European nation statistics and diplomatic relations. */
/* @casm-func addr=0x2548 seg=0x0000 size=1447 cc=far-caller locals="uint8_t text_buffer[80], int16_t merchant_strength, uint8_t reserved_54[2], int16_t section_top, uint8_t reserved_58[2], int16_t base_x, int16_t tory_count, int16_t cur_y, int16_t has_contacts, int16_t label_end_x, uint8_t reserved_64[2], int16_t nation_index, int16_t cur_x, int16_t rebel_count, int16_t other_nation, uint8_t reserved_6e[2], int16_t at_peace, uint8_t reserved_72[2]" label=ovl_05_thunk_13B8 */
void render_foreign_affairs_report(int16_t nation) {
  uint8_t text_buffer[80];
  int16_t merchant_strength;
  uint8_t reserved_54[2];
  int16_t section_top;
  uint8_t reserved_58[2];
  int16_t base_x, tory_count, cur_y, has_contacts, label_end_x;
  uint8_t reserved_64[2];
  int16_t nation_index, cur_x, rebel_count, other_nation;
  uint8_t reserved_6e[2];
  int16_t at_peace;
  uint8_t reserved_72[2];
  int16_t si_offset;
  if ((ovl05_game_flags_lo & 1) != 0) {
    ovl_23_thunk_0652(0x11b6, 1);
    return;
  }
  ovl_04_thunk_0582(nation);
  call_report_background(REPORT_FOREIGN);
  (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_foreign_title), 0, VGA_SCREEN_WIDTH, 2, 0x90));
  base_x = 2;
  cur_y = 13;
  nation_index = 0;
divider_loop:
  {
    int16_t row_y = nation_index * 0x2d;
    row_y += cur_y;
    row_y -= 3;
    section_top = row_y;
    draw_hline_clipped(0, 0x13f, row_y, 119, screen_height, screen_width, report_surface_offset, report_surface_segment);
  }
  /* @casm form=inc */ ++nation_index;
  if (nation_index < EUROPEAN_NATION_COUNT) goto divider_loop;
  nation_index = 0;
  /* @casm pad=nop */ goto test_nation;
check_intelligence:
  {
    int16_t call_result = get_nation_bit_flag(nation, 4);
    if (/* @casm form=or */ call_result != 0) goto draw_nation_statistics;
    if (/* @casm form=dir-rm */ ovl05_debug_reveal != call_result) goto draw_nation_statistics;
  }
  /* @casm branch=near */ goto advance_diplomacy_row;
draw_nation_statistics:
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_colonies_label);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, wagon_train_limit_by_nation[nation_index]));
  report_draw_text(text_buffer, base_x, cur_y, 0x91);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_avg_size_label);
  ovl_dispatch_55(text_buffer);
  {
    int16_t word_offset = nation_index;
    word_offset <<= 1;
    si_offset = word_offset;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, *(uint16_t *)(nation_avg_colony_pop_by_offset + word_offset)));
  }
  report_draw_text(text_buffer, 80, cur_y, 0x91);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_population_label);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, ovl05_nation_colonist_count[nation_index]));
  report_draw_text(text_buffer, 0xa0, cur_y, 0x91);
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_military_label);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, *(uint16_t *)(nation_attack_total_by_offset + si_offset) >> 3));
  report_draw_text(text_buffer, base_x, cur_y, 0x91);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_merchant_label);
  ovl_dispatch_55(text_buffer);
  {
    int16_t rec = nation_index * 0x13;
    int16_t total = fleet_count_b_by_offset[(uint16_t)rec];
    /* @casm loc=cx */ uint16_t part = fleet_count_a_by_offset[(uint16_t)rec];
    total += part;
    total <<= 3;
    merchant_strength = total;
    append_int_to_buf((uint8_t __far *)text_buffer, total);
  }
  report_draw_text(text_buffer, 80, cur_y, 0x91);
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_naval_label);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text_buffer, ovl05_nation_ship_capacity[nation_index]));
  (/* @casm order=rtl */ report_draw_text(text_buffer, (cur_x = 0xa0), cur_y, 0x91));
advance_diplomacy_row:
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  cur_x = base_x;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    has_contacts = zero;
    other_nation = zero;
  }
  goto test_contact;
advance_diplomacy_column:
  cur_x += 80;
next_contact:
  /* @casm form=inc */ ++other_nation;
test_contact:
  if (other_nation >= EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto check_contacts;
  }
  {
    int16_t current = nation_index;
    if (other_nation == current) goto next_contact;
    if (((uint8_t)colony_flag_byte_get(current, other_nation) & 0x20) == 0) goto next_contact;
  }
  {
    int16_t other = other_nation;
    if (/* @casm form=dir-rm */ display_lookup_secondary_index == other) goto next_contact;
    has_contacts = 1;
    text_buffer[0] = 0;
    {
      int16_t name_offset = other;
      name_offset <<= 1;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(ovl05_nation_name_raw_8d42 + name_offset)));
    }
  }
  ovl_dispatch_55(text_buffer);
  label_end_x = report_draw_text(text_buffer, cur_x, cur_y, 0x91);
  text_buffer[0] = 0;
  {
    int16_t peace = colony_flag_byte_get(nation_index, other_nation);
    peace &= 0x40;
    at_peace = peace;
    {
      /* @casm loc=bx */ int16_t status = -((uint16_t)peace < 1);
      status += 0x66;
      /* @casm loc=cx */ uint8_t *buffer = text_buffer;
      (/* @casm order=rtl */ report_append_format(buffer, ovl05_string_table_2dba[status]));
    }
  }
  (/* @casm order=rtl */ report_draw_text(text_buffer, label_end_x, cur_y, ((-((uint16_t)at_peace < 1) & 0xfffd) + 15)));
  if (cur_x >= 80) {
    /* @casm branch=near */ goto advance_diplomacy_column;
  }
  cur_x = 80;
  /* @casm pad=nop */ goto next_contact;
check_contacts:
  if (has_contacts != 0) {
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      /* @casm form=inc */ ++line_height;
      cur_y += line_height;
    }
  }
  cur_x = base_x;
  {
    int16_t rec = nation_index * 0x13c;
    /* @casm branch=near */ if ((nation_flags_by_offset[(uint16_t)rec] & 4) != 0) goto next_nation_row;
    si_offset = nation_index;
    {
      /* @casm loc=cx */ int16_t burned = ovl05_nation_colonist_count[si_offset];
      int16_t share = nation_rebel_pct_by_offset[(uint16_t)rec];
      share = share * burned;
      share = share / 100;
      rebel_count = share;
      burned -= share;
      tory_count = burned;
    }
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, display_lookup_a_primary);
  ovl_dispatch_55(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, rebel_count);
  report_draw_text(text_buffer, cur_x, cur_y, 0x91);
  text_buffer[0] = 0;
  report_append_format(text_buffer, display_lookup_a_secondary);
  ovl_dispatch_55(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, tory_count);
  (/* @casm order=rtl */ report_draw_text(text_buffer, (cur_x = 80), cur_y, 0x91));
next_nation_row:
  {
    int16_t next_y = section_top;
    next_y += 0x2d;
    cur_y = next_y;
  }
  /* @casm form=inc */ ++nation_index;
test_nation:
  if (nation_index >= EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto close_foreign_report;
  }
  text_buffer[0] = 0;
  {
    int16_t player_offset = nation_index * PLAYER_STRIDE;
    player_offset += (int16_t)(uintptr_t)player_array;
    crt_strcat(text_buffer, (uint8_t *)(uintptr_t)player_offset);
  }
  report_append_format(text_buffer, ovl05_str_comma_of);
  ovl_dispatch_50(text_buffer);
  cur_x = (/* @casm order=rtl */ report_draw_text(text_buffer, base_x, (section_top = (int16_t)(uint16_t)cur_y), 146));
  text_buffer[0] = 0;
  {
    int16_t rec = nation_index * 0x13c;
    if ((nation_flags_by_offset[(uint16_t)rec] & 4) == 0) goto format_nation_name;
  }
  report_append_format(text_buffer, ovl05_str_independent_prefix);
  ovl_dispatch_50(text_buffer);
format_nation_name:
  report_append_format(text_buffer, get_type_value_b_cached(nation_index));
  ovl_dispatch_55(text_buffer);
  report_draw_text(text_buffer, cur_x, cur_y, 97);
  {
    /* @casm loc=cx */ int16_t line_step;
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      line_step = line_height;
      /* @casm form=inc */ ++line_height;
      cur_y += line_height;
    }
    {
      int16_t current = nation_index;
      /* @casm branch=near */ if (/* @casm form=dir-rm */ display_lookup_secondary_index != current) goto check_intelligence;
    }
    text_buffer[0] = 0;
    /* @casm form=inc */ ++line_step;
    cur_y += line_step;
  }
  report_append_format(text_buffer, ovl05_str_eliminated);
  report_draw_centered_text(text_buffer, 0, VGA_SCREEN_WIDTH, cur_y, 0x91);
  goto next_nation_row;
close_foreign_report:
  call_report_heading(-2, -1);
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0xee8 label=loc_2AF0 */
/* @casm-thunk target=0x191f:0xef6 label=loc_2AF5 */
/* @casm-thunk target=0x191f:0xf04 label=loc_2AFA */
/* @casm-thunk target=0x191f:0xf12 label=loc_2AFF */
/* @casm-thunk target=0x191f:0xf20 label=loc_2B04 */
/* @casm-thunk target=0x191f:0xf2e label=loc_2B09 */
/* @casm-thunk target=0x191f:0xf3c label=loc_2B0E */
/* @casm-thunk target=0x191f:0xf4a label=loc_2B13 */
/* @casm-thunk target=0x191f:0xf58 label=loc_2B18 */
/* @casm-pad bytes=1 byte=0x00 */
/* Draw the wooden backdrop for endgame reports. */
/* @casm-func addr=0x2B1E seg=0x0000 size=57 cc=far-caller no-prologue label=ovl_05_thunk_1FAA */
void draw_wood_panel(void) {

  if (/* @casm form=or */ draw_wood_panel_resource(wood_panel_resource, screen_height, screen_width, report_surface_offset, report_surface_segment, 0) != 0) {
    fill_report_surface(8, screen_height, screen_width, report_surface_offset, report_surface_segment);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Advance the staggered citizen-icon cursor and draw the next icon. */
/* @casm-func addr=0x2B58 seg=0x0000 size=73 cc=near-caller label=loc_2B58 */
void advance_report_sprite(int16_t sprite_id) {
  report_sprite_x += 8;
  if (report_sprite_x >= 0x124) {
    report_sprite_y += 8;
    report_sprite_x = (((int16_t)((uint16_t)sprite_x_low_byte & 8)) >> 1) + 0x10;
  }
  if (report_sprite_y < 0x90) {
    {
      int16_t sp = sprite_id << 0;
      /* @casm form=lea */ uint16_t *desc = &screen_height;
      int16_t sx = report_sprite_x;
      report_draw_sprite_bd(sp, desc, sx, report_sprite_y, ovl05_sprite_table_offset, ovl05_sprite_table_segment);
    }
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Report 0x2BA2 (continental-army / score summary): data names and observed call ABIs. */
/* @casm-mem addr=0x53A7 */
extern int8_t ovl05_indep_century;
struct NationName_2ba2 {
  uint8_t name[52];
};
/* @casm-mem addr=0x540E */
extern struct NationName_2ba2 nation_names_2ba2[];
/* @casm-mem addr=0x9800 */
extern uint16_t ovl05_season_name_ids[];
/* @casm-mem addr=0x2E44 */
extern uint16_t ovl05_str_rebel_label;
struct ReportTreasuryWords {
  uint8_t pad0[42];
  uint16_t gold_lo;
  int16_t gold_hi;
};
/* @casm-stub addr=0x0D1D:0x0EC6 cc=far-callee */
extern int32_t crt_ldiv_split_words(uint16_t dividend_lo, int16_t dividend_hi, uint16_t divisor_lo, int16_t divisor_hi);
/* @casm-stub addr=0x4039 seg=0x0000 cc=far-caller */
extern void call_draw_wood_panel(void);
/* @casm-stub addr=0x181F:0x02C6 cc=far-callee reg-args=ax */
extern int16_t report_sprite_index(int16_t code);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void report_fill_rect(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment);
/* Same rectangle ABI; copy the computed width to BX before loading the constant X/Y coordinates. */
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=bx,ax,dx */
extern void report_fill_rect_width_first(int16_t width, int16_t x, int16_t y, uint8_t color, int16_t height, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t report_crt_lmul(int32_t a, int32_t b);
/* @casm-stub addr=0x0D1D:0x0EC6 cc=far-callee */
extern int32_t report_crt_ldiv(int32_t dividend, int32_t divisor);
/* Calculate the endgame score, optionally drawing its breakdown. */
/* @casm-func addr=0x2BA2 seg=0x0000 size=2781 cc=far-caller locals="int16_t gold_score, uint8_t text_buffer[80], int16_t indep_bonus_pct, int16_t other_indep_count, int16_t fathers_score, int16_t rebel_score, int16_t label_x, int16_t worker_index, int16_t bells_score, int16_t cur_y, int16_t early_indep_score, int16_t father_index, int16_t citizen_sprite, int16_t indep_year, int16_t burned_penalty, int16_t citizen_score, int16_t profession, uint8_t reserved_72[2], int16_t total_score, int16_t cur_x, int16_t father_y, int16_t unit_index, int16_t colony_index, int16_t player_nation" label=ovl_05_thunk_13AA */
int16_t calculate_score(int16_t draw_flag) {
  int16_t gold_score;
  uint8_t text_buffer[80];
  int16_t indep_bonus_pct, other_indep_count, fathers_score, rebel_score, label_x, worker_index, bells_score, cur_y, early_indep_score, father_index, citizen_sprite, indep_year, burned_penalty, citizen_score;
  /* @casm init=uninit */ int16_t profession;
  uint8_t reserved_72[2];
  int16_t total_score, cur_x, father_y, unit_index, colony_index, player_nation;
  int16_t value;
  /* @casm loc=bx */ int16_t villages_burned;
  {
    int16_t low = (int8_t)ovl05_indep_year_mod100;
    /* @casm loc=cx */ int16_t total = low;
    int16_t high = (int16_t)((int8_t)100 * ovl05_indep_century);
    total += high;
    indep_year = total;
  }
  /* @casm form=sub-zero */ value = 0;
  other_indep_count = value;
  citizen_score = value;
  gold_score = value;
  rebel_score = value;
  indep_bonus_pct = value;
  bells_score = value;
  burned_penalty = value;
  fathers_score = value;
  early_indep_score = value;
  total_score = value;
  player_nation = value;
  goto test_nation;
count_independent_nation:
  value = display_lookup_primary_index;
  if (player_nation == value) goto next_nation;
  {
    int16_t nation_offset = player_nation * 0x13c;
    if ((nation_flags_by_offset[(uint16_t)nation_offset] & 4) == 0) goto next_nation;
  }
  /* @casm form=inc */ ++other_indep_count;
next_nation:
  /* @casm form=inc */ ++player_nation;
test_nation:
  if (player_nation < EUROPEAN_NATION_COUNT) goto count_independent_nation;
  player_nation = display_lookup_primary_index;
  /* @casm branch=near */ if (draw_flag != 0) {
    call_draw_wood_panel();
    (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_score_title), 0, VGA_SCREEN_WIDTH, (cur_y = 5), ovl05_text_color_highlight));
    if ((ovl05_game_flags_lo & 16) != 0) {
      (/* @casm order=rtl */ report_draw_centered_text(find_nth_string_in_buf(ovl05_str_cheat_no_score), 0, VGA_SCREEN_WIDTH, (cur_y = 0x61), ovl05_text_color_normal));
      /* @casm pad=nop */ goto finish_score_screen;
    }
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      /* @casm form=inc */ ++line_height;
      cur_y += line_height;
    }
    text_buffer[0] = 0;
    {
      int16_t title_offset = (uint8_t)(difficulty);
      title_offset <<= 1;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)ovl05_difficulty_name_ids + title_offset)));
    }
    ovl_dispatch_50(text_buffer);
    crt_strcat(text_buffer, nation_names_2ba2[player_nation].name);
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_of_2de0);
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, get_type_value_b(player_nation));
    ovl_dispatch_55(text_buffer);
    {
      uint16_t season_offset = autumn;
      season_offset <<= 1;
      (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)ovl05_season_name_ids + season_offset)));
    }
    ovl_dispatch_50(text_buffer);
    append_int_to_buf((uint8_t __far *)text_buffer, year);
    (/* @casm order=rtl */ report_draw_centered_text(text_buffer, 0, VGA_SCREEN_WIDTH, cur_y, ovl05_text_color_highlight));
    {
      int16_t line_height = (uint8_t)ovl05_font_89e[0];
      /* @casm form=inc */ ++line_height;
      cur_y += line_height;
    }
  }
  cur_y = 24;
  value = 16;
  label_x = value;
  report_sprite_x = value;
  report_sprite_y = 32;
  colony_index = 0;
  /* @casm pad=nop */ goto test_colony;
start_colony_workers:
  worker_index = 0;
  /* @casm pad=nop */ goto test_worker;
classify_colony_worker:
  if (profession == 25) goto add_one_worker_point;
  if (profession == 26) goto add_one_worker_point;
  if (profession != 27) goto add_four_worker_points;
add_one_worker_point:
  /* @casm form=inc */ ++citizen_score;
  /* @casm pad=nop */ goto next_worker;
add_four_worker_points:
  citizen_score += 4;
next_worker:
  /* @casm form=inc */ ++worker_index;
test_worker:
  {
    struct ReportColony *colony = report_colony;
    if ((int16_t)colony->population <= worker_index) goto next_colony;
  }
  value = report_sprite_index(profession = get_player_field_40(worker_index));
  citizen_sprite = value;
  if (draw_flag != 0) {
    advance_report_sprite(value);
  }
  if (profession != 28) goto classify_colony_worker;
  citizen_score += 2;
  /* @casm pad=nop */ goto next_worker;
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colony:
  value = colony_count;
  if (colony_index < value) {
    select_colony(colony_index);
    {
      struct ReportColony *colony;
      {
        uint8_t owner = (uint8_t)player_nation;
        colony = report_colony;
        /* @casm branch=near */ if (/* @casm form=dir-rm */ colony->owner == owner) goto start_colony_workers;
      }
      if ((ovl05_game_flags_lo & 1) == 0) goto next_colony;
      {
        uint8_t other = (uint8_t)display_lookup_secondary_index;
        /* @casm branch=near */ if (/* @casm form=dir-rm */ colony->owner == other) goto start_colony_workers;
      }
    }
    /* @casm pad=nop */ goto next_colony;
  }
  unit_index = 0;
  /* @casm pad=nop */ goto test_unit;
classify_unit_owner:
  if (/* @casm form=or */ get_colony_owner_status(unit_index) >= 0) goto classify_unit_sprite;
next_unit:
  /* @casm form=inc */ ++unit_index;
test_unit:
  value = unit_count;
  /* @casm branch=near */ if (unit_index >= (int16_t)value) goto draw_citizen_summary;
  {
    int16_t unit_offset = unit_index * UNIT_STRIDE;
    uint8_t owner = ovl05_unit_owner_by_offset[(uint16_t)unit_offset] & NATION_INDEX_MASK;
    if (owner == (uint8_t)player_nation) goto classify_unit_owner;
  }
  if ((ovl05_game_flags_lo & 1) == 0) goto next_unit;
  value = display_lookup_secondary_index;
  if (player_nation == value) goto classify_unit_owner;
  /* @casm pad=nop */ goto next_unit;
classify_unit_sprite:
  value = get_unit_cargo_sprite(unit_index);
  citizen_sprite = value;
  if (value < 0x4a) goto draw_unit_sprite;
  if (value > 0x4e) goto draw_unit_sprite;
  {
    int16_t unit_offset = unit_index * UNIT_STRIDE;
    value = (int8_t)unit_field_15[(uint16_t)unit_offset];
    profession = value;
    value = report_sprite_index(value);
    citizen_sprite = value;
  }
draw_unit_sprite:
  if (draw_flag != 0) {
    advance_report_sprite(value);
  }
  if (profession == 28) {
    citizen_score += 2;
    goto next_unit;
  }
  if (profession == 25) goto add_one_unit_point;
  if (profession == 26) goto add_one_unit_point;
  if (profession != 27) goto add_four_unit_points;
add_one_unit_point:
  /* @casm form=inc */ ++citizen_score;
  goto next_unit;
add_four_unit_points:
  citizen_score += 4;
  /* @casm pad=nop */ goto next_unit;
draw_citizen_summary:
  /* @casm branch=near */ if (draw_flag != 0) {
    text_buffer[0] = 0;
    report_append_format(text_buffer, get_type_value_b(player_nation));
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_citizens_label);
    ovl_dispatch_55(text_buffer);
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_66(text_buffer);
    append_int_to_buf((uint8_t __far *)text_buffer, citizen_score);
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, label_x, cur_y, ovl05_text_color_normal));
  }
  cur_x = 16;
  {
    value = report_sprite_y;
    value += 0x14;
    cur_y = value;
    {
      /* @casm loc=cl */ uint8_t glyph = ovl05_font_89e[0];
      /* @casm loc=cx */ uint16_t glyph_height = glyph;
      value += glyph_height;
    }
    /* @casm form=inc */ ++value;
    father_y = value;
  }
  father_index = 0;
count_father:
  if (/* @casm form=or */ get_nation_bit_flag(player_nation, father_index) == 0) goto next_father;
  fathers_score += 5;
  if (draw_flag == 0) goto next_father;
  text_buffer[0] = 0;
  {
    int16_t name_offset = father_index;
    {
      int16_t original = name_offset;
      name_offset <<= 1;
      name_offset += original;
    }
    name_offset <<= 1;
    (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)(father_names_by_offset + name_offset)));
  }
  if (father_y <= 0x90) {
    (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, father_y, ovl05_text_color_normal));
  }
  cur_x += 72;
  if (cur_x <= 0x12c) goto next_father;
  cur_x = 16;
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    father_y += line_height;
  }
next_father:
  /* @casm form=inc */ ++father_index;
  /* @casm branch=near */ if (father_index < 25) goto count_father;
  text_buffer[0] = 0;
  report_append_format(text_buffer, get_type_value_b(player_nation));
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_fathers_score_label);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, fathers_score);
  (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, label_x, cur_y, ovl05_text_color_normal));
  if (cur_y <= 0x90) {
    cur_y = 0x96;
    /* @casm pad=nop */ goto set_summary_columns;
  }
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
set_summary_columns:
  value = 16;
  label_x = value;
  cur_x = value;
  ovl_04_thunk_0582(player_nation);
  {
    struct Ovl05NationStats *player = ovl05_nation_stats;
    /* @casm branch=near */ if (((struct ReportTreasuryWords *)player)->gold_hi < 0) goto count_burned_villages;
    /* @casm flags=reuse */ if (((struct ReportTreasuryWords *)player)->gold_hi > 0) goto calculate_gold_score;
    /* @casm branch=near */ if (((struct ReportTreasuryWords *)player)->gold_lo < 1000u) goto count_burned_villages;
  calculate_gold_score:
    gold_score = (int16_t)(/* @casm order=rtl */ crt_ldiv_split_words(((struct ReportTreasuryWords *)player)->gold_lo, ((struct ReportTreasuryWords *)player)->gold_hi, 1000, 0));
  }
  /* @casm branch=near */ if (draw_flag == 0) goto count_burned_villages;
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_trade_col_gold);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_5E(text_buffer);
  {
    struct Ovl05NationStats *player = ovl05_nation_stats;
    (/* @casm order=rtl */ report_append_treasury((uint8_t __far *)text_buffer, player->treasury_gold));
  }
  ovl_dispatch_60(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, gold_score);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, 16, cur_y, ovl05_text_color_normal));
  cur_x += 20;
count_burned_villages:
  {
    struct Ovl05NationStats *player = ovl05_nation_stats;
    /* @casm branch=near */ if (player->villages_burned == 0) goto calculate_rebel_score;
    {
      int16_t count = player->villages_burned;
      int16_t factor = -1;
      {
        /* @casm loc=dx */ int16_t level = difficulty;
        factor -= level;
      }
      villages_burned = count;
      count *= factor;
      burned_penalty = count;
    }
  }
  if (draw_flag == 0) goto calculate_rebel_score;
  text_buffer[0] = 0;
  append_int_to_buf((uint8_t __far *)text_buffer, villages_burned);
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_villages_burned);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_50(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, burned_penalty);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_normal));
  cur_x += 20;
calculate_rebel_score:
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  cur_x = label_x;
  /* @casm branch=near */ if (ovl05_rebel_pct_global == 0) goto calculate_early_independence;
  {
    /* @casm loc=cx */ int16_t rebels = ovl05_rebel_pct_global;
    rebel_score = rebels;
  }
  /* @casm branch=near */ if (draw_flag == 0) goto calculate_early_independence;
  text_buffer[0] = 0;
  {
    /* @casm loc=cx */ uint8_t *text_address;
    (/* @casm order=rtl */ report_append_format((text_address = text_buffer), ovl05_str_rebel_label));
  }
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_sentiment_label);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, rebel_score);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_normal));
  cur_x += 20;
calculate_early_independence:
  /* @casm branch=near */ if ((ovl05_game_flags_lo & 8) == 0) goto check_rebel_summary;
  /* @casm branch=near */ if (indep_year >= 0x6f4) goto check_rebel_summary;
  {
    int16_t remaining = 0x6f4;
    remaining -= indep_year;
    remaining <<= 1;
    early_indep_score = remaining;
  }
  /* @casm branch=near */ if (draw_flag == 0) goto check_rebel_summary;
  text_buffer[0] = 0;
  {
    /* @casm loc=cx */ uint8_t *text_address;
    (/* @casm order=rtl */ report_append_format((text_address = text_buffer), ovl05_str_early_indep_label));
  }
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_5E(text_buffer);
  {
    uint16_t season_offset = autumn;
    season_offset <<= 1;
    (/* @casm order=rtl */ report_append_format(text_buffer, *(uint16_t *)((uint8_t *)(uintptr_t)ovl05_season_name_ids + season_offset)));
  }
  ovl_dispatch_50(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, year);
  ovl_dispatch_60(text_buffer);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, early_indep_score);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_normal));
  cur_x += 20;
check_rebel_summary:
  if (ovl05_rebel_pct_global == 0) {
    if ((ovl05_game_flags_lo & 8) == 0) goto calculate_bells_score;
    if (indep_year >= 0x6f4) goto calculate_bells_score;
  }
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
calculate_bells_score:
  cur_x = label_x;
  if ((ovl05_game_flags_lo & 2) == 0) goto calculate_independence_bonus;
  {
    struct Ovl05NationStats *player = ovl05_nation_stats;
    /* @casm loc=cx */ int16_t hundred;
    if (player->liberty_bells < 100) goto calculate_independence_bonus;
    value = player->liberty_bells;
    hundred = 100;
    value = value / hundred;
    if (value <= hundred) goto store_bells;
    value = hundred;
  store_bells:
    bells_score = value;
  }
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_liberty_bonus_label);
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, bells_score);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_normal));
  cur_x += 20;
calculate_independence_bonus:
  /* @casm branch=near */ if ((ovl05_game_flags_lo & 8) == 0) goto check_independence;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)other_indep_count;
    int16_t percent = 100;
    percent >>= shift;
    indep_bonus_pct = percent;
  }
  /* @casm branch=near */ if (draw_flag == 0) goto check_independence;
  text_buffer[0] = 0;
  report_append_format(text_buffer, ovl05_str_independence_word);
  ovl_dispatch_50(text_buffer);
  report_append_format(text_buffer, ovl05_str_bonus_word);
  if (other_indep_count != 0) {
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_5E(text_buffer);
    append_int_to_buf((uint8_t __far *)text_buffer, other_indep_count);
    ovl_dispatch_50(text_buffer);
    report_append_format(text_buffer, ovl05_str_other_indep_label);
    ovl_dispatch_60(text_buffer);
  }
  ovl_dispatch_55(text_buffer);
  ovl_dispatch_66(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, indep_bonus_pct);
  ovl_dispatch_5C(text_buffer);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_normal));
  cur_x += 20;
check_independence:
  if ((ovl05_game_flags_lo & 2) == 0) {
    if ((ovl05_game_flags_lo & 8) == 0) goto sum_score;
  }
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
sum_score:
  value = early_indep_score;
  value += fathers_score;
  value += burned_penalty;
  value += bells_score;
  value += rebel_score;
  value += gold_score;
  value += citizen_score;
  total_score = value;
  if (indep_bonus_pct != 0) {
    {
      int16_t bonus = 8;
      {
        /* @casm loc=cl */ uint8_t shift = (uint8_t)other_indep_count;
        bonus >>= shift;
      }
      indep_bonus_pct = bonus;
      {
        int32_t factor = (int32_t)bonus;
        factor += 8;
        total_score = (int16_t)((/* @casm order=rtl */ report_crt_lmul((int32_t)total_score, factor)) >> 3);
      }
    }
  }
  cur_x = label_x;
  /* @casm branch=near */ if (draw_flag == 0) goto finish_score_screen;
  text_buffer[0] = 0;
  {
    /* @casm loc=cx */ uint8_t *text_address;
    (/* @casm order=rtl */ report_append_format((text_address = text_buffer), ovl05_str_total_score_label));
  }
  ovl_dispatch_55(text_buffer);
  append_int_to_buf((uint8_t __far *)text_buffer, total_score);
  cur_x = (/* @casm order=rtl */ report_draw_text((uint8_t __far *)text_buffer, cur_x, cur_y, ovl05_text_color_highlight));
  report_fill_rect(35, 0xba, 0xfa, ovl05_bar_color_bg, 7, screen_height, screen_width, report_surface_offset, report_surface_segment);
  (/* @casm order=rtl */ report_fill_rect_width_first((/* @casm order=rtl */ clamp_value(total_score >> 2, 0, 0xfa)), 35, 0xba, ovl05_text_color_normal, 7, screen_height, screen_width, report_surface_offset, report_surface_segment));
finish_score_screen:
  if (draw_flag != 0) {
    report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
    drain_AE7_queue();
    wait_for_input_event();
  }
  return total_score;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Calculate the endgame rating and optionally display it. */
/* @casm-func addr=0x3680 seg=0x0000 size=997 cc=far-caller locals="int16_t rating, uint8_t saved_palette_head[12], uint8_t line_buffer[80], int16_t difficulty_factor, uint8_t title_buffer[80], uint8_t reserved_b2[2], int16_t cur_y, struct Ovl05ScoreSprite far *sprite, int16_t saved_palette_mode, int16_t rank_index, int16_t score, int16_t rank_level, int16_t name_end_offset, uint8_t palette_head[12], uint8_t palette_buffer[756], int16_t text_color" label=ovl_05_thunk_1F9C */
int16_t render_score_result(int16_t draw_flag, int16_t *out_rank) {
  int16_t rating;
  uint8_t saved_palette_head[12];
  uint8_t line_buffer[80];
  int16_t difficulty_factor;
  uint8_t title_buffer[80];
  uint8_t reserved_b2[2];
  int16_t cur_y;
  struct Ovl05ScoreSprite far *sprite;
  int16_t saved_palette_mode, rank_index, score, rank_level, name_end_offset;
  uint8_t palette_head[12];
  uint8_t palette_buffer[756];
  int16_t text_color;
  int16_t value;
  rank_level = -1;
  rating = 0;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (sprite = (struct Ovl05ScoreSprite far *)dos_make_far_ptr(zero, zero)));
    if (out_rank == (int16_t *)(uintptr_t)zero) goto prepare_score_palette;
  }
  *out_rank = -1;
prepare_score_palette:
  saved_palette_mode = palette_mode;
  palette_mode = 0;
  if (/* @casm form=or */ (score = calculate_endgame_score(draw_flag)) > 0) goto calculate_difficulty_factor;
return_rating:
  /* @casm pad=nop */ return rating;
calculate_difficulty_factor:
  value = (uint8_t)difficulty;
  value += 4;
  difficulty_factor = value;
  if (difficulty >= DIFFICULTY_GOVERNOR) {
    /* @casm form=inc */ ++value;
    difficulty_factor = value;
  }
  if (difficulty >= DIFFICULTY_VICEROY) {
    /* @casm form=inc */ ++difficulty_factor;
  }
  if (score == 0) goto finalize_rating;
  rating = difficulty_factor * score / 100;
  rank_index = 1;
test_rank_threshold:
  {
    /* @casm loc=cx */ int16_t level;
    value = rank_index;
    level = value;
    value = value * level / 3;
    if (value >= rating) { goto next_rank_threshold; }
    /* @casm form=dec */ --level;
    rank_level = level;
  }
next_rank_threshold:
  /* @casm form=inc */ ++rank_index;
  if (rank_index <= 24) goto test_rank_threshold;
finalize_rating:
  rating >>= 1;
  value = rank_level;
  if (value > 23) {
    value = 23;
  }
  rank_level = value;
  if (out_rank != 0) {
    *out_rank = value;
  }
  if (rank_level < 0) {
    /* @casm branch=near */ goto return_rating;
  }
  if (draw_flag == 0) {
    /* @casm branch=near */ goto return_rating;
  }
  if ((ovl05_game_flags_lo & 16) != 0) {
    /* @casm branch=near */ goto return_rating;
  }
  ovl_27_thunk_1FDE__far_191F_0FDE();
  crt_strcpy(line_buffer, ovl05_score_prefix);
  if (rank_level < 9) {
    crt_strcat(line_buffer, &ovl05_zero_digit_str);
  }
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)line_buffer, (/* @casm form=inc */ rank_level + 1)));
  clear_screen_and_set_viewport();
  if (/* @casm form=or */ load_report_image(ovl05_woodpan2_name, screen_height, screen_width, report_surface_offset, report_surface_segment, 0, (uint8_t __far *)palette_buffer) != 0) {
    (/* @casm form=sub-zero */ fill_report_surface(0, screen_height, screen_width, report_surface_offset, report_surface_segment));
    /* @casm pad=nop */ goto load_score_sprite;
  }
  report_upload_vga_palette((uint8_t __far *)palette_buffer);
load_score_sprite:
  {
    /* @casm loc=cx */ uint8_t *copy_dst;
    (/* @casm order=rtl */ crt_memcpy((copy_dst = saved_palette_head), palette_head, 12));
  }
  active_palette_offset = (int16_t)(uintptr_t)palette_buffer;
  active_palette_segment = (int16_t)dos_get_ss();
  sprite = (/* @casm form=sub-zero */ report_load_score_sprite(line_buffer, 0));
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    active_palette_segment = zero;
    active_palette_offset = zero;
  }
  crt_memcpy(palette_head, saved_palette_head, 12);
  report_upload_vga_palette((uint8_t __far *)palette_buffer);
  cur_y = 5;
  ovl_24_thunk_1928__far_191F_0928(ovl05_game_section_name, ovl05_exploits_section);
  ovl_23_thunk_0416(0, (uint8_t __far *)(report_data_0000 + (display_lookup_primary_index * PLAYER_STRIDE) + 0x5426));
  advance_turn_inner_18B9E(0, (int32_t)rating);
  rank_index = 0;
draw_exploit_header:
  ovl_24_thunk_191C__far_191F_091C();
  ovl_23_thunk_1910__far_191F_0910(ovl05_text_scratch, line_buffer);
  report_draw_centered_text(line_buffer, 0, VGA_SCREEN_WIDTH, cur_y, 0xfc);
  {
    int16_t line_height = (uint8_t)ovl05_font_89e[0];
    /* @casm form=inc */ ++line_height;
    cur_y += line_height;
  }
  /* @casm form=inc */ ++rank_index;
  if (rank_index < 3) goto draw_exploit_header;
  ovl_24_thunk_1928__far_191F_0928(report_data_0000, ovl05_score_section);
  rank_index = 0;
  goto test_comparison_row;
draw_comparison_row:
  {
    value = -1;
    {
      /* @casm loc=cl */ uint8_t glyph_height = ovl05_font_89e[0];
      value -= (/* @casm loc=cx */ (uint16_t)glyph_height);
    }
    {
      /* @casm loc=cx */ int16_t cx_value = rank_index;
      /* @casm form=inc */ ++cx_value;
      value = value * cx_value;
    }
    value += 0xc3;
    cur_y = value;
  }
  text_color = 0xfe;
  value = rank_level;
  if (rank_index == value) {
    text_color = 0xfc;
  }
  ovl_24_thunk_191C__far_191F_091C();
  crt_strcpy(line_buffer, ovl_24_thunk_1FC4__far_191F_0FC4());
  crt_strcpy(title_buffer, ovl_24_thunk_1FC4__far_191F_0FC4());
  (/* @casm order=rtl */ report_draw_centered_text((uint8_t __far *)line_buffer, 0xa0, 0xa0, cur_y, (uint8_t)text_color));
  /* @casm form=inc */ ++rank_index;
test_comparison_row:
  value = rank_level;
  /* @casm branch=near */ if (rank_index <= value) goto draw_comparison_row;
  ovl_24_thunk_1FB8__far_191F_0FB8();
  {
    uint8_t *name_end;
    name_end = (/* @casm order=rtl */ report_strchr(report_data_0000 + (display_lookup_primary_index * PLAYER_STRIDE) + 0x540e, 32));
    name_end_offset = (int16_t)(uintptr_t)name_end;
    if (/* @casm form=or */ name_end != 0) goto use_leader_name;
    name_end = report_data_0000 + (display_lookup_primary_index * PLAYER_STRIDE) + 0x540e;
    name_end_offset = (int16_t)(uintptr_t)name_end;
  use_leader_name:
    ovl_23_thunk_0416(0, (uint8_t __far *)name_end);
  }
  {
    /* @casm loc=cx */ uint8_t *name_text;
    (/* @casm order=rtl */ ovl_23_thunk_1910__far_191F_0910((name_text = title_buffer), line_buffer));
  }
  (/* @casm order=rtl */ report_draw_centered_text(line_buffer, 0x22, 0x8c, (cur_y = 0x8e), 0xfc));
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  if (/* @casm form=or */ sprite != 0) {
    {
      /* @casm loc=dx */ int16_t sprite_x;
      (/* @casm order=rtl */ report_draw_sprite_scaled((sprite_x = sprite->x_pos), 1, /* @casm form=lea */ &screen_height, 100, sprite->y_pos, sprite));
    }
  }
  if (rank_level >= 23) {
    value = 36;
    /* @casm pad=nop */ goto play_rank_music;
  }
  if (rank_level > 6) {
    value = 37;
    goto play_rank_music;
  }
  value = 33;
play_rank_music:
  report_decode_sound(value);
  copy_screen_to_vga(8);
  ovl_27_thunk_1AAC__far_191F_0AAC();
  drain_AE7_queue();
  wait_for_input_event();
  clear_screen_and_set_viewport();
  report_upload_vga_palette_raw(0xfc00, 0xa000);
  palette_mode = saved_palette_mode;
  goto return_rating;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Load, update, display and save the Hall of Fame. */
/* @casm-func addr=0x3A66 seg=0x0000 size=1362 cc=far-caller locals="int16_t loaded_ok, int16_t display_rank, uint8_t records[252], uint8_t line_buffer_tail[42], uint8_t line_buffer[38], int16_t name_x, int16_t new_rank, int16_t shift_index, int16_t line_y, int16_t rank, struct CrtStream *stream, int16_t value_x, int16_t text_color" label=ovl_05_thunk_1F8E */
void render_hall_of_fame(uint8_t *new_record) {
  /* @casm save=di,si */
  int16_t loaded_ok, display_rank;
  uint8_t records[252];
  /* line_buffer is really 80 bytes (bp-0x150..bp-0x101); it is split so the
    shift copy can address records[-1] at bp-0x12a as a frame-array base
    (lea si,[bp+si-0x12a]); the compiler only folds array+reg, not array+reg+imm. */
  uint8_t line_buffer_tail[42];
  uint8_t line_buffer[38];
  int16_t name_x, new_rank, shift_index, line_y, rank;
  struct CrtStream *stream;
  int16_t value_x, text_color;
  /* Load five 42-byte hall-of-fame records (0xD2 bytes); slot 5 is scratch. */
  loaded_ok = 0;
  {
    struct CrtStream *opened = fwd_04AE_with_zero(&ovl05_hof_filename, (int8_t *)&ovl05_hof_read_mode);
    stream = opened;
    if (/* @casm form=or */ opened == 0) goto clear_records;
    loaded_ok = 1;
    {
      uint16_t got = crt_fread(records, 0xd2, 1, opened);
      if (/* @casm form=or */ got != 0) goto close_input;
      loaded_ok = got;
    }
  }
close_input:
  file_close_impl(stream);
  stream = 0;
clear_records:
  rank = 0;
clear_loop:
  if (loaded_ok != 0) {
    if (rank != 5) goto clear_next;
  }
  {
    int16_t off = rank * 0x2a;
    records[off] = 0;
    {
      int16_t none = -1;
      *(int16_t *)(records + off + 0x18) = none;
      *(int16_t *)(records + off + 0x24) = none;
      *(int16_t *)(records + off + 0x26) = none;
    }
    {
      /* @casm form=sub-zero */ int16_t zero = 0;
      *(int16_t *)(records + off + 0x22) = zero;
      *(int16_t *)(records + off + 0x1e) = zero;
      *(int16_t *)(records + off + 0x20) = zero;
      *(int16_t *)(records + off + 0x1a) = zero;
      *(int16_t *)(records + off + 0x1c) = zero;
    }
  }
clear_next:
  /* @casm form=inc */ ++rank;
  if (rank < 6) goto clear_loop;
  new_rank = -1;
  if (new_record == 0) goto draw_panel;
  rank = 0;
  /* @casm pad=nop */ goto find_rank;
shift_down:
  {
    /* @casm loc=si */ int16_t off = shift_index * 0x2a;
    /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);
    /* @casm loc=si */ uint16_t src_off = (uint16_t)(uintptr_t)(line_buffer_tail + off);
    uint16_t stack_seg = dos_get_ss();
    dos_set_es(stack_seg);
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);
  }
  /* @casm form=dec */ --shift_index;
shift_test:
  {
    int16_t insert_at = rank;
    if (shift_index > insert_at) goto shift_down;
    {
      /* @casm loc=si */ int16_t off = insert_at * 0x2a;
      uint16_t src_ptr = (uint16_t)(uintptr_t)new_record;
      /* @casm loc=di */ uint16_t dst_off = (uint16_t)(uintptr_t)(records + off);
      /* @casm loc=si */ uint16_t src_off = src_ptr;
      dos_set_es(dos_get_ss());
      /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)(uintptr_t)dst_off, (uint16_t *)(uintptr_t)src_off, 21);
    }
  }
  new_rank = rank;
  new_record = 0;
draw_panel:
  if (/* @casm form=or */ draw_wood_panel_resource(ovl05_woodpanl_name, screen_height, screen_width, report_surface_offset, report_surface_segment, 0) == 0) goto draw_title;
  goto close_output;
find_next:
  /* @casm form=inc */ ++rank;
find_rank:
  if (rank >= 6) goto draw_panel;
  {
    uint8_t *candidate = new_record;
    int16_t score = *(int16_t *)(candidate + 0x26);
    int16_t off = rank * 0x2a;
    if (*(int16_t *)(records + off + 0x26) < score) goto insert_here;
  }
  if (rank != 5) goto find_next;
insert_here:
  shift_index = 5;
  /* @casm pad=nop */ goto shift_test;
draw_title:
  (/* @casm order=rtl */ report_draw_centered_dialog_text(find_nth_string_in_buf(ovl05_str_hof_title), 0, VGA_SCREEN_WIDTH, 3, ovl05_text_color_normal, ovl05_text_color_shadow));
  line_y = 16;
  name_x = 10;
  rank = 0;
  goto row_test;
detail_line:
  {
    int16_t off = rank * 0x2a;
    if (*(int16_t *)(records + off + 0x1a) == 0) goto detail_type;
    (/* @casm form=shared-call */ report_append_format(line_buffer, ovl05_str_hof_rebel_word));
    goto detail_tail;
  }
detail_type:
  report_append_format(line_buffer, ovl05_str_hof_viceroy_word);
  ovl_dispatch_52(line_buffer);
  {
    int16_t off = rank * 0x2a;
    report_append_format(line_buffer, (/* @casm order=rtl */ report_type_format(*(int16_t *)(records + off + 0x18))));
  }
  ovl_dispatch_50(line_buffer);
  (/* @casm form=shared-call */ report_append_format(line_buffer, ovl05_str_colonies_label));
detail_tail:
  ovl_dispatch_50(line_buffer);
  report_append_format(line_buffer, ovl05_str_hof_in_word);
  ovl_dispatch_50(line_buffer);
  report_append_format(line_buffer, ovl05_str_hof_year_word);
  ovl_dispatch_50(line_buffer);
  {
    int16_t off = rank * 0x2a;
    (/* @casm order=rtl */ append_int_to_buf(line_buffer, *(int16_t *)(records + off + 0x1e)));
    ovl_dispatch_58(line_buffer);
    report_append_format(line_buffer, ovl05_str_hof_score_word);
    ovl_dispatch_55(line_buffer);
    (/* @casm order=rtl */ append_int_to_buf(line_buffer, *(int16_t *)(records + off + 0x24)));
    (/* @casm order=rtl */ report_draw_dialog_text_colored(line_buffer, value_x, line_y, text_color, ovl05_text_color_shadow));
    {
      int16_t line_height = (uint8_t)ovl05_font_268a[0];
      /* @casm form=inc */ ++line_height;
      /* @casm form=inc */ ++line_height;
      line_y += line_height;
    }
    line_buffer[0] = 0;
    crt_strcat(line_buffer, &ovl05_hof_pct_prefix);
    report_append_format(line_buffer, ovl05_str_hof_rating_word);
    ovl_dispatch_55(line_buffer);
    (/* @casm order=rtl */ append_int_to_buf(line_buffer, *(int16_t *)(records + off + 0x26)));
    ovl_dispatch_5C(line_buffer);
    crt_strcat(line_buffer, &ovl05_hof_pct_suffix);
    (/* @casm order=rtl */ report_draw_centered_dialog_text(line_buffer, 0, VGA_SCREEN_WIDTH, line_y, text_color, ovl05_text_color_shadow));
    {
      int16_t line_height = (uint8_t)ovl05_font_268a[0];
      /* @casm form=inc */ ++line_height;
      line_y += line_height;
    }
  }
row_next:
  /* @casm form=inc */ ++rank;
row_test:
  /* @casm branch=near */ if (rank >= 5) goto finish;
  {
    int16_t shown = rank;
    display_rank = shown;
    if (shown != 4) goto row_record;
    if (new_rank != 5) goto row_record;
    display_rank = 5;
row_record:
    {
      int16_t off = shown * 0x2a;
      if (*(int16_t *)(records + off + 0x18) < 0) goto row_next;
    }
  }
  {
    int16_t color = ovl05_text_color_normal;
    text_color = color;
  }
  {
    int16_t highlighted = new_rank;
    if (display_rank != highlighted) goto row_text;
  }
  {
    int16_t color = ovl05_text_color_highlight;
    text_color = color;
  }
row_text:
  line_y += 4;
  line_buffer[0] = 0;
  (/* @casm order=rtl */ append_int_to_buf(line_buffer, (/* @casm form=inc */ display_rank + 1)));
  ovl_dispatch_58(line_buffer);
  {
    int16_t off = rank * 0x2a;
    {
      /* @casm loc=bx */ int16_t title = *(int16_t *)(records + off + 0x22);
      (/* @casm order=rtl */ report_append_format(line_buffer, ovl05_difficulty_name_ids[title]));
    }
    ovl_dispatch_50(line_buffer);
    crt_strcat(line_buffer, records + off);
    ovl_dispatch_50(line_buffer);
    report_append_format(line_buffer, ovl05_str_of_2de0);
    ovl_dispatch_50(line_buffer);
    if (*(int16_t *)(records + off + 0x1a) == 0) goto row_type;
    report_append_format(line_buffer, ovl05_str_independent_prefix);
    ovl_dispatch_50(line_buffer);
  }
row_type:
  {
    int16_t off = rank * 0x2a;
    report_append_format(line_buffer, (/* @casm order=rtl */ report_type_format(*(int16_t *)(records + off + 0x18))));
    (/* @casm order=rtl */ report_draw_dialog_text_colored(line_buffer, name_x, line_y, text_color, ovl05_text_color_shadow));
    {
      int16_t line_height = (uint8_t)ovl05_font_268a[0];
      /* @casm form=inc */ ++line_height;
      /* @casm form=inc */ ++line_height;
      line_y += line_height;
    }
    {
      int16_t x = name_x;
      x += 0xf;
      value_x = x;
    }
    line_buffer[0] = 0;
    /* @casm branch=near */ if (*(int16_t *)(records + off + 0x1c) == 0) goto detail_line;
    report_append_format(line_buffer, ovl05_str_hof_president_word);
    ovl_dispatch_52(line_buffer);
    (/* @casm order=rtl */ ovl_24_thunk_0422(ovl05_names_file, ovl05_independent_section, *(int16_t *)(records + off + 0x18)));
    (/* @casm form=shared-call order=rtl */ crt_strcat(line_buffer, ovl05_text_scratch));
    goto detail_tail;
  }
finish:
  report_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  drain_AE7_queue();
  wait_for_input_event();
  {
    struct CrtStream *opened = fwd_04AE_with_zero(&ovl05_hof_write_filename, (int8_t *)&ovl05_hof_write_mode);
    stream = opened;
    if (/* @casm form=or */ opened == 0) goto close_output;
    crt_fwrite(records, 0xd2, 1, opened);
  }
close_output:
  if (stream != 0) {
    file_close_impl(stream);
  }
  return;
}
/* Assemble the packed endgame report record. */
/* @casm-func addr=0x3FB8 seg=0x0000 size=113 cc=far-caller locals="int16_t result_copy, int16_t report_result, int16_t score, int16_t difficulty, int16_t state_word_b, int16_t state_word_a, int16_t option_flag, int16_t mode_flag, int16_t selected_nation, uint8_t text_buffer[24], int16_t rank_result" label=ovl_05_thunk_0574 */
void show_endgame_report(void) {
  /* The display veneer consumes the packed frame record beginning at
    text_buffer; the pinned locals preserve its original field layout. */
  int16_t result_copy;
  int16_t report_result;
  int16_t score;
  int16_t difficulty;
  int16_t state_word_b;
  int16_t state_word_a;
  int16_t option_flag;
  int16_t mode_flag;
  int16_t selected_nation;
  uint8_t text_buffer[24];
  int16_t rank_result;
  int16_t record_offset;
  uint8_t flags;
  uint16_t masked_flags;
  int16_t difficulty_value;
  record_offset = display_lookup_primary_index * PLAYER_STRIDE;
  record_offset += 21518;
  crt_strcpy(text_buffer, (uint8_t *)(uintptr_t)record_offset);
  selected_nation = display_lookup_primary_index;
  flags = ovl05_game_flags_lo;
  masked_flags = (uint16_t)flags & 1;
  mode_flag = masked_flags;
  flags = ovl05_game_flags_lo;
  masked_flags = (uint16_t)flags & 8;
  option_flag = masked_flags;
  state_word_a = year;
  state_word_b = autumn;
  difficulty_value = (uint8_t)score_difficulty_byte;
  difficulty = difficulty_value;
  score = (calculate_endgame_score(0));
  report_result = (get_endgame_report_result(1, &rank_result));
  result_copy = rank_result;
  display_endgame_report(text_buffer);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0x3aa label=loc_402A */
/* @casm-thunk target=0x191f:0xf8e label=loc_402F */
/* @casm-thunk target=0x191f:0xf9c label=loc_4034 */
/* @casm-thunk target=0x191f:0xfaa label=loc_4039 */
/* @casm-pad bytes=2 byte=0x00 */
