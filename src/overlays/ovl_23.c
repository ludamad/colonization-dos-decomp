#include "portable_casm.h"
#include "overlay_stubs.h"

/*
 * Portable C89/C99 source for VROOMM overlay 23 (dialog engine: layout,
 * rendering, portraits, text wrapping, choice menus, text inputs, and
 * template loading/placeholder expansion).
 *
 * Lifted faithfully from src/overlays/ovl_23.casm (64 functions total:
 * 39 migrated C functions + 25 lifted XML functions).
 */

/* ========================================================================= */
/* Portable module-private data structures                                   */
/* ========================================================================= */

struct Ovl23Surface {
  uint16_t height;
  uint16_t stride;
  void *pixels;
};

struct Ovl23TextSlot {
  uint8_t text[64];
};

struct Ovl23SpriteEntry {
  int16_t width;
  int16_t height;
  uint8_t reserved[8];
};

struct Ovl23SpriteSheet {
  uint8_t header[0x3E];
  struct Ovl23SpriteEntry sprites[1];
};

struct Ovl23PortraitResource {
  uint8_t reserved_00[4];
  int16_t frame_count;
  uint8_t reserved_06[10];
  int16_t attachment_y;
  int16_t attachment_side;
  int16_t attachment_x;
  uint8_t reserved_16[52];
  int16_t width;
  int16_t height;
};

struct Ovl23Portrait {
  int16_t y;
  uint8_t reserved_02[2];
  int16_t x;
  uint8_t reserved_06[6];
  struct Ovl23PortraitResource *resource;
  struct Ovl23Portrait *frames;
};

struct Ovl23Style {
  int16_t font;
  int16_t normal_color;
  int16_t highlight_color;
  int16_t secondary_color;
  uint16_t background_color;
  uint16_t mode;
  void *font_data;
};

struct Ovl23ChoiceNode {
  uint8_t flags;
  uint8_t reserved_01;
  int16_t accelerator;
  int16_t identifier;
  int16_t value;
  uint8_t *text;
  uint8_t reserved_0c[4];
  struct Ovl23ChoiceNode *next;
  struct Ovl23ChoiceNode *previous;
};

struct Ovl23TextLineNode {
  uint16_t flags;
  uint8_t *text;
  struct Ovl23TextLineNode *next;
};

struct Ovl23InputNode {
  uint16_t flags;
  int16_t prompt_width;
  int16_t input_width;
  uint16_t limit;
  uint8_t *prompt;
  uint8_t *text;
  struct Ovl23InputNode *next;
};

struct Ovl23ImageNode {
  int16_t y;
  int16_t bottom;
  uint16_t sprite_group;
  uint16_t flags;
  uint8_t *label;
  struct Ovl23SpriteSheet *destination;
  struct Ovl23ImageNode *next;
};

struct Ovl23DialogState {
  int16_t result;
  uint16_t choice_count;
  uint16_t text_count;
  uint16_t image_count;
  uint16_t input_count;
  uint8_t flags;
  uint8_t reserved_0b;
  int16_t origin_x;
  int16_t origin_y;
  int16_t x;
  int16_t y;
  int16_t width;
  int16_t height;
  uint16_t saved_x;
  uint16_t saved_y;
  uint16_t saved_width;
  uint16_t saved_height;
  int16_t choice_width;
  int16_t choice_padding;
  int16_t text_width;
  int16_t text_spacing;
  uint16_t layout_value;
  int16_t text_offset;
  int16_t choice_offset;
  int16_t input_offset;
  int16_t layout_height;
  int16_t input_padding;
  int16_t input_width;
  int16_t input_height;
  int16_t scroll_offset;
  uint8_t reserved_3a[2];
  uint16_t colors[5];
  int16_t border_width;
  int16_t text_margin;
  uint16_t layout_state;
  struct Ovl23ChoiceNode *selected_item;
  struct Ovl23ImageNode *selected_image;
  struct Ovl23ChoiceNode *first_item;
  struct Ovl23TextLineNode *first_text;
  struct Ovl23ImageNode *image_list;
  struct Ovl23InputNode *first_input;
  struct Ovl23ImageNode *image;
  struct Ovl23Portrait *portrait;
  uint8_t *portrait_key;
  struct Ovl23ChoiceNode *last_choice;
  struct Ovl23Style style;
  uint8_t arena[18];
};

struct Ovl23UnitRecord {
  uint8_t fields_00[0x0C];
  uint8_t order;
  uint8_t fields_0d[0x0F];
};

struct Ovl23SampleSurface {
  uint16_t height;
  uint16_t width;
  uint8_t *pixels;
};

/* ========================================================================= */
/* Typed extern game globals (DS / VRAM references)                          */
/* ========================================================================= */

extern uint16_t dialog_palette_mode;               /* DS:0x0372 */
extern uint16_t dialog_timed_exit;                 /* DS:0x0826 */
extern uint8_t dialog_footer_color;                /* DS:0x0831 */
extern uint8_t dialog_game_section[];              /* DS:0x087C */
extern uint8_t *ovl23_small_font_surface;          /* DS:0x089E */

extern uint16_t dialog_default_colors[5];          /* DS:0x1F3C */
extern uint8_t dialog_frame_border_color;          /* DS:0x1F44 */
extern uint8_t dialog_frame_shadow_color;          /* DS:0x1F46 */
extern uint8_t dialog_frame_light_color;           /* DS:0x1F48 */
extern uint16_t dialog_default_font_geometry[5];   /* DS:0x1F4A */
extern uint16_t dialog_choice_mask;                /* DS:0x1F54 */
extern uint16_t dialog_display_flags;              /* DS:0x1F56 */
extern int16_t dialog_default_x;                   /* DS:0x1F58 */
extern int16_t dialog_default_y;                   /* DS:0x1F5A */
extern int16_t dialog_primary_context;             /* DS:0x1F5C */
extern int16_t dialog_secondary_context;           /* DS:0x1F5E */
extern int16_t dialog_tertiary_context;            /* DS:0x1F60 */
extern uint16_t dialog_render_mode;                /* DS:0x1F62 */
extern uint16_t dialog_palette_pending;            /* DS:0x1F64 */
extern uint16_t dialog_active_portrait;            /* DS:0x1F66 */
extern uint16_t dialog_help_requested;             /* DS:0x1F68 */
extern uint16_t dialog_restore_suppressed;         /* DS:0x1F6A */
extern struct Ovl23Surface *dialog_background_tile; /* DS:0x1F6C */
extern int16_t dialog_king_animation;              /* DS:0x1F6E */
extern uint16_t dialog_buffer_mode;                /* DS:0x1F70 */
extern uint8_t king_portrait_key[];                /* DS:0x1F72 */
extern uint8_t native_portrait_key[];              /* DS:0x1F77 */
extern uint8_t mission_portrait_key[];             /* DS:0x1F7E */
extern uint8_t mayor_portrait_key[];               /* DS:0x1F83 */
extern uint8_t dialog_portrait_animation_suffix[]; /* DS:0x1F88 */
extern uint16_t dialog_special_mode;               /* DS:0x1F8A */
extern uint8_t dialog_markup_chars[];              /* DS:0x1F8C */
extern uint8_t dialog_choice_prefix[];             /* DS:0x1F91 */
extern uint8_t dialog_input_suffix[];              /* DS:0x1F95 */
extern uint8_t dialog_input_width_sample[];        /* DS:0x1F97 */
extern uint8_t dialog_word_separator[];            /* DS:0x1F99 */
extern uint8_t dialog_input_cursor_suffix[];       /* DS:0x1F9B */
extern void *dialog_source;                        /* DS:0x1F9E */
extern uint16_t dialog_source_kind;                /* DS:0x1FA2 */
extern uint8_t dialog_placeholder_string[];        /* DS:0x1FA4 "STRING" */
extern uint8_t dialog_placeholder_number[];        /* DS:0x1FAB "NUMBER" */
extern uint8_t dialog_placeholder_hex[];           /* DS:0x1FB2 "HEX" */
extern uint8_t dialog_hex_padding[];               /* DS:0x1FB6 "0" */
extern uint8_t dialog_placeholder_country[];       /* DS:0x1FB8 "COUNTRY" */
extern uint8_t dialog_placeholder_year[];          /* DS:0x1FC0 "YEAR" */
extern uint8_t dialog_literal_percent[];           /* DS:0x1FC5 "%" */
extern uint8_t dialog_directive_choices_a[];       /* DS:0x1FC7 "OPTIONS" */
extern uint8_t dialog_directive_choices_b[];       /* DS:0x1FCF "PROMPT" */
extern uint8_t dialog_directive_text[];            /* DS:0x1FD6 "TEXT" */
extern uint8_t dialog_directive_surface[];         /* DS:0x1FDB "SMALLFONT" */
extern uint8_t dialog_directive_y[];               /* DS:0x1FE5 "Y" */
extern uint8_t dialog_directive_x[];               /* DS:0x1FE7 "X" */
extern uint8_t dialog_directive_layout[];          /* DS:0x1FE9 "WIDTH" */
extern uint8_t dialog_directive_limit[];           /* DS:0x1FEF "LENGTH" */
extern uint8_t dialog_directive_disable_choices[]; /* DS:0x1FF6 "CHECKBOX" */
extern uint8_t dialog_directive_default[];         /* DS:0x1FFF "DEFAULT" */
extern uint16_t dialog_key_override_active;        /* DS:0x2008 */
extern uint8_t dialog_color_resource_name[];       /* DS:0x200A */

extern uint8_t *ovl23_palette_redirect;            /* DS:0x23F2..0x23F4 */
extern uint8_t dialog_text_filename[];             /* DS:0x2478 */
extern uint8_t dialog_character_class[];           /* DS:0x27ED */
extern struct Ovl23Surface ovl23_screen_surface;   /* DS:0x2DA8..0x2DAE */
extern uint16_t dialog_footer_type;                /* DS:0x2F34 */
extern struct Ovl23UnitRecord ovl23_units[];       /* DS:0x3140 (order at +0x0C -> DS:0x314C) */
extern int16_t ovl23_game_year;                    /* DS:0x538A */
extern struct Ovl23Surface ovl23_saved_surface;    /* DS:0x839E..0x83A4 */
extern uint16_t dialog_background_available;       /* DS:0x83AC */
extern uint8_t dialog_numeric_default_text[];      /* DS:0x9820 */
extern uint32_t dialog_number_values[];            /* DS:0x9CB0 */
extern int16_t dialog_numeric_widget;              /* DS:0x9CC8 */
extern struct Ovl23TextSlot dialog_string_slots[]; /* DS:0x9CD2 */
extern int16_t dialog_king_frame;                  /* DS:0xA5AE */
extern uint32_t dialog_king_deadline;              /* DS:0xA5B0 */
extern uint8_t *dialog_key_override_value;         /* DS:0xA5B4 */
extern uint16_t dialog_key_override_extra;         /* DS:0xA5B6 */

/* VGA palette staging area (original DOS VRAM A000:FC00, 48 bytes). */
extern uint8_t ovl23_vga_palette_area[48];

/* ========================================================================= */
/* Typed extern runtime / resident helpers                                   */
/* ========================================================================= */

/* 0x0D1D:0x08F6 atoi */
extern int16_t parse_dialog_integer(uint8_t *text);

/* 0x181F:0x002C ovl_31_thunk_002C (bump-arena allocation) */
extern void *ovl23_arena_alloc(uint32_t size, uint8_t *arena);

/* 0x181F:0x00BA fill_rect_solid */
extern void ovl23_fill_rect_solid(int16_t x, int16_t y, int16_t width,
                                  uint8_t color, int16_t height,
                                  struct Ovl23Surface *surface);

/* 0x181F:0x00C4 blit_tiled_region */
extern void ovl23_blit_tiled_region(struct Ovl23Surface *dest,
                                    struct Ovl23Surface *tile,
                                    int16_t x, int16_t y,
                                    int16_t width, int16_t height,
                                    int16_t ref_x, int16_t ref_y);

/* 0x181F:0x00CE draw_rect_outline */
extern void ovl23_draw_rect_outline(int16_t x1, int16_t y1,
                                    int16_t x2, int16_t y2,
                                    uint8_t color,
                                    struct Ovl23Surface *surface);

/* 0x181F:0x0150 draw_right_aligned_text */
extern void ovl23_draw_right_aligned(uint8_t *text, int16_t x, int16_t y,
                                     uint16_t color);

/* 0x181F:0x01FA render_font_string */
extern int16_t ovl23_render_glyph(int16_t x, int16_t y,
                                  struct Ovl23Surface *surface,
                                  uint16_t spacing, uint8_t *text,
                                  void *font_data);

/* 0x181F:0x0204 measure_font_string */
extern int16_t ovl23_measure_font_string(uint16_t font, uint8_t *text,
                                         void *font_data);

/* 0x181F:0x0254 draw_sprite_clipped */
extern void ovl23_draw_sprite(uint16_t sprite_index, int16_t x,
                              struct Ovl23Surface *surface,
                              int16_t y, void *resource);

/* 0x181F:0x0254 draw_sprite_clipped (1x1 sample surface variant) */
extern void ovl23_sample_theme_color(uint16_t sprite_index, int16_t x,
                                     struct Ovl23SampleSurface *surface,
                                     int16_t y, void *resource);

/* 0x181F:0x029A ovl_31_thunk_029A (far heap allocation) */
extern void *ovl23_alloc_storage(uint32_t size);

/* 0x181F:0x03F4 upload_vga_palette */
extern void ovl23_upload_vga_palette(uint8_t *palette);

/* 0x181F:0x0444 blit_rect_between_buffers */
extern void ovl23_blit_rect(struct Ovl23Surface *dest,
                            struct Ovl23Surface *src,
                            int16_t x, int16_t y,
                            int16_t width, int16_t height);

/* 0x181F:0x047A dialog_refresh_hook */
extern void dialog_refresh_hook(void);

/* 0x181F:0x0772 ovl_29_thunk_0772 (layout error reporting) */
extern void ovl23_report_layout_error(uint16_t error_low, uint16_t error_high,
                                      uint16_t context, int32_t y, int32_t x);

/* 0x191F:0x01A8 ovl_31_thunk_11A8 (far heap free) */
extern void ovl23_free_block(void *ptr);

/* 0x191F:0x08B2 draw_vline_clipped */
extern void ovl23_draw_vline(int16_t x, int16_t y1, int16_t y2,
                             uint8_t color, struct Ovl23Surface *surface);

/* 0x191F:0x08BC draw_hline_clipped */
extern void ovl23_draw_hline(int16_t x1, int16_t x2, int16_t y,
                             uint8_t color, struct Ovl23Surface *surface);

/* 0x191F:0x091C ovl_24_thunk_191C */
extern uint8_t *read_dialog_line(void);

/* 0x191F:0x0928 ovl_24_thunk_1928 */
extern int16_t seek_dialog_record(uint8_t *section, uint8_t *file);

/* 0x191F:0x0AAC ovl_27_thunk_1AAC */
extern void dialog_audio_cleanup(void);

/* 0x191F:0x0FB8 ovl_24_thunk_1FB8 */
extern void close_dialog_text_resource(void);

/* 0x191F:0x0FD0 ovl_27_thunk_1FD0 */
extern struct Ovl23PortraitResource *ovl23_load_portrait_cached(uint16_t mode,
                                                                uint8_t *name);

/* 0x191F:0x0FDE ovl_27_thunk_1FDE */
extern void enable_portrait_cache(void);

/* 0x1A1F:0x0356 ovl_31_thunk_2356 */
extern void ovl23_init_arena(uint16_t kind, uint32_t extent,
                             void *storage, uint8_t *arena);

/* 0x1A1F:0x0364 ovl_31_thunk_2364 */
extern int16_t ovl23_save_underlay(int16_t operation, int16_t extra,
                                   struct Ovl23Surface *surface,
                                   uint16_t height, uint16_t width,
                                   uint16_t y, uint16_t x);

/* 0x1A1F:0x0372 ovl_27_thunk_2372 */
extern struct Ovl23PortraitResource *ovl23_load_portrait(uint16_t mode,
                                                         uint8_t *name);

/* 0x1A1F:0x038A ovl_31_thunk_238A */
extern void ovl23_restore_underlay(int16_t handle, int16_t extra,
                                   struct Ovl23Surface *surface,
                                   uint16_t height, uint16_t width,
                                   uint16_t y, uint16_t x);

/* ========================================================================= */
/* Forward declarations for intra-overlay calls                              */
/* ========================================================================= */

void set_dialog_portrait_key_impl(uint8_t *key,
                                  struct Ovl23DialogState *dialog);
void set_primary_portrait(struct Ovl23DialogState *dialog);
void set_mission_portrait(struct Ovl23DialogState *dialog);
void set_mayor_portrait(struct Ovl23DialogState *dialog);
void load_dialog_portrait_resources_impl(struct Ovl23DialogState *dialog);
void fill_dialog_background_impl(int16_t x, int16_t y, int16_t width,
                                 uint16_t mode, uint16_t variant,
                                 uint16_t secondary_color, uint16_t color,
                                 int16_t reference_width, int16_t reference_y,
                                 int16_t reference_x, int16_t height,
                                 struct Ovl23Surface *surface);
void copy_dialog_string_impl(uint16_t index, uint8_t *source);
void initialize_dialog_font_style(struct Ovl23Style *item, void *font_data,
                                  int16_t font, int16_t normal_color,
                                  int16_t highlight_color,
                                  int16_t secondary_color,
                                  uint16_t background_color, uint16_t mode);
int16_t measure_dialog_text_impl(uint8_t *text, struct Ovl23Style *geometry);
void set_dialog_font_colors_impl(int16_t highlighted, int16_t secondary,
                                 struct Ovl23Style *style);
int16_t render_dialog_formatted_text_impl(int16_t x, int16_t y, int16_t flags,
                                          uint8_t *text,
                                          struct Ovl23Style *style);
int16_t find_dialog_accelerator_impl(uint8_t *text);
struct Ovl23DialogState *create_dialog_impl(uint16_t arena_size,
                                            void *font_handle);
struct Ovl23ChoiceNode *find_dialog_choice_impl(
    int16_t identifier, struct Ovl23DialogState *dialog);
int16_t get_dialog_choice_value(struct Ovl23DialogState *dialog,
                                int16_t identifier);
void set_dialog_choice_value(struct Ovl23DialogState *dialog,
                             int16_t identifier, int16_t value);
struct Ovl23ChoiceNode *append_dialog_choice_impl(
    struct Ovl23DialogState *dialog, uint8_t *text, int16_t identifier);
void set_dialog_layout_value(struct Ovl23DialogState *dialog, uint16_t value);
struct Ovl23TextLineNode *append_dialog_text_impl(
    struct Ovl23DialogState *dialog, uint8_t *text);
struct Ovl23InputNode *append_dialog_input_impl(
    struct Ovl23DialogState *dialog, uint8_t *prompt, uint8_t *initial,
    uint16_t limit);
uint16_t dialog_effective_font(uint8_t *geometry);
int16_t draw_dialog_text_at_offset(int16_t x, int16_t y, uint8_t *text,
                                   struct Ovl23DialogState *dialog);
int16_t draw_dialog_text_lines_impl(int16_t draw,
                                    struct Ovl23DialogState *dialog);
int16_t prepare_dialog_layout_impl(struct Ovl23DialogState *dialog);
void restore_dialog_background_impl(struct Ovl23DialogState *dialog);
void draw_dialog_portrait_footer(struct Ovl23DialogState *dialog);
void draw_dialog_portrait(struct Ovl23DialogState *dialog);
void draw_dialog_choices_impl(int16_t redraw, struct Ovl23DialogState *dialog);
void draw_dialog_inputs_impl(int16_t redraw, struct Ovl23DialogState *dialog);
void refresh_dialog_impl(int16_t labels, int16_t erase, int16_t highlight,
                         struct Ovl23DialogState *dialog);
void draw_dialog_frame_impl(struct Ovl23DialogState *dialog, int16_t x,
                            int16_t y, int16_t width, int16_t height);
int16_t show_dialog_without_input(struct Ovl23DialogState *dialog);
void select_dialog_image(struct Ovl23DialogState *dialog,
                         struct Ovl23ImageNode *selected_image);
int16_t run_loaded_dialog_impl(struct Ovl23DialogState *dialog);
void expand_dialog_placeholders(uint8_t *text, uint8_t *output);
struct Ovl23DialogState *load_dialog_by_key_impl(uint8_t *file,
                                                 uint16_t variant,
                                                 uint8_t *section);
int16_t run_dialog_by_key_impl(uint8_t *file, uint16_t variant,
                               uint8_t *section);
int16_t run_dialog_with_override_impl(uint8_t *file, uint8_t *value,
                                      uint8_t *section, uint16_t extra);

/* ========================================================================= */
/* 1..5: Portrait selection and resource loading                             */
/* ========================================================================= */

/* 0x0000 */
void set_dialog_portrait_key_impl(uint8_t *key,
                                  struct Ovl23DialogState *dialog) {
  uint16_t length = crt_near_string_length(key) + 1;
  dialog->portrait_key =
      (uint8_t *)ovl23_arena_alloc((uint32_t)length, dialog->arena);
  crt_far_strcpy(dialog->portrait_key, key);
}

/* 0x0042 */
void set_primary_portrait(struct Ovl23DialogState *dialog) {
  uint8_t portrait_key[20];
  int16_t tier;

  if (dialog_primary_context > 7) {
    crt_strcpy(portrait_key, king_portrait_key);
    dialog_king_animation = 1;
    dialog_king_frame = 1;
    dialog_king_deadline = get_timer_count_indirect() + 0xF0u;
  } else {
    tier = get_percent_tier((uint8_t)get_2d_table_word(
        (uint8_t)dialog_primary_context,
        (uint8_t)display_lookup_primary_index));
    crt_strcpy(portrait_key, native_portrait_key);
    portrait_key[3] = (uint8_t)(portrait_key[3] + (uint8_t)dialog_primary_context);
    portrait_key[5] = (uint8_t)(portrait_key[5] + (uint8_t)tier);
  }
  set_dialog_portrait_key_impl(portrait_key, dialog);
}

/* 0x00C2 */
void set_mission_portrait(struct Ovl23DialogState *dialog) {
  uint8_t portrait_key[20];

  crt_strcpy(portrait_key, mission_portrait_key);
  portrait_key[3] =
      (uint8_t)(portrait_key[3] + (uint8_t)dialog_secondary_context);
  set_dialog_portrait_key_impl(portrait_key, dialog);
}

/* 0x00EC */
void set_mayor_portrait(struct Ovl23DialogState *dialog) {
  uint8_t portrait_key[20];

  crt_strcpy(portrait_key, mayor_portrait_key);
  portrait_key[3] =
      (uint8_t)(portrait_key[3] + (uint8_t)dialog_tertiary_context);
  set_dialog_portrait_key_impl(portrait_key, dialog);
}

/* 0x0116 */
void load_dialog_portrait_resources_impl(struct Ovl23DialogState *dialog) {
  uint8_t saved_palette[48];
  uint8_t portrait_key[80];
  int16_t is_king;
  struct Ovl23Portrait *portrait;
  struct Ovl23Portrait *frames = 0;
  uint16_t saved_palette_mode;

  if (dialog->portrait_key == 0) {
    return;
  }

  is_king = (dialog_primary_context > 7) ? 1 : 0;
  portrait = (struct Ovl23Portrait *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23Portrait), dialog->arena);
  dialog->portrait = portrait;
  portrait->frames = 0;

  if (is_king != 0) {
    frames = (struct Ovl23Portrait *)ovl23_arena_alloc(
        (uint32_t)sizeof(struct Ovl23Portrait), dialog->arena);
    portrait->frames = frames;
  }

  crt_far_strcpy(portrait_key, dialog->portrait_key);
  saved_palette_mode = dialog_palette_mode;
  dialog_palette_mode = 0;
  swap_video_buffers(1);

  crt_far_memcpy(saved_palette, ovl23_vga_palette_area, 48);
  ovl23_palette_redirect = ovl23_vga_palette_area;

  portrait->resource = ovl23_load_portrait(0, portrait_key);
  if (portrait->resource == 0) {
    enable_portrait_cache();
    dialog_buffer_mode = 1;
    portrait->resource = ovl23_load_portrait_cached(0, portrait_key);
  }

  crt_far_memcpy(ovl23_vga_palette_area, saved_palette, 48);
  ovl23_palette_redirect = 0;

  if (portrait->resource == 0) {
    dialog->portrait = 0;
  } else {
    if (is_king != 0) {
      crt_strcat(portrait_key, dialog_portrait_animation_suffix);
      if (dialog_buffer_mode == 0) {
        frames->resource = ovl23_load_portrait(0, portrait_key);
      }
      if (frames->resource == 0 && dialog_buffer_mode == 0) {
        dialog_buffer_mode = 2;
        enable_portrait_cache();
      }
      if (dialog_buffer_mode != 0) {
        frames->resource = ovl23_load_portrait_cached(0, portrait_key);
      }
    }

    swap_video_buffers(0);

    if (is_king != 0 && frames->resource == 0) {
      if (dialog_buffer_mode != 1) {
        ovl23_free_block(portrait->resource);
      }
      dialog->portrait = 0;
    }

    ovl23_upload_vga_palette(ovl23_vga_palette_area);
  }

  ovl23_palette_redirect = 0;
  dialog_palette_mode = saved_palette_mode;
}

/* ========================================================================= */
/* 6..15: Background fill, string/number slots, font style, text helpers     */
/* ========================================================================= */

/* 0x033C */
void fill_dialog_background_impl(int16_t x, int16_t y, int16_t width,
                                 uint16_t mode, uint16_t variant,
                                 uint16_t secondary_color, uint16_t color,
                                 int16_t reference_width, int16_t reference_y,
                                 int16_t reference_x, int16_t height,
                                 struct Ovl23Surface *surface) {
  (void)mode;
  (void)variant;
  (void)secondary_color;
  (void)reference_width;

  if (dialog_background_tile != 0 && (uint8_t)color == 7) {
    if (dialog_special_mode != 0) {
      ovl23_blit_rect(surface, &ovl23_saved_surface, x, y, width, height);
      return;
    }
    ovl23_blit_tiled_region(surface, dialog_background_tile, x, y, width,
                            height, reference_x, reference_y);
    return;
  }

  ovl23_fill_rect_solid(x, y, width, (uint8_t)color, height, surface);
}

/* 0x03D0 */
void copy_dialog_string_impl(uint16_t index, uint8_t *source) {
  crt_far_strcpy(dialog_string_slots[index].text, source);
}

/* 0x03EC */
void copy_indexed_resource_string(uint16_t slot, uint16_t resource_index) {
  uint8_t *text = find_nth_string_in_buf(resource_index);
  copy_dialog_string_impl(slot, text);
}

/* 0x0404 */
void copy_unit_type_dialog_string(uint16_t slot, uint16_t capitalize_flag,
                                  uint16_t unit_type) {
  uint8_t unit_text[80];
  unit_text[0] = 0;
  append_unit_type_string(unit_type, capitalize_flag, unit_text);
  copy_dialog_string_impl(slot, unit_text);
}

/* 0x042C */
void set_dialog_number_value(uint16_t index, uint32_t number) {
  dialog_number_values[index] = number;
}

/* 0x0446 */
void initialize_dialog_font_style(struct Ovl23Style *item, void *font_data,
                                  int16_t font, int16_t normal_color,
                                  int16_t highlight_color,
                                  int16_t secondary_color,
                                  uint16_t background_color, uint16_t mode) {
  item->font = font;
  item->normal_color = normal_color;
  item->highlight_color = highlight_color;
  item->secondary_color = secondary_color;
  item->background_color = background_color;
  item->mode = mode;
  item->font_data = font_data;
}

/* 0x0486 */
int16_t measure_dialog_text_impl(uint8_t *text, struct Ovl23Style *geometry) {
  uint8_t text_buffer[80];
  uint8_t *cursor;

  crt_copy_far_string(text_buffer, text);
  cursor = text_buffer;
  while (*cursor != 0) {
    if (crt_file_error_check(dialog_markup_chars, (int16_t)(uint8_t)*cursor) !=
        0) {
      crt_strcpy(cursor, cursor + 1);
    } else {
      ++cursor;
    }
  }
  return ovl23_measure_font_string((uint16_t)geometry->font, text_buffer,
                                   geometry->font_data);
}

/* 0x04F6 */
void set_dialog_font_colors_impl(int16_t highlighted, int16_t secondary,
                                 struct Ovl23Style *style) {
  int16_t fg_color;

  if (highlighted != 0) {
    fg_color = style->highlight_color;
  } else if (secondary != 0) {
    fg_color = style->secondary_color;
  } else {
    fg_color = style->normal_color;
  }
  set_font_colors(0xFFFFu, (uint16_t)fg_color, style->background_color,
                  style->mode);
}

/* 0x0538 */
int16_t render_dialog_formatted_text_impl(int16_t x, int16_t y, int16_t flags,
                                          uint8_t *text,
                                          struct Ovl23Style *style) {
  uint8_t glyph[2];
  int16_t highlighted = flags & 1;
  uint8_t *cursor = text;

  glyph[1] = 0;
  set_dialog_font_colors_impl(highlighted, (int16_t)dialog_render_mode, style);

  while (*cursor != 0) {
    uint8_t ch = *cursor;
    if (ch == '{') {
      dialog_render_mode = 1;
      set_dialog_font_colors_impl(highlighted, 1, style);
    } else if (ch == '|') {
      break;
    } else if (ch == '}') {
      dialog_render_mode = 0;
      set_dialog_font_colors_impl(highlighted, 0, style);
    } else if (ch == '~') {
      int16_t toggled = (dialog_render_mode == 0) ? 1 : 0;
      set_dialog_font_colors_impl(highlighted, toggled, style);
      ++cursor;
      glyph[0] = *cursor;
      x = ovl23_render_glyph(x, y, &ovl23_screen_surface,
                             (uint16_t)style->font, glyph, style->font_data) +
          style->font;
      set_dialog_font_colors_impl(highlighted, (int16_t)dialog_render_mode,
                                  style);
    } else {
      glyph[0] = ch;
      x = ovl23_render_glyph(x, y, &ovl23_screen_surface,
                             (uint16_t)style->font, glyph, style->font_data) +
          style->font;
    }
    ++cursor;
  }
  return x;
}

/* 0x0642 */
int16_t find_dialog_accelerator_impl(uint8_t *text) {
  int16_t accelerator = 0;
  uint8_t *last_mark = crt_far_strrchr(text, '~');
  uint8_t *first_mark = crt_far_strchr_and_helpers(text, '~');

  if (first_mark != last_mark && first_mark != 0 && first_mark[1] == 'F' &&
      last_mark != 0) {
    uint8_t digit = last_mark[1];
    if ((dialog_character_class[digit] & 4) != 0) {
      return (int16_t)((uint16_t)digit + 0x10Au);
    }
  }

  if (last_mark != 0) {
    uint8_t ch = last_mark[1];
    if ((dialog_character_class[ch] & 2) != 0) {
      accelerator = (int16_t)((uint16_t)ch - 0x20u);
    } else {
      accelerator = (int16_t)ch;
    }
  }
  return accelerator;
}

/* ========================================================================= */
/* 16..31: Dialog creation, choices, text lines, inputs, and images          */
/* ========================================================================= */

/* 0x06D0 */
struct Ovl23DialogState *create_dialog_impl(uint16_t arena_size,
                                            void *font_handle) {
  struct Ovl23DialogState *dialog = 0;
  uint8_t *allocation;
  int16_t border_flag;
  uint16_t total_size;

  dialog_king_animation = 0;
  dialog_buffer_mode = 0;

  total_size = (uint16_t)(sizeof(struct Ovl23DialogState) + arena_size);
  allocation = (uint8_t *)ovl23_alloc_storage((uint32_t)total_size);
  if (allocation == 0) {
    return 0;
  }

  dialog = (struct Ovl23DialogState *)allocation;
  ovl23_init_arena(0x29, (uint32_t)arena_size,
                   allocation + sizeof(struct Ovl23DialogState), dialog->arena);

  dialog->selected_item = 0;
  dialog->selected_image = 0;
  dialog->flags = (uint8_t)dialog_display_flags;
  dialog->origin_x = dialog_default_x;
  dialog->origin_y = dialog_default_y;
  dialog_default_x = -1;
  dialog_default_y = -1;
  dialog->layout_value = 0x50;
  dialog->choice_padding = 4;
  dialog->input_padding = 4;
  dialog->colors[0] = dialog_default_colors[0];
  dialog->colors[1] = dialog_default_colors[1];
  dialog->colors[2] = dialog_default_colors[2];
  dialog->colors[3] = dialog_default_colors[3];
  dialog->colors[4] = dialog_default_colors[4];

  border_flag = ((dialog->flags & 0x10) == 0) ? 1 : 0;
  dialog->border_width = border_flag ? 3 : 0;
  dialog->text_margin = border_flag ? 2 : 0;

  dialog->first_item = 0;
  dialog->first_text = 0;
  dialog->image_list = 0;
  dialog->first_input = 0;
  dialog->last_choice = 0;
  dialog->image = 0;
  dialog->portrait = 0;
  dialog->portrait_key = 0;

  dialog->result = 0;
  dialog->choice_count = 0;
  dialog->text_count = 0;
  dialog->image_count = 0;
  dialog->input_count = 0;
  dialog_display_flags = 0;
  dialog->choice_width = 0;
  dialog->text_width = 0;
  dialog->text_spacing = 0;
  dialog->text_offset = 0;
  dialog->choice_offset = 0;
  dialog->input_offset = 0;
  dialog->layout_height = 0;
  dialog->input_width = 0;
  dialog->input_height = 0;
  dialog->scroll_offset = 0;
  dialog->layout_state = 0;

  initialize_dialog_font_style(&dialog->style, font_handle, 0,
                               (int16_t)dialog_default_font_geometry[0],
                               (int16_t)dialog_default_font_geometry[1],
                               (int16_t)dialog_default_font_geometry[2],
                               dialog_default_font_geometry[3],
                               dialog_default_font_geometry[4]);

  if (dialog_background_available == 0) {
    dialog->flags |= 0x80;
  }

  return dialog;
}

/* 0x089A */
struct Ovl23ChoiceNode *find_dialog_choice_impl(
    int16_t identifier, struct Ovl23DialogState *dialog) {
  struct Ovl23ChoiceNode *choice = dialog->first_item;

  while (choice != 0) {
    if (choice->identifier == identifier) {
      return choice;
    }
    choice = choice->next;
  }
  return 0;
}

/* 0x08FA */
void set_dialog_choice_flag_one(struct Ovl23DialogState *dialog,
                                int16_t identifier, int16_t enabled) {
  struct Ovl23ChoiceNode *choice = find_dialog_choice_impl(identifier, dialog);
  if (enabled != 0) {
    choice->flags |= 1;
  } else {
    choice->flags &= (uint8_t)~1u;
  }
}

/* 0x092A */
void set_dialog_choice_flag_two(struct Ovl23DialogState *dialog,
                                int16_t identifier, int16_t enabled) {
  struct Ovl23ChoiceNode *choice = find_dialog_choice_impl(identifier, dialog);
  if (enabled != 0) {
    choice->flags |= 2;
  } else {
    choice->flags &= (uint8_t)~2u;
  }
}

/* 0x095A */
void clear_all_dialog_choice_flag_one(struct Ovl23DialogState *dialog) {
  struct Ovl23ChoiceNode *choice = dialog->first_item;
  while (choice != 0) {
    choice->flags &= (uint8_t)~1u;
    choice = choice->next;
  }
}

/* 0x098A */
int16_t get_dialog_choice_value(struct Ovl23DialogState *dialog,
                                int16_t identifier) {
  struct Ovl23ChoiceNode *choice = find_dialog_choice_impl(identifier, dialog);
  if (choice == 0) {
    return 0;
  }
  return choice->value;
}

/* 0x09BA */
void set_dialog_choice_value(struct Ovl23DialogState *dialog,
                             int16_t identifier, int16_t value) {
  struct Ovl23ChoiceNode *choice = find_dialog_choice_impl(identifier, dialog);
  if (choice != 0) {
    choice->value = value;
  }
}

/* 0x09E2 */
void select_dialog_choice(struct Ovl23DialogState *dialog, int16_t identifier) {
  dialog->selected_item = find_dialog_choice_impl(identifier, dialog);
}

/* 0x0A00 */
struct Ovl23ChoiceNode *append_dialog_choice_impl(
    struct Ovl23DialogState *dialog, uint8_t *text, int16_t identifier) {
  uint8_t choice_prefix[22];
  int16_t prefix_length;
  struct Ovl23ChoiceNode *previous = 0;
  struct Ovl23ChoiceNode *choice = dialog->first_item;
  int16_t width;
  uint16_t text_len;

  while (choice != 0) {
    previous = choice;
    choice = choice->next;
  }

  choice = (struct Ovl23ChoiceNode *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23ChoiceNode), dialog->arena);

  if (previous != 0) {
    previous->next = choice;
    choice->previous = previous;
  } else {
    dialog->first_item = choice;
    dialog->selected_item = choice;
    choice->previous = 0;
  }

  dialog->last_choice = choice;

  if ((dialog->flags & 4) != 0) {
    prefix_length = 3;
    crt_strcpy(choice_prefix, dialog_choice_prefix);
  } else {
    prefix_length = 0;
    choice_prefix[0] = 0;
  }

  choice->next = 0;
  choice->flags = 0;
  choice->reserved_01 = 0;
  choice->value = 0;

  text_len =
      (uint16_t)(crt_far_strlen_and_helpers(text) + (uint16_t)prefix_length + 1);
  choice->text =
      (uint8_t *)ovl23_arena_alloc((uint32_t)text_len, dialog->arena);
  crt_far_strcpy(choice->text, choice_prefix);
  crt_far_strcat(choice->text, text);

  if (text[0] == 0) {
    choice->flags |= 1;
  }

  choice->identifier = identifier;
  choice->accelerator = find_dialog_accelerator_impl(text);

  width = measure_dialog_text_impl(choice->text, &dialog->style);
  width += (dialog->text_margin << 1) + dialog->choice_padding;
  if (crt_far_strchr_and_helpers(choice->text, '|') != 0) {
    width += dialog->choice_padding;
  }

  if (dialog->choice_width < width) {
    dialog->choice_width = width;
  }
  ++dialog->choice_count;
  return choice;
}

/* 0x0BE8 */
struct Ovl23ChoiceNode *append_dialog_choice_with_value(
    struct Ovl23DialogState *dialog, uint8_t *text, int16_t identifier,
    int16_t value) {
  struct Ovl23ChoiceNode *choice;

  dialog->flags |= 5;
  choice = append_dialog_choice_impl(dialog, text, identifier);
  if (choice != 0) {
    choice->value = value;
  }
  return choice;
}

/* 0x0C22 */
void set_dialog_layout_value(struct Ovl23DialogState *dialog, uint16_t value) {
  dialog->layout_value = value;
}

/* 0x0C32 */
struct Ovl23TextLineNode *append_dialog_text_impl(
    struct Ovl23DialogState *dialog, uint8_t *text) {
  struct Ovl23TextLineNode *previous = 0;
  struct Ovl23TextLineNode *line = dialog->first_text;
  uint16_t len;

  while (line != 0) {
    previous = line;
    line = line->next;
  }

  line = (struct Ovl23TextLineNode *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23TextLineNode), dialog->arena);
  if (previous != 0) {
    previous->next = line;
  } else {
    dialog->first_text = line;
  }

  line->next = 0;
  line->flags = 0;

  if (text[0] == '^') {
    ++text;
    if (text[0] == '^') {
      line->flags = 1;
      ++text;
    } else {
      line->flags |= 2;
    }
  }

  len = (uint16_t)(crt_far_strlen_and_helpers(text) + 1);
  line->text = (uint8_t *)ovl23_arena_alloc((uint32_t)len, dialog->arena);
  crt_far_strcpy(line->text, text);
  ++dialog->text_count;
  return line;
}

/* 0x0D44 */
struct Ovl23InputNode *append_dialog_input_impl(
    struct Ovl23DialogState *dialog, uint8_t *prompt, uint8_t *initial,
    uint16_t limit) {
  struct Ovl23InputNode *previous = 0;
  struct Ovl23InputNode *input = dialog->first_input;
  int16_t total_width;
  uint16_t prompt_len;

  while (input != 0) {
    previous = input;
    input = input->next;
  }

  input = (struct Ovl23InputNode *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23InputNode), dialog->arena);
  if (previous != 0) {
    previous->next = input;
  } else {
    dialog->first_input = input;
  }

  input->next = 0;
  input->flags = 0;

  prompt_len = (uint16_t)(crt_far_strlen_and_helpers(prompt) + 2);
  input->prompt =
      (uint8_t *)ovl23_arena_alloc((uint32_t)prompt_len, dialog->arena);
  crt_far_strcpy(input->prompt, prompt);
  crt_far_strcat(input->prompt, dialog_input_suffix);

  input->prompt_width = measure_dialog_text_impl(input->prompt, &dialog->style);
  input->limit = limit;
  input->text =
      (uint8_t *)ovl23_arena_alloc((uint32_t)(limit + 1u), dialog->arena);

  input->input_width =
      (int16_t)(measure_dialog_text_impl(dialog_input_width_sample,
                                         &dialog->style) *
                (int16_t)limit);

  total_width = input->prompt_width + input->input_width + 10;
  if (total_width > dialog->input_width) {
    dialog->input_width = total_width;
  }

  if (initial == 0) {
    input->text[0] = 0;
  } else {
    crt_far_strncpy(input->text, initial, limit);
    input->text[limit] = 0;
    if (crt_far_strlen_and_helpers(input->text) != 0) {
      input->flags |= 0x80;
    }
  }

  ++dialog->input_count;
  return input;
}

/* 0x0F16 */
uint16_t dialog_effective_font(uint8_t *geometry) {
  uint16_t font = (uint16_t)geometry[0];
  if (font == 6 && dialog_special_mode == 0) {
    font = 5;
  }
  return font;
}

/* 0x0F3C */
struct Ovl23ImageNode *append_dialog_image(struct Ovl23DialogState *dialog,
                                           struct Ovl23SpriteSheet *destination,
                                           uint16_t sprite_group,
                                           uint8_t *label, uint16_t flags) {
  struct Ovl23ImageNode *previous = 0;
  struct Ovl23ImageNode *image = dialog->image_list;
  int16_t text_width;
  int16_t font_height;
  int16_t sprite_width;
  int16_t sprite_height;

  while (image != 0) {
    previous = image;
    image = image->next;
  }

  image = (struct Ovl23ImageNode *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23ImageNode), dialog->arena);

  if (previous != 0) {
    previous->next = image;
    image->y = previous->bottom;
  } else {
    dialog->image_list = image;
    dialog->selected_image = image;
    image->y = dialog->border_width + (int16_t)dialog->layout_state;
  }

  image->next = 0;
  image->destination = destination;
  image->sprite_group = sprite_group;
  image->flags = flags;

  if (label != 0) {
    uint16_t len;
    if (dialog->first_item == 0) {
      dialog->layout_value = 0;
    }
    len = (uint16_t)(crt_far_strlen_and_helpers(label) + 1);
    image->label = (uint8_t *)ovl23_arena_alloc((uint32_t)len, dialog->arena);
    crt_far_strcpy(image->label, label);
    text_width = measure_dialog_text_impl(label, &dialog->style) +
                 dialog->border_width + dialog->input_padding;
    font_height = (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data);
  } else {
    image->label = 0;
    text_width = 0;
    font_height = 0;
  }

  if ((dialog->flags & 2) != 0) {
    sprite_width = 16;
    sprite_height = 16;
  } else {
    sprite_width = destination->sprites[sprite_group].width;
    sprite_height = destination->sprites[sprite_group].height;
  }

  if (sprite_height < font_height) {
    sprite_height = font_height;
  }
  image->bottom = image->y + sprite_height + dialog->border_width;

  if (dialog->input_offset < sprite_width) {
    dialog->input_offset = sprite_width;
  }
  if (dialog->layout_height < text_width) {
    dialog->layout_height = text_width;
  }

  ++dialog->image_count;
  return image;
}

/* 0x112A */
struct Ovl23ImageNode *set_dialog_image(struct Ovl23DialogState *dialog,
                                        struct Ovl23SpriteSheet *destination,
                                        uint16_t sprite_group) {
  struct Ovl23ImageNode *image = (struct Ovl23ImageNode *)ovl23_arena_alloc(
      (uint32_t)sizeof(struct Ovl23ImageNode), dialog->arena);
  dialog->image = image;
  image->destination = destination;
  image->sprite_group = sprite_group;
  return image;
}

/* ========================================================================= */
/* 32..43: Text wrapping, layout calculation, rendering, frame & refresh     */
/* ========================================================================= */

/* 0x116C */
int16_t draw_dialog_text_at_offset(int16_t x, int16_t y, uint8_t *text,
                                   struct Ovl23DialogState *dialog) {
  return render_dialog_formatted_text_impl(
      x + dialog->text_margin + dialog->text_offset, y, 0, text,
      &dialog->style);
}

/* 0x1198 */
int16_t draw_dialog_text_lines_impl(int16_t draw,
                                    struct Ovl23DialogState *dialog) {
  uint8_t line_buffer[256];
  uint8_t word_buffer[80];
  struct Ovl23TextLineNode *line = dialog->first_text;
  int16_t max_width = (int16_t)dialog->layout_value - (dialog->text_margin << 1);
  int16_t row_y = dialog->choice_offset;
  int16_t total_height = 0;
  int16_t line_width = 0;

  line_buffer[0] = 0;

  while (line != 0) {
    uint8_t *text = line->text;

    if ((line->flags & 3) != 0) {
      int16_t center_x;
      int16_t step;

      if (line_buffer[0] != 0) {
        if (draw != 0) {
          draw_dialog_text_at_offset(0, row_y, line_buffer, dialog);
        }
        step = (int16_t)dialog_effective_font(
                   (uint8_t *)dialog->style.font_data) +
               1;
        total_height += step;
        row_y += step;
        line_buffer[0] = 0;
        line_width = 0;
      }

      if (draw != 0) {
        if ((line->flags & 1) != 0) {
          int16_t measured = measure_dialog_text_impl(text, &dialog->style);
          center_x = (max_width >> 1) - (measured >> 1);
        } else {
          center_x = 0;
        }
        draw_dialog_text_at_offset(center_x, row_y, text, dialog);
      }

      while (*text != 0) {
        ++text;
      }
      step = (int16_t)dialog_effective_font(
                 (uint8_t *)dialog->style.font_data) +
             1;
      total_height += step;
      row_y += step;
    }

    while (crt_far_strlen_and_helpers(text) != 0) {
      uint8_t *space;
      uint16_t word_length;
      int16_t word_width;

      while (*text == ' ') {
        ++text;
      }
      space = crt_far_strchr_and_helpers(text, ' ');
      if (space != 0) {
        *space = 0;
      }

      word_length = crt_far_strlen_and_helpers(text);
      word_buffer[0] = 0;
      if (line_buffer[0] != 0) {
        crt_strcat(word_buffer, dialog_word_separator);
      }
      crt_far_strcat(word_buffer, text);

      word_width = measure_dialog_text_impl(word_buffer, &dialog->style);
      if (dialog->style.font + word_width + line_width > max_width) {
        int16_t step;
        if (draw != 0) {
          draw_dialog_text_at_offset(0, row_y, line_buffer, dialog);
        }
        step = (int16_t)dialog_effective_font(
                   (uint8_t *)dialog->style.font_data) +
               1;
        total_height += step;
        row_y += step;
        while (word_buffer[0] == ' ') {
          crt_strcpy(word_buffer, word_buffer + 1);
        }
        line_buffer[0] = 0;
        line_width = 0;
      }

      crt_far_strcat(line_buffer, word_buffer);
      line_width += dialog->style.font + word_width;

      if (space != 0) {
        *space = ' ';
      }
      text += word_length;
    }

    line = line->next;
  }

  if (line_buffer[0] != 0) {
    int16_t step;
    if (draw != 0) {
      draw_dialog_text_at_offset(0, row_y, line_buffer, dialog);
    }
    step = (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) + 1;
    total_height += step;
    row_y += step;
    line_buffer[0] = 0;
  }

  return total_height;
}

/* 0x14C6 */
int16_t prepare_dialog_layout_impl(struct Ovl23DialogState *dialog) {
  int16_t text_height = 0;
  int16_t choice_height = 0;
  int16_t input_height = 0;
  int16_t image_height = 0;
  int16_t content_height;
  int16_t border;
  int16_t max_w;
  int16_t right;
  int16_t bottom;

  if (dialog->input_count != 0 && dialog->choice_count != 0) {
    dialog->input_count = 0;
    dialog->first_input = 0;
  }

  dialog->x = dialog->origin_x;
  dialog->y = dialog->origin_y;
  dialog->width = 0;
  dialog->height = ((int16_t)dialog->layout_state << 1) + dialog->border_width;

  border = ((dialog->flags & 0x10) == 0) ? 3 : 0;
  dialog->text_offset = border;
  dialog->choice_offset = border + dialog->border_width;
  dialog->text_width = border;
  dialog->text_spacing = border + dialog->border_width;

  max_w = (int16_t)dialog->layout_value;
  if (max_w < dialog->choice_width) {
    max_w = dialog->choice_width;
  }
  if (max_w < dialog->input_width) {
    max_w = dialog->input_width;
  }
  dialog->layout_value = (uint16_t)max_w;
  dialog->input_width = max_w;
  dialog->choice_width = max_w;

  if ((uint16_t)(dialog->choice_count + dialog->text_count +
                 dialog->image_count + dialog->input_count) == 0) {
    return 1;
  }

  if (dialog->image_list != 0) {
    struct Ovl23ImageNode *img;
    int16_t extra_w = dialog->text_margin + dialog->input_offset +
                      dialog->layout_height + dialog->input_padding;
    dialog->width += extra_w;
    dialog->text_offset += extra_w;
    dialog->text_width += extra_w;
    dialog->input_height += extra_w;

    for (img = dialog->image_list; img != 0; img = img->next) {
      image_height = img->bottom;
    }
  }

  if (dialog->first_text != 0) {
    text_height = draw_dialog_text_lines_impl(0, dialog);
    dialog->text_spacing += dialog->border_width + text_height;
    dialog->scroll_offset += dialog->border_width + text_height;
  }

  if (dialog->first_item != 0) {
    int16_t row_h =
        (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) +
        dialog->border_width;
    choice_height = (int16_t)(row_h * (int16_t)dialog->choice_count);
  }

  if (dialog->first_input != 0) {
    int16_t row_h =
        (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) +
        dialog->border_width + 5;
    input_height = (int16_t)(row_h * (int16_t)dialog->input_count);
  }

  content_height = input_height + choice_height + text_height;
  if (content_height != 0) {
    content_height += dialog->border_width;
  }

  border = (((dialog->flags & 0x10) == 0) ? 3 : 0) << 1;
  dialog->height +=
      border + ((image_height >= content_height) ? image_height : content_height);
  dialog->width += border + dialog->choice_width;

  if (dialog_active_portrait != 0) {
    if (dialog->style.font_data == ovl23_small_font_surface) {
      dialog->height += 6;
    } else {
      dialog->height += 3;
    }
  }

  if (dialog->x == -1) {
    dialog->x = 160 - (dialog->width >> 1);
  }
  if (dialog->y == -1) {
    dialog->y = 100 - (dialog->height >> 1);
  }

  bottom = dialog->height + dialog->y;
  right = dialog->width + dialog->x;
  if (right > 320) {
    dialog->x += 320 - right;
  }
  if (bottom > 200) {
    dialog->y += 200 - bottom;
  }

  if (dialog->x < 0 || dialog->y < 0) {
    ovl23_report_layout_error(0xFFAFu, 2, 0x29, (int32_t)dialog->y,
                              (int32_t)dialog->x);
  }

  dialog->saved_x = (uint16_t)dialog->x;
  dialog->saved_y = (uint16_t)dialog->y;
  dialog->saved_width = (uint16_t)dialog->width;
  dialog->saved_height = (uint16_t)dialog->height;

  if (dialog->portrait != 0) {
    struct Ovl23Portrait *portrait = dialog->portrait;

    if (dialog_primary_context >= 0) {
      struct Ovl23PortraitResource *res = portrait->resource;
      int16_t portrait_height = res->height + 3;
      int16_t portrait_width = res->width + 3;
      int16_t overlap_x = -3;
      int16_t combined_width = dialog->width + portrait_width + 3;
      int16_t portrait_on_left;
      int16_t portrait_y;
      int16_t top_y;
      int16_t max_bottom;

      if (combined_width > 320) {
        overlap_x = combined_width - 323;
        combined_width = 320;
      }

      if (dialog_primary_context == 0 || dialog_primary_context == 3 ||
          dialog_primary_context == 5 || dialog_primary_context == 7 ||
          dialog_primary_context == 8) {
        portrait_on_left = 1;
      } else {
        portrait_on_left = 0;
      }

      dialog->saved_width = (uint16_t)combined_width;
      if (portrait_on_left != 0) {
        int16_t start_x = 160 - (combined_width >> 1);
        dialog->saved_x = (uint16_t)start_x;
        portrait->x = start_x;
        dialog->x = start_x - overlap_x + portrait_width;
      } else {
        int16_t start_x = 160 - (combined_width >> 1);
        dialog->saved_x = (uint16_t)start_x;
        dialog->x = start_x;
        portrait->x = start_x + dialog->width - overlap_x;
      }

      portrait_y = 100 - (portrait_height >> 1);
      portrait->y = portrait_y;
      top_y = (portrait_y <= dialog->y) ? portrait_y : dialog->y;
      dialog->saved_y = (uint16_t)top_y;

      max_bottom = portrait_y + portrait_height - 1;
      if (max_bottom < bottom) {
        max_bottom = bottom;
      }
      dialog->saved_height = (uint16_t)(max_bottom - top_y + 1);
    }

    if (dialog_secondary_context >= 0 || dialog_tertiary_context >= 0) {
      struct Ovl23PortraitResource *res = portrait->resource;
      int16_t portrait_width = res->width;
      int16_t portrait_height = res->height;
      int16_t attachment_y = res->attachment_y;
      int16_t attachment_side = res->attachment_side;
      int16_t attachment_x = res->attachment_x;
      int16_t clamped_attach_y =
          (attachment_y <= portrait_height) ? attachment_y : portrait_height;
      int16_t combined_height =
          portrait_height - clamped_attach_y + dialog->height;

      if (combined_height >= 200) {
        dialog->flags |= 0x40;
      } else {
        int16_t top_y = 100 - (combined_height >> 1);
        portrait->y = top_y;
        dialog->saved_y = (uint16_t)top_y;
        dialog->saved_height =
            (uint16_t)((combined_height >= portrait_height) ? combined_height
                                                            : portrait_height);
        dialog->y = top_y - attachment_y + portrait_height;

        if (attachment_side == 0) {
          int16_t combined_width =
              dialog->width - attachment_x + portrait_width;
          int16_t start_x;
          if (combined_width > 320) {
            attachment_x += combined_width - 320;
            combined_width = 320;
          }
          start_x = 160 - (combined_width >> 1);
          portrait->x = start_x;
          dialog->saved_x = (uint16_t)start_x;
          dialog->saved_width = (uint16_t)combined_width;
          dialog->x = start_x - attachment_x + portrait_width;
        } else if (attachment_side == 1) {
          int16_t px = 160 - (portrait_width >> 1);
          int16_t min_x;
          int16_t max_r;
          portrait->x = px;
          min_x = (dialog->x <= px) ? dialog->x : px;
          dialog->saved_x = (uint16_t)min_x;
          max_r = px + portrait_width - 1;
          if (max_r < right) {
            max_r = right;
          }
          dialog->saved_width = (uint16_t)(max_r - min_x + 1);
        } else if (attachment_side == 2) {
          int16_t combined_width =
              dialog->width - attachment_x + portrait_width;
          int16_t start_x;
          if (combined_width > 320) {
            attachment_x += combined_width - 320;
            combined_width = 320;
          }
          start_x = 160 - (combined_width >> 1);
          dialog->x = start_x;
          dialog->saved_x = (uint16_t)start_x;
          dialog->saved_width = (uint16_t)combined_width;
          portrait->x = start_x + dialog->width - attachment_x;
        }
      }
    }
  }

  dialog->text_width += dialog->x;
  dialog->text_spacing += dialog->y;
  dialog->text_offset += dialog->x;
  dialog->choice_offset += dialog->y;
  dialog->input_height += dialog->x;
  dialog->scroll_offset += dialog->y;
  return 0;
}

/* 0x1A3C */
void restore_dialog_background_impl(struct Ovl23DialogState *dialog) {
  if (dialog_restore_suppressed != 0 && (dialog->flags & 0x20) != 0) {
    return;
  }
  load_and_draw_image(dialog->saved_x, dialog->saved_x, dialog->saved_y,
                      dialog->saved_height, dialog->saved_width,
                      dialog->saved_y);
}

/* 0x1A78 */
void draw_dialog_portrait_footer(struct Ovl23DialogState *dialog) {
  uint8_t footer_text[82];
  int16_t footer_x;
  int16_t footer_y;

  if (dialog_active_portrait == 0) {
    return;
  }
  footer_x = dialog->width + dialog->x - 2;
  footer_y = dialog->height + dialog->y - 7;
  if (dialog->style.font_data == ovl23_small_font_surface) {
    footer_y -= 2;
  }
  footer_text[0] = 0;
  append_unit_type_format(footer_text, dialog_footer_type);
  ovl23_draw_right_aligned(footer_text, footer_x, footer_y,
                           (uint16_t)dialog_footer_color);
}

/* 0x1AE8 */
void draw_dialog_portrait(struct Ovl23DialogState *dialog) {
  int16_t is_king = (dialog_primary_context > 7) ? 1 : 0;
  struct Ovl23Portrait *portrait = dialog->portrait;

  if (portrait == 0 || (dialog->flags & 0x40) != 0) {
    return;
  }

  ovl23_draw_sprite(1, portrait->x, &ovl23_screen_surface, portrait->y,
                    portrait->resource);

  if (is_king != 0 && dialog_king_animation != 0 && dialog_king_frame > 0) {
    ovl23_draw_sprite((uint16_t)dialog_king_frame, portrait->x,
                      &ovl23_screen_surface, portrait->y,
                      portrait->frames->resource);
  }
}

/* 0x1B7C */
void draw_dialog_choices_impl(int16_t redraw, struct Ovl23DialogState *dialog) {
  int16_t text_x =
      dialog->text_width + dialog->text_margin + dialog->choice_padding;
  int16_t row_y = dialog->text_spacing;
  struct Ovl23ChoiceNode *choice = dialog->first_item;

  if (redraw != 0) {
    int16_t row_h =
        (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) +
        dialog->border_width;
    int16_t total_h = (int16_t)(row_h * (int16_t)dialog->choice_count);
    int16_t bg_x = text_x - dialog->choice_padding - 1;
    int16_t bg_w = dialog->choice_width + ((1 - dialog->text_margin) << 1);
    fill_dialog_background_impl(bg_x, row_y, bg_w, 0, 0,
                                (uint8_t)dialog->colors[1],
                                (uint8_t)dialog->colors[0], dialog->width,
                                dialog->y, dialog->x, total_h,
                                &ovl23_screen_surface);
  }

  while (choice != 0) {
    dialog_render_mode = (uint16_t)(choice->flags & 2);

    if (choice == dialog->selected_item) {
      int16_t sel_h =
          (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) + 2;
      int16_t bg_x = text_x - dialog->choice_padding - 1;
      int16_t bg_w = dialog->choice_width + ((1 - dialog->text_margin) << 1);
      fill_dialog_background_impl(bg_x, row_y, bg_w, 0, 0,
                                  (uint8_t)dialog->colors[3],
                                  (uint8_t)dialog->colors[2], dialog->width,
                                  dialog->y, dialog->x, sel_h,
                                  &ovl23_screen_surface);
    }

    if (choice->text[0] == 0) {
      int16_t sep_y =
          ((int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) >>
           1) +
          row_y;
      int16_t sep_x = text_x - dialog->choice_padding;
      int16_t sep_w = dialog->choice_width - (dialog->text_margin << 1);
      ovl23_fill_rect_solid(sep_x, sep_y, sep_w,
                            (uint8_t)dialog->style.normal_color, 1,
                            &ovl23_screen_surface);
    } else {
      int16_t text_y = row_y + 1;
      uint8_t *right_text;

      if ((dialog->flags & 4) != 0) {
        choice->text[1] = (uint8_t)((choice->value < 1) ? 0x5B : 0x5D);
      }

      render_dialog_formatted_text_impl(text_x, text_y, (int16_t)choice->flags,
                                        choice->text, &dialog->style);

      right_text = crt_far_strchr_and_helpers(choice->text, '|');
      if (right_text != 0) {
        int16_t right_width;
        int16_t right_x;
        ++right_text;
        right_width = measure_dialog_text_impl(right_text, &dialog->style);
        right_x = dialog->choice_width -
                  ((dialog->text_margin + dialog->choice_padding) << 1) -
                  right_width + text_x;
        render_dialog_formatted_text_impl(right_x, text_y,
                                          (int16_t)choice->flags, right_text,
                                          &dialog->style);
      }
    }

    row_y += (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) +
             dialog->border_width;
    choice = choice->next;
  }

  if (redraw != 0) {
    if (dialog_primary_context < 0) {
      draw_dialog_portrait(dialog);
    }
    draw_dialog_portrait_footer(dialog);
    restore_dialog_background_impl(dialog);
  }
}

/* 0x1E14 */
void draw_dialog_inputs_impl(int16_t redraw, struct Ovl23DialogState *dialog) {
  uint8_t input_buffer[80];
  int16_t text_x = dialog->text_width + dialog->text_margin;
  int16_t row_y = dialog->text_spacing;
  struct Ovl23InputNode *input = dialog->first_input;

  dialog_render_mode = 0;

  while (input != 0) {
    int16_t field_x;
    int16_t field_y;
    int16_t field_width;
    int16_t field_height;
    int16_t inner_x;
    int16_t inner_y;
    int16_t inner_width;
    int16_t inner_height;

    crt_far_strcpy(input_buffer, input->text);
    if ((int16_t)crt_near_string_length(input_buffer) < (int16_t)input->limit) {
      crt_strcat(input_buffer, dialog_input_cursor_suffix);
    }

    render_dialog_formatted_text_impl(text_x, row_y + 3, 0, input->prompt,
                                      &dialog->style);

    field_x = input->prompt_width + text_x;
    field_y = row_y;
    field_width = input->input_width + 6;
    field_height =
        (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) + 5;

    ovl23_draw_rect_outline(field_x, field_y, field_x + field_width - 1,
                            row_y + field_height - 1,
                            (uint8_t)dialog->style.normal_color,
                            &ovl23_screen_surface);

    inner_x = field_x + 2;
    inner_width = field_width - 4;
    inner_y = row_y + 2;
    inner_height = field_height - 4;

    fill_dialog_background_impl(inner_x, inner_y, inner_width, 0, 0,
                                (uint8_t)dialog->colors[1],
                                (uint8_t)dialog->colors[0], dialog->width,
                                dialog->y, dialog->x, inner_height,
                                &ovl23_screen_surface);

    if ((input->flags & 0x80) != 0) {
      inner_width = measure_dialog_text_impl(input->text, &dialog->style) + 2;
      fill_dialog_background_impl(inner_x, inner_y, inner_width, 0, 0,
                                  (uint8_t)dialog->colors[3],
                                  (uint8_t)dialog->colors[2], dialog->width,
                                  dialog->y, dialog->x, inner_height,
                                  &ovl23_screen_surface);
    }

    render_dialog_formatted_text_impl(field_x + 3, field_y + 3, 0, input_buffer,
                                      &dialog->style);

    input = input->next;
  }

  if (redraw != 0) {
    draw_dialog_portrait_footer(dialog);
    restore_dialog_background_impl(dialog);
  }
}

/* 0x201E */
void refresh_dialog_impl(int16_t labels, int16_t erase, int16_t highlight,
                         struct Ovl23DialogState *dialog) {
  struct Ovl23ImageNode *image;
  int16_t bottom;
  int16_t border;
  int16_t image_x;
  int16_t image_y;
  int16_t sprite_width;

  dialog_render_mode = 0;
  if (dialog->image_list == 0) {
    return;
  }

  image = dialog->image_list;
  while (image->next != 0) {
    image = image->next;
  }
  bottom = image->bottom;

  image = dialog->image_list;
  border = ((dialog->flags & 0x10) == 0) ? 3 : 0;
  image_x = border + dialog->x + dialog->text_margin;
  image_y = border + dialog->y;

  if ((dialog->flags & 2) != 0) {
    sprite_width = 16;
  } else {
    sprite_width = image->destination->sprites[image->sprite_group].width;
  }

  if (erase != 0) {
    int16_t span_h = bottom - image->y + 3;
    fill_dialog_background_impl(image_x - 1, image->y + image_y - 1,
                                sprite_width + 2, 0, 0,
                                (uint8_t)dialog->colors[1],
                                (uint8_t)dialog->colors[0], dialog->width,
                                dialog->y, dialog->x, span_h,
                                &ovl23_screen_surface);
  }

  while (image != 0) {
    if ((dialog->flags & 2) != 0) {
      render_unit_tile(image_x, 0, (int16_t)image->sprite_group, 100, 16,
                       image->y + image_y);
    } else {
      ovl23_draw_sprite(image->sprite_group, image_x, &ovl23_screen_surface,
                        image->y + image_y, image->destination);
    }

    if (image == dialog->selected_image && highlight != 0 &&
        (dialog->flags & 0x80) != 0 && dialog->image != 0) {
      int16_t top = image->y + image_y;
      ovl23_draw_rect_outline(image_x - 1, top - 1, image_x + 16, top + 16, 15,
                              &ovl23_screen_surface);
    }

    if (labels != 0 && image->label != 0) {
      int16_t label_x = dialog->border_width + dialog->input_offset +
                        dialog->input_padding + image_x;
      int16_t half_font =
          (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) >>
          1;
      int16_t label_y =
          ((image->bottom - image->y) >> 1) - half_font + image->y + image_y;
      render_dialog_formatted_text_impl(label_x, label_y, 0, image->label,
                                        &dialog->style);
    }

    image = image->next;
  }

  if (erase != 0) {
    draw_dialog_portrait_footer(dialog);
    restore_dialog_background_impl(dialog);
  }
}

/* 0x2278 */
void draw_dialog_frame_impl(struct Ovl23DialogState *dialog, int16_t x,
                            int16_t y, int16_t width, int16_t height) {
  int16_t has_dialog = (dialog != 0) ? 1 : 0;
  int16_t reference_x;
  int16_t reference_y;
  int16_t reference_width;
  int16_t border;
  int16_t inner_x;
  int16_t inner_y;
  int16_t inner_width;
  int16_t inner_height;

  if (has_dialog != 0) {
    reference_x = dialog->x;
    reference_y = dialog->y;
    reference_width = dialog->width;
  } else {
    reference_x = x;
    reference_y = y;
    reference_width = width;
  }

  if (dialog == 0 || (dialog->flags & 0x10) == 0) {
    int16_t right = x + width;
    int16_t bottom = y + height;

    ovl23_draw_rect_outline(x, y, right - 1, bottom - 1, 0,
                            &ovl23_screen_surface);
    ovl23_draw_rect_outline(x + 1, y + 1, right - 2, bottom - 2,
                            dialog_frame_border_color, &ovl23_screen_surface);
    ovl23_draw_vline(x + 2, y + 2, bottom - 3, dialog_frame_light_color,
                     &ovl23_screen_surface);
    ovl23_draw_vline(right - 3, y + 2, bottom - 3, dialog_frame_shadow_color,
                     &ovl23_screen_surface);
    ovl23_draw_hline(x + 2, right - 3, y + 2, dialog_frame_shadow_color,
                     &ovl23_screen_surface);
    ovl23_draw_hline(x + 2, right - 3, bottom - 3, dialog_frame_light_color,
                     &ovl23_screen_surface);
  }

  border = (has_dialog != 0 && (dialog->flags & 0x10) != 0) ? 0 : 3;
  inner_x = x + border;
  inner_y = y + border;
  inner_width = width - (border << 1);
  inner_height = height - (border << 1);

  fill_dialog_background_impl(inner_x, inner_y, inner_width, 0, 0,
                              (uint8_t)dialog_default_colors[1],
                              (uint8_t)dialog_default_colors[0],
                              reference_width, reference_y, reference_x,
                              inner_height, &ovl23_screen_surface);
}

/* 0x248E */
int16_t show_dialog_without_input(struct Ovl23DialogState *dialog) {
  int16_t window_x;
  int16_t window_y;
  int16_t window_width;
  int16_t window_height;

  if (prepare_dialog_layout_impl(dialog) != 0) {
    return 1;
  }

  dialog_render_mode = 0;
  window_x = dialog->x;
  window_y = dialog->y;
  window_width = dialog->width;
  window_height = dialog->height;

  if (dialog_primary_context >= 0) {
    draw_dialog_portrait(dialog);
  }

  draw_dialog_frame_impl(dialog, window_x, window_y, window_width,
                         window_height);
  refresh_dialog_impl(1, 0, 1, dialog);
  dialog_render_mode = 0;
  draw_dialog_text_lines_impl(1, dialog);
  draw_dialog_choices_impl(0, dialog);
  draw_dialog_inputs_impl(0, dialog);

  if (dialog_primary_context < 0) {
    draw_dialog_portrait(dialog);
  }

  draw_dialog_portrait_footer(dialog);
  restore_dialog_background_impl(dialog);
  return 0;
}

/* 0x255E */
void select_dialog_image(struct Ovl23DialogState *dialog,
                         struct Ovl23ImageNode *selected_image) {
  dialog->selected_image = selected_image;
  refresh_dialog_impl(0, 1, 1, dialog);
}

/* ========================================================================= */
/* 44: Main interactive dialog loop                                          */
/* ========================================================================= */

/* 0x2580 */
int16_t run_loaded_dialog_impl(struct Ovl23DialogState *dialog) {
  int16_t redraw = 1;
  int16_t king = (dialog_primary_context > 7) ? 1 : 0;
  int16_t selection_changed = 0;
  int16_t choice_height;
  int16_t running;
  int16_t underlay = 0;
  struct Ovl23Portrait *frames = 0;
  uint32_t start_tick;
  int16_t choice_index;

  dialog_help_requested = 0;
  dialog_special_mode = ((dialog->flags & 0x10) != 0) ? 1 : 0;
  dialog_render_mode = 0;

  close_dialog_text_resource();
  while (keyboard_buffer_has_key() != 0) {
    read_key();
  }

  if ((dialog->flags & 4) != 0) {
    for (choice_index = 0; choice_index < (int16_t)dialog->choice_count;
         ++choice_index) {
      int16_t bit_set =
          (int16_t)(dialog_choice_mask & (uint16_t)(1u << choice_index));
      set_dialog_choice_value(dialog, choice_index + 1, bit_set);
    }
  }

  dialog->result = 0;
  choice_height =
      (int16_t)dialog_effective_font((uint8_t *)dialog->style.font_data) +
      dialog->border_width;

  if (dialog_primary_context >= 0) {
    set_primary_portrait(dialog);
  }
  if (dialog_secondary_context >= 0) {
    set_mission_portrait(dialog);
  }
  if (dialog_tertiary_context >= 0) {
    set_mayor_portrait(dialog);
  }

  load_dialog_portrait_resources_impl(dialog);
  if (dialog->portrait != 0) {
    frames = dialog->portrait->frames;
  }

  if (prepare_dialog_layout_impl(dialog) != 0) {
    goto cleanup_state;
  }

  if (dialog_king_animation != 0) {
    ovl23_blit_rect(&ovl23_saved_surface, &ovl23_screen_surface, 0, 0, 320,
                    200);
  }

  if ((dialog->flags & 8) == 0) {
    underlay = ovl23_save_underlay(-8, 0, &ovl23_screen_surface,
                                   dialog->saved_height, dialog->saved_width,
                                   dialog->saved_y, dialog->saved_x);
  }

  running = 1;
  start_tick = get_timer_count_indirect();
  dialog_refresh_hook();

  if (dialog_palette_pending != 0) {
    uint16_t saved_palette_mode = dialog_palette_mode;
    dialog_palette_mode = 0;
    ovl23_upload_vga_palette(ovl23_vga_palette_area);
    dialog_palette_mode = saved_palette_mode;
  }

  if ((dialog->flags & 0x20) != 0) {
    show_dialog_without_input(dialog);
    goto cleanup_state;
  }

  while (running != 0) {
    int16_t missed = 0;

    select_music_for_state();
    poll_mouse_input_state();

    if (mouse_any_event != 0 && mouse_input_changed != 0) {
      if (mouse_x < dialog->x || mouse_y < dialog->y ||
          mouse_x >= dialog->x + dialog->width ||
          mouse_y >= dialog->y + dialog->height) {
        selection_changed = 1;
        dialog->selected_item = 0;
        select_dialog_image(dialog, 0);
      } else if (dialog->first_item != 0) {
        struct Ovl23ChoiceNode *choice = dialog->first_item;
        int16_t row_y = dialog->text_spacing;
        int16_t hit = 0;

        while (choice != 0 && hit == 0) {
          if (mouse_y >= row_y - 1 && mouse_y < row_y + choice_height - 1 &&
              (choice->flags & 1) == 0) {
            dialog->selected_item = choice;
            hit = 1;
            selection_changed = 1;
          }
          row_y += choice_height;
          choice = choice->next;
        }
        if (hit == 0) {
          missed = 1;
        }
      } else if (dialog->image_list != 0) {
        struct Ovl23ImageNode *image = dialog->image_list;
        int16_t hit = 0;
        int16_t border = ((dialog->flags & 0x10) == 0) ? 3 : 0;

        while (image != 0 && hit == 0) {
          if (mouse_y >= dialog->y + border + image->y &&
              mouse_y < dialog->y + border + image->bottom) {
            hit = 1;
            select_dialog_image(dialog, image);
          }
          image = image->next;
        }
        if (hit == 0) {
          missed = 1;
        }
      }
    }

    if (running != 0 && keyboard_buffer_has_key() != 0) {
      int16_t key = read_key();

      if (dialog->first_input != 0) {
        struct Ovl23InputNode *input = dialog->first_input;

        if (key == 0x08) {
          uint16_t len = crt_far_strlen_and_helpers(input->text);
          if (len != 0) {
            input->text[len - 1] = 0;
          }
          input->flags &= (uint16_t)~0x80u;
          draw_dialog_inputs_impl(1, dialog);
        } else if (key == 0x0D) {
          running = 0;
        } else if (key == 0x1B) {
          dialog->result = -1;
          running = 0;
        } else if (key == 0x13B) {
          if (dialog_active_portrait != 0) {
            running = 0;
            dialog_help_requested = 1;
          }
        } else if (key == 0x153) {
          if ((input->flags & 0x80) != 0) {
            input->text[0] = 0;
            input->flags &= (uint16_t)~0x80u;
            draw_dialog_inputs_impl(1, dialog);
          }
        } else if (key < 0x100 &&
                   (dialog_character_class[(uint8_t)key] & 0x57) != 0) {
          uint8_t ch_buf[2];
          if ((input->flags & 0x80) != 0) {
            input->text[0] = 0;
            input->flags &= (uint16_t)~0x80u;
          }
          ch_buf[0] = (uint8_t)key;
          ch_buf[1] = 0;
          if (crt_far_strlen_and_helpers(input->text) < input->limit) {
            crt_far_strcat(input->text, ch_buf);
          }
          draw_dialog_inputs_impl(1, dialog);
        }
      } else {
        if (key < 0x100 && (dialog_character_class[(uint8_t)key] & 2) != 0) {
          key -= 0x20;
        }

        if (dialog->first_item == 0) {
          if (key == 0x1B) {
            dialog->result = -1;
            running = 0;
          } else if (key == 0x148) {
            dialog->flags |= 0x80;
            if (dialog->image_list != 0) {
              struct Ovl23ImageNode *target;
              if (dialog->selected_image == 0 ||
                  dialog->selected_image == dialog->image_list) {
                target = dialog->image_list;
                while (target->next != 0) {
                  target = target->next;
                }
              } else {
                target = dialog->image_list;
                while (target->next != dialog->selected_image) {
                  target = target->next;
                }
              }
              select_dialog_image(dialog, target);
            }
          } else if (key == 0x150) {
            dialog->flags |= 0x80;
            if (dialog->image_list != 0) {
              struct Ovl23ImageNode *target = dialog->image_list;
              if (dialog->selected_image != 0 &&
                  dialog->selected_image->next != 0) {
                target = dialog->selected_image->next;
              }
              select_dialog_image(dialog, target);
            }
          } else {
            dialog->flags |= 0x80;
            if (dialog->selected_image != 0 && (dialog->flags & 2) != 0) {
              uint16_t unit_index = dialog->selected_image->sprite_group;
              if (ovl23_units[unit_index].order != 0) {
                ovl23_units[unit_index].order = 0;
                select_dialog_image(dialog, dialog->selected_image);
              } else {
                running = 0;
              }
            } else {
              running = 0;
            }
          }
        } else {
          if (key == 0x1B) {
            dialog->result = -1;
            running = 0;
          } else if (key == 0x148) {
            int16_t wraps = 0;
            do {
              if (dialog->selected_item != 0) {
                dialog->selected_item = dialog->selected_item->previous;
              }
              if (dialog->selected_item == 0) {
                dialog->selected_item = dialog->last_choice;
                ++wraps;
              }
            } while ((dialog->selected_item->flags & 1) != 0 && wraps < 2);
            selection_changed = 1;
          } else if (key == 0x150) {
            int16_t wraps = 0;
            do {
              if (dialog->selected_item != 0) {
                dialog->selected_item = dialog->selected_item->next;
              }
              if (dialog->selected_item == 0) {
                dialog->selected_item = dialog->first_item;
                ++wraps;
              }
            } while ((dialog->selected_item->flags & 1) != 0 && wraps < 2);
            selection_changed = 1;
          } else if (key == 0x20 || key == 0x0D || key == 0x13B) {
            if (dialog->selected_item != 0) {
              if ((dialog->flags & 4) != 0) {
                if (key != 0x0D) {
                  dialog->selected_item->value =
                      (dialog->selected_item->value < 1) ? 1 : 0;
                } else {
                  running = 0;
                }
                selection_changed = 1;
              } else {
                if (key != 0x13B || dialog_active_portrait != 0) {
                  dialog->result = dialog->selected_item->identifier;
                  running = 0;
                  if (key == 0x13B) {
                    dialog_help_requested = 1;
                  }
                }
              }
            }
          } else {
            struct Ovl23ChoiceNode *choice = dialog->first_item;
            int16_t hit = 0;
            while (choice != 0 && hit == 0) {
              if (choice->accelerator == key) {
                hit = 1;
              } else {
                choice = choice->next;
              }
            }
            if (hit != 0) {
              dialog->selected_item = choice;
              selection_changed = 1;
              if ((dialog->flags & 4) == 0) {
                running = 0;
              } else {
                choice->value = (choice->value < 1) ? 1 : 0;
              }
            }
          }
        }
      }
    }

    if (dialog_king_animation != 0 && frames != 0) {
      uint32_t now = get_timer_count_indirect();
      if ((int32_t)now >= (int32_t)dialog_king_deadline) {
        if (dialog_king_frame < frames->resource->frame_count) {
          ++dialog_king_frame;
          ovl23_blit_rect(&ovl23_screen_surface, &ovl23_saved_surface, 0, 0,
                          320, 200);
          redraw = 1;
          dialog_king_deadline = get_timer_count_indirect() + 10u;
        }
      }
    }

    if (redraw != 0) {
      show_dialog_without_input(dialog);
    } else if (selection_changed != 0) {
      draw_dialog_choices_impl(1, dialog);
    }
    redraw = 0;
    selection_changed = 0;

    if (mouse_click_event != 0 && missed == 0) {
      if (dialog->first_item != 0) {
        if (dialog->selected_item != 0) {
          if ((dialog->flags & 4) != 0) {
            dialog->selected_item->value =
                (dialog->selected_item->value < 1) ? 1 : 0;
            selection_changed = 1;
          } else {
            running = 0;
          }
        } else if ((dialog->flags & 1) != 0) {
          running = 0;
        }
      } else if (dialog->image_list != 0 && dialog->selected_image != 0 &&
                 (dialog->flags & 2) != 0 &&
                 ovl23_units[dialog->selected_image->sprite_group].order != 0) {
        ovl23_units[dialog->selected_image->sprite_group].order = 0;
        select_dialog_image(dialog, dialog->selected_image);
      } else {
        running = 0;
      }
    }

    if (mouse_click_event != 0 && running == 0 && dialog_active_portrait != 0 &&
        mouse_button_selector != 0) {
      dialog_help_requested = 1;
    }

    wait_for_mouse_release(
        (uint16_t)((running != 0 && mouse_previous_buttons != 0) ? 1 : 0));

    if (dialog_timed_exit != 0) {
      uint32_t now = get_timer_count_indirect();
      if ((int32_t)now >= (int32_t)(start_tick + 120u)) {
        running = 0;
      }
    }
  }

  if (dialog->first_input != 0) {
    crt_far_strcpy(dialog_numeric_default_text, dialog->first_input->text);
  } else if (dialog->result == 0) {
    if (dialog->selected_item != 0) {
      dialog->result = dialog->selected_item->identifier;
    } else if (dialog->selected_image != 0) {
      dialog->result = (int16_t)dialog->selected_image->flags;
    }
  }

  if ((dialog->flags & 8) == 0) {
    ovl23_restore_underlay(underlay, -1, &ovl23_screen_surface,
                           dialog->saved_height, dialog->saved_width,
                           dialog->saved_y, dialog->saved_x);
  }

  if (dialog->portrait != 0) {
    if (dialog_buffer_mode != 1) {
      ovl23_free_block(dialog->portrait->resource);
    }
    if (king != 0 && dialog_buffer_mode == 0) {
      ovl23_free_block(dialog->portrait->frames->resource);
    }
  }

  restore_dialog_background_impl(dialog);

cleanup_state:
  dialog_primary_context = -1;
  dialog_secondary_context = -1;
  dialog_tertiary_context = -1;
  dialog_special_mode = 0;
  dialog_active_portrait = 0;

  if ((dialog->flags & 4) != 0) {
    dialog_choice_mask = 0;
    for (choice_index = 0; choice_index < (int16_t)dialog->choice_count;
         ++choice_index) {
      if (get_dialog_choice_value(dialog, choice_index + 1) != 0) {
        dialog_choice_mask |= (uint16_t)(1u << choice_index);
      }
    }
  }

  dialog_refresh_hook();
  if (dialog_buffer_mode != 0) {
    dialog_audio_cleanup();
  }
  return dialog->result;
}

/* ========================================================================= */
/* 45..64: Source setup, placeholders, template loading, wrappers & theme    */
/* ========================================================================= */

/* 0x3084 */
void set_dialog_source(void *source, uint16_t kind) {
  dialog_source = source;
  dialog_source_kind = kind;
}

/* 0x309C */
void expand_dialog_placeholders(uint8_t *text, uint8_t *output) {
  uint8_t number_buffer[40];
  uint8_t *token;

  output[0] = 0;

  do {
    token = crt_file_error_check(text, '%');
    if (token != 0) {
      *token = 0;
    }
    if (text[0] != 0) {
      crt_strcat(output, text);
    }
    if (token == 0) {
      break;
    }

    ++token;
    text = token;

    if (crt_strnicmp(text, dialog_placeholder_string, 6) == 0) {
      int16_t value_index = parse_dialog_integer(text + 6);
      crt_strcat(output, dialog_string_slots[value_index].text);
      text += 7;
    } else if (crt_strncmp(token, dialog_placeholder_number, 6) == 0) {
      int16_t value_index = parse_dialog_integer(token + 6);
      uint32_t val = dialog_number_values[value_index];
      crt_format_long_words_into_buffer((uint16_t)(val & 0xFFFFu),
                                        (uint16_t)(val >> 16), number_buffer,
                                        10);
      crt_strcat(output, number_buffer);
      text += 7;
    } else if (crt_strncmp(token, dialog_placeholder_hex, 3) == 0) {
      int16_t value_index = parse_dialog_integer(token + 3);
      uint32_t val = dialog_number_values[value_index];
      uint16_t padding_count = 0;
      uint16_t len;

      crt_format_long_words_into_buffer((uint16_t)(val & 0xFFFFu),
                                        (uint16_t)(val >> 16), number_buffer,
                                        16);
      len = crt_near_string_length(number_buffer);
      while ((uint16_t)(4u - len) > padding_count) {
        crt_strcat(output, dialog_hex_padding);
        ++padding_count;
      }
      crt_strcat(output, number_buffer);
      text += 4;
    } else if (crt_strncmp(token, dialog_placeholder_country, 7) == 0) {
      number_buffer[0] = 0;
      append_unit_type_string((uint16_t)display_lookup_primary_index, 0,
                              number_buffer);
      crt_far_strcat(output, number_buffer);
      text += 7;
    } else if (crt_strncmp(token, dialog_placeholder_year, 4) == 0) {
      crt_format_word_into_buffer(ovl23_game_year, number_buffer, 10);
      crt_far_strcat(output, number_buffer);
      text += 4;
    } else if (*token == '%') {
      crt_far_strcat(output, dialog_literal_percent);
      ++text;
    }
  } while (token != 0);
}

/* 0x32A4 */
struct Ovl23DialogState *load_dialog_by_key_impl(uint8_t *file,
                                                 uint16_t variant,
                                                 uint8_t *section) {
  int16_t mode = 1;
  int16_t choice_index = 1;
  int16_t disable_choices = 0;
  struct Ovl23DialogState *dialog = 0;
  uint8_t expanded_text[256];
  uint8_t initial_text[80];

  crt_strcpy(dialog_text_filename, file);
  if (seek_dialog_record(section, file) != 0) {
    goto done;
  }

  dialog = create_dialog_impl(dialog_source_kind, dialog_source);
  if (dialog == 0) {
    goto done;
  }

  if (dialog_key_override_active != 0 && dialog_key_override_value != 0) {
    crt_strcpy(initial_text, dialog_key_override_value);
  }

  while (mode < 3) {
    uint8_t *line = read_dialog_line();
    if (crt_near_string_length(line) == 0) {
      ++mode;
      continue;
    }

    if (line[0] == '@') {
      uint8_t *directive;
      crt_strupr(line);
      directive = line + 1;

      if (crt_strcmp(directive, dialog_directive_choices_a) == 0 ||
          crt_strcmp(directive, dialog_directive_choices_b) == 0) {
        mode = 2;
      } else if (crt_strcmp(directive, dialog_directive_text) == 0) {
        mode = 1;
      } else if (crt_strcmp(directive, dialog_directive_surface) == 0) {
        dialog->style.font_data = ovl23_small_font_surface;
      } else if (crt_strncmp(directive, dialog_directive_y, 1) == 0) {
        while (*directive != 0 &&
               (dialog_character_class[*directive] & 4) == 0) {
          ++directive;
        }
        dialog->origin_y = parse_dialog_integer(directive);
      } else if (crt_strncmp(directive, dialog_directive_x, 1) == 0) {
        while (*directive != 0 &&
               (dialog_character_class[*directive] & 4) == 0) {
          ++directive;
        }
        dialog->origin_x = parse_dialog_integer(directive);
      } else if (crt_strncmp(directive, dialog_directive_layout, 5) == 0) {
        while (*directive != 0 &&
               (dialog_character_class[*directive] & 4) == 0) {
          ++directive;
        }
        set_dialog_layout_value(dialog,
                                (uint16_t)parse_dialog_integer(directive));
      } else if (crt_strnicmp(directive, dialog_directive_limit, 6) == 0) {
        while (*directive != 0 &&
               (dialog_character_class[*directive] & 4) == 0) {
          ++directive;
        }
        if (dialog_key_override_extra == 0) {
          dialog_key_override_extra = (uint16_t)parse_dialog_integer(directive);
        }
      } else if (crt_strncmp(directive, dialog_directive_disable_choices, 7) ==
                 0) {
        disable_choices = 1;
        dialog->flags |= 5;
      } else if (crt_strncmp(directive, dialog_directive_default, 7) == 0) {
        if (dialog_key_override_active != 0) {
          while (*directive != 0 && *directive != '=') {
            ++directive;
          }
          if (dialog_key_override_value == 0) {
            if (*directive != 0) {
              ++directive;
            }
            crt_strcpy(initial_text, directive);
          }
        } else {
          while (*directive != 0 &&
                 (dialog_character_class[*directive] & 4) == 0) {
            ++directive;
          }
          if (variant == 0) {
            variant = (uint16_t)parse_dialog_integer(directive);
          }
        }
      } else {
        mode = 3;
      }
    } else if (mode == 1) {
      expand_dialog_placeholders(line, expanded_text);
      append_dialog_text_impl(dialog, expanded_text);
    } else if (mode == 2) {
      if (dialog_key_override_active != 0) {
        if (dialog_key_override_extra == 0) {
          dialog_key_override_extra = 5;
        }
        expand_dialog_placeholders(line, expanded_text);
        append_dialog_input_impl(dialog, expanded_text, initial_text,
                                 dialog_key_override_extra);
      } else {
        struct Ovl23ChoiceNode *choice;
        expand_dialog_placeholders(line, expanded_text);
        choice = append_dialog_choice_impl(dialog, expanded_text, choice_index);
        if (disable_choices != 0) {
          choice->value = 0;
        }
        if (choice_index == (int16_t)variant) {
          dialog->selected_item = choice;
        }
        ++choice_index;
      }
    }
  }

done:
  if (dialog == 0) {
    dialog_secondary_context = -1;
    dialog_primary_context = -1;
    dialog_tertiary_context = -1;
    dialog_active_portrait = 0;
  }
  return dialog;
}

/* 0x36CA */
int16_t run_dialog_by_key_impl(uint8_t *file, uint16_t variant,
                               uint8_t *section) {
  int16_t result = 0;
  struct Ovl23DialogState *dialog =
      load_dialog_by_key_impl(file, variant, section);
  if (dialog != 0) {
    result = run_loaded_dialog_impl(dialog);
    ovl23_free_block(dialog);
  }
  return result;
}

/* 0x36FC */
void clear_dialog_choice_mask(void) { dialog_choice_mask = 0; }

/* 0x3704 */
void set_dialog_choice_mask_bit(uint16_t choice, int16_t enabled) {
  uint16_t mask = (uint16_t)(1u << (uint8_t)(choice - 1u));
  if (enabled != 0) {
    dialog_choice_mask |= mask;
  } else {
    dialog_choice_mask &= (uint16_t)~mask;
  }
}

/* 0x372E */
uint16_t get_dialog_choice_mask_bit(uint16_t choice) {
  return (uint16_t)(dialog_choice_mask & (uint16_t)(1u << (uint8_t)(choice - 1u)));
}

/* 0x3744 */
int16_t run_game_dialog(uint8_t *text_offset) {
  return run_dialog_by_key_impl(text_offset, 0, dialog_game_section);
}

/* 0x3752 */
int16_t run_game_dialog_variant(uint8_t *file, uint16_t variant) {
  return run_dialog_by_key_impl(file, variant, dialog_game_section);
}

/* 0x3760 */
int16_t run_dialog_with_primary_context(uint8_t *text_offset, int16_t context) {
  dialog_primary_context = context;
  return run_dialog_by_key_impl(text_offset, 0, dialog_game_section);
}

/* 0x3778 */
int16_t run_primary_dialog_variant(uint8_t *file, uint16_t variant,
                                   int16_t context) {
  dialog_primary_context = context;
  return run_dialog_by_key_impl(file, variant, dialog_game_section);
}

/* 0x378A */
int16_t run_king_dialog(uint8_t *text_offset) {
  dialog_primary_context = 8;
  return run_dialog_by_key_impl(text_offset, 0, dialog_game_section);
}

/* 0x37A2 */
int16_t run_dialog_with_secondary_context(uint8_t *text_offset,
                                          int16_t context) {
  dialog_secondary_context = context;
  return run_dialog_by_key_impl(text_offset, 0, dialog_game_section);
}

/* 0x37BA */
int16_t run_secondary_dialog_variant(uint8_t *file, uint16_t variant,
                                     int16_t context) {
  dialog_secondary_context = context;
  return run_dialog_by_key_impl(file, variant, dialog_game_section);
}

/* 0x37CC */
int16_t run_dialog_with_tertiary_context(uint8_t *text_offset,
                                         int16_t context) {
  dialog_tertiary_context = context;
  return run_dialog_by_key_impl(text_offset, 0, dialog_game_section);
}

/* 0x37E4 */
int16_t run_tertiary_dialog_variant(uint8_t *file, uint16_t variant,
                                    int16_t context) {
  dialog_tertiary_context = context;
  return run_dialog_by_key_impl(file, variant, dialog_game_section);
}

/* 0x37F6 */
void enable_dialog_display_flags(void) { dialog_display_flags |= 0x18u; }

/* 0x37FC */
int16_t run_dialog_with_override_impl(uint8_t *file, uint8_t *value,
                                      uint8_t *section, uint16_t extra) {
  int16_t result = 0;
  struct Ovl23DialogState *dialog;

  dialog_key_override_active = 1;
  dialog_key_override_extra = extra;
  dialog_key_override_value = value;

  dialog = load_dialog_by_key_impl(file, 0, section);
  if (dialog != 0) {
    result = run_loaded_dialog_impl(dialog);
    ovl23_free_block(dialog);
  }

  dialog_key_override_active = 0;
  return result;
}

/* 0x3848 */
int16_t run_numeric_dialog(uint8_t *file, int16_t initial, uint8_t *section) {
  uint8_t number_buffer[20];
  int16_t result;

  crt_format_word_into_buffer(initial, number_buffer, 10);
  result = run_dialog_with_override_impl(file, number_buffer, section, 5);
  dialog_numeric_widget = parse_dialog_integer(dialog_numeric_default_text);
  return result;
}

/* 0x388A */
void load_dialog_theme_colors(void) {
  uint8_t sample_pixel = 0;
  struct Ovl23SampleSurface surface;
  struct Ovl23PortraitResource *resource;

  surface.height = 1;
  surface.width = 1;
  surface.pixels = &sample_pixel;

  resource = ovl23_load_portrait(0, dialog_color_resource_name);
  if (resource == 0) {
    return;
  }

  ovl23_sample_theme_color(1, 0, &surface, 0, resource);
  dialog_default_colors[0] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(2, 0, &surface, 0, resource);
  dialog_default_colors[1] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(3, 0, &surface, 0, resource);
  dialog_default_colors[2] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(4, 0, &surface, 0, resource);
  dialog_default_colors[3] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(5, 0, &surface, 0, resource);
  dialog_default_font_geometry[0] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(6, 0, &surface, 0, resource);
  dialog_default_font_geometry[2] = (uint16_t)sample_pixel;

  ovl23_sample_theme_color(7, 0, &surface, 0, resource);
  dialog_default_font_geometry[1] = (uint16_t)sample_pixel;

  ovl23_upload_vga_palette(ovl23_vga_palette_area);
  ovl23_free_block(resource);
}
