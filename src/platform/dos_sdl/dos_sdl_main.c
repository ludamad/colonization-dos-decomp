/* Sid Meier's Colonization (1994) — Authentic DOS-Mimicking SDL2 GUI on Modern C Port
 *
 * Links the 16 verified decompiled 1994 C game-logic modules + native_engine against
 * our minimal DOS-on-SDL2 virtualization layer (VGA Mode 13h 320x200, 6-bit DAC,
 * INT 16h keyboard, INT 33h mouse, MADSPACK 2.0 / FAB LZ77 SS/PIK/FF assets,
 * GSOUND.COL 32-track music sequencer + COLDIG.BIN PCM SFX) and recreates the
 * authentic 1994 DOS UI layout:
 *   - Title screen over OPENING.PIK with centered wood-grain menu box
 *   - World map with wood-grain top menu bar (GAME/VIEW/ORDERS/REPORTS/TRADE/COLONIZOPEDIA),
 *     clickable wood-grain dropdown menus, WOODPANL.PIK right sidebar + minimap + unit card,
 *     outlined colony labels, nation order shields, and bonus resources
 *   - Full-bleed EUROPE.PIK harbor with Expected Soon / Bound For / In Port zones,
 *     RECRUIT / PURCHASE / TRAIN buttons, 16-commodity market strip, and Exit E button
 *   - Colony View with 3x3 surrounding terrain grid, COLONY.PIK + BUILDING.SS buildings,
 *     clickable Workers / Build actions, and 16-commodity warehouse bar
 *   - Wood-grain Reports & Encyclopedia of Colonization (Founding Fathers) modals
 *
 * Usage:
 *   ./out/colonize_sdl [--data-dir /path/to/COLONIZE] [--nation 0..3] [--seed 42]
 *                      [--scale 3] [--auto] [--skip-title] [--quick]
 *                      [--headless --frames 20 --screenshot out.ppm]
 *                      [--headless --demo-dir /tmp/col-gui-demo]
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
extern int16_t  terrain_resource_table[29];
extern void (*g_dos_sound_hook)(uint16_t sound_id);

static void init_authentic_resource_table(void) {
  static const int16_t dos_tbl[29] = {
    0, 1, 2, 3, 4, 5, 6, 6,
    9, 1, 8, 9, 10, 10, 6, 6,
    9, 1, 8, 9, 10, 10, 6, 6,
    -1, 7, -1, 12, 13
  };
  memcpy(terrain_resource_table, dos_tbl, sizeof(dos_tbl));
}

static void on_dos_sound_event(uint16_t sound_id) {
  uint8_t low = (uint8_t)(sound_id & 0xFFu);
  if (low >= 0x40u && low < 0x40u + DOS_AUDIO_MAX_SFX) {
    dos_audio_play_sfx((int)(low - 0x40u));
  } else if (low >= 0x20u && low < 0x20u + DOS_AUDIO_MAX_TRACKS) {
    dos_audio_play_music((int)(low - 0x20u));
  }
}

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
  DosPikImage openmenu_pik;
  DosPikImage europe_pik;
  DosPikImage colony_pik;
  DosPikImage woodpanl_pik;
  DosPikImage woodpan2_pik;
  DosFont font_small;
  DosFont font_tiny;
  DosFont font_np;
} GameAssets;

static GameAssets g_assets;

/* UI Palette indices dynamically matched to active VGA DAC */
typedef struct {
  uint8_t black, white, cream, gold, yellow, menu_green, dark_green;
  uint8_t dark_wood, mid_wood, light_wood, wood_sel;
  uint8_t red, blue, steel_blue, light_blue, green, dark_blue, ocean, land, gray, dark_gray;
  uint8_t nation[4];
} UiColors;

static UiColors g_col;
static int g_active_palette = -1; /* 0=main, 1=opening */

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
  g_col.white      = find_nearest_pal(252, 252, 248);
  g_col.cream      = find_nearest_pal(230, 214, 172);
  g_col.gold       = find_nearest_pal(236, 196, 44);
  g_col.yellow     = find_nearest_pal(244, 216, 48);
  g_col.menu_green = find_nearest_pal(72, 188, 48);
  g_col.dark_green = find_nearest_pal(42, 118, 32);
  g_col.dark_wood  = find_nearest_pal(72, 42, 20);
  g_col.mid_wood   = find_nearest_pal(106, 66, 34);
  g_col.light_wood = find_nearest_pal(152, 104, 56);
  g_col.wood_sel   = find_nearest_pal(52, 28, 12);
  g_col.red        = find_nearest_pal(208, 36, 36);
  g_col.blue       = find_nearest_pal(56, 108, 212);
  g_col.steel_blue = find_nearest_pal(100, 128, 184);
  g_col.light_blue = find_nearest_pal(156, 182, 224);
  g_col.green      = find_nearest_pal(52, 168, 68);
  g_col.dark_blue  = find_nearest_pal(20, 44, 118);
  g_col.ocean      = find_nearest_pal(32, 76, 152);
  g_col.land       = find_nearest_pal(84, 138, 60);
  g_col.gray       = find_nearest_pal(152, 152, 148);
  g_col.dark_gray  = find_nearest_pal(64, 64, 62);
  g_col.nation[0]  = find_nearest_pal(216, 44, 44);   /* England: Red */
  g_col.nation[1]  = find_nearest_pal(64, 116, 228);  /* France:  Blue */
  g_col.nation[2]  = find_nearest_pal(240, 204, 48);  /* Spain:   Yellow */
  g_col.nation[3]  = find_nearest_pal(238, 128, 32);  /* Dutch:   Orange */
}

static void activate_palette(int which) {
  if (g_active_palette == which) return;
  if (which == 1 && g_assets.openmenu_pik.loaded && g_assets.openmenu_pik.has_palette) {
    dos_vga_load_dac_768(g_assets.openmenu_pik.palette);
    g_active_palette = 1;
  } else if (which == 1 && g_assets.opening_pik.loaded && g_assets.opening_pik.has_palette) {
    dos_vga_load_dac_768(g_assets.opening_pik.palette);
    g_active_palette = 1;
  } else if (g_assets.has_main_pal) {
    dos_vga_load_dac_768(g_assets.main_pal);
    g_active_palette = 0;
  } else {
    g_active_palette = which;
  }
  refresh_ui_colors();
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
  dos_pik_load(data_dir, "OPENMENU.PIK", &g_assets.openmenu_pik);
  dos_pik_load(data_dir, "EUROPE.PIK", &g_assets.europe_pik);
  dos_pik_load(data_dir, "COLONY.PIK", &g_assets.colony_pik);
  dos_pik_load(data_dir, "WOODPANL.PIK", &g_assets.woodpanl_pik);
  dos_pik_load(data_dir, "WOODPAN2.PIK", &g_assets.woodpan2_pik);

  dos_font_load(data_dir, "FONTSMAL.FF", &g_assets.font_small);
  dos_font_load(data_dir, "FONTTINY.FF", &g_assets.font_tiny);
  dos_font_load(data_dir, "FONT-NP.FF", &g_assets.font_np);

  if (!g_assets.has_main_pal && g_assets.terrain_ss.has_palette) {
    memcpy(g_assets.main_pal, g_assets.terrain_ss.palette, 768);
    g_assets.has_main_pal = 1;
    dos_vga_load_dac_768(g_assets.main_pal);
  }
  g_active_palette = 0;
  refresh_ui_colors();
}

static void free_all_assets(void) {
  dos_ss_free(&g_assets.terrain_ss);
  dos_ss_free(&g_assets.phys_ss);
  dos_ss_free(&g_assets.icons_ss);
  dos_ss_free(&g_assets.building_ss);
  dos_ss_free(&g_assets.cursor_ss);
  dos_pik_free(&g_assets.opening_pik);
  dos_pik_free(&g_assets.openmenu_pik);
  dos_pik_free(&g_assets.europe_pik);
  dos_pik_free(&g_assets.colony_pik);
  dos_pik_free(&g_assets.woodpanl_pik);
  dos_pik_free(&g_assets.woodpan2_pik);
  dos_font_free(&g_assets.font_small);
  dos_font_free(&g_assets.font_tiny);
  dos_font_free(&g_assets.font_np);
}

/* ── Authentic DOS Wood-Grain & Typography Primitives ── */
static const DosPikImage *wood_texture(void) {
  if (g_assets.woodpanl_pik.loaded) return &g_assets.woodpanl_pik;
  if (g_assets.woodpan2_pik.loaded) return &g_assets.woodpan2_pik;
  return NULL;
}

static void draw_wood_rect(int x, int y, int w, int h) {
  const DosPikImage *wood = wood_texture();
  if (wood && g_active_palette == 0) {
    dos_pik_tile_rect(wood, x, y, w, h);
  } else {
    int r;
    for (r = 0; r < h; ++r) {
      uint8_t c = ((r & 3) == 0) ? g_col.dark_wood : (((r & 3) == 2) ? g_col.mid_wood : g_col.mid_wood);
      if ((r % 7) == 0) c = g_col.dark_wood;
      dos_vga_draw_hline(x, y + r, w, c);
    }
  }
}

static void draw_wood_dialog(int x, int y, int w, int h) {
  draw_wood_rect(x, y, w, h);
  dos_vga_draw_rect(x, y, w, h, g_col.black);
  dos_vga_draw_hline(x + 1, y + 1, w - 2, g_col.light_wood);
  dos_vga_draw_vline(x + 1, y + 1, h - 2, g_col.light_wood);
  dos_vga_draw_hline(x + 1, y + h - 2, w - 2, g_col.dark_wood);
  dos_vga_draw_vline(x + w - 2, y + 1, h - 2, g_col.dark_wood);
}

static const DosFont *ui_font(void) {
  if (g_assets.font_tiny.loaded) return &g_assets.font_tiny;
  if (g_assets.font_small.loaded) return &g_assets.font_small;
  return NULL;
}

static void draw_blue_button(int x, int y, int w, int h, const char *label, int hot_idx, int hovered) {
  const DosFont *f = ui_font();
  uint8_t fill = hovered ? g_col.blue : g_col.steel_blue;
  int tw, tx, ty;
  dos_vga_fill_rect(x, y, w, h, fill);
  dos_vga_draw_hline(x, y, w, g_col.white);
  dos_vga_draw_vline(x, y, h, g_col.white);
  dos_vga_draw_hline(x, y + h - 1, w, g_col.dark_blue);
  dos_vga_draw_vline(x + w - 1, y, h, g_col.dark_blue);
  tw = dos_font_measure(f, label);
  tx = x + (w - tw) / 2;
  ty = y + (h - 6) / 2;
  if (hot_idx >= 0 && hot_idx < (int)strlen(label)) {
    char pre[32], hk[2];
    int n = hot_idx < 31 ? hot_idx : 31;
    memcpy(pre, label, (size_t)n);
    pre[n] = '\0';
    hk[0] = label[hot_idx];
    hk[1] = '\0';
    if (n > 0) {
      dos_font_draw(f, tx, ty, pre, g_col.white, g_col.black, g_col.white);
      tx += dos_font_measure(f, pre);
    }
    dos_font_draw(f, tx, ty, hk, g_col.yellow, g_col.black, g_col.white);
    tx += dos_font_measure(f, hk);
    dos_font_draw(f, tx, ty, label + hot_idx + 1, g_col.white, g_col.black, g_col.white);
  } else {
    dos_font_draw(f, tx, ty, label, g_col.white, g_col.black, g_col.white);
  }
}

static void draw_text_sm(int x, int y, const char *s, uint8_t fg) {
  const DosFont *f = ui_font();
  if (f) {
    dos_font_draw(f, x, y, s, fg, g_col.black, g_col.white);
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
    char up[128];
    int i;
    for (i = 0; s[i] && i < 127; ++i) up[i] = (char)toupper((unsigned char)s[i]);
    up[i] = '\0';
    dos_font_draw(&g_assets.font_np, x, y, up, fg, g_col.black, g_col.white);
  } else {
    dos_draw_text_5x7(x, y, s, fg, g_col.black);
  }
}

static void draw_text_outlined(int x, int y, const char *s, uint8_t fg) {
  const DosFont *f = ui_font();
  if (f) {
    dos_font_draw_outlined(f, x, y, s, fg, g_col.black);
  } else {
    dos_draw_text_5x7(x, y, s, fg, g_col.black);
  }
}

static void draw_text_wrapped(int x, int y, int max_w, int line_h, const char *s, uint8_t fg) {
  const DosFont *f = ui_font();
  char line[128];
  const char *p = s;
  int cy = y;
  while (p && *p) {
    int len = 0, last_sp = -1;
    while (p[len] && len < 120) {
      char tmp[128];
      if (p[len] == ' ') last_sp = len;
      memcpy(tmp, p, (size_t)(len + 1));
      tmp[len + 1] = '\0';
      if (dos_font_measure(f, tmp) > max_w && len > 0) break;
      ++len;
    }
    if (p[len] && last_sp > 0) len = last_sp;
    memcpy(line, p, (size_t)len);
    line[len] = '\0';
    draw_text_sm(x, cy, line, fg);
    cy += line_h;
    p += len;
    while (*p == ' ') ++p;
  }
}

/* Draw DOS menu text with yellow hotkey character (e.g. "European Status" -> yellow 'E') */
static void draw_hotkey_text(int x, int y, const char *s, int hot_idx, uint8_t fg, uint8_t hot_fg) {
  const DosFont *f = ui_font();
  int len = (int)strlen(s);
  if (hot_idx < 0 || hot_idx >= len) {
    draw_text_sm(x, y, s, fg);
    return;
  }
  {
    char pre[64], hk[2];
    int cx = x;
    int n = hot_idx < 63 ? hot_idx : 63;
    memcpy(pre, s, (size_t)n);
    pre[n] = '\0';
    hk[0] = s[hot_idx];
    hk[1] = '\0';
    if (n > 0) {
      draw_text_sm(cx, y, pre, fg);
      cx += dos_font_measure(f, pre);
    }
    draw_text_sm(cx, y, hk, hot_fg);
    cx += dos_font_measure(f, hk);
    if (hot_idx + 1 < len) {
      draw_text_sm(cx, y, s + hot_idx + 1, fg);
    }
  }
}

/* ── Domain Names & Authentic Colonization Metadata ── */
static const char *unit_type_name(uint8_t t) {
  static const char *const names[23] = {
    "Colonist", "Soldier", "Pioneer", "Missionary", "Dragoon", "Scout",
    "Tory Reg", "Tory Cav", "Cont Army", "Cont Cav", "Treasure", "Artillery",
    "Wagon", "Caravel", "Merchant", "Galleon", "Privateer", "Frigate",
    "Man-O-War", "Brave", "Armed Brave", "Mtd Brave", "Mtd Warrior"
  };
  return (t < 23) ? names[t] : "Unit";
}

static const char *nation_name(uint8_t n) {
  static const char *const names[4] = { "England", "France", "Spain", "Netherlands" };
  return (n < 4) ? names[n] : "Native";
}

static const char *nation_adj(uint8_t n) {
  static const char *const names[4] = { "English", "French", "Spanish", "Dutch" };
  return (n < 4) ? names[n] : "Native";
}

static const char *nation_port_name(uint8_t n) {
  static const char *const names[4] = {
    "London, England", "La Rochelle, France", "Seville, Spain", "Amsterdam, Netherlands"
  };
  return (n < 4) ? names[n] : "Europe";
}

static const char *nation_new_world_name(uint8_t n) {
  static const char *const names[4] = {
    "New England", "New France", "New Spain", "New Netherlands"
  };
  return (n < 4) ? names[n] : "New World";
}

static const char *cargo_name(int c) {
  static const char *const names[16] = {
    "Food", "Sugar", "Tobacco", "Cotton", "Furs", "Lumber", "Ore", "Silver",
    "Horses", "Rum", "Cigars", "Cloth", "Coats", "Trade", "Tools", "Muskets"
  };
  return (c >= 0 && c < 16) ? names[c] : "?";
}

static const char *terrain_name_for(uint8_t raw_tile) {
  uint8_t base = raw_tile & 0x1Fu;
  static const char *const open_names[8] = {
    "Tundra", "Desert", "Plains", "Prairie", "Grassland", "Savannah", "Marsh", "Swamp"
  };
  static const char *const forest_names[8] = {
    "Boreal Forest", "Scrub Forest", "Mixed Forest", "Broadleaf",
    "Conifer", "Tropical", "Wetland", "Rain Forest"
  };
  if (base == 25) return "Ocean";
  if (base == 26) return "High Seas";
  if (base == 24) return "Arctic";
  if ((raw_tile & 0xA0u) == 0xA0u) return "Mountains";
  if (raw_tile & 0x20u) return "Hills";
  if (base >= 8 && base < 24) return forest_names[base & 7u];
  return open_names[base & 7u];
}

static const char *order_name_for(uint8_t order) {
  switch (order) {
    case 0: return "No Orders";
    case 1: return "Sentry";
    case 2: return "Trade Route";
    case 3: return "Go To";
    case 5: return "Fortifying";
    case 6: return "Fortified";
    case 8: return "Plowing";
    case 9: return "Building Road";
    default: return "Active";
  }
}

static char order_badge_char(uint8_t order) {
  switch (order) {
    case 1: return 'S';
    case 2: return 'T';
    case 3: return 'G';
    case 5:
    case 6: return 'F';
    case 8: return 'P';
    case 9: return 'R';
    default: return '-';
  }
}

static const char *const g_father_names[25] = {
  "Adam Smith", "Jakob Fugger", "Peter Minuit", "Peter Stuyvesant", "Jan de Witt",
  "Ferdinand Magellan", "Francisco Coronado", "Hernando de Soto", "Henry Hudson", "Sieur De La Salle",
  "Hernan Cortes", "George Washington", "Paul Revere", "Francis Drake", "John Paul Jones",
  "Thomas Jefferson", "Pocahontas", "Thomas Paine", "Simon Bolivar", "Benjamin Franklin",
  "William Brewster", "William Penn", "Jean de Brebeuf", "Juan de Sepulveda", "Bartolome de las Casas"
};

static const char *const g_father_desc[25] = {
  "Factories produce 1.5 goods per raw unit.",
  "All European boycotts are lifted.",
  "Native land is acquired at no cost.",
  "Custom House may be constructed.",
  "Trade with foreign colonies is enabled.",
  "Ships gain +1 move; Europe voyage faster.",
  "Reveals all existing European colonies.",
  "All rumors positive; extended land sight.",
  "Fur trappers double output in colonies.",
  "All colonies >=3 pop get a Stockade.",
  "Conquered villages yield abundant treasure.",
  "Soldiers promoted after combat victory.",
  "Colonists auto-arm from musket stocks.",
  "Privateers gain +50% combat strength.",
  "Adds a free Frigate to your colonial navy.",
  "Statesmen produce +50% Liberty Bells.",
  "Reduces tension with all Indian nations.",
  "Liberty Bells increased by current tax rate.",
  "Sons of Liberty membership +20% globally.",
  "European wars no longer spill over here.",
  "Choose recruits from European docks.",
  "Cross production increased by +50%.",
  "All Missionaries function as Experts.",
  "Increases chance of Indian conversion.",
  "All Indian converts become Free Colonists."
};

static int unit_icon_sprite(const struct Unit *u) {
  uint8_t t = u->type;
  int8_t p = (int8_t)u->profession;
  switch (t) {
    case 0:
      if (p == 25) return 0x6B;
      if (p == 26) return 0x6C;
      if (p == 27) return 0x43;
      if (p >= 0 && p < 20) return p + 82;
      return 0x65;
    case 1: return (p == 21) ? 0x3C : 0x4B;
    case 2: return (p == 20) ? 0x3B : 0x4A;
    case 3: return (p == 24) ? 0x3E : 0x4E;
    case 4: return (p == 21) ? 0x3C : 0x4D;
    case 5: return (p == 22) ? 0x3D : 0x4C;
    case 6: return 126;
    case 7: return 127;
    case 8: return 129;
    case 9: return 130;
    case 10: return 68;
    case 11: return (u->flags & 0x80u) ? 0x42 : 9;
    case 12: return 10;
    case 13: return 6;
    case 14: return 7;
    case 15: return 8;
    case 16: return 15;
    case 17: return 16;
    case 18: return 17;
    case 19: return 110;
    case 20: return 111;
    case 21: return 112;
    case 22: return 113;
    default: return 0x65;
  }
}

/* Authentic compact 6x8 DOS nation shield badge inside the 16x16 tile (matches 04-map.png) */
static void draw_unit_shield(int x, int y, uint8_t nat, uint8_t order, int clip_x1) {
  uint8_t fill = (nat < 4) ? g_col.nation[nat] : g_col.light_wood;
  char ch = order_badge_char(order);
  if (x + 6 > clip_x1 || x < 0 || y < 8 || y + 8 > DOS_VGA_H) return;
  dos_vga_fill_rect(x, y, 6, 8, fill);
  dos_vga_draw_rect(x, y, 6, 8, g_col.black);
  if (ch == '-') {
    /* Authentic 3px centered dash (never spans border-to-border!) */
    dos_vga_draw_hline(x + 2, y + 4, 2, g_col.black);
  } else {
    char s[2];
    s[0] = ch;
    s[1] = '\0';
    draw_text_tiny(x + 1, y + 1, s, g_col.black);
  }
}

/* ── Map Rendering (Authentic 16x16 Terrain + PHYS0.SS + Bonus Resources + ICONS.SS) ── */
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
  if (base == 24) return g_col.white;
  if (base >= 8 && base < 24) return find_nearest_pal(42, 92, 36);
  switch (base & 7u) {
    case 0: return find_nearest_pal(126, 138, 120);
    case 1: return find_nearest_pal(194, 174, 114);
    case 2: return find_nearest_pal(142, 154, 72);
    case 3: return find_nearest_pal(168, 162, 82);
    case 4: return find_nearest_pal(92, 152, 66);
    case 5: return find_nearest_pal(118, 158, 72);
    case 6: return find_nearest_pal(88, 122, 96);
    default:return find_nearest_pal(74, 112, 84);
  }
}

static int terrain_base_sprite_id(uint8_t raw_tile) {
  uint8_t base = raw_tile & 0x1Fu;
  if (base == 25) return 11; /* Ocean */
  if (base == 26) return 12; /* High Seas */
  if (base == 24) return 10; /* Arctic */
  /* Desert forest uses sprite 18? Fallback safely to desert(2) if count < 18 */
  if (base >= 8 && base < 24 && (base & 7u) == 1 && g_assets.terrain_ss.count >= 18) {
    return 18;
  }
  return (int)(base & 7u) + 1; /* 1..8: Tundra..Swamp */
}

static int neighbor_mask_4(int x, int y, uint8_t mask, int mode) {
  static const int dx[4] = { 1, -1, 0, 0 }; /* E=1, W=2, S=4, N=8 (exact ovl_21 feature_neighbor_mask) */
  static const int dy[4] = { 0, 0, 1, -1 };
  int m = 0, d;
  for (d = 0; d < 4; ++d) {
    int nx = x + dx[d], ny = y + dy[d];
    uint8_t nt;
    if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
    nt = get_tile_data((uint8_t)nx, (uint8_t)ny);
    if (mode == 0) {
      uint8_t b = nt & 0x1Fu;
      if (b >= 8 && b < 24) m |= (1 << d);
    } else if (mode == 1) {
      if ((nt & 0xA0u) == mask) m |= (1 << d);
    } else if (mode == 2) {
      if ((nt & 0x40u) != 0 || (nt & 0x1Fu) == 25 || (nt & 0x1Fu) == 26) m |= (1 << d);
    }
  }
  return m;
}

/* Exact port of ovl_21_map_renderer.c::compute_coast_adjacency + paint_map_tile */
static void render_map_tile(int tx, int ty, int px, int py,
                            int clip_x0, int clip_y0, int clip_x1, int clip_y1) {
  static const int dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
  static const int dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
  static const int dx4[4] = { 0, 1, 0, -1 };
  static const int dy4[4] = { -1, 0, 1, 0 };
  uint8_t td, feat, base;
  int is_water;
  uint8_t coast_quads[4] = { 0, 0, 0, 0 };
  uint8_t land_mask = 0;
  int coast_count = 0;
  uint8_t adj_land_td = 4; /* Grassland fallback */

  if (tx < 0 || ty < 0 || tx >= (int)map_size_x || ty >= (int)map_size_y) {
    dos_vga_fill_rect(px, py, TILE_PX, TILE_PX, g_col.black);
    return;
  }
  td = (uint8_t)get_tile_data((uint8_t)tx, (uint8_t)ty);
  feat = (uint8_t)screen_read_b((uint8_t)tx, (uint8_t)ty);
  base = td & 0x1Fu;
  is_water = (base == 25 || base == 26);

  /* 1. Compute 8-way coastline adjacency for water tiles (exact ovl_21 logic) */
  if (is_water && g_assets.terrain_ss.loaded && g_assets.phys_ss.loaded) {
    int dir;
    for (dir = 0; dir < 8; ++dir) {
      int nx = tx + dx8[dir], ny = ty + dy8[dir];
      uint8_t nt, nb;
      if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
      nt = get_tile_data((uint8_t)nx, (uint8_t)ny);
      nb = nt & 0x1Fu;
      if (nb == 25 || nb == 26) continue;
      land_mask |= (uint8_t)(1u << dir);
      ++coast_count;
      if (dir & 1) {
        int quad = ((dir + 1) & 6) >> 1;
        coast_quads[quad] |= 2u;
      } else {
        int q1 = dir >> 1;
        int q2 = (q1 + 1) & 3;
        adj_land_td = (nb < 24) ? (nb & 7u) : nb;
        coast_quads[q1] |= 4u;
        coast_quads[q2] |= 1u;
      }
    }
  }

  /* 2. Pure open water tile (no land neighbors) */
  if (is_water && coast_count == 0) {
    if (g_assets.terrain_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.terrain_ss, terrain_base_sprite_id(td), px, py,
                          clip_x0, clip_y0, clip_x1, clip_y1);
      /* Ocean <-> High Seas soft cardinal transition */
      if (g_assets.phys_ss.loaded) {
        int dir;
        for (dir = 0; dir < 4; ++dir) {
          int nx = tx + dx4[dir], ny = ty + dy4[dir];
          uint8_t nb;
          if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
          nb = get_tile_data((uint8_t)nx, (uint8_t)ny) & 0x1Fu;
          if ((nb == 25 || nb == 26) && nb < base) {
            dos_ss_blit_clipped(&g_assets.phys_ss, 105 + dir, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
            dos_ss_blit_masked_zero(&g_assets.terrain_ss, terrain_base_sprite_id(nb), px, py,
                                    clip_x0, clip_y0, clip_x1, clip_y1);
          }
        }
      }
    } else {
      dos_vga_fill_rect(px, py, TILE_PX, TILE_PX, terrain_fallback_color(td));
    }
    /* Open-water bonus fishery (exact ovl_21: 90 + resource_kind!) */
    if (g_assets.phys_ss.loaded) {
      int16_t res = get_tile_resource_type((int16_t)tx, (int16_t)ty);
      if (res >= 0 && 90 + res <= g_assets.phys_ss.count) {
        dos_ss_blit_clipped(&g_assets.phys_ss, 90 + res, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
      }
    }
    return;
  }

  /* 3. Base land terrain (or adjacent land terrain beneath a coastal water tile!) */
  {
    uint8_t draw_td = is_water ? adj_land_td : td;
    if (g_assets.terrain_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.terrain_ss, terrain_base_sprite_id(draw_td), px, py,
                          clip_x0, clip_y0, clip_x1, clip_y1);
    } else {
      dos_vga_fill_rect(px, py, TILE_PX, TILE_PX, terrain_fallback_color(draw_td));
    }
  }

  /* 4. Cardinal land-to-land soft terrain transitions (exact ovl_21: 105 + dir + masked zero!) */
  if (!is_water && g_assets.terrain_ss.loaded && g_assets.phys_ss.loaded) {
    uint8_t self_base = (base < 24) ? (base & 7u) : base;
    int dir;
    for (dir = 0; dir < 4; ++dir) {
      int nx = tx + dx4[dir], ny = ty + dy4[dir];
      uint8_t nb, nbase;
      if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
      nb = get_tile_data((uint8_t)nx, (uint8_t)ny) & 0x1Fu;
      if (nb == 25 || nb == 26) continue;
      nbase = (nb < 24) ? (nb & 7u) : nb;
      if (nbase < self_base) {
        dos_ss_blit_clipped(&g_assets.phys_ss, 105 + dir, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
        dos_ss_blit_masked_zero(&g_assets.terrain_ss, terrain_base_sprite_id(nbase), px, py,
                                clip_x0, clip_y0, clip_x1, clip_y1);
      }
    }
  }

  /* 5. Land physical overlays (exact 1-based ovl_21 PHYS0.SS indices!) */
  if (!is_water) {
    if (g_assets.phys_ss.loaded) {
      if (base >= 8 && base < 24 && (base & 7u) != 1) {
        int fm = neighbor_mask_4(tx, ty, 0, 0);
        dos_ss_blit_clipped(&g_assets.phys_ss, 65 + fm, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
      }
      if (feat & 0x40u) {
        dos_ss_blit_clipped(&g_assets.phys_ss, 0x96, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
      }
      if (td & 0x20u) {
        uint8_t hm_bits = td & 0xA0u;
        int hm = neighbor_mask_4(tx, ty, hm_bits, 1);
        dos_ss_blit_clipped(&g_assets.phys_ss, ((td & 0x80u) ? 33 : 49) + hm, px, py,
                            clip_x0, clip_y0, clip_x1, clip_y1);
      }
      if (td & 0x40u) {
        int rm = neighbor_mask_4(tx, ty, 0x40u, 2);
        if (rm == 0) rm = 15;
        dos_ss_blit_clipped(&g_assets.phys_ss, ((td & 0x80u) ? 1 : 17) + rm, px, py,
                            clip_x0, clip_y0, clip_x1, clip_y1);
      }
      /* Bonus land resources (90 + resource_kind) and Lost City Rumors (104) */
      {
        int16_t res = get_tile_resource_type((int16_t)tx, (int16_t)ty);
        if (res >= 0 && 90 + res <= g_assets.phys_ss.count) {
          dos_ss_blit_clipped(&g_assets.phys_ss, 90 + res, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
        }
        if (check_tile_has_rumor((uint8_t)tx, (uint8_t)ty) != 0) {
          dos_ss_blit_clipped(&g_assets.phys_ss, 104, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
        }
      }
      /* Roads: exact ovl_21 (81 = isolated road, 82 + dir = connected road segments) */
      if (feat & 0x08u) {
        int rdm = 0, dir;
        for (dir = 0; dir < 8; ++dir) {
          int nx = tx + dx8[dir], ny = ty + dy8[dir];
          if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
          if ((screen_read_b((uint8_t)nx, (uint8_t)ny) & 0x0Au) != 0) rdm |= (1 << dir);
        }
        if (rdm == 0) {
          dos_ss_blit_clipped(&g_assets.phys_ss, 81, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
        } else {
          for (dir = 0; dir < 8; ++dir) {
            if (rdm & (1 << dir)) {
              dos_ss_blit_clipped(&g_assets.phys_ss, 82 + dir, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
            }
          }
        }
      }
    } else {
      if (td & 0x20u) dos_vga_fill_rect(px + 4, py + 5, 8, 6, (td & 0x80u) ? g_col.gray : g_col.light_wood);
      if (td & 0x40u) dos_vga_draw_vline(px + 8, py, TILE_PX, g_col.blue);
      if (feat & 0x40u) dos_vga_draw_hline(px + 2, py + 12, 12, g_col.gold);
      if (feat & 0x08u) dos_vga_draw_hline(px, py + 8, TILE_PX, g_col.cream);
    }
    return;
  }

  /* 6. Rounded coastal water stencil + masked ocean fill (exact ovl_21 lines 2542-2655!) */
  if (g_assets.phys_ss.loaded && g_assets.terrain_ss.loaded) {
    int coast_corner = -1;
    if ((land_mask & 0xDDu) == 0xC1u) coast_corner = 0;
    else if ((land_mask & 0x77u) == 0x07u) coast_corner = 1;
    else if ((land_mask & 0x77u) == 0x70u) coast_corner = 2;
    else if ((land_mask & 0xDDu) == 0x1Cu) coast_corner = 3;

    if (coast_corner >= 0) {
      dos_ss_blit_clipped(&g_assets.phys_ss, 0x97 + coast_corner, px, py,
                          clip_x0, clip_y0, clip_x1, clip_y1);
    } else {
      static const int qox[4] = { 0, 8, 8, 0 };
      static const int qoy[4] = { 0, 0, 8, 8 };
      int qi;
      for (qi = 0; qi < 4; ++qi) {
        int sp = 109 + ((int)coast_quads[qi] << 2) + qi;
        dos_ss_blit_clipped(&g_assets.phys_ss, sp, px + qox[qi], py + qoy[qi],
                            clip_x0, clip_y0, clip_x1, clip_y1);
      }
    }
    /* Replace ONLY color-0 coastline stencil pixels with ocean texture */
    dos_ss_blit_masked_zero(&g_assets.terrain_ss, terrain_base_sprite_id(td), px, py,
                            clip_x0, clip_y0, clip_x1, clip_y1);

    /* River mouths emptying into coastal water (exact ovl_21 lines 2606-2653) */
    if (td & 0xC0u) {
      int mouth_base = (td & 0x80u) ? 0x8D : 0x91;
      int dir;
      for (dir = 0; dir < 4; ++dir) {
        int nx = tx + dx4[dir], ny = ty + dy4[dir];
        uint8_t nt, nb;
        if (nx < 0 || ny < 0 || nx >= (int)map_size_x || ny >= (int)map_size_y) continue;
        nt = get_tile_data((uint8_t)nx, (uint8_t)ny);
        nb = nt & 0x1Fu;
        if ((nt & 0x40u) != 0 && nb != 25 && nb != 26) {
          dos_ss_blit_clipped(&g_assets.phys_ss, mouth_base + dir, px, py,
                              clip_x0, clip_y0, clip_x1, clip_y1);
        }
      }
    }
    /* Coastal water bonus fishery (exact ovl_21: 90 + resource_kind!) */
    {
      int16_t res = get_tile_resource_type((int16_t)tx, (int16_t)ty);
      if (res >= 0 && 90 + res <= g_assets.phys_ss.count) {
        dos_ss_blit_clipped(&g_assets.phys_ss, 90 + res, px, py, clip_x0, clip_y0, clip_x1, clip_y1);
      }
    }
  }
}

static void render_map_viewport(const NativeEngine *eng, int cam_x, int cam_y, uint32_t frame_cnt, int show_grid) {
  int r, c, i;
  int clip_x1 = SIDEBAR_X;
  int clip_y1 = DOS_VGA_H;

  for (r = 0; r < MAP_ROWS; ++r) {
    int ty = cam_y + r;
    int py = MAP_VIEW_Y + r * TILE_PX;
    for (c = 0; c < MAP_COLS; ++c) {
      int tx = cam_x + c;
      int px = MAP_VIEW_X + c * TILE_PX;
      render_map_tile(tx, ty, px, py, MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      if (show_grid) {
        dos_vga_draw_hline(px, py, TILE_PX, g_col.dark_gray);
        dos_vga_draw_vline(px, py, TILE_PX, g_col.dark_gray);
      }
    }
  }

  /* Native Villages */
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

  /* Colonies (with authentic outlined colony names like 04-map.png) */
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
    } else {
      dos_vga_fill_rect(sx + 1, sy + 2, 14, 12, g_col.nation[nat]);
      dos_vga_draw_rect(sx + 1, sy + 2, 14, 12, g_col.white);
    }
    snprintf(pop_str, sizeof(pop_str), "%d", (int)Colony[i].population);
    draw_text_outlined(sx + 6, sy + 5, pop_str, g_col.white);
    if (sy + 15 < DOS_VGA_H - 7) {
      char cname[18];
      int nw, nx;
      strncpy(cname, (const char *)Colony[i].name, 16);
      cname[16] = '\0';
      nw = dos_font_measure(ui_font(), cname);
      nx = sx + 8 - nw / 2;
      if (nx < 2) nx = 2;
      if (nx + nw > SIDEBAR_X - 2) nx = SIDEBAR_X - 2 - nw;
      draw_text_outlined(nx, sy + 15, cname, g_col.white);
    }
  }

  /* Units on Map (skip land passengers carried aboard ships on ocean tiles!) */
  for (i = 0; i < (int)unit_count && i < DOS_MAX_UNITS; ++i) {
    int sx, sy;
    uint8_t nat;
    if (Unit[i].x >= map_size_x || Unit[i].y >= map_size_y) continue;
    if (i == eng->selected_unit) continue;
    if ((Unit[i].type < 13 || Unit[i].type > 18) &&
        check_tile_is_ocean(Unit[i].x, Unit[i].y) != 0) continue;
    sx = ((int)Unit[i].x - cam_x) * TILE_PX + MAP_VIEW_X;
    sy = ((int)Unit[i].y - cam_y) * TILE_PX + MAP_VIEW_Y;
    if (sx < -16 || sy < MAP_VIEW_Y - 16 || sx >= SIDEBAR_X || sy >= DOS_VGA_H) continue;
    nat = Unit[i].owner & 0x0Fu;
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.icons_ss, unit_icon_sprite(&Unit[i]), sx, sy,
                          MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
      if (nat < 4) draw_unit_shield(sx + 9, sy + 2, nat, Unit[i].order, clip_x1);
    } else {
      uint8_t col = (nat < 4) ? g_col.nation[nat] : g_col.light_wood;
      dos_vga_fill_rect(sx + 3, sy + 3, 10, 10, col);
      dos_vga_draw_rect(sx + 3, sy + 3, 10, 10, g_col.black);
    }
  }

  /* Active Unit: authentic 1994 DOS blinking unit (no square white box!) */
  if (eng->selected_unit >= 0 && eng->selected_unit < (int)unit_count) {
    const struct Unit *u = &Unit[eng->selected_unit];
    if (u->x < map_size_x && u->y < map_size_y) {
      int sx = ((int)u->x - cam_x) * TILE_PX + MAP_VIEW_X;
      int sy = ((int)u->y - cam_y) * TILE_PX + MAP_VIEW_Y;
      uint8_t nat = u->owner & 0x0Fu;
      int blink_on = ((frame_cnt / 8) % 3) != 2; /* Visible 2/3 of cycle, blinks off 1/3 like DOS */
      if (blink_on && sx >= MAP_VIEW_X && sy >= MAP_VIEW_Y && sx < SIDEBAR_X && sy < DOS_VGA_H) {
        if (g_assets.icons_ss.loaded) {
          dos_ss_blit_clipped(&g_assets.icons_ss, unit_icon_sprite(u), sx, sy,
                              MAP_VIEW_X, MAP_VIEW_Y, clip_x1, clip_y1);
          if (nat < 4) draw_unit_shield(sx + 9, sy + 2, nat, u->order, clip_x1);
        } else {
          dos_vga_fill_rect(sx + 3, sy + 3, 10, 10, g_col.nation[nat & 3u]);
          dos_vga_draw_rect(sx + 3, sy + 3, 10, 10, g_col.white);
        }
      }
    }
  }
}

/* ── Authentic DOS Right Wood Sidebar (matches 04-map.png) ── */
#define MINIMAP_X (SIDEBAR_X + 11)
#define MINIMAP_Y 9
#define MINIMAP_W 58
#define MINIMAP_H 40

static void render_sidebar(const NativeEngine *eng, const ColObservation *obs,
                           int cam_x, int cam_y, int auto_mode, const char *status_msg) {
  int mx, my, i;
  char buf[48];

  /* Authentic wood-grain panel + black left divider */
  draw_wood_rect(SIDEBAR_X, 8, SIDEBAR_W, DOS_VGA_H - 8);
  dos_vga_draw_vline(SIDEBAR_X, 8, DOS_VGA_H - 8, g_col.black);

  /* Minimap (58x40 aspect-fitted like real DOS 04-map.png) */
  dos_vga_draw_rect(MINIMAP_X - 1, MINIMAP_Y - 1, MINIMAP_W + 2, MINIMAP_H + 2, g_col.gold);
  for (my = 0; my < MINIMAP_H; ++my) {
    int ty = (my * (int)map_size_y) / MINIMAP_H;
    for (mx = 0; mx < MINIMAP_W; ++mx) {
      int tx = (mx * (int)map_size_x) / MINIMAP_W;
      uint8_t td = get_tile_data((uint8_t)tx, (uint8_t)ty);
      uint8_t b = td & 0x1Fu;
      uint8_t col;
      if (b == 26) col = g_col.dark_blue;
      else if (b == 25) col = g_col.blue;
      else if (b == 24) col = g_col.white;
      else if (td & 0x20u) col = g_col.light_wood;
      else col = g_col.land;
      dos_vga_put_pixel(MINIMAP_X + mx, MINIMAP_Y + my, col);
    }
  }
  for (i = 0; i < (int)colony_count && i < DOS_MAX_COLONIES; ++i) {
    int cx = ((int)Colony[i].x * MINIMAP_W) / (int)map_size_x;
    int cy = ((int)Colony[i].y * MINIMAP_H) / (int)map_size_y;
    dos_vga_fill_rect(MINIMAP_X + cx, MINIMAP_Y + cy, 2, 2, g_col.nation[Colony[i].nation & 3u]);
  }
  /* Crisp white viewport rectangle on minimap */
  {
    int vx = (cam_x * MINIMAP_W) / (int)map_size_x;
    int vy = (cam_y * MINIMAP_H) / (int)map_size_y;
    int vw = (MAP_COLS * MINIMAP_W) / (int)map_size_x;
    int vh = (MAP_ROWS * MINIMAP_H) / (int)map_size_y;
    if (vw < 4) vw = 4;
    if (vh < 4) vh = 4;
    dos_vga_draw_rect(MINIMAP_X + vx, MINIMAP_Y + vy, vw, vh, g_col.white);
  }

  /* Horizontal black divider below minimap */
  dos_vga_draw_hline(SIDEBAR_X + 1, 51, SIDEBAR_W - 1, g_col.black);

  /* Authentic DOS green text right on wood grain */
  snprintf(buf, sizeof(buf), "%s %u", (obs->turn & 1) ? "Autumn" : "Spring", (unsigned)obs->year);
  draw_text_sm(SIDEBAR_X + 4, 54, buf, g_col.menu_green);

  snprintf(buf, sizeof(buf), "Gold:%ld Tax:%u%%",
           (long)obs->treasury, (unsigned)Nation[eng->player_nation].tax_rate);
  draw_text_tiny(SIDEBAR_X + 4, 63, buf, g_col.menu_green);

  /* Active Unit Card (matches 04-map.png: icon+shield left, Moves/Locat right) */
  if (eng->selected_unit >= 0 && eng->selected_unit < (int)unit_count) {
    const struct Unit *u = &Unit[eng->selected_unit];
    uint8_t nat = u->owner & 0x0Fu;
    uint8_t td = (u->x < map_size_x && u->y < map_size_y) ? get_tile_data(u->x, u->y) : 25;
    int moves_left = (int)u->moves_spent;
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit(&g_assets.icons_ss, unit_icon_sprite(u), SIDEBAR_X + 3, 73);
      if (nat < 4) draw_unit_shield(SIDEBAR_X + 13, 74, nat, u->order, DOS_VGA_W);
    }
    snprintf(buf, sizeof(buf), "Moves: %d", moves_left > 0 ? moves_left : 1);
    draw_text_sm(SIDEBAR_X + 24, 73, buf, g_col.menu_green);
    snprintf(buf, sizeof(buf), "Loc:(%u,%u)", (unsigned)u->x, (unsigned)u->y);
    draw_text_tiny(SIDEBAR_X + 24, 82, buf, g_col.menu_green);

    snprintf(buf, sizeof(buf), "%s %s", nation_adj(nat), unit_type_name(u->type));
    draw_text_sm(SIDEBAR_X + 4, 93, buf, g_col.menu_green);
    draw_text_sm(SIDEBAR_X + 4, 102, order_name_for(u->order), g_col.yellow);
    snprintf(buf, sizeof(buf), "(%s)", terrain_name_for(td));
    draw_text_sm(SIDEBAR_X + 4, 111, buf, g_col.menu_green);

    if (obs->unit_hold_capacity > 0) {
      snprintf(buf, sizeof(buf), "Holds: %u/%u", (unsigned)obs->unit_holds_occupied, (unsigned)obs->unit_hold_capacity);
      draw_text_tiny(SIDEBAR_X + 4, 122, buf, g_col.cream);
    }
  } else {
    draw_text_sm(SIDEBAR_X + 4, 78, "End of Turn", g_col.yellow);
    draw_text_tiny(SIDEBAR_X + 4, 90, "Press SPACE", g_col.menu_green);
    draw_text_tiny(SIDEBAR_X + 4, 99, "for next turn", g_col.menu_green);
  }

  /* Colony & Rebel summary + status line at bottom of wood sidebar */
  dos_vga_draw_hline(SIDEBAR_X + 1, 150, SIDEBAR_W - 1, g_col.dark_wood);
  snprintf(buf, sizeof(buf), "Col:%u  Mil:%u", (unsigned)obs->owned_colonies, (unsigned)obs->military_units);
  draw_text_tiny(SIDEBAR_X + 4, 154, buf, g_col.menu_green);
  snprintf(buf, sizeof(buf), "SoL:%u%% %s", (unsigned)obs->global_rebel_pct,
           auto_mode ? "[AUTO]" : "");
  draw_text_tiny(SIDEBAR_X + 4, 163, buf, auto_mode ? g_col.yellow : g_col.menu_green);
  snprintf(buf, sizeof(buf), "Music:%s #%02d",
           dos_audio_is_muted() ? "OFF" : "ON",
           dos_audio_current_track() < 0 ? 0 : dos_audio_current_track());
  draw_text_tiny(SIDEBAR_X + 4, 173, buf, g_col.cream);
  if (status_msg && status_msg[0]) {
    char short_s[16];
    strncpy(short_s, status_msg, 15);
    short_s[15] = '\0';
    draw_text_tiny(SIDEBAR_X + 4, 184, short_s, g_col.yellow);
  }
}

/* ── Authentic DOS Wood Top Menu Bar & Clickable Dropdown Menus (matches 05-view-menu.png) ── */
typedef struct {
  const char *label;
  int x;
  int w;
  int hot_idx;
} MenuHeader;

static const MenuHeader g_menu_headers[6] = {
  { "GAME",          10, 30, 0 },
  { "VIEW",          44, 28, 0 },
  { "ORDERS",        76, 36, 0 },
  { "REPORTS",      116, 38, 0 },
  { "TRADE",        158, 32, 0 },
  { "COLONIZOPEDIA",252, 66, 0 }
};

typedef struct {
  const char *label;
  int hot_idx;
  int action_id; /* 0 = separator line */
} MenuItem;

enum {
  ACT_NONE = 0,
  ACT_NEW_1492, ACT_NEW_QUICK, ACT_TOGGLE_AUTO, ACT_TOGGLE_MUSIC, ACT_NEXT_TRACK, ACT_TEST_SFX, ACT_QUIT,
  ACT_VIEW_EUROPE, ACT_VIEW_COLONY, ACT_VIEW_CENTER, ACT_VIEW_GRID,
  ACT_ORD_BUILD, ACT_ORD_PLOW, ACT_ORD_ROAD, ACT_ORD_FORTIFY, ACT_ORD_ARM, ACT_ORD_JOIN, ACT_ORD_LOAD, ACT_ORD_UNLOAD, ACT_ORD_ENDTURN,
  ACT_REP_CONGRESS, ACT_REP_COLONIES, ACT_REP_FOREIGN, ACT_REP_INDEP,
  ACT_TRD_EUROPE, ACT_TRD_ROUTE
};

static const MenuItem g_menu_game[] = {
  { "New 1492 World",    0, ACT_NEW_1492 },
  { "Quick-Start Game",  0, ACT_NEW_QUICK },
  { NULL,                0, ACT_NONE },
  { "Autoplayer Watch",  0, ACT_TOGGLE_AUTO },
  { "Toggle Music   M",  7, ACT_TOGGLE_MUSIC },
  { "Next Track     ]",  0, ACT_NEXT_TRACK },
  { "Test Sound FX  X",  5, ACT_TEST_SFX },
  { NULL,                0, ACT_NONE },
  { "Quit to Desktop",   0, ACT_QUIT }
};

static const MenuItem g_menu_view[] = {
  { "European Status E", 0, ACT_VIEW_EUROPE },
  { "Open Colony     C", 5, ACT_VIEW_COLONY },
  { NULL,                0, ACT_NONE },
  { "Center on Unit",    0, ACT_VIEW_CENTER },
  { "Toggle Map Grid",   7, ACT_VIEW_GRID }
};

static const MenuItem g_menu_orders[] = {
  { "Build Colony    B", 0, ACT_ORD_BUILD },
  { "Plow / Clear    P", 0, ACT_ORD_PLOW },
  { "Build Road      R", 6, ACT_ORD_ROAD },
  { "Fortify         F", 0, ACT_ORD_FORTIFY },
  { NULL,                0, ACT_NONE },
  { "Arm / Mount     A", 0, ACT_ORD_ARM },
  { "Join Colony     J", 0, ACT_ORD_JOIN },
  { "Load Cargo      L", 0, ACT_ORD_LOAD },
  { "Unload Cargo    U", 0, ACT_ORD_UNLOAD },
  { NULL,                0, ACT_NONE },
  { "End Turn      SPC", 0, ACT_ORD_ENDTURN }
};

static const MenuItem g_menu_reports[] = {
  { "Continental Congress", 0, ACT_REP_CONGRESS },
  { "Colony Advisor",       7, ACT_REP_COLONIES },
  { "Foreign Affairs",      0, ACT_REP_FOREIGN },
  { NULL,                   0, ACT_NONE },
  { "Declare Independence", 0, ACT_REP_INDEP }
};

static const MenuItem g_menu_trade[] = {
  { "European Market E", 0, ACT_TRD_EUROPE },
  { "Auto Trade RouteT", 5, ACT_TRD_ROUTE }
};

static void get_menu_items(int menu_idx, const MenuItem **out_items, int *out_count) {
  switch (menu_idx) {
    case 0: *out_items = g_menu_game;    *out_count = (int)(sizeof(g_menu_game) / sizeof(g_menu_game[0])); break;
    case 1: *out_items = g_menu_view;    *out_count = (int)(sizeof(g_menu_view) / sizeof(g_menu_view[0])); break;
    case 2: *out_items = g_menu_orders;  *out_count = (int)(sizeof(g_menu_orders) / sizeof(g_menu_orders[0])); break;
    case 3: *out_items = g_menu_reports; *out_count = (int)(sizeof(g_menu_reports) / sizeof(g_menu_reports[0])); break;
    case 4: *out_items = g_menu_trade;   *out_count = (int)(sizeof(g_menu_trade) / sizeof(g_menu_trade[0])); break;
    default: *out_items = NULL;          *out_count = 0; break;
  }
}

static void render_menu_bar(int open_menu) {
  int i;
  draw_wood_rect(0, 0, DOS_VGA_W, 8);
  dos_vga_draw_hline(0, 7, DOS_VGA_W, g_col.black);
  for (i = 0; i < 6; ++i) {
    if (open_menu == i) {
      dos_vga_fill_rect(g_menu_headers[i].x - 2, 0, g_menu_headers[i].w, 7, g_col.wood_sel);
    }
    draw_hotkey_text(g_menu_headers[i].x, 1, g_menu_headers[i].label,
                     g_menu_headers[i].hot_idx, g_col.menu_green, g_col.yellow);
  }
}

static void dropdown_geometry(int menu_idx, int *dx, int *dy, int *dw, int *dh) {
  const MenuItem *items = NULL;
  int cnt = 0, i, h = 6;
  get_menu_items(menu_idx, &items, &cnt);
  *dx = g_menu_headers[menu_idx].x - 2;
  *dy = 8;
  *dw = 104;
  for (i = 0; i < cnt; ++i) {
    h += items[i].label ? 9 : 4;
  }
  *dh = h;
  if (*dx + *dw > DOS_VGA_W - 2) *dx = DOS_VGA_W - 2 - *dw;
}

static void render_dropdown_menu(int menu_idx, const DosMouseState *mouse) {
  const MenuItem *items = NULL;
  int cnt = 0, dx, dy, dw, dh, i, cy;
  if (menu_idx < 0 || menu_idx >= 5) return;
  get_menu_items(menu_idx, &items, &cnt);
  dropdown_geometry(menu_idx, &dx, &dy, &dw, &dh);
  draw_wood_dialog(dx, dy, dw, dh);
  cy = dy + 3;
  for (i = 0; i < cnt; ++i) {
    if (!items[i].label) {
      dos_vga_draw_hline(dx + 2, cy + 1, dw - 4, g_col.dark_green);
      cy += 4;
    } else {
      int hov = (mouse->x >= dx + 2 && mouse->x < dx + dw - 2 && mouse->y >= cy && mouse->y < cy + 9);
      if (hov) {
        dos_vga_fill_rect(dx + 2, cy, dw - 4, 9, g_col.wood_sel);
      }
      draw_hotkey_text(dx + 5, cy + 1, items[i].label, items[i].hot_idx,
                       hov ? g_col.yellow : g_col.menu_green, g_col.yellow);
      cy += 9;
    }
  }
}

static int hit_test_dropdown(int menu_idx, int mx, int my) {
  const MenuItem *items = NULL;
  int cnt = 0, dx, dy, dw, dh, i, cy;
  if (menu_idx < 0 || menu_idx >= 5) return ACT_NONE;
  get_menu_items(menu_idx, &items, &cnt);
  dropdown_geometry(menu_idx, &dx, &dy, &dw, &dh);
  if (mx < dx || mx >= dx + dw || my < dy || my >= dy + dh) return ACT_NONE;
  cy = dy + 3;
  for (i = 0; i < cnt; ++i) {
    if (!items[i].label) {
      cy += 4;
    } else {
      if (my >= cy && my < cy + 9) return items[i].action_id;
      cy += 9;
    }
  }
  return ACT_NONE;
}

/* ── Full-Bleed Authentic Europe Harbor Screen (matches 06-european-status.png) ── */
static void render_europe_screen(const NativeEngine *eng, const ColObservation *obs,
                                 const DosMouseState *mouse, const char *status_msg) {
  char buf[80];
  int c, i;

  /* 1. Full-bleed EUROPE.PIK harbor sky, town & pier */
  if (g_assets.europe_pik.loaded) {
    dos_pik_blit(&g_assets.europe_pik, 0, 8);
  } else {
    dos_vga_fill_rect(0, 8, DOS_VGA_W, 118, g_col.light_blue);
    dos_vga_fill_rect(0, 126, DOS_VGA_W, 52, g_col.ocean);
  }

  /* 2. Authentic wood top status bar (matches 06-european-status.png) */
  draw_wood_rect(0, 0, DOS_VGA_W, 8);
  dos_vga_draw_hline(0, 7, DOS_VGA_W, g_col.black);
  snprintf(buf, sizeof(buf), "%s. %s, %u. Tax: %u%%  Gold: %ld",
           nation_port_name(eng->player_nation),
           (obs->turn & 1) ? "Autumn" : "Spring", (unsigned)obs->year,
           (unsigned)Nation[eng->player_nation].tax_rate, (long)obs->treasury);
  {
    int tw = dos_font_measure(ui_font(), buf);
    draw_text_sm((DOS_VGA_W - tw) / 2, 1, buf, g_col.menu_green);
  }

  /* 3. Three clickable right-side action buttons (RECRUIT / PURCHASE / TRAIN / SAIL) */
  draw_blue_button(278, 86, 40, 11, "RECRUIT",  0, mouse->x >= 278 && mouse->y >= 86 && mouse->y < 97);
  draw_blue_button(278, 98, 40, 11, "PURCHASE", 0, mouse->x >= 278 && mouse->y >= 98 && mouse->y < 109);
  draw_blue_button(278, 110, 40, 11, "TRAIN",   0, mouse->x >= 278 && mouse->y >= 110 && mouse->y < 121);
  draw_blue_button(278, 122, 40, 11, "SAIL",    0, mouse->x >= 278 && mouse->y >= 122 && mouse->y < 133);

  /* 4. Align directly onto EUROPE.PIK's authentic baked-in white harbor boxes */
  if (!g_assets.europe_pik.loaded) {
    dos_vga_draw_rect(2, 125, 69, 49, g_col.white);
    dos_vga_draw_rect(73, 125, 69, 49, g_col.white);
    dos_vga_draw_rect(144, 125, 79, 49, g_col.white);
  }
  draw_text_sm(8, 127, "Expected Soon", g_col.menu_green);
  draw_text_sm(88, 127, "Bound For", g_col.menu_green);
  draw_text_tiny(76, 134, nation_new_world_name(eng->player_nation), g_col.menu_green);
  draw_text_sm(155, 127, "Ships In Port", g_col.menu_green);

  /* Draw actual ships in Europe/high seas & waiting dock colonists */
  {
    int sx_port = 152, sx_bound = 78;
    for (i = 0; i < (int)unit_count && i < DOS_MAX_UNITS; ++i) {
      if ((Unit[i].owner & 0x0Fu) != eng->player_nation) continue;
      if (Unit[i].type >= 13 && Unit[i].type <= 18) {
        int in_eur = (Unit[i].x >= 200 || Unit[i].x >= map_size_x);
        if (in_eur && sx_port < 216 && g_assets.icons_ss.loaded) {
          dos_ss_blit(&g_assets.icons_ss, unit_icon_sprite(&Unit[i]), sx_port, 140);
          draw_unit_shield(sx_port + 10, 141, eng->player_nation, Unit[i].order, 230);
          sx_port += 20;
        } else if (!in_eur && sx_bound < 130 && g_assets.icons_ss.loaded) {
          dos_ss_blit(&g_assets.icons_ss, unit_icon_sprite(&Unit[i]), sx_bound, 142);
          draw_unit_shield(sx_bound + 10, 143, eng->player_nation, Unit[i].order, 142);
          sx_bound += 20;
        }
      }
    }
    /* Cargo crate slots in port box (matches 06-european-status.png) */
    for (i = 0; i < 6; ++i) {
      int bx = 148 + i * 13;
      dos_vga_fill_rect(bx, 161, 12, 11, g_col.light_wood);
      dos_vga_draw_rect(bx, 161, 12, 11, g_col.dark_wood);
    }
  }

  if (status_msg && status_msg[0]) {
    draw_text_outlined(6, 108, status_msg, g_col.yellow);
  }

  /* 5. Bottom 16-commodity market strip (y=177..199, matches 06-european-status.png) */
  dos_vga_fill_rect(0, 177, DOS_VGA_W, 23, g_col.dark_blue);
  for (c = 0; c < 16; ++c) {
    int gx = c * 19;
    int sell_p = (int)cargo_price_bytes[eng->player_nation][c];
    int hov = (mouse->y >= 177 && mouse->x >= gx && mouse->x < gx + 19);
    if (sell_p <= 0) sell_p = 2;
    dos_vga_fill_rect(gx, 178, 18, 21, hov ? g_col.blue : g_col.steel_blue);
    dos_vga_draw_rect(gx, 178, 18, 21, hov ? g_col.yellow : g_col.white);
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.icons_ss, 23 + c, gx + 2, 179, gx, 178, gx + 18, 193);
    }
    snprintf(buf, sizeof(buf), "%d/%d", sell_p, sell_p + 1);
    draw_text_tiny(gx + 1, 193, buf, g_col.black);
  }
  /* Authentic red Exit E button at bottom-right corner */
  {
    int hov = (mouse->x >= 304 && mouse->y >= 177);
    dos_vga_fill_rect(304, 178, 16, 21, hov ? g_col.red : g_col.dark_wood);
    dos_vga_draw_rect(304, 178, 16, 21, g_col.white);
    draw_text_tiny(305, 179, "Exit", g_col.white);
    draw_text_title(309, 188, "E", g_col.red);
  }
}

/* ── Authentic Colony View Screen (3x3 tile ring + COLONY.PIK + BUILDING.SS + Warehouse) ── */
static void render_colony_screen(const NativeEngine *eng, const DosMouseState *mouse, const char *status_msg) {
  const struct Colony *col;
  char buf[80];
  int c, rx, ry;
  if (eng->open_colony_idx < 0 || eng->open_colony_idx >= (int)colony_count) return;
  col = &Colony[eng->open_colony_idx];

  draw_wood_rect(0, 0, DOS_VGA_W, DOS_VGA_H);

  /* Top wood status bar */
  dos_vga_draw_hline(0, 7, DOS_VGA_W, g_col.black);
  {
    unsigned reb = col->rebel_divisor ? (unsigned)((col->rebel_dividend * 100u) / col->rebel_divisor) : 0u;
    if (reb > 100u) reb = 100u;
    snprintf(buf, sizeof(buf), "%s   Pop:%u   Hammers:%u   SoL:%u%%",
             (const char *)col->name, (unsigned)col->population, (unsigned)col->hammers, reb);
    draw_text_sm(6, 1, buf, g_col.yellow);
  }

  /* Left: Authentic 3x3 surrounding terrain grid (x=8, y=14, 48x48) */
  dos_vga_draw_rect(7, 13, 50, 50, g_col.gold);
  for (ry = -1; ry <= 1; ++ry) {
    for (rx = -1; rx <= 1; ++rx) {
      int tx = (int)col->x + rx;
      int ty = (int)col->y + ry;
      int px = 8 + (rx + 1) * 16;
      int py = 14 + (ry + 1) * 16;
      render_map_tile(tx, ty, px, py, 8, 14, 56, 62);
      if (rx == 0 && ry == 0 && g_assets.icons_ss.loaded) {
        dos_ss_blit_clipped(&g_assets.icons_ss, 1, px, py, 8, 14, 56, 62);
      }
    }
  }
  /* Draw colonists working on surrounding 8 tiles */
  if (g_assets.icons_ss.loaded) {
    static const int ring_dx[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const int ring_dy[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    for (c = 0; c < 8; ++c) {
      int8_t ci = col->tiles[c];
      if (ci >= 0 && ci < (int)col->population) {
        int px = 8 + (ring_dx[c] + 1) * 16;
        int py = 14 + (ring_dy[c] + 1) * 16;
        dos_ss_blit_clipped(&g_assets.icons_ss, 0x65, px, py, 8, 14, 56, 62);
      }
    }
  }

  /* Right: COLONY.PIK harbor/town sky & meadow + BUILDING.SS buildings */
  dos_vga_draw_rect(63, 13, 250, 52, g_col.black);
  if (g_assets.colony_pik.loaded) {
    dos_pik_blit_sub(&g_assets.colony_pik, 64, 14, 0, 0, 248, 50);
  } else {
    dos_vga_fill_rect(64, 14, 248, 50, g_col.light_blue);
  }
  if (g_assets.building_ss.loaded) {
    dos_ss_blit_clipped(&g_assets.building_ss, 1, 74, 18, 64, 14, 312, 64);
    if (col->buildings[0] & 1u) dos_ss_blit_clipped(&g_assets.building_ss, 4, 148, 16, 64, 14, 312, 64);
    if (col->buildings[0] & 8u) dos_ss_blit_clipped(&g_assets.building_ss, 8, 224, 18, 64, 14, 312, 64);
  }

  /* Middle-left action buttons + workforce panel */
  draw_blue_button(8, 68, 48, 12, "WORKERS", 0, mouse->x >= 8 && mouse->x < 56 && mouse->y >= 68 && mouse->y < 80);
  draw_blue_button(8, 83, 48, 12, "BUILD",   0, mouse->x >= 8 && mouse->x < 56 && mouse->y >= 83 && mouse->y < 95);

  /* Workforce & Buildings strip (y=68..172) */
  draw_wood_dialog(63, 68, 250, 104);
  draw_text_sm(70, 73, "Colonists & Garrison:", g_col.yellow);
  for (c = 0; c < (int)col->population && c < 11; ++c) {
    int cx = 70 + c * 20;
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit(&g_assets.icons_ss, 0x65, cx, 85);
    } else {
      dos_vga_fill_rect(cx, 87, 10, 12, g_col.cream);
    }
  }
  snprintf(buf, sizeof(buf), "Stockade: %s   Docks: %s   Warehouse: %s",
           (col->buildings[0] & 1u) ? "Yes" : "No",
           (col->buildings[0] & 8u) ? "Yes" : "No",
           (col->buildings[1] & 1u) ? "Yes" : "No");
  draw_text_sm(70, 112, buf, g_col.menu_green);
  if (status_msg && status_msg[0]) {
    draw_text_sm(70, 130, status_msg, g_col.yellow);
  } else {
    draw_text_tiny(70, 130, "(W) Optimize Workers  (Q) Queue Building", g_col.cream);
    draw_text_tiny(70, 141, "(ESC / Exit) Return to World Map", g_col.cream);
  }

  /* Bottom 16-commodity warehouse bar (y=177..199) */
  dos_vga_fill_rect(0, 177, DOS_VGA_W, 23, g_col.dark_blue);
  for (c = 0; c < 16; ++c) {
    int gx = c * 19;
    dos_vga_fill_rect(gx, 178, 18, 21, g_col.steel_blue);
    dos_vga_draw_rect(gx, 178, 18, 21, g_col.white);
    if (g_assets.icons_ss.loaded) {
      dos_ss_blit_clipped(&g_assets.icons_ss, 23 + c, gx + 2, 179, gx, 178, gx + 18, 193);
    }
    snprintf(buf, sizeof(buf), "%u", (unsigned)col->stock[c]);
    draw_text_tiny(gx + 2, 193, buf, g_col.black);
  }
  {
    int hov = (mouse->x >= 304 && mouse->y >= 177);
    dos_vga_fill_rect(304, 178, 16, 21, hov ? g_col.red : g_col.dark_wood);
    dos_vga_draw_rect(304, 178, 16, 21, g_col.white);
    draw_text_tiny(305, 179, "Exit", g_col.white);
    draw_text_title(309, 188, "E", g_col.red);
  }
}

/* ── Full Wood-Grain Reports & Encyclopedia of Colonization Modal (matches viceroy_008.png) ── */
typedef enum {
  MODAL_NONE = 0,
  MODAL_COLONIZOPEDIA,
  MODAL_CONGRESS,
  MODAL_COLONIES,
  MODAL_FOREIGN
} UiModalKind;

static void render_ui_modal(UiModalKind modal, const NativeEngine *eng, const ColObservation *obs,
                            int list_sel, const DosMouseState *mouse) {
  int i;
  char buf[80];
  if (modal == MODAL_NONE) return;

  draw_wood_rect(0, 0, DOS_VGA_W, DOS_VGA_H);
  dos_vga_draw_rect(0, 0, DOS_VGA_W, DOS_VGA_H, g_col.black);

  /* Top-right clickable (Exit) link (matches viceroy_008.png) */
  {
    int hov = (mouse->x >= 288 && mouse->y < 14);
    draw_text_sm(292, 4, "(Exit)", hov ? g_col.yellow : g_col.menu_green);
  }

  if (modal == MODAL_COLONIZOPEDIA) {
    const char *title = "ENCYCLOPEDIA OF COLONIZATION";
    int tw = dos_font_measure(&g_assets.font_np, title);
    draw_text_title((DOS_VGA_W - tw) / 2, 4, title, g_col.white);
    for (i = 0; i < 25; ++i) {
      int col = (i >= 20) ? 1 : 0;
      int row = (i >= 20) ? (i - 20) : i;
      int lx = col == 0 ? 8 : 132;
      int ly = 20 + row * 8;
      int sel = (i == list_sel);
      if (sel) dos_vga_fill_rect(lx - 2, ly - 1, 114, 8, g_col.wood_sel);
      draw_text_sm(lx, ly, g_father_names[i], sel ? g_col.yellow : g_col.menu_green);
    }
    if (list_sel >= 0 && list_sel < 25) {
      draw_wood_dialog(130, 74, 182, 110);
      draw_text_title(138, 82, g_father_names[list_sel], g_col.yellow);
      draw_text_sm(138, 98, get_nation_bit_flag(eng->player_nation, (uint8_t)list_sel)
                              ? "Status: IN CONGRESS" : "Status: Not Yet Elected",
                   g_col.cream);
      draw_text_wrapped(138, 114, 166, 9, g_father_desc[list_sel], g_col.white);
      draw_text_tiny(138, 168, "Up/Down or Click to browse  |  ESC to close", g_col.menu_green);
    }
  } else if (modal == MODAL_CONGRESS) {
    const char *title = "CONTINENTAL CONGRESS";
    int tw = dos_font_measure(&g_assets.font_np, title);
    int recruited = 0;
    draw_text_title((DOS_VGA_W - tw) / 2, 4, title, g_col.white);
    snprintf(buf, sizeof(buf), "Power: %s   Global Sons of Liberty: %u%%",
             nation_name(eng->player_nation), (unsigned)obs->global_rebel_pct);
    draw_text_sm(12, 20, buf, g_col.yellow);
    for (i = 0; i < 25; ++i) {
      int has = get_nation_bit_flag(eng->player_nation, (uint8_t)i) != 0;
      int lx = 12 + (i / 13) * 150;
      int ly = 36 + (i % 13) * 11;
      if (has) ++recruited;
      draw_text_sm(lx, ly, g_father_names[i], has ? g_col.yellow : g_col.dark_green);
    }
    snprintf(buf, sizeof(buf), "Founding Fathers Recruited: %d / 25", recruited);
    draw_text_sm(12, 184, buf, g_col.cream);
  } else if (modal == MODAL_COLONIES) {
    const char *title = "COLONY ADVISOR";
    int tw = dos_font_measure(&g_assets.font_np, title);
    int row = 0;
    draw_text_title((DOS_VGA_W - tw) / 2, 4, title, g_col.white);
    draw_text_sm(12, 20, "Click any colony to inspect it:", g_col.yellow);
    for (i = 0; i < (int)colony_count && i < DOS_MAX_COLONIES && row < 14; ++i) {
      if (Colony[i].nation != eng->player_nation) continue;
      {
        int ly = 34 + row * 11;
        unsigned reb = Colony[i].rebel_divisor ? (unsigned)((Colony[i].rebel_dividend * 100u) / Colony[i].rebel_divisor) : 0u;
        int hov = (mouse->y >= ly && mouse->y < ly + 10);
        if (hov) dos_vga_fill_rect(10, ly - 1, 300, 10, g_col.wood_sel);
        snprintf(buf, sizeof(buf), "%-14s  Pos:(%2u,%2u)  Pop:%2u  Ham:%3u  SoL:%3u%%",
                 (const char *)Colony[i].name, (unsigned)Colony[i].x, (unsigned)Colony[i].y,
                 (unsigned)Colony[i].population, (unsigned)Colony[i].hammers, reb > 100u ? 100u : reb);
        draw_text_sm(12, ly, buf, hov ? g_col.yellow : g_col.menu_green);
        ++row;
      }
    }
    if (row == 0) draw_text_sm(12, 40, "No colonies founded yet! Disembark and press B.", g_col.cream);
  } else if (modal == MODAL_FOREIGN) {
    const char *title = "FOREIGN AFFAIRS REPORT";
    int tw = dos_font_measure(&g_assets.font_np, title);
    draw_text_title((DOS_VGA_W - tw) / 2, 4, title, g_col.white);
    for (i = 0; i < 4; ++i) {
      int cols = 0, units = 0, k;
      int ly = 30 + i * 38;
      for (k = 0; k < (int)colony_count; ++k) if (Colony[k].nation == (uint8_t)i) ++cols;
      for (k = 0; k < (int)unit_count; ++k) if ((Unit[k].owner & 0x0Fu) == (uint8_t)i) ++units;
      draw_wood_dialog(16, ly, 288, 32);
      dos_vga_fill_rect(22, ly + 8, 12, 12, g_col.nation[i]);
      dos_vga_draw_rect(22, ly + 8, 12, 12, g_col.black);
      snprintf(buf, sizeof(buf), "%s%s", nation_name((uint8_t)i),
               (i == (int)eng->player_nation) ? " (YOU)" : " (AI)");
      draw_text_title(40, ly + 5, buf, g_col.yellow);
      snprintf(buf, sizeof(buf), "Colonies: %d   Units: %d   Tax: %u%%   Fathers: %u",
               cols, units, (unsigned)Nation[i].tax_rate, (unsigned)Nation[i].father_count);
      draw_text_sm(40, ly + 18, buf, g_col.menu_green);
    }
  }
}

/* ── Small In-Map Prompts (Landfall / Colony Name) ── */
static void render_map_prompts(const NativeEngine *eng) {
  if (eng->screen == COL_SCREEN_LANDFALL_PROMPT) {
    draw_wood_dialog(44, 62, 152, 56);
    draw_text_sm(52, 68, "MAKE LANDFALL?", g_col.yellow);
    draw_text_sm(52, 80, "Disembark colonists?", g_col.menu_green);
    if (eng->landfall_cursor == 0) dos_vga_fill_rect(50, 92, 140, 9, g_col.wood_sel);
    draw_text_sm(54, 93, "Cancel", eng->landfall_cursor == 0 ? g_col.yellow : g_col.menu_green);
    if (eng->landfall_cursor != 0) dos_vga_fill_rect(50, 102, 140, 9, g_col.wood_sel);
    draw_text_sm(54, 103, "Make Landfall (Enter)", eng->landfall_cursor != 0 ? g_col.yellow : g_col.menu_green);
  } else if (eng->screen == COL_SCREEN_COLONY_NAME) {
    draw_wood_dialog(40, 66, 160, 48);
    draw_text_sm(48, 72, "FOUND NEW COLONY", g_col.yellow);
    draw_text_sm(48, 86, "Press ENTER to accept", g_col.menu_green);
    draw_text_sm(48, 97, "the colonial charter!", g_col.cream);
  }
}

/* ── Authentic DOS Title Screen (matches 01-title.png with OPENING.PIK + Wood Menu Box) ── */
static void render_title_screen(int chosen_nation, int use_1492, int auto_mode,
                                int menu_sel, const DosMouseState *mouse) {
  int i;
  char item2[48], item3[48];
  const char *items[5];

  if (g_assets.openmenu_pik.loaded) {
    dos_pik_blit(&g_assets.openmenu_pik, 0, 0);
  } else if (g_assets.opening_pik.loaded) {
    dos_pik_blit(&g_assets.opening_pik, 0, 0);
  } else {
    draw_wood_rect(0, 0, DOS_VGA_W, DOS_VGA_H);
    draw_text_title(56, 36, "SID MEIER'S COLONIZATION", g_col.gold);
  }

  snprintf(item2, sizeof(item2), "Power: %s (Left/Right)", nation_name((uint8_t)chosen_nation));
  snprintf(item3, sizeof(item3), "Autoplayer Watch: %s", auto_mode ? "ON" : "OFF");
  items[0] = "Start a Game in NEW WORLD (1492)";
  items[1] = "Start a Game in QUICK-START";
  items[2] = item2;
  items[3] = item3;
  items[4] = "Quit to Desktop";
  (void)use_1492;

  /* Centered authentic wood-plank menu box matching 01-title.png (x=76, y=91, w=168, h=64) */
  draw_wood_dialog(72, 90, 176, 68);
  draw_text_sm(78, 95, "COLONIZATION -- Native C Port", g_col.yellow);

  for (i = 0; i < 5; ++i) {
    int iy = 107 + i * 9;
    int hov = (mouse->x >= 76 && mouse->x < 244 && mouse->y >= iy && mouse->y < iy + 9);
    int sel = hov || (i == menu_sel);
    if (sel) dos_vga_fill_rect(76, iy, 168, 9, g_col.wood_sel);
    draw_text_sm(80, iy + 1, items[i], sel ? g_col.yellow : g_col.menu_green);
  }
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

static void trigger_event_audio(const NativeEngineStats *prev, const NativeEngineStats *now,
                                const ColObservation *obs) {
  /* Real decompiled overlays already invoke decode_sound_flags() -> on_dos_sound_event()
   * for combat (64/67/73..91), founding (84), Europe trade (86/88/92), etc.
   * Normal unit movement is silent in 1994 Colonization. */
  if (now->colonies_founded > prev->colonies_founded) {
    dos_audio_play_sfx(20); /* 84 - 64 = 20 (authentic ovl_03 colony founded chime) */
  } else if (obs->independence_declared && prev->independence_declared_turn == 0 &&
             now->independence_declared_turn > 0) {
    dos_audio_play_music(23);
  }
}

/* Headless multi-screen visual verification helper (--demo-dir) */
static void save_demo_screens(const char *demo_dir, int nation, int map_seed) {
  NativeEngine eng;
  ColObservation obs;
  DosMouseState dummy_mouse;
  char path[512];
  int cam_x = 0, cam_y = 0;
  int ci;

  memset(&dummy_mouse, 0, sizeof(dummy_mouse));
  dummy_mouse.x = 160;
  dummy_mouse.y = 104;

  /* 1. Title screen with OPENING.PIK palette */
  activate_palette(1);
  render_title_screen(nation, 1, 0, 0, &dummy_mouse);
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/01_title.ppm", demo_dir);
  dos_vga_save_ppm(path);

  /* Switch to main VICEROY.PAL and init Quick-Start (has colonies, ships, units!) */
  activate_palette(0);
  native_engine_init(&eng, NULL, (uint8_t)nation);
  init_authentic_resource_table();
  native_engine_observe(&eng, &obs);
  center_camera_on_unit(&eng, &cam_x, &cam_y);
  (void)map_seed;

  /* 2. World Map + Wood Sidebar + Menu Bar */
  dummy_mouse.x = 112; dummy_mouse.y = 132;
  render_map_viewport(&eng, cam_x, cam_y, 2, 0);
  render_sidebar(&eng, &obs, cam_x, cam_y, 0, "");
  render_menu_bar(-1);
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/02_map.ppm", demo_dir);
  dos_vga_save_ppm(path);

  /* 3. World Map with VIEW dropdown menu open */
  dummy_mouse.x = 56; dummy_mouse.y = 14;
  render_map_viewport(&eng, cam_x, cam_y, 2, 0);
  render_sidebar(&eng, &obs, cam_x, cam_y, 0, "");
  render_menu_bar(1);
  render_dropdown_menu(1, &dummy_mouse);
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/03_menu_dropdown.ppm", demo_dir);
  dos_vga_save_ppm(path);

  /* 4. Full-bleed Europe Harbor Screen */
  dummy_mouse.x = 92; dummy_mouse.y = 44;
  render_europe_screen(&eng, &obs, &dummy_mouse, "");
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/04_europe.ppm", demo_dir);
  dos_vga_save_ppm(path);

  /* 5. Colony View Screen */
  for (ci = 0; ci < (int)colony_count; ++ci) {
    if (Colony[ci].nation == eng.player_nation) {
      eng.open_colony_idx = (int16_t)ci;
      break;
    }
  }
  dummy_mouse.x = 180; dummy_mouse.y = 120;
  render_colony_screen(&eng, &dummy_mouse, "");
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/05_colony.ppm", demo_dir);
  dos_vga_save_ppm(path);

  /* 6. Encyclopedia of Colonization */
  dummy_mouse.x = 276; dummy_mouse.y = 66;
  render_ui_modal(MODAL_COLONIZOPEDIA, &eng, &obs, 0, &dummy_mouse);
  render_cursor(&dummy_mouse);
  snprintf(path, sizeof(path), "%s/06_colonizopedia.ppm", demo_dir);
  dos_vga_save_ppm(path);

  printf("colonize_sdl: saved 6 authentic DOS-style screenshots to %s\n", demo_dir);
}

int main(int argc, char **argv) {
  const char *data_dir = NULL;
  const char *screenshot_path = NULL;
  const char *demo_dir = NULL;
  const char *replay_tape_path = NULL;
  const char *record_tape_path = NULL;
  int nation = 3; /* Default: Netherlands */
  int map_seed = 42;
  int opt_diff = -1;
  int scale = 3;
  int headless = 0;
  int max_frames = 0;
  int skip_title = 0;
  int auto_mode = 0;
  int replay_active = 0;
  int replay_speed = 1; /* 1 = 1 step/4 frames; >=2 = N steps/frame */
  int use_1492 = 1;
  int wav_check = 0;
  int i;

  FILE *replay_fp = NULL;
  FILE *record_fp = NULL;
  DosSdlConfig sdl_cfg;
  NativeEngine eng;
  AutoplayerState ap;
  ColObservation obs;
  int in_title = 1;
  int title_sel = 0;
  int open_menu = -1;
  int show_grid = 0;
  UiModalKind ui_modal = MODAL_NONE;
  int modal_sel = 0;
  int cam_x = 0, cam_y = 0;
  int last_selected_unit = -2;
  uint32_t frame_cnt = 0;
  uint32_t tape_steps = 0;
  char status_msg[64] = "";

  for (i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--data-dir") == 0 && i + 1 < argc) data_dir = argv[++i];
    else if (strcmp(argv[i], "--nation") == 0 && i + 1 < argc) nation = atoi(argv[++i]) & 3;
    else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) map_seed = atoi(argv[++i]);
    else if (strcmp(argv[i], "--diff") == 0 && i + 1 < argc) opt_diff = atoi(argv[++i]);
    else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) scale = atoi(argv[++i]);
    else if (strcmp(argv[i], "--speed") == 0 && i + 1 < argc) {
      replay_speed = atoi(argv[++i]);
      if (replay_speed < 1) replay_speed = 1;
      if (replay_speed > 50) replay_speed = 50;
    }
    else if (strcmp(argv[i], "--replay-tape") == 0 && i + 1 < argc) {
      replay_tape_path = argv[++i];
      replay_active = 1;
      skip_title = 1;
    }
    else if (strcmp(argv[i], "--record-tape") == 0 && i + 1 < argc) record_tape_path = argv[++i];
    else if (strcmp(argv[i], "--headless") == 0) { headless = 1; skip_title = 1; }
    else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) max_frames = atoi(argv[++i]);
    else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) screenshot_path = argv[++i];
    else if (strcmp(argv[i], "--demo-dir") == 0 && i + 1 < argc) { demo_dir = argv[++i]; headless = 1; }
    else if (strcmp(argv[i], "--skip-title") == 0) skip_title = 1;
    else if (strcmp(argv[i], "--auto") == 0) auto_mode = 1;
    else if (strcmp(argv[i], "--quick") == 0) use_1492 = 0;
    else if (strcmp(argv[i], "--wav-check") == 0) wav_check = 1;
    else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
      printf("Usage: %s [--data-dir PATH] [--nation 0..3] [--seed N] [--diff 0..4] [--scale 1..5]\n"
             "          [--auto] [--replay-tape FILE] [--record-tape FILE] [--speed 1..50]\n"
             "          [--skip-title] [--quick] [--headless --frames N --screenshot out.ppm]\n"
             "          [--demo-dir DIR]\n"
             "In-game hotkeys: F5/Tab = Toggle Auto/Replay (Take Over!), F6/F7 = Slower/Faster\n", argv[0]);
      return 0;
    }
  }
  if (replay_tape_path) {
    replay_fp = fopen(replay_tape_path, "r");
    if (!replay_fp) {
      fprintf(stderr, "colonize_sdl: failed to open replay tape: %s\n", replay_tape_path);
      return 1;
    }
  }
  if (record_tape_path) {
    record_fp = fopen(record_tape_path, "w");
    if (!record_fp) {
      fprintf(stderr, "colonize_sdl: failed to open record tape: %s\n", record_tape_path);
      if (replay_fp) fclose(replay_fp);
      return 1;
    }
    fprintf(record_fp, "# colonization-dos-decomp live tape seed=%d nation=%d\n", map_seed, nation);
  }

  if (!data_dir) {
    static const char *const candidates[] = {
      "../colonize/var/live-game", "var/live-game", "./COLONIZE", NULL
    };
    for (i = 0; candidates[i]; ++i) {
      if (dir_exists(candidates[i])) { data_dir = candidates[i]; break; }
    }
  }

  memset(&sdl_cfg, 0, sizeof(sdl_cfg));
  sdl_cfg.scale = scale;
  sdl_cfg.headless = headless;
  sdl_cfg.title = "Sid Meier's Colonization (Native C + DOS-on-SDL2)";
  if (dos_sdl_init(&sdl_cfg) != 0) return 1;

  load_all_assets(data_dir);
  dos_audio_init(data_dir, headless);
  g_dos_sound_hook = on_dos_sound_event;

  printf("colonize_sdl: data_dir=%s assets=%s music_tracks=%d sfx=%d\n",
         data_dir ? data_dir : "(none)",
         g_assets.has_assets ? "loaded" : "procedural-fallback",
         dos_audio_track_count(), dos_audio_sfx_count());

  if (dos_audio_track_count() > 0) {
    dos_audio_play_music(skip_title ? 0 : (dos_audio_track_count() > 1 ? 1 : 0));
  }

  if (wav_check) {
    int16_t pcm[4096 * 2];
    int nz = 0, k;
    dos_audio_play_sfx(0);
    dos_audio_render_samples(pcm, 4096);
    for (k = 0; k < 4096 * 2; ++k) if (pcm[k] != 0) ++nz;
    printf("colonize_sdl: audio_render_check non_zero_samples=%d/%d\n", nz, 4096 * 2);
  }

  if (demo_dir) {
    save_demo_screens(demo_dir, nation, map_seed);
    goto done;
  }

  if (skip_title) {
    in_title = 0;
    activate_palette(0);
    if (use_1492) native_engine_init_1492(&eng, (uint16_t)map_seed, (uint8_t)nation);
    else native_engine_init(&eng, NULL, (uint8_t)nation);
    if (opt_diff >= 0 && opt_diff <= 4) {
      extern uint8_t order_difficulty;
      difficulty = (uint8_t)opt_diff;
      order_difficulty = (uint8_t)opt_diff;
      royal_force_counts[0] = (int16_t)(15 + opt_diff * 3);
      royal_force_counts[1] = (int16_t)(8 + opt_diff * 2);
      royal_force_counts[2] = (int16_t)(4 + opt_diff);
      royal_force_counts[3] = (int16_t)(4 + opt_diff);
    }
    init_authentic_resource_table();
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
      int start_mode = 0; /* 1=1492, 2=quick */
      activate_palette(1);
      while (dos_sdl_pop_key(&kev)) {
        if (kev.key == 27) goto done;
        else if (kev.key == DOS_KEY_UP)    title_sel = (title_sel + 4) % 5;
        else if (kev.key == DOS_KEY_DOWN)  title_sel = (title_sel + 1) % 5;
        else if (kev.key == DOS_KEY_LEFT)  nation = (nation + 3) & 3;
        else if (kev.key == DOS_KEY_RIGHT) nation = (nation + 1) & 3;
        else if (kev.key == '\r' || kev.key == ' ') {
          if (title_sel == 0) start_mode = 1;
          else if (title_sel == 1) start_mode = 2;
          else if (title_sel == 2) nation = (nation + 1) & 3;
          else if (title_sel == 3) auto_mode = !auto_mode;
          else if (title_sel == 4) goto done;
        }
        else if (tolower(kev.key) == 'm') dos_audio_toggle_mute();
        else if (kev.key == ']') dos_audio_play_music(dos_audio_current_track() + 1);
        else if (kev.key == '[') dos_audio_play_music(dos_audio_current_track() - 1);
        else if (kev.key >= '1' && kev.key <= '4') dos_sdl_set_scale(kev.key - '0');
      }
      if (mouse.clicked & 1u) {
        if (mouse.click_x >= 76 && mouse.click_x < 244 && mouse.click_y >= 107 && mouse.click_y < 152) {
          int idx = (mouse.click_y - 107) / 9;
          title_sel = idx;
          if (idx == 0) start_mode = 1;
          else if (idx == 1) start_mode = 2;
          else if (idx == 2) nation = (nation + 1) & 3;
          else if (idx == 3) auto_mode = !auto_mode;
          else if (idx == 4) goto done;
        }
      }
      if (start_mode != 0) {
        in_title = 0;
        use_1492 = (start_mode == 1);
        activate_palette(0);
        if (use_1492) native_engine_init_1492(&eng, (uint16_t)map_seed, (uint8_t)nation);
        else native_engine_init(&eng, NULL, (uint8_t)nation);
        init_authentic_resource_table();
        {
          AutoplayerConfig ap_cfg = autoplayer_default_config((uint32_t)map_seed, 0);
          autoplayer_init(&ap, &ap_cfg);
        }
        center_camera_on_unit(&eng, &cam_x, &cam_y);
        if (dos_audio_track_count() > 2) dos_audio_play_music(2);
      }
      render_title_screen(nation, use_1492, auto_mode, title_sel, &mouse);
      render_cursor(&mouse);
      dos_vga_present();
    } else {
      NativeEngineStats prev_stats = eng.stats;
      int stepped = 0;
      int pending_action = ACT_NONE;

      activate_palette(0);
      native_engine_observe(&eng, &obs);

      /* Handle keyboard input */
      while (dos_sdl_pop_key(&kev)) {
        ColInputEvent ev;
        int dispatch = 0;
        memset(&ev, 0, sizeof(ev));

        if (ui_modal != MODAL_NONE) {
          if (kev.key == 27 || tolower(kev.key) == 'e' || kev.key == '\r') ui_modal = MODAL_NONE;
          else if (ui_modal == MODAL_COLONIZOPEDIA && kev.key == DOS_KEY_UP) modal_sel = (modal_sel + 24) % 25;
          else if (ui_modal == MODAL_COLONIZOPEDIA && kev.key == DOS_KEY_DOWN) modal_sel = (modal_sel + 1) % 25;
          continue;
        }

        if (open_menu >= 0 && kev.key == 27) {
          open_menu = -1;
          continue;
        }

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
        if (kev.key == DOS_KEY_F1) { open_menu = (open_menu == 0) ? -1 : 0; continue; }
        if (kev.key == DOS_KEY_F2) { open_menu = (open_menu == 1) ? -1 : 1; continue; }
        if (kev.key == DOS_KEY_F3) { open_menu = (open_menu == 2) ? -1 : 2; continue; }
        if (kev.key == DOS_KEY_F4) { open_menu = (open_menu == 3) ? -1 : 3; continue; }
        if (kev.key == DOS_KEY_F5 || kev.key == '\t') {
          if (replay_fp) {
            replay_active = !replay_active;
            snprintf(status_msg, sizeof(status_msg), "%s",
                     replay_active ? "Tape Resumed" : "Paused (Your Turn!)");
          } else {
            auto_mode = !auto_mode;
            snprintf(status_msg, sizeof(status_msg), "%s",
                     auto_mode ? "Autoplayer ON" : "Manual Control");
          }
          continue;
        }
        if (kev.key == DOS_KEY_F6 || kev.key == DOS_KEY_F7) {
          static const int speeds[6] = { 1, 2, 5, 12, 25, 50 };
          int si = 0, k;
          for (k = 0; k < 6; ++k) if (speeds[k] <= replay_speed) si = k;
          if (kev.key == DOS_KEY_F7 && si < 5) ++si;
          if (kev.key == DOS_KEY_F6 && si > 0) --si;
          replay_speed = speeds[si];
          snprintf(status_msg, sizeof(status_msg), "Speed: %dx", replay_speed);
          continue;
        }
        if (kev.key >= '1' && kev.key <= '4' && (kev.mods & 2u)) {
          dos_sdl_set_scale(kev.key - '0');
          continue;
        }

        if (kev.key == 27) {
          if (eng.screen == COL_SCREEN_MAP) goto done;
          ev.kind = COL_INPUT_ESCAPE; dispatch = 1;
        } else if (kev.key == DOS_KEY_UP)    { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 0; dispatch = 1; }
        else if (kev.key == DOS_KEY_PGUP)    { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 1; dispatch = 1; }
        else if (kev.key == DOS_KEY_RIGHT)   { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 2; dispatch = 1; }
        else if (kev.key == DOS_KEY_PGDN)    { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 3; dispatch = 1; }
        else if (kev.key == DOS_KEY_DOWN)    {
          if (eng.screen == COL_SCREEN_LANDFALL_PROMPT) ev.kind = COL_INPUT_DOWN;
          else { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 4; }
          dispatch = 1;
        } else if (kev.key == DOS_KEY_END)   { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 5; dispatch = 1; }
        else if (kev.key == DOS_KEY_LEFT)    { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 6; dispatch = 1; }
        else if (kev.key == DOS_KEY_HOME)    { ev.kind = COL_INPUT_MOVE_DIR; ev.dir = 7; dispatch = 1; }
        else if (kev.key == '\r')            { ev.kind = COL_INPUT_ENTER; dispatch = 1; }
        else if (kev.key == ' ')             { ev.kind = COL_INPUT_SPACE; dispatch = 1; }
        else if (tolower(kev.key) == 'e' && eng.screen == COL_SCREEN_MAP) {
          eng.screen = COL_SCREEN_EUROPE;
          snprintf(status_msg, sizeof(status_msg), "Royal Port");
        } else if ((kev.key >= 'a' && kev.key <= 'z') || (kev.key >= 'A' && kev.key <= 'Z')) {
          ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = (char)tolower(kev.key); dispatch = 1;
        }

        if (dispatch) {
          open_menu = -1;
          /* Taking manual action cleanly pauses tape replay so user can take over seamlessly! */
          if (replay_active) {
            replay_active = 0;
            snprintf(status_msg, sizeof(status_msg), "Manual Takeover");
          }
          if (record_fp) {
            char cmd[128];
            col_input_format(&ev, cmd, sizeof(cmd));
            fprintf(record_fp, "%s\n", cmd);
          }
          native_engine_apply_input(&eng, &ev);
          stepped = 1;
        }
      }

      /* Handle mouse clicks */
      if (mouse.clicked & 1u) {
        if (ui_modal != MODAL_NONE) {
          if (mouse.click_x >= 286 && mouse.click_y < 14) {
            ui_modal = MODAL_NONE;
          } else if (ui_modal == MODAL_COLONIZOPEDIA) {
            int col = (mouse.click_x >= 130) ? 1 : 0;
            int row = (mouse.click_y - 20) / 8;
            int idx = col == 0 ? row : (20 + row);
            if (row >= 0 && idx >= 0 && idx < 25) modal_sel = idx;
          } else if (ui_modal == MODAL_COLONIES && mouse.click_y >= 34) {
            int row = (mouse.click_y - 34) / 11;
            int ci, seen = 0;
            for (ci = 0; ci < (int)colony_count; ++ci) {
              if (Colony[ci].nation != eng.player_nation) continue;
              if (seen == row) {
                eng.open_colony_idx = (int16_t)ci;
                eng.screen = COL_SCREEN_COLONY_VIEW;
                ui_modal = MODAL_NONE;
                break;
              }
              ++seen;
            }
          }
        } else if (eng.screen == COL_SCREEN_EUROPE) {
          ColInputEvent ev;
          memset(&ev, 0, sizeof(ev));
          if (mouse.click_x >= 304 && mouse.click_y >= 177) {
            ev.kind = COL_INPUT_ESCAPE;
            native_engine_apply_input(&eng, &ev);
            stepped = 1;
          } else if (mouse.click_x >= 278 && mouse.click_y >= 86 && mouse.click_y < 97) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'k';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Recruited/Purchased!");
            stepped = 1;
          } else if (mouse.click_x >= 278 && mouse.click_y >= 98 && mouse.click_y < 109) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'k';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Purchased Vessel/Unit");
            stepped = 1;
          } else if (mouse.click_x >= 278 && mouse.click_y >= 110 && mouse.click_y < 121) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'l';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Loaded Supplies");
            stepped = 1;
          } else if (mouse.click_x >= 278 && mouse.click_y >= 122 && mouse.click_y < 133) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'e';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Set Sail!");
            stepped = 1;
          } else if (mouse.click_y >= 177 && mouse.click_x < 304) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'u';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Sold Cargo in Port");
            stepped = 1;
          }
        } else if (eng.screen == COL_SCREEN_COLONY_VIEW) {
          ColInputEvent ev;
          memset(&ev, 0, sizeof(ev));
          if (mouse.click_x >= 304 && mouse.click_y >= 177) {
            ev.kind = COL_INPUT_ESCAPE;
            native_engine_apply_input(&eng, &ev);
            stepped = 1;
          } else if (mouse.click_x >= 8 && mouse.click_x < 56 && mouse.click_y >= 68 && mouse.click_y < 80) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'w';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Optimized Workers");
            stepped = 1;
          } else if (mouse.click_x >= 8 && mouse.click_x < 56 && mouse.click_y >= 83 && mouse.click_y < 95) {
            ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'q';
            native_engine_apply_input(&eng, &ev);
            snprintf(status_msg, sizeof(status_msg), "Queued Building");
            stepped = 1;
          }
        } else if (eng.screen == COL_SCREEN_LANDFALL_PROMPT || eng.screen == COL_SCREEN_COLONY_NAME) {
          ColInputEvent ev;
          memset(&ev, 0, sizeof(ev));
          ev.kind = (eng.screen == COL_SCREEN_LANDFALL_PROMPT && eng.landfall_cursor == 0)
                        ? COL_INPUT_DOWN : COL_INPUT_ENTER;
          native_engine_apply_input(&eng, &ev);
          stepped = 1;
        } else if (eng.screen == COL_SCREEN_MAP) {
          /* 1. Top menu bar click */
          if (mouse.click_y < 8) {
            int m;
            int hit = -1;
            for (m = 0; m < 6; ++m) {
              if (mouse.click_x >= g_menu_headers[m].x - 2 &&
                  mouse.click_x < g_menu_headers[m].x + g_menu_headers[m].w) {
                hit = m;
                break;
              }
            }
            if (hit == 5) {
              open_menu = -1;
              ui_modal = MODAL_COLONIZOPEDIA;
            } else if (hit >= 0) {
              open_menu = (open_menu == hit) ? -1 : hit;
            } else {
              open_menu = -1;
            }
          } else if (open_menu >= 0) {
            pending_action = hit_test_dropdown(open_menu, mouse.click_x, mouse.click_y);
            open_menu = -1;
          } else if (mouse.click_x >= MINIMAP_X && mouse.click_x < MINIMAP_X + MINIMAP_W &&
                     mouse.click_y >= MINIMAP_Y && mouse.click_y < MINIMAP_Y + MINIMAP_H) {
            /* Click minimap -> re-center camera */
            int tx = ((mouse.click_x - MINIMAP_X) * (int)map_size_x) / MINIMAP_W;
            int ty = ((mouse.click_y - MINIMAP_Y) * (int)map_size_y) / MINIMAP_H;
            cam_x = tx - MAP_COLS / 2;
            cam_y = ty - MAP_ROWS / 2;
            if (cam_x < 0) cam_x = 0;
            if (cam_y < 0) cam_y = 0;
            if (cam_x > (int)map_size_x - MAP_COLS) cam_x = (int)map_size_x - MAP_COLS;
            if (cam_y > (int)map_size_y - MAP_ROWS) cam_y = (int)map_size_y - MAP_ROWS;
          } else if (mouse.click_x < SIDEBAR_X && mouse.click_y >= MAP_VIEW_Y) {
            int tx = cam_x + (mouse.click_x - MAP_VIEW_X) / TILE_PX;
            int ty = cam_y + (mouse.click_y - MAP_VIEW_Y) / TILE_PX;
            int ci, opened = 0;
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
              int dx = tx - (int)Unit[eng.selected_unit].x;
              int dy = ty - (int)Unit[eng.selected_unit].y;
              if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1 && (dx != 0 || dy != 0)) {
                static const int8_t dmap[3][3] = { {7,0,1}, {6,-1,2}, {5,4,3} };
                ColInputEvent ev;
                memset(&ev, 0, sizeof(ev));
                ev.kind = COL_INPUT_MOVE_DIR;
                ev.dir = dmap[dy + 1][dx + 1];
                native_engine_apply_input(&eng, &ev);
                stepped = 1;
              }
            }
          }
        }
      }

      /* Dispatch dropdown menu actions */
      if (pending_action != ACT_NONE) {
        ColInputEvent ev;
        memset(&ev, 0, sizeof(ev));
        switch (pending_action) {
          case ACT_NEW_1492:
            native_engine_init_1492(&eng, (uint16_t)(++map_seed), (uint8_t)nation);
            init_authentic_resource_table();
            center_camera_on_unit(&eng, &cam_x, &cam_y);
            snprintf(status_msg, sizeof(status_msg), "New 1492 World");
            break;
          case ACT_NEW_QUICK:
            native_engine_init(&eng, NULL, (uint8_t)nation);
            init_authentic_resource_table();
            center_camera_on_unit(&eng, &cam_x, &cam_y);
            snprintf(status_msg, sizeof(status_msg), "Quick-Start");
            break;
          case ACT_TOGGLE_AUTO:
            auto_mode = !auto_mode;
            snprintf(status_msg, sizeof(status_msg), auto_mode ? "Autoplayer ON" : "Manual Play");
            break;
          case ACT_TOGGLE_MUSIC: dos_audio_toggle_mute(); break;
          case ACT_NEXT_TRACK:   dos_audio_play_music(dos_audio_current_track() + 1); break;
          case ACT_TEST_SFX:     dos_audio_play_sfx(5); break;
          case ACT_QUIT:         goto done;
          case ACT_VIEW_EUROPE:
          case ACT_TRD_EUROPE:   eng.screen = COL_SCREEN_EUROPE; break;
          case ACT_VIEW_COLONY: {
            int ci;
            for (ci = 0; ci < (int)colony_count; ++ci) {
              if (Colony[ci].nation == eng.player_nation) {
                eng.open_colony_idx = (int16_t)ci;
                eng.screen = COL_SCREEN_COLONY_VIEW;
                break;
              }
            }
            break;
          }
          case ACT_VIEW_CENTER:  center_camera_on_unit(&eng, &cam_x, &cam_y); break;
          case ACT_VIEW_GRID:    show_grid = !show_grid; break;
          case ACT_ORD_BUILD:    ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'b'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_PLOW:     ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'p'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_ROAD:     ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'r'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_FORTIFY:  ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'f'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_ARM:      ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'a'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_JOIN:     ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'j'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_LOAD:     ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'l'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_UNLOAD:   ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'u'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_ORD_ENDTURN:  ev.kind = COL_INPUT_SPACE; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_TRD_ROUTE:    ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 't'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          case ACT_REP_CONGRESS: ui_modal = MODAL_CONGRESS; break;
          case ACT_REP_COLONIES: ui_modal = MODAL_COLONIES; break;
          case ACT_REP_FOREIGN:  ui_modal = MODAL_FOREIGN; break;
          case ACT_REP_INDEP:    ev.kind = COL_INPUT_KEY_CHAR; ev.key_char = 'i'; native_engine_apply_input(&eng, &ev); stepped = 1; break;
          default: break;
        }
      }

      /* Live input-tape replay OR live autoplayer watch mode (with F5/Tab takeover & F6/F7 speed!) */
      if ((replay_active || auto_mode) && ui_modal == MODAL_NONE && open_menu < 0 &&
          (headless || replay_speed >= 2 || (frame_cnt % 4 == 0))) {
        int n_steps = headless ? 1 : ((replay_speed >= 2) ? replay_speed : 1);
        int st_i;
        for (st_i = 0; st_i < n_steps; ++st_i) {
          native_engine_observe(&eng, &obs);
          if (obs.independence_won || obs.game_lost) {
            replay_active = 0;
            auto_mode = 0;
            snprintf(status_msg, sizeof(status_msg), "%s %u!",
                     obs.independence_won ? "INDEPENDENCE" : "DEFEAT", (unsigned)obs.year);
            break;
          }
          if (replay_active && replay_fp) {
            char rline[256];
            ColInputEvent ev;
            int got = 0;
            while (fgets(rline, sizeof(rline), replay_fp) != NULL) {
              if (rline[0] == '#' || rline[0] == '\n' || rline[0] == '\r') continue;
              if (col_input_parse(rline, &ev) == 0) { got = 1; break; }
            }
            if (!got) {
              replay_active = 0;
              fclose(replay_fp);
              replay_fp = NULL;
              snprintf(status_msg, sizeof(status_msg), "Tape Done (%u)", (unsigned)tape_steps);
              break;
            }
            if (record_fp) {
              char cmd[128];
              col_input_format(&ev, cmd, sizeof(cmd));
              fprintf(record_fp, "%s\n", cmd);
            }
            native_engine_apply_input(&eng, &ev);
            ++tape_steps;
            snprintf(status_msg, sizeof(status_msg), "TAPE #%u %dx", (unsigned)tape_steps, replay_speed);
            stepped = 1;
          } else if (auto_mode) {
            ColInputEvent ev = autoplayer_decide(&ap, &obs);
            if (record_fp) {
              char cmd[128];
              col_input_format(&ev, cmd, sizeof(cmd));
              fprintf(record_fp, "%s\n", cmd);
            }
            native_engine_apply_input(&eng, &ev);
            if (ev.reason) snprintf(status_msg, sizeof(status_msg), "%s", ev.reason);
            stepped = 1;
          }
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
      if (ui_modal != MODAL_NONE) {
        render_ui_modal(ui_modal, &eng, &obs, modal_sel, &mouse);
      } else if (eng.screen == COL_SCREEN_EUROPE) {
        render_europe_screen(&eng, &obs, &mouse, status_msg);
      } else if (eng.screen == COL_SCREEN_COLONY_VIEW) {
        render_colony_screen(&eng, &mouse, status_msg);
      } else {
        render_map_viewport(&eng, cam_x, cam_y, frame_cnt, show_grid);
        render_sidebar(&eng, &obs, cam_x, cam_y, auto_mode, status_msg);
        render_menu_bar(open_menu);
        if (eng.screen != COL_SCREEN_MAP) render_map_prompts(&eng);
        if (open_menu >= 0) render_dropdown_menu(open_menu, &mouse);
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
    dos_sdl_delay(headless ? 16 : 33);
  }

done:
  if (replay_fp) fclose(replay_fp);
  if (record_fp) fclose(record_fp);
  dos_audio_shutdown();
  free_all_assets();
  dos_sdl_shutdown();
  return 0;
}
