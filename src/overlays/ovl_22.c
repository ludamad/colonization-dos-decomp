/* Portable C89/C99 source for VROOMM overlay 22 (Colonizopedia & woodcut viewer).
 * Lifted faithfully from src/overlays/ovl_22.casm (all 25 functions). */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* =========================================================================
 * Module-private structures
 * ========================================================================= */

struct Ovl22CargoName {
  uint16_t name_id;
};

struct Ovl22UnitTypeRecord {
  uint16_t name_id;
  uint8_t reserved_02[2];
  uint8_t move_budget;
  uint8_t defense;
  uint8_t attack;
  uint8_t cargo_capacity;
  uint8_t reserved_08[6];
};

struct Ovl22TerrainRecord {
  uint16_t name_id;
  uint8_t movement;
  uint8_t defense_quarters;
  uint8_t reserved_04[3];
  uint8_t yield[9];
};

struct Ovl22ProfessionRecord {
  uint16_t name_id;
  uint16_t expert_name_id;
  uint8_t reserved_04[4];
};

struct Ovl22BuildingRecord {
  uint16_t name_id;
  uint8_t reserved_02;
  int8_t prerequisite;
  int8_t successor;
  uint8_t reserved_05[7];
};

struct Ovl22FatherRecord {
  uint16_t name_id;
  uint8_t reserved_02[4];
};

struct Ovl22SpriteEntry {
  uint8_t *pixels;
  int16_t x_anchor;
  int16_t y_anchor;
  int16_t width;
  int16_t height;
};

struct Ovl22SpriteSheet {
  uint8_t header[0x42];
  struct Ovl22SpriteEntry entries[1];
};

struct Ovl22DisplayBuffer {
  uint16_t rows;
  uint16_t stride;
  uint8_t *pixels;
};

/* =========================================================================
 * External DS symbols (typed, zero raw address casts)
 * ========================================================================= */

extern uint8_t *ovl22_tile_graphics;                          /* DS:0x016C */
extern struct Ovl22SpriteSheet *ovl22_terrain_sprites;        /* DS:0x0174 */
extern int16_t ovl22_terrain_bonus_index[29];                 /* DS:0x0192 */
extern uint16_t ovl22_woodcut_display_flag;                   /* DS:0x0372 */
extern int16_t ovl22_mouse_x;                                 /* DS:0x07E8 */
extern int16_t ovl22_mouse_y;                                 /* DS:0x07EA */
extern uint16_t ovl22_mouse_clicked;                          /* DS:0x07F4 */
extern uint16_t ovl22_mouse_active;                           /* DS:0x07F6 */

extern uint8_t ovl22_fg;                                      /* DS:0x0830 */
extern uint8_t ovl22_selected_fg;                             /* DS:0x0831 */
extern uint8_t ovl22_selection_bg;                            /* DS:0x0835 */
extern uint8_t ovl22_border_inner;                            /* DS:0x0837 */
extern uint8_t ovl22_border_outer;                            /* DS:0x0839 */
extern struct Ovl22SpriteSheet *ovl22_icons;                  /* DS:0x083E */
extern struct Ovl22SpriteSheet *ovl22_building_sprites;       /* DS:0x0842 */
extern int16_t ovl22_misc_count;                              /* DS:0x0846 */
extern uint8_t *ovl22_font;                                   /* DS:0x089E */

extern uint16_t *ovl22_string_ids;                            /* DS:0x1EA6 */
extern uint8_t *ovl22_entry_kinds;                            /* DS:0x1EAA */
extern uint8_t *ovl22_entry_subtypes;                         /* DS:0x1EAE */
extern uint8_t ovl22_section_name[6];                         /* DS:0x1EB2 */
extern uint8_t ovl22_file_name[6];                            /* DS:0x1EB8 */
extern uint8_t ovl22_topic_name[6];                           /* DS:0x1EBE */
extern uint8_t ovl22_wood_panel_name[9];                      /* DS:0x1EC4 */
extern uint8_t ovl22_cargo_prefix[6];                         /* DS:0x1ECD */
extern uint8_t ovl22_unit_prefix[5];                          /* DS:0x1ED3 */
extern uint8_t ovl22_terrain_separator[2];                    /* DS:0x1ED8 */
extern uint8_t ovl22_bonus_separator[2];                      /* DS:0x1EDA */
extern uint8_t ovl22_terrain_prefix[8];                       /* DS:0x1EDC */
extern uint8_t ovl22_terrain_pattern[9];                      /* DS:0x1EE4 */
extern uint8_t ovl22_profession_prefix[4];                    /* DS:0x1EED */
extern uint8_t ovl22_building_prefix[9];                      /* DS:0x1EF1 */
extern uint8_t ovl22_father_prefix[7];                        /* DS:0x1EFA */
extern uint8_t ovl22_misc_prefix[5];                          /* DS:0x1F01 */
extern uint8_t ovl22_woodcut_file_prefix[6];                  /* DS:0x1F06 */
extern uint8_t ovl22_woodcut_extension[3];                    /* DS:0x1F0C */
extern uint8_t ovl22_woodcut_font_name[8];                    /* DS:0x1F0F */
extern uint8_t ovl22_woodcut_frame_name[9];                   /* DS:0x1F17 */
extern uint8_t ovl22_woodcut_nameplate_name[9];               /* DS:0x1F20 */
extern uint8_t ovl22_woodcut_text_section[8];                 /* DS:0x1F29 */
extern uint8_t ovl22_woodcut_text_file[8];                    /* DS:0x1F31 */
extern uint8_t ovl22_woodcut_title_separator[];               /* DS:0x1F39 */

extern uint8_t ovl22_draw_flags;                              /* DS:0x1F56 */
extern int16_t ovl22_description_y;                           /* DS:0x1F5A */
extern uint8_t *ovl22_text_font;                              /* DS:0x1F9E */
extern uint8_t *ovl22_woodcut_palette_dest;                   /* DS:0x23F2 */
extern uint8_t *ovl22_article_font;                           /* DS:0x268A */

extern struct Ovl22DisplayBuffer ovl22_screen;                /* DS:0x2DA8 */
extern uint16_t ovl22_extra_kind_label;                       /* DS:0x2DB0 */
extern uint16_t ovl22_yield_suffix_label;                     /* DS:0x2DC2 */
extern uint16_t ovl22_land_yield_label;                       /* DS:0x2DF8 */
extern uint16_t ovl22_unit_stat3_label;                       /* DS:0x2E3C */
extern uint16_t ovl22_unit_status_label;                      /* DS:0x2E8E */
extern uint16_t ovl22_title_id;                               /* DS:0x2E92 */
extern uint16_t ovl22_next_page_id;                           /* DS:0x2E94 */
extern uint16_t ovl22_exit_id;                                /* DS:0x2E96 */
extern uint16_t ovl22_unknown_cargo_label;                    /* DS:0x2F1C */
extern uint16_t ovl22_expert_label;                           /* DS:0x2F1E */
extern uint16_t ovl22_unit_stat_label;                        /* DS:0x2F20 */
extern uint16_t ovl22_unit_stat2_label;                       /* DS:0x2F22 */
extern uint16_t ovl22_unit_stat5_label;                       /* DS:0x2F24 */
extern uint16_t ovl22_unit_stat4_label;                       /* DS:0x2F26 */
extern uint16_t ovl22_base_yield_label;                       /* DS:0x2F28 */
extern uint16_t ovl22_yield_detail_label;                     /* DS:0x2F2A */
extern uint16_t ovl22_sea_yield_label;                        /* DS:0x2F2C */
extern uint16_t ovl22_movement_label;                         /* DS:0x2F2E */
extern uint16_t ovl22_defense_label;                          /* DS:0x2F30 */
extern uint16_t ovl22_prerequisite_label;                     /* DS:0x2F32 */
extern uint16_t ovl22_special_bonus_name;                     /* DS:0x2F4A */
extern uint16_t ovl22_unit_status_detail;                     /* DS:0x2F4C */

extern struct Ovl22TerrainRecord ovl22_terrain_records[29];   /* DS:0x2F74 */
extern struct Ovl22UnitTypeRecord ovl22_unit_type_records[23];/* DS:0x5230 */
extern uint8_t ovl22_woodcut_option_byte;                     /* DS:0x5383 */
extern int16_t ovl22_woodcut_year;                            /* DS:0x538A */
extern int16_t ovl22_preview_context;                         /* DS:0x5398 */
extern int16_t ovl22_unit_count;                              /* DS:0x539C */

extern uint8_t ovl22_loaded_text[256];                        /* DS:0x833C */
extern struct Ovl22DisplayBuffer ovl22_back_buffer;           /* DS:0x839E */
extern struct Ovl22ProfessionRecord ovl22_profession_records[28]; /* DS:0x8EA2 */
extern struct Ovl22BuildingRecord ovl22_building_records[42]; /* DS:0x8F82 */
extern uint16_t ovl22_bonus_name_ids[16];                     /* DS:0x930C */
extern uint16_t ovl22_misc_name_ids[];                        /* DS:0x935C */
extern struct Ovl22FatherRecord ovl22_father_records[25];     /* DS:0x9652 */
extern struct Ovl22CargoName ovl22_cargo_names[19];           /* DS:0x97C0 */

extern int16_t ovl22_entry_count;                             /* DS:0xA5AA */
extern int16_t ovl22_first_column;                            /* DS:0xA5AC */

/* =========================================================================
 * External resident / cross-overlay helpers (clean portable prototypes)
 * ========================================================================= */

extern void *ovl22_allocate_far_storage(int32_t byte_count);                       /* 181F:029A */
extern void ovl22_free_far_storage(void *block);                                   /* 191F:01A8 */
extern uint8_t *ovl22_find_string(uint16_t string_id);                             /* 181F:0022 */
extern int16_t ovl22_far_stricmp(const uint8_t *a, const uint8_t *b);              /* 0D1D:103E */
extern void ovl22_copy_far_string(uint8_t *dst, const uint8_t *src);               /* 0D1D:117E */
extern void ovl22_itoa(int16_t value, uint8_t *buffer, int16_t radix);             /* 0D1D:08FA */

extern void ovl22_fill_rect_solid(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, struct Ovl22DisplayBuffer *surface); /* 181F:00BA */
extern void ovl22_draw_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, struct Ovl22DisplayBuffer *surface); /* 181F:00CE */
extern void ovl22_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top); /* 181F:00E2 */
extern int16_t ovl22_keyboard_has_key(void);                                       /* 181F:00F6 */
extern void ovl22_draw_centered(const uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t color); /* 181F:0100 */
extern void ovl22_append_percent(uint8_t *buffer);                                 /* 181F:010A */
extern void ovl22_append_lparen(uint8_t *buffer);                                  /* 181F:011E */
extern void ovl22_append_rparen(uint8_t *buffer);                                  /* 181F:0128 */
extern int16_t ovl22_draw_text(const uint8_t *text, int16_t x, int16_t y, int16_t color); /* 181F:013C */
extern void ovl22_append_plus(uint8_t *buffer);                                    /* 181F:0146 */
extern void ovl22_draw_right_aligned(const uint8_t *text, int16_t x, int16_t y, int16_t color); /* 181F:0150 */
extern void ovl22_append_minus(uint8_t *buffer);                                   /* 181F:015A */
extern void ovl22_append_times(uint8_t *buffer);                                   /* 181F:0164 */
extern void ovl22_append_fmt(uint8_t *buffer, uint16_t format_id);                 /* 181F:016E */
extern void ovl22_append_space(uint8_t *buffer);                                   /* 181F:0178 */
extern void ovl22_append_colon(uint8_t *buffer);                                   /* 181F:01BE */
extern void ovl22_set_font_colors(int16_t bg, int16_t fg1, int16_t fg2, int16_t fg3); /* 181F:01F0 */
extern void ovl22_render_font_string(struct Ovl22DisplayBuffer *surface, int16_t x, int16_t y, int16_t flag, const uint8_t *text, uint8_t *font); /* 181F:01FA */
extern int16_t ovl22_calc_string_width(int16_t flag, const uint8_t *text, uint8_t *font); /* 181F:0204 */
extern void ovl22_draw_sprite_clipped(int16_t sprite_index, struct Ovl22DisplayBuffer *surface, int16_t x_pos, int16_t y_pos, struct Ovl22SpriteSheet *sheet); /* 181F:0254 */
extern void ovl22_copy_tile_16x16(uint8_t *graphics, int16_t tile_id, struct Ovl22DisplayBuffer *surface, int16_t x, int16_t y); /* 181F:025E */
extern void ovl22_render_unit_tile(int16_t unit, int16_t flag, int16_t x, int16_t scale, int16_t mode, int16_t y); /* 181F:02BC */
extern int16_t ovl22_wait_for_input_event(void);                                   /* 181F:03C0 */
extern int16_t ovl22_check_rect_contains_07E8(int16_t x, int16_t y, int16_t width, int16_t height); /* 181F:03CA */
extern int16_t ovl22_read_key(void);                                               /* 181F:03E0 */
extern void ovl22_copy_screen_to_vga(int16_t mode);                                /* 181F:03EA */
extern void ovl22_upload_vga_palette(const uint8_t *palette);                      /* 181F:03F4 */
extern void ovl22_restore_default_vga_palette(void);                               /* 181F:03F4 with 0xA000:0xFC00 */
extern void ovl22_read_article(uint8_t *file, uint8_t *section, uint16_t key);     /* 181F:0422 */
extern void ovl22_blit_buffers(int16_t x, int16_t y, int16_t width, int16_t height, struct Ovl22DisplayBuffer *dst, struct Ovl22DisplayBuffer *src); /* 181F:0444 */
extern void ovl22_wait_for_mouse_release(int16_t mode, int16_t flag);              /* 181F:045C */
extern void ovl22_set_music_driver(void);                                          /* 181F:047A */
extern void ovl22_fill_rect(uint8_t color, struct Ovl22DisplayBuffer *surface);    /* 181F:0484 */
extern void ovl22_delete_unit_from_array(int16_t unit_index);                      /* 181F:0808 */
extern void ovl22_display_topic(uint8_t *topic, uint8_t *article_key);             /* 181F:0998 */
extern int16_t ovl22_get_terrain_production_bonus(int16_t resource_type, int16_t occupation); /* 181F:0A6A */
extern int16_t ovl22_get_byte_02CA(int16_t building_index);                        /* 181F:0ACE */
extern int16_t ovl22_get_building_type(int16_t profession_index);                  /* 181F:0B00 */
extern int16_t ovl22_get_colony_owner_status(int16_t unit_index);                  /* 181F:0B78 */
extern int16_t ovl22_check_file_exists(uint8_t *filename);                         /* 181F:0E90 */
extern void ovl22_format_number_to_buf(int16_t value, int16_t digits, uint8_t *buffer); /* 181F:0E9A */

extern int16_t ovl22_load_wood_panel(uint8_t *panel_name, struct Ovl22DisplayBuffer *surface, int16_t flags); /* 191F:087A */
extern uint8_t *ovl22_read_woodcut_line(void);                                     /* 191F:091C */
extern void ovl22_open_woodcut_text(uint8_t *file, uint8_t *section);              /* 191F:0928 */
extern void ovl22_end_woodcut_assets(void);                                        /* 191F:0AAC */
extern void ovl22_close_woodcut_text(void);                                        /* 191F:0FB8 */
extern struct Ovl22SpriteSheet *ovl22_load_woodcut_sprite(uint8_t *name, int16_t flags); /* 191F:0FD0 */
extern void ovl22_begin_woodcut_assets(void);                                      /* 191F:0FDE */

extern int16_t ovl22_create_preview_unit(int16_t unit_type, int16_t x, int16_t y, int16_t context); /* 1A1F:01CA */
extern void ovl22_fade_palette(int16_t mode, uint8_t *palette);                    /* 1A1F:0A6A */
extern void ovl22_save_palette(uint8_t *palette);                                  /* 1A1F:0A78 */
extern uint8_t *ovl22_load_woodcut_font(uint8_t *name);                            /* 1A1F:0A86 */
extern void ovl22_append_file_extension(uint8_t *ext, uint8_t *buffer);            /* 1A1F:0A94 */

/* =========================================================================
 * Forward declarations for intra-module functions
 * ========================================================================= */

void pedia_release_lists(void);
int16_t pedia_allocate_lists(void);
void pedia_append_entry(int16_t name_id, int16_t kind, int16_t subtype);
void pedia_swap_entries(int16_t left_index, int16_t right_index);
void pedia_sort_entries(void);
void pedia_entry_coordinates(int16_t entry_index, int16_t *out_x, int16_t *out_y);
int16_t pedia_hit_test(void);
void pedia_format_entry(int16_t entry_index, uint8_t *destination);
void pedia_append_article_text(uint8_t *destination, uint16_t key);
void pedia_show_article(uint8_t *article_key);
void pedia_draw_background(void);
void pedia_draw_cargo_pair(int16_t cargo_id, int16_t related_cargo, int16_t draw_y);
void pedia_show_cargo(int16_t cargo_id);
void pedia_show_unit(int16_t unit_type);
void pedia_show_terrain(int16_t terrain_type);
void pedia_show_profession(int16_t profession_id);
void pedia_show_building(int16_t building_id);
void pedia_show_father(int16_t father_id);
void pedia_show_misc(int16_t entry_id);
void pedia_draw_list_page(int16_t selected, int16_t present);
void pedia_dispatch_category(int16_t category);
void pedia_browse(int16_t category);
void pedia_clear_woodcut(void);
void pedia_position_woodcut(struct Ovl22SpriteSheet *woodcut);
int16_t pedia_show_woodcut(int16_t woodcut_id);

/* =========================================================================
 * Functions (in original module order)
 * ========================================================================= */

/* ovl_22 +0x0000 */
void pedia_release_lists(void) {
  if (ovl22_entry_subtypes != 0) {
    ovl22_free_far_storage(ovl22_entry_subtypes);
  }
  if (ovl22_entry_kinds != 0) {
    ovl22_free_far_storage(ovl22_entry_kinds);
  }
  if (ovl22_string_ids != 0) {
    ovl22_free_far_storage(ovl22_string_ids);
  }
  ovl22_string_ids = 0;
  ovl22_entry_kinds = 0;
  ovl22_entry_subtypes = 0;
}

/* ovl_22 +0x0058 */
int16_t pedia_allocate_lists(void) {
  int16_t failed = 1;

  ovl22_string_ids = (uint16_t *)ovl22_allocate_far_storage(432);
  if (ovl22_string_ids != 0) {
    ovl22_entry_kinds = (uint8_t *)ovl22_allocate_far_storage(216);
    if (ovl22_entry_kinds != 0) {
      ovl22_entry_subtypes = (uint8_t *)ovl22_allocate_far_storage(216);
      if (ovl22_entry_subtypes != 0) {
        ovl22_entry_count = 0;
        failed = 0;
      }
    }
  }

  if (failed != 0) {
    pedia_release_lists();
  }
  return failed;
}

/* ovl_22 +0x00C0 */
void pedia_append_entry(int16_t name_id, int16_t kind, int16_t subtype) {
  if (ovl22_entry_count >= 216) {
    return;
  }
  ovl22_string_ids[ovl22_entry_count] = (uint16_t)name_id;
  ovl22_entry_kinds[ovl22_entry_count] = (uint8_t)kind;
  ovl22_entry_subtypes[ovl22_entry_count] = (uint8_t)subtype;
  ++ovl22_entry_count;
}

/* ovl_22 +0x00FC */
void pedia_swap_entries(int16_t left_index, int16_t right_index) {
  uint16_t saved_string_id = ovl22_string_ids[left_index];
  uint8_t saved_kind = ovl22_entry_kinds[left_index];
  uint8_t saved_subtype = ovl22_entry_subtypes[left_index];

  ovl22_string_ids[left_index] = ovl22_string_ids[right_index];
  ovl22_entry_kinds[left_index] = ovl22_entry_kinds[right_index];
  ovl22_entry_subtypes[left_index] = ovl22_entry_subtypes[right_index];

  ovl22_string_ids[right_index] = saved_string_id;
  ovl22_entry_kinds[right_index] = saved_kind;
  ovl22_entry_subtypes[right_index] = saved_subtype;
}

/* ovl_22 +0x0178 */
void pedia_sort_entries(void) {
  int16_t start_index = 0;
  int16_t swapped;

  do {
    int16_t i;
    swapped = 0;
    for (i = start_index; !swapped && i < (int16_t)(ovl22_entry_count - 1); ++i) {
      uint8_t *next_str = ovl22_find_string(ovl22_string_ids[i + 1]);
      uint8_t *curr_str = ovl22_find_string(ovl22_string_ids[i]);
      if (ovl22_far_stricmp(curr_str, next_str) > 0) {
        uint16_t tmp_id;
        uint8_t tmp_kind;
        uint8_t tmp_sub;

        swapped = 1;
        start_index = (i > 0) ? (int16_t)(i - 1) : 0;

        tmp_id = ovl22_string_ids[i + 1];
        tmp_kind = ovl22_entry_kinds[i + 1];
        tmp_sub = ovl22_entry_subtypes[i + 1];

        ovl22_string_ids[i + 1] = ovl22_string_ids[i];
        ovl22_entry_kinds[i + 1] = ovl22_entry_kinds[i];
        ovl22_entry_subtypes[i + 1] = ovl22_entry_subtypes[i];

        ovl22_string_ids[i] = tmp_id;
        ovl22_entry_kinds[i] = tmp_kind;
        ovl22_entry_subtypes[i] = tmp_sub;
      }
    }
  } while (swapped != 0);
}

/* ovl_22 +0x0276 */
void pedia_entry_coordinates(int16_t entry_index, int16_t *out_x, int16_t *out_y) {
  int16_t row = (int16_t)(entry_index % 24);
  int16_t col = (int16_t)((entry_index / 24) - ovl22_first_column);

  if (col < 0 || col > 2) {
    *out_x = -1;
    *out_y = -1;
    return;
  }

  *out_x = (int16_t)(col * 100 + 5);
  *out_y = (int16_t)(row * 7 + 25);
}

/* ovl_22 +0x02C4 */
int16_t pedia_hit_test(void) {
  int16_t column_x;
  int16_t row_y;
  int16_t entry_index;
  int16_t selection = -1;

  if (ovl22_mouse_y <= 15) {
    if (ovl22_mouse_x < 160) {
      selection = -2;
    } else {
      selection = -3;
    }
  }

  for (entry_index = 0; selection < 0 && entry_index < ovl22_entry_count; ++entry_index) {
    pedia_entry_coordinates(entry_index, &column_x, &row_y);
    if (column_x >= 0 && ovl22_check_rect_contains_07E8(column_x, row_y, 100, 7) != 0) {
      selection = entry_index;
    }
  }

  return selection;
}

/* ovl_22 +0x033A */
void pedia_format_entry(int16_t entry_index, uint8_t *destination) {
  uint8_t *text = ovl22_find_string(ovl22_string_ids[entry_index]);
  ovl22_copy_far_string(destination, text);
  if (ovl22_entry_kinds[entry_index] == 2 &&
      ovl22_entry_subtypes[entry_index] >= 8 &&
      ovl22_entry_subtypes[entry_index] < 16) {
    ovl22_append_space(destination);
    ovl22_append_fmt(destination, ovl22_extra_kind_label);
  }
}

/* ovl_22 +0x039C */
void pedia_append_article_text(uint8_t *destination, uint16_t key) {
  ovl22_read_article(ovl22_file_name, ovl22_section_name, key);
  crt_strcat(destination, ovl22_loaded_text);
}

/* ovl_22 +0x03BC */
void pedia_show_article(uint8_t *article_key) {
  ovl22_blit_buffers(0, 0, 320, 200, &ovl22_back_buffer, &ovl22_screen);
  ovl_23_thunk_040A();
  ovl22_draw_flags |= 0x20;
  ovl22_text_font = ovl22_font;
  ovl22_display_topic(ovl22_topic_name, article_key);
  ovl22_text_font = ovl22_article_font;
}

/* ovl_22 +0x0424 */
void pedia_draw_background(void) {
  if (ovl22_load_wood_panel(ovl22_wood_panel_name, &ovl22_screen, 0) != 0) {
    ovl22_fill_rect(8, &ovl22_screen);
  }
  ovl22_blit_buffers(0, 0, 320, 200, &ovl22_back_buffer, &ovl22_screen);
}

/* ovl_22 +0x048C */
void pedia_draw_cargo_pair(int16_t cargo_id, int16_t related_cargo, int16_t draw_y) {
  uint8_t text_buffer[80];
  int16_t cargo_x = 10;
  int16_t sprite_id = (int16_t)(cargo_id + 23);
  uint16_t name_id;
  int16_t stack_index;

  if (cargo_id == 16) {
    sprite_id = 55;
  }
  if (cargo_id < 0) {
    sprite_id = 58;
    related_cargo = 8;
    name_id = ovl22_unknown_cargo_label;
  } else {
    name_id = ovl22_cargo_names[cargo_id].name_id;
  }

  if (related_cargo >= 0) {
    ovl22_draw_sprite_clipped((int16_t)(related_cargo + 82), &ovl22_screen, cargo_x, (int16_t)(draw_y - 2), ovl22_icons);
    cargo_x = (int16_t)(cargo_x + 14);
  }

  ovl22_draw_sprite_clipped(sprite_id, &ovl22_screen, cargo_x, draw_y, ovl22_icons);
  cargo_x = (int16_t)(cargo_x + 16);

  for (stack_index = 0; stack_index < 6; ++stack_index) {
    ovl22_draw_sprite_clipped(sprite_id, &ovl22_screen, cargo_x, draw_y, ovl22_icons);
    cargo_x = (int16_t)(cargo_x + 4);
  }

  cargo_x = (int16_t)(cargo_x + 12);
  text_buffer[0] = 0;
  ovl22_append_fmt(text_buffer, name_id);
  if (related_cargo >= 0) {
    ovl22_append_space(text_buffer);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_expert_label);
    ovl22_append_space(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_profession_records[related_cargo].expert_name_id);
    ovl22_append_rparen(text_buffer);
  }
  ovl22_draw_text(text_buffer, cargo_x, (int16_t)(draw_y + 4), (int16_t)ovl22_fg);
}

/* ovl_22 +0x05CE */
void pedia_show_cargo(int16_t cargo_id) {
  uint8_t text_buffer[80];
  int16_t row_cargo[3];
  int16_t row_prof[3];
  int16_t row_count = 0;
  int16_t cursor_y;
  int16_t i;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  ovl22_append_fmt(text_buffer, ovl22_cargo_names[cargo_id].name_id);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 0);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 14);

  if (cargo_id == 0) {
    row_cargo[0] = 0;
    row_prof[0] = 0;
    row_cargo[1] = -1;
    row_prof[1] = -1;
    row_count = 2;
  } else if (cargo_id == 8 || cargo_id == 13) {
    row_cargo[0] = cargo_id;
    row_prof[0] = -1;
    row_count = 1;
  } else if (cargo_id == 7) {
    row_cargo[0] = 7;
    row_prof[0] = 7;
    row_count = 1;
  } else if (cargo_id == 6 || cargo_id == 14 || cargo_id == 15) {
    row_cargo[0] = 6;
    row_prof[0] = 6;
    row_cargo[1] = 14;
    row_prof[1] = 14;
    row_cargo[2] = 15;
    row_prof[2] = 15;
    row_count = 3;
  } else if (cargo_id == 5) {
    row_cargo[0] = 5;
    row_prof[0] = 5;
    row_cargo[1] = 16;
    row_prof[1] = 13;
    row_count = 2;
  } else {
    int16_t raw_id = (cargo_id < 8) ? cargo_id : (int16_t)(cargo_id - 8);
    int16_t mfg_id = (cargo_id < 8) ? (int16_t)(cargo_id + 8) : cargo_id;
    row_cargo[0] = raw_id;
    row_prof[0] = raw_id;
    row_cargo[1] = mfg_id;
    row_prof[1] = mfg_id;
    row_count = 2;
  }

  for (i = 0; i < row_count; ++i) {
    pedia_draw_cargo_pair(row_cargo[i], row_prof[i], cursor_y);
    cursor_y = (int16_t)(cursor_y + 20);
  }

  crt_strcpy(text_buffer, ovl22_cargo_prefix);
  append_int_to_buf(text_buffer, cargo_id);
  cursor_y = (int16_t)(cursor_y + 10);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_cargo_names[cargo_id].name_id);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x07E6 */
void pedia_show_unit(int16_t unit_type) {
  uint8_t text_buffer[80];
  int16_t preview_unit;
  int16_t cursor_y;
  int16_t left_x;
  int16_t cursor_x;
  int16_t specialist_prof = 0;
  int16_t col_count;
  int16_t prof;
  uint8_t utype;

  preview_unit = ovl22_create_preview_unit(0, -6, -6, ovl22_preview_context);
  if (preview_unit < 0) {
    return;
  }

  Unit[preview_unit].order = 0;
  Unit[preview_unit].type = (uint8_t)unit_type;
  Unit[preview_unit].profession = 19;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  utype = Unit[preview_unit].type;
  ovl22_append_fmt(text_buffer, ovl22_unit_type_records[utype].name_id);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 1);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 14);
  left_x = 8;
  cursor_x = 8;

  if (utype == 0) {
    Unit[preview_unit].profession = 28;
    ovl22_render_unit_tile(preview_unit, 0, 8, 100, 0, cursor_y);
    cursor_x = 26;
    col_count = 1;

    for (prof = 25; prof <= 27; ++prof) {
      Unit[preview_unit].profession = (uint8_t)prof;
      ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
      cursor_x = (int16_t)(cursor_x + 18);
      ++col_count;
    }

    for (prof = 0; prof <= 22; ++prof) {
      if (prof == 19 || prof == 18) {
        continue;
      }
      Unit[preview_unit].profession = (uint8_t)prof;
      ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
      cursor_x = (int16_t)(cursor_x + 18);
      ++col_count;
      if (col_count >= 17) {
        col_count = 0;
        cursor_x = left_x;
        cursor_y = (int16_t)(cursor_y + 20);
      }
    }
  } else if (utype == 1 || utype == 4 || utype == 2 || utype == 5 || utype == 3) {
    specialist_prof = ovl22_get_colony_owner_status(preview_unit);
    Unit[preview_unit].profession = 19;
    ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
    cursor_x = (int16_t)(cursor_x + 18);
    Unit[preview_unit].profession = (uint8_t)((specialist_prof == 23) ? 21 : specialist_prof);
    ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
    cursor_x = (int16_t)(cursor_x + 18);
  } else {
    ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
    cursor_x = (int16_t)(cursor_x + 18);
    if (Unit[preview_unit].type == 11) {
      Unit[preview_unit].flags |= 0x80;
      ovl22_render_unit_tile(preview_unit, 0, cursor_x, 100, 0, cursor_y);
      cursor_x = (int16_t)(cursor_x + 18);
      Unit[preview_unit].flags &= 0x7F;
    }
  }

  text_buffer[0] = 0;
  utype = Unit[preview_unit].type;
  ovl22_append_fmt(text_buffer, ovl22_unit_type_records[utype].name_id);

  if (utype == 1 || utype == 4 || utype == 2 || utype == 5 || utype == 3) {
    ovl22_append_space(text_buffer);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_status_label);
    ovl22_append_space(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_profession_records[specialist_prof].expert_name_id);
    ovl22_append_rparen(text_buffer);
  }

  if (utype == 11) {
    ovl22_append_space(text_buffer);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_status_label);
    ovl22_append_space(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_status_detail);
    ovl22_append_space(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_type_records[utype].name_id);
  }

  cursor_x = ovl22_draw_text(text_buffer, cursor_x, (int16_t)(cursor_y + 6), (int16_t)ovl22_fg);
  cursor_y = (int16_t)(cursor_y + 24);
  cursor_x = left_x;

  text_buffer[0] = 0;
  ovl22_append_fmt(text_buffer, ovl22_unit_stat_label);
  ovl22_append_colon(text_buffer);
  utype = Unit[preview_unit].type;
  append_int_to_buf(text_buffer, (int16_t)ovl22_unit_type_records[utype].defense);

  if (utype == 11) {
    int16_t attack_diff = (int16_t)((int16_t)ovl22_unit_type_records[utype].attack - (int16_t)ovl22_unit_type_records[utype].defense);
    ovl_repeat_50(text_buffer, 3);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_stat2_label);
    ovl22_append_colon(text_buffer);
    ovl22_append_plus(text_buffer);
    append_int_to_buf(text_buffer, attack_diff);
    ovl22_append_space(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_status_detail);
    ovl22_append_colon(text_buffer);
    ovl22_append_minus(text_buffer);
    append_int_to_buf(text_buffer, 2);
    ovl22_append_rparen(text_buffer);
  } else if (utype == 1 || utype == 4) {
    int16_t vet_strength = (int16_t)(((int16_t)ovl22_unit_type_records[utype].attack * 3) >> 1);
    ovl_repeat_50(text_buffer, 3);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_stat3_label);
    ovl22_append_colon(text_buffer);
    append_int_to_buf(text_buffer, vet_strength);
    ovl22_append_rparen(text_buffer);
  }

  ovl_repeat_50(text_buffer, 3);
  ovl22_append_fmt(text_buffer, ovl22_unit_stat4_label);
  ovl22_append_colon(text_buffer);
  append_int_to_buf(text_buffer, (int16_t)((uint8_t)ovl22_unit_type_records[utype].move_budget / 3u));

  if (ovl22_unit_type_records[utype].cargo_capacity != 0) {
    ovl_repeat_50(text_buffer, 3);
    ovl22_append_lparen(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_unit_stat5_label);
    ovl22_append_colon(text_buffer);
    append_int_to_buf(text_buffer, (int16_t)ovl22_unit_type_records[utype].cargo_capacity);
    ovl22_append_rparen(text_buffer);
  }

  ovl22_draw_text(text_buffer, cursor_x, cursor_y, (int16_t)ovl22_fg);

  crt_strcpy(text_buffer, ovl22_unit_prefix);
  append_int_to_buf(text_buffer, unit_type);
  cursor_y = (int16_t)(cursor_y + 12);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_unit_type_records[utype].name_id);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
  ovl22_delete_unit_from_array((int16_t)(ovl22_unit_count - 1));
}

/* ovl_22 +0x0EAC */
void pedia_show_terrain(int16_t terrain_type) {
  uint8_t terrain_suffix[40];
  uint8_t text_buffer[80];
  int16_t cursor_y;
  int16_t left_x;
  int16_t is_elevation;
  int16_t is_water;
  int16_t is_arctic;
  int16_t base_tile;
  int16_t is_forest;
  int16_t is_marsh_forest;
  int16_t bonus_index;
  int16_t grid_right;
  int16_t grid_bottom;
  int16_t row;
  int16_t col;
  int16_t min_desc_y;
  int16_t yield_y;
  int16_t occ;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  terrain_suffix[0] = 0;
  ovl22_append_fmt(terrain_suffix, ovl22_terrain_records[terrain_type].name_id);
  if (terrain_type >= 8 && terrain_type < 16) {
    ovl22_append_space(terrain_suffix);
    ovl22_append_fmt(terrain_suffix, ovl22_extra_kind_label);
  }
  crt_strcat(text_buffer, terrain_suffix);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 2);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 2);
  left_x = 7;

  is_elevation = (terrain_type == 27 || terrain_type == 28) ? 1 : 0;
  is_water = (terrain_type == 25 || terrain_type == 26) ? 1 : 0;
  is_arctic = (terrain_type == 24) ? 1 : 0;

  if (is_elevation != 0) {
    base_tile = 3;
  } else if (terrain_type >= 24) {
    base_tile = terrain_type;
  } else {
    base_tile = terrain_type & 7;
  }

  is_marsh_forest = 0;
  is_forest = (terrain_type >= 8 && terrain_type < 24) ? 1 : 0;
  if (is_forest != 0 && base_tile == 1) {
    is_marsh_forest = 1;
    base_tile = 17;
  }

  bonus_index = ovl22_terrain_bonus_index[terrain_type];
  grid_right = (int16_t)(left_x + 0x33);
  grid_bottom = (int16_t)(cursor_y + 0x33);

  ovl22_draw_rect_outline(left_x, cursor_y, grid_right, ovl22_border_outer, grid_bottom, &ovl22_screen);
  ovl22_draw_rect_outline(
      (int16_t)(left_x + 1), (int16_t)(cursor_y + 1),
      (int16_t)(grid_right - 1), ovl22_border_inner,
      (int16_t)(grid_bottom - 1), &ovl22_screen);

  for (row = 0; row < 3; ++row) {
    int16_t tile_y = (int16_t)((row << 4) + cursor_y + 2);
    for (col = 0; col < 3; ++col) {
      int16_t tile_x = (int16_t)((col << 4) + left_x + 2);
      int16_t pat = (int16_t)ovl22_terrain_pattern[row * 3 + col];

      ovl22_copy_tile_16x16(ovl22_tile_graphics, base_tile, &ovl22_screen, tile_x, tile_y);

      if (is_forest != 0 && is_marsh_forest == 0) {
        ovl22_draw_sprite_clipped((int16_t)(pat + 0x41), &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
      }
      if (terrain_type == 28) {
        ovl22_draw_sprite_clipped((int16_t)(pat + 0x31), &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
      }
      if (terrain_type == 27) {
        ovl22_draw_sprite_clipped((int16_t)(pat + 0x21), &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
      }

      if (is_elevation == 0 && is_water == 0 && is_forest == 0 && is_arctic == 0) {
        if (col != 1 && row != 1) {
          if (terrain_type == 1) {
            ovl22_copy_tile_16x16(ovl22_tile_graphics, 17, &ovl22_screen, tile_x, tile_y);
          } else {
            ovl22_draw_sprite_clipped(0x41, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
          }
        }
        if (col == 1 && row == 2) {
          ovl22_draw_sprite_clipped(0x96, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
        }
      }

      if (is_elevation == 0 && is_water == 0 && is_arctic == 0 && col == 0) {
        if (row == 1) {
          ovl22_draw_sprite_clipped(0x17, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
        } else if (row == 2) {
          ovl22_draw_sprite_clipped(0x1B, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
        }
      }

      if (is_water == 0 && col == 2) {
        if (row == 0) {
          ovl22_draw_sprite_clipped(0x53, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
          ovl22_draw_sprite_clipped(0x56, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
        } else if (row == 1) {
          ovl22_draw_sprite_clipped(0x52, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
          ovl22_draw_sprite_clipped(0x55, &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
        }
      }

      if (col == 1 && row == 1 && bonus_index != -1) {
        ovl22_draw_sprite_clipped((int16_t)(bonus_index + 0x5A), &ovl22_screen, tile_x, tile_y, ovl22_terrain_sprites);
      }
    }
  }

  min_desc_y = (int16_t)(cursor_y + 0x40);
  left_x = (int16_t)(left_x + 0x38);
  yield_y = cursor_y;

  for (occ = 0; occ < 9; ++occ) {
    uint8_t raw_yield = ovl22_terrain_records[terrain_type].yield[occ];
    int16_t draw_x;
    int16_t base_yield;
    int16_t detail_bonus;
    int16_t prod_bonus;
    int16_t baseline_y;

    if (raw_yield == 0) {
      continue;
    }

    ovl22_draw_sprite_clipped((int16_t)(occ + 0x52), &ovl22_screen, left_x, yield_y, ovl22_icons);
    draw_x = (int16_t)(left_x + 12);

    text_buffer[0] = 0;
    ovl22_append_fmt(text_buffer, ovl22_profession_records[occ].name_id);
    ovl22_append_colon(text_buffer);

    base_yield = (int16_t)raw_yield;
    if (occ == 0 || occ == 8) {
      ++base_yield;
    }
    if (occ == 5) {
      base_yield <<= 1;
    }
    append_int_to_buf(text_buffer, base_yield);

    baseline_y = (int16_t)(yield_y + 6);
    draw_x = ovl22_draw_text(text_buffer, draw_x, baseline_y, (int16_t)ovl22_selected_fg);

    text_buffer[0] = 0;
    ovl_repeat_50(text_buffer, 4);
    if (occ <= 3) {
      ovl22_append_fmt(text_buffer, ovl22_base_yield_label);
    } else if (occ < 8) {
      ovl22_append_fmt(text_buffer, ovl22_land_yield_label);
    } else {
      ovl22_append_fmt(text_buffer, ovl22_sea_yield_label);
    }
    crt_strcat(text_buffer, ovl22_terrain_separator);
    ovl22_append_fmt(text_buffer, ovl22_yield_detail_label);
    ovl22_append_colon(text_buffer);
    ovl22_append_plus(text_buffer);

    detail_bonus = 1;
    if (occ == 5) {
      ++detail_bonus;
    }
    if (occ == 4) {
      ++detail_bonus;
    }
    append_int_to_buf(text_buffer, detail_bonus);
    draw_x = ovl22_draw_text(text_buffer, draw_x, baseline_y, (int16_t)ovl22_fg);

    prod_bonus = ovl22_get_terrain_production_bonus(bonus_index, occ);
    if (prod_bonus != 0) {
      text_buffer[0] = 0;
      ovl_repeat_50(text_buffer, 1);
      draw_x = ovl22_draw_text(text_buffer, draw_x, baseline_y, (int16_t)ovl22_fg);

      ovl22_draw_sprite_clipped((int16_t)(bonus_index + 0x5A), &ovl22_screen, draw_x, yield_y, ovl22_terrain_sprites);
      draw_x = (int16_t)(draw_x + 18);

      text_buffer[0] = 0;
      if (bonus_index == 4) {
        ovl22_append_fmt(text_buffer, ovl22_special_bonus_name);
      } else {
        ovl22_append_fmt(text_buffer, ovl22_bonus_name_ids[bonus_index]);
      }
      ovl22_append_colon(text_buffer);

      if (prod_bonus < 0) {
        ovl22_append_times(text_buffer);
        append_int_to_buf(text_buffer, 2);
      } else {
        if (occ == 5) {
          prod_bonus <<= 1;
        }
        ovl22_append_plus(text_buffer);
        append_int_to_buf(text_buffer, prod_bonus);
        if (occ == 8 || occ == 0) {
          crt_strcat(text_buffer, ovl22_bonus_separator);
          append_int_to_buf(text_buffer, (int16_t)(prod_bonus << 1));
        }
      }
      draw_x = ovl22_draw_text(text_buffer, draw_x, baseline_y, (int16_t)ovl22_selected_fg);
    }

    text_buffer[0] = 0;
    ovl_repeat_50(text_buffer, 4);
    ovl22_append_fmt(text_buffer, ovl22_yield_suffix_label);
    ovl22_append_colon(text_buffer);
    if (occ == 0 || occ == 8) {
      ovl22_append_plus(text_buffer);
      append_int_to_buf(text_buffer, 3);
    } else {
      ovl22_append_times(text_buffer);
      append_int_to_buf(text_buffer, 2);
    }
    draw_x = ovl22_draw_text(text_buffer, draw_x, baseline_y, (int16_t)ovl22_fg);

    yield_y = (int16_t)(yield_y + 16);
  }

  text_buffer[0] = 0;
  ovl22_append_fmt(text_buffer, ovl22_movement_label);
  ovl22_append_colon(text_buffer);
  append_int_to_buf(text_buffer, (int16_t)ovl22_terrain_records[terrain_type].movement);
  ovl_repeat_50(text_buffer, 4);
  ovl22_append_fmt(text_buffer, ovl22_defense_label);
  ovl22_append_colon(text_buffer);
  ovl22_append_plus(text_buffer);
  append_int_to_buf(text_buffer, (int16_t)((uint16_t)ovl22_terrain_records[terrain_type].defense_quarters * 25u));
  ovl22_append_percent(text_buffer);
  ovl22_draw_text(text_buffer, left_x, (int16_t)(yield_y + 6), (int16_t)ovl22_fg);

  yield_y = (int16_t)(yield_y + 23);
  cursor_y = (yield_y >= min_desc_y) ? yield_y : min_desc_y;

  crt_strcpy(text_buffer, ovl22_terrain_prefix);
  append_int_to_buf(text_buffer, terrain_type);
  ovl22_description_y = cursor_y;
  ovl_23_thunk_0416(0, terrain_suffix);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x1820 */
void pedia_show_profession(int16_t profession_id) {
  uint8_t text_buffer[80];
  int16_t cursor_y;
  int16_t left_x;
  int16_t cursor_x;
  int16_t bldg_id;
  int16_t had_building = 0;
  int16_t sprite_height = 0;
  int16_t y_adjust = 0;
  int16_t icon_id;
  int16_t bldg_x;
  int16_t cargo_y;
  int16_t cargo_x;
  int16_t prof_draw_y;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  ovl22_append_fmt(text_buffer, ovl22_profession_records[profession_id].name_id);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 3);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 3);
  left_x = 10;

  bldg_id = ovl22_get_building_type(profession_id);
  if (bldg_id < 0) {
    cursor_y = (int16_t)(cursor_y + 11);
  }

  cursor_x = left_x;
  if (bldg_id >= 0) {
    had_building = 1;
    sprite_height = ovl22_building_sprites->entries[bldg_id].height;
    y_adjust = (int16_t)((sprite_height >> 1) - 7);
  }

  icon_id = (profession_id == 27) ? 0x43 : (int16_t)(profession_id + 0x52);
  prof_draw_y = (int16_t)(cursor_y + y_adjust);
  ovl22_draw_sprite_clipped(icon_id, &ovl22_screen, cursor_x, prof_draw_y, ovl22_icons);

  text_buffer[0] = 0;
  ovl22_append_fmt(text_buffer, ovl22_profession_records[profession_id].expert_name_id);
  cursor_x = (int16_t)(cursor_x + 14);
  cursor_x = ovl22_draw_text(text_buffer, cursor_x, (int16_t)(prof_draw_y + 6), (int16_t)ovl22_selected_fg);

  cursor_x = (int16_t)(cursor_x + 24);
  bldg_x = cursor_x;
  cargo_y = cursor_y;
  cargo_x = (bldg_id >= 0) ? -1 : cursor_x;

  while (bldg_id >= 0) {
    int16_t bldg_w;
    sprite_height = ovl22_building_sprites->entries[bldg_id].height;
    y_adjust = (int16_t)((sprite_height >> 1) - 7);

    ovl22_draw_sprite_clipped((int16_t)(bldg_id + 1), &ovl22_screen, bldg_x, cursor_y, ovl22_building_sprites);
    bldg_w = ovl22_building_sprites->entries[bldg_id].width;
    cursor_x = (int16_t)(bldg_x + bldg_w + 3);

    text_buffer[0] = 0;
    ovl22_append_fmt(text_buffer, ovl22_building_records[bldg_id].name_id);
    cursor_x = ovl22_draw_text(text_buffer, cursor_x, (int16_t)(y_adjust + cursor_y + 6), (int16_t)ovl22_selected_fg);
    if (cargo_x < 0) {
      cargo_x = (int16_t)(cursor_x + 24);
    }

    cursor_y = (int16_t)(cursor_y + sprite_height + 4);
    bldg_id = (int16_t)ovl22_building_records[bldg_id].successor;
  }

  if (profession_id < 19) {
    int16_t cargo_sprite = (int16_t)(profession_id + 23);
    int16_t cargo_idx = profession_id;
    uint16_t cargo_label;

    if (profession_id == 8) {
      cargo_sprite = 58;
    }
    if (profession_id == 13) {
      cargo_sprite = 55;
    }
    if (profession_id == 16) {
      cargo_sprite = 57;
    }
    if (profession_id == 17) {
      cargo_sprite = 63;
    }

    ovl22_draw_sprite_clipped(cargo_sprite, &ovl22_screen, cargo_x, (int16_t)(y_adjust + cargo_y + 2), ovl22_icons);
    cargo_x = (int16_t)(cargo_x + 16);

    text_buffer[0] = 0;
    if (profession_id == 13) {
      cargo_idx = 16;
    }
    if (profession_id == 16) {
      cargo_idx = 17;
    }
    if (profession_id == 17) {
      cargo_idx = 18;
    }
    cargo_label = (profession_id == 8) ? ovl22_unknown_cargo_label : ovl22_cargo_names[cargo_idx].name_id;
    ovl22_append_fmt(text_buffer, cargo_label);
    ovl22_draw_text(text_buffer, cargo_x, (int16_t)(y_adjust + cargo_y + 6), (int16_t)ovl22_selected_fg);
  }

  if (had_building != 0) {
    cursor_y = (int16_t)(cursor_y + 4);
  } else {
    cursor_y = (int16_t)(cursor_y + 20);
  }

  crt_strcpy(text_buffer, ovl22_profession_prefix);
  append_int_to_buf(text_buffer, profession_id);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_profession_records[profession_id].name_id);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x1BA8 */
void pedia_show_building(int16_t building_id) {
  uint8_t text_buffer[80];
  int16_t cursor_y;
  int16_t left_x;
  int16_t sprite_w;
  int16_t sprite_h;
  int16_t x_advance;
  int16_t y_adjust;
  int16_t row_y;
  int16_t cursor_x;
  int16_t prof_id;
  int8_t prereq;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  ovl22_append_fmt(text_buffer, ovl22_building_records[building_id].name_id);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 4);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 14);
  left_x = 10;

  if (building_id == 16 || building_id == 31) {
    sprite_h = 24;
    sprite_w = 0;
    x_advance = 0;
  } else {
    int16_t sprite_idx = (building_id == 17) ? 0x2E : building_id;
    sprite_w = ovl22_building_sprites->entries[sprite_idx].width;
    sprite_h = ovl22_building_sprites->entries[sprite_idx].height;
    ovl22_draw_sprite_clipped((int16_t)(sprite_idx + 1), &ovl22_screen, left_x, cursor_y, ovl22_building_sprites);
    x_advance = (int16_t)(sprite_w + 3);
  }

  y_adjust = (int16_t)((sprite_h >> 1) - 7);
  if (y_adjust < 0) {
    y_adjust = 0;
  }
  row_y = (int16_t)(cursor_y + y_adjust);

  text_buffer[0] = 0;
  ovl22_append_fmt(text_buffer, ovl22_building_records[building_id].name_id);
  cursor_x = ovl22_draw_text(text_buffer, (int16_t)(left_x + x_advance), (int16_t)(row_y + 6), (int16_t)ovl22_selected_fg);
  cursor_x = (int16_t)(cursor_x + 24);

  prof_id = ovl22_get_byte_02CA(building_id);
  if (prof_id == 18 || prof_id == 21) {
    prof_id = -1;
  }

  if (prof_id >= 0) {
    int16_t cargo_idx = prof_id;
    int16_t cargo_sprite = (int16_t)(prof_id + 23);

    ovl22_draw_sprite_clipped((int16_t)(prof_id + 0x52), &ovl22_screen, cursor_x, row_y, ovl22_icons);

    text_buffer[0] = 0;
    ovl22_append_fmt(text_buffer, ovl22_profession_records[prof_id].expert_name_id);
    cursor_x = (int16_t)(cursor_x + 14);
    cursor_x = ovl22_draw_text(text_buffer, cursor_x, (int16_t)(row_y + 6), (int16_t)ovl22_selected_fg);
    cursor_x = (int16_t)(cursor_x + 24);

    if (prof_id == 13) {
      cargo_idx = 16;
      cargo_sprite = 55;
    }
    if (prof_id == 16) {
      cargo_idx = 17;
      cargo_sprite = 57;
    }
    if (prof_id == 17) {
      cargo_idx = 18;
      cargo_sprite = 63;
    }

    ovl22_draw_sprite_clipped(cargo_sprite, &ovl22_screen, cursor_x, (int16_t)(row_y + 2), ovl22_icons);

    text_buffer[0] = 0;
    ovl22_append_fmt(text_buffer, ovl22_cargo_names[cargo_idx].name_id);
    cursor_x = (int16_t)(cursor_x + 14);
    cursor_x = ovl22_draw_text(text_buffer, cursor_x, (int16_t)(row_y + 6), (int16_t)ovl22_selected_fg);
  }

  cursor_y = (int16_t)(cursor_y + sprite_h + 12);
  prereq = ovl22_building_records[building_id].prerequisite;
  if (prereq >= 0) {
    text_buffer[0] = 0;
    ovl22_append_fmt(text_buffer, ovl22_prerequisite_label);
    ovl22_append_colon(text_buffer);
    ovl22_append_fmt(text_buffer, ovl22_building_records[(int16_t)prereq].name_id);
    cursor_x = ovl22_draw_text(text_buffer, left_x, cursor_y, (int16_t)ovl22_fg);
    cursor_y = (int16_t)(cursor_y + 20);
  }

  crt_strcpy(text_buffer, ovl22_building_prefix);
  append_int_to_buf(text_buffer, building_id);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_building_records[building_id].name_id);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x1F28 */
void pedia_show_father(int16_t father_id) {
  uint8_t text_buffer[80];
  int16_t cursor_y;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  ovl22_append_fmt(text_buffer, ovl22_father_records[father_id].name_id);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 5);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 14);
  crt_strcpy(text_buffer, ovl22_father_prefix);
  append_int_to_buf(text_buffer, father_id);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_father_records[father_id].name_id);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x203C */
void pedia_show_misc(int16_t entry_id) {
  uint8_t text_buffer[80];
  int16_t cursor_y;

  pedia_draw_background();
  ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, (int16_t)ovl22_selected_fg);
  cursor_y = (int16_t)((int16_t)ovl22_font[0] + 7);

  text_buffer[0] = 0;
  ovl22_append_lparen(text_buffer);
  ovl22_append_fmt(text_buffer, ovl22_misc_name_ids[entry_id]);
  ovl22_append_colon(text_buffer);
  pedia_append_article_text(text_buffer, 6);
  ovl22_append_rparen(text_buffer);
  ovl22_draw_centered(text_buffer, 0, 320, cursor_y, (int16_t)ovl22_selected_fg);

  cursor_y = (int16_t)(cursor_y + (int16_t)ovl22_font[0] + 14);
  crt_strcpy(text_buffer, ovl22_misc_prefix);
  append_int_to_buf(text_buffer, entry_id);
  ovl22_description_y = cursor_y;
  report_tile_owner_value(0, (int16_t)ovl22_misc_name_ids[entry_id]);
  pedia_show_article(text_buffer);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  ovl22_wait_for_input_event();
}

/* ovl_22 +0x214A */
void pedia_draw_list_page(int16_t selected, int16_t present) {
  uint8_t article_text[80];
  int16_t entry_x;
  int16_t entry_y;
  int16_t entry_index;
  int16_t limit = (int16_t)((ovl22_first_column + 3) * 24);
  int16_t header_color;

  ovl22_blit_buffers(0, 15, 320, 185, &ovl22_screen, &ovl22_back_buffer);

  for (entry_index = (int16_t)(ovl22_first_column * 24);
       entry_index < ovl22_entry_count && entry_index < limit;
       ++entry_index) {
    int16_t box_width;
    int16_t box_height;
    int16_t text_color;

    pedia_entry_coordinates(entry_index, &entry_x, &entry_y);
    if (entry_x < 0) {
      continue;
    }

    pedia_format_entry(entry_index, article_text);
    box_width = (int16_t)(ovl22_calc_string_width(0, article_text, ovl22_font) + 4);
    box_height = (int16_t)((int16_t)ovl22_font[0] + 1);

    ovl22_blit_buffers(entry_x, entry_y, 100, box_height, &ovl22_screen, &ovl22_back_buffer);

    if (selected == entry_index) {
      ovl22_fill_rect_solid(entry_x, entry_y, box_width, ovl22_selection_bg, box_height, &ovl22_screen);
      text_color = (int16_t)ovl22_selected_fg;
    } else {
      text_color = (int16_t)ovl22_fg;
    }

    ovl22_set_font_colors(-1, text_color, text_color, text_color);
    ovl22_render_font_string(
        &ovl22_screen,
        (int16_t)(entry_x + 2),
        (int16_t)(entry_y + 1),
        0,
        article_text,
        ovl22_font);
  }

  if (ovl22_entry_count > 72) {
    header_color = (selected == -2) ? (int16_t)ovl22_selected_fg : (int16_t)ovl22_fg;
    ovl22_draw_text(ovl22_find_string(ovl22_next_page_id), 5, 5, header_color);
  }

  header_color = (selected == -3) ? (int16_t)ovl22_selected_fg : (int16_t)ovl22_fg;
  ovl22_draw_right_aligned(ovl22_find_string(ovl22_exit_id), 315, 5, header_color);

  if (present != 0) {
    ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  }
}

/* ovl_22 +0x2322 */
void pedia_dispatch_category(int16_t category) {
  int16_t i;

  switch (category) {
    case 0:
      for (i = 0; i < 16; ++i) {
        pedia_append_entry((int16_t)ovl22_cargo_names[i].name_id, 0, i);
      }
      break;
    case 1:
      for (i = 0; i < 23; ++i) {
        pedia_append_entry((int16_t)ovl22_unit_type_records[i].name_id, 1, i);
      }
      break;
    case 2:
      for (i = 0; i < 29; ++i) {
        if (i >= 16 && i < 24) {
          continue;
        }
        pedia_append_entry((int16_t)ovl22_terrain_records[i].name_id, 2, i);
      }
      break;
    case 3:
      for (i = 0; i < 28; ++i) {
        if (i == 18) {
          continue;
        }
        pedia_append_entry((int16_t)ovl22_profession_records[i].name_id, 3, i);
      }
      break;
    case 4:
      for (i = 0; i < 42; ++i) {
        if (i == 30 || i == 31 || i == 10 || i == 11) {
          continue;
        }
        pedia_append_entry((int16_t)ovl22_building_records[i].name_id, 4, i);
      }
      break;
    case 5:
      for (i = 0; i < 25; ++i) {
        pedia_append_entry((int16_t)ovl22_father_records[i].name_id, 5, i);
      }
      break;
    case 6:
      for (i = 0; i < ovl22_misc_count; ++i) {
        pedia_append_entry((int16_t)ovl22_misc_name_ids[i], 6, i);
      }
      break;
    default:
      break;
  }
}

/* ovl_22 +0x24B8 */
void pedia_browse(int16_t category) {
  int16_t i;

  if (pedia_allocate_lists() != 0) {
    pedia_release_lists();
    return;
  }

  if (category == 7) {
    for (i = 0; i < 7; ++i) {
      pedia_dispatch_category(i);
    }
  } else {
    pedia_dispatch_category(category);
  }

  if (ovl22_entry_count == 0) {
    pedia_release_lists();
    return;
  }

  for (;;) {
    int16_t selected = 0;
    int16_t display_selected = 0;
    int16_t in_menu = 1;
    int16_t keep_browsing = 1;

    ovl22_first_column = 0;
    pedia_sort_entries();
    pedia_draw_background();
    ovl22_draw_centered(ovl22_find_string(ovl22_title_id), 0, 320, 5, 15);
    pedia_draw_list_page(0, 1);
    ovl22_set_music_driver();

    while (in_menu != 0) {
      int16_t dirty = 0;

      poll_mouse_input_state();
      if (ovl22_keyboard_has_key() != 0) {
        int16_t key = ovl22_read_key();
        switch (key) {
          case 0x34:  /* '4' */
          case 0x14B: /* Left arrow */
            selected = (int16_t)(selected - 24);
            if (selected < 0) {
              while ((int16_t)(selected + 24) < ovl22_entry_count) {
                selected = (int16_t)(selected + 24);
              }
            }
            dirty = 1;
            break;
          case 0x32:  /* '2' */
          case 0x150: /* Down arrow */
            selected = (int16_t)((selected + 1) % ovl22_entry_count);
            dirty = 1;
            break;
          case 0x09:  /* Tab */
          case 0x36:  /* '6' */
          case 0x14D: /* Right arrow */
            selected = (int16_t)(selected + 24);
            if (selected > ovl22_entry_count) {
              while ((int16_t)(selected - 24) >= 0) {
                selected = (int16_t)(selected - 24);
              }
            }
            dirty = 1;
            break;
          case 0x38:  /* '8' */
          case 0x148: /* Up arrow */
            --selected;
            if (selected < 0) {
              selected = (int16_t)(ovl22_entry_count - 1);
            }
            dirty = 1;
            break;
          case 0x0D:  /* Enter */
          case 0x20:  /* Space */
            in_menu = 0;
            break;
          case 0x1B:  /* Escape */
            in_menu = 0;
            keep_browsing = 0;
            break;
          default:
            break;
        }
      }

      while ((int16_t)(ovl22_first_column * 24) > selected) {
        --ovl22_first_column;
        dirty = 1;
      }
      while ((int16_t)((ovl22_first_column + 3) * 24) <= selected) {
        ++ovl22_first_column;
        dirty = 1;
      }

      if (ovl22_mouse_active != 0) {
        int16_t hit = pedia_hit_test();
        if (hit != -1 && hit != selected) {
          display_selected = hit;
          dirty = 1;
        }
        if (ovl22_mouse_clicked != 0) {
          if (hit == -2) {
            if (ovl22_entry_count > 72) {
              int16_t next_col = (int16_t)(ovl22_first_column + 3);
              if ((int16_t)(next_col * 24) < ovl22_entry_count) {
                ovl22_first_column = next_col;
              } else {
                ovl22_first_column = 0;
              }
              selected = (int16_t)(ovl22_first_column * 24);
              display_selected = selected;
              dirty = 1;
            }
          } else {
            in_menu = 0;
            if (hit < 0) {
              keep_browsing = 0;
            }
          }
        }
        if (display_selected >= 0) {
          selected = display_selected;
        }
      } else {
        display_selected = selected;
      }

      if (dirty != 0) {
        pedia_draw_list_page(display_selected, 1);
      }

      ovl22_wait_for_mouse_release(0, in_menu);
    }

    if (keep_browsing == 0) {
      break;
    }

    {
      int16_t subtype = (int16_t)ovl22_entry_subtypes[selected];
      uint8_t kind = ovl22_entry_kinds[selected];
      switch (kind) {
        case 0:
          pedia_show_cargo(subtype);
          break;
        case 1:
          pedia_show_unit(subtype);
          break;
        case 2:
          pedia_show_terrain(subtype);
          break;
        case 3:
          pedia_show_profession(subtype);
          break;
        case 4:
          pedia_show_building(subtype);
          break;
        case 5:
          pedia_show_father(subtype);
          break;
        case 6:
          pedia_show_misc(subtype);
          break;
        default:
          break;
      }
    }
  }

  pedia_release_lists();
}

/* ovl_22 +0x27E4 */
void pedia_clear_woodcut(void) {
  ovl22_fill_rect(0, &ovl22_screen);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
}

/* ovl_22 +0x280E */
void pedia_position_woodcut(struct Ovl22SpriteSheet *woodcut) {
  int16_t x = (int16_t)(woodcut->entries[0].x_anchor - (woodcut->entries[0].width >> 1));
  int16_t y = (int16_t)(woodcut->entries[0].y_anchor - woodcut->entries[0].height + 1);
  ovl22_draw_sprite_clipped(1, &ovl22_screen, x, y, woodcut);
}

/* ovl_22 +0x2842 */
int16_t pedia_show_woodcut(int16_t woodcut_id) {
  uint8_t text_buffer[80];
  uint8_t filename_buffer[80];
  uint8_t saved_palette[768];
  int16_t result = 1;
  int16_t modal = 0;
  uint8_t *font = 0;
  struct Ovl22SpriteSheet *frame_sprites = 0;
  struct Ovl22SpriteSheet *nameplate_sprites = 0;
  struct Ovl22SpriteSheet *woodcut_sprites = 0;
  int16_t left_cap_w;
  int16_t tile_step;
  int16_t right_cap_w;
  int16_t caption_w;
  int16_t middle_w;
  int16_t middle_count;
  int16_t draw_x;
  int16_t draw_y;
  int16_t i;
  uint8_t *caption_line = 0;

  if (woodcut_id < 0) {
    woodcut_id = (int16_t)(-woodcut_id);
    modal = 1;
  }

  crt_strcpy(filename_buffer, ovl22_woodcut_file_prefix);
  ovl22_format_number_to_buf(woodcut_id, 2, filename_buffer);
  ovl22_append_file_extension(ovl22_woodcut_extension, filename_buffer);

  if (ovl22_check_file_exists(filename_buffer) == 0) {
    return result;
  }

  font = ovl22_load_woodcut_font(ovl22_woodcut_font_name);
  if (font == 0) {
    return result;
  }

  ovl22_begin_woodcut_assets();

  frame_sprites = ovl22_load_woodcut_sprite(ovl22_woodcut_frame_name, 0);
  if (frame_sprites == 0) {
    goto cleanup;
  }

  nameplate_sprites = ovl22_load_woodcut_sprite(ovl22_woodcut_nameplate_name, 0);
  if (nameplate_sprites == 0) {
    goto cleanup;
  }

  if (modal != 0) {
    ovl22_save_palette(saved_palette);
    ovl22_fade_palette(1, saved_palette);
  }

  ovl22_woodcut_palette_dest = saved_palette;
  woodcut_sprites = ovl22_load_woodcut_sprite(filename_buffer, 0);
  if (woodcut_sprites == 0) {
    goto cleanup;
  }

  pedia_clear_woodcut();
  if (modal == 0) {
    ovl22_woodcut_display_flag = 0;
  }

  ovl22_upload_vga_palette(saved_palette);
  pedia_position_woodcut(frame_sprites);

  left_cap_w = nameplate_sprites->entries[0].width;
  tile_step = nameplate_sprites->entries[1].width;
  right_cap_w = nameplate_sprites->entries[2].width;

  if (modal != 0 && woodcut_id == 1) {
    woodcut_id = 0;
  }

  ovl22_open_woodcut_text(ovl22_woodcut_text_file, ovl22_woodcut_text_section);
  for (i = 0; i <= woodcut_id; ++i) {
    caption_line = ovl22_read_woodcut_line();
  }
  ovl22_close_woodcut_text();

  crt_strcpy(filename_buffer, caption_line);
  text_buffer[0] = 0;
  ovl22_itoa(ovl22_woodcut_year, text_buffer, 10);
  crt_strcat(text_buffer, ovl22_woodcut_title_separator);
  crt_strcat(text_buffer, filename_buffer);
  crt_strcpy(text_buffer, filename_buffer);

  caption_w = ovl22_calc_string_width(0, text_buffer, font);
  middle_w = 0;
  middle_count = 0;
  while (middle_w < caption_w) {
    middle_w = (int16_t)(middle_w + tile_step);
    ++middle_count;
  }

  draw_y = 0xA2;
  draw_x = (int16_t)(0xA0 - ((middle_w + right_cap_w + left_cap_w) >> 1));
  ovl22_draw_sprite_clipped(1, &ovl22_screen, draw_x, draw_y, nameplate_sprites);
  draw_x = (int16_t)(draw_x + left_cap_w);

  for (i = 0; i < middle_count; ++i) {
    ovl22_draw_sprite_clipped(2, &ovl22_screen, draw_x, draw_y, nameplate_sprites);
    draw_x = (int16_t)(draw_x + tile_step);
  }
  ovl22_draw_sprite_clipped(3, &ovl22_screen, draw_x, draw_y, nameplate_sprites);

  draw_x = (int16_t)(0xA0 - (caption_w >> 1));
  ovl22_set_font_colors(-1, 0x5C, 0x5E, 93);
  draw_y = 0xA5;
  ovl22_render_font_string(&ovl22_screen, draw_x, draw_y, 0, text_buffer, font);

  ovl22_fill_rect_solid(0x3F, 0x28, 0xC0, 10, 112, &ovl22_screen);
  ovl22_restore_clip(0, 0, 0, 200, 320, 0);
  pedia_position_woodcut(woodcut_sprites);
  ovl22_copy_screen_to_vga(8);

  if (modal == 0) {
    flush_keyboard_buffer();
    ovl22_wait_for_input_event();
    pedia_clear_woodcut();
  }

  result = 0;

cleanup:
  if (modal == 0) {
    ovl22_restore_default_vga_palette();
    ovl22_woodcut_display_flag = ((ovl22_woodcut_option_byte & 1) == 0) ? 1u : 0u;
  }

  ovl22_woodcut_palette_dest = 0;
  if (font != 0) {
    ovl22_free_far_storage(font);
  }
  ovl22_end_woodcut_assets();

  if (modal == 0) {
    init_display_and_redraw();
  }

  return result;
}
