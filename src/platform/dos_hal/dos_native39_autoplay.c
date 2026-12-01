/* Read-only g_dos_ram observer and UI-legal autoplayer for out/colonize_native39.
 *
 * Strictly read-only on g_dos_ram[] / g_dos_ds[]: NEVER mutates game state.
 * Emits ONLY legal 1994 BIOS keys and INT 33h mouse events consumed by the
 * real 37-module game loop (ovl_01, ovl_02, ovl_04, ovl_23, etc.).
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

/* ── Real 1994 DGROUP offsets (verified against gen_ds_layout.S & game_logic.lua) ─ */
#define DS_MAP_TERRAIN_FAR   0x015Cu
#define DS_COLONY_VIEW_FLAG  0x0890u
#define DS_EUROPE_VIEW_FLAG  0x0892u
#define DS_DIALOG_PORTRAIT   0x1F66u
#define DS_UNITS_BASE        0x3144u /* Unit[300], stride 28 */
#define DS_HEAD_BASE         0x5370u /* Head, 156 bytes */
#define DS_PLAYERS_BASE      0x540Eu /* Player[4], stride 52 */
#define DS_TRIBES_BASE       0x54ECu /* Tribe[71], stride 18 */
#define DS_COLONIES_BASE     0x5D46u /* Colony[50], stride 202 */
#define DS_MAP_WIDTH         0x853Au
#define DS_MAP_HEIGHT        0x853Cu
#define DS_NATIONS_BASE      0x8808u /* Nation[4], stride 316 */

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

/* Screen classes inferred from real 1994 call stack + DGROUP flags */
typedef enum {
    SCR_PRE_GAME = 0,
    SCR_DIALOG,
    SCR_COLONY,
    SCR_EUROPE,
    SCR_MAP,
    SCR_OTHER
} Native39Screen;

static Native39Screen detect_screen(const char **out_sym) {
    uint16_t year = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    void *frames[24];
    int nf, i;
    int saw_map = 0;

    if (out_sym) *out_sym = "";
    if (year == 0 || unit_count == 0) return SCR_PRE_GAME;

    /* Check authoritative 1994 DGROUP modal flags first (always valid even through asm thunks) */
    if (rd16(g_dos_ds + DS_DIALOG_PORTRAIT) != 0) {
        if (out_sym) *out_sym = "ds_1f66_portrait";
        return SCR_DIALOG;
    }

    nf = backtrace(frames, 24);
    for (i = 0; i < nf; ++i) {
        Dl_info info;
        if (dladdr(frames[i], &info) && info.dli_sname) {
            const char *s = info.dli_sname;
            if (strstr(s, "run_loaded_dialog") || strstr(s, "ovl01_show_unit_tutorial") ||
                strstr(s, "ovl_23") || strstr(s, "run_dialog")) {
                if (out_sym) *out_sym = s;
                return SCR_DIALOG;
            }
            if (strstr(s, "ovl02_run_colony_screen")) {
                if (out_sym) *out_sym = s;
                return SCR_COLONY;
            }
            if (strstr(s, "ovl04_")) {
                if (out_sym) *out_sym = s;
                return SCR_EUROPE;
            }
            if (strstr(s, "ovl01_routine_10f0")) {
                saw_map = 1;
                if (out_sym && !(*out_sym)[0]) *out_sym = s;
            }
        }
    }
    if (rd16(g_dos_ds + DS_COLONY_VIEW_FLAG) != 0) return SCR_COLONY;
    if (rd16(g_dos_ds + DS_EUROPE_VIEW_FLAG) != 0) return SCR_EUROPE;
    if (saw_map) return SCR_MAP;
    return SCR_OTHER;
}

/* ── Terrain & Unit Helpers (100% read-only) ────────────────────────────── */
static int is_ocean_tile(uint8_t t) {
    uint8_t base = (uint8_t)(t & 0x1Fu);
    return (base == 0x19u || base == 0x1Au);
}

static int is_ship_type(uint8_t utype) {
    return (utype >= 13 && utype <= 18);
}

static int can_found_colony_type(uint8_t utype) {
    if (is_ship_type(utype)) return 0;
    if (utype == 1 || utype == 4 || (utype >= 6 && utype <= 9) || utype == 12 || utype == 19) return 0;
    return 1;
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
    int dx, dy, score = 0, has_coast = 0, has_forest = 0;
    if (!tile_is_land(terr, w, h, x, y)) return -100;
    if ((terr[y * w + x] & 0x1Fu) == 0x18u) return -100; /* impassable mountain peak */
    if (foreign_unit_or_tribe_at(x, y, nation)) return -100;
    if (nearest_colony_dist(x, y, -1, NULL, NULL) < 3) return -100;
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
                if (base == 2 || base == 3 || base == 4) score += 4; /* grassland/prairie/savannah */
                else if (base == 1) score += 3; /* plains */
                else score += 1;
            }
        }
    }
    if (has_coast) score += 15;
    if (has_forest) score += 10;
    (void)nation;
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

static uint16_t steer_ship_toward(const uint8_t *terr, int w, int h, int ux, int uy, int tx, int ty) {
    static const int dirs[8][2] = {
        {-1, 0}, {-1, -1}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 1}, {1, 0}
    };
    int i, best_d = 999999, best_dx = 0, best_dy = 0;
    for (i = 0; i < 8; ++i) {
        int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
        if (nx <= 1 || nx >= w - 1 || ny <= 1 || ny >= h - 1) continue;
        if (!tile_is_ocean(terr, w, h, nx, ny)) continue;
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

static int s_landfall_step = 0;
static int s_expect_landfall_dialog = 0;
static int s_pending_colony_name = 0;
static int s_last_unit = -1;
static int s_same_unit_steps = 0;
static int s_last_turn_logged = -1;
static int s_europe_step = 0;
static int s_total_decisions = 0;

int native39_autoplay_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    const char *caller_sym = "";
    Native39Screen scr = detect_screen(&caller_sym);
    uint16_t year = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t turn = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);
    uint16_t new_world = rd16(g_dos_ds + DS_HEAD_BASE + 0x20u);
    int16_t active_u = rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    uint16_t active_nat = rd16(g_dos_ds + DS_HEAD_BASE + 0x24u);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int nation = human_nation();
    uint16_t key = 0;

    *out_kind = 0;
    *out_key = 0;
    *out_x1 = *out_y1 = *out_x2 = *out_y2 = 0;
    s_total_decisions++;

    if (getenv("NATIVE39_AI_TRACE") && s_total_decisions <= 80) {
        int ux = -1, uy = -1, ut = -1, uo = -1, w = 0, h = 0;
        const uint8_t *terr = get_terrain_ptr(&w, &h);
        uint8_t tb = 0xFF;
        if (active_u >= 0 && active_u < (int)unit_count) {
            const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
            ux = u[0]; uy = u[1]; ut = u[2]; uo = u[3];
            if (terr && ux >= 0 && ux < w && uy >= 0 && uy < h) tb = terr[uy * w + ux];
        }
        fprintf(stderr, "[ai#%d] scr=%d(%s) yr=%u t=%u nw=%u nat=%u/%d u=%d(t=%d,o=0x%02x @%d,%d) map=%dx%d terr=0x%02x cols=%d\n",
                s_total_decisions, (int)scr, caller_sym, (unsigned)year, (unsigned)turn,
                (unsigned)new_world, (unsigned)active_nat, nation, (int)active_u,
                ut, uo, ux, uy, w, h, (unsigned)tb, my_colony_count(nation));
    }

    if (year > 0 && (int)turn != s_last_turn_logged && (turn % 10u == 0u || turn <= 3u)) {
        int32_t gold = rd32s(g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE + 0x2Au);
        uint16_t rebel = rd16(g_dos_ds + DS_HEAD_BASE + 0x60u);
        fprintf(stderr, "[native39-ai] Year %u (turn %u) | Colonies=%d Units=%u Gold=%d Rebel=%u%% Decisions=%d\n",
                (unsigned)year, (unsigned)turn, my_colony_count(nation),
                (unsigned)unit_count, (int)gold, (unsigned)rebel, s_total_decisions);
        s_last_turn_logged = (int)turn;
    }

    /* 1. Pre-game menus (Discoverer, England, default name, intro) */
    if (scr == SCR_PRE_GAME) {
        s_landfall_step = 0;
        s_pending_colony_name = 0;
        *out_key = K_ENTER;
        return 1;
    }

    /* 2. Colony screen: exit cleanly with Esc */
    if (scr == SCR_COLONY) {
        s_pending_colony_name = 0;
        *out_key = K_ESC;
        return 1;
    }

    /* 3. Europe screen: sail ships back to New World or exit with Esc */
    if (scr == SCR_EUROPE) {
        if (s_europe_step == 0) {
            s_europe_step = 1;
            *out_key = K_ESC;
        } else {
            s_europe_step = 0;
            *out_key = K_ESC;
        }
        return 1;
    }

    /* 4. Modal Dialog (ovl_23) */
    if (scr == SCR_DIALOG || scr == SCR_OTHER) {
        if (s_pending_colony_name) {
            /* RULE: Colony name dialog accepts ONLY Enter! */
            s_pending_colony_name = 0;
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
        *out_key = K_ENTER;
        return 1;
    }

    /* 5. Main Map Screen — NEVER emit Escape! */
    s_landfall_step = 0;
    s_expect_landfall_dialog = 0;
    s_europe_step = 0;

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
        int w = 0, h = 0;
        const uint8_t *terr = get_terrain_ptr(&w, &h);
        int ncols = my_colony_count(nation);

        if ((int)uown != nation || !terr) {
            *out_key = K_SPACE;
            return 1;
        }

        /* ── Ship logic ── */
        if (is_ship_type(utype)) {
            int has_passenger = 0;
            int i;
            for (i = 0; i < (int)unit_count; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !is_ship_type(pu[2]) && (pu[3] & 0x0Fu) == (uint8_t)nation &&
                    (int)pu[0] == ux && (int)pu[1] == uy) {
                    has_passenger = 1;
                    break;
                }
            }
            if (has_passenger) {
                /* If adjacent to unoccupied land, disembark directly onto best land tile! */
                int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
                for (dy = -1; dy <= 1; ++dy) {
                    for (dx = -1; dx <= 1; ++dx) {
                        int nx = ux + dx, ny = uy + dy;
                        if (!dx && !dy) continue;
                        if (tile_is_land(terr, w, h, nx, ny) && !foreign_unit_or_tribe_at(nx, ny, nation)) {
                            int sc = score_colony_site(terr, w, h, nx, ny, nation);
                            if (sc > best_sc) {
                                best_sc = sc;
                                best_dx = dx;
                                best_dy = dy;
                            }
                        }
                    }
                }
                if (best_sc > -50) {
                    s_expect_landfall_dialog = 1;
                    *out_key = dir_to_key(best_dx, best_dy);
                    return 1;
                }
                /* Steer directly toward the nearest high-value coastal land tile! */
                {
                    int tx = ux - 8, ty = uy;
                    if (find_nearest_coastal_land(terr, w, h, ux, uy, nation, &tx, &ty)) {
                        *out_key = steer_ship_toward(terr, w, h, ux, uy, tx, ty);
                        return 1;
                    }
                }
                if (ux > 3 && tile_is_ocean(terr, w, h, ux - 1, uy)) key = K_LEFT;
                else key = K_SPACE;
                *out_key = key;
                return 1;
            }
            /* Empty ship: wait near colony until founded, then sentry so we don't loop */
            if (ncols == 0) {
                *out_key = (uint16_t)'s';
                return 1;
            }
            *out_key = (uint16_t)'s';
            return 1;
        }

        /* ── Land Unit Logic ── */
        if (tile_is_ocean(terr, w, h, ux, uy)) {
            /* Onboard ship on water: step onto adjacent land! */
            int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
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
            if (best_sc > -999) {
                *out_key = dir_to_key(best_dx, best_dy);
                return 1;
            }
            *out_key = (uint16_t)'s';
            return 1;
        }

        /* On land: can this unit found a colony? */
        if (can_found_colony_type(utype) && ncols < 3) {
            int here_sc = score_colony_site(terr, w, h, ux, uy, nation);
            if (here_sc >= (ncols == 0 ? 15 : 22) && colony_at(ux, uy, -1) < 0) {
                s_pending_colony_name = 1;
                *out_key = (uint16_t)'b';
                return 1;
            }
            /* Step toward a better adjacent land site */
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
                if (ncols == 0 && colony_at(ux, uy, -1) < 0) {
                    s_pending_colony_name = 1;
                    *out_key = (uint16_t)'b';
                    return 1;
                }
            }
        }

        /* Military / excess units: walk into nearest colony and fortify */
        if (ncols > 0) {
            int cx = ux, cy = uy;
            int d = nearest_colony_dist(ux, uy, nation, &cx, &cy);
            if (d == 0) {
                *out_key = (uint16_t)'f';
                return 1;
            }
            if (d < 20) {
                int dx = (cx > ux) ? 1 : (cx < ux ? -1 : 0);
                int dy = (cy > uy) ? 1 : (cy < uy ? -1 : 0);
                if (tile_is_land(terr, w, h, ux + dx, uy + dy)) {
                    *out_key = dir_to_key(dx, dy);
                    return 1;
                }
            }
        }

        /* Pioneer: build road or plow */
        if (utype == 2) {
            *out_key = (uint16_t)'r';
            return 1;
        }
        /* Fortify idle land units */
        *out_key = (uint16_t)'f';
        return 1;
    }
}
