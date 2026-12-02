/* web/platform_vga.h — Authentic 1994 MicroProse Mode 13h (320x200x8) VGA
 * framebuffer, 256-color DAC palette, MADSPACK 2.0 / FAB LZ77 decompressor,
 * .SS sprite sheet blitter, .PIK image loader, and .FF 2bpp bitmap font
 * renderer for the Web-Native C99 Colonization engine.
 */
#ifndef COL_PLATFORM_VGA_H
#define COL_PLATFORM_VGA_H

#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH  320
#define VGA_HEIGHT 200
#define VGA_PIXELS (VGA_WIDTH * VGA_HEIGHT)

typedef struct {
    int32_t  offset;
    int32_t  size;
    int16_t  x;
    int16_t  y;
    int16_t  width;
    int16_t  height;
} ColSpriteEntry;

typedef struct {
    int            num_sprites;
    int            max_w;
    int            max_h;
    int            is_rle;
    ColSpriteEntry *entries;
    uint8_t        palette[768];
    int            has_palette;
    uint8_t        *pixels;
    size_t         pixels_size;
} ColSpriteSheet;

typedef struct {
    int      width;
    int      height;
    uint8_t *pixels;
} ColPikImage;

typedef struct {
    uint8_t *data;
    size_t   size;
    uint8_t  height;
} ColFont;

typedef struct {
    uint8_t  fb[VGA_PIXELS];        /* Front 320x200 8-bit indexed framebuffer */
    uint8_t  back[VGA_PIXELS];      /* Back 320x200 8-bit indexed buffer */
    uint8_t  palette[768];          /* 256 x RGB (8-bit expanded 0..255) */
    uint32_t rgba[VGA_PIXELS];      /* 320x200 ABGR/RGBA8888 for canvas upload */
    uint8_t  font_palette[4];       /* DS:0x269E..0x26A1 */
    int      clip_x0, clip_y0, clip_x1, clip_y1;
    int      dirty;
} ColVgaState;

extern ColVgaState g_vga;

/* Core VGA lifecycle */
void vga_init(void);
void vga_set_clip(int x0, int y0, int x1, int y1);
void vga_reset_clip(void);
void vga_clear(uint8_t *surf, uint8_t color);
void vga_present_back_to_front(void);
void vga_update_rgba(void);

/* Palette (6-bit VGA DAC 0..63 -> 8-bit RGB 0..255) */
void vga_set_palette_6bit(int start_index, int count, const uint8_t *dac6);
int  vga_load_pal_file(const char *path);

/* MADSPACK 2.0 + FAB LZ77 decompression */
int  mads_fab_decompress(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len);
int  mads_unpack_section(const uint8_t *file_buf, size_t file_len, int sec_idx, uint8_t **out_buf, size_t *out_len);

/* Asset loaders */
int  vga_load_ss(const char *path, ColSpriteSheet *out);
void vga_free_ss(ColSpriteSheet *ss);
int  vga_load_pik(const char *path, ColPikImage *out);
void vga_free_pik(ColPikImage *pik);
int  vga_load_ff(const char *path, ColFont *out);
void vga_free_ff(ColFont *font);

/* Drawing primitives (all operate on 320x200 indexed surface, e.g. g_vga.fb or g_vga.back) */
void vga_put_pixel(uint8_t *surf, int x, int y, uint8_t color);
void vga_hline(uint8_t *surf, int x0, int x1, int y, uint8_t color);
void vga_vline(uint8_t *surf, int x, int y0, int y1, uint8_t color);
void vga_fill_rect(uint8_t *surf, int x, int y, int w, int h, uint8_t color);
void vga_draw_rect_outline(uint8_t *surf, int x0, int y0, int x1, int y1, uint8_t color);
void vga_draw_bevel_box(uint8_t *surf, int x, int y, int w, int h,
                        uint8_t fill_col, uint8_t hi_col, uint8_t lo_col, uint8_t border_col);
void vga_blit_pik(uint8_t *surf, const ColPikImage *pik, int dst_x, int dst_y);
void vga_blit_pik_region(uint8_t *surf, const ColPikImage *pik,
                         int src_x, int src_y, int dst_x, int dst_y, int w, int h);
void vga_blit_tiled_pik(uint8_t *surf, const ColPikImage *pik, int dst_x, int dst_y, int w, int h);

/* .SS Sprite blitting (authentic MicroProse 0xFD / 0xFE / 0xFF RLE + raw) */
void vga_draw_sprite(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y);
void vga_draw_sprite_scaled(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y, int scale_pct);
void vga_draw_sprite_solid(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y, uint8_t color);

/* .FF Bitmap font rendering (authentic MicroProse 2bpp font) */
void vga_set_font_colors(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3);
int  vga_measure_text(const ColFont *font, const char *str, int spacing);
int  vga_draw_text(uint8_t *surf, const ColFont *font, const char *str, int x, int y, int spacing);
int  vga_draw_text_colored(uint8_t *surf, const ColFont *font, const char *str, int x, int y, uint8_t fg, uint8_t shadow);
int  vga_draw_text_centered(uint8_t *surf, const ColFont *font, const char *str, int x, int w, int y, uint8_t fg, uint8_t shadow);

#endif /* COL_PLATFORM_VGA_H */
