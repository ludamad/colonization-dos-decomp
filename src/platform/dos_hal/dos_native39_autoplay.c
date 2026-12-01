/* Read-only g_dos_ram observer and UI-legal autoplayer for out/colonize_native39.
 *
 * Strictly read-only on g_dos_ram[] / g_dos_ds[]: NEVER mutates game state.
 * Emits ONLY legal 1994 BIOS keys and INT 33h mouse events consumed by the
 * real 37-module game loop (ovl_01, ovl_02, ovl_04, ovl_06, ovl_23, etc.).
 *
 * Safety invariants (per AGENTS.md):
 *   - NEVER emit Esc on the map screen (opens Exit to DOS dialog).
 *   - NEVER use raw Enter as normal end-turn on map (use Space).
 *   - On colony-name dialog, emit ONLY Enter.
 *   - On landfall dialog, emit Down then Enter in two separate steps.
 *   - Use (owner_flags & 0x0F) == nation for European unit ownership.
 */
#include "dos_hal.h"
#include <dlfcn.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Read-only little-endian helpers over g_dos_ds ──────────────────────── */
static inline uint16_t rd16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static inline int16_t rd16s(const uint8_t *p) {
    return (int16_t)rd16(p);
}
static inline int32_t rd32s(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                     ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

/* ── Real 1994 DGROUP offsets (verified against gen_ds_layout.S) ────────── */
#define DS_COLONY_DX         0x00C8u /* colony_x_coords[20] (int8_t) */
#define DS_COLONY_DY         0x00DEu /* colony_y_coords[20] (int8_t) */
#define DS_INDEP_PENDING     0x0104u /* ovl03_independence_pending (1 = VICTORY!) */
#define DS_MAP_TERRAIN_FAR   0x015Cu /* Layer A: terrain + forest/river */
#define DS_MAP_LAYER_B_FAR   0x0160u /* Layer B: improvements (0x08=road, 0x40=plowed) */
#define DS_MAP_LAYER_D_FAR   0x0168u /* Layer D: visibility ((1 << (4+nation)) = explored) */
#define DS_BLDG_SLOT_XY      0x0266u /* 15 pairs of (u16 x, u16 y) for colony panorama */
#define DS_COLONY_VIEW_FLAG  0x0890u
#define DS_EUROPE_VIEW_FLAG  0x0892u
#define DS_EUROPE_PANEL      0x0F9Au /* 0=cargo, 1=ships, 2=dock units */
#define DS_EUROPE_SHIP_CNT   0x0FA2u
#define DS_DIALOG_PORTRAIT   0x1F66u
#define DS_UNITS_BASE        0x3144u /* Unit[300], stride 28 */
#define DS_HEAD_BASE         0x5370u /* Head, 156 bytes */
#define DS_GAME_OPTS_LOW     0x5382u /* game_options_low */
#define DS_TRADE_ROUTE_CNT   0x53A0u /* trade_route_count */
#define DS_DECL_CENTURY      0x53A7u /* declaration_year_century (>0 once Independence declared!) */
#define DS_ENDGAME_ACTIVE    0x53C2u /* ovl03_endgame_active */
#define DS_REBEL_PCT         0x53D0u /* rebel_percent_global (0..100) */
#define DS_KING_NATION       0x53D2u /* display_lookup_secondary_index (-1 pre-war) */
#define DS_INDEP_ALLY        0x53D4u /* independence_ally (-1 none) */
#define DS_REF_COUNTS        0x53DAu /* royal_force_counts[4]: Reg, Cav, MoW, Art */
#define DS_PLAYERS_BASE      0x540Eu /* Player[4], stride 52 */
#define DS_TRIBES_BASE       0x54ECu /* Tribe[71], stride 18 */
#define DS_COLONIES_BASE     0x5D46u /* Colony[50], stride 202 */
#define DS_MAP_WIDTH         0x853Au
#define DS_MAP_HEIGHT        0x853Cu
#define DS_CURRENT_COLONY    0x8542u /* near ptr to active Colony[] */
#define DS_NATIONS_BASE      0x8808u /* Nation[4], stride 316 */
#define DS_NATION_DIP_BASE   0x883Cu /* Nation[n] diplomacy bytes: 0x20=contact, 0x40=peace */
#define DS_CARGO_BLDG_MAP    0x8E82u /* cargo_building_map[15] (int8_t building ID per slot) */
#define DS_EUROPE_DOCK_CNT   0x9E2Au

#define UNIT_STRIDE   28u
#define TRIBE_STRIDE  18u
#define COLONY_STRIDE 202u
#define NATION_STRIDE 316u

/* BIOS 16-bit keycodes matching dos_hal_core.c */
#define K_ENTER 0x1C0Du
#define K_ESC   0x011Bu
#define K_SPACE 0x3920u
#define K_UP    0x4800u
#define K_DOWN  0x5000u
#define K_LEFT  0x4B00u
#define K_RIGHT 0x4D00u
#define K_HOME  0x4700u /* NW */
#define K_PGUP  0x4900u /* NE */
#define K_END   0x4F00u /* SW */
#define K_PGDN  0x5100u /* SE */
#define K_ALT_O 0x1800u /* Alt+O = ORDERS menu */
#define K_ALT_T 0x1400u /* Alt+T = TRADE menu */

/* Screen classes inferred from real 1994 call stack + DGROUP flags */
typedef enum {
    SCR_PRE_GAME = 0,
    SCR_DIALOG,
    SCR_COLONY,
    SCR_EUROPE,
    SCR_MAP,
    SCR_OTHER
} Native39Screen;

static Native39Screen detect_screen(const char **out_sym, int *out_in_purchase, int *out_in_col_buy) {
    uint16_t year = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    void *frames[28];
    int nf, i;
    int saw_map = 0, saw_colony = 0, saw_europe = 0, saw_dialog = 0;
    const char *dlg_sym = "";

    if (out_sym) *out_sym = "";
    if (out_in_purchase) *out_in_purchase = 0;
    if (out_in_col_buy) *out_in_col_buy = 0;
    if (year == 0 || unit_count == 0) return SCR_PRE_GAME;

    nf = backtrace(frames, 28);
    for (i = 0; i < nf; ++i) {
        Dl_info info;
        if (dladdr(frames[i], &info) && info.dli_sname) {
            const char *s = info.dli_sname;
            if (strstr(s, "confirm_europe_purchase")) {
                if (out_in_purchase) *out_in_purchase = 1;
            }
            if (strstr(s, "ovl02_show_colony_purchase_offer") || strstr(s, "show_colony_purchase_offer")) {
                if (out_in_col_buy) *out_in_col_buy = 1;
            }
            if (!saw_dialog && (strstr(s, "run_loaded_dialog") || strstr(s, "ovl01_show_unit_tutorial") ||
                                strstr(s, "ovl_23") || strstr(s, "run_dialog") ||
                                strstr(s, "ovl10_run_menu") || strstr(s, "edit_trade_route_dialog") ||
                                strstr(s, "choose_trade_route_dialog") || strstr(s, "choose_trade_stop_dialog"))) {
                saw_dialog = 1;
                dlg_sym = s;
            }
            if (strstr(s, "ovl02_run_colony_screen")) saw_colony = 1;
            if (strstr(s, "ovl04_") || strstr(s, "europe_routine_")) saw_europe = 1;
            if (strstr(s, "ovl01_routine_10f0")) saw_map = 1;
        }
    }

    if (rd16(g_dos_ds + DS_DIALOG_PORTRAIT) != 0 || saw_dialog) {
        if (out_sym) *out_sym = dlg_sym[0] ? dlg_sym : "ds_1f66_portrait";
        return SCR_DIALOG;
    }
    if (saw_colony || rd16(g_dos_ds + DS_COLONY_VIEW_FLAG) != 0) {
        if (out_sym) *out_sym = "colony";
        return SCR_COLONY;
    }
    if (saw_europe || rd16(g_dos_ds + DS_EUROPE_VIEW_FLAG) != 0) {
        if (out_sym) *out_sym = "europe";
        return SCR_EUROPE;
    }
    if (saw_map) {
        if (out_sym) *out_sym = "map";
        return SCR_MAP;
    }
    return SCR_OTHER;
}

/* ── Terrain & Unit Helpers (100% read-only) ────────────────────────────── */
static int is_ocean_tile(uint8_t t) {
    uint8_t base = (uint8_t)(t & 0x1Fu);
    return (base == 0x19u || base == 0x1Au);
}

static int is_high_seas_tile(uint8_t t) {
    return ((uint8_t)(t & 0x1Fu) == 0x1Au);
}

static int is_ship_type(uint8_t utype) {
    return (utype >= 13 && utype <= 18);
}

static int is_military_type(uint8_t utype) {
    return (utype == 1 || utype == 4 || (utype >= 6 && utype <= 9) || utype == 11);
}

static int can_found_colony_type(uint8_t utype) {
    if (is_ship_type(utype) || is_military_type(utype)) return 0;
    if (utype == 10 || utype == 12 || utype >= 19) return 0;
    return 1;
}

static int ship_hold_capacity(uint8_t utype) {
    switch (utype) {
        case 13: case 16: return 2;
        case 14: case 17: return 4;
        case 15: case 18: return 6;
        default: return 0;
    }
}

static const uint8_t *get_terrain_ptr(int *out_w, int *out_h) {
    int w = (int)rd16(g_dos_ds + DS_MAP_WIDTH);
    int h = (int)rd16(g_dos_ds + DS_MAP_HEIGHT);
    const uint8_t *p;
    if (w < 10 || w > 128 || h < 10 || h > 128) return NULL;
    p = (const uint8_t *)dos_hal_read_far_slot(DS_MAP_TERRAIN_FAR);
    if (!p) return NULL;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    return p;
}

static const uint8_t *get_layer_b_ptr(void) {
    return (const uint8_t *)dos_hal_read_far_slot(DS_MAP_LAYER_B_FAR);
}

static const uint8_t *get_layer_d_ptr(void) {
    return (const uint8_t *)dos_hal_read_far_slot(DS_MAP_LAYER_D_FAR);
}

static int find_opened_colony(int nation, int fallback) {
    uint16_t off = rd16(g_dos_ds + DS_CURRENT_COLONY);
    if (off >= DS_COLONIES_BASE && off < DS_COLONIES_BASE + 50u * COLONY_STRIDE) {
        uint32_t delta = (uint32_t)(off - DS_COLONIES_BASE);
        if ((delta % COLONY_STRIDE) == 0u) {
            int idx = (int)(delta / COLONY_STRIDE);
            const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)idx * COLONY_STRIDE;
            if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) return idx;
        }
    }
    return fallback;
}

static int native_is_hostile(int nation, int tribe_nation) {
    if (nation < 0 || nation >= 4 || tribe_nation < 4 || tribe_nation >= 12) return 0;
    uint8_t dip = g_dos_ds[DS_NATION_DIP_BASE + (uint32_t)nation * NATION_STRIDE + (uint32_t)tribe_nation];
    /* Contacted (0x20) and NOT at peace (!0x40) => at war with this tribe */
    if ((dip & 0x20u) != 0u && (dip & 0x40u) == 0u) return 1;
    return 0;
}

static int nearest_tribe_dist(int x, int y) {
    int tcount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
    int i, best = 9999;
    if (tcount > 71) tcount = 71;
    for (i = 0; i < tcount; ++i) {
        const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
        if (tr[4] > 0) {
            int dx = abs((int)tr[0] - x);
            int dy = abs((int)tr[1] - y);
            int d = dx > dy ? dx : dy;
            if (d < best) best = d;
        }
    }
    return best;
}

static int count_my_ships(int nation) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int i, n = 0;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) == nation && is_ship_type(u[2])) n++;
    }
    return n;
}

static int tile_is_coastal(const uint8_t *terr, int w, int h, int x, int y) {
    int dx, dy;
    if (!terr || x < 1 || x >= w - 1 || y < 1 || y >= h - 1) return 0;
    for (dy = -1; dy <= 1; ++dy) {
        for (dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            if (is_ocean_tile(terr[(y + dy) * w + (x + dx)])) return 1;
        }
    }
    return 0;
}

static int colony_sellable_stock(int col_idx);

static int find_nearest_coastal_colony(const uint8_t *terr, int w, int h, int x, int y,
                                       int nation, int min_sellable, int *out_cx, int *out_cy) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = -1, best_d = 9999;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
            int cx = (int)c[0x00], cy = (int)c[0x01];
            if (!tile_is_coastal(terr, w, h, cx, cy)) continue;
            if (min_sellable > 0 && colony_sellable_stock(i) < min_sellable) continue;
            {
                int d = abs(cx - x) + abs(cy - y);
                if (d < best_d) {
                    best_d = d;
                    best = i;
                    if (out_cx) *out_cx = cx;
                    if (out_cy) *out_cy = cy;
                }
            }
        }
    }
    return best;
}

static int tile_is_land(const uint8_t *terr, int w, int h, int x, int y) {
    if (!terr || x < 1 || x >= w - 1 || y < 1 || y >= h - 1) return 0;
    return !is_ocean_tile(terr[y * w + x]);
}

static int tile_is_ocean(const uint8_t *terr, int w, int h, int x, int y) {
    if (!terr || x < 0 || x >= w || y < 0 || y >= h) return 0;
    return is_ocean_tile(terr[y * w + x]);
}

static int human_nation(void) {
    int i;
    for (i = 0; i < 4; ++i) {
        if (g_dos_ds[DS_PLAYERS_BASE + (uint32_t)i * 52u + 0x31u] == 0) return i;
    }
    return 0;
}

static int colony_at(int x, int y, int nation) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if (c[0x1F] > 0 && (int)c[0x00] == x && (int)c[0x01] == y && (nation < 0 || (int)c[0x1A] == nation)) {
            return i;
        }
    }
    return -1;
}

static int find_primary_colony(int nation, int *out_cx, int *out_cy) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = -1, best_pop = -1;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
            if ((int8_t)c[0x1F] > best_pop) {
                best_pop = (int8_t)c[0x1F];
                best = i;
                if (out_cx) *out_cx = (int)c[0x00];
                if (out_cy) *out_cy = (int)c[0x01];
            }
        }
    }
    return best;
}

static int nearest_colony_dist(int x, int y, int nation, int *out_cx, int *out_cy) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = 9999;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if (c[0x1F] > 0 && (nation < 0 || (int)c[0x1A] == nation)) {
            int dx = abs((int)c[0x00] - x);
            int dy = abs((int)c[0x01] - y);
            int d = dx > dy ? dx : dy;
            if (d < best) {
                best = d;
                if (out_cx) *out_cx = (int)c[0x00];
                if (out_cy) *out_cy = (int)c[0x01];
            }
        }
    }
    return best;
}

static int my_colony_count(int nation) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, n = 0;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if (c[0x1F] > 0 && (int)c[0x1A] == nation) n++;
    }
    return n;
}

static int count_my_military(int nation, int *out_art, int *out_at_col, int cx, int cy) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int i, mil = 0, art = 0, at_col = 0;
    uint8_t eu_xy = (uint8_t)(nation - 20);
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) != nation) continue;
        if (is_military_type(u[2])) {
            if (u[0] != eu_xy || u[1] != eu_xy) mil++;
            if (u[2] == 11) art++;
            if (cx >= 0 && (int)u[0] == cx && (int)u[1] == cy) at_col++;
        }
    }
    if (out_art) *out_art = art;
    if (out_at_col) *out_at_col = at_col;
    return mil;
}

static int count_europe_dock_units(int nation) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint8_t eu_xy = (uint8_t)(nation - 20);
    int i, n = 0;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) == nation && u[0] == eu_xy && u[1] == eu_xy && !is_ship_type(u[2])) {
            n++;
        }
    }
    return n;
}

static int find_europe_port_ship(int nation, int *out_free_holds, int *out_cargo_holds, int *out_passengers) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint8_t eu_xy = (uint8_t)(nation - 20);
    int i;
    if (out_free_holds) *out_free_holds = 0;
    if (out_cargo_holds) *out_cargo_holds = 0;
    if (out_passengers) *out_passengers = 0;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) == nation && u[0] == eu_xy && u[1] == eu_xy &&
            is_ship_type(u[2]) && (u[4] & 0x80u) == 0) {
            int cap = ship_hold_capacity(u[2]);
            int cargo = (int)u[0x0C];
            /* Count passengers boarded onto this ship (units at eu_xy with order==sentry/transport?
             * In Colonization, boarded units in Europe leave the dock counter DS:0x9E2A and sit in
             * the ship's cargo/transport count; approximate remaining holds via cap - cargo - boarded). */
            int boarded = 0;
            int j;
            for (j = 0; j < ucount; ++j) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)j * UNIT_STRIDE;
                if (j != i && (int)(pu[3] & 0x0Fu) == nation && !is_ship_type(pu[2]) &&
                    pu[0] == eu_xy && pu[1] == eu_xy && pu[8] == 2) {
                    boarded++;
                }
            }
            if (out_cargo_holds) *out_cargo_holds = cargo;
            if (out_passengers) *out_passengers = boarded;
            if (out_free_holds) *out_free_holds = cap - cargo - boarded;
            return i;
        }
    }
    return -1;
}

static int colony_sellable_stock(int col_idx) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int g, total = 0;
    /* Commodities 1..4 (sugar, tobacco, cotton, furs), 6..7 (ore, silver), 9..13 (rum, cigars, cloth, coats, trade goods) */
    for (g = 1; g <= 13; ++g) {
        if (g == 5 || g == 8) continue; /* keep lumber and horses */
        total += (int)rd16s(c + 0x9Au + (uint32_t)g * 2u);
    }
    return total;
}

static int foreign_unit_or_tribe_at(int x, int y, int nation) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int tcount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
    int i;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)u[0] == x && (int)u[1] == y && (int)(u[3] & 0x0Fu) != nation) {
            return 1;
        }
    }
    if (tcount > 71) tcount = 71;
    for (i = 0; i < tcount; ++i) {
        const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
        if (tr[4] > 0 && (int)tr[0] == x && (int)tr[1] == y) {
            return 1;
        }
    }
    return 0;
}

static int score_colony_site(const uint8_t *terr, int w, int h, int x, int y, int nation) {
    int dx, dy, score = 0, has_coast = 0, has_forest = 0, tribe_d, land_5x5 = 0;
    if (!tile_is_land(terr, w, h, x, y)) return -200;
    if ((terr[y * w + x] & 0x1Fu) == 0x18u) return -200; /* impassable mountain peak */
    if (foreign_unit_or_tribe_at(x, y, nation)) return -200;
    if (nearest_colony_dist(x, y, -1, NULL, NULL) < 3) return -200;
    for (dy = -2; dy <= 2; ++dy) {
        for (dx = -2; dx <= 2; ++dx) {
            if (tile_is_land(terr, w, h, x + dx, y + dy)) land_5x5++;
        }
    }
    for (dy = -1; dy <= 1; ++dy) {
        for (dx = -1; dx <= 1; ++dx) {
            int nx = x + dx, ny = y + dy;
            if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
            uint8_t t = terr[ny * w + nx];
            uint8_t base = (uint8_t)(t & 0x1Fu);
            if (is_ocean_tile(t)) {
                has_coast = 1;
                score += 4;
            } else {
                if ((t & 0x08u) != 0) { has_forest = 1; score += 5; } /* forest */
                if ((t & 0x40u) != 0) score += 6; /* river */
                if (base == 2 || base == 3 || base == 4) score += 5; /* grassland/prairie/savannah */
                else if (base == 1) score += 4; /* plains */
                else score += 1;
            }
        }
    }
    if (has_coast) score += 18;
    if (has_forest) score += 10;
    /* Penalize tiny 1-4 tile islands so colonies settle on real continents with room to expand! */
    if (land_5x5 < 9) score -= 50;
    /* Heavily penalize settling within Chebyshev distance <= 2 of any native village
     * so we avoid stealing native land and provoking immediate raids. */
    tribe_d = nearest_tribe_dist(x, y);
    if (tribe_d <= 1) score -= 120;
    else if (tribe_d == 2) score -= 80;
    return score;
}

static uint16_t dir_to_key(int dx, int dy) {
    if (dx < 0 && dy < 0) return K_HOME;
    if (dx == 0 && dy < 0) return K_UP;
    if (dx > 0 && dy < 0) return K_PGUP;
    if (dx < 0 && dy == 0) return K_LEFT;
    if (dx > 0 && dy == 0) return K_RIGHT;
    if (dx < 0 && dy > 0) return K_END;
    if (dx == 0 && dy > 0) return K_DOWN;
    if (dx > 0 && dy > 0) return K_PGDN;
    return K_SPACE;
}

static uint16_t steer_land_toward(const uint8_t *terr, int w, int h, int ux, int uy,
                                  int tx, int ty, int nation, int avoid_foreign) {
    static const int dirs[8][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };
    int i, best_d = 999999, best_dx = 0, best_dy = 0;
    for (i = 0; i < 8; ++i) {
        int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
        if (!tile_is_land(terr, w, h, nx, ny)) continue;
        if ((terr[ny * w + nx] & 0x1Fu) == 0x18u) continue;
        if (avoid_foreign && foreign_unit_or_tribe_at(nx, ny, nation)) continue;
        {
            int d = (nx - tx) * (nx - tx) + (ny - ty) * (ny - ty);
            if (d < best_d) {
                best_d = d;
                best_dx = dirs[i][0];
                best_dy = dirs[i][1];
            }
        }
    }
    if (best_dx || best_dy) return dir_to_key(best_dx, best_dy);
    return K_SPACE;
}

static int find_expansion_site(const uint8_t *terr, int w, int h, int ux, int uy,
                               int nation, int *out_tx, int *out_ty) {
    int x, y, best_val = -99999, found = 0;
    int min_x = ux - 14, max_x = ux + 14;
    int min_y = uy - 14, max_y = uy + 14;
    if (min_x < 4) min_x = 4;
    if (max_x > w - 5) max_x = w - 5;
    if (min_y < 4) min_y = 4;
    if (max_y > h - 5) max_y = h - 5;
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            int sc, cdist, tdist, dist, val;
            if (!tile_is_land(terr, w, h, x, y)) continue;
            if ((terr[y * w + x] & 0x1Fu) == 0x18u) continue;
            cdist = nearest_colony_dist(x, y, -1, NULL, NULL);
            if (cdist < 4) continue;
            tdist = nearest_tribe_dist(x, y);
            if (tdist <= 2) continue;
            sc = score_colony_site(terr, w, h, x, y, nation);
            if (sc < 15) continue;
            dist = abs(x - ux) + abs(y - uy);
            val = sc - dist * 3;
            if (tile_is_coastal(terr, w, h, x, y)) val += 14;
            if (val > best_val) {
                best_val = val;
                *out_tx = x;
                *out_ty = y;
                found = 1;
            }
        }
    }
    return found;
}

static int find_nearest_coastal_land(const uint8_t *terr, int w, int h, int sx, int sy,
                                     int nation, int *out_tx, int *out_ty) {
    int x, y, best_val = -99999, found = 0;
    for (y = 5; y < h - 5; ++y) {
        for (x = 4; x < w - 4; ++x) {
            int dx, dy, adj_sea = 0;
            if (!tile_is_land(terr, w, h, x, y)) continue;
            for (dy = -1; dy <= 1 && !adj_sea; ++dy) {
                for (dx = -1; dx <= 1 && !adj_sea; ++dx) {
                    if (tile_is_ocean(terr, w, h, x + dx, y + dy)) adj_sea = 1;
                }
            }
            if (!adj_sea) continue;
            {
                int dist = abs(x - sx) + abs(y - sy);
                int site = score_colony_site(terr, w, h, x, y, nation);
                int val = site - dist * 4;
                if (val > best_val) {
                    best_val = val;
                    *out_tx = x;
                    *out_ty = y;
                    found = 1;
                }
            }
        }
    }
    return found;
}

static uint16_t steer_ship_toward(const uint8_t *terr, int w, int h, int ux, int uy,
                                  int tx, int ty, int allow_colony_tile, int nation) {
    static const int dirs[8][2] = {
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
    };
    int i, best_d = 999999, best_dx = 0, best_dy = 0;
    for (i = 0; i < 8; ++i) {
        int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
        if (nx <= 0 || nx >= w - 1 || ny <= 1 || ny >= h - 1) continue;
        if (!tile_is_ocean(terr, w, h, nx, ny)) {
            if (!allow_colony_tile || colony_at(nx, ny, nation) < 0) continue;
        }
        {
            int d = (nx - tx) * (nx - tx) + (ny - ty) * (ny - ty);
            if (d < best_d) {
                best_d = d;
                best_dx = dirs[i][0];
                best_dy = dirs[i][1];
            }
        }
    }
    if (best_dx || best_dy) return dir_to_key(best_dx, best_dy);
    return K_SPACE;
}

/* ── Persistent Autoplayer Micro-State (never mutates game RAM) ─────────── */
static int s_landfall_step = 0;
static int s_expect_landfall_dialog = 0;
static int s_pending_colony_name = 0;
static int s_pending_eu_purchase = 0;
static int s_pending_col_buy = 0;
static int s_pending_sail_eu = 0;
static int s_trade_menu_step = 0;   /* 1=Enter Edit Route, 2=Enter Suggest Smart Route, 3=Enter Save/Close */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
static int s_trade_setup_ncols = 0; /* ncols when we last triggered Suggest Smart Route */
#endif
static int s_assign_route_step = 0; /* 1=Enter pick route, 2=Enter pick stop */
static int s_decl_step = 0; /* 0=idle, 1=click menu item, 2=down, 3=enter */
static int s_last_unit = -1;
static int s_same_unit_steps = 0;
static int s_last_turn_logged = -1;
static int s_europe_steps = 0;
static int s_europe_sold = 0;
static int s_europe_bought = 0;
static int s_europe_boarded = 0;
static int s_colony_steps = 0;
static int s_colony_loaded_ship = 0;
static int s_colony_tried_buy = 0;
static int s_last_colony_turn = -1;
static int s_total_decisions = 0;
static int s_victory_logged = 0;

/* Helper to emit a click or drag event */
static int emit_click(int *out_kind, uint16_t *out_x1, uint16_t *out_y1, uint16_t x, uint16_t y) {
    *out_kind = 1;
    *out_x1 = x;
    *out_y1 = y;
    return 1;
}

static int emit_drag(int *out_kind, uint16_t *out_x1, uint16_t *out_y1,
                     uint16_t *out_x2, uint16_t *out_y2,
                     uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) {
    *out_kind = 2;
    *out_x1 = x1;
    *out_y1 = y1;
    *out_x2 = x2;
    *out_y2 = y2;
    return 1;
}

/* Look up the exact randomized panorama center (x, y) of a building in ovl_02 */
static int find_colony_building_xy(int min_id, int max_id, uint16_t *out_x, uint16_t *out_y) {
    int slot;
    for (slot = 0; slot < 15; ++slot) {
        int8_t bid = (int8_t)g_dos_ds[DS_CARGO_BLDG_MAP + (uint32_t)slot];
        if (bid >= min_id && bid <= max_id) {
            uint16_t bx = rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u);
            uint16_t by = rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u + 2u) + 8u;
            *out_x = (uint16_t)(bx + 14u);
            *out_y = (uint16_t)(by + 14u);
            return 1;
        }
    }
    return 0;
}

/* Find the 3x3 pixel center of an outdoor worker slot in Colony Screen (ovl_02) */
static int find_colony_outdoor_worker_xy(int col_idx, uint16_t *out_x, uint16_t *out_y) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int i, best_slot = -1;
    /* Prefer moving non-food workers (furs/tobacco/cotton/sugar/ore) before farmers */
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)i];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)i];
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (widx >= 0 && widx < (int8_t)c[0x1F]) {
            uint8_t occ = c[0x20u + (uint32_t)widx];
            if (occ != 0) { /* not food farmer */
                best_slot = i;
                break;
            }
            if (best_slot < 0) best_slot = i;
        }
    }
    if (best_slot >= 0) {
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)best_slot];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)best_slot];
        *out_x = (uint16_t)(260 + dx * 24);
        *out_y = (uint16_t)(68 + dy * 24);
        return 1;
    }
    return 0;
}

int native39_autoplay_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    const char *caller_sym = "";
    int in_purchase = 0, in_col_buy = 0;
    Native39Screen scr = detect_screen(&caller_sym, &in_purchase, &in_col_buy);
    uint16_t year = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t turn = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);
    int16_t active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    uint16_t active_nat = rd16(g_dos_ds + DS_HEAD_BASE + 0x24u);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint16_t rebel_pct = rd16(g_dos_ds + DS_REBEL_PCT);
    int16_t king_nation = rd16s(g_dos_ds + DS_KING_NATION);
    int indep_war = ((g_dos_ds[DS_GAME_OPTS_LOW] & 1u) != 0u);
    int16_t indep_ally = rd16s(g_dos_ds + DS_INDEP_ALLY);
    uint16_t indep_win = rd16(g_dos_ds + DS_INDEP_PENDING);
    int nation = human_nation();
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    int32_t gold = rd32s(nat_rec + 0x2Au);
    uint16_t art_bought = rd16(nat_rec + 0x1Eu);
    uint8_t fathers = nat_rec[0x14u];
    int cx = -1, cy = -1;
    int prim_col = find_primary_colony(nation, &cx, &cy);
    int art_cnt = 0, at_col_mil = 0;
    int mil_cnt = count_my_military(nation, &art_cnt, &at_col_mil, cx, cy);

    *out_kind = 0;
    *out_key = 0;
    *out_x1 = *out_y1 = *out_x2 = *out_y2 = 0;
    s_total_decisions++;

    if (indep_win != 0 && !s_victory_logged) {
        s_victory_logged = 1;
        fprintf(stderr, "[native39-ai] *** INDEPENDENCE VICTORY ACHIEVED in Year %u (turn %u, decisions=%d, fathers=%u)! ***\n",
                (unsigned)year, (unsigned)turn, s_total_decisions, (unsigned)fathers);
    }

    if (year > 0 && (int)turn != s_last_turn_logged && (turn % 10u == 0u || turn <= 3u || indep_war)) {
        int col_pop = (prim_col >= 0) ? (int8_t)g_dos_ds[DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE + 0x1Fu] : 0;
        int ref_reg = rd16s(g_dos_ds + DS_REF_COUNTS + 0u);
        int ref_cav = rd16s(g_dos_ds + DS_REF_COUNTS + 2u);
        int ref_art = rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
        if (turn % 10u == 0u || turn <= 3u || (indep_war && turn % 2u == 0u)) {
            fprintf(stderr, "[native39-ai] Yr %u (T%u) | Col=%d(pop=%d) TR=%u Mil=%d(art=%d) Gold=%d Reb=%u%% FF=%u War=%d(K=%d) Ally=%d REF=%d/%d/%d Dec=%d\n",
                    (unsigned)year, (unsigned)turn, my_colony_count(nation), col_pop,
                    (unsigned)rd16(g_dos_ds + DS_TRADE_ROUTE_CNT),
                    mil_cnt, art_cnt, (int)gold, (unsigned)rebel_pct, (unsigned)fathers,
                    indep_war, (int)king_nation, (int)indep_ally, ref_reg, ref_cav, ref_art, s_total_decisions);
        }
        s_last_turn_logged = (int)turn;
    }

    /* 1. Pre-game menus (Discoverer, England, default name, intro) */
    if (scr == SCR_PRE_GAME) {
        s_landfall_step = 0;
        s_pending_colony_name = 0;
        s_decl_step = 0;
        *out_key = K_ENTER;
        return 1;
    }

    /* 2. Colony Screen (ovl_02): assign Town Hall + Carpenter, load cargo, rush-buy, exit */
    if (scr == SCR_COLONY) {
        int open_col = find_opened_colony(nation, prim_col);
        s_pending_colony_name = 0;
        s_europe_steps = 0;
        s_colony_steps++;
        if (open_col >= 0 && s_colony_steps <= 6) {
            const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)open_col * COLONY_STRIDE;
            int pop = (int8_t)c[0x1F];
            int th_workers = 0, carp_workers = 0, i;
            for (i = 0; i < pop && i < 32; ++i) {
                if (c[0x20u + (uint32_t)i] == 17u) th_workers++; /* ASSIGN_STATESMANSHIP = 17 */
                else if (c[0x20u + (uint32_t)i] == 13u) carp_workers++; /* ASSIGN_CARPENTRY = 13 */
            }
            int target_th = (art_cnt < 8) ? ((pop >= 5) ? 2 : 1) : ((pop >= 6) ? 3 : (pop >= 3 ? 2 : 1));
            int target_carp = (pop >= 4 && rd16s(c + 0x9Au + 5u * 2u) >= 8) ? 1 : 0;
            uint16_t wx = 0, wy = 0, bx = 0, by = 0;
            if (th_workers < target_th && find_colony_outdoor_worker_xy(open_col, &wx, &wy) &&
                find_colony_building_xy(9, 11, &bx, &by)) {
                return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
            }
            if (carp_workers < target_carp && find_colony_outdoor_worker_xy(open_col, &wx, &wy) &&
                find_colony_building_xy(35, 36, &bx, &by)) {
                return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
            }
            /* Load surplus trade goods onto docked ship if any */
            if (!s_colony_loaded_ship && colony_sellable_stock(open_col) >= 40) {
                int ship_here = 0;
                for (i = 0; i < (int)unit_count && i < 300; ++i) {
                    const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                    if ((int)(su[3] & 0x0Fu) == nation && is_ship_type(su[2]) &&
                        (int)su[0] == (int)c[0] && (int)su[1] == (int)c[1] &&
                        (int)su[0x0C] < ship_hold_capacity(su[2])) {
                        ship_here = 1;
                        break;
                    }
                }
                if (ship_here) {
                    s_colony_loaded_ship = 1;
                    *out_key = (uint16_t)'l';
                    return 1;
                }
            }
            /* Rush-buy Stockade/Fort/Fortress/Printing Press when flush with gold */
            if (!s_colony_tried_buy && pop >= 3 && gold >= 1200) {
                uint8_t bld = c[0x94u];
                if (bld <= 2u || bld == 11u || bld == 12u || bld == 15u || bld == 16u) {
                    s_colony_tried_buy = 1;
                    s_pending_col_buy = 1;
                    *out_key = (uint16_t)'b';
                    return 1;
                }
            }
        }
        s_colony_steps = 0;
        s_colony_loaded_ship = 0;
        s_colony_tried_buy = 0;
        s_last_colony_turn = (int)turn;
        *out_key = K_ESC;
        return 1;
    }

    /* 3. Europe Screen (ovl_04): sell cargo, buy Artillery, board dock units, sail to New World */
    if (scr == SCR_EUROPE) {
        int free_holds = 0, cargo_holds = 0, passengers = 0;
        int eu_ship = find_europe_port_ship(nation, &free_holds, &cargo_holds, &passengers);
        int dock_cnt = (int)rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
        int32_t art_cost = 500 + (int32_t)art_bought * 100;

        s_colony_steps = 0;
        s_europe_steps++;

        if (eu_ship >= 0 && s_europe_steps <= 12) {
            /* Step A: Unload & sell all trade cargo */
            if (!s_europe_sold && cargo_holds > 0) {
                s_europe_sold = 1;
                *out_key = (uint16_t)'u';
                return 1;
            }
            /* Step B: Purchase Artillery (500g + 100g*n) while we have gold and need army */
            if (s_europe_bought < 2 && art_cnt < 14 && dock_cnt < 4 && gold >= art_cost) {
                s_europe_bought++;
                s_pending_eu_purchase = 1;
                return emit_click(out_kind, out_x1, out_y1, 298, 104); /* PURCHASE button */
            }
            /* Step C: Board waiting dock units onto our Caravel/ship in port */
            if (dock_cnt > 0 && free_holds > 0 && s_europe_boarded < 6) {
                s_europe_boarded++;
                return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 240, 148, 154, 155);
            }
            /* Step D: Sail ship back to New England! */
            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 154, 155, 105, 145);
        }

        s_europe_steps = 0;
        s_europe_sold = 0;
        s_europe_bought = 0;
        s_europe_boarded = 0;
        *out_key = K_ESC;
        return 1;
    }

    /* 4. Modal Dialog (ovl_23), Trade Route Editor (ovl_18), or open Menu (ovl_10) */
    if (scr == SCR_DIALOG || scr == SCR_OTHER) {
        if (s_pending_sail_eu) {
            s_pending_sail_eu = 0;
            *out_key = (uint16_t)'r';
            return 1;
        }
        if (s_trade_menu_step > 0) {
            if (s_trade_menu_step < 3) s_trade_menu_step++;
            else s_trade_menu_step = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_assign_route_step > 0) {
            if (s_assign_route_step == 1) s_assign_route_step = 2;
            else s_assign_route_step = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_decl_step == 1) {
            s_decl_step = 2;
            return emit_click(out_kind, out_x1, out_y1, 50, 88);
        }
        if (s_pending_colony_name) {
            /* RULE: Colony name dialog accepts ONLY Enter! */
            s_pending_colony_name = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_decl_step == 2) {
            /* Declare Independence confirmation dialog: Down then Enter! */
            s_decl_step = 3;
            *out_key = K_DOWN;
            return 1;
        }
        if (s_decl_step == 3) {
            s_decl_step = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_eu_purchase || in_purchase) {
            /* @PURCHASE dialog: item 0 = None, item 1 = Artillery -> Down then Enter */
            if (s_pending_eu_purchase == 1) {
                s_pending_eu_purchase = 2;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_eu_purchase = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_col_buy || in_col_buy) {
            /* @BUYME1 dialog: item 0 = Never mind, item 1 = Complete it -> Down then Enter */
            if (s_pending_col_buy == 1) {
                s_pending_col_buy = 2;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_col_buy = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_expect_landfall_dialog && s_landfall_step == 0) {
            /* RULE: Landfall needs Down then Enter in two separate steps */
            s_landfall_step = 1;
            *out_key = K_DOWN;
            return 1;
        }
        if (s_landfall_step == 1) {
            s_landfall_step = 0;
            s_expect_landfall_dialog = 0;
            *out_key = K_ENTER;
            return 1;
        }
        /* Default for @SAILHOME, @SAILAWAY, Founding Fathers, tutorials, victory screens: Enter */
        *out_key = K_ENTER;
        return 1;
    }

    /* 5. Main Map Screen — NEVER emit Escape! */
    s_landfall_step = 0;
    s_expect_landfall_dialog = 0;
    s_europe_steps = 0;
    s_europe_sold = 0;
    s_europe_bought = 0;
    s_europe_boarded = 0;
    s_colony_steps = 0;
    s_colony_loaded_ship = 0;
    s_colony_tried_buy = 0;
    s_pending_eu_purchase = 0;
    s_pending_col_buy = 0;

    /* Finish pending ORDERS -> Return to Europe ('r') */
    if (s_pending_sail_eu) {
        s_pending_sail_eu = 0;
        *out_key = (uint16_t)'r';
        return 1;
    }
    s_trade_menu_step = 0;
    s_assign_route_step = 0;

    /* Finish pending Declaration of Independence menu click sequence */
    if (s_decl_step == 1) {
        s_decl_step = 2;
        return emit_click(out_kind, out_x1, out_y1, 50, 88); /* DECLARE INDEPENDENCE item */
    }

    /* Trigger Declaration of Independence once Rebel >= 50% and garrison is ready! */
    if (!indep_war && rebel_pct >= 50u && prim_col >= 0 && (int)active_nat == nation) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
        int has_fort = ((c[0x84u] & 0x06u) != 0); /* Fort or Fortress */
        int has_stockade = ((c[0x84u] & 0x07u) != 0);
        int ready = (has_fort && at_col_mil >= 8) ||
                    (has_stockade && at_col_mil >= 10) ||
                    (at_col_mil >= 12) ||
                    (year >= 1700u && at_col_mil >= 6) ||
                    (year >= 1740u);
        if (ready) {
            fprintf(stderr, "[native39-ai] >>> DECLARING INDEPENDENCE in Year %u (Rebel=%u%%, Mil=%d, Art=%d, Fort=%d)! <<<\n",
                    (unsigned)year, (unsigned)rebel_pct, at_col_mil, art_cnt, has_fort);
            s_decl_step = 1;
            return emit_click(out_kind, out_x1, out_y1, 20, 3); /* GAME menu */
        }
    }

    if ((int)active_nat != nation || active_u < 0 || active_u >= (int)unit_count) {
        *out_key = K_SPACE;
        return 1;
    }

    if (active_u == s_last_unit) {
        s_same_unit_steps++;
        if (s_same_unit_steps > 12) {
            s_same_unit_steps = 0;
            *out_key = K_SPACE;
            return 1;
        }
    } else {
        s_last_unit = active_u;
        s_same_unit_steps = 0;
    }

    {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        int ux = (int)u[0];
        int uy = (int)u[1];
        uint8_t utype = u[2];
        uint8_t uown = (uint8_t)(u[3] & 0x0Fu);
        uint8_t uflags = u[4];
        int w = 0, h = 0;
        const uint8_t *terr = get_terrain_ptr(&w, &h);
        int ncols = my_colony_count(nation);
        int tr_cnt = (int)rd16(g_dos_ds + DS_TRADE_ROUTE_CNT);

        if ((int)uown != nation || !terr) {
            *out_key = K_SPACE;
            return 1;
        }

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
        /* Once we have >= 2 colonies and no Trade Route yet, invoke TRADE -> Edit Trade Route
         * -> [Suggest Smart Route] via 100% UI-legal inputs so colonies connect automatically! */
        if (!indep_war && ncols >= 2 && tr_cnt == 0 && s_trade_setup_ncols < ncols) {
            s_trade_setup_ncols = ncols;
            s_trade_menu_step = 1;
            fprintf(stderr, "[native39-ai] Setting up Suggested Trade Route across %d colonies (Yr %u)\n",
                    ncols, (unsigned)year);
            *out_key = K_ALT_T;
            return 1;
        }
#endif

        /* ── Wagon Train logic (utype == 12): assign to Trade Route once available! ── */
        if (utype == 12u) {
            if (!indep_war && tr_cnt > 0 && u[8] != 11u) {
                s_assign_route_step = 1;
                *out_key = (uint16_t)'t';
                return 1;
            }
            *out_key = K_SPACE;
            return 1;
        }

        /* ── Ship logic ── */
        if (is_ship_type(utype)) {
            int has_passenger = 0;
            int has_civ_passenger = 0;
            int here_col = colony_at(ux, uy, nation);
            int in_col = (here_col >= 0);
            int prim_pop = (prim_col >= 0) ? (int8_t)g_dos_ds[DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE + 0x1Fu] : 0;
            int i;
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !is_ship_type(pu[2]) && (pu[3] & 0x0Fu) == (uint8_t)nation &&
                    (int)pu[0] == ux && (int)pu[1] == uy) {
                    /* On ocean any land unit at (ux,uy) is onboard; inside a colony only SENTRY (order==2) */
                    if (!in_col || pu[8] == 2u) {
                        has_passenger = 1;
                        if (can_found_colony_type(pu[2])) has_civ_passenger = 1;
                    }
                }
            }

            if (has_passenger) {
                /* If we already have Jamestown (pop >= 4) and < 3 colonies and are carrying a civilian
                 * colonist from London, sail straight to a coastal expansion site to found colony #2/#3! */
                int want_expand_by_sea = (!indep_war && prim_col >= 0 && ncols < 3 &&
                                          prim_pop >= 4 && has_civ_passenger);
                if (prim_col >= 0 && !want_expand_by_sea) {
                    if (ux == cx && uy == cy) {
                        *out_key = (uint16_t)'u';
                        return 1;
                    }
                    *out_key = steer_ship_toward(terr, w, h, ux, uy, cx, cy, 1, nation);
                    return 1;
                }
                /* No colony yet (or expanding by sea to colony #2/#3): landfall at safe coastal site! */
                {
                    int min_cdist = want_expand_by_sea ? 4 : 0;
                    int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
                    for (dy = -1; dy <= 1; ++dy) {
                        for (dx = -1; dx <= 1; ++dx) {
                            int nx = ux + dx, ny = uy + dy;
                            if (!dx && !dy) continue;
                            if (tile_is_land(terr, w, h, nx, ny) && !foreign_unit_or_tribe_at(nx, ny, nation)) {
                                if (min_cdist > 0 && nearest_colony_dist(nx, ny, -1, NULL, NULL) < min_cdist) continue;
                                {
                                    int sc = score_colony_site(terr, w, h, nx, ny, nation);
                                    if (sc > best_sc) {
                                        best_sc = sc;
                                        best_dx = dx;
                                        best_dy = dy;
                                    }
                                }
                            }
                        }
                    }
                    /* Prefer sites with positive score (not adjacent to native villages or tiny islands);
                     * only accept penalized coastal tiles if already tried several steps. */
                    if (best_sc >= 10 || (!want_expand_by_sea && best_sc > -150 && turn >= 8u)) {
                        s_expect_landfall_dialog = 1;
                        *out_key = dir_to_key(best_dx, best_dy);
                        return 1;
                    }
                    {
                        int tx = ux - 8, ty = uy, found_exp = 0;
                        if (want_expand_by_sea) {
                            /* Search coastal expansion site at dist >= 4 from all colonies and > 2 from tribes */
                            int x, y, best_val = -99999;
                            for (y = 5; y < h - 5; ++y) {
                                for (x = 4; x < w - 4; ++x) {
                                    if (!tile_is_land(terr, w, h, x, y)) continue;
                                    if (!tile_is_coastal(terr, w, h, x, y)) continue;
                                    if (nearest_colony_dist(x, y, -1, NULL, NULL) < 4) continue;
                                    if (nearest_tribe_dist(x, y) <= 2) continue;
                                    {
                                        int site = score_colony_site(terr, w, h, x, y, nation);
                                        int dist = abs(x - ux) + abs(y - uy);
                                        int val = site - dist * 3;
                                        if (site >= 15 && val > best_val) {
                                            best_val = val;
                                            tx = x; ty = y; found_exp = 1;
                                        }
                                    }
                                }
                            }
                        } else {
                            found_exp = find_nearest_coastal_land(terr, w, h, ux, uy, nation, &tx, &ty);
                        }
                        if (found_exp) {
                            *out_key = steer_ship_toward(terr, w, h, ux, uy, tx, ty, 0, nation);
                            return 1;
                        }
                    }
                    if (want_expand_by_sea) {
                        /* Fallback: unload at Jamestown if no coastal expansion site found */
                        if (ux == cx && uy == cy) {
                            *out_key = (uint16_t)'u';
                            return 1;
                        }
                        *out_key = steer_ship_toward(terr, w, h, ux, uy, cx, cy, 1, nation);
                        return 1;
                    }
                    if (best_sc > -180 && (best_dx || best_dy)) {
                        s_expect_landfall_dialog = 1;
                        *out_key = dir_to_key(best_dx, best_dy);
                        return 1;
                    }
                    *out_key = (ux > 3 && tile_is_ocean(terr, w, h, ux - 1, uy)) ? K_LEFT : K_SPACE;
                    return 1;
                }
            }

            /* Secondary ship with active trade routes: put on automated Trade Route! */
            if (!indep_war && tr_cnt > 0 && count_my_ships(nation) >= 2 && u[8] != 11u) {
                s_assign_route_step = 1;
                *out_key = (uint16_t)'t';
                return 1;
            }

            /* Empty ship after Jamestown exists and before Independence War: shuttle to Europe! */
            if (prim_col >= 0 && !indep_war) {
                int dock_waiting = count_europe_dock_units(nation);
                int32_t art_cost = 500 + (int32_t)art_bought * 100;
                int lcx = cx, lcy = cy;
                int rich_col = find_nearest_coastal_colony(terr, w, h, ux, uy, nation, 40, &lcx, &lcy);
                int want_europe = (dock_waiting > 0) ||
                                  (gold >= art_cost && art_cnt < 14) ||
                                  (u[0x0C] > 0) ||
                                  (rich_col >= 0);

                if (want_europe) {
                    /* If inside own colony with empty holds and sellable cargo, open colony to load! */
                    if (in_col && u[0x0C] == 0 && colony_sellable_stock(here_col) >= 40 &&
                        s_last_colony_turn != (int)turn) {
                        *out_key = K_ENTER; /* Opens colony -> SCR_COLONY presses 'l' and exits */
                        return 1;
                    }
                    /* If outside with empty holds and a coastal colony has sellable cargo, dock there to load */
                    if (!in_col && u[0x0C] == 0 && rich_col >= 0 && s_last_colony_turn != (int)turn) {
                        *out_key = steer_ship_toward(terr, w, h, ux, uy, lcx, lcy, 1, nation);
                        return 1;
                    }
                    /* On a High Seas tile: ORDERS -> Return to Europe (Alt+O, then 'r')! */
                    if (is_high_seas_tile(terr[uy * w + ux])) {
                        s_pending_sail_eu = 1;
                        *out_key = K_ALT_O;
                        return 1;
                    }
                    /* Steer east toward High Seas lane at x = w - 2 */
                    *out_key = steer_ship_toward(terr, w, h, ux, uy, w - 2, uy, 0, nation);
                    return 1;
                }
            }

            /* Wait 1 turn (NEVER sentry pre-war so Caravel wakes up whenever London dock fills!) */
            *out_key = indep_war ? (uint16_t)'s' : K_SPACE;
            return 1;
        }

        /* ── Land Unit Logic ── */
        if (tile_is_ocean(terr, w, h, ux, uy)) {
            /* Onboard ship on water: step onto adjacent land or colony! */
            int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
            for (dy = -1; dy <= 1; ++dy) {
                for (dx = -1; dx <= 1; ++dx) {
                    if (!dx && !dy) continue;
                    if (tile_is_land(terr, w, h, ux + dx, uy + dy)) {
                        int sc = (colony_at(ux + dx, uy + dy, nation) >= 0) ? 500 :
                                 score_colony_site(terr, w, h, ux + dx, uy + dy, nation);
                        if (sc > best_sc) {
                            best_sc = sc;
                            best_dx = dx;
                            best_dy = dy;
                        }
                    }
                }
            }
            if (best_sc > -999) {
                *out_key = dir_to_key(best_dx, best_dy);
                return 1;
            }
            *out_key = (uint16_t)'s';
            return 1;
        }

        /* 1. Civilian / Immigrant colonist: found Jamestown, expand to 2-3 colonies, or join! */
        if (can_found_colony_type(utype)) {
            if (ncols == 0) {
                int here_sc = score_colony_site(terr, w, h, ux, uy, nation);
                if (here_sc >= 15 && colony_at(ux, uy, -1) < 0) {
                    s_pending_colony_name = 1;
                    *out_key = (uint16_t)'b';
                    return 1;
                }
                {
                    int best_dx = 0, best_dy = 0, best_sc = here_sc, dx, dy;
                    for (dy = -1; dy <= 1; ++dy) {
                        for (dx = -1; dx <= 1; ++dx) {
                            if (!dx && !dy) continue;
                            if (tile_is_land(terr, w, h, ux + dx, uy + dy)) {
                                int sc = score_colony_site(terr, w, h, ux + dx, uy + dy, nation);
                                if (sc > best_sc) {
                                    best_sc = sc;
                                    best_dx = dx;
                                    best_dy = dy;
                                }
                            }
                        }
                    }
                    if (best_dx || best_dy) {
                        *out_key = dir_to_key(best_dx, best_dy);
                        return 1;
                    }
                    if (colony_at(ux, uy, -1) < 0) {
                        s_pending_colony_name = 1;
                        *out_key = (uint16_t)'b';
                        return 1;
                    }
                }
            } else if (prim_col >= 0) {
                const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                int prim_pop = (int8_t)c[0x1F];
                /* Expand to 2-3 real colonies once Jamestown reaches pop >= 4! */
                if (!indep_war && ncols < 3 && prim_pop >= 4) {
                    int here_sc = score_colony_site(terr, w, h, ux, uy, nation);
                    if (colony_at(ux, uy, -1) < 0 &&
                        nearest_colony_dist(ux, uy, -1, NULL, NULL) >= 4 &&
                        nearest_tribe_dist(ux, uy) > 2 &&
                        here_sc >= 15) {
                        s_pending_colony_name = 1;
                        *out_key = (uint16_t)'b';
                        return 1;
                    }
                    {
                        int ex = -1, ey = -1;
                        if (find_expansion_site(terr, w, h, ux, uy, nation, &ex, &ey)) {
                            uint16_t mv = steer_land_toward(terr, w, h, ux, uy, ex, ey, nation, 1);
                            if (mv != K_SPACE) {
                                *out_key = mv;
                                return 1;
                            }
                        }
                    }
                }
                /* Otherwise join nearest own colony (with pop < 12) or Jamestown */
                {
                    int here_col = colony_at(ux, uy, nation);
                    if (here_col >= 0) {
                        int hpop = (int8_t)g_dos_ds[DS_COLONIES_BASE + (uint32_t)here_col * COLONY_STRIDE + 0x1Fu];
                        if (hpop < 12) {
                            *out_key = (uint16_t)'b';
                            return 1;
                        }
                        *out_key = (uint16_t)'f';
                        return 1;
                    }
                    {
                        int tx = cx, ty = cy;
                        nearest_colony_dist(ux, uy, nation, &tx, &ty);
                        {
                            uint16_t mv = steer_land_toward(terr, w, h, ux, uy, tx, ty, nation, 1);
                            if (mv != K_SPACE) {
                                *out_key = mv;
                                return 1;
                            }
                        }
                    }
                }
            }
        }

        /* 2. Active Counterattack vs Hostile/Raiding Native Braves (Pre-War & War)! */
        if (is_military_type(utype) && (uflags & 0x08u) == 0u) {
            int best_dx = 0, best_dy = 0, best_prio = -1, i;
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                int eown = (int)(eu[3] & 0x0Fu);
                if (eown < 4 || eown >= 12 || is_ship_type(eu[2])) continue;
                if (!native_is_hostile(nation, eown)) continue;
                {
                    int dx = (int)eu[0] - ux;
                    int dy = (int)eu[1] - uy;
                    if (abs(dx) <= 1 && abs(dy) <= 1 && (dx || dy)) {
                        int prio = 20;
                        if (nearest_colony_dist((int)eu[0], (int)eu[1], nation, NULL, NULL) <= 1) prio += 20;
                        if (eu[2] == 21u || eu[2] == 22u) prio += 10; /* armed/mounted brave */
                        if (prio > best_prio) {
                            best_prio = prio;
                            best_dx = dx;
                            best_dy = dy;
                        }
                    }
                }
            }
            if (best_prio > 0) {
                *out_key = dir_to_key(best_dx, best_dy);
                return 1;
            }
            /* Pre-war: if we have surplus garrison and a hostile native brave is within dist 2 of colony, sally out! */
            if (!indep_war && at_col_mil >= 3) {
                int near_tx = -1, near_ty = -1, best_d = 4;
                for (i = 0; i < (int)unit_count && i < 300; ++i) {
                    const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                    int eown = (int)(eu[3] & 0x0Fu);
                    if (eown < 4 || eown >= 12 || is_ship_type(eu[2])) continue;
                    if (!native_is_hostile(nation, eown)) continue;
                    if (nearest_colony_dist((int)eu[0], (int)eu[1], nation, NULL, NULL) <= 2) {
                        int d = abs((int)eu[0] - ux) + abs((int)eu[1] - uy);
                        if (d < best_d) {
                            best_d = d;
                            near_tx = (int)eu[0];
                            near_ty = (int)eu[1];
                        }
                    }
                }
                if (near_tx >= 0) {
                    uint16_t mv = steer_land_toward(terr, w, h, ux, uy, near_tx, near_ty, nation, 0);
                    if (mv != K_SPACE) {
                        *out_key = mv;
                        return 1;
                    }
                }
            }
        }

        /* 3. War of Independence Active Combat for Military Units! */
        if (indep_war && king_nation >= 0 && is_military_type(utype)) {
            int best_dx = 0, best_dy = 0, best_prio = -1, i;
            int damaged = ((uflags & 0x08u) != 0);
            int in_colony = (colony_at(ux, uy, nation) >= 0);
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if ((int)(eu[3] & 0x0Fu) != (int)king_nation) continue;
                if (is_ship_type(eu[2])) continue;
                {
                    int dx = (int)eu[0] - ux;
                    int dy = (int)eu[1] - uy;
                    if (abs(dx) <= 1 && abs(dy) <= 1 && (dx || dy)) {
                        int prio = (eu[2] == 11 ? 30 : (eu[2] == 7 ? 20 : 10));
                        if (eu[4] & 0x08u) prio += 15; /* finish off damaged REF */
                        if (prio > best_prio) {
                            best_prio = prio;
                            best_dx = dx;
                            best_dy = dy;
                        }
                    }
                }
            }
            /* Attack adjacent REF with undamaged Artillery or surplus garrison defenders */
            if (best_prio > 0 && !damaged &&
                (!in_colony || utype == 11 || at_col_mil >= 4)) {
                *out_key = dir_to_key(best_dx, best_dy);
                return 1;
            }
            /* Hunt down remaining REF land units when garrison is strong (or REF reserves are depleted!) */
            {
                int ref_res = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                              rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                              rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                int max_hunt_d = (ref_res == 0 && at_col_mil >= 3) ? 999 :
                                 (at_col_mil >= 6 ? 12 : 0);
                if (!damaged && max_hunt_d > 0 && (!in_colony || at_col_mil >= 4)) {
                    int near_tx = -1, near_ty = -1, best_d = max_hunt_d;
                    for (i = 0; i < (int)unit_count && i < 300; ++i) {
                        const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                        if ((int)(eu[3] & 0x0Fu) != (int)king_nation || is_ship_type(eu[2])) continue;
                        if (tile_is_ocean(terr, w, h, (int)eu[0], (int)eu[1])) continue;
                        {
                            int d = abs((int)eu[0] - ux) + abs((int)eu[1] - uy);
                            if (d < best_d) {
                                best_d = d;
                                near_tx = (int)eu[0];
                                near_ty = (int)eu[1];
                            }
                        }
                    }
                    if (near_tx >= 0) {
                        uint16_t mv = steer_land_toward(terr, w, h, ux, uy, near_tx, near_ty, nation, 0);
                        if (mv != K_SPACE) {
                            *out_key = mv;
                            return 1;
                        }
                    }
                }
            }
            /* Otherwise return to Jamestown if outside, or fortify inside Fortress */
            if (!in_colony && prim_col >= 0) {
                uint16_t mv = steer_land_toward(terr, w, h, ux, uy, cx, cy, nation, 0);
                if (mv != K_SPACE) {
                    *out_key = mv;
                    return 1;
                }
            }
            *out_key = (uint16_t)'f';
            return 1;
        }

        /* 4. Pre-war Military / Garrison units: walk into nearest colony and fortify */
        if (prim_col >= 0) {
            int here_col = colony_at(ux, uy, nation);
            if (here_col >= 0) {
                /* Periodically open colony if Town Hall is empty */
                const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)here_col * COLONY_STRIDE;
                int pop = (int8_t)c[0x1F];
                int th_w = 0, i;
                for (i = 0; i < pop && i < 32; ++i) {
                    if (c[0x20u + (uint32_t)i] == 17u) th_w++; /* ASSIGN_STATESMANSHIP = 17 */
                }
                if (th_w == 0 && pop > 0 && s_last_colony_turn != (int)turn) {
                    *out_key = K_ENTER;
                    return 1;
                }
                *out_key = (uint16_t)'f';
                return 1;
            }
            {
                int tx = cx, ty = cy;
                nearest_colony_dist(ux, uy, nation, &tx, &ty);
                {
                    uint16_t mv = steer_land_toward(terr, w, h, ux, uy, tx, ty, nation, 0);
                    if (mv != K_SPACE) {
                        *out_key = mv;
                        return 1;
                    }
                }
            }
        }

        *out_key = (uint16_t)'f';
        return 1;
    }
}

/* ── Per-Unit Automation Orders (100% Read-Only Observer + UI-Legal Inputs) ──
 * Modes:
 *   1 = Auto-Shuttle Europe (Ctrl+E, active ship)
 *   2 = Auto-Pioneer        (Ctrl+P, active pioneer)
 *   3 = Auto-Explore        (Ctrl+X, active scout/ship/land unit)
 * Any manual key/click while an automated unit is active cancels immediately. */
enum {
    UNIT_AUTO_NONE       = 0,
    UNIT_AUTO_SHUTTLE_EU = 1,
    UNIT_AUTO_PIONEER    = 2,
    UNIT_AUTO_EXPLORE    = 3
};

static uint8_t s_uauto_mode[300];
static uint8_t s_uauto_utype[300];
static int s_uauto_context = UNIT_AUTO_NONE; /* active screen opened by per-unit auto */
static int s_uauto_pending_sail_eu = 0;
static int s_uauto_eu_steps = 0;
static int s_uauto_eu_sold = 0;
static int s_uauto_eu_boarded = 0;
static int s_uauto_col_loaded = 0;
static int s_uauto_last_col_turn = -1;
static int s_uauto_last_u = -1;
static int s_uauto_same_steps = 0;

static const char *uauto_mode_name(int mode) {
    switch (mode) {
        case UNIT_AUTO_SHUTTLE_EU: return "Shuttle-EU";
        case UNIT_AUTO_PIONEER:    return "Pioneer";
        case UNIT_AUTO_EXPLORE:    return "Explore";
        default: return "";
    }
}

static void uauto_prune_stale(void) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int nation = human_nation();
    int i;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < 300; ++i) {
        if (s_uauto_mode[i] == UNIT_AUTO_NONE) continue;
        if (i >= ucount) {
            s_uauto_mode[i] = UNIT_AUTO_NONE;
            continue;
        }
        {
            const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
            if ((int)(u[3] & 0x0Fu) != nation || u[2] != s_uauto_utype[i]) {
                s_uauto_mode[i] = UNIT_AUTO_NONE;
            }
        }
    }
}

void native39_unit_auto_toggle(int mode) {
    int16_t active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int nation = human_nation();
    if (active_u < 0 || active_u >= (int)unit_count || active_u >= 300) {
        fprintf(stderr, "[native39] Unit Auto: no active unit selected\n");
        return;
    }
    {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        uint8_t utype = u[2];
        if ((int)(u[3] & 0x0Fu) != nation) {
            fprintf(stderr, "[native39] Unit Auto: active unit #%d is not player-owned\n", (int)active_u);
            return;
        }
        if (s_uauto_mode[active_u] == (uint8_t)mode) {
            s_uauto_mode[active_u] = UNIT_AUTO_NONE;
            s_uauto_context = UNIT_AUTO_NONE;
            fprintf(stderr, "[native39] Unit #%d Auto-%s OFF\n", (int)active_u, uauto_mode_name(mode));
            return;
        }
        if (mode == UNIT_AUTO_SHUTTLE_EU && !is_ship_type(utype)) {
            fprintf(stderr, "[native39] Auto-Shuttle Europe (Ctrl+E) requires a ship (unit #%d type=%u)\n",
                    (int)active_u, (unsigned)utype);
            return;
        }
        if (mode == UNIT_AUTO_PIONEER && (utype != 2u || u[0x15u] < 20u)) {
            fprintf(stderr, "[native39] Auto-Pioneer (Ctrl+P) requires a pioneer with tools (unit #%d type=%u tools=%u)\n",
                    (int)active_u, (unsigned)utype, (unsigned)u[0x15u]);
            return;
        }
        s_uauto_mode[active_u] = (uint8_t)mode;
        s_uauto_utype[active_u] = utype;
        s_uauto_same_steps = 0;
        fprintf(stderr, "[native39] Unit #%d Auto-%s ON (press any key or click to cancel)\n",
                (int)active_u, uauto_mode_name(mode));
    }
}

void native39_unit_auto_cancel_active(void) {
    int16_t active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    if (active_u >= 0 && active_u < 300 && s_uauto_mode[active_u] != UNIT_AUTO_NONE) {
        fprintf(stderr, "[native39] Unit #%d Auto-%s CANCELLED by manual input\n",
                (int)active_u, uauto_mode_name(s_uauto_mode[active_u]));
        s_uauto_mode[active_u] = UNIT_AUTO_NONE;
    }
    s_uauto_context = UNIT_AUTO_NONE;
    s_uauto_pending_sail_eu = 0;
}

int native39_unit_auto_count(void) {
    int i, n = 0;
    uauto_prune_stale();
    for (i = 0; i < 300; ++i) {
        if (s_uauto_mode[i] != UNIT_AUTO_NONE) n++;
    }
    return n;
}

const char *native39_unit_auto_active_label(void) {
    int16_t active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    uauto_prune_stale();
    if (active_u >= 0 && active_u < 300 && s_uauto_mode[active_u] != UNIT_AUTO_NONE) {
        return uauto_mode_name(s_uauto_mode[active_u]);
    }
    return "";
}

int native39_unit_auto_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    const char *caller_sym = "";
    int in_purchase = 0, in_col_buy = 0;
    Native39Screen scr;
    int nation;
    int16_t active_u;
    uint16_t active_nat, unit_count, turn;
    int mode;

    *out_kind = 0;
    *out_key = 0;
    *out_x1 = *out_y1 = *out_x2 = *out_y2 = 0;

    uauto_prune_stale();
    scr = detect_screen(&caller_sym, &in_purchase, &in_col_buy);
    if (scr == SCR_PRE_GAME) return 0;

    nation = human_nation();
    active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    active_nat = rd16(g_dos_ds + DS_HEAD_BASE + 0x24u);
    unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    turn = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);

    /* Handle sub-screens ONLY when opened by our own per-unit automation! */
    if (scr == SCR_EUROPE && s_uauto_context == UNIT_AUTO_SHUTTLE_EU) {
        int free_holds = 0, cargo_holds = 0, passengers = 0;
        int eu_ship = find_europe_port_ship(nation, &free_holds, &cargo_holds, &passengers);
        int dock_cnt = (int)rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
        s_uauto_eu_steps++;
        if (eu_ship >= 0 && s_uauto_eu_steps <= 10) {
            if (!s_uauto_eu_sold && cargo_holds > 0) {
                s_uauto_eu_sold = 1;
                *out_key = (uint16_t)'u';
                return 1;
            }
            if (dock_cnt > 0 && free_holds > 0 && s_uauto_eu_boarded < 6) {
                s_uauto_eu_boarded++;
                return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 240, 148, 154, 155);
            }
            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 154, 155, 105, 145);
        }
        s_uauto_eu_steps = 0;
        s_uauto_eu_sold = 0;
        s_uauto_eu_boarded = 0;
        s_uauto_context = UNIT_AUTO_NONE;
        *out_key = K_ESC;
        return 1;
    }

    if (scr == SCR_COLONY && s_uauto_context == UNIT_AUTO_SHUTTLE_EU) {
        if (!s_uauto_col_loaded) {
            s_uauto_col_loaded = 1;
            *out_key = (uint16_t)'l';
            return 1;
        }
        s_uauto_col_loaded = 0;
        s_uauto_last_col_turn = (int)turn;
        s_uauto_context = UNIT_AUTO_NONE;
        *out_key = K_ESC;
        return 1;
    }

    if (scr == SCR_DIALOG || scr == SCR_OTHER) {
        if (s_uauto_pending_sail_eu) {
            s_uauto_pending_sail_eu = 0;
            *out_key = (uint16_t)'r';
            return 1;
        }
        if (s_uauto_context != UNIT_AUTO_NONE) {
            *out_key = K_ENTER;
            return 1;
        }
        return 0;
    }

    if (scr != SCR_MAP) return 0;

    if (s_uauto_pending_sail_eu) {
        s_uauto_pending_sail_eu = 0;
        *out_key = (uint16_t)'r';
        return 1;
    }
    s_uauto_eu_steps = 0;
    s_uauto_eu_sold = 0;
    s_uauto_eu_boarded = 0;
    s_uauto_col_loaded = 0;

    if ((int)active_nat != nation || active_u < 0 || active_u >= (int)unit_count || active_u >= 300) {
        return 0;
    }
    mode = (int)s_uauto_mode[active_u];
    if (mode == UNIT_AUTO_NONE) {
        s_uauto_context = UNIT_AUTO_NONE;
        return 0;
    }

    if (active_u == s_uauto_last_u) {
        if (++s_uauto_same_steps > 10) {
            s_uauto_same_steps = 0;
            *out_key = K_SPACE;
            return 1;
        }
    } else {
        s_uauto_last_u = active_u;
        s_uauto_same_steps = 0;
    }

    {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        int ux = (int)u[0], uy = (int)u[1];
        uint8_t utype = u[2];
        int w = 0, h = 0;
        const uint8_t *terr = get_terrain_ptr(&w, &h);
        const uint8_t *layer_b = get_layer_b_ptr();
        const uint8_t *layer_d = get_layer_d_ptr();
        if (!terr) return 0;

        /* ── Mode 1: Auto-Shuttle Europe (ships) ── */
        if (mode == UNIT_AUTO_SHUTTLE_EU) {
            int here_col = colony_at(ux, uy, nation);
            int has_pass = 0, i;
            int ccx = -1, ccy = -1, near_col;
            if (!is_ship_type(utype)) {
                s_uauto_mode[active_u] = UNIT_AUTO_NONE;
                return 0;
            }
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !is_ship_type(pu[2]) && (pu[3] & 0x0Fu) == (uint8_t)nation &&
                    (int)pu[0] == ux && (int)pu[1] == uy && (here_col < 0 || pu[8] == 2u)) {
                    has_pass = 1;
                    break;
                }
            }
            near_col = find_nearest_coastal_colony(terr, w, h, ux, uy, nation, 0, &ccx, &ccy);
            if (has_pass && near_col >= 0) {
                if (here_col >= 0) {
                    *out_key = (uint16_t)'u';
                    return 1;
                }
                *out_key = steer_ship_toward(terr, w, h, ux, uy, ccx, ccy, 1, nation);
                return 1;
            }
            if (here_col >= 0 && (int)u[0x0C] < ship_hold_capacity(utype) &&
                colony_sellable_stock(here_col) >= 40 && s_uauto_last_col_turn != (int)turn) {
                s_uauto_context = UNIT_AUTO_SHUTTLE_EU;
                *out_key = K_ENTER;
                return 1;
            }
            if (u[0x0C] > 0 || count_europe_dock_units(nation) > 0) {
                if (is_high_seas_tile(terr[uy * w + ux])) {
                    s_uauto_context = UNIT_AUTO_SHUTTLE_EU;
                    s_uauto_pending_sail_eu = 1;
                    *out_key = K_ALT_O;
                    return 1;
                }
                *out_key = steer_ship_toward(terr, w, h, ux, uy, w - 2, uy, 0, nation);
                return 1;
            }
            /* Otherwise sail to nearest coastal colony with sellable stock >= 40 */
            {
                int lcx = -1, lcy = -1;
                int lcol = find_nearest_coastal_colony(terr, w, h, ux, uy, nation, 40, &lcx, &lcy);
                if (lcol >= 0 && (ux != lcx || uy != lcy)) {
                    *out_key = steer_ship_toward(terr, w, h, ux, uy, lcx, lcy, 1, nation);
                    return 1;
                }
            }
            *out_key = K_SPACE;
            return 1;
        }

        /* ── Mode 2: Auto-Pioneer (build roads, clear forest, plow near colonies) ── */
        if (mode == UNIT_AUTO_PIONEER) {
            if (utype != 2u || u[0x15u] < 20u) {
                fprintf(stderr, "[native39] Unit #%d Auto-Pioneer finished (out of tools)\n", (int)active_u);
                s_uauto_mode[active_u] = UNIT_AUTO_NONE;
                return 0;
            }
            if (layer_b) {
                uint8_t tb = layer_b[uy * w + ux];
                uint8_t ta = terr[uy * w + ux];
                int cdist = nearest_colony_dist(ux, uy, nation, NULL, NULL);
                /* If already on a tile near our colony that needs work, start work! */
                if (cdist <= 2 && (ta & 0x1Fu) != 0x18u) {
                    if (colony_at(ux, uy, nation) < 0) {
                        if ((ta & 0x08u) != 0u || (tb & 0x40u) == 0u) {
                            *out_key = (uint16_t)'p'; /* Clear forest / Plow */
                            return 1;
                        }
                    }
                    if ((tb & 0x08u) == 0u) {
                        *out_key = (uint16_t)'r'; /* Build Road */
                        return 1;
                    }
                }
                /* Find nearest tile within dist <= 2 of any own colony needing plow/clear/road */
                {
                    int tx = -1, ty = -1, best_d = 9999;
                    int x, y;
                    for (y = 2; y < h - 2; ++y) {
                        for (x = 2; x < w - 2; ++x) {
                            int cd, d;
                            uint8_t a, b;
                            if (!tile_is_land(terr, w, h, x, y)) continue;
                            a = terr[y * w + x];
                            if ((a & 0x1Fu) == 0x18u) continue;
                            if (foreign_unit_or_tribe_at(x, y, nation)) continue;
                            cd = nearest_colony_dist(x, y, nation, NULL, NULL);
                            if (cd > 2) continue;
                            b = layer_b[y * w + x];
                            if ((colony_at(x, y, nation) < 0 && ((a & 0x08u) != 0u || (b & 0x40u) == 0u)) ||
                                (b & 0x08u) == 0u) {
                                d = abs(x - ux) + abs(y - uy);
                                if (d > 0 && d < best_d) {
                                    best_d = d;
                                    tx = x;
                                    ty = y;
                                }
                            }
                        }
                    }
                    if (tx >= 0) {
                        *out_key = steer_land_toward(terr, w, h, ux, uy, tx, ty, nation, 1);
                        return 1;
                    }
                }
            }
            *out_key = K_SPACE;
            return 1;
        }

        /* ── Mode 3: Auto-Explore / Visit Unvisited Native Villages ── */
        if (mode == UNIT_AUTO_EXPLORE) {
            uint8_t vis_bit = (uint8_t)(1u << (4 + nation));
            if (is_ship_type(utype)) {
                int tx = -1, ty = -1, best_d = 9999, x, y;
                if (layer_d) {
                    for (y = 2; y < h - 2; ++y) {
                        for (x = 2; x < w - 2; ++x) {
                            if (!tile_is_ocean(terr, w, h, x, y)) continue;
                            if ((layer_d[y * w + x] & vis_bit) == 0u) {
                                int d = abs(x - ux) + abs(y - uy);
                                if (d < best_d) { best_d = d; tx = x; ty = y; }
                            }
                        }
                    }
                }
                if (tx >= 0) {
                    *out_key = steer_ship_toward(terr, w, h, ux, uy, tx, ty, 0, nation);
                    return 1;
                }
                *out_key = K_SPACE;
                return 1;
            }
            /* Land explorer: prioritize nearest unvisited peaceful native village! */
            {
                int tcount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
                int tx = -1, ty = -1, best_d = 9999, i;
                if (tcount > 71) tcount = 71;
                for (i = 0; i < tcount; ++i) {
                    const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
                    if (tr[4] == 0) continue;
                    if ((tr[3] & 0x80u) != 0u) continue; /* Already visited! */
                    if (native_is_hostile(nation, (int)tr[2])) continue;
                    {
                        int d = abs((int)tr[0] - ux) + abs((int)tr[1] - uy);
                        if (d > 0 && d < best_d) {
                            best_d = d;
                            tx = (int)tr[0];
                            ty = (int)tr[1];
                        }
                    }
                }
                if (tx >= 0) {
                    int dx = tx - ux, dy = ty - uy;
                    if (abs(dx) <= 1 && abs(dy) <= 1) {
                        s_uauto_context = UNIT_AUTO_EXPLORE;
                        *out_key = dir_to_key(dx, dy);
                        return 1;
                    }
                    *out_key = steer_land_toward(terr, w, h, ux, uy, tx, ty, nation, 1);
                    return 1;
                }
            }
            /* Otherwise explore nearest fogged land tile */
            if (layer_d) {
                int tx = -1, ty = -1, best_d = 9999, x, y;
                for (y = 2; y < h - 2; ++y) {
                    for (x = 2; x < w - 2; ++x) {
                        if (!tile_is_land(terr, w, h, x, y)) continue;
                        if ((terr[y * w + x] & 0x1Fu) == 0x18u) continue;
                        if ((layer_d[y * w + x] & vis_bit) == 0u) {
                            int d = abs(x - ux) + abs(y - uy);
                            if (d < best_d) { best_d = d; tx = x; ty = y; }
                        }
                    }
                }
                if (tx >= 0) {
                    *out_key = steer_land_toward(terr, w, h, ux, uy, tx, ty, nation, 1);
                    return 1;
                }
            }
            *out_key = K_SPACE;
            return 1;
        }
    }
    return 0;
}
