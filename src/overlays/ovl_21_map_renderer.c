/* World map viewport, minimap, and layered terrain rendering (overlay 21).
 * CASM annotations preserve the original Borland 8086 calling conventions,
 * register allocation, stack layout, and instruction encodings. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#include "../defs/types.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

/* One minimap pixel represents one world tile. */
enum MinimapGeometry {
  MINIMAP_WIDTH = 56,
  MINIMAP_HEIGHT = 39,
  MINIMAP_LAST_COLUMN = 55,
  MINIMAP_LAST_ROW = 38,
  MINIMAP_WIDTH_WITH_BORDER = 57,
  MINIMAP_HEIGHT_WITH_BORDER = 40,
  MINIMAP_HALF_WIDTH = 28,
  MINIMAP_HALF_HEIGHT = 19,
  MINIMAP_SCREEN_X = 252,
  MINIMAP_SCREEN_Y = 9
};
/* Module-specific resident calls retain their observed register-order ABI. */
/* @casm-stub addr=0x0DDB seg=0x0000 cc=far-caller */
extern void refresh_active_unit_veneer(int16_t draw);
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void render_unit_at_pixel(int16_t unit, int16_t flags, int16_t x, int16_t scale, int16_t width, int16_t y);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void clear_map_surface_pixels(uint16_t source_x, uint16_t source_row, uint16_t destination_x, uint16_t height, uint16_t width, uint16_t destination_y);
/* @casm-stub addr=0x211F seg=0x0000 cc=far-caller */
extern void redraw_map_trampoline(void);
/* @casm-stub addr=0x0DD6 seg=0x0000 cc=far-caller */
extern void refresh_tiles_trampoline(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x0DE0 seg=0x0000 cc=far-caller */
extern void draw_colonies_trampoline(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x0DEA seg=0x0000 cc=far-caller */
extern void draw_tribes_trampoline(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x05AC seg=0x0000 cc=far-caller */
extern uint8_t sample_sprite_color_trampoline(int16_t sprite);
/* @casm-stub addr=0x05B1 seg=0x0000 cc=far-caller */
extern uint8_t sample_tile_color_trampoline(int16_t tile);

/* @casm-stub addr=0x05A2 seg=0x0000 cc=far-caller */
extern void center_minimap_trampoline(void);

/* @casm-mem addr=0x8550 */
extern uint16_t map_pixel_width;
/* @casm-mem addr=0x8552 */
extern uint16_t map_pixel_height;

/* @casm-mem addr=0x9CCC */
extern int16_t minimap_left;

/* @casm-mem addr=0x9CCA */
extern int16_t minimap_top;

/* @casm-mem addr=0x017C */
extern int16_t cursor_tile_x;

/* @casm-mem addr=0x017E */
extern int16_t cursor_tile_y;

/* @casm-mem addr=0x0184 */
extern int16_t map_zoom;

/* @casm-mem addr=0x018A */
extern int16_t map_dirty_flag;

/* @casm-mem addr=0x5394 */
extern uint16_t active_nation_word;

/* DOS surface descriptors and nation-specific viewport records. */
struct NationMapView {
  int16_t x;
  int16_t y;
  int16_t zoom;
};
struct OverlayRenderSurface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};
/* @casm-mem addr=0x948E */
extern struct NationMapView nation_view_records[];
/* @casm-mem addr=0x2DA8 */
extern struct OverlayRenderSurface minimap_surface;
/* @casm-mem addr=0x839E */
extern struct OverlayRenderSurface map_surface;
/* @casm-mem addr=0x082C */
extern struct OverlayRenderSurface *minimap_texture;
/* @casm-mem addr=0xA576 */
extern uint8_t minimap_colors[29];

/* @casm-mem addr=0xA57E */
extern uint8_t minimap_palette_bank1[8];
/* @casm-mem addr=0xA586 */
extern uint8_t minimap_palette_bank2[8];
/* @casm-mem addr=0x0848 */
extern uint8_t nation_colors[16];
/* @casm-mem addr=0x8548 */
extern int16_t map_buffer_width;
/* @casm-mem addr=0x854A */
extern int16_t map_buffer_height;
/* @casm-mem addr=0x015A */
extern int16_t local_map_layers;
/* @casm-mem addr=0x53A2 */
extern int16_t reveal_all;
/* @casm-mem addr=0x0186 */
extern int16_t map_scale;
/* @casm-mem addr=0x0188 */
extern int16_t map_margin;
/* @casm-mem addr=0x0174 */
extern uint16_t sprite_sheet_offset;
/* @casm-mem addr=0x0176 */
extern uint16_t sprite_sheet_segment;
/* @casm-mem addr=0x016C */
extern uint16_t tile_sheet_offset;
/* @casm-mem addr=0x016E */
extern uint16_t tile_sheet_segment;
/* @casm-mem addr=0xA5A0 */
extern int16_t current_tile_x;
/* @casm-mem addr=0xA5A2 */
extern int16_t current_tile_y;
/* @casm-mem addr=0xA5A4 */
extern int16_t tile_pixel_x;
/* @casm-mem addr=0xA5A6 */
extern int16_t tile_pixel_y;
/* @casm-mem addr=0xA5A8 */
extern uint16_t tile_checker_phase;
/* @casm-mem addr=0x1EA4 */
extern uint8_t sprite_offset_x;
/* @casm-mem addr=0x1EA5 */
extern uint8_t sprite_offset_y;
/* @casm-mem addr=0xA89E */
extern uint8_t view_mask;
/* @casm-mem addr=0xA89F */
extern uint8_t current_features;
/* @casm-mem addr=0xA8A0 */
extern uint8_t current_visibility;
/* @casm-mem addr=0xA8A1 */
extern uint8_t current_terrain;
/* @casm-mem addr=0xA8A2 */
extern uint8_t normalized_terrain;
/* @casm-mem addr=0xA8A3 */
extern uint8_t land_neighbor_count;
/* @casm-mem addr=0xA8A4 */
extern uint8_t neighbor_min;
/* @casm-mem addr=0xA8A5 */
extern uint8_t neighbor_max;
/* @casm-mem addr=0xA8A6 */
extern uint8_t land_neighbor_mask;
/* @casm-mem addr=0x2D24 */
extern uint8_t coast_quadrants[4];
/* @casm-mem addr=0x00B4 */
extern int8_t neighbor_dx8[8];
/* @casm-mem addr=0x00BE */
extern int8_t neighbor_dy8[8];
/* @casm-mem addr=0x00A8 */
extern int8_t neighbor_dx4[4];
/* @casm-mem addr=0x00AE */
extern int8_t neighbor_dy4[4];
/* @casm-mem addr=0x5232 */
extern uint8_t unit_artwork_bytes[];
/* @casm-mem addr=0x0890 */
extern int16_t colony_render_mode;
/* @casm-mem addr=0x1EA2 */
extern int16_t active_unit_render_state;
/* @casm-mem addr=0x5390 */
extern int16_t cursor_game_mode;
/* @casm-mem addr=0x0826 */
extern int16_t render_busy;
/* @casm-mem addr=0x0828 */
extern uint8_t render_suppressed;
/* @casm-mem addr=0x018E */
extern int16_t hide_resources;
/* @casm-mem addr=0x8338 */
extern int16_t map_animation_x;
/* @casm-mem addr=0x833A */
extern int16_t map_animation_y;
/* @casm-mem addr=0xA598 address-space=far */
extern uint8_t *terrain_cursor;
/* @casm-mem addr=0xA594 address-space=far */
extern uint8_t *feature_cursor;
/* @casm-mem addr=0xA59C address-space=far */
extern uint8_t *visibility_cursor;
/* @casm-mem addr=0x089E address-space=far */
extern uint8_t *font_height_ptr;

/* @casm-mem addr=0x5AD4 */
extern int16_t tile_pixel_width;

/* @casm-mem addr=0x8326 */
extern int16_t tile_pixel_height;

/* @casm-mem addr=0x832A */
extern int16_t grid_offset_x;

/* @casm-mem addr=0x832C */
extern int16_t grid_offset_y;

/* @casm-mem addr=0x3144 */
extern uint8_t unit_tile_x_bytes[];
/* @casm-mem addr=0x3145 */
extern uint8_t unit_tile_y_bytes[];
/* @casm-mem addr=0x543F */
extern uint8_t nation_status_byte[];
/* @casm-mem addr=0xA5A8 */
extern uint8_t tile_checker_phase_byte;

/* @casm-stub addr=0x05A7 seg=0x0000 cc=far-caller */
extern void rectangle_update_trampoline(int16_t x, int16_t y, int16_t width, int16_t height, int16_t nation, int16_t white);
/* @casm-stub addr=0x0DEF seg=0x0000 cc=far-caller */
extern void unit_tile_trampoline(int16_t unit, int16_t colonies, int16_t nation);
/* @casm-stub addr=0x181F:0x0966 cc=far-caller reg-args=ax */
extern int16_t unit_damage_check(int16_t unit);
/* @casm-stub addr=0x181F:0x025E cc=far-callee */
extern void copy_tile_sample(uint16_t source_offset, uint16_t source_segment, int16_t tile, uint16_t descriptor, int16_t x, int16_t y);

/* Split far addresses preserve the original 16-bit offset/segment loads. */
/* @casm-mem addr=0x015C */
extern uint16_t terrain_layer_offset;
/* @casm-mem addr=0x015E */
extern uint16_t terrain_layer_segment;
/* @casm-mem addr=0x0160 */
extern uint16_t feature_layer_offset;
/* @casm-mem addr=0x0162 */
extern uint16_t feature_layer_segment;
/* @casm-mem addr=0x0168 */
extern uint16_t visibility_layer_offset;
/* @casm-mem addr=0x016A */
extern uint16_t visibility_layer_segment;
/* @casm-mem addr=0x5396 */
extern uint16_t view_nation_word;
/* @casm-mem addr=0x0184 */
extern uint8_t map_zoom_byte;
/* @casm-mem addr=0xA598 */
extern uint16_t terrain_cursor_offset;
/* @casm-mem addr=0xA59A */
extern uint16_t terrain_cursor_segment;
/* @casm-mem addr=0xA594 */
extern uint16_t feature_cursor_offset;
/* @casm-mem addr=0xA596 */
extern uint16_t feature_cursor_segment;
/* @casm-mem addr=0xA59C */
extern uint16_t visibility_cursor_offset;
/* @casm-mem addr=0xA59E */
extern uint16_t visibility_cursor_segment;

/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void ovl21_draw_sprite_sample(int16_t sprite, int16_t *descriptor, int16_t x, int16_t y, uint16_t source_offset, uint16_t source_segment);

struct OverlayUnitRenderRecord {
  uint8_t x;
  uint8_t y;
  uint8_t reserved_02;
  uint8_t owner_flags;
  uint8_t reserved_04[20];
  int16_t status;
  uint8_t reserved_1a[2];
};
/* @casm-mem addr=0x3144 */
extern struct OverlayUnitRenderRecord render_units[];
/* @casm-stub addr=0x0DE5 seg=0x0000 cc=far-caller */
extern void draw_unit_trampoline(int16_t unit);
/* @casm-stub addr=0x181F:0x02A8 cc=far-callee reg-args=ax,dx,bx */
extern void ovl21_render_colony_tile(int16_t colony_index, int16_t pixel_x, int16_t pixel_y, int16_t flag_a, int16_t flag_b, int16_t scale_pct, uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x211A seg=0x0000 cc=far-caller */
extern void ovl21_setup_viewport_trampoline(void);
/* @casm-stub addr=0x2124 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern void ovl21_render_tiles_trampoline(int16_t left, int16_t top, int16_t width, int16_t nation, int16_t height);
/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void ovl21_fill_surface_byte(uint8_t color, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x00C4 cc=far-caller */
extern void ovl21_blit_tiled_region(uint16_t dst_h, uint16_t dst_s, uint16_t dst_o, uint16_t dst_seg, uint16_t src_h, uint16_t src_s, uint16_t src_o, uint16_t src_seg, int16_t sx, int16_t sy, uint16_t w, uint16_t h, int16_t px, int16_t py);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,dx,bx */
extern void ovl21_draw_sprite_clipped(uint16_t sprite, int16_t x, struct OverlayRenderSurface *surface, int16_t y, uint16_t src_off, uint16_t src_seg);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=ax,bx,dx */
extern void ovl21_draw_sprite_scaled(uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t scale, int16_t y, uint16_t src_off, uint16_t src_seg);
/* @casm-stub addr=0x1A1F:0x098E cc=far-callee reg-args=ax,dx,bx */
extern void ovl21_blit_sprite_clipped(uint16_t sprite, int16_t x, struct OverlayRenderSurface *surface, int16_t y, uint16_t src_off, uint16_t src_seg);
/* @casm-stub addr=0x1A1F:0x0984 cc=far-callee reg-args=ax,bx,dx */
extern void ovl21_blit_sprite_scaled(uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t scale, int16_t y, uint16_t src_off, uint16_t src_seg);
/* @casm-stub addr=0x181F:0x025E cc=far-caller */
extern void ovl21_copy_tile_16x16(uint16_t src_off, uint16_t src_seg, uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0272 cc=far-callee */
extern void ovl21_copy_tile_scaled(uint16_t src_off, uint16_t src_seg, uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t y, int16_t zoom);
/* @casm-stub addr=0x181F:0x0268 cc=far-caller */
extern void ovl21_copy_tile_16x16_masked(uint16_t src_off, uint16_t src_seg, uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0286 cc=far-callee */
extern void ovl21_copy_tile_scaled_masked(uint16_t src_off, uint16_t src_seg, uint16_t sprite, struct OverlayRenderSurface *surface, int16_t x, int16_t y, int16_t zoom);
/* Byte-stride view of Unit.type, used by the stack artwork selector. */
/* @casm-mem addr=0x3146 */
extern uint8_t unit_type_bytes[];

/* Sample the center pixel of a sprite for its minimap palette color. */
/* @casm-func addr=0x0000 seg=0x0000 size=51 locals="uint16_t surface_segment, uint8_t *surface_offset, int16_t surface_stride, int16_t surface_height, uint8_t pixels[256]" pad-after=1 label=ovl_21_thunk_28B2 */
uint8_t sample_sprite_color(int16_t sprite) {
  uint16_t surface_segment;
  uint8_t *surface_offset;
  int16_t surface_height, surface_stride;
  uint8_t pixels[256];
  int16_t dimension = 16;
  surface_height = dimension;
  surface_stride = dimension;
  surface_offset = &pixels[0];
  surface_segment = dos_get_ss();
  {
    int16_t selected_sprite = sprite;
    int16_t *descriptor = &surface_height;
    ovl21_draw_sprite_sample(selected_sprite, descriptor, 0, 0, sprite_sheet_offset, sprite_sheet_segment);
  }
  return pixels[136];
}

/* Sample the center pixel of a terrain tile in a temporary 16x16 surface. */
/* @casm-func addr=0x0034 seg=0x0000 size=52 locals="uint16_t surface_segment, uint16_t surface_offset, int16_t surface_stride, int16_t surface_height, uint8_t pixels[256]" label=ovl_21_thunk_28C0 */
uint8_t sample_tile_color(int16_t tile) {
  uint16_t surface_segment, surface_offset;
  int16_t surface_height, surface_stride;
  uint8_t pixels[256];
  int16_t dimension = 16;
  surface_height = dimension;
  surface_stride = dimension;
  surface_offset = (uint16_t)(uintptr_t)&pixels[0];
  surface_segment = dos_get_ss();
  (/* @casm order=rtl */ copy_tile_sample(tile_sheet_offset, tile_sheet_segment, tile, (uint16_t)(uintptr_t)&surface_height, 0, 0));
  return pixels[136];
}

/* Build the minimap palette for base terrain, variants, and raised terrain. */
/* @casm-func addr=0x0068 seg=0x0000 size=107 save-regs=si no-prologue label=ovl_21_thunk_28DC */
void initialize_minimap_colors(void) {
  /* @casm loc=si form=sub-zero */ int16_t color = 0;
  do {
    minimap_colors[color] = sample_tile_color_trampoline(color);
    minimap_palette_bank2[color] = sample_tile_color_trampoline(color);
    minimap_palette_bank1[color] = sample_tile_color_trampoline(color);
    /* @casm form=inc */ ++color;
  } while (color < 8);
  minimap_colors[24] = sample_tile_color_trampoline(24);
  minimap_colors[TERRAIN_OCEAN] = sample_tile_color_trampoline(TERRAIN_OCEAN);
  minimap_colors[TERRAIN_HIGH_SEAS] = sample_tile_color_trampoline(TERRAIN_HIGH_SEAS);
  minimap_colors[27] = sample_sprite_color_trampoline(33);
  minimap_colors[28] = sample_sprite_color_trampoline(49);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x00D4 size=3 no-prologue */
int16_t minimap_return_zero(void) {
  return 0;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Center the minimap on the cursor, leaving the outer map border excluded. */
/* @casm-func addr=0x00D8 seg=0x0000 size=64 cc=far-caller no-prologue label=ovl_21_thunk_059A */
void center_minimap_on_cursor(void) {
  int16_t origin = cursor_tile_y;
  origin -= MINIMAP_HALF_HEIGHT;
  minimap_top = origin;
  {
    int16_t max_x = (map_size_x - MINIMAP_WIDTH_WITH_BORDER);
    minimap_left = (/* @casm order=rtl */ clamp_value(minimap_left = cursor_tile_x - MINIMAP_HALF_WIDTH, 1, max_x));
  }
  minimap_top = (/* @casm order=rtl */ clamp_value(minimap_top, 1, (map_size_y - MINIMAP_HEIGHT_WITH_BORDER)));
  return;
}

/* @casm-stub addr=0x181F:0x0290 cc=far-callee reg-args=ax,dx,bx */
extern uint32_t ovl21_surface_pixel_address(int16_t x, int16_t y, struct OverlayRenderSurface *surface);
/* Paint one minimap pixel per tile, honoring visibility, ownership, and terrain. */
/* @casm-func addr=0x0118 seg=0x0000 size=558 save-regs=di,si locals="int16_t col, uint8_t color @bp-0x3, uint8_t feature @bp-0x4, uint8_t reserved_18[20], int16_t row, uint8_t terrain @bp-0x1B, uint8_t owner @bp-0x1C, uint16_t vis_mask, int16_t map_stride, int16_t surface_stride, uint16_t dest_seg, uint16_t dest_off, uint16_t terrain_seg, uint16_t terrain_off, uint16_t feature_seg, uint16_t feature_off, uint16_t vis_seg, uint16_t vis_off, uint16_t owner_seg, uint16_t owner_off, uint8_t reserved_38[2]" label=ovl_21_thunk_2896 */
void update_minimap_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t nation, int16_t force_white) {
  int16_t col, row, map_stride, surface_stride;
  uint8_t color, feature, terrain, owner;
  uint16_t vis_mask, dest_seg, dest_off, terrain_seg, terrain_off, feature_seg, feature_off, vis_seg, vis_off, owner_seg, owner_off;
  if (nation >= 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)nation;
      uint16_t mask = 16;
      mask <<= shift;
      vis_mask = mask;
    }
    /* @casm branch=short pad=nop */ goto setup;
  }
  vis_mask = 0;
  setup:
  {
    int16_t tile_x = x;
    int16_t tile_y = y;
    uint32_t ptr = screen_ptr_a(tile_x, tile_y);
    terrain_off = (uint16_t)ptr;
    terrain_seg = (uint16_t)(ptr >> 16);
    ptr = screen_ptr_b(tile_x, tile_y);
    feature_off = (uint16_t)ptr;
    feature_seg = (uint16_t)(ptr >> 16);
    ptr = screen_ptr_d(tile_x, tile_y);
    vis_off = (uint16_t)ptr;
    vis_seg = (uint16_t)(ptr >> 16);
    ptr = screen_ptr_c(tile_x, tile_y);
    owner_off = (uint16_t)ptr;
    owner_seg = (uint16_t)(ptr >> 16);
    {
      int16_t pixel_x = tile_x;
      pixel_x -= minimap_left;
      pixel_x += MINIMAP_SCREEN_X;
      int16_t pixel_y = tile_y;
      pixel_y -= minimap_top;
      pixel_y += MINIMAP_SCREEN_Y;
      ptr = (/* @casm form=lea */ ovl21_surface_pixel_address(pixel_x, pixel_y, &minimap_surface));
    }
    dest_off = (uint16_t)ptr;
    dest_seg = (uint16_t)(ptr >> 16);
  }
  {
    int16_t stride = map_size_x;
    map_stride = stride;
    stride = minimap_surface.stride;
    surface_stride = stride;
  }
  row = 0;
  if (height <= 0) {
    /* @casm branch=near */ goto done;
  }
  {
    /* @casm loc=cx */ int16_t row_width = width;
    uint8_t value;
  row_start:
    col = 0;
    if (/* @casm form=or */ row_width > 0) goto pixel;
    /* @casm branch=near */ goto next_row;
  pixel:
    {
      uint16_t off = terrain_off;
      dos_set_es(terrain_seg);
      /* @casm form=inc */ ++terrain_off;
      value = dos_es_load8(off);
      terrain = value;
      off = owner_off;
      dos_set_es(owner_seg);
      /* @casm form=inc */ ++owner_off;
      value = dos_es_load8(off);
      owner = value;
      off = feature_off;
      dos_set_es(feature_seg);
      /* @casm form=inc */ ++feature_off;
      value = dos_es_load8(off);
      feature = value;
      off = vis_off;
      dos_set_es(vis_seg);
      /* @casm form=inc */ ++vis_off;
      value = dos_es_load8(off);
      color = value;
    }
    if (force_white != 0) {
      color = 15;
      goto store_pixel;
    }
    if (vis_mask != 0) {
      {
        uint16_t visible = color;
        if ((vis_mask & visible) == 0) {
          color = (uint8_t)(visible >> 8);
          goto store_pixel;
        }
        value = (uint8_t)visible;
      }
    }
    color = 0;
    if ((feature & 2) == 0) goto check_unit;
    {
      int16_t n16 = (uint16_t)(owner >> 4);
      value = (uint8_t)(value); /* Preserve AL allocation through the DL shift. */
      uint16_t idx;
      uint8_t val;
      if (n16 >= 4) {
        idx = n16;
        val = nation_colors[idx];
        /* @casm branch=short pad=nop */ goto colony_color;
      }
      idx = n16;
      val = nation_colors[idx];
    colony_color:
      color = val;
    }
    /* @casm branch=short pad=nop */ goto check_color;
  check_unit:
    if ((feature & 1) == 0) goto check_color;
    {
      int16_t tx = x;
      tx += col;
      int16_t ty = row;
      ty += y;
      /* @casm loc=si */ int16_t unit = find_unit_at_tile(tx, ty);
      if (/* @casm form=or */ unit < 0) goto check_color;
      uint16_t record = unit * UNIT_STRIDE;
      {
        uint16_t flags = (uint8_t)unit_field_1[record];
        uint8_t shift = (uint8_t)nation;
        /* @casm loc=dx */ uint16_t mask = 16;
        mask <<= shift;
        if ((mask & flags) == 0) {
          if (reveal_all == 0) goto check_color;
        }
      }
      {
        uint8_t n = owner;
        n >>= 4;
        /* @casm loc=ax form=sub-zero */ uint16_t n16 = (uint16_t)n;
        /* @casm loc=di */ int16_t idx = n16;
        uint8_t val;
        if (idx >= 4) {
          val = nation_colors[idx];
          /* @casm branch=short pad=nop2 */ goto unit_color;
        }
        val = nation_colors[idx];
      unit_color:
        color = val;
      }
      if (unit_type_bytes[record] != 16) goto check_color;
      {
        uint8_t own = unit_field_1[record];
        own &= 0xf;
        if (own == (uint8_t)nation) goto check_color;
      }
      if (reveal_all != 0) goto check_color;
      /* Link word is at DS:0x315E + record (0x17 past owner byte). */
      if (*(int16_t *)(unit_field_1 + record + 0x17) >= 0) goto check_color;
      color = 8;
    }
  check_color:
    if (color != 0) goto store_pixel;
    if ((terrain & 32) != 0) {
      {
        uint8_t value = terrain & 0x80;
        value = (uint8_t)(((uint8_t)-(value < 1)) & 1u);
        value += 27;
        terrain = value;
      }
      /* @casm branch=short pad=nop */ goto terrain_color;
    }
    terrain &= TERRAIN_INDEX_MASK;
  terrain_color:
    {
      uint16_t idx = (uint16_t)terrain;
      uint8_t val = minimap_colors[idx];
      color = val;
    }
  store_pixel:
    {
      uint8_t val = color;
      uint16_t off = dest_off;
      dos_set_es(dest_seg);
      /* @casm form=inc */ ++dest_off;
      dos_es_store8(off, val);
      int16_t limit = width;
      /* @casm form=inc */ ++col;
      if (col < limit) {
        /* @casm branch=near */ goto pixel;
      }
      row_width = limit;
    }
  next_row:
    {
      int16_t rest = map_stride;
      rest -= row_width;
      terrain_off += rest;
      rest = map_stride;
      rest -= row_width;
      feature_off += rest;
      rest = map_stride;
      rest -= row_width;
      owner_off += rest;
      rest = map_stride;
      rest -= row_width;
      vis_off += rest;
      rest = surface_stride;
      rest -= row_width;
      dest_off += rest;
      rest = height;
      /* @casm form=inc */ ++row;
      if (row >= rest) goto done;
      /* @casm branch=near */ goto row_start;
    }
  }
  done:
  return;
}

/* @casm-func addr=0x0346 seg=0x0000 size=26 label=ovl_21_thunk_28CE */
void update_minimap_full(int16_t nation) {
  rectangle_update_trampoline(minimap_left, minimap_top, MINIMAP_WIDTH, MINIMAP_HEIGHT, nation, 0);
  return;
}
/* @casm-stub addr=0x05B6 seg=0x0000 cc=far-caller */
extern void ovl21_draw_minimap_contents_trampoline(int16_t nation);
/* Clip the damaged region to the minimap and redraw the viewport outline. */
/* @casm-func addr=0x0360 seg=0x0000 size=293 save-regs=di,si locals="int16_t clipped_y, int16_t clipped_x" label=ovl_21_thunk_0E38 */
void update_minimap_dirty_region(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present, int16_t nation, int16_t force_white) {
  int16_t clipped_y;
  int16_t clipped_x;
  int16_t cur_x = x;
  int16_t cur_y = y;
  center_minimap_trampoline();
  {
    int16_t max_row = cur_y;
    if (cur_y < minimap_top) cur_y = minimap_top;
    clipped_y = cur_y;
    max_row += height;
    /* @casm form=dec */ --max_row;
    /* @casm loc=cx */ int16_t limit_y = minimap_top;
    limit_y += MINIMAP_LAST_ROW;
    if (max_row > limit_y) max_row = limit_y;
    max_row -= cur_y;
    /* @casm form=inc */ ++max_row;
    if (max_row < 0) /* @casm form=sub-zero */ max_row = 0;
    height = max_row;
  }
  {
    int16_t clamped_x = cur_x;
    cur_x += width;
    if (clamped_x < minimap_left) clamped_x = minimap_left;
    clipped_x = clamped_x;
    /* @casm loc=cx */ int16_t span_w = /* @casm form=lea */ (cur_x + -1);
    int16_t limit_x = minimap_left;
    limit_x += MINIMAP_LAST_COLUMN;
    if (span_w > limit_x) span_w = limit_x;
    span_w -= clamped_x;
    /* @casm form=inc */ ++span_w;
    if (span_w < 0) /* @casm form=sub-zero */ span_w = 0;
    width = span_w;
    if (/* @casm form=or */ span_w == 0) {
      /* @casm branch=near */ goto done;
    }
    if (height == 0) {
      /* @casm branch=near */ goto done;
    }
    rectangle_update_trampoline(clipped_x, clipped_y, span_w, height, nation, force_white);
  }
  {
    /* @casm loc=ax */ int16_t bottom_y = minimap_top;
    bottom_y += MINIMAP_LAST_ROW;
    if (bottom_y > viewport_bottom) bottom_y = viewport_bottom;
    bottom_y -= minimap_top;
    bottom_y += MINIMAP_SCREEN_Y;
    /* @casm loc=ax */ int16_t left_x = minimap_left;
    /* @casm loc=bx */ int16_t right_x = left_x;
    right_x += MINIMAP_LAST_COLUMN;
    if (right_x > viewport_right) right_x = viewport_right;
    right_x -= left_x;
    if (left_x < viewport_left) left_x = viewport_left;
    left_x -= minimap_left;
    left_x += MINIMAP_SCREEN_X;
    int16_t right_out = /* @casm form=lea */ (right_x + MINIMAP_SCREEN_X);
    /* @casm loc=dx */ int16_t top_y = minimap_top;
    if (top_y < viewport_top) top_y = viewport_top;
    top_y -= minimap_top;
    top_y += MINIMAP_SCREEN_Y;
    (/* @casm order=rtl stage=after-push */ draw_rect_outline(left_x, top_y, right_out, 15, bottom_y,
        minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment));
  }
  if (present == 0) goto done;
  {
    int16_t dst_y = clipped_y;
    dst_y -= minimap_top;
    dst_y += MINIMAP_SCREEN_Y;
    int16_t src_y = dst_y;
    int16_t src_x = clipped_x;
    src_x -= minimap_left;
    src_x += MINIMAP_SCREEN_X;
    int16_t dst_x = src_x;
    clear_map_surface_pixels(src_x, src_y, dst_x, height, width, dst_y);
  }
  done:
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Render the minimap and optionally copy its display region to the screen. */
/* @casm-func addr=0x0486 seg=0x0000 size=278 label=ovl_21_thunk_28A4 */
void draw_minimap(int16_t present, int16_t nation) {
  center_minimap_trampoline();
  if (minimap_texture == 0) {
    fill_rect_solid(241, 8, 79, 0, 41, minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment);
    goto draw_border;
  }
  (/* @casm order=rtl form=reset-sp */ ovl21_blit_tiled_region(
      minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment,
      minimap_texture->height, minimap_texture->stride, minimap_texture->offset, minimap_texture->segment,
      241, 8, 79, 41, 0, 0));
  draw_border:
  (draw_rect_outline(251, 8, 308, 6, 48,
      minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment));
  (/* @casm form=reset-sp */ ovl21_draw_minimap_contents_trampoline(nation));
  {
    /* @casm loc=ax */ int16_t bottom_y = minimap_top;
    bottom_y += MINIMAP_LAST_ROW;
    if (bottom_y > viewport_bottom) bottom_y = viewport_bottom;
    bottom_y -= minimap_top;
    bottom_y += MINIMAP_SCREEN_Y;
    /* @casm loc=ax */ int16_t left_x = minimap_left;
    /* @casm loc=bx */ int16_t right_x = left_x;
    right_x += MINIMAP_LAST_COLUMN;
    if (right_x > viewport_right) right_x = viewport_right;
    right_x -= left_x;
    if (left_x < viewport_left) left_x = viewport_left;
    left_x -= minimap_left;
    left_x += MINIMAP_SCREEN_X;
    int16_t right_out = /* @casm form=lea */ (right_x + MINIMAP_SCREEN_X);
    /* @casm loc=dx */ int16_t top_y = minimap_top;
    if (top_y < viewport_top) top_y = viewport_top;
    top_y -= minimap_top;
    top_y += MINIMAP_SCREEN_Y;
    (/* @casm order=rtl stage=after-push */ draw_rect_outline(left_x, top_y, right_out, 15, bottom_y,
        minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment));
  }
  if (present != 0) {
    {
      int16_t sx = 241;
      clear_map_surface_pixels(sx, 8, sx, 41, 79, 8);
    }
  }
  return;
}

/* @casm-func addr=0x059C seg=0x0000 size=5 cc=far-caller no-prologue pad-after=1 */
void center_minimap(void) {
  center_minimap_trampoline();
  return;
}
/* @casm-thunk target=0x181f:0x59a label=center_minimap_veneer */
/* @casm-thunk target=0x1a1f:0x896 label=update_minimap_veneer */
/* @casm-thunk target=0x1a1f:0x8b2 label=sample_sprite_color_veneer */
/* @casm-thunk target=0x1a1f:0x8c0 label=sample_tile_color_veneer */
/* @casm-thunk target=0x1a1f:0x8ce label=update_minimap_full_veneer */
/* @casm-pad bytes=1 byte=0x00 */

/* Clamp inclusive tile coordinates to the current viewport. */
/* @casm-func addr=0x05BC seg=0x0000 size=69 label=ovl_21_thunk_2906 */
void clip_viewport_edges(int16_t *left, int16_t *top, int16_t *right, int16_t *bottom) {
  int16_t *edge = left;
  int16_t coordinate = *edge;
  if (coordinate < viewport_left) coordinate = viewport_left;
  *edge = coordinate;
  edge = top;
  coordinate = *edge;
  if (coordinate < viewport_top) coordinate = viewport_top;
  *edge = coordinate;
  edge = right;
  coordinate = *edge;
  if (coordinate > viewport_right) coordinate = viewport_right;
  *edge = coordinate;
  edge = bottom;
  coordinate = *edge;
  if (coordinate > viewport_bottom) coordinate = viewport_bottom;
  *edge = coordinate;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Clip an origin and extent to the viewport, allowing an empty rectangle. */
/* @casm-func addr=0x0602 seg=0x0000 size=118 save-regs=di,si locals="int16_t right_edge, int16_t bottom_edge" label=ovl_21_thunk_2914 */
void clip_viewport_rectangle(int16_t *left, int16_t *top, int16_t *width, int16_t *height) {
  int16_t right_edge, bottom_edge;
  /* Reuse BX for width then top, and SI for left then width. */
  int16_t *bx_edge = width;
  int16_t horizontal = *bx_edge;
  /* @casm loc=si */ int16_t *si_edge = left;
  horizontal += *si_edge;
  /* @casm form=dec */ --horizontal;
  right_edge = horizontal;
  int16_t *height_ptr = height;
  horizontal = *height_ptr;
  bx_edge = top;
  horizontal += *bx_edge;
  /* @casm form=dec */ --horizontal;
  bottom_edge = horizontal;
  horizontal = viewport_right;
  if (horizontal > right_edge) horizontal = right_edge;
  int16_t vertical = *si_edge;
  if (vertical < viewport_left) vertical = viewport_left;
  *si_edge = vertical;
  horizontal -= vertical;
  /* @casm form=inc */ ++horizontal;
  si_edge = width;
  *si_edge = horizontal;
  vertical = viewport_bottom;
  if (vertical > bottom_edge) vertical = bottom_edge;
  /* @casm loc=dx */ int16_t top_edge = *bx_edge;
  if (top_edge < viewport_top) top_edge = viewport_top;
  *bx_edge = top_edge;
  vertical -= top_edge;
  /* @casm form=inc */ ++vertical;
  *height_ptr = vertical;
  if (/* @casm form=or */ horizontal < 0) /* @casm form=sub-zero */ horizontal = 0;
  *si_edge = horizontal;
  if (/* @casm form=or */ vertical < 0) /* @casm form=sub-zero */ vertical = 0;
  *height_ptr = vertical;
  return;
}
/* Copy a tile rectangle from the viewport buffer into the display surface. */
/* @casm-func addr=0x0678 seg=0x0000 size=105 locals="uint8_t reserved_08[8]" label=ovl_21_thunk_032C */
void copy_map_rectangle_to_minimap(int16_t x, int16_t y, int16_t width, int16_t height) {
  uint8_t reserved_08[8];
  int16_t y_px = grid_offset_y;
  y_px -= viewport_top;
  y_px += y;
  y_px *= tile_pixel_height;
  int16_t py_cx = y_px;
  /* @casm loc=bx */ int16_t w_bx;
  int16_t h_px;
  {
    /* @casm loc=ax */ int16_t w_px = width;
    w_px *= tile_pixel_width;
    /* @casm loc=dx */ int16_t w_dx = w_px;
    h_px = height;
    w_bx = w_dx;
    h_px *= tile_pixel_height;
  }
  {
    int16_t py_dx = py_cx;
    int16_t src_x = grid_offset_x;
    src_x -= viewport_left;
    src_x += x;
    /* @casm loc=cx */ int16_t saved_y = py_dx;
    src_x *= tile_pixel_width;
    int16_t dst_x = src_x;
    (copy_huge_memory_block(dst_x, saved_y, src_x, h_px, w_bx, ((py_cx + 8)),
        minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment,
        map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment));
  }
  return;
}

/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x06E2 seg=0x0000 size=53 no-prologue label=ovl_21_thunk_1296 */
void copy_map_to_display(void) {
  (copy_huge_memory_block(0, 0, 0, map_pixel_height, map_pixel_width, 8,
      minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment,
      map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment));
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Reveal tiles in pseudorandom order, pacing updates with the game timer. */
/* @casm-func addr=0x0718 seg=0x0000 size=187 locals="uint16_t tile_index, int32_t last_tick, uint8_t reserved_08[2], uint16_t tile_total, uint16_t lfsr, uint8_t reserved_0e[2], int16_t counter, uint8_t reserved_18[8]" label=ovl_21_thunk_1288 */
void present_map_tiles_pseudorandomly(void) {
  uint16_t tile_index;
  int32_t last_tick;
  uint8_t reserved_08[2];
  uint16_t tile_total, lfsr;
  uint8_t reserved_0e[2];
  int16_t counter;
  uint8_t reserved_18[8];
  uint16_t row;
  lfsr = 1;
  counter = 0;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
    (/* @casm order=rtl */ (last_tick = casm_make32(zero, zero)));
  }
  tile_total = (uint16_t)((int16_t)scroll_y * (int16_t)scroll_x);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    map_animation_y = zero;
    map_animation_x = zero;
  }
  next_step:
  {
    uint16_t value = lfsr;
    uint16_t bit = value & 1;
    value >>= 1;
    if (!(!bit)) {
      value ^= 0xb400;
    }
    lfsr = value;
  }
  {
    uint16_t value = lfsr;
    /* @casm form=dec */ --value;
    tile_index = value;
    if (value >= tile_total) goto advance;
    row = value / scroll_x;
  }
  {
    /* @casm loc=dx */ int16_t px_dx;
    {
      int16_t px_ax = (int16_t)(tile_index % scroll_x) + grid_offset_x;
      px_ax = (int16_t)((int32_t)px_ax * tile_pixel_width);
      px_dx = px_ax;
    }
    {
      int16_t py = (int16_t)row;
      py += grid_offset_y;
      {
        int16_t px = px_dx;
        py = (int16_t)((int32_t)py * tile_pixel_height);
        py += 8;
        {
          /* @casm loc=dx */ int16_t pixel_row = py;
          int16_t pixel_col = px;
          load_and_draw_image(pixel_col, pixel_col, pixel_row, tile_pixel_height, tile_pixel_width, py);
        }
      }
    }
  }
  if (tile_total > 0xb4) goto advance;
  if (((uint16_t)(last_tick >> 16) | (uint16_t)last_tick) == 0) goto take_tick;
  wait_tick:
  {
    int32_t elapsed = (int32_t)get_vsync_timer_count();
    elapsed -= last_tick;
    if (/* @casm form=or */ elapsed < 1) goto wait_tick;
  }
  take_tick:
  last_tick = get_vsync_timer_count();
  advance:
  /* @casm form=inc */ ++counter;
  if (counter != 0) {
    /* @casm branch=near */ goto next_step;
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x07D4 seg=0x0000 size=23 no-prologue label=ovl_21_thunk_28EA */
void clear_map_surface(void) {
  clear_map_surface_pixels(0, 8, 0, map_pixel_height, map_pixel_width, 8);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x07EC seg=0x0000 size=69 locals="uint8_t reserved_08[8]" label=ovl_21_thunk_28F8 */
void present_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  uint8_t reserved_08[8];
  int16_t py;
  {
    int16_t py_tmp = (int16_t)((int32_t)(grid_offset_y - viewport_top + y) * tile_pixel_height);
    py_tmp += 8;
    py = py_tmp;
  }
  /* @casm loc=dx */ int16_t pw_dx;
  {
    int16_t pw_ax = (int16_t)((int32_t)width * tile_pixel_width);
    pw_dx = pw_ax;
  }
  /* @casm loc=ax */ int16_t ph = height;
  /* @casm loc=bx */ int16_t pw = pw_dx;
  ph = (int16_t)((int32_t)ph * tile_pixel_height);
  {
    int16_t px = (int16_t)((int32_t)(grid_offset_x - viewport_left + x) * tile_pixel_width);
    load_and_draw_image(px, px, py, ph, pw, py);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Draw visible native settlements intersecting the requested tile rectangle. */
/* @casm-func addr=0x0832 seg=0x0000 size=232 locals="int16_t tile_y, int16_t tile_x, uint8_t *tribe_ptr, int16_t tribe_index, uint8_t visibility_mask @bp-0x9, int16_t right_edge, int16_t bottom_edge" label=ovl_21_thunk_294C */
void draw_tribes_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t tile_y, tile_x;
  uint8_t *tribe_ptr;
  int16_t tribe_index;
  uint8_t visibility_mask;
  int16_t right_edge, bottom_edge;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)view_nation;
    shift += 4;
    uint8_t bit = (uint8_t)(1 << shift);
    visibility_mask = bit;
  }
  {
    int16_t edge = width;
    edge += x;
    /* @casm form=dec */ --edge;
    right_edge = edge;
    edge = height;
    edge += y;
    /* @casm form=dec */ --edge;
    bottom_edge = edge;
  }
  (/* @casm order=rtl */ ovl_21_thunk_2906__far_1A1F_0906(&x, &y, &right_edge, &bottom_edge));
  tribe_index = 0;
  if ((int16_t)tribe_count <= 0) {
    /* @casm branch=near */ goto done;
  }
  tribe_ptr = (uint8_t *)0x54ec;
  loop:
  {
    uint8_t *ptr = tribe_ptr;
    int16_t tx = ptr[0];
    tile_x = tx;
    /* @casm loc=cx form=sub-zero */ int16_t ty = ptr[1];
    tile_y = ty;
    if (tx < x) goto next;
    if (right_edge < tx) goto next;
    tx = y;
    if (ty < tx) goto next;
    tx = ty;
    if (bottom_edge < tx) goto next;
    {
      uint8_t seen = screen_read_d(tile_x, tx);
      if ((visibility_mask & seen) != 0) goto visible;
    }
  }
  if (reveal_all == 0) goto next;
  visible:
  {
    int16_t px_dx;
    {
      int16_t px_ax = (int16_t)((int32_t)(grid_offset_x - viewport_left + tile_x) * tile_pixel_width);
      px_dx = px_ax;
    }
    /* @casm loc=ax */ int16_t py_in = grid_offset_y - viewport_top + tile_y;
    /* @casm loc=cx */ int16_t px = px_dx;
    int16_t py = (int16_t)((int32_t)py_in * tile_pixel_height);
    (render_tribe_tile(
        py, px, tribe_index, map_scale,
        map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment));
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)) && !defined(__CASM__)
    if (tribe_index >= 0 && tribe_index < 71 && (Tribe[tribe_index].state & 0x80U) != 0U) {
      uint8_t *surf = dos_make_far_ptr(map_surface.segment, map_surface.offset);
      int16_t stride = (int16_t)map_surface.stride;
      int16_t sh = (int16_t)map_surface.height;
      uint8_t st = Tribe[tribe_index].state;
      uint8_t fill = ((st & 0x02U) != 0U && (st & 0x04U) == 0U) ? 11U : 14U;
      if (surf && stride > 0 && sh > 0) {
        if (tile_pixel_width >= 8 && tile_pixel_height >= 8) {
          static const uint8_t badge[5][5] = {
            {0, 1, 1, 1, 0},
            {1, 2, 2, 2, 1},
            {1, 2, 3, 2, 1},
            {1, 2, 2, 2, 1},
            {0, 1, 1, 1, 0}
          };
          int16_t bx = (int16_t)(px + tile_pixel_width - 6);
          int16_t by = (int16_t)(py + 1);
          int16_t rx, ry;
          for (ry = 0; ry < 5; ++ry) {
            int16_t dy = (int16_t)(by + ry);
            if (dy < 0 || dy >= sh) continue;
            for (rx = 0; rx < 5; ++rx) {
              int16_t dx = (int16_t)(bx + rx);
              uint8_t m = badge[ry][rx];
              if (m == 0 || dx < 0 || dx >= stride) continue;
              surf[(int32_t)dy * (int32_t)stride + (int32_t)dx] =
                  (m == 1) ? 0U : ((m == 3) ? 15U : fill);
            }
          }
        } else {
          int16_t bx = (int16_t)(px + tile_pixel_width - 2);
          int16_t by = (int16_t)(py + 1);
          if (bx >= 0 && bx < stride && by >= 0 && by < sh) {
            surf[(int32_t)by * (int32_t)stride + (int32_t)bx] = fill;
          }
        }
      }
    }
#endif
  }
  next:
  tribe_ptr += 18;
  {
    int16_t count = tribe_count;
    /* @casm form=inc */ ++tribe_index;
    if (tribe_index >= count) goto done;
    /* @casm branch=near */ goto loop;
  }
  done:
  return;
}

/* @casm-func addr=0x091A seg=0x0000 size=24 no-prologue label=ovl_21_thunk_1888 */
void draw_visible_tribes(void) {
  draw_tribes_trampoline(viewport_left, viewport_top, scroll_x, scroll_y);
  return;
}

/* Draw colonies in the clipped rectangle with zoom-dependent labels. */
/* @casm-func addr=0x0932 seg=0x0000 size=326 save-regs=di,si locals="int16_t colony_index, uint8_t *colony_ptr, int16_t pixel_x, int16_t pixel_y, int16_t show_pop, int16_t show_name, uint8_t visibility_mask @bp-0xD, int16_t right_edge, int16_t bottom_edge" label=ovl_21_thunk_2922 */
void draw_colonies_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t colony_index;
  uint8_t *colony_ptr;
  int16_t pixel_x, pixel_y, show_pop, show_name;
  uint8_t visibility_mask;
  int16_t right_edge, bottom_edge;
  int16_t col_x;
  int16_t col_y;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)view_nation;
    shift += 4;
    uint8_t bit = (uint8_t)(1 << shift);
    visibility_mask = bit;
  }
  {
    int16_t edge = width;
    edge += x;
    /* @casm form=dec */ --edge;
    right_edge = edge;
    edge = height;
    edge += y;
    /* @casm form=dec */ --edge;
    bottom_edge = edge;
  }
  (/* @casm order=rtl */ ovl_21_thunk_2906__far_1A1F_0906(&x, &y, &right_edge, &bottom_edge));
  colony_index = 0;
  if ((int16_t)colony_count <= 0) {
    /* @casm branch=near */ goto done;
  }
  colony_ptr = (uint8_t *)0x5d46;
  loop:
  {
    uint8_t *ptr = colony_ptr;
    int16_t cx_val = ptr[0];
    col_x = cx_val;
    /* @casm loc=cx form=sub-zero */ int16_t cy_val = ptr[1];
    col_y = cy_val;
    if (cx_val < x) {
      /* @casm branch=near */ goto next;
    }
    if (right_edge < col_x) {
      /* @casm branch=near */ goto next;
    }
    if (y > col_y) {
      /* @casm branch=near */ goto next;
    }
    if (bottom_edge < col_y) {
      /* @casm branch=near */ goto next;
    }
  }
  {
    int16_t vis = ovl_03_thunk_1996__far_191F_0996(colony_index, view_nation_word);
    if (/* @casm form=or */ vis == 0) {
      /* @casm branch=near */ goto next;
    }
  }
  {
    uint8_t seen = screen_read_d(col_x, col_y);
    if ((visibility_mask & seen) != 0) goto visible;
  }
  if (reveal_all == 0) goto next;
  visible:
  pixel_x = (col_x - viewport_left + grid_offset_x) * tile_pixel_width;
  pixel_y = (col_y - viewport_top + grid_offset_y) * tile_pixel_height;
  if (map_zoom != 0) goto no_name;
  if (colony_render_mode != 0) goto no_name;
  show_name = 1;
  /* @casm branch=short pad=nop */ goto check_pop;
  no_name:
  show_name = 0;
  check_pop:
  if (map_zoom != 0) goto no_pop;
  if (colony_render_mode != 0) goto no_pop;
  show_pop = 1;
  goto draw_col;
  no_pop:
  show_pop = 0;
  draw_col:
  (ovl21_render_colony_tile(
      colony_index, pixel_x, pixel_y, show_pop, show_name, map_scale,
      map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment));
  next:
  colony_ptr += 0xca;
  {
    int16_t count = colony_count;
    /* @casm form=inc */ ++colony_index;
    if (colony_index >= count) goto done;
    /* @casm branch=near */ goto loop;
  }
  done:
  return;
}

/* @casm-func addr=0x0A78 seg=0x0000 size=24 no-prologue label=ovl_21_thunk_1896 */
void draw_visible_colonies(void) {
  draw_colonies_trampoline(viewport_left, viewport_top, scroll_x, scroll_y);
  return;
}
/* Select representative artwork for a unit stack, preferring ships where appropriate. */
/* @casm-func addr=0x0A90 seg=0x0000 size=236 save-regs=di,si locals="int16_t tail_unit, int16_t ship_unit, int16_t fallback_art, uint8_t reserved_0a[4]" */
int16_t select_unit_stack_artwork(int16_t unit_index, int16_t mode, int16_t include_colonies, int16_t *has_stack) {
  int16_t tail_unit, ship_unit, fallback_art;
  uint8_t reserved_0a[4];
  int16_t cur_mode = mode;
  /* @casm loc=si */ int16_t cur_unit;
  uint16_t rec;
  {
    int16_t neg1 = -1;
    ship_unit = neg1;
    fallback_art = neg1;
  }
  if (/* @casm form=or */ cur_mode != 0) {
    if (include_colonies != 0) goto find_tail;
  }
  rec = unit_index * UNIT_STRIDE;
  {
    int16_t col = (find_colony_at_coords_validated(unit_tile_x_bytes[rec], unit_tile_y_bytes[rec]));
    if (/* @casm form=or */ col < 0) goto find_tail;
    /* @casm branch=near */ goto return_fallback;
  }
  find_tail:
  {
    int16_t tail = find_unit_list_tail(unit_index);
    tail_unit = tail;
    int16_t prev = get_unit_prev_idx(tail);
    if (/* @casm form=or */ prev >= 0) {
      prev = 1;
    } else {
      /* @casm form=sub-zero */ prev = 0;
    }
    {
      int16_t *flag_ptr = has_stack;
      *flag_ptr = prev;
    }
  }
  if (/* @casm form=or */ cur_mode != 0) goto check_include;
  unit_index = tail_unit;
  scan_stack:
  cur_unit = tail_unit;
  if (/* @casm form=or */ cur_unit < 0) goto reload_ship;
  cur_mode = ship_unit;
  scan_loop:
  rec = cur_unit * UNIT_STRIDE;
  {
    uint8_t utype = unit_type_bytes[rec];
    if (utype < UNIT_TYPE_SHIP_MIN) goto step_prev;
    if (utype > 17) goto step_prev;
    cur_mode = cur_unit;
  }
  step_prev:
  cur_unit = get_unit_prev_idx(cur_unit);
  if (/* @casm form=or */ cur_unit >= 0) goto scan_loop;
  after_scan:
  if (mode != 0) {
    rec = unit_index * UNIT_STRIDE;
    {
      uint8_t utype = unit_type_bytes[rec];
      if (utype >= UNIT_TYPE_SHIP_MIN) {
        if (utype <= 17) goto return_fallback;
      }
    }
    if (/* @casm form=or */ cur_mode < 0) goto return_fallback;
  }
  if (/* @casm form=or */ cur_mode < 0) goto use_unit_rec;
  rec = cur_mode * UNIT_STRIDE;
  goto lookup_artwork;
  check_include:
  if (include_colonies == 0) goto scan_stack;
  goto use_unit_rec;
  reload_ship:
  cur_mode = ship_unit;
  /* @casm branch=short pad=nop */ goto after_scan;
  return_fallback:
  cur_unit = fallback_art;
  /* @casm pad=nop */ return cur_unit;
  use_unit_rec:
  rec = unit_index * UNIT_STRIDE;
  lookup_artwork:
  {
    uint16_t type_idx = unit_type_bytes[rec];
    uint16_t base = type_idx;
    type_idx <<= 1;
    type_idx += base;
    type_idx <<= 1;
    type_idx += base;
    type_idx <<= 1;
    cur_unit = (int16_t)(/* @casm form=sub-zero */ (uint16_t)unit_artwork_bytes[type_idx]);
  }
  return cur_unit;
}

/* @casm-func addr=0x0B7C seg=0x0000 size=169 save-regs=di,si locals="int16_t pixel_x, int16_t pixel_y" label=ovl_21_thunk_295A */
void draw_unit_at_tile(int16_t unit_index, int16_t mode, int16_t include_colonies) {
  int16_t pixel_x, pixel_y;
  int16_t unit;
  /* @casm loc=di */ int16_t flags;
  uint16_t record;
  int16_t value;
  uint8_t owner;
  int32_t product;
  if (mode == 0) goto check_mode;
  if (include_colonies != 0) goto check_mode;
  /* @casm branch=near */ goto done;
  check_mode:
  if (mode != 0) {
    unit = unit_index;
    if (include_colonies != 0) goto draw;
  }
  unit = unit_index;
  record = unit * UNIT_STRIDE;
  value = (find_colony_at_coords_validated(unit_tile_x_bytes[record], unit_tile_y_bytes[record]));
  if (/* @casm form=or */ value >= 0) goto done;
  draw:
  flags = -(int16_t)((uint16_t)mode < 1);
  flags &= 64;
  flags += 128;
  record = unit * UNIT_STRIDE;
  value = unit_tile_x_bytes[record];
  value -= viewport_left;
  value += grid_offset_x;
  product = (int32_t)value * tile_pixel_width;
  pixel_x = (int16_t)product;
  value = unit_tile_y_bytes[record];
  value -= viewport_top;
  value += grid_offset_y;
  product = (int32_t)value * tile_pixel_height;
  value = (int16_t)product;
  value += 8;
  pixel_y = value;
  owner = unit_field_1[record];
  owner &= 15;
  if (owner != view_nation) {
    flags |= 32;
  }
  render_unit_at_pixel(unit, flags, pixel_x, map_scale, tile_pixel_width, pixel_y);
  done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x0C26 seg=0x0000 size=50 label=ovl_21_thunk_0E2A */
void refresh_active_unit(int16_t refresh) {
  /* @casm frame=enter ret=leave */
  /* Empty outer frame remains push BP / mov BP,SP; shared tail defers cleanup to LEAVE. */
  if (active_unit_render_state != 0) {
    (/* @casm form=reset-sp */ unit_tile_trampoline(active_unit, 1, 0));
    if (refresh == 0) goto done;
    (/* @casm form=shared-call order=rtl */ unit_tile_trampoline(active_unit, 1, 1));
    goto done;
  }
  (/* @casm form=shared-call order=rtl */ unit_tile_trampoline(active_unit, 0, 0));
  done:
  return;
}

/* @casm-func addr=0x0C58 seg=0x0000 size=147 save-regs=si locals="uint16_t active_record, uint16_t requested_record" label=ovl_21_thunk_2930 */
void draw_active_unit_at_tile(int16_t unit_index) {
  uint16_t active_record, requested_record;
  uint16_t record;
  uint8_t owner;
  uint16_t nation;
  /* @casm loc=si */ int16_t unit;
  uint8_t coordinate;
  int16_t can_damage;
  if (cursor_game_mode != 0) goto regular;
  if (render_busy != 0) goto regular;
  if (render_suppressed != 0) goto regular;
  record = active_unit * UNIT_STRIDE;
  active_record = record;
  owner = unit_field_1[record];
  owner &= 15;
  if (owner >= 4) goto regular;
  owner = unit_field_1[record];
  owner &= 15;
  nation = owner;
  record = nation * PLAYER_STRIDE;
  if (/* @casm form=dir-rm */ nation_status_byte[record] != 0) goto regular;
  can_damage = unit_damage_check(active_unit);
  if (/* @casm form=or */ can_damage == 0) goto regular;
  unit = unit_index;
  record = unit * UNIT_STRIDE;
  requested_record = record;
  coordinate = unit_tile_x_bytes[record];
  record = active_unit * UNIT_STRIDE;
  active_record = record;
  if (/* @casm form=dir-rm */ unit_tile_x_bytes[record] != coordinate) goto regular;
  record = requested_record;
  coordinate = unit_tile_y_bytes[record];
  record = active_record;
  if (/* @casm form=dir-rm */ unit_tile_y_bytes[record] != coordinate) goto regular;
  refresh_active_unit_veneer(1);
  /* @casm pad=nop2 */ return;
  regular:
  unit_tile_trampoline(unit_index, 0, 0);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Refresh unit sprites in the clipped map rectangle. */
/* @casm-func addr=0x0CEC seg=0x0000 size=210 save-regs=di,si locals="int16_t unit, uint8_t visibility_mask @bp-0x3, int16_t visible, int16_t right, int16_t left, int16_t top, int16_t bottom" label=ovl_21_thunk_0344 */
void refresh_units_in_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t unit, visible, right, left, top, bottom;
  uint8_t visibility_mask;
  /* @casm loc=si */ int16_t edge_y = y;
  int16_t coordinate = x;
  uint8_t shift;
  uint8_t bits;
  left = coordinate;
  coordinate += width;
  /* @casm form=dec */ --coordinate;
  right = coordinate;
  top = edge_y;
  edge_y += height;
  /* @casm form=dec */ --edge_y;
  bottom = edge_y;
  (/* @casm order=rtl */ ovl_21_thunk_2906__far_1A1F_0906(&left, &top, &right, &bottom));
  shift = view_nation;
  shift += 4;
  bits = (uint8_t)(1 << shift);
  visibility_mask = bits;
  unit = 0;
  if ((int16_t)unit_count <= 0) goto done;
  {
    struct OverlayUnitRenderRecord *record = render_units;
    /* @casm loc=di */ int16_t unit_x;
    /* @casm loc=cx */ int16_t unit_y;
    /* @casm loc=dx */ uint16_t flags;
  next_unit:
    if (record->status >= 0) goto increment;
    coordinate = (uint16_t)record->x;
    unit_x = coordinate;
    unit_y = (uint16_t)record->y;
    if (coordinate < left) goto increment;
    if (right < unit_x) goto increment;
    if (top > unit_y) goto increment;
    if (bottom < unit_y) goto increment;
    bits = record->owner_flags;
    bits &= 15;
    if (bits == view_nation) {
      bits = (screen_read_d(unit_x, unit_y));
      bits &= visibility_mask;
      coordinate = bits;
      visible = coordinate;
      flags = coordinate;
      /* @casm branch=short pad=nop */ goto check_visibility;
    }
    {
      uint8_t owner = record->owner_flags;
      shift = view_nation;
      coordinate = 16;
      coordinate <<= shift;
      bits = (uint8_t)coordinate;
      owner = (uint8_t)(owner & bits);
      flags = owner;
    }
  check_visibility:
    if (/* @casm form=or */ flags == 0) {
      if (/* @casm form=dir-rm */ reveal_all == flags) goto increment;
    }
    draw_unit_trampoline(unit);
  increment:
    ++record;
    coordinate = unit_count;
    /* @casm form=inc */ ++unit;
    if (unit < coordinate) goto next_unit;
  }
  done:
  return;
}

/* @casm-func addr=0x0DBE seg=0x0000 size=24 no-prologue label=ovl_21_thunk_293E */
void redraw_visible_rectangle(void) {
  refresh_tiles_trampoline(viewport_left, viewport_top, scroll_x, scroll_y);
  return;
}
/* @casm-thunk target=0x181f:0x344 label=refresh_tiles_veneer */
/* @casm-thunk target=0x181f:0xe2a label=refresh_active_unit_entry */
/* @casm-thunk target=0x1a1f:0x922 label=draw_colonies_veneer */
/* @casm-thunk target=0x1a1f:0x930 label=draw_unit_veneer */
/* @casm-thunk target=0x1a1f:0x94c label=draw_tribes_veneer */
/* @casm-thunk target=0x1a1f:0x95a label=unit_tile_veneer */

/* @casm-stub addr=0x1A1F:0x0968 cc=far-callee reg-args=ax,dx,bx */
extern void ovl21_draw_map_tiles_rect(int16_t x, int16_t y, int16_t width, int16_t nation, int16_t height);

/* Refresh map tiles, settlements, units, and the corresponding minimap rectangle. */
/* @casm-func addr=0x0DF4 seg=0x0000 size=188 cc=far-caller save-regs=si locals="int16_t present_minimap" label=ovl_21_thunk_09BA */
void redraw_map_rectangle(int16_t x, int16_t y, int16_t width, int16_t height, int16_t present) {
  int16_t present_minimap;
  /* @casm loc=si */ int16_t pres = present;
  {
    /* @casm loc=bx */ int16_t *p0;
    /* @casm loc=dx */ int16_t *p1;
    /* @casm loc=cx */ int16_t *p2;
    int16_t *p3;
    (/* @casm order=rtl stage=before-push */ ovl_21_thunk_2914__far_1A1F_0914(p0 = &x, p1 = &y, p2 = &width, p3 = &height));
  }
  (/* @casm order=rtl stage=after-push */ ovl21_draw_map_tiles_rect(x, y, width, /* @casm pad=nop */ (reveal_all != 0 ? (int16_t)-1 : (int16_t)view_nation_word), height));
  ovl_21_thunk_1888__far_191F_0888();
  ovl_21_thunk_1896__far_191F_0896();
  animation_prepare_tiles(x, y, width, height);
  animation_refresh_tiles(x, y, width, height);
  (/* @casm order=rtl stage=after-push */ ovl_21_thunk_0E38(x, y, width, height, present_minimap = pres, /* @casm pad=nop */ (reveal_all != 0 ? (int16_t)-1 : (int16_t)view_nation_word), 0));
  if (present_minimap != 0) {
    ovl_21_thunk_28F8__far_1A1F_08F8(x, y, width, height);
  }
}
/* @casm-stub addr=0x191F:0x02A4 cc=far-callee reg-args=ax */
extern void ovl21_render_nation_far(int16_t nation);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void ovl21_draw_centered_text(uint8_t far *text, int16_t x, uint16_t width, int16_t y, int16_t color);
/* @casm-func addr=0x0EB0 seg=0x0000 size=202 locals="uint8_t label_buf[80]" label=ovl_21_thunk_0E1C */
void redraw_entire_map(int16_t present) {
  uint8_t label_buf[80];
  {
    int16_t left = -1;
    int16_t top = 7;
    int16_t right = map_pixel_width;
    (draw_rect_outline(left, top, right, 0,
        (map_pixel_height + 8),
        minimap_surface.height, minimap_surface.stride, minimap_surface.offset, minimap_surface.segment));
  }
  ovl21_render_nation_far(reveal_all != 0 ? -1 : (int16_t)view_nation_word);
  ovl_21_thunk_1888__far_191F_0888();
  ovl_21_thunk_1896__far_191F_0896();
  ovl_21_thunk_1296__far_191F_0296();
  ovl_21_thunk_293E__far_1A1F_093E();
  if (map_zoom == 3) {
    label_buf[0] = 0;
    {
      uint16_t name_off;
      uint8_t *dest;
      /* DS:0x5426 is the first nation-name record; each record is 52 bytes. */
      (/* @casm order=rtl */ crt_strcpy((dest = label_buf), (uint8_t *)(uintptr_t)(name_off =
          ((view_nation_word * PLAYER_STRIDE) + 0x5426))));
    }
    {
      (/* @casm order=rtl */ ovl21_draw_centered_text(
          (uint8_t far *)label_buf, 0, map_pixel_width,
          (((int16_t)(grid_offset_y * tile_pixel_height + (int16_t)(/* @casm loc=cx */ (uint16_t)*font_height_ptr)) >> 1) + 8), 15));
    }
  }
  {
    int16_t viewer;
    if (reveal_all != 0) {
      viewer = -1;
      /* @casm branch=short pad=nop */ goto chosen;
    }
    viewer = view_nation_word;
  chosen:
    ovl_21_thunk_28A4__far_1A1F_08A4(present, viewer);
  }
  if (present != 0) {
    ovl_21_thunk_28EA__far_1A1F_08EA();
  }
  return;
}
/* @casm-func addr=0x0F7A seg=0x0000 size=108 locals="int16_t tile_x, int16_t tile_y, int16_t rect_w, int16_t rect_h" */
void redraw_active_unit_tile(int16_t refresh) {
  int16_t tile_x, tile_y, rect_w, rect_h;
  {
    uint16_t rec = active_unit * UNIT_STRIDE;
    int16_t coord = (int16_t)(uint16_t)unit_tile_x_bytes[rec];
    tile_x = coord;
    coord = (int16_t)((uint16_t)unit_tile_y_bytes[rec]);
    tile_y = coord;
    coord = 1;
    rect_h = coord;
    rect_w = coord;
  }
  {
    int16_t *ph;
    /* @casm loc=cx */ int16_t *pw;
    /* @casm loc=dx */ int16_t *py;
    /* @casm loc=bx */ int16_t *px;
    (/* @casm order=rtl */ ovl_21_thunk_2914__far_1A1F_0914((px = &tile_x), (py = &tile_y), (pw = &rect_w), (ph = &rect_h)));
  }
  animation_prepare_tiles(tile_x, tile_y, rect_w, rect_h);
  viewport_redraw_inner_1901A(refresh);
  ovl_21_thunk_28F8__far_1A1F_08F8(tile_x, tile_y, rect_w, rect_h);
  return;
}
/* @casm-func addr=0x0FE6 seg=0x0000 size=34 cc=far-caller no-prologue label=ovl_21_thunk_195E */
void save_nation_map_view(void) {
  /* @casm loc=bx */ uint16_t slot = active_nation_word;
  int16_t value = slot;
  slot <<= 1;
  slot += value;
  slot <<= 1;
  struct NationMapView *view = (struct NationMapView *)(uintptr_t)(slot + (uint16_t)(uintptr_t)&nation_view_records[0]);
  value = cursor_tile_x;
  view->x = value;
  value = cursor_tile_y;
  view->y = value;
  value = map_zoom;
  view->zoom = value;
  return;
}
/* @casm-func addr=0x1008 seg=0x0000 size=36 cc=far-caller no-prologue label=ovl_21_thunk_196C */
void restore_nation_map_view(void) {
  uint16_t slot = active_nation_word;
  int16_t value = slot;
  struct NationMapView *view;
  slot <<= 1;
  slot += value;
  slot <<= 1;
  value = *(int16_t *)(((uint8_t *)nation_view_records + slot));
  cursor_tile_x = value;
  view = (struct NationMapView *)(uintptr_t)(slot + (uint16_t)(uintptr_t)&nation_view_records[0]);
  value = view->y;
  cursor_tile_y = value;
  value = view->zoom;
  map_zoom = value;
  return;
}
/* Recalculate tile size, viewport bounds, and map buffer geometry from zoom. */
/* @casm-func addr=0x102C seg=0x0000 size=423 locals="int16_t right_bound, int16_t bottom_bound" pad-after=1 label=ovl_21_thunk_118E */
void calculate_viewport_geometry(void) {
  int16_t right_bound, bottom_bound;
  int16_t value;
  int16_t vertical;
  /* @casm loc=cl */ uint8_t zoom_shift;
  /* @casm loc=dx */ int16_t limit;
  zoom_shift = map_zoom_byte;
  value = 15;
  value <<= zoom_shift;
  scroll_x = value;
  value = 12;
  value <<= zoom_shift;
  scroll_y = value;
  if (map_dirty_flag != 0) {
    value = 5;
    scroll_x = value;
    scroll_y = value;
    map_zoom = 0;
  }
  zoom_shift = map_zoom_byte;
  value = 16;
  value >>= zoom_shift;
  tile_pixel_width = value;
  tile_pixel_height = value;
  value = scroll_x;
  value >>= 1;
  value -= cursor_tile_x;
  value = -value;
  viewport_left = value;
  vertical = scroll_y;
  vertical >>= 1;
  vertical -= cursor_tile_y;
  vertical = -vertical;
  viewport_top = vertical;
  if (map_dirty_flag == 0) {
    if (value < 1) {
      value = 1;
    }
    limit = map_size_x;
    limit -= scroll_x;
    /* @casm form=dec */ --limit;
    if (value > limit) {
      value = limit;
    }
    viewport_left = value;
    if (vertical < 1) {
      vertical = 1;
    }
    value = map_size_y;
    value -= scroll_y;
    /* @casm form=dec */ --value;
    if (vertical > value) {
      vertical = value;
    }
    viewport_top = vertical;
  }
  /* @casm form=sub-zero */ value = 0;
  grid_offset_x = value;
  grid_offset_y = value;
  value = map_size_x;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value < (int16_t)scroll_x) {
    viewport_left = 1;
    vertical = scroll_x;
    vertical -= map_size_x;
    /* @casm form=inc */ ++vertical;
    /* @casm form=inc */ ++vertical;
    vertical >>= 1;
    grid_offset_x = vertical;
    scroll_x = value;
  }
  value = map_size_y;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value < (int16_t)scroll_y) {
    viewport_top = 1;
    vertical = scroll_y;
    vertical -= map_size_y;
    /* @casm form=inc */ ++vertical;
    /* @casm form=inc */ ++vertical;
    vertical >>= 1;
    grid_offset_y = vertical;
    scroll_y = value;
  }
  value = viewport_left;
  /* @casm form=dec */ --value;
  viewport_x = value;
  value = viewport_top;
  /* @casm form=dec */ --value;
  viewport_y = value;
  if (local_map_layers == 0) goto whole_map_dimensions;
  if (map_dirty_flag == 0) {
    zoom_shift = map_zoom_byte;
    value = 15;
    value <<= zoom_shift;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    map_buffer_width = value;
    value = 12;
    value <<= zoom_shift;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    /* @casm branch=short pad=nop */ goto store_buffer_height;
  }
  value = viewport_x;
  value += 6;
  right_bound = value;
  value = viewport_y;
  value += 6;
  bottom_bound = value;
  value = map_size_x;
  /* @casm form=dec */ --value;
  if (value > right_bound) {
    value = right_bound;
  }
  vertical = viewport_x;
  if (/* @casm form=or */ vertical < 0) {
    /* @casm form=sub-zero */ vertical = 0;
  }
  viewport_x = vertical;
  value -= vertical;
  /* @casm form=inc */ ++value;
  map_buffer_width = value;
  value = map_size_y;
  /* @casm form=dec */ --value;
  if (value > bottom_bound) {
    value = bottom_bound;
  }
  vertical = viewport_y;
  if (/* @casm form=or */ vertical < 0) {
    /* @casm form=sub-zero */ vertical = 0;
  }
  viewport_y = vertical;
  value -= vertical;
  /* @casm form=inc */ ++value;
  /* @casm branch=short pad=nop */ goto store_buffer_height;
  whole_map_dimensions:
  value = map_size_x;
  map_buffer_width = value;
  value = map_size_y;
  store_buffer_height:
  map_buffer_height = value;
  zoom_shift = map_zoom_byte;
  value = 100;
  value >>= zoom_shift;
  map_scale = value;
  value = 5;
  value <<= zoom_shift;
  value += 5;
  map_margin = value;
  value = scroll_x;
  value += viewport_left;
  /* @casm form=dec */ --value;
  viewport_right = value;
  value = scroll_y;
  value += viewport_top;
  /* @casm form=dec */ --value;
  viewport_bottom = value;
  return;
}

/* Classify the eight neighboring tiles and choose coastline quadrant artwork. */
/* @casm-func addr=0x11D4 seg=0x0000 size=261 cc=near-caller save-regs=si locals="uint8_t reserved_02[2], int16_t dir, uint8_t reserved_08[4], uint8_t neighbor_terrain, uint8_t reserved_0c[2], int16_t row_neg, int16_t row_pos" label=coast_adjacency_entry */
uint16_t compute_coast_adjacency(void) {
  uint8_t reserved_02[2];
  int16_t dir;
  uint8_t reserved_08[4];
  uint8_t neighbor_terrain;
  uint8_t reserved_0c[2];
  int16_t row_neg, row_pos;
  int16_t idx;
  int16_t neg_stride;
  {
    /* @casm loc=al form=sub-zero */ uint8_t zero_byte = 0;
    land_neighbor_count = zero_byte;
    land_neighbor_mask = zero_byte;
  }
  dir = 0;
  do {
    idx = dir;
    coast_quadrants[idx] = 0;
    /* @casm form=inc */ ++dir;
  } while (dir < 4);
  if (map_zoom != 0) {
    /* @casm branch=near */ goto finalize;
  }
  dir = 0;
  /* @casm branch=near pad=nop */ goto test_dir;
  dy_neg:
  neg_stride = map_buffer_width;
  neg_stride = -neg_stride;
  store_neg:
  row_neg = neg_stride;
  if (neighbor_dy8[idx] > 0) {
    neg_stride = map_buffer_width;
  } else {
    /* @casm form=sub-zero */ neg_stride = 0;
  }
  row_pos = neg_stride;
  {
    /* @casm loc=bx */ uint16_t ptr = (uint16_t)(int16_t)neighbor_dx8[idx];
    ptr += terrain_cursor_offset;
    dos_set_es(terrain_cursor_segment);
    ptr += row_neg;
    {
      /* @casm loc=si */ int16_t pos_off = row_pos;
      uint8_t sample = (uint8_t)(dos_es_load8((uint16_t)(ptr + pos_off)) & TERRAIN_INDEX_MASK);
      neighbor_terrain = sample;
      if (sample < 24) {
        neighbor_terrain &= 7;
      }
    }
  }
  {
    uint8_t norm = normalize_direction_angle((uint16_t)neighbor_terrain);
    if (norm == TERRAIN_OCEAN) goto next_dir;
    if (norm == TERRAIN_HIGH_SEAS) goto next_dir;
  }
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)dir;
    uint8_t bit = (uint8_t)(1 << shift);
    land_neighbor_mask |= bit;
    /* @casm form=inc */ ++land_neighbor_count;
    if (((uint8_t)dir & 1) != 0) {
      {
        /* @casm loc=bl */ uint8_t q_byte = shift;
        /* @casm form=inc */ ++q_byte;
        int16_t quad = (((uint16_t)q_byte & 6));
        quad >>= 1;
        coast_quadrants[quad] |= 2;
        /* @casm branch=short pad=nop */ goto next_dir;
      }
    }
  }
  current_terrain = neighbor_terrain;
  {
    int16_t half = dir >> 1;
    /* @casm loc=cx */ int16_t prev_q = half;
    uint8_t next_q_byte = (uint8_t)half;
    /* @casm form=inc */ ++next_q_byte;
    int16_t next_q = (((uint16_t)next_q_byte & 3));
    {
      int16_t q1 = prev_q;
      coast_quadrants[q1] |= 4;
      int16_t q2 = next_q;
      coast_quadrants[q2] |= 1;
    }
  }
  next_dir:
  /* @casm form=inc */ ++dir;
  test_dir:
  if (dir >= 8) goto finalize;
  idx = dir;
  if (neighbor_dy8[idx] < 0) {
    /* @casm branch=near */ goto dy_neg;
  }
  /* @casm form=sub-zero */ neg_stride = 0;
  /* @casm branch=near pad=nop */ goto store_neg;
  finalize:
  normalized_terrain = normalize_direction_angle((uint16_t)current_terrain);
  return land_neighbor_count;
}
/* @casm-pad bytes=1 byte=0x90 */


/* @casm-func addr=0x12DA seg=0x0000 size=28 cc=near-caller reg-args=ax,dx save-regs=si no-prologue */
static void accumulate_neighbor_in_range(int16_t offset, uint16_t weight) {
  /* @casm loc=bx */ uint16_t cursor = terrain_cursor_offset;
  dos_set_es(terrain_cursor_segment);
  /* @casm loc=si */ int16_t delta = offset;
  uint8_t sample = dos_es_load8((uint16_t)(cursor + delta));
  if (sample < neighbor_min) goto done;
  if (sample > neighbor_max) goto done;
  {
    /* @casm loc=dl */ uint8_t bit = (uint8_t)weight;
    land_neighbor_count += bit;
  }
  done:
  return;
}

/* Build a neighbor mask from terrain samples within the requested range. */
/* @casm-func addr=0x12F6 seg=0x0000 size=62 cc=near-caller reg-args=ax,dx,bx no-prologue */
uint16_t terrain_neighbor_range_mask(uint16_t lower, uint16_t upper, int16_t row) {
  land_neighbor_count = 0;
  if (map_zoom <= row) {
    neighbor_min = (uint8_t)lower;
    neighbor_max = (uint8_t)upper;
    {
      int16_t offset = map_buffer_width;
      offset = -offset;
      accumulate_neighbor_in_range(offset, 8);
      offset = map_buffer_width;
      accumulate_neighbor_in_range(offset, 4);
      accumulate_neighbor_in_range(-1, 2);
      offset = 1;
      accumulate_neighbor_in_range(offset, offset);
    }
  }
  return land_neighbor_count;
}

/* @casm-func addr=0x1334 seg=0x0000 size=96 cc=near-caller reg-args=ax,dx spill-args=terrain_mask save-regs=si locals="uint16_t mask" label=terrain_neighbor_mask_entry */
uint16_t terrain_neighbor_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask;
  uint16_t cursor;
  /* @casm loc=si */ int16_t stride;
  uint16_t sample;
  mask = 0;
  if (tile_y < map_zoom) goto done;
  cursor = terrain_cursor_offset;
  dos_set_es(terrain_cursor_segment);
  cursor -= map_buffer_width;
  sample = dos_es_load8(cursor);
  if ((terrain_mask & sample) != 0) {
    mask += 8;
  }
  cursor = terrain_cursor_offset;
  stride = map_buffer_width;
  sample = dos_es_load8(cursor + stride);
  if ((terrain_mask & sample) != 0) {
    mask += 4;
  }
  sample = dos_es_load8(cursor + (-1));
  if ((terrain_mask & sample) != 0) {
    mask += 2;
  }
  sample = dos_es_load8(cursor + 1);
  if ((terrain_mask & sample) == 0) goto done;
  /* @casm form=inc */ ++mask;
  done:
  return mask;
}

/* @casm-func addr=0x1394 seg=0x0000 size=111 cc=near-caller reg-args=ax,dx spill-args=terrain_kind save-regs=si locals="int16_t kind_bits, uint16_t mask" label=terrain_neighbor_kind_entry */
uint16_t terrain_neighbor_kind_mask(uint16_t terrain_kind, int16_t tile_y) {
  int16_t kind_bits;
  uint16_t mask;
  uint16_t cursor;
  /* @casm loc=si */ int16_t stride;
  uint16_t sample;
  uint8_t kind;
  mask = 0;
  if (map_zoom > tile_y) goto done;
  kind_bits = 0xa0;
  cursor = terrain_cursor_offset;
  dos_set_es(terrain_cursor_segment);
  cursor -= map_buffer_width;
  sample = dos_es_load8(cursor) & 0xa0;
  if (sample == terrain_kind) {
    mask += 8;
  }
  cursor = terrain_cursor_offset;
  stride = map_buffer_width;
  kind = dos_es_load8(cursor + stride);
  kind &= (uint8_t)kind_bits;
  sample = kind;
  if (sample == terrain_kind) {
    mask += 4;
  }
  kind = dos_es_load8(cursor + (-1));
  kind &= (uint8_t)kind_bits;
  sample = kind;
  if (sample == terrain_kind) {
    mask += 2;
  }
  kind = dos_es_load8(cursor + 1);
  kind &= (uint8_t)kind_bits;
  sample = kind;
  if (sample != terrain_kind) goto done;
  /* @casm form=inc */ ++mask;
  done:
  return mask;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x1404 seg=0x0000 size=57 cc=near-caller save-regs=si locals="int16_t terrain_kind, int16_t result" label=terrain_at_offset_entry */
uint16_t terrain_at_offset(int16_t unused, int16_t offset) {
  int16_t terrain_kind, result;
  /* @casm loc=bx */ uint16_t cursor;
  /* @casm loc=si */ int16_t neighbor;
  int16_t terrain;
  uint8_t base_kind;
  result = 0;
  cursor = terrain_cursor_offset;
  dos_set_es(terrain_cursor_segment);
  neighbor = offset;
  terrain = dos_es_load8(cursor + neighbor) & TERRAIN_INDEX_MASK;
  terrain_kind = terrain;
  if (terrain >= 24) goto done;
  base_kind = (uint8_t)terrain_kind;
  base_kind &= 7;
  if (base_kind == 1) goto done;
  if (terrain_kind <= 7) goto done;
  result = 1;
  done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x143E seg=0x0000 size=102 cc=near-caller reg-args=ax,dx spill-args=terrain_mask locals="uint16_t mask" label=feature_neighbor_mask_entry */
uint16_t feature_neighbor_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask;
  int16_t kind;
  mask = 0;
  if (map_zoom > tile_y) goto done;
  kind = (terrain_at_offset(terrain_mask, -map_buffer_width));
  if (/* @casm form=or */ kind != 0) {
    mask += 8;
  }
  kind = (terrain_at_offset(terrain_mask, map_buffer_width));
  if (/* @casm form=or */ kind != 0) {
    mask += 4;
  }
  kind = (terrain_at_offset(terrain_mask, -1));
  if (/* @casm form=or */ kind != 0) {
    mask += 2;
  }
  kind = (terrain_at_offset(terrain_mask, 1));
  if (/* @casm form=or */ kind == 0) goto done;
  /* @casm form=inc */ ++mask;
  done:
  return mask;
}
/* @casm-func addr=0x14A4 seg=0x0000 size=96 cc=near-caller reg-args=ax,dx spill-args=terrain_mask save-regs=si locals="uint16_t mask" */
uint16_t feature_neighbor_bit_mask(uint16_t terrain_mask, int16_t tile_y) {
  uint16_t mask;
  uint16_t cursor;
  /* @casm loc=si */ int16_t stride;
  uint16_t sample;
  mask = 0;
  if (map_zoom > tile_y) goto done;
  cursor = feature_cursor_offset;
  dos_set_es(feature_cursor_segment);
  cursor -= map_buffer_width;
  sample = dos_es_load8(cursor);
  if ((terrain_mask & sample) != 0) {
    mask += 8;
  }
  cursor = feature_cursor_offset;
  stride = map_buffer_width;
  sample = dos_es_load8(cursor + stride);
  if ((terrain_mask & sample) != 0) {
    mask += 4;
  }
  sample = dos_es_load8(cursor + (-1));
  if ((terrain_mask & sample) != 0) {
    mask += 2;
  }
  sample = dos_es_load8(cursor + 1);
  if ((terrain_mask & sample) == 0) goto done;
  /* @casm form=inc */ ++mask;
  done:
  return mask;
}

/* @casm-func addr=0x1504 seg=0x0000 size=116 cc=near-caller reg-args=ax,dx spill-args=terrain_mask save-regs=si locals="int16_t dir, uint16_t mask, uint16_t bit, int16_t row_off, uint8_t reserved_0a[2]" label=terrain_transition_mask_entry */
uint16_t terrain_transition_mask(uint16_t terrain_mask, int16_t tile_y) {
  int16_t dir;
  uint16_t mask, bit;
  int16_t row_off;
  uint8_t reserved_0a[2];
  int16_t dir_idx;
  int16_t row_val;
  mask = 0;
  if (tile_y < map_zoom) goto done;
  bit = 1;
  dir = 0;
  /* @casm branch=short pad=nop */ goto test_dir;
  dy_neg:
  row_val = map_buffer_width;
  row_val = ~row_val;
  /* @casm form=inc */ ++row_val;
  goto store_row;
  dy_zero:
  /* @casm form=sub-zero */ row_val = 0;
  store_row:
  row_off = row_val;
  {
    /* @casm loc=bx */ uint16_t ptr = (uint16_t)(int16_t)neighbor_dx8[dir_idx];
    ptr += feature_cursor_offset;
    dos_set_es(feature_cursor_segment);
    {
      /* @casm loc=si */ int16_t stride = row_off;
      uint16_t sample = dos_es_load8((uint16_t)(ptr + stride));
      if ((terrain_mask & sample) == 0) goto next_dir;
    }
  }
  mask |= bit;
  next_dir:
  bit <<= 1;
  /* @casm form=inc */ ++dir;
  test_dir:
  if (dir >= 8) goto done;
  dir_idx = dir;
  {
    int8_t dy = neighbor_dy8[dir_idx];
    if (/* @casm form=or */ dy == 0) goto dy_zero;
    if (/* @casm form=or */ dy < 0) goto dy_neg;
  }
  row_val = map_buffer_width;
  /* @casm branch=short pad=nop */ goto store_row;
  done:
  return mask;
}

/* Draw a sprite at the current tile, using clipping or scaling by zoom. */
/* @casm-func addr=0x1578 seg=0x0000 size=95 cc=near-caller reg-args=ax locals="uint16_t sheet_seg, uint16_t sheet_off" pad-after=1 label=draw_tile_sprite_entry */
void draw_current_tile_sprite(uint16_t sprite) {
  uint16_t sheet_seg, sheet_off;
  uint16_t off = sprite_sheet_offset;
  /* @casm loc=dx */ uint16_t seg = sprite_sheet_segment;
  sheet_off = off;
  sheet_seg = seg;
  if (map_scale >= 100) {
    {
      /* @casm loc=cx */ int16_t y_base;
      /* @casm loc=cx */ int16_t y_pos;
      (/* @casm order=rtl stage=after-push form=lea */ ovl21_draw_sprite_clipped(
          sprite,
          (int16_t)((uint16_t)sprite_offset_x + tile_pixel_x - 8),
          &map_surface,
          (y_pos = (int16_t)((y_base = (int16_t)((/* @casm loc=cx */ (uint16_t)sprite_offset_y) + tile_pixel_y)) - 15)),
          off, seg));
    }
    /* @casm pad=nop */ return;
  }
  {
    /* @casm loc=bx form=lea */ struct OverlayRenderSurface *surf = &map_surface;
    int16_t px = tile_pixel_x;
    (ovl21_draw_sprite_scaled(
        sprite, surf, px, map_scale, tile_pixel_y, sheet_off, sheet_seg));
  }
  return;
}

/* @casm-func addr=0x15D8 seg=0x0000 size=99 cc=near-caller reg-args=ax locals="uint16_t sheet_seg, uint16_t sheet_off" label=draw_tile_artwork_entry */
void draw_current_tile_artwork(uint16_t sprite) {
  uint16_t sheet_seg, sheet_off;
  uint16_t off = tile_sheet_offset;
  /* @casm loc=dx */ uint16_t seg = tile_sheet_segment;
  sheet_off = off;
  sheet_seg = seg;
  if (map_zoom == 0) {
    (/* @casm order=rtl form=keep-sp */ ovl21_copy_tile_16x16(
        off, seg, sprite, &map_surface,
        (int16_t)((uint16_t)sprite_offset_x + tile_pixel_x - 8),
        (int16_t)((uint16_t)sprite_offset_y + tile_pixel_y - 15)));
    /* @casm pad=nop */ return;
  }
  (ovl21_copy_tile_scaled(
      sheet_off, sheet_seg, sprite, &map_surface, tile_pixel_x, tile_pixel_y, map_zoom));
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x163C seg=0x0000 size=95 cc=near-caller reg-args=ax locals="uint16_t sheet_seg, uint16_t sheet_off" pad-after=1 */
void draw_current_tile_sprite_variant(uint16_t sprite) {
  uint16_t sheet_seg, sheet_off;
  uint16_t off = sprite_sheet_offset;
  /* @casm loc=dx */ uint16_t seg = sprite_sheet_segment;
  sheet_off = off;
  sheet_seg = seg;
  if (map_scale >= 100) {
    {
      /* @casm loc=cx */ int16_t y_base;
      /* @casm loc=cx */ int16_t y_pos;
      (/* @casm order=rtl stage=after-push form=lea */ ovl21_blit_sprite_clipped(
          sprite,
          (int16_t)((uint16_t)sprite_offset_x + tile_pixel_x - 8),
          &map_surface,
          (y_pos = (int16_t)((y_base = (int16_t)((/* @casm loc=cx */ (uint16_t)sprite_offset_y) + tile_pixel_y)) - 15)),
          off, seg));
    }
    /* @casm pad=nop */ return;
  }
  {
    /* @casm loc=bx form=lea */ struct OverlayRenderSurface *surf = &map_surface;
    int16_t px = tile_pixel_x;
    (ovl21_blit_sprite_scaled(
        sprite, surf, px, map_scale, tile_pixel_y, sheet_off, sheet_seg));
  }
  return;
}

/* @casm-func addr=0x169C seg=0x0000 size=99 cc=near-caller reg-args=ax locals="uint16_t sheet_seg, uint16_t sheet_off" pad-after=1 label=draw_tile_masked_entry */
void draw_current_tile_masked(uint16_t sprite) {
  uint16_t sheet_seg, sheet_off;
  uint16_t off = tile_sheet_offset;
  /* @casm loc=dx */ uint16_t seg = tile_sheet_segment;
  sheet_off = off;
  sheet_seg = seg;
  if (map_zoom == 0) {
    (/* @casm order=rtl form=keep-sp */ ovl21_copy_tile_16x16_masked(
        off, seg, sprite, &map_surface,
        (int16_t)((uint16_t)sprite_offset_x + tile_pixel_x - 8),
        (int16_t)((uint16_t)sprite_offset_y + tile_pixel_y - 15)));
    /* @casm pad=nop */ return;
  }
  (ovl21_copy_tile_scaled_masked(
      sheet_off, sheet_seg, sprite, &map_surface, tile_pixel_x, tile_pixel_y, map_zoom));
  return;
}

/* Blend cardinal terrain boundaries; walk inland from water when required. */
/* @casm-func addr=0x1700 seg=0x0000 size=599 cc=near-caller save-regs=si locals="int16_t dx, int16_t dir, uint8_t reserved_06[2], int16_t out_of_bounds, int16_t dy, uint8_t neighbor_raw, int16_t hidden, int16_t scan_dir, int16_t offset, int16_t nx, int16_t sx, int16_t ny, uint8_t reserved_1a[2], uint8_t neighbor_norm, int16_t self_norm, int16_t sy, int16_t scan_raw, int16_t abs_dx, int16_t saved_phase, uint8_t reserved_2c[6]" pad-after=1 label=draw_terrain_transitions_entry */
void draw_terrain_transitions(int16_t transition_mode, int16_t is_water_tile, int16_t allow_water_transition) {
  int16_t dx, dir;
  uint8_t reserved_06[2];
  int16_t out_of_bounds, dy;
  uint8_t neighbor_raw;
  int16_t hidden, scan_dir, offset, nx, sx, ny;
  uint8_t reserved_1a[2];
  uint8_t neighbor_norm;
  int16_t self_norm, sy, scan_raw, abs_dx, saved_phase;
  uint8_t reserved_2c[6];
  /* @casm loc=ax */ int16_t v;
  v = (int16_t)tile_checker_phase;
  saved_phase = v;
  /* @casm form=sub-zero */ v = 0;
  tile_checker_phase = (uint16_t)v;
  dir = v;
  goto test_dir;
  abs_dx_neg:
  v = nx;
  v -= cursor_tile_x;
  /* @casm form=not-inc */ v = -v;
  abs_dx_store:
  abs_dx = v;
  v = (/* @casm order=rtl */ check_tile_adjacency(abs_dx,
      ((/* @casm form=or */ (v = (ny - cursor_tile_y)) > 0) ? v : (/* @casm form=not-inc */ -(ny - cursor_tile_y))),
      map_dirty_flag));
  v = (((uint16_t)v < 1));
  out_of_bounds |= v;
  row_offset:
  v = dx;
  offset = v;
  if (dy < 0) {
    v -= map_buffer_width;
    offset = v;
  }
  if (dy > 0) {
    v = map_buffer_width;
    offset += v;
  }
  {
    uint8_t t = (uint8_t)(terrain_cursor[offset] & TERRAIN_INDEX_MASK);
    neighbor_raw = t;
    if (t < 24) {
      neighbor_raw &= 7;
    }
  }
  neighbor_norm = normalize_direction_angle((uint16_t)neighbor_raw);
  {
    (void)(/* @casm form=les */ feature_cursor);
    /* @casm loc=si */ int16_t off2 = offset;
    uint8_t vis = visibility_cursor[off2];
    if (view_mask != 0) {
      if ((view_mask & vis) == 0) goto set_fog;
    }
  }
  if (out_of_bounds == 0) goto clear_fog;
  set_fog:
  hidden = 1;
  /* @casm branch=short pad=nop */ goto check_mode;
  clear_fog:
  hidden = 0;
  check_mode:
  if (transition_mode == 0) goto water_check;
  if (hidden == 0) goto water_check;
  next_dir:
  /* @casm form=inc */ ++dir;
  test_dir:
  if (dir >= 4) {
    /* @casm branch=near */ goto done;
  }
  {
    int16_t i = dir;
    /* @casm loc=cx */ int16_t neighbor_y_reg;
    v = neighbor_dy4[i];
    dy = v;
    neighbor_y_reg = v;
    v = neighbor_dx4[i];
    dx = v;
    v += current_tile_x;
    nx = v;
    neighbor_y_reg += current_tile_y;
    ny = neighbor_y_reg;
    v = check_bounds_2d(v, neighbor_y_reg);
    v = (((uint16_t)v < 1));
    out_of_bounds = v;
  }
  if (map_dirty_flag == 0) {
    /* @casm branch=near */ goto row_offset;
  }
  v = nx;
  v -= cursor_tile_x;
  /* @casm branch=near */ if (/* @casm form=or */ v <= 0) goto abs_dx_neg;
  /* @casm branch=near pad=nop */ goto abs_dx_store;
  water_check:
  if (neighbor_norm == TERRAIN_OCEAN) goto water_a;
  if (neighbor_norm == TERRAIN_HIGH_SEAS) goto water_a;
  /* @casm branch=near */ goto draw_check;
  water_a:
  if (is_water_tile == 0) {
  } else {
    /* @casm branch=near */ goto draw_check;
  }
  scan_dir = 7;
  /* @casm branch=short pad=nop */ goto scan_test;
  scan_bounds:
  v = map_size_x;
  if (sx >= v) goto scan_next;
  v = map_size_y;
  if (sy < v) goto scan_sample;
  scan_next:
  /* @casm form=dec */ --scan_dir;
  scan_test:
  if (neighbor_norm != TERRAIN_OCEAN) {
    if (neighbor_norm != TERRAIN_HIGH_SEAS) goto scan_done;
  }
  if (scan_dir < 0) goto scan_done;
  {
    int16_t j = scan_dir;
    v = neighbor_dx8[j];
    v += nx;
    sx = v;
    v = neighbor_dy8[j];
    v += ny;
    sy = v;
    {
      /* @casm loc=bl */ uint8_t jl = (uint8_t)j;
      if ((jl & 1) != 0) goto scan_next;
    }
  }
  if (sx < 0) goto scan_next;
  if (/* @casm form=or */ v >= 0) goto scan_bounds;
  /* @casm branch=short pad=nop */ goto scan_next;
  scan_sample:
  {
    uint8_t tb = (uint8_t)screen_read_a(sx, sy);
    tb &= TERRAIN_INDEX_MASK;
    v = (int16_t)(uint16_t)tb;
  }
  scan_raw = v;
  if (v < 24) {
    scan_raw &= 7;
  }
  neighbor_norm = normalize_direction_angle((uint16_t)scan_raw);
  goto scan_next;
  scan_done:
  if (neighbor_norm == TERRAIN_OCEAN) {
    /* @casm branch=near */ goto next_dir;
  }
  if (neighbor_norm != TERRAIN_HIGH_SEAS) goto draw_check;
  /* @casm branch=near */ goto next_dir;
  draw_check:
  if (neighbor_norm != TERRAIN_OCEAN) {
    if (neighbor_norm != TERRAIN_HIGH_SEAS) goto draw;
  }
  if (allow_water_transition != 0) goto draw;
  if (transition_mode != 0) goto draw;
  if (hidden != 0) goto draw;
  /* @casm branch=near */ goto next_dir;
  draw:
  v = (int16_t)(((uint16_t)normalized_terrain & TERRAIN_INDEX_MASK));
  self_norm = v;
  if (v < 24) {
    self_norm &= 7;
  }
  v = (int16_t)(uint16_t)normalize_direction_angle((uint16_t)self_norm);
  self_norm = v;
  if ((uint8_t)v != neighbor_norm) goto do_draw;
  if (transition_mode != 0) goto do_draw;
  if (hidden != 0) goto do_draw;
  /* @casm branch=near */ goto next_dir;
  do_draw:
  draw_current_tile_sprite((uint16_t)((dir + 105)));
  draw_current_tile_masked((uint16_t)neighbor_norm);
  /* @casm branch=near pad=nop */ goto next_dir;
  done:
  tile_checker_phase = (uint16_t)saved_phase;
  return;
}

/* Compose terrain, fog, forests, hills, rivers, resources, roads and coastlines. */
/* @casm-func addr=0x1958 seg=0x0000 size=1076 cc=near-caller reg-args=ax spill-args=is_hidden_arg save-regs=si locals="uint8_t water_tile, uint8_t is_water, int16_t coast_corner, int16_t is_fogged, uint8_t reserved_0a[2], int16_t loop_idx, uint8_t reserved_0e[2], int16_t temp_base, int16_t river_bits, int16_t mask_val, int16_t road_dir, int16_t river_base, int16_t road_bit, int16_t coast_count, int16_t resource_kind, int16_t base_terrain, int16_t water_flag, int16_t river_pos_off" label=paint_map_tile_entry */
void paint_map_tile(uint16_t is_hidden_arg) {
  uint8_t water_tile, is_water;
  int16_t coast_corner, is_fogged;
  uint8_t reserved_0a[2];
  int16_t loop_idx;
  uint8_t reserved_0e[2];
  int16_t temp_base, river_bits, mask_val, road_dir, river_base, road_bit;
  int16_t coast_count, resource_kind, base_terrain, water_flag, river_pos_off;
  coast_count = 0;
  current_features = *feature_cursor;
  {
    uint8_t terr = *terrain_cursor;
    current_terrain = terr;
    {
      /* @casm loc=cl */ uint8_t vis = *visibility_cursor;
      current_visibility = vis;
    }
    normalized_terrain = normalize_direction_angle((uint16_t)terr);
  }
  if (view_mask != 0) {
    {
      uint8_t vm = view_mask;
      if ((current_visibility & vm) == 0) goto mark_fogged;
    }
  }
  if (is_hidden_arg == 0) goto not_fogged;
  mark_fogged:
  is_fogged = 1;
  /* @casm branch=short pad=nop */ goto extract_river;
  not_fogged:
  is_fogged = 0;
  extract_river:
  {
    int16_t rb = (int16_t)(((uint16_t)current_terrain & 0xc0));
    river_bits = rb;
  }
  if (is_fogged == 0) goto draw_visible;
  draw_current_tile_sprite(0x95);
  if (map_zoom != 0) {
    /* @casm branch=near */ goto done;
  }
  if (normalized_terrain != TERRAIN_OCEAN) {
    if (normalized_terrain != TERRAIN_HIGH_SEAS) goto fog_land;
  }
  water_flag = 1;
  /* @casm branch=short pad=nop */ goto call_fog_transitions;
  fog_land:
  water_flag = 0;
  call_fog_transitions:
  (/* @casm form=shared-call order=rtl */ draw_terrain_transitions(1, water_flag, 0));
  early_done:
  /* @casm pad=nop */ return;
  draw_visible:
  is_water = 0;
  water_tile = TERRAIN_OCEAN;
  if (normalized_terrain != TERRAIN_OCEAN) {
    if (normalized_terrain != TERRAIN_HIGH_SEAS) goto check_pure_water;
  }
  water_tile = normalized_terrain;
  coast_count = compute_coast_adjacency();
  is_water = 1;
  check_pure_water:
  if (is_water == 0) goto draw_base_land;
  if (coast_count != 0) goto draw_base_land;
  draw_current_tile_artwork((uint16_t)water_tile);
  if (map_zoom != 0) {
    /* @casm branch=near */ goto done;
  }
  {
    int16_t res = get_tile_resource_type(current_tile_x, current_tile_y);
    resource_kind = res;
    /* @casm form=inc */ ++res;
    if (res == 0) goto pure_water_transitions;
  }
  if (map_dirty_flag != 0) goto pure_water_transitions;
  draw_current_tile_sprite((uint16_t)(resource_kind + 90));
  pure_water_transitions:
  (/* @casm form=shared-call order=rtl */ draw_terrain_transitions(0, 1, 1));
  goto early_done;
  draw_base_land:
  {
    int16_t bt;
    if (normalized_terrain < 24) {
      bt = (int16_t)(((uint16_t)normalized_terrain & 7));
      /* @casm branch=short pad=nop */ goto store_base;
    }
    bt = (int16_t)(uint16_t)normalized_terrain;
  store_base:
    base_terrain = bt;
    if (bt != 1) goto use_base_art;
    if (normalized_terrain >= 8) {
      if (normalized_terrain < 16) goto use_plains_forest;
    }
    if (normalized_terrain < 16) goto use_base_art;
    if (normalized_terrain < 24) goto use_plains_forest;
  use_base_art:
    bt = base_terrain;
    goto call_base_art;
  use_plains_forest:
    bt = 17;
  call_base_art:
    draw_current_tile_artwork((uint16_t)bt);
  }
  if (map_zoom == 0) {
    (/* @casm order=rtl */ draw_terrain_transitions(0, (int16_t)(uint16_t)is_water, 0));
  }
  if (base_terrain == 1) goto check_plowed;
  if (normalized_terrain >= 8) {
    if (normalized_terrain < 16) goto draw_forest;
  }
  if (normalized_terrain < 16) goto check_plowed;
  if (normalized_terrain >= 24) goto check_plowed;
  draw_forest:
  {
    uint16_t fm = feature_neighbor_mask((uint16_t)base_terrain, 3);
    mask_val = (int16_t)fm;
    draw_current_tile_sprite((uint16_t)(fm + 65));
  }
  check_plowed:
  if ((current_features & 64) != 0) {
    draw_current_tile_sprite(0x96);
  }
  if ((current_terrain & 32) == 0) goto check_river;
  if (is_water != 0) goto check_river;
  {
    uint16_t hm = terrain_neighbor_kind_mask((((uint16_t)current_terrain & 0xa0)), 2);
    mask_val = (int16_t)hm;
    if ((current_terrain & 0x80) != 0) {
      hm += 33;
    } else {
      hm += 49;
    }
    draw_current_tile_sprite(hm);
  }
  check_river:
  if ((current_terrain & 64) == 0) goto check_resources;
  if (is_water != 0) goto check_resources;
  if ((current_terrain & 0x80) != 0) {
    river_base = 1;
    /* @casm branch=short pad=nop */ goto query_river;
  }
  river_base = 17;
  query_river:
  {
    uint16_t rm = terrain_neighbor_mask(64, 3);
    mask_val = (int16_t)rm;
    if (/* @casm form=or */ rm == 0) {
      mask_val = 15;
    }
  }
  draw_current_tile_sprite((uint16_t)(river_base + mask_val));
  check_resources:
  if (map_zoom != 0) goto check_roads;
  if (hide_resources != 0) goto check_roads;
  {
    int16_t res = get_tile_resource_type(current_tile_x, current_tile_y);
    resource_kind = res;
    /* @casm form=inc */ ++res;
    if (res == 0) goto check_rumor;
  }
  if (map_dirty_flag != 0) goto check_rumor;
  draw_current_tile_sprite((uint16_t)(resource_kind + 90));
  check_rumor:
  if (/* @casm form=or */ check_tile_has_rumor(current_tile_x, current_tile_y) == 0) goto check_roads;
  draw_current_tile_sprite(104);
  check_roads:
  if ((current_features & 10) == 0) goto check_coast;
  if (is_water != 0) goto check_coast;
  if (hide_resources != 0) goto check_coast;
  {
    uint16_t rdm = terrain_transition_mask(10, 1);
    mask_val = (int16_t)rdm;
    if (/* @casm form=or */ rdm == 0) {
      draw_current_tile_sprite(81);
      /* @casm branch=short pad=nop */ goto check_coast;
    }
  }
  road_bit = 1;
  road_dir = 0;
  road_loop:
  {
    int16_t rdm = mask_val;
    if ((road_bit & rdm) == 0) goto next_road;
  }
  draw_current_tile_sprite((uint16_t)(road_dir + 82));
  next_road:
  road_bit <<= 1;
  /* @casm form=inc */ ++road_dir;
  if (road_dir < 8) goto road_loop;
  check_coast:
  if (is_water == 0) {
    /* @casm branch=near */ goto done;
  }
  coast_corner = -1;
  {
    uint8_t m = land_neighbor_mask;
    m &= 0xdd;
    if (m == 0xc1) coast_corner = 0;
    m = land_neighbor_mask;
    m &= 0x77;
    if (m == 7) coast_corner = 1;
    m = land_neighbor_mask;
    m &= 0x77;
    if (m == 112) coast_corner = 2;
    m = land_neighbor_mask;
    m &= 0xdd;
    if (m == 28) coast_corner = 3;
  }
  if (coast_corner >= 0) goto draw_corner;
  loop_idx = 0;
  quad_loop:
  {
    uint8_t q = (uint8_t)loop_idx;
    /* @casm form=inc */ ++q;
    int16_t qx = (int16_t)(((uint16_t)q & 3));
    temp_base = qx;
    {
      uint8_t ox = (uint8_t)qx;
      ox &= 0x3e;
      ox <<= 2;
      sprite_offset_x = ox;
    }
    {
      uint8_t oy = (uint8_t)loop_idx;
      oy &= 0xfe;
      oy <<= 2;
      sprite_offset_y = oy;
    }
    {
      int16_t qi = loop_idx;
      uint16_t sp = (uint16_t)coast_quadrants[qi];
      sp <<= 2;
      sp += (uint16_t)qi;
      sp += 109;
      draw_current_tile_sprite(sp);
    }
    /* @casm form=inc */ ++loop_idx;
    if (loop_idx < 4) goto quad_loop;
  }
  {
    /* @casm loc=al form=sub-zero */ uint8_t z = 0;
    sprite_offset_y = z;
    sprite_offset_x = z;
    /* @casm branch=short pad=nop */ goto draw_water_mask;
  }
  draw_corner:
  {
    /* @casm loc=al form=sub-zero */ uint8_t z = 0;
    sprite_offset_y = z;
    sprite_offset_x = z;
  }
  draw_current_tile_sprite((uint16_t)(coast_corner + 0x97));
  draw_water_mask:
  draw_current_tile_masked((uint16_t)water_tile);
  if (river_bits == 0) {
    /* @casm branch=near */ goto water_resource;
  }
  {
    uint16_t major = (((uint16_t)(uint8_t)river_bits & 0x80));
    int16_t mouth_base = (-(int16_t)(major < 1) & 4) + 0x8d;
    temp_base = mouth_base;
  }
  {
    int16_t dir_idx;
    int16_t dy_val;
    loop_idx = 0;
    /* @casm branch=short pad=nop */ goto test_mouth;
  mouth_dy_neg:
    dy_val = map_buffer_width;
    dy_val = -dy_val;
  store_mouth_neg:
    water_flag = dy_val;
    if (neighbor_dy4[dir_idx] > 0) {
      dy_val = map_buffer_width;
    } else {
      /* @casm form=sub-zero */ dy_val = 0;
    }
    river_pos_off = dy_val;
    {
      /* @casm loc=bx */ uint16_t ptr = (uint16_t)(int16_t)neighbor_dx4[dir_idx];
      ptr += terrain_cursor_offset;
      dos_set_es(terrain_cursor_segment);
      ptr += water_flag;
      {
        /* @casm loc=si */ int16_t pos_off = river_pos_off;
        uint16_t sample = dos_es_load8((uint16_t)(ptr + pos_off));
        uint8_t sb = (uint8_t)sample;
        if ((sb & 64) == 0) goto next_mouth;
        {
          uint16_t norm = normalize_direction_angle(((uint16_t)sb));
          if (norm == TERRAIN_OCEAN) goto next_mouth;
          if (norm == TERRAIN_HIGH_SEAS) goto next_mouth;
        }
      }
    }
    draw_current_tile_sprite((uint16_t)(temp_base + loop_idx));
  next_mouth:
    /* @casm form=inc */ ++loop_idx;
  test_mouth:
    if (loop_idx >= 4) goto water_resource;
    dir_idx = loop_idx;
    if (neighbor_dy4[dir_idx] < 0) goto mouth_dy_neg;
    /* @casm form=sub-zero */ dy_val = 0;
    goto store_mouth_neg;
  }
  water_resource:
  if (map_zoom != 0) goto done;
  if (map_dirty_flag != 0) goto done;
  {
    int16_t res = get_tile_resource_type(current_tile_x, current_tile_y);
    resource_kind = res;
    /* @casm form=inc */ ++res;
    if (res == 0) goto done;
  }
  draw_current_tile_sprite((uint16_t)(resource_kind + 90));
  done:
  return;
}

/* Clip and paint a tile rectangle using the three parallel map-layer cursors. */
/* @casm-func addr=0x1D8C seg=0x0000 size=699 cc=far-callee reg-args=ax,dx,bx spill-args=tile_width,tile_y,tile_x save-regs=si locals="uint8_t reserved_02[2], uint16_t feat_seg, uint16_t feat_off, int16_t col_valid, uint16_t terr_seg, uint16_t terr_off, int16_t fogged, int16_t row_valid, int16_t col, int16_t row, int16_t row_stride, uint8_t reserved_18[2], int16_t rel_col, int16_t right, int16_t dy_dist, int16_t rel_row, int16_t bottom, uint16_t vis_seg, uint16_t vis_off, uint8_t reserved_28[2]" label=ovl_21_thunk_2968 */
void render_clipped_tile_rectangle(int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t nation, int16_t height) {
  uint8_t reserved_02[2];
  uint16_t feat_seg, feat_off;
  int16_t col_valid;
  uint16_t terr_seg, terr_off;
  int16_t fogged, row_valid, col, row, row_stride;
  uint8_t reserved_18[2];
  int16_t rel_col, right, dy_dist, rel_row, bottom;
  uint16_t vis_seg, vis_off;
  uint8_t reserved_28[2];
  /* @casm loc=ax */ int16_t v;
  /* @casm loc=cx */ int16_t x0;
  int16_t y0;
  dy_dist = 0;
  if (nation >= 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)nation;
      shift += 4;
      view_mask = (uint8_t)(1 << shift);
    }
  } else {
    view_mask = 0;
  }
  ovl21_setup_viewport_trampoline();
  v = tile_x;
  if (viewport_right < v) {
    /* @casm branch=near */ goto done;
  }
  v = tile_y;
  if (viewport_bottom < v) {
    /* @casm branch=near */ goto done;
  }
  v = tile_width;
  v += tile_x;
  /* @casm form=dec */ --v;
  right = v;
  v = height;
  v += tile_y;
  /* @casm form=dec */ --v;
  bottom = v;
  v = right;
  if (v > viewport_right) v = viewport_right;
  right = v;
  x0 = tile_x;
  if (x0 < viewport_left) x0 = viewport_left;
  tile_x = x0;
  v = viewport_bottom;
  if (v > bottom) v = bottom;
  bottom = v;
  y0 = tile_y;
  if (y0 < viewport_top) y0 = viewport_top;
  tile_y = y0;
  v -= y0;
  /* @casm form=inc */ ++v;
  height = v;
  x0 -= viewport_left;
  rel_col = x0;
  y0 -= viewport_top;
  rel_row = y0;
  if (local_map_layers != 0) {
    v = y0;
    /* @casm form=inc */ ++v;
    v = (int16_t)((int32_t)v * map_buffer_width);
    x0 += v;
    /* @casm form=inc */ ++x0;
    v = x0;
    x0 += terrain_layer_offset;
    y0 = terrain_layer_segment;
    terr_off = x0;
    terr_seg = y0;
    x0 = v;
    v += feature_layer_offset;
    y0 = feature_layer_segment;
    feat_off = v;
    feat_seg = y0;
    x0 += visibility_layer_offset;
    v = visibility_layer_segment;
    vis_off = x0;
    vis_seg = v;
    v = map_buffer_width;
    /* @casm branch=short pad=nop */ goto have_stride;
  }
  v = tile_y;
  if (v < 1) v = 1;
  row = v;
  x0 = tile_x;
  if (x0 < 1) x0 = 1;
  col = x0;
  {
    /* @casm loc=si */ int16_t row_si = v;
    {
      uint32_t p = (/* @casm order=rtl stage=after-push */ screen_ptr_a(x0, v));
      terr_off = (uint16_t)p;
      terr_seg = (uint16_t)(p >> 16);
    }
    {
      uint32_t p = (screen_ptr_b(col, row_si));
      feat_off = (uint16_t)p;
      feat_seg = (uint16_t)(p >> 16);
    }
    {
      uint32_t p = (screen_ptr_d(col, row_si));
      vis_off = (uint16_t)p;
      vis_seg = (uint16_t)(p >> 16);
    }
  }
  v = map_size_x;
  have_stride:
  row_stride = v;
  v = grid_offset_y;
  v += rel_row;
  /* @casm form=inc */ ++v;
  v = (int16_t)((int32_t)v * tile_pixel_height);
  /* @casm form=dec */ --v;
  tile_pixel_y = v;
  v = tile_y;
  row = v;
  goto row_test;
  row_outside:
  row_valid = 0;
  row_inside:
  if (map_dirty_flag != 0) {
    v -= cursor_tile_y;
    if (/* @casm form=or */ v <= 0) {
      v = row;
      v -= cursor_tile_y;
      v = ~v;
      /* @casm form=inc */ ++v;
    }
    dy_dist = v;
  }
  tile_checker_phase = 0;
  v = grid_offset_x;
  v += rel_col;
  v = (int16_t)((int32_t)v * tile_pixel_width);
  x0 = tile_pixel_width;
  x0 >>= 1;
  x0 += v;
  tile_pixel_x = x0;
  v = tile_x;
  col = v;
  /* @casm pad=nop */ goto col_test;
  col_outside:
  col_valid = 0;
  col_inside:
  if (col_valid != 0) {
    if (row_valid != 0) goto clear_fog;
  }
  fogged = 1;
  goto fog_done;
  clear_fog:
  fogged = 0;
  fog_done:
  if (map_dirty_flag != 0) {
    v = (/* @casm order=rtl */ check_tile_adjacency(((/* @casm form=or */ (v -= cursor_tile_x) > 0) ? v : (/* @casm form=not-inc */ -(col - cursor_tile_x))), dy_dist, map_dirty_flag));
    v = (uint16_t)v < 1;
    fogged |= v;
  }
  paint_map_tile(fogged);
  v = tile_pixel_width;
  tile_pixel_x += v;
  if (col_valid == 0) goto next_col;
  if (row_valid == 0) goto next_col;
  /* @casm form=inc */ ++terrain_cursor_offset;
  /* @casm form=inc */ ++feature_cursor_offset;
  /* @casm form=inc */ ++visibility_cursor_offset;
  next_col:
  tile_checker_phase_byte ^= 1;
  /* @casm form=inc */ ++col;
  col_test:
  v = col;
  if (right >= v) {
    current_tile_x = v;
    if (/* @casm form=or */ v <= 0) {
      /* @casm branch=near */ goto col_outside;
    }
    x0 = map_size_x;
    /* @casm form=dec */ --x0;
    if (x0 <= v) {
      /* @casm branch=near */ goto col_outside;
    }
    col_valid = 1;
    /* @casm branch=near pad=nop */ goto col_inside;
  }
  v = tile_pixel_height;
  tile_pixel_y += v;
  if (row_valid != 0) {
    v = row_stride;
    terr_off += v;
    feat_off += v;
    vis_off += v;
  }
  /* @casm form=inc */ ++row;
  row_test:
  v = bottom;
  if (row > v) goto done;
  v = row;
  current_tile_y = v;
  x0 = terr_off;
  y0 = terr_seg;
  terrain_cursor_offset = x0;
  terrain_cursor_segment = y0;
  x0 = feat_off;
  y0 = feat_seg;
  feature_cursor_offset = x0;
  feature_cursor_segment = y0;
  x0 = vis_off;
  y0 = vis_seg;
  visibility_cursor_offset = x0;
  visibility_cursor_segment = y0;
  if (/* @casm form=or */ v <= 0) {
    /* @casm branch=near */ goto row_outside;
  }
  x0 = map_size_y;
  /* @casm form=dec */ --x0;
  if (x0 <= v) {
    /* @casm branch=near */ goto row_outside;
  }
  row_valid = 1;
  /* @casm branch=near pad=nop */ goto row_inside;
  done:
  return;
}

/* @casm-pad bytes=1 byte=0x90 */

/* Prepare and render the viewport for the selected nation. */
/* @casm-func addr=0x2048 seg=0x0000 size=133 reg-args=ax spill-args=nation label=ovl_21_thunk_12A4 */
void render_viewport_for_nation(int16_t nation) {
  ovl21_setup_viewport_trampoline();
  if (grid_offset_x == 0) {
    if (grid_offset_y == 0) goto draw_tiles;
  }
  if (minimap_texture != 0) {
    (/* @casm order=rtl */ ovl21_blit_tiled_region(
        map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment,
        minimap_texture->height, minimap_texture->stride, minimap_texture->offset, minimap_texture->segment,
        0, 0, map_surface.stride, map_surface.height, 0, -8));
    goto draw_tiles;
  }
  (/* @casm order=rtl stage=after-push form=sub-zero */ ovl21_fill_surface_byte(
      0, map_surface.height, map_surface.stride, map_surface.offset, map_surface.segment));
  draw_tiles:
  {
    int16_t left = viewport_left;
    int16_t top = viewport_top;
    int16_t width = scroll_x;
    (ovl21_render_tiles_trampoline(
        left, top, width, nation, scroll_y));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x20CE seg=0x0000 size=15 cc=far-caller reg-args=dx no-prologue label=ovl_21_thunk_18A4 */
void refresh_map_with_dirty_flag(int16_t dirty) {
  map_dirty_flag = dirty;
  redraw_map_trampoline();
  map_dirty_flag = 0;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x20DE seg=0x0000 size=60 locals="int16_t tile_x, int16_t tile_y, uint8_t reserved_08[4]" label=ovl_21_thunk_2976 */
void reset_tile_visitors(void) {
  int16_t tile_x, tile_y = 0;
  uint8_t reserved_08[4];
  /* @casm branch=short pad=nop */ goto row_test;
  next_tile:
  /* @casm form=inc */ ++tile_x;
  tile_test:
  {
    int16_t x = tile_x;
    if ((int16_t)map_size_x > x) {
      set_tile_visitor_nibble(x, tile_y, -1);
      goto next_tile;
    }
  }
  /* @casm form=inc */ ++tile_y;
  row_test:
  {
    int16_t height = map_size_y;
    if (tile_y >= height) goto done;
  }
  tile_x = 0;
  goto tile_test;
  done:
  return;
}
/* @casm-thunk target=0x191f:0x18e label=setup_viewport_veneer */
/* @casm-thunk target=0x191f:0x2a4 label=redraw_map_veneer */
/* @casm-thunk target=0x1a1f:0x968 label=render_tiles_veneer */
/* @casm-pad bytes=7 byte=0x00 */
