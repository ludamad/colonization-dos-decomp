/* Minimal DOS Hardware Virtualization on SDL2:
 *   - VGA Mode 13h 320x200 8-bit paletted framebuffer (0xA000:0000)
 *   - 256-entry 6-bit VGA DAC palette (ports 0x3C8/0x3C9)
 *   - INT 16h keyboard queue & INT 33h mouse state mapped to 320x200 VGA space
 *   - BIOS 18.2 Hz timer tick counter (0x0040:006C)
 */
#include "dos_sdl.h"

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
static uint32_t g_last_em_yield_ms = 0;
#endif
#include <ctype.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>

uint8_t  dos_vga_ram[DOS_VGA_SIZE];
uint8_t  dos_vga_dac[256 * 3];
uint32_t dos_vga_argb[256];

static uint32_t g_vga_rgb_buf[DOS_VGA_SIZE];
static SDL_Window   *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture  *g_texture = NULL;
static int g_headless = 0;
static int g_scale = 3;
static int g_fullscreen = 0;
static uint32_t g_start_ticks = 0;

#define KEY_QUEUE_CAP 64
static DosKeyEvent g_key_queue[KEY_QUEUE_CAP];
static int g_key_head = 0;
static int g_key_tail = 0;

static DosMouseState g_mouse = { 160, 100, 0, 0, 0, 0 };
static int g_vga_dac_dirty = 1;

int dos_vga_is_dac_dirty(void) { return g_vga_dac_dirty; }
void dos_vga_clear_dac_dirty(void) { g_vga_dac_dirty = 0; }

void dos_sdl_set_mouse_pos(int x, int y) {
  if (x < 0) x = 0;
  if (x >= DOS_VGA_W) x = DOS_VGA_W - 1;
  if (y < 0) y = 0;
  if (y >= DOS_VGA_H) y = DOS_VGA_H - 1;
  g_mouse.x = x;
  g_mouse.y = y;
}

static void push_key(int key, uint16_t mods) {
  int next = (g_key_tail + 1) % KEY_QUEUE_CAP;
  if (next == g_key_head) return;
  g_key_queue[g_key_tail].key = key;
  g_key_queue[g_key_tail].mods = mods;
  g_key_tail = next;
}

static uint16_t translate_mods(SDL_Keymod m) {
  uint16_t out = 0;
  if (m & KMOD_SHIFT) out |= 1u;
  if (m & KMOD_CTRL)  out |= 2u;
  if (m & KMOD_ALT)   out |= 4u;
  return out;
}

void dos_vga_set_dac_rgb6(int index, uint8_t r6, uint8_t g6, uint8_t b6) {
  uint8_t r8, g8, b8;
  if (index < 0 || index >= 256) return;
  r6 &= 0x3Fu;
  g6 &= 0x3Fu;
  b6 &= 0x3Fu;
  dos_vga_dac[index * 3 + 0] = r6;
  dos_vga_dac[index * 3 + 1] = g6;
  dos_vga_dac[index * 3 + 2] = b6;
  r8 = (uint8_t)((r6 << 2) | (r6 >> 4));
  g8 = (uint8_t)((g6 << 2) | (g6 >> 4));
  b8 = (uint8_t)((b6 << 2) | (b6 >> 4));
  dos_vga_argb[index] = 0xFF000000u | ((uint32_t)r8 << 16) | ((uint32_t)g8 << 8) | (uint32_t)b8;
  g_vga_dac_dirty = 1;
}

void dos_vga_load_dac_768(const uint8_t *rgb6_768) {
  int i;
  if (!rgb6_768) return;
  for (i = 0; i < 256; ++i) {
    dos_vga_set_dac_rgb6(i, rgb6_768[i * 3 + 0], rgb6_768[i * 3 + 1], rgb6_768[i * 3 + 2]);
  }
}

void dos_vga_init_fallback_palette(void) {
  /* Standard VGA Mode 13h default palette + rich earth/ocean/UI ramp */
  static const uint8_t ega16[16][3] = {
    { 0, 0, 0}, { 0, 0,42}, { 0,42, 0}, { 0,42,42},
    {42, 0, 0}, {42, 0,42}, {42,21, 0}, {42,42,42},
    {21,21,21}, {21,21,63}, {21,63,21}, {21,63,63},
    {63,21,21}, {63,21,63}, {63,63,21}, {63,63,63}
  };
  int i;
  for (i = 0; i < 16; ++i) {
    dos_vga_set_dac_rgb6(i, ega16[i][0], ega16[i][1], ega16[i][2]);
  }
  /* 16..31 grayscale ramp */
  for (i = 0; i < 16; ++i) {
    uint8_t v = (uint8_t)(i * 4 + (i ? 3 : 0));
    dos_vga_set_dac_rgb6(16 + i, v, v, v);
  }
  /* 32..255 procedural 6x6x6 + warm colonial tones */
  for (i = 32; i < 256; ++i) {
    int idx = i - 32;
    uint8_t r = (uint8_t)(((idx / 36) % 6) * 12);
    uint8_t g = (uint8_t)(((idx / 6) % 6) * 12);
    uint8_t b = (uint8_t)((idx % 6) * 12);
    dos_vga_set_dac_rgb6(i, r, g, b);
  }
  /* Named colonial terrain/UI accents in high slots */
  dos_vga_set_dac_rgb6(240, 12, 24, 46); /* ocean */
  dos_vga_set_dac_rgb6(241,  6, 14, 34); /* high seas */
  dos_vga_set_dac_rgb6(242, 26, 42, 18); /* grassland */
  dos_vga_set_dac_rgb6(243, 38, 42, 16); /* plains */
  dos_vga_set_dac_rgb6(244, 46, 44, 22); /* prairie */
  dos_vga_set_dac_rgb6(245, 52, 46, 26); /* desert */
  dos_vga_set_dac_rgb6(246, 14, 30, 12); /* forest */
  dos_vga_set_dac_rgb6(247, 36, 30, 22); /* hills/mountains */
  dos_vga_set_dac_rgb6(248, 56, 58, 60); /* arctic */
  dos_vga_set_dac_rgb6(249, 28, 18,  8); /* wood panel dark */
  dos_vga_set_dac_rgb6(250, 42, 28, 14); /* wood panel mid */
  dos_vga_set_dac_rgb6(251, 56, 48, 32); /* parchment */
  dos_vga_set_dac_rgb6(252, 58, 12, 12); /* England red */
  dos_vga_set_dac_rgb6(253, 18, 34, 58); /* France blue */
  dos_vga_set_dac_rgb6(254, 60, 52, 10); /* Spain gold */
  dos_vga_set_dac_rgb6(255, 60, 34,  8); /* Dutch orange */
}

int dos_sdl_init(const DosSdlConfig *cfg) {
  int scale = (cfg && cfg->scale > 0 && cfg->scale <= 5) ? cfg->scale : 3;
  const char *title = (cfg && cfg->title) ? cfg->title : "Sid Meier's Colonization (DOS-on-SDL2)";
  g_headless = (cfg && cfg->headless) ? 1 : 0;
  g_scale = scale;
  g_fullscreen = (cfg && cfg->fullscreen) ? 1 : 0;

  memset(dos_vga_ram, 0, sizeof(dos_vga_ram));
  dos_vga_init_fallback_palette();

  if (g_headless) {
    g_start_ticks = 0;
    return 0;
  }

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
    fprintf(stderr, "dos_sdl: SDL_Init failed: %s\n", SDL_GetError());
    return -1;
  }
  g_start_ticks = SDL_GetTicks();

  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); /* Crisp nearest-neighbor VGA pixels */
  g_window = SDL_CreateWindow(
      title,
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      DOS_VGA_W * g_scale, DOS_VGA_H * g_scale,
#ifdef __EMSCRIPTEN__
      0
#else
      SDL_WINDOW_RESIZABLE | (g_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)
#endif
  );
  if (!g_window) {
    fprintf(stderr, "dos_sdl: SDL_CreateWindow failed: %s\n", SDL_GetError());
    SDL_Quit();
    return -1;
  }

  /* Avoid SDL_RENDERER_PRESENTVSYNC blocking simulation timer/blit loops for 16.7ms
   * per present; dos_hal_present_vga() throttles presentation cleanly to ~60 Hz. */
  g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED);
  if (!g_renderer) {
    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
  }
  if (!g_renderer) {
    fprintf(stderr, "dos_sdl: SDL_CreateRenderer failed: %s\n", SDL_GetError());
    SDL_DestroyWindow(g_window);
    g_window = NULL;
    SDL_Quit();
    return -1;
  }

#ifdef __EMSCRIPTEN__
  if (g_scale != 1) {
    SDL_RenderSetLogicalSize(g_renderer, DOS_VGA_W, DOS_VGA_H);
  }
#else
  SDL_RenderSetLogicalSize(g_renderer, DOS_VGA_W, DOS_VGA_H);
#endif
  g_texture = SDL_CreateTexture(
      g_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, DOS_VGA_W, DOS_VGA_H);
  if (!g_texture) {
    fprintf(stderr, "dos_sdl: SDL_CreateTexture failed: %s\n", SDL_GetError());
    SDL_DestroyRenderer(g_renderer);
    SDL_DestroyWindow(g_window);
    g_renderer = NULL;
    g_window = NULL;
    SDL_Quit();
    return -1;
  }

  SDL_ShowCursor(SDL_DISABLE);
  return 0;
}

void dos_sdl_shutdown(void) {
  if (g_texture)  { SDL_DestroyTexture(g_texture);   g_texture = NULL; }
  if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = NULL; }
  if (g_window)   { SDL_DestroyWindow(g_window);     g_window = NULL; }
  if (!g_headless) {
    SDL_Quit();
  }
}

void dos_sdl_set_scale(int scale) {
  if (g_headless || !g_window) return;
  if (scale < 1) scale = 1;
  if (scale > 5) scale = 5;
  g_scale = scale;
  if (!g_fullscreen) {
    SDL_SetWindowSize(g_window, DOS_VGA_W * g_scale, DOS_VGA_H * g_scale);
  }
}

void dos_sdl_toggle_fullscreen(void) {
  if (g_headless || !g_window) return;
  g_fullscreen = !g_fullscreen;
  SDL_SetWindowFullscreen(g_window, g_fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

void dos_sdl_set_title(const char *title) {
  if (g_headless || !g_window || !title) return;
  SDL_SetWindowTitle(g_window, title);
}

static void map_window_to_vga(int wx, int wy, int *vx, int *vy) {
  if (!g_renderer) {
    *vx = wx;
    *vy = wy;
    return;
  }
  /* SDL_RenderSetLogicalSize already maps mouse event coordinates into 0..319 x 0..199! */
  if (wx < 0) wx = 0;
  if (wx >= DOS_VGA_W) wx = DOS_VGA_W - 1;
  if (wy < 0) wy = 0;
  if (wy >= DOS_VGA_H) wy = DOS_VGA_H - 1;
  *vx = wx;
  *vy = wy;
}

int dos_sdl_poll_events(void) {
  SDL_Event ev;
  if (g_headless) return 1;
#ifdef __EMSCRIPTEN__
  {
    uint32_t now = SDL_GetTicks();
    if (now - g_last_em_yield_ms >= 8u) {
      emscripten_sleep(1);
      g_last_em_yield_ms = SDL_GetTicks();
    }
  }
#endif

  while (SDL_PollEvent(&ev)) {
    if (ev.type == SDL_QUIT) {
      return 0;
    } else if (ev.type == SDL_KEYDOWN) {
      SDL_Keycode sym = ev.key.keysym.sym;
      uint16_t mods = translate_mods(ev.key.keysym.mod);
      if (sym == SDLK_F11) {
        dos_sdl_toggle_fullscreen();
      } else if (sym == SDLK_F12)                        push_key(DOS_KEY_F12, mods);
      else if (sym == SDLK_UP || sym == SDLK_KP_8)       push_key(DOS_KEY_UP, mods);
      else if (sym == SDLK_DOWN || sym == SDLK_KP_2)    push_key(DOS_KEY_DOWN, mods);
      else if (sym == SDLK_LEFT || sym == SDLK_KP_4)    push_key(DOS_KEY_LEFT, mods);
      else if (sym == SDLK_RIGHT || sym == SDLK_KP_6)   push_key(DOS_KEY_RIGHT, mods);
      else if (sym == SDLK_HOME || sym == SDLK_KP_7)    push_key(DOS_KEY_HOME, mods);
      else if (sym == SDLK_END || sym == SDLK_KP_1)     push_key(DOS_KEY_END, mods);
      else if (sym == SDLK_PAGEUP || sym == SDLK_KP_9)  push_key(DOS_KEY_PGUP, mods);
      else if (sym == SDLK_PAGEDOWN || sym == SDLK_KP_3)push_key(DOS_KEY_PGDN, mods);
      else if (sym == SDLK_F1)                          push_key(DOS_KEY_F1, mods);
      else if (sym == SDLK_F2)                          push_key(DOS_KEY_F2, mods);
      else if (sym == SDLK_F3)                          push_key(DOS_KEY_F3, mods);
      else if (sym == SDLK_F4)                          push_key(DOS_KEY_F4, mods);
      else if (sym == SDLK_F5)                          push_key(DOS_KEY_F5, mods);
      else if (sym == SDLK_F6)                          push_key(DOS_KEY_F6, mods);
      else if (sym == SDLK_F7)                          push_key(DOS_KEY_F7, mods);
      else if (sym == SDLK_F8)                          push_key(DOS_KEY_F8, mods);
      else if (sym == SDLK_F9)                          push_key(DOS_KEY_F9, mods);
      else if (sym == SDLK_F10)                         push_key(DOS_KEY_F10, mods);
      else if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER) push_key('\r', mods);
      else if (sym == SDLK_ESCAPE)                      push_key(27, mods);
      else if (sym == SDLK_TAB)                         push_key('\t', mods);
      else if (sym == SDLK_BACKSPACE)                   push_key('\b', mods);
      else if (sym == SDLK_DELETE)                      push_key(DOS_KEY_DELETE, mods);
      else if (sym == SDLK_KP_PLUS)                     push_key('+', mods);
      else if (sym == SDLK_KP_MINUS)                    push_key('-', mods);
      else if (sym == SDLK_KP_0)                        push_key('0', mods);
      else if (sym == SDLK_KP_5)                        push_key('5', mods);
      else if (sym >= 32 && sym < 127) {
        int ch = (int)sym;
        int shift = (mods & 1u) ? 1 : 0;
        int caps = (ev.key.keysym.mod & KMOD_CAPS) ? 1 : 0;
        if (ch >= 'a' && ch <= 'z') {
          if (shift ^ caps) ch = toupper(ch);
        } else if (shift) {
          static const char *s_un = "`1234567890-=[]\\;',./";
          static const char *s_sh = "~!@#$%^&*()_+{}|:\"<>?";
          const char *p = strchr(s_un, ch);
          if (p) ch = (unsigned char)s_sh[p - s_un];
        }
        push_key(ch, mods);
      }
    } else if (ev.type == SDL_MOUSEMOTION) {
      map_window_to_vga(ev.motion.x, ev.motion.y, &g_mouse.x, &g_mouse.y);
    } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
      int vx, vy;
      map_window_to_vga(ev.button.x, ev.button.y, &vx, &vy);
      g_mouse.x = vx;
      g_mouse.y = vy;
      if (ev.button.button == SDL_BUTTON_LEFT) {
        g_mouse.buttons |= 1u;
        g_mouse.clicked |= 1u;
        g_mouse.click_x = vx;
        g_mouse.click_y = vy;
      } else if (ev.button.button == SDL_BUTTON_RIGHT) {
        g_mouse.buttons |= 2u;
        g_mouse.clicked |= 2u;
        g_mouse.click_x = vx;
        g_mouse.click_y = vy;
      }
    } else if (ev.type == SDL_MOUSEBUTTONUP) {
      map_window_to_vga(ev.button.x, ev.button.y, &g_mouse.x, &g_mouse.y);
      if (ev.button.button == SDL_BUTTON_LEFT)  g_mouse.buttons &= (uint8_t)~1u;
      if (ev.button.button == SDL_BUTTON_RIGHT) g_mouse.buttons &= (uint8_t)~2u;
    }
  }
  return 1;
}

int dos_sdl_pop_key(DosKeyEvent *out) {
  if (g_key_head == g_key_tail) return 0;
  if (out) *out = g_key_queue[g_key_head];
  g_key_head = (g_key_head + 1) % KEY_QUEUE_CAP;
  return 1;
}

void dos_sdl_get_mouse(DosMouseState *out) {
  if (out) *out = g_mouse;
  g_mouse.clicked = 0;
}

void dos_sdl_peek_mouse(DosMouseState *out) {
  if (out) *out = g_mouse;
}

uint32_t dos_sdl_ms(void) {
  if (g_headless) return g_start_ticks;
  return SDL_GetTicks() - g_start_ticks;
}

uint32_t dos_sdl_bios_ticks(void) {
  /* Authentic 18.2065 Hz PIT channel 0 tick counter (1193182 / 65536) */
  return (uint32_t)(((uint64_t)dos_sdl_ms() * 182065ULL) / 10000000ULL);
}

void dos_sdl_delay(uint32_t ms) {
  if (g_headless) {
    g_start_ticks += ms;
    return;
  }
#ifdef __EMSCRIPTEN__
  emscripten_sleep(ms > 0 ? ms : 1);
  g_last_em_yield_ms = SDL_GetTicks();
#else
  SDL_Delay(ms);
#endif
}

void dos_vga_clear(uint8_t color) {
  memset(dos_vga_ram, color, DOS_VGA_SIZE);
}

void dos_vga_put_pixel(int x, int y, uint8_t color) {
  if ((unsigned)x >= DOS_VGA_W || (unsigned)y >= DOS_VGA_H) return;
  dos_vga_ram[y * DOS_VGA_W + x] = color;
}

void dos_vga_fill_rect(int x, int y, int w, int h, uint8_t color) {
  int x0 = x < 0 ? 0 : x;
  int y0 = y < 0 ? 0 : y;
  int x1 = x + w > DOS_VGA_W ? DOS_VGA_W : x + w;
  int y1 = y + h > DOS_VGA_H ? DOS_VGA_H : y + h;
  int row;
  if (x1 <= x0 || y1 <= y0) return;
  for (row = y0; row < y1; ++row) {
    memset(dos_vga_ram + row * DOS_VGA_W + x0, color, (size_t)(x1 - x0));
  }
}

void dos_vga_draw_hline(int x, int y, int w, uint8_t color) {
  dos_vga_fill_rect(x, y, w, 1, color);
}

void dos_vga_draw_vline(int x, int y, int h, uint8_t color) {
  dos_vga_fill_rect(x, y, 1, h, color);
}

void dos_vga_draw_rect(int x, int y, int w, int h, uint8_t color) {
  if (w <= 0 || h <= 0) return;
  dos_vga_draw_hline(x, y, w, color);
  dos_vga_draw_hline(x, y + h - 1, w, color);
  dos_vga_draw_vline(x, y, h, color);
  dos_vga_draw_vline(x + w - 1, y, h, color);
}

void dos_vga_present(void) {
  int i;
  if (g_headless || !g_renderer || !g_texture) return;
  for (i = 0; i < DOS_VGA_SIZE; ++i) {
    g_vga_rgb_buf[i] = dos_vga_argb[dos_vga_ram[i]];
  }
  SDL_UpdateTexture(g_texture, NULL, g_vga_rgb_buf, DOS_VGA_W * (int)sizeof(uint32_t));
  SDL_RenderClear(g_renderer);
  SDL_RenderCopy(g_renderer, g_texture, NULL, NULL);
  SDL_RenderPresent(g_renderer);
}

int dos_vga_save_ppm(const char *path) {
  FILE *f = fopen(path, "wb");
  int i;
  if (!f) return -1;
  fprintf(f, "P6\n%d %d\n255\n", DOS_VGA_W, DOS_VGA_H);
  for (i = 0; i < DOS_VGA_SIZE; ++i) {
    uint32_t c = dos_vga_argb[dos_vga_ram[i]];
    uint8_t rgb[3];
    rgb[0] = (uint8_t)((c >> 16) & 0xFFu);
    rgb[1] = (uint8_t)((c >> 8) & 0xFFu);
    rgb[2] = (uint8_t)(c & 0xFFu);
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  return 0;
}

/* ── Case-Insensitive DOS File Resolution ── */
static int ci_eq(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

FILE *dos_fopen_ci(const char *data_dir, const char *filename, const char *mode) {
  char path[1024];
  FILE *f;
  DIR *dir;
  struct dirent *ent;

  if (!data_dir || !data_dir[0] || !filename || !filename[0]) return NULL;

  snprintf(path, sizeof(path), "%s/%s", data_dir, filename);
  f = fopen(path, mode);
  if (f) return f;

  dir = opendir(data_dir);
  if (!dir) return NULL;
  while ((ent = readdir(dir)) != NULL) {
    if (ci_eq(ent->d_name, filename)) {
      snprintf(path, sizeof(path), "%s/%s", data_dir, ent->d_name);
      closedir(dir);
      return fopen(path, mode);
    }
  }
  closedir(dir);
  return NULL;
}

uint8_t *dos_read_file_ci(const char *data_dir, const char *filename, size_t *out_size) {
  FILE *f = dos_fopen_ci(data_dir, filename, "rb");
  long sz;
  uint8_t *buf;
  if (out_size) *out_size = 0;
  if (!f) return NULL;
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
  sz = ftell(f);
  if (sz <= 0 || sz > 16 * 1024 * 1024) { fclose(f); return NULL; }
  rewind(f);
  buf = (uint8_t *)malloc((size_t)sz);
  if (!buf) { fclose(f); return NULL; }
  if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
    free(buf);
    fclose(f);
    return NULL;
  }
  fclose(f);
  if (out_size) *out_size = (size_t)sz;
  return buf;
}
