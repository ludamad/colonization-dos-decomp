/* Colonizopedia: build and sort the topic index, render category articles,
 * and display framed historical woodcuts. CASM v2 preserves the original
 * 8086 calling conventions, register choices and branch layout.
 * Retained labels and split far addresses model Borland layouts that cannot
 * yet be expressed byte-identically using ordinary C control flow.
 */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* Topic kinds are the tags stored in the encyclopedia's parallel arrays. */
enum PediaCategory {
  PEDIA_CARGO = 0,
  PEDIA_UNIT = 1,
  PEDIA_TERRAIN = 2,
  PEDIA_PROFESSION = 3,
  PEDIA_BUILDING = 4,
  PEDIA_FATHER = 5,
  PEDIA_MISC = 6,
  PEDIA_ALL = 7
};

enum PediaPage {
  PEDIA_MAX_ENTRIES = 216,
  PEDIA_STRING_ID_BYTES = 432,
  PEDIA_ROWS_PER_COLUMN = 24,
  PEDIA_VISIBLE_COLUMNS = 3,
  PEDIA_ENTRIES_PER_PAGE = 72,
  PEDIA_NO_SELECTION = -1,
  PEDIA_NEXT_PAGE = -2,
  PEDIA_EXIT = -3
};

/* Additional production entries are rendered like cargo, but are not stored goods. */
enum PediaVirtualCargo {
  PEDIA_HAMMERS = 16,
  PEDIA_CROSSES = 17,
  PEDIA_BELLS = 18
};

enum PediaTerrainKind {
  PEDIA_TERRAIN_TUNDRA = 1,
  PEDIA_TERRAIN_FOREST_MIN = 8,
  PEDIA_TERRAIN_FOREST_ALT_MIN = 16,
  PEDIA_TERRAIN_ARCTIC = 24,
  PEDIA_TERRAIN_HILLS = 27,
  PEDIA_TERRAIN_MOUNTAINS = 28
};

/* Topic index: a word string ID and two byte tags per entry, in parallel far arrays. */
/* @casm-mem addr=0xA5AA */
extern int16_t pedia_entry_count;
/* @casm-mem addr=0xA5AC */
extern int16_t pedia_first_column;
/* @casm-mem addr=0x07E8 */
extern int16_t pedia_mouse_x;
/* @casm-mem addr=0x07EA */
extern int16_t pedia_mouse_y;

/* @casm-mem addr=0x1EB2 */
extern uint8_t pedia_section_name[6];
/* @casm-mem addr=0x1EB8 */
extern uint8_t pedia_file_name[6];
/* @casm-mem addr=0x833C */
extern uint8_t pedia_loaded_text[1];
/* @casm-stub addr=0x181F:0x0422 cc=far-caller */
extern void pedia_read_article(uint8_t *file, uint8_t *section, uint16_t key);

/* @casm-mem addr=0x1EA6 */
extern uint16_t pedia_string_ids_offset;
/* @casm-mem addr=0x1EA8 */
extern uint16_t pedia_string_ids_segment;
/* @casm-mem addr=0x1EAA */
extern uint16_t pedia_entry_kinds_offset;
/* @casm-mem addr=0x1EAC */
extern uint16_t pedia_entry_kinds_segment;
/* @casm-mem addr=0x1EAE */
extern uint16_t pedia_entry_subtypes_offset;
/* @casm-mem addr=0x1EB0 */
extern uint16_t pedia_entry_subtypes_segment;

/* Game database records used by the encyclopedia renderers. */
struct PediaCargoName {
  uint16_t name_id;
};
/* @casm-mem addr=0x97C0 */
extern struct PediaCargoName pedia_cargo_names[19];

struct PediaUnitTypeRecord {
  uint16_t name_id;
  uint8_t pad_02[2];
  uint8_t move_budget;
  uint8_t defense;
  uint8_t attack;
  uint8_t cargo_capacity;
  uint8_t pad_08[6];
};
/* @casm-mem addr=0x5230 */
extern struct PediaUnitTypeRecord pedia_unit_type_records[23];

struct PediaTerrainRecord {
  uint16_t name_id;
  uint8_t movement;
  uint8_t defense_quarters;
  uint8_t pad_04[3];
  uint8_t yield[9];
};
/* @casm-mem addr=0x2F74 */
extern struct PediaTerrainRecord pedia_terrain_records[29];

struct PediaProfessionRecord {
  uint16_t name_id;
  uint16_t expert_name_id;
  uint8_t pad_04[4];
};
/* @casm-mem addr=0x8EA2 */
extern struct PediaProfessionRecord pedia_profession_records[28];

struct PediaBuildingRecord {
  uint16_t name_id;
  uint8_t pad_02[1];
  int8_t prerequisite;
  int8_t successor;
  uint8_t pad_05[7];
};
/* @casm-mem addr=0x8F82 */
extern struct PediaBuildingRecord pedia_building_records[42];

struct PediaFatherRecord {
  uint16_t name_id;
  uint8_t pad_02[4];
};
/* @casm-mem addr=0x9652 */
extern struct PediaFatherRecord pedia_father_records[25];

struct PediaDisplayBuffer {
  uint16_t rows;
  uint16_t stride;
  uint32_t address;
};

struct PediaPreviewUnit {
  uint8_t pad_00[2];
  uint8_t type;
  uint8_t pad_03[1];
  uint8_t flags;
  uint8_t pad_05[3];
  uint8_t order;
  uint8_t pad_09[14];
  uint8_t display_variant;
  uint8_t pad_18[4];
};
/* @casm-mem addr=0x3144 */
extern struct PediaPreviewUnit pedia_preview_units[300];

/* @casm-mem addr=0x2DA8 */
extern struct PediaDisplayBuffer pedia_screen;
/* @casm-mem addr=0x839E */
extern struct PediaDisplayBuffer pedia_back_buffer;
#ifdef __CASM__
/* @casm-mem addr=0x089E address-space=far */
extern struct uint8 *pedia_font;
#else
extern uint8_t far *pedia_font;
#endif
/* @casm-mem addr=0x0830 */
extern uint8_t pedia_fg;
/* @casm-mem addr=0x0831 */
extern uint8_t pedia_selected_fg;
/* @casm-mem addr=0x0835 */
extern uint8_t pedia_selection_bg;
/* @casm-mem addr=0x0837 */
extern uint8_t pedia_border_inner;
/* @casm-mem addr=0x0839 */
extern uint8_t pedia_border_outer;
/* @casm-mem addr=0x2E92 */
extern uint16_t pedia_title_id;
/* @casm-mem addr=0x2E94 */
extern uint16_t pedia_next_page_id;
/* @casm-mem addr=0x2E96 */
extern uint16_t pedia_exit_id;
/* @casm-mem addr=0x1F5A */
extern int16_t pedia_description_y;
/* @casm-mem addr=0x1F56 */
extern uint8_t pedia_draw_flags;
/* @casm-mem addr=0x2DB0 */
extern uint16_t pedia_extra_kind_label;
/* @casm-mem addr=0x2F1C */
extern uint16_t pedia_unknown_cargo_label;
/* @casm-mem addr=0x2F1E */
extern uint16_t pedia_expert_label;
/* @casm-mem addr=0x2E8E */
extern uint16_t pedia_unit_status_label;
/* @casm-mem addr=0x2F4C */
extern uint16_t pedia_unit_status_detail;
/* @casm-mem addr=0x2F20 */
extern uint16_t pedia_unit_stats_heading;
/* @casm-mem addr=0x2F22 */
extern uint16_t pedia_unit_stat2_label;
/* @casm-mem addr=0x2E3C */
extern uint16_t pedia_unit_stat3_label;
/* @casm-mem addr=0x2F26 */
extern uint16_t pedia_unit_stat4_label;
/* @casm-mem addr=0x2F24 */
extern uint16_t pedia_unit_stat5_label;
/* @casm-mem addr=0x2F32 */
extern uint16_t pedia_prerequisite_label;
/* @casm-mem addr=0x935C */
extern uint16_t pedia_misc_name_ids[];
/* @casm-mem addr=0x07F6 */
extern uint16_t pedia_mouse_active;
/* @casm-mem addr=0x07F4 */
extern uint16_t pedia_mouse_clicked;
/* @casm-mem addr=0x1EC4 */
extern uint8_t pedia_wood_panel_name[9];
/* @casm-mem addr=0x1EBE */
extern uint8_t pedia_topic_name[6];
/* @casm-mem addr=0x1ECD */
extern uint8_t pedia_cargo_prefix[6];
/* @casm-mem addr=0x1ED3 */
extern uint8_t pedia_unit_prefix[5];
/* @casm-mem addr=0x1EDC */
extern uint8_t pedia_terrain_prefix[8];
/* @casm-mem addr=0x1EED */
extern uint8_t pedia_profession_prefix[4];
/* @casm-mem addr=0x1EF1 */
extern uint8_t pedia_building_prefix[9];
/* @casm-mem addr=0x1EFA */
extern uint8_t pedia_father_prefix[7];
/* @casm-mem addr=0x1F01 */
extern uint8_t pedia_misc_prefix[5];
/* @casm-mem addr=0x1F06 */
extern uint8_t woodcut_file_prefix[6];
/* @casm-mem addr=0x1F0C */
extern uint8_t woodcut_extension[3];
/* @casm-mem addr=0x1F0F */
extern uint8_t woodcut_font_name[8];
/* @casm-mem addr=0x1F17 */
extern uint8_t woodcut_frame_name[9];
/* @casm-mem addr=0x1F20 */
extern uint8_t woodcut_nameplate_name[9];
/* @casm-mem addr=0x1F29 */
extern uint8_t woodcut_text_section[8];
/* @casm-mem addr=0x1F31 */
extern uint8_t woodcut_text_file[8];
/* @casm-mem addr=0x1F39 */
extern uint8_t woodcut_title_separator[];
/* @casm-mem addr=0x0372 */
extern uint16_t woodcut_display_flag;
/* @casm-mem addr=0x5383 */
extern uint8_t woodcut_option_byte;
/* @casm-mem addr=0x538A */
extern int16_t woodcut_year;
/* @casm-mem addr=0x5398 */
extern int16_t pedia_preview_context;
/* @casm-mem addr=0x539C */
extern int16_t pedia_unit_count;

/* @casm-mem addr=0x0192 */
extern int16_t pedia_terrain_bonus_index[29];
/* @casm-mem addr=0x1EE4 */
extern uint8_t pedia_terrain_pattern[9];
/* @casm-mem addr=0x1ED8 */
extern uint8_t pedia_terrain_separator[2];
/* @casm-mem addr=0x1EDA */
extern uint8_t pedia_bonus_separator[2];
/* @casm-mem addr=0x930C */
extern uint16_t pedia_bonus_name_ids[];
/* @casm-mem addr=0x2F4A */
extern uint16_t pedia_special_bonus_name;
/* @casm-mem addr=0x2F28 */
extern uint16_t pedia_base_yield_label;
/* @casm-mem addr=0x2DF8 */
extern uint16_t pedia_land_yield_label;
/* @casm-mem addr=0x2F2C */
extern uint16_t pedia_sea_yield_label;
/* @casm-mem addr=0x2F2A */
extern uint16_t pedia_yield_detail_label;
/* @casm-mem addr=0x2DC2 */
extern uint16_t pedia_yield_suffix_label;
/* @casm-mem addr=0x2F2E */
extern uint16_t pedia_movement_label;
/* @casm-mem addr=0x2F30 */
extern uint16_t pedia_defense_label;

/* @casm-mem addr=0x016C */
extern uint16_t pedia_tile_graphics_offset;
/* @casm-mem addr=0x016E */
extern uint16_t pedia_tile_graphics_segment;
/* @casm-mem addr=0x0842 */
extern uint16_t pedia_building_sprites_offset;
/* @casm-mem addr=0x0844 */
extern uint16_t pedia_building_sprites_segment;
/* @casm-mem addr=0x089E */
extern uint16_t pedia_font_offset;
/* @casm-mem addr=0x08A0 */
extern uint16_t pedia_font_segment;
/* @casm-mem addr=0x1F9E */
extern uint16_t pedia_text_font_offset;
/* @casm-mem addr=0x1FA0 */
extern uint16_t pedia_text_font_segment;
/* @casm-mem addr=0x23F2 */
extern uint16_t woodcut_palette_offset;
/* @casm-mem addr=0x23F4 */
extern uint16_t woodcut_palette_segment;
/* @casm-mem addr=0x268A */
extern uint16_t pedia_article_font_offset;
/* @casm-mem addr=0x268C */
extern uint16_t pedia_article_font_segment;
/* @casm-mem addr=0x2DAC */
extern uint16_t pedia_screen_offset;
/* @casm-mem addr=0x2DAE */
extern uint16_t pedia_screen_segment;
/* @casm-stub addr=0x181F:0x0ACE cc=far-caller */
extern int16_t pedia_building_profession(int16_t building_index);
/* @casm-stub addr=0x191F:0x087A cc=far-caller */
extern int16_t pedia_load_wood_panel(int16_t panel_name_offset, int16_t rows, int16_t stride, int16_t buffer_offset, int16_t buffer_segment, int16_t flags);
/* @casm-stub addr=0x1A1F:0x01CA cc=far-caller */
extern int16_t pedia_create_preview_unit(int16_t unit_type, int16_t x, int16_t y, int16_t context);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void pedia_free_far_storage(int16_t block_offset, int16_t block_segment);

/* Same-module far trampolines and Pedia text rendering ABI.
 * Where a resident entry is called with differing register order or split
 * words, retain distinct declarations so the compiler can match the ABI. */
/* @casm-stub addr=0x27B2 seg=0x0000 cc=far-caller */
extern void pedia_background_trampoline(void);
/* @casm-stub addr=0x27D5 seg=0x0000 cc=far-caller */
extern void pedia_release_trampoline(void);
/* @casm-stub addr=0x279E seg=0x0000 cc=far-caller */
extern void pedia_append_article_trampoline(uint8_t *destination, int16_t key);
/* @casm-stub addr=0x27AD seg=0x0000 cc=far-caller */
extern void pedia_show_article_trampoline(uint8_t *destination);
/* @casm-stub addr=0x27BC seg=0x0000 cc=far-caller */
extern void pedia_list_page_trampoline(int16_t selected, int16_t present);
/* @casm-stub addr=0x2C0C seg=0x0000 cc=far-caller */
extern void pedia_clear_woodcut_trampoline(void);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void pedia_draw_centered(uint8_t far *text, int16_t x, int16_t width, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t pedia_draw_text(uint8_t far *text, int16_t x, int16_t y, int16_t color);

/* @casm-stub addr=0x27A3 seg=0x0000 cc=far-caller */
extern void pedia_append_entry_trampoline(uint16_t name_id, int16_t kind, int16_t subtype);
/* @casm-mem addr=0x0846 */
extern int16_t pedia_misc_count;

/* The allocator takes a signed byte count in DX:AX and returns a far address in DX:AX. */
/* @casm-stub addr=0x181F:0x029A cc=far-callee reg-args=ax,dx */
extern uint32_t pedia_allocate_far_storage(int16_t size_low, int16_t size_high);
/* @casm-mem addr=0x1EA6 */
extern uint32_t pedia_string_ids_address;
/* @casm-mem addr=0x1EAA */
extern uint32_t pedia_entry_kinds_address;
/* @casm-mem addr=0x1EAE */
extern uint32_t pedia_entry_subtypes_address;

/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void pedia_fill_rect(uint8_t color, uint16_t rows, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern void pedia_blit_buffers(int16_t offset, int16_t row, int16_t width, int16_t height, uint16_t back_rows, uint16_t back_stride, uint16_t back_offset, uint16_t back_segment, uint16_t screen_rows, uint16_t screen_stride, uint16_t screen_offset, uint16_t screen_segment);
/* @casm-mem addr=0x83A2 */
extern uint16_t pedia_back_offset;
/* @casm-mem addr=0x83A4 */
extern uint16_t pedia_back_segment;

/* @casm-stub addr=0x181F:0x0998 cc=far-callee reg-args=bx,ax,dx */
extern void pedia_display_topic(uint8_t *topic, uint16_t text_offset, uint16_t text_segment);

/* Split-word view of CRT far strcpy preserves its segment/offset stack order. */
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void pedia_copy_far_string(uint16_t destination, uint16_t destination_segment, uint16_t source, uint16_t source_segment);

/* @casm-stub addr=0x27CB seg=0x0000 cc=far-caller */
extern void pedia_coordinates_trampoline(int16_t entry_index, int16_t *out_x, int16_t *out_y);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void pedia_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void pedia_draw_sprite_clipped(int16_t sprite_index, struct PediaDisplayBuffer *surface, int16_t x_pos, int16_t y_pos, uint16_t data_off, uint16_t data_seg);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=dx,ax,bx */
extern void pedia_draw_sprite_clipped_dx_ax_bx(int16_t x_pos, int16_t sprite_index, struct PediaDisplayBuffer *surface, int16_t y_pos, uint16_t data_off, uint16_t data_seg);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void pedia_append_fmt(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x0178 cc=far-caller */
extern void pedia_append_space(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x01BE cc=far-caller */
extern void pedia_append_colon(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x011E cc=far-caller */
extern void pedia_append_lparen(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x0128 cc=far-caller */
extern void pedia_append_rparen(uint8_t *buffer);
/* @casm-mem addr=0x083E */
extern uint16_t pedia_icons_offset;
/* @casm-mem addr=0x0840 */
extern uint16_t pedia_icons_segment;
/* @casm-mem addr=0x3146 */
extern uint8_t pedia_unit_types[];
/* @casm-mem addr=0x3148 */
extern uint8_t pedia_unit_flags[];
/* @casm-mem addr=0x314C */
extern uint8_t pedia_unit_orders[];
/* @casm-mem addr=0x315B */
extern uint8_t pedia_unit_variants[];
/* @casm-mem addr=0x5237 */
extern uint8_t pedia_unit_cargo_cap[];
/* @casm-mem addr=0x0174 */
extern uint16_t pedia_terrain_sprites_offset;
/* @casm-mem addr=0x0176 */
extern uint16_t pedia_terrain_sprites_segment;
/* @casm-mem addr=0x2F76 */
extern uint8_t pedia_terrain_move[];
/* @casm-mem addr=0x2F7B */
extern uint8_t pedia_terrain_yields[];
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=bx,dx,ax */
extern void pedia_draw_rect_outline_bx_dx_ax(int16_t right, int16_t top, int16_t left, uint8_t color, int16_t bottom, uint16_t rows, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,bx,dx */
extern void pedia_draw_rect_outline_ax_bx_dx(int16_t left, int16_t right, int16_t top, uint8_t color, int16_t bottom, uint16_t rows, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x181F:0x025E cc=far-caller */
extern void pedia_copy_tile_16x16(uint16_t gfx_off, uint16_t gfx_seg, int16_t tile_id, struct PediaDisplayBuffer *surface, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0164 cc=far-caller */
extern void pedia_append_times(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x010A cc=far-caller */
extern void pedia_append_percent(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void ov22_render_unit_tile(int16_t unit, int16_t flag, int16_t x, int16_t scale, int16_t mode, int16_t y);
/* @casm-stub addr=0x181F:0x0146 cc=far-caller */
extern void pedia_append_plus(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x015A cc=far-caller */
extern void pedia_append_minus(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x0196 cc=far-caller */
extern void pedia_repeat_spaces(uint8_t *buffer, int16_t count);
/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=ax,dx,bx */
extern void pedia_set_font_colors(int16_t bg, int16_t fg1, int16_t fg2, int16_t fg3);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=bx,ax,dx */
extern void pedia_render_font_string(struct PediaDisplayBuffer *surface, int16_t x, int16_t y, int16_t flag, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t pedia_calc_string_width(int16_t flag, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void pedia_fill_rect_solid(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, uint16_t rows, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x181F:0x0150 cc=far-caller */
extern void pedia_draw_right_aligned(uint8_t far *text, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x27DF seg=0x0000 cc=far-caller */
extern void pedia_format_entry_trampoline(int16_t entry_index, uint8_t *destination);
/* @casm-stub addr=0x27C1 seg=0x0000 cc=far-caller */
extern void pedia_draw_cargo_pair_trampoline(int16_t cargo_id, int16_t related_cargo, int16_t draw_y);
/* @casm-stub addr=0x2780 seg=0x0000 cc=far-caller */
extern void pedia_show_terrain_trampoline(int16_t terrain_id);
/* @casm-stub addr=0x2785 seg=0x0000 cc=far-caller */
extern void pedia_show_profession_trampoline(int16_t profession_id);
/* @casm-stub addr=0x278A seg=0x0000 cc=far-caller */
extern void pedia_show_building_trampoline(int16_t building_id);
/* @casm-stub addr=0x278F seg=0x0000 cc=far-caller */
extern void pedia_show_cargo_trampoline(int16_t cargo_id);
/* @casm-stub addr=0x2794 seg=0x0000 cc=far-caller */
extern void pedia_show_unit_trampoline(int16_t unit_id);
/* @casm-stub addr=0x2799 seg=0x0000 cc=far-caller */
extern void pedia_show_father_trampoline(int16_t father_id);
/* @casm-stub addr=0x27A8 seg=0x0000 cc=far-caller */
extern void pedia_show_misc_trampoline(int16_t misc_id);
/* @casm-stub addr=0x27B7 seg=0x0000 cc=far-caller */
extern void pedia_sort_entries_trampoline(void);
/* @casm-stub addr=0x27C6 seg=0x0000 cc=far-caller */
extern void pedia_dispatch_category_trampoline(int16_t category);
/* @casm-stub addr=0x27D0 seg=0x0000 cc=far-caller */
extern int16_t pedia_hit_test_trampoline(void);
/* @casm-stub addr=0x27DA seg=0x0000 cc=far-caller */
extern int16_t pedia_allocate_lists_trampoline(void);
/* @casm-stub addr=0x181F:0x045C cc=far-callee reg-args=ax,dx */
extern void ov22_wait_for_mouse_release(int16_t mode, int16_t flag);
/* @casm-stub addr=0x181F:0x0E9A cc=far-callee reg-args=ax,dx */
extern void ov22_format_number_to_buf(int16_t value, int16_t digits, uint8_t far *buffer);
/* @casm-stub addr=0x1A1F:0x0A94 cc=far-callee */
extern void ov22_append_file_extension(uint8_t far *ext, uint8_t far *buffer);
/* @casm-stub addr=0x181F:0x0E90 cc=far-callee reg-args=bx */
extern int16_t ov22_check_file_exists(uint8_t *filename);
/* @casm-stub addr=0x1A1F:0x0A86 cc=far-callee reg-args=bx */
extern uint32_t ov22_load_woodcut_font(uint8_t *name);
/* @casm-stub addr=0x191F:0x0FDE cc=far-caller */
extern void ov22_begin_woodcut_assets(void);
/* @casm-stub addr=0x191F:0x0FD0 cc=far-callee reg-args=bx,ax */
extern uint32_t ov22_load_woodcut_sprite(uint8_t *name, int16_t flags);
/* @casm-stub addr=0x1A1F:0x0A78 cc=far-callee */
extern void ov22_save_palette(uint8_t far *palette);
/* @casm-stub addr=0x1A1F:0x0A6A cc=far-callee reg-args=ax */
extern void ov22_fade_palette(int16_t mode, uint8_t far *palette);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ov22_upload_vga_palette_ptr(uint8_t far *palette);
/* @casm-stub addr=0x280E seg=0x0000 cc=near-caller */
extern void pedia_position_woodcut_near(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern void ov22_open_woodcut_text(uint8_t *file, uint8_t *section);
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern int16_t ov22_read_woodcut_line(void);
/* @casm-stub addr=0x191F:0x0FB8 cc=far-caller */
extern void ov22_close_woodcut_text(void);
/* @casm-stub addr=0x0D1D:0x08FA cc=far-caller */
extern void ov22_itoa(int16_t value, uint8_t *buffer, int16_t radix);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=dx,bx,ax */
extern void pedia_render_font_string_dx_bx_ax(int16_t y, struct PediaDisplayBuffer *surface, int16_t x, int16_t flag, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x191F:0x0AAC cc=far-caller */
extern void ov22_end_woodcut_assets(void);

/* DOS near addresses retain their 16-bit representation under CASM;
 * the host compiler requires a pointer-sized intermediate. */
#ifdef __CASM__
static inline uint8_t *pedia_near_byte_ptr(uint16_t offset) { return (uint8_t *)offset; }
#else
static inline uint8_t *pedia_near_byte_ptr(uint16_t offset) { return (uint8_t *)(uintptr_t)offset; }
#endif

/* Release partial or complete topic-index allocations, then clear the far addresses. */
/* @casm-func addr=0x0000 seg=0x0000 size=87 cc=far-caller no-prologue label=ovl_22_thunk_2A32 pad-after=1 */
void pedia_release_lists(void) {
  uint16_t value;
  value = pedia_entry_subtypes_segment;
  if ((value |= pedia_entry_subtypes_offset) != 0) {
    pedia_free_far_storage(pedia_entry_subtypes_offset, pedia_entry_subtypes_segment);
  }
  value = pedia_entry_kinds_segment;
  if ((value |= pedia_entry_kinds_offset) != 0) {
    pedia_free_far_storage(pedia_entry_kinds_offset, pedia_entry_kinds_segment);
  }
  value = pedia_string_ids_segment;
  if ((value |= pedia_string_ids_offset) != 0) {
    pedia_free_far_storage(pedia_string_ids_offset, pedia_string_ids_segment);
  }
  /* @casm form=sub-zero */ value = 0;
  pedia_string_ids_segment = value;
  pedia_string_ids_offset = value;
  pedia_entry_kinds_segment = value;
  pedia_entry_kinds_offset = value;
  pedia_entry_subtypes_segment = value;
  pedia_entry_subtypes_offset = value;
  return;
}

/* Allocate the three parallel arrays; release all partial allocations on failure. */
/* @casm-func addr=0x0058 seg=0x0000 size=104 cc=far-caller locals="int16_t failed" label=ovl_22_thunk_2A40 */
int16_t pedia_allocate_lists(void) {
  int16_t failed = 1;
  {
    int16_t bytes = PEDIA_STRING_ID_BYTES;
    int32_t signed_bytes = (int32_t)bytes;
    uint32_t address = pedia_allocate_far_storage((int16_t)signed_bytes, (int16_t)(signed_bytes >> 16));
    uint16_t non_null;
    pedia_string_ids_address = address;
    non_null = (uint16_t)(address >> 16) | pedia_string_ids_offset;
    if (non_null == 0) goto done;
  }
  {
    int16_t bytes = PEDIA_MAX_ENTRIES;
    int32_t signed_bytes = (int32_t)bytes;
    uint32_t address = pedia_allocate_far_storage((int16_t)signed_bytes, (int16_t)(signed_bytes >> 16));
    uint16_t non_null;
    pedia_entry_kinds_address = address;
    non_null = (uint16_t)(address >> 16) | pedia_entry_kinds_offset;
    if (non_null == 0) goto done;
  }
  {
    int16_t bytes = PEDIA_MAX_ENTRIES;
    int32_t signed_bytes = (int32_t)bytes;
    uint32_t address = pedia_allocate_far_storage((int16_t)signed_bytes, (int16_t)(signed_bytes >> 16));
    uint16_t non_null;
    pedia_entry_subtypes_address = address;
    non_null = (uint16_t)(address >> 16) | pedia_entry_subtypes_offset;
    if (non_null == 0) goto done;
  }

  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    pedia_entry_count = zero;
    failed = zero;
  }
done:
  if (failed != 0) {
    pedia_release_trampoline();
  }
  return failed;
}

/* Append a topic if the index has not reached its fixed capacity. */
/* @casm-func addr=0x00C0 seg=0x0000 size=59 cc=far-caller save-regs=si label=ovl_22_thunk_29A6 pad-after=1 */
void pedia_append_entry(int16_t name_id, int16_t kind, int16_t subtype) {
  /* @casm loc=bx */ uint16_t index_offset;
  /* @casm loc=si */ uint16_t array_offset;
  if (pedia_entry_count < PEDIA_MAX_ENTRIES) {
    {
      int16_t string_id = name_id;
      index_offset = pedia_entry_count;
      index_offset <<= 1;
      array_offset = pedia_string_ids_offset;
      dos_set_es(pedia_string_ids_segment);
      dos_es_store16((uint16_t)(index_offset + array_offset), string_id);
    }
    {
      uint8_t entry_kind = (uint8_t)kind;
      index_offset = pedia_entry_kinds_offset;
      dos_set_es(pedia_entry_kinds_segment);
      array_offset = pedia_entry_count;
      dos_es_store8((uint16_t)(index_offset + array_offset), entry_kind);
      entry_kind = (uint8_t)subtype;
      index_offset = pedia_entry_subtypes_offset;
      dos_set_es(pedia_entry_subtypes_segment);
      dos_es_store8((uint16_t)(index_offset + array_offset), entry_kind);
    }
    /* @casm form=inc */ ++pedia_entry_count;
  }
  return;
}

/* Swap all three columns of two index entries. */
/* @casm-func addr=0x00FC seg=0x0000 size=124 cc=far-caller save-regs=di,si locals="uint8_t saved_kind, uint16_t saved_string_id, uint8_t saved_subtype" */
void pedia_swap_entries(int16_t left_index, int16_t right_index) {
  uint8_t saved_kind;
  uint16_t saved_string_id;
  uint8_t saved_subtype;
  uint16_t idx_off;
  uint16_t si_val;
  uint16_t di_val;
  uint16_t left_word_off;
  /* @casm loc=dx */ uint16_t right_word_off;
  idx_off = (uint16_t)left_index;
  idx_off <<= 1;
  si_val = pedia_string_ids_offset;
  dos_set_es(pedia_string_ids_segment);
  saved_string_id = dos_es_load16((uint16_t)(idx_off + si_val));
  left_word_off = idx_off;
  idx_off = pedia_entry_kinds_offset;
  dos_set_es(pedia_entry_kinds_segment);
  si_val = (uint16_t)left_index;
  {
    /* @casm loc=cl */ uint8_t b = dos_es_load8((uint16_t)(idx_off + si_val));
    saved_kind = b;
  }
  idx_off = pedia_entry_subtypes_offset;
  dos_set_es(pedia_entry_subtypes_segment);
  {
    /* @casm loc=cl */ uint8_t b = dos_es_load8((uint16_t)(idx_off + si_val));
    saved_subtype = b;
  }
  idx_off = (uint16_t)right_index;
  idx_off <<= 1;
  di_val = pedia_string_ids_offset;
  dos_set_es(pedia_string_ids_segment);
  {
    /* @casm loc=cx */ uint16_t right_str = dos_es_load16((uint16_t)(idx_off + di_val));
    right_word_off = idx_off;
    idx_off = left_word_off;
    dos_es_store16((uint16_t)(idx_off + di_val), right_str);
  }
  idx_off = pedia_entry_kinds_offset;
  dos_set_es(pedia_entry_kinds_segment);
  di_val = (uint16_t)right_index;
  {
    uint8_t b = dos_es_load8((uint16_t)(idx_off + di_val));
    dos_es_store8((uint16_t)(idx_off + si_val), b);
  }
  idx_off = pedia_entry_subtypes_offset;
  dos_set_es(pedia_entry_subtypes_segment);
  {
    uint8_t b = dos_es_load8((uint16_t)(idx_off + di_val));
    dos_es_store8((uint16_t)(idx_off + si_val), b);
  }
  {
    /* @casm loc=ax */ uint16_t s = saved_string_id;
    idx_off = right_word_off;
    si_val = pedia_string_ids_offset;
    dos_set_es(pedia_string_ids_segment);
    dos_es_store16((uint16_t)(idx_off + si_val), s);
  }
  {
    uint8_t b = saved_kind;
    idx_off = pedia_entry_kinds_offset;
    dos_set_es(pedia_entry_kinds_segment);
    dos_es_store8((uint16_t)(idx_off + di_val), b);
  }
  {
    uint8_t b = saved_subtype;
    idx_off = pedia_entry_subtypes_offset;
    dos_set_es(pedia_entry_subtypes_segment);
    dos_es_store8((uint16_t)(idx_off + di_val), b);
  }
  return;
}
/* @casm-stub addr=0x0D1D:0x103E cc=far-caller */
extern int16_t pedia_far_stricmp(uint8_t far *left, uint8_t far *right);

/* Sort by localized display string, retaining each entry's kind and subtype. */
/* @casm-func addr=0x0178 seg=0x0000 size=253 cc=far-caller save-regs=di,si locals="uint8_t spare_02[2], uint8_t saved_kind, int16_t swapped, int16_t left_index, uint8_t spare_0a[2], int16_t right_index, uint8_t spare_0e[2], uint16_t saved_string, uint8_t spare_12[2], uint8_t saved_subtype, uint16_t pair_segment, uint16_t pair_offset, uint16_t swap_segment, uint16_t swap_offset" label=ovl_22_thunk_29DE pad-after=1 */
void pedia_sort_entries(void) {
  uint8_t spare_02[2];
  uint8_t saved_kind;
  int16_t swapped;
  int16_t left_index;
  uint8_t spare_0a[2];
  int16_t right_index;
  uint8_t spare_0e[2];
  uint16_t saved_string;
  uint8_t spare_12[2];
  uint8_t saved_subtype;
  uint16_t pair_segment;
  uint16_t pair_offset;
  uint16_t swap_segment;
  uint16_t swap_offset;
  uint16_t source_offset;
  uint16_t index_offset;
  uint16_t destination_offset;

  left_index = 0;
restart:
  swapped = 0;
  right_index = left_index;
  /* @casm pad=nop */ goto check_swap;
compare_entries:
  {
    int16_t limit = pedia_entry_count;
    /* @casm form=dec */ --limit;
    if (limit <= right_index) {
      /* @casm branch=near */ goto check_restart;
    }
  }
  {
    uint16_t scaled;
    index_offset = right_index;
    index_offset <<= 1;
    scaled = index_offset;
    index_offset += pedia_string_ids_offset;
    dos_set_es(pedia_string_ids_segment);
    source_offset = scaled;
    destination_offset = index_offset;
    pair_offset = destination_offset;
    pair_segment = dos_get_es();
#ifdef __CASM__
    uint32_t rhs = (uint32_t)(/* @casm order=rtl */ find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + 2))));
#else
    uint32_t rhs = (uint32_t)(uintptr_t)(find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + 2))));
#endif
    /* Keep the far string ID lookup as a direct ES-relative word argument. */
#ifdef __CASM__
    if (/* @casm form=or */ (/* @casm order=rtl */ pedia_far_stricmp(find_nth_string_in_buf(*(uint16_t far *)casm_make32(pair_segment, pair_offset)), (uint8_t far *)rhs)) <= 0) goto next_entry;
#else
    if ((pedia_far_stricmp(find_nth_string_in_buf(*(uint16_t far *)(uintptr_t)casm_make32(pair_segment, pair_offset)), (uint8_t far *)(uintptr_t)rhs)) <= 0) goto next_entry;
#endif
  }
  swapped = 1;
  {
    int16_t back = right_index;
    /* @casm form=dec */ --back;
    if (back < 0) {
      /* @casm form=sub-zero */ back = 0;
    }
    left_index = back;
  }
  source_offset += pedia_string_ids_offset;
  dos_set_es(pedia_string_ids_segment);
  {
    uint16_t seg;
    uint16_t kind_seg;
    uint16_t subtype_seg;
    saved_string = dos_es_load16((uint16_t)(source_offset + 2));
    seg = dos_get_es();
    index_offset = pedia_entry_kinds_offset;
    dos_set_es(pedia_entry_kinds_segment);
    index_offset += right_index;
    {
      /* @casm loc=cl */ uint8_t k = dos_es_load8((uint16_t)(index_offset + 1));
      saved_kind = k;
    }
    kind_seg = dos_get_es();
    destination_offset = pedia_entry_subtypes_offset;
    dos_set_es(pedia_entry_subtypes_segment);
    destination_offset += right_index;
    {
      /* @casm loc=dl */ uint8_t k = dos_es_load8((uint16_t)(destination_offset + 1));
      saved_subtype = k;
    }
    subtype_seg = dos_get_es();
    dos_set_es(seg);
    swap_offset = source_offset;
    swap_segment = seg;
    {
      uint16_t id = dos_es_load16(source_offset);
      dos_es_store16((uint16_t)(source_offset + 2), id);
    }
    dos_set_es(kind_seg);
    {
      uint8_t k = dos_es_load8(index_offset);
      dos_es_store8((uint16_t)(index_offset + 1), k);
    }
    dos_set_es(subtype_seg);
    {
      uint8_t k = dos_es_load8(destination_offset);
      dos_es_store8((uint16_t)(destination_offset + 1), k);
    }
    source_offset = swap_offset;
    dos_set_es(swap_segment);
    dos_es_store16(source_offset, saved_string);
    {
      uint8_t k = saved_kind;
      dos_set_es(kind_seg);
      dos_es_store8(index_offset, k);
    }
    {
      uint8_t k = saved_subtype;
      dos_set_es(subtype_seg);
      dos_es_store8(destination_offset, k);
    }
  }
next_entry:
  /* @casm form=inc */ ++right_index;
check_swap:
  if (swapped != 0) goto check_restart;
  /* @casm branch=near */ goto compare_entries;
check_restart:
  if (swapped != 0) {
    /* @casm branch=near */ goto restart;
  }
  return;
}

/* Map an entry to the visible three-column list, or report it offscreen. */
/* @casm-func addr=0x0276 seg=0x0000 size=78 cc=far-caller locals="int16_t row, uint8_t buffer_04[2]" label=ovl_22_thunk_2A16 */
void pedia_entry_coordinates(int16_t entry_index, int16_t *out_x, int16_t *out_y) {
  int16_t row;
  uint8_t buffer_04[2]; /* Reserved original frame space. */
  int16_t *coordinate;
  int16_t offset = entry_index;
  int16_t rows_per_column = PEDIA_ROWS_PER_COLUMN;
  /* @casm loc=dx */ int16_t remainder = offset % rows_per_column;
  row = remainder;
  offset = entry_index / rows_per_column;
  offset -= pedia_first_column;
  if (offset >= 0 && offset <= 2) goto found;
  offset = PEDIA_NO_SELECTION;
  coordinate = out_x;
  *coordinate = offset;
  /* @casm pad=nop */ goto set_y;
found:
  offset *= 100;
  offset += 5;
  coordinate = out_x;
  *coordinate = offset;
  offset = row;
  rows_per_column = offset;
  offset <<= 1;
  offset += rows_per_column;
  offset <<= 1;
  offset += rows_per_column;
  offset += 25;
set_y:
  coordinate = out_y;
  *coordinate = offset;
  return;
}

/* Resolve header buttons and topic rows against the last mouse position. */
/* @casm-func addr=0x02C4 seg=0x0000 size=117 cc=far-caller locals="int16_t column_x, int16_t row_y, int16_t entry_index, int16_t selection" label=ovl_22_thunk_2A24 pad-after=1 */
int16_t pedia_hit_test(void) {
  int16_t column_x;
  int16_t row_y;
  int16_t entry_index;
  int16_t selection = PEDIA_NO_SELECTION;
  if (pedia_mouse_y > 15) goto scan;
  if (pedia_mouse_x < 160) {
    selection = PEDIA_NEXT_PAGE;
    /* @casm pad=nop */ goto scan;
  }
  selection = PEDIA_EXIT;
scan:
  entry_index = 0;
  goto check_selection;
next_entry:
  {
    int16_t index = entry_index;
    if (pedia_entry_count <= index) goto done;
    {
      /* @casm loc=cx */ int16_t *x = &column_x;
      /* @casm loc=cx */ int16_t *y = &row_y;
      (/* @casm order=rtl */ pedia_coordinates_trampoline(index, x, y));
    }
  }
  if ((column_x >= 0) && (/* @casm form=or */ check_rect_contains_07E8(column_x, row_y, 100, 7) != 0)) {
    selection = entry_index;
  }
  /* @casm form=inc */ ++entry_index;
check_selection:
  if (selection < 0) goto next_entry;
done:
  return selection;
}

/* Copy the topic name and add the forest suffix for forested terrain entries. */
/* @casm-func addr=0x033A seg=0x0000 size=97 cc=far-caller save-regs=si locals="uint8_t buffer_04[4]" label=ovl_22_thunk_2A4E pad-after=1 */
void pedia_format_entry(int16_t entry_index, uint8_t *destination) {
  uint8_t buffer_04[4]; /* Reserved original frame space. */
  /* @casm loc=bx */ uint16_t index_offset = entry_index;
  /* @casm loc=si */ uint16_t array_offset;
  index_offset <<= 1;
  array_offset = pedia_string_ids_offset;
  dos_set_es(pedia_string_ids_segment);
  {
#ifdef __CASM__
    uint32_t text = (uint32_t)find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + array_offset)));
#else
    uint32_t text = (uint32_t)(uintptr_t)find_nth_string_in_buf(dos_es_load16((uint16_t)(index_offset + array_offset)));
#endif
#ifdef __CASM__
    (/* @casm order=rtl */ pedia_copy_far_string((uint16_t)destination, dos_get_ds(), (uint16_t)text, (uint16_t)(text >> 16)));
#else
    pedia_copy_far_string((uint16_t)(uintptr_t)destination, dos_get_ds(), (uint16_t)text, (uint16_t)(text >> 16));
#endif
  }
  index_offset = pedia_entry_kinds_offset;
  dos_set_es(pedia_entry_kinds_segment);
  array_offset = entry_index;
  if (dos_es_load8((uint16_t)(index_offset + array_offset)) != PEDIA_TERRAIN) goto done;
  index_offset = pedia_entry_subtypes_offset;
  dos_set_es(pedia_entry_subtypes_segment);
  if (dos_es_load8((uint16_t)(index_offset + array_offset)) < 8) goto done;
  if (dos_es_load8((uint16_t)(index_offset + array_offset)) >= 16) goto done;
  pedia_append_space(destination);
  pedia_append_fmt(destination, pedia_extra_kind_label);
done:
  return;
}

/* Load a localized paragraph and append it to the current label. */
/* @casm-func addr=0x039C seg=0x0000 size=32 cc=far-caller label=ovl_22_thunk_2998 */
void pedia_append_article_text(uint8_t *destination, uint16_t key) {
  (/* @casm form=reset-sp */ pedia_read_article(pedia_file_name, pedia_section_name, key));
  crt_strcat(destination, pedia_loaded_text);
  return;
}

/* Display the article text with the encyclopedia font and restore the article font. */
/* @casm-func addr=0x03BC seg=0x0000 size=103 cc=far-caller label=ovl_22_thunk_29C2 pad-after=1 */
void pedia_show_article(int16_t text_offset) {
  uint16_t font_offset;
  uint16_t font_segment;
  pedia_blit_buffers(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT,
      pedia_back_buffer.rows, pedia_back_buffer.stride, pedia_back_offset, pedia_back_segment,
      pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
  ovl_23_thunk_040A();
  pedia_draw_flags |= 0x20;
  font_offset = pedia_font_offset;
  font_segment = pedia_font_segment;
  pedia_text_font_offset = font_offset;
  pedia_text_font_segment = font_segment;
  {
    /* @casm form=lea */ uint8_t *topic = pedia_topic_name;
    uint16_t article_offset = text_offset;
    /* @casm form=sub-zero */ uint16_t article_segment = 0;
    pedia_display_topic(topic, article_offset, article_segment);
  }
  font_offset = pedia_article_font_offset;
  font_segment = pedia_article_font_segment;
  pedia_text_font_offset = font_offset;
  pedia_text_font_segment = font_segment;
  return;
}

/* Load the wood panel, falling back to a solid background, and save it for list redraws. */
/* @casm-func addr=0x0424 seg=0x0000 size=103 cc=far-caller no-prologue label=ovl_22_thunk_29D0 pad-after=1 */
void pedia_draw_background(void) {
#ifdef __CASM__
  if (/* @casm form=or */ pedia_load_wood_panel((uint16_t)pedia_wood_panel_name, pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment, 0) == 0) goto blit;
#else
  if (pedia_load_wood_panel((uint16_t)(uintptr_t)pedia_wood_panel_name, pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment, 0) == 0) goto blit;
#endif
  pedia_fill_rect(8, pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
blit:
  pedia_blit_buffers(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT,
      pedia_back_buffer.rows, pedia_back_buffer.stride, pedia_back_offset, pedia_back_segment,
      pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
  return;
}

/* Render a cargo icon stack and its related expert profession label. */
/* @casm-func addr=0x048C seg=0x0000 size=322 cc=far-caller locals="int16_t name_id, uint8_t text_buffer[80], int16_t sprite_id, int16_t cargo_x, int16_t stack_index" label=ovl_22_thunk_29FA */
void pedia_draw_cargo_pair(int16_t cargo_id, int16_t related_cargo, int16_t draw_y) {
  int16_t name_id;
  uint8_t text_buffer[80];
  int16_t sprite_id;
  int16_t cargo_x;
  int16_t stack_index;
  cargo_x = 10;
  {
    int16_t sprite = cargo_id;
    sprite += 23;
    sprite_id = sprite;
  }
  if (cargo_id == PEDIA_HAMMERS) {
    sprite_id = 55;
  }
  {
    int16_t label = pedia_cargo_names[cargo_id].name_id;
    name_id = label;
  }
  if (cargo_id < CARGO_FOOD) {
    sprite_id = 58;
    related_cargo = 8;
    {
      int16_t unknown = pedia_unknown_cargo_label;
      name_id = unknown;
    }
  }
  if (related_cargo >= 0) {
    pedia_draw_sprite_clipped(
        (related_cargo + 82),
        /* @casm form=lea */ &pedia_screen,
        cargo_x,
        /* @casm form=dec */ (draw_y - 2),
        pedia_icons_offset,
        pedia_icons_segment);
    cargo_x += 14;
  }
  pedia_draw_sprite_clipped(
      sprite_id,
      /* @casm form=lea */ &pedia_screen,
      cargo_x,
      draw_y,
      pedia_icons_offset,
      pedia_icons_segment);
  cargo_x += 16;
  stack_index = 0;
  do {
    pedia_draw_sprite_clipped(
        sprite_id,
        /* @casm form=lea */ &pedia_screen,
        cargo_x,
        draw_y,
        pedia_icons_offset,
        pedia_icons_segment);
    cargo_x += 4;
    /* @casm form=inc */ ++stack_index;
  } while (stack_index < 6);
  cargo_x += 12;
  text_buffer[0] = 0;
  pedia_append_fmt(text_buffer, name_id);
  if (related_cargo >= 0) {
    pedia_append_space(text_buffer);
    pedia_append_lparen(text_buffer);
    pedia_append_fmt(text_buffer, pedia_expert_label);
    pedia_append_space(text_buffer);
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, pedia_profession_records[related_cargo].expert_name_id));
    pedia_append_rparen(text_buffer);
  }
  (/* @casm order=rtl */ pedia_draw_text(
      (uint8_t far *)text_buffer,
      cargo_x,
      (draw_y + 4),
      (uint8_t)pedia_fg));
  return;
}

/* Show the selected cargo and the related raw or manufactured goods. */
/* @casm-func addr=0x05CE seg=0x0000 size=535 cc=far-caller save-regs=si locals="int16_t pair_count, uint8_t text_buffer[80], uint8_t buffer_54[2], int16_t left_x, int16_t cursor_y, int16_t pair_index, int16_t related_cargos[3], int16_t primary_cargos[3]" label=ovl_22_thunk_1934 pad-after=1 */
void pedia_show_cargo(int16_t cargo_id) {
  int16_t pair_count;
  uint8_t text_buffer[80];
  uint8_t buffer_54[2]; /* Reserved original frame space. */
  int16_t left_x;
  int16_t cursor_y;
  int16_t pair_index;
  int16_t related_cargos[3];
  int16_t primary_cargos[3];
  int16_t ax_val;
  /* @casm loc=si */ int16_t si_idx;
  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  (/* @casm order=rtl */ pedia_append_fmt(text_buffer, pedia_cargo_names[cargo_id].name_id));
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_CARGO);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  left_x = 10;
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 14;
    cursor_y += ax_val;
  }
  pair_count = 0;
  if (cargo_id == CARGO_FOOD) {
    ax_val = cargo_id;
    primary_cargos[0] = ax_val;
    related_cargos[0] = ax_val;
    ax_val = -1;
    primary_cargos[1] = ax_val;
    related_cargos[1] = ax_val;
    goto set_two_pairs;
  }
  if (cargo_id != CARGO_HORSES && cargo_id != CARGO_GOODS) goto check_silver;
  ax_val = cargo_id;
  si_idx = pair_count;
  primary_cargos[si_idx] = ax_val;
  related_cargos[si_idx] = -1;
finish_single_cargo_row:
  /* @casm form=inc */ ++pair_count;
  goto begin_draw_pairs;
check_silver:
  if (cargo_id == CARGO_SILVER) {
    ax_val = cargo_id;
    si_idx = pair_count;
    primary_cargos[si_idx] = ax_val;
    related_cargos[si_idx] = ax_val;
    goto finish_single_cargo_row;
  }
  if (cargo_id != CARGO_ORE && cargo_id != CARGO_TOOLS && cargo_id != CARGO_MUSKETS) goto check_lumber;
  ax_val = 6;
  related_cargos[0] = ax_val;
  primary_cargos[0] = ax_val;
  ax_val = 14;
  related_cargos[1] = ax_val;
  primary_cargos[1] = ax_val;
  ax_val = 15;
  related_cargos[2] = ax_val;
  primary_cargos[2] = ax_val;
  pair_count = 3;
  goto begin_draw_pairs;
check_lumber:
  if (cargo_id == CARGO_LUMBER) {
    ax_val = cargo_id;
    related_cargos[0] = ax_val;
    primary_cargos[0] = ax_val;
    primary_cargos[1] = 16;
    related_cargos[1] = 13;
    /* @casm pad=nop */ goto set_two_pairs;
  }
  if (cargo_id < CARGO_HORSES) {
    ax_val = cargo_id;
    related_cargos[0] = ax_val;
    primary_cargos[0] = ax_val;
    ax_val += 8;
  } else {
    ax_val = cargo_id;
    ax_val -= 8;
    related_cargos[0] = ax_val;
    primary_cargos[0] = ax_val;
    ax_val = cargo_id;
  }
  related_cargos[1] = ax_val;
  primary_cargos[1] = ax_val;
set_two_pairs:
  pair_count = 2;
begin_draw_pairs:
  pair_index = 0;
  /* @casm pad=nop */ goto check_pair_loop;
draw_pair_body:
  (/* @casm order=rtl */ pedia_draw_cargo_pair_trampoline(primary_cargos[pair_index], related_cargos[pair_index], cursor_y));
  cursor_y += 20;
  /* @casm form=inc */ ++pair_index;
check_pair_loop:
  ax_val = pair_count;
  if (pair_index < ax_val) goto draw_pair_body;
  crt_strcpy(text_buffer, pedia_cargo_prefix);
  append_int_to_buf(text_buffer, cargo_id);
  cursor_y += 10;
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  (/* @casm order=rtl */ report_tile_owner_value(0, pedia_cargo_names[cargo_id].name_id));
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Create a temporary preview unit, draw its variants and statistics, then release it. */
/* @casm-func addr=0x07E6 seg=0x0000 size=1733 cc=far-caller save-regs=si locals="int16_t row_count, uint8_t text_buffer[80], uint8_t buffer_54[2], int16_t left_x, int16_t cursor_y, uint8_t buffer_5a[2], int16_t variant_idx, int16_t owner_status, int16_t cur_x, int16_t preview_unit" label=ovl_22_thunk_1942 pad-after=1 */
void pedia_show_unit(int16_t unit_type) {
  int16_t row_count;
  uint8_t text_buffer[80];
  uint8_t buffer_54[2];
  int16_t left_x;
  int16_t cursor_y;
  uint8_t buffer_5a[2];
  int16_t variant_idx;
  /* @casm init=uninit */ int16_t owner_status;
  int16_t cur_x;
  int16_t preview_unit;
  int16_t ax_val;
  uint16_t si_val;

  ax_val = (pedia_create_preview_unit(0, -6, -6, pedia_preview_context));
  preview_unit = ax_val;
  if (/* @casm form=or */ ax_val < 0) {
    /* @casm branch=near */ goto done;
  }
  {
    uint16_t unit_off = (uint16_t)(ax_val * UNIT_STRIDE);
    pedia_unit_orders[unit_off] = 0;
    pedia_unit_types[unit_off] = (uint8_t)unit_type;
    pedia_unit_variants[unit_off] = 0x13;
    si_val = unit_off;
  }
  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  {
    /* @casm loc=bl */ uint8_t ut_b = pedia_unit_types[si_val];
    uint16_t ut_off = ut_b;
    ax_val = (int16_t)ut_off;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_unit_type_records) + ut_off)));
  }
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_UNIT);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    ax_val += 14;
    cursor_y += ax_val;
  }
  ax_val = 8;
  left_x = ax_val;
  cur_x = ax_val;
  if (pedia_unit_types[si_val] != 0) {
    /* @casm branch=near */ goto check_armed_unit;
  }
  pedia_unit_variants[si_val] = 0x1c;
  ov22_render_unit_tile(preview_unit, 0, 8, 100, 0, cursor_y);
  cur_x = 0x1a;
  row_count = 1;
  variant_idx = 0x19;
  do {
    {
      uint8_t var_byte = (uint8_t)variant_idx;
      uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
      pedia_unit_variants[unit_off] = var_byte;
    }
    ov22_render_unit_tile(preview_unit, 0, cur_x, 100, 0, cursor_y);
    cur_x += 0x12;
    /* @casm form=inc */ ++row_count;
    /* @casm form=inc */ ++variant_idx;
  } while (variant_idx <= 0x1b);
  variant_idx = 0;
  /* @casm pad=nop */ goto check_colonist_variant;
next_colonist_variant:
  /* @casm form=inc */ ++variant_idx;
check_colonist_variant:
  if (variant_idx > 0x16) {
    /* @casm branch=near */ goto draw_name_line;
  }
  if (variant_idx == 0x13) goto next_colonist_variant;
  if (variant_idx == 0x12) goto next_colonist_variant;
  {
    uint8_t var_byte = (uint8_t)variant_idx;
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    pedia_unit_variants[unit_off] = var_byte;
  }
  ov22_render_unit_tile(preview_unit, 0, cur_x, 100, 0, cursor_y);
  cur_x += 0x12;
  /* @casm form=inc */ ++row_count;
  if (row_count < 0x11) goto next_colonist_variant;
  row_count = 0;
  ax_val = left_x;
  cur_x = ax_val;
  cursor_y += 0x14;
  /* @casm pad=nop */ goto next_colonist_variant;
check_armed_unit:
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    if (pedia_unit_types[unit_off] != 1 &&
        pedia_unit_types[unit_off] != 4 &&
        pedia_unit_types[unit_off] != 2 &&
        pedia_unit_types[unit_off] != 5 &&
        pedia_unit_types[unit_off] != 3) goto draw_single_unit;
  }
  ax_val = get_colony_owner_status(preview_unit);
  owner_status = ax_val;
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    pedia_unit_variants[unit_off] = 0x13;
    {
      int16_t u_ax = preview_unit;
      /* @casm form=sub-zero */ int16_t z_dx = 0;
      si_val = unit_off;
      ov22_render_unit_tile(u_ax, z_dx, cur_x, 100, 0, cursor_y);
    }
  }
  cur_x += 0x12;
  pedia_unit_variants[si_val] = (uint8_t)owner_status;
  if (owner_status == 0x17) {
    pedia_unit_variants[si_val] = 0x15;
  }
  ov22_render_unit_tile(preview_unit, 0, cur_x, 100, 0, cursor_y);
  cur_x += 0x12;
  goto draw_name_line;
draw_single_unit:
  ov22_render_unit_tile(preview_unit, 0, cur_x, 100, 0, cursor_y);
  cur_x += 0x12;
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    if (pedia_unit_types[unit_off] != 0xb) goto draw_name_line;
    pedia_unit_flags[unit_off] |= 0x80;
    {
      int16_t u_ax = preview_unit;
      /* @casm form=sub-zero */ int16_t z_dx = 0;
      si_val = unit_off;
      ov22_render_unit_tile(u_ax, z_dx, cur_x, 100, 0, cursor_y);
    }
  }
  cur_x += 0x12;
  pedia_unit_flags[si_val] &= 0x7f;
draw_name_line:
  text_buffer[0] = 0;
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    /* @casm loc=cx */ uint16_t tmp_cx;
    ax_val = (int16_t)(/* @casm form=lea */ (unit_off + (COL_PATCH_UNIT_DS_BASE + 2)));
    unit_off = (uint16_t)ax_val;
    unit_off = *pedia_near_byte_ptr(unit_off);
    tmp_cx = unit_off;
    unit_off <<= 1;
    unit_off += tmp_cx;
    unit_off <<= 1;
    unit_off += tmp_cx;
    unit_off <<= 1;
    /* @casm loc=cx */ uint8_t *buf_cx;
    si_val = (uint16_t)ax_val;
    (/* @casm order=rtl */ pedia_append_fmt((buf_cx = text_buffer), *(uint16_t *)(((uint8_t *)pedia_unit_type_records) + unit_off)));
  }
  if (((*pedia_near_byte_ptr(si_val) != 1) && (*pedia_near_byte_ptr(si_val) != 4) && (*pedia_near_byte_ptr(si_val) != 2) && (*pedia_near_byte_ptr(si_val) != 5)) && (*pedia_near_byte_ptr(si_val) != 3)) goto check_artillery_name;
  pedia_append_space(text_buffer);
  pedia_append_lparen(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_status_label);
  pedia_append_space(text_buffer);
  {
    uint16_t prof_off = (uint16_t)owner_status;
    prof_off <<= 3;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_profession_records) + prof_off + 2)));
  }
  pedia_append_rparen(text_buffer);
check_artillery_name:
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    if (pedia_unit_types[unit_off] != 0xb) goto render_name_line;
    si_val = unit_off;
    (/* @casm order=rtl */ pedia_append_space(text_buffer));
  }
  pedia_append_lparen(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_status_label);
  pedia_append_space(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_status_detail);
  pedia_append_space(text_buffer);
  {
    /* @casm loc=bl */ uint8_t ut_b = pedia_unit_types[si_val];
    uint16_t ut_off = ut_b;
    ax_val = (int16_t)ut_off;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_unit_type_records) + ut_off)));
  }
render_name_line:
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, cur_x, cursor_y + 6, (uint8_t)pedia_fg));
  cur_x = ax_val;
  cursor_y += 0x18;
  ax_val = left_x;
  cur_x = ax_val;
  text_buffer[0] = 0;
  pedia_append_fmt(text_buffer, pedia_unit_stats_heading);
  pedia_append_colon(text_buffer);
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    /* @casm loc=cx */ uint16_t tmp_cx;
    ax_val = (int16_t)(/* @casm form=lea */ (unit_off + (COL_PATCH_UNIT_DS_BASE + 2)));
    unit_off = (uint16_t)ax_val;
    unit_off = *pedia_near_byte_ptr(unit_off);
    tmp_cx = unit_off;
    unit_off <<= 1;
    unit_off += tmp_cx;
    unit_off <<= 1;
    unit_off += tmp_cx;
    unit_off <<= 1;
    tmp_cx = ((uint8_t *)pedia_unit_type_records)[unit_off + 5];
    /* @casm loc=cx */ uint8_t *buf_cx;
    si_val = (uint16_t)ax_val;
#ifdef __CASM__
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(buf_cx = text_buffer)), (int16_t)tmp_cx));
#else
    append_int_to_buf((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(buf_cx = text_buffer)), (int16_t)tmp_cx);
#endif
  }
  if (*pedia_near_byte_ptr(si_val) != 0xb) {
    /* @casm branch=near */ goto check_veteran_stat;
  }
  pedia_repeat_spaces(text_buffer, 3);
  pedia_append_lparen(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_stat2_label);
  pedia_append_colon(text_buffer);
  pedia_append_plus(text_buffer);
  {
    uint16_t ut_off = *pedia_near_byte_ptr(si_val);
    /* @casm loc=cx */ int16_t atk;
    ax_val = (int16_t)ut_off;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ax_val = ((uint8_t *)pedia_unit_type_records)[ut_off + 6];
    atk = ((uint8_t *)pedia_unit_type_records)[ut_off + 5];
    ax_val -= atk;
    append_int_to_buf((uint8_t far *)text_buffer, ax_val);
  }
  pedia_append_space(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_status_detail);
  pedia_append_colon(text_buffer);
  pedia_append_minus(text_buffer);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, 2));
  /* @casm pad=nop */ goto close_extra_stat;
check_veteran_stat:
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    if (pedia_unit_types[unit_off] != 1 && pedia_unit_types[unit_off] != 4) goto append_movement_stat;
  }
  pedia_repeat_spaces(text_buffer, 3);
  pedia_append_lparen(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_stat3_label);
  pedia_append_colon(text_buffer);
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    /* @casm loc=cx */ int16_t def_val;
    unit_off = pedia_unit_types[unit_off];
    ax_val = (int16_t)unit_off;
    unit_off <<= 1;
    unit_off += (uint16_t)ax_val;
    unit_off <<= 1;
    unit_off += (uint16_t)ax_val;
    unit_off <<= 1;
    ax_val = ((uint8_t *)pedia_unit_type_records)[unit_off + 6];
    def_val = ax_val;
    ax_val <<= 1;
    ax_val += def_val;
    ax_val >>= 1;
    (/* @casm form=shared-call */ append_int_to_buf((uint8_t far *)text_buffer, ax_val));
  }
close_extra_stat:
  pedia_append_rparen(text_buffer);
append_movement_stat:
  pedia_repeat_spaces(text_buffer, 3);
  pedia_append_fmt(text_buffer, pedia_unit_stat4_label);
  pedia_append_colon(text_buffer);
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    uint16_t ptr_dx;
    uint8_t div3;
    ax_val = (int16_t)(/* @casm form=lea */ (unit_off + (COL_PATCH_UNIT_DS_BASE + 2)));
    div3 = 3;
    unit_off = (uint16_t)ax_val;
    unit_off = *pedia_near_byte_ptr(unit_off);
    ptr_dx = unit_off;
    unit_off <<= 1;
    unit_off += ptr_dx;
    unit_off <<= 1;
    unit_off += ptr_dx;
    unit_off <<= 1;
    ptr_dx = (uint16_t)ax_val;
    ax_val = (uint8_t)((uint16_t)((uint8_t *)pedia_unit_type_records)[unit_off + 4] / (uint16_t)div3);
    si_val = ptr_dx;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, ax_val));
  }
  {
    uint16_t ut_off = *pedia_near_byte_ptr(si_val);
    ax_val = (int16_t)ut_off;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    if (pedia_unit_cargo_cap[ut_off] == 0) goto draw_stats_line;
  }
  pedia_repeat_spaces(text_buffer, 3);
  pedia_append_lparen(text_buffer);
  pedia_append_fmt(text_buffer, pedia_unit_stat5_label);
  pedia_append_colon(text_buffer);
  {
    uint16_t ut_off = *pedia_near_byte_ptr(si_val);
    ax_val = (int16_t)ut_off;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ut_off += (uint16_t)ax_val;
    ut_off <<= 1;
    ax_val = pedia_unit_cargo_cap[ut_off];
    append_int_to_buf((uint8_t far *)text_buffer, ax_val);
  }
  pedia_append_rparen(text_buffer);
draw_stats_line:
  (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, cur_x, cursor_y, (uint8_t)pedia_fg));
  crt_strcpy(text_buffer, pedia_unit_prefix);
  append_int_to_buf((uint8_t far *)text_buffer, unit_type);
  cursor_y += 0x0c;
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  {
    uint16_t unit_off = (uint16_t)(preview_unit * UNIT_STRIDE);
    /* @casm loc=bl */ uint8_t ut_b = pedia_unit_types[unit_off];
    unit_off = ut_b;
    ax_val = (int16_t)unit_off;
    unit_off <<= 1;
    unit_off += (uint16_t)ax_val;
    unit_off <<= 1;
    unit_off += (uint16_t)ax_val;
    unit_off <<= 1;
    (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)(((uint8_t *)pedia_unit_type_records) + unit_off)));
  }
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  ax_val = pedia_unit_count;
  /* @casm form=dec */ --ax_val;
  delete_unit_from_array(ax_val);
done:
  return;
}

/* Draw sample terrain tiles, special resources, yields, movement and defense. */
/* @casm-func addr=0x0EAC seg=0x0000 size=2420 cc=far-caller save-regs=di,si locals="int16_t is_hills_mountains, int16_t draw_x, uint8_t terrain_suffix[40], uint8_t text_buffer[80], int16_t draw_y, int16_t is_forest, uint8_t buffer_82[2], int16_t left_x, int16_t is_arctic, int16_t cursor_y, int16_t prod_val, int16_t bonus_val, int16_t bonus_id, int16_t grid_col, int16_t is_ocean, int16_t grid_row, uint8_t buffer_96[2], int16_t min_desc_y, int16_t box_right, int16_t yield_idx, int16_t base_tile, int16_t row_y, int16_t box_bottom, int16_t row_x, int16_t is_tundra_forest, int16_t bonus_tmp" label=ovl_22_thunk_1428 */
void pedia_show_terrain(int16_t terrain_type) {
  int16_t is_hills_mountains;
  int16_t draw_x;
  uint8_t terrain_suffix[40];
  uint8_t text_buffer[80];
  int16_t draw_y;
  int16_t is_forest;
  uint8_t buffer_82[2];
  int16_t left_x;
  int16_t is_arctic;
  int16_t cursor_y;
  int16_t prod_val;
  int16_t bonus_val;
  int16_t bonus_id;
  int16_t grid_col;
  int16_t is_ocean;
  int16_t grid_row;
  uint8_t buffer_96[2];
  int16_t min_desc_y;
  int16_t box_right;
  int16_t yield_idx;
  int16_t base_tile;
  int16_t row_y;
  int16_t box_bottom;
  int16_t row_x;
  int16_t is_tundra_forest;
  int16_t bonus_tmp;
  int16_t ax_val;
  int16_t si_val;
  /* @casm loc=di */ int16_t di_val;

  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  terrain_suffix[0] = 0;
  {
    uint16_t t_off = (uint16_t)terrain_type;
    t_off <<= 4;
    (/* @casm order=rtl */ pedia_append_fmt(terrain_suffix, *(uint16_t *)(((uint8_t *)pedia_terrain_records) + t_off)));
  }
  if (terrain_type >= PEDIA_TERRAIN_FOREST_MIN && terrain_type < PEDIA_TERRAIN_FOREST_ALT_MIN) {
    pedia_append_space(terrain_suffix);
    pedia_append_fmt(terrain_suffix, pedia_extra_kind_label);
  }
  crt_strcat(text_buffer, terrain_suffix);
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_TERRAIN);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    /* @casm form=inc */ ++ax_val;
    /* @casm form=inc */ ++ax_val;
    cursor_y += ax_val;
  }
  left_x = 7;
  if (terrain_type != PEDIA_TERRAIN_HILLS && terrain_type != PEDIA_TERRAIN_MOUNTAINS) goto not_hills_or_mountains;
  is_hills_mountains = 1;
  goto check_ocean;
not_hills_or_mountains:
  is_hills_mountains = 0;
check_ocean:
  if (terrain_type != TERRAIN_OCEAN && terrain_type != TERRAIN_HIGH_SEAS) goto not_ocean;
  is_ocean = 1;
  /* @casm pad=nop */ goto check_arctic;
not_ocean:
  is_ocean = 0;
check_arctic:
  if (terrain_type == PEDIA_TERRAIN_ARCTIC) {
    ax_val = 1;
    /* @casm pad=nop */ goto store_arctic;
  }
  /* @casm form=sub-zero */ ax_val = 0;
store_arctic:
  is_arctic = ax_val;
  if (is_hills_mountains != 0) {
    base_tile = 3;
    goto init_tundra_forest;
  }
  if (terrain_type >= PEDIA_TERRAIN_ARCTIC) {
    ax_val = terrain_type;
    /* @casm pad=nop */ goto store_base_tile;
  }
  ax_val = (uint8_t)terrain_type & 7;
store_base_tile:
  base_tile = ax_val;
init_tundra_forest:
  is_tundra_forest = 0;
  if (terrain_type >= PEDIA_TERRAIN_FOREST_MIN && terrain_type < PEDIA_TERRAIN_FOREST_ALT_MIN) goto mark_forest;
  if (terrain_type < PEDIA_TERRAIN_FOREST_ALT_MIN) goto not_forest;
  if (terrain_type >= PEDIA_TERRAIN_ARCTIC) goto not_forest;
mark_forest:
  is_forest = 1;
  /* @casm pad=nop */ goto check_tundra_forest;
not_forest:
  is_forest = 0;
check_tundra_forest:
  if (is_forest != 0 && base_tile == 1) {
    is_tundra_forest = 1;
    base_tile = 0x11;
  }
  {
    uint16_t b_idx = (uint16_t)terrain_type;
    b_idx <<= 1;
    ax_val = *(int16_t *)((uint8_t *)pedia_terrain_bonus_index + b_idx);
    bonus_id = ax_val;
  }
  {
    int16_t cx_val;
    ax_val = left_x;
    draw_x = ax_val;
    ax_val += 0x33;
    box_right = ax_val;
    cx_val = cursor_y;
    draw_y = cx_val;
    cx_val += 0x33;
    box_bottom = cx_val;
    {
      int16_t r_bx = ax_val;
      /* @casm loc=dx */ int16_t t_dx = cursor_y;
      si_val = ax_val;
      ax_val = left_x;
      di_val = cx_val;
      (/* @casm order=rtl */ pedia_draw_rect_outline_bx_dx_ax(
          r_bx, t_dx, ax_val, pedia_border_outer, cx_val,
          pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment));
    }
  }
  {
    int16_t l_ax = /* @casm form=inc */ (left_x + 1);
    int16_t r_bx = /* @casm form=lea */ (si_val + -1);
    int16_t t_dx = /* @casm form=inc */ (cursor_y + 1);
    pedia_draw_rect_outline_ax_bx_dx(
        l_ax,
        r_bx,
        t_dx,
        pedia_border_inner,
        /* @casm form=lea */ (di_val + -1),
        pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
  }
  grid_row = 0;
  /* @casm pad=nop */ goto grid_row_cond;
draw_river_overlay:
  pedia_draw_sprite_clipped(0x41, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
check_center_bottom:
  if (grid_col != 1) goto check_river_edges;
  if (grid_row != 2) goto check_river_edges;
  pedia_draw_sprite_clipped(0x96, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
check_river_edges:
  if (is_hills_mountains != 0) goto check_river_right;
  if (is_ocean != 0) goto check_river_right;
  if (is_arctic != 0) goto check_river_right;
  if (grid_col != 0) goto check_river_right;
  if (grid_row == 1) {
    (/* @casm form=shared-call */ pedia_draw_sprite_clipped(0x17, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment));
    goto check_river_right;
  }
  if (grid_row != 2) goto check_river_right;
  (/* @casm form=shared-call */ pedia_draw_sprite_clipped(0x1b, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment));
check_river_right:
  if (is_ocean != 0) goto check_bonus_sprite;
  if (grid_col != 2) goto check_bonus_sprite;
  if (grid_row == 0) {
    pedia_draw_sprite_clipped(0x53, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
    (/* @casm form=shared-call */ pedia_draw_sprite_clipped(0x56, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment));
    goto check_bonus_sprite;
  }
  if (grid_row != 1) goto check_bonus_sprite;
  pedia_draw_sprite_clipped(0x52, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
  (/* @casm form=shared-call */ pedia_draw_sprite_clipped(0x55, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment));
check_bonus_sprite:
  if (grid_col == 1 && grid_row == 1 && bonus_id != -1) {
    pedia_draw_sprite_clipped((bonus_id + 0x5a), /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
  }
  /* @casm form=inc */ ++grid_col;
grid_col_cond:
  if (grid_col >= 3) {
    /* @casm branch=near */ goto grid_row_inc;
  }
  (/* @casm order=rtl */ pedia_copy_tile_16x16(
      pedia_tile_graphics_offset,
      pedia_tile_graphics_segment,
      base_tile,
      &pedia_screen,
      (draw_x = (ax_val = /* @casm form=inc */ ((/* @casm form=inc */ (((grid_col << 4) + left_x) + 1)) + 1))),
      draw_y));
  if (is_forest != 0 && is_tundra_forest == 0) {
    {
      uint16_t r_si = (uint16_t)grid_row;
      uint16_t r_ax = r_si;
      uint16_t c_bx;
      r_si <<= 1;
      r_si += r_ax;
      c_bx = (uint16_t)grid_col;
      r_ax = pedia_terrain_pattern[c_bx + r_si];
      r_ax += 0x41;
      pedia_draw_sprite_clipped((int16_t)r_ax, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
    }
  }
  if (terrain_type == PEDIA_TERRAIN_MOUNTAINS) {
    {
      uint16_t r_si = (uint16_t)grid_row;
      uint16_t r_ax = r_si;
      uint16_t c_bx;
      r_si <<= 1;
      r_si += r_ax;
      c_bx = (uint16_t)grid_col;
      r_ax = pedia_terrain_pattern[c_bx + r_si];
      r_ax += 0x31;
      pedia_draw_sprite_clipped((int16_t)r_ax, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
    }
  }
  if (terrain_type == PEDIA_TERRAIN_HILLS) {
    {
      uint16_t r_si = (uint16_t)grid_row;
      uint16_t r_ax = r_si;
      uint16_t c_bx;
      r_si <<= 1;
      r_si += r_ax;
      c_bx = (uint16_t)grid_col;
      r_ax = pedia_terrain_pattern[c_bx + r_si];
      r_ax += 0x21;
      pedia_draw_sprite_clipped((int16_t)r_ax, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
    }
  }
  if (is_hills_mountains != 0) {
    /* @casm branch=near */ goto check_river_edges;
  }
  if (is_ocean != 0) {
    /* @casm branch=near */ goto check_river_edges;
  }
  if (is_forest != 0) {
    /* @casm branch=near */ goto check_river_edges;
  }
  if (is_arctic != 0) {
    /* @casm branch=near */ goto check_river_edges;
  }
  if (grid_col == 1) {
    /* @casm branch=near */ goto check_center_bottom;
  }
  if (grid_row == 1) {
    /* @casm branch=near */ goto check_center_bottom;
  }
  if (terrain_type != PEDIA_TERRAIN_TUNDRA) {
    /* @casm branch=near */ goto draw_river_overlay;
  }
  pedia_copy_tile_16x16(
      pedia_tile_graphics_offset,
      pedia_tile_graphics_segment,
      0x11,
      &pedia_screen,
      draw_x,
      draw_y);
  /* @casm pad=nop */ goto check_center_bottom;
grid_row_inc:
  /* @casm form=inc */ ++grid_row;
grid_row_cond:
  if (grid_row < 3) {
    ax_val = grid_row;
    ax_val <<= 4;
    ax_val += cursor_y;
    /* @casm form=inc */ ++ax_val;
    /* @casm form=inc */ ++ax_val;
    draw_y = ax_val;
    grid_col = 0;
    goto grid_col_cond;
  }
  ax_val = cursor_y;
  ax_val += 0x40;
  min_desc_y = ax_val;
  left_x += 0x38;
  ax_val = cursor_y;
  row_y = ax_val;
  yield_idx = 0;
  /* @casm pad=nop */ goto yield_loop_cond;
yield_label_land_or_sea:
  if (yield_idx < 8) {
    (/* @casm form=shared-call */ pedia_append_fmt(text_buffer, pedia_land_yield_label));
    /* @casm pad=nop */ goto yield_label_done;
  }
  (/* @casm form=shared-call */ pedia_append_fmt(text_buffer, pedia_sea_yield_label));
yield_label_done:
  crt_strcat(text_buffer, pedia_terrain_separator);
  pedia_append_fmt(text_buffer, pedia_yield_detail_label);
  pedia_append_colon(text_buffer);
  pedia_append_plus(text_buffer);
  if (yield_idx == 5) {
    ax_val = 1;
    /* @casm pad=nop */ goto store_bonus_modifier;
  }
  /* @casm form=sub-zero */ ax_val = 0;
store_bonus_modifier:
  bonus_tmp = ax_val;
  if (yield_idx == 4) {
    ax_val = 1;
  } else {
    /* @casm form=sub-zero */ ax_val = 0;
  }
  ax_val += bonus_tmp;
  /* @casm form=inc */ ++ax_val;
  append_int_to_buf((uint8_t far *)text_buffer, ax_val);
  {
    /* @casm loc=cx */ uint8_t *buf_cx;
#ifdef __CASM__
    ax_val = (/* @casm order=rtl */ pedia_draw_text(
        (uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(buf_cx = text_buffer)),
        row_x,
        (si_val = (ax_val = (row_y + 6))),
        (uint8_t)pedia_fg));
#else
    ax_val = (pedia_draw_text(
        (uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(buf_cx = text_buffer)),
        row_x,
        (si_val = (ax_val = (row_y + 6))),
        (uint8_t)pedia_fg));
#endif
    row_x = ax_val;
  }
  ax_val = (get_terrain_production_bonus(bonus_id, yield_idx));
  bonus_val = ax_val;
  if (/* @casm form=or */ ax_val == 0) {
    /* @casm branch=near */ goto draw_expert_suffix;
  }
  text_buffer[0] = 0;
  pedia_repeat_spaces(text_buffer, 1);
  row_x = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, row_x, si_val, (uint8_t)pedia_fg));
  {
    int16_t sp_ax = (bonus_id + 0x5a);
    /* @casm form=lea */ struct PediaDisplayBuffer *sf_bx = &pedia_screen;
    int16_t rx_dx = row_x;
    pedia_draw_sprite_clipped(sp_ax, sf_bx, rx_dx, row_y, pedia_terrain_sprites_offset, pedia_terrain_sprites_segment);
  }
  row_x += 0x12;
  text_buffer[0] = 0;
  if (bonus_id == 4) {
    (/* @casm form=shared-call */ pedia_append_fmt(text_buffer, pedia_special_bonus_name));
    /* @casm pad=nop */ goto bonus_name_done;
  }
  {
    uint16_t b_off = (uint16_t)bonus_id;
    b_off <<= 1;
    (/* @casm form=shared-call order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)((uint8_t *)pedia_bonus_name_ids + b_off)));
  }
bonus_name_done:
  pedia_append_colon(text_buffer);
  if (bonus_val < 0) {
    pedia_append_times(text_buffer);
    (/* @casm form=shared-call order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, 2));
    /* @casm pad=nop */ goto draw_bonus_text;
  }
  if (yield_idx == 5) {
    bonus_val <<= 1;
  }
  pedia_append_plus(text_buffer);
  append_int_to_buf((uint8_t far *)text_buffer, bonus_val);
  if (yield_idx != 8 && yield_idx != 0) goto draw_bonus_text;
  crt_strcat(text_buffer, pedia_bonus_separator);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, (bonus_val << 1)));
draw_bonus_text:
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, row_x, (row_y + 6), (uint8_t)pedia_selected_fg));
  row_x = ax_val;
draw_expert_suffix:
  text_buffer[0] = 0;
  pedia_repeat_spaces(text_buffer, 4);
  pedia_append_fmt(text_buffer, pedia_yield_suffix_label);
  pedia_append_colon(text_buffer);
  if (yield_idx != 0 && yield_idx != 8) goto expert_times_2;
  pedia_append_plus(text_buffer);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, 3));
  goto draw_expert_text;
expert_times_2:
  pedia_append_times(text_buffer);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, 2));
draw_expert_text:
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, row_x, (row_y + 6), (uint8_t)pedia_fg));
  row_x = ax_val;
  row_y += 0x10;
yield_loop_inc:
  /* @casm form=inc */ ++yield_idx;
yield_loop_cond:
  if (yield_idx >= 9) {
    /* @casm branch=near */ goto draw_move_defense;
  }
  {
    uint16_t y_bx;
    si_val = terrain_type;
    si_val <<= 4;
    y_bx = (uint16_t)yield_idx;
    if (pedia_terrain_yields[y_bx + (uint16_t)si_val] == 0) goto yield_loop_inc;
    pedia_draw_sprite_clipped(((int16_t)y_bx + 0x52), /* @casm form=lea */ &pedia_screen, left_x, row_y, pedia_icons_offset, pedia_icons_segment);
  }
  ax_val = left_x;
  ax_val += 0x0c;
  row_x = ax_val;
  text_buffer[0] = 0;
  {
    uint16_t prof_off = (uint16_t)yield_idx;
    prof_off <<= 3;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_profession_records) + prof_off)));
  }
  pedia_append_colon(text_buffer);
  {
    uint16_t y_bx;
    si_val = terrain_type;
    si_val <<= 4;
    y_bx = (uint16_t)yield_idx;
    ax_val = pedia_terrain_yields[y_bx + (uint16_t)si_val];
    prod_val = ax_val;
    if (/* @casm form=or */ y_bx == 0) goto inc_prod;
    if (y_bx != 8) goto check_double_yield;
inc_prod:
    /* @casm form=inc */ ++prod_val;
check_double_yield:
    if (y_bx == 5) {
      prod_val <<= 1;
    }
  }
  append_int_to_buf((uint8_t far *)text_buffer, prod_val);
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, row_x, (row_y + 6), (uint8_t)pedia_selected_fg));
  row_x = ax_val;
  text_buffer[0] = 0;
  pedia_repeat_spaces(text_buffer, 4);
  if (yield_idx > 3) {
    /* @casm branch=near */ goto yield_label_land_or_sea;
  }
  (/* @casm form=shared-call */ pedia_append_fmt(text_buffer, pedia_base_yield_label));
  /* @casm pad=nop */ goto yield_label_done;
draw_move_defense:
  text_buffer[0] = 0;
  pedia_append_fmt(text_buffer, pedia_movement_label);
  pedia_append_colon(text_buffer);
  {
    uint16_t t_off = (uint16_t)terrain_type;
    t_off <<= 4;
    ax_val = pedia_terrain_move[t_off];
    si_val = (int16_t)t_off;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, ax_val));
  }
  pedia_repeat_spaces(text_buffer, 4);
  pedia_append_fmt(text_buffer, pedia_defense_label);
  pedia_append_colon(text_buffer);
  pedia_append_plus(text_buffer);
  {
    uint16_t def_pct = (uint16_t)((uint8_t)0x19) * (uint16_t)((struct PediaTerrainRecord *)((uint8_t *)pedia_terrain_records + (uint16_t)si_val))->defense_quarters;
    append_int_to_buf((uint8_t far *)text_buffer, (int16_t)def_pct);
  }
  pedia_append_percent(text_buffer);
  (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, left_x, (row_y + 6), (uint8_t)pedia_fg));
  row_y += 0x17;
  ax_val = row_y;
  if (ax_val < min_desc_y) {
    ax_val = min_desc_y;
  }
  cursor_y = ax_val;
  {
    /* @casm loc=cx */ uint8_t *buf_cx;
    si_val = ax_val;
    (/* @casm order=rtl */ crt_strcpy((buf_cx = text_buffer), pedia_terrain_prefix));
  }
  append_int_to_buf((uint8_t far *)text_buffer, terrain_type);
  pedia_description_y = si_val;
  draw_display_viewport_inner_18606(0, (uint8_t far *)terrain_suffix);
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Render the profession, associated buildings and output commodity. */
/* @casm-func addr=0x1820 seg=0x0000 size=904 cc=far-caller save-regs=si locals="int16_t building_type, int16_t right_x, uint8_t text_buffer[80], uint8_t buffer_56[2], int16_t left_x, int16_t cursor_y, int16_t has_building, int16_t col_x, int16_t sprite_id, int16_t base_y, uint8_t buffer_64[2], int16_t sprite_height, int16_t cur_x, int16_t y_off" label=ovl_22_thunk_18DE */
void pedia_show_profession(int16_t profession_id) {
  int16_t building_type;
  int16_t right_x;
  uint8_t text_buffer[80];
  uint8_t buffer_56[2];
  int16_t left_x;
  int16_t cursor_y;
  int16_t has_building;
  int16_t col_x;
  int16_t sprite_id;
  int16_t base_y;
  uint8_t buffer_64[2];
  int16_t sprite_height;
  int16_t cur_x;
  int16_t y_off;
  int16_t ax_val;
  int16_t si_val;

  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), (sprite_height = 0), VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  {
    uint16_t prof_off = (uint16_t)profession_id;
    prof_off <<= 3;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_profession_records) + prof_off)));
  }
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_PROFESSION);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    uint16_t font_ptr = pedia_font_offset;
    dos_set_es(pedia_font_segment);
    ax_val = (uint8_t)dos_es_load8(font_ptr);
    /* @casm form=inc */ ++ax_val;
    /* @casm form=inc */ ++ax_val;
    cursor_y += ax_val;
  }
  /* @casm form=inc */ ++cursor_y;
  left_x = 10;
  ax_val = get_building_type(profession_id);
  building_type = ax_val;
  if (/* @casm form=or */ ax_val < 0) {
    cursor_y += 11;
  }
  ax_val = left_x;
  cur_x = ax_val;
  /* @casm form=sub-zero */ ax_val = 0;
  y_off = ax_val;
  has_building = ax_val;
  if (building_type >= ax_val) {
    has_building = 1;
    si_val = building_type;
    ax_val = si_val;
    si_val <<= 1;
    si_val += ax_val;
    si_val <<= 2;
    {
      /* @casm loc=bx */ uint16_t spr_ptr = pedia_building_sprites_offset;
      dos_set_es(pedia_building_sprites_segment);
      ax_val = dos_es_load16((uint16_t)(spr_ptr + (uint16_t)si_val + 0x4c));
      sprite_height = ax_val;
      ax_val >>= 1;
      ax_val -= 7;
      y_off = ax_val;
    }
  }
  ax_val = profession_id;
  ax_val += 0x52;
  sprite_id = ax_val;
  if (profession_id == PROF_INDIAN_CONVERT) {
    sprite_id = 0x43;
  }
  (/* @casm order=rtl */ pedia_draw_sprite_clipped(sprite_id, /* @casm form=lea */ &pedia_screen, cur_x, (si_val = (ax_val = y_off + cursor_y)), pedia_icons_offset, pedia_icons_segment));
  text_buffer[0] = 0;
  {
    uint16_t prof_off = (uint16_t)profession_id;
    prof_off <<= 3;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_profession_records) + prof_off + 2)));
  }
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, (cur_x += 14), /* @casm form=lea */ (si_val + 6), (uint8_t)pedia_selected_fg));
  cur_x = ax_val;
  cur_x += 24;
  ax_val = cur_x;
  col_x = ax_val;
  {
    /* @casm loc=cx */ int16_t saved_y = cursor_y;
    base_y = saved_y;
  }
  right_x = ax_val;
  if (building_type < 0) {
    /* @casm branch=near */
    goto building_loop_cond;
  }
  right_x = -1;
  /* @casm pad=nop */ goto building_loop_cond;
building_loop_body:
  si_val = building_type;
  ax_val = si_val;
  si_val <<= 1;
  si_val += ax_val;
  si_val <<= 2;
  {
    /* @casm loc=bx */ uint16_t spr_ptr = pedia_building_sprites_offset;
    dos_set_es(pedia_building_sprites_segment);
    ax_val = dos_es_load16((uint16_t)(spr_ptr + (uint16_t)si_val + 0x4c));
    sprite_height = ax_val;
    ax_val >>= 1;
    ax_val -= 7;
    y_off = ax_val;
    (/* @casm order=rtl */ pedia_draw_sprite_clipped(/* @casm form=inc */ (building_type + 1), /* @casm form=lea */ &pedia_screen, col_x, cursor_y, spr_ptr, dos_get_es()));
    spr_ptr = pedia_building_sprites_offset;
    dos_set_es(pedia_building_sprites_segment);
    ax_val = dos_es_load16((uint16_t)(spr_ptr + (uint16_t)si_val + 0x4a));
    ax_val += col_x;
    ax_val += 3;
    cur_x = ax_val;
  }
  text_buffer[0] = 0;
  (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_building_records) + (uint16_t)si_val)));
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, cur_x, y_off + cursor_y + 6, (uint8_t)pedia_selected_fg));
  cur_x = ax_val;
  if (right_x < 0) {
    ax_val += 24;
    right_x = ax_val;
  }
  ax_val = sprite_height;
  ax_val += 4;
  cursor_y += ax_val;
  {
    int16_t b_off = building_type;
    ax_val = b_off;
    b_off <<= 1;
    b_off += ax_val;
    b_off <<= 2;
    ax_val = *(int8_t *)(((uint8_t *)pedia_building_records) + (uint16_t)b_off + 4);
    building_type = ax_val;
  }
building_loop_cond:
  if (building_type >= 0) {
    /* @casm branch=near */ goto building_loop_body;
  }
  if (profession_id >= PROF_FREE_COLONIST) {
    /* @casm branch=near */ goto finish_layout;
  }
  ax_val = profession_id;
  ax_val += 0x17;
  sprite_id = ax_val;
  if (profession_id == PROF_EXPERT_FISHERMAN) {
    sprite_id = 0x3a;
  }
  if (profession_id == PROF_MASTER_CARPENTER) {
    sprite_id = 0x37;
  }
  if (profession_id == PROF_FIREBRAND_PREACHER) {
    sprite_id = 0x39;
  }
  if (profession_id == PROF_ELDER_STATESMAN) {
    sprite_id = 0x3f;
  }
  pedia_draw_sprite_clipped(sprite_id, /* @casm form=lea */ &pedia_screen, right_x, /* @casm form=inc */ (y_off + base_y + 2), pedia_icons_offset, pedia_icons_segment);
  right_x += 16;
  text_buffer[0] = 0;
  ax_val = profession_id;
  sprite_id = ax_val;
  if (ax_val == 0x0d) {
    sprite_id = 0x10;
  }
  if (ax_val == 0x10) {
    sprite_id = 0x11;
  }
  if (ax_val == 0x11) {
    sprite_id = 0x12;
  }
  {
    uint16_t cargo_idx = (uint16_t)sprite_id;
    cargo_idx <<= 1;
    ax_val = *(uint16_t *)(((uint8_t *)pedia_cargo_names) + cargo_idx);
    sprite_id = ax_val;
  }
  if (profession_id == PROF_EXPERT_FISHERMAN) {
    ax_val = pedia_unknown_cargo_label;
    sprite_id = ax_val;
  }
  pedia_append_fmt(text_buffer, ax_val);
  (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, right_x, y_off + base_y + 6, (uint8_t)pedia_selected_fg));
finish_layout:
  if (has_building != 0) {
    cursor_y += 4;
    /* @casm pad=nop */ goto show_description;
  }
  cursor_y += 20;
show_description:
  crt_strcpy(text_buffer, pedia_profession_prefix);
  append_int_to_buf(text_buffer, profession_id);
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  {
    uint16_t prof_off = (uint16_t)profession_id;
    prof_off <<= 3;
    (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)(((uint8_t *)pedia_profession_records) + prof_off)));
  }
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Display the building sprite, worker profession, cargo output and prerequisite. */
/* @casm-func addr=0x1BA8 seg=0x0000 size=895 cc=far-caller save-regs=si locals="int16_t label_dx, int16_t y_off, uint8_t text_buffer[80], uint8_t buffer_56[2], int16_t left_x, int16_t cursor_y, int16_t sprite_id, int16_t cargo_sprite, uint8_t buffer_60[2], int16_t prof_id, int16_t sprite_width, int16_t cargo_id, int16_t cur_x, int16_t sprite_height, int16_t base_y" label=ovl_22_thunk_1902 pad-after=1 */
void pedia_show_building(int16_t building_id) {
  int16_t label_dx;
  int16_t y_off;
  uint8_t text_buffer[80];
  uint8_t buffer_56[2];
  int16_t left_x;
  int16_t cursor_y;
  int16_t sprite_id;
  int16_t cargo_sprite;
  uint8_t buffer_60[2];
  int16_t prof_id;
  int16_t sprite_width;
  int16_t cargo_id;
  int16_t cur_x;
  int16_t sprite_height;
  int16_t base_y;
  int16_t ax_val;
  int16_t si_val;

  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  {
    int16_t b_off = building_id;
    ax_val = b_off;
    b_off <<= 1;
    b_off += ax_val;
    b_off <<= 2;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_building_records) + (uint16_t)b_off)));
  }
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_BUILDING);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 14;
    cursor_y += ax_val;
  }
  left_x = 10;
  if (building_id != BUILDING_WAREHOUSE_EXPANSION && building_id != BUILDING_CAPITOL_EXPANSION) goto draw_building_sprite;
  sprite_height = 24;
  /* @casm form=sub-zero */ ax_val = 0;
  sprite_width = ax_val;
  /* @casm pad=nop */ goto set_label_dx;
draw_building_sprite:
  ax_val = building_id;
  sprite_id = ax_val;
  if (ax_val == 17) {
    sprite_id = 46;
  }
  {
    int16_t spr_off = sprite_id;
    ax_val = spr_off;
    spr_off <<= 1;
    spr_off += ax_val;
    spr_off <<= 2;
    spr_off += pedia_building_sprites_offset;
    dos_set_es(pedia_building_sprites_segment);
    ax_val = dos_es_load16((uint16_t)(spr_off + 0x4a));
    sprite_width = ax_val;
    ax_val = dos_es_load16((uint16_t)(spr_off + 0x4c));
    sprite_height = ax_val;
  }
  (/* @casm order=rtl */ pedia_draw_sprite_clipped(
      /* @casm form=inc */ (sprite_id + 1),
      /* @casm form=lea */ &pedia_screen,
      left_x,
      cursor_y,
      pedia_building_sprites_offset,
      dos_get_es()));
  ax_val = sprite_width;
  ax_val += 3;
set_label_dx:
  label_dx = ax_val;
  ax_val = sprite_height;
  ax_val >>= 1;
  if ((ax_val -= 7) < 0) {
    /* @casm form=sub-zero */ ax_val = 0;
  }
  y_off = ax_val;
  ax_val += cursor_y;
  base_y = ax_val;
  text_buffer[0] = 0;
  {
    int16_t b_off = building_id;
    /* @casm loc=cx */ int16_t tmp = b_off;
    b_off <<= 1;
    b_off += tmp;
    b_off <<= 2;
    {
      /* @casm loc=cx */ uint8_t *buf = text_buffer;
      (/* @casm order=rtl */ pedia_append_fmt(buf, *(uint16_t *)(((uint8_t *)pedia_building_records) + (uint16_t)b_off)));
    }
  }
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, left_x + label_dx, (base_y + 6), (uint8_t)pedia_selected_fg));
  cur_x = ax_val;
  cur_x += 24;
  ax_val = pedia_building_profession(building_id);
  prof_id = ax_val;
  if (ax_val != PROF_STUDENT && ax_val != PROF_VETERAN_SOLDIER) goto check_prof;
  prof_id = -1;
check_prof:
  if (prof_id < 0) {
    /* @casm branch=near */ goto after_prof;
  }
  pedia_draw_sprite_clipped(
      (prof_id + 0x52),
      /* @casm form=lea */ &pedia_screen,
      cur_x,
      base_y,
      pedia_icons_offset,
      pedia_icons_segment);
  text_buffer[0] = 0;
  {
    uint16_t p_off = (uint16_t)prof_id;
    p_off <<= 3;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_profession_records) + p_off + 2)));
  }
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, (cur_x += 14), (base_y + 6), (uint8_t)pedia_selected_fg));
  cur_x = ax_val;
  cur_x += 24;
  ax_val = prof_id;
  cargo_id = ax_val;
  ax_val += 0x17;
  cargo_sprite = ax_val;
  if (prof_id == PROF_MASTER_CARPENTER) {
    cargo_id = PEDIA_HAMMERS;
    cargo_sprite = 0x37;
  }
  if (prof_id == PROF_FIREBRAND_PREACHER) {
    cargo_id = PEDIA_CROSSES;
    cargo_sprite = 0x39;
  }
  if (prof_id == PROF_ELDER_STATESMAN) {
    cargo_id = PEDIA_BELLS;
    cargo_sprite = 0x3f;
  }
  pedia_draw_sprite_clipped(
      cargo_sprite,
      /* @casm form=lea */ &pedia_screen,
      cur_x,
      /* @casm form=inc */ (base_y + 2),
      pedia_icons_offset,
      pedia_icons_segment);
  text_buffer[0] = 0;
  {
    uint16_t c_off = (uint16_t)cargo_id;
    c_off <<= 1;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_cargo_names) + c_off)));
  }
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, (cur_x += 14), (base_y + 6), (uint8_t)pedia_selected_fg));
  cur_x = ax_val;
after_prof:
  ax_val = sprite_height;
  ax_val += 12;
  cursor_y += ax_val;
  {
    int16_t b_off = building_id;
    ax_val = b_off;
    b_off <<= 1;
    b_off += ax_val;
    b_off <<= 2;
    if (*(int8_t *)(((uint8_t *)pedia_building_records) + (uint16_t)b_off + 3) < 0) goto show_article;
    text_buffer[0] = 0;
    si_val = b_off;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, pedia_prerequisite_label));
  }
  pedia_append_colon(text_buffer);
  {
    int16_t prereq_off;
    ax_val = *(int8_t *)(((uint8_t *)pedia_building_records) + (uint16_t)si_val + 3);
    prereq_off = ax_val;
    prereq_off <<= 1;
    prereq_off += ax_val;
    prereq_off <<= 2;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_building_records) + (uint16_t)prereq_off)));
  }
  ax_val = (/* @casm order=rtl */ pedia_draw_text((uint8_t far *)text_buffer, left_x, cursor_y, (uint8_t)pedia_fg));
  cur_x = ax_val;
  cursor_y += 20;
show_article:
  crt_strcpy(text_buffer, pedia_building_prefix);
  append_int_to_buf(text_buffer, building_id);
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  {
    int16_t b_off = building_id;
    ax_val = b_off;
    b_off <<= 1;
    b_off += ax_val;
    b_off <<= 2;
    (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)(((uint8_t *)pedia_building_records) + (uint16_t)b_off)));
  }
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Display the Founding Father article. */
/* @casm-func addr=0x1F28 seg=0x0000 size=276 cc=far-caller save-regs=si locals="uint8_t text_buffer[80], uint8_t buffer_52[2], int16_t left_x, int16_t cursor_y, uint8_t buffer_58[2]" label=ovl_22_thunk_2062 */
void pedia_show_father(int16_t father_id) {
  uint8_t text_buffer[80];
  uint8_t buffer_52[2]; /* Reserved original frame space. */
  int16_t left_x;
  int16_t cursor_y;
  uint8_t buffer_58[2]; /* Reserved original frame space. */
  uint16_t saved_offset;
  int16_t ax_val;
  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  {
    uint16_t offset = father_id;
    ax_val = offset;
    offset <<= 1;
    offset += ax_val;
    offset <<= 1;
    saved_offset = offset;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_father_records) + offset)));
  }
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_FATHER);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 14;
    cursor_y += ax_val;
  }
  left_x = 10;
  crt_strcpy(text_buffer, pedia_father_prefix);
  append_int_to_buf(text_buffer, father_id);
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)(((uint8_t *)pedia_father_records) + saved_offset)));
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Display a miscellaneous encyclopedia topic. */
/* @casm-func addr=0x203C seg=0x0000 size=270 cc=far-caller save-regs=si locals="uint8_t text_buffer[80], uint8_t buffer_52[2], int16_t left_x, int16_t cursor_y, uint8_t buffer_58[2]" label=ovl_22_thunk_29B4 */
void pedia_show_misc(int16_t entry_id) {
  uint8_t text_buffer[80];
  uint8_t buffer_52[2]; /* Reserved original frame space. */
  int16_t left_x;
  int16_t cursor_y;
  uint8_t buffer_58[2]; /* Reserved original frame space. */
  uint16_t saved_offset;
  int16_t ax_val;
  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 7;
    cursor_y = ax_val;
  }
  text_buffer[0] = 0;
  pedia_append_lparen(text_buffer);
  {
    uint16_t offset = entry_id;
    offset <<= 1;
    saved_offset = offset;
    (/* @casm order=rtl */ pedia_append_fmt(text_buffer, *(uint16_t *)(((uint8_t *)pedia_misc_name_ids) + offset)));
  }
  pedia_append_colon(text_buffer);
  pedia_append_article_trampoline(text_buffer, PEDIA_MISC);
  pedia_append_rparen(text_buffer);
  (/* @casm order=rtl */ pedia_draw_centered((uint8_t far *)text_buffer, 0, VGA_SCREEN_WIDTH, cursor_y, (uint8_t)pedia_selected_fg));
  {
    ax_val = (uint8_t) pedia_font[0];
    ax_val += 14;
    cursor_y += ax_val;
  }
  left_x = 10;
  crt_strcpy(text_buffer, pedia_misc_prefix);
  append_int_to_buf(text_buffer, entry_id);
  ax_val = cursor_y;
  pedia_description_y = ax_val;
  (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)(((uint8_t *)pedia_misc_name_ids) + saved_offset)));
  pedia_show_article_trampoline(text_buffer);
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  return;
}

/* Redraw visible topics and header navigation, highlighting the selected item. */
/* @casm-func addr=0x214A seg=0x0000 size=472 cc=far-caller locals="uint8_t article_text[80], int16_t entry_x, int16_t text_x, int16_t entry_y, int16_t entry_index, int16_t text_y, int16_t box_width, int16_t box_height, int16_t text_color, int16_t header_color" label=ovl_22_thunk_29EC */
void pedia_draw_list_page(int16_t selected, int16_t present) {
  uint8_t article_text[80];
  int16_t entry_x;
  int16_t text_x;
  int16_t entry_y;
  int16_t entry_index;
  int16_t text_y;
  int16_t box_width;
  int16_t box_height;
  int16_t text_color;
  int16_t header_color;
  int16_t ax_val;
  uint8_t fg_byte;
  pedia_blit_buffers(
      0, 15, VGA_SCREEN_WIDTH, 185,
      pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment,
      pedia_back_buffer.rows, pedia_back_buffer.stride, pedia_back_offset, pedia_back_segment);
  ax_val = pedia_first_column * PEDIA_ROWS_PER_COLUMN;
  entry_index = ax_val;
  goto check_entry;
normal_fg:
  fg_byte = pedia_fg;
render_entry:
  ax_val = (uint16_t)fg_byte;
  text_color = ax_val;
  pedia_set_font_colors(-1, text_color, text_color, ax_val);
  pedia_render_font_string(
      /* @casm form=lea */ &pedia_screen,
      text_x,
      text_y,
      0,
      (uint8_t far *)article_text,
      pedia_font_offset,
      pedia_font_segment);
next_entry:
  /* @casm form=inc */ ++entry_index;
check_entry:
  ax_val = entry_index;
  if (pedia_entry_count <= ax_val) {
    /* @casm branch=near */ goto draw_headers;
  }
  {
    /* @casm loc=cx */ int16_t limit = pedia_first_column;
    limit += PEDIA_VISIBLE_COLUMNS;
    limit *= PEDIA_ROWS_PER_COLUMN;
    if (limit <= ax_val) {
      /* @casm branch=near */ goto draw_headers;
    }
  }
  {
    /* @casm loc=cx */ int16_t *px = &entry_x;
    /* @casm loc=cx */ int16_t *py = &entry_y;
    (/* @casm order=rtl */ pedia_coordinates_trampoline(ax_val, px, py));
  }
  if (entry_x < 0) goto next_entry;
  pedia_format_entry_trampoline(entry_index, article_text);
  ax_val = (/* @casm form=sub-zero */ pedia_calc_string_width(0, (uint8_t far *)article_text, pedia_font_offset, pedia_font_segment));
  ax_val += 4;
  box_width = ax_val;
  ax_val = (uint8_t) pedia_font[0];
  /* @casm form=inc */ ++ax_val;
  box_height = ax_val;
  pedia_blit_buffers(
      entry_x, entry_y, 100, ax_val,
      pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment,
      pedia_back_buffer.rows, pedia_back_buffer.stride, pedia_back_offset, pedia_back_segment);
  ax_val = entry_index;
  if (selected == ax_val) {
    pedia_fill_rect_solid(
        entry_x, entry_y, box_width,
        pedia_selection_bg,
        box_height,
        pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
  }
  ax_val = entry_x;
  /* @casm form=inc */ ++ax_val;
  /* @casm form=inc */ ++ax_val;
  text_x = ax_val;
  ax_val = entry_y;
  /* @casm form=inc */ ++ax_val;
  text_y = ax_val;
  ax_val = entry_index;
  if (selected != ax_val) {
    /* @casm branch=near */
    goto normal_fg;
  }
  fg_byte = pedia_selected_fg;
  /* @casm pad=nop */ goto render_entry;
draw_headers:
  if (pedia_entry_count > PEDIA_ENTRIES_PER_PAGE) {
    if (selected == PEDIA_NEXT_PAGE) {
      fg_byte = pedia_selected_fg;
    } else {
      fg_byte = pedia_fg;
    }
    ax_val = (uint16_t)fg_byte;
    header_color = ax_val;
    (/* @casm order=rtl */ pedia_draw_text(find_nth_string_in_buf(pedia_next_page_id), 5, 5, ax_val));
  }
  if (selected == PEDIA_EXIT) {
    fg_byte = pedia_selected_fg;
  } else {
    fg_byte = pedia_fg;
  }
  ax_val = (uint16_t)fg_byte;
  header_color = ax_val;
  (/* @casm order=rtl */ pedia_draw_right_aligned(find_nth_string_in_buf(pedia_exit_id), 315, 5, ax_val));
  if (present != 0) {
    pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  }
  return;
}

/* Populate the index from the selected game database, skipping hidden records. */
/* @casm-func addr=0x2322 seg=0x0000 size=406 cc=far-caller locals="int16_t unused, int16_t entry_index" label=ovl_22_thunk_2A08 */
void pedia_dispatch_category(int16_t category) {
  int16_t unused; /* Reserved original frame word. */
  int16_t entry_index;
  int16_t value = category;
  goto dispatch_category;
case_cargo:
  entry_index = 0;
  /* @casm pad=nop */ goto cargo_test;
cargo_next:
  /* @casm form=inc */ ++entry_index;
cargo_test:
  /* @casm branch=near */ if (entry_index >= 16) goto done;
  (/* @casm order=rtl */ pedia_append_entry_trampoline(pedia_cargo_names[entry_index].name_id, PEDIA_CARGO, entry_index));
  /* @casm pad=nop */ goto cargo_next;
case_unit:
  entry_index = 0;
  /* @casm pad=nop */ goto unit_test;
unit_next:
  /* @casm form=inc */ ++entry_index;
unit_test:
  /* @casm branch=near */ if (entry_index >= 23) goto done;
  {
    /* @casm loc=bx */ int16_t index = entry_index;
    (/* @casm order=rtl */ pedia_append_entry_trampoline(/* @casm form=shift-add */ pedia_unit_type_records[index].name_id, PEDIA_UNIT, entry_index));
  }
  /* @casm pad=nop */ goto unit_next;
case_terrain:
  entry_index = 0;
  /* @casm pad=nop */ goto terrain_test;
terrain_next:
  /* @casm form=inc */ ++entry_index;
terrain_test:
  /* @casm branch=near */ if (entry_index >= 29) goto done;
  if (entry_index >= 16 && entry_index < 24) goto terrain_next;
  (/* @casm order=rtl */ pedia_append_entry_trampoline(/* @casm form=shift */ pedia_terrain_records[entry_index].name_id, PEDIA_TERRAIN, entry_index));
  goto terrain_next;
case_profession:
  entry_index = 0;
  /* @casm pad=nop */ goto profession_test;
profession_next:
  /* @casm form=inc */ ++entry_index;
profession_test:
  /* @casm branch=near */ if (entry_index >= 28) goto done;
  if (entry_index == PROF_STUDENT) goto profession_next;
  (/* @casm order=rtl */ pedia_append_entry_trampoline(pedia_profession_records[entry_index].name_id, PEDIA_PROFESSION, entry_index));
  goto profession_next;
case_building:
  entry_index = 0;
  /* @casm pad=nop */ goto building_test;
building_next:
  /* @casm form=inc */ ++entry_index;
building_test:
  /* @casm branch=near */ if (entry_index >= 42) goto done;
  if (entry_index == BUILDING_CAPITOL) goto building_next;
  if (entry_index == BUILDING_CAPITOL_EXPANSION) goto building_next;
  if (entry_index == BUILDING_TOWN_HALL_2) goto building_next;
  if (entry_index == BUILDING_TOWN_HALL_3) goto building_next;
  {
    /* @casm loc=bx */ int16_t index = entry_index;
    (/* @casm order=rtl */ pedia_append_entry_trampoline(/* @casm form=shift-add */ pedia_building_records[index].name_id, PEDIA_BUILDING, entry_index));
  }
  goto building_next;
case_father:
  entry_index = 0;
  /* @casm pad=nop */ goto father_test;
father_next:
  /* @casm form=inc */ ++entry_index;
father_test:
  if (entry_index >= 25) goto done;
  {
    /* @casm loc=bx */ int16_t index = entry_index;
    (/* @casm order=rtl */ pedia_append_entry_trampoline(/* @casm form=shift-add */ pedia_father_records[index].name_id, PEDIA_FATHER, entry_index));
  }
  goto father_next;
case_misc:
  entry_index = 0;
  /* @casm pad=nop */ goto misc_test;
misc_next:
  /* @casm form=inc */ ++entry_index;
misc_test:
  {
    int16_t count = pedia_misc_count;
    if (entry_index >= count) goto done;
  }
  (/* @casm order=rtl */ pedia_append_entry_trampoline(pedia_misc_name_ids[entry_index], PEDIA_MISC, entry_index));
  goto misc_next;
dispatch_category:
  /* @casm form=switch-head pad=nop */
  switch (value) {
    case PEDIA_CARGO: goto case_cargo;
    case PEDIA_UNIT: goto case_unit;
    case PEDIA_TERRAIN: goto case_terrain;
    case PEDIA_PROFESSION: goto case_profession;
    case PEDIA_BUILDING: goto case_building;
    case PEDIA_FATHER: goto case_father;
    case PEDIA_MISC: goto case_misc;
    default: goto done;
  }
done:
  return;
}

/* Drive keyboard and mouse navigation and dispatch the requested topic renderer. */
/* @casm-func addr=0x24B8 seg=0x0000 size=711 cc=far-caller save-regs=si locals="int16_t open_article, int16_t selected, int16_t needs_redraw, int16_t browsing, int16_t hovered, int16_t cat_idx, int16_t hit_index, int16_t entry_subtype, uint8_t buffer_12[2]" label=ovl_22_thunk_1372 */
void pedia_browse(int16_t category) {
  int16_t open_article;
  int16_t selected;
  int16_t needs_redraw;
  int16_t browsing;
  int16_t hovered;
  int16_t cat_idx;
  int16_t hit_index;
  int16_t entry_subtype;
  uint8_t buffer_12[2];
  int16_t ax_val;
  /* @casm loc=si */ int16_t si_val;

  ax_val = (pedia_allocate_lists_trampoline());
  if (/* @casm form=or */ ax_val != 0) {
    /* @casm branch=near */ goto release_and_exit;
  }
  if (category != PEDIA_ALL) goto load_single_cat;
  cat_idx = ax_val;
  /* @casm pad=nop */ goto cat_loop_cond;
cat_loop_next:
  /* @casm form=inc */ ++cat_idx;
cat_loop_cond:
  if (cat_idx >= 7) goto check_entries;
  pedia_dispatch_category_trampoline(cat_idx);
  /* @casm pad=nop */ goto cat_loop_next;
load_single_cat:
  pedia_dispatch_category_trampoline(category);
check_entries:
  if (pedia_entry_count != 0) goto browse_restart;
  /* @casm branch=near */ goto release_and_exit;
browse_restart:
  /* @casm form=sub-zero */ ax_val = 0;
  selected = ax_val;
  hovered = ax_val;
  pedia_first_column = ax_val;
  pedia_sort_entries_trampoline();
  pedia_background_trampoline();
  (/* @casm order=rtl */ pedia_draw_centered(find_nth_string_in_buf(pedia_title_id), 0, VGA_SCREEN_WIDTH, 5, 15));
  ax_val = 1;
  browsing = ax_val;
  pedia_list_page_trampoline(0, ax_val);
  set_music_driver();
  open_article = 1;
input_loop:
  /* @casm form=sub-zero */ ax_val = 0;
  needs_redraw = ax_val;
  poll_mouse_input_state();
  if (/* @casm form=or */ keyboard_buffer_has_key() == 0) goto check_scroll;
  ax_val = read_key();
  if (ax_val == 0x34) goto key_left;
  if (ax_val > 0x34) {
    /* @casm branch=near */ goto high_keys;
  }
  if ((uint16_t)ax_val == 0x32) goto key_down;
  if ((uint16_t)ax_val > 0x32) goto check_scroll;
  /* @casm switch=dec-chain */
  switch ((uint8_t)ax_val) {
    case KEY_TAB: goto key_right;
    case KEY_ENTER: goto key_select;
    case KEY_ESCAPE: goto key_escape;
    case KEY_SPACE: goto key_select;
  }
  /* @casm pad=nop3 */ goto check_scroll;
key_escape:
  /* @casm form=sub-zero */ ax_val = 0;
  browsing = ax_val;
  open_article = ax_val;
check_scroll:
  ax_val = pedia_first_column * PEDIA_ROWS_PER_COLUMN;
  if (ax_val <= selected) {
    /* @casm branch=near */ goto check_scroll_right;
  }
  /* @casm form=dec */ --pedia_first_column;
mark_redraw:
  needs_redraw = 1;
  goto check_scroll;
key_up:
  if ((/* @casm form=dec */ --selected) >= 0) goto mark_redraw;
  ax_val = pedia_entry_count;
  /* @casm form=dec */ --ax_val;
  selected = ax_val;
  goto mark_redraw;
key_down:
  ax_val = selected;
  /* @casm form=inc */ ++ax_val;
  selected = ax_val % pedia_entry_count;
  goto mark_redraw;
key_left:
  if ((selected -= PEDIA_ROWS_PER_COLUMN) >= 0) goto mark_redraw;
  goto wrap_left_check;
wrap_left_set:
  selected = ax_val;
wrap_left_check:
  ax_val = selected;
  ax_val += PEDIA_ROWS_PER_COLUMN;
  if (ax_val < pedia_entry_count) goto wrap_left_set;
  /* @casm pad=nop */ goto mark_redraw;
key_right:
  ax_val = pedia_entry_count;
  selected += PEDIA_ROWS_PER_COLUMN;
  if (selected <= ax_val) goto mark_redraw;
  goto wrap_right_check;
wrap_right_set:
  selected = ax_val;
wrap_right_check:
  ax_val = selected;
  if ((ax_val -= PEDIA_ROWS_PER_COLUMN) >= 0) goto wrap_right_set;
  /* @casm pad=nop */ goto mark_redraw;
key_select:
  browsing = 0;
  /* @casm pad=nop */ goto check_scroll;
high_keys:
  if (ax_val == KEY_UP) goto key_up;
  if (ax_val <= KEY_UP) {
    /* @casm switch=dec-chain */ switch (ax_val) {
      case 0x36: goto key_right;
      case 0x38: goto key_up;
    }
    /* @casm pad=nop */ goto check_scroll;
  }
  /* @casm switch=dec-chain */ switch (ax_val) {
    case KEY_LEFT: goto key_left;
    case KEY_RIGHT: goto key_right;
    case KEY_DOWN: goto key_down;
  }
  /* @casm pad=nop */ goto check_scroll;
scroll_right:
  /* @casm form=inc */ ++pedia_first_column;
  needs_redraw = 1;
check_scroll_right:
  ax_val = pedia_first_column;
  ax_val += PEDIA_VISIBLE_COLUMNS;
  ax_val *= PEDIA_ROWS_PER_COLUMN;
  if (ax_val <= selected) goto scroll_right;
  if (pedia_mouse_active == 0) goto sync_hovered;
  ax_val = (pedia_hit_test_trampoline());
  hit_index = ax_val;
  if ((/* @casm form=inc */ ++ax_val) == 0) goto check_click;
  ax_val = selected;
  if (hit_index == ax_val) goto check_click;
  ax_val = hit_index;
  hovered = ax_val;
  needs_redraw = 1;
check_click:
  if (pedia_mouse_clicked == 0) goto apply_hover;
  if (hit_index != PEDIA_NEXT_PAGE) goto click_entry;
  if (pedia_entry_count <= PEDIA_ENTRIES_PER_PAGE) goto apply_hover;
  ax_val = pedia_first_column;
  ax_val += PEDIA_VISIBLE_COLUMNS;
  {
    /* @casm loc=cx */ int16_t page_end = ax_val * PEDIA_ROWS_PER_COLUMN;
    if (page_end >= pedia_entry_count) goto wrap_first_col;
  }
  pedia_first_column = ax_val;
  /* @casm pad=nop */ goto reset_page_sel;
wrap_first_col:
  pedia_first_column = 0;
reset_page_sel:
  ax_val = pedia_first_column * PEDIA_ROWS_PER_COLUMN;
  hovered = ax_val;
  selected = ax_val;
  needs_redraw = 1;
  goto apply_hover;
click_entry:
  browsing = 0;
  if (hit_index >= 0) goto apply_hover;
  open_article = 0;
apply_hover:
  if (hovered < 0) goto maybe_redraw;
  ax_val = hovered;
  selected = ax_val;
  goto maybe_redraw;
sync_hovered:
  ax_val = selected;
  hovered = ax_val;
maybe_redraw:
  if (needs_redraw != 0) {
    pedia_list_page_trampoline(hovered, 1);
  }
  (/* @casm form=sub-zero */ ov22_wait_for_mouse_release(0, browsing));
  if (browsing != 0) {
    /* @casm branch=near */ goto input_loop;
  }
  if (open_article == 0) {
    /* @casm branch=near */ goto release_and_exit;
  }
  {
    /* @casm loc=bx */ uint16_t off = pedia_entry_subtypes_offset;
    dos_set_es(pedia_entry_subtypes_segment);
    si_val = selected;
    uint8_t subtype = dos_es_load8((uint16_t)(off + si_val));
    entry_subtype = (uint16_t)subtype;
    off = pedia_entry_kinds_offset;
    dos_set_es(pedia_entry_kinds_segment);
    uint8_t kind = dos_es_load8((uint16_t)(off + si_val));
    ax_val = (uint16_t)kind;
  }
  /* @casm pad=nop2 */ goto article_switch;
article_cargo:
  (/* @casm form=shared-call */ pedia_show_cargo_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_unit:
  (/* @casm form=shared-call */ pedia_show_unit_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_terrain:
  (/* @casm form=shared-call */ pedia_show_terrain_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_profession:
  (/* @casm form=shared-call */ pedia_show_profession_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_building:
  (/* @casm form=shared-call */ pedia_show_building_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_father:
  (/* @casm form=shared-call */ pedia_show_father_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_misc:
  (/* @casm form=shared-call */ pedia_show_misc_trampoline(entry_subtype));
  /* @casm pad=nop */ goto browse_restart;
article_switch:
  /* The original dense table branches directly to browse_restart on an invalid kind. */
  /* @casm branch=near */
  switch (ax_val) {
    case PEDIA_CARGO: goto article_cargo;
    case PEDIA_UNIT: goto article_unit;
    case PEDIA_TERRAIN: goto article_terrain;
    case PEDIA_PROFESSION: goto article_profession;
    case PEDIA_BUILDING: goto article_building;
    case PEDIA_FATHER: goto article_father;
    case PEDIA_MISC: goto article_misc;
    default: goto browse_restart;
  }
release_and_exit:
  pedia_release_trampoline();
  return;
}
/* Original same-module far-jump trampoline bank. */
/* @casm-pad bytes=1 */
/* @casm-thunk target=0x191F:0x0428 label=pedia_show_terrain_trampoline_entry */
/* @casm-thunk target=0x191F:0x08DE label=pedia_show_profession_trampoline_entry */
/* @casm-thunk target=0x191F:0x0902 label=pedia_show_building_trampoline_entry */
/* @casm-thunk target=0x191F:0x0934 label=pedia_show_cargo_trampoline_entry */
/* @casm-thunk target=0x191F:0x0942 label=pedia_show_unit_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0062 label=pedia_show_father_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0998 label=pedia_append_article_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09A6 label=pedia_append_entry_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09B4 label=pedia_show_misc_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09C2 label=pedia_show_article_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09D0 label=pedia_background_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09DE label=pedia_sort_entries_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09EC label=pedia_list_page_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x09FA label=pedia_draw_cargo_pair_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A08 label=pedia_dispatch_category_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A16 label=pedia_coordinates_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A24 label=pedia_hit_test_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A32 label=pedia_release_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A40 label=pedia_allocate_lists_trampoline_entry */
/* @casm-thunk target=0x1A1F:0x0A4E label=pedia_format_entry_trampoline_entry */

/* Clear the screen and present the blank frame. */
/* @casm-func addr=0x27E4 seg=0x0000 size=42 cc=far-caller no-prologue label=ovl_22_thunk_2A5C */
void pedia_clear_woodcut(void) {
  (/* @casm form=sub-zero */ pedia_fill_rect(
      0,
      pedia_screen.rows,
      pedia_screen.stride,
      pedia_screen_offset,
      pedia_screen_segment));
  pedia_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  return;
}

/* Draw a woodcut relative to its stored center and baseline anchors. */
/* @casm-func addr=0x280E seg=0x0000 size=52 cc=near-caller locals="uint8_t buffer_08[8]" label=pedia_position_woodcut_near_entry */
void pedia_position_woodcut(uint16_t woodcut_off, uint16_t woodcut_seg) {
  uint8_t buffer_08[8]; /* Reserved original frame space. */
  int16_t x_pos;
  /* @casm loc=cx */ int16_t y_pos;
  {
    uint16_t entry_offset = woodcut_off;
    dos_set_es(woodcut_seg);
    entry_offset += 0x42;
    x_pos = dos_es_load16((uint16_t)(entry_offset + 0x8));
    x_pos >>= 1;
    x_pos -= dos_es_load16((uint16_t)(entry_offset + 0x4));
    x_pos = -x_pos;
    y_pos = dos_es_load16((uint16_t)(entry_offset + 0x6));
    y_pos -= dos_es_load16((uint16_t)(entry_offset + 0xa));
    /* @casm form=inc */ ++y_pos;
  }
  {
    int16_t dx_pos = x_pos;
    int16_t sprite_id = 1;
    /* @casm form=lea */ struct PediaDisplayBuffer *surface = &pedia_screen;
    (/* @casm order=rtl */ pedia_draw_sprite_clipped_dx_ax_bx(
        dx_pos,
        sprite_id,
        surface,
        y_pos,
        woodcut_off,
        dos_get_es()));
  }
  return;
}
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern uint8_t ov22_upload_palette_low(uint16_t offset, uint16_t segment);

/* Load the woodcut, frame, caption and palette; handle modal display and asset cleanup. */
/* @casm-func addr=0x2842 seg=0x0000 size=970 cc=far-caller save-regs=si locals="uint8_t title[80], int16_t title_width, uint8_t filename[80], int16_t result, uint8_t palette[768], uint16_t nameplate_seg, uint16_t nameplate_off, uint16_t font_seg, uint16_t font_off, int16_t cap_width, int16_t draw_x, int16_t tile_count, int16_t step_width, int16_t draw_y, int16_t tile_index, int16_t end_width, uint16_t frame_seg, uint16_t frame_off, int16_t text_line, int16_t strip_width, uint16_t image_seg, uint16_t image_off, int16_t modal" label=ovl_22_thunk_052E */
int16_t pedia_show_woodcut(int16_t number) {
  uint8_t title[80];
  int16_t title_width;
  uint8_t filename[80];
  int16_t result;
  uint8_t palette[768];
  uint16_t nameplate_seg;
  uint16_t nameplate_off;
  uint16_t font_seg;
  uint16_t font_off;
  int16_t cap_width;
  int16_t draw_x;
  int16_t tile_count;
  int16_t step_width;
  int16_t draw_y;
  int16_t tile_index;
  int16_t end_width;
  uint16_t frame_seg;
  uint16_t frame_off;
  /* @casm init=uninit */ int16_t text_line;
  int16_t strip_width;
  uint16_t image_seg;
  uint16_t image_off;
  int16_t modal;
  int16_t si_x;
  result = 1;
  modal = 0;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    font_seg = zero;
    font_off = zero;
    frame_seg = zero;
    frame_off = zero;
    image_seg = zero;
    image_off = zero;
    nameplate_seg = zero;
    nameplate_off = zero;
    if (number >= zero) goto filename_setup;
    if (number <= zero) {
      {
        int16_t n = number;
        /* @casm form=not-inc */ n = -n;
        number = n;
      }
    }
  }
  modal = 1;
filename_setup:
  crt_strcpy(filename, woodcut_file_prefix);
  ov22_format_number_to_buf(number, 2, (uint8_t far *)filename);
  ov22_append_file_extension((uint8_t far *)woodcut_extension, (uint8_t far *)filename);
  if (/* @casm form=or */ ov22_check_file_exists(filename) == 0) {
    /* @casm branch=near */ goto done;
  }
  {
    /* @casm form=lea */ uint8_t *name = woodcut_font_name;
    uint32_t art = ov22_load_woodcut_font(name);
    font_off = (uint16_t)art;
    font_seg = (uint16_t)(art >> 16);
    /* @casm loc=dx */ uint16_t non_null = (uint16_t)(art >> 16);
    non_null |= (uint16_t)art;
    if (non_null == 0) {
      /* @casm branch=near */ goto done;
    }
  }
  ov22_begin_woodcut_assets();
  {
    /* @casm form=lea */ uint8_t *name = woodcut_frame_name;
    uint32_t art = (/* @casm form=sub-zero */ ov22_load_woodcut_sprite(name, 0));
    frame_off = (uint16_t)art;
    frame_seg = (uint16_t)(art >> 16);
    /* @casm loc=dx */ uint16_t non_null = (uint16_t)(art >> 16);
    non_null |= (uint16_t)art;
    if (non_null == 0) {
      /* @casm branch=near */ goto cleanup;
    }
  }
  {
    /* @casm form=lea */ uint8_t *name = woodcut_nameplate_name;
    uint32_t art = (/* @casm form=sub-zero */ ov22_load_woodcut_sprite(name, 0));
    nameplate_off = (uint16_t)art;
    nameplate_seg = (uint16_t)(art >> 16);
    /* @casm loc=dx */ uint16_t non_null = (uint16_t)(art >> 16);
    non_null |= (uint16_t)art;
    if (non_null == 0) {
      /* @casm branch=near */ goto cleanup;
    }
  }
  if (modal != 0) {
    ov22_save_palette((uint8_t far *)palette);
    ov22_fade_palette(1, (uint8_t far *)palette);
  }
#ifdef __CASM__
  woodcut_palette_offset = (uint16_t)palette;
#else
  woodcut_palette_offset = (uint16_t)(uintptr_t)palette;
#endif
  woodcut_palette_segment = dos_get_ss();
  {
    uint32_t art = (/* @casm form=sub-zero */ ov22_load_woodcut_sprite(filename, 0));
    image_off = (uint16_t)art;
    image_seg = (uint16_t)(art >> 16);
    /* @casm loc=dx */ uint16_t non_null = (uint16_t)(art >> 16);
    non_null |= (uint16_t)art;
    if (non_null == 0) {
      /* @casm branch=near */ goto cleanup;
    }
  }
  pedia_clear_woodcut_trampoline();
  if (modal == 0) {
    woodcut_display_flag = 0;
  }
  ov22_upload_vga_palette_ptr((uint8_t far *)palette);
  pedia_position_woodcut_near(frame_off, frame_seg);
  {
    uint16_t off = nameplate_off;
    dos_set_es(nameplate_seg);
    cap_width = dos_es_load16((uint16_t)(off + 0x4a));
    step_width = dos_es_load16((uint16_t)(off + 0x56));
    end_width = dos_es_load16((uint16_t)(off + 0x62));
  }
  if (modal != 0 && number == 1) {
    number = 0;
  }
  ov22_open_woodcut_text(woodcut_text_file, woodcut_text_section);
  tile_index = 0;
  /* @casm pad=nop */ goto read_test;
read_next:
  text_line = ov22_read_woodcut_line();
  /* @casm form=inc */ ++tile_index;
read_test:
  {
    int16_t i = tile_index;
    if (number >= i) goto read_next;
  }
  ov22_close_woodcut_text();
  crt_strcpy(filename, pedia_near_byte_ptr(text_line));
  title[0] = 0;
  ov22_itoa(woodcut_year, title, RADIX_DECIMAL);
  crt_strcat(title, woodcut_title_separator);
  {
    /* @casm loc=cx */ uint8_t *dest;
    (/* @casm order=rtl */ crt_strcat((dest = title), filename));
  }
  crt_strcpy(title, filename);
  title_width = (/* @casm form=sub-zero */ pedia_calc_string_width(0, (uint8_t far *)title, font_off, font_seg));
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    strip_width = zero;
    tile_count = zero;
  }
  goto check_strip;
grow_strip:
  {
    int16_t w = step_width;
    strip_width += w;
  }
  /* @casm form=inc */ ++tile_count;
check_strip:
  {
    int16_t w = title_width;
    if (strip_width < w) goto grow_strip;
  }
  {
    int16_t x = 160;
    int16_t w;
    (/* @casm order=rtl */ pedia_draw_sprite_clipped_dx_ax_bx(
        (si_x = (x -= ((w = (strip_width + end_width + cap_width)) >> 1))),
        1, /* @casm form=lea */ &pedia_screen,
        (draw_y = 162), nameplate_off, nameplate_seg));
  }
  si_x += cap_width;
  draw_x = si_x;
  tile_index = 0;
  goto draw_test;
draw_next:
  pedia_draw_sprite_clipped(2, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, nameplate_off, nameplate_seg);
  {
    int16_t w = step_width;
    draw_x += w;
  }
  /* @casm form=inc */ ++tile_index;
draw_test:
  {
    int16_t i = tile_index;
    if (tile_count > i) goto draw_next;
  }
  pedia_draw_sprite_clipped(3, /* @casm form=lea */ &pedia_screen, draw_x, draw_y, nameplate_off, nameplate_seg);
  {
    int16_t x = title_width;
    x >>= 1;
    x -= 160;
    x = -x;
    draw_x = x;
  }
  pedia_set_font_colors(-1, 92, 94, 93);
  {
    int16_t y = 165;
    draw_y = y;
    pedia_render_font_string_dx_bx_ax(y, /* @casm form=lea */ &pedia_screen, draw_x, 0, (uint8_t far *)title, font_off, font_seg);
  }
  pedia_fill_rect_solid(63, 40, 192, 10, 112, pedia_screen.rows, pedia_screen.stride, pedia_screen_offset, pedia_screen_segment);
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    pedia_restore_clip(0, 0, zero, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  }
  pedia_position_woodcut_near(image_off, image_seg);
  copy_screen_to_vga(8);
  if (modal == 0) {
    flush_keyboard_buffer();
    wait_for_input_event();
    pedia_clear_woodcut_trampoline();
  }
  result = 0;
cleanup:
  if (modal == 0) {
    {
      /* The palette upload leaves AL unspecified; the mask below discards it. */
      uint8_t low = (ov22_upload_palette_low(0xfc00, 0xa000));
      /* @casm loc=ah */ uint8_t option = woodcut_option_byte;
      uint16_t flag = casm_make16(option, low);
      flag &= 0x100;
      woodcut_display_flag = flag < 1;
    }
  }
  {
    /* @casm form=sub-zero */ uint16_t zero = 0;
    woodcut_palette_segment = zero;
    woodcut_palette_offset = zero;
  }
  {
    uint16_t seg = font_seg;
    if ((seg | font_off) == 0) goto finish;
  }
  pedia_free_far_storage(font_off, font_seg);
finish:
  ov22_end_woodcut_assets();
  if (modal != 0) goto done;
  init_display_and_redraw();
done:
  return result;
}
/* @casm-thunk target=0x1A1F:0x0A5C label=pedia_clear_woodcut_trampoline_entry */
/* @casm-pad bytes=15 byte=0x00 */
