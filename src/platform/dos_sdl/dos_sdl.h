/* Minimal DOS-on-SDL2 Hardware, Asset, and Audio Recreation for Sid Meier's Colonization.
 *
 * Recreates the exact DOS hardware surface the 1994 executable touches:
 *   - VGA Mode 13h: 320x200 8-bit indexed framebuffer (0xA000:0000) + 256-entry 6-bit DAC (0x3C8/0x3C9)
 *   - BIOS 18.2 Hz tick counter (0x0040:006C), INT 16h keyboard queue, INT 33h mouse state
 *   - Case-insensitive DOS file open against a user-supplied Colonization data directory
 *   - MicroProse MADSPACK 2.0 + FAB LZ77 asset loader (VICEROY.PAL, *.SS, *.PIK, *.FF)
 *   - GSOUND.COL 32-track music bytecode sequencer + polyphonic GM synth + COLDIG.BIN PCM SFX mixer
 *
 * Zero copyrighted game data is embedded; all assets are loaded dynamically from --data-dir,
 * with a clean procedural fallback when running without original data files.
 */
#ifndef DOS_SDL_H
#define DOS_SDL_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define DOS_VGA_W 320
#define DOS_VGA_H 200
#define DOS_VGA_SIZE (DOS_VGA_W * DOS_VGA_H)

/* ── VGA Mode 13h Framebuffer & DAC (0xA000:0000, ports 0x3C8/0x3C9/0x3DA) ── */
extern uint8_t  dos_vga_ram[DOS_VGA_SIZE];
extern uint8_t  dos_vga_dac[256 * 3];   /* 6-bit VGA DAC values (0..63 per channel) */
extern uint32_t dos_vga_argb[256];      /* Pre-expanded 0xAARRGGBB lookup table */

/* ── Keyboard & Mouse Input (INT 16h + INT 33h) ── */
typedef enum {
  DOS_KEY_NONE = 0,
  DOS_KEY_UP = 256,
  DOS_KEY_DOWN,
  DOS_KEY_LEFT,
  DOS_KEY_RIGHT,
  DOS_KEY_HOME,
  DOS_KEY_END,
  DOS_KEY_PGUP,
  DOS_KEY_PGDN,
  DOS_KEY_F1,
  DOS_KEY_F2,
  DOS_KEY_F3,
  DOS_KEY_F4,
  DOS_KEY_F5,
  DOS_KEY_F6,
  DOS_KEY_F7,
  DOS_KEY_F8,
  DOS_KEY_F9,
  DOS_KEY_F10,
  DOS_KEY_F11,
  DOS_KEY_F12,
  DOS_KEY_DELETE
} DosSpecialKey;

typedef struct {
  int key;        /* ASCII 1..127 or DosSpecialKey (>= 256) */
  uint16_t mods;  /* bit 0=Shift, bit 1=Ctrl, bit 2=Alt */
} DosKeyEvent;

typedef struct {
  int x;          /* 0..319 in VGA coordinates */
  int y;          /* 0..199 in VGA coordinates */
  uint8_t buttons;/* bit 0=left, bit 1=right */
  uint8_t clicked;/* edge-triggered click since last poll */
  int click_x;
  int click_y;
} DosMouseState;

typedef struct {
  int scale;      /* 1..5 window scale factor (default 3 -> 960x600) */
  int headless;   /* 1 = no SDL window/audio (for automated tests/screenshots) */
  int no_audio;   /* 1 = disable SDL audio device */
  int fullscreen;
  const char *title;
} DosSdlConfig;

/* Hardware lifecycle & I/O */
int  dos_sdl_init(const DosSdlConfig *cfg);
void dos_sdl_shutdown(void);
int  dos_sdl_poll_events(void);            /* returns 0 when user requests quit */
int  dos_sdl_pop_key(DosKeyEvent *out);    /* INT 16h non-blocking dequeue */
void dos_sdl_get_mouse(DosMouseState *out);/* INT 33h query + clears edge clicks */
void dos_sdl_peek_mouse(DosMouseState *out);/* Read-only mouse state (preserves clicked latch) */
void dos_sdl_set_mouse_pos(int x, int y);  /* INT 33h AX=0x0004 warp */
uint32_t dos_sdl_bios_ticks(void);         /* 18.2065 Hz BIOS tick counter */
uint32_t dos_sdl_ms(void);                 /* monotonic milliseconds */
void dos_sdl_delay(uint32_t ms);
void dos_sdl_set_scale(int scale);
void dos_sdl_toggle_fullscreen(void);
void dos_sdl_set_title(const char *title);

/* VGA DAC & framebuffer helpers */
void dos_vga_set_dac_rgb6(int index, uint8_t r6, uint8_t g6, uint8_t b6);
int  dos_vga_is_dac_dirty(void);
void dos_vga_clear_dac_dirty(void);
void dos_vga_load_dac_768(const uint8_t *rgb6_768);
void dos_vga_init_fallback_palette(void);
void dos_vga_clear(uint8_t color);
void dos_vga_put_pixel(int x, int y, uint8_t color);
void dos_vga_fill_rect(int x, int y, int w, int h, uint8_t color);
void dos_vga_draw_rect(int x, int y, int w, int h, uint8_t color);
void dos_vga_draw_hline(int x, int y, int w, uint8_t color);
void dos_vga_draw_vline(int x, int y, int h, uint8_t color);
void dos_vga_present(void);
int  dos_vga_save_ppm(const char *path);

/* ── Case-Insensitive DOS File Access ── */
FILE *dos_fopen_ci(const char *data_dir, const char *filename, const char *mode);
uint8_t *dos_read_file_ci(const char *data_dir, const char *filename, size_t *out_size);

/* ── MADSPACK 2.0 + FAB LZ77 Asset Loader ── */
typedef struct {
  int section_count;
  uint8_t *sections[16];
  size_t section_sizes[16];
} DosMadsPack;

int  dos_fab_decompress(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len);
int  dos_madspack_load(const char *data_dir, const char *filename, DosMadsPack *out);
void dos_madspack_free(DosMadsPack *pack);

/* ── Sprite Sheet (*.SS) ── */
typedef struct {
  uint32_t offset;
  uint32_t size;
  uint16_t src_x;
  uint16_t src_y;
  uint16_t width;
  uint16_t height;
} DosSpriteEntry;

typedef struct {
  int loaded;
  int count;
  DosSpriteEntry *entries;
  uint8_t *pixel_data;
  size_t pixel_data_size;
  uint8_t palette[768];
  int has_palette;
} DosSpriteSheet;

int  dos_ss_load(const char *data_dir, const char *filename, DosSpriteSheet *out);
void dos_ss_free(DosSpriteSheet *ss);
/* Blit 1-based Colonization sprite ID (transparent color 0xFD, clipped to 320x200). */
void dos_ss_blit(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y);
void dos_ss_blit_clipped(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y,
                         int clip_x0, int clip_y0, int clip_x1, int clip_y1);
void dos_ss_blit_masked_zero(const DosSpriteSheet *ss, int sprite_id_1based, int x, int y,
                             int clip_x0, int clip_y0, int clip_x1, int clip_y1);

/* ── PIK Image (*.PIK) ── */
typedef struct {
  int loaded;
  int width;
  int height;
  uint8_t *pixels;
  uint8_t palette[768];
  int has_palette;
} DosPikImage;

int  dos_pik_load(const char *data_dir, const char *filename, DosPikImage *out);
void dos_pik_free(DosPikImage *img);
void dos_pik_blit(const DosPikImage *img, int dst_x, int dst_y);
void dos_pik_blit_sub(const DosPikImage *img, int dst_x, int dst_y,
                      int src_x, int src_y, int w, int h);
void dos_pik_tile_rect(const DosPikImage *img, int dst_x, int dst_y, int w, int h);
void dos_vga_shade_rect(int x, int y, int w, int h, uint8_t target_color, int mix_pct);

/* ── MicroProse 2bpp Bitmap Font (*.FF) + Built-in 5x7 Fallback ── */
typedef struct {
  int loaded;
  uint8_t height;
  uint8_t max_width;
  uint8_t widths[128];
  uint16_t offsets[128];
  uint8_t *data;
  size_t data_size;
} DosFont;

int  dos_font_load(const char *data_dir, const char *filename, DosFont *out);
void dos_font_free(DosFont *font);
int  dos_font_measure(const DosFont *font, const char *text);
void dos_font_draw(const DosFont *font, int x, int y, const char *text,
                   uint8_t fg, uint8_t shadow, uint8_t hi);
void dos_font_draw_outlined(const DosFont *font, int x, int y, const char *text,
                            uint8_t fg, uint8_t outline);
void dos_draw_text_5x7(int x, int y, const char *text, uint8_t fg, int shadow_color);

/* ── Audio & Music Engine (GSOUND.COL 32-track GM synth + COLDIG.BIN PCM SFX) ── */
#define DOS_AUDIO_MAX_TRACKS 32
#define DOS_AUDIO_MAX_SFX    35

int  dos_audio_init(const char *data_dir, int headless);
void dos_audio_shutdown(void);
void dos_audio_play_music(int track_idx);  /* 0..31 (original GSOUND.COL 0x20..0x3F) */
void dos_audio_stop_music(void);
int  dos_audio_is_music_playing(void);     /* 1 if any music voice is active (GSOUND.COL cmd 8) */
void dos_audio_play_sfx(int sfx_idx);      /* 0..34 (raw COLDIG.BIN PCM sample) */
void dos_audio_play_sfx_cmd(uint16_t cmd); /* GSOUND.COL 0x40..0x5C SFX & 0x8020..0x8026 fanfares */
void dos_audio_toggle_mute(void);
int  dos_audio_is_muted(void);
int  dos_audio_current_track(void);
int  dos_audio_track_count(void);
int  dos_audio_sfx_count(void);
const char *dos_audio_track_name(int track_idx);
/* Offline mixer step for headless verification (renders n stereo int16 frames). */
void dos_audio_render_samples(int16_t *stereo_out, int frame_count);

#endif /* DOS_SDL_H */
