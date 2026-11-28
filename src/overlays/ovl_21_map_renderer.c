/* Portable C89/C99 source for VROOMM overlay 21 (map & minimap rendering).
 * Lifted faithfully from src/overlays/ovl_21.casm (all 52 functions). */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* =========================================================================
 * Module-private structures
 * ========================================================================= */

struct Ovl21NationMapView {
  int16_t x;
  int16_t y;
  int16_t zoom;
};

struct Ovl21RenderSurface {
  uint16_t height;
  uint16_t stride;
  uint8_t *pixels;
};

struct Ovl21UnitTypeArtwork {
  uint8_t reserved_00[2];
  uint8_t artwork_id;
  uint8_t reserved_03[11];
};

struct Ovl21PlayerNameRecord {
  uint8_t name[24];
  uint8_t status_pad;
  uint8_t status_byte;
  uint8_t reserved_1a[26];
};

/* =========================================================================
 * External DS symbols (typed, zero raw address casts)
 * ========================================================================= */

extern int8_t ovl21_neighbor_dx4[4];                  /* DS:0x00A8 */
extern int8_t ovl21_neighbor_dy4[4];                  /* DS:0x00AE */
extern int8_t ovl21_neighbor_dx8[8];                  /* DS:0x00B4 */
extern int8_t ovl21_neighbor_dy8[8];                  /* DS:0x00BE */

extern int16_t ovl21_local_map_layers;                /* DS:0x015A */
extern uint8_t *ovl21_terrain_layer;                  /* DS:0x015C */
extern uint8_t *ovl21_feature_layer;                  /* DS:0x0160 */
extern uint8_t *ovl21_visibility_layer;               /* DS:0x0168 */
extern uint8_t *ovl21_tile_sheet;                     /* DS:0x016C */
extern uint8_t *ovl21_sprite_sheet;                   /* DS:0x0174 */
extern int16_t ovl21_cursor_tile_x;                   /* DS:0x017C */
extern int16_t ovl21_cursor_tile_y;                   /* DS:0x017E */
extern int16_t ovl21_map_zoom;                        /* DS:0x0184 */
extern int16_t ovl21_map_scale;                       /* DS:0x0186 */
extern int16_t ovl21_map_margin;                      /* DS:0x0188 */
extern int16_t ovl21_map_dirty_flag;                  /* DS:0x018A */
extern int16_t ovl21_hide_resources;                  /* DS:0x018E */

extern int16_t ovl21_render_busy;                     /* DS:0x0826 */
extern uint8_t ovl21_render_suppressed;               /* DS:0x0828 */
extern struct Ovl21RenderSurface *ovl21_minimap_texture; /* DS:0x082C */
extern uint8_t ovl21_nation_colors[16];               /* DS:0x0848 */
extern int16_t ovl21_colony_render_mode;              /* DS:0x0890 */
extern uint8_t *ovl21_font_height_ptr;                /* DS:0x089E */

extern int16_t ovl21_active_unit_render_state;        /* DS:0x1EA2 */
extern uint8_t ovl21_sprite_offset_x;                 /* DS:0x1EA4 */
extern uint8_t ovl21_sprite_offset_y;                 /* DS:0x1EA5 */

extern uint8_t ovl21_coast_quadrants[4];              /* DS:0x2D24 */
extern struct Ovl21RenderSurface ovl21_minimap_surface; /* DS:0x2DA8 */

extern struct Ovl21UnitTypeArtwork ovl21_unit_artwork[23]; /* DS:0x5230 */
extern int16_t ovl21_cursor_game_mode;                /* DS:0x5390 */
extern uint16_t ovl21_active_nation_word;             /* DS:0x5394 */
extern uint16_t ovl21_view_nation_word;               /* DS:0x5396 */
extern int16_t ovl21_reveal_all;                      /* DS:0x53A2 */
extern struct Ovl21PlayerNameRecord ovl21_player_records[4]; /* DS:0x5426 */
extern int16_t ovl21_tile_pixel_width;                /* DS:0x5AD4 */

extern int16_t ovl21_tile_pixel_height;               /* DS:0x8326 */
extern int16_t ovl21_grid_offset_x;                   /* DS:0x832A */
extern int16_t ovl21_grid_offset_y;                   /* DS:0x832C */
extern int16_t ovl21_map_animation_x;                 /* DS:0x8338 */
extern int16_t ovl21_map_animation_y;                 /* DS:0x833A */
extern struct Ovl21RenderSurface ovl21_map_surface;   /* DS:0x839E */
extern int16_t ovl21_map_buffer_width;                /* DS:0x8548 */
extern int16_t ovl21_map_buffer_height;               /* DS:0x854A */
extern uint16_t ovl21_map_pixel_width;                /* DS:0x8550 */
extern uint16_t ovl21_map_pixel_height;               /* DS:0x8552 */

extern struct Ovl21NationMapView ovl21_nation_view_records[4]; /* DS:0x948E */
extern int16_t ovl21_minimap_top;                     /* DS:0x9CCA */
extern int16_t ovl21_minimap_left;                    /* DS:0x9CCC */

extern uint8_t ovl21_minimap_colors[29];              /* DS:0xA576 */
extern uint8_t ovl21_minimap_palette_bank1[8];        /* DS:0xA57E */
extern uint8_t ovl21_minimap_palette_bank2[8];        /* DS:0xA586 */
extern uint8_t *ovl21_feature_cursor;                 /* DS:0xA594 */
extern uint8_t *ovl21_terrain_cursor;                 /* DS:0xA598 */
extern uint8_t *ovl21_visibility_cursor;              /* DS:0xA59C */
extern int16_t ovl21_current_tile_x;                  /* DS:0xA5A0 */
extern int16_t ovl21_current_tile_y;                  /* DS:0xA5A2 */
extern int16_t ovl21_tile_pixel_x;                    /* DS:0xA5A4 */
extern int16_t ovl21_tile_pixel_y;                    /* DS:0xA5A6 */
extern uint16_t ovl21_tile_checker_phase;             /* DS:0xA5A8 */

extern uint8_t ovl21_view_mask;                       /* DS:0xA89E */
extern uint8_t ovl21_current_features;                /* DS:0xA89F */
extern uint8_t ovl21_current_visibility;              /* DS:0xA8A0 */
extern uint8_t ovl21_current_terrain;                 /* DS:0xA8A1 */
extern uint8_t ovl21_normalized_terrain;              /* DS:0xA8A2 */
extern uint8_t ovl21_land_neighbor_count;             /* DS:0xA8A3 */
extern uint8_t ovl21_neighbor_min;                    /* DS:0xA8A4 */
extern uint8_t ovl21_neighbor_max;                    /* DS:0xA8A5 */
extern uint8_t ovl21_land_neighbor_mask;              /* DS:0xA8A6 */

/* =========================================================================
 * External resident / cross-overlay helpers (clean portable prototypes)
 * ========================================================================= */

extern int16_t ovl21_clamp_value(int16_t value, int16_t min_val, int16_t max_val); /* 181F:035C */
extern uint8_t *ovl21_terrain_ptr_at(int16_t x, int16_t y);                        /* 181F:070E screen_ptr_a */
extern uint8_t *ovl21_feature_ptr_at(int16_t x, int16_t y);                        /* 181F:0740 screen_ptr_b */
extern uint8_t *ovl21_owner_ptr_at(int16_t x, int16_t y);                          /* 181F:06A0 screen_ptr_c */
extern uint8_t *ovl21_visibility_ptr_at(int16_t x, int16_t y);                     /* 181F:0736 screen_ptr_d */
extern uint8_t *ovl21_surface_pixel_ptr(struct Ovl21RenderSurface *surface, int16_t x, int16_t y); /* 181F:0290 */
extern void ovl21_fill_rect_solid(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, struct Ovl21RenderSurface *surface); /* 181F:00BA */
extern void ovl21_blit_tiled_region(struct Ovl21RenderSurface *dst, struct Ovl21RenderSurface *src, int16_t dst_x, int16_t dst_y, int16_t width, int16_t height, int16_t src_x, int16_t src_y); /* 181F:00C4 */
extern void ovl21_draw_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, struct Ovl21RenderSurface *surface); /* 181F:00CE */
extern void ovl21_clear_map_surface_pixels(uint16_t src_x, uint16_t src_y, uint16_t dst_x, uint16_t height, uint16_t width, uint16_t dst_y); /* 181F:00E2 */
extern void ovl21_draw_centered_text(const uint8_t *text, int16_t x, uint16_t width, int16_t y, uint16_t color); /* 181F:0100 */
extern void ovl21_draw_sprite_clipped(int16_t sprite, struct Ovl21RenderSurface *surface, int16_t x, int16_t y, uint8_t *sheet); /* 181F:0254 */
extern void ovl21_copy_tile_16x16(uint8_t *sheet, int16_t tile, struct Ovl21RenderSurface *surface, int16_t x, int16_t y); /* 181F:025E */
extern void ovl21_copy_tile_16x16_masked(uint8_t *sheet, int16_t tile, struct Ovl21RenderSurface *surface, int16_t x, int16_t y); /* 181F:0268 */
extern void ovl21_copy_tile_scaled(uint8_t *sheet, int16_t tile, struct Ovl21RenderSurface *surface, int16_t x, int16_t y, int16_t zoom); /* 181F:0272 */
extern void ovl21_copy_tile_scaled_masked(uint8_t *sheet, int16_t tile, struct Ovl21RenderSurface *surface, int16_t x, int16_t y, int16_t zoom); /* 181F:0286 */
extern void ovl21_render_colony_tile(int16_t colony_index, int16_t pixel_x, int16_t pixel_y, int16_t show_name, int16_t show_pop, int16_t scale, struct Ovl21RenderSurface *surface); /* 181F:02A8 */
extern void ovl21_render_tribe_tile(int16_t tribe_index, int16_t pixel_x, int16_t pixel_y, int16_t scale, struct Ovl21RenderSurface *surface); /* 181F:02B2 */
extern void ovl21_render_unit_at_pixel(int16_t unit, int16_t flags, int16_t x, int16_t scale, int16_t width, int16_t y); /* 181F:02BC */
extern void ovl21_draw_sprite_scaled(int16_t sprite, struct Ovl21RenderSurface *surface, int16_t x, int16_t scale, int16_t y, uint8_t *sheet); /* 181F:02F8 */
extern void ovl21_copy_surface_rect(int16_t dst_x, int16_t src_y, int16_t src_x, int16_t height, int16_t width, int16_t dst_y, struct Ovl21RenderSurface *dst, struct Ovl21RenderSurface *src); /* 181F:033A */
extern void ovl21_fill_surface_color(uint8_t color, struct Ovl21RenderSurface *surface); /* 181F:0484 */
extern int16_t ovl21_unit_damage_check(int16_t unit);                              /* 181F:0966 */
extern void ovl21_blit_sprite_variant_scaled(int16_t sprite, struct Ovl21RenderSurface *surface, int16_t x, int16_t scale, int16_t y, uint8_t *sheet); /* 1A1F:0984 */
extern void ovl21_blit_sprite_variant_clipped(int16_t sprite, struct Ovl21RenderSurface *surface, int16_t x, int16_t y, uint8_t *sheet); /* 1A1F:098E */
extern int16_t ovl21_find_unit_list_tail(int16_t unit_index);                      /* 181F:02EE */
extern int16_t ovl21_get_unit_prev_idx(int16_t unit_index);                        /* 181F:02E4 */

/* =========================================================================
 * Forward declarations for intra-module functions
 * ========================================================================= */

uint8_t sample_sprite_color(int16_t sprite);
uint8_t sample_tile_color(int16_t tile);
void initialize_minimap_colors(void);
int16_t minimap_return_zero(void);
void center_minimap_on_cursor(void);
void update_minimap_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t nation, int16_t force_white);
void update_minimap_full(int16_t nation);
void update_minimap_dirty_region(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present, int16_t nation, int16_t force_white);
void draw_minimap(int16_t present, int16_t nation);
void center_minimap(void);
void clip_viewport_edges(int16_t *left, int16_t *top, int16_t *right, int16_t *bottom);
void clip_viewport_rectangle(int16_t *left, int16_t *top, int16_t *width, int16_t *height);
void copy_map_rectangle_to_minimap(int16_t x, int16_t y, int16_t width, int16_t height);
void copy_map_to_display(void);
void present_map_tiles_pseudorandomly(void);
void clear_map_surface(void);
void present_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height);
void draw_tribes_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height);
void draw_visible_tribes(void);
void draw_colonies_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height);
void draw_visible_colonies(void);
int16_t select_unit_stack_artwork(int16_t unit_index, int16_t is_active, int16_t force_draw, int16_t *out_has_stack);
void draw_unit_at_tile(int16_t unit_index, int16_t mode, int16_t include_colonies);
void refresh_active_unit(int16_t refresh);
void draw_active_unit_at_tile(int16_t unit_index);
void refresh_units_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height);
void redraw_visible_rectangle(void);
void redraw_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present);
void redraw_entire_map(int16_t present);
void redraw_active_unit_tile(int16_t refresh);
void save_nation_map_view(void);
void restore_nation_map_view(void);
void calculate_viewport_geometry(void);
uint16_t compute_coast_adjacency(void);
void accumulate_neighbor_in_range(int16_t offset, uint16_t weight);
uint16_t terrain_neighbor_range_mask(uint16_t lower, uint16_t upper, int16_t row);
uint16_t terrain_neighbor_mask(uint16_t terrain_mask, int16_t tile_y);
uint16_t terrain_neighbor_kind_mask(uint16_t terrain_kind, int16_t tile_y);
uint16_t terrain_at_offset(int16_t unused, int16_t offset);
uint16_t feature_neighbor_mask(uint16_t terrain_mask, int16_t tile_y);
uint16_t feature_neighbor_bit_mask(uint16_t terrain_mask, int16_t tile_y);
uint16_t terrain_transition_mask(uint16_t terrain_mask, int16_t tile_y);
void draw_current_tile_sprite(uint16_t sprite);
void draw_current_tile_artwork(uint16_t sprite);
void draw_current_tile_sprite_variant(uint16_t sprite);
void draw_current_tile_masked(uint16_t sprite);
void draw_terrain_transitions(int16_t transition_mode, int16_t is_water_tile, int16_t allow_water_transition);
void paint_map_tile(uint16_t is_hidden_arg);
void render_clipped_tile_rectangle(int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t nation, int16_t height);
void render_viewport_for_nation(int16_t nation);
void refresh_map_with_dirty_flag(int16_t dirty);
void reset_tile_visitors(void);

/* =========================================================================
 * Functions (in original module order)
 * ========================================================================= */

/* ovl_21 +0x0000 */
uint8_t sample_sprite_color(int16_t sprite) {
  uint8_t pixels[256];
  struct Ovl21RenderSurface surface;
  surface.height = 16;
  surface.stride = 16;
  surface.pixels = pixels;
  ovl21_draw_sprite_clipped(sprite, &surface, 0, 0, ovl21_sprite_sheet);
  return pixels[136];
}

/* ovl_21 +0x0034 */
uint8_t sample_tile_color(int16_t tile) {
  uint8_t pixels[256];
  struct Ovl21RenderSurface surface;
  surface.height = 16;
  surface.stride = 16;
  surface.pixels = pixels;
  ovl21_copy_tile_16x16(ovl21_tile_sheet, tile, &surface, 0, 0);
  return pixels[136];
}

/* ovl_21 +0x0068 */
void initialize_minimap_colors(void) {
  int16_t color;
  for (color = 0; color < 8; ++color) {
    ovl21_minimap_colors[color] = sample_tile_color(color);
    ovl21_minimap_palette_bank2[color] = sample_tile_color(color);
    ovl21_minimap_palette_bank1[color] = sample_tile_color(color);
  }
  ovl21_minimap_colors[24] = sample_tile_color(24);
  ovl21_minimap_colors[25] = sample_tile_color(25);
  ovl21_minimap_colors[26] = sample_tile_color(26);
  ovl21_minimap_colors[27] = sample_sprite_color(33);
  ovl21_minimap_colors[28] = sample_sprite_color(49);
}

/* ovl_21 +0x00D4 */
int16_t minimap_return_zero(void) {
  return 0;
}

/* ovl_21 +0x00D8 */
void center_minimap_on_cursor(void) {
  ovl21_minimap_top = (int16_t)(ovl21_cursor_tile_y - 19);
  ovl21_minimap_left = (int16_t)(ovl21_cursor_tile_x - 28);
  ovl21_minimap_left = ovl21_clamp_value(ovl21_minimap_left, 1, (int16_t)(map_size_x - 57));
  ovl21_minimap_top = ovl21_clamp_value(ovl21_minimap_top, 1, (int16_t)(map_size_y - 40));
}

/* ovl_21 +0x0118 */
void update_minimap_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t nation, int16_t force_white) {
  uint16_t vis_mask;
  uint8_t *terrain_ptr;
  uint8_t *feature_ptr;
  uint8_t *vis_ptr;
  uint8_t *owner_ptr;
  uint8_t *dest_ptr;
  int16_t map_stride;
  int16_t surface_stride;
  int16_t row;
  int16_t col;

  if (nation >= 0) {
    vis_mask = (uint16_t)(16u << (uint8_t)nation);
  } else {
    vis_mask = 0;
  }

  terrain_ptr = ovl21_terrain_ptr_at(x, y);
  feature_ptr = ovl21_feature_ptr_at(x, y);
  vis_ptr = ovl21_visibility_ptr_at(x, y);
  owner_ptr = ovl21_owner_ptr_at(x, y);
  dest_ptr = ovl21_surface_pixel_ptr(
      &ovl21_minimap_surface,
      (int16_t)(x - ovl21_minimap_left + 0xFC),
      (int16_t)(y - ovl21_minimap_top + 9));

  map_stride = (int16_t)map_size_x;
  surface_stride = (int16_t)ovl21_minimap_surface.stride;

  for (row = 0; row < height; ++row) {
    for (col = 0; col < width; ++col) {
      uint8_t terrain = *terrain_ptr++;
      uint8_t owner_byte = *owner_ptr++;
      uint8_t feature = *feature_ptr++;
      uint8_t visibility = *vis_ptr++;
      uint8_t color;

      if (force_white != 0) {
        color = 15;
      } else if (vis_mask != 0 && ((uint16_t)visibility & vis_mask) == 0) {
        color = 0;
      } else {
        color = 0;
        if ((feature & 0x02) != 0) {
          uint16_t tile_nation = (uint16_t)(owner_byte >> 4);
          color = ovl21_nation_colors[tile_nation];
        } else if ((feature & 0x01) != 0) {
          int16_t unit_idx = find_unit_at_tile((int16_t)(x + col), (int16_t)(y + row));
          if (unit_idx >= 0) {
            uint16_t unit_vis_bit = (uint16_t)(16u << (uint8_t)nation);
            if (((uint16_t)Unit[unit_idx].owner & unit_vis_bit) != 0 || ovl21_reveal_all != 0) {
              uint16_t tile_nation = (uint16_t)(owner_byte >> 4);
              color = ovl21_nation_colors[tile_nation];
              if (Unit[unit_idx].type == 16 &&
                  (uint8_t)(Unit[unit_idx].owner & 0x0F) != (uint8_t)nation &&
                  ovl21_reveal_all == 0 &&
                  Unit[unit_idx].prev_unit_idx < 0) {
                color = 8;
              }
            }
          }
        }

        if (color == 0) {
          if ((terrain & 32) != 0) {
            terrain = (uint8_t)(((terrain & 0x80) != 0) ? 27 : 28);
          } else {
            terrain &= 31;
          }
          color = ovl21_minimap_colors[terrain];
        }
      }

      *dest_ptr++ = color;
    }

    terrain_ptr += (map_stride - width);
    feature_ptr += (map_stride - width);
    owner_ptr += (map_stride - width);
    vis_ptr += (map_stride - width);
    dest_ptr += (surface_stride - width);
  }
}

/* ovl_21 +0x0346 */
void update_minimap_full(int16_t nation) {
  update_minimap_rectangle(ovl21_minimap_left, ovl21_minimap_top, 56, 39, nation, 0);
}

/* ovl_21 +0x0360 */
void update_minimap_dirty_region(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present, int16_t nation, int16_t force_white) {
  int16_t clipped_x;
  int16_t clipped_y;
  int16_t clipped_w;
  int16_t clipped_h;
  int16_t right_edge;
  int16_t bottom_edge;
  int16_t max_right;
  int16_t max_bottom;
  int16_t rect_left;
  int16_t rect_top;
  int16_t rect_right;
  int16_t rect_bottom;

  center_minimap_on_cursor();

  clipped_y = (y < ovl21_minimap_top) ? ovl21_minimap_top : y;
  bottom_edge = (int16_t)(y + height - 1);
  max_bottom = (int16_t)(ovl21_minimap_top + 38);
  if (bottom_edge > max_bottom) {
    bottom_edge = max_bottom;
  }
  clipped_h = (int16_t)(bottom_edge - clipped_y + 1);
  if (clipped_h < 0) {
    clipped_h = 0;
  }

  clipped_x = (x < ovl21_minimap_left) ? ovl21_minimap_left : x;
  right_edge = (int16_t)(x + width - 1);
  max_right = (int16_t)(ovl21_minimap_left + 55);
  if (right_edge > max_right) {
    right_edge = max_right;
  }
  clipped_w = (int16_t)(right_edge - clipped_x + 1);
  if (clipped_w < 0) {
    clipped_w = 0;
  }

  if (clipped_w == 0 || clipped_h == 0) {
    return;
  }

  update_minimap_rectangle(clipped_x, clipped_y, clipped_w, clipped_h, nation, force_white);

  rect_bottom = (int16_t)(ovl21_minimap_top + 38);
  if (rect_bottom > viewport_bottom) {
    rect_bottom = viewport_bottom;
  }
  rect_bottom = (int16_t)(rect_bottom - ovl21_minimap_top + 9);

  rect_right = (int16_t)(ovl21_minimap_left + 55);
  if (rect_right > viewport_right) {
    rect_right = viewport_right;
  }
  rect_right = (int16_t)(rect_right - ovl21_minimap_left + 0xFC);

  rect_left = ovl21_minimap_left;
  if (rect_left < viewport_left) {
    rect_left = viewport_left;
  }
  rect_left = (int16_t)(rect_left - ovl21_minimap_left + 0xFC);

  rect_top = ovl21_minimap_top;
  if (rect_top < viewport_top) {
    rect_top = viewport_top;
  }
  rect_top = (int16_t)(rect_top - ovl21_minimap_top + 9);

  ovl21_draw_rect_outline(rect_left, rect_top, rect_right, 15, rect_bottom, &ovl21_minimap_surface);

  if (present != 0) {
    int16_t px = (int16_t)(clipped_x - ovl21_minimap_left + 0xFC);
    int16_t py = (int16_t)(clipped_y - ovl21_minimap_top + 9);
    restore_draw_clip(px, py, px, clipped_h, clipped_w, py);
  }
}

/* ovl_21 +0x0486 */
void draw_minimap(int16_t present, int16_t nation) {
  int16_t rect_left;
  int16_t rect_top;
  int16_t rect_right;
  int16_t rect_bottom;

  center_minimap_on_cursor();
  if (ovl21_minimap_texture == 0) {
    ovl21_fill_rect_solid(241, 8, 79, 0, 41, &ovl21_minimap_surface);
  } else {
    ovl21_blit_tiled_region(&ovl21_minimap_surface, ovl21_minimap_texture, 241, 8, 79, 41, 0, 0);
  }

  ovl21_draw_rect_outline(0xFB, 8, 0x134, 6, 48, &ovl21_minimap_surface);
  update_minimap_full(nation);

  rect_bottom = (int16_t)(ovl21_minimap_top + 38);
  if (rect_bottom > viewport_bottom) {
    rect_bottom = viewport_bottom;
  }
  rect_bottom = (int16_t)(rect_bottom - ovl21_minimap_top + 9);

  rect_right = (int16_t)(ovl21_minimap_left + 55);
  if (rect_right > viewport_right) {
    rect_right = viewport_right;
  }
  rect_right = (int16_t)(rect_right - ovl21_minimap_left + 0xFC);

  rect_left = ovl21_minimap_left;
  if (rect_left < viewport_left) {
    rect_left = viewport_left;
  }
  rect_left = (int16_t)(rect_left - ovl21_minimap_left + 0xFC);

  rect_top = ovl21_minimap_top;
  if (rect_top < viewport_top) {
    rect_top = viewport_top;
  }
  rect_top = (int16_t)(rect_top - ovl21_minimap_top + 9);

  ovl21_draw_rect_outline(rect_left, rect_top, rect_right, 15, rect_bottom, &ovl21_minimap_surface);

  if (present != 0) {
    restore_draw_clip(0xF1, 8, 0xF1, 41, 79, 8);
  }
}

/* ovl_21 +0x059C */
void center_minimap(void) {
  center_minimap_on_cursor();
}

/* ovl_21 +0x05BC */
void clip_viewport_edges(int16_t *left, int16_t *top, int16_t *right, int16_t *bottom) {
  if (*left < viewport_left) {
    *left = viewport_left;
  }
  if (*top < viewport_top) {
    *top = viewport_top;
  }
  if (*right > viewport_right) {
    *right = viewport_right;
  }
  if (*bottom > viewport_bottom) {
    *bottom = viewport_bottom;
  }
}

/* ovl_21 +0x0602 */
void clip_viewport_rectangle(int16_t *left, int16_t *top, int16_t *width, int16_t *height) {
  int16_t right_edge = (int16_t)(*left + *width - 1);
  int16_t bottom_edge = (int16_t)(*top + *height - 1);
  int16_t clamped_left;
  int16_t clamped_top;
  int16_t clamped_right;
  int16_t clamped_bottom;
  int16_t new_width;
  int16_t new_height;

  clamped_right = (viewport_right <= right_edge) ? viewport_right : right_edge;
  clamped_left = (*left >= viewport_left) ? *left : viewport_left;
  *left = clamped_left;
  new_width = (int16_t)(clamped_right - clamped_left + 1);

  clamped_bottom = (viewport_bottom <= bottom_edge) ? viewport_bottom : bottom_edge;
  clamped_top = (*top >= viewport_top) ? *top : viewport_top;
  *top = clamped_top;
  new_height = (int16_t)(clamped_bottom - clamped_top + 1);

  if (new_width < 0) {
    new_width = 0;
  }
  *width = new_width;
  if (new_height < 0) {
    new_height = 0;
  }
  *height = new_height;
}

/* ovl_21 +0x0678 */
void copy_map_rectangle_to_minimap(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t src_x = (int16_t)((ovl21_grid_offset_x - viewport_left + x) * ovl21_tile_pixel_width);
  int16_t src_y = (int16_t)((ovl21_grid_offset_y - viewport_top + y) * ovl21_tile_pixel_height);
  int16_t pix_w = (int16_t)(width * ovl21_tile_pixel_width);
  int16_t pix_h = (int16_t)(height * ovl21_tile_pixel_height);

  ovl21_copy_surface_rect(
      src_x, src_y, src_x, pix_h, pix_w, (int16_t)(src_y + 8),
      &ovl21_minimap_surface, &ovl21_map_surface);
}

/* ovl_21 +0x06E2 */
void copy_map_to_display(void) {
  ovl21_copy_surface_rect(
      0, 0, 0, (int16_t)ovl21_map_pixel_height, (int16_t)ovl21_map_pixel_width, 8,
      &ovl21_minimap_surface, &ovl21_map_surface);
}

/* ovl_21 +0x0718 */
void present_map_tiles_pseudorandomly(void) {
  uint16_t lfsr = 1;
  uint16_t iter = 0;
  uint32_t last_tick = 0;
  uint16_t total_tiles = (uint16_t)(scroll_y * scroll_x);

  ovl21_map_animation_y = 0;
  ovl21_map_animation_x = 0;

  do {
    uint16_t carry = (uint16_t)(lfsr & 1u);
    uint16_t tile_idx;

    lfsr >>= 1;
    if (carry != 0) {
      lfsr ^= 0xB400u;
    }

    tile_idx = (uint16_t)(lfsr - 1u);
    if (tile_idx < total_tiles) {
      uint16_t ty = (uint16_t)(tile_idx / scroll_x);
      uint16_t tx = (uint16_t)(tile_idx % scroll_x);
      int16_t px = (int16_t)((tx + ovl21_grid_offset_x) * ovl21_tile_pixel_width);
      int16_t py = (int16_t)((ty + ovl21_grid_offset_y) * ovl21_tile_pixel_height + 8);

      restore_draw_clip(px, py, px, ovl21_tile_pixel_height, ovl21_tile_pixel_width, py);

      if (total_tiles <= 0xB4u) {
        if (last_tick != 0) {
          while ((int32_t)(get_vsync_timer_count() - last_tick) < 1) {
          }
        }
        last_tick = get_vsync_timer_count();
      }
    }

    ++iter;
  } while (iter != 0);
}

/* ovl_21 +0x07D4 */
void clear_map_surface(void) {
  ovl21_clear_map_surface_pixels(0, 8, 0, ovl21_map_pixel_height, ovl21_map_pixel_width, 8);
}

/* ovl_21 +0x07EC */
void present_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t px = (int16_t)((ovl21_grid_offset_x - viewport_left + x) * ovl21_tile_pixel_width);
  int16_t py = (int16_t)((ovl21_grid_offset_y - viewport_top + y) * ovl21_tile_pixel_height + 8);
  int16_t pix_w = (int16_t)(width * ovl21_tile_pixel_width);
  int16_t pix_h = (int16_t)(height * ovl21_tile_pixel_height);

  restore_draw_clip(px, py, px, pix_h, pix_w, py);
}

/* ovl_21 +0x0832 */
void draw_tribes_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  uint8_t visibility_mask = (uint8_t)(1u << (uint8_t)(view_nation + 4));
  int16_t right_edge = (int16_t)(x + width - 1);
  int16_t bottom_edge = (int16_t)(y + height - 1);
  int16_t i;

  clip_viewport_edges(&x, &y, &right_edge, &bottom_edge);

  for (i = 0; i < (int16_t)tribe_count; ++i) {
    int16_t tx = (int16_t)tribe_array[i].x;
    int16_t ty = (int16_t)tribe_array[i].y;

    if (tx < x || tx > right_edge || ty < y || ty > bottom_edge) {
      continue;
    }
    if ((screen_read_d((uint8_t)tx, (uint8_t)ty) & visibility_mask) == 0 && ovl21_reveal_all == 0) {
      continue;
    }

    {
      int16_t px = (int16_t)((ovl21_grid_offset_x - viewport_left + tx) * ovl21_tile_pixel_width);
      int16_t py = (int16_t)((ovl21_grid_offset_y - viewport_top + ty) * ovl21_tile_pixel_height);
      ovl21_render_tribe_tile(i, px, py, ovl21_map_scale, &ovl21_map_surface);
    }
  }
}

/* ovl_21 +0x091A */
void draw_visible_tribes(void) {
  draw_tribes_in_rectangle(viewport_left, viewport_top, (int16_t)scroll_x, (int16_t)scroll_y);
}

/* ovl_21 +0x0932 */
void draw_colonies_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  uint8_t visibility_mask = (uint8_t)(1u << (uint8_t)(view_nation + 4));
  int16_t right_edge = (int16_t)(x + width - 1);
  int16_t bottom_edge = (int16_t)(y + height - 1);
  int16_t i;

  clip_viewport_edges(&x, &y, &right_edge, &bottom_edge);

  for (i = 0; i < (int16_t)colony_count; ++i) {
    int16_t cx = (int16_t)colony_array[i].x;
    int16_t cy = (int16_t)colony_array[i].y;
    int16_t px;
    int16_t py;
    int16_t show_name;
    int16_t show_pop;

    if (cx < x || cx > right_edge || cy < y || cy > bottom_edge) {
      continue;
    }
    if (ovl_03_thunk_1996(i, (int16_t)ovl21_view_nation_word) == 0) {
      continue;
    }
    if ((screen_read_d((uint8_t)cx, (uint8_t)cy) & visibility_mask) == 0 && ovl21_reveal_all == 0) {
      continue;
    }

    px = (int16_t)((cx - viewport_left + ovl21_grid_offset_x) * ovl21_tile_pixel_width);
    py = (int16_t)((cy - viewport_top + ovl21_grid_offset_y) * ovl21_tile_pixel_height);
    show_name = (ovl21_map_zoom == 0 && ovl21_colony_render_mode == 0) ? 1 : 0;
    show_pop = (ovl21_map_zoom == 0 && ovl21_colony_render_mode == 0) ? 1 : 0;

    ovl21_render_colony_tile(i, px, py, show_name, show_pop, ovl21_map_scale, &ovl21_map_surface);
  }
}

/* ovl_21 +0x0A78 */
void draw_visible_colonies(void) {
  draw_colonies_in_rectangle(viewport_left, viewport_top, (int16_t)scroll_x, (int16_t)scroll_y);
}

/* ovl_21 +0x0A90 (previously raw payload block) */
int16_t select_unit_stack_artwork(int16_t unit_index, int16_t is_active, int16_t force_draw, int16_t *out_has_stack) {
  int16_t ship_unit = -1;
  int16_t tail;
  int16_t cur;
  int16_t selected_unit;

  if (is_active == 0 || force_draw == 0) {
    if (find_colony_at_coords_validated(Unit[unit_index].x, Unit[unit_index].y) >= 0) {
      return -1;
    }
  }

  tail = ovl21_find_unit_list_tail(unit_index);
  *out_has_stack = (ovl21_get_unit_prev_idx(tail) >= 0) ? 1 : 0;

  if (is_active != 0 && force_draw != 0) {
    return (int16_t)ovl21_unit_artwork[Unit[unit_index].type].artwork_id;
  }

  if (is_active == 0) {
    unit_index = tail;
  }

  cur = tail;
  while (cur >= 0) {
    uint8_t utype = Unit[cur].type;
    if (utype >= 13 && utype <= 17) {
      ship_unit = cur;
    }
    cur = ovl21_get_unit_prev_idx(cur);
  }

  if (is_active != 0) {
    uint8_t utype = Unit[unit_index].type;
    if (utype >= 13 && utype <= 17) {
      return -1;
    }
    if (ship_unit < 0) {
      return -1;
    }
  }

  selected_unit = (ship_unit >= 0) ? ship_unit : unit_index;
  return (int16_t)ovl21_unit_artwork[Unit[selected_unit].type].artwork_id;
}

/* ovl_21 +0x0B7C */
void draw_unit_at_tile(int16_t unit_index, int16_t mode, int16_t include_colonies) {
  int16_t pixel_x;
  int16_t pixel_y;
  int16_t flags;
  uint8_t owner;

  if (mode != 0 && include_colonies == 0) {
    return;
  }
  if (mode == 0 || include_colonies == 0) {
    if (find_colony_at_coords_validated(Unit[unit_index].x, Unit[unit_index].y) >= 0) {
      return;
    }
  }

  flags = (mode == 0) ? 192 : 128;
  pixel_x = (int16_t)(((int16_t)Unit[unit_index].x - viewport_left + ovl21_grid_offset_x) * ovl21_tile_pixel_width);
  pixel_y = (int16_t)(((int16_t)Unit[unit_index].y - viewport_top + ovl21_grid_offset_y) * ovl21_tile_pixel_height + 8);

  owner = (uint8_t)(Unit[unit_index].owner & 0x0F);
  if (owner != view_nation) {
    flags |= 32;
  }

  ovl21_render_unit_at_pixel(unit_index, flags, pixel_x, ovl21_map_scale, ovl21_tile_pixel_width, pixel_y);
}

/* ovl_21 +0x0C26 */
void refresh_active_unit(int16_t refresh) {
  if (ovl21_active_unit_render_state != 0) {
    draw_unit_at_tile(active_unit, 1, 0);
    if (refresh != 0) {
      draw_unit_at_tile(active_unit, 1, 1);
    }
  } else {
    draw_unit_at_tile(active_unit, 0, 0);
  }
}

/* ovl_21 +0x0C58 */
void draw_active_unit_at_tile(int16_t unit_index) {
  if (ovl21_cursor_game_mode == 0 &&
      ovl21_render_busy == 0 &&
      ovl21_render_suppressed == 0) {
    uint8_t owner = (uint8_t)(Unit[active_unit].owner & 0x0F);
    if (owner < 4 &&
        ovl21_player_records[owner].status_byte == 0 &&
        ovl21_unit_damage_check(active_unit) != 0 &&
        Unit[active_unit].x == Unit[unit_index].x &&
        Unit[active_unit].y == Unit[unit_index].y) {
      refresh_active_unit(1);
      return;
    }
  }

  draw_unit_at_tile(unit_index, 0, 0);
}

/* ovl_21 +0x0CEC */
void refresh_units_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t left = x;
  int16_t right = (int16_t)(x + width - 1);
  int16_t top = y;
  int16_t bottom = (int16_t)(y + height - 1);
  uint8_t visibility_mask = (uint8_t)(1u << (uint8_t)(view_nation + 4));
  int16_t unit;

  clip_viewport_edges(&left, &top, &right, &bottom);

  for (unit = 0; unit < (int16_t)unit_count; ++unit) {
    int16_t ux;
    int16_t uy;
    uint16_t visible;

    if (Unit[unit].prev_unit_idx >= 0) {
      continue;
    }

    ux = (int16_t)Unit[unit].x;
    uy = (int16_t)Unit[unit].y;
    if (ux < left || ux > right || uy < top || uy > bottom) {
      continue;
    }

    if ((uint8_t)(Unit[unit].owner & 0x0F) == view_nation) {
      visible = (uint16_t)(screen_read_d((uint8_t)ux, (uint8_t)uy) & visibility_mask);
    } else {
      uint8_t nation_bit = (uint8_t)(16u << view_nation);
      visible = (uint16_t)(Unit[unit].owner & nation_bit);
    }

    if (visible != 0 || ovl21_reveal_all != 0) {
      draw_active_unit_at_tile(unit);
    }
  }
}

/* ovl_21 +0x0DBE */
void redraw_visible_rectangle(void) {
  refresh_units_in_rectangle(viewport_left, viewport_top, (int16_t)scroll_x, (int16_t)scroll_y);
}

/* ovl_21 +0x0DF4 */
void redraw_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present) {
  int16_t viewer;

  clip_viewport_rectangle(&x, &y, &width, &height);
  viewer = (ovl21_reveal_all != 0) ? -1 : (int16_t)ovl21_view_nation_word;

  render_clipped_tile_rectangle(x, y, width, viewer, height);
  draw_visible_tribes();
  draw_visible_colonies();
  copy_map_rectangle_to_minimap(x, y, width, height);
  refresh_units_in_rectangle(x, y, width, height);

  viewer = (ovl21_reveal_all != 0) ? -1 : (int16_t)ovl21_view_nation_word;
  update_minimap_dirty_region(x, y, width, height, present, viewer, 0);

  if (present != 0) {
    present_map_rectangle(x, y, width, height);
  }
}

/* ovl_21 +0x0EB0 */
void redraw_entire_map(int16_t present) {
  uint8_t label_buf[80];
  int16_t viewer;

  ovl21_draw_rect_outline(
      -1, 7, (int16_t)ovl21_map_pixel_width, 0,
      (int16_t)(ovl21_map_pixel_height + 8), &ovl21_minimap_surface);

  viewer = (ovl21_reveal_all != 0) ? -1 : (int16_t)ovl21_view_nation_word;
  render_viewport_for_nation(viewer);
  draw_visible_tribes();
  draw_visible_colonies();
  copy_map_to_display();
  redraw_visible_rectangle();

  if (ovl21_map_zoom == 3) {
    int16_t text_y;
    label_buf[0] = 0;
    crt_strcpy(label_buf, ovl21_player_records[ovl21_view_nation_word].name);
    text_y = (int16_t)(((ovl21_grid_offset_y * ovl21_tile_pixel_height + (int16_t)ovl21_font_height_ptr[0]) >> 1) + 8);
    ovl21_draw_centered_text(label_buf, 0, ovl21_map_pixel_width, text_y, 15);
  }

  viewer = (ovl21_reveal_all != 0) ? -1 : (int16_t)ovl21_view_nation_word;
  draw_minimap(present, viewer);

  if (present != 0) {
    clear_map_surface();
  }
}

/* ovl_21 +0x0F7A (previously raw payload block) */
void redraw_active_unit_tile(int16_t refresh) {
  int16_t x = (int16_t)Unit[active_unit].x;
  int16_t y = (int16_t)Unit[active_unit].y;
  int16_t width = 1;
  int16_t height = 1;

  clip_viewport_rectangle(&x, &y, &width, &height);
  copy_map_rectangle_to_minimap(x, y, width, height);
  refresh_active_unit(refresh);
  present_map_rectangle(x, y, width, height);
}

/* ovl_21 +0x0FE6 */
void save_nation_map_view(void) {
  struct Ovl21NationMapView *view = &ovl21_nation_view_records[ovl21_active_nation_word];
  view->x = ovl21_cursor_tile_x;
  view->y = ovl21_cursor_tile_y;
  view->zoom = ovl21_map_zoom;
}

/* ovl_21 +0x1008 */
void restore_nation_map_view(void) {
  struct Ovl21NationMapView *view = &ovl21_nation_view_records[ovl21_active_nation_word];
  ovl21_cursor_tile_x = view->x;
  ovl21_cursor_tile_y = view->y;
  ovl21_map_zoom = view->zoom;
}

/* ovl_21 +0x102C */
void calculate_viewport_geometry(void) {
  uint8_t zoom_shift = (uint8_t)ovl21_map_zoom;
  int16_t left_val;
  int16_t top_val;
  int16_t avail_w;
  int16_t avail_h;

  scroll_x = (uint16_t)(15 << zoom_shift);
  scroll_y = (uint16_t)(12 << zoom_shift);
  if (ovl21_map_dirty_flag != 0) {
    scroll_x = 5;
    scroll_y = 5;
    ovl21_map_zoom = 0;
  }

  zoom_shift = (uint8_t)ovl21_map_zoom;
  ovl21_tile_pixel_width = (int16_t)(16 >> zoom_shift);
  ovl21_tile_pixel_height = ovl21_tile_pixel_width;

  left_val = (int16_t)(ovl21_cursor_tile_x - ((int16_t)scroll_x >> 1));
  viewport_left = left_val;
  top_val = (int16_t)(ovl21_cursor_tile_y - ((int16_t)scroll_y >> 1));
  viewport_top = top_val;

  if (ovl21_map_dirty_flag == 0) {
    int16_t max_left = (int16_t)(map_size_x - scroll_x - 1);
    int16_t max_top = (int16_t)(map_size_y - scroll_y - 1);

    if (left_val < 1) {
      left_val = 1;
    }
    if (left_val > max_left) {
      left_val = max_left;
    }
    viewport_left = left_val;

    if (top_val < 1) {
      top_val = 1;
    }
    if (top_val > max_top) {
      top_val = max_top;
    }
    viewport_top = top_val;
  }

  ovl21_grid_offset_x = 0;
  ovl21_grid_offset_y = 0;

  avail_w = (int16_t)(map_size_x - 2);
  if (avail_w < (int16_t)scroll_x) {
    viewport_left = 1;
    ovl21_grid_offset_x = (int16_t)(((int16_t)scroll_x - (int16_t)map_size_x + 2) >> 1);
    scroll_x = (uint16_t)avail_w;
  }

  avail_h = (int16_t)(map_size_y - 2);
  if (avail_h < (int16_t)scroll_y) {
    viewport_top = 1;
    ovl21_grid_offset_y = (int16_t)(((int16_t)scroll_y - (int16_t)map_size_y + 2) >> 1);
    scroll_y = (uint16_t)avail_h;
  }

  viewport_x = (uint16_t)(viewport_left - 1);
  viewport_y = (uint16_t)(viewport_top - 1);

  if (ovl21_local_map_layers != 0) {
    if (ovl21_map_dirty_flag == 0) {
      zoom_shift = (uint8_t)ovl21_map_zoom;
      ovl21_map_buffer_width = (int16_t)((15 << zoom_shift) + 2);
      ovl21_map_buffer_height = (int16_t)((12 << zoom_shift) + 2);
    } else {
      int16_t right_bound = (int16_t)((int16_t)viewport_x + 6);
      int16_t bottom_bound = (int16_t)((int16_t)viewport_y + 6);
      int16_t clamped_right = (int16_t)(map_size_x - 1);
      int16_t clamped_bottom = (int16_t)(map_size_y - 1);
      int16_t vx = (int16_t)viewport_x;
      int16_t vy = (int16_t)viewport_y;

      if (clamped_right > right_bound) {
        clamped_right = right_bound;
      }
      if (vx < 0) {
        vx = 0;
      }
      viewport_x = (uint16_t)vx;
      ovl21_map_buffer_width = (int16_t)(clamped_right - vx + 1);

      if (clamped_bottom > bottom_bound) {
        clamped_bottom = bottom_bound;
      }
      if (vy < 0) {
        vy = 0;
      }
      viewport_y = (uint16_t)vy;
      ovl21_map_buffer_height = (int16_t)(clamped_bottom - vy + 1);
    }
  } else {
    ovl21_map_buffer_width = (int16_t)map_size_x;
    ovl21_map_buffer_height = (int16_t)map_size_y;
  }

  zoom_shift = (uint8_t)ovl21_map_zoom;
  ovl21_map_scale = (int16_t)(100 >> zoom_shift);
  ovl21_map_margin = (int16_t)((5 << zoom_shift) + 5);
  viewport_right = (int16_t)(viewport_left + (int16_t)scroll_x - 1);
  viewport_bottom = (int16_t)(viewport_top + (int16_t)scroll_y - 1);
}

/* ovl_21 +0x11D4 */
uint16_t compute_coast_adjacency(void) {
  int16_t i;

  ovl21_land_neighbor_count = 0;
  ovl21_land_neighbor_mask = 0;
  for (i = 0; i < 4; ++i) {
    ovl21_coast_quadrants[i] = 0;
  }

  if (ovl21_map_zoom == 0) {
    for (i = 0; i < 8; ++i) {
      int16_t row_off = 0;
      int16_t offset;
      uint8_t sample;
      uint8_t norm;

      if (ovl21_neighbor_dy8[i] < 0) {
        row_off = (int16_t)(-ovl21_map_buffer_width);
      } else if (ovl21_neighbor_dy8[i] > 0) {
        row_off = ovl21_map_buffer_width;
      }
      offset = (int16_t)(ovl21_neighbor_dx8[i] + row_off);
      sample = (uint8_t)(ovl21_terrain_cursor[offset] & 0x1F);
      if (sample < 24) {
        sample &= 7;
      }
      norm = normalize_direction_angle(sample);
      if (norm != 25 && norm != 26) {
        ovl21_land_neighbor_mask |= (uint8_t)(1u << (uint8_t)i);
        ++ovl21_land_neighbor_count;
        if ((i & 1) != 0) {
          int16_t quad = ((i + 1) & 6) >> 1;
          ovl21_coast_quadrants[quad] |= 2;
        } else {
          int16_t q0 = i >> 1;
          int16_t q1 = (q0 + 1) & 3;
          ovl21_current_terrain = sample;
          ovl21_coast_quadrants[q0] |= 4;
          ovl21_coast_quadrants[q1] |= 1;
        }
      }
    }
  }

  ovl21_normalized_terrain = normalize_direction_angle(ovl21_current_terrain);
  return (uint16_t)ovl21_land_neighbor_count;
}

/* ovl_21 +0x12DA (previously raw payload block) */
void accumulate_neighbor_in_range(int16_t offset, uint16_t weight) {
  uint8_t sample = ovl21_terrain_cursor[offset];
  if (sample >= ovl21_neighbor_min && sample <= ovl21_neighbor_max) {
    ovl21_land_neighbor_count = (uint8_t)(ovl21_land_neighbor_count + (uint8_t)weight);
  }
}

/* ovl_21 +0x12F6 */
uint16_t terrain_neighbor_range_mask(uint16_t lower, uint16_t upper, int16_t row) {
  ovl21_land_neighbor_count = 0;
  if (ovl21_map_zoom <= row) {
    ovl21_neighbor_min = (uint8_t)lower;
    ovl21_neighbor_max = (uint8_t)upper;
    accumulate_neighbor_in_range((int16_t)(-ovl21_map_buffer_width), 8);
    accumulate_neighbor_in_range(ovl21_map_buffer_width, 4);
    accumulate_neighbor_in_range(-1, 2);
    accumulate_neighbor_in_range(1, 1);
  }
  return (uint16_t)ovl21_land_neighbor_count;
}

/* ovl_21 +0x1334 */
uint16_t terrain_neighbor_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask = 0;
  if (tile_y >= ovl21_map_zoom) {
    if ((terrain_mask & ovl21_terrain_cursor[-ovl21_map_buffer_width]) != 0) {
      mask += 8;
    }
    if ((terrain_mask & ovl21_terrain_cursor[ovl21_map_buffer_width]) != 0) {
      mask += 4;
    }
    if ((terrain_mask & ovl21_terrain_cursor[-1]) != 0) {
      mask += 2;
    }
    if ((terrain_mask & ovl21_terrain_cursor[1]) != 0) {
      ++mask;
    }
  }
  return mask;
}

/* ovl_21 +0x1394 */
uint16_t terrain_neighbor_kind_mask(uint16_t terrain_kind, int16_t tile_y) {
  uint16_t mask = 0;
  if (ovl21_map_zoom <= tile_y) {
    if ((uint16_t)(ovl21_terrain_cursor[-ovl21_map_buffer_width] & 0xA0) == terrain_kind) {
      mask += 8;
    }
    if ((uint16_t)(ovl21_terrain_cursor[ovl21_map_buffer_width] & 0xA0) == terrain_kind) {
      mask += 4;
    }
    if ((uint16_t)(ovl21_terrain_cursor[-1] & 0xA0) == terrain_kind) {
      mask += 2;
    }
    if ((uint16_t)(ovl21_terrain_cursor[1] & 0xA0) == terrain_kind) {
      ++mask;
    }
  }
  return mask;
}

/* ovl_21 +0x1404 */
uint16_t terrain_at_offset(int16_t unused, int16_t offset) {
  int16_t terrain = (int16_t)(ovl21_terrain_cursor[offset] & 31);
  (void)unused;
  if (terrain >= 24) {
    return 0;
  }
  if ((terrain & 7) == 1) {
    return 0;
  }
  if (terrain <= 7) {
    return 0;
  }
  return 1;
}

/* ovl_21 +0x143E */
uint16_t feature_neighbor_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask = 0;
  if (ovl21_map_zoom <= tile_y) {
    if (terrain_at_offset((int16_t)terrain_mask, (int16_t)(-ovl21_map_buffer_width)) != 0) {
      mask += 8;
    }
    if (terrain_at_offset((int16_t)terrain_mask, ovl21_map_buffer_width) != 0) {
      mask += 4;
    }
    if (terrain_at_offset((int16_t)terrain_mask, -1) != 0) {
      mask += 2;
    }
    if (terrain_at_offset((int16_t)terrain_mask, 1) != 0) {
      ++mask;
    }
  }
  return mask;
}

/* ovl_21 +0x14A4 */
uint16_t feature_neighbor_bit_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask = 0;
  if (ovl21_map_zoom <= tile_y) {
    if ((terrain_mask & ovl21_feature_cursor[-ovl21_map_buffer_width]) != 0) {
      mask += 8;
    }
    if ((terrain_mask & ovl21_feature_cursor[ovl21_map_buffer_width]) != 0) {
      mask += 4;
    }
    if ((terrain_mask & ovl21_feature_cursor[-1]) != 0) {
      mask += 2;
    }
    if ((terrain_mask & ovl21_feature_cursor[1]) != 0) {
      ++mask;
    }
  }
  return mask;
}

/* ovl_21 +0x1504 */
uint16_t terrain_transition_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask = 0;
  uint16_t bit = 1;
  int16_t i;

  if (tile_y < ovl21_map_zoom) {
    return 0;
  }

  for (i = 0; i < 8; ++i) {
    int16_t row_off = 0;
    int16_t offset;
    if (ovl21_neighbor_dy8[i] < 0) {
      row_off = (int16_t)(-ovl21_map_buffer_width);
    } else if (ovl21_neighbor_dy8[i] > 0) {
      row_off = ovl21_map_buffer_width;
    }
    offset = (int16_t)(ovl21_neighbor_dx8[i] + row_off);
    if (((uint16_t)ovl21_feature_cursor[offset] & terrain_mask) != 0) {
      mask |= bit;
    }
    bit <<= 1;
  }
  return mask;
}

/* ovl_21 +0x1578 */
void draw_current_tile_sprite(uint16_t sprite) {
  if (ovl21_map_scale >= 100) {
    int16_t px = (int16_t)((int16_t)ovl21_sprite_offset_x + ovl21_tile_pixel_x - 8);
    int16_t py = (int16_t)((int16_t)ovl21_sprite_offset_y + ovl21_tile_pixel_y - 15);
    ovl21_draw_sprite_clipped((int16_t)sprite, &ovl21_map_surface, px, py, ovl21_sprite_sheet);
  } else {
    ovl21_draw_sprite_scaled((int16_t)sprite, &ovl21_map_surface, ovl21_tile_pixel_x, ovl21_map_scale, ovl21_tile_pixel_y, ovl21_sprite_sheet);
  }
}

/* ovl_21 +0x15D8 */
void draw_current_tile_artwork(uint16_t sprite) {
  if (ovl21_map_zoom == 0) {
    int16_t px = (int16_t)((int16_t)ovl21_sprite_offset_x + ovl21_tile_pixel_x - 8);
    int16_t py = (int16_t)((int16_t)ovl21_sprite_offset_y + ovl21_tile_pixel_y - 15);
    ovl21_copy_tile_16x16(ovl21_tile_sheet, (int16_t)sprite, &ovl21_map_surface, px, py);
  } else {
    ovl21_copy_tile_scaled(ovl21_tile_sheet, (int16_t)sprite, &ovl21_map_surface, ovl21_tile_pixel_x, ovl21_tile_pixel_y, ovl21_map_zoom);
  }
}

/* ovl_21 +0x163C */
void draw_current_tile_sprite_variant(uint16_t sprite) {
  if (ovl21_map_scale >= 100) {
    int16_t px = (int16_t)((int16_t)ovl21_sprite_offset_x + ovl21_tile_pixel_x - 8);
    int16_t py = (int16_t)((int16_t)ovl21_sprite_offset_y + ovl21_tile_pixel_y - 15);
    ovl21_blit_sprite_variant_clipped((int16_t)sprite, &ovl21_map_surface, px, py, ovl21_sprite_sheet);
  } else {
    ovl21_blit_sprite_variant_scaled((int16_t)sprite, &ovl21_map_surface, ovl21_tile_pixel_x, ovl21_map_scale, ovl21_tile_pixel_y, ovl21_sprite_sheet);
  }
}

/* ovl_21 +0x169C */
void draw_current_tile_masked(uint16_t sprite) {
  if (ovl21_map_zoom == 0) {
    int16_t px = (int16_t)((int16_t)ovl21_sprite_offset_x + ovl21_tile_pixel_x - 8);
    int16_t py = (int16_t)((int16_t)ovl21_sprite_offset_y + ovl21_tile_pixel_y - 15);
    ovl21_copy_tile_16x16_masked(ovl21_tile_sheet, (int16_t)sprite, &ovl21_map_surface, px, py);
  } else {
    ovl21_copy_tile_scaled_masked(ovl21_tile_sheet, (int16_t)sprite, &ovl21_map_surface, ovl21_tile_pixel_x, ovl21_tile_pixel_y, ovl21_map_zoom);
  }
}

/* ovl_21 +0x1700 */
void draw_terrain_transitions(int16_t transition_mode, int16_t is_water_tile, int16_t allow_water_transition) {
  uint16_t saved_phase = ovl21_tile_checker_phase;
  int16_t dir;

  ovl21_tile_checker_phase = 0;

  for (dir = 0; dir < 4; ++dir) {
    int16_t dx = ovl21_neighbor_dx4[dir];
    int16_t dy = ovl21_neighbor_dy4[dir];
    int16_t nx = (int16_t)(ovl21_current_tile_x + dx);
    int16_t ny = (int16_t)(ovl21_current_tile_y + dy);
    int16_t out_of_bounds;
    int16_t offset;
    uint8_t n_raw;
    uint8_t n_norm;
    uint8_t n_vis;
    int16_t hidden;
    uint8_t self_norm;

    out_of_bounds = (check_bounds_2d((uint8_t)nx, (uint8_t)ny) < 1) ? 1 : 0;
    if (ovl21_map_dirty_flag != 0) {
      int16_t adx = (int16_t)(nx - ovl21_cursor_tile_x);
      int16_t ady = (int16_t)(ny - ovl21_cursor_tile_y);
      if (adx <= 0) {
        adx = (int16_t)(-adx);
      }
      if (ady <= 0) {
        ady = (int16_t)(-ady);
      }
      if (check_tile_adjacency((uint8_t)adx, (uint8_t)ady, (uint8_t)ovl21_map_dirty_flag) < 1) {
        out_of_bounds |= 1;
      }
    }

    offset = dx;
    if (dy < 0) {
      offset = (int16_t)(offset - ovl21_map_buffer_width);
    } else if (dy > 0) {
      offset = (int16_t)(offset + ovl21_map_buffer_width);
    }

    n_raw = (uint8_t)(ovl21_terrain_cursor[offset] & 0x1F);
    if (n_raw < 24) {
      n_raw &= 7;
    }
    n_norm = normalize_direction_angle(n_raw);
    n_vis = ovl21_visibility_cursor[offset];

    hidden = ((ovl21_view_mask != 0 && (n_vis & ovl21_view_mask) == 0) || out_of_bounds != 0) ? 1 : 0;
    if (transition_mode != 0 && hidden != 0) {
      continue;
    }

    if ((n_norm == 25 || n_norm == 26) && is_water_tile == 0) {
      int16_t k;
      for (k = 7; (n_norm == 25 || n_norm == 26) && k >= 0; --k) {
        int16_t sx = (int16_t)(nx + ovl21_neighbor_dx8[k]);
        int16_t sy = (int16_t)(ny + ovl21_neighbor_dy8[k]);
        if ((k & 1) == 0 && sx >= 0 && sy >= 0 && sx < (int16_t)map_size_x && sy < (int16_t)map_size_y) {
          uint8_t t = (uint8_t)(screen_read_a((uint8_t)sx, (uint8_t)sy) & 0x1F);
          if (t < 24) {
            t &= 7;
          }
          n_norm = normalize_direction_angle(t);
        }
      }
      if (n_norm == 25 || n_norm == 26) {
        continue;
      }
    }

    if ((n_norm == 25 || n_norm == 26) && allow_water_transition == 0 && transition_mode == 0 && hidden == 0) {
      continue;
    }

    self_norm = (uint8_t)(ovl21_normalized_terrain & 0x1F);
    if (self_norm < 24) {
      self_norm &= 7;
    }
    self_norm = normalize_direction_angle(self_norm);

    if (self_norm == n_norm && transition_mode == 0 && hidden == 0) {
      continue;
    }

    draw_current_tile_sprite((uint16_t)(dir + 0x69));
    draw_current_tile_masked((uint16_t)n_norm);
  }

  ovl21_tile_checker_phase = saved_phase;
}

/* ovl_21 +0x1958 */
void paint_map_tile(uint16_t is_hidden_arg) {
  int16_t hidden;
  int16_t river_bits;
  uint8_t is_water;
  uint8_t water_kind;
  int16_t coast_count = 0;
  int16_t base_terrain;
  int16_t draw_terrain;

  ovl21_current_features = *ovl21_feature_cursor;
  ovl21_current_terrain = *ovl21_terrain_cursor;
  ovl21_current_visibility = *ovl21_visibility_cursor;
  ovl21_normalized_terrain = normalize_direction_angle(ovl21_current_terrain);

  hidden = ((ovl21_view_mask != 0 && (ovl21_current_visibility & ovl21_view_mask) == 0) || is_hidden_arg != 0) ? 1 : 0;
  river_bits = (int16_t)(ovl21_current_terrain & 0xC0);

  if (hidden != 0) {
    draw_current_tile_sprite(0x95);
    if (ovl21_map_zoom == 0) {
      int16_t water_flag = (ovl21_normalized_terrain == 25 || ovl21_normalized_terrain == 26) ? 1 : 0;
      draw_terrain_transitions(1, water_flag, 0);
    }
    return;
  }

  is_water = 0;
  water_kind = 25;
  if (ovl21_normalized_terrain == 25 || ovl21_normalized_terrain == 26) {
    water_kind = ovl21_normalized_terrain;
    coast_count = (int16_t)compute_coast_adjacency();
    is_water = 1;
  }

  if (is_water != 0 && coast_count == 0) {
    draw_current_tile_artwork((uint16_t)water_kind);
    if (ovl21_map_zoom == 0) {
      int16_t res = get_tile_resource_type((uint8_t)ovl21_current_tile_x, (uint8_t)ovl21_current_tile_y);
      if (res != -1 && ovl21_map_dirty_flag == 0) {
        draw_current_tile_sprite((uint16_t)(res + 90));
      }
      draw_terrain_transitions(0, 1, 1);
    }
    return;
  }

  base_terrain = (ovl21_normalized_terrain < 24) ? (int16_t)(ovl21_normalized_terrain & 7) : (int16_t)ovl21_normalized_terrain;
  draw_terrain = base_terrain;
  if (base_terrain == 1 && ovl21_normalized_terrain >= 8 && ovl21_normalized_terrain < 24) {
    draw_terrain = 17;
  }
  draw_current_tile_artwork((uint16_t)draw_terrain);

  if (ovl21_map_zoom == 0) {
    draw_terrain_transitions(0, (int16_t)is_water, 0);
  }

  if (base_terrain != 1 && ovl21_normalized_terrain >= 8 && ovl21_normalized_terrain < 24) {
    uint16_t forest_mask = feature_neighbor_mask((uint16_t)base_terrain, 3);
    draw_current_tile_sprite((uint16_t)(forest_mask + 65));
  }

  if ((ovl21_current_features & 64) != 0) {
    draw_current_tile_sprite(0x96);
  }

  if ((ovl21_current_terrain & 32) != 0 && is_water == 0) {
    uint16_t hill_mask = terrain_neighbor_kind_mask((uint16_t)(ovl21_current_terrain & 0xA0), 2);
    uint16_t hill_base = ((ovl21_current_terrain & 0x80) != 0) ? 33u : 49u;
    draw_current_tile_sprite((uint16_t)(hill_mask + hill_base));
  }

  if ((ovl21_current_terrain & 64) != 0 && is_water == 0) {
    uint16_t river_base = ((ovl21_current_terrain & 0x80) != 0) ? 1u : 17u;
    uint16_t river_mask = terrain_neighbor_mask(64, 3);
    if (river_mask == 0) {
      river_mask = 15;
    }
    draw_current_tile_sprite((uint16_t)(river_base + river_mask));
  }

  if (ovl21_map_zoom == 0 && ovl21_hide_resources == 0) {
    int16_t res = get_tile_resource_type((uint8_t)ovl21_current_tile_x, (uint8_t)ovl21_current_tile_y);
    if (res != -1 && ovl21_map_dirty_flag == 0) {
      draw_current_tile_sprite((uint16_t)(res + 90));
    }
    if (check_tile_has_rumor((uint8_t)ovl21_current_tile_x, (uint8_t)ovl21_current_tile_y) != 0) {
      draw_current_tile_sprite(104);
    }
  }

  if ((ovl21_current_features & 10) != 0 && is_water == 0 && ovl21_hide_resources == 0) {
    uint16_t road_mask = terrain_transition_mask(10, 1);
    if (road_mask == 0) {
      draw_current_tile_sprite(81);
    } else {
      int16_t k;
      for (k = 0; k < 8; ++k) {
        if ((road_mask & (uint16_t)(1u << k)) != 0) {
          draw_current_tile_sprite((uint16_t)(k + 82));
        }
      }
    }
  }

  if (is_water == 0) {
    return;
  }

  {
    int16_t full_coast = -1;
    if ((ovl21_land_neighbor_mask & 0xDD) == 0xC1) {
      full_coast = 0;
    }
    if ((ovl21_land_neighbor_mask & 0x77) == 7) {
      full_coast = 1;
    }
    if ((ovl21_land_neighbor_mask & 0x77) == 112) {
      full_coast = 2;
    }
    if ((ovl21_land_neighbor_mask & 0xDD) == 28) {
      full_coast = 3;
    }

    if (full_coast < 0) {
      int16_t q;
      for (q = 0; q < 4; ++q) {
        uint8_t qx = (uint8_t)(((q + 1) & 3) & 0x3E);
        ovl21_sprite_offset_x = (uint8_t)(qx << 2);
        ovl21_sprite_offset_y = (uint8_t)((q & 0xFE) << 2);
        draw_current_tile_sprite((uint16_t)(((uint16_t)ovl21_coast_quadrants[q] << 2) + (uint16_t)q + 109u));
      }
      ovl21_sprite_offset_y = 0;
      ovl21_sprite_offset_x = 0;
    } else {
      ovl21_sprite_offset_y = 0;
      ovl21_sprite_offset_x = 0;
      draw_current_tile_sprite((uint16_t)(full_coast + 0x97));
    }

    draw_current_tile_masked((uint16_t)water_kind);

    if (river_bits != 0) {
      int16_t mouth_base = ((river_bits & 0x80) != 0) ? 0x8D : 0x91;
      int16_t dir;
      for (dir = 0; dir < 4; ++dir) {
        int16_t row_off = 0;
        int16_t offset;
        uint8_t nb;
        if (ovl21_neighbor_dy4[dir] < 0) {
          row_off = (int16_t)(-ovl21_map_buffer_width);
        } else if (ovl21_neighbor_dy4[dir] > 0) {
          row_off = ovl21_map_buffer_width;
        }
        offset = (int16_t)(ovl21_neighbor_dx4[dir] + row_off);
        nb = ovl21_terrain_cursor[offset];
        if ((nb & 64) != 0) {
          uint8_t nnorm = normalize_direction_angle(nb);
          if (nnorm != 25 && nnorm != 26) {
            draw_current_tile_sprite((uint16_t)(mouth_base + dir));
          }
        }
      }
    }

    if (ovl21_map_zoom == 0 && ovl21_map_dirty_flag == 0) {
      int16_t res = get_tile_resource_type((uint8_t)ovl21_current_tile_x, (uint8_t)ovl21_current_tile_y);
      if (res != -1) {
        draw_current_tile_sprite((uint16_t)(res + 90));
      }
    }
  }
}

/* ovl_21 +0x1D8C */
void render_clipped_tile_rectangle(int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t nation, int16_t height) {
  int16_t right_edge;
  int16_t bottom_edge;
  int16_t rel_x;
  int16_t rel_y;
  int16_t row_stride;
  uint8_t *row_terrain;
  uint8_t *row_feature;
  uint8_t *row_vis;
  int16_t cur_y;
  int16_t ady = 0;

  if (nation >= 0) {
    ovl21_view_mask = (uint8_t)(1u << (uint8_t)(nation + 4));
  } else {
    ovl21_view_mask = 0;
  }

  calculate_viewport_geometry();

  if (viewport_right < tile_x || viewport_bottom < tile_y) {
    return;
  }

  right_edge = (int16_t)(tile_x + tile_width - 1);
  bottom_edge = (int16_t)(tile_y + height - 1);

  if (right_edge > viewport_right) {
    right_edge = viewport_right;
  }
  if (tile_x < viewport_left) {
    tile_x = viewport_left;
  }
  if (bottom_edge > viewport_bottom) {
    bottom_edge = viewport_bottom;
  }
  if (tile_y < viewport_top) {
    tile_y = viewport_top;
  }

  height = (int16_t)(bottom_edge - tile_y + 1);
  rel_x = (int16_t)(tile_x - viewport_left);
  rel_y = (int16_t)(tile_y - viewport_top);

  if (ovl21_local_map_layers != 0) {
    int16_t buf_offset = (int16_t)((rel_y + 1) * ovl21_map_buffer_width + rel_x + 1);
    row_terrain = ovl21_terrain_layer + buf_offset;
    row_feature = ovl21_feature_layer + buf_offset;
    row_vis = ovl21_visibility_layer + buf_offset;
    row_stride = ovl21_map_buffer_width;
  } else {
    int16_t start_x = (tile_x >= 1) ? tile_x : 1;
    int16_t start_y = (tile_y >= 1) ? tile_y : 1;
    row_terrain = ovl21_terrain_ptr_at(start_x, start_y);
    row_feature = ovl21_feature_ptr_at(start_x, start_y);
    row_vis = ovl21_visibility_ptr_at(start_x, start_y);
    row_stride = (int16_t)map_size_x;
  }

  ovl21_tile_pixel_y = (int16_t)((ovl21_grid_offset_y + rel_y + 1) * ovl21_tile_pixel_height - 1);

  for (cur_y = tile_y; cur_y <= bottom_edge; ++cur_y) {
    int16_t y_in_bounds;
    int16_t cur_x;

    ovl21_current_tile_y = cur_y;
    ovl21_terrain_cursor = row_terrain;
    ovl21_feature_cursor = row_feature;
    ovl21_visibility_cursor = row_vis;

    y_in_bounds = (cur_y > 0 && cur_y < (int16_t)(map_size_y - 1)) ? 1 : 0;

    if (ovl21_map_dirty_flag != 0) {
      ady = (int16_t)(cur_y - ovl21_cursor_tile_y);
      if (ady <= 0) {
        ady = (int16_t)(-ady);
      }
    }

    ovl21_tile_checker_phase = 0;
    ovl21_tile_pixel_x = (int16_t)((ovl21_grid_offset_x + rel_x) * ovl21_tile_pixel_width + (ovl21_tile_pixel_width >> 1));

    for (cur_x = tile_x; cur_x <= right_edge; ++cur_x) {
      int16_t x_in_bounds;
      uint16_t hide_tile;

      ovl21_current_tile_x = cur_x;
      x_in_bounds = (cur_x > 0 && cur_x < (int16_t)(map_size_x - 1)) ? 1 : 0;
      hide_tile = (x_in_bounds != 0 && y_in_bounds != 0) ? 0u : 1u;

      if (ovl21_map_dirty_flag != 0) {
        int16_t adx = (int16_t)(cur_x - ovl21_cursor_tile_x);
        if (adx <= 0) {
          adx = (int16_t)(-adx);
        }
        if (check_tile_adjacency((uint8_t)adx, (uint8_t)ady, (uint8_t)ovl21_map_dirty_flag) < 1) {
          hide_tile |= 1u;
        }
      }

      paint_map_tile(hide_tile);
      ovl21_tile_pixel_x = (int16_t)(ovl21_tile_pixel_x + ovl21_tile_pixel_width);

      if (x_in_bounds != 0 && y_in_bounds != 0) {
        ++ovl21_terrain_cursor;
        ++ovl21_feature_cursor;
        ++ovl21_visibility_cursor;
      }

      ovl21_tile_checker_phase ^= 1u;
    }

    ovl21_tile_pixel_y = (int16_t)(ovl21_tile_pixel_y + ovl21_tile_pixel_height);
    if (y_in_bounds != 0) {
      row_terrain += row_stride;
      row_feature += row_stride;
      row_vis += row_stride;
    }
  }
}

/* ovl_21 +0x2048 */
void render_viewport_for_nation(int16_t nation) {
  calculate_viewport_geometry();

  if (ovl21_grid_offset_x != 0 || ovl21_grid_offset_y != 0) {
    if (ovl21_minimap_texture != 0) {
      ovl21_blit_tiled_region(
          &ovl21_map_surface, ovl21_minimap_texture,
          0, 0, (int16_t)ovl21_map_surface.stride, (int16_t)ovl21_map_surface.height,
          0, -8);
    } else {
      ovl21_fill_surface_color(0, &ovl21_map_surface);
    }
  }

  render_clipped_tile_rectangle(viewport_left, viewport_top, (int16_t)scroll_x, nation, (int16_t)scroll_y);
}

/* ovl_21 +0x20CE */
void refresh_map_with_dirty_flag(int16_t dirty) {
  ovl21_map_dirty_flag = dirty;
  render_viewport_for_nation((int16_t)ovl21_view_nation_word);
  ovl21_map_dirty_flag = 0;
}

/* ovl_21 +0x20DE */
void reset_tile_visitors(void) {
  int16_t tile_y;
  int16_t tile_x;

  for (tile_y = 0; tile_y < (int16_t)map_size_y; ++tile_y) {
    for (tile_x = 0; tile_x < (int16_t)map_size_x; ++tile_x) {
      set_tile_visitor_nibble((uint8_t)tile_x, (uint8_t)tile_y, (uint8_t)-1);
    }
  }
}
