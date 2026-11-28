/* Portable C89/C99 source for VROOMM overlay 10 (menu bar, drop-down groups,
 * items, and menu palette/font styles), lifted from src/overlays/ovl_10.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Module-private layout helpers (Ovl10TextStyle, Ovl10Dialog, Ovl10Group, and
 * Ovl10Item are defined in overlay_stubs.h). */
struct Ovl10Pattern {
  uint16_t word0;
  uint16_t word2;
  uint16_t word4;
  uint16_t word6;
};

struct Ovl10Surface {
  uint16_t height;
  uint16_t stride;
  uint8_t *pixels;
};

/* Resident screen surface descriptor (DS:0x2DA8). */
extern struct Ovl10Surface ovl10_screen_surface; /* DS:0x2DA8 */

/* Overlay 10 palette and character-classification globals. */
extern uint16_t ovl10_bar_background;           /* DS:0x149C */
extern uint16_t ovl10_bar_pattern_color;        /* DS:0x149E */
extern uint16_t ovl10_panel_background;         /* DS:0x14A0 */
extern uint16_t ovl10_panel_pattern_color;      /* DS:0x14A2 */
extern uint16_t ovl10_item_highlight;           /* DS:0x14A4 */
extern uint16_t ovl10_item_highlight_pattern;   /* DS:0x14A6 */
extern uint16_t ovl10_group_highlight;          /* DS:0x14A8 */
extern uint16_t ovl10_group_highlight_pattern;  /* DS:0x14AA */
extern uint16_t ovl10_panel_border;             /* DS:0x14AC */
extern uint16_t ovl10_item_normal;              /* DS:0x14AE */
extern uint16_t ovl10_item_solid;               /* DS:0x14B0 */
extern uint16_t ovl10_item_accent;              /* DS:0x14B2 */
extern uint16_t ovl10_bar_normal;               /* DS:0x14B4 */
extern uint16_t ovl10_bar_solid;                /* DS:0x14B6 */
extern uint16_t ovl10_bar_accent;               /* DS:0x14B8 */
extern struct Ovl10Pattern *ovl10_pattern;      /* DS:0x14BA */
extern uint8_t ovl10_palette_resource_name[];   /* DS:0x14BC */
extern uint8_t ovl10_char_class[256];           /* DS:0x27ED */

/* Typed resident / cross-overlay helpers used by overlay 10. */
extern void ovl10_solid_rect(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, struct Ovl10Surface *surface); /* 181F:00BA */
extern void ovl10_blit_tiled_region(struct Ovl10Surface *surface, const struct Ovl10Pattern *pattern, int16_t x, int16_t y, int16_t width, int16_t height, int16_t pattern_y, int16_t pattern_x); /* 181F:00C4 */
extern void ovl10_draw_rect_outline(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color, struct Ovl10Surface *surface); /* 181F:00CE */
extern void ovl10_present_rect(int16_t src_x, int16_t src_y, int16_t dst_x, int16_t height, int16_t width, int16_t dst_y); /* 181F:00E2 */
extern int16_t ovl10_render_font_string(struct Ovl10Surface *surface, int16_t x, int16_t y, int16_t spacing, const uint8_t *text, const uint8_t *font); /* 181F:01FA */
extern int16_t ovl10_calc_width(uint16_t spacing, const uint8_t *text, const uint8_t *font); /* 181F:0204 */
extern void ovl10_read_palette_pixel(uint16_t x, struct Ovl10Surface *sample_surface, uint16_t y, uint16_t sprite, void *resource); /* 181F:0254 */
extern void *ovl10_alloc_dialog_memory(int32_t size); /* 181F:029A */
extern void ovl10_wait_for_mouse_release(int16_t mode, int16_t running); /* 181F:045C */
extern void ovl10_report_invalid_bounds(int16_t message, int16_t severity, int16_t kind, int32_t y, int32_t x); /* 181F:0772 */
extern void *ovl10_pool_alloc(void *cursor, int32_t size); /* 181F:002C */
extern int16_t ovl10_free_far_block(void *block); /* 191F:01A8 */
extern void ovl10_init_memory_cursor(uint16_t kind, int32_t extent, void *block, void *cursor); /* 1A1F:0356 */
extern int16_t ovl10_save_screen_region(int32_t slot, struct Ovl10Surface *surface, int16_t height, int16_t width, int16_t top, int16_t left); /* 1A1F:0364 */
extern void *ovl10_load_palette_resource(uint16_t flags, uint8_t *name); /* 1A1F:0372 */
extern uint16_t ovl10_translate_scancode(uint16_t scan_code); /* 1A1F:0380 */
extern void ovl10_restore_screen_region(int16_t saved_region, int16_t flags, struct Ovl10Surface *surface, int16_t height, int16_t width, int16_t top, int16_t left); /* 1A1F:038A */

/* Forward declarations for intra-overlay calls. */
uint16_t ovl10_font_line_height(uint8_t *font);
void ovl10_init_text_style(struct Ovl10TextStyle *style, uint8_t *font, uint16_t spacing, uint16_t normal_color, uint16_t solid_color, uint16_t accent_color);
void ovl10_fill_rectangle(int16_t x, int16_t y, int16_t width, int16_t unused0, int16_t unused1, uint16_t pattern_color, uint16_t color, int16_t pattern_width, int16_t pattern_x, int16_t pattern_y, int16_t height, struct Ovl10Surface *surface);
int16_t ovl10_measure_label(struct Ovl10TextStyle *style, uint8_t *text);
int16_t ovl10_render_label(struct Ovl10TextStyle *style, uint8_t *text, int16_t x, int16_t y, int16_t solid);
uint16_t ovl10_label_hotkey(uint8_t *text);
struct Ovl10Dialog *ovl10_create_dialog(uint16_t pool_bytes, uint8_t *font);
struct Ovl10Group *ovl10_find_group(struct Ovl10Dialog *dialog, uint16_t id);
struct Ovl10Item *ovl10_find_item(struct Ovl10Dialog *dialog, uint16_t id);
void ovl10_set_group_disabled(struct Ovl10Dialog *dialog, uint16_t id, int16_t disabled);
void ovl10_set_item_disabled(struct Ovl10Dialog *dialog, uint16_t id, int16_t disabled);
void ovl10_enable_all_items(struct Ovl10Dialog *dialog);
void ovl10_set_item_hidden(struct Ovl10Dialog *dialog, uint16_t id, int16_t hidden);
void ovl10_show_all_items(struct Ovl10Dialog *dialog);
struct Ovl10Group *ovl10_append_group(struct Ovl10Dialog *dialog, uint8_t *label, uint16_t id, int16_t right_align);
struct Ovl10Item *ovl10_append_item(struct Ovl10Dialog *dialog, uint16_t group_id, uint8_t *label, uint16_t id);
void ovl10_draw_menu_bar(struct Ovl10Dialog *dialog, struct Ovl10Group *highlight, int16_t update_screen);
void ovl10_measure_group_bounds(struct Ovl10Group *group, int16_t *out_x, int16_t *out_y, int16_t *out_width, int16_t *out_height, int16_t *out_content_x, int16_t *out_content_y);
void ovl10_draw_group(struct Ovl10Group *group, struct Ovl10Item *highlight);
void ovl10_run_menu(struct Ovl10Group *group);
int16_t ovl10_mouse_select_group(int16_t activate, struct Ovl10Dialog *dialog);
int16_t ovl10_key_select_group(uint16_t scan_code, struct Ovl10Dialog *dialog);
uint16_t ovl10_key_select_item(uint16_t key, struct Ovl10Dialog *dialog);
void ovl10_load_menu_palette(void);

/* 1. ovl10_font_line_height (0000:0000) */
uint16_t ovl10_font_line_height(uint8_t *font) {
  uint16_t height = font[0];
  if (height == 6) {
    --height;
  }
  return height;
}

/* 2. ovl10_init_text_style (0000:0016) */
void ovl10_init_text_style(struct Ovl10TextStyle *style, uint8_t *font, uint16_t spacing, uint16_t normal_color, uint16_t solid_color, uint16_t accent_color) {
  style->spacing = (int16_t)spacing;
  style->normal_color = normal_color;
  style->solid_color = solid_color;
  style->accent_color = accent_color;
  style->font = font;
}

/* 3. ovl10_fill_rectangle (0000:004A) */
void ovl10_fill_rectangle(int16_t x, int16_t y, int16_t width, int16_t unused0, int16_t unused1, uint16_t pattern_color, uint16_t color, int16_t pattern_width, int16_t pattern_x, int16_t pattern_y, int16_t height, struct Ovl10Surface *surface) {
  (void)unused0;
  (void)unused1;
  (void)pattern_color;
  (void)pattern_width;
  if (ovl10_pattern != NULL && (uint8_t)color == 7) {
    ovl10_blit_tiled_region(surface, ovl10_pattern, x, y, width, height, pattern_y, pattern_x);
    return;
  }
  ovl10_solid_rect(x, y, width, (uint8_t)color, height, surface);
}

/* 4. ovl10_measure_label (0000:00AE) */
int16_t ovl10_measure_label(struct Ovl10TextStyle *style, uint8_t *text) {
  uint8_t local_text[80];
  uint8_t *separator;
  crt_far_strcpy(local_text, text);
  /* Remove the '~' accent marker before measuring the displayed label. */
  separator = crt_file_error_check(local_text, '~');
  if (separator != NULL) {
    crt_far_strcpy(separator, separator + 1);
  }
  return ovl10_calc_width((uint16_t)style->spacing, local_text, style->font);
}

/* 5. ovl10_render_label (0000:0104) */
int16_t ovl10_render_label(struct Ovl10TextStyle *style, uint8_t *text, int16_t x, int16_t y, int16_t solid) {
  uint8_t character[2];
  uint8_t *cursor;

  if (solid != 0) {
    set_font_colors((uint16_t)-1, style->solid_color, style->solid_color, style->solid_color);
    x = ovl10_render_font_string(&ovl10_screen_surface, x, y, style->spacing, text, style->font) + style->spacing;
    return x;
  }

  character[1] = 0;
  set_font_colors((uint16_t)-1, style->normal_color, style->normal_color, style->normal_color);
  cursor = text;
  while (*cursor != 0) {
    if (*cursor == '~') {
      set_font_colors((uint16_t)-1, style->accent_color, style->accent_color, style->accent_color);
      ++cursor;
      character[0] = *cursor;
      x = ovl10_render_font_string(&ovl10_screen_surface, x, y, style->spacing, character, style->font) + style->spacing;
      set_font_colors((uint16_t)-1, style->normal_color, style->normal_color, style->normal_color);
    } else {
      character[0] = *cursor;
      x = ovl10_render_font_string(&ovl10_screen_surface, x, y, style->spacing, character, style->font) + style->spacing;
    }
    ++cursor;
  }
  return x;
}

/* 6. ovl10_label_hotkey (0000:023E) */
uint16_t ovl10_label_hotkey(uint8_t *text) {
  uint8_t *last_tilde;
  uint8_t *first_tilde;
  uint16_t code = 0;

  last_tilde = crt_far_strrchr(text, '~');
  first_tilde = crt_far_strchr_and_helpers(text, '~');
  if (first_tilde != last_tilde) {
    if (first_tilde[1] == 'F' && (ovl10_char_class[last_tilde[1]] & 0x04) != 0) {
      code = 315;
      if (first_tilde[3] == '0') {
        code = 340;
        if (first_tilde[5] == '0') {
          code = 350;
        }
      }
      if (last_tilde[-1] == '1') {
        code = (uint16_t)(code + 9);
      } else {
        code = (uint16_t)(code + (int16_t)last_tilde[1] - '1');
      }
      return code;
    }
  }

  if (last_tilde != NULL) {
    uint8_t ch = last_tilde[1];
    if ((ovl10_char_class[ch] & 0x02) != 0) {
      return (uint16_t)(ch - 32);
    }
    return ch;
  }
  return code;
}

/* 7. ovl10_create_dialog (0000:02F6) */
struct Ovl10Dialog *ovl10_create_dialog(uint16_t pool_bytes, uint8_t *font) {
  struct Ovl10Dialog *dialog;
  struct Ovl10Dialog *result = NULL;
  int32_t alloc_size = (int32_t)sizeof(struct Ovl10Dialog) + (int32_t)(int16_t)pool_bytes;

  dialog = (struct Ovl10Dialog *)ovl10_alloc_dialog_memory(alloc_size);
  if (dialog == NULL) {
    return NULL;
  }

  ovl10_init_memory_cursor(40, (int32_t)(int16_t)pool_bytes, (uint8_t *)(dialog + 1), dialog->pool);
  dialog->first_group = NULL;
  dialog->group_count = 0;
  dialog->group_gap = 12;
  dialog->row_gap = 3;
  dialog->item_padding = 4;
  dialog->bar_y = 1;
  dialog->bar_text_inset = 1;
  dialog->bar_background = ovl10_bar_background;
  dialog->bar_pattern_color = ovl10_bar_pattern_color;
  ovl10_init_text_style(&dialog->bar_style, font, 0, ovl10_bar_normal, ovl10_bar_solid, ovl10_bar_accent);
  dialog->group_highlight = ovl10_group_highlight;
  dialog->group_highlight_pattern = ovl10_group_highlight_pattern;
  dialog->panel_background = ovl10_panel_background;
  dialog->panel_pattern_color = ovl10_panel_pattern_color;
  dialog->item_highlight = ovl10_item_highlight;
  dialog->item_highlight_pattern = ovl10_item_highlight_pattern;
  dialog->panel_border = ovl10_panel_border;
  ovl10_init_text_style(&dialog->item_style, font, 0, ovl10_item_normal, ovl10_item_solid, ovl10_item_accent);
  result = dialog;

  if (dialog != NULL && dialog != result) {
    ovl10_free_far_block(dialog);
  }
  return result;
}

/* 8. ovl10_find_group (0000:043E) */
struct Ovl10Group *ovl10_find_group(struct Ovl10Dialog *dialog, uint16_t id) {
  struct Ovl10Group *group = dialog->first_group;
  while (group != NULL) {
    if (group->id == id) {
      return group;
    }
    group = group->next;
  }
  return NULL;
}

/* 9. ovl10_find_item (0000:0484) */
struct Ovl10Item *ovl10_find_item(struct Ovl10Dialog *dialog, uint16_t id) {
  struct Ovl10Group *group = dialog->first_group;
  while (group != NULL) {
    struct Ovl10Item *item = group->first_item;
    while (item != NULL) {
      if (item->id == id) {
        return item;
      }
      item = item->next;
    }
    group = group->next;
  }
  return NULL;
}

/* 10. ovl10_set_group_disabled (0000:051A) */
void ovl10_set_group_disabled(struct Ovl10Dialog *dialog, uint16_t id, int16_t disabled) {
  struct Ovl10Group *group = ovl10_find_group(dialog, id);
  if (group == NULL) {
    return;
  }
  if (disabled != 0) {
    group->flags |= 1;
  } else {
    group->flags &= (uint16_t)~1;
  }
}

/* 11. ovl10_set_item_disabled (0000:0552) */
void ovl10_set_item_disabled(struct Ovl10Dialog *dialog, uint16_t id, int16_t disabled) {
  struct Ovl10Item *item = ovl10_find_item(dialog, id);
  if (disabled != 0) {
    item->flags |= 1;
  } else {
    item->flags &= (uint16_t)~1;
  }
}

/* 12. ovl10_enable_all_items (0000:0582) */
void ovl10_enable_all_items(struct Ovl10Dialog *dialog) {
  struct Ovl10Group *group = dialog->first_group;
  while (group != NULL) {
    struct Ovl10Item *item = group->first_item;
    while (item != NULL) {
      item->flags &= (uint16_t)~1;
      item = item->next;
    }
    group = group->next;
  }
}

/* 13. ovl10_set_item_hidden (0000:05C6) */
void ovl10_set_item_hidden(struct Ovl10Dialog *dialog, uint16_t id, int16_t hidden) {
  struct Ovl10Item *item = ovl10_find_item(dialog, id);
  if (hidden != 0) {
    item->flags |= 2;
  } else {
    item->flags &= (uint16_t)~2;
  }
}

/* 14. ovl10_show_all_items (0000:05F6) */
void ovl10_show_all_items(struct Ovl10Dialog *dialog) {
  struct Ovl10Group *group = dialog->first_group;
  while (group != NULL) {
    struct Ovl10Item *item = group->first_item;
    while (item != NULL) {
      item->flags &= (uint16_t)~2;
      item = item->next;
    }
    group = group->next;
  }
}

/* 15. ovl10_append_group (0000:063A) */
struct Ovl10Group *ovl10_append_group(struct Ovl10Dialog *dialog, uint8_t *label, uint16_t id, int16_t right_align) {
  int16_t next_left = 0;
  struct Ovl10Group *prev_group = NULL;
  struct Ovl10Group *cursor = dialog->first_group;
  struct Ovl10Group *group;
  uint16_t label_len;

  while (cursor != NULL) {
    next_left = (int16_t)(cursor->left + cursor->label_width);
    prev_group = cursor;
    cursor = cursor->next;
  }
  next_left = (int16_t)(next_left + dialog->group_gap);

  group = (struct Ovl10Group *)ovl10_pool_alloc(dialog->pool, (int32_t)sizeof(struct Ovl10Group));
  if (prev_group != NULL) {
    prev_group->next = group;
  } else {
    dialog->first_group = group;
  }

  group->prev = prev_group;
  group->next = NULL;
  group->first_item = NULL;
  group->item_count = 0;

  label_len = crt_far_strlen_and_helpers(label);
  group->label = (uint8_t *)ovl10_pool_alloc(dialog->pool, (int32_t)(uint32_t)(uint16_t)(label_len + 1));
  crt_far_strcpy(group->label, label);

  group->hotkey = ovl10_label_hotkey(label);
  group->panel_width = 10;
  group->left = next_left;
  group->label_width = (int16_t)(ovl10_measure_label(&dialog->bar_style, label) + (dialog->bar_text_inset << 1));
  if (right_align != 0) {
    group->left = (int16_t)(320 - group->label_width - dialog->group_gap);
  }
  group->parent = dialog;
  group->id = id;
  group->flags = 0;
  ++dialog->group_count;
  return group;
}

/* 16. ovl10_append_item (0000:07D6) */
struct Ovl10Item *ovl10_append_item(struct Ovl10Dialog *dialog, uint16_t group_id, uint8_t *label, uint16_t id) {
  struct Ovl10Group *group;
  struct Ovl10Item *prev_item = NULL;
  struct Ovl10Item *cursor;
  struct Ovl10Item *item;
  uint16_t label_len;
  int16_t width;

  group = ovl10_find_group(dialog, group_id);
  if (group == NULL) {
    return NULL;
  }

  cursor = group->first_item;
  while (cursor != NULL) {
    prev_item = cursor;
    cursor = cursor->next;
  }

  item = (struct Ovl10Item *)ovl10_pool_alloc(dialog->pool, (int32_t)sizeof(struct Ovl10Item));
  if (prev_item != NULL) {
    prev_item->next = item;
  } else {
    group->first_item = item;
  }

  item->prev = prev_item;
  item->next = NULL;
  item->flags = 0;

  label_len = crt_far_strlen_and_helpers(label);
  item->label = (uint8_t *)ovl10_pool_alloc(dialog->pool, (int32_t)(uint32_t)(uint16_t)(label_len + 1));
  crt_far_strcpy(item->label, label);

  if (label[0] == 0) {
    item->flags |= 1;
  }
  item->id = id;
  item->hotkey = ovl10_label_hotkey(label);

  width = (int16_t)(ovl10_measure_label(&dialog->item_style, label) + (dialog->item_padding << 1));
  if (width > group->panel_width) {
    group->panel_width = width;
  }
  ++group->item_count;
  return item;
}

/* 17. ovl10_draw_menu_bar (0000:093C) */
void ovl10_draw_menu_bar(struct Ovl10Dialog *dialog, struct Ovl10Group *highlight, int16_t update_screen) {
  int16_t bar_height;
  struct Ovl10Group *current_group;

  bar_height = (int16_t)(ovl10_font_line_height(dialog->bar_style.font) + dialog->bar_y + 1);
  ovl10_fill_rectangle(
      0, 0, 320, 0, 0,
      (uint8_t)dialog->bar_pattern_color,
      (uint8_t)dialog->bar_background,
      320, 0, 0, bar_height,
      &ovl10_screen_surface);

  current_group = dialog->first_group;
  while (current_group != NULL) {
    if ((current_group->flags & 1) == 0) {
      int16_t left_x = current_group->left;
      if (current_group == highlight) {
        int16_t hl_width = (int16_t)((dialog->bar_text_inset << 1) + current_group->label_width);
        ovl10_fill_rectangle(
            left_x, 0, hl_width, 0, 0,
            (uint8_t)dialog->group_highlight_pattern,
            (uint8_t)dialog->group_highlight,
            320, 0, 0, bar_height,
            &ovl10_screen_surface);
      }
      ovl10_render_label(
          &dialog->bar_style,
          current_group->label,
          (int16_t)(dialog->bar_text_inset + left_x),
          dialog->bar_y,
          0);
    }
    current_group = current_group->next;
  }

  if (update_screen != 0) {
    ovl10_present_rect(0, 0, 0, bar_height, 320, 0);
  }
}

/* 18. ovl10_measure_group_bounds (0000:0A64) */
void ovl10_measure_group_bounds(struct Ovl10Group *group, int16_t *out_x, int16_t *out_y, int16_t *out_width, int16_t *out_height, int16_t *out_content_x, int16_t *out_content_y) {
  struct Ovl10Dialog *parent = group->parent;
  struct Ovl10Item *item;
  int16_t visible_items = 0;
  int16_t width;
  int16_t height;
  int16_t right_edge;
  int16_t bottom_edge;

  *out_x = group->left;
  *out_y = (int16_t)(ovl10_font_line_height(parent->bar_style.font) + parent->bar_y + 3);

  item = group->first_item;
  while (item != NULL) {
    if ((item->flags & 2) == 0) {
      ++visible_items;
    }
    item = item->next;
  }

  width = (int16_t)(group->panel_width + 2);
  *out_width = width;
  right_edge = (int16_t)(width + *out_x - 1);

  height = (int16_t)(((int16_t)ovl10_font_line_height(parent->item_style.font) + parent->row_gap) * visible_items + parent->row_gap + 2);
  *out_height = height;
  bottom_edge = (int16_t)(height + *out_y - 1);

  if (right_edge >= 318) {
    *out_x = (int16_t)(*out_x + (317 - right_edge));
  }
  if (bottom_edge >= 198) {
    *out_y = (int16_t)(*out_y + (199 - bottom_edge));
  }

  *out_content_x = (int16_t)(*out_x + 1);
  *out_content_y = (int16_t)(parent->row_gap + *out_y + 1);

  if (*out_x < 0 || *out_y < 0) {
    ovl10_report_invalid_bounds(-80, 2, 40, (int32_t)*out_y, (int32_t)*out_x);
  }
}

/* 19. ovl10_draw_group (0000:0B7A) */
void ovl10_draw_group(struct Ovl10Group *group, struct Ovl10Item *highlight) {
  struct Ovl10Dialog *dialog = group->parent;
  struct Ovl10Item *item;
  int16_t outer_x, outer_y, outer_width, outer_height;
  int16_t inner_x, inner_y, inner_width;
  int16_t item_x, item_y;

  ovl10_measure_group_bounds(group, &outer_x, &outer_y, &outer_width, &outer_height, &inner_x, &inner_y);

  ovl10_draw_rect_outline(
      outer_x,
      outer_y,
      (int16_t)(outer_x + outer_width - 1),
      (int16_t)(outer_y + outer_height - 1),
      (uint8_t)dialog->panel_border,
      &ovl10_screen_surface);

  inner_x = (int16_t)(outer_x + 1);
  inner_y = (int16_t)(outer_y + 1);
  inner_width = (int16_t)(outer_width - 2);

  ovl10_fill_rectangle(
      inner_x, inner_y, inner_width, 0, 0,
      (uint8_t)dialog->panel_pattern_color,
      (uint8_t)dialog->panel_background,
      outer_width, outer_y, outer_x,
      (int16_t)(outer_height - 2),
      &ovl10_screen_surface);

  item = group->first_item;
  item_x = (int16_t)(inner_x + dialog->item_padding);
  item_y = (int16_t)(inner_y + dialog->row_gap);

  while (item != NULL) {
    if ((item->flags & 2) == 0) {
      if (item == highlight) {
        int16_t hl_height = (int16_t)(ovl10_font_line_height(dialog->item_style.font) + 2);
        ovl10_fill_rectangle(
            (int16_t)(inner_x + 1),
            (int16_t)(item_y - 1),
            (int16_t)(group->panel_width - 2),
            0, 0,
            (uint8_t)dialog->item_highlight_pattern,
            (uint8_t)dialog->item_highlight,
            outer_width, outer_y, outer_x,
            hl_height,
            &ovl10_screen_surface);
      }

      if (item->label[0] == 0) {
        int16_t separator_y = (int16_t)(((int16_t)ovl10_font_line_height(dialog->item_style.font) >> 1) + item_y);
        ovl10_solid_rect(inner_x, separator_y, inner_width, (uint8_t)dialog->item_style.normal_color, 1, &ovl10_screen_surface);
      } else {
        ovl10_render_label(&dialog->item_style, item->label, item_x, item_y, (int16_t)(item->flags & 1));
      }

      item_y = (int16_t)(item_y + (int16_t)ovl10_font_line_height(dialog->item_style.font) + dialog->row_gap);
    }
    item = item->next;
  }

  ovl10_present_rect(outer_x, outer_y, outer_x, outer_height, outer_width, outer_y);
}

/* 20. ovl10_run_menu (0000:0D94) */
void ovl10_run_menu(struct Ovl10Group *group) {
  struct Ovl10Dialog *dialog = group->parent;
  struct Ovl10Item *selection = NULL;
  struct Ovl10Group *hit_group;
  struct Ovl10Item *walk;
  int16_t left, top, width, height, content_x, content_y;
  int16_t item_stride, item_y;
  int16_t running = 1;
  int16_t group_changed;
  int16_t redraw;
  int16_t saved_region;
  int16_t mouse_mode;
  int16_t mouse_started = 0;
  int16_t alt_before;
  int16_t alt_now;
  int16_t hit;
  int16_t key;

  alt_before = (int16_t)(read_bios_shift_keys() & 8);

  do {
    group_changed = 0;
    redraw = 1;
    if (group->first_item == NULL) {
      break;
    }

    ovl10_draw_menu_bar(dialog, group, 1);
    ovl10_measure_group_bounds(group, &left, &top, &width, &height, &content_x, &content_y);
    item_stride = (int16_t)(ovl10_font_line_height(dialog->item_style.font) + dialog->row_gap);
    saved_region = ovl10_save_screen_region(-8, &ovl10_screen_surface, height, width, top, left);
    mouse_mode = mouse_previous_buttons;
    if (mouse_mode == 0) {
      selection = group->first_item;
    }

    do {
      select_music_for_state();
      poll_mouse_input_state();

      if (mouse_any_event != 0) {
        int16_t bar_bottom = (int16_t)(ovl10_font_line_height(dialog->bar_style.font) + dialog->bar_y + 1);
        hit = 0;
        hit_group = NULL;

        if (bar_bottom >= mouse_y) {
          hit_group = dialog->first_group;
          while (hit_group != NULL && hit == 0) {
            int16_t group_right = (int16_t)(hit_group->left + hit_group->label_width);
            if (group_right >= mouse_x && (hit_group->flags & 1) == 0) {
              if (hit_group != group) {
                hit = 1;
              } else {
                hit_group = NULL;
              }
            } else {
              hit_group = hit_group->next;
            }
          }
        }

        if (hit != 0) {
          group = hit_group;
          group_changed = 1;
          mouse_started = 0;
        } else if (mouse_y < top || (int16_t)(top + height - 1) < mouse_y ||
                   mouse_x < left || (int16_t)(left + width - 1) < mouse_x) {
          redraw = 1;
          selection = NULL;
          mouse_started = 0;
        } else {
          walk = group->first_item;
          hit = 0;
          item_y = content_y;
          while (hit == 0 && walk != NULL) {
            uint16_t flags = walk->flags;
            if ((flags & 2) == 0) {
              if ((int16_t)(item_y - 1) <= mouse_y &&
                  (int16_t)(item_y + item_stride - 1) > mouse_y &&
                  (flags & 1) == 0 &&
                  walk->label[0] != 0) {
                selection = walk;
                hit = 1;
                redraw = 1;
                mouse_started = 0;
              }
              item_y = (int16_t)(item_y + item_stride);
            }
            walk = walk->next;
          }
        }
      }

      if (keyboard_buffer_has_key() != 0 && running != 0 && group_changed == 0) {
        key = read_key();
        if (key < 256 && (ovl10_char_class[(uint8_t)key] & 2) != 0) {
          key = (int16_t)(key - 32);
        }
        mouse_started = 0;

        if (key == '8' || key == 328) {
          /* Up arrow / numpad 8: previous enabled visible non-separator item. */
          int16_t wrapped = 0;
          int16_t visited = 0;
          do {
            if (selection != NULL) {
              selection = selection->prev;
            }
            if (selection == NULL) {
              selection = group->first_item;
              while (selection->next != NULL) {
                selection = selection->next;
              }
              if (visited != 0) {
                wrapped = 1;
              }
              visited = 1;
            }
          } while (((selection->flags & 3) != 0 || selection->label[0] == 0) && wrapped == 0);
          redraw = 1;
        } else if (key == '2' || key == 336) {
          /* Down arrow / numpad 2: next enabled visible non-separator item. */
          int16_t wrapped = 0;
          int16_t visited = 0;
          do {
            if (selection != NULL) {
              selection = selection->next;
            }
            if (selection == NULL) {
              selection = group->first_item;
              if (visited != 0) {
                wrapped = 1;
              }
              visited = 1;
            }
          } while (((selection->flags & 3) != 0 || selection->label[0] == 0) && wrapped == 0);
          redraw = 1;
        } else if (key == 331) {
          /* Left arrow: previous enabled group. */
          do {
            group = group->prev;
            if (group == NULL) {
              group = dialog->first_group;
              while (group->next != NULL) {
                group = group->next;
              }
            }
          } while ((group->flags & 1) != 0);
          group_changed = 1;
        } else if (key == 333) {
          /* Right arrow: next enabled group. */
          do {
            group = group->next;
            if (group == NULL) {
              group = dialog->first_group;
            }
          } while ((group->flags & 1) != 0);
          group_changed = 1;
        } else if (key == 13) {
          /* Enter: confirm current selection. */
          running = 0;
        } else if (key == 27) {
          /* Escape: cancel selection. */
          running = 0;
          selection = NULL;
        } else {
          /* Search current group items for matching hotkey. */
          hit = 0;
          walk = group->first_item;
          while (hit == 0 && walk != NULL) {
            if (walk->hotkey == (uint16_t)key && (walk->flags & 3) == 0) {
              hit = 1;
            } else {
              walk = walk->next;
            }
          }
          if (hit != 0) {
            selection = walk;
            running = 0;
            redraw = 1;
          }
        }
      }

      alt_now = (int16_t)(read_bios_shift_keys() & 8);
      if (mouse_started != 0 && alt_now == 0) {
        if (alt_before == 0) {
          running = 0;
        }
        alt_before = 0;
      }
      if (alt_now != 0 && redraw == 0 && group_changed == 0) {
        mouse_started = 1;
      } else {
        mouse_started = 0;
      }

      if (redraw != 0 && group_changed == 0) {
        ovl10_draw_group(group, selection);
        redraw = 0;
      }

      if (mouse_click_event != 0) {
        if (selection != NULL) {
          running = 0;
          mouse_mode = 0;
        } else {
          if (mouse_mode != 0) {
            int16_t bar_bottom = (int16_t)(ovl10_font_line_height(dialog->bar_style.font) + dialog->bar_y + 1);
            if (bar_bottom >= mouse_y) {
              mouse_mode = 0;
            } else {
              running = 0;
              mouse_mode = 0;
            }
          } else {
            running = 0;
            mouse_mode = 0;
          }
        }
      }

      ovl10_wait_for_mouse_release(0, running);
    } while (running != 0 && group_changed == 0);

    ovl10_restore_screen_region(saved_region, -1, &ovl10_screen_surface, height, width, top, left);
    ovl10_present_rect(left, top, left, height, width, top);
  } while (running != 0);

  if (group->first_item != NULL) {
    if (selection != NULL) {
      dialog->selection = selection->id;
    } else {
      dialog->selection = 0;
    }
  }

  set_music_driver();
  ovl10_draw_menu_bar(dialog, NULL, 1);
}

/* 21. ovl10_mouse_select_group (0000:13AC) */
int16_t ovl10_mouse_select_group(int16_t activate, struct Ovl10Dialog *dialog) {
  int16_t result = 0;
  int16_t bar_bottom;
  struct Ovl10Group *group;
  int16_t found = 0;

  dialog->selection = 0;
  if (mouse_new_press == 0) {
    return result;
  }

  bar_bottom = (int16_t)(dialog->bar_y + ovl10_font_line_height(dialog->bar_style.font) + 1);
  if (bar_bottom < mouse_y) {
    return result;
  }

  group = dialog->first_group;
  while (group != NULL && found == 0) {
    if ((int16_t)(group->left + group->label_width) >= mouse_x && (group->flags & 1) == 0) {
      found = 1;
    } else {
      group = group->next;
    }
  }

  if (found != 0) {
    result = 1;
    if (activate != 0) {
      ovl10_run_menu(group);
    }
  }
  return result;
}

/* 22. ovl10_key_select_group (0000:144A) */
int16_t ovl10_key_select_group(uint16_t scan_code, struct Ovl10Dialog *dialog) {
  struct Ovl10Group *group = dialog->first_group;
  uint16_t ascii_key;
  int16_t found = 0;
  int16_t result = 0;

  dialog->selection = 0;
  ascii_key = ovl10_translate_scancode(scan_code);
  if (ascii_key != scan_code) {
    while (group != NULL && found == 0) {
      if (group->hotkey == ascii_key && (group->flags & 1) == 0) {
        found = 1;
      } else {
        group = group->next;
      }
    }
  }

  if (found != 0) {
    ovl10_run_menu(group);
    result = 1;
  }
  set_music_driver();
  return result;
}

/* 23. ovl10_key_select_item (0000:14DE) */
uint16_t ovl10_key_select_item(uint16_t key, struct Ovl10Dialog *dialog) {
  struct Ovl10Group *group = dialog->first_group;
  struct Ovl10Item *selected_item = NULL;
  int16_t found = 0;
  uint16_t result = 0;

  dialog->selection = 0;
  while (group != NULL && found == 0) {
    if ((group->flags & 1) == 0) {
      struct Ovl10Item *item = group->first_item;
      while (item != NULL && found == 0) {
        if (item->hotkey == key && (item->flags & 3) == 0) {
          found = 1;
          selected_item = item;
        } else {
          item = item->next;
        }
      }
    }
    group = group->next;
  }

  if (found != 0 && selected_item != NULL) {
    result = selected_item->id;
    dialog->selection = result;
  }
  return result;
}

/* 24. ovl10_load_menu_palette (0000:15A4) */
void ovl10_load_menu_palette(void) {
  uint8_t color_sample = 0;
  struct Ovl10Surface sample_surface;
  void *resource;

  sample_surface.height = 1;
  sample_surface.stride = 1;
  sample_surface.pixels = &color_sample;

  resource = ovl10_load_palette_resource(0, ovl10_palette_resource_name);
  if (resource == NULL) {
    return;
  }

  ovl10_read_palette_pixel(1, &sample_surface, 0, 0, resource);
  ovl10_bar_background = color_sample;
  ovl10_panel_background = color_sample;

  ovl10_read_palette_pixel(2, &sample_surface, 0, 0, resource);
  ovl10_bar_pattern_color = color_sample;
  ovl10_panel_pattern_color = color_sample;

  ovl10_read_palette_pixel(3, &sample_surface, 0, 0, resource);
  ovl10_group_highlight = color_sample;
  ovl10_item_highlight = color_sample;

  ovl10_read_palette_pixel(4, &sample_surface, 0, 0, resource);
  ovl10_group_highlight_pattern = color_sample;
  ovl10_item_highlight_pattern = color_sample;

  ovl10_read_palette_pixel(5, &sample_surface, 0, 0, resource);
  ovl10_bar_normal = color_sample;
  ovl10_item_normal = color_sample;

  ovl10_read_palette_pixel(6, &sample_surface, 0, 0, resource);
  ovl10_bar_accent = color_sample;
  ovl10_item_accent = color_sample;

  ovl10_read_palette_pixel(7, &sample_surface, 0, 0, resource);
  ovl10_bar_normal = color_sample;
  ovl10_item_solid = color_sample;

  ovl10_free_far_block(resource);
}
