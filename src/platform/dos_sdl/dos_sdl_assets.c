/* MicroProse MADSPACK 2.0 / FAB LZ77 / *.SS / *.PIK / *.FF Asset Loader & Blitters
 *
 * Implements the exact compression and sprite formats decompiled in:
 *   - src/resident/seg005_audio_xms_vroomm.c (seg005_fab_decompress_stream)
 *   - src/resident/seg004_blit_crt_runtime.c (seg004_blit_sprite_clipped_impl)
 *   - src/overlays/ovl_28_packed_resources.c (MADSPACK 2.0 176-byte header)
 */
#include "dos_sdl.h"

#include <stdlib.h>
#include <string.h>

static uint16_t rd_u16(const uint8_t *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd_u32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* ── FAB LZ77 Decompressor (matches seg005_fab_decompress_stream byte-for-byte) ── */
typedef struct {
  const uint8_t *src;
  size_t len;
  size_t pos;
  uint16_t bit_buf;
  uint8_t bits_left;
  int error;
} FabState;

static uint8_t fab_u8(FabState *st) {
  if (st->pos >= st->len) { st->error = 1; return 0; }
  return st->src[st->pos++];
}

static uint16_t fab_u16(FabState *st) {
  uint8_t lo = fab_u8(st);
  uint8_t hi = fab_u8(st);
  return (uint16_t)((uint16_t)lo | ((uint16_t)hi << 8));
}

static uint16_t fab_bit(FabState *st) {
  uint16_t b = (uint16_t)(st->bit_buf & 1u);
  st->bit_buf >>= 1;
  if (--st->bits_left == 0u) {
    st->bit_buf = fab_u16(st);
    st->bits_left = 16u;
  }
  return b;
}

int dos_fab_decompress(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len) {
  FabState st;
  uint8_t ver, shift, len_mask, off_hi_mask;
  size_t out_pos = 0;

  if (out_len) *out_len = 0;
  if (!src || !dst || src_len < 6) return -1;
  if (src[0] != 'F' || src[1] != 'A' || src[2] != 'B') return -1;
  ver = src[3];
  if (ver < 0x0Au || ver > 0x0Du) return -1;

  shift = (uint8_t)(16u - ver);
  len_mask = (uint8_t)((1u << shift) - 1u);
  off_hi_mask = (uint8_t)(0xFFu << (ver - 8u));

  st.src = src;
  st.len = src_len;
  st.pos = 4;
  st.error = 0;
  st.bit_buf = fab_u16(&st);
  st.bits_left = 16u;

  while (!st.error) {
    if (fab_bit(&st)) {
      uint8_t lit = fab_u8(&st);
      if (out_pos >= dst_cap) return -1;
      dst[out_pos++] = lit;
    } else {
      uint16_t mlen;
      int32_t rel;
      uint16_t i;

      if (!fab_bit(&st)) {
        uint16_t b1 = fab_bit(&st);
        uint16_t b0 = fab_bit(&st);
        uint8_t off_lo = fab_u8(&st);
        mlen = (uint16_t)(((b1 << 1) | b0) + 2u);
        rel = (int32_t)(int16_t)(0xFF00u | (uint16_t)off_lo);
      } else {
        uint16_t packed = fab_u16(&st);
        uint8_t lo = (uint8_t)(packed & 0xFFu);
        uint8_t hi = (uint8_t)(packed >> 8);
        uint8_t off_hi = (uint8_t)((hi >> shift) | off_hi_mask);
        uint8_t lf = (uint8_t)(hi & len_mask);
        rel = (int32_t)(int16_t)(((uint16_t)off_hi << 8) | (uint16_t)lo);
        if (lf != 0u) {
          mlen = (uint16_t)(lf + 2u);
        } else {
          uint8_t ext = fab_u8(&st);
          if (ext == 0u) break;
          if (ext == 1u) continue;
          mlen = (uint16_t)(ext + 1u);
        }
      }

      for (i = 0; i < mlen; ++i) {
        int32_t src_idx = (int32_t)out_pos + rel;
        if (src_idx < 0 || (size_t)src_idx >= out_pos || out_pos >= dst_cap) return -1;
        dst[out_pos++] = dst[src_idx];
      }
    }
  }

  if (st.error) return -1;
  if (out_len) *out_len = out_pos;
  return 0;
}

/* ── MADSPACK 2.0 Container Loader ── */
int dos_madspack_load(const char *data_dir, const char *filename, DosMadsPack *out) {
  static const uint8_t magic[14] = {
    'M','A','D','S','P','A','C','K',' ','2','.','0',0x1A,0x00
  };
  size_t raw_size = 0;
  uint8_t *raw;
  uint16_t count;
  size_t data_pos = 176;
  int i;

  memset(out, 0, sizeof(*out));
  raw = dos_read_file_ci(data_dir, filename, &raw_size);
  if (!raw) return -1;
  if (raw_size < 176 || memcmp(raw, magic, 14) != 0) {
    free(raw);
    return -1;
  }

  count = rd_u16(raw + 14);
  if (count > 16) {
    free(raw);
    return -1;
  }
  out->section_count = (int)count;

  for (i = 0; i < (int)count; ++i) {
    uint16_t flags = rd_u16(raw + 16 + i * 10);
    uint32_t uncomp = rd_u32(raw + 16 + i * 10 + 2);
    uint32_t comp = rd_u32(raw + 16 + i * 10 + 6);
    uint8_t *buf;
    if (data_pos + comp > raw_size || uncomp > 4 * 1024 * 1024) {
      dos_madspack_free(out);
      free(raw);
      return -1;
    }
    buf = (uint8_t *)malloc(uncomp ? uncomp : 1);
    if (!buf) {
      dos_madspack_free(out);
      free(raw);
      return -1;
    }
    if (flags & 1u) {
      size_t dec_len = 0;
      if (dos_fab_decompress(raw + data_pos, comp, buf, uncomp, &dec_len) != 0 || dec_len != uncomp) {
        free(buf);
        dos_madspack_free(out);
        free(raw);
        return -1;
      }
    } else {
      if (comp < uncomp) {
        free(buf);
        dos_madspack_free(out);
        free(raw);
        return -1;
      }
      memcpy(buf, raw + data_pos, uncomp);
    }
    out->sections[i] = buf;
    out->section_sizes[i] = uncomp;
    data_pos += comp;
  }

  free(raw);
  return 0;
}

void dos_madspack_free(DosMadsPack *pack) {
  int i;
  if (!pack) return;
  for (i = 0; i < 16; ++i) {
    free(pack->sections[i]);
    pack->sections[i] = NULL;
    pack->section_sizes[i] = 0;
  }
  pack->section_count = 0;
}

/* ── Sprite Sheet (*.SS) Loader & RLE Blitter ── */
int dos_ss_load(const char *data_dir, const char *filename, DosSpriteSheet *out) {
  DosMadsPack pack;
  int i;

  memset(out, 0, sizeof(*out));
  if (dos_madspack_load(data_dir, filename, &pack) != 0) return -1;
  if (pack.section_count < 4 || pack.section_sizes[1] < 16) {
    dos_madspack_free(&pack);
    return -1;
  }

  out->count = (int)(pack.section_sizes[1] / 16);
  out->entries = (DosSpriteEntry *)malloc((size_t)out->count * sizeof(DosSpriteEntry));
  if (!out->entries) {
    dos_madspack_free(&pack);
    return -1;
  }
  for (i = 0; i < out->count; ++i) {
    const uint8_t *e = pack.sections[1] + i * 16;
    out->entries[i].offset = rd_u32(e + 0);
    out->entries[i].size   = rd_u32(e + 4);
    out->entries[i].src_x  = rd_u16(e + 8);
    out->entries[i].src_y  = rd_u16(e + 10);
    out->entries[i].width  = rd_u16(e + 12);
    out->entries[i].height = rd_u16(e + 14);
  }

  if (pack.section_sizes[2] >= 768) {
    memcpy(out->palette, pack.sections[2], 768);
    out->has_palette = 1;
  }

  /* Take ownership of pixel_data section */
  out->pixel_data = pack.sections[3];
  out->pixel_data_size = pack.section_sizes[3];
  pack.sections[3] = NULL;
  pack.section_sizes[3] = 0;

  dos_madspack_free(&pack);
  out->loaded = 1;
  return 0;
}

void dos_ss_free(DosSpriteSheet *ss) {
  if (!ss) return;
  free(ss->entries);
  free(ss->pixel_data);
  memset(ss, 0, sizeof(*ss));
}

static void ss_blit_internal(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y,
                             int clip_x0, int clip_y0, int clip_x1, int clip_y1, int mask_zero_only) {
  int idx;
  const DosSpriteEntry *ent;
  const uint8_t *src;
  const uint8_t *src_end;
  int row;

  if (!ss || !ss->loaded) return;
  idx = sprite_id_1based - 1;
  if (idx < 0 || idx >= ss->count) return;
  ent = &ss->entries[idx];
  if (ent->width == 0 || ent->height == 0) return;
  if (ent->offset >= ss->pixel_data_size) return;

  if (clip_x0 < 0) clip_x0 = 0;
  if (clip_y0 < 0) clip_y0 = 0;
  if (clip_x1 > DOS_VGA_W) clip_x1 = DOS_VGA_W;
  if (clip_y1 > DOS_VGA_H) clip_y1 = DOS_VGA_H;

  src = ss->pixel_data + ent->offset;
  src_end = ss->pixel_data + ss->pixel_data_size;
  if (ent->offset + ent->size <= ss->pixel_data_size) {
    src_end = src + ent->size;
  }

  for (row = 0; row < (int)ent->height && src < src_end; ++row) {
    int py = y + row;
    int col = 0;
    uint8_t cmd = *src++;
    if (cmd == 0xFFu) {
      continue;
    } else if (cmd == 0xFDu) {
      while (src < src_end) {
        uint8_t run_len = *src++;
        uint8_t pixel;
        if (run_len == 0xFFu) break;
        if (src >= src_end) break;
        pixel = *src++;
        while (run_len--) {
          int px = x + col;
          if (pixel != 0xFDu && py >= clip_y0 && py < clip_y1 && px >= clip_x0 && px < clip_x1) {
            uint8_t *dst = &dos_vga_ram[py * DOS_VGA_W + px];
            if (!mask_zero_only || *dst == 0u) *dst = pixel;
          }
          ++col;
        }
      }
    } else {
      while (src < src_end) {
        uint8_t tok = *src++;
        if (tok == 0xFFu) break;
        if (tok == 0xFEu) {
          uint8_t run_len, pixel;
          if (src + 2 > src_end) break;
          run_len = *src++;
          pixel = *src++;
          while (run_len--) {
            int px = x + col;
            if (pixel != 0xFDu && py >= clip_y0 && py < clip_y1 && px >= clip_x0 && px < clip_x1) {
              uint8_t *dst = &dos_vga_ram[py * DOS_VGA_W + px];
              if (!mask_zero_only || *dst == 0u) *dst = pixel;
            }
            ++col;
          }
        } else {
          int px = x + col;
          if (tok != 0xFDu && py >= clip_y0 && py < clip_y1 && px >= clip_x0 && px < clip_x1) {
            uint8_t *dst = &dos_vga_ram[py * DOS_VGA_W + px];
            if (!mask_zero_only || *dst == 0u) *dst = tok;
          }
          ++col;
        }
      }
    }
  }
}

void dos_ss_blit_clipped(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y,
                         int clip_x0, int clip_y0, int clip_x1, int clip_y1) {
  ss_blit_internal(ss, sprite_id_1based, x, y, clip_x0, clip_y0, clip_x1, clip_y1, 0);
}

void dos_ss_blit_masked_zero(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y,
                             int clip_x0, int clip_y0, int clip_x1, int clip_y1) {
  ss_blit_internal(ss, sprite_id_1based, x, y, clip_x0, clip_y0, clip_x1, clip_y1, 1);
}

void dos_ss_blit(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y) {
  dos_ss_blit_clipped(ss, sprite_id_1based, x, y, 0, 0, DOS_VGA_W, DOS_VGA_H);
}

/* ── PIK Full/Partial Background Loader ── */
int dos_pik_load(const char *data_dir, const char *filename, DosPikImage *out) {
  DosMadsPack pack;
  uint16_t h, w;

  memset(out, 0, sizeof(*out));
  if (dos_madspack_load(data_dir, filename, &pack) != 0) return -1;
  if (pack.section_count < 2 || pack.section_sizes[0] < 4) {
    dos_madspack_free(&pack);
    return -1;
  }

  h = rd_u16(pack.sections[0] + 0);
  w = rd_u16(pack.sections[0] + 2);
  if (w == 0 || h == 0 || (size_t)w * (size_t)h > pack.section_sizes[1]) {
    dos_madspack_free(&pack);
    return -1;
  }

  out->width = (int)w;
  out->height = (int)h;
  out->pixels = pack.sections[1];
  pack.sections[1] = NULL;
  pack.section_sizes[1] = 0;

  if (pack.section_count >= 3 && pack.section_sizes[2] >= 768) {
    memcpy(out->palette, pack.sections[2], 768);
    out->has_palette = 1;
  }

  dos_madspack_free(&pack);
  out->loaded = 1;
  return 0;
}

void dos_pik_free(DosPikImage *img) {
  if (!img) return;
  free(img->pixels);
  memset(img, 0, sizeof(*img));
}

void dos_pik_blit(const DosPikImage *img, int dst_x, int dst_y) {
  int r;
  if (!img || !img->loaded || !img->pixels) return;
  for (r = 0; r < img->height; ++r) {
    int py = dst_y + r;
    int sx0 = 0, dx0 = dst_x, cw = img->width;
    if (py < 0 || py >= DOS_VGA_H) continue;
    if (dx0 < 0) { sx0 = -dx0; cw += dx0; dx0 = 0; }
    if (dx0 + cw > DOS_VGA_W) cw = DOS_VGA_W - dx0;
    if (cw <= 0) continue;
    memcpy(dos_vga_ram + py * DOS_VGA_W + dx0, img->pixels + r * img->width + sx0, (size_t)cw);
  }
}

void dos_pik_blit_sub(const DosPikImage *img, int dst_x, int dst_y,
                      int src_x, int src_y, int w, int h) {
  int r;
  if (!img || !img->loaded || !img->pixels || w <= 0 || h <= 0) return;
  for (r = 0; r < h; ++r) {
    int py = dst_y + r;
    int sy = src_y + r;
    int c;
    if (py < 0 || py >= DOS_VGA_H) continue;
    if (sy < 0) sy = ((sy % img->height) + img->height) % img->height;
    else if (sy >= img->height) sy %= img->height;
    for (c = 0; c < w; ++c) {
      int px = dst_x + c;
      int sx = src_x + c;
      if (px < 0 || px >= DOS_VGA_W) continue;
      if (sx < 0) sx = ((sx % img->width) + img->width) % img->width;
      else if (sx >= img->width) sx %= img->width;
      dos_vga_ram[py * DOS_VGA_W + px] = img->pixels[sy * img->width + sx];
    }
  }
}

void dos_pik_tile_rect(const DosPikImage *img, int dst_x, int dst_y, int w, int h) {
  dos_pik_blit_sub(img, dst_x, dst_y, dst_x, dst_y, w, h);
}

void dos_vga_shade_rect(int x, int y, int w, int h, uint8_t target_color, int mix_pct) {
  int r, c;
  uint32_t tc = dos_vga_argb[target_color];
  int tr = (int)((tc >> 16) & 0xFFu);
  int tg = (int)((tc >> 8) & 0xFFu);
  int tb = (int)(tc & 0xFFu);
  uint8_t lut[256];
  int i;
  if (mix_pct <= 0) return;
  if (mix_pct >= 100) {
    dos_vga_fill_rect(x, y, w, h, target_color);
    return;
  }
  for (i = 0; i < 256; ++i) {
    uint32_t sc = dos_vga_argb[i];
    int sr = (int)((sc >> 16) & 0xFFu);
    int sg = (int)((sc >> 8) & 0xFFu);
    int sb = (int)(sc & 0xFFu);
    int nr = (sr * (100 - mix_pct) + tr * mix_pct) / 100;
    int ng = (sg * (100 - mix_pct) + tg * mix_pct) / 100;
    int nb = (sb * (100 - mix_pct) + tb * mix_pct) / 100;
    int best = i, best_d = 1 << 30, j;
    for (j = 0; j < 256; ++j) {
      uint32_t pc = dos_vga_argb[j];
      int dr = (int)((pc >> 16) & 0xFFu) - nr;
      int dg = (int)((pc >> 8) & 0xFFu) - ng;
      int db = (int)(pc & 0xFFu) - nb;
      int d = dr * dr + dg * dg + db * db;
      if (d < best_d) { best_d = d; best = j; }
    }
    lut[i] = (uint8_t)best;
  }
  for (r = 0; r < h; ++r) {
    int py = y + r;
    if (py < 0 || py >= DOS_VGA_H) continue;
    for (c = 0; c < w; ++c) {
      int px = x + c;
      if (px < 0 || px >= DOS_VGA_W) continue;
      dos_vga_ram[py * DOS_VGA_W + px] = lut[dos_vga_ram[py * DOS_VGA_W + px]];
    }
  }
}

/* ── MicroProse *.FF 2bpp Proportional Bitmap Font ── */
int dos_font_load(const char *data_dir, const char *filename, DosFont *out) {
  DosMadsPack pack;
  int i;

  memset(out, 0, sizeof(*out));
  if (dos_madspack_load(data_dir, filename, &pack) != 0) return -1;
  if (pack.section_count < 1 || pack.section_sizes[0] < 386) {
    dos_madspack_free(&pack);
    return -1;
  }

  out->data = pack.sections[0];
  out->data_size = pack.section_sizes[0];
  pack.sections[0] = NULL;
  pack.section_sizes[0] = 0;
  dos_madspack_free(&pack);

  out->height = out->data[0];
  out->max_width = out->data[1];
  memcpy(out->widths, out->data + 2, 128);
  for (i = 0; i < 128; ++i) {
    out->offsets[i] = rd_u16(out->data + 130 + i * 2);
  }
  out->loaded = 1;
  return 0;
}

void dos_font_free(DosFont *font) {
  if (!font) return;
  free(font->data);
  memset(font, 0, sizeof(*font));
}

int dos_font_measure(const DosFont *font, const char *text) {
  int total = 0;
  if (!text) return 0;
  if (!font || !font->loaded) return (int)strlen(text) * 6;
  while (*text) {
    unsigned char ch = (unsigned char)*text++;
    if (ch > 0 && ch <= 128) total += (int)font->widths[ch - 1];
  }
  return total;
}

void dos_font_draw(const DosFont *font, int x, int y, const char *text,
                   uint8_t fg, uint8_t shadow, uint8_t hi) {
  int cx = x;
  if (!text) return;
  if (!font || !font->loaded) {
    dos_draw_text_5x7(x, y, text, fg, (int)shadow);
    return;
  }
  while (*text) {
    unsigned char ch = (unsigned char)*text++;
    int w, stride, r, c;
    uint16_t off;
    if (ch == 0 || ch > 128) continue;
    w = (int)font->widths[ch - 1];
    off = font->offsets[ch - 1];
    if (w == 0) continue;
    if (ch == ' ' || off == 0 || off >= font->data_size) {
      cx += w;
      continue;
    }
    /* 2 bits per pixel, MSB-first, 1 byte per 4 pixels */
    stride = (w * 2 + 7) / 8;
    if ((size_t)off + (size_t)font->height * (size_t)stride > font->data_size) {
      cx += w;
      continue;
    }
    for (r = 0; r < (int)font->height; ++r) {
      const uint8_t *row_ptr = font->data + off + r * stride;
      int py = y + r;
      if (py < 0 || py >= DOS_VGA_H) continue;
      for (c = 0; c < w; ++c) {
        int bit_idx = c * 2;
        uint8_t byte_val = row_ptr[bit_idx >> 3];
        uint8_t shift = (uint8_t)(6 - (bit_idx & 7));
        uint8_t px_val = (uint8_t)((byte_val >> shift) & 3u);
        int px = cx + c;
        if (px_val != 0 && px >= 0 && px < DOS_VGA_W) {
          uint8_t col = (px_val == 1u) ? fg : ((px_val == 2u) ? shadow : hi);
          dos_vga_ram[py * DOS_VGA_W + px] = col;
        }
      }
    }
    cx += w;
  }
}

void dos_font_draw_outlined(const DosFont *font, int x, int y, const char *text,
                            uint8_t fg, uint8_t outline) {
  if (!text) return;
  dos_font_draw(font, x - 1, y,     text, outline, outline, outline);
  dos_font_draw(font, x + 1, y,     text, outline, outline, outline);
  dos_font_draw(font, x,     y - 1, text, outline, outline, outline);
  dos_font_draw(font, x,     y + 1, text, outline, outline, outline);
  dos_font_draw(font, x,     y,     text, fg,      fg,      fg);
}

/* ── Compact Built-in 5x7 Fallback Font (used when no .FF data files are loaded) ── */
static const uint8_t g_font5x7[96][5] = {
  {0x00,0x00,0x00,0x00,0x00}, /*   */ {0x00,0x00,0x5F,0x00,0x00}, /* ! */
  {0x00,0x07,0x00,0x07,0x00}, /* " */ {0x14,0x7F,0x14,0x7F,0x14}, /* # */
  {0x24,0x2A,0x7F,0x2A,0x12}, /* $ */ {0x23,0x13,0x08,0x64,0x62}, /* % */
  {0x36,0x49,0x55,0x22,0x50}, /* & */ {0x00,0x05,0x03,0x00,0x00}, /* ' */
  {0x00,0x1C,0x22,0x41,0x00}, /* ( */ {0x00,0x41,0x22,0x1C,0x00}, /* ) */
  {0x14,0x08,0x3E,0x08,0x14}, /* * */ {0x08,0x08,0x3E,0x08,0x08}, /* + */
  {0x00,0x50,0x30,0x00,0x00}, /* , */ {0x08,0x08,0x08,0x08,0x08}, /* - */
  {0x00,0x60,0x60,0x00,0x00}, /* . */ {0x20,0x10,0x08,0x04,0x02}, /* / */
  {0x3E,0x51,0x49,0x45,0x3E}, /* 0 */ {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
  {0x42,0x61,0x51,0x49,0x46}, /* 2 */ {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
  {0x18,0x14,0x12,0x7F,0x10}, /* 4 */ {0x27,0x45,0x45,0x45,0x39}, /* 5 */
  {0x3C,0x4A,0x49,0x49,0x30}, /* 6 */ {0x01,0x71,0x09,0x05,0x03}, /* 7 */
  {0x36,0x49,0x49,0x49,0x36}, /* 8 */ {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
  {0x00,0x36,0x36,0x00,0x00}, /* : */ {0x00,0x56,0x36,0x00,0x00}, /* ; */
  {0x08,0x14,0x22,0x41,0x00}, /* < */ {0x14,0x14,0x14,0x14,0x14}, /* = */
  {0x00,0x41,0x22,0x14,0x08}, /* > */ {0x02,0x01,0x51,0x09,0x06}, /* ? */
  {0x32,0x49,0x79,0x41,0x3E}, /* @ */ {0x7E,0x11,0x11,0x11,0x7E}, /* A */
  {0x7F,0x49,0x49,0x49,0x36}, /* B */ {0x3E,0x41,0x41,0x41,0x22}, /* C */
  {0x7F,0x41,0x41,0x22,0x1C}, /* D */ {0x7F,0x49,0x49,0x49,0x41}, /* E */
  {0x7F,0x09,0x09,0x09,0x01}, /* F */ {0x3E,0x41,0x49,0x49,0x7A}, /* G */
  {0x7F,0x08,0x08,0x08,0x7F}, /* H */ {0x00,0x41,0x7F,0x41,0x00}, /* I */
  {0x20,0x40,0x41,0x3F,0x01}, /* J */ {0x7F,0x08,0x14,0x22,0x41}, /* K */
  {0x7F,0x40,0x40,0x40,0x40}, /* L */ {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
  {0x7F,0x04,0x08,0x10,0x7F}, /* N */ {0x3E,0x41,0x41,0x41,0x3E}, /* O */
  {0x7F,0x09,0x09,0x09,0x06}, /* P */ {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
  {0x7F,0x09,0x19,0x29,0x46}, /* R */ {0x46,0x49,0x49,0x49,0x31}, /* S */
  {0x01,0x01,0x7F,0x01,0x01}, /* T */ {0x3F,0x40,0x40,0x40,0x3F}, /* U */
  {0x1F,0x20,0x40,0x20,0x1F}, /* V */ {0x3F,0x40,0x38,0x40,0x3F}, /* W */
  {0x63,0x14,0x08,0x14,0x63}, /* X */ {0x07,0x08,0x70,0x08,0x07}, /* Y */
  {0x61,0x51,0x49,0x45,0x43}, /* Z */ {0x00,0x7F,0x41,0x41,0x00}, /* [ */
  {0x02,0x04,0x08,0x10,0x20}, /* \ */ {0x00,0x41,0x41,0x7F,0x00}, /* ] */
  {0x04,0x02,0x01,0x02,0x04}, /* ^ */ {0x40,0x40,0x40,0x40,0x40}, /* _ */
  {0x00,0x01,0x02,0x04,0x00}, /* ` */ {0x20,0x54,0x54,0x54,0x78}, /* a */
  {0x7F,0x48,0x44,0x44,0x38}, /* b */ {0x38,0x44,0x44,0x44,0x20}, /* c */
  {0x38,0x44,0x44,0x48,0x7F}, /* d */ {0x38,0x54,0x54,0x54,0x18}, /* e */
  {0x08,0x7E,0x09,0x01,0x02}, /* f */ {0x0C,0x52,0x52,0x52,0x3E}, /* g */
  {0x7F,0x08,0x04,0x04,0x78}, /* h */ {0x00,0x44,0x7D,0x40,0x00}, /* i */
  {0x20,0x40,0x44,0x3D,0x00}, /* j */ {0x7F,0x10,0x28,0x44,0x00}, /* k */
  {0x00,0x41,0x7F,0x40,0x00}, /* l */ {0x7C,0x04,0x18,0x04,0x78}, /* m */
  {0x7C,0x08,0x04,0x04,0x78}, /* n */ {0x38,0x44,0x44,0x44,0x38}, /* o */
  {0x7C,0x14,0x14,0x14,0x08}, /* p */ {0x08,0x14,0x14,0x18,0x7C}, /* q */
  {0x7C,0x08,0x04,0x04,0x08}, /* r */ {0x48,0x54,0x54,0x54,0x20}, /* s */
  {0x04,0x3F,0x44,0x40,0x20}, /* t */ {0x3C,0x40,0x40,0x20,0x7C}, /* u */
  {0x1C,0x20,0x40,0x20,0x1C}, /* v */ {0x3C,0x40,0x30,0x40,0x3C}, /* w */
  {0x44,0x28,0x10,0x28,0x44}, /* x */ {0x0C,0x50,0x50,0x50,0x3C}, /* y */
  {0x44,0x64,0x54,0x4C,0x44}, /* z */ {0x00,0x08,0x36,0x41,0x00}, /* { */
  {0x00,0x00,0x7F,0x00,0x00}, /* | */ {0x00,0x41,0x36,0x08,0x00}, /* } */
  {0x10,0x08,0x08,0x10,0x08}, /* ~ */ {0x00,0x00,0x00,0x00,0x00}
};

void dos_draw_text_5x7(int x, int y, const char *text, uint8_t fg, int shadow_color) {
  int cx = x;
  if (!text) return;
  while (*text) {
    unsigned char ch = (unsigned char)*text++;
    int col, row;
    if (ch < 32 || ch > 127) ch = '?';
    for (col = 0; col < 5; ++col) {
      uint8_t bits = g_font5x7[ch - 32][col];
      for (row = 0; row < 7; ++row) {
        if (bits & (1u << row)) {
          if (shadow_color >= 0) {
            dos_vga_put_pixel(cx + col + 1, y + row + 1, (uint8_t)shadow_color);
          }
          dos_vga_put_pixel(cx + col, y + row, fg);
        }
      }
    }
    cx += 6;
  }
}
