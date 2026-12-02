/* web/web_native_game.c — Web-Native C99 Colonization Game & 320x200 VGA Layer.
 *
 * Compiles directly against our single-source C99 Colonization engine
 * (seg001.c, seg002.c, ovl_03..20.c) with COL_PATCH_NULL / MINIMAL / FULL,
 * and renders authentic 1994 320x200 Mode 13h screens using the user's own
 * Colonization assets (VICEROY.PAL, TERRAIN.SS, PHYS0.SS, ICONS.SS,
 * BUILDING.SS, COLONY.PIK, EUROPE.PIK, FONTTINY.FF, FONTINTR.FF).
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "platform_vga.h"
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"
#include "ovl_ai_bridge.h"

#ifdef __EMSCRIPTEN__
#define WEB_EXPORT __attribute__((used))
#else
#define WEB_EXPORT
#endif

extern uint8_t *seg001_map_layer_a;
extern uint8_t *seg001_map_layer_d;

/* Ensure COL_AUTO_* bit constants exist across all patch presets */
#ifndef COL_AUTO_BUILD_BIT
#define COL_AUTO_BUILD_BIT      0x01u
#endif
#ifndef COL_AUTO_WORKERS_BIT
#define COL_AUTO_WORKERS_BIT    0x02u
#endif
#ifndef COL_AUTO_SPOILAGE_BIT
#define COL_AUTO_SPOILAGE_BIT   0x04u
#endif
#ifndef COL_AUTO_RESERVE_BIT
#define COL_AUTO_RESERVE_BIT    0x08u
#endif
#ifndef COL_AUTO_ALL_FLAGS
#define COL_AUTO_ALL_FLAGS      0x0Fu
#endif
#ifndef COL_AUTO_ROLE_MASK
#define COL_AUTO_ROLE_MASK      0x30u
#endif
#ifndef COL_AUTO_ROLE_SHIFT
#define COL_AUTO_ROLE_SHIFT     4
#endif
#ifndef COL_AUTO_CONFIGURED_BIT
#define COL_AUTO_CONFIGURED_BIT 0x80u
#endif

enum {
    VIEW_MAP = 0,
    VIEW_COLONY = 1,
    VIEW_EUROPE = 2
};

typedef struct {
    int            assets_loaded;
    ColSpriteSheet terrain_ss;
    ColSpriteSheet phys_ss;
    ColSpriteSheet icons_ss;
    ColSpriteSheet bldg_ss;
    ColPikImage    colony_pik;
    ColPikImage    europe_pik;
    ColFont        font_tiny;
    ColFont        font_intr;
    ColFont        font_smal;

    int view;
    int auto_menu_open;
    int auto_menu_cursor;
    int cam_x;
    int cam_y;
    int cur_x;
    int cur_y;
    int selected_colony;
    int selected_unit;
    int mouse_x;
    int mouse_y;
    int tick_count;
    int turn_num;
    int year_num;
    int tax_rate;
    char banner_msg[96];
    int banner_timer;
} WebGame;

static WebGame g_web;

static const char *ROLE_NAMES[4] = { "MAN", "FEED", "HUB", "PORT" };
static const char *NATION_NAMES[4] = { "English", "French", "Spanish", "Dutch" };

static const char *BLDG_NAMES[16] = {
    "Stockade", "Fort", "Fortress", "Armory", "Magazine", "Arsenal",
    "Docks", "Drydock", "Shipyard", "Town Hall", "Carpenter", "Lumber Mill",
    "Warehouse", "Wh. Exp.", "Stables", "Custom House"
};

#define PAL_BLACK  0
#define PAL_LTGRAY 7
#define PAL_LTRED  12
#define PAL_WHITE  15

static uint8_t find_nearest_pal(uint8_t r, uint8_t g, uint8_t b) {
    int best = 0;
    int best_d = 999999;
    for (int i = 0; i < 256; i++) {
        int dr = (int)g_vga.palette[i * 3 + 0] - (int)r;
        int dg = (int)g_vga.palette[i * 3 + 1] - (int)g;
        int db = (int)g_vga.palette[i * 3 + 2] - (int)b;
        int d = dr * dr + dg * dg + db * db;
        if (d < best_d) { best_d = d; best = i; }
    }
    return (uint8_t)best;
}

static uint8_t c_wood_dark, c_wood_mid, c_wood_hi, c_parch, c_parch_dark, c_ink, c_gold, c_green, c_wax, c_ocean;

static void resolve_ui_palette(void) {
    c_wood_dark  = find_nearest_pal(42, 26, 12);
    c_wood_mid   = find_nearest_pal(76, 51, 27);
    c_wood_hi    = find_nearest_pal(138, 99, 56);
    c_parch      = find_nearest_pal(228, 212, 174);
    c_parch_dark = find_nearest_pal(194, 174, 132);
    c_ink        = find_nearest_pal(36, 22, 10);
    c_gold       = find_nearest_pal(244, 206, 98);
    c_green      = find_nearest_pal(126, 204, 84);
    c_wax        = find_nearest_pal(132, 36, 24);
    c_ocean      = find_nearest_pal(24, 54, 118);
}

static void set_banner(const char *msg) {
    snprintf(g_web.banner_msg, sizeof(g_web.banner_msg), "%s", msg);
    g_web.banner_timer = 180;
}

static uint8_t map_get_terrain(int x, int y) {
    if (!seg001_map_layer_a || x < 0 || x >= 58 || y < 0 || y >= 72) return 0x19;
    return seg001_map_layer_a[y * 58 + x];
}

static void map_set_terrain(int x, int y, uint8_t val) {
    if (!seg001_map_layer_a || x < 0 || x >= 58 || y < 0 || y >= 72) return;
    seg001_map_layer_a[y * 58 + x] = val;
}

/* =========================================================================
 * Asset Loading (case-insensitive inside asset_dir)
 * ========================================================================= */

static int build_asset_path(char *out, size_t out_sz, const char *dir, const char *fname) {
    snprintf(out, out_sz, "%s/%s", dir, fname);
    FILE *f = fopen(out, "rb");
    if (f) { fclose(f); return 0; }
    char low[64];
    size_t i = 0;
    for (; fname[i] && i + 1 < sizeof(low); i++) low[i] = (char)tolower((unsigned char)fname[i]);
    low[i] = '\0';
    snprintf(out, out_sz, "%s/%s", dir, low);
    f = fopen(out, "rb");
    if (f) { fclose(f); return 0; }
    return -1;
}

static int load_all_assets(const char *dir) {
    char p[256];
    if (build_asset_path(p, sizeof(p), dir, "VICEROY.PAL") == 0) {
        vga_load_pal_file(p);
    }
    resolve_ui_palette();

    int ok = 0;
    if (build_asset_path(p, sizeof(p), dir, "TERRAIN.SS") == 0 && vga_load_ss(p, &g_web.terrain_ss) == 0) ok++;
    if (build_asset_path(p, sizeof(p), dir, "PHYS0.SS") == 0   && vga_load_ss(p, &g_web.phys_ss) == 0) ok++;
    if (build_asset_path(p, sizeof(p), dir, "ICONS.SS") == 0   && vga_load_ss(p, &g_web.icons_ss) == 0) ok++;
    if (build_asset_path(p, sizeof(p), dir, "BUILDING.SS") == 0 && vga_load_ss(p, &g_web.bldg_ss) == 0) ok++;
    if (build_asset_path(p, sizeof(p), dir, "COLONY.PIK") == 0) vga_load_pik(p, &g_web.colony_pik);
    if (build_asset_path(p, sizeof(p), dir, "EUROPE.PIK") == 0) vga_load_pik(p, &g_web.europe_pik);
    if (build_asset_path(p, sizeof(p), dir, "FONTTINY.FF") == 0) vga_load_ff(p, &g_web.font_tiny);
    if (build_asset_path(p, sizeof(p), dir, "FONTINTR.FF") == 0) vga_load_ff(p, &g_web.font_intr);
    if (build_asset_path(p, sizeof(p), dir, "FONTSMAL.FF") == 0) vga_load_ff(p, &g_web.font_smal);

    g_web.assets_loaded = (ok >= 3);
    return g_web.assets_loaded ? 0 : -1;
}

/* =========================================================================
 * Scenario Bootstrap using our real C99 Colonization Engine
 * ========================================================================= */

static void init_demo_empire(void) {
    tr_init_from_snapshot(NULL);
    tr_reset();
    tr_set_active_nation(0);
    tr_set_player_control(0, 1);
    tr_select_europe_nation(0);
    tr_set_nation_treasury(0, 1200);
    tr_set_nation_tax_rate(0, 5);

    /* Build a rich New World archipelago on the 58x72 Colonization map */
    for (int y = 0; y < 72; y++) {
        for (int x = 0; x < 58; x++) {
            uint8_t terr = 0x19; /* Ocean */
            if (x >= 49) terr = 0x1A; /* High Seas */
            int dx = x - 26;
            int dy = y - 32;
            int dist2 = dx * dx * 2 + dy * dy;
            int hash = (x * 73 + y * 137 + (x ^ y) * 31) & 255;
            if (x >= 10 && x <= 40 && y >= 8 && y <= 60 && dist2 < 420 + (hash % 180)) {
                /* Smooth regional New World biomes */
                int zone = ((x / 3) * 5 + (y / 3) * 7) % 6;
                static const uint8_t BIOMES[6] = { 2, 3, 4, 5, 4, 2 };
                terr = BIOMES[zone];
                if (y < 15) terr = 0;       /* Tundra */
                else if (y > 50) terr = 7;  /* Swamp */
                else if (x < 16) terr = 1;  /* Desert */
                if ((x == 25 || y == 30) && x > 14 && x < 37) terr |= 0x40; /* River */
            }
            map_set_terrain(x, y, terr);
        }
    }

    /* Ensure colony tiles are lush coastal/inland terrain */
    map_set_terrain(36, 28, 3);    /* Plains */
    map_set_terrain(37, 28, 0x19); /* Coastal ocean for port */
    map_set_terrain(31, 24, 4);    /* Grassland */
    map_set_terrain(28, 33, 2);    /* Prairie */

    colony_count = 0;
    unit_count = 0;

    int16_t c0 = tr_add_colony("Jamestown", 0, 36, 28, 1, 1);
    int16_t c1 = tr_add_colony("Plymouth",  0, 31, 24, 1, 0);
    int16_t c2 = tr_add_colony("Roanoke",   0, 28, 33, 1, 0);

    if (c0 >= 0) {
        Colony[c0].population = 5;
        Colony[c0].occupation[0] = 0; Colony[c0].profession[0] = 0;
        Colony[c0].occupation[1] = 1; Colony[c0].profession[1] = 1;
        Colony[c0].occupation[2] = 5; Colony[c0].profession[2] = 5;
        Colony[c0].occupation[3] = 9; Colony[c0].profession[3] = 9;
        Colony[c0].occupation[4] = 15; Colony[c0].profession[4] = 15;
        tr_set_colony_stock(c0, 0, 65);
        tr_set_colony_stock(c0, 1, 90);
        tr_set_colony_stock(c0, 5, 70);
        tr_set_colony_stock(c0, 15, 40);
        Colony[c0].hammers = 32;
        Colony[c0].building_in_production = 6; /* Docks */
        Colony[c0].buildings[0] = 0x03;
        tr_set_colony_warehouse_tier(c0, 1);
#if defined(COL_PATCH_FULL)
        Colony[c0].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_ALL_FLAGS | (3u << COL_AUTO_ROLE_SHIFT));
#endif
    }
    if (c1 >= 0) {
        Colony[c1].population = 4;
        Colony[c1].occupation[0] = 0; Colony[c1].profession[0] = 0;
        Colony[c1].occupation[1] = 2; Colony[c1].profession[1] = 2;
        Colony[c1].occupation[2] = 5; Colony[c1].profession[2] = 5;
        Colony[c1].occupation[3] = 6; Colony[c1].profession[3] = 6;
        tr_set_colony_stock(c1, 0, 50);
        tr_set_colony_stock(c1, 2, 95);
        tr_set_colony_stock(c1, 5, 55);
        Colony[c1].hammers = 18;
        Colony[c1].building_in_production = 12; /* Warehouse */
#if defined(COL_PATCH_FULL)
        Colony[c1].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_ALL_FLAGS | (2u << COL_AUTO_ROLE_SHIFT));
#endif
    }
    if (c2 >= 0) {
        Colony[c2].population = 4;
        Colony[c2].occupation[0] = 0; Colony[c2].profession[0] = 0;
        Colony[c2].occupation[1] = 3; Colony[c2].profession[1] = 3;
        Colony[c2].occupation[2] = 5; Colony[c2].profession[2] = 5;
        Colony[c2].occupation[3] = 6; Colony[c2].profession[3] = 6;
        tr_set_colony_stock(c2, 0, 55);
        tr_set_colony_stock(c2, 3, 110);
        tr_set_colony_stock(c2, 6, 65);
        Colony[c2].hammers = 24;
        Colony[c2].building_in_production = 10; /* Carpenter */
#if defined(COL_PATCH_FULL)
        Colony[c2].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_ALL_FLAGS | (1u << COL_AUTO_ROLE_SHIFT));
#endif
    }

    tr_spawn_unit(TR_UNIT_CARAVEL,     0, 38, 28);
    tr_spawn_unit(TR_UNIT_MERCHANTMAN, 0, 39, 31);
    tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 0, 33, 26);
    tr_spawn_unit(TR_UNIT_SOLDIER,     0, 35, 29);
    tr_spawn_unit(TR_UNIT_PIONEER,     0, 30, 25);

    g_web.cam_x = 24;
    g_web.cam_y = 22;
    g_web.cur_x = 36;
    g_web.cur_y = 28;
    g_web.selected_colony = 0;
    g_web.selected_unit = 0;
    g_web.view = VIEW_MAP;
    g_web.auto_menu_open = 0;
    g_web.turn_num = 1;
    g_web.year_num = 1492;
    g_web.tax_rate = 5;
    set_banner("Click a colony, press (g) for Auto Menu, or Space for Next Turn.");
}

/* =========================================================================
 * Sprite Mappings
 * ========================================================================= */

static int terrain_to_sprite(uint8_t terr) {
    uint8_t base = terr & 0x1Fu;
    if (base == 0x19) return 10; /* Ocean */
    if (base == 0x1A) return 11; /* High seas */
    if (base == 0x18) return 9;  /* Arctic */
    return (int)(base & 7);
}

static int unit_to_icon_sprite(uint8_t type) {
    switch (type) {
        case TR_UNIT_CARAVEL:     return 5;
        case TR_UNIT_MERCHANTMAN: return 6;
        case TR_UNIT_GALLEON:     return 7;
        case TR_UNIT_PRIVATEER:   return 14;
        case TR_UNIT_FRIGATE:     return 15;
        case TR_UNIT_WAGON_TRAIN: return 8;
        case TR_UNIT_TREASURE:    return 16;
        case TR_UNIT_PIONEER:     return 81;
        case TR_UNIT_SOLDIER:     return 74;
        default:                  return 58;
    }
}

static int find_colony_at(int mx, int my) {
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (Colony[i].name[0] && Colony[i].x == mx && Colony[i].y == my) return i;
    }
    return -1;
}

/* =========================================================================
 * Real C99 Turn & Automation Actions
 * ========================================================================= */

static void do_end_turn(void) {
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (Colony[i].name[0]) {
            ovl03_process_colony_turn((int16_t)i);
        }
    }
    process_ocean_travel();
    g_web.turn_num++;
    if ((g_web.turn_num & 1) == 0) g_web.year_num++;
    char msg[96];
    snprintf(msg, sizeof(msg), "Turn %d (%s %d) processed by native C99 engine.",
             g_web.turn_num, (g_web.turn_num & 1) ? "Spring" : "Autumn", g_web.year_num);
    set_banner(msg);
}

static void toggle_colony_flag(int cid, uint8_t bit, const char *label) {
    if (cid < 0 || cid >= colony_count) return;
    Colony[cid].aux_8f |= COL_AUTO_CONFIGURED_BIT;
    Colony[cid].aux_8f ^= bit;
    char msg[96];
    snprintf(msg, sizeof(msg), "%s: %s %s", (const char *)Colony[cid].name, label,
             (Colony[cid].aux_8f & bit) ? "ON" : "OFF");
    set_banner(msg);
}

static void cycle_colony_role(int cid) {
    if (cid < 0 || cid >= colony_count) return;
    uint8_t cur = (uint8_t)((Colony[cid].aux_8f & COL_AUTO_ROLE_MASK) >> COL_AUTO_ROLE_SHIFT);
    uint8_t nxt = (uint8_t)((cur + 1u) & 3u);
    Colony[cid].aux_8f = (uint8_t)((Colony[cid].aux_8f & ~COL_AUTO_ROLE_MASK) |
                                   COL_AUTO_CONFIGURED_BIT | (nxt << COL_AUTO_ROLE_SHIFT));
    char msg[96];
    snprintf(msg, sizeof(msg), "%s role -> %s", (const char *)Colony[cid].name, ROLE_NAMES[nxt]);
    set_banner(msg);
}

static void sync_policy_all(int cid) {
    if (cid < 0 || cid >= colony_count) return;
    uint8_t flags = Colony[cid].aux_8f & COL_AUTO_ALL_FLAGS;
    int cnt = 0;
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (Colony[i].name[0] && Colony[i].nation == Colony[cid].nation) {
            Colony[i].aux_8f = (uint8_t)((Colony[i].aux_8f & ~COL_AUTO_ALL_FLAGS) |
                                         COL_AUTO_CONFIGURED_BIT | flags);
            cnt++;
        }
    }
    char msg[96];
    snprintf(msg, sizeof(msg), "Synced B/W/S/R policy to %d colonies.", cnt);
    set_banner(msg);
}

static void autowire_routes(int cid) {
    if (cid < 0 || cid >= colony_count) return;
    int wired = 0;
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (!Colony[i].name[0]) continue;
        uint8_t role = (uint8_t)((Colony[i].aux_8f & COL_AUTO_ROLE_MASK) >> COL_AUTO_ROLE_SHIFT);
        if (role == 1 || role == 2) wired++;
    }
    char msg[96];
    snprintf(msg, sizeof(msg), "Auto-Wired %d logistics links (FEED -> HUB -> PORT -> Europe).", wired);
    set_banner(msg);
}

/* =========================================================================
 * 320x200 Authentic 1994 VGA Renderers
 * ========================================================================= */

static void draw_top_menubar(void) {
    vga_draw_bevel_box(g_vga.back, 0, 0, 320, 10, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    const char *menus = "Map   Colony   Europe   Auto(g)   Next Turn(Spc)";
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, menus, 6, 2, c_gold, PAL_BLACK);

    char yr[32];
    snprintf(yr, sizeof(yr), "%d %dg", g_web.year_num, (int)tr_get_nation_treasury(0));
    int w = vga_measure_text(&g_web.font_tiny, yr, 0);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, yr, 314 - w, 2, c_parch, PAL_BLACK);
}

static void render_map_screen(void) {
    const int map_w_tiles = 15;
    const int map_h_tiles = 11;
    const int map_x0 = 0;
    const int map_y0 = 10;

    vga_clear(g_vga.back, c_wood_dark);
    draw_top_menubar();

    /* 1. Render 15x11 authentic 16x16 TERRAIN.SS + PHYS0.SS tiles */
    vga_set_clip(0, map_y0, 240, map_y0 + map_h_tiles * 16);
    for (int ty = 0; ty < map_h_tiles; ty++) {
        int my = g_web.cam_y + ty;
        for (int tx = 0; tx < map_w_tiles; tx++) {
            int mx = g_web.cam_x + tx;
            int sx = map_x0 + tx * 16;
            int sy = map_y0 + ty * 16;
            if (mx < 0 || mx >= 58 || my < 0 || my >= 72) {
                vga_fill_rect(g_vga.back, sx, sy, 16, 16, PAL_BLACK);
                continue;
            }
            uint8_t terr = map_get_terrain(mx, my);
            vga_draw_sprite(g_vga.back, &g_web.terrain_ss, terrain_to_sprite(terr), sx, sy);
            if ((terr & 0x40) && (terr & 0x1F) < 0x18) {
                vga_draw_sprite(g_vga.back, &g_web.phys_ss, 4, sx, sy);
            }
        }
    }

    /* 2. Draw colonies (ICONS.SS 0..3) + colony name banners */
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (!Colony[i].name[0]) continue;
        int tx = Colony[i].x - g_web.cam_x;
        int ty = Colony[i].y - g_web.cam_y;
        if (tx < 0 || tx >= map_w_tiles || ty < 0 || ty >= map_h_tiles) continue;
        int sx = map_x0 + tx * 16;
        int sy = map_y0 + ty * 16;
        int cspr = 3;
        if (Colony[i].buildings[0] & 0x01) cspr = 0;
        if (Colony[i].buildings[0] & 0x02) cspr = 1;
        vga_draw_sprite(g_vga.back, &g_web.icons_ss, cspr, sx - 2, sy - 2);
        vga_draw_text_colored(g_vga.back, &g_web.font_tiny, (const char *)Colony[i].name, sx - 8, sy + 14, c_gold, PAL_BLACK);
    }

    /* 3. Draw units (ICONS.SS) */
    for (int i = 0; i < unit_count && i < DOS_MAX_UNITS; i++) {
        if (Unit[i].type == 0xFF) continue;
        int tx = Unit[i].x - g_web.cam_x;
        int ty = Unit[i].y - g_web.cam_y;
        if (tx < 0 || tx >= map_w_tiles || ty < 0 || ty >= map_h_tiles) continue;
        int sx = map_x0 + tx * 16;
        int sy = map_y0 + ty * 16;
        vga_draw_sprite(g_vga.back, &g_web.icons_ss, unit_to_icon_sprite(Unit[i].type), sx, sy);
    }

    /* 4. Draw blinking map cursor */
    int cx = g_web.cur_x - g_web.cam_x;
    int cy = g_web.cur_y - g_web.cam_y;
    if (cx >= 0 && cx < map_w_tiles && cy >= 0 && cy < map_h_tiles) {
        int sx = map_x0 + cx * 16;
        int sy = map_y0 + cy * 16;
        uint8_t col = ((g_web.tick_count / 12) & 1) ? c_gold : PAL_WHITE;
        vga_draw_rect_outline(g_vga.back, sx, sy, sx + 15, sy + 15, col);
    }
    vga_reset_clip();

    /* 5. Right-Hand Wood Sidebar (x=240..319, y=10..199) */
    vga_draw_bevel_box(g_vga.back, 240, 10, 80, 190, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);

    /* Minimap (58x72 in x=251..308, y=15..86) */
    vga_draw_rect_outline(g_vga.back, 250, 14, 309, 87, PAL_BLACK);
    for (int my = 0; my < 72; my++) {
        for (int mx = 0; mx < 58; mx++) {
            uint8_t terr = map_get_terrain(mx, my);
            uint8_t px = ((terr & 0x1F) >= 0x19) ? c_ocean : c_green;
            g_vga.back[(15 + my) * VGA_WIDTH + (251 + mx)] = px;
        }
    }
    for (int i = 0; i < colony_count && i < DOS_MAX_COLONIES; i++) {
        if (!Colony[i].name[0]) continue;
        vga_fill_rect(g_vga.back, 251 + Colony[i].x - 1, 15 + Colony[i].y - 1, 3, 3, c_gold);
    }
    vga_draw_rect_outline(g_vga.back, 251 + g_web.cam_x, 15 + g_web.cam_y,
                          251 + g_web.cam_x + map_w_tiles, 15 + g_web.cam_y + map_h_tiles, PAL_WHITE);

    /* Info box on parchment */
    vga_draw_bevel_box(g_vga.back, 245, 92, 70, 56, c_parch, PAL_WHITE, c_parch_dark, PAL_BLACK);
    char line[32];
    snprintf(line, sizeof(line), "%s", NATION_NAMES[0]);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, line, 249, 96, c_ink, 0xFF);
    snprintf(line, sizeof(line), "Turn %d", g_web.turn_num);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, line, 249, 105, c_ink, 0xFF);
    snprintf(line, sizeof(line), "Gold: %d", (int)tr_get_nation_treasury(0));
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, line, 249, 114, c_ink, 0xFF);
    snprintf(line, sizeof(line), "Tax: %d%%", g_web.tax_rate);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, line, 249, 123, c_ink, 0xFF);
    snprintf(line, sizeof(line), "Colonies: %d", (int)colony_count);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, line, 249, 132, c_ink, 0xFF);

    /* Sidebar action buttons */
    vga_draw_bevel_box(g_vga.back, 245, 153, 70, 14, c_wood_dark, c_wood_hi, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, "Colony", 245, 70, 157, c_gold, PAL_BLACK);

    vga_draw_bevel_box(g_vga.back, 245, 169, 70, 14, c_wood_dark, c_wood_hi, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, "Europe", 245, 70, 173, c_parch, PAL_BLACK);

    vga_draw_bevel_box(g_vga.back, 245, 185, 70, 13, c_wax, c_gold, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, "End Turn", 245, 70, 188, c_gold, PAL_BLACK);

    /* Bottom status strip (clipped so text never overflows into sidebar) */
    vga_draw_bevel_box(g_vga.back, 0, 186, 240, 14, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    if (g_web.banner_msg[0]) {
        vga_set_clip(4, 187, 236, 199);
        vga_draw_text_colored(g_vga.back, &g_web.font_tiny, g_web.banner_msg, 4, 190, c_parch, PAL_BLACK);
        vga_reset_clip();
    }
}

static void render_automation_menu_overlay(int cid) {
    const int bx = 42, by = 22, bw = 236, bh = 156;
    vga_draw_bevel_box(g_vga.back, bx, by, bw, bh, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    vga_draw_bevel_box(g_vga.back, bx + 4, by + 4, bw - 8, 16, c_wood_dark, c_wood_hi, PAL_BLACK, PAL_BLACK);

    char title[64];
    snprintf(title, sizeof(title), "COLONY AUTOMATION: %s", (const char *)Colony[cid].name);
    vga_draw_text_centered(g_vga.back, &g_web.font_intr, title, bx + 4, bw - 8, by + 7, c_gold, PAL_BLACK);

    uint8_t f = Colony[cid].aux_8f;
    uint8_t role = (uint8_t)((f & COL_AUTO_ROLE_MASK) >> COL_AUTO_ROLE_SHIFT);

    char items[10][64];
    int checks[10] = {
        (f & COL_AUTO_BUILD_BIT)    ? 1 : 0,
        (f & COL_AUTO_WORKERS_BIT)  ? 1 : 0,
        (f & COL_AUTO_SPOILAGE_BIT) ? 1 : 0,
        (f & COL_AUTO_RESERVE_BIT)  ? 1 : 0,
        -1, -1, -1, -1, -1, -1
    };
    snprintf(items[0], 64, "1. Auto-Build Queue (q)");
    snprintf(items[1], 64, "2. Auto-Assign Workers (w)");
    snprintf(items[2], 64, "3. Spoilage Guard - Bells (s)");
    snprintf(items[3], 64, "4. Factory Reserve 100 (r)");
    snprintf(items[4], 64, "5. Logistics Role: %s (h)", ROLE_NAMES[role]);
    snprintf(items[5], 64, "6. Toggle All B/W/S/R (a)");
    snprintf(items[6], 64, "7. Optimize Workers Now (o)");
    snprintf(items[7], 64, "8. Apply Policy to All (k)");
    snprintf(items[8], 64, "9. Auto-Wire Trade Routes (t)");
    snprintf(items[9], 64, "0. Close Menu (Esc)");

    vga_draw_bevel_box(g_vga.back, bx + 6, by + 23, bw - 12, 126, c_parch, PAL_WHITE, c_parch_dark, PAL_BLACK);
    for (int i = 0; i < 10; i++) {
        int ry = by + 27 + i * 12;
        int sel = (i == g_web.auto_menu_cursor);
        if (sel) {
            vga_fill_rect(g_vga.back, bx + 9, ry - 1, bw - 18, 10, c_wood_mid);
        }
        if (checks[i] >= 0) {
            uint8_t box_col = sel ? c_gold : c_ink;
            vga_draw_rect_outline(g_vga.back, bx + 13, ry, bx + 20, ry + 7, box_col);
            if (checks[i]) {
                vga_fill_rect(g_vga.back, bx + 15, ry + 2, 4, 4, sel ? c_green : c_wax);
            }
        }
        vga_draw_text_colored(g_vga.back, &g_web.font_tiny, items[i], bx + 25, ry + 1,
                              sel ? c_gold : c_ink, sel ? PAL_BLACK : 0xFF);
    }
}

static void render_colony_screen(void) {
    int cid = g_web.selected_colony;
    if (cid < 0 || cid >= colony_count) cid = 0;
    const struct Colony *col = &Colony[cid];

    vga_clear(g_vga.back, c_wood_dark);

    /* 1. Top Colony Title Bar with authentic native [AUTO g] badge */
    vga_draw_bevel_box(g_vga.back, 0, 0, 320, 14, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    char hdr[64];
    snprintf(hdr, sizeof(hdr), "%s  (Pop %d)", (const char *)col->name, (int)col->population);
    vga_draw_text_colored(g_vga.back, &g_web.font_intr, hdr, 6, 3, c_gold, PAL_BLACK);

    uint8_t af = col->aux_8f;
    uint8_t role = (uint8_t)((af & COL_AUTO_ROLE_MASK) >> COL_AUTO_ROLE_SHIFT);
    char badge[32];
    snprintf(badge, sizeof(badge), "AUTO %c%c%c%c %s (g)",
             (af & COL_AUTO_BUILD_BIT)    ? 'B' : '-',
             (af & COL_AUTO_WORKERS_BIT)  ? 'W' : '-',
             (af & COL_AUTO_SPOILAGE_BIT) ? 'S' : '-',
             (af & COL_AUTO_RESERVE_BIT)  ? 'R' : '-',
             ROLE_NAMES[role]);
    vga_draw_bevel_box(g_vga.back, 166, 1, 100, 12, c_wood_dark, c_green, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, badge, 166, 100, 4, c_green, PAL_BLACK);

    vga_draw_bevel_box(g_vga.back, 270, 1, 48, 12, c_wax, c_gold, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, "Map", 270, 48, 4, c_gold, PAL_BLACK);

    /* 2. Authentic COLONY.PIK landscape backdrop + BUILDING.SS buildings */
    vga_set_clip(0, 14, 320, 86);
    vga_blit_pik(g_vga.back, &g_web.colony_pik, 0, 14);
    vga_draw_sprite(g_vga.back, &g_web.bldg_ss, 9,  10, 22);  /* Town Hall */
    vga_draw_sprite(g_vga.back, &g_web.bldg_ss, 15, 92, 42);  /* Warehouse */
    vga_draw_sprite(g_vga.back, &g_web.bldg_ss, 3,  168, 38); /* Armory */
    vga_draw_sprite(g_vga.back, &g_web.bldg_ss, 0,  238, 44); /* Stockade */
    vga_reset_clip();

    /* 3. Middle band: Left = 3x3 Terrain Work Ring, Right = Build Queue & Colonists */
    vga_draw_bevel_box(g_vga.back, 0, 86, 320, 70, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);

    vga_draw_rect_outline(g_vga.back, 7, 91, 58, 142, PAL_BLACK);
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int mx = col->x + dx;
            int my = col->y + dy;
            uint8_t terr = map_get_terrain(mx, my);
            int sx = 8 + (dx + 1) * 16;
            int sy = 92 + (dy + 1) * 16;
            vga_draw_sprite(g_vga.back, &g_web.terrain_ss, terrain_to_sprite(terr), sx, sy);
            if (dx == 0 && dy == 0) {
                vga_draw_sprite(g_vga.back, &g_web.icons_ss, 3, sx - 2, sy - 2);
            }
        }
    }

    vga_draw_bevel_box(g_vga.back, 66, 91, 148, 60, c_parch, PAL_WHITE, c_parch_dark, PAL_BLACK);
    char buf[64];
    int bidx = col->building_in_production & 15;
    snprintf(buf, sizeof(buf), "Build: %s (%d ham)", BLDG_NAMES[bidx], (int)col->hammers);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, buf, 71, 96, c_ink, 0xFF);
    snprintf(buf, sizeof(buf), "Bells: %u   Tier: %d", (unsigned)col->rebel_dividend, (int)col->storage_capacity_tier);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, buf, 71, 106, c_ink, 0xFF);
    int wh_cap = 100;
#if defined(COL_PATCH_FULL)
    wh_cap = (col->storage_capacity_tier == 0) ? 200 : (col->storage_capacity_tier == 1 ? 400 : 600);
#else
    wh_cap = (col->storage_capacity_tier == 0) ? 100 : (col->storage_capacity_tier == 1 ? 200 : 300);
#endif
    snprintf(buf, sizeof(buf), "Warehouse Cap: %d / good", wh_cap);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, buf, 71, 116, c_ink, 0xFF);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, "Press (g) for Automation Menu", 71, 128, c_wax, 0xFF);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, "Press Space for Next Turn", 71, 138, c_ink, 0xFF);

    /* Colonist Dock */
    vga_draw_bevel_box(g_vga.back, 218, 91, 96, 60, c_wood_dark, c_wood_hi, PAL_BLACK, PAL_BLACK);
    vga_draw_text_colored(g_vga.back, &g_web.font_tiny, "Colonists", 223, 95, c_gold, PAL_BLACK);
    int show_c = col->population < 6 ? col->population : 6;
    for (int i = 0; i < show_c; i++) {
        vga_draw_sprite(g_vga.back, &g_web.icons_ss, 81 + (i % 6), 222 + i * 14, 108);
    }

    /* 4. Bottom Warehouse Cargo Strip (y=156..199) with real ICONS.SS goods (22..37) */
    vga_draw_bevel_box(g_vga.back, 0, 156, 320, 44, c_wood_dark, c_wood_hi, PAL_BLACK, PAL_BLACK);
    for (int g = 0; g < 16; g++) {
        int gx = 2 + g * 20;
        vga_draw_sprite(g_vga.back, &g_web.icons_ss, 22 + g, gx, 162);
        char qty[8];
        snprintf(qty, sizeof(qty), "%d", (int)col->stock[g]);
        uint8_t qcol = (col->stock[g] >= wh_cap) ? PAL_LTRED : (col->stock[g] > 0 ? c_gold : PAL_LTGRAY);
        vga_draw_text_centered(g_vga.back, &g_web.font_tiny, qty, gx, 18, 186, qcol, PAL_BLACK);
    }

    if (g_web.auto_menu_open) {
        render_automation_menu_overlay(cid);
    }
}

static void render_europe_screen(void) {
    vga_clear(g_vga.back, c_wood_dark);
    if (g_web.europe_pik.pixels) {
        vga_blit_pik(g_vga.back, &g_web.europe_pik, 0, 14);
    }
    vga_draw_bevel_box(g_vga.back, 0, 0, 320, 14, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    vga_draw_text_colored(g_vga.back, &g_web.font_intr, "LONDON — EUROPEAN MARKET", 6, 3, c_gold, PAL_BLACK);
    vga_draw_bevel_box(g_vga.back, 270, 1, 48, 12, c_wax, c_gold, PAL_BLACK, PAL_BLACK);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, "Map", 270, 48, 4, c_gold, PAL_BLACK);

    vga_draw_bevel_box(g_vga.back, 0, 142, 320, 58, c_wood_mid, c_wood_hi, c_wood_dark, PAL_BLACK);
    select_europe_nation(0);
    for (int g = 0; g < 16; g++) {
        int gx = 2 + g * 20;
        vga_draw_sprite(g_vga.back, &g_web.icons_ss, 22 + g, gx, 148);
        int bid = get_europe_adjusted_commodity_price((int16_t)g);
        if (bid <= 0) bid = 2 + (g % 7);
        char pr[10];
        snprintf(pr, sizeof(pr), "%d/%d", bid, bid + 1);
        vga_draw_text_centered(g_vga.back, &g_web.font_tiny, pr, gx, 18, 174, c_gold, PAL_BLACK);
    }
    char gbuf[80];
    snprintf(gbuf, sizeof(gbuf), "Treasury: %d gold   Tax Rate: %d%%   Press Esc or click Map",
             (int)tr_get_nation_treasury(0), g_web.tax_rate);
    vga_draw_text_centered(g_vga.back, &g_web.font_tiny, gbuf, 0, 320, 188, c_parch, PAL_BLACK);
}

static void render_frame(void) {
    if (g_web.view == VIEW_COLONY)      render_colony_screen();
    else if (g_web.view == VIEW_EUROPE) render_europe_screen();
    else                                render_map_screen();
    vga_present_back_to_front();
    vga_update_rgba();
}

/* =========================================================================
 * Exported Web-Native API
 * ========================================================================= */

WEB_EXPORT int web_init(const char *asset_dir) {
    memset(&g_web, 0, sizeof(g_web));
    vga_init();
    if (load_all_assets(asset_dir) != 0) {
        return -1;
    }
    init_demo_empire();
    render_frame();
    return 0;
}

WEB_EXPORT void web_tick(void) {
    g_web.tick_count++;
    if (g_web.banner_timer > 0) g_web.banner_timer--;
    render_frame();
}

WEB_EXPORT uint32_t *web_get_rgba_ptr(void) {
    return g_vga.rgba;
}

WEB_EXPORT void web_mouse_move(int x, int y) {
    g_web.mouse_x = x;
    g_web.mouse_y = y;
    if (g_web.view == VIEW_COLONY && g_web.auto_menu_open) {
        if (x >= 48 && x <= 272 && y >= 48 && y < 168) {
            int row = (y - 48) / 12;
            if (row >= 0 && row < 10) g_web.auto_menu_cursor = row;
        }
    }
}

static void trigger_auto_menu_item(int row) {
    int cid = g_web.selected_colony;
    switch (row) {
        case 0: toggle_colony_flag(cid, COL_AUTO_BUILD_BIT,    "Auto-Build Queue"); break;
        case 1: toggle_colony_flag(cid, COL_AUTO_WORKERS_BIT,  "Auto-Assign Workers"); break;
        case 2: toggle_colony_flag(cid, COL_AUTO_SPOILAGE_BIT, "Spoilage Guard"); break;
        case 3: toggle_colony_flag(cid, COL_AUTO_RESERVE_BIT,  "Factory Reserve"); break;
        case 4: cycle_colony_role(cid); break;
        case 5: {
            uint8_t cur = Colony[cid].aux_8f & COL_AUTO_ALL_FLAGS;
            Colony[cid].aux_8f |= COL_AUTO_CONFIGURED_BIT;
            if (cur == COL_AUTO_ALL_FLAGS) Colony[cid].aux_8f &= (uint8_t)~COL_AUTO_ALL_FLAGS;
            else Colony[cid].aux_8f |= COL_AUTO_ALL_FLAGS;
            set_banner("Toggled all colony automation flags.");
            break;
        }
        case 6:
            ovl03_process_colony_turn((int16_t)cid);
            set_banner("Optimized colony workers now.");
            break;
        case 7: sync_policy_all(cid); break;
        case 8: autowire_routes(cid); break;
        case 9: g_web.auto_menu_open = 0; break;
    }
}

WEB_EXPORT void web_mouse_down(int x, int y, int button) {
    (void)button;
    if (g_web.view == VIEW_MAP) {
        if (y < 10) {
            if (x >= 26 && x < 68)       { g_web.view = VIEW_COLONY; }
            else if (x >= 68 && x < 110) { g_web.view = VIEW_EUROPE; }
            else if (x >= 110 && x < 158){ g_web.view = VIEW_COLONY; g_web.auto_menu_open = 1; }
            else if (x >= 158 && x < 240){ do_end_turn(); }
            render_frame();
            return;
        }
        if (x >= 245 && x <= 315) {
            if (y >= 15 && y < 87) {
                g_web.cam_x = (x - 251) - 7;
                g_web.cam_y = (y - 15) - 5;
                if (g_web.cam_x < 0) g_web.cam_x = 0;
                if (g_web.cam_y < 0) g_web.cam_y = 0;
                if (g_web.cam_x > 43) g_web.cam_x = 43;
                if (g_web.cam_y > 61) g_web.cam_y = 61;
            } else if (y >= 153 && y <= 167) {
                g_web.view = VIEW_COLONY;
            } else if (y >= 169 && y <= 183) {
                g_web.view = VIEW_EUROPE;
            } else if (y >= 185 && y <= 198) {
                do_end_turn();
            }
            render_frame();
            return;
        }
        if (x < 240 && y >= 10 && y < 186) {
            int mx = g_web.cam_x + x / 16;
            int my = g_web.cam_y + (y - 10) / 16;
            g_web.cur_x = mx;
            g_web.cur_y = my;
            int cid = find_colony_at(mx, my);
            if (cid >= 0) {
                g_web.selected_colony = cid;
                g_web.view = VIEW_COLONY;
                g_web.auto_menu_open = 0;
            }
            render_frame();
        }
    } else if (g_web.view == VIEW_COLONY) {
        if (g_web.auto_menu_open) {
            if (x >= 48 && x <= 272 && y >= 48 && y < 168) {
                int row = (y - 48) / 12;
                if (row >= 0 && row < 10) trigger_auto_menu_item(row);
            } else {
                g_web.auto_menu_open = 0;
            }
            render_frame();
            return;
        }
        if (y < 14) {
            if (x >= 166 && x <= 266) g_web.auto_menu_open = 1;
            else if (x >= 270) g_web.view = VIEW_MAP;
            render_frame();
        }
    } else if (g_web.view == VIEW_EUROPE) {
        if (y < 14 && x >= 270) {
            g_web.view = VIEW_MAP;
            render_frame();
        }
    }
}

WEB_EXPORT void web_key_down(int key) {
    if (g_web.view == VIEW_COLONY && g_web.auto_menu_open) {
        if (key == 27 || key == '0') { g_web.auto_menu_open = 0; }
        else if (key == '1' || key == 'q') trigger_auto_menu_item(0);
        else if (key == '2' || key == 'w') trigger_auto_menu_item(1);
        else if (key == '3' || key == 's') trigger_auto_menu_item(2);
        else if (key == '4' || key == 'r') trigger_auto_menu_item(3);
        else if (key == '5' || key == 'h') trigger_auto_menu_item(4);
        else if (key == '6' || key == 'a') trigger_auto_menu_item(5);
        else if (key == '7' || key == 'o') trigger_auto_menu_item(6);
        else if (key == '8' || key == 'k') trigger_auto_menu_item(7);
        else if (key == '9' || key == 't') trigger_auto_menu_item(8);
        else if (key == 38 && g_web.auto_menu_cursor > 0) g_web.auto_menu_cursor--;
        else if (key == 40 && g_web.auto_menu_cursor < 9) g_web.auto_menu_cursor++;
        else if (key == 13) trigger_auto_menu_item(g_web.auto_menu_cursor);
        render_frame();
        return;
    }

    if (key == ' ' || key == 13) {
        do_end_turn();
    } else if (key == 'g' || key == 'G') {
        g_web.view = VIEW_COLONY;
        g_web.auto_menu_open = !g_web.auto_menu_open;
    } else if (key == 'e' || key == 'E') {
        g_web.view = (g_web.view == VIEW_EUROPE) ? VIEW_MAP : VIEW_EUROPE;
    } else if (key == 'c' || key == 'C') {
        g_web.view = VIEW_COLONY;
    } else if (key == 27) {
        g_web.view = VIEW_MAP;
        g_web.auto_menu_open = 0;
    } else if (g_web.view == VIEW_COLONY) {
        if (key == 'q') trigger_auto_menu_item(0);
        else if (key == 'w') trigger_auto_menu_item(1);
        else if (key == 's') trigger_auto_menu_item(2);
        else if (key == 'r') trigger_auto_menu_item(3);
        else if (key == 'h') trigger_auto_menu_item(4);
        else if (key == 'a') trigger_auto_menu_item(5);
        else if (key == 'o') trigger_auto_menu_item(6);
        else if (key == 'k') trigger_auto_menu_item(7);
        else if (key == 't') trigger_auto_menu_item(8);
    } else if (g_web.view == VIEW_MAP) {
        if (key == 37 && g_web.cam_x > 0)  g_web.cam_x--;
        if (key == 39 && g_web.cam_x < 43) g_web.cam_x++;
        if (key == 38 && g_web.cam_y > 0)  g_web.cam_y--;
        if (key == 40 && g_web.cam_y < 61) g_web.cam_y++;
    }
    render_frame();
}
