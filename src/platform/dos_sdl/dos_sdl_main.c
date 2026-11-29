/* Interactive Sid Meier's Colonization (1994) Native C + Minimal DOS-on-SDL2 Player
 *
 * Links the 16 verified decompiled C game-logic modules + native_engine against our
 * minimal DOS-on-SDL2 virtualization layer (VGA Mode 13h 320x200, 6-bit DAC, INT 16h
 * keyboard, INT 33h mouse, MADSPACK 2.0 / FAB LZ77 SS/PIK/FF assets, GSOUND.COL
 * 32-track music sequencer + COLDIG.BIN PCM sound effects).
 *
 * Usage:
 *   ./out/colonize_sdl [--data-dir /path/to/COLONIZE] [--nation 0..3] [--seed 42]
 *                      [--scale 3] [--auto] [--skip-title]
 *                      [--headless --frames 20 --screenshot out.ppm]
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "dos_sdl.h"
#define rand dos_game_rand
#include "dos_snapshot.h"
#undef rand
#include "native_engine.h"
#include "autoplayer.h"

/* ── External decompiled game-state hooks ── */
extern uint8_t  cargo_price_bytes[4][16];
extern struct Nation Nation[4];

/* ── Loaded Colonization Asset Bundle ── */
typedef struct {
  int has_assets;
  uint8_t main_pal[768];
  int has_main_pal;
  DosSpriteSheet terrain_ss;
  DosSpriteSheet phys_ss;
  DosSpriteSheet icons_ss;
  DosSpriteSheet building_ss;
  DosSpriteSheet cursor_ss;
  DosPikImage opening_pik;
  DosPikImage europe_pik;
  DosPikImage colony_pik;
  DosPikImage woodpanl_pik;
  DosFont font_small;
  DosFont font_tiny;
  DosFont font_np;
} GameAssets;

static GameAssets g_assets;

/* UI Palette indices mapped dynamically to nearest RGB in active VGA DAC */
typedef struct {
  uint8_t black, white, cream, gold, dark_wood, mid_wood, light_wood;
  uint8_t red, blue, green, dark_blue, ocean, land, gray, dark_gray;
  uint8_t nation[4];
} UiColors;

static UiColors g_col;

static uint8_t find_nearest_pal(uint8_t r8, uint8_t g8, uint8_t b8) {
  int best = 0;
  int best_d = 1 << 30;
  int i;
  for (i = 0; i < 256; ++i) {
    uint32_t c = dos_vga_argb[i];
    int dr = (int)((c >> 16) & 0xFFu) - (int)r8;
    int dg = (int)((c >> 8) & 0xFFu) - (int)g8;
    int db = (int)(c & 0xFFu) - (int)b8;
    int d = dr * dr + dg * dg + db * db;
    if (d < best_d) { best_d = d; best = i; }
  }
  return (uint8_t)best;
}

static void refresh_ui_colors(void) {
  g_col.black      = find_nearest_pal(0, 0, 0);
  g_col.white      = find_nearest_pal(248, 248, 240);
  g_col.cream      = find_nearest_pal(228, 210, 166);
  g_col.gold       = find_nearest_pal(240, 200, 56);
  g_col.dark_wood  = find_nearest_pal(74, 46, 22);
  g_col.mid_wood   = find_nearest_pal(118, 76, 38);
  g_col.light_wood = find_nearest_pal(168, 120, 66);
  g_col.red        = find_nearest_pal(210, 44, 44);
  g_col.blue       = find_nearest_pal(48, 96, 208);
  g_col.green      = find_nearest_pal(52, 168, 68);
  g_col.dark_blue  = find_nearest_pal(18, 42, 108);
  g_col.ocean      = find_nearest_pal(32, 76, 148);
  g_col.land       = find_nearest_pal(84, 136, 62);
  g_col.gray       = find_nearest_pal(148, 148, 144);
  g_col.dark_gray  = find_nearest_pal(64, 64, 62);
  g_col.nation[0]  = find_nearest_pal(216, 48, 48);   /* England: Red */
  g_col.nation[1]  = find_nearest_pal(68, 118, 228);  /* France:  Blue */
  g_col.nation[2]  = find_nearest_pal(240, 204, 48);  /* Spain:   Yellow */
  g_col.nation[3]  = find_nearest_pal(238, 128, 36);  /* Dutch:   Orange */
}

static int dir_exists(const char *p) {
  struct stat st;
  return (p && p[0] && stat(p, &st) == 0 && S_ISDIR(st.st_mode));
}

static void load_all_assets(const char *data_dir) {
  size_t pal_sz = 0;
  uint8_t *pal_raw = NULL;

  memset(&g_assets, 0, sizeof(g_assets));
  if (!data_dir || !data_dir[0]) {
    refresh_ui_colors();
    return;
  }

  pal_raw = dos_read_file_ci(data_dir, "VICEROY.PAL", &pal_sz);
  if (pal_raw && pal_sz >= 768) {
    memcpy(g_assets.main_pal, pal_raw, 768);
    g_assets.has_main_pal = 1;
    dos_vga_load_dac_768(g_assets.main_pal);
    g_assets.has_assets = 1;
  }
  free(pal_raw);

  if (dos_ss_load(data_dir, "TERRAIN.SS", &g_assets.terrain_ss) == 0) g_assets.has_assets = 1;
  if (dos_ss_load(data_dir, "PHYS0.SS", &g_assets.phys_ss) == 0) g_assets.has_assets = 1;
  if (dos_ss_load(data_dir, "ICONS.SS", &g_assets.icons_ss) == 0) g_assets.has_assets = 1;
  dos_ss_load(data_dir, "BUILDING.SS", &g_assets.building_ss);
  dos_ss_load(data_dir, "CURSOR.SS", &g_assets.cursor_ss);

  dos_pik_load(data_dir, "OPENING.PIK", &g_assets.opening_pik);
  dos_pik_load(data_dir, "EUROPE.PIK", &g_assets.europe_pik);
  dos_pik_load(data_dir, "COLONY.PIK", &g_assets.colony_pik);
  dos_pik_load(data_dir, "WOODPANL.PIK", &g_assets.woodpanl_pik);

  dos_font_load(data_dir, "FONTSMAL.FF", &g_assets.font_small);
  dos_font_load(data_dir, "FONTTINY.FF", &g_assets.font_tiny);
  dos_font_load(data_dir, "FONT-NP.FF", &g_assets.font_np);

  if (!g_assets.has_main_pal && g_assets.terrain_ss.has_palette) {
    memcpy(g_assets.main_pal, g_assets.terrain_ss.palette, 768);
    g_assets.has_main_pal = 1;
    dos_vga_load_dac_768(g_assets.main_pal);
  }
  refresh_ui_colors();
}

static void free_all_assets(void) {
  dos_ss_free(&g_assets.terrain_ss);
  dos_ss_free(&g_assets.phys_ss);
  dos_ss_free(&g_assets.icons_ss);
  dos_ss_free(&g_assets.building_ss);
  dos_ss_free(&g_assets.cursor_ss);
  dos_pik_free(&g_assets.opening_pik);
  dos_pik_free(&g_assets.europe_pik);
  dos_pik_free(&g_assets.colony_pik);
  dos_pik_free(&g_assets.woodpanl_pik);
  dos_font_free(&g_assets.font_small);
  dos_font_free(&g_assets.font_tiny);
  dos_font_free(&g_assets.font_np);
}

/* ── UI Drawing Helpers ── */
static void draw_bevel_box(int x, int y, int w, int h, uint8_t fill) {
  dos_vga_fill_rect(x, y, w, h, fill);
  dos_vga_draw_hline(x, y, w, g_col.light_wood);
  dos_vga_draw_vline(x, y, h, g_col.light_wood);
  dos_vga_draw_hline(x, y + h - 1, w, g_col.black);
  dos_vga_draw_vline(x + w - 1, y, h, g_col.black);
}

static void draw_text_sm(int x, int y, const char *s, uint8_t fg) {
  if (g_assets.font_small.loaded) {
    dos_font_draw(&g_assets.font_small, x, y, s, fg, g_col.black, g_col.white);
  } else {
    dos_draw_text_5x7(x, y, s, fg, g_col.black);
  }
}

static void draw_text_tiny(int x, int y, const char *s, uint8_t fg) {
  if (g_assets.font_tiny.loaded) {
    dos_font_draw(&g_assets.font_tiny, x, y, s, fg, g_col.black, g_col.white);
  } else {
    dos_draw_text_5x7(x, y, s, fg, -1);
  }
}

static void draw_text_title(int x, int y, const char *s, uint8_t fg) {
  if (g_assets.font_np.loaded) {
    dos_font_draw(&g_assets.font_np, x, y, s, fg, g_col.black, g_col.gold);
  } else {
    dos_draw_text_5x7(x, y, s, fg, g_col.black);
  }
}

static const char *unit_type_name(uint8_t t) {
  static const char *const names[23] = {
    "Colonist", "Soldier", "Pioneer", "Missionary", "Dragoon", "Scout",
    "Tory Reg", "Tory Cav", "Cont Army", "Cont Cav", "Treasure", "Artillery",
    "Wagon", "Caravel", "Merchant", "Galleon", "Privateer", "Frigate",
    "Man-O-War", "Brave", "Armed Brv", "Mtd Brave", "Mtd War"
  };
  return (t < 23) ? names[t] : "Unit";
}

static const char *nation_name(uint8_t n) {
  static const char *const names[4] = { "England", "France", "Spain", "Netherlands" };
  return (n < 4) ? names[n] : "Native";
}

static const char *cargo_name(int c) {
  static const char *const names[16] = {
    "Food", "Sugar", "Tobacco", "Cotton", "Furs", "Lumber", "Ore", "Silver",
    "Horses", "Rum", "Cigars", "Cloth", "Coats", "Trade", "Tools", "Muskets"
  };
  return (c >= 0 && c < 16) ? names[c] : "?";
}

/* Map authentic UnitType + profession to 1-based ICONS.SS sprite ID (matches seg000) */
static int unit_icon_sprite(const struct Unit *u) {
  uint8_t t = u->type;
  int8_t p = (int8_t)u->profession;
  switch (t) {
    case 0: /* Colonist */
      if (p == 25) return 0x6B;
      if (p == 26) return 0x6C;
      if (p == 27) return 0x43;
      if (p >= 0 && p < 20) return p + 82;
      return 0x65;
    case 1: return (p == 21) ? 0x3C : 0x4B; /* Soldier */
    case 2: return (p == 20) ? 0x3B : 0x4A; /* Pioneer */
    case 3: return (p == 24) ? 0x3E : 0x4E; /* Missionary */
    case 4: return (p == 21) ? 0x3C : 0x4D; /* Dragoon */
    case 5: return (p == 22) ? 0x3D : 0x4C; /* Scout */
    case 6: return 126; /* Royal Regular */
    case 7: return 127; /* Royal Cavalry */
    case 8: return 129; /* Continental Army */
    case 9: return 130; /* Continental Cavalry */
    case 10: return 68; /* Treasure Train */
    case 11: return (u->flags & 0x80u) ? 0x42 : 9; /* Artillery */
    case 12: return 10; /* Wagon Train */
    case 13: return 6;  /* Caravel */
    case 14: return 7;  /* Merchantman */
    case 15: return 8;  /* Galleon */
    case 16: return 15; /* Privateer */
    case 17: return 16; /* Frigate */
    case 18: return 17; /* Man-O-War */
    case 19: return 110;/* Brave */
    case 20: return 111;/* Armed Brave */
    case 21: return 112;/* Mounted Brave */
    case 22: return 113;/* Mounted Warrior */
    default: return 0x65;
  }
}

/* ── Map Rendering (Authentic 16x16 Terrain + PHYS0.SS + ICONS.SS) ── */
#define MAP_VIEW_X 0
#define MAP_VIEW_Y 8
#define MAP_COLS   15
#define MAP_ROWS   12
#define TILE_PX    16
#define SIDEBAR_X  240
#define SIDEBAR_W  80

static uint8_t terrain_fallback_color(uint8_t raw_tile) {
  uint8_t base = raw_tile & 0x1Fu;
  if (base == 25) return g_col.ocean;
  if (base == 26) return g_col.dark_blue;
  if (base == 24) return g_col.white; /* Arctic */
  if (base >= 8 && base < 24) return find_nearest_pal(42, 92, 36); /* Forest */
  switch (base & 7u) {
    case 0: return find_nearest_pal(126, 138, 120); /* Tundra */
    case 1: return find_nearest_pal(194, 174, 114); /* Desert */
    case 2: return find_nearest_pal(142, 154, 72);  /* Plains */
    case 3: return find_nearest_pal(168, 162, 82);  /* Prairie */
    case 4: return find_nearest_pal(92, 152, 66);   /* Grassland */
    case 5: return find_nearest_pal(118, 158, 72);  /* Savannah */
    case 6: return find_nearest_pal(88, 122, 96);   /* Marsh */
    default:return find_nearest_pal(74, 112, 84);   /* Swamp */
  }
}

static int terrain_base_sprite_id(uint8_t raw_tile) {
  uint8_t base = raw_tile & 0x1Fu;
  if (base == 25) return 11; /* Ocean */
  if (base == 26) return 12; /* High Seas */
  if (base == 24) return 10; /* Arctic */
  return (int)(base & 7u) + 1; /* 1..8: Tundra..Swamp */
}

static int neighbor_mask_4(int x, int y, uint8_t mask, int mode) {
  static const int dx[4] = { 1, -1, 0, 0 }; /* E=1, W=2, S=4, N=8 (matches ovl_21!) */
  static const int dy[4] = { 0, 0, 1, -1 };
  int m = 0, d;
  for (d = 0; d < 4; ++d) {
    int nx = x + dx[d], ny = y + dy[d];
    uint8_t nt;
    if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
    nt = get_tile_data((uint8_t)nx, (uint8_t)ny);
    if (mode == 0) { /* forest */
      uint8_t b = nt & 0x1Fu;
      if (b >= 8 && b < 24) m |= (1 << d);
    } else if (mode == 1) { /* hills/mountains */
      if ((nt & 0xA0u) == mask) m |= (1 << d);
    } else if (mode == 2) { /* river */
      if ((nt & 0x40u) != 0 || (nt & 0x1Fu) == 25 || (nt & 0x1Fu) == 26) m |= (1 << d);
    }
  }
  return m;
}

static void render_map_viewport(const NativeEngine *eng, int cam_x, int cam_y, uint32_t frame_cnt) {
  int r, c, i;
  int clip_x1 = SIDEBAR_X;
  int clip_y1 = DOS_VGA_H;

  for (r = 0; r < MAP_ROWS; ++r) {
    int ty = cam_y + r;
    int py = MAP_VIEW_Y + r * TILE_PX;
    for (c = 0; c < MAP_COLS; ++c) {
      int tx = cam_x + c;
      int px = MAP_VIEW_X + c * TILE_PX;
      uint8_t td, feat;
      uint8_t base;
      int is_water;

      if (tx < 0 || ty < 0 || tx >= (int)map_size_x || ty >= (int)map_size_y) {
        dos_vga_fill_rect(px, py, TILE_PX, TILE_PX, g_col.black);
        continue;
      }

      td = (uint8_t)get_tile_data((uint8_t)tx, (uint8_t)ty);
      feat = (uint8_t)screen_read_b((uint8_t)tx, (uint8_t)ty);
      base = td & 0x1Fu;
      is_water = (base == 25 || base == 26);

      /* 1. Base terrain tile (TERRAIN.SS or procedural fallback) */
      if (g_assets.terrain_ss.loaded) {
        dos_ss_blit_clipped(&g_assets.terrain_ss, terrain_base_sprite_id(td), px, py,
                            MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      } else {
        dos_vga_fill_rect(px, py, TILE_PX, TILE_PX, terrain_fallback_color(td));
        if (is_water && ((tx + ty) & 1)) {
          dos_vga_draw_hline(px + 3, py + 7, 5, g_col.blue);
        }
      }

      /* 2. Physical overlays from PHYS0.SS (0-based indices 1..153 -> +1 for dos_ss_blit) */
      if (g_assets.phys_ss.loaded) {
        if (!is_water && base >= 8 && base < 24) {
          int fm = neighbor_mask_4(tx, ty, 0, 0);
          dos_ss_blit_clipped(&g_assets.phys_ss, 65 + fm + 1, px, py, MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
        }
        if (feat & 0x40u) { /* Plowed */
          dos_ss_blit_clipped(&g_assets.phys_ss, 149 + 1, px, py, MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
        }
        if (!is_water && (td & 0x20u)) { /* Hills (49..64) or Mountains (33..48) */
          uint8_t hm_bits = td & 0xA0u;
          int hm = neighbor_mask_4(tx, ty, hm_bits, 1);
          dos_ss_blit_clipped(&g_assets.phys_ss, ((td & 0x80u) ? 33 : 49) + hm + 1, px, py,
                              MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
        }
        if (!is_water && (td & 0x40u)) { /* Major/Minor River */
          int rm = neighbor_mask_4(tx, ty, 0x40u, 2);
          if (rm == 0) rm = 15;
          dos_ss_blit_clipped(&g_assets.phys_ss, ((td & 0x80u) ? 1 : 17) + rm + 1, px, py,
                              MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
        }
        if (!is_water && (feat & 0x08u)) { /* Road (bit 0x08 in layer 2) */
          dos_ss_blit_clipped(&g_assets.phys_ss, 81 + 1, px, py, MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
        }
      } else {
        if (!is_water && (td & 0x20u)) {
          dos_vga_fill_rect(px + 4, py + 5, 8, 6, (td & 0x80u) ? g_col.gray : g_col.light_wood);
        }
        if (!is_water && (td & 0x40u)) {
          dos_vga_draw_vline(px + 8, py, TILE_PX, g_col.blue);
        }
        if (feat & 0x40u) {
          dos_vga_draw_hline(px + 2, py + 12, 12, g_col.gold);
        }
        if (!is_water && (feat & 0x0Au)) {
          dos_vga_draw_hline(px, py + 8, TILE_PX, g_col.cream);
        }
      }
    }
  }

  /* 3. Native Villages */
  for (i = 0; i < (int)tribe_count && i < DOS_MAX_TRIBES; ++i) {
    int sx = ((int)Tribe[i].x - cam_x) * TILE_PX + MAP_VIEW_X;
    int sy = ((int)Tribe[i].y - cam_y) * TILE_PX + MAP_VIEW_Y;
    if (sx < -16 || sy < MAP_VIEW_Y - 16 || sx >= SIDEBAR_X || sy >= DOS_VGA_H) continue;
    if (g_assets.icons_ss.loaded) {
      int style = (Tribe[i].nation >= 4) ? ((Tribe[i].nation - 4) & 3) : 0;
      dos_ss_blit_clipped(&g_assets.icons_ss, 11 + style, sx - 2, sy,
                          MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
    } else {
      dos_vga_fill_rect(sx + 3, sy + 4, 10, 9, g_col.light_wood);
      dos_vga_draw_rect(sx + 3, sy + 4, 10, 9, g_col.black);
    }
  }

  /* 4. Colonies */
  for (i = 0; i < (int)colony_count && i < DOS_MAX_COLONIES; ++i) {
    int sx = ((int)Colony[i].x - cam_x) * TILE_PX + MAP_VIEW_X;
    int sy = ((int)Colony[i].y - cam_y) * TILE_PX + MAP_VIEW_Y;
    uint8_t nat = Colony[i].nation & 3u;
    char pop_str[8];
    if (sx < -16 || sy < MAP_VIEW_Y - 16 || sx >= SIDEBAR_X || sy >= DOS_VGA_H) continue;
    if (g_assets.icons_ss.loaded) {
      int fort = (Colony[i].buildings[0] & 1u) ? 1 : 0;
      if (Colony[i].buildings[0] & 2u) fort = 2;
      if (Colony[i].buildings[0] & 4u) fort = 3;
      dos_ss_blit_clipped(&g_assets.icons_ss, 1 + fort, sx - 2, sy,
                          MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      dos_ss_blit_clipped(&g_assets.icons_ss, 119 + nat, sx + 1, sy + 1,
                          MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
    } else {
      dos_vga_fill_rect(sx + 1, sy + 2, 14, 12, g_col.nation[nat]);
      dos_vga_draw_rect(sx + 1, sy + 2, 14, 12, g_col.white);
    }
    snprintf(pop_str, sizeof(pop_str), "%d", (int)Colony[i].population);
    dos_vga_fill_rect(sx + 9, sy + 8, 7, 7, g_col.black);
    draw_text_tiny(sx + 10, sy + 9, pop_str, g_col.gold);
    if (sy + 17 < DOS_VGA_H - 6) {
      char cname[16];
      strncpy(cname, (const char *)Colony[i].name, 12);
      cname[12] = '\0';
      draw_text_tiny(sx - 4 < 2 ? 2 : sx - 4, sy + 16, cname, g_col.white);
    }
  }

  /* 5. Units on Map */
  for (i = 0; i < (int)unit_count && i < DOS_MAX_UNITS; ++i) {
    int sx, sy;
    uint8_t nat;
    if (Unit[i].x >= map_size_x || Unit[i].y >= map_size_y) continue;
    if (i == eng->selected_unit) continue; /* Draw active unit on top last! */
    sx = ((int)Unit[i].x - cam_x) * TILE_PX + MAP_VIEW_X;
    sy = ((int)Unit[i].y - cam_y) * TILE_PX + MAP_VIEW_Y;
    if (sx < -16 || sy < MAP_VIEW_Y - 16 || sx >= SIDEBAR_X || sy >= DOS_VGA_H) continue;
    nat = Unit[i].owner & 0x0Fu;
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.icons_ss, unit_icon_sprite(&Unit[i]), sx + 1, sy,
                          MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      if (nat < 4) {
        dos_ss_blit_clipped(&g_assets.icons_ss, 119 + nat, sx, sy,
                            MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      }
    } else {
      uint8_t col = (nat < 4) ? g_col.nation[nat] : g_col.light_wood;
      dos_vga_fill_rect(sx + 3, sy + 3, 10, 10, col);
      dos_vga_draw_rect(sx + 3, sy + 3, 10, 10, g_col.black);
    }
  }

  /* 6. Active Unit + Blinking Selection Frame */
  if (eng->selected_unit >= 0 && eng->selected_unit < (int)unit_count) {
    const struct Unit *u = &Unit[eng->selected_unit];
    if (u->x < map_size_x && u->y < map_size_y) {
      int sx = ((int)u->x - cam_x) * TILE_PX + MAP_VIEW_X;
      int sy = ((int)u->y - cam_y) * TILE_PX + MAP_VIEW_Y;
      uint8_t nat = u->owner & 0x0Fu;
      if (sx >= MAP_VIEW_X && sy >= MAP_VIEW_Y && sx < SIDEBAR_X && sy < DOS_VGA_H) {
        if ((frame_cnt / 12) & 1) {
          dos_vga_draw_rect(sx, sy, TILE_PX, TILE_PX, g_col.white);
          dos_vga_draw_rect(sx + 1, sy + 1, TILE_PX - 2, TILE_PX - 2, g_col.gold);
        }
        if (g_assets.icons_ss.loaded) {
          dos_ss_blit_clipped(&g_assets.icons_ss, unit_icon_sprite(u), sx + 1, sy,
                              MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
          if (nat < 4) {
            dos_ss_blit_clipped(&g_assets.icons_ss, 119 + nat, sx, sy,
                                MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
          }
        } else {
          dos_vga_fill_rect(sx + 3, sy + 3, 10, 10, g_col.nation[nat & 3u]);
          dos_vga_draw_rect(sx + 3, sy + 3, 10, 10, g_col.white);
        }
      }
    }
  }
}

/* ── Right Sidebar (Minimap + Year/Treasury/Active Unit/Audio Status) ── */
static void render_sidebar(const NativeEngine *eng, const ColObservation *obs,
                           int cam_x, int cam_y, int auto_mode, const char *status_msg) {
  int mx, my, i;
  char buf[48];
  int mm_x = SIDEBAR_X + 10;
  int mm_y = 12;

  /* Wood panel background */
  draw_bevel_box(SIDEBAR_X, 8, SIDEBAR_W, DOS_VGA_H - 8, g_col.dark_wood);

  /* Minimap (58x72 scaled 1:1 -> 58x72 clipped cleanly into 60x74 box) */
  dos_vga_draw_rect(mm_x - 1, mm_y - 1, 60, 74, g_col.black);
  for (my = 0; my < (int)map_size_y && my < 72; ++my) {
    for (mx = 0; mx < (int)map_size_x && mx < 58; ++mx) {
      uint8_t td = get_tile_data((uint8_t)mx, (uint8_t)my);
      uint8_t b = td & 0x1Fu;
      uint8_t col = (b == 25 || b == 26) ? g_col.dark_blue : g_col.land;
      dos_vga_put_pixel(mm_x + mx, mm_y + my, col);
    }
  }
  for (i = 0; i < (int)colony_count && i < DOS_MAX_COLONIES; ++i) {
    if (Colony[i].x < 58 && Colony[i].y < 72) {
      dos_vga_fill_rect(mm_x + Colony[i].x, mm_y + Colony[i].y, 2, 2, g_col.nation[Colony[i].nation & 3u]);
    }
  }
  /* Viewport box on minimap */
  dos_vga_draw_rect(mm_x + cam_x, mm_y + cam_y, MAP_COLS, MAP_ROWS, g_col.white);

  /* Treasury, Year, Rebels */
  draw_bevel_box(SIDEBAR_X + 3, 89, SIDEBAR_W - 6, 34, g_col.mid_wood);
  snprintf(buf, sizeof(buf), "%s %u", (turn & 1) ? "Aut" : "Spr", (unsigned)obs->year);
  draw_text_sm(SIDEBAR_X + 6, 92, buf, g_col.cream);
  snprintf(buf, sizeof(buf), "%ld Gold", (long)obs->treasury);
  draw_text_sm(SIDEBAR_X + 6, 100, buf, g_col.gold);
  snprintf(buf, sizeof(buf), "Tax:%u%% SoL:%u%%",
           (unsigned)Nation[eng->player_nation].tax_rate, (unsigned)obs->global_rebel_pct);
  draw_text_tiny(SIDEBAR_X + 6, 109, buf, g_col.white);
  snprintf(buf, sizeof(buf), "Col:%u Mil:%u", (unsigned)obs->owned_colonies, (unsigned)obs->military_units);
  draw_text_tiny(SIDEBAR_X + 6, 116, buf, g_col.cream);

  /* Active Unit Card */
  draw_bevel_box(SIDEBAR_X + 3, 126, SIDEBAR_W - 6, 44, g_col.mid_wood);
  if (eng->selected_unit >= 0 && eng->selected_unit < (int)unit_count) {
    const struct Unit *u = &Unit[eng->selected_unit];
    draw_text_sm(SIDEBAR_X + 6, 129, unit_type_name(u->type), g_col.white);
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit(&g_assets.icons_ss, unit_icon_sprite(u), SIDEBAR_X + 58, 128);
    }
    snprintf(buf, sizeof(buf), "Pos: %u,%u", (unsigned)u->x, (unsigned)u->y);
    draw_text_tiny(SIDEBAR_X + 6, 138, buf, g_col.cream);
    snprintf(buf, sizeof(buf), "Holds: %u/%u", (unsigned)obs->unit_holds_occupied, (unsigned)obs->unit_hold_capacity);
    draw_text_tiny(SIDEBAR_X + 6, 146, buf, g_col.cream);
    draw_text_tiny(SIDEBAR_X + 6, 155, "B:Build P:Plow", g_col.gold);
    draw_text_tiny(SIDEBAR_X + 6, 162, "E:Eur Spc:End", g_col.gold);
  } else {
    draw_text_sm(SIDEBAR_X + 6, 132, "End of Turn", g_col.gold);
    draw_text_tiny(SIDEBAR_X + 6, 144, "Press SPACE", g_col.white);
    draw_text_tiny(SIDEBAR_X + 6, 152, "for next turn", g_col.cream);
  }

  /* Controls & Audio footer */
  draw_bevel_box(SIDEBAR_X + 3, 173, SIDEBAR_W - 6, 25, g_col.dark_wood);
  snprintf(buf, sizeof(buf), "%s %s", auto_mode ? "AUTO" : "PLAY",
           dos_audio_is_muted() ? "MUTE" : "MUS");
  draw_text_tiny(SIDEBAR_X + 6, 176, buf, auto_mode ? g_col.green : g_col.gold);
  if (status_msg && status_msg[0]) {
    char short_s[15];
    strncpy(short_s, status_msg, 14);
    short_s[14] = '\0';
    draw_text_tiny(SIDEBAR_X + 6, 184, short_s, g_col.white);
  } else {
    snprintf(buf, sizeof(buf), "Trk:%02d M X", dos_audio_current_track() < 0 ? 0 : dos_audio_current_track());
    draw_text_tiny(SIDEBAR_X + 6, 184, buf, g_col.cream);
  }
}

/* ── Top Menu Bar (320x8) ── */
static void render_menu_bar(const NativeEngine *eng, const ColObservation *obs) {
  char buf[80];
  dos_vga_fill_rect(0, 0, DOS_VGA_W, 8, g_col.cream);
  dos_vga_draw_hline(0, 7, DOS_VGA_W, g_col.black);
  snprintf(buf, sizeof(buf), " %s  T%u  (E)urope (A)uto (M)usic (-/+)Trk (X)SFX",
           nation_name(eng->player_nation), (unsigned)obs->turn);
  draw_text_tiny(2, 1, buf, g_col.black);
}

/* ── Modals (Landfall Prompt, Colony Name, Colony View, Europe Screen) ── */
static void render_modal_overlays(const NativeEngine *eng, const ColObservation *obs) {
  if (eng->screen == COL_SCREEN_LANDFALL_PROMPT) {
    draw_bevel_box(60, 62, 160, 58, g_col.mid_wood);
    draw_text_title(72, 68, "MAKE LANDFALL?", g_col.gold);
    draw_text_sm(70, 82, "Disembark colonists", g_col.cream);
    draw_text_sm(70, 91, "onto the New World?", g_col.cream);
    draw_text_sm(70, 105, eng->landfall_cursor == 0 ? "> Cancel   [Down]=Land" : "  Cancel  >[Enter]=Land",
                 g_col.white);
  } else if (eng->screen == COL_SCREEN_COLONY_NAME) {
    draw_bevel_box(55, 64, 170, 52, g_col.mid_wood);
    draw_text_title(66, 70, "FOUND NEW COLONY", g_col.gold);
    draw_text_sm(66, 85, "Press ENTER to accept", g_col.white);
    draw_text_sm(66, 95, "the colonial charter!", g_col.cream);
  } else if (eng->screen == COL_SCREEN_COLONY_VIEW &&
             eng->open_colony_idx >= 0 && eng->open_colony_idx < (int)colony_count) {
    const struct Colony *col = &Colony[eng->open_colony_idx];
    char buf[64];
    int c;
    dos_vga_clear(g_col.dark_wood);
    if (g_assets.colony_pik.loaded) {
      dos_pik_blit(&g_assets.colony_pik, 0, 8);
    } else {
      dos_vga_fill_rect(0, 8, 320, 72, g_col.mid_wood);
    }
    /* Draw constructed buildings from BUILDING.SS */
    if (g_assets.building_ss.loaded) {
      dos_ss_blit(&g_assets.building_ss, 1, 14, 24);
      if (col->buildings[0] & 1u) dos_ss_blit(&g_assets.building_ss, 4, 105, 22);
      if (col->buildings[0] & 8u) dos_ss_blit(&g_assets.building_ss, 8, 170, 22);
    }
    draw_bevel_box(6, 84, 308, 110, g_col.mid_wood);
    {
      unsigned rebel_pct = col->rebel_divisor ? (unsigned)((col->rebel_dividend * 100u) / col->rebel_divisor) : 0u;
      if (rebel_pct > 100u) rebel_pct = 100u;
      snprintf(buf, sizeof(buf), "%s  (Pop: %u  Ham: %u  SoL: %u%%)",
               (const char *)col->name, (unsigned)col->population, (unsigned)col->hammers, rebel_pct);
    }
    draw_text_title(14, 90, buf, g_col.gold);

    /* Warehouse stock bar (16 commodities with real ICONS.SS icons!) */
    for (c = 0; c < 16; ++c) {
      int gx = 12 + (c % 8) * 37;
      int gy = 108 + (c / 8) * 28;
      if (g_assets.icons_ss.loaded) {
        dos_ss_blit(&g_assets.icons_ss, 23 + c, gx, gy);
      } else {
        dos_vga_fill_rect(gx, gy, 10, 10, g_col.cream);
      }
      snprintf(buf, sizeof(buf), "%u", (unsigned)col->stock[c]);
      draw_text_tiny(gx + 14, gy + 3, buf, g_col.white);
      draw_text_tiny(gx, gy + 14, cargo_name(c), g_col.cream);
    }

    draw_text_sm(14, 174, "(W) Optimize Workers   (ESC / Click) Return to Map", g_col.gold);
  } else if (eng->screen == COL_SCREEN_EUROPE) {
    char buf[64];
    int c;
    if (g_assets.europe_pik.loaded) {
      dos_pik_blit(&g_assets.europe_pik, 0, 0);
    } else {
      dos_vga_clear(g_col.dark_blue);
    }
    draw_bevel_box(10, 10, 300, 180, g_col.dark_wood);
    snprintf(buf, sizeof(buf), "ROYAL PORT OF %s  (%ld Gold, Tax %u%%)",
             nation_name(eng->player_nation), (long)obs->treasury,
             (unsigned)Nation[eng->player_nation].tax_rate);
    draw_text_title(18, 16, buf, g_col.gold);

    /* Live ovl_04 European market prices */
    for (c = 0; c < 16; ++c) {
      int gx = 18 + (c % 4) * 72;
      int gy = 38 + (c / 4) * 24;
      int sell_p = (int)cargo_price_bytes[eng->player_nation][c];
      if (sell_p <= 0) sell_p = 2;
      if (g_assets.icons_ss.loaded) {
        dos_ss_blit(&g_assets.icons_ss, 23 + c, gx, gy);
      }
      snprintf(buf, sizeof(buf), "%s %d/%d", cargo_name(c), sell_p, sell_p + 1);
      draw_text_tiny(gx + 14, gy + 3, buf, g_col.cream);
    }

    draw_bevel_box(18, 140, 284, 42, g_col.mid_wood);
    draw_text_sm(24, 146, "(S) Sell Ship Cargo   (K) Buy Artillery/Units", g_col.white);
    draw_text_sm(24, 157, "(G) Buy War Goods     (SPACE) Sail to New World", g_col.cream);
    draw_text_sm(24, 169, "(ESC) Return to World Map", g_col.gold);
  }
}

/* ── Title Screen ── */
static void render_title_screen(int chosen_nation, int use_1492, uint32_t frame_cnt) {
  int i;
  char buf[64];

  if (g_assets.woodpanl_pik.loaded) {
    dos_pik_blit(&g_assets.woodpanl_pik, 0, 0);
  } else {
    dos_vga_clear(g_col.dark_wood);
  }

  draw_bevel_box(20, 12, 280, 176, g_col.dark_wood);
  draw_bevel_box(26, 18, 268, 34, g_col.mid_wood);
  draw_text_title(56, 24, "SID MEIER'S COLONIZATION", g_col.gold);
  draw_text_sm(58, 38, "Portable C Recomp + DOS-on-SDL2", g_col.cream);

  draw_text_sm(40, 62, "Choose Your European Power (Left/Right):", g_col.white);
  for (i = 0; i < 4; ++i) {
    int bx = 34 + i * 64;
    int sel = (i == chosen_nation);
    draw_bevel_box(bx, 74, 58, 34, sel ? g_col.light_wood : g_col.mid_wood);
    if (sel) dos_vga_draw_rect(bx - 1, 73, 60, 36, g_col.gold);
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit(&g_assets.icons_ss, 119 + i, bx + 26, 79);
    } else {
      dos_vga_fill_rect(bx + 23, 79, 12, 8, g_col.nation[i]);
    }
    draw_text_tiny(bx + 5, 93, nation_name((uint8_t)i), sel ? g_col.white : g_col.cream);
  }

  snprintf(buf, sizeof(buf), "World Mode (TAB): %s",
           use_1492 ? "1492 Real ovl_20 Mapgen" : "Quick-Start Colonies");
  draw_text_sm(40, 118, buf, g_col.gold);

  snprintf(buf, sizeof(buf), "Assets: %s   Music: %d tracks   SFX: %d",
           g_assets.has_assets ? "ORIGINAL DOS" : "PROCEDURAL",
           dos_audio_track_count(), dos_audio_sfx_count());
  draw_text_tiny(36, 134, buf, g_col.cream);

  if ((frame_cnt / 15) & 1) {
    draw_text_title(64, 152, "PRESS ENTER TO SET SAIL", g_col.white);
  }
  draw_text_tiny(44, 170, "(M) Music  (-/+) Track  (X) SFX  (ESC) Quit", g_col.cream);
}

static void render_cursor(const DosMouseState *m) {
  if (g_assets.cursor_ss.loaded) {
    dos_ss_blit(&g_assets.cursor_ss, 1, m->x, m->y);
  } else {
    dos_vga_draw_hline(m->x - 3, m->y, 7, g_col.white);
    dos_vga_draw_vline(m->x, m->y - 3, 7, g_col.white);
    dos_vga_put_pixel(m->x, m->y, g_col.gold);
  }
}

static void center_camera_on_unit(const NativeEngine *eng, int *cam_x, int *cam_y) {
  if (eng->selected_unit >= 0 && eng->selected_unit < (int)unit_count) {
    const struct Unit *u = &Unit[eng->selected_unit];
    if (u->x < map_size_x && u->y < map_size_y) {
      *cam_x = (int)u->x - MAP_COLS / 2;
      *cam_y = (int)u->y - MAP_ROWS / 2;
    }
  }
  if (*cam_x < 0) *cam_x = 0;
  if (*cam_y < 0) *cam_y = 0;
  if (*cam_x > (int)map_size_x - MAP_COLS) *cam_x = (int)map_size_x - MAP_COLS;
  if (*cam_y > (int)map_size_y - MAP_ROWS) *cam_y = (int)map_size_y - MAP_ROWS;
}

/* Trigger authentic Colonization SFX when game state stats advance */
static void trigger_event_audio(const NativeEngineStats *prev, const NativeEngineStats *now,
                                const ColObservation *obs) {
  if (now->combat_battles > prev->combat_battles) {
    dos_audio_play_sfx(5); /* Cannon/musket combat sound */
  } else if (now->colonies_founded > prev->colonies_founded) {
    dos_audio_play_sfx(17); /* Colony founded fanfare */
    dos_audio_play_music(4);
  } else if (now->landfalls_completed > prev->landfalls_completed) {
    dos_audio_play_sfx(20);
  } else if (now->moves_executed > prev->moves_executed) {
    dos_audio_play_sfx(0); /* Short movement step */
  } else if (obs->independence_declared && prev->independence_declared_turn == 0 &&
             now->independence_declared_turn > 0) {
    dos_audio_play_music(23);
  }
}

int main(int argc, char **argv) {
  const char *data_dir = NULL;
  const char *screenshot_path = NULL;
  int nation = 3; /* Default: Netherlands */
  int map_seed = 42;
  int scale = 3;
  int headless = 0;
  int max_frames = 0;
  int skip_title = 0;
  int auto_mode = 0;
  int use_1492 = 1;
  int wav_check = 0;
  int i;

  DosSdlConfig sdl_cfg;
  NativeEngine eng;
  AutoplayerState ap;
  ColObservation obs;
  int in_title = 1;
  int cam_x = 0, cam_y = 0;
  int last_selected_unit = -2;
  uint32_t frame_cnt = 0;
  char status_msg[64] = "";

  for (i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) data_dir = argv[++i];
    else if (strcmp(argv[i], "--nation") == 0 && i + 1 < argc) nation = atoi(argv[++i]) & 3;
    else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) map_seed = atoi(argv[++i]);
    else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) scale = atoi(argv[++i]);
    else if (strcmp(argv[i], "--headless") == 0) { headless = 1; skip_title = 1; }
    else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) max_frames = atoi(argv[++i]);
    else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) screenshot_path = argv[++i];
    else if (strcmp(argv[i], "--skip-title") == 0) skip_title = 1;
    else if (strcmp(argv[i], "--auto") == 0) auto_mode = 1;
    else if (strcmp(argv[i], "--quick") == 0) use_1492 = 0;
    else if (strcmp(argv[i], "--wav-check") == 0) wav_check = 1;
    else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      printf("Usage: %s [--data-dir PATH] [--nation 0..3] [--seed N] [--scale 1..5]\n"
             "          [--auto] [--skip-title] [--quick] [--headless --frames N --screenshot out.ppm]\n",
             argv[0]);
      return 0;
    }
  }

  /* Auto-detect local Colonization install if --data-dir was not passed */
  if (!data_dir) {
    static const char *const candidates[] = {
      "../colonize/var/live-game",
      "var/live-game",
      "./COLONIZE",
      NULL
    };
    for (i = 0; candidates[i]; ++i) {
      if (dir_exists(candidates[i])) {
        data_dir = candidates[i];
        break;
      }
    }
  }

  memset(&sdl_cfg, 0, sizeof(sdl_cfg));
  sdl_cfg.scale = scale;
  sdl_cfg.headless = headless;
  sdl_cfg.title = "Sid Meier's Colonization (Native C + DOS-on-SDL2)";
  if (dos_sdl_init(&sdl_cfg) != 0) return 1;

  load_all_assets(data_dir);
  dos_audio_init(data_dir, headless);

  printf("colonize_sdl: data_dir=%s assets=%s music_tracks=%d sfx=%d\n",
         data_dir ? data_dir : "(none)",
         g_assets.has_assets ? "loaded" : "procedural-fallback",
         dos_audio_track_count(), dos_audio_sfx_count());

  /* Start Opening Overture (track 1) or Colonial March (track 0) */
  if (dos_audio_track_count() > 0) {
    dos_audio_play_music(skip_title ? 0 : (dos_audio_track_count() > 1 ? 1 : 0));
  }

  if (wav_check) {
    int16_t pcm[4096 * 2];
    int nz = 0;
    int k;
    dos_audio_play_sfx(0);
    dos_audio_render_samples(pcm, 4096);
    for (k = 0; k < 4096 * 2; ++k) {
      if (pcm[k] != 0) ++nz;
    }
    printf("colonize_sdl: audio_render_check non_zero_samples=%d/%d\n", nz, 4096 * 2);
  }

  if (skip_title) {
    in_title = 0;
    if (use_1492) native_engine_init_1492(&eng, (uint16_t)map_seed, (uint8_t)nation);
    else native_engine_init(&eng, NULL, (uint8_t)nation);
    {
      AutoplayerConfig ap_cfg = autoplayer_default_config((uint32_t)map_seed, 0);
      autoplayer_init(&ap, &ap_cfg);
    }
    center_camera_on_unit(&eng, &cam_x, &cam_y);
  }

  while (dos_sdl_poll_events()) {
    DosKeyEvent kev;
    DosMouseState mouse;
    dos_sdl_get_mouse(&mouse);

    if (in_title) {
      int start_game = 0;
      while (dos_sdl_pop_key(&kev)) {
        if (kev.key == 27) goto done;
        else if (kev.key == DOS_KEY_LEFT)  nation = (nation + 3) & 3;
        else if (kev.key == DOS_KEY_RIGHT) nation = (nation + 1) & 3;
        else if (kev.key == '\t')          use_1492 = !use_1492;
        else if (kev.key == '\r' || kev.key == ' ') start_game = 1;
        else if (tolower(kev.key) == 'm')  dos_audio_toggle_mute();
        else if (kev.key == ']')           dos_audio_play_music(dos_audio_current_track() + 1);
        else if (kev.key == '[')           dos_audio_play_music(dos_audio_current_track() - 1);
        else if (tolower(kev.key) == 'x')  dos_audio_play_sfx(5);
        else if (kev.key >= '1' && kev.key <= '4') dos_sdl_set_scale(kev.key - '0');
      }
      if (mouse.clicked & 1u) {
        if (mouse.click_y >= 74 && mouse.click_y <= 108) {
          int idx = (mouse.click_x - 34) / 64;
          if (idx >= 0 && idx < 4) nation = idx;
        } else if (mouse.click_y >= 145) {
          start_game = 1;
        }
      }
      if (start_game) {
        in_title = 0;
        if (use_1492) native_engine_init_1492(&eng, (uint16_t)map_seed, (uint8_t)nation);
        else native_engine_init(&eng, NULL, (uint8_t)nation);
        {
          AutoplayerConfig ap_cfg = autoplayer_default_config((uint32_t)map_seed, 0);
          autoplayer_init(&ap, &ap_cfg);
        }
        center_camera_on_unit(&eng, &cam_x, &cam_y);
        if (dos_audio_track_count() > 2) dos_audio_play_music(2);
      }
      render_title_screen(nation, use_1492, frame_cnt);
      render_cursor(&mouse);
      dos_vga_present();
    } else {
      NativeEngineStats prev_stats = eng.stats;
      int stepped = 0;

      native_engine_observe(&eng, &obs);

      /* Handle keyboard input */
      while (dos_sdl_pop_key(&kev)) {
        ColInputEvent ev;
        int dispatch = 0;
        memset(&ev, 0, sizeof(ev));

        /* Global emulator/audio hotkeys */
        if (tolower(kev.key) == 'm') {
          dos_audio_toggle_mute();
          snprintf(status_msg, sizeof(status_msg), "%s", dos_audio_is_muted() ? "Audio Muted" : "Audio On");
          continue;
        }
        if (kev.key == ']' || kev.key == '[' || kev.key == '=' || kev.key == '+' || kev.key == '-') {
          int next = dos_audio_current_track() + ((kev.key == ']' || kev.key == '=' || kev.key == '+') ? 1 : -1);
          dos_audio_play_music(next);
          snprintf(status_msg, sizeof(status_msg), "Trk %02d", dos_audio_current_track());
          continue;
        }
        if (tolower(kev.key) == 'x') {
          static int sfx_cursor = 5;
          dos_audio_play_sfx(sfx_cursor);
          snprintf(status_msg, sizeof(status_msg), "SFX #%d", sfx_cursor);
          sfx_cursor = (sfx_cursor + 1) % (dos_audio_sfx_count() > 0 ? dos_audio_sfx_count() : 1);
          continue;
        }
        if (tolower(kev.key) == 'a') {
          auto_mode = !auto_mode;
          snprintf(status_msg, sizeof(status_msg), "%s", auto_mode ? "Autoplayer ON" : "Manual Play");
          continue;
        }
        if (kev.key >= '1' && kev.key <= '4' && (kev.mods & 2u)) {
          dos_sdl_set_scale(kev.key - '0');
          continue;
        }

        /* Escape closes modals or quits from map */
        if (kev.key == 27) {
          if (eng.screen == COL_SCREEN_MAP) goto done;
          ev.kind = COL_INPUT_ESCAPE;
          dispatch = 1;
        } else if (kev.key == DOS_KEY_UP) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 0; dispatch = 1;
        } else if (kev.key == DOS_KEY_PGUP) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 1; dispatch = 1;
        } else if (kev.key == DOS_KEY_RIGHT) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 2; dispatch = 1;
        } else if (kev.key == DOS_KEY_PGDN) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 3; dispatch = 1;
        } else if (kev.key == DOS_KEY_DOWN) {
          if (eng.screen == COL_SCREEN_LANDFALL_PROMPT) {
            ev.kind = COL_INPUT_DOWN;
          } else {
            ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 4;
          }
          dispatch = 1;
        } else if (kev.key == DOS_KEY_END) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 5; dispatch = 1;
        } else if (kev.key == DOS_KEY_LEFT) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 6; dispatch = 1;
        } else if (kev.key == DOS_KEY_HOME) {
          ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 7; dispatch = 1;
        } else if (kev.key == '\r') {
          ev.kind = COL_INPUT_ENTER; dispatch = 1;
        } else if (kev.key == ' ') {
          ev.kind = COL_INPUT_SPACE; dispatch = 1;
        } else if (kev.key >= 'a' && kev.key <= 'z') {
          ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = (char)kev.key; dispatch = 1;
        } else if (kev.key >= 'A' && kev.key <= 'Z') {
          ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = (char)tolower(kev.key); dispatch = 1;
        }

        if (dispatch) {
          native_engine_apply_input(&eng, &ev);
          stepped = 1;
        }
      }

      /* Handle mouse click on minimap, map tiles, or colony */
      if (mouse.clicked & 1u) {
        if (eng.screen == COL_SCREEN_MAP) {
          if (mouse.click_x >= SIDEBAR_X + 10 && mouse.click_x < SIDEBAR_X + 68 &&
              mouse.click_y >= 12 && mouse.click_y < 84) {
            /* Click minimap -> re-center camera */
            cam_x = (mouse.click_x - (SIDEBAR_X + 10)) - MAP_COLS / 2;
            cam_y = (mouse.click_y - 12) - MAP_ROWS / 2;
            if (cam_x < 0) cam_x = 0;
            if (cam_y < 0) cam_y = 0;
            if (cam_x > (int)map_size_x - MAP_COLS) cam_x = (int)map_size_x - MAP_COLS;
            if (cam_y > (int)map_size_y - MAP_ROWS) cam_y = (int)map_size_y - MAP_ROWS;
          } else if (mouse.click_x < SIDEBAR_X && mouse.click_y >= MAP_VIEW_Y) {
            int tx = cam_x + (mouse.click_x - MAP_VIEW_X) / TILE_PX;
            int ty = cam_y + (mouse.click_y - MAP_VIEW_Y) / TILE_PX;
            int ci;
            /* Check if clicking an owned colony -> open Colony View */
            int opened = 0;
            for (ci = 0; ci < (int)colony_count && ci < DOS_MAX_COLONIES; ++ci) {
              if (Colony[ci].nation == eng.player_nation &&
                  Colony[ci].x == (uint8_t)tx && Colony[ci].y == (uint8_t)ty) {
                eng.open_colony_idx = (int16_t)ci;
                eng.screen = COL_SCREEN_COLONY_VIEW;
                opened = 1;
                break;
              }
            }
            if (!opened && eng.selected_unit >= 0 && eng.selected_unit < (int)unit_count) {
              /* Click adjacent tile -> move active unit in that direction */
              int dx = tx - (int)Unit[eng.selected_unit].x;
              int dy = ty - (int)Unit[eng.selected_unit].y;
              if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1 && (dx != 0 || dy != 0)) {
                static const int8_t dmap[3][3] = {
                  { 7, 0, 1 },
                  { 6,-1, 2 },
                  { 5, 4, 3 }
                };
                ColInputEvent ev;
                memset(&ev, 0, sizeof(ev));
                ev.kind = COL_INPUT_MOVE_DIR;
                ev.dir = dmap[dy + 1][dx + 1];
                native_engine_apply_input(&eng, &ev);
                stepped = 1;
              }
            }
          }
        } else if (eng.screen == COL_SCREEN_COLONY_VIEW || eng.screen == COL_SCREEN_EUROPE) {
          ColInputEvent ev;
          memset(&ev, 0, sizeof(ev));
          ev.kind = COL_INPUT_ESCAPE;
          native_engine_apply_input(&eng, &ev);
          stepped = 1;
        } else if (eng.screen == COL_SCREEN_LANDFALL_PROMPT || eng.screen == COL_SCREEN_COLONY_NAME) {
          ColInputEvent ev;
          memset(&ev, 0, sizeof(ev));
          ev.kind = (eng.screen == COL_SCREEN_LANDFALL_PROMPT && eng.landfall_cursor == 0)
                        ? COL_INPUT_DOWN
                        : COL_INPUT_ENTER;
          native_engine_apply_input(&eng, &ev);
          stepped = 1;
        }
      }

      /* Optional live autoplayer watch mode */
      if (auto_mode && (headless || (frame_cnt % 4 == 0))) {
        native_engine_observe(&eng, &obs);
        if (!obs.independence_won && !obs.game_lost) {
          ColInputEvent ev = autoplayer_decide(&ap, &obs);
          native_engine_apply_input(&eng, &ev);
          if (ev.reason) {
            snprintf(status_msg, sizeof(status_msg), "%s", ev.reason);
          }
          stepped = 1;
        }
      }

      if (stepped) {
        native_engine_observe(&eng, &obs);
        trigger_event_audio(&prev_stats, &eng.stats, &obs);
      }

      if (eng.selected_unit != last_selected_unit) {
        center_camera_on_unit(&eng, &cam_x, &cam_y);
        last_selected_unit = eng.selected_unit;
      }

      /* Render full 320x200 VGA frame */
      if (eng.screen == COL_SCREEN_COLONY_VIEW || eng.screen == COL_SCREEN_EUROPE) {
        render_modal_overlays(&eng, &obs);
        render_menu_bar(&eng, &obs);
      } else {
        render_map_viewport(&eng, cam_x, cam_y, frame_cnt);
        render_sidebar(&eng, &obs, cam_x, cam_y, auto_mode, status_msg);
        render_menu_bar(&eng, &obs);
        if (eng.screen != COL_SCREEN_MAP) {
          render_modal_overlays(&eng, &obs);
        }
      }
      render_cursor(&mouse);
      dos_vga_present();
    }

    ++frame_cnt;
    if (max_frames > 0 && (int)frame_cnt >= max_frames) {
      if (screenshot_path && screenshot_path[0]) {
        if (dos_vga_save_ppm(screenshot_path) == 0) {
          printf("colonize_sdl: saved 320x200 VGA screenshot to %s\n", screenshot_path);
        }
      }
      break;
    }
    dos_sdl_delay(headless ? 16 : 33); /* ~30 FPS VGA presentation */
  }

done:
  dos_audio_shutdown();
  free_all_assets();
  dos_sdl_shutdown();
  return 0;
}
