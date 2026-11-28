/* Readable standalone C89 source for ovl_25.c (menus, startup config, map I/O).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

enum Ovl25Const {
  OVL25_CUSTOM_COLS = 4,
  OVL25_CUSTOM_COL_WRAP = 3,
  OVL25_CUSTOM_ROWS = 3,
  OVL25_CUSTOM_CARD_X0 = 10,
  OVL25_CUSTOM_CARD_DX = 76,
  OVL25_CUSTOM_CARD_Y0 = 16,
  OVL25_CUSTOM_CARD_DY = 60,
  OVL25_CUSTOM_CARD_W = 72,
  OVL25_CUSTOM_CARD_H = 48,
  OVL25_CUSTOM_CARD_LAST_X = 71,
  OVL25_CUSTOM_CARD_LAST_Y = 47,
  OVL25_CUSTOM_TITLE_Y_OFF = 23,
  OVL25_CUSTOM_CHOICE_Y_OFF = 25,
  OVL25_CUSTOM_PROMPT_Y = 190,
  OVL25_CUSTOM_PROMPT_CLIP_Y = 183,
  OVL25_CUSTOM_PROMPT_CLIP_H = 16,
  OVL25_CUSTOM_ACCEPT_Y = 185,
  OVL25_DIFF_GRID_COLS = 3,
  OVL25_DIFF_WRAP = 4,
  OVL25_DIFF_CARD_X0 = 23,
  OVL25_DIFF_CARD_DX = 105,
  OVL25_DIFF_CARD_Y0 = 7,
  OVL25_DIFF_CARD_DY = 96,
  OVL25_DIFF_CARD_W = 68,
  OVL25_DIFF_CARD_H = 90,
  OVL25_DIFF_CARD_LAST_X = 67,
  OVL25_DIFF_CARD_LAST_Y = 89,
  OVL25_DIFF_TITLE_Y_OFF = 44,
  OVL25_DIFF_DESC_Y_OFF = 46,
  OVL25_DIFF_HEADING_MID_Y = 20,
  OVL25_DIFF_LINE_GAP = 4,
  OVL25_DIFF_PROMPT_Y = 81,
  OVL25_DIFF_ACCEPT_W = 128,
  OVL25_DIFF_ACCEPT_H = 103,
  OVL25_NATION_GRID_COLS = 2,
  OVL25_NATION_MAX_IDX = 3,
  OVL25_NATION_CARD_X0 = 112,
  OVL25_NATION_CARD_DX = 99,
  OVL25_NATION_CARD_Y0 = 13,
  OVL25_NATION_CARD_DY = 91,
  OVL25_NATION_CARD_W = 88,
  OVL25_NATION_CARD_H = 82,
  OVL25_NATION_CARD_LAST_X = 87,
  OVL25_NATION_CARD_LAST_Y = 81,
  OVL25_NATION_DESC_Y_OFF = 80,
  OVL25_NATION_HEADING_MID_Y = 40,
  OVL25_NATION_PROMPT_Y = 182,
  OVL25_NATION_MULTI_MAX = 5,
  OVL25_COLOR_SHADOW = 0,
  OVL25_COLOR_EXPLORER = 9,
  OVL25_COLOR_NORMAL = 10,
  OVL25_COLOR_VICEROY = 12,
  OVL25_COLOR_GOVERNOR = 13,
  OVL25_COLOR_ACTIVE = 14,
  OVL25_COLOR_HEADING_BG = 253,
  OVL25_COLOR_HEADING_FG = 254,
  OVL25_CTYPE_LOWER_MASK = 2,
  OVL25_ASCII_CASE_DELTA = 32,
  OVL25_STARTUP_MODE = 3,
  OVL25_MAP_VERSION_CURRENT = 4,
  OVL25_MAP_DEFAULT_W = 120,
  OVL25_MAP_DEFAULT_H = 75,
  OVL25_MAP_DEFAULT_AREA = 0x2328,
  OVL25_MAP_AREA_LARGE_LIMIT = 12000,
  OVL25_MAP_LARGE_ALLOC_BYTES = 0x2EB4,
  OVL25_MAP_FULL_ALLOC_BYTES = 0x2EE0,
  OVL25_LAYER_TILE_W = 240,
  OVL25_LAYER_TILE_H = 192,
  OVL25_MAP_ERR_OPEN = 1,
  OVL25_MAP_ERR_HEADER = 2,
  OVL25_MAP_ERR_VERSION = 3,
  OVL25_MAP_ERR_TERRAIN = 4,
  OVL25_MAP_ERR_FEATURES = 5,
  OVL25_MAP_ERR_AUX = 6,
  OVL25_MAP_ERR_ALLOC = 19,
  OVL25_MAP_ERR_TOO_LARGE = 9999
};

/* struct Ov25Cursor is declared in overlay_stubs.casm / overlay_stubs.h. */

struct Ov25MapDimensions {
  uint16_t width;
  uint16_t height;
};

struct Ov25Surface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};

struct Ov25StorageWords {
  uint16_t low;
  uint16_t high;
};

struct Ov25MapLayer {
  uint16_t height;
  uint16_t width;
  uint16_t storage_low;
  uint16_t storage_high;
};

/* Resident and same-overlay menu, startup, and map I/O stubs. */
/* @casm-stub addr=0x0E4C seg=0x0000 cc=far-caller */
extern void ov25_nation_menu_trampoline(void);
/* @casm-stub addr=0x0E51 seg=0x0000 cc=far-caller */
extern void ov25_customization_card_origin_trampoline(int16_t column, int16_t row, int16_t *x, int16_t *y);
/* @casm-stub addr=0x0E56 seg=0x0000 cc=far-caller */
extern void ov25_difficulty_card_origin_trampoline(int16_t choice, int16_t *x, int16_t *y);
/* @casm-stub addr=0x0E5B seg=0x0000 cc=far-caller */
extern void ov25_draw_customization_card_trampoline(int16_t column, int16_t row);
/* @casm-stub addr=0x0E60 seg=0x0000 cc=far-caller */
extern void ov25_draw_difficulty_card_trampoline(int16_t choice);
/* @casm-stub addr=0x0E65 seg=0x0000 cc=far-caller */
extern void ov25_draw_customization_menu_trampoline(void);
/* @casm-stub addr=0x0E6A seg=0x0000 cc=far-caller */
extern void ov25_nation_card_origin_trampoline(int16_t choice, int16_t *x, int16_t *y);
/* @casm-stub addr=0x0E6F seg=0x0000 cc=far-caller */
extern void ov25_draw_nation_card_trampoline(int16_t choice);
/* @casm-stub addr=0x0E74 seg=0x0000 cc=far-caller */
extern void ov25_draw_difficulty_menu_trampoline(void);
/* @casm-stub addr=0x119C seg=0x0000 cc=far-caller */
extern void ov25_startup_first(void);
/* @casm-stub addr=0x11A1 seg=0x00E7 cc=far-caller reg-args=bx,ax */
extern int16_t ov25_option_delimiter(struct Ov25Cursor *cursor, uint8_t delimiter);
/* @casm-stub addr=0x11A6 seg=0x0000 cc=far-caller */
extern void ov25_parse_option_trampoline(struct Ov25Cursor *cursor, uint8_t *executable_name);
/* @casm-stub addr=0x11AB seg=0x0000 cc=far-caller */
extern void ov25_startup_second(void);
/* @casm-stub addr=0x168C seg=0x0000 cc=far-caller */
extern int16_t ov25_validate_area_trampoline(void);
/* @casm-stub addr=0x168C seg=0x011B cc=far-caller */
extern int16_t ov25_validate_area_local(void);
/* @casm-stub addr=0x1691 seg=0x0000 cc=far-caller reg-args=ax */
extern int16_t ov25_allocate_map_layers_trampoline(int16_t force_full_size);
/* @casm-stub addr=0x1A1F:0x0C38 cc=far-caller */
extern void ov25_startup_main(void);
/* @casm-stub addr=0x1A1F:0x0C50 cc=far-caller reg-args=ax */
extern uint8_t ov25_slot_type_from_word(uint16_t slot_word);
/* @casm-stub addr=0x1A1F:0x0C5A cc=far-callee */
extern void ov25_extract_directory(uint8_t __far *source, uint8_t __far *destination);
/* @casm-stub addr=0x1A1F:0x0C9C cc=far-callee reg-args=ax,dx,bx */
extern int32_t ov25_write_layer_words(uint16_t area_low, uint16_t area_high, struct CrtStream *stream, uint16_t count_low, uint16_t count_high, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x1A1F:0x0CAA cc=far-callee */
extern void ov25_build_map_path(uint8_t __far *filename, uint8_t __far *directory, uint8_t __far *output);
/* @casm-stub addr=0x1A1F:0x0CB4 cc=far-callee reg-args=ax,dx,bx */
extern int32_t ov25_read_layer_words(uint16_t area_low, uint16_t area_high, struct CrtStream *stream, uint16_t count_low, uint16_t count_high, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,bx,dx */
extern void ov25_draw_rect_outline(int16_t left, int16_t right, int16_t top, uint8_t color, int16_t bottom, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void ov25_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void ov25_center_text(uint8_t __far *text, int16_t x, int16_t width, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x011E cc=far-caller */
extern void ov25_find_menu_text(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x0128 cc=far-caller */
extern void ov25_finish_menu_text(uint8_t *buffer);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void ov25_append_unit_type_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x01C8 cc=far-caller */
extern void ov25_center_dialog(uint8_t __far *text, int16_t x, int16_t width, int16_t y, uint16_t foreground, uint16_t background);
/* @casm-stub addr=0x181F:0x029A cc=far-caller reg-args=dx,ax */
extern uint32_t ov25_allocate_layer_words(uint16_t size_high, uint16_t size_low);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ov25_upload_palette_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ov25_upload_palette_far(uint8_t __far *palette);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern uint16_t ov25_blit_card_words(int16_t x, int16_t y, int16_t width, uint16_t height, uint16_t destination_height, uint16_t destination_stride, uint16_t destination_offset, uint16_t destination_segment, uint16_t source_height, uint16_t source_stride, uint16_t source_offset, uint16_t source_segment);
/* @casm-stub addr=0x181F:0x044E cc=far-caller */
extern int16_t ov25_load_menu_asset(uint8_t *name, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment, int16_t option, uint8_t __far *palette);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void ov25_wait_for_mouse_release(int16_t mode, int16_t active);
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void ov25_poll_mouse_input(int16_t mode);
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ov25_text_menu(uint8_t *section, uint8_t *key, uint16_t variant);
/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ov25_open_map_file(int8_t *mode, uint8_t __far *path);
/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void ov25_print_exit_value(uint8_t *format, int16_t value);

/* Menu artwork, font, string resource, option, and map state in DS. */
/* @casm-mem addr=0x2DA8 */
extern struct Ov25Surface ov25_screen;
/* @casm-mem addr=0x839E */
extern struct Ov25Surface ov25_artwork;
/* @casm-mem addr=0x089E */
extern uint8_t __far *ov25_normal_font;
/* @casm-mem addr=0x268A */
extern uint8_t __far *ov25_dialog_font;
/* @casm-mem addr=0x2EDA */
extern uint16_t ov25_custom_title_ids[4];
/* @casm-mem addr=0x2EE2 */
extern uint16_t ov25_custom_choice_ids[12];
/* @casm-mem addr=0x2EFA */
extern uint16_t ov25_customize_heading;
/* @casm-mem addr=0x2EFC */
extern uint16_t ov25_prompt_id;
/* @casm-mem addr=0x2EFE */
extern uint16_t ov25_difficulty_heading_ids[2];
/* @casm-mem addr=0x8394 */
extern uint16_t ov25_difficulty_title_ids[5];
/* @casm-mem addr=0x2F04 */
extern uint16_t ov25_difficulty_description_ids[5];
/* @casm-mem addr=0x2F0E */
extern uint16_t ov25_nation_heading_ids[2];
/* @casm-mem addr=0x8D42 */
extern uint16_t ov25_nation_title_ids[4];
/* @casm-mem addr=0x2F14 */
extern uint16_t ov25_nation_description_ids[4];
/* @casm-mem addr=0x0848 */
extern uint8_t ov25_nation_colors[4];
/* @casm-mem addr=0x1F5C */
extern uint16_t ov25_nation_count_setting;
/* @casm-mem addr=0x27ED */
extern uint8_t ov25_ctype[256];
/* @casm-mem addr=0x0828 */
extern uint8_t ov25_option_d_byte;
/* @casm-mem addr=0x0826 */
extern uint16_t ov25_option_d_word;
/* @casm-mem addr=0x2606 */
extern uint16_t ov25_option_l;
/* @casm-mem addr=0x081E */
extern uint16_t ov25_option_m;
/* @casm-mem addr=0x082A */
extern uint8_t ov25_option_o;
/* @casm-mem addr=0x036C */
extern uint16_t ov25_option_p;
/* @casm-mem addr=0x0104 */
extern uint16_t ov25_option_v;
/* @casm-mem addr=0x082B */
extern uint8_t ov25_option_z;
/* @casm-mem addr=0x8554 */
extern uint8_t ov25_path_buffer[80];
/* @casm-mem addr=0x84FE */
extern uint8_t ov25_locale_path[];
/* @casm-mem addr=0x26E6 */
extern uint16_t ov25_startup_pending;
/* @casm-mem addr=0x081C */
extern uint16_t ov25_startup_flag;
/* @casm-mem addr=0x0822 */
extern int16_t ov25_exit_value;
/* @casm-mem addr=0x0152 */
extern int16_t ov25_map_version;
/* @casm-mem addr=0x0154 */
extern uint8_t ov25_map_filename[];
/* @casm-mem addr=0x0158 */
extern uint16_t ov25_map_error;
/* @casm-mem addr=0x015A */
extern uint16_t ov25_large_map;
/* @casm-mem addr=0x015C */
extern uint8_t __far *ov25_terrain_storage;
/* @casm-mem addr=0x0160 */
extern uint8_t __far *ov25_feature_storage;
/* @casm-mem addr=0x0164 */
extern uint8_t __far *ov25_auxiliary_storage;
/* @casm-mem addr=0x015C */
extern struct Ov25StorageWords ov25_layer_handle_words[4];
/* @casm-mem addr=0x0180 */
extern uint16_t ov25_allocation_low;
/* @casm-mem addr=0x0182 */
extern uint16_t ov25_allocation_high;
/* @casm-mem addr=0x018C */
extern uint16_t ov25_map_skip_file;
/* @casm-mem addr=0x208E */
extern int8_t ov25_map_read_mode[3];
/* @casm-mem addr=0x2091 */
extern int8_t ov25_map_write_mode[3];
/* @casm-mem addr=0x2094 */
extern int8_t ov25_map_probe_mode[3];
/* @casm-mem addr=0x2073 */
extern uint8_t ov25_option_prefixes[3];
/* @casm-mem addr=0x2064 */
extern uint8_t ov25_env_name[9];
/* @casm-mem addr=0x206D */
extern uint8_t ov25_env_multi[6];
/* @casm-mem addr=0x2076 */
extern uint8_t ov25_default_exe[8];
/* @casm-mem addr=0x207E */
extern uint8_t ov25_exit_format[16];
/* @casm-mem addr=0x2020 */
extern uint8_t ov25_colon_customization[2];
/* @casm-mem addr=0x2022 */
extern uint8_t ov25_customize_asset[9];
/* @casm-mem addr=0x202B */
extern uint8_t ov25_colon_difficulty[2];
/* @casm-mem addr=0x202D */
extern uint8_t ov25_difficulty_asset[9];
/* @casm-mem addr=0x2036 */
extern uint8_t ov25_difficulty_dialog[11];
/* @casm-mem addr=0x2041 */
extern uint8_t ov25_colon_nation[2];
/* @casm-mem addr=0x2043 */
extern uint8_t ov25_nations_asset[8];
/* @casm-mem addr=0x204B */
extern uint8_t ov25_nation_dialog[11];
/* @casm-mem addr=0x087C */
extern uint8_t ov25_game_dialog[5];
/* @casm-mem addr=0x2056 */
extern int8_t ov25_config_read_mode[3];
/* @casm-mem addr=0x2059 */
extern uint8_t ov25_config_filename[11];
/* @casm-mem addr=0x2608 */
extern uint8_t ov25_runtime_slot_char;
/* @casm-mem addr=0x260A */
extern uint16_t ov25_config_words[7];
/* @casm-mem addr=0x853A */
extern struct Ov25MapDimensions ov25_dimensions;
/* @casm-mem addr=0x8550 */
extern uint16_t ov25_layer_width;
/* @casm-mem addr=0x8552 */
extern uint16_t ov25_layer_height;
/* @casm-mem addr=0x85A4 */
extern int32_t ov25_area;
/* @casm-mem addr=0x85A4 */
extern uint16_t ov25_area_low;
/* @casm-mem addr=0x85A6 */
extern int16_t ov25_area_high;
/* @casm-mem addr=0x85A8 */
extern struct Ov25MapLayer ov25_map_layers[4];
/* @casm-mem addr=0xA60A */
extern int16_t ov25_menu_cursor;
/* @casm-mem addr=0x1E7E */
extern int16_t ov25_custom_choices[4];
/* @casm-mem addr=0x201E */
extern uint16_t ov25_multi_nations;

static inline void ov25_restore_default_palette(void) {
  ov25_upload_palette_words(0xFC00U, 0xA000U);
}

/* @casm-func addr=0x0000 seg=0x0000 size=44 label=ovl_25_thunk_2B82 */
void ov25_customization_card_origin(int16_t column, int16_t row, int16_t *x, int16_t *y) {
  /* @casm frame=bp */
  /* @casm loc=ax form=imul */ int16_t origin = column * OVL25_CUSTOM_CARD_DX;
  origin += OVL25_CUSTOM_CARD_X0;
  {
    /* @casm loc=bx */ int16_t *x_output = x;
    *x_output = origin;
  }
  if (row <= 1) goto row_offset_zero;
  origin = -1;
  goto row_offset_ready;
row_offset_zero:
  /* @casm form=sub-zero */ origin = 0;
row_offset_ready:
  {
    /* @casm loc=cx form=imul */ int16_t row_pixels = row * OVL25_CUSTOM_CARD_DY;
    origin += row_pixels;
    origin += OVL25_CUSTOM_CARD_Y0;
  }
  {
    /* @casm loc=bx */ int16_t *y_output = y;
    *y_output = origin;
  }
  return;
}

/* @casm-func addr=0x002C seg=0x0000 size=376 save-regs=si locals="uint8_t text[80], int16_t text_y, int16_t x, int16_t y, uint8_t color" label=ovl_25_thunk_2B9E */
void ov25_draw_customization_card(int16_t column, int16_t row) {
  /* @casm frame=enter save=si */
  uint8_t text[80];
  int16_t text_y;
  int16_t x;
  int16_t y;
  uint8_t color;

  {
    /* @casm loc=cx */ int16_t *xp = &x;
    (/* @casm form=far order=rtl */ ov25_customization_card_origin_trampoline(column, row, xp, &y));
  }
  ov25_blit_card_words(x, y, OVL25_CUSTOM_CARD_W, OVL25_CUSTOM_CARD_H, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  color = OVL25_COLOR_NORMAL;
  {
    /* @casm loc=ax */ int16_t cur = ov25_menu_cursor;
    /* @casm form=dir-rm */ if (column != cur) goto check_selected;
  }
  color = OVL25_COLOR_ACTIVE;

check_selected:
  {
    /* @casm loc=ax */ int16_t cur_row = row;
    /* @casm loc=bx */ uint16_t col_off = (uint16_t)column;
    col_off <<= 1;
    /* @casm form=dir-rm */ if (*(int16_t *)((uint8_t *)ov25_custom_choices + col_off) == cur_row) goto draw_selected;
    /* @casm branch=near */ goto restore_clip;
  draw_selected:
    {
      /* @casm loc=dx */ uint16_t tmp_col = col_off;
      /* @casm loc=bx */ int16_t rx_base = x;
      /* @casm loc=ax */ int16_t rx = rx_base;
      /* @casm form=imm8 */ rx_base += OVL25_CUSTOM_CARD_LAST_X;
      /* @casm loc=si */ uint16_t saved_col = tmp_col;
      /* @casm loc=cl */ uint8_t c_byte = color;
      /* @casm loc=cx form=imm8 */ int16_t bottom_y = y + OVL25_CUSTOM_CARD_LAST_Y;
      (/* @casm order=rtl */ ov25_draw_rect_outline(rx, rx_base, y, c_byte, bottom_y, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment));
      {
        /* @casm loc=ax form=sub-zero */ int16_t ty = *ov25_normal_font;
        ty -= y;
        ty = -ty;
        ty += OVL25_CUSTOM_TITLE_Y_OFF;
        text_y = ty;
      }
      text[0] = ASCII_NUL;
      (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_custom_title_ids + saved_col)));
      (/* @casm order=rtl */ crt_strcat(text, ov25_colon_customization));
      (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_CUSTOM_CARD_W, text_y, OVL25_COLOR_SHADOW));
      {
        /* @casm loc=ax form=sub-zero */ uint16_t color_word = color;
        /* @casm loc=si */ uint16_t saved_color = color_word;
        /* @casm loc=cx */ uint8_t *p = text;
        (/* @casm order=rtl */ ov25_center_text(dos_make_far_ptr(dos_get_ss(), (uint16_t)p), x, OVL25_CUSTOM_CARD_W, text_y, color_word));
        {
          /* @casm loc=ax */ int16_t ty2 = y;
          ty2 += OVL25_CUSTOM_CHOICE_Y_OFF;
          text_y = ty2;
        }
        text[0] = ASCII_NUL;
        {
          /* @casm loc=bx */ uint16_t idx = (uint16_t)column;
          /* @casm loc=ax */ uint16_t col_copy = idx;
          idx <<= 1;
          idx += col_copy;
          idx += (uint16_t)row;
          idx <<= 1;
          (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_custom_choice_ids + idx)));
        }
        (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_CUSTOM_CARD_W, text_y, OVL25_COLOR_SHADOW));
        ov25_center_text(text, x, OVL25_CUSTOM_CARD_W, text_y, saved_color);
      }
    }
  }
restore_clip:
  ov25_restore_clip(x, y, x, OVL25_CUSTOM_CARD_H, OVL25_CUSTOM_CARD_W, y);
  return;
}

/* @casm-func addr=0x01A4 seg=0x0000 size=204 locals="uint8_t text[80], int16_t column, int16_t row" label=ovl_25_thunk_2BBA */
void ov25_draw_customization_menu(void) {
  /* @casm frame=enter */
  uint8_t text[80];
  int16_t column;
  int16_t row;

  text[0] = ASCII_NUL;
  ov25_append_unit_type_format(text, ov25_customize_heading);
  ov25_center_dialog(text, 0, VGA_SCREEN_WIDTH, 4, OVL25_COLOR_HEADING_FG, OVL25_COLOR_HEADING_BG);
  ov25_restore_clip(0, 0, 0, OVL25_CUSTOM_PROMPT_CLIP_H, VGA_SCREEN_WIDTH, 0);
  text[0] = ASCII_NUL;
  ov25_find_menu_text(text);
  ov25_append_unit_type_format(text, ov25_prompt_id);
  ov25_finish_menu_text(text);
  ov25_center_text(text, 0, VGA_SCREEN_WIDTH, OVL25_CUSTOM_PROMPT_Y, OVL25_COLOR_HEADING_FG);
  ov25_restore_clip(0, OVL25_CUSTOM_PROMPT_CLIP_Y, 0, OVL25_CUSTOM_PROMPT_CLIP_H, VGA_SCREEN_WIDTH, OVL25_CUSTOM_PROMPT_CLIP_Y);
  column = 0;
  /* @casm branch=short */ goto check_column;
next_row:
  /* @casm form=inc */ ++row;
check_row:
  if (row >= OVL25_CUSTOM_ROWS) goto next_column;
  (/* @casm form=far */ ov25_draw_customization_card_trampoline(column, row));
  /* @casm branch=short */ goto next_row;
next_column:
  /* @casm form=inc */ ++column;
check_column:
  if (column >= OVL25_CUSTOM_COLS) goto done;
  row = 0;
  /* @casm branch=short */ goto check_row;
done:
  return;
}

/* @casm-func addr=0x0270 seg=0x0000 size=607 locals="int16_t previous_choice, int16_t cancelled, int16_t running, int16_t previous_column, int16_t card_x, int16_t column, int16_t card_y, int16_t row, uint8_t palette[768], int16_t key" label=ovl_25_thunk_2BE4 */
int16_t ov25_choose_customization(void) {
  /* @casm frame=enter */
  int16_t previous_choice;
  int16_t cancelled;
  int16_t running;
  int16_t previous_column;
  int16_t card_x;
  int16_t column;
  int16_t card_y;
  int16_t row;
  uint8_t palette[768];
  int16_t key;

  cancelled = 1;
  if (/* @casm form=or */ (/* @casm order=rtl */ ov25_load_menu_asset(ov25_customize_asset, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment, (ov25_menu_cursor = 0), (uint8_t __far *)palette)) == 0) goto graphics_menu;
  /* @casm branch=near */ goto cleanup;

graphics_menu:
  draw_to_display_02632();
  ov25_upload_palette_far((uint8_t __far *)palette);
  ov25_blit_card_words(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  ov25_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  (/* @casm form=far */ ov25_draw_customization_menu_trampoline());
  set_music_driver();
  running = 1;

input_loop:
  (/* @casm form=sub-zero */ ov25_poll_mouse_input(0));
  previous_choice = ov25_menu_cursor;
  if (/* @casm form=or */ check_key_pressed() == 0) goto check_mouse;
  {
    /* @casm loc=ax */ int16_t pressed = read_key();
    key = pressed;
    /* @casm branch=near */ if (pressed == KEY_SPACE) goto next_row;
    /* @casm branch=near */ if (pressed > KEY_SPACE) goto extended_key;
    /* @casm branch=near */ if (pressed == KEY_ESCAPE) goto cleanup;
    if ((uint16_t)pressed > KEY_ESCAPE) goto check_mouse;
    {
      /* @casm loc=al */ uint8_t low_key = (uint8_t)pressed;
      low_key -= KEY_BACKSPACE;
      if (low_key == 0) goto prev_column;
      /* @casm form=dec */ low_key--;
      if (low_key == 0) goto next_column;
      low_key -= 4;
      if (low_key != 0) goto check_mouse;
      running = 0;
    }
  check_mouse:
    if (mouse_input_changed != 0) goto check_event;
    /* @casm branch=near */ goto wait_release;
  check_event:
    if (mouse_any_event != 0) goto begin_columns;
    /* @casm branch=near */ goto wait_release;
  begin_columns:
    column = 0;
    /* @casm branch=near */ goto check_column;
  prev_column:
    {
      /* @casm loc=ax */ int16_t col = ov25_menu_cursor;
      col += OVL25_CUSTOM_COL_WRAP;
    apply_column:
      {
        /* @casm loc=cx */ int16_t divisor = OVL25_CUSTOM_COLS;
        /* @casm loc=dx */ int16_t rem = col % divisor;
        ov25_menu_cursor = rem;
      }
      (/* @casm form=shared-call order=rtl */ ov25_draw_customization_card_trampoline(previous_choice, ov25_custom_choices[previous_choice]));
    draw_current_card:
      {
        /* @casm loc=bx */ uint16_t cur_off = (uint16_t)ov25_menu_cursor;
        cur_off <<= 1;
        (/* @casm order=rtl */ ov25_draw_customization_card_trampoline(ov25_menu_cursor, *(int16_t *)((uint8_t *)ov25_custom_choices + cur_off)));
      }
      /* @casm branch=short */ goto check_mouse;
    next_column:
      col = ov25_menu_cursor;
      /* @casm form=inc */ col++;
      /* @casm branch=short */ goto apply_column;
    }
  prev_row:
    {
      /* @casm loc=bx */ uint16_t idx = (uint16_t)ov25_menu_cursor;
      idx <<= 1;
      /* @casm loc=ax */ int16_t cur = *(int16_t *)((uint8_t *)ov25_custom_choices + idx);
      previous_choice = cur;
      /* @casm form=inc */ cur++;
      /* @casm form=inc */ cur++;
    apply_row:
      {
        /* @casm loc=cx */ int16_t divisor = OVL25_CUSTOM_ROWS;
        /* @casm loc=dx */ int16_t rem = cur % divisor;
        *(int16_t *)((uint8_t *)ov25_custom_choices + idx) = rem;
      }
      (/* @casm form=shared-call order=rtl */ ov25_draw_customization_card_trampoline(ov25_menu_cursor, previous_choice));
      /* @casm branch=short */ goto draw_current_card;
    next_row:
      idx = (uint16_t)ov25_menu_cursor;
      idx <<= 1;
      cur = *(int16_t *)((uint8_t *)ov25_custom_choices + idx);
      previous_choice = cur;
      /* @casm form=inc */ cur++;
      /* @casm branch=short */ goto apply_row;
    }
  extended_key:
    pressed -= KEY_UP;
    if (pressed == 0) goto prev_row;
    pressed -= 3;
    if (pressed == 0) goto prev_column;
    /* @casm form=dec */ pressed--;
    /* @casm form=dec */ pressed--;
    if (pressed == 0) goto next_column;
    pressed -= 3;
    if (pressed == 0) goto next_row;
    /* @casm branch=near */ goto check_mouse;
  }

next_row_hit:
  /* @casm form=inc */ row++;
check_row:
  if (row < OVL25_CUSTOM_ROWS) goto test_card;
  /* @casm branch=near */ goto next_column_hit;
test_card:
  {
    /* @casm loc=cx */ int16_t *xp = &card_x;
    (/* @casm form=far order=rtl */ ov25_customization_card_origin_trampoline(column, row, xp, &card_y));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(card_x, card_y, OVL25_CUSTOM_CARD_W, OVL25_CUSTOM_CARD_H) == 0) goto next_row_hit;
  {
    /* @casm loc=ax */ int16_t new_row = row;
    /* @casm loc=bx */ uint16_t col_off = (uint16_t)column;
    col_off <<= 1;
    /* @casm form=dir-rm */ if (*(int16_t *)((uint8_t *)ov25_custom_choices + col_off) == new_row) goto next_row_hit;
    /* @casm loc=cx */ int16_t saved = *(int16_t *)((uint8_t *)ov25_custom_choices + col_off);
    previous_choice = saved;
    saved = ov25_menu_cursor;
    previous_column = saved;
    saved = column;
    ov25_menu_cursor = saved;
    *(int16_t *)((uint8_t *)ov25_custom_choices + col_off) = new_row;
    ov25_draw_customization_card_trampoline(saved, previous_choice);
  }
  (/* @casm order=rtl */ ov25_draw_customization_card_trampoline(previous_column, ov25_custom_choices[previous_column]));
  ov25_draw_customization_card_trampoline(column, row);
  /* @casm branch=near */ goto next_row_hit;
next_column_hit:
  /* @casm form=inc */ column++;
check_column:
  if (column >= OVL25_CUSTOM_COLS) goto check_cancel_area;
  row = 0;
  /* @casm branch=near pad=nop */ goto check_row;

check_cancel_area:
  if (mouse_click_event == 0) goto wait_release;
  if (mouse_y < OVL25_CUSTOM_ACCEPT_Y) goto wait_release;
  running = 0;
wait_release:
  (/* @casm form=sub-zero */ ov25_wait_for_mouse_release(0, running));
  if (running == 0) goto accept;
  /* @casm branch=near */ goto input_loop;
accept:
  cancelled = 0;
cleanup:
  draw_to_display_02632();
  ov25_restore_default_palette();
  return cancelled;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x04D0 seg=0x0000 size=66 save-regs=si locals="uint8_t pad_06[6]" label=ovl_25_thunk_2B90 */
void ov25_difficulty_card_origin(int16_t choice, int16_t *x, int16_t *y) {
  /* @casm frame=enter save=si */
  /* @casm loc=ax */ int16_t card = choice;
  /* @casm form=inc */ card++;
  {
    /* @casm loc=cx */ int16_t columns = OVL25_DIFF_GRID_COLS;
    /* @casm loc=bx */ int16_t dividend = card;
    card = card / columns;
    /* @casm loc=dx */ int16_t row_copy = card;
    card = dividend;
    dividend = row_copy;
    {
      /* @casm loc=dx */ int16_t column = card % columns;
      /* @casm form=imul */ card = column * OVL25_DIFF_CARD_DX;
    }
    card += OVL25_DIFF_CARD_X0;
    {
      /* @casm loc=si */ int16_t *output = x;
      *output = card;
    }
    if (dividend <= 1) goto no_adjustment;
    card = -1;
    /* @casm branch=short pad=nop */ goto row_origin;
no_adjustment:
    card -= card;
row_origin:
    /* @casm form=imul */ columns = dividend * OVL25_DIFF_CARD_DY;
    card += columns;
  }
  card += OVL25_DIFF_CARD_Y0;
  {
    /* @casm loc=bx */ int16_t *output = y;
    *output = card;
  }
  return;
}

/* @casm-func addr=0x0512 seg=0x0000 size=402 save-regs=di,si locals="uint8_t text[80], int16_t text_y, int16_t x, int16_t y, uint8_t color" label=ovl_25_thunk_2BAC */
void ov25_draw_difficulty_card(int16_t choice) {
  /* @casm frame=enter save=di,si */
  uint8_t text[80];
  int16_t text_y;
  int16_t x;
  int16_t y;
  uint8_t color;

  {
    /* @casm loc=cx */ int16_t *xp = &x;
    (/* @casm form=far order=rtl */ ov25_difficulty_card_origin_trampoline(choice, xp, &y));
  }
  ov25_blit_card_words(x, y, OVL25_DIFF_CARD_W, OVL25_DIFF_CARD_H, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  {
    /* @casm loc=ax */ int16_t sel = choice;
    if (/* @casm form=or */ sel == 0) goto color_discoverer;
    /* @casm form=dec */ --sel;
    if (sel == 0) goto color_explorer;
    /* @casm form=dec */ --sel;
    if (sel == 0) goto color_conquistador;
    /* @casm form=dec */ --sel;
    if (sel == 0) goto color_governor;
    /* @casm branch=short */ goto color_viceroy;
  }
color_discoverer:
  color = OVL25_COLOR_NORMAL;
  /* @casm branch=short */ goto check_selected;
color_explorer:
  color = OVL25_COLOR_EXPLORER;
  /* @casm branch=short */ goto check_selected;
color_conquistador:
  color = OVL25_COLOR_ACTIVE;
  /* @casm branch=short */ goto check_selected;
color_governor:
  color = OVL25_COLOR_GOVERNOR;
  /* @casm branch=short */ goto check_selected;
color_viceroy:
  color = OVL25_COLOR_VICEROY;

check_selected:
  {
    /* @casm loc=ax form=sub-zero */ int16_t cur = difficulty;
    if (cur == choice) goto draw_selected;
    /* @casm branch=near */ goto restore_clip;
  }
draw_selected:
  {
    /* @casm loc=ax */ int16_t rx = x;
    /* @casm loc=bx form=imm8 */ int16_t r2 = rx + OVL25_DIFF_CARD_LAST_X;
    (/* @casm order=rtl */ ov25_draw_rect_outline(rx, r2, y, color, y + OVL25_DIFF_CARD_LAST_Y, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment));
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t ty = *ov25_normal_font;
    ty -= y;
    ty = -ty;
    ty += OVL25_DIFF_TITLE_Y_OFF;
    text_y = ty;
  }
  text[0] = ASCII_NUL;
  {
    /* @casm loc=bx */ uint16_t idx = (uint16_t)choice;
    idx <<= 1;
    /* @casm loc=si */ uint16_t saved_idx = idx;
    (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_difficulty_title_ids + idx)));
    crt_strupr(text);
    (/* @casm order=rtl */ crt_strcat(text, ov25_colon_difficulty));
    (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_DIFF_CARD_W, text_y, OVL25_COLOR_SHADOW));
    {
      /* @casm loc=ax form=sub-zero */ uint16_t color_word = color;
      /* @casm loc=di */ uint16_t saved_color = color_word;
      /* @casm loc=cx */ uint8_t *p = text;
      (/* @casm order=rtl */ ov25_center_text(dos_make_far_ptr(dos_get_ss(), (uint16_t)p), x, OVL25_DIFF_CARD_W, text_y, color_word));
      {
        /* @casm loc=ax */ int16_t ty2 = y;
        ty2 += OVL25_DIFF_DESC_Y_OFF;
        text_y = ty2;
      }
      text[0] = ASCII_NUL;
      (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_difficulty_description_ids + saved_idx)));
      (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_DIFF_CARD_W, text_y, OVL25_COLOR_SHADOW));
      ov25_center_text(text, x, OVL25_DIFF_CARD_W, text_y, saved_color);
    }
  }
restore_clip:
  ov25_restore_clip(x, y, x, OVL25_DIFF_CARD_H, OVL25_DIFF_CARD_W, y);
  return;
}

/* @casm-func addr=0x06A4 seg=0x0000 size=236 locals="int16_t heading_width, uint8_t text[80], int16_t choice, int16_t heading_x, uint8_t pad_58[2], int16_t heading_y, uint8_t pad_5c[2], int16_t subtitle_y, int16_t next_y, uint8_t font_color" label=ovl_25_thunk_2BF2 */
void ov25_draw_difficulty_menu(void) {
  int16_t heading_width;
  uint8_t text[80];
  int16_t choice;
  int16_t heading_x;
  int16_t heading_y;
  int16_t subtitle_y;
  int16_t next_y;
  uint8_t font_color;
  /* @casm loc=al */ uint8_t font_h = *ov25_dialog_font;
  /* @casm loc=cl form=wide-copy */ uint8_t font_h_copy = font_h;
  /* @casm loc=ax */ int16_t top_y = (int16_t)(uint8_t)(font_h >> 1);
  /* @casm form=imm16 */ top_y -= OVL25_DIFF_HEADING_MID_Y;
  top_y = -top_y;
  heading_y = top_y;
  /* @casm loc=cx */ int16_t line_h = font_h_copy;
  /* @casm loc=dx */ int16_t saved_top = top_y;
  top_y += line_h;
  /* @casm form=imm16 */ top_y += OVL25_DIFF_LINE_GAP;
  subtitle_y = top_y;
  line_h += top_y;
  /* @casm form=imm8 */ line_h += OVL25_DIFF_LINE_GAP;
  next_y = line_h;
  font_color = OVL25_COLOR_HEADING_FG;
  (/* @casm order=rtl */ ov25_center_dialog(
      find_nth_string_in_buf(ov25_difficulty_heading_ids[0]),
      (heading_x = OVL25_DIFF_CARD_X0),
      (heading_width = OVL25_DIFF_CARD_W),
      saved_top,
      OVL25_COLOR_HEADING_FG,
      OVL25_COLOR_HEADING_BG));
  (/* @casm order=rtl */ ov25_center_dialog(find_nth_string_in_buf(ov25_difficulty_heading_ids[1]), OVL25_DIFF_CARD_X0, OVL25_DIFF_CARD_W, subtitle_y, OVL25_COLOR_HEADING_FG, OVL25_COLOR_HEADING_BG));
  text[0] = ASCII_NUL;
  ov25_find_menu_text(text);
  ov25_append_unit_type_format(text, ov25_prompt_id);
  ov25_finish_menu_text(text);
  (/* @casm order=rtl */ ov25_center_text(text, OVL25_DIFF_CARD_X0, OVL25_DIFF_CARD_W, OVL25_DIFF_PROMPT_Y, OVL25_COLOR_HEADING_FG));
  ov25_restore_clip(0, 0, 0, OVL25_DIFF_ACCEPT_H, OVL25_DIFF_ACCEPT_W, 0);
  choice = 0;
draw_next_card:
  (/* @casm form=far */ ov25_draw_difficulty_card_trampoline(choice));
  /* @casm form=inc */ ++choice;
  if (choice < DIFFICULTY_COUNT) goto draw_next_card;
  return;
}

/* @casm-func addr=0x0790 seg=0x0000 size=514 locals="int16_t response, int16_t old_choice, int16_t result, int16_t running, uint8_t pad_0a[2], int16_t card_x, int16_t choice, int16_t card_y, uint8_t palette[768], int16_t key" label=ovl_25_thunk_2B66 */
int16_t ov25_choose_difficulty(void) {
  /* @casm frame=enter */
  int16_t response;
  int16_t old_choice;
  int16_t result;
  int16_t running;
  int16_t card_x;
  int16_t choice;
  int16_t card_y;
  uint8_t palette[768];
  int16_t key;

  result = 1;
  if (/* @casm form=or */ (/* @casm order=rtl */ ov25_load_menu_asset(ov25_difficulty_asset, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment, (ov25_menu_cursor = 0), (uint8_t __far *)palette)) == 0) goto graphics_menu;
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ov25_game_dialog;
    /* @casm loc=ax form=lea */ uint8_t *key_name = ov25_difficulty_dialog;
    /* @casm loc=dx form=sub-zero */ uint16_t variant = 0;
    /* @casm loc=ax */ int16_t picked = ov25_text_menu(section, key_name, variant);
    response = picked;
    if (/* @casm form=or */ picked > 0) goto apply_text_choice;
    /* @casm branch=near */ goto cleanup;
  }
apply_text_choice:
  {
    /* @casm loc=al */ uint8_t picked_byte = (uint8_t)response;
    /* @casm form=dec */ picked_byte--;
    difficulty = picked_byte;
    /* @casm branch=near */ goto accept;
  }

graphics_menu:
  draw_to_display_02632();
  ov25_upload_palette_far((uint8_t __far *)palette);
  ov25_blit_card_words(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  ov25_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  (/* @casm form=far */ ov25_draw_difficulty_menu_trampoline());
  set_music_driver();
  running = 1;

input_loop:
  (/* @casm form=sub-zero */ ov25_poll_mouse_input(0));
  old_choice = ov25_menu_cursor;
  if (/* @casm form=or */ check_key_pressed() == 0) goto check_mouse;
  {
    /* @casm loc=ax */ int16_t pressed = read_key();
    key = pressed;
    if (pressed == KEY_SPACE) goto next_choice;
    if (pressed > KEY_SPACE) goto extended_key;
    /* @casm branch=near */ if (pressed == KEY_ESCAPE) goto cleanup;
    if ((uint16_t)pressed > KEY_ESCAPE) goto check_mouse;
    {
      /* @casm loc=al */ uint8_t low_key = (uint8_t)pressed;
      low_key -= KEY_BACKSPACE;
      if (low_key == 0) goto prev_choice;
      /* @casm form=dec */ low_key--;
      if (low_key == 0) goto next_choice;
      low_key -= 4;
      if (low_key != 0) goto check_mouse;
      running = 0;
    }
  check_mouse:
    if (mouse_input_changed != 0) goto check_event;
    /* @casm branch=near */ goto wait_release;
  check_event:
    if (mouse_any_event != 0) goto begin_cards;
    /* @casm branch=near */ goto wait_release;
  begin_cards:
    choice = 0;
    /* @casm branch=short */ goto check_card;
  prev_choice:
    {
      /* @casm loc=ax */ int16_t cur = difficulty;
      old_choice = cur;
      cur += OVL25_DIFF_WRAP;
    apply_delta:
      {
        /* @casm loc=cx */ int16_t divisor = DIFFICULTY_COUNT;
        /* @casm loc=dx */ int16_t rem = cur % divisor;
        /* @casm loc=dl */ uint8_t rem_byte = (uint8_t)rem;
        difficulty = rem_byte;
      }
      (/* @casm form=far */ ov25_draw_difficulty_card_trampoline(old_choice));
      (/* @casm form=far */ ov25_draw_difficulty_card_trampoline((int16_t)difficulty));
      /* @casm branch=short */ goto check_mouse;
    next_choice:
      cur = difficulty;
      old_choice = cur;
      /* @casm form=inc */ cur++;
      /* @casm branch=short pad=nop */ goto apply_delta;
    }
  extended_key:
    pressed -= KEY_UP;
    if (pressed == 0) goto prev_choice;
    pressed -= 3;
    if (pressed == 0) goto prev_choice;
    /* @casm form=dec */ pressed--;
    /* @casm form=dec */ pressed--;
    if (pressed == 0) goto next_choice;
    pressed -= 3;
    if (pressed == 0) goto next_choice;
    /* @casm pad=nop */ goto check_mouse;
  }

next_card:
  /* @casm form=inc */ choice++;
check_card:
  if (choice >= DIFFICULTY_COUNT) goto check_cancel_area;
  {
    /* @casm loc=cx */ int16_t *xp = &card_x;
    (/* @casm form=far order=rtl */ ov25_difficulty_card_origin_trampoline(choice, xp, &card_y));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(card_x, card_y, OVL25_DIFF_CARD_W, OVL25_DIFF_CARD_H) == 0) goto next_card;
  {
    /* @casm loc=ax form=sub-zero */ int16_t prev = difficulty;
    old_choice = prev;
  }
  difficulty = (uint8_t)choice;
  (/* @casm form=far */ ov25_draw_difficulty_card_trampoline(old_choice));
  (/* @casm form=far */ ov25_draw_difficulty_card_trampoline((int16_t)difficulty));
  /* @casm branch=short */ goto next_card;

check_cancel_area:
  if (mouse_click_event == 0) goto wait_release;
  if (mouse_y >= OVL25_DIFF_ACCEPT_H) goto wait_release;
  if (mouse_x >= OVL25_DIFF_ACCEPT_W) goto wait_release;
  running = 0;
wait_release:
  (/* @casm form=sub-zero */ ov25_wait_for_mouse_release(0, running));
  if (running == 0) goto accept;
  /* @casm branch=near */ goto input_loop;
accept:
  result = 0;
cleanup:
  draw_to_display_02632();
  ov25_restore_default_palette();
  return result;
}

/* @casm-func addr=0x0992 seg=0x0000 size=51 save-regs=si locals="uint8_t pad_04[4]" label=ovl_25_thunk_2BC8 */
void ov25_nation_card_origin(int16_t choice, int16_t *x, int16_t *y) {
  /* @casm frame=enter save=si */
  /* @casm wide=dx:ax */ int32_t signed_card = (int32_t)choice;
  /* @casm loc=ax */ int16_t card = (int16_t)signed_card;
  card -= (int16_t)(signed_card >> 16);
  card >>= 1;
  {
    /* @casm loc=cx */ int16_t columns = OVL25_NATION_GRID_COLS;
    /* @casm loc=dx */ int16_t row = card;
    card = choice;
    /* @casm loc=bx */ int16_t saved_row = row;
    {
      /* @casm loc=dx */ int16_t column = card % columns;
      /* @casm form=imul */ card = column * OVL25_NATION_CARD_DX;
    }
    card += OVL25_NATION_CARD_X0;
    {
      /* @casm loc=si */ int16_t *output = x;
      *output = card;
    }
    /* @casm form=imul */ card = saved_row * OVL25_NATION_CARD_DY;
  }
  card += OVL25_NATION_CARD_Y0;
  {
    /* @casm loc=bx */ int16_t *output = y;
    *output = card;
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x09C6 seg=0x0000 size=376 save-regs=di,si locals="uint8_t text[80], int16_t text_y, int16_t x, int16_t y, uint8_t color" label=ovl_25_thunk_2BD6 */
void ov25_draw_nation_card(int16_t choice) {
  /* @casm frame=enter save=di,si */
  uint8_t text[80];
  int16_t text_y;
  int16_t x;
  int16_t y;
  uint8_t color;

  if (choice >= 0) goto check_upper;
  /* @casm branch=near */ goto done;
check_upper:
  if (choice <= OVL25_NATION_MAX_IDX) goto draw_card;
  /* @casm branch=near */ goto done;

draw_card:
  {
    /* @casm loc=cx */ int16_t *xp = &x;
    (/* @casm form=far order=rtl */ ov25_nation_card_origin_trampoline(choice, xp, &y));
  }
  ov25_blit_card_words(x, y, OVL25_NATION_CARD_W, OVL25_NATION_CARD_H, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  {
    /* @casm loc=bx */ uint16_t nation_idx = (uint16_t)choice;
    /* @casm loc=al */ uint8_t nation_color = ov25_nation_colors[nation_idx];
    color = nation_color;
    /* @casm form=dir-rm */ if (display_lookup_primary_index == nation_idx) goto draw_selected;
    /* @casm branch=near */ goto restore_clip;
  draw_selected:
    {
      /* @casm loc=ax */ int16_t rx = x;
      /* @casm loc=bx form=imm8 */ int16_t r2 = rx + OVL25_NATION_CARD_LAST_X;
      /* @casm loc=cx form=imm8 */ int16_t bottom_y = y + OVL25_NATION_CARD_LAST_Y;
      (/* @casm order=rtl */ ov25_draw_rect_outline(rx, r2, y, nation_color, bottom_y, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment));
    }
  }
  {
    /* @casm loc=ax */ int16_t ty = y;
    /* @casm form=inc */ ++ty;
    /* @casm form=inc */ ++ty;
    text_y = ty;
  }
  text[0] = ASCII_NUL;
  {
    /* @casm loc=bx */ uint16_t idx = (uint16_t)choice;
    idx <<= 1;
    /* @casm loc=si */ uint16_t saved_idx = idx;
    (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_nation_title_ids + idx)));
    crt_strupr(text);
    (/* @casm order=rtl */ crt_strcat(text, ov25_colon_nation));
    (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_NATION_CARD_W, text_y, OVL25_COLOR_SHADOW));
    {
      /* @casm loc=ax form=sub-zero */ uint16_t color_word = color;
      /* @casm loc=di */ uint16_t saved_color = color_word;
      /* @casm loc=cx */ uint8_t *p = text;
      (/* @casm order=rtl */ ov25_center_text(dos_make_far_ptr(dos_get_ss(), (uint16_t)p), x, OVL25_NATION_CARD_W, text_y, color_word));
      {
        /* @casm loc=ax form=sub-zero */ int16_t ty2 = *ov25_normal_font;
        ty2 -= y;
        ty2 = -ty2;
        ty2 += OVL25_NATION_DESC_Y_OFF;
        text_y = ty2;
      }
      text[0] = ASCII_NUL;
      (/* @casm order=rtl */ ov25_append_unit_type_format(text, *(uint16_t *)((uint8_t *)ov25_nation_description_ids + saved_idx)));
      (/* @casm order=rtl */ ov25_center_text(text, (/* @casm form=inc */ (x + 1)), OVL25_NATION_CARD_W, text_y, OVL25_COLOR_SHADOW));
      ov25_center_text(text, x, OVL25_NATION_CARD_W, text_y, saved_color);
    }
  }
restore_clip:
  ov25_restore_clip(x, y, x, OVL25_NATION_CARD_H, OVL25_NATION_CARD_W, y);
done:
  return;
}

/* @casm-func addr=0x0B3E seg=0x0000 size=236 locals="int16_t heading_width, uint8_t text[80], int16_t choice, int16_t heading_x, uint8_t pad_58[2], int16_t heading_y, uint8_t pad_5c[2], int16_t subtitle_y, int16_t next_y, uint8_t font_color" label=ovl_25_thunk_2B58 */
void ov25_draw_nation_menu(void) {
  int16_t heading_width;
  uint8_t text[80];
  int16_t choice;
  int16_t heading_x;
  int16_t heading_y;
  int16_t subtitle_y;
  int16_t next_y;
  uint8_t font_color;
  /* @casm loc=al */ uint8_t font_h = *ov25_dialog_font;
  /* @casm loc=cl form=wide-copy */ uint8_t font_h_copy = font_h;
  /* @casm loc=ax */ int16_t top_y = (int16_t)(uint8_t)(font_h >> 1);
  /* @casm form=imm16 */ top_y -= OVL25_NATION_HEADING_MID_Y;
  top_y = -top_y;
  heading_y = top_y;
  /* @casm loc=cx */ int16_t line_h = font_h_copy;
  /* @casm loc=dx */ int16_t saved_top = top_y;
  top_y += line_h;
  /* @casm form=imm16 */ top_y += OVL25_DIFF_LINE_GAP;
  subtitle_y = top_y;
  line_h += top_y;
  /* @casm form=imm8 */ line_h += OVL25_DIFF_LINE_GAP;
  next_y = line_h;
  font_color = OVL25_COLOR_HEADING_FG;
  (/* @casm order=rtl */ ov25_center_dialog(
      find_nth_string_in_buf(ov25_nation_heading_ids[0]),
      (heading_x = 0),
      (heading_width = OVL25_NATION_CARD_X0),
      saved_top,
      OVL25_COLOR_HEADING_FG,
      OVL25_COLOR_HEADING_BG));
  (/* @casm order=rtl */ ov25_center_dialog(find_nth_string_in_buf(ov25_nation_heading_ids[1]), 0, OVL25_NATION_CARD_X0, subtitle_y, OVL25_COLOR_HEADING_FG, OVL25_COLOR_HEADING_BG));
  text[0] = ASCII_NUL;
  ov25_find_menu_text(text);
  ov25_append_unit_type_format(text, ov25_prompt_id);
  ov25_finish_menu_text(text);
  (/* @casm order=rtl */ ov25_center_text(text, 0, OVL25_NATION_CARD_X0, OVL25_NATION_PROMPT_Y, OVL25_COLOR_HEADING_FG));
  ov25_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, OVL25_NATION_CARD_X0, 0);
  choice = 0;
draw_next_card:
  (/* @casm form=far */ ov25_draw_nation_card_trampoline(choice));
  /* @casm form=inc */ ++choice;
  if (choice < EUROPEAN_NATION_COUNT) goto draw_next_card;
  return;
}

/* @casm-func addr=0x0C2A seg=0x0000 size=546 locals="int16_t response, int16_t choice, int16_t old_choice, int16_t result, int16_t running, uint8_t pad_0c[2], int16_t card_x, int16_t delta, int16_t card_y, uint8_t palette[768], int16_t key" label=ovl_25_thunk_2B74 */
int16_t ov25_choose_nation(void) {
  /* @casm frame=enter */
  int16_t response;
  int16_t choice;
  int16_t old_choice;
  int16_t result;
  int16_t running;
  int16_t card_x;
  int16_t delta;
  int16_t card_y;
  uint8_t palette[768];
  int16_t key;

  result = 1;
  if (/* @casm form=or */ (/* @casm order=rtl */ ov25_load_menu_asset(ov25_nations_asset, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment, (ov25_menu_cursor = 0), (uint8_t __far *)palette)) == 0) goto graphics_menu;
  ov25_nation_count_setting = EUROPEAN_NATION_COUNT;
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ov25_game_dialog;
    /* @casm loc=ax form=lea */ uint8_t *key_name = ov25_nation_dialog;
    /* @casm loc=dx form=sub-zero */ uint16_t variant = 0;
    /* @casm loc=ax */ int16_t picked = ov25_text_menu(section, key_name, variant);
    response = picked;
    if (/* @casm form=or */ picked > 0) goto apply_text_choice;
    /* @casm branch=near */ goto cleanup;
  }
apply_text_choice:
  {
    /* @casm loc=al */ uint8_t picked_byte = (uint8_t)response;
    /* @casm form=dec */ picked_byte--;
    /* @casm loc=ax form=sub-zero */ uint16_t picked_word = picked_byte;
    display_lookup_primary_index = picked_word;
    /* @casm branch=near */ goto accept;
  }

graphics_menu:
  draw_to_display_02632();
  ov25_upload_palette_far((uint8_t __far *)palette);
  ov25_blit_card_words(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, ov25_screen.height, ov25_screen.stride, ov25_screen.offset, ov25_screen.segment, ov25_artwork.height, ov25_artwork.stride, ov25_artwork.offset, ov25_artwork.segment);
  ov25_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  (/* @casm form=far */ ov25_nation_menu_trampoline());
  set_music_driver();
  running = 1;

input_loop:
  (/* @casm form=sub-zero */ ov25_poll_mouse_input(0));
  old_choice = ov25_menu_cursor;
  if (/* @casm form=or */ check_key_pressed() == 0) goto check_mouse;
  {
    /* @casm loc=ax */ int16_t pressed = read_key();
    key = pressed;
    if (pressed == KEY_SPACE) goto step_forward;
    /* @casm branch=near */ if (pressed > KEY_SPACE) goto extended_key;
    /* @casm branch=near */ if (pressed == KEY_ESCAPE) goto cleanup;
    if ((uint16_t)pressed > KEY_ESCAPE) goto check_mouse;
    {
      /* @casm loc=al */ uint8_t low_key = (uint8_t)pressed;
      low_key -= KEY_BACKSPACE;
      if (low_key == 0) goto step_backward;
      /* @casm form=dec */ low_key--;
      if (low_key == 0) goto step_forward;
      low_key -= 4;
      if (low_key != 0) goto check_mouse;
      running = 0;
    }
  check_mouse:
    if (mouse_input_changed != 0) goto check_event;
    /* @casm branch=near */ goto wait_release;
  check_event:
    if (mouse_any_event != 0) goto begin_cards;
    /* @casm branch=near */ goto wait_release;
  begin_cards:
    choice = 0;
    /* @casm branch=short pad=nop */ goto check_card;
  step_backward:
    if (key == KEY_UP) goto step_two;
    {
      /* @casm loc=ax */ int16_t step = OVL25_NATION_MAX_IDX;
    apply_delta:
      delta = step;
      {
        /* @casm loc=cx */ int16_t cur = display_lookup_primary_index;
        old_choice = cur;
        step += cur;
      }
      {
        /* @casm loc=cx */ int16_t divisor = EUROPEAN_NATION_COUNT;
        /* @casm loc=dx */ int16_t rem = step % divisor;
        /* @casm loc=dl */ uint8_t rem_byte = (uint8_t)rem;
        /* @casm loc=dx form=sub-zero */ uint16_t masked = rem_byte;
        display_lookup_primary_index = masked;
      }
      (/* @casm form=far */ ov25_draw_nation_card_trampoline(old_choice));
      (/* @casm form=far */ ov25_draw_nation_card_trampoline(display_lookup_primary_index));
      /* @casm branch=short */ goto check_mouse;
    step_forward:
      if (key != KEY_DOWN) goto step_one;
    step_two:
      step = 2;
      /* @casm branch=short pad=nop */ goto apply_delta;
    step_one:
      step = 1;
      /* @casm branch=short pad=nop */ goto apply_delta;
    }
  extended_key:
    pressed -= KEY_UP;
    if (pressed == 0) goto step_backward;
    pressed -= 3;
    if (pressed == 0) goto step_backward;
    /* @casm form=dec */ pressed--;
    /* @casm form=dec */ pressed--;
    if (pressed == 0) goto step_forward;
    pressed -= 3;
    if (pressed == 0) goto step_forward;
    /* @casm pad=nop */ goto check_mouse;
  }

next_card:
  /* @casm form=inc */ choice++;
check_card:
  {
    /* @casm loc=ax */ int16_t limit = branchless_dec_if_zero_i16(ov25_multi_nations, OVL25_NATION_MULTI_MAX);
    if (limit <= choice) goto check_cancel_area;
  }
  {
    /* @casm loc=cx */ int16_t *xp = &card_x;
    (/* @casm form=far order=rtl */ ov25_nation_card_origin_trampoline(choice, xp, &card_y));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(card_x, card_y, OVL25_NATION_CARD_W, OVL25_NATION_CARD_H) == 0) goto next_card;
  old_choice = display_lookup_primary_index;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t picked_nation = (uint8_t)choice;
    display_lookup_primary_index = picked_nation;
  }
  (/* @casm form=far */ ov25_draw_nation_card_trampoline(old_choice));
  (/* @casm form=far */ ov25_draw_nation_card_trampoline(display_lookup_primary_index));
  /* @casm branch=short pad=nop */ goto next_card;

check_cancel_area:
  if (mouse_click_event == 0) goto wait_release;
  if (mouse_x >= OVL25_NATION_CARD_X0) goto wait_release;
  running = 0;
wait_release:
  (/* @casm form=sub-zero */ ov25_wait_for_mouse_release(0, running));
  if (running == 0) goto accept;
  /* @casm branch=near */ goto input_loop;
accept:
  result = 0;
cleanup:
  draw_to_display_02632();
  ov25_restore_default_palette();
  return result;
}
/* @casm-thunk target=0x1a1f:0xb58 label=loc_0E4C */
/* @casm-thunk target=0x1a1f:0xb82 label=loc_0E51 */
/* @casm-thunk target=0x1a1f:0xb90 label=loc_0E56 */
/* @casm-thunk target=0x1a1f:0xb9e label=loc_0E5B */
/* @casm-thunk target=0x1a1f:0xbac label=loc_0E60 */
/* @casm-thunk target=0x1a1f:0xbba label=loc_0E65 */
/* @casm-thunk target=0x1a1f:0xbc8 label=loc_0E6A */
/* @casm-thunk target=0x1a1f:0xbd6 label=loc_0E6F */
/* @casm-thunk target=0x1a1f:0xbf2 label=loc_0E74 */
/* @casm-pad bytes=1 byte=0x00 */

/* @casm-func addr=0x0E7A seg=0x0000 size=1 no-prologue label=ovl_25_thunk_2C00 */
void ov25_config_init_noop(void) {
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x0E7C seg=0x00E7 size=71 reg-args=ax,bx spill-args=delimiter,cursor save-regs=si locals="int16_t found" label=ovl_25_thunk_2C0E */
int16_t ov25_scan_option_delimiter(uint16_t delimiter, struct Ov25Cursor *cursor) {
  /* @casm frame=enter save=si */
  int16_t found;
  /* @casm loc=si */ uint8_t *current;
  /* @casm loc=bx */ struct Ov25Cursor *scan;

  found = 0;
  /* @casm branch=short */ goto next_character;
compare_character:
  {
    /* @casm loc=al */ uint8_t target = (uint8_t)delimiter;
    /* @casm form=dir-rm */ if (*current == target) goto check_delimiter;
  }
  /* @casm form=inc */ scan->current++;
next_character:
  scan = cursor;
  current = scan->current;
  if (*current != ASCII_NUL) goto compare_character;
check_delimiter:
  if ((uint8_t)delimiter == ASCII_NUL) goto check_end;
  {
    /* @casm loc=al */ uint8_t target = (uint8_t)delimiter;
    /* @casm form=dir-rm */ if (*current != target) goto check_end;
  }
  /* @casm form=inc */ scan->current++;
  found = 1;
check_end:
  scan = cursor;
  current = scan->current;
  if (*current != ASCII_NUL) goto done;
  /* @casm form=dec */ scan->current--;
done:
  return found;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x0EC4 seg=0x00E7 size=308 locals="uint8_t pad_02[2], int16_t character" label=ovl_25_thunk_2C1C */
void ov25_parse_option(struct Ov25Cursor *cursor, uint8_t *executable_name) {
  /* @casm frame=enter */
  int16_t character;
  /* @casm loc=ax */ int16_t option;

  {
    /* @casm loc=bx */ struct Ov25Cursor *scan = cursor;
    /* @casm loc=bx */ uint8_t *text = scan->current;
    /* @casm loc=al */ int8_t first = (int8_t)*text;
    option = first;
    /* @casm loc=bx */ int16_t index = option;
    character = index;
    if (/* @casm form=test */ (ov25_ctype[index] & OVL25_CTYPE_LOWER_MASK) == 0) goto unchanged;
    option -= OVL25_ASCII_CASE_DELTA;
    /* @casm branch=near */ goto dispatch;
  }
unchanged:
  {
    /* @casm loc=bx */ struct Ov25Cursor *scan = cursor;
    /* @casm loc=bx */ uint8_t *text = scan->current;
    /* @casm loc=al */ int8_t first = (int8_t)*text;
    option = first;
  }
  /* @casm branch=near pad=nop */ goto dispatch;

config_slot:
  if (/* @casm form=or */ (/* @casm form=far */ ov25_option_delimiter(cursor, ':')) != 0) goto set_slot;
  /* @casm branch=near */ goto done;
set_slot:
  ov25_runtime_slot_char = 'N';
  {
    /* @casm loc=bx */ struct Ov25Cursor *scan = cursor;
    /* @casm loc=al form=sub-zero */ uint8_t end_delimiter = ASCII_NUL;
    (/* @casm form=far */ ov25_option_delimiter(scan, end_delimiter));
  }
  /* @casm branch=near pad=nop */ goto done;

debug:
  ov25_option_d_byte = 1;
  ov25_option_d_word = 1;
  /* @casm branch=near */ goto done;
multi:
  ov25_multi_nations = 1;
  /* @casm branch=near pad=nop */ goto done;
locale:
  ov25_option_l = 1;
  /* @casm branch=near pad=nop */ goto done;

map_path:
  if (/* @casm form=or */ (/* @casm form=far */ ov25_option_delimiter(cursor, ':')) == 0) goto map_enabled;
  (/* @casm order=rtl */ crt_strcpy(ov25_path_buffer, cursor->current));
  {
    /* @casm loc=bx */ struct Ov25Cursor *scan = cursor;
    /* @casm loc=al form=sub-zero */ uint8_t end_delimiter = ASCII_NUL;
    (/* @casm form=far */ ov25_option_delimiter(scan, end_delimiter));
  }
map_enabled:
  ov25_option_m = 1;
  return;

option_o:
  ov25_option_o = 1;
  /* @casm pad=nop */ return;

program_path:
  if (/* @casm form=or */ (/* @casm form=far */ ov25_option_delimiter(cursor, ':')) == 0) goto default_path;
  (/* @casm order=rtl */ crt_strcpy(ov25_locale_path, cursor->current));
  {
    /* @casm loc=bx */ struct Ov25Cursor *scan = cursor;
    /* @casm loc=al form=sub-zero */ uint8_t end_delimiter = ASCII_NUL;
    (/* @casm form=far */ ov25_option_delimiter(scan, end_delimiter));
  }
  /* @casm branch=short */ goto path_enabled;
default_path:
  (/* @casm order=rtl */ ov25_extract_directory(executable_name, ov25_locale_path));
path_enabled:
  ov25_option_p = 1;
  /* @casm pad=nop */ return;

option_v:
  ov25_option_v = 1;
  return;
option_z:
  ov25_option_z = 1;
  /* @casm pad=nop */ return;

dispatch:
  /* @casm switch=dense */
  switch (option) {
    case 'C': goto config_slot;
    case 'D': goto debug;
    case 'L': goto locale;
    case 'M': goto map_path;
    case 'O': goto option_o;
    case 'P': goto program_path;
    case 'W': goto option_v;
    case 'Z': goto option_z;
    case 'K': goto multi;
    default: goto done;
  }
done:
  return;
}

/* @casm-func addr=0x0FF8 seg=0x0000 size=209 locals="struct CrtStream *stream" label=ovl_25_thunk_2C2A */
void ov25_load_configuration(void) {
  /* @casm frame=enter */
  struct CrtStream *stream;
  {
    /* @casm loc=ax */ struct CrtStream *opened = fwd_04AE_with_zero(ov25_config_filename, ov25_config_read_mode);
    stream = opened;
    /* @casm branch=near */ if (/* @casm form=or */ opened == 0) goto close_stream;
    /* @casm branch=near */ if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[0], 2, 1, opened) == 0) goto close_stream;
  }
  if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[1], 2, 1, stream) == 0) goto close_stream;
  if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[2], 2, 1, stream) == 0) goto close_stream;
  if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[3], 2, 1, stream) == 0) goto close_stream;
  if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[4], 2, 1, stream) == 0) goto close_stream;
  if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_config_words[5], 2, 1, stream) == 0) goto close_stream;
  crt_fread((uint8_t *)&ov25_config_words[6], 2, 1, stream);
close_stream:
  if (stream == 0) goto slot_lookup;
  file_close_impl(stream);
slot_lookup:
  ov25_runtime_slot_char = ov25_slot_type_from_word(ov25_config_words[1]);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x10CA seg=0x0000 size=209 save-regs=di,si locals="uint8_t *cursor, int16_t arg_index, int16_t startup_zero, int16_t startup_mode" label=ovl_25_thunk_0000 */
void ov25_program_start(int16_t argc, struct Ov25Cursor *argv) {
  /* @casm frame=enter save=di,si */
  uint8_t *cursor;
  int16_t arg_index;
  int16_t startup_zero;
  int16_t startup_mode;

  startup_mode = OVL25_STARTUP_MODE;
  ov25_startup_pending = 1;
  stack_fill_zero();
  crt_init_io();
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    startup_zero = zero;
    ov25_startup_flag = zero;
  }
  {
    /* @casm loc=ax */ uint8_t *env_value = crt_getenv(ov25_env_name);
    cursor = env_value;
    if (/* @casm form=or */ crt_stricmp(env_value, ov25_env_multi) != 0) goto init_config;
  }
  ov25_multi_nations = 1;

init_config:
  (/* @casm form=far */ ov25_startup_first());
  (/* @casm form=far */ ov25_startup_second());
  arg_index = 1;
  /* @casm branch=short */ goto check_argc;
parse_option:
  (/* @casm form=far order=rtl */ ov25_parse_option_trampoline((struct Ov25Cursor *)&cursor, argv->current));
  /* @casm form=inc */ cursor++;
check_char:
  if (*cursor != ASCII_NUL) goto parse_option;
next_arg:
  /* @casm form=inc */ ++arg_index;
check_argc:
  {
    /* @casm loc=ax */ int16_t count = argc;
    if (arg_index >= count) goto run_game;
  }
  {
    /* @casm loc=bx */ uint16_t offset = (uint16_t)arg_index;
    offset <<= 1;
    /* @casm loc=si */ uint8_t *arg_bytes = (uint8_t *)argv;
    /* @casm loc=di */ uint8_t *arg_text = ((struct Ov25Cursor *)(arg_bytes + offset))->current;
    /* @casm loc=ax */ int16_t first_char = (int16_t)(int8_t)*arg_text;
    /* @casm loc=di */ uint16_t saved_offset;
    saved_offset = offset;
    if (/* @casm form=or */ (/* @casm order=rtl */ crt_file_error_check(ov25_option_prefixes, first_char)) == 0) goto next_arg;
    arg_bytes += saved_offset;
    cursor = ((struct Ov25Cursor *)arg_bytes)->current;
    /* @casm branch=short */ goto check_char;
  }

run_game:
  crt_strcpy(ov25_path_buffer, ov25_default_exe);
  ov25_startup_main();
  if (ov25_exit_value == 0) goto done;
  ov25_print_exit_value(ov25_exit_format, ov25_exit_value);
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x1a1f:0xc00 label=loc_119C */
/* @casm-thunk target=0x1a1f:0x0c0e */
/* @casm-thunk target=0x1a1f:0xc1c label=loc_11A6 */
/* @casm-thunk target=0x1a1f:0xc2a label=loc_11AB */

/* @casm-func addr=0x11B0 seg=0x0000 size=87 cc=near-caller no-prologue label=loc_11B0 */
void ov25_refresh_layer_descriptors(void) {
  {
    /* @casm loc=ax */ uint16_t width = map_size_x;
    ov25_map_layers[3].width = width;
    ov25_map_layers[2].width = width;
    ov25_map_layers[1].width = width;
    ov25_map_layers[0].width = width;
  }
  {
    /* @casm loc=ax */ uint16_t height = map_size_y;
    ov25_map_layers[3].height = height;
    ov25_map_layers[2].height = height;
    ov25_map_layers[1].height = height;
    ov25_map_layers[0].height = height;
  }
  {
    /* @casm loc=ax */ uint16_t low_0 = ov25_layer_handle_words[0].low;
    /* @casm loc=dx */ uint16_t high_0 = ov25_layer_handle_words[0].high;
    ov25_map_layers[0].storage_low = low_0;
    ov25_map_layers[0].storage_high = high_0;
  }
  {
    /* @casm loc=ax */ uint16_t low_1 = ov25_layer_handle_words[1].low;
    /* @casm loc=dx */ uint16_t high_1 = ov25_layer_handle_words[1].high;
    ov25_map_layers[1].storage_low = low_1;
    ov25_map_layers[1].storage_high = high_1;
  }
  {
    /* @casm loc=ax */ uint16_t low_2 = ov25_layer_handle_words[2].low;
    /* @casm loc=dx */ uint16_t high_2 = ov25_layer_handle_words[2].high;
    ov25_map_layers[2].storage_low = low_2;
    ov25_map_layers[2].storage_high = high_2;
  }
  {
    /* @casm loc=ax */ uint16_t low_3 = ov25_layer_handle_words[3].low;
    /* @casm loc=dx */ uint16_t high_3 = ov25_layer_handle_words[3].high;
    ov25_map_layers[3].storage_low = low_3;
    ov25_map_layers[3].storage_high = high_3;
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x1208 seg=0x0000 size=198 reg-args=ax spill-args=force_full_size locals="int16_t result" label=ovl_25_thunk_2C72 */
int16_t ov25_allocate_map_layers(int16_t force_full_size) {
  /* @casm frame=enter */
  int16_t result;

  result = 1;
  if (ov25_large_map == 0) goto compute_size;
  ov25_allocation_low = OVL25_MAP_LARGE_ALLOC_BYTES;
  ov25_allocation_high = 0;
  /* @casm branch=short pad=nop */ goto check_force;
compute_size:
  {
    /* @casm loc=ax */ int16_t height = ov25_dimensions.height;
    /* @casm loc=ax */ int16_t product = height * (int16_t)ov25_dimensions.width;
    /* @casm wide=dx:ax */ int32_t extended = (int32_t)product;
    ov25_allocation_low = (uint16_t)extended;
    ov25_allocation_high = (uint16_t)(extended >> 16);
  }
check_force:
  if (force_full_size == 0) goto allocate;
  ov25_allocation_low = OVL25_MAP_FULL_ALLOC_BYTES;
  ov25_allocation_high = 0;

allocate:
  ov25_layer_width = OVL25_LAYER_TILE_W;
  ov25_layer_height = OVL25_LAYER_TILE_H;
  {
    /* @casm loc=ax */ uint16_t size_low = ov25_allocation_low;
    /* @casm wide=dx:ax */ uint32_t handle = ov25_allocate_layer_words(ov25_allocation_high, size_low);
    ov25_layer_handle_words[0].low = (uint16_t)handle;
    ov25_layer_handle_words[0].high = (uint16_t)(handle >> 16);
    /* @casm loc=ax */ uint16_t non_null = (uint16_t)(handle >> 16);
    non_null |= ov25_layer_handle_words[0].low;
    if (non_null == 0) goto done;
  }
  {
    /* @casm loc=ax */ uint16_t size_low = ov25_allocation_low;
    /* @casm wide=dx:ax */ uint32_t handle = ov25_allocate_layer_words(ov25_allocation_high, size_low);
    ov25_layer_handle_words[1].low = (uint16_t)handle;
    ov25_layer_handle_words[1].high = (uint16_t)(handle >> 16);
    /* @casm loc=ax */ uint16_t non_null = (uint16_t)(handle >> 16);
    non_null |= ov25_layer_handle_words[1].low;
    if (non_null == 0) goto done;
  }
  {
    /* @casm loc=ax */ uint16_t size_low = ov25_allocation_low;
    /* @casm wide=dx:ax */ uint32_t handle = ov25_allocate_layer_words(ov25_allocation_high, size_low);
    ov25_layer_handle_words[2].low = (uint16_t)handle;
    ov25_layer_handle_words[2].high = (uint16_t)(handle >> 16);
    /* @casm loc=ax */ uint16_t non_null = (uint16_t)(handle >> 16);
    non_null |= ov25_layer_handle_words[2].low;
    if (non_null == 0) goto done;
  }
  {
    /* @casm loc=ax */ uint16_t size_low = ov25_allocation_low;
    /* @casm wide=dx:ax */ uint32_t handle = ov25_allocate_layer_words(ov25_allocation_high, size_low);
    ov25_layer_handle_words[3].low = (uint16_t)handle;
    ov25_layer_handle_words[3].high = (uint16_t)(handle >> 16);
    /* @casm loc=ax */ uint16_t non_null = (uint16_t)(handle >> 16);
    non_null |= ov25_layer_handle_words[3].low;
    if (non_null == 0) goto done;
  }
  ov25_refresh_layer_descriptors();
  result = 0;
done:
  return result;
}

/* @casm-func addr=0x12CE seg=0x0000 size=4 no-prologue note="Unrooted four-byte MOV AX,1 / RETF candidate between map helpers." */
uint16_t ov25_constant_one(void) {
  return 1;
}

/* @casm-func addr=0x12D2 seg=0x011B size=68 locals="int16_t result" label=ovl_25_thunk_2C64 */
int16_t ov25_validate_map_area(void) {
  /* @casm frame=enter */
  int16_t result;

  result = 1;
  if (ov25_area > 12000L) goto large;
  ov25_large_map = 0;
  /* @casm branch=short */ goto test_large;
large:
  ov25_large_map = 1;
test_large:
  if (ov25_large_map == 0) goto accepted;
  ov25_map_error = OVL25_MAP_ERR_TOO_LARGE;
  return result;
accepted:
  result = 0;
  return result;
}

/* @casm-func addr=0x1316 seg=0x0000 size=320 locals="int16_t result, int16_t version, struct CrtStream *stream" label=ovl_25_thunk_2C8E */
int16_t ov25_read_map(void) {
  /* @casm frame=enter */
  int16_t result;
  int16_t version;
  struct CrtStream *stream;

  result = 1;
  ov25_build_map_path(ov25_map_filename, ov25_path_buffer, ov25_path_buffer);
  {
    /* @casm loc=ax */ struct CrtStream *opened = (/* @casm form=lea */ ov25_open_map_file(ov25_map_read_mode, ov25_path_buffer));
    stream = opened;
    if (/* @casm form=or */ opened != 0) goto read_header;
    ov25_map_error = OVL25_MAP_ERR_OPEN;
    /* @casm branch=near pad=nop */ goto close_stream;
read_header:
    if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_dimensions, 4, 1, opened) != 0) goto read_version;
  }
header_error:
  ov25_map_error = OVL25_MAP_ERR_HEADER;
  /* @casm branch=near pad=nop */ goto close_stream;
read_version:
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_fread((uint8_t *)&version, 2, 1, stream)) == 0) goto header_error;
  if (version <= OVL25_MAP_VERSION_CURRENT && version >= OVL25_MAP_VERSION_CURRENT) goto version_ok;
  if (ov25_map_version < 0) goto version_ok;
  ov25_map_error = OVL25_MAP_ERR_VERSION;
  /* @casm branch=near pad=nop */ goto close_stream;

version_ok:
  ov25_map_version = version;
  ov25_area = (int32_t)(int16_t)ov25_dimensions.height * (int32_t)(int16_t)ov25_dimensions.width;
  {
    /* @casm loc=ax */ int16_t validation = (/* @casm form=far */ ov25_validate_area_trampoline());
    /* @casm branch=near */ if (/* @casm form=or */ validation != 0) goto close_stream;
    /* @casm form=dir-rm */ if (ov25_large_map != validation) goto success;
    {
      /* @casm loc=ax */ int16_t zero_count = validation;
      /* @casm wide=dx:ax */ int32_t count = (/* @casm order=ltr */ ov25_read_layer_words(ov25_area_low, ov25_area_high, stream, 1, zero_count, ov25_layer_handle_words[0].low, ov25_layer_handle_words[0].high));
      /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
      /* @casm form=dir-r */ non_zero |= (uint16_t)count;
      if (non_zero != 0) goto read_features;
    }
  }
  ov25_map_error = OVL25_MAP_ERR_TERRAIN;
  /* @casm branch=short pad=nop */ goto close_stream;

read_features:
  {
    /* @casm wide=dx:ax */ int32_t count = (/* @casm order=ltr */ ov25_read_layer_words(ov25_area_low, ov25_area_high, stream, 1, 0, ov25_layer_handle_words[1].low, ov25_layer_handle_words[1].high));
    /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
    /* @casm form=dir-r */ non_zero |= (uint16_t)count;
    if (non_zero != 0) goto read_auxiliary;
  }
  ov25_map_error = OVL25_MAP_ERR_FEATURES;
  /* @casm branch=short pad=nop */ goto close_stream;

read_auxiliary:
  {
    /* @casm wide=dx:ax */ int32_t count = (/* @casm order=ltr */ ov25_read_layer_words(ov25_area_low, ov25_area_high, stream, 1, 0, ov25_layer_handle_words[2].low, ov25_layer_handle_words[2].high));
    /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
    /* @casm form=dir-r */ non_zero |= (uint16_t)count;
    if (non_zero != 0) goto success;
  }
  ov25_map_error = OVL25_MAP_ERR_AUX;
  /* @casm branch=short pad=nop */ goto close_stream;

success:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    result = zero;
    ov25_map_error = zero;
    ov25_refresh_layer_descriptors();
  }
close_stream:
  if (stream != 0) file_close_impl(stream);
  return result;
}

/* @casm-func addr=0x1456 seg=0x0000 size=266 locals="int16_t result, int16_t version, struct CrtStream *stream" */
int16_t ov25_write_map(void) {
  /* @casm frame=enter */
  int16_t result;
  int16_t version;
  struct CrtStream *stream;

  result = 1;
  ov25_build_map_path(ov25_map_filename, ov25_path_buffer, ov25_path_buffer);
  {
    /* @casm loc=ax */ struct CrtStream *opened = (/* @casm form=lea */ ov25_open_map_file(ov25_map_write_mode, ov25_path_buffer));
    stream = opened;
    if (/* @casm form=or */ opened != 0) goto write_header;
    ov25_map_error = OVL25_MAP_ERR_OPEN;
    /* @casm branch=near pad=nop */ goto close_stream;
write_header:
    if (/* @casm form=or */ crt_fwrite((uint8_t *)&ov25_dimensions, 4, 1, opened) != 0) goto write_version;
  }
header_error:
  ov25_map_error = OVL25_MAP_ERR_HEADER;
  /* @casm branch=near pad=nop */ goto close_stream;

write_version:
  version = ov25_map_version;
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_fwrite((uint8_t *)&version, 2, 1, stream)) == 0) goto header_error;
  {
    /* @casm wide=dx:ax */ int32_t area = (int32_t)(int16_t)ov25_dimensions.height * (int32_t)(int16_t)ov25_dimensions.width;
    ov25_area = area;
    if (ov25_large_map != 0) goto success;
    {
      /* @casm wide=dx:ax */ int32_t count = ov25_write_layer_words((uint16_t)area, (uint16_t)(area >> 16), stream, 1, 0, ov25_layer_handle_words[0].low, ov25_layer_handle_words[0].high);
      /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
      /* @casm form=dir-r */ non_zero |= (uint16_t)count;
      if (non_zero != 0) goto write_features;
    }
  }
  ov25_map_error = OVL25_MAP_ERR_TERRAIN;
  /* @casm branch=short */ goto close_stream;

write_features:
  {
    /* @casm wide=dx:ax */ int32_t count = (/* @casm order=ltr */ ov25_write_layer_words(ov25_area_low, ov25_area_high, stream, 1, 0, ov25_layer_handle_words[1].low, ov25_layer_handle_words[1].high));
    /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
    /* @casm form=dir-r */ non_zero |= (uint16_t)count;
    if (non_zero != 0) goto write_auxiliary;
  }
layer_error:
  ov25_map_error = OVL25_MAP_ERR_FEATURES;
  /* @casm branch=short pad=nop */ goto close_stream;

write_auxiliary:
  {
    /* @casm wide=dx:ax */ int32_t count = (/* @casm order=ltr */ ov25_write_layer_words(ov25_area_low, ov25_area_high, stream, 1, 0, ov25_layer_handle_words[2].low, ov25_layer_handle_words[2].high));
    /* @casm loc=dx */ uint16_t non_zero = (uint16_t)(count >> 16);
    /* @casm form=dir-r */ non_zero |= (uint16_t)count;
    if (non_zero == 0) goto layer_error;
  }
success:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    result = zero;
    ov25_map_error = zero;
  }
close_stream:
  if (stream != 0) file_close_impl(stream);
  return result;
}

/* @casm-func addr=0x1560 seg=0x011B size=131 locals="int16_t result, uint8_t pad_06[6]" */
int16_t ov25_create_map(int16_t width, int16_t height) {
  /* @casm frame=enter */
  int16_t result;

  result = 1;
  {
    /* @casm loc=ax */ int16_t width_value = width;
    ov25_dimensions.width = width_value;
    /* @casm loc=cx */ int16_t height_value = height;
    ov25_dimensions.height = height_value;
    /* @casm loc=bx */ int16_t width_factor = width_value;
    ov25_area = (int32_t)height_value * (int32_t)width_factor;
  }
  {
    /* @casm loc=ax */ int16_t validation = (/* @casm form=far */ ov25_validate_area_local());
    if (/* @casm form=or */ validation != 0) goto done;
    /* @casm form=dir-rm */ if (ov25_large_map != validation) goto initialized;
  }
  crt_far_memset(ov25_terrain_storage, TERRAIN_OCEAN, ov25_area_low);
  crt_far_memset(ov25_feature_storage, 0, ov25_area_low);
  crt_far_memset(ov25_auxiliary_storage, 0, ov25_area_low);
initialized:
  {
    /* @casm loc=ax form=sub-zero */ int16_t success = 0;
    result = success;
    ov25_map_error = success;
    ov25_map_version = OVL25_MAP_VERSION_CURRENT;
  }
done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x15E4 seg=0x0000 size=168 reg-args=ax spill-args=force_full_size locals="int16_t result, struct CrtStream *stream" label=ovl_25_thunk_2C80 */
int16_t ov25_probe_map_and_allocate(int16_t force_full_size) {
  /* @casm frame=enter */
  int16_t result;
  struct CrtStream *stream;

  result = 1;
  stream = 0;
  if (ov25_map_skip_file != 0) goto validate;
  ov25_build_map_path(ov25_map_filename, ov25_path_buffer, ov25_path_buffer);
  {
    /* @casm loc=ax */ struct CrtStream *opened = (/* @casm form=lea */ ov25_open_map_file(ov25_map_probe_mode, ov25_path_buffer));
    stream = opened;
    ov25_dimensions.width = OVL25_MAP_DEFAULT_W;
    ov25_dimensions.height = OVL25_MAP_DEFAULT_H;
    ov25_area_low = OVL25_MAP_DEFAULT_AREA;
    ov25_area_high = 0;
    if (/* @casm form=or */ opened == 0) goto validate;
    if (/* @casm form=or */ crt_fread((uint8_t *)&ov25_dimensions, 4, 1, opened) == 0) goto validate;
  }
  ov25_area = (int32_t)(int16_t)ov25_dimensions.height * (int32_t)(int16_t)ov25_dimensions.width;
validate:
  if (/* @casm form=or */ (/* @casm form=far */ ov25_validate_area_trampoline()) != 0) goto close_stream;
  if (/* @casm form=or */ (/* @casm form=far */ ov25_allocate_map_layers_trampoline(force_full_size)) == 0) goto allocated;
  ov25_map_error = OVL25_MAP_ERR_ALLOC;
  /* @casm branch=short */ goto close_stream;
allocated:
  result = 0;
close_stream:
  if (stream != 0) file_close_impl(stream);
  return result;
}
/* @casm-thunk target=0x1a1f:0xc64 label=loc_168C */
/* @casm-thunk target=0x1a1f:0xc72 label=loc_1691 */
/* @casm-pad bytes=10 byte=0x00 */
