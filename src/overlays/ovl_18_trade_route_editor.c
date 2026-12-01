/* Readable standalone C99 source for overlay 18 (trade-route creation,
 * selection, cargo editor and deletion; lost-city rumor handler).
 * Original module payload: 7,744 bytes at file offset 0x5FE60.
 * The editor uses relocated route records and the resident dialog/graphics UI.
 * CASM annotations retain Borland register allocation and instruction layout. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void select_trade_route_record(int16_t index);
extern void select_trade_route_stop(int16_t index);
extern int16_t is_trade_colony_accessible(int16_t colony, int16_t unit);
extern int16_t choose_trade_route_colony(int16_t unit, int16_t selection, int16_t exclude_current, int16_t allow_remove);
extern int16_t get_stop_cargo_count(int16_t load_column);
extern void set_stop_cargo_count(int16_t load_column, int16_t count);
extern int16_t get_stop_cargo_type(int16_t cargo_slot);
extern void set_stop_colony(int16_t colony);
extern void remove_trade_route_stop(int16_t index);
extern void remove_route_record_and_reindex_units(int16_t removed);
extern int16_t choose_trade_route_dialog(int16_t filter, int16_t selection, uint8_t *key);
extern int16_t choose_trade_stop_dialog(int16_t selection);
extern void draw_trade_route_editor(void);
extern void choose_or_edit_trade_stop(void);
extern void edit_trade_cargo_column(int16_t load_column);
extern void handle_trade_grid_click(void);
extern void handle_trade_editor_click(void);
extern void edit_trade_route_dialog(int16_t index);
extern void create_trade_route_dialog(void);
extern void delete_trade_route_dialog(void);
extern void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
extern void ovl18_reset_ext_routes(void);
extern int16_t ovl18_get_stop_cargo_ext(int16_t load_column, int16_t index);
extern void ovl18_set_stop_cargo_ext(int16_t load_column, int16_t index, int16_t cargo);
extern uint16_t ovl18_get_stop_cargo_mask(int16_t load_column);
extern void ovl18_set_stop_cargo_mask(int16_t load_column, uint16_t mask);
extern int16_t ovl18_suggest_trade_route(int16_t transport_hint);
extern int16_t ovl18_suggest_into_current_route(void);
#endif
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* Route storage and dialog values are distinct: dialog choices are one-based. */
enum TradeRouteConstants {
  ROUTE_RECORD_BYTES = 74,
  ROUTE_STOP_BYTES = 10,
  ROUTE_TRANSPORT_OFFSET = 32,
  ROUTE_STOP_COUNT_OFFSET = 33,
  ROUTE_STOPS_OFFSET = 34,
  ROUTE_NEXT_STOP_OFFSET = 44,
  ROUTE_STOP_COUNTS_OFFSET = 2,
  ROUTE_STOP_LOAD_OFFSET = 3,
  ROUTE_STOP_UNLOAD_OFFSET = 6,
  ROUTE_CARGO_TYPE_COUNT = 16,
  ROUTE_CARGO_NIBBLE_MASK = 15,
  ROUTE_CARGO_HIGH_NIBBLE_MASK = 240,
  ROUTE_MAX_STOPS = 4,
  ROUTE_MAX_COUNT = 12,
  ROUTE_CARGO_SLOTS_PER_COLUMN = 6,
  ROUTE_EUROPE = 999,
  ROUTE_REMOVE_STOP = 1000,
  ROUTE_DIALOG_PREVIOUS = 997,
  ROUTE_DIALOG_NEXT = 998,
  ROUTE_DIALOG_EUROPE = 1000,
  ROUTE_DIALOG_REMOVE = 1001,
  ROUTE_TABLE_SEGMENT = 0x1B22
};

/* Resident string IDs at DS:93DE, including the sea/land captions. */
enum TradeRouteLabel {
  ROUTE_LABEL_TITLE = 0,
  ROUTE_LABEL_NAME = 1,
  ROUTE_LABEL_TYPE = 2,
  ROUTE_LABEL_SEA = 3,
  ROUTE_LABEL_LAND = 4,
  ROUTE_LABEL_STOP = 5,
  ROUTE_LABEL_UNLOAD = 6,
  ROUTE_LABEL_LOAD = 7,
  ROUTE_LABEL_REMOVE = 8
};

/* Screen coordinates shared by drawing and hit testing. */
enum TradeRouteGrid {
  ROUTE_GRID_TOP = 61,
  ROUTE_GRID_BOTTOM = 141,
  ROUTE_GRID_ROW_HEIGHT = 20,
  ROUTE_GRID_UNLOAD_X = 115,
  ROUTE_GRID_LOAD_X = 198,
  ROUTE_UNLOAD_ICON_X = 125,
  ROUTE_LOAD_ICON_X = 208,
  ROUTE_NAME_TOP = 25,
  ROUTE_DONE_TOP = 170,
  ROUTE_CARGO_SPRITE_BASE = 23,
  ROUTE_CARGO_SPRITE_WIDTH_OFFSET = 0x152
};

/* Additional game codes used here (see src/lua/defs.lua). */
enum RouteUnitCode {
  UNIT_TYPE_COLONIST = 0,
  UNIT_TYPE_PIONEER = 2,
  UNIT_TYPE_SCOUT = 5,
  UNIT_ORDER_NONE = 0,
  UNIT_ORDER_SENTRY = 2,
  FATHER_BIT_DE_SOTO = 7
};

/* Numeric suffixes of the resident lost-city rumor text resources. */
enum RumorOutcome {
  RUMOR_FOUNTAIN = 1,
  RUMOR_TREASURE = 2,
  RUMOR_GOLD = 3,
  RUMOR_BURIAL_MOUND = 4,
  RUMOR_VANISH = 5,
  RUMOR_NOTHING = 6,
  RUMOR_SMALL_GOLD = 7,
  RUMOR_TRIBAL_CREDIT = 8,
  RUMOR_COLONIST = 9
};

/* Route records live in the original relocated 1B22 segment, not DS.
 * 74-byte record and 10-byte stop layouts corroborated by game_logic.lua;
 * each stop has a colony word, packed loading/unloading counts, and six packed cargo bytes. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct TradeRouteStop {
  int16_t colony_index;
  uint8_t packed_counts;
  uint8_t cargo_bytes[6];
  uint8_t reserved;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct TradeRouteRecord {
  uint8_t name[32];
  uint8_t transport_type;
  uint8_t stop_count;
  struct TradeRouteStop stops[4];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct TradeRouteDialog {
  uint8_t pad_00[2];
  int16_t item_count;
  uint8_t pad_04[6];
  uint8_t flags;
  uint8_t pad_0b[23];
  int16_t row_height;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct RouteFontHeader {
  uint8_t height;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E14 */
extern uint16_t route_offset;
#else
#define route_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E14))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E16 */
extern uint16_t route_segment;
#else
#define route_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E16))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E18 */
extern uint16_t stop_offset;
#else
#define stop_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E18))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E1A */
extern uint16_t stop_segment;
#else
#define stop_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E1A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA15C */
extern int16_t selected_route_index;
#else
#define selected_route_index ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA15C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA15E */
extern int16_t selected_stop_index;
#else
#define selected_stop_index ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA15E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA160 */
extern int16_t route_preview_unit;
#else
#define route_preview_unit ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA160))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t active_nation_word;
#else
#define active_nation_word (active_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern int16_t view_nation_word;
#else
#define view_nation_word (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern uint16_t nation_port_labels[4];
#else
#define nation_port_labels (((uint16_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D42 */
extern uint16_t nation_adjective_labels[4];
#else
#define nation_adjective_labels (((uint16_t *)(void *)(g_dos_ds + 0x8D42)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x93DE */
extern uint16_t route_header_labels[9];
#else
#define route_header_labels (((uint16_t *)(void *)(g_dos_ds + 0x93DE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x93AA */
extern uint16_t prev_next_label;
#else
#define prev_next_label ((((casm_u_u16 *)(void *)(g_dos_ds + 0x93AA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern uint16_t cargo_name_labels[];
#else
#define cargo_name_labels (((uint16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x089E */
extern uint16_t font_offset;
#else
#define font_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x089E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x08A0 */
extern uint16_t font_segment;
#else
#define font_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x08A0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x268A */
extern uint16_t normal_font_offset;
#else
#define normal_font_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x268A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x268C */
extern uint16_t normal_font_segment;
#else
#define normal_font_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x268C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89D */
extern uint8_t route_editor_active;
#else
#define route_editor_active ((*(uint8_t *)(void *)(g_dos_ds + 0xA89D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D69 */
extern int8_t last_route_choice;
#else
#define last_route_choice ((*(int8_t *)(void *)(g_dos_ds + 0x1D69)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DAC */
extern uint16_t surface_offset;
#else
#define surface_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DAC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DAE */
extern uint16_t surface_segment;
#else
#define surface_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DAE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083E */
extern uint16_t sprite_offset;
#else
#define sprite_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x083E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0840 */
extern uint16_t sprite_segment;
#else
#define sprite_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x0840))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9820 */
extern uint8_t route_name_buffer[];
#else
#define route_name_buffer (((uint8_t *)(void *)(g_dos_ds + 0x9820)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x833C */
extern uint8_t route_name_suffix[];
#else
#define route_name_suffix (((uint8_t *)(void *)(g_dos_ds + 0x833C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t game_dialog_group[];
#else
#define game_dialog_group (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CEE */
extern uint8_t sail_port_key[];
#else
#define sail_port_key (((uint8_t *)(void *)(g_dos_ds + 0x1CEE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CF7 */
extern uint8_t travel_place_key[];
#else
#define travel_place_key (((uint8_t *)(void *)(g_dos_ds + 0x1CF7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D03 */
extern uint8_t trade_start_key[];
#else
#define trade_start_key (((uint8_t *)(void *)(g_dos_ds + 0x1D03)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D0E */
extern uint8_t no_routes_key[];
#else
#define no_routes_key (((uint8_t *)(void *)(g_dos_ds + 0x1D0E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D18 */
extern uint8_t no_matching_routes_key[];
#else
#define no_matching_routes_key (((uint8_t *)(void *)(g_dos_ds + 0x1D18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D23 */
extern uint8_t sea_stop_key[];
#else
#define sea_stop_key (((uint8_t *)(void *)(g_dos_ds + 0x1D23)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D2C */
extern uint8_t land_stop_key[];
#else
#define land_stop_key (((uint8_t *)(void *)(g_dos_ds + 0x1D2C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D38 */
extern uint8_t stop_heading_text[];
#else
#define stop_heading_text (((uint8_t *)(void *)(g_dos_ds + 0x1D38)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D53 */
extern uint8_t trade_name_key[];
#else
#define trade_name_key (((uint8_t *)(void *)(g_dos_ds + 0x1D53)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D5D */
extern uint8_t trade_select_key[];
#else
#define trade_select_key (((uint8_t *)(void *)(g_dos_ds + 0x1D5D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D6A */
extern uint8_t too_many_routes_key[];
#else
#define too_many_routes_key (((uint8_t *)(void *)(g_dos_ds + 0x1D6A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D8C */
extern uint8_t new_route_name_key[];
#else
#define new_route_name_key (((uint8_t *)(void *)(g_dos_ds + 0x1D8C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D96 */
extern uint8_t trade_delete_key[];
#else
#define trade_delete_key (((uint8_t *)(void *)(g_dos_ds + 0x1D96)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E14 address-space=far */
extern struct TradeRouteRecord *selected_route;
#else
#define selected_route (((struct TradeRouteRecord *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E16), CASM_DS_U16(0x9E14))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E18 address-space=far */
extern struct TradeRouteStop *selected_stop;
#else
#define selected_stop (((struct TradeRouteStop *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E1A), CASM_DS_U16(0x9E18))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x089E address-space=far */
extern struct RouteFontHeader *route_font;
#else
static struct RouteFontHeader * route_font = 0;
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1590 seg=0x0000 cc=far-caller */
extern void call_select_trade_route(int16_t index);
#else
#define call_select_trade_route select_trade_route_record
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1595 seg=0x0000 cc=far-caller */
extern int16_t call_choose_trade_route(int16_t filter, int16_t selected, uint8_t *key);
#else
#define call_choose_trade_route choose_trade_route_dialog
#endif
#ifdef __CASM__
/* @casm-stub addr=0x159A seg=0x0000 cc=far-caller */
extern int16_t call_choose_route_colony(int16_t unit, int16_t selected, int16_t exclude_current, int16_t allow_remove);
#else
#define call_choose_route_colony choose_trade_route_colony
#endif
#ifdef __CASM__
/* @casm-stub addr=0x159F seg=0x0000 cc=far-caller */
extern void call_edit_trade_route(int16_t index);
#else
#define call_edit_trade_route edit_trade_route_dialog
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15A4 seg=0x0000 cc=far-caller */
extern void call_delete_route_stop(int16_t index);
#else
#define call_delete_route_stop remove_trade_route_stop
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15A9 seg=0x0000 cc=far-caller */
extern void call_select_route_stop(int16_t index);
#else
#define call_select_route_stop select_trade_route_stop
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15AE seg=0x0000 cc=far-caller */
extern int16_t call_read_route_cargo(int16_t cargo_slot);
#else
#define call_read_route_cargo get_stop_cargo_type
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15B3 seg=0x0000 cc=far-caller */
extern int16_t call_read_route_cargo_count(int16_t load_column);
#else
#define call_read_route_cargo_count get_stop_cargo_count
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15B8 seg=0x0000 cc=far-caller */
extern int16_t call_choose_route_cargo(uint8_t *key);
#else
#define call_choose_route_cargo ovl_18_thunk_271C
#endif
/* @casm-stub addr=0x15BD seg=0x0000 cc=far-caller */
extern void call_write_route_cargo(int16_t cargo_slot, int16_t cargo);
#ifdef __CASM__
/* @casm-stub addr=0x15C2 seg=0x0000 cc=far-caller */
extern void call_set_route_stop_colony(int16_t colony);
#else
#define call_set_route_stop_colony set_stop_colony
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15C7 seg=0x0000 cc=far-caller */
extern void call_edit_route_cargo_column(int16_t load_column);
#else
#define call_edit_route_cargo_column edit_trade_cargo_column
#endif
/* @casm-stub addr=0x15CC seg=0x0000 cc=far-caller */
extern uint8_t far *call_route_stop_name(int16_t index);
#ifdef __CASM__
/* @casm-stub addr=0x15D1 seg=0x0000 cc=far-caller */
extern int16_t call_route_colony_eligible(int16_t colony, int16_t unit);
#else
#define call_route_colony_eligible is_trade_colony_accessible
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15D6 seg=0x0000 cc=far-caller */
extern void call_draw_trade_route(void);
#else
#define call_draw_trade_route draw_trade_route_editor
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15DB seg=0x0000 cc=far-caller */
extern void call_handle_route_grid_click(void);
#else
#define call_handle_route_grid_click handle_trade_grid_click
#endif
/* @casm-stub addr=0x15E0 seg=0x0000 cc=far-caller */
extern uint8_t far *call_route_cargo_address(int16_t cargo_slot);
#ifdef __CASM__
/* @casm-stub addr=0x15E5 seg=0x0000 cc=far-caller */
extern void call_handle_route_editor_click(void);
#else
#define call_handle_route_editor_click handle_trade_editor_click
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15EA seg=0x0000 cc=far-caller */
extern void call_edit_route_stop(void);
#else
#define call_edit_route_stop choose_or_edit_trade_stop
#endif
#ifdef __CASM__
/* @casm-stub addr=0x15EF seg=0x0000 cc=far-caller */
extern void call_write_route_cargo_count(int16_t load_column, int16_t count);
#else
#define call_write_route_cargo_count set_stop_cargo_count
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=ax,bx,dx */
extern struct TradeRouteDialog far *open_route_dialog(uint8_t *key, uint8_t *group, int16_t flags);
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx note="The same resident entry with BX staged before AX." */
extern struct TradeRouteDialog far *open_route_dialog_group_first(uint8_t *group, uint8_t *key, int16_t flags);
/* @casm-stub addr=0x1A1F:0x0998 cc=far-caller reg-args=ax,bx,dx */
extern int16_t show_route_message(uint8_t *key, uint8_t *group, int16_t flags);
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t show_route_message_group_first(uint8_t *group, uint8_t *key, int16_t flags);
/* @casm-stub addr=0x0D1D:0x1154 cc=far-caller note="The second far pointer is stored as relocated offset and segment words." */
extern int16_t compare_route_name_words(uint8_t far *name, uint16_t route_offset_word, uint16_t route_segment_word);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller note="The second far pointer is a typed near source plus its DS segment." */
extern uint8_t far *copy_route_caption_words(uint8_t far *destination, uint8_t *source, uint16_t source_segment);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void add_route_dialog_item(struct TradeRouteDialog far *dialog, uint8_t far *caption, int16_t choice);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t run_route_dialog(struct TradeRouteDialog far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void free_route_dialog(struct TradeRouteDialog far *dialog);
/* Wordwise dialog handles preserve the original initialization order. */
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void add_route_dialog_item_words(uint16_t offset, uint16_t segment, uint8_t far *caption, int16_t choice);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t run_route_dialog_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void free_route_dialog_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x08EC cc=far-caller */
extern void highlight_route_choice_words(uint16_t offset, uint16_t segment, int16_t choice);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void disable_route_choice_words(uint16_t offset, uint16_t segment, int16_t choice, int16_t disabled);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void append_route_label(uint8_t *dst, uint16_t resource_id);
/* @casm-stub addr=0x181F:0x0114 cc=far-caller */
extern int16_t route_measure_text_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t draw_route_text(uint8_t far *text, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void draw_route_centered(uint8_t far *text, int16_t x, int16_t width, int16_t y, int16_t color);
#ifdef __CASM__
/* @casm-mem addr=0x1D74 */
extern uint8_t route_type_key[];
#else
#define route_type_key (((uint8_t *)(void *)(g_dos_ds + 0x1D74)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D7E */
extern uint8_t route_names_key[];
#else
#define route_names_key (((uint8_t *)(void *)(g_dos_ds + 0x1D7E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D89 */
extern uint8_t route_duplicate_suffix[];
#else
#define route_duplicate_suffix (((uint8_t *)(void *)(g_dos_ds + 0x1D89)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DA2 */
extern uint8_t route_delete_confirm_key[];
#else
#define route_delete_confirm_key (((uint8_t *)(void *)(g_dos_ds + 0x1DA2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D3D */
extern uint8_t cargo_load_key[];
#else
#define cargo_load_key (((uint8_t *)(void *)(g_dos_ds + 0x1D3D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1D47 */
extern uint8_t cargo_unload_key[];
#else
#define cargo_unload_key (((uint8_t *)(void *)(g_dos_ds + 0x1D47)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern uint16_t route_limit_arg;
#else
#define route_limit_arg ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB2 */
extern uint16_t route_limit_arg_high;
#else
#define route_limit_arg_high ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9CB2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DC6 */
extern uint8_t rumor_visits;
#else
#define rumor_visits ((*(uint8_t *)(void *)(g_dos_ds + 0x1DC6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DC7 */
extern uint8_t rumor_recruits;
#else
#define rumor_recruits ((*(uint8_t *)(void *)(g_dos_ds + 0x1DC7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t rumor_random_seed;
#else
#define rumor_random_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DAE */
extern uint8_t rumor_result_key[];
#else
#define rumor_result_key (((uint8_t *)(void *)(g_dos_ds + 0x1DAE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DB7 */
extern uint8_t burial_result_key[];
#else
#define burial_result_key (((uint8_t *)(void *)(g_dos_ds + 0x1DB7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DBE */
extern uint8_t burial_penalty_key[];
#else
#define burial_penalty_key (((uint8_t *)(void *)(g_dos_ds + 0x1DBE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F5E */
extern uint16_t rumor_dialog_mode;
#else
#define rumor_dialog_mode ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1F5E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CD2 */
extern uint8_t rumor_event_scratch;
#else
#define rumor_event_scratch ((*(uint8_t *)(void *)(g_dos_ds + 0x9CD2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t rumor_nation_limit[4];
#else
#define rumor_nation_limit (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543E */
extern uint8_t rumor_nation_status[];
#else
#define rumor_nation_status (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x30)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DB8 */
extern int16_t rumor_nearby_distance;
#else
#define rumor_nearby_distance ((*(int16_t *)(void *)&nearest_colony_distance))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0D2C cc=far-caller */
extern void ovl04_rumor_step(int16_t mode, int16_t value);
#else
extern void show_europe_trade_confirmation(int16_t lost_city, int16_t fountain);
#define ovl04_rumor_step show_europe_trade_confirmation
#endif
/* @casm-stub addr=0x1A1F:0x07C4 cc=far-caller */
extern void set_route_dialog_font(uint16_t offset, uint16_t segment, uint16_t style);
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0120 cc=far-callee reg-args=bx,ax,dx note="Stage the group in BX before the key in AX and caption in DX." */
extern int16_t route_dialog_text_input(uint8_t *group, uint8_t *key, uint8_t *caption, int16_t maximum);
#else
extern int16_t run_dialog_with_override_impl(uint8_t *file, uint8_t *value, uint8_t *section, uint16_t extra);
#define route_dialog_text_input run_dialog_with_override_impl
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x09AE cc=far-caller */
extern void set_dialog_numeric_arg(int16_t argument, int32_t value);
#else
#define set_dialog_numeric_arg advance_turn_inner_18B9E
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0438 cc=far-caller */
extern void set_dialog_resource_arg(int16_t argument, uint16_t resource);
#else
#define set_dialog_resource_arg draw_related_18628
#endif
/* C drafts referring to the far array use the original relocated segment
 * 1B22:0000. The on-disk segment constant is link-relative (loader adjusts it).
 * The dialog descriptor is a prefix view (only fields 2, 0A and 22 observed). */
#ifdef __CASM__
/* @casm-mem addr=0x2E16 */
extern uint16_t route_done_label;
#else
#define route_done_label ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E16))->v))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x047A cc=far-caller */
extern void route_editor_initial_hook(void);
#else
#define route_editor_initial_hook set_music_driver
#endif
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void route_poll_mouse_input(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=dx,ax */
extern void route_wait_mouse_release(int16_t active, int16_t mode);
/* @casm-stub addr=0x0D1D:0x08F6 cc=far-caller */
extern int16_t route_name_count(uint8_t *token);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void seed_game_random(uint16_t seed);
#else
#define seed_game_random call_palette_update
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x03FE cc=far-caller reg-args=bx */
extern int16_t route_delete_confirmation(uint8_t *key);
#else
#define route_delete_confirmation runtime_thunk_far_call
#endif

/* Byte-offset views used when the original code has already scaled a record
 * index. Keep these alongside the typed views to preserve the 8086 address
 * calculation and far-pointer load order. */
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t unit_type_bytes[];
#else
#define unit_type_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t unit_x_bytes[];
#else
#define unit_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t unit_y_bytes[];
#else
#define unit_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t unit_owner_bytes[];
#else
#define unit_owner_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t unit_profession_bytes[];
#else
#define unit_profession_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_bytes[];
#else
#define unit_order_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 */
extern uint8_t unit_type_capacity_bytes[];
#else
#define unit_type_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t player_control_bytes[];
#else
#define player_control_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 */
extern uint8_t colony_x_bytes[];
#else
#define colony_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D47 */
extern uint8_t colony_y_bytes[];
#else
#define colony_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D48 */
extern uint8_t colony_name_bytes[];
#else
#define colony_name_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D60 */
extern uint8_t colony_nation_bytes[];
#else
#define colony_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D62 */
extern uint8_t colony_production_flags_bytes[];
#else
#define colony_production_flags_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1C)))
#endif

#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
#define EXT_ROUTE_MAX_COUNT 64
#define EXT_ROUTE_MAX_CARGO 16

typedef struct {
  uint16_t unload_mask;
  uint16_t load_mask;
  uint8_t unload_list[16];
  uint8_t unload_count;
  uint8_t load_list[16];
  uint8_t load_count;
  uint8_t synced;
  int16_t mirror_colony;
  uint8_t mirror_packed;
} ExtStopCargo;

static struct TradeRouteRecord ext_trade_routes[EXT_ROUTE_MAX_COUNT - ROUTE_MAX_COUNT];
static ExtStopCargo ext_stop_cargo[EXT_ROUTE_MAX_COUNT][ROUTE_MAX_STOPS];

static uint16_t ext_get_route_segment(void) {
  dos_load_es_offset(&ext_trade_routes[0]);
  return dos_get_es();
}

static struct TradeRouteRecord *ext_route_ptr(int16_t idx) {
  if (idx < 0 || idx >= EXT_ROUTE_MAX_COUNT) return 0;
  if (idx < ROUTE_MAX_COUNT) {
    return (struct TradeRouteRecord *)(void *)dos_make_far_ptr(
        ROUTE_TABLE_SEGMENT, (uint16_t)(idx * ROUTE_RECORD_BYTES));
  }
  return &ext_trade_routes[idx - ROUTE_MAX_COUNT];
}

void ovl18_reset_ext_routes(void) {
  crt_memset_and_labs((uint8_t *)ext_trade_routes, 0, sizeof(ext_trade_routes));
  crt_memset_and_labs((uint8_t *)ext_stop_cargo, 0, sizeof(ext_stop_cargo));
}

static void ext_rebuild_masks(ExtStopCargo *es) {
  int i;
  es->unload_mask = 0;
  es->load_mask = 0;
  for (i = 0; i < (int)es->unload_count && i < 16; ++i) {
    es->unload_mask |= (uint16_t)(1U << (es->unload_list[i] & 15U));
  }
  for (i = 0; i < (int)es->load_count && i < 16; ++i) {
    es->load_mask |= (uint16_t)(1U << (es->load_list[i] & 15U));
  }
}

static void ext_mirror_stop_to_stock(int16_t r, int16_t s) {
  struct TradeRouteRecord *rec;
  struct TradeRouteStop *st;
  ExtStopCargo *es;
  int i;
  uint8_t uc, lc;
  if (r < 0 || r >= EXT_ROUTE_MAX_COUNT || s < 0 || s >= ROUTE_MAX_STOPS) return;
  rec = ext_route_ptr(r);
  if (!rec) return;
  st = &rec->stops[s];
  es = &ext_stop_cargo[r][s];
  uc = (es->unload_count > 6U) ? 6U : es->unload_count;
  lc = (es->load_count > 6U) ? 6U : es->load_count;
  st->packed_counts = (uint8_t)((lc << 4) | (uc & 15U));
  for (i = 0; i < 6; ++i) st->cargo_bytes[i] = 0;
  for (i = 0; i < (int)uc; ++i) {
    uint8_t c = (uint8_t)(es->unload_list[i] & 15U);
    int b = 3 + (i >> 1);
    if (i & 1) st->cargo_bytes[b] = (uint8_t)((st->cargo_bytes[b] & 0x0FU) | (c << 4));
    else st->cargo_bytes[b] = (uint8_t)((st->cargo_bytes[b] & 0xF0U) | c);
  }
  for (i = 0; i < (int)lc; ++i) {
    uint8_t c = (uint8_t)(es->load_list[i] & 15U);
    int b = (i >> 1);
    if (i & 1) st->cargo_bytes[b] = (uint8_t)((st->cargo_bytes[b] & 0x0FU) | (c << 4));
    else st->cargo_bytes[b] = (uint8_t)((st->cargo_bytes[b] & 0xF0U) | c);
  }
  ext_rebuild_masks(es);
  es->synced = 1;
  es->mirror_colony = st->colony_index;
  es->mirror_packed = st->packed_counts;
}

static ExtStopCargo *ext_ensure_stop_synced(int16_t r, int16_t s) {
  struct TradeRouteRecord *rec;
  struct TradeRouteStop *st;
  ExtStopCargo *es;
  int i;
  if (r < 0 || r >= EXT_ROUTE_MAX_COUNT || s < 0 || s >= ROUTE_MAX_STOPS) return 0;
  es = &ext_stop_cargo[r][s];
  rec = ext_route_ptr(r);
  if (!rec) return es;
  st = &rec->stops[s];
  if (!es->synced || es->mirror_colony != st->colony_index || es->mirror_packed != st->packed_counts) {
    uint8_t uc = (uint8_t)(st->packed_counts & 15U);
    uint8_t lc = (uint8_t)((st->packed_counts >> 4) & 15U);
    if (uc > 6U) uc = 6U;
    if (lc > 6U) lc = 6U;
    es->unload_count = uc;
    es->load_count = lc;
    for (i = 0; i < (int)uc; ++i) {
      uint8_t b = st->cargo_bytes[3 + (i >> 1)];
      es->unload_list[i] = (i & 1) ? (uint8_t)(b >> 4) : (uint8_t)(b & 15U);
    }
    for (i = 0; i < (int)lc; ++i) {
      uint8_t b = st->cargo_bytes[i >> 1];
      es->load_list[i] = (i & 1) ? (uint8_t)(b >> 4) : (uint8_t)(b & 15U);
    }
    ext_rebuild_masks(es);
    es->synced = 1;
    es->mirror_colony = st->colony_index;
    es->mirror_packed = st->packed_counts;
  }
  return es;
}

int16_t ovl18_get_stop_cargo_ext(int16_t load_column, int16_t index) {
  ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
  if (!es || index < 0 || index >= 16) return 0;
  return load_column ? (int16_t)es->load_list[index] : (int16_t)es->unload_list[index];
}

void ovl18_set_stop_cargo_ext(int16_t load_column, int16_t index, int16_t cargo) {
  ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
  if (!es || index < 0 || index >= 16) return;
  if (load_column) es->load_list[index] = (uint8_t)(cargo & 15);
  else es->unload_list[index] = (uint8_t)(cargo & 15);
  ext_mirror_stop_to_stock(selected_route_index, selected_stop_index);
}

uint16_t ovl18_get_stop_cargo_mask(int16_t load_column) {
  ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
  if (!es) return 0;
  return load_column ? es->load_mask : es->unload_mask;
}

void ovl18_set_stop_cargo_mask(int16_t load_column, uint16_t mask) {
  ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
  int c, n = 0;
  if (!es) return;
  for (c = 0; c < 16; ++c) {
    if ((mask & (uint16_t)(1U << c)) != 0U) {
      if (load_column) es->load_list[n++] = (uint8_t)c;
      else es->unload_list[n++] = (uint8_t)c;
    }
  }
  if (load_column) es->load_count = (uint8_t)n;
  else es->unload_count = (uint8_t)n;
  ext_mirror_stop_to_stock(selected_route_index, selected_stop_index);
}
#endif

/* resident image 0x194BE; target 0000:0000. */
/* Select a record in the relocated route table. */
/* @casm-func addr=0x0000 seg=0x0000 size=26 cc=far-caller label=ovl_18_thunk_12CE */
void select_trade_route_record(int16_t index) {
  int16_t record_offset = index;
  selected_route_index = record_offset;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (index >= ROUTE_MAX_COUNT && index < EXT_ROUTE_MAX_COUNT) {
    route_offset = (uint16_t)((index - ROUTE_MAX_COUNT) * ROUTE_RECORD_BYTES);
    route_segment = ext_get_route_segment();
    return;
  }
#endif
  record_offset = record_offset * ROUTE_RECORD_BYTES;
  /* The relocated route array starts at offset zero. */
  record_offset += 0;
  route_offset = record_offset;
  route_segment = ROUTE_TABLE_SEGMENT;
  return;
}

/* resident image 0x19C3A; target 0000:001A. */
/* Select a stop within the current route and cache its far address. */
/* @casm-func addr=0x001A seg=0x0000 size=38 cc=far-caller label=ovl_18_thunk_1A4A */
void select_trade_route_stop(int16_t index) {
  int16_t offset = index;
  /* @casm loc=cx */ int16_t unscaled;
  int16_t segment;
  selected_stop_index = offset;
  unscaled = offset;
  offset <<= 2;
  offset += unscaled;
  offset <<= 1;
  offset += route_offset;
  segment = route_segment;
  offset += ROUTE_STOPS_OFFSET;
  stop_offset = offset;
  stop_segment = segment;
  return;
}

/* resident image 0x1A944; target 0000:0040. */
/* Return the Europe port name or the selected colony name. */
/* @casm-func addr=0x0040 seg=0x0000 size=83 cc=far-caller save-regs=si locals="uint16_t segment_word, int16_t scratch" pad-after=1 label=ovl_18_thunk_2754 */
uint8_t far *get_trade_stop_name(int16_t index) {
  uint16_t segment_word;
  int16_t scratch;
  /* @casm loc=si */ int16_t stop_offset_word = index;
  int16_t value = stop_offset_word;
  uint16_t offset;
  stop_offset_word <<= 2;
  stop_offset_word += value;
  stop_offset_word <<= 1;
  offset = route_offset;
  dos_set_es(route_segment);
  if (dos_es_load16((uint16_t)((uint16_t)(offset + (uint16_t)stop_offset_word) + ROUTE_STOPS_OFFSET)) != ROUTE_EUROPE) goto colony_stop;
  offset = (uint16_t)active_nation_word;
  offset <<= 1;
  {
    uint8_t far *port_name = (/* @casm order=rtl */ find_nth_string_in_buf(*(uint16_t *)((uint8_t *)nation_port_labels + offset)));
#ifdef __CASM__
    segment_word = (uint16_t)((uint32_t)port_name >> 16);
#else
    segment_word = (uint16_t)((uint32_t)(uintptr_t)port_name >> 16);
#endif
    {
#ifdef __CASM__
      /* @casm wide=dx:ax */ uint8_t far *result = (uint8_t far *)dos_make_far_ptr(segment_word, (uint16_t)(uint32_t)port_name);
#else
      uint8_t far *result = (uint8_t far *)dos_make_far_ptr(segment_word, (uint16_t)(uint32_t)(uintptr_t)port_name);
#endif
      return result;
    }
  }
colony_stop:
  stop_offset_word = value;
  stop_offset_word <<= 2;
  stop_offset_word += value;
  stop_offset_word <<= 1;
  value = dos_es_load16((uint16_t)((uint16_t)(offset + (uint16_t)stop_offset_word) + ROUTE_STOPS_OFFSET)) * 202;
  value += 0x5d48;
  segment_word = dos_get_ds();
  {
    /* @casm wide=dx:ax */ uint8_t far *result = (uint8_t far *)dos_make_far_ptr(segment_word, (uint16_t)value);
    return result;
  }
}

/* resident image 0x1A952; target 0000:0094. */
/* @casm-stub addr=0x181F:0x06B4 cc=far-caller note="screen_read_c_nibble with word-staged coordinates" */
extern int16_t route_region_at(int16_t x, int16_t y);
/* Check ownership and land/sea region connectivity for a transport unit. */
/* @casm-func addr=0x0094 seg=0x0000 size=306 cc=far-caller save-regs=si locals="int16_t eligible, int16_t region" label=ovl_18_thunk_2762 */
int16_t is_trade_colony_accessible(int16_t colony, int16_t unit) {
  int16_t eligible, region;
  int16_t value;
  uint16_t index_offset;
  uint16_t saved_offset;
  eligible = 0;
  if (colony != ROUTE_EUROPE) {
    select_colony(colony);
    {
      uint8_t nation = active_nation;
      struct Colony *record = current_colony;
      if (/* @casm form=dir-rm */ record->nation == nation) goto check_unit;
    }
    /* @casm branch=near */ goto done;
  }
check_unit:
  /* @casm branch=near */ if (unit < 0) goto accessible;
  index_offset = unit * UNIT_STRIDE;
  /* @casm branch=near */ if (unit_type_bytes[(uint16_t)index_offset] < UNIT_TYPE_SHIP_MIN) goto land_unit;
  /* @casm branch=near */ if (unit_type_bytes[(uint16_t)index_offset] > UNIT_TYPE_SHIP_MAX) goto land_unit;
  value = check_bounds_2d(unit_x_bytes[(uint16_t)index_offset], unit_y_bytes[(uint16_t)index_offset]);
  if (/* @casm form=or */ value == 0) {
    value = (/* @casm form=shared-call-anchor order=rtl */ route_region_at(/* @casm form=dec */ (map_size_x - 2), 1));
    goto have_region;
  }
  index_offset = unit * UNIT_STRIDE;
  saved_offset = index_offset;
  value = (/* @casm stage=after-push */ find_best_adjacent_terrain(unit_x_bytes[(uint16_t)index_offset], unit_y_bytes[(uint16_t)index_offset]));
  if (/* @casm form=or */ value == 0) {
    value = (/* @casm form=shared-call */ route_region_at(unit_x_bytes[(uint16_t)saved_offset], unit_y_bytes[(uint16_t)saved_offset]));
    /* @casm pad=nop */ goto have_region;
  }
  value = (/* @casm form=shared-call */ route_region_at(best_adjacent_x, best_adjacent_y));
have_region:
  value = (uint8_t)value;
  region = value;
  if (colony != ROUTE_EUROPE) {
    {
      struct Colony *record = current_colony;
      value = find_best_adjacent_terrain(record->x, (/* @casm form=reuse-zero */ (int16_t)record->y));
    }
    if (/* @casm form=or */ value == 0) goto done;
    value = route_region_at(best_adjacent_x, best_adjacent_y);
    if ((uint8_t)value == (uint8_t)region) goto accessible;
    value = eligible;
    return value;
  }
  value = (/* @casm form=shared-call order=rtl */ route_region_at(/* @casm form=dec */ (map_size_x - 2), 1));
  /* @casm pad=nop */ goto compare_region;
land_unit:
  index_offset = unit * UNIT_STRIDE;
  value = route_region_at(unit_x_bytes[(uint16_t)index_offset], unit_y_bytes[(uint16_t)index_offset]);
  value = (uint8_t)value;
  region = value;
  {
    struct Colony *record = current_colony;
    value = (/* @casm form=shared-call */ route_region_at(record->x, record->y));
  }
compare_region:
  if ((uint8_t)value != (uint8_t)region) goto done;
accessible:
  eligible = 1;
done:
  value = eligible;
  return value;
}

/* resident image 0x194E8; target 0000:01C6. */
/* Build a paginated list of eligible colonies, with Europe and removal options. */
/* @casm-func addr=0x01C6 seg=0x0000 size=810 cc=far-caller save-regs=si locals="int16_t page_last, int16_t colony_matches, int16_t page, uint8_t caption[80], int16_t choice, int16_t page_count, uint16_t dialog_segment, uint16_t dialog_offset, int16_t page_capacity, int16_t at_current, int16_t colony_index, int16_t page_first, int16_t visible_index" label=ovl_18_thunk_12F8 */
int16_t choose_trade_route_colony(int16_t unit, int16_t selection, int16_t exclude_current, int16_t allow_remove) {
  int16_t page_last, colony_matches, page;
  uint8_t caption[80];
  int16_t choice, page_count;
  uint16_t dialog_segment, dialog_offset;
  int16_t page_capacity, at_current, colony_index, page_first, visible_index;
  int16_t value;
  uint16_t index_offset;
  /* @casm loc=cx */ int16_t count_value;
  int16_t saved_value;
  uint8_t *group;
  uint8_t *key;
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = (uint16_t)value;
  dialog_offset = (uint16_t)value;
  choice = value;
  colony_matches = value;
  colony_index = value;
  goto count_colonies_cond;
count_colonies_body:
  value = call_route_colony_eligible(value, unit);
  if (/* @casm form=or */ value != 0) {
    /* @casm form=inc */ ++colony_matches;
  }
  /* @casm form=inc */ ++colony_index;
count_colonies_cond:
  value = colony_index;
  if ((int16_t)colony_count > value) goto count_colonies_body;
  page_count = 1;
  page = 0;
  if (colony_matches > 10) {
    value = colony_matches;
    value += 9;
    count_value = 10;
    value = value / count_value;
    page_count = value;
    page_capacity = count_value;
  } else {
    value = colony_matches;
    /* @casm form=inc */ ++value;
    page_capacity = value;
  }
page_loop:
  if (unit >= 0) {
    index_offset = (uint16_t)(unit * UNIT_STRIDE);
    if ((unit_type_bytes[index_offset] >= UNIT_TYPE_SHIP_MIN) && (unit_type_bytes[index_offset] <= UNIT_TYPE_SHIP_MAX)) {
      /* @casm form=lea */ group = game_dialog_group;
      /* @casm form=lea */ key = sail_port_key;
      /* @casm pad=nop */ goto open_colony_dialog;
    }
    /* @casm form=lea */ group = game_dialog_group;
    /* @casm form=lea */ key = travel_place_key;
  } else {
    /* @casm form=lea */ group = game_dialog_group;
    /* @casm form=lea */ key = trade_start_key;
  }
open_colony_dialog:
  {
    /* @casm form=sub-zero */ int16_t flags = 0;
    struct TradeRouteDialog far *opened = open_route_dialog_group_first(group, key, flags);
#ifdef __CASM__
    dialog_offset = (uint16_t)(uint32_t)opened;
    dialog_segment = (uint16_t)((uint32_t)opened >> 16);
    value = (int16_t)(uint16_t)((uint32_t)opened >> 16);
#else
    dialog_offset = (uint16_t)(uint32_t)(uintptr_t)opened;
    dialog_segment = (uint16_t)((uint32_t)(uintptr_t)opened >> 16);
    value = (int16_t)(uint16_t)((uint32_t)(uintptr_t)opened >> 16);
#endif
    value |= (int16_t)dialog_offset;
    /* @casm branch=near */ if (value == 0) goto cleanup;
  }
  value = page_capacity;
  value = (int16_t)(value * page);
  page_first = value;
  value += page_capacity;
  /* @casm form=dec */ --value;
  page_last = value;
  visible_index = 0;
  {
    uint16_t off = dialog_offset;
    dos_set_es(dialog_segment);
    dos_es_store16(off + 34, 10);
    dos_es_store8(off + 10, dos_es_load8(off + 10) | 1);
  }
  if (page > 0) {
    (/* @casm order=rtl */ add_route_dialog_item_words(
        dialog_offset,
        dialog_segment,
        find_nth_string_in_buf(prev_next_label),
        ROUTE_DIALOG_PREVIOUS));
  }
  /* @casm branch=near */ if (unit < 0) goto start_colony_scan;
  index_offset = (uint16_t)(unit * UNIT_STRIDE);
  /* @casm branch=near */ if (unit_type_bytes[index_offset] < UNIT_TYPE_SHIP_MIN) goto start_colony_scan;
  /* @casm branch=near */ if (unit_type_bytes[index_offset] > UNIT_TYPE_SHIP_MAX) goto start_colony_scan;
  value = call_route_colony_eligible(ROUTE_EUROPE, unit);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto start_colony_scan;
  /* @casm branch=near */ if (page != 0) goto inc_europe_visible;
  caption[0] = 0;
  index_offset = (uint16_t)active_nation_word;
  index_offset <<= 1;
  (/* @casm order=rtl */ append_route_label(caption, *(uint16_t *)((uint8_t *)nation_port_labels + index_offset)));
  ovl_dispatch_50(caption);
  ovl_dispatch_5E(caption);
  index_offset = (uint16_t)active_nation_word;
  index_offset <<= 1;
  (/* @casm order=rtl */ append_route_label(caption, *(uint16_t *)((uint8_t *)nation_adjective_labels + index_offset)));
  ovl_dispatch_60(caption);
  add_route_dialog_item_words(dialog_offset, dialog_segment, (uint8_t far *)caption, ROUTE_DIALOG_EUROPE);
  if (selection == ROUTE_EUROPE) {
    highlight_route_choice_words(dialog_offset, dialog_segment, ROUTE_DIALOG_EUROPE);
  }
inc_europe_visible:
  /* @casm form=inc */ ++visible_index;
start_colony_scan:
  colony_index = 0;
  /* @casm pad=nop */ goto colony_scan_cond;
colony_highlight:
  value = selection;
  if (colony_index == value) {
    value = colony_index;
    /* @casm form=inc */ ++value;
    highlight_route_choice_words(dialog_offset, dialog_segment, value);
  }
colony_next_visible:
  /* @casm form=inc */ ++visible_index;
colony_next:
  /* @casm form=inc */ ++colony_index;
colony_scan_cond:
  value = colony_index;
  /* @casm branch=near */ if ((int16_t)colony_count <= value) goto after_colonies;
  value = call_route_colony_eligible(value, unit);
  if (/* @casm form=or */ value == 0) goto colony_next;
  value = visible_index;
  if (page_first > value) goto colony_next_visible;
  if (page_last < value) goto colony_next_visible;
  at_current = 0;
  {
    uint8_t *col_ptr = (uint8_t *)current_colony;
    uint8_t col_x = col_ptr[0];
    saved_value = unit * UNIT_STRIDE;
    if (/* @casm form=dir-rm */ unit_x_bytes[(uint16_t)saved_value] == col_x) {
      col_x = col_ptr[1];
      if (/* @casm form=dir-rm */ unit_y_bytes[(uint16_t)saved_value] == col_x) {
        at_current = 1;
      }
    }
  }
  if (exclude_current == 0) {
    at_current = 0;
  }
  if (at_current != 0) {
    index_offset = (uint16_t)(unit * UNIT_STRIDE);
    if (unit_type_bytes[index_offset] < UNIT_TYPE_SHIP_MIN) goto colony_next_visible;
    if (unit_type_bytes[index_offset] > UNIT_TYPE_SHIP_MAX) goto colony_next_visible;
  }
  value = colony_index;
  /* @casm form=inc */ ++value;
  {
    /* @casm loc=cx */ uint8_t *col_name;
    (/* @casm order=rtl */ add_route_dialog_item_words(
        dialog_offset,
        dialog_segment,
        (uint8_t far *)(col_name = (((uint8_t *)current_colony + 2))),
        (saved_value = value)));
  }
  /* @casm branch=near */ if (at_current == 0) goto colony_highlight;
  disable_route_choice_words(dialog_offset, dialog_segment, saved_value, 1);
  /* @casm pad=nop */ goto colony_next_visible;
after_colonies:
  value = page_count;
  /* @casm form=dec */ --value;
  if (value > page) {
    (/* @casm order=rtl */ add_route_dialog_item_words(
        dialog_offset,
        dialog_segment,
        (/* @casm form=shared-call */ find_nth_string_in_buf(prev_next_label)),
        ROUTE_DIALOG_NEXT));
  } else {
    if (allow_remove != 0) {
      (/* @casm order=rtl */ add_route_dialog_item_words(
          dialog_offset,
          dialog_segment,
          (/* @casm form=shared-call */ find_nth_string_in_buf(route_header_labels[ROUTE_LABEL_REMOVE])),
          ROUTE_DIALOG_REMOVE));
    }
  }
  {
    uint16_t off = dialog_offset;
    dos_set_es(dialog_segment);
    if ((int16_t)dos_es_load16(off + 2) < 1) goto cleanup;
    value = (/* @casm order=rtl */ run_route_dialog_words(off, dos_get_es()));
  }
  choice = value;
  free_route_dialog_words(dialog_offset, dialog_segment);
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = (uint16_t)value;
  dialog_offset = (uint16_t)value;
  if (choice == ROUTE_DIALOG_PREVIOUS) {
    /* @casm form=dec */ --page;
  }
  if (choice == ROUTE_DIALOG_NEXT) {
    /* @casm form=inc */ ++page;
  }
  /* @casm branch=near */ if (choice == ROUTE_DIALOG_PREVIOUS) goto page_loop;
  /* @casm branch=near */ if (choice == ROUTE_DIALOG_NEXT) goto page_loop;
cleanup:
  value = (int16_t)dialog_segment;
  value |= (int16_t)dialog_offset;
  if (value != 0) {
    free_route_dialog_words(dialog_offset, dialog_segment);
  }
  value = choice;
  /* @casm form=dec */ --value;
  return value;
}

/* resident image 0x1A97C; target 0000:04F0. */
/* Locate the packed byte containing a cargo entry in either column. */
/* @casm-func addr=0x04F0 seg=0x0000 size=50 cc=far-caller locals="int16_t unused_offset, int16_t unused_segment" label=ovl_18_thunk_278C */
uint8_t far *get_route_cargo_byte_address(int16_t cargo_slot) {
  int16_t unused_offset, unused_segment; /* Original reserved frame words. */
  int16_t offset;
  uint16_t segment;
  if (cargo_slot >= ROUTE_CARGO_SLOTS_PER_COLUMN) {
    cargo_slot -= ROUTE_CARGO_SLOTS_PER_COLUMN;
    offset = cargo_slot;
    offset >>= 1;
    offset += stop_offset;
    segment = stop_segment;
    offset += ROUTE_STOP_LOAD_OFFSET;
    {
      /* @casm wide=dx:ax */ uint8_t far *address = (uint8_t far *)dos_make_far_ptr(segment, (uint16_t)offset);
      return address;
    }
  }
  offset = cargo_slot;
  offset >>= 1;
  offset += stop_offset;
  segment = stop_segment;
  offset += ROUTE_STOP_UNLOAD_OFFSET;
  {
    /* @casm wide=dx:ax */ uint8_t far *load_address = (uint8_t far *)dos_make_far_ptr(segment, (uint16_t)offset);
    return load_address;
  }
}

/* resident image 0x1A41A; target 0000:0522. */
/* Read the high or low nibble of the stop cargo counts. */
/* @casm-func addr=0x0522 seg=0x0000 size=37 cc=far-caller locals="int16_t unused_word" pad-after=1 label=ovl_18_thunk_222A */
int16_t get_stop_cargo_count(int16_t load_column) {
  int16_t unused_word; /* Original reserved frame word. */
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
    if (es) {
      return load_column != 0 ? (int16_t)es->load_count : (int16_t)es->unload_count;
    }
  }
#endif
  if (load_column != 0)
    return (int8_t)selected_stop->packed_counts >> 4;
  return (int8_t)(selected_stop->packed_counts & ROUTE_CARGO_NIBBLE_MASK);
}

/* resident image 0x1A9A6; target 0000:0548. */
/* Update one cargo count without disturbing the other nibble. */
/* @casm-func addr=0x0548 seg=0x0000 size=50 cc=far-caller label=ovl_18_thunk_27B6 */
void set_stop_cargo_count(int16_t load_column, int16_t count) {
  /* @casm save=none */
  uint16_t stop;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    ExtStopCargo *es = ext_ensure_stop_synced(selected_route_index, selected_stop_index);
    if (es) {
      int16_t c = count;
      if (c < 0) c = 0;
      if (c > EXT_ROUTE_MAX_CARGO) c = EXT_ROUTE_MAX_CARGO;
      if (load_column != 0) es->load_count = (uint8_t)c;
      else es->unload_count = (uint8_t)c;
      ext_mirror_stop_to_stock(selected_route_index, selected_stop_index);
      return;
    }
  }
#endif
  if (load_column != 0) {
    stop = stop_offset;
    dos_set_es(stop_segment);
    dos_es_store8(stop + ROUTE_STOP_COUNTS_OFFSET, dos_es_load8(stop + ROUTE_STOP_COUNTS_OFFSET) & ROUTE_CARGO_NIBBLE_MASK);
    {
      uint8_t packed = (uint8_t)count;
      packed <<= 4;
      dos_es_store8(stop + ROUTE_STOP_COUNTS_OFFSET, dos_es_load8(stop + ROUTE_STOP_COUNTS_OFFSET) | packed);
    }
    return;
  }
  stop = stop_offset;
  dos_set_es(stop_segment);
  dos_es_store8(stop + ROUTE_STOP_COUNTS_OFFSET, dos_es_load8(stop + ROUTE_STOP_COUNTS_OFFSET) & ROUTE_CARGO_HIGH_NIBBLE_MASK);
  {
    uint8_t packed = (uint8_t)count;
    packed &= ROUTE_CARGO_NIBBLE_MASK;
    dos_es_store8(stop + ROUTE_STOP_COUNTS_OFFSET, dos_es_load8(stop + ROUTE_STOP_COUNTS_OFFSET) | packed);
  }
  return;
}

/* resident image 0x1A40C; target 0000:057A. */
/* Extract one four-bit cargo type from a packed stop record. */
/* @casm-func addr=0x057A seg=0x0000 size=47 cc=far-caller locals="uint8_t packed @bp-0x02" pad-after=1 label=ovl_18_thunk_221C */
int16_t get_stop_cargo_type(int16_t cargo_slot) {
  uint8_t packed;
  uint16_t offset;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (cargo_slot >= 0 && cargo_slot < 12) {
    int16_t col = (cargo_slot >= 6) ? 1 : 0;
    int16_t idx = (cargo_slot >= 6) ? (cargo_slot - 6) : cargo_slot;
    return ovl18_get_stop_cargo_ext(col, idx);
  }
#endif
#ifdef __CASM__
  {
    uint8_t far *address = call_route_cargo_address(cargo_slot);
    dos_set_es((uint16_t)((uint32_t)address >> 16));
    offset = (uint16_t)(uint32_t)address;
  }
  {
    uint8_t cargo_byte = dos_es_load8(offset);
    packed = cargo_byte;
  }
#else
  packed = *call_route_cargo_address(cargo_slot);
  (void)offset;
#endif
  if (((uint8_t)cargo_slot & 1) != 0) {
    packed = (uint8_t)(packed >> 4);
    goto done;
  }
  packed &= ROUTE_CARGO_NIBBLE_MASK;
done:
  return packed;
}

/* Resident thunk image 0x1A91A; target 0000:05AA. */
/* Replace one packed cargo type, preserving its neighbor. */
/* @casm-func addr=0x05AA seg=0x0000 size=66 cc=far-caller locals="uint8_t far *cargo_address, uint8_t packed @bp-0x06" label=ovl_18_thunk_272A */
void set_stop_cargo_type(int16_t cargo_slot, int16_t cargo) {
  uint8_t far *cargo_address; /* Reserved original frame slot. */
  uint8_t packed;
  uint16_t offset;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (cargo_slot >= 0 && cargo_slot < 12) {
    int16_t col = (cargo_slot >= 6) ? 1 : 0;
    int16_t idx = (cargo_slot >= 6) ? (cargo_slot - 6) : cargo_slot;
    ovl18_set_stop_cargo_ext(col, idx, cargo);
    return;
  }
#endif
#ifdef __CASM__
  {
    uint8_t far *address = call_route_cargo_address(cargo_slot);
    dos_set_es((uint16_t)((uint32_t)address >> 16));
    offset = (uint16_t)(uint32_t)address;
  }
  {
    uint8_t cargo_byte = dos_es_load8(offset);
    packed = cargo_byte;
    if (((uint8_t)cargo_slot & 1) == 0) goto low_nibble;
    cargo_byte &= ROUTE_CARGO_NIBBLE_MASK;
    {
      /* @casm loc=cl */ uint8_t shifted_cargo = (uint8_t)cargo;
      shifted_cargo <<= 4;
      cargo_byte |= shifted_cargo;
    }
    packed = cargo_byte;
  }
  /* @casm pad=nop */ goto done;
low_nibble:
  packed &= ROUTE_CARGO_HIGH_NIBBLE_MASK;
  packed |= (uint8_t)(cargo & ROUTE_CARGO_NIBBLE_MASK);
done:
  {
    uint8_t loaded_byte = packed;
    dos_es_store8(offset, loaded_byte);
  }
#else
  cargo_address = call_route_cargo_address(cargo_slot);
  packed = *cargo_address;
  if (((uint8_t)cargo_slot & 1) != 0) {
    packed = (uint8_t)((packed & ROUTE_CARGO_NIBBLE_MASK) | ((uint8_t)cargo << 4));
  } else {
    packed = (uint8_t)((packed & ROUTE_CARGO_HIGH_NIBBLE_MASK) | (uint8_t)(cargo & ROUTE_CARGO_NIBBLE_MASK));
  }
  *cargo_address = packed;
  (void)offset;
#endif
  return;
}

/* resident image 0x1A928; target 0000:05EC. */
/* Changing the destination clears both cargo column counts. */
/* @casm-func addr=0x05EC seg=0x0000 size=33 cc=far-caller pad-after=1 label=ovl_18_thunk_2738 */
void set_stop_colony(int16_t colony) {
  int16_t colony_index = colony;
  selected_stop->colony_index = colony_index;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (selected_route_index >= 0 && selected_route_index < EXT_ROUTE_MAX_COUNT &&
      selected_stop_index >= 0 && selected_stop_index < ROUTE_MAX_STOPS) {
    crt_memset_and_labs((uint8_t *)&ext_stop_cargo[selected_route_index][selected_stop_index],
                        0, sizeof(ExtStopCargo));
    ext_stop_cargo[selected_route_index][selected_stop_index].synced = 1;
    ext_stop_cargo[selected_route_index][selected_stop_index].mirror_colony = colony_index;
    ext_stop_cargo[selected_route_index][selected_stop_index].mirror_packed = 0;
  }
#endif
  /* @casm form=reset-sp */ call_write_route_cargo_count(1, 0);
  call_write_route_cargo_count(0, 0);
  return;
}

/* resident image 0x19C2C; target 0000:060E. */
/* Remove a stop, adjust assigned units, and compact the stop list. */
/* @casm-func addr=0x060E seg=0x0000 size=180 cc=far-caller save-regs="di, si" locals="int16_t stop_index, int16_t unit_index, int16_t unused_06, int16_t unused_08" label=ovl_18_thunk_1A3C */
void remove_trade_route_stop(int16_t index) {
  int16_t stop_index, unit_index, unused_06, unused_08;
  int16_t value;
  uint16_t index_offset;
  /* @casm loc=cx */ int16_t count_value;
  unit_index = 0;
  /* @casm pad=nop */ goto unit_cond;
unit_body:
  index_offset = value * UNIT_STRIDE;
  {
    /* @casm loc=cl */ uint8_t count_byte = unit_owner_bytes[(uint16_t)index_offset];
    count_byte &= NATION_INDEX_MASK;
    if (count_byte != active_nation) goto unit_next;
  }
  index_offset = (uint8_t)(unit_type_bytes[(uint16_t)index_offset]);
  count_value = index_offset;
  index_offset <<= 1;
  index_offset += count_value;
  index_offset <<= 1;
  index_offset += count_value;
  index_offset <<= 1;
  if (unit_type_capacity_bytes[(uint16_t)index_offset] != 0) {
    value = get_unit_field15_lo(value);
    if (/* @casm form=dir-rm */ selected_route_index == value) {
      value = get_unit_field15_hi(unit_index);
      if (value >= index) {
        /* @casm form=dec */ --value;
        if (value < 0) {
          value -= value;
        }
        set_unit_field15_hi(unit_index, value);
      }
    }
  }
unit_next:
  /* @casm form=inc */ ++unit_index;
unit_cond:
  value = unit_index;
  if ((int16_t)unit_count > value) goto unit_body;
  value = index;
  stop_index = value;
  /* @casm pad=nop */ goto stop_cond;
stop_body:
  value = stop_index;
  count_value = value;
  value <<= 2;
  value += count_value;
  value <<= 1;
  index_offset += value;
  dos_push_ds();
  {
    /* @casm loc=di form=lea */ uint16_t dst_off = (uint16_t)(index_offset + ROUTE_STOPS_OFFSET);
    /* @casm loc=si form=lea */ uint16_t src_off = (uint16_t)(index_offset + ROUTE_NEXT_STOP_OFFSET);
    dos_ds_from_es();
#ifdef __CASM__
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)dst_off, (uint16_t *)src_off, 5);
#else
    {
      uint16_t _k;
      for (_k = 0; _k < 10u; ++_k) {
        dos_es_store8((uint16_t)(dst_off + _k), dos_es_load8((uint16_t)(src_off + _k)));
      }
    }
#endif
    dos_pop_ds();
  }
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (selected_route_index >= 0 && selected_route_index < EXT_ROUTE_MAX_COUNT &&
      stop_index >= 0 && stop_index + 1 < ROUTE_MAX_STOPS) {
    ext_stop_cargo[selected_route_index][stop_index] =
        ext_stop_cargo[selected_route_index][stop_index + 1];
  }
#endif
  /* @casm form=inc */ ++stop_index;
stop_cond:
  index_offset = route_offset;
  dos_set_es(route_segment);
  value = dos_es_load8(index_offset + ROUTE_STOP_COUNT_OFFSET);
  value = (uint8_t)value;
  /* @casm form=dec */ --value;
  if (value > stop_index) goto stop_body;
  dos_es_store8(index_offset + ROUTE_STOP_COUNT_OFFSET, /* @casm form=dec */ (dos_es_load8(index_offset + ROUTE_STOP_COUNT_OFFSET) - 1));
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD)
  if (dos_es_load8(index_offset + ROUTE_STOP_COUNT_OFFSET) == 0) {
    int16_t u;
    for (u = 0; u < (int16_t)unit_count; ++u) {
      uint16_t uoff = (uint16_t)(u * UNIT_STRIDE);
      if ((unit_owner_bytes[uoff] & NATION_INDEX_MASK) == active_nation &&
          unit_order_bytes[uoff] == UNIT_ORDER_SENTRY &&
          get_unit_field15_lo(u) == selected_route_index) {
        unit_order_bytes[uoff] = UNIT_ORDER_NONE;
        set_unit_field15_hi(u, 0);
      }
    }
  }
#endif
  return;
}
/* Clear or reindex unit assignments before compacting the route table. */
/* @casm-func addr=0x06C2 seg=0x0000 size=211 cc=far-caller save-regs="di, si" locals="int16_t assigned_route, int16_t route_index, int16_t unit_index" */
void remove_route_record_and_reindex_units(int16_t removed) {
  int16_t assigned_route, route_index, unit_index;
  int16_t value;
  uint16_t index_offset;
  int16_t count_value;
  int16_t secondary_value;
  int16_t saved_value;
  unit_index = 0;
  /* @casm pad=nop */ goto unit_cond;
reindex_unit:
  value = removed;
  if (assigned_route > value) {
    value = assigned_route;
    /* @casm form=dec */ --value;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_DELETE_REINDEX)
    set_unit_field15_lo(unit_index, value);
#else
    set_unit_field15_hi(unit_index, value);
#endif
  }
unit_next:
  /* @casm form=inc */ ++unit_index;
unit_cond:
  value = unit_index;
  if ((int16_t)unit_count > value) {
    index_offset = value * UNIT_STRIDE;
    {
      /* @casm loc=cl */ uint8_t count_byte = unit_owner_bytes[(uint16_t)index_offset];
      count_byte &= NATION_INDEX_MASK;
      if (count_byte != active_nation) goto unit_next;
    }
    count_value = index_offset;
    index_offset = (uint8_t)(unit_type_bytes[(uint16_t)index_offset]);
    secondary_value = index_offset;
    index_offset <<= 1;
    index_offset += secondary_value;
    index_offset <<= 1;
    index_offset += secondary_value;
    index_offset <<= 1;
    if (unit_type_capacity_bytes[(uint16_t)index_offset] == 0) goto unit_next;
    saved_value = count_value;
    value = (/* @casm stage=after-push */ get_unit_field15_lo(value));
    assigned_route = value;
    if (value != removed) goto reindex_unit;
    set_unit_field15_lo(unit_index, 0);
    set_unit_field15_hi(unit_index, 0);
    if (unit_order_bytes[(uint16_t)saved_value] != UNIT_ORDER_SENTRY) goto unit_next;
    unit_order_bytes[(uint16_t)saved_value] = UNIT_ORDER_NONE;
    goto unit_next;
  }
  value = removed;
  route_index = value;
  goto route_cond;
route_body:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    struct TradeRouteRecord *dst_r = ext_route_ptr(route_index);
    struct TradeRouteRecord *src_r = ext_route_ptr((int16_t)(route_index + 1));
    if (dst_r && src_r) {
      int k;
      *dst_r = *src_r;
      for (k = 0; k < ROUTE_MAX_STOPS; ++k) {
        ext_stop_cargo[route_index][k] = ext_stop_cargo[route_index + 1][k];
      }
    }
  }
#else
  value = route_index * ROUTE_RECORD_BYTES;
  count_value = value;
  value += ROUTE_RECORD_BYTES;
  secondary_value = ROUTE_TABLE_SEGMENT;
  index_offset = count_value;
  dos_set_es(secondary_value);
  dos_push_ds();
  {
    /* @casm loc=di form=lea-imm16 */ uint16_t dst_off = (uint16_t)(index_offset + 0);
    saved_value = value;
    dos_set_ds(secondary_value);
#ifdef __CASM__
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)dst_off, (uint16_t *)saved_value, 37);
#else
    casm_memcpy_words(
        (uint16_t *)(void *)dos_make_far_ptr(secondary_value, (uint16_t)dst_off),
        (uint16_t *)(void *)dos_make_far_ptr(secondary_value, (uint16_t)saved_value),
        37);
#endif
    dos_pop_ds();
  }
#endif
  /* @casm form=inc */ ++route_index;
route_cond:
  value = trade_route_count;
  /* @casm form=dec */ --value;
  if (value > route_index) goto route_body;
  /* @casm form=dec */ --trade_route_count;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x194CC; target 0000:0796. */
/* List routes, optionally filtered by transport type, and return a route index. */
/* @casm-func addr=0x0796 seg=0x0000 size=371 cc=far-caller save-regs=si locals="int16_t result, uint8_t caption[80], int16_t chosen_item, uint16_t dialog_segment, uint16_t dialog_offset, int16_t matching_count, int16_t route_index" pad-after=1 label=ovl_18_thunk_12DC */
int16_t choose_trade_route_dialog(int16_t filter, int16_t selection, uint8_t *key) {
  int16_t result, chosen_item, matching_count, route_index;
  uint8_t caption[80];
  uint16_t dialog_segment, dialog_offset;
  int16_t value;
  int16_t item;
  uint8_t *group;
  uint8_t *message_key;
  uint8_t transport_type;
  /* @casm loc=bx */ int16_t label_index;
  result = -1;
  matching_count = 0;
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = value;
  dialog_offset = value;
  if ((int16_t)trade_route_count >= 1) goto open_dialog;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (key != trade_delete_key) goto open_dialog;
#endif
  /* @casm form=lea */ group = game_dialog_group;
  /* @casm form=lea */ message_key = no_routes_key;
show_message:
  {
    /* @casm form=sub-zero */ int16_t flags = 0;
    show_route_message_group_first(group, message_key, flags);
  }
  goto cleanup;
open_dialog:
  {
    /* @casm form=lea */ uint8_t *dialog_group = game_dialog_group;
    uint8_t *dialog_key = key;
    /* @casm form=sub-zero */ int16_t flags = 0;
    struct TradeRouteDialog far *opened = open_route_dialog_group_first(dialog_group, dialog_key, flags);
#ifdef __CASM__
    dialog_offset = (uint16_t)(uint32_t)opened;
    dialog_segment = (uint16_t)((uint32_t)opened >> 16);
#else
    dialog_offset = (uint16_t)(uint32_t)(uintptr_t)opened;
    dialog_segment = (uint16_t)((uint32_t)(uintptr_t)opened >> 16);
#endif
    if (/* @casm form=or */ opened != 0) goto init_dialog;
  }
  /* @casm branch=near */ goto cleanup;
init_dialog:
  {
    uint16_t offset = dialog_offset;
    dos_set_es(dialog_segment);
    dos_es_store8(offset + 10, dos_es_load8(offset + 10) | 1);
    dos_es_store16(offset + 34, 10);
  }
  route_index = 0;
  goto test_route;
land_filter:
  /* @casm form=sub-zero */ transport_type = 0;
check_filter:
  {
    uint16_t offset = route_offset;
    dos_set_es(route_segment);
    if (transport_type != dos_es_load8(offset + ROUTE_TRANSPORT_OFFSET)) goto next_route;
  }
add_route:
  caption[0] = 0;
  value = route_index;
  /* @casm form=inc */ ++value;
  {
    /* @casm loc=cx */ uint8_t *caption_address;
#ifdef __CASM__
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(caption_address = caption)), (item = value)));
#else
    append_int_to_buf((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(caption_address = caption)), (item = value));
#endif
  }
  ovl_dispatch_58(caption);
  crt_far_strcat((uint8_t far *)caption, (uint8_t far *)selected_route);
  add_route_dialog_item_words(dialog_offset, dialog_segment, (uint8_t far *)caption, item);
  /* @casm form=inc */ ++matching_count;
  value = route_index;
  if (selection == value) {
    highlight_route_choice_words(dialog_offset, dialog_segment, item);
  }
next_route:
  /* @casm form=inc */ ++route_index;
test_route:
  value = route_index;
  if ((int16_t)trade_route_count > value) {
    call_select_trade_route(value);
    /* @casm branch=near */ if (filter == 0)
      goto add_route;
    /* @casm branch=near */ if (filter != 2) goto land_filter;
    transport_type = 1;
    goto check_filter;
  }
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (key != trade_delete_key && (int16_t)trade_route_count < EXT_ROUTE_MAX_COUNT) {
    static uint8_t suggest_caption[] = "Suggest Smart Route";
    add_route_dialog_item_words(dialog_offset, dialog_segment, (uint8_t far *)suggest_caption, 9999);
    ++matching_count;
  }
#endif
  if (matching_count != 0) goto run_dialog;
  if (filter == 2) {
    value = 1;
    /* @casm pad=nop */ goto compare_type;
  }
  /* @casm form=sub-zero */ value = 0;
compare_type:
  {
    /* @casm loc=cl */ uint8_t route_type = selected_route->transport_type;
    /* @casm loc=cx */ int16_t type = route_type;
    if (value != type) goto other_type;
  }
  label_index = ROUTE_LABEL_SEA;
  /* @casm pad=nop */ goto set_label;
other_type:
  label_index = ROUTE_LABEL_LAND;
set_label:
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, route_header_labels[label_index]));
  /* @casm form=lea */ group = game_dialog_group;
  /* @casm form=lea */ message_key = no_matching_routes_key;
  goto show_message;
run_dialog:
  value = run_route_dialog_words(dialog_offset, dialog_segment);
  chosen_item = value;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (value == 9999) {
    int16_t hint = (filter == 2) ? 1 : ((filter == 1) ? 0 : -1);
    result = ovl18_suggest_trade_route(hint);
    goto cleanup;
  }
#endif
  if (/* @casm form=or */ value > 0) {
    /* @casm form=dec */ --value;
    result = value;
  }
cleanup:
  value = dialog_segment;
  value |= dialog_offset;
  if (value != 0) {
    free_route_dialog_words(dialog_offset, dialog_segment);
  }
  return result;
}

/* resident image 0x194B0; target 0000:090A. */
/* List the stops of the selected route. */
/* @casm-func addr=0x090A seg=0x0000 size=208 cc=far-caller save-regs=si locals="int16_t result, int16_t unused_04, uint16_t dialog_segment, uint16_t dialog_offset, int16_t stop_index" label=ovl_18_thunk_12C0 */
int16_t choose_trade_stop_dialog(int16_t selection) {
  int16_t result, unused_04, stop_index;
  uint16_t dialog_segment, dialog_offset;
  int16_t value;
  int16_t item;
  uint8_t *group;
  uint8_t *key;
  result = -1;
  /* @casm form=sub-zero */ value = 0;
  dialog_segment = value;
  dialog_offset = value;
  {
    uint16_t offset = route_offset;
    dos_set_es(route_segment);
    if (dos_es_load8(offset + ROUTE_TRANSPORT_OFFSET) == 0) goto land_stop;
  }
  /* @casm form=lea */ group = game_dialog_group;
  /* @casm form=lea */ key = sea_stop_key;
  /* @casm pad=nop */ goto open_dialog;
land_stop:
  /* @casm form=lea */ group = game_dialog_group;
  /* @casm form=lea */ key = land_stop_key;
open_dialog:
  {
    /* @casm form=sub-zero */ int16_t flags = 0;
    struct TradeRouteDialog far *opened = open_route_dialog_group_first(group, key, flags);
#ifdef __CASM__
    dialog_offset = (uint16_t)(uint32_t)opened;
    dialog_segment = (uint16_t)((uint32_t)opened >> 16);
    value = (int16_t)(uint16_t)((uint32_t)opened >> 16);
#else
    dialog_offset = (uint16_t)(uint32_t)(uintptr_t)opened;
    dialog_segment = (uint16_t)((uint32_t)(uintptr_t)opened >> 16);
    value = (int16_t)(uint16_t)((uint32_t)(uintptr_t)opened >> 16);
#endif
    value |= (int16_t)dialog_offset;
    if (value == 0) goto cleanup;
  }
  {
    uint16_t offset = dialog_offset;
    dos_set_es(dialog_segment);
    dos_es_store8(offset + 10, dos_es_load8(offset + 10) | 1);
    dos_es_store16(offset + 34, 10);
  }
  stop_index = 0;
  /* @casm pad=nop */ goto test_stop;
next_stop:
  value = stop_index;
  /* @casm form=inc */ ++value;
  (/* @casm order=rtl */ add_route_dialog_item_words(
      dialog_offset,
      dialog_segment,
      call_route_stop_name(stop_index),
      (item = value)));
  value = selection;
  if (stop_index == value) {
    highlight_route_choice_words(dialog_offset, dialog_segment, item);
  }
  /* @casm form=inc */ ++stop_index;
test_stop:
  value = selected_route->stop_count;
  if (value > stop_index) goto next_stop;
  value = run_route_dialog_words(dialog_offset, dialog_segment);
  if (/* @casm form=or */ value > 0) {
    /* @casm form=dec */ --value;
    result = value;
  }
cleanup:
  value = (int16_t)dialog_segment;
  value |= (int16_t)dialog_offset;
  if (value != 0) {
    free_route_dialog_words(dialog_offset, dialog_segment);
  }
  return result;
}

/* resident image 0x1A960; target 0000:09DA. */
/* Screen surface descriptor words: width, height, offset, segment at DS:0x2DA8. */
#ifdef __CASM__
/* @casm-mem addr=0x2DA8 */
extern uint8_t surface_descriptor[];
#else
#define surface_descriptor (((uint8_t *)(void *)(g_dos_ds + 0x2DA8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DA8 */
extern uint16_t surface_width_word;
#else
#define surface_width_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DA8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DAA */
extern uint16_t surface_height_word;
#else
#define surface_height_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DAA))->v))
#endif
/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void draw_route_filled_rect(uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x08BC cc=far-callee reg-args=bx,ax,dx */
extern void draw_route_hline(int16_t y, int16_t x0, int16_t x1, uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x08B2 cc=far-callee reg-args=dx,bx,ax */
extern void draw_route_vline(int16_t y0, int16_t y1, int16_t x, uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void draw_route_sprite(int16_t sprite, uint8_t *surface, int16_t x, int16_t y, uint16_t sprite_offset_word, uint16_t sprite_segment_word);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,dx,bx */
extern void draw_route_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void draw_route_flip_image(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* Render the route header, destination rows, cargo icons, and Done button. */
/* @casm-func addr=0x09DA seg=0x0000 size=1017 cc=far-caller save-regs=si locals="uint8_t caption[80], int16_t cargo_index, int16_t left_x, int16_t row_y, int16_t stop_index, int16_t cargo_type, int16_t text_x, int16_t icon_y, int16_t cargo_count" label=ovl_18_thunk_2770 */
void draw_trade_route_editor(void) {
  uint8_t caption[80];
  int16_t cargo_index, left_x, row_y, stop_index, cargo_type, text_x, icon_y, cargo_count;
  int16_t value;
  /* @casm loc=cx */ int16_t divisor;
  int16_t saved_value;
  uint16_t offset;
  draw_route_filled_rect(34, surface_width_word, surface_height_word, surface_offset, surface_segment);
  (/* @casm order=rtl */ crt_far_strcpy((void far *)caption, find_nth_string_in_buf(route_header_labels[ROUTE_LABEL_TITLE])));
  ovl_dispatch_50(caption);
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  value = (int16_t)(selected_route_index + 1);
#else
  value = (int16_t)route_offset;
  value -= 0;
  divisor = ROUTE_RECORD_BYTES;
  value = value / divisor;
  /* @casm form=inc */ ++value;
#endif
  append_int_to_buf((uint8_t far *)caption, value);
  draw_route_centered((uint8_t far *)caption, 0, VGA_SCREEN_WIDTH, 5, 15);
  caption[0] = 0;
  append_route_label(caption, route_header_labels[ROUTE_LABEL_NAME]);
  ovl_dispatch_50(caption);
  value = (/* @casm order=rtl */ draw_route_text((uint8_t far *)caption, (left_x = 10), 25, 15));
  text_x = value;
  draw_route_text((uint8_t far *)selected_route, value, 25, 15);
  value = route_font->height;
  value += 27;
  row_y = value;
  caption[0] = 0;
  append_route_label(caption, route_header_labels[ROUTE_LABEL_TYPE]);
  ovl_dispatch_50(caption);
  draw_route_text((uint8_t far *)caption, 10, row_y, 15);
  caption[0] = 0;
  {
    uint16_t route_off = route_offset;
    dos_set_es(route_segment);
    offset = (uint16_t)(-(int16_t)(dos_es_load8(route_off + ROUTE_TRANSPORT_OFFSET) < 1));
    offset &= 1;
    offset += 3;
    offset <<= 1;
  }
append_transport:
  (/* @casm order=rtl */ append_route_label(caption, *(uint16_t *)((uint8_t *)route_header_labels + offset)));
  draw_route_text((uint8_t far *)caption, text_x, row_y, 15);
  value = route_font->height;
  value -= 55;
  value = -value;
  row_y = value;
  value = route_measure_text_words(7480, dos_get_ds());
  value += 10;
  text_x = value;
  (/* @casm order=rtl */ draw_route_text(find_nth_string_in_buf(route_header_labels[ROUTE_LABEL_STOP]), value, row_y, 15));
  (/* @casm order=rtl */ draw_route_text(find_nth_string_in_buf(route_header_labels[ROUTE_LABEL_UNLOAD]), ROUTE_UNLOAD_ICON_X, row_y, 15));
  (/* @casm order=rtl */ draw_route_text(find_nth_string_in_buf(route_header_labels[ROUTE_LABEL_LOAD]), ROUTE_LOAD_ICON_X, row_y, 15));
  row_y = ROUTE_GRID_TOP;
  stop_index = 0;
  do {
    {
      int16_t line_y = stop_index * ROUTE_GRID_ROW_HEIGHT;
      line_y += row_y;
      icon_y = line_y;
      /* @casm form=sub-zero */ int16_t x0 = 0;
      int16_t x1 = 319;
      draw_route_hline(line_y, x0, x1, 0, surface_width_word, surface_height_word, surface_offset, surface_segment);
    }
    /* @casm form=inc */ ++stop_index;
  } while (stop_index <= ROUTE_MAX_STOPS);
  {
    int16_t top_y = row_y;
    int16_t bot_y = top_y;
    bot_y += 80;
    int16_t x1 = ROUTE_GRID_UNLOAD_X;
    saved_value = bot_y;
    draw_route_vline(top_y, bot_y, x1, 0, surface_width_word, surface_height_word, surface_offset, surface_segment);
  }
  draw_route_vline(row_y, saved_value, ROUTE_GRID_LOAD_X, 0, surface_width_word, surface_height_word, surface_offset, surface_segment);
  stop_index = 0;
  /* @casm pad=nop */ goto test_stop;
unload_loop:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  value = ovl18_get_stop_cargo_ext(0, cargo_index);
#else
  value = call_read_route_cargo(value);
#endif
  cargo_type = value;
  if (/* @casm form=or */ value >= 0) {
    value += ROUTE_CARGO_SPRITE_BASE;
    {
      /* @casm form=lea */ uint8_t *surf = surface_descriptor;
      int16_t draw_x = text_x;
      draw_route_sprite(value, surf, draw_x, icon_y, sprite_offset, sprite_segment);
    }
    saved_value = cargo_type;
    value = saved_value;
    saved_value <<= 1;
    saved_value += value;
    saved_value <<= 2;
    offset = sprite_offset;
    dos_set_es(sprite_segment);
    value = dos_es_load16((uint16_t)((uint16_t)(offset + (uint16_t)saved_value) + ROUTE_CARGO_SPRITE_WIDTH_OFFSET));
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
    if (cargo_count > 6) {
      int16_t compact = (int16_t)(72 / cargo_count);
      if (compact < 4) compact = 4;
      if (value > compact) value = compact;
    }
#endif
    text_x += value;
  }
  /* @casm form=inc */ ++cargo_index;
test_unload:
  value = cargo_index;
  if (cargo_count > value) goto unload_loop;
  text_x = ROUTE_LOAD_ICON_X;
  value = call_read_route_cargo_count(1);
  cargo_count = value;
  cargo_index = 0;
  goto test_load;
load_loop:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  value = ovl18_get_stop_cargo_ext(1, cargo_index);
#else
  value += ROUTE_CARGO_SLOTS_PER_COLUMN;
  value = call_read_route_cargo(value);
#endif
  cargo_type = value;
  if (/* @casm form=or */ value >= 0) {
    value += ROUTE_CARGO_SPRITE_BASE;
    {
      /* @casm form=lea */ uint8_t *surf = surface_descriptor;
      int16_t draw_x = text_x;
      draw_route_sprite(value, surf, draw_x, icon_y, sprite_offset, sprite_segment);
    }
    saved_value = cargo_type;
    value = saved_value;
    saved_value <<= 1;
    saved_value += value;
    saved_value <<= 2;
    offset = sprite_offset;
    dos_set_es(sprite_segment);
    value = dos_es_load16((uint16_t)((uint16_t)(offset + (uint16_t)saved_value) + ROUTE_CARGO_SPRITE_WIDTH_OFFSET));
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
    if (cargo_count > 6) {
      int16_t compact = (int16_t)(108 / cargo_count);
      if (compact < 5) compact = 5;
      if (value > compact) value = compact;
    }
#endif
    text_x += value;
  }
  /* @casm form=inc */ ++cargo_index;
test_load:
  value = cargo_index;
  if (cargo_count > value) goto load_loop;
  row_y += ROUTE_GRID_ROW_HEIGHT;
  /* @casm form=inc */ ++stop_index;
test_stop:
  value = selected_route->stop_count;
  if (value > stop_index) {
    call_select_route_stop(stop_index);
    caption[0] = 0;
    value = stop_index;
    /* @casm form=inc */ ++value;
    append_int_to_buf((uint8_t far *)caption, value);
    ovl_dispatch_58(caption);
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)caption, call_route_stop_name(stop_index)));
    (/* @casm order=rtl */ draw_route_text(
        (uint8_t far *)caption,
        10,
        (((icon_y = (value = ((row_y + 5)))) + 3)),
        15));
    text_x = ROUTE_UNLOAD_ICON_X;
    value = call_read_route_cargo_count(0);
    cargo_count = value;
    cargo_index = 0;
    /* @casm pad=nop */ goto test_unload;
  }
  draw_route_rect_outline(280, 170, 309, 0, 189, surface_width_word, surface_height_word, surface_offset, surface_segment);
  {
    uint8_t half_h = route_font->height;
    half_h >>= 1;
    value = half_h;
  }
  value -= 180;
  value = -value;
  icon_y = value;
  (/* @casm order=rtl */ draw_route_centered(find_nth_string_in_buf(route_done_label), (text_x = 280), 30, value, 15));
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    static uint8_t suggest_btn[] = "Suggest";
    draw_route_rect_outline(180, 170, 268, 0, 189, surface_width_word, surface_height_word, surface_offset, surface_segment);
    draw_route_centered((uint8_t far *)suggest_btn, 180, 88, value, 14);
  }
#endif
  draw_route_flip_image(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1A998; target 0000:0DD4. */
/* Prefix view: avoids recalculating the first stop address in the original
 * far-pointer call sequence. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct TradeRouteHead {
  uint8_t name_and_type[34];
  int16_t first_stop_colony;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E14 address-space=far */
extern struct TradeRouteHead *selected_route_head;
#else
#define selected_route_head (((struct TradeRouteHead *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E16), CASM_DS_U16(0x9E14))))
#endif
/* Insert, replace, or remove the clicked destination. */
/* @casm-func addr=0x0DD4 seg=0x0000 size=171 cc=far-caller locals="int16_t choice" label=ovl_18_thunk_27A8 */
void choose_or_edit_trade_stop(void) {
  int16_t choice;
  int16_t value;
  /* @casm loc=bx */ uint16_t record_offset;
  value = selected_route->stop_count;
  if (value <= selected_stop_index) {
    selected_stop_index = value;
    call_select_route_stop(value);
    value = (/* @casm order=rtl */ call_choose_route_colony(route_preview_unit, selected_route_head->first_stop_colony, 0, 1));
    choice = value;
    if (/* @casm form=or */ value < 0) goto done;
    if (value == ROUTE_REMOVE_STOP) goto done;
    record_offset = route_offset;
    dos_set_es(route_segment);
    dos_es_store8(record_offset + ROUTE_STOP_COUNT_OFFSET, /* @casm form=inc */ (dos_es_load8(record_offset + ROUTE_STOP_COUNT_OFFSET) + 1));
    (/* @casm form=shared-call */ call_set_route_stop_colony(choice));
    /* @casm pad=nop */ goto done;
  }
  call_select_route_stop(selected_stop_index);
  if (selected_route->stop_count <= (uint8_t)1) goto no_remove;
  value = 1;
  /* @casm pad=nop */ goto choose_colony;
no_remove:
  /* @casm form=sub-zero */ value = 0;
choose_colony:
  value = (/* @casm order=rtl */ call_choose_route_colony(route_preview_unit, selected_stop->colony_index, 0, value));
  if (/* @casm form=or */ value >= 0) {
    if (value != ROUTE_REMOVE_STOP) {
      selected_stop->colony_index = value;
      /* @casm pad=nop */ goto done;
    }
    (/* @casm form=shared-call */ call_delete_route_stop(selected_stop_index));
  }
done:
  call_draw_trade_route();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1A90C; target 0000:0E80. */
/* Offer the sixteen cargo types in the route editor font. */
/* @casm-func addr=0x0E80 seg=0x0000 size=171 cc=far-caller locals="int16_t choice, struct TradeRouteDialog far *dialog, int16_t cargo_index" pad-after=1 label=ovl_18_thunk_271C */
int16_t choose_trade_cargo_dialog(uint8_t *key) {
  int16_t choice, cargo_index;
  struct TradeRouteDialog far *dialog;
  int16_t zero;
  int16_t value;
  set_route_dialog_font(font_offset, font_segment, 0x800);
  /* @casm form=sub-zero */ zero = 0;
  choice = zero;
  {
    struct TradeRouteDialog far *opened = (/* @casm form=lea */ open_route_dialog_group_first(game_dialog_group, key, zero));
    dialog = opened;
    if (/* @casm form=or */ opened == 0) goto cleanup;
  }
  dialog->flags |= 1;
  dialog->row_height = 10;
  cargo_index = 0;
  do {
    (/* @casm order=rtl */ add_route_dialog_item(dialog, find_nth_string_in_buf(cargo_name_labels[cargo_index]), /* @casm form=inc */ (cargo_index + 1)));
    /* @casm form=inc */ ++cargo_index;
  } while (cargo_index < ROUTE_CARGO_TYPE_COUNT);
  choice = run_route_dialog(dialog);
cleanup:
  if (/* @casm form=or */ dialog != 0) {
    free_route_dialog(dialog);
  }
  set_route_dialog_font(normal_font_offset, normal_font_segment, 0x800);
  value = choice;
  /* @casm form=dec */ --value;
  return value;
}

/* resident image 0x1A936; target 0000:0F2C. */
/* Clicking an icon removes that cargo; empty space adds a cargo type. */
/* @casm-func addr=0x0F2C seg=0x0000 size=312 cc=far-caller save-regs=si locals="int16_t cargo_count, int16_t chosen_cargo, int16_t cargo_index, int16_t cargo_base, int16_t shift_index, int16_t cursor_x, int16_t selected_slot, int16_t cargo_type" label=ovl_18_thunk_2746 */
void edit_trade_cargo_column(int16_t load_column) {
  int16_t cargo_count, chosen_cargo, cargo_index, cargo_base;
  int16_t shift_index, cursor_x, selected_slot, cargo_type;
  int16_t value;
  /* @casm loc=cx */ int16_t count_value;
  int16_t saved_value;
  /* @casm loc=bx */ uint16_t offset;
  selected_slot = -1;
  value = selected_route->stop_count;
  /* @casm branch=near */ if (value <= selected_stop_index) goto redraw;
  /* The two columns have six slots each. The original uses unsigned
   * borrow masks to choose the base slot and horizontal origin. */
  value = -(int16_t)((uint16_t)load_column >= 1);
  value &= ROUTE_CARGO_SLOTS_PER_COLUMN;
  cargo_base = value;
  value = (-(int16_t)((uint16_t)load_column < 1)) & 0xffad;
  value += ROUTE_LOAD_ICON_X;
  saved_value = value;
  value = (/* @casm stage=after-push */ call_read_route_cargo_count(load_column));
  cargo_count = value;
  cursor_x = saved_value;
  cargo_index = 0;
  goto test_cargo;
next_cargo:
  if (selected_slot >= 0) goto choose_edit;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  value = ovl18_get_stop_cargo_ext(load_column, cargo_index);
#else
  value += cargo_base;
  value = call_read_route_cargo(value);
#endif
  cargo_type = value;
  value = mouse_x;
  saved_value = cargo_type;
  count_value = saved_value;
  saved_value <<= 1;
  saved_value += count_value;
  saved_value <<= 2;
  offset = sprite_offset;
  dos_set_es(sprite_segment);
  count_value = dos_es_load16(offset + saved_value + ROUTE_CARGO_SPRITE_WIDTH_OFFSET);
  /* @casm form=inc */ ++count_value;
  /* @casm form=inc */ ++count_value;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (cargo_count > 6) {
    int16_t max_w = load_column ? 108 : 72;
    int16_t compact = (int16_t)(max_w / cargo_count);
    if (compact < 4) compact = 4;
    if (count_value > compact) count_value = compact;
  }
#endif
  cursor_x += count_value;
  if (cursor_x > value) {
    value = cargo_index;
    selected_slot = value;
  }
  /* @casm form=inc */ ++cargo_index;
test_cargo:
  value = cargo_index;
  if (cargo_count > value) goto next_cargo;
choose_edit:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if ((selected_slot < 0) && (cargo_count >= EXT_ROUTE_MAX_CARGO)) {
    goto redraw;
  }
#else
  if ((selected_slot < 0) && (cargo_count >= ROUTE_CARGO_SLOTS_PER_COLUMN)) {
    /* @casm branch=near */ goto redraw;
  }
#endif
  if (selected_slot < 0) goto add_cargo;
  value = selected_slot;
  shift_index = value;
  goto test_shift;
shift_cargo:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  ovl18_set_stop_cargo_ext(load_column, shift_index,
                           ovl18_get_stop_cargo_ext(load_column, (int16_t)(shift_index + 1)));
#else
  value = shift_index;
  value += cargo_base;
  count_value = value;
  /* @casm form=inc */ ++value;
  saved_value = count_value;
  value = (/* @casm stage=after-push */ call_read_route_cargo(value));
  call_write_route_cargo(saved_value, value);
#endif
  /* @casm form=inc */ ++shift_index;
test_shift:
  value = cargo_count;
  /* @casm form=dec */ --value;
  if (value > shift_index) goto shift_cargo;
  value = cargo_count;
  /* @casm form=dec */ --value;
  goto write_count;
add_cargo:
  ovl_23_thunk_0416(0, call_route_stop_name(selected_stop_index));
  if (load_column != 0) {
    value = (/* @casm form=shared-call order=rtl */ call_choose_route_cargo(cargo_load_key));
  } else {
    value = (/* @casm form=shared-call order=rtl */ call_choose_route_cargo(cargo_unload_key));
  }
  cargo_type = value;
  if (/* @casm form=or */ value < 0) goto redraw;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  ovl18_set_stop_cargo_ext(load_column, cargo_count, value);
#else
  (/* @casm order=rtl */ call_write_route_cargo(cargo_count + cargo_base, value));
#endif
  value = cargo_count;
  /* @casm form=inc */ ++value;
write_count:
  call_write_route_cargo_count(load_column, value);
redraw:
  call_draw_trade_route();
  return;
}

/* resident image 0x1A96E; target 0000:1064. */
/* Translate the mouse position into a stop row and editor column. */
/* @casm-func addr=0x1064 seg=0x0000 size=110 cc=far-caller locals="int16_t unused_02, int16_t column" label=ovl_18_thunk_277E */
void handle_trade_grid_click(void) {
  int16_t unused_02, column;
  int16_t value = mouse_y;
  /* @casm loc=cx */ int16_t divisor;
  value -= ROUTE_GRID_TOP;
  divisor = ROUTE_GRID_ROW_HEIGHT;
  value = value / divisor;
  if (value > 3) {
    value = 3;
  }
  call_select_route_stop(value);
  column = 0;
  if (mouse_x >= ROUTE_GRID_UNLOAD_X) {
    column = 1;
  }
  if (mouse_x >= ROUTE_GRID_LOAD_X) {
    column = 2;
  }
  value = column;
  /* @casm pad=nop */ goto test_column;
edit_stop:
  call_edit_route_stop();
  return;
edit_cargo:
  if (column == 2) {
    value = 1;
    /* @casm pad=nop */ goto call_edit;
  }
  /* @casm form=sub-zero */ value = 0;
call_edit:
  (/* @casm form=keep-sp */ call_edit_route_cargo_column(value));
  return;
test_column:
  if (/* @casm form=or */ value == 0) goto edit_stop;
  /* @casm form=dec */ --value;
  /* @casm flags=reuse */ if (value >= 0) {
    /* @casm form=dec */ --value;
    /* @casm flags=reuse */ if (value <= 0)
      goto edit_cargo;
  }
  return;
}

/* resident image 0x1A98A; target 0000:10D2. */
/* Dispatch grid, name field, and Done button clicks. */
/* @casm-func addr=0x10D2 seg=0x0000 size=137 cc=far-caller locals="uint8_t caption[80]" pad-after=1 label=ovl_18_thunk_279A */
void handle_trade_editor_click(void) {
  uint8_t caption[80];
  int16_t value;
  if ((mouse_y >= ROUTE_GRID_TOP) && (mouse_y < ROUTE_GRID_BOTTOM)) {
    call_handle_route_grid_click();
    /* @casm pad=nop */ return;
  }
  if (mouse_y >= ROUTE_NAME_TOP) {
    value = (uint8_t)route_font->height;
    value <<= 1;
    value += 29;
    if (value > mouse_y) {
      crt_far_strcpy((void far *)caption, (uint8_t far *)selected_route);
      value = (/* @casm form=lea */ route_dialog_text_input(game_dialog_group, trade_name_key, caption, 31));
      if (/* @casm form=or */ value != 0) goto done;
      crt_far_strcpy((uint8_t far *)selected_route, (void far *)route_name_buffer);
      call_draw_trade_route();
      return;
    }
  }
  if (mouse_y >= ROUTE_DONE_TOP) {
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
    if (mouse_x >= 180 && mouse_x <= 268) {
      if (ovl18_suggest_into_current_route() >= 0) {
        call_draw_trade_route();
      }
      return;
    }
#endif
    route_editor_active = 0;
  }
done:
  return;
}

/* resident image 0x1957E; target 0000:115C. */
/* Run the editor with a temporary transport unit for accessibility checks. */
/* @casm-func addr=0x115C seg=0x0000 size=243 cc=far-caller locals="int16_t tile_x, int16_t unused_04, int16_t unused_06" pad-after=1 label=ovl_18_thunk_138E */
void edit_trade_route_dialog(int16_t index) {
  int16_t tile_x, unused_04, unused_06;
  int16_t value;
  uint16_t offset;
  if (index < 0) {
    value = (/* @casm order=rtl */ call_choose_trade_route(0, (int16_t)last_route_choice, trade_select_key));
    index = value;
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto done;
  }
  last_route_choice = (int8_t)index;
  call_select_trade_route(index);
  call_select_route_stop(0);
  offset = stop_offset;
  dos_set_es(stop_segment);
  if (dos_es_load16(offset) == ROUTE_EUROPE) {
    value = active_nation_word;
    value -= 20;
    tile_x = value;
  } else {
    offset = dos_es_load16(offset) * 202;
    value = (uint8_t)colony_x_bytes[offset];
    tile_x = value;
    value = (uint8_t)colony_y_bytes[offset];
  }
  value = (/* @casm order=rtl */ ovl_07_thunk_21CA__far_1A1F_01CA(selected_route->transport_type, tile_x, value, active_nation_word));
  route_preview_unit = value;
  call_draw_trade_route();
  route_editor_active = 1;
  route_editor_initial_hook();
poll_loop:
  select_music_for_state();
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    route_poll_mouse_input(zero);
  }
  value = check_key_pressed();
  if (/* @casm form=or */ value == 0) goto check_click;
  value = read_key();
  goto check_key;
exit_editor:
  route_editor_active = 0;
  /* @casm pad=nop */ goto check_click;
check_key:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if (value == 's' || value == 'S') {
    if (ovl18_suggest_into_current_route() >= 0) {
      call_draw_trade_route();
    }
    goto check_click;
  }
#endif
  value -= KEY_ENTER;
  if (value == 0) goto exit_editor;
  value -= 14; /* KEY_ESCAPE - KEY_ENTER */
  if (value == 0) goto exit_editor;
check_click:
  if (mouse_click_event != 0) {
    call_handle_route_editor_click();
  }
  {
    int16_t active_flag = (int8_t)route_editor_active;
    int16_t dx_flag = active_flag;
    /* @casm form=sub-zero */ int16_t zero = 0;
    route_wait_mouse_release(dx_flag, zero);
  }
  if (route_editor_active != 0) goto poll_loop;
  value = unit_count;
  /* @casm form=dec */ --value;
  delete_unit_from_array(value);
  init_display_and_redraw();
done:
  return;
}

/* resident image 0x1958C; target 0000:1250. */
/* Choose the transport and name, initialize two stops, and open the editor. */
/* @casm-func addr=0x1250 seg=0x0000 size=566 cc=far-caller save-regs=si locals="int16_t random_choice, int16_t route_index, uint8_t caption[80], int16_t first_colony, int16_t alternatives, int16_t duplicate_name, int16_t retry_index, int16_t sea_route, int16_t duplicate_found, int16_t route_type, int16_t scratch_64" label=ovl_18_thunk_139C */
void create_trade_route_dialog(void) {
  int16_t random_choice, route_index;
  uint8_t caption[80];
  int16_t first_colony, alternatives, duplicate_name, retry_index;
  int16_t sea_route, duplicate_found, route_type, scratch_64;
  int16_t value;
  int16_t offset;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  if ((int16_t)trade_route_count >= EXT_ROUTE_MAX_COUNT) {
    route_limit_arg = EXT_ROUTE_MAX_COUNT;
#else
  if ((int16_t)trade_route_count >= ROUTE_MAX_COUNT) {
    route_limit_arg = ROUTE_MAX_COUNT;
#endif
    route_limit_arg_high = 0;
    {
      /* @casm form=lea */ uint8_t *group = game_dialog_group;
      /* @casm form=lea */ uint8_t *key = too_many_routes_key;
      /* @casm form=sub-zero */ int16_t flags = 0;
      show_route_message_group_first(group, key, flags);
    }
    return;
  }
  set_dialog_numeric_arg(0, 1);
  value = call_choose_route_colony(-1, -1, 0, 0);
  first_colony = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto done;
  offset = value * COLONY_STRIDE;
  value = find_best_adjacent_terrain(colony_x_bytes[(uint16_t)offset], colony_y_bytes[(uint16_t)offset]);
  if (/* @casm form=or */ value != 0) {
    {
      /* @casm form=lea */ uint8_t *group = game_dialog_group;
      /* @casm form=lea */ uint8_t *key = route_type_key;
      /* @casm form=sub-zero */ int16_t flags = 0;
      value = show_route_message_group_first(group, key, flags);
    }
    route_type = value;
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto done;
    if (value != 1) {
      /* @casm form=sub-zero */ value = 0;
    }
  }
  sea_route = value;
  value = first_colony * COLONY_STRIDE;
  {
    uint8_t *name = colony_name_bytes + value;
    copy_route_caption_words((uint8_t far *)caption, name, dos_get_ds());
  }
  value = ovl_24_thunk_1928__far_191F_0928(game_dialog_group, route_names_key);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto edit_name;
  ovl_dispatch_50(caption);
  random_choice = route_name_count(ovl_24_thunk_191C__far_191F_091C());
  seed_game_random(rumor_random_seed);
  alternatives = random_in_range(1, random_choice);
  retry_index = 0;
  goto check_suffix;
next_suffix:
  ovl_24_thunk_191C__far_191F_091C();
  /* @casm form=inc */ ++retry_index;
check_suffix:
  value = alternatives;
  if (retry_index < value) goto next_suffix;
  crt_far_strcat((uint8_t far *)caption, (uint8_t far *)route_name_suffix);
  duplicate_name = 0;
check_duplicate:
  /* @casm form=sub-zero */ value = 0;
  duplicate_found = value;
  retry_index = value;
  goto test_duplicate;
change_suffix:
  {
    uint16_t length = crt_near_string_length(caption);
    uint16_t end = length;
    /* @casm form=inc */ ++*(caption + end - 1);
  }
advance:
  /* @casm form=inc */ ++retry_index;
test_duplicate:
  if (duplicate_found == 0) {
    value = retry_index;
    if ((int16_t)trade_route_count > value) {
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
      {
        struct TradeRouteRecord *existing = ext_route_ptr(value);
        int16_t cmp = 1;
        if (existing) {
          uint16_t k = 0;
          cmp = 0;
          while (caption[k] || existing->name[k]) {
            if (caption[k] != existing->name[k]) { cmp = 1; break; }
            ++k;
            if (k >= 32u) break;
          }
        }
        value = cmp;
      }
#else
      value *= ROUTE_RECORD_BYTES;
      value += 0;
      value = compare_route_name_words((uint8_t far *)caption, value, ROUTE_TABLE_SEGMENT);
#endif
      if (/* @casm form=or */ value != 0) goto advance;
      duplicate_found = 1;
      if (duplicate_name != value) goto change_suffix;
      crt_strcat(caption, route_duplicate_suffix);
      duplicate_name = 1;
      goto advance;
    }
  }
  if (duplicate_found != 0) goto check_duplicate;
edit_name:
  value = (/* @casm form=lea */ route_dialog_text_input(game_dialog_group, new_route_name_key, caption, 31));
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto done;
  value = trade_route_count;
  route_index = value;
  call_select_trade_route(value);
  crt_far_strcpy((uint8_t far *)selected_route, (uint8_t far *)route_name_buffer);
  {
    uint8_t transport = (uint8_t)sea_route;
    uint16_t route = route_offset;
    dos_set_es(route_segment);
    dos_es_store8(route + ROUTE_TRANSPORT_OFFSET, transport);
    dos_es_store8(route + ROUTE_STOP_COUNT_OFFSET, 2);
  }
  call_select_route_stop(0);
  call_set_route_stop_colony(first_colony);
  set_dialog_numeric_arg(0, 2);
  value = call_choose_route_colony(-1, -1, 0, 0);
  first_colony = value;
  if (/* @casm form=or */ value >= 0) {
    call_select_route_stop(1);
    call_set_route_stop_colony(first_colony);
    /* @casm form=inc */ ++trade_route_count;
    call_edit_trade_route(route_index);
  }
done:
  return;
}

/* resident image 0x19570; target 0000:1486. */
/* Confirm deletion, reindex assignments, and compact remaining route records. */
/* @casm-func addr=0x1486 seg=0x0000 size=265 cc=far-caller save-regs="di, si" locals="int16_t selected, int16_t copy_index, int16_t unit_index" label=ovl_18_thunk_1380 */
void delete_trade_route_dialog(void) {
  int16_t selected, copy_index, unit_index;
  int16_t value;
  uint16_t index_offset;
  int16_t count_value;
  int16_t segment_value;
  /* @casm loc=si */ int16_t source_offset;
  value = call_choose_trade_route(0, 0, trade_delete_key);
  selected = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto done;
  call_select_trade_route(value);
  ovl_23_thunk_0416(0, (uint8_t far *)selected_route);
  {
    /* @casm form=lea */ uint8_t *key = route_delete_confirm_key;
    value = route_delete_confirmation(key);
  }
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value != 0) goto done;
  unit_index = 0;
  goto unit_cond;
reindex_unit:
  value = selected;
  if (copy_index > value) {
    /* @casm form=dec */ --copy_index;
    value = set_unit_field15_lo(unit_index, copy_index);
  }
unit_next:
  /* @casm form=inc */ ++unit_index;
unit_cond:
  value = unit_index;
  if ((int16_t)unit_count > value) {
    index_offset = value * UNIT_STRIDE;
    index_offset = (uint8_t)(unit_type_bytes[(uint16_t)index_offset]);
    value = index_offset;
    index_offset <<= 1;
    index_offset += value;
    index_offset <<= 1;
    index_offset += value;
    index_offset <<= 1;
    if (unit_type_capacity_bytes[(uint16_t)index_offset] == 0) goto unit_next;
    value = get_unit_field15_lo(unit_index);
    copy_index = value;
    if (value != selected) goto reindex_unit;
    value = set_unit_field15_lo(unit_index, 0);
    value = set_unit_field15_hi(unit_index, 0);
    {
      int16_t record_offset = unit_index * UNIT_STRIDE;
      if (unit_order_bytes[(uint16_t)record_offset] != UNIT_ORDER_SENTRY) goto unit_next;
      unit_order_bytes[(uint16_t)record_offset] = UNIT_ORDER_NONE;
    }
    goto unit_next;
  }
  value = selected;
  copy_index = value;
  goto route_cond;
route_body:
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
  {
    struct TradeRouteRecord *dst_r = ext_route_ptr(copy_index);
    struct TradeRouteRecord *src_r = ext_route_ptr((int16_t)(copy_index + 1));
    if (dst_r && src_r) {
      int k;
      *dst_r = *src_r;
      for (k = 0; k < ROUTE_MAX_STOPS; ++k) {
        ext_stop_cargo[copy_index][k] = ext_stop_cargo[copy_index + 1][k];
      }
    }
  }
#else
  value = copy_index * ROUTE_RECORD_BYTES;
  count_value = value;
  value += ROUTE_RECORD_BYTES;
  segment_value = ROUTE_TABLE_SEGMENT;
  index_offset = count_value;
  dos_set_es(segment_value);
  dos_push_ds();
  {
    /* @casm loc=di form=lea-imm16 */ uint16_t dst_off = (uint16_t)(index_offset + 0);
    source_offset = value;
    dos_set_ds(segment_value);
#ifdef __CASM__
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words((uint16_t *)dst_off, (uint16_t *)source_offset, 37);
#else
    casm_memcpy_words(casm_ds_u16_ptr((uint16_t)(dst_off)), casm_ds_u16_ptr((uint16_t)(source_offset)), 37);
#endif
    dos_pop_ds();
  }
#endif
  /* @casm form=inc */ ++copy_index;
route_cond:
  value = trade_route_count;
  /* @casm form=dec */ --value;
  if (value > copy_index) goto route_body;
  /* @casm form=dec */ --trade_route_count;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0x2ce label=thunk_select_trade_route */
/* @casm-thunk target=0x191f:0x2dc label=thunk_choose_trade_route */
/* @casm-thunk target=0x191f:0x2f8 label=thunk_choose_route_colony */
/* @casm-thunk target=0x191f:0x38e label=thunk_edit_trade_route */
/* @casm-thunk target=0x191f:0xa3c label=thunk_delete_route_stop */
/* @casm-thunk target=0x191f:0xa4a label=thunk_select_route_stop */
/* @casm-thunk target=0x1a1f:0x21c label=thunk_read_route_cargo */
/* @casm-thunk target=0x1a1f:0x22a label=thunk_read_route_cargo_count */
/* @casm-thunk target=0x1a1f:0x71c label=thunk_choose_route_cargo */
/* @casm-thunk target=0x1a1f:0x72a label=thunk_write_route_cargo */
/* @casm-thunk target=0x1a1f:0x738 label=thunk_set_route_stop_colony */
/* @casm-thunk target=0x1a1f:0x746 label=thunk_edit_route_cargo_column */
/* @casm-thunk target=0x1a1f:0x754 label=thunk_route_stop_name */
/* @casm-thunk target=0x1a1f:0x762 label=thunk_route_colony_eligible */
/* @casm-thunk target=0x1a1f:0x770 label=thunk_draw_trade_route */
/* @casm-thunk target=0x1a1f:0x77e label=thunk_handle_route_grid_click */
/* @casm-thunk target=0x1a1f:0x78c label=thunk_route_cargo_address */
/* @casm-thunk target=0x1a1f:0x79a label=thunk_handle_route_editor_click */
/* @casm-thunk target=0x1a1f:0x7a8 label=thunk_edit_route_stop */
/* @casm-thunk target=0x1a1f:0x7b6 label=thunk_write_route_cargo_count */
/* resident image 0x1A368; target 015F:0004. */
/* Per-nation colony-count bytes; original access is [BX-0x6D68]. */
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t rumor_nation_colonies[4];
#else
#define rumor_nation_colonies (((uint8_t *)(void *)(((uint8_t *)(void *)census_owned_colonies))))
#endif
/* Nation records (316 bytes each); gold dword at +0 via [BX-0x77CE]. */
#ifdef __CASM__
/* @casm-mem addr=0x8832 */
extern uint8_t rumor_nation_gold_bytes[];
#else
#define rumor_nation_gold_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2A)))
#endif
/* Resolve a rumor roll, apply scout/father bonuses, and present the outcome. */
/* @casm-func addr=0x15F4 seg=0x0000 size=2121 cc=far-caller save-regs="di, si" locals="int16_t redraw_mode, int16_t terrain_eligible, int16_t outcome, int16_t interactive, int16_t chance_roll, int16_t tile_changed, int16_t terrain, int16_t gold_reward, int16_t nearby_result, int16_t created_unit, int16_t repeat_index, uint8_t message_key[20], int16_t reroll_floor, int16_t father_bonus, int16_t tribe_index, int16_t profession, int16_t scout_skill, int16_t tribe_credit, int16_t reward_kind, int16_t answer, int16_t scratch" label=ovl_18_thunk_2178 */
void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y) {
  int16_t redraw_mode, terrain_eligible, outcome, interactive, chance_roll;
  int16_t tile_changed, terrain, gold_reward, nearby_result, created_unit;
  int16_t repeat_index;
  uint8_t message_key[20];
  int16_t reroll_floor, father_bonus;
  /* @casm init=uninit */ int16_t tribe_index;
  int16_t profession, scout_skill;
  int16_t tribe_credit, reward_kind, answer, scratch;
  int16_t value;
  uint16_t record_offset;
  int16_t calculation;
  /* @casm loc=dx */ int16_t factor;
  int16_t reward_rolls;
  int16_t additional_rolls;
  answer = 1;
  /* @casm form=sub-zero */ value = 0;
  tile_changed = value;
  tribe_credit = value;
  gold_reward = value;
  father_bonus = value;
  profession = value;
  redraw_mode = value;
  reroll_floor = value;
  value = view_nation_word;
  if ((/* @casm form=dir-rm */ active_nation_word == value) && (active_nation_word < EUROPEAN_NATION_COUNT)) {
    record_offset = (uint16_t)(active_nation_word * PLAYER_STRIDE);
    if (player_control_bytes[record_offset] == PLAYER_CONTROL_HUMAN) {
      interactive = 1;
      /* @casm pad=nop */ goto check_scout;
    }
  }
  interactive = 0;
check_scout:
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  scratch = (int16_t)record_offset;
  if (unit_type_bytes[record_offset] == UNIT_TYPE_SCOUT) {
    value = 1;
  } else {
    /* @casm form=sub-zero */ value = 0;
  }
  scout_skill = value;
  if ((/* @casm form=or */ value != 0) && (unit_profession_bytes[record_offset] == PROF_SEASONED_SCOUT)) {
    /* @casm form=inc */ ++value;
    scout_skill = value;
  }
  value = get_nation_bit_flag(active_nation_word, FATHER_BIT_DE_SOTO);
  if ((/* @casm form=or */ value != 0) && (scout_skill != 0)) {
    father_bonus = 1;
    /* @casm form=inc */ ++scout_skill;
  }
  /* @casm form=inc */ ++rumor_visits;
  seed_game_random(rumor_random_seed);
reroll_outcome:
  value = random_in_range(RUMOR_FOUNTAIN, RUMOR_COLONIST);
  outcome = value;
  calculation = reroll_floor;
  /* @casm form=inc */ ++calculation;
  if (calculation > 3) {
    calculation = 3;
  }
  reroll_floor = calculation;
  if (calculation < value) {
    calculation = value;
  }
  outcome = calculation;
  value = random_in_range(1, 100);
  calculation = scout_skill;
  factor = calculation;
  calculation <<= 2;
  calculation += factor;
  calculation <<= 1;
  value += calculation;
  chance_roll = value;
  value = get_terrain_type_ex(tile_x, tile_y);
  terrain = value;
  if (outcome == RUMOR_VANISH) {
    value = scout_skill;
    /* @casm form=inc */ ++value;
    value = random_in_range(1, value);
    /* @casm form=dec */ --value;
    if (value != 0) {
      if (father_bonus != 0) goto reroll_outcome;
      outcome = RUMOR_NOTHING;
    }
  }
  if (outcome == RUMOR_TRIBAL_CREDIT) {
    value = scout_skill;
    /* @casm form=inc */ ++value;
    value = random_in_range(1, value);
    /* @casm form=dec */ --value;
    if (value != 0) {
      /* @casm branch=near */ if (father_bonus != 0) goto reroll_outcome;
      outcome = RUMOR_NOTHING;
    }
  }
  if (outcome != RUMOR_FOUNTAIN) goto check_treasure_roll;
  if (terrain < 24) {
    {
      uint8_t t_low = (uint8_t)terrain;
      t_low &= 7;
      if ((int8_t)t_low < 4) goto fountain_terrain_ineligible;
    }
    terrain_eligible = 1;
    goto check_fountain_visits;
  }
fountain_terrain_ineligible:
  terrain_eligible = 0;
check_fountain_visits:
  if (terrain_eligible != 0) {
    if (rumor_visits >= 4) goto check_fountain_option;
  }
  if (father_bonus == 0) {
    if (chance_roll <= 10) {
      outcome = RUMOR_VANISH;
      /* @casm pad=nop */ goto check_fountain_option;
    }
    outcome = RUMOR_NOTHING;
  }
check_fountain_option:
  if (((uint8_t)game_options & 1) != 0) {
    outcome = RUMOR_TREASURE;
  }
check_treasure_roll:
  /* @casm branch=near */ if (outcome != RUMOR_TREASURE) goto check_tribal_credit;
  if ((terrain != 27) && (terrain != 28)) {
    if (terrain >= 24) goto treasure_terrain_ineligible;
    {
      uint8_t t_low = (uint8_t)terrain;
      t_low &= 7;
      if (t_low != 1) goto treasure_terrain_ineligible;
    }
  }
  terrain_eligible = 1;
  goto check_treasure_father_bonus;
treasure_terrain_ineligible:
  terrain_eligible = 0;
check_treasure_father_bonus:
  if (father_bonus != 0) {
    value = random_in_range(0, 2);
    if (/* @casm form=or */ value == 0) {
      terrain_eligible = 1;
    }
  }
  if ((terrain_eligible != 0) && (rumor_visits >= 1)) {
    if (rumor_recruits < 7) goto spawn_treasure;
  }
  if (chance_roll <= 10) {
    outcome = RUMOR_VANISH;
    goto check_tribal_credit;
  }
  if (chance_roll < 25) {
    outcome = RUMOR_TRIBAL_CREDIT;
    /* @casm pad=nop */ goto check_tribal_credit;
  }
  outcome = RUMOR_NOTHING;
  /* @casm pad=nop */ goto check_tribal_credit;
spawn_treasure:
  value = random_in_range(1, 20);
  calculation = scout_skill;
  /* @casm form=inc */ ++calculation;
  /* @casm form=inc */ ++calculation;
  factor = calculation;
  calculation <<= 2;
  calculation += factor;
  calculation <<= 1;
  calculation += value;
  profession = calculation;
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  value = create_unit(
      UNIT_TYPE_TREASURE,
      (/* @casm form=imm16 */ (uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK),
      unit_x_bytes[record_offset],
      unit_y_bytes[record_offset]);
  unit = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto refresh_exit;
  {
    uint8_t prof_byte = (uint8_t)profession;
    record_offset = (uint16_t)(unit * UNIT_STRIDE);
    unit_profession_bytes[record_offset] = prof_byte;
  }
  value = 1;
  redraw_mode = value;
  tile_changed = value;
  /* @casm form=inc */ ++rumor_recruits;
  ovl_16_thunk_26EC__far_1A1F_06EC((uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK);
check_tribal_credit:
  /* @casm branch=near */ if (outcome != RUMOR_TRIBAL_CREDIT) goto check_gold_reward;
  /* @casm branch=near */ if (father_bonus != 0) goto reroll_outcome;
  value = assign_related(
      Unit[unit].x,
      (Unit[unit]).y,
      -1,
      -1);
  nearby_result = value;
  if (value <= 2) {
    value = current_colony_id;
    tribe_index = value;
    value = random_in_range(1, 6);
    calculation = difficulty;
    calculation -= scout_skill;
    /* @casm form=inc */ ++calculation;
    factor = calculation;
    calculation <<= 2;
    calculation += factor;
    calculation += value;
    tribe_credit = calculation;
    value = get_type_value_b_cached(current_colony_id_plus4);
    set_dialog_resource_arg(0, value);
    value = colony_flag_byte_get(active_nation_word, current_colony_id_plus4);
    if (((uint8_t)value & 32) != 0) goto check_gold_reward;
    tribe_index = -1;
  }
  outcome = RUMOR_NOTHING;
check_gold_reward:
  if (outcome == RUMOR_GOLD) {
    value = random_in_range(1, 8);
    reward_rolls = value;
    value = (/* @casm stage=after-push */ random_in_range(1, 8));
    additional_rolls = value;
    value = (/* @casm stage=after-push */ random_in_range(1, 8));
    additional_rolls += value;
    reward_rolls += additional_rolls;
    value = reward_rolls;
    reward_rolls <<= 2;
    reward_rolls += value;
    reward_rolls <<= 1;
    gold_reward = reward_rolls;
    if (scout_skill != 0) {
      value = scout_skill;
      /* @casm form=inc */ ++value;
      /* @casm form=inc */ ++value;
      value = (int16_t)(value * reward_rolls);
      value >>= 1;
      gold_reward = value;
    }
  }
  if (outcome == RUMOR_SMALL_GOLD) {
    value = random_in_range(1, 10);
    reward_rolls = value;
    value = (/* @casm stage=after-push */ random_in_range(1, 10));
    additional_rolls = value;
    value = (/* @casm stage=after-push */ random_in_range(1, 10));
    scratch = value;
    value = (/* @casm stage=after-push */ random_in_range(1, 10));
    value += scratch;
    additional_rolls += value;
    reward_rolls += additional_rolls;
    reward_rolls <<= 1;
    gold_reward = reward_rolls;
  }
  if (outcome == RUMOR_COLONIST) {
    rumor_event_scratch = 0;
    ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, active_nation_word);
  }
  if (outcome == RUMOR_VANISH) {
    record_offset = (uint16_t)active_nation_word;
    if ((rumor_nation_limit[record_offset] <= 4) && (rumor_nation_colonies[record_offset] <= 2)) {
      outcome = RUMOR_NOTHING;
    }
    record_offset = (uint16_t)(unit * UNIT_STRIDE);
    if (unit_type_bytes[record_offset] == UNIT_TYPE_PIONEER) {
      record_offset = (uint16_t)active_nation_word;
      if (rumor_nation_limit[record_offset] <= 8) {
        value = random_in_range(1, 2);
        /* @casm form=dec */ --value;
        if (value == 0) {
          outcome = RUMOR_NOTHING;
        }
      }
    }
    record_offset = (uint16_t)(active_nation_word * PLAYER_STRIDE);
    if ((rumor_nation_status[record_offset] & 64) == 0) {
      rumor_nation_status[record_offset] |= 64;
      outcome = RUMOR_BURIAL_MOUND;
    }
  }
  if ((outcome == RUMOR_VANISH) && (father_bonus != 0)) {
    outcome = RUMOR_NOTHING;
  }
  if ((outcome == RUMOR_NOTHING) && (father_bonus != 0)) {
    /* @casm branch=near */ goto reroll_outcome;
  }
  set_dialog_numeric_arg(0, (int32_t)gold_reward);
  {
    int16_t scaled_prof = profession * 100;
    set_dialog_numeric_arg(1, (int32_t)scaled_prof);
  }
  crt_strcpy(message_key, rumor_result_key);
  append_int_to_buf((uint8_t far *)message_key, outcome);
  if (interactive != 0) {
    if (outcome == RUMOR_FOUNTAIN) {
      request_music_track(55);
      (/* @casm form=shared-call order=rtl */ dispatch_flag_action(8));
      goto show_rumor_dialog;
    }
    if (outcome == RUMOR_TREASURE) {
      (/* @casm form=shared-call order=rtl */ request_music_track(60));
      goto show_rumor_dialog;
    }
    if (outcome == RUMOR_BURIAL_MOUND) {
      (/* @casm form=shared-call order=rtl */ request_music_track(51));
      /* @casm pad=nop */ goto show_rumor_dialog;
    }
    if (gold_reward != 0) {
      set_word_009A(2);
      if (audio_paused == 0) {
        (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(2));
      }
    }
  }
show_rumor_dialog:
  if (interactive != 0) {
    rumor_dialog_mode = 3;
    {
      /* @casm form=lea */ uint8_t *group = game_dialog_group;
      uint8_t *key = message_key;
      /* @casm form=sub-zero */ int16_t flags = 0;
      value = show_route_message_group_first(group, key, flags);
    }
    answer = value;
  }
  if ((tribe_credit != 0) && (tribe_index >= 0)) {
    record_offset = (uint16_t)(unit * UNIT_STRIDE);
    (/* @casm order=rtl */ trade_overlay_apply_credit(
        tribe_index,
        (/* @casm form=imm16 */ (uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK),
        tribe_credit,
        0));
  }
  /* @casm branch=near */ if (outcome != RUMOR_BURIAL_MOUND) goto dispatch_outcome;
  /* @casm branch=near */ if (answer != 1) goto dispatch_outcome;
  value = -1;
  tribe_index = value;
  value = assign_related(tile_x, tile_y, value, value);
  nearby_result = value;
  if (/* @casm form=or */ value >= 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)scout_skill;
      value = rumor_nearby_distance;
      value += 5;
      value <<= shift;
    }
    value = random_in_range(1, value);
    if (value <= 3) {
      {
        uint8_t *tribe_ptr = (uint8_t *)current_tribe;
        value = tribe_ptr[2];
      }
      value -= 4;
      tribe_index = value;
    }
  }
  value = colony_flag_byte_get(active_nation_word, current_colony_id_plus4);
  if (((uint8_t)value & 32) == 0) {
    tribe_index = -1;
  }
  if (chance_roll < 25) {
    reward_kind = 1;
    gold_reward = 0;
    /* @casm pad=nop */ goto report_mound;
  }
  if (chance_roll >= 50) {
    if (tribe_index >= 0) goto mound_treasure;
    if (chance_roll >= 65) goto mound_treasure;
  }
  reward_kind = 2;
  value = random_in_range(1, 8);
  reward_rolls = value;
  value = (/* @casm stage=after-push */ random_in_range(1, 8));
  additional_rolls = value;
  value = (/* @casm stage=after-push */ random_in_range(1, 8));
  additional_rolls += value;
  reward_rolls += additional_rolls;
  value = reward_rolls;
  reward_rolls <<= 2;
  reward_rolls += value;
  reward_rolls <<= 1;
  gold_reward = reward_rolls;
  goto report_mound;
mound_treasure:
  reward_kind = 3;
  value = random_in_range(1, 8);
  calculation = scout_skill;
  calculation += 5;
  calculation <<= 1;
  value += calculation;
  value <<= 1;
  profession = value;
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  value = create_unit(
      UNIT_TYPE_TREASURE,
      (/* @casm form=imm16 */ (uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK),
      unit_x_bytes[record_offset],
      unit_y_bytes[record_offset]);
  unit = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto refresh_exit;
  {
    uint8_t prof_byte = (uint8_t)profession;
    record_offset = (uint16_t)(unit * UNIT_STRIDE);
    unit_profession_bytes[record_offset] = prof_byte;
  }
  if ((interactive != 0) && (tribe_index < 0)) {
    request_music_track(36);
  }
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  ovl_16_thunk_26EC__far_1A1F_06EC((uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK);
  value = 1;
  redraw_mode = value;
  tile_changed = value;
report_mound:
  set_dialog_numeric_arg(0, (int32_t)gold_reward);
  {
    int16_t scaled_prof = profession * 100;
    set_dialog_numeric_arg(1, (int32_t)scaled_prof);
  }
  crt_strcpy(message_key, burial_result_key);
  append_int_to_buf((uint8_t far *)message_key, reward_kind);
  if (interactive != 0) {
    advance_turn_inner_18842(message_key, 3);
  }
  if (tribe_index >= 0) {
    if (interactive != 0) {
      request_music_track(50);
    }
    value = tribe_index;
    value += 4;
    value = get_type_value_b_cached(value);
    set_dialog_resource_arg(0, value);
    if (interactive != 0) {
      advance_turn_inner_18842(burial_penalty_key, 3);
    }
    trade_overlay_apply_credit(tribe_index, active_nation_word, 100, 0);
  }
dispatch_outcome:
  value = outcome;
  goto outcome_switch;
case_fountain:
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  turn_overlay_nation_turn_handler((uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK);
  repeat_index = 0;
  /* @casm pad=nop */ goto fountain_test;
fountain_next:
  /* @casm form=inc */ ++repeat_index;
fountain_test:
  /* @casm branch=near */ if (repeat_index >= 8) goto apply_gold;
  ovl04_rumor_step(1, 0);
  goto fountain_next;
case_vanish:
  if (interactive != 0) {
    set_word_009A(1);
    if (audio_paused == 0) {
      set_music_track_with_notify(1);
    }
  }
  delete_unit_from_array(unit);
  tile_changed = 1;
  /* @casm pad=nop */ goto apply_gold;
case_colonist:
  record_offset = (uint16_t)(unit * UNIT_STRIDE);
  value = (/* @casm order=rtl */ create_unit(
      UNIT_TYPE_COLONIST,
      (/* @casm form=imm16 */ (uint16_t)unit_owner_bytes[record_offset] & NATION_INDEX_MASK),
      tile_x,
      tile_y));
  created_unit = value;
  if (/* @casm form=or */ value < 0) goto refresh_exit;
  place_unit_at_own_coords(unit);
  goto apply_gold;
outcome_switch:
  if ((uint16_t)value == RUMOR_COLONIST) goto case_colonist;
  if ((uint16_t)value <= 9) {
    {
      uint8_t sw = (uint8_t)value;
      /* @casm form=dec */ --sw;
      /* @casm branch=near */ if (sw == 0) goto case_fountain;
      /* @casm form=dec */ --sw;
      if (sw != 0) {
        sw -= 3;
        if (sw == 0) goto case_vanish;
      }
    }
  }
apply_gold:
  if (gold_reward != 0) {
    {
      int32_t delta = (int32_t)gold_reward;
      uint16_t nation_off = (uint16_t)(active_nation_word * 316);
      *(int32_t *)(rumor_nation_gold_bytes + nation_off) += delta;
    }
  }
refresh_exit:
  if ((interactive != 0) && (tile_changed != 0)) {
    value = -(int16_t)((uint16_t)redraw_mode < 1);
    value = -value;
    (/* @casm order=rtl */ set_active_unit_inner_18BAA(
        ((tile_x - 3)),
        ((tile_y - 3)),
        7,
        7,
        value));
    if (redraw_mode != 0) {
      copy_screen_to_vga(8);
    }
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-pad bytes=2 byte=0x00 */

#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)) && !defined(__CASM__)
static int16_t ext_colony_is_coastal(int16_t col_idx) {
  if (col_idx < 0 || col_idx >= (int16_t)colony_count) return 0;
  if ((Colony[col_idx].production_bonus_flags & 0x40U) != 0U) return 1;
  return (int16_t)(find_best_adjacent_terrain((int16_t)Colony[col_idx].x,
                                              (int16_t)Colony[col_idx].y) != 0);
}

static int16_t ext_colony_has_bldg(int16_t col_idx, int16_t bldg_id) {
  if (col_idx < 0 || col_idx >= (int16_t)colony_count) return 0;
  return (int16_t)((Colony[col_idx].buildings[bldg_id >> 3] & (uint8_t)(1U << (bldg_id & 7))) != 0U);
}

static int16_t ext_colony_factory_tier(int16_t col_idx, int16_t raw_cargo) {
  switch (raw_cargo) {
    case 1: /* Sugar -> Rum */
      if (ext_colony_has_bldg(col_idx, 29)) return 3;
      if (ext_colony_has_bldg(col_idx, 28)) return 2;
      if (ext_colony_has_bldg(col_idx, 27)) return 1;
      return 0;
    case 2: /* Tobacco -> Cigars */
      if (ext_colony_has_bldg(col_idx, 26)) return 3;
      if (ext_colony_has_bldg(col_idx, 25)) return 2;
      if (ext_colony_has_bldg(col_idx, 24)) return 1;
      return 0;
    case 3: /* Cotton -> Cloth */
      if (ext_colony_has_bldg(col_idx, 23)) return 3;
      if (ext_colony_has_bldg(col_idx, 22)) return 2;
      if (ext_colony_has_bldg(col_idx, 21)) return 1;
      return 0;
    case 4: /* Furs -> Coats */
      if (ext_colony_has_bldg(col_idx, 34)) return 3;
      if (ext_colony_has_bldg(col_idx, 33)) return 2;
      if (ext_colony_has_bldg(col_idx, 32)) return 1;
      return 0;
    case 5: /* Lumber -> Carpenter / Lumber Mill */
      if (ext_colony_has_bldg(col_idx, 36)) return 3;
      if (ext_colony_has_bldg(col_idx, 35)) return 1;
      return 0;
    case 6: /* Ore -> Blacksmith / Iron Works */
      if (ext_colony_has_bldg(col_idx, 41)) return 3;
      if (ext_colony_has_bldg(col_idx, 40)) return 2;
      if (ext_colony_has_bldg(col_idx, 39)) return 1;
      return 0;
    default:
      return 0;
  }
}

static int16_t ext_route_exists(int16_t transport_type, int16_t stop0, int16_t stop1, int16_t ignore_idx) {
  int16_t i;
  for (i = 0; i < (int16_t)trade_route_count && i < EXT_ROUTE_MAX_COUNT; ++i) {
    struct TradeRouteRecord *r;
    if (i == ignore_idx) continue;
    r = ext_route_ptr(i);
    if (!r || r->stop_count < 2) continue;
    if ((int16_t)r->transport_type != transport_type) continue;
    if ((r->stops[0].colony_index == stop0 && r->stops[1].colony_index == stop1) ||
        (r->stops[0].colony_index == stop1 && r->stops[1].colony_index == stop0)) {
      return 1;
    }
  }
  return 0;
}

static void ext_build_auto_name(uint8_t *dst, const uint8_t *a, const uint8_t *b) {
  int pos = 0, i;
  const char *prefix = "Auto: ";
  for (i = 0; prefix[i] && pos < 30; ++i) dst[pos++] = (uint8_t)prefix[i];
  for (i = 0; a && a[i] && i < 10 && pos < 29; ++i) dst[pos++] = a[i];
  if (pos < 28) dst[pos++] = ' ';
  if (pos < 29) dst[pos++] = '-';
  if (pos < 30) dst[pos++] = ' ';
  for (i = 0; b && b[i] && i < 10 && pos < 31; ++i) dst[pos++] = b[i];
  dst[pos] = 0;
}

static int16_t ext_compute_suggestion(
    int16_t transport_hint, int16_t ignore_route_idx,
    int16_t *out_type, int16_t *out_s0, int16_t *out_s1,
    uint16_t *out_s0_load, uint16_t *out_s0_unload,
    uint16_t *out_s1_load, uint16_t *out_s1_unload,
    uint8_t *out_name) {
  uint8_t nat = active_nation;
  uint16_t boycotts = (nat < 4) ? Nation[nat].boycott_bitmap : 0U;
  int32_t best_score = -1;
  int16_t b_type = 0, b_s0 = -1, b_s1 = -1;
  uint16_t b_s0_load = 0, b_s0_unload = 0, b_s1_load = 0, b_s1_unload = 0;
  int16_t i, j, c;

  /* Pattern 1: Raw-Material -> Factory Feed (Sugar->Rum, Tobacco->Cigars, Cotton->Cloth, Furs->Coats, Lumber->Mill, Ore->Tools) */
  for (i = 0; i < (int16_t)colony_count; ++i) {
    if (Colony[i].nation != nat || Colony[i].population <= 0) continue;
    for (j = 0; j < (int16_t)colony_count; ++j) {
      int16_t same_land, both_coastal, ttype;
      uint16_t raw_mask = 0;
      uint16_t return_mask = 0;
      int32_t score = 0;
      if (i == j || Colony[j].nation != nat || Colony[j].population <= 0) continue;
      both_coastal = (int16_t)(ext_colony_is_coastal(i) && ext_colony_is_coastal(j));
      same_land = (int16_t)(route_region_at((int16_t)Colony[i].x, (int16_t)Colony[i].y) ==
                            route_region_at((int16_t)Colony[j].x, (int16_t)Colony[j].y));
      if (transport_hint == 1) {
        if (!both_coastal) continue;
        ttype = 1;
      } else if (transport_hint == 0) {
        if (!same_land) continue;
        ttype = 0;
      } else {
        if (same_land) ttype = 0;
        else if (both_coastal) ttype = 1;
        else continue;
      }
      for (c = 1; c <= 6; ++c) {
        int16_t dst_tier = ext_colony_factory_tier(j, c);
        int16_t src_tier = ext_colony_factory_tier(i, c);
        int16_t src_stock = Colony[i].stock[c];
        int16_t dst_stock = Colony[j].stock[c];
        int16_t src_surplus = (int16_t)(((Colony[i].export_mask & (uint16_t)(1U << c)) != 0U) || src_stock >= 25);
        if (dst_tier > src_tier && src_surplus && dst_stock < 120) {
          raw_mask |= (uint16_t)(1U << c);
          score += (int32_t)(dst_tier - src_tier) * 120 + (int32_t)src_stock * 3 + (120 - dst_stock);
        }
      }
      if (raw_mask == 0U) continue;
      /* Backhaul Tools/Muskets if destination has surplus and origin needs them */
      if (Colony[j].stock[14] >= 40 && Colony[i].stock[14] < 40) return_mask |= (uint16_t)(1U << 14);
      if (ext_route_exists(ttype, i, j, ignore_route_idx)) score -= 5000;
      if (score > best_score) {
        best_score = score;
        b_type = ttype;
        b_s0 = i; b_s1 = j;
        b_s0_load = raw_mask; b_s0_unload = return_mask;
        b_s1_load = return_mask; b_s1_unload = raw_mask;
      }
    }
  }

  /* Pattern 2: Coastal Colony -> Europe high-price export (Sea Route) */
  if (transport_hint != 0) {
    static const uint8_t export_goods[10] = { 7, 10, 12, 9, 11, 1, 2, 3, 4, 13 };
    for (i = 0; i < (int16_t)colony_count; ++i) {
      uint16_t exp_mask = 0;
      uint16_t imp_mask = 0;
      int32_t score = 0;
      int k;
      if (Colony[i].nation != nat || Colony[i].population <= 0) continue;
      if (!ext_colony_is_coastal(i)) continue;
      for (k = 0; k < 10; ++k) {
        int16_t cg = (int16_t)export_goods[k];
        int16_t price = (nat < 4 && Nation[nat].market_price[cg] > 0) ? (int16_t)Nation[nat].market_price[cg] : 4;
        int16_t stock = Colony[i].stock[cg];
        if ((boycotts & (uint16_t)(1U << cg)) != 0U) continue;
        if (stock >= 15 || (Colony[i].export_mask & (uint16_t)(1U << cg)) != 0U) {
          exp_mask |= (uint16_t)(1U << cg);
          score += (int32_t)(stock + 15) * (int32_t)price;
        }
      }
      if (exp_mask == 0U) {
        /* Fallback: select top 4 non-boycotted cash exports for coastal port */
        for (k = 0; k < 5; ++k) {
          int16_t cg = (int16_t)export_goods[k];
          if ((boycotts & (uint16_t)(1U << cg)) == 0U) {
            exp_mask |= (uint16_t)(1U << cg);
            score += 40;
          }
        }
      }
      if (Colony[i].stock[14] < 20 && (boycotts & (uint16_t)(1U << 14)) == 0U) {
        imp_mask |= (uint16_t)(1U << 14);
      }
      if (exp_mask == 0U) continue;
      if (ext_route_exists(1, i, ROUTE_EUROPE, ignore_route_idx)) score -= 5000;
      if (score > best_score) {
        best_score = score;
        b_type = 1;
        b_s0 = i; b_s1 = ROUTE_EUROPE;
        b_s0_load = exp_mask; b_s0_unload = imp_mask;
        b_s1_load = imp_mask; b_s1_unload = exp_mask;
      }
    }
  }

  /* Pattern 3: Inland / Satellite Colony -> Coastal Port feeder (Land Route) */
  if (transport_hint != 1) {
    for (i = 0; i < (int16_t)colony_count; ++i) {
      if (Colony[i].nation != nat || Colony[i].population <= 0) continue;
      for (j = 0; j < (int16_t)colony_count; ++j) {
        uint16_t feed_mask = 0;
        int32_t score = 0;
        if (i == j || Colony[j].nation != nat || Colony[j].population <= 0) continue;
        if (route_region_at((int16_t)Colony[i].x, (int16_t)Colony[i].y) !=
            route_region_at((int16_t)Colony[j].x, (int16_t)Colony[j].y)) continue;
        if (!ext_colony_is_coastal(j) && ext_colony_is_coastal(i)) continue;
        for (c = 1; c <= 12; ++c) {
          if (c == 5 || c == 8) continue;
          if (Colony[i].stock[c] >= 15 || (Colony[i].export_mask & (uint16_t)(1U << c)) != 0U) {
            feed_mask |= (uint16_t)(1U << c);
            score += (int32_t)Colony[i].stock[c] * 2 + 25;
          }
        }
        if (feed_mask == 0U) {
          feed_mask = (uint16_t)((1U << 1) | (1U << 2) | (1U << 3) | (1U << 4) | (1U << 7));
          score = 30;
        }
        if (!ext_colony_is_coastal(i) && ext_colony_is_coastal(j)) {
          score += 150;
        }
        if (ext_route_exists(0, i, j, ignore_route_idx)) score -= 5000;
        if (score > best_score) {
          best_score = score;
          b_type = 0;
          b_s0 = i; b_s1 = j;
          b_s0_load = feed_mask; b_s0_unload = 0U;
          b_s1_load = 0U; b_s1_unload = feed_mask;
        }
      }
    }
  }

  if (b_s0 < 0 || b_s1 < 0) return -1;
  *out_type = b_type;
  *out_s0 = b_s0;
  *out_s1 = b_s1;
  *out_s0_load = b_s0_load;
  *out_s0_unload = b_s0_unload;
  *out_s1_load = b_s1_load;
  *out_s1_unload = b_s1_unload;
  if (out_name) {
    const uint8_t *nb = (b_s1 == ROUTE_EUROPE) ? (const uint8_t *)"Europe" : Colony[b_s1].name;
    ext_build_auto_name(out_name, Colony[b_s0].name, nb);
  }
  return 0;
}

int16_t ovl18_suggest_trade_route(int16_t transport_hint) {
  int16_t ttype, s0, s1, ridx;
  uint16_t s0_l, s0_u, s1_l, s1_u;
  uint8_t name_buf[32];
  struct TradeRouteRecord *rec;
  if ((int16_t)trade_route_count >= EXT_ROUTE_MAX_COUNT) return -1;
  if (ext_compute_suggestion(transport_hint, -1, &ttype, &s0, &s1,
                             &s0_l, &s0_u, &s1_l, &s1_u, name_buf) < 0) {
    return -1;
  }
  ridx = (int16_t)trade_route_count;
  select_trade_route_record(ridx);
  rec = ext_route_ptr(ridx);
  if (!rec) return -1;
  crt_memset_and_labs((uint8_t *)rec, 0, sizeof(*rec));
  crt_far_strcpy((uint8_t far *)rec->name, (uint8_t far *)name_buf);
  rec->transport_type = (uint8_t)ttype;
  rec->stop_count = 2;
  select_trade_route_stop(0);
  set_stop_colony(s0);
  ovl18_set_stop_cargo_mask(0, s0_u);
  ovl18_set_stop_cargo_mask(1, s0_l);
  select_trade_route_stop(1);
  set_stop_colony(s1);
  ovl18_set_stop_cargo_mask(0, s1_u);
  ovl18_set_stop_cargo_mask(1, s1_l);
  ++trade_route_count;
  select_trade_route_record(ridx);
  select_trade_route_stop(0);
  return ridx;
}

int16_t ovl18_suggest_into_current_route(void) {
  int16_t ridx = selected_route_index;
  struct TradeRouteRecord *rec = ext_route_ptr(ridx);
  int16_t hint, ttype, s0, s1;
  uint16_t s0_l, s0_u, s1_l, s1_u;
  uint8_t name_buf[32];
  if (!rec) return -1;
  hint = (int16_t)rec->transport_type;
  if (ext_compute_suggestion(hint, ridx, &ttype, &s0, &s1,
                             &s0_l, &s0_u, &s1_l, &s1_u, name_buf) < 0) {
    if (ext_compute_suggestion(-1, ridx, &ttype, &s0, &s1,
                               &s0_l, &s0_u, &s1_l, &s1_u, name_buf) < 0) {
      return -1;
    }
  }
  select_trade_route_record(ridx);
  crt_far_strcpy((uint8_t far *)rec->name, (uint8_t far *)name_buf);
  rec->transport_type = (uint8_t)ttype;
  rec->stop_count = 2;
  select_trade_route_stop(0);
  set_stop_colony(s0);
  ovl18_set_stop_cargo_mask(0, s0_u);
  ovl18_set_stop_cargo_mask(1, s0_l);
  select_trade_route_stop(1);
  set_stop_colony(s1);
  ovl18_set_stop_cargo_mask(0, s1_u);
  ovl18_set_stop_cargo_mask(1, s1_l);
  select_trade_route_stop(0);
  return ridx;
}
#endif
