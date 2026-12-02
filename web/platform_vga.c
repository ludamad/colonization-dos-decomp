/* web/platform_vga.c — Authentic 1994 MicroProse Mode 13h (320x200x8) VGA
 * framebuffer, MADSPACK 2.0 / FAB LZ77 decompressor, .SS sprite blitter,
 * .PIK background loader, and .FF 2bpp bitmap font renderer.
 */
#include "platform_vga.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ColVgaState g_vga;

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static int16_t rd_i16(const uint8_t *p) {
    return (int16_t)rd_u16(p);
}

static uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint8_t *read_whole_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return NULL; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_len = (size_t)sz;
    return buf;
}

void vga_init(void) {
    memset(&g_vga, 0, sizeof(g_vga));
    vga_reset_clip();
    g_vga.font_palette[0] = 0xFF;
    g_vga.font_palette[1] = 15;
    g_vga.font_palette[2] = 7;
    g_vga.font_palette[3] = 0;
    g_vga.dirty = 1;
}

void vga_set_clip(int x0, int y0, int x1, int y1) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > VGA_WIDTH) x1 = VGA_WIDTH;
    if (y1 > VGA_HEIGHT) y1 = VGA_HEIGHT;
    g_vga.clip_x0 = x0;
    g_vga.clip_y0 = y0;
    g_vga.clip_x1 = x1;
    g_vga.clip_y1 = y1;
}

void vga_reset_clip(void) {
    g_vga.clip_x0 = 0;
    g_vga.clip_y0 = 0;
    g_vga.clip_x1 = VGA_WIDTH;
    g_vga.clip_y1 = VGA_HEIGHT;
}

void vga_clear(uint8_t *surf, uint8_t color) {
    memset(surf, color, VGA_PIXELS);
    g_vga.dirty = 1;
}

void vga_present_back_to_front(void) {
    memcpy(g_vga.fb, g_vga.back, VGA_PIXELS);
    g_vga.dirty = 1;
}

void vga_set_palette_6bit(int start_index, int count, const uint8_t *dac6) {
    if (start_index < 0) start_index = 0;
    if (start_index + count > 256) count = 256 - start_index;
    for (int i = 0; i < count; i++) {
        uint8_t r = dac6[i * 3 + 0] & 0x3F;
        uint8_t g = dac6[i * 3 + 1] & 0x3F;
        uint8_t b = dac6[i * 3 + 2] & 0x3F;
        g_vga.palette[(start_index + i) * 3 + 0] = (uint8_t)((r << 2) | (r >> 4));
        g_vga.palette[(start_index + i) * 3 + 1] = (uint8_t)((g << 2) | (g >> 4));
        g_vga.palette[(start_index + i) * 3 + 2] = (uint8_t)((b << 2) | (b >> 4));
    }
    g_vga.dirty = 1;
}

int vga_load_pal_file(const char *path) {
    size_t len = 0;
    uint8_t *buf = read_whole_file(path, &len);
    if (!buf || len < 768) {
        free(buf);
        return -1;
    }
    vga_set_palette_6bit(0, 256, buf);
    free(buf);
    return 0;
}

void vga_update_rgba(void) {
    const uint8_t *pal = g_vga.palette;
    const uint8_t *fb = g_vga.fb;
    uint32_t *out = g_vga.rgba;
    for (int i = 0; i < VGA_PIXELS; i++) {
        int idx = fb[i] * 3;
        uint32_t r = pal[idx + 0];
        uint32_t g = pal[idx + 1];
        uint32_t b = pal[idx + 2];
        /* Little-endian RGBA8888 (matches HTML5 Canvas ImageData Uint8ClampedArray) */
        out[i] = 0xFF000000u | (b << 16) | (g << 8) | r;
    }
    g_vga.dirty = 0;
}

/* =========================================================================
 * MADSPACK 2.0 + FAB (Fast Adaptive Bitstream) LZ77 Decompressor
 * Exact match to src/resident/seg005.c:seg005_fab_decompress_to_buffer
 * ========================================================================= */

typedef struct {
    const uint8_t *src;
    size_t         len;
    size_t         pos;
    uint16_t       bit_buf;
    int            bits_left;
} FabReader;

static uint8_t fab_u8(FabReader *r) {
    if (r->pos >= r->len) return 0;
    return r->src[r->pos++];
}

static uint16_t fab_u16(FabReader *r) {
    uint8_t lo = fab_u8(r);
    uint8_t hi = fab_u8(r);
    return (uint16_t)(lo | ((uint16_t)hi << 8));
}

static uint16_t fab_bit(FabReader *r) {
    uint16_t bit = (uint16_t)(r->bit_buf & 1u);
    r->bit_buf >>= 1;
    if (--r->bits_left == 0) {
        r->bit_buf = fab_u16(r);
        r->bits_left = 16;
    }
    return bit;
}

int mads_fab_decompress(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len) {
    if (!src || src_len < 6 || !dst) return -1;
    if (src[0] != 'F' || src[1] != 'A' || src[2] != 'B') return -2;
    uint8_t version = src[3];
    if (version < 0x0A || version > 0x0D) return -3;

    uint8_t shift = (uint8_t)(16u - version);
    uint8_t len_mask = (uint8_t)((1u << shift) - 1u);
    uint8_t off_hi_mask = (uint8_t)(0xFFu << (version - 8u));

    FabReader r;
    r.src = src;
    r.len = src_len;
    r.pos = 4;
    r.bit_buf = fab_u16(&r);
    r.bits_left = 16;

    size_t out_pos = 0;
    for (;;) {
        if (fab_bit(&r)) {
            if (out_pos >= dst_cap) return -4;
            dst[out_pos++] = fab_u8(&r);
        } else {
            uint16_t match_len;
            int16_t rel_offset;
            if (!fab_bit(&r)) {
                uint16_t b1 = fab_bit(&r);
                uint16_t b0 = fab_bit(&r);
                uint8_t off_lo = fab_u8(&r);
                match_len = (uint16_t)(((b1 << 1) | b0) + 2u);
                rel_offset = (int16_t)(0xFF00u | (uint16_t)off_lo);
            } else {
                uint16_t packed = fab_u16(&r);
                uint8_t lo = (uint8_t)(packed & 0xFFu);
                uint8_t hi = (uint8_t)(packed >> 8);
                uint8_t off_hi = (uint8_t)((hi >> shift) | off_hi_mask);
                uint8_t len_field = (uint8_t)(hi & len_mask);
                rel_offset = (int16_t)(((uint16_t)off_hi << 8) | (uint16_t)lo);
                if (len_field != 0) {
                    match_len = (uint16_t)(len_field + 2u);
                } else {
                    uint8_t ext = fab_u8(&r);
                    if (ext == 0x00u) break;
                    if (ext == 0x01u) continue;
                    match_len = (uint16_t)(ext + 1u);
                }
            }
            for (uint16_t i = 0; i < match_len; i++) {
                int32_t src_i = (int32_t)out_pos + (int32_t)rel_offset;
                if (src_i < 0 || out_pos >= dst_cap) return -5;
                dst[out_pos++] = dst[src_i];
            }
        }
    }
    if (out_len) *out_len = out_pos;
    return 0;
}

int mads_unpack_section(const uint8_t *file_buf, size_t file_len, int sec_idx, uint8_t **out_buf, size_t *out_len) {
    if (!file_buf || file_len < 0xB0) return -1;
    if (memcmp(file_buf, "MADSPACK 2.0\x1a\x00", 14) != 0) return -2;
    int num_sec = (int)rd_u16(file_buf + 14);
    if (sec_idx < 0 || sec_idx >= num_sec) return -3;

    size_t data_pos = 0xB0;
    for (int i = 0; i < num_sec; i++) {
        const uint8_t *ent = file_buf + 16 + i * 10;
        uint16_t flags = rd_u16(ent + 0);
        uint32_t uncomp_sz = rd_u32(ent + 2);
        uint32_t comp_sz = rd_u32(ent + 6);
        if (data_pos + comp_sz > file_len) return -4;
        if (i == sec_idx) {
            uint8_t *buf = (uint8_t *)malloc(uncomp_sz ? uncomp_sz : 1);
            if (!buf) return -5;
            if ((flags & 0x01u) && comp_sz >= 4 &&
                file_buf[data_pos] == 'F' && file_buf[data_pos + 1] == 'A' && file_buf[data_pos + 2] == 'B') {
                size_t got = 0;
                int rc = mads_fab_decompress(file_buf + data_pos, comp_sz, buf, uncomp_sz, &got);
                if (rc != 0) { free(buf); return rc; }
                *out_buf = buf;
                if (out_len) *out_len = got;
            } else {
                size_t cp = comp_sz < uncomp_sz ? comp_sz : uncomp_sz;
                memcpy(buf, file_buf + data_pos, cp);
                *out_buf = buf;
                if (out_len) *out_len = cp;
            }
            return 0;
        }
        data_pos += comp_sz;
    }
    return -6;
}

/* =========================================================================
 * Asset Loaders: .SS, .PIK, .FF
 * ========================================================================= */

int vga_load_ss(const char *path, ColSpriteSheet *out) {
    memset(out, 0, sizeof(*out));
    size_t flen = 0;
    uint8_t *fbuf = read_whole_file(path, &flen);
    if (!fbuf) return -1;

    uint8_t *sec0 = NULL, *sec1 = NULL, *sec2 = NULL, *sec3 = NULL;
    size_t len0 = 0, len1 = 0, len2 = 0, len3 = 0;

    if (mads_unpack_section(fbuf, flen, 0, &sec0, &len0) != 0 ||
        mads_unpack_section(fbuf, flen, 1, &sec1, &len1) != 0 ||
        mads_unpack_section(fbuf, flen, 2, &sec2, &len2) != 0 ||
        mads_unpack_section(fbuf, flen, 3, &sec3, &len3) != 0) {
        free(sec0); free(sec1); free(sec2); free(sec3); free(fbuf);
        return -2;
    }
    free(fbuf);

    /* Sec 0: sprite sheet header; Sec 1: N x 16-byte sprite table */
    int n_sprites = (int)(len1 / 16u);
    if (len0 >= 32) {
        out->is_rle = (sec0[2] != 0) ? 1 : 1; /* Colonization .SS sheets use RLE */
        out->max_w = rd_i16(sec0 + 20);
        out->max_h = rd_i16(sec0 + 22);
    }
    out->num_sprites = n_sprites;
    out->entries = (ColSpriteEntry *)calloc((size_t)(n_sprites ? n_sprites : 1), sizeof(ColSpriteEntry));
    if (!out->entries) {
        free(sec0); free(sec1); free(sec2); free(sec3);
        return -3;
    }
    for (int i = 0; i < n_sprites; i++) {
        const uint8_t *e = sec1 + i * 16;
        out->entries[i].offset = (int32_t)rd_u32(e + 0);
        out->entries[i].size   = (int32_t)rd_u32(e + 4);
        out->entries[i].x      = rd_i16(e + 8);
        out->entries[i].y      = rd_i16(e + 10);
        out->entries[i].width  = rd_i16(e + 12);
        out->entries[i].height = rd_i16(e + 14);
    }
    if (len2 >= 768) {
        memcpy(out->palette, sec2, 768);
        out->has_palette = 1;
    }
    out->pixels = sec3;
    out->pixels_size = len3;
    free(sec0);
    free(sec1);
    free(sec2);
    return 0;
}

void vga_free_ss(ColSpriteSheet *ss) {
    if (!ss) return;
    free(ss->entries);
    free(ss->pixels);
    memset(ss, 0, sizeof(*ss));
}

int vga_load_pik(const char *path, ColPikImage *out) {
    memset(out, 0, sizeof(*out));
    size_t flen = 0;
    uint8_t *fbuf = read_whole_file(path, &flen);
    if (!fbuf) return -1;

    uint8_t *sec0 = NULL, *sec1 = NULL;
    size_t len0 = 0, len1 = 0;
    if (mads_unpack_section(fbuf, flen, 0, &sec0, &len0) != 0 ||
        mads_unpack_section(fbuf, flen, 1, &sec1, &len1) != 0) {
        free(sec0); free(sec1); free(fbuf);
        return -2;
    }
    free(fbuf);
    if (len0 >= 4) {
        /* MicroProse .PIK sec0 matches Seg003SurfaceDesc: u16 height, u16 width */
        out->height = rd_u16(sec0 + 0);
        out->width  = rd_u16(sec0 + 2);
    }
    if (out->width <= 0 || out->height <= 0 || (size_t)(out->width * out->height) > len1) {
        /* Fallback for headerless 320-wide strips */
        out->width = 320;
        out->height = (int)(len1 / 320u);
    }
    out->pixels = sec1;
    free(sec0);
    return 0;
}

void vga_free_pik(ColPikImage *pik) {
    if (!pik) return;
    free(pik->pixels);
    memset(pik, 0, sizeof(*pik));
}

int vga_load_ff(const char *path, ColFont *out) {
    memset(out, 0, sizeof(*out));
    size_t flen = 0;
    uint8_t *fbuf = read_whole_file(path, &flen);
    if (!fbuf) return -1;

    uint8_t *sec0 = NULL;
    size_t len0 = 0;
    if (mads_unpack_section(fbuf, flen, 0, &sec0, &len0) != 0 || len0 < 0x182) {
        free(sec0); free(fbuf);
        return -2;
    }
    free(fbuf);
    out->data = sec0;
    out->size = len0;
    out->height = sec0[0];
    return 0;
}

void vga_free_ff(ColFont *font) {
    if (!font) return;
    free(font->data);
    memset(font, 0, sizeof(*font));
}

/* =========================================================================
 * Basic Drawing Primitives
 * ========================================================================= */

void vga_put_pixel(uint8_t *surf, int x, int y, uint8_t color) {
    if (x < g_vga.clip_x0 || x >= g_vga.clip_x1 ||
        y < g_vga.clip_y0 || y >= g_vga.clip_y1) return;
    surf[y * VGA_WIDTH + x] = color;
}

void vga_hline(uint8_t *surf, int x0, int x1, int y, uint8_t color) {
    if (y < g_vga.clip_y0 || y >= g_vga.clip_y1) return;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (x0 < g_vga.clip_x0) x0 = g_vga.clip_x0;
    if (x1 >= g_vga.clip_x1) x1 = g_vga.clip_x1 - 1;
    if (x0 > x1) return;
    memset(surf + y * VGA_WIDTH + x0, color, (size_t)(x1 - x0 + 1));
    g_vga.dirty = 1;
}

void vga_vline(uint8_t *surf, int x, int y0, int y1, uint8_t color) {
    if (x < g_vga.clip_x0 || x >= g_vga.clip_x1) return;
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    if (y0 < g_vga.clip_y0) y0 = g_vga.clip_y0;
    if (y1 >= g_vga.clip_y1) y1 = g_vga.clip_y1 - 1;
    for (int y = y0; y <= y1; y++) {
        surf[y * VGA_WIDTH + x] = color;
    }
    g_vga.dirty = 1;
}

void vga_fill_rect(uint8_t *surf, int x, int y, int w, int h, uint8_t color) {
    int x0 = x < g_vga.clip_x0 ? g_vga.clip_x0 : x;
    int y0 = y < g_vga.clip_y0 ? g_vga.clip_y0 : y;
    int x1 = (x + w) > g_vga.clip_x1 ? g_vga.clip_x1 : (x + w);
    int y1 = (y + h) > g_vga.clip_y1 ? g_vga.clip_y1 : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    for (int row = y0; row < y1; row++) {
        memset(surf + row * VGA_WIDTH + x0, color, (size_t)(x1 - x0));
    }
    g_vga.dirty = 1;
}

void vga_draw_rect_outline(uint8_t *surf, int x0, int y0, int x1, int y1, uint8_t color) {
    vga_hline(surf, x0, x1, y0, color);
    vga_hline(surf, x0, x1, y1, color);
    vga_vline(surf, x0, y0, y1, color);
    vga_vline(surf, x1, y0, y1, color);
}

void vga_draw_bevel_box(uint8_t *surf, int x, int y, int w, int h,
                        uint8_t fill_col, uint8_t hi_col, uint8_t lo_col, uint8_t border_col) {
    if (w < 2 || h < 2) return;
    vga_fill_rect(surf, x, y, w, h, fill_col);
    vga_hline(surf, x + 1, x + w - 2, y + 1, hi_col);
    vga_vline(surf, x + 1, y + 1, y + h - 2, hi_col);
    vga_hline(surf, x + 1, x + w - 2, y + h - 2, lo_col);
    vga_vline(surf, x + w - 2, y + 1, y + h - 2, lo_col);
    vga_draw_rect_outline(surf, x, y, x + w - 1, y + h - 1, border_col);
}

void vga_blit_pik(uint8_t *surf, const ColPikImage *pik, int dst_x, int dst_y) {
    if (!pik || !pik->pixels) return;
    vga_blit_pik_region(surf, pik, 0, 0, dst_x, dst_y, pik->width, pik->height);
}

void vga_blit_pik_region(uint8_t *surf, const ColPikImage *pik,
                         int src_x, int src_y, int dst_x, int dst_y, int w, int h) {
    if (!pik || !pik->pixels) return;
    for (int row = 0; row < h; row++) {
        int sy = src_y + row;
        int dy = dst_y + row;
        if (sy < 0 || sy >= pik->height || dy < g_vga.clip_y0 || dy >= g_vga.clip_y1) continue;
        for (int col = 0; col < w; col++) {
            int sx = src_x + col;
            int dx = dst_x + col;
            if (sx < 0 || sx >= pik->width || dx < g_vga.clip_x0 || dx >= g_vga.clip_x1) continue;
            surf[dy * VGA_WIDTH + dx] = pik->pixels[sy * pik->width + sx];
        }
    }
    g_vga.dirty = 1;
}

void vga_blit_tiled_pik(uint8_t *surf, const ColPikImage *pik, int dst_x, int dst_y, int w, int h) {
    if (!pik || !pik->pixels || pik->width <= 0 || pik->height <= 0) return;
    for (int row = 0; row < h; row++) {
        int dy = dst_y + row;
        if (dy < g_vga.clip_y0 || dy >= g_vga.clip_y1) continue;
        int sy = row % pik->height;
        const uint8_t *src_row = pik->pixels + sy * pik->width;
        uint8_t *dst_row = surf + dy * VGA_WIDTH;
        for (int col = 0; col < w; col++) {
            int dx = dst_x + col;
            if (dx < g_vga.clip_x0 || dx >= g_vga.clip_x1) continue;
            dst_row[dx] = src_row[col % pik->width];
        }
    }
    g_vga.dirty = 1;
}

/* =========================================================================
 * .SS RLE Sprite Blitting (exact match to seg003_draw_sprite_clipped_impl)
 * ========================================================================= */

static void draw_sprite_internal(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx,
                                 int x, int y, int solid_mode, uint8_t solid_color) {
    if (!ss || !ss->entries || !ss->pixels) return;
    int flip_x = (sprite_idx < 0) ? 1 : 0;
    int idx = sprite_idx & 0x7FFF;
    if (idx < 0 || idx >= ss->num_sprites) return;

    const ColSpriteEntry *ent = &ss->entries[idx];
    if (ent->width <= 0 || ent->height <= 0) return;
    if (ent->offset < 0 || (size_t)ent->offset >= ss->pixels_size) return;

    const uint8_t *src = ss->pixels + ent->offset;
    const uint8_t *src_end = ss->pixels + ss->pixels_size;

    for (int row = 0; row < ent->height && src < src_end; row++) {
        int dy = y + row;
        uint8_t mode_byte = *src++;
        if (mode_byte == 0xFFu) continue;

        int col = 0;
        if (mode_byte == 0xFDu) {
            /* Pure RLE-pair row */
            while (src < src_end) {
                uint8_t run_len = *src++;
                if (run_len == 0xFFu) break;
                if (src >= src_end) break;
                uint8_t px = *src++;
                for (int k = 0; k < run_len; k++) {
                    if (px != 0xFDu && col < ent->width &&
                        dy >= g_vga.clip_y0 && dy < g_vga.clip_y1) {
                        int dx = flip_x ? (x + ent->width - 1 - col) : (x + col);
                        if (dx >= g_vga.clip_x0 && dx < g_vga.clip_x1) {
                            surf[dy * VGA_WIDTH + dx] = solid_mode ? solid_color : px;
                        }
                    }
                    col++;
                }
            }
        } else {
            /* Mixed literal + 0xFE RLE row */
            while (src < src_end) {
                uint8_t cmd = *src++;
                if (cmd == 0xFFu) break;
                if (cmd == 0xFEu) {
                    if (src + 2 > src_end) break;
                    uint8_t run_len = *src++;
                    uint8_t px = *src++;
                    for (int k = 0; k < run_len; k++) {
                        if (px != 0xFDu && col < ent->width &&
                            dy >= g_vga.clip_y0 && dy < g_vga.clip_y1) {
                            int dx = flip_x ? (x + ent->width - 1 - col) : (x + col);
                            if (dx >= g_vga.clip_x0 && dx < g_vga.clip_x1) {
                                surf[dy * VGA_WIDTH + dx] = solid_mode ? solid_color : px;
                            }
                        }
                        col++;
                    }
                } else {
                    if (cmd != 0xFDu && col < ent->width &&
                        dy >= g_vga.clip_y0 && dy < g_vga.clip_y1) {
                        int dx = flip_x ? (x + ent->width - 1 - col) : (x + col);
                        if (dx >= g_vga.clip_x0 && dx < g_vga.clip_x1) {
                            surf[dy * VGA_WIDTH + dx] = solid_mode ? solid_color : cmd;
                        }
                    }
                    col++;
                }
            }
        }
    }
    g_vga.dirty = 1;
}

void vga_draw_sprite(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y) {
    draw_sprite_internal(surf, ss, sprite_idx, x, y, 0, 0);
}

void vga_draw_sprite_solid(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y, uint8_t color) {
    draw_sprite_internal(surf, ss, sprite_idx, x, y, 1, color);
}

void vga_draw_sprite_scaled(uint8_t *surf, const ColSpriteSheet *ss, int sprite_idx, int x, int y, int scale_pct) {
    if (scale_pct == 100 || scale_pct <= 0) {
        vga_draw_sprite(surf, ss, sprite_idx, x, y);
        return;
    }
    int idx = sprite_idx & 0x7FFF;
    if (!ss || idx < 0 || idx >= ss->num_sprites) return;
    const ColSpriteEntry *ent = &ss->entries[idx];
    if (ent->width <= 0 || ent->height <= 0 || ent->width > 320 || ent->height > 200) return;

    /* Decode sprite into temporary buffer (0xFD = transparent) then nearest-neighbor scale */
    uint8_t *tmp = (uint8_t *)malloc((size_t)(ent->width * ent->height));
    if (!tmp) return;
    memset(tmp, 0xFD, (size_t)(ent->width * ent->height));

    const uint8_t *src = ss->pixels + ent->offset;
    const uint8_t *src_end = ss->pixels + ss->pixels_size;
    for (int row = 0; row < ent->height && src < src_end; row++) {
        uint8_t mode_byte = *src++;
        if (mode_byte == 0xFFu) continue;
        int col = 0;
        if (mode_byte == 0xFDu) {
            while (src < src_end) {
                uint8_t run_len = *src++;
                if (run_len == 0xFFu || src >= src_end) break;
                uint8_t px = *src++;
                for (int k = 0; k < run_len; k++, col++) {
                    if (col < ent->width) tmp[row * ent->width + col] = px;
                }
            }
        } else {
            while (src < src_end) {
                uint8_t cmd = *src++;
                if (cmd == 0xFFu) break;
                if (cmd == 0xFEu) {
                    if (src + 2 > src_end) break;
                    uint8_t run_len = *src++;
                    uint8_t px = *src++;
                    for (int k = 0; k < run_len; k++, col++) {
                        if (col < ent->width) tmp[row * ent->width + col] = px;
                    }
                } else {
                    if (col < ent->width) tmp[row * ent->width + col] = cmd;
                    col++;
                }
            }
        }
    }

    int dw = (ent->width * scale_pct) / 100;
    int dh = (ent->height * scale_pct) / 100;
    int flip_x = (sprite_idx < 0) ? 1 : 0;
    for (int dy_i = 0; dy_i < dh; dy_i++) {
        int sy = (dy_i * ent->height) / (dh ? dh : 1);
        int py = y + dy_i;
        if (py < g_vga.clip_y0 || py >= g_vga.clip_y1) continue;
        for (int dx_i = 0; dx_i < dw; dx_i++) {
            int sx = (dx_i * ent->width) / (dw ? dw : 1);
            if (flip_x) sx = ent->width - 1 - sx;
            uint8_t px = tmp[sy * ent->width + sx];
            if (px == 0xFDu) continue;
            int px_x = x + dx_i;
            if (px_x >= g_vga.clip_x0 && px_x < g_vga.clip_x1) {
                surf[py * VGA_WIDTH + px_x] = px;
            }
        }
    }
    free(tmp);
    g_vga.dirty = 1;
}

/* =========================================================================
 * .FF 2bpp Bitmap Font Renderer (exact match to render_font_string.casm)
 * ========================================================================= */

void vga_set_font_colors(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3) {
    g_vga.font_palette[0] = c0;
    g_vga.font_palette[1] = c1;
    g_vga.font_palette[2] = c2;
    g_vga.font_palette[3] = c3;
}

int vga_measure_text(const ColFont *font, const char *str, int spacing) {
    if (!font || !font->data || !str) return 0;
    int total = 0;
    for (const uint8_t *p = (const uint8_t *)str; *p; p++) {
        uint8_t ch = *p;
        if (ch == 0 || ch > 127) continue;
        int gw = font->data[2 + (ch - 1)];
        total += gw + spacing;
    }
    return total;
}

int vga_draw_text(uint8_t *surf, const ColFont *font, const char *str, int x, int y, int spacing) {
    if (!font || !font->data || !str) return x;
    int cur_x = x;
    int gh = font->height;

    for (const uint8_t *p = (const uint8_t *)str; *p; p++) {
        uint8_t ch = *p;
        if (ch == 0 || ch > 127) continue;
        int idx = ch - 1;
        int gw = font->data[2 + idx];
        if (gw == 0) {
            cur_x += spacing;
            continue;
        }
        uint16_t goff = rd_u16(font->data + 0x82 + idx * 2);
        int row_bytes = ((gw - 1) >> 2) + 1;
        if ((size_t)(goff + gh * row_bytes) > font->size) {
            cur_x += gw + spacing;
            continue;
        }
        const uint8_t *gptr = font->data + goff;
        for (int row = 0; row < gh; row++) {
            int dy = y + row;
            const uint8_t *rptr = gptr + row * row_bytes;
            if (dy >= g_vga.clip_y0 && dy < g_vga.clip_y1) {
                for (int col = 0; col < gw; col++) {
                    uint8_t b = rptr[col >> 2];
                    int shift = 6 - ((col & 3) * 2);
                    uint8_t ci = (uint8_t)((b >> shift) & 3u);
                    uint8_t color = g_vga.font_palette[ci];
                    if (color != 0xFFu) {
                        int dx = cur_x + col;
                        if (dx >= g_vga.clip_x0 && dx < g_vga.clip_x1) {
                            surf[dy * VGA_WIDTH + dx] = color;
                        }
                    }
                }
            }
        }
        cur_x += gw + spacing;
    }
    g_vga.dirty = 1;
    return cur_x;
}

int vga_draw_text_colored(uint8_t *surf, const ColFont *font, const char *str, int x, int y, uint8_t fg, uint8_t shadow) {
    vga_set_font_colors(0xFF, fg, shadow, shadow);
    return vga_draw_text(surf, font, str, x, y, 0);
}

int vga_draw_text_centered(uint8_t *surf, const ColFont *font, const char *str, int x, int w, int y, uint8_t fg, uint8_t shadow) {
    int tw = vga_measure_text(font, str, 0);
    int tx = x + (w - tw) / 2;
    return vga_draw_text_colored(surf, font, str, tx, y, fg, shadow);
}
