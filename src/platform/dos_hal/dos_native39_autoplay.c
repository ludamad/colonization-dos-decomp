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
#include "dos_native39_ai.h"
#include <dlfcn.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Read-only little-endian helpers over g_dos_ds ──────────────────────── */
uint16_t n39_rd16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
int16_t n39_rd16s(const uint8_t *p) {
    return (int16_t)n39_rd16(p);
}
int32_t n39_rd32s(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                     ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

#define rd16  n39_rd16
#define rd16s n39_rd16s
#define rd32s n39_rd32s

static int s_target_difficulty = 0; /* 0=Discoverer .. 4=Viceroy */

void native39_set_difficulty(int diff) {
    if (diff < 0) diff = 0;
    if (diff > 4) diff = 4;
    s_target_difficulty = diff;
}

static Native39Screen detect_screen(const char **out_sym, int *out_in_purchase,
                                    int *out_in_recruit, int *out_in_col_buy,
                                    int *out_in_father, int *out_in_tax) {
    uint16_t year = rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    void *frames[28];
    int nf, i;
    int saw_map = 0, saw_colony = 0, saw_europe = 0, saw_dialog = 0;
    const char *dlg_sym = "";

    if (out_sym) *out_sym = "";
    if (out_in_purchase) *out_in_purchase = 0;
    if (out_in_recruit) *out_in_recruit = 0;
    if (out_in_col_buy) *out_in_col_buy = 0;
    if (out_in_father) *out_in_father = 0;
    if (out_in_tax) *out_in_tax = 0;
    if (year == 0 || unit_count == 0) {
        if (s_target_difficulty > 0) {
            nf = backtrace(frames, 28);
            for (i = 0; i < nf; ++i) {
                Dl_info info;
                if (dladdr(frames[i], &info) && info.dli_sname &&
                    strstr(info.dli_sname, "ov25_choose_difficulty")) {
                    if (out_sym) *out_sym = "ov25_choose_difficulty";
                    break;
                }
            }
        }
        return SCR_PRE_GAME;
    }

    nf = backtrace(frames, 28);
    for (i = 0; i < nf; ++i) {
        Dl_info info;
        if (dladdr(frames[i], &info) && info.dli_sname) {
            const char *s = info.dli_sname;
            if (strstr(s, "confirm_europe_purchase")) {
                if (out_in_purchase) *out_in_purchase = 1;
            }
            if (strstr(s, "show_europe_trade_confirmation")) {
                if (out_in_recruit) *out_in_recruit = 1;
            }
            if (strstr(s, "ovl02_show_colony_purchase_offer") || strstr(s, "show_colony_purchase_offer")) {
                if (out_in_col_buy) *out_in_col_buy = 1;
            }
            if (strstr(s, "select_founding_father")) {
                if (out_in_father) *out_in_father = 1;
            }
            if (strstr(s, "handle_tax_options")) {
                if (out_in_tax) *out_in_tax = 1;
            }
            if (!saw_dialog && (strstr(s, "run_loaded_dialog") || strstr(s, "ovl01_show_unit_tutorial") ||
                                strstr(s, "ovl_23") || strstr(s, "run_dialog"))) {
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
int n39_is_ocean_tile(uint8_t t) {
    uint8_t base = (uint8_t)(t & 0x1Fu);
    return (base == 0x19u || base == 0x1Au);
}

int n39_is_high_seas_tile(uint8_t t) {
    return ((uint8_t)(t & 0x1Fu) == 0x1Au);
}

int n39_is_ship_type(uint8_t utype) {
    return (utype >= 13 && utype <= 18);
}

int n39_is_military_type(uint8_t utype) {
    return (utype == 1 || utype == 4 || (utype >= 6 && utype <= 9) || utype == 11);
}

int n39_can_found_colony_type(uint8_t utype) {
    if (n39_is_ship_type(utype) || n39_is_military_type(utype)) return 0;
    if (utype == 5 || utype == 10 || utype == 12 || utype >= 19) return 0; /* Scout, Treasure, Wagon */
    return 1;
}

int n39_ship_hold_capacity(uint8_t utype) {
    switch (utype) {
        case 13: case 16: return 2;
        case 14: case 17: return 4;
        case 15: case 18: return 6;
        default: return 0;
    }
}

const uint8_t *n39_get_terrain_ptr(int *out_w, int *out_h) {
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

int n39_tile_is_land(const uint8_t *terr, int w, int h, int x, int y) {
    if (!terr || x < 1 || x >= w - 1 || y < 1 || y >= h - 1) return 0;
    return !n39_is_ocean_tile(terr[y * w + x]);
}

int n39_tile_is_ocean(const uint8_t *terr, int w, int h, int x, int y) {
    if (!terr || x < 0 || x >= w || y < 0 || y >= h) return 0;
    return n39_is_ocean_tile(terr[y * w + x]);
}

int n39_human_nation(void) {
    int i;
    for (i = 0; i < 4; ++i) {
        if (g_dos_ds[DS_PLAYERS_BASE + (uint32_t)i * 52u + 0x31u] == 0) return i;
    }
    return 0;
}

int n39_colony_at(int x, int y, int nation) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x00] == x && (int)c[0x01] == y && (nation < 0 || (int)c[0x1A] == nation)) {
            return i;
        }
    }
    return -1;
}

int n39_find_primary_colony(int nation, int *out_cx, int *out_cy) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int i, best = -1, best_sc = -1;
    if (count > 50) count = 50;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
            int pop = (int)(int8_t)c[0x1F];
            int mil_here = 0, u;
            for (u = 0; u < ucount; ++u) {
                const uint8_t *uu = g_dos_ds + DS_UNITS_BASE + (uint32_t)u * UNIT_STRIDE;
                if ((int)(uu[3] & 0x0Fu) == nation && (int)uu[0] == (int)c[0x00] && (int)uu[1] == (int)c[0x01] &&
                    n39_is_military_type(uu[2])) mil_here++;
            }
            int sc = pop * 2 + mil_here * 3 + ((c[0x84u] & 0x06u) ? 10 : 0);
            if (sc > best_sc) {
                best_sc = sc;
                best = i;
                if (out_cx) *out_cx = (int)c[0x00];
                if (out_cy) *out_cy = (int)c[0x01];
            }
        }
    }
    return best;
}

int n39_nearest_colony_dist(int x, int y, int nation, int *out_cx, int *out_cy) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = 9999;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (nation < 0 || (int)c[0x1A] == nation)) {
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

int n39_my_colony_count(int nation) {
    int count = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, n = 0;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) n++;
    }
    return n;
}

int n39_count_my_military(int nation, int *out_art, int *out_at_col, int cx, int cy) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int i, mil = 0, art = 0, at_col = 0;
    uint8_t eu_xy = (uint8_t)(nation - 20);
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) != nation) continue;
        if (n39_is_military_type(u[2])) {
            if (u[0] != eu_xy || u[1] != eu_xy) mil++;
            if (u[2] == 11) art++;
            if (cx >= 0 && (int)u[0] == cx && (int)u[1] == cy) at_col++;
        }
    }
    if (out_art) *out_art = art;
    if (out_at_col) *out_at_col = at_col;
    return mil;
}

int n39_count_my_ships(int nation) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int i, n = 0;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) == nation && n39_is_ship_type(u[2])) n++;
    }
    return n;
}

int n39_is_hostile_unit(const uint8_t *u, int nation, int indep_war, int king_nation) {
    uint8_t uo = (uint8_t)(u[3] & 0x0Fu);
    if ((int)uo == nation) return 0;
    if (n39_is_ship_type(u[2])) return 0;
    if (u[0] >= 128u || u[1] >= 128u) return 0; /* in Europe */
    if (indep_war && king_nation >= 0 && (int)uo == king_nation) return 1;
    if (uo < 12u) {
        const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
        if ((nat_rec[0x34u + (uint32_t)uo] & 0x20u) != 0u) {
            if (uo >= 4u || n39_is_military_type(u[2])) return 1;
        }
        if (uo >= 4u && uo <= 11u) {
            const uint8_t *nn = g_dos_ds + DS_NATIVE_NAT_BASE + (uint32_t)(uo - 4u) * NATIVE_NAT_STRIDE;
            int16_t raid = rd16s(nn + 0x2Eu + (uint32_t)nation * 2u);
            if (raid == 1 || (nn[3] & 0x60u) != 0u) return 1;
        }
    }
    return 0;
}

int n39_europe_recruit_cost(int nation) {
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    int diff = (int)g_dos_ds[0x53A6u]; /* difficulty */
    int base = (int)nat_rec[0x06u] + diff + 7;
    int price = base * 20;
    int min_price = price / 5;
    int16_t crosses = rd16s(nat_rec + 0x2Eu);
    int16_t thresh = rd16s(nat_rec + 0x30u);
    if (min_price < 100) min_price = 100;
    if (thresh > 0 && crosses > 0) {
        int32_t span = -1 - (int32_t)thresh;
        price += (int)(((int32_t)(price - min_price) * (int32_t)crosses) / span);
    }
    if (price < 10) price = 10;
    return price;
}

static int count_europe_dock_units(int nation) {
    int ucount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint8_t eu_xy = (uint8_t)(nation - 20);
    int i, n = 0;
    if (ucount > 300) ucount = 300;
    for (i = 0; i < ucount; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) == nation && u[0] == eu_xy && u[1] == eu_xy && !n39_is_ship_type(u[2])) {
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
            n39_is_ship_type(u[2]) && (u[4] & 0x88u) == 0) {
            int cap = n39_ship_hold_capacity(u[2]);
            int cargo = (int)u[0x0C];
            int boarded = 0;
            int j;
            for (j = 0; j < ucount; ++j) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)j * UNIT_STRIDE;
                if (j != i && (int)(pu[3] & 0x0Fu) == nation && !n39_is_ship_type(pu[2]) &&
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
    /* NationRecord.boycott_bitmap at +0x20 (ovl_04_europe_market.c:5743) */
    uint16_t boycott = rd16(g_dos_ds + DS_NATIONS_BASE + (uint32_t)c[0x1Au] * NATION_STRIDE + 0x20u);
    int g, total = 0;
    for (g = 1; g <= 13; ++g) {
        if (g == 5 || g == 8) continue; /* keep lumber and horses */
        if ((boycott & (uint16_t)(1u << g)) != 0u) continue; /* NEVER try to sell boycotted goods in Europe! */
        total += (int)rd16s(c + 0x9Au + (uint32_t)g * 2u);
    }
    return total;
}

int n39_foreign_unit_or_tribe_at(int x, int y, int nation) {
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

int n39_score_colony_site(const uint8_t *terr, int w, int h, int x, int y, int nation) {
    int dx, dy, score = 0, ocean_cnt = 0, has_forest = 0, adj_native = 0, food_tiles = 0;
    uint8_t center_t, center_base;
    if (!n39_tile_is_land(terr, w, h, x, y)) return -100;
    center_t = terr[y * w + x];
    center_base = (uint8_t)(center_t & 0x1Fu);
    if (center_base == 0x18u) return -100; /* impassable mountain peak */
    if (n39_foreign_unit_or_tribe_at(x, y, nation)) return -100;
    if (n39_nearest_colony_dist(x, y, -1, NULL, NULL) < 3) return -100;
    /* Avoid Desert (1) / Tundra (0) / Arctic (7) colony centers — center tile auto-produces food! */
    if ((center_t & 0x07u) == 1u || (center_t & 0x07u) == 0u || (center_t & 0x07u) == 7u) score -= 35;
    /* Bonus for fertile Plains(2)/Prairie(3)/Grassland(4)/Savannah(5) center + River */
    if ((center_t & 0x07u) >= 2u && (center_t & 0x07u) <= 5u) score += 14;
    if ((center_t & 0x40u) != 0u) score += 10;
    for (dy = -1; dy <= 1; ++dy) {
        for (dx = -1; dx <= 1; ++dx) {
            int nx = x + dx, ny = y + dy;
            if (nx < 0 || nx >= w || ny < 0 || ny >= h) continue;
            if ((dx || dy) && n39_foreign_unit_or_tribe_at(nx, ny, nation)) adj_native++;
            {
                uint8_t t = terr[ny * w + nx];
                uint8_t base = (uint8_t)(t & 0x1Fu);
                uint8_t b3 = (uint8_t)(base & 0x07u);
                if (n39_is_ocean_tile(t)) {
                    ocean_cnt++;
                } else {
                    if ((t & 0x08u) != 0u) {
                        has_forest = 1;
                        /* Conifer (0x0A) & Mixed Forest (0x0B) yield 6 lumber/turn! */
                        score += (base == 0x0Au || base == 0x0Bu) ? 10 : 6;
                    }
                    if ((t & 0x40u) != 0u) {
                        score += 8; /* River bonus (stacks with plowing!) */
                        food_tiles++;
                    }
                    if (base == 0x18u) score += 14; /* Mountains: Silver + Ore! */
                    else if ((t & 0x20u) != 0u) score += 8; /* Hills: Ore! */
                    if (b3 >= 2u && b3 <= 5u) {
                        /* Plains(food), Prairie(cotton), Grassland(tobacco), Savannah(sugar) */
                        score += (b3 == 2u) ? 9 : 8;
                        if ((t & 0x08u) == 0u) food_tiles++;
                    } else {
                        score += 1;
                    }
                }
            }
        }
    }
    /* Ensure strong food base so colony grows to Pop 8-12 without stalling! */
    if (food_tiles < 2) score -= 28;
    else if (food_tiles >= 4) score += 10;
    /* Aim for 1-2 ocean tiles per port; penalize >3 ocean tiles (wastes land / small islands) */
    if (ocean_cnt >= 1 && ocean_cnt <= 2) score += 24;
    else if (ocean_cnt == 3) score += 12;
    else if (ocean_cnt > 3) score -= (ocean_cnt - 3) * 12;
    if (has_forest) score += 12;
    /* Reward proximity to Europe East Sea Lane (shorter Atlantic round trips = faster trade gold!) */
    {
        int dist_eu = (w - 2) - x;
        if (dist_eu < 0) dist_eu = 0;
        if (dist_eu < 36) score += (36 - dist_eu) / 2;
    }
    /* Default: avoid settling directly adjacent to Native villages to prevent early raids.
     * Under Macro-Strategy 1 (Aztec/Native Trade Outpost): REWARD settling adjacent to
     * peaceful native villages with good resources so we can continuously trade with them! */
    if (adj_native > 0) {
        if (n39_active_macro_strat() == 1) score += 22;
        else score -= 25 * adj_native;
    }
    return score;
}

uint16_t n39_dir_to_key(int dx, int dy) {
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

/* Read-only bounded BFS on land tiles to compute exact shortest next step (dx, dy). */
static int n39_tile_in_enemy_zoc(int x, int y, int nation) {
    int indep_war = ((g_dos_ds[0x5382u] & 0x01u) != 0u) ? 1 : 0;
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint16_t i;
    if (!indep_war) return 0;
    if (n39_colony_at(x, y, nation) >= 0) return 0;
    for (i = 0; i < unit_count && i < 300u; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        int uown = (int)(u[3] & 0x0Fu);
        if (uown == nation || uown >= 12) continue;
        if (n39_is_ship_type(u[2])) continue;
        if (abs((int)u[0] - x) <= 1 && abs((int)u[1] - y) <= 1) return 1;
    }
    return 0;
}

int n39_bfs_next_land_step(const uint8_t *terr, int w, int h, int ux, int uy,
                           int tx, int ty, int nation, int allow_attack_target,
                           int *out_dx, int *out_dy) {
    static const int dirs[8][2] = {
        {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}
    };
    int16_t qx[2048], qy[2048];
    int8_t first_dir[2048];
    uint8_t vis[128 * 128];
    int head = 0, tail = 0, i;
    int start_zoc;
    if (!terr || w <= 0 || h <= 0 || w * h > (int)sizeof(vis)) return 0;
    if (ux == tx && uy == ty) return 0;
    start_zoc = n39_tile_in_enemy_zoc(ux, uy, nation);
    if (abs(tx - ux) <= 1 && abs(ty - uy) <= 1) {
        if (n39_tile_is_land(terr, w, h, tx, ty) &&
            (terr[ty * w + tx] & 0x1Fu) != 0x18u &&
            (allow_attack_target || !n39_foreign_unit_or_tribe_at(tx, ty, nation)) &&
            (allow_attack_target || !start_zoc || !n39_tile_in_enemy_zoc(tx, ty, nation))) {
            *out_dx = tx - ux;
            *out_dy = ty - uy;
            return 1;
        }
    }
    memset(vis, 0, (size_t)(w * h));
    vis[uy * w + ux] = 1;
    for (i = 0; i < 8 && tail < 2048; ++i) {
        int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
        if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
        if ((terr[ny * w + nx] & 0x1Fu) == 0x18u) continue;
        if (!(allow_attack_target && nx == tx && ny == ty) && n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
        if (!(allow_attack_target && nx == tx && ny == ty) && start_zoc && n39_tile_in_enemy_zoc(nx, ny, nation)) continue;
        if (nx == tx && ny == ty) {
            *out_dx = dirs[i][0];
            *out_dy = dirs[i][1];
            return 1;
        }
        vis[ny * w + nx] = 1;
        qx[tail] = (int16_t)nx;
        qy[tail] = (int16_t)ny;
        first_dir[tail] = (int8_t)i;
        tail++;
    }
    while (head < tail) {
        int cx = qx[head], cy = qy[head], fd = first_dir[head];
        head++;
        for (i = 0; i < 8; ++i) {
            int nx = cx + dirs[i][0], ny = cy + dirs[i][1];
            if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
            if ((terr[ny * w + nx] & 0x1Fu) == 0x18u) continue;
            if (vis[ny * w + nx]) continue;
            if (!(allow_attack_target && nx == tx && ny == ty) && n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
            if (nx == tx && ny == ty) {
                *out_dx = dirs[fd][0];
                *out_dy = dirs[fd][1];
                return 1;
            }
            if (tail < 2048) {
                vis[ny * w + nx] = 1;
                qx[tail] = (int16_t)nx;
                qy[tail] = (int16_t)ny;
                first_dir[tail] = (int8_t)fd;
                tail++;
            }
        }
    }
    /* Fallback: greedy passable land step reducing Euclidean distance */
    {
        int bdx = 0, bdy = 0, bd = (ux - tx) * (ux - tx) + (uy - ty) * (uy - ty);
        for (i = 0; i < 8; ++i) {
            int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
            int d;
            if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
            if ((terr[ny * w + nx] & 0x1Fu) == 0x18u) continue;
            if (!(allow_attack_target && nx == tx && ny == ty) && n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
            d = (nx - tx) * (nx - tx) + (ny - ty) * (ny - ty);
            if (d < bd) { bd = d; bdx = dirs[i][0]; bdy = dirs[i][1]; }
        }
        if (bdx || bdy) {
            *out_dx = bdx;
            *out_dy = bdy;
            return 1;
        }
    }
    return 0;
}

static int find_nearest_coastal_land(const uint8_t *terr, int w, int h, int sx, int sy,
                                     int nation, int *out_tx, int *out_ty) {
    int x, y, best_val = -99999, found = 0;
    for (y = 5; y < h - 5; ++y) {
        for (x = 4; x < w - 4; ++x) {
            int dx, dy, adj_sea = 0;
            if (!n39_tile_is_land(terr, w, h, x, y)) continue;
            for (dy = -1; dy <= 1 && !adj_sea; ++dy) {
                for (dx = -1; dx <= 1 && !adj_sea; ++dx) {
                    if (n39_tile_is_ocean(terr, w, h, x + dx, y + dy)) adj_sea = 1;
                }
            }
            if (!adj_sea) continue;
            {
                int dist = abs(x - sx) + abs(y - sy);
                int site = n39_score_colony_site(terr, w, h, x, y, nation);
                int val = site - dist * 4;
                if (site <= -50) continue;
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

uint16_t n39_steer_ship_toward(const uint8_t *terr, int w, int h, int ux, int uy,
                               int tx, int ty, int allow_colony_tile, int nation) {
    static const int dirs[8][2] = {
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}
    };
    /* Full ocean BFS so ships never get stuck oscillating on peninsulas/bays */
    if (terr && w > 0 && h > 0 && w * h <= 128 * 128 && (ux != tx || uy != ty)) {
        int16_t qx[2048], qy[2048];
        int8_t first_dir[128 * 128];
        uint8_t vis[128 * 128];
        int head = 0, tail = 0, i;
        int best_close_d = abs(ux - tx) + abs(uy - ty);
        int best_close_dir = -1;
        memset(vis, 0, (size_t)(w * h));
        vis[uy * w + ux] = 1;
        for (i = 0; i < 8 && tail < 2048; ++i) {
            int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
            int ok;
            if (nx <= 0 || nx >= w - 1 || ny <= 1 || ny >= h - 1) continue;
            ok = n39_tile_is_ocean(terr, w, h, nx, ny) ||
                 (allow_colony_tile && n39_colony_at(nx, ny, nation) >= 0);
            if (!ok) continue;
            if (nx == tx && ny == ty) return n39_dir_to_key(dirs[i][0], dirs[i][1]);
            vis[ny * w + nx] = 1;
            first_dir[ny * w + nx] = (int8_t)i;
            qx[tail] = (int16_t)nx;
            qy[tail] = (int16_t)ny;
            tail++;
            {
                int d = abs(nx - tx) + abs(ny - ty);
                if (d < best_close_d) { best_close_d = d; best_close_dir = i; }
            }
        }
        while (head < tail) {
            int cx = qx[head], cy = qy[head];
            int8_t fd = first_dir[cy * w + cx];
            head++;
            for (i = 0; i < 8 && tail < 2048; ++i) {
                int nx = cx + dirs[i][0], ny = cy + dirs[i][1];
                int ok;
                if (nx <= 0 || nx >= w - 1 || ny <= 1 || ny >= h - 1) continue;
                if (vis[ny * w + nx]) continue;
                ok = n39_tile_is_ocean(terr, w, h, nx, ny) ||
                     (allow_colony_tile && n39_colony_at(nx, ny, nation) >= 0);
                if (!ok) continue;
                if (nx == tx && ny == ty) return n39_dir_to_key(dirs[fd][0], dirs[fd][1]);
                vis[ny * w + nx] = 1;
                first_dir[ny * w + nx] = fd;
                qx[tail] = (int16_t)nx;
                qy[tail] = (int16_t)ny;
                tail++;
                {
                    int d = abs(nx - tx) + abs(ny - ty);
                    if (d < best_close_d) { best_close_d = d; best_close_dir = fd; }
                }
            }
        }
        if (best_close_dir >= 0) {
            return n39_dir_to_key(dirs[best_close_dir][0], dirs[best_close_dir][1]);
        }
    }
    /* Greedy fallback */
    {
        int i, best_d = 999999, best_dx = 0, best_dy = 0;
        for (i = 0; i < 8; ++i) {
            int nx = ux + dirs[i][0], ny = uy + dirs[i][1];
            if (nx <= 0 || nx >= w - 1 || ny <= 1 || ny >= h - 1) continue;
            if (!n39_tile_is_ocean(terr, w, h, nx, ny)) {
                if (!allow_colony_tile || n39_colony_at(nx, ny, nation) < 0) continue;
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
        if (best_dx || best_dy) return n39_dir_to_key(best_dx, best_dy);
        return K_SPACE;
    }
}

/* ── Persistent Autoplayer Micro-State (never mutates game RAM) ─────────── */
static int s_landfall_step = 0;
static int s_expect_landfall_dialog = 0;
static int s_pending_colony_name = 0;
static int s_pending_eu_purchase = 0; /* >1: send Down & dec; ==1: send Enter & clear */
static int s_pending_eu_recruit = 0;  /* 1: send Down; 2: send Enter */
static int s_pending_eu_arm = 0;      /* >1: send Down & dec; ==1: send Enter & clear (@EUROPEARM) */
static int s_pending_eu_train = 0;    /* >1: send Down & dec; ==1: send Enter & clear (Royal University '3') */
static int s_pending_col_buy = 0;
static int s_pending_col_build_ups = 0;   /* >0: send K_UP steps in 'c' build menu */
static int s_pending_col_build_downs = 0; /* >1: send K_DOWN; ==1: send K_ENTER */
static int s_pending_lumber_downs = 0;    /* >1: send K_DOWN; ==1: send K_ENTER in worker job dialog */
static int s_colony_changed_bld = 0;
static int s_pending_col_abandon = 0; /* 1: send Down; 2: send Enter ("Abandon colony?" confirm) */
static int s_pending_father_downs = -1; /* >=0: navigate Founding Father dialog to Political/Military (avoid La Salle!) */
static int s_pending_tax_party = 0;     /* 1: Boston Tea Party Down sent, next poll Enter */
static int s_pending_sail_eu = 0;
static int s_decl_step = 0; /* 0=idle, 1=click menu item, 2=down, 3=enter */
static int s_last_unit = -1;
static int s_last_ux = -1;
static int s_last_uy = -1;
static int s_same_unit_steps = 0;
static int s_fail_found_x = -1;
static int s_fail_found_y = -1;
static int s_last_turn_logged = -1;
static int s_did_post_mapgen_reseed = 0;
static int s_probe_war_done = 0;
static int s_probe_war_force_decl = 0;
static int s_europe_steps = 0;
static int s_europe_sold = 0;
static int s_europe_bought = 0;
static int s_europe_bought_tools = 0;
static int s_europe_boarded = 0;
static int s_europe_arm_tries = 0;
static int s_colony_steps = 0;
static int s_colony_loaded_ship = 0;
static int s_colony_tried_buy = 0;
static int s_last_colony_turn = -1;
static int s_total_decisions = 0;
static int s_victory_logged = 0;

void native39_mcts_set_pending_flags(int colony_name, int landfall, int decl_step,
                                     int eu_purchase_downs, int eu_recruit) {
    if (colony_name >= 0) s_pending_colony_name = colony_name;
    if (landfall >= 0) s_expect_landfall_dialog = landfall;
    if (decl_step >= 0) s_decl_step = decl_step;
    if (eu_purchase_downs >= 0) s_pending_eu_purchase = eu_purchase_downs;
    if (eu_recruit >= 0) s_pending_eu_recruit = eu_recruit;
}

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

static int find_colony_slot_xy(int slot, uint16_t *out_x, uint16_t *out_y) {
    /* Exact ovl_02_colony_screen.c:5120-5137:
     *   DS:0x0266[slot*4] = (u16 x, u16 y), panel_y = y + 8
     *   DS:0x8D62[slot]   = size class (0..5)
     *   DS:0x0230[sz]     = int8_t width, DS:0x0236[sz] = int8_t height */
    int bx = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u);
    int by = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u + 2u) + 8;
    int sz = (int)g_dos_ds[0x8D62u + (uint32_t)slot];
    int bw = (sz >= 0 && sz < 6) ? (int)(uint8_t)g_dos_ds[0x0230u + (uint32_t)sz] : 28;
    int bh = (sz >= 0 && sz < 6) ? (int)(uint8_t)g_dos_ds[0x0236u + (uint32_t)sz] : 28;
    int py, px;
    if (bw < 8 || bw > 120) bw = 28;
    if (bh < 8 || bh > 100) bh = 28;
    for (py = by + bh / 2; py < by + bh - 1; py += 4) {
        for (px = bx + bw / 2; px < bx + bw - 1; px += 4) {
            int s, hit_earlier = 0;
            for (s = 0; s < slot; ++s) {
                int sx = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)s * 4u);
                int sy = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)s * 4u + 2u) + 8;
                int ssz = (int)g_dos_ds[0x8D62u + (uint32_t)s];
                int sw = (ssz >= 0 && ssz < 6) ? (int)(uint8_t)g_dos_ds[0x0230u + (uint32_t)ssz] : 28;
                int sh = (ssz >= 0 && ssz < 6) ? (int)(uint8_t)g_dos_ds[0x0236u + (uint32_t)ssz] : 28;
                if (px >= sx && px < sx + sw && py >= sy && py < sy + sh) {
                    hit_earlier = 1;
                    break;
                }
            }
            if (!hit_earlier) {
                *out_x = (uint16_t)px;
                *out_y = (uint16_t)py;
                return 1;
            }
        }
    }
    for (py = by + 3; py < by + bh - 2; py += 4) {
        for (px = bx + 3; px < bx + bw - 2; px += 4) {
            int s, hit_earlier = 0;
            for (s = 0; s < slot; ++s) {
                int sx = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)s * 4u);
                int sy = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)s * 4u + 2u) + 8;
                int ssz = (int)g_dos_ds[0x8D62u + (uint32_t)s];
                int sw = (ssz >= 0 && ssz < 6) ? (int)(uint8_t)g_dos_ds[0x0230u + (uint32_t)ssz] : 28;
                int sh = (ssz >= 0 && ssz < 6) ? (int)(uint8_t)g_dos_ds[0x0236u + (uint32_t)ssz] : 28;
                if (px >= sx && px < sx + sw && py >= sy && py < sy + sh) {
                    hit_earlier = 1;
                    break;
                }
            }
            if (!hit_earlier) {
                *out_x = (uint16_t)px;
                *out_y = (uint16_t)py;
                return 1;
            }
        }
    }
    *out_x = (uint16_t)(bx + bw / 2);
    *out_y = (uint16_t)(by + bh / 2);
    return 1;
}

static int find_colony_building_by_occ(int target_occ, uint16_t *out_x, uint16_t *out_y) {
    /* DS:0x02CA[building_id] maps building_id -> occupation (17=Town Hall, 13=Carpenter, etc.) */
    int slot;
    for (slot = 0; slot < 15; ++slot) {
        int8_t bid = (int8_t)g_dos_ds[DS_CARGO_BLDG_MAP + (uint32_t)slot];
        if (bid >= 0 && bid < 42) {
            int8_t occ = (int8_t)g_dos_ds[0x02CAu + (uint32_t)bid];
            if ((int)occ == target_occ) {
                return find_colony_slot_xy(slot, out_x, out_y);
            }
        }
    }
    return 0;
}

static int find_colony_indoor_worker_xy(int col_idx, int skip_occ, uint16_t *out_x, uint16_t *out_y) {
    /* Find an indoor worker in any building != skip_occ (e.g. idle Carpenters/Weavers)
     * and return the exact pixel of the first worker sprite inside that building slot! */
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int pop = (int8_t)c[0x1F];
    int i;
    for (i = 0; i < pop && i < 32; ++i) {
        int occ = (int)c[0x20u + (uint32_t)i];
        if (occ >= 8 && occ != skip_occ) {
            int slot;
            for (slot = 0; slot < 15; ++slot) {
                int8_t bid = (int8_t)g_dos_ds[DS_CARGO_BLDG_MAP + (uint32_t)slot];
                if (bid >= 0 && bid < 42 && (int)(int8_t)g_dos_ds[0x02CAu + (uint32_t)bid] == occ) {
                    int bx = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u);
                    int by = (int)rd16(g_dos_ds + DS_BLDG_SLOT_XY + (uint32_t)slot * 4u + 2u) + 8;
                    int sz = (int)g_dos_ds[0x8D62u + (uint32_t)slot];
                    int wx_off = (sz >= 0 && sz < 6) ? (int)(int8_t)g_dos_ds[0x023Cu + (uint32_t)sz] : 4;
                    int wy_off = (sz >= 0 && sz < 6) ? (int)(int8_t)g_dos_ds[0x0242u + (uint32_t)sz] : 8;
                    *out_x = (uint16_t)(bx + wx_off + 6);
                    *out_y = (uint16_t)(by + wy_off + 8);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int find_colony_outdoor_worker_xy(int col_idx, uint16_t *out_x, uint16_t *out_y) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int i, best_slot = -1, farmer_cnt = 0;
    int pop = (int8_t)c[0x1F];
    int min_farmers = (pop >= 6) ? ((pop + 1) / 2) : ((pop >= 3) ? 2 : 1);
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        if (widx >= 0 && widx < pop && c[0x20u + (uint32_t)widx] == 0) farmer_cnt++;
    }
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)i];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)i];
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (widx >= 0 && widx < pop) {
            uint8_t occ = c[0x20u + (uint32_t)widx];
            uint8_t prof = c[0x40u + (uint32_t)widx];
            /* Always prioritize pulling an Elder Statesman (prof==17) from outdoors into the Town Hall! */
            if (prof == 17u) {
                best_slot = i;
                break;
            }
            if (occ != 0 && best_slot < 0) {
                best_slot = i;
            }
            /* NEVER drag the last farmer(s) out of the fields — prevents colony starvation to Pop=1! */
            if (best_slot < 0 && farmer_cnt > min_farmers) best_slot = i;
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

/* Strictly safe surplus-colonist picker for Multi-Colony Expansion:
 * NEVER touches Elder Statesmen (prof==17), Master Carpenters (prof==18), or min_farmers! */
static int find_colony_surplus_pioneer_xy(int col_idx, uint16_t *out_x, uint16_t *out_y) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int i, best_slot = -1, farmer_cnt = 0;
    int pop = (int8_t)c[0x1F];
    int min_farmers = (pop >= 6) ? ((pop + 1) / 2) : ((pop >= 3) ? 2 : 1);
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        if (widx >= 0 && widx < pop && c[0x20u + (uint32_t)widx] == 0) farmer_cnt++;
    }
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)i];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)i];
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (widx >= 0 && widx < pop) {
            uint8_t occ = c[0x20u + (uint32_t)widx];
            uint8_t prof = c[0x40u + (uint32_t)widx];
            if (prof == 17u || prof == 18u) continue;
            if (occ != 0) { best_slot = i; break; }
            if (best_slot < 0 && farmer_cnt > min_farmers) best_slot = i;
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

/* Read-only Strategic Situation Report for LLM-in-the-Loop "Code Mode" checkpoints (N39_SITREP=1). */
static void n39_dump_sitrep(int nation, uint16_t year, uint16_t turn) {
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    uint16_t col_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    uint16_t unit_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint16_t tribe_count = rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
    uint16_t rebel_pct = rd16(g_dos_ds + DS_REBEL_PCT);
    uint16_t fathers = rd16(g_dos_ds + DS_HEAD_BASE + 0x3Eu);
    int32_t gold = rd32s(nat_rec + 0x2Au);
    int tax = (int)(int8_t)nat_rec[1];
    int w = 0, h = 0, i, x, y;
    const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
    uint16_t ld_off = rd16(g_dos_ds + 0x0168u);
    uint16_t ld_seg = rd16(g_dos_ds + 0x016Au);
    const uint8_t *layer_d = NULL;
    uint8_t exp_bit = (uint8_t)(1u << (4 + nation));
    if (ld_seg != 0u && ((uint32_t)ld_seg << 4) + (uint32_t)ld_off + (uint32_t)(w * h) <= 0x100000u) {
        layer_d = g_dos_ram + ((uint32_t)ld_seg << 4) + (uint32_t)ld_off;
    }
    fprintf(stderr, "\n================ SITREP Yr %u (T%u) D%u ================\n",
            (unsigned)year, (unsigned)turn, (unsigned)g_dos_ds[0x53A6u]);
    fprintf(stderr, "Gold=%d Tax=%d%% Reb=%u%% FF=%u Dock=%u ArtBought=%u REF=%d/%d/%d\n",
            (int)gold, tax, (unsigned)rebel_pct, (unsigned)fathers,
            (unsigned)rd16(g_dos_ds + DS_EUROPE_DOCK_CNT), (unsigned)rd16(nat_rec + 0x1Eu),
            (int)rd16s(g_dos_ds + DS_REF_COUNTS + 0u),
            (int)rd16s(g_dos_ds + DS_REF_COUNTS + 2u),
            (int)rd16s(g_dos_ds + DS_REF_COUNTS + 6u));
    fprintf(stderr, "--- COLONIES ---\n");
    if (col_count > 50u) col_count = 50u;
    for (i = 0; i < (int)col_count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        int pop = (int8_t)c[0x1F];
        if (pop <= 0) continue;
        if ((int)c[0x1A] != nation) continue;
        fprintf(stderr, "  Col#%d (%2u,%2u) pop=%2d bld=%2d ham=%3d | food=%3d lum=%3d sug=%3d tob=%3d cot=%3d fur=%3d sil=%3d tools=%3d musk=%3d hors=%3d | fort=0x%02x press=0x%02x\n",
                i, c[0], c[1], pop, (int)(int8_t)c[0x94u], (int)rd16s(c + 0x96u),
                (int)rd16s(c + 0x9Au + 0), (int)rd16s(c + 0x9Au + 10),
                (int)rd16s(c + 0x9Au + 2), (int)rd16s(c + 0x9Au + 4),
                (int)rd16s(c + 0x9Au + 6), (int)rd16s(c + 0x9Au + 8),
                (int)rd16s(c + 0x9Au + 18), (int)rd16s(c + 0x9Au + 20),
                (int)rd16s(c + 0x9Au + 30), (int)rd16s(c + 0x9Au + 16),
                c[0x84u], c[0x86u]);
    }
    fprintf(stderr, "--- UNITS ---\n");
    if (unit_count > 300u) unit_count = 300u;
    for (i = 0; i < (int)unit_count; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) != nation) continue;
        fprintf(stderr, "  U#%3d ut=%2u prof=%2u xy=(%2u,%2u) ord=%u flg=0x%02x cargo=%u\n",
                i, u[2], u[0x17u], u[0], u[1], u[8], u[4], u[0x0Cu]);
    }
    fprintf(stderr, "--- KNOWN RICH / NEARBY VILLAGES ---\n");
    if (tribe_count > 71u) tribe_count = 71u;
    for (i = 0; i < (int)tribe_count; ++i) {
        const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
        int tx = (int)tr[0], ty = (int)tr[1], tnat = (int)tr[2];
        if ((tx == 0 && ty == 0) || tnat < 4 || tnat > 11) continue;
        if (layer_d && w > 0 && h > 0 && (layer_d[ty * w + tx] & exp_bit) == 0u) continue;
        fprintf(stderr, "  V#%2d (%2d,%2d) nat=%d(%s) cap=%d visited=%d\n",
                i, tx, ty, tnat, (tnat == 4 ? "Inca" : (tnat == 5 ? "Aztec" : "Tribe")),
                (tr[3] & 0x04u) ? 1 : 0, (tr[3] & 0x01u) ? 1 : 0);
    }
    if (terr && w > 0 && h > 0) {
        int px = w / 2, py = h / 2;
        n39_find_primary_colony(nation, &px, &py);
        int y0 = py - 12, y1 = py + 12, x0 = px - 22, x1 = px + 22;
        if (y0 < 0) y0 = 0;
        if (y1 >= h) y1 = h - 1;
        if (x0 < 0) x0 = 0;
        if (x1 >= w) x1 = w - 1;
        fprintf(stderr, "--- EXPLORED MAP AROUND (%d,%d) [x=%d..%d, y=%d..%d] ---\n", px, py, x0, x1, y0, y1);
        for (y = y0; y <= y1; ++y) {
            fprintf(stderr, "%2d ", y);
            for (x = x0; x <= x1; ++x) {
                char ch = ' ';
                if (!layer_d || (layer_d[y * w + x] & exp_bit) != 0u) {
                    uint8_t t = terr[y * w + x];
                    if (n39_is_ocean_tile(t)) ch = '.';
                    else if ((t & 0x1Fu) == 0x18u) ch = '^';
                    else if ((t & 0x20u) != 0u) ch = 'n';
                    else if ((t & 0x08u) != 0u) ch = 'T';
                    else if ((t & 0x40u) != 0u) ch = '~';
                    else ch = ',';
                    if (n39_colony_at(x, y, nation) >= 0) ch = 'C';
                    else {
                        int ti;
                        for (ti = 0; ti < (int)tribe_count; ++ti) {
                            const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)ti * TRIBE_STRIDE;
                            if ((int)tr[0] == x && (int)tr[1] == y) {
                                ch = (tr[2] == 4 || tr[2] == 5) ? 'A' : 'v';
                                break;
                            }
                        }
                    }
                }
                fputc(ch, stderr);
            }
            fputc('\n', stderr);
        }
    }
    fprintf(stderr, "=========================================================\n");
    fflush(stderr);
}

/* Count our Dragoons (utype==4) and Elder Statesmen (prof==17 across units + colonies). */
static void n39_count_dragoons_and_statesmen(int nation, int *out_drags, int *out_statesmen) {
    int drags = 0, st = 0, i;
    int ucnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int ccnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    if (ucnt > 300) ucnt = 300;
    if (ccnt > 50) ccnt = 50;
    for (i = 0; i < ucnt; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if ((int)(u[3] & 0x0Fu) != nation) continue;
        if (u[2] == 4u) drags++;
        if (u[0x17u] == 17u) st++;
    }
    for (i = 0; i < ccnt; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        int pop, k;
        if ((int8_t)c[0x1F] <= 0 || (int)c[0x1A] != nation) continue;
        pop = (int8_t)c[0x1F];
        for (k = 0; k < pop && k < 32; ++k) {
            if (c[0x40u + (uint32_t)k] == 17u) st++;
        }
    }
    if (out_drags) *out_drags = drags;
    if (out_statesmen) *out_statesmen = st;
}

/* Exact 1-based row index in Royal University ('3', ovl_04:show_europe_transaction_dialog)
 * for target_prof (17=Elder Statesman, 21=Veteran Soldier), sorted ascending by DS:0x8EA8. */
static int n39_royal_univ_row(int target_prof, int *out_cost) {
    int prices[28], order[28], count = 0, i, j;
    for (i = 0; i < 28; ++i) {
        int cost = (int)rd16s(g_dos_ds + 0x8EA8u + (uint32_t)i * 8u);
        if (cost > 0) {
            prices[count] = cost;
            order[count] = i;
            count++;
        }
    }
    for (i = 0; i < count; ++i) {
        for (j = i + 1; j < count; ++j) {
            if (prices[j] < prices[i]) {
                int tp = prices[i]; prices[i] = prices[j]; prices[j] = tp;
                int to = order[i];  order[i]  = order[j];  order[j]  = to;
            }
        }
    }
    for (i = 0; i < count && i < 20; ++i) {
        if (order[i] == target_prof) {
            if (out_cost) *out_cost = prices[i];
            return i + 1; /* row 0 is "No thanks", so item i is (i+1) Downs + Enter */
        }
    }
    return -1;
}

/* Find the first dock land unit in slots 0..7 in exact ovl_04:find_nth_europe_land_unit order
 * that needs:
 *   action=2: Activate (u[8] == 1, "Wait on Dock" — blocks auto-boarding when ship sails!)
 *   action=1: Mount on 50 Horses (Soldier utype==1 -> Dragoon / Veteran Dragoon!)
 *   action=0: Arm with 50 Muskets (Colonist utype==0, non-Statesman -> Soldier -> Dragoon!) */
static int uauto_native_is_hostile(int nation, int tribe_nation);

static int find_europe_dock_armable(int nation, int want_arm_colonist, int can_pay_equip,
                                    int *out_slot, int *out_action) {
    uint8_t dxy = (uint8_t)(nation - 20);
    int ucnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int head = -1, cur, slot = 0, i, guard = 0;
    if (ucnt > 300) ucnt = 300;
    for (i = 0; i < ucnt; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        if (u[0] == dxy && u[1] == dxy && rd16s(u + 0x18u) < 0) {
            head = i;
            break;
        }
    }
    if (head < 0) return -1;
    cur = head;
    while (cur >= 0 && cur < ucnt && slot < 8 && guard < 64) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)cur * UNIT_STRIDE;
        uint8_t ut = u[2];
        uint8_t prof = u[0x17u];
        uint8_t ord = u[8];
        guard++;
        if (ut < 13u || ut > 18u) {
            /* 1. ALWAYS set "Board Next Ship" (order==0 -> 1 via choice_2, 0 gold!) so unit auto-boards! */
            if (ord == 0u) {
                if (out_slot) *out_slot = slot;
                if (out_action) *out_action = 2;
                return cur;
            }
            /* 2. Mount Soldiers (including Veteran Soldiers!) into Dragoons! */
            if (can_pay_equip && ut == 1u && prof != 27u) {
                if (out_slot) *out_slot = slot;
                if (out_action) *out_action = 1;
                return cur;
            }
            /* 3. Arm non-Statesman, non-Convert Colonists with Muskets (next step mounts them!). */
            if (can_pay_equip && want_arm_colonist && ut == 0u && prof != 17u && prof != 27u) {
                if (out_slot) *out_slot = slot;
                if (out_action) *out_action = 0;
                return cur;
            }
            slot++;
        }
        cur = (int)rd16s(u + 0x1Au);
    }
    return -1;
}

/* Find the best coastal expansion site within radius 10 of (ux, uy) for Colony #2/#3. */
static int find_best_expansion_site(const uint8_t *terr, int w, int h, int ux, int uy,
                                    int nation, int *out_tx, int *out_ty) {
    int dx, dy, best_sc = 15, bx = -1, by = -1;
    for (dy = -10; dy <= 10; ++dy) {
        for (dx = -10; dx <= 10; ++dx) {
            int nx = ux + dx, ny = uy + dy;
            int sc;
            if (nx < 2 || nx >= w - 2 || ny < 2 || ny >= h - 2) continue;
            if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
            if (n39_colony_at(nx, ny, -1) >= 0) continue;
            if (n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
            sc = n39_score_colony_site(terr, w, h, nx, ny, nation);
            /* On D4 Viceroy (plans 1..7), once we have our coastal Capital (ncols>=1),
             * prefer INLAND secondary colonies (0 adjacent ocean tiles) within 3..7 tiles of Capital
             * so the King's Man-o-War cannot snipe them during the War of Independence! */
            if (g_dos_ds[0x53A6u] >= 4u && n39_active_macro_strat() >= 1 && n39_my_colony_count(nation) >= 1) {
                int odx, ody, oc = 0;
                for (ody = -1; ody <= 1; ++ody) {
                    for (odx = -1; odx <= 1; ++odx) {
                        if ((odx || ody) && n39_tile_is_ocean(terr, w, h, nx + odx, ny + ody)) oc++;
                    }
                }
                if (oc == 0) sc += 45;
                else sc -= 30;
            }
            /* Prefer closer high-value sites so colonists don't wander forever */
            sc -= (abs(dx) + abs(dy)) / 2;
            if (sc > best_sc) {
                best_sc = sc;
                bx = nx;
                by = ny;
            }
        }
    }
    if (bx >= 0) {
        if (out_tx) *out_tx = bx;
        if (out_ty) *out_ty = by;
        return 1;
    }
    return 0;
}

/* Find our coastal colony with the most sellable cargo (>= min_stock). */
static int find_richest_coastal_colony(const uint8_t *terr, int w, int h, int nation,
                                       int min_stock, int *out_cx, int *out_cy) {
    int ccnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = -1, best_stock = min_stock - 1;
    if (ccnt > 50) ccnt = 50;
    for (i = 0; i < ccnt; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        int cx, cy, d2x, d2y, coastal = 0, st;
        if ((int8_t)c[0x1F] <= 0 || (int)c[0x1A] != nation) continue;
        cx = (int)c[0x00]; cy = (int)c[0x01];
        for (d2y = -1; d2y <= 1 && !coastal; ++d2y)
            for (d2x = -1; d2x <= 1 && !coastal; ++d2x)
                if (n39_tile_is_ocean(terr, w, h, cx + d2x, cy + d2y)) coastal = 1;
        if (!coastal) continue;
        st = colony_sellable_stock(i);
        if (st > best_stock) {
            best_stock = st;
            best = i;
            if (out_cx) *out_cx = cx;
            if (out_cy) *out_cy = cy;
        }
    }
    return best;
}

static int find_coastal_peaceful_village(const uint8_t *terr, int w, int h, int nation,
                                         int from_x, int from_y, int *out_vx, int *out_vy) {
    int tcount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
    int ti, best_sc = -99999, found = 0;
    if (tcount > 71) tcount = 71;
    for (ti = 0; ti < tcount; ++ti) {
        const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)ti * TRIBE_STRIDE;
        int vx = (int)tr[0], vy = (int)tr[1], dx, dy, coastal = 0;
        if (tr[4] == 0) continue;
        if (uauto_native_is_hostile(nation, (int)tr[2])) continue;
        for (dy = -1; dy <= 1 && !coastal; ++dy) {
            for (dx = -1; dx <= 1 && !coastal; ++dx) {
                if ((dx || dy) && n39_tile_is_ocean(terr, w, h, vx + dx, vy + dy)) coastal = 1;
            }
        }
        if (!coastal) continue;
        {
            /* Worth sailing farther for rich Inca(4)/Aztec(5) cities, tribal capitals, and fresh villages! */
            int d = abs(vx - from_x) + abs(vy - from_y);
            int vw = (int)n39_knob(1, 0.0, 36.0, 16.0);
            int sc = (int)tr[4] * 2 - d;
            if (tr[2] == 4u || tr[2] == 5u) sc += vw;       /* Inca / Aztec high-wealth cities */
            if ((tr[3] & 0x01u) != 0u) sc += vw / 2;        /* Tribal capital */
            if ((tr[3] & 0x80u) == 0u) sc += vw / 3;        /* Unvisited / fresh */
            if (sc > best_sc) {
                best_sc = sc;
                *out_vx = vx;
                *out_vy = vy;
                found = 1;
            }
        }
    }
    return found;
}

/* Find the highest-value sellable commodity (1..13, excluding Lumber=5 & Horses=8) in colony
 * with stock >= min_qty, returning commodity index 1..13 or -1. */
static int find_best_colony_sellable_good(int col_idx, int min_qty) {
    static const int val_weight[16] = {
        0,  /* 0=Food */
        5,  /* 1=Sugar */
        5,  /* 2=Tobacco */
        5,  /* 3=Cotton */
        5,  /* 4=Furs */
        0,  /* 5=Lumber (keep) */
        5,  /* 6=Ore */
        19, /* 7=Silver (jackpot!) */
        0,  /* 8=Horses (keep for breeding!) */
        11, /* 9=Rum */
        11, /* 10=Cigars */
        11, /* 11=Cloth */
        11, /* 12=Coats */
        6,  /* 13=Trade Goods */
        0,  /* 14=Tools */
        0   /* 15=Muskets */
    };
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    uint16_t boycott = rd16(g_dos_ds + DS_NATIONS_BASE + (uint32_t)c[0x1Au] * NATION_STRIDE + 0x20u);
    int g, best_g = -1, best_val = 0;
    for (g = 1; g <= 13; ++g) {
        int qty, v;
        if (val_weight[g] <= 0) continue;
        if ((boycott & (uint16_t)(1u << g)) != 0u) continue; /* Skip boycotted goods! */
        qty = (int)rd16s(c + 0x9Au + (uint32_t)g * 2u);
        if (qty < min_qty) continue;
        if (qty > 100) qty = 100;
        v = qty * val_weight[g];
        if (v > best_val) { best_val = v; best_g = g; }
    }
    return best_g;
}

/* Find an unoccupied outdoor tile in the 3x3 ring around colony (for anti-starvation rescue). */
static int find_colony_empty_outdoor_xy(int col_idx, uint16_t *out_x, uint16_t *out_y) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int i;
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)i];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)i];
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (widx < 0) {
            *out_x = (uint16_t)(260 + dx * 24);
            *out_y = (uint16_t)(68 + dy * 24);
            return 1;
        }
    }
    return 0;
}

/* Find ANY outdoor worker in colony (even last farmer) — used only for outpost dismantle! */
static int find_colony_any_worker_xy(int col_idx, uint16_t *out_x, uint16_t *out_y) {
    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)col_idx * COLONY_STRIDE;
    int pop = (int8_t)c[0x1F], i;
    if (find_colony_indoor_worker_xy(col_idx, -1, out_x, out_y)) return 1;
    for (i = 0; i < 8; ++i) {
        int8_t widx = (int8_t)c[0x70u + (uint32_t)i];
        int dx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)i];
        int dy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)i];
        if (dx < -1 || dx > 1 || dy < -1 || dy > 1) continue;
        if (widx >= 0 && widx < pop) {
            *out_x = (uint16_t)(260 + dx * 24);
            *out_y = (uint16_t)(68 + dy * 24);
            return 1;
        }
    }
    return 0;
}

int native39_autoplay_decide_event(
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    const char *caller_sym = "";
    int in_purchase = 0, in_recruit = 0, in_col_buy = 0, in_father = 0, in_tax = 0;
    Native39Screen scr = detect_screen(&caller_sym, &in_purchase, &in_recruit, &in_col_buy, &in_father, &in_tax);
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
    int nation = n39_human_nation();
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    int32_t gold = rd32s(nat_rec + 0x2Au);
    uint16_t art_bought = rd16(nat_rec + 0x1Eu);
    uint8_t fathers = nat_rec[0x14u];
    int cx = -1, cy = -1;
    int prim_col = n39_find_primary_colony(nation, &cx, &cy);
    int art_cnt = 0, at_col_mil = 0;
    int mil_cnt = n39_count_my_military(nation, &art_cnt, &at_col_mil, cx, cy);
    int drag_cnt = 0, statesmen_cnt = 0;
    int tot_pop_now = 0;
    n39_count_dragoons_and_statesmen(nation, &drag_cnt, &statesmen_cnt);
    {
        int ci_p, ccnt_p = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
        if (ccnt_p > 50) ccnt_p = 50;
        for (ci_p = 0; ci_p < ccnt_p; ++ci_p) {
            const uint8_t *cp = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci_p * COLONY_STRIDE;
            if ((int8_t)cp[0x1F] > 0 && (int)cp[0x1A] == nation) tot_pop_now += (int8_t)cp[0x1F];
        }
    }
    int mcts_on = native39_mcts_is_enabled();
    int in_child = dos_hal_is_rollout_child();

    *out_kind = 0;
    *out_key = 0;
    *out_x1 = *out_y1 = *out_x2 = *out_y2 = 0;
    s_total_decisions++;

    if (!in_child && indep_win != 0 && !s_victory_logged) {
        int tot_pop = 0, ci, ccnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
        if (ccnt > 50) ccnt = 50;
        for (ci = 0; ci < ccnt; ++ci) {
            const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
            if ((int8_t)cc[0x1F] > 0 && (int)cc[0x1A] == nation) tot_pop += (int8_t)cc[0x1F];
        }
        s_victory_logged = 1;
        fprintf(stderr, "[native39-ai] *** INDEPENDENCE VICTORY ACHIEVED in Year %u (turn %u, colonies=%d, pop=%d, fathers=%u, decisions=%d)! ***\n",
                (unsigned)year, (unsigned)turn, n39_my_colony_count(nation), tot_pop,
                (unsigned)fathers, s_total_decisions);
    }

    if (!in_child && year > 0) {
        n39_telemetry_maybe_log(nation, turn, year);
        if (n39_max_turns() > 0 && (int)turn >= n39_max_turns() && !indep_win) {
            if (getenv("N39_SITREP")) n39_dump_sitrep(nation, year, turn);
            exit(0);
        }
    }

    if (!in_child && year > 0 && (int)turn != s_last_turn_logged && (turn % 10u == 0u || turn <= 3u || indep_war)) {
        int tot_pop = 0, ci, ccnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
        int ref_reg = rd16s(g_dos_ds + DS_REF_COUNTS + 0u);
        int ref_cav = rd16s(g_dos_ds + DS_REF_COUNTS + 2u);
        int ref_art = rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
        if (ccnt > 50) ccnt = 50;
        for (ci = 0; ci < ccnt; ++ci) {
            const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
            if ((int8_t)cc[0x1F] > 0 && (int)cc[0x1A] == nation) tot_pop += (int8_t)cc[0x1F];
        }
        if (turn % 10u == 0u || turn <= 3u || (indep_war && turn % 2u == 0u)) {
            int ref_map_land = 0, k_cols = 0, ui_l;
            if (indep_war && king_nation >= 0) {
                int w_l = 0, h_l = 0;
                const uint8_t *terr_l = n39_get_terrain_ptr(&w_l, &h_l);
                for (ci = 0; ci < ccnt; ++ci) {
                    const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
                    if ((int8_t)cc[0x1F] > 0 && (int)cc[0x1A] == (int)king_nation) k_cols++;
                }
                for (ui_l = 0; ui_l < (int)unit_count && ui_l < 300; ++ui_l) {
                    const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_l * UNIT_STRIDE;
                    if ((int)(eu[3] & 0x0Fu) == (int)king_nation && (eu[2] == 6 || eu[2] == 8 || eu[2] == 11)) {
                        if (!terr_l || !n39_tile_is_ocean(terr_l, w_l, h_l, (int)eu[0], (int)eu[1]))
                            ref_map_land++;
                    }
                }
            }
            {
                const uint8_t *nat_p = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
                uint16_t bells_tot = rd16(nat_p + 0x0Cu);
                uint16_t bells_lt = rd16(nat_p + 0x0Eu);
                unsigned diff_u = (unsigned)g_dos_ds[0x53A6u];
                unsigned bells_req = indep_war ? (diff_u * 1500u + 2000u) : 0u;
                int interv = ((g_dos_ds[0x5382u] & 0x02u) != 0u) ? 1 : 0;
                int bld_now = -1;
                (void)indep_ally;
                char bstr[8];
                int bi = 0;
                if (prim_col >= 0) {
                    const uint8_t *pc_l = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                    bld_now = (int)(int8_t)pc_l[0x94u];
                    if (pc_l[0x84u] & 0x04u) bstr[bi++] = 'X';
                    else if (pc_l[0x84u] & 0x02u) bstr[bi++] = 'F';
                    else if (pc_l[0x84u] & 0x01u) bstr[bi++] = 'S';
                    if (pc_l[0x88u] & 0x10u) bstr[bi++] = 'L';
                    if (pc_l[0x86u] & 0x08u) bstr[bi++] = 'P';
                    if (pc_l[0x86u] & 0x10u) bstr[bi++] = 'N';
                    if (pc_l[0x86u] & 0x04u) bstr[bi++] = 'C';
                }
                if (bi == 0) bstr[bi++] = '-';
                bstr[bi] = '\0';
                fprintf(stderr, "[native39-ai] Yr %u (T%u) D%u | Col=%d(pop=%d,B=%s:%d) Mil=%d(art=%d,drg=%d,st=%d) Shp=%d(dk=%d) Gold=%d Reb=%u%% FF=%u Bells=%u/%u(+%u) War=%d(K=%d,RMap=%d,KCol=%d) Int=%d REF=%d/%d/%d Dec=%d\n",
                        (unsigned)year, (unsigned)turn, diff_u, n39_my_colony_count(nation), tot_pop, bstr, bld_now,
                        mil_cnt, art_cnt, drag_cnt, statesmen_cnt, n39_count_my_ships(nation), count_europe_dock_units(nation), (int)gold, (unsigned)rebel_pct, (unsigned)fathers,
                        (unsigned)bells_tot, bells_req, (unsigned)bells_lt,
                        indep_war, (int)king_nation, ref_map_land, k_cols, interv, ref_reg, ref_cav, ref_art, s_total_decisions);
            }
            if (getenv("N39_DEBUG_WAR") && indep_war && turn == 590u) {
                int ui_d;
                fprintf(stderr, "  [WAR-DBG] prim_col=(%d,%d)\n", cx, cy);
                for (ui_d = 0; ui_d < (int)unit_count && ui_d < 300; ++ui_d) {
                    const uint8_t *du = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_d * UNIT_STRIDE;
                    int own_d = (int)(du[3] & 0x0Fu);
                    if (own_d == nation || (king_nation >= 0 && own_d == (int)king_nation)) {
                        fprintf(stderr, "  [WAR-U] #%d own=%d ut=%u xy=(%u,%u) ord=%u flg=0x%02x\n",
                                ui_d, own_d, du[2], du[0], du[1], du[8], du[4]);
                    }
                }
            }
        }
        s_last_turn_logged = (int)turn;
    }

    /* 0. MCTS rollout horizon / terminal check (and strategic branch hook on SCR_MAP / SCR_EUROPE) */
    if (mcts_on && scr != SCR_PRE_GAME) {
        int handled = native39_mcts_on_decision(
            scr, nation, year, turn, active_u, active_nat, unit_count,
            rebel_pct, king_nation, indep_war, indep_win,
            gold, art_bought, prim_col, cx, cy, mil_cnt, art_cnt, at_col_mil,
            out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
        if (handled) return 1;
    }

    /* 1. Pre-game menus (target difficulty 0..4, England, default name, intro) */
    if (scr == SCR_PRE_GAME) {
        s_landfall_step = 0;
        s_pending_colony_name = 0;
        s_decl_step = 0;
        /* DS:0x53A6 = difficulty (0=Discoverer .. 4=Viceroy); Space advances (diff+1)%5 */
        if (s_target_difficulty > 0 && caller_sym && strcmp(caller_sym, "ov25_choose_difficulty") == 0) {
            if ((int)g_dos_ds[0x53A6u] != s_target_difficulty) {
                *out_key = K_SPACE;
                return 1;
            }
        }
        *out_key = K_ENTER;
        return 1;
    }

    /* 2. Colony Screen (ovl_02): assign Town Hall + Carpenter, load cargo, rush-buy, exit */
    if (scr == SCR_COLONY) {
        int cur_col = prim_col;
        int16_t open_cid = rd16s(g_dos_ds + DS_CURRENT_COLONY_ID);
        int col_cnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
        if (open_cid >= 0 && open_cid < col_cnt && open_cid < 50) {
            const uint8_t *oc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)open_cid * COLONY_STRIDE;
            if ((int8_t)oc[0x1F] > 0 && (int)oc[0x1A] == nation) cur_col = open_cid;
        }
        s_pending_colony_name = 0;
        s_europe_steps = 0;
        s_colony_steps++;
        if (cur_col >= 0 && s_colony_steps <= 10) {
            const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)cur_col * COLONY_STRIDE;
            int pop = (int8_t)c[0x1F];
            int th_workers = 0, carp_workers = 0, i;
            for (i = 0; i < pop && i < 32; ++i) {
                if (c[0x20u + (uint32_t)i] == 17u) th_workers++;
                else if (c[0x20u + (uint32_t)i] == 13u) carp_workers++;
            }
            const Native39Weights *W = n39_weights();
            int focus = n39_policy_pick_colonist_focus(nation); /* -1=default, 0=Bells, 1=Hammers, 2=Growth */
            int rush_pol = n39_policy_pick_rush_buy(nation);    /* -1=default, 0=HoldGold, 1=RushDefense, 2=RushEcon */
            int lumber_stock = rd16s(c + 0x9Au + 5u * 2u);
            int target_th, target_carp;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
            /* UI-legal Auto Trade Routes integration: only wire routes once we have >=2 colonies
             * AND at least 1 idle Wagon Train (or >=2 ships so we never hijack our only Caravel
             * away from ferrying Europe dock colonists in early game!). */
            if (s_colony_steps == 1 && (c[0x8Fu] & 0x30u) == 0u) {
                int own_c = 0, ci2, ui_t, idle_wagons = 0, own_ships = 0;
                for (ci2 = 0; ci2 < col_cnt && ci2 < 50; ++ci2) {
                    const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci2 * COLONY_STRIDE;
                    if ((int8_t)cc[0x1F] > 0 && (int)cc[0x1A] == nation) own_c++;
                }
                for (ui_t = 0; ui_t < (int)unit_count && ui_t < 300; ++ui_t) {
                    const uint8_t *uu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_t * UNIT_STRIDE;
                    if ((int)(uu[3] & 0x0Fu) != nation) continue;
                    if (uu[2] == 12u && uu[8] == 0u) idle_wagons++;
                    if (uu[2] >= 13u && uu[2] <= 15u) own_ships++;
                }
                if (own_c >= 2 && (idle_wagons > 0 || own_ships >= 2)) {
                    *out_kind = 1;
                    *out_x1 = 295;
                    *out_y1 = 4;
                    return 1;
                }
            }
#endif
            /* Wartime Wake-Up: during War of Independence, IMMEDIATELY wake any fortified Dragoons
             * (ut=4/7) so they never sleep through REF landings! Once ref_res<=0, wake excess fortified
             * units beyond core defenders so they sweep the map and win the War! */
            if (indep_war && s_colony_steps <= 4) {
                int ref_res_w = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                int interv_w = ((g_dos_ds[0x5382u] & 0x02u) != 0u) ? 1 : 0;
                int fort_mil = 0, fort_cav_slot = -1, fort_mil_slot = -1, ref_m_w = 0, ui_w, slot_w = 0;
                for (ui_w = 0; ui_w < (int)unit_count && ui_w < 300; ++ui_w) {
                    const uint8_t *fu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_w * UNIT_STRIDE;
                    int uo_w = (int)(fu[3] & 0x0Fu);
                    if (uo_w == nation && (int)fu[0] == (int)c[0] && (int)fu[1] == (int)c[1] &&
                        !n39_is_ship_type(fu[2])) {
                        if (n39_is_military_type(fu[2]) && fu[8] == 6u) {
                            fort_mil++;
                            if ((fu[2] == 4u || fu[2] == 7u) && fort_cav_slot < 0 && slot_w < 7)
                                fort_cav_slot = slot_w;
                            if (fu[2] != 11u && fort_mil_slot < 0 && slot_w < 7)
                                fort_mil_slot = slot_w;
                        }
                        slot_w++;
                    } else if (king_nation >= 0 && uo_w == (int)king_nation &&
                               (fu[2] == 6u || fu[2] == 8u || fu[2] == 11u)) {
                        ref_m_w++;
                    }
                }
                if (fort_cav_slot >= 0 && s_colony_steps <= 2) {
                    return emit_click(out_kind, out_x1, out_y1, (uint16_t)(12 + fort_cav_slot * 16), 146);
                }
                if (ref_res_w <= 0 && fort_mil_slot >= 0 && s_colony_steps <= 2) {
                    int wk_th = (cur_col == prim_col)
                        ? ((ref_m_w <= 35) ? 2 : (int)(n39_knob(11, 3.0, 12.0, 6.0) + 0.5))
                        : 1;
                    if (fort_mil > wk_th && (interv_w || ref_m_w <= mil_cnt + 12 || at_col_mil >= 8 || ref_m_w <= 35 || cur_col != prim_col)) {
                        return emit_click(out_kind, out_x1, out_y1, (uint16_t)(12 + fort_mil_slot * 16), 146);
                    }
                }
            }
            /* Gene 0: Pre-Independence Dismantle of Stockade-free secondary resource outposts!
             * Only dismantle right before declaring Independence (Rebel>=50% && (Yr>=1700 || Mil>=14)),
             * NEVER in 1580 while Colony #2/#3 is still growing and building its Stockade! */
            if (!indep_war && cur_col != prim_col && (c[0x84u] & 0x07u) == 0u &&
                n39_policy_gene(nation, 0) &&
                !(g_dos_ds[0x53A6u] >= 4u && n39_active_macro_strat() >= 1) &&
                rebel_pct >= 50u && (year >= 1700u || mil_cnt >= 14) && pop > 0 && s_colony_steps <= 6) {
                uint16_t dx_w = 0, dy_w = 0;
                if (find_colony_any_worker_xy(cur_col, &dx_w, &dy_w)) {
                    if (pop == 1) s_pending_col_abandon = 1;
                    /* Units-outside-colony panel is hit_region 0: x=0..119, y=130..177! */
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, dx_w, dy_w, 60, 154);
                }
            }
            /* Safe, Defense-Gated Multi-Colony Surplus Dispatcher (supports up to 10 colonies!):
             * Once Colony #1 has Pop>=5 (or >=6 for Col #4+) and is defended (Stockade/Fort or Art>=1),
             * dispatch 1 non-Statesman/non-Carpenter outdoor worker to found a new colony! */
            {
                static int s_last_dispatch_turn = -99;
                int ncols_c = n39_my_colony_count(nation);
                int ms_disp = n39_active_macro_strat();
                int req_pop_disp = (ms_disp == 5 || ms_disp == 6)
                    ? ((ncols_c < 2) ? 5 : ((ncols_c < 3) ? 7 : 9))
                    : ((ncols_c < 4) ? 5 : 6);
                int max_cols_disp = (ms_disp == 5 || ms_disp == 6) ? 5 : 10;
                if (!indep_war && cur_col == prim_col && ncols_c < max_cols_disp && year <= 1700u &&
                    pop >= req_pop_disp &&
                    ((c[0x84u] & 0x07u) != 0u || art_cnt >= 1) &&
                    (int)turn >= s_last_dispatch_turn + 12 &&
                    (rebel_pct < (uint16_t)n39_knob(9, 20.0, 75.0, 60.0) || (g_dos_ds[0x53A6u] >= 4u && ncols_c < 3)) &&
                    (n39_policy_should_expand(nation) || (g_dos_ds[0x53A6u] >= 4u && ms_disp >= 1 && ncols_c < 3)) && s_colony_steps <= 4) {
                    uint16_t px_w = 0, py_w = 0;
                    if (find_colony_surplus_pioneer_xy(cur_col, &px_w, &py_w)) {
                        s_last_dispatch_turn = (int)turn;
                        return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, px_w, py_w, 60, 154);
                    }
                }
            }
            if (indep_war || ((year >= 1640u && rebel_pct < 55u) && cur_col == prim_col)) {
                /* Late pre-war / War of Independence: maximize Town Hall statesmen across ALL colonies
                 * during War to reach 8,000 Bells -> Foreign Intervention! Keep pop==1 colonies fed! */
                target_th = (pop >= 5) ? 3 : ((pop >= 3) ? 2 : ((pop == 2 || rd16s(c + 0x9Au) >= 20) ? 1 : 0));
                target_carp = (pop >= 4 && lumber_stock >= 6) ? 1 : 0;
            } else if (focus == 0) {
                /* Bells focus: stack Town Hall statesmen aggressively for fast 50% Rebel Sentiment! */
                target_th = (pop >= 4) ? 3 : ((pop >= 3) ? 2 : 1);
                target_carp = (pop >= 3 && lumber_stock >= 4) ? 1 : 0;
            } else if (focus == 1) {
                /* Hammers focus: keep 1 statesman for Founding Fathers + 1-2 carpenters for Fort/Artillery */
                target_th = (fathers < 6 || pop >= 5) ? 1 : 0;
                target_carp = (pop >= 6 && lumber_stock >= 16) ? 2 : ((pop >= 3 && lumber_stock >= 4) ? 1 : 0);
            } else if (focus == 2) {
                /* Growth/Economy boom: 1 statesman for early Founding Fathers, 1-2 carpenters to build Lumber Mill/Custom House! */
                target_th = (fathers < 5 && pop >= 2) ? 1 : 0;
                target_carp = (pop >= 6 && lumber_stock >= 16) ? 2 : ((pop >= 3 && lumber_stock >= 4) ? 1 : 0);
            } else {
                target_th = ((double)pop >= W->th_pop3_thresh) ? 3 : (((double)pop >= W->th_pop2_thresh) ? 2 : 1);
                target_carp = (pop >= 6 && lumber_stock >= 16) ? 2 : ((pop >= 3 && lumber_stock >= 4) ? 1 : 0);
            }
            int outdoor_cnt = pop - th_workers - carp_workers;
            int food_stock = (int)rd16s(c + 0x9Au); /* Commodity 0 = Food */
            /* Emergency Anti-Starvation Rescue: if food_stock < 16 and we have non-TH indoor workers
             * (NEVER drag the last Town Hall statesman out!), pull an indoor worker back outdoors! */
            if (food_stock < 16 && pop >= 3 && carp_workers > 0 && s_colony_steps <= 3) {
                uint16_t ix = 0, iy = 0, ox = 0, oy = 0;
                if (find_colony_indoor_worker_xy(cur_col, 17, &ix, &iy) &&
                    find_colony_empty_outdoor_xy(cur_col, &ox, &oy)) {
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, ix, iy, ox, oy);
                }
            }
            /* Grandmaster In-Colony Dragoon Re-Arming: if warehouse has >=50 Horses (good 8, x=161)
             * and a dismounted Soldier (ut=3 or 9) is outside the colony, drag Horses onto that unit
             * in hit_region 0 (12+slot*16, 146) to IMMEDIATELY remount it into a 4-MP Dragoon!
             * Also arm unarmed non-Statesman Colonists (ut=0) with >=50 Muskets (good 15, x=294) during War! */
            if (s_colony_steps <= 6) {
                int hors_have = rd16s(c + 0x9Au + 8u * 2u);
                int musk_have = rd16s(c + 0x9Au + 15u * 2u);
                if (hors_have >= 50 || (indep_war && musk_have >= 50)) {
                    int slot_o = 0, ui_o;
                    for (ui_o = 0; ui_o < (int)unit_count && ui_o < 300 && slot_o < 7; ++ui_o) {
                        const uint8_t *ou = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_o * UNIT_STRIDE;
                        if ((int)(ou[3] & 0x0Fu) != nation || (int)ou[0] != (int)c[0] || (int)ou[1] != (int)c[1]) continue;
                        if (n39_is_ship_type(ou[2])) continue;
                        if (hors_have >= 50 && (ou[2] == 1u || ou[2] == 9u)) {
                            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2,
                                             161, 189, (uint16_t)(12 + slot_o * 16), 146);
                        }
                        if (indep_war && musk_have >= 50 && ou[2] == 0u && ou[0x17u] != 17u) {
                            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2,
                                             294, 189, (uint16_t)(12 + slot_o * 16), 146);
                        }
                        slot_o++;
                    }
                }
            }
            /* Lumberjack Assigner: if colony has <16 lumber and 0 lumberjacks (occ==5),
             * left-click an outdoor worker on a Forest tile (ovl02_call_assign_worker_to_colony_tile
             * directly cycles their job on that tile: Food -> Crop -> Furs -> Lumberjack!) */
            if (!indep_war && pop >= 3 && lumber_stock < 16 && s_colony_steps <= 6) {
                int lum_w = 0, farm_w = 0, wi_l;
                int min_f_l = (food_stock >= 20) ? 1 : ((pop >= 6) ? 2 : 1);
                int w_l = 0, h_l = 0;
                const uint8_t *terr_l = n39_get_terrain_ptr(&w_l, &h_l);
                for (wi_l = 0; wi_l < 8; ++wi_l) {
                    int8_t widx = (int8_t)c[0x70u + (uint32_t)wi_l];
                    if (widx >= 0 && widx < pop) {
                        uint8_t occ = c[0x20u + (uint32_t)widx];
                        if (occ == 5u) lum_w++;
                        if (occ == 0u) farm_w++;
                    }
                }
                if (lum_w == 0 && terr_l && w_l > 0 && h_l > 0) {
                    int best_s = -1, best_occ = -1;
                    for (wi_l = 0; wi_l < 8; ++wi_l) {
                        int8_t widx = (int8_t)c[0x70u + (uint32_t)wi_l];
                        int dxl = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)wi_l];
                        int dyl = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)wi_l];
                        int nx = (int)c[0] + dxl, ny = (int)c[1] + dyl;
                        if (dxl < -1 || dxl > 1 || dyl < -1 || dyl > 1) continue;
                        if (nx < 0 || nx >= w_l || ny < 0 || ny >= h_l) continue;
                        if ((terr_l[ny * w_l + nx] & 0x08u) == 0u) continue; /* must be Forest */
                        if (widx >= 0 && widx < pop) {
                            uint8_t occ = c[0x20u + (uint32_t)widx];
                            if (occ == 4u) {
                                best_s = wi_l;
                                best_occ = 4;
                                break;
                            }
                            if (best_s < 0 && occ != 5u && (occ != 0u || farm_w > min_f_l)) {
                                best_s = wi_l;
                                best_occ = (int)occ;
                            }
                        }
                    }
                    if (best_s >= 0) {
                        int dxl = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)best_s];
                        int dyl = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)best_s];
                        /* Single left-click on an occupied outdoor tile cycles the worker's occupation! */
                        return emit_click(out_kind, out_x1, out_y1,
                                          (uint16_t)(260 + dxl * 24), (uint16_t)(68 + dyl * 24));
                    }
                }
            }
            /* Always allow at least 1 Town Hall worker (center tile feeds 1-2 colonists free!),
             * and allow additional indoor workers whenever food_stock >= 20 and >= half stay outdoors. */
            int food_safe_indoor = (pop <= 2) || (food_stock >= 20 && outdoor_cnt >= (pop + 1) / 2);
            uint16_t wx = 0, wy = 0, bx = 0, by = 0;
            if (th_workers < target_th && find_colony_building_by_occ(17, &bx, &by)) {
                /* First try dragging an idle indoor worker (steps 1..2), then outdoor worker */
                if (s_colony_steps <= 2 && find_colony_indoor_worker_xy(cur_col, 17, &wx, &wy)) {
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
                }
                if ((th_workers == 0 || food_safe_indoor) && outdoor_cnt >= 2 && find_colony_outdoor_worker_xy(cur_col, &wx, &wy)) {
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
                }
            }
            if (food_safe_indoor && carp_workers < target_carp && find_colony_outdoor_worker_xy(cur_col, &wx, &wy) &&
                find_colony_building_by_occ(13, &bx, &by)) {
                return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
            }
            /* Grandmaster Indoor Manufacturing Boom (Rum/Cigars/Cloth/Coats = 4x value/hold + Blacksmith Tools!):
             * Whenever food is safe, pop >= 4, and warehouse has >=20 of a raw commodity (Sugar/Tobacco/Cotton/Furs/Ore),
             * staff 1 indoor artisan in the matching level-1 house (already built for FREE in every colony!). */
            if (!indep_war && food_safe_indoor && pop >= 5 && outdoor_cnt >= 4 && s_colony_steps <= 5 &&
                n39_policy_gene(nation, 1)) {
                static const int raw_g[5]   = {1,  2,  3,  4,  6};  /* Sugar, Tobacco, Cotton, Furs, Ore */
                static const int mfg_occ[5] = {9, 10, 11, 12, 14};  /* Distiller, Tobacconist, Weaver, FurTrader, Blacksmith */
                int mi, best_occ = -1, best_stk = 19;
                for (mi = 0; mi < 5; ++mi) {
                    int stk = (int)rd16s(c + 0x9Au + (uint32_t)raw_g[mi] * 2u);
                    if (stk > best_stk) {
                        int have_w = 0;
                        for (i = 0; i < pop && i < 32; ++i) {
                            if ((int)c[0x20u + (uint32_t)i] == mfg_occ[mi]) have_w++;
                        }
                        if (have_w == 0 || (have_w == 1 && stk >= 65 && pop >= 8 && outdoor_cnt >= 4)) {
                            best_stk = stk;
                            best_occ = mfg_occ[mi];
                        }
                    }
                }
                if (best_occ >= 0 && find_colony_outdoor_worker_xy(cur_col, &wx, &wy) &&
                    find_colony_building_by_occ(best_occ, &bx, &by)) {
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, wx, wy, bx, by);
                }
            }
            /* Unload imported Tools (14), Horses (8), Muskets (15), or any stuck Boycotted good
             * from ship into Capital warehouse BEFORE loading trade cargo! */
            if (cur_col == prim_col && s_colony_loaded_ship == 0) {
                uint16_t boycott_c = rd16(nat_rec + 0x20u);
                for (i = 0; i < (int)unit_count && i < 300; ++i) {
                    const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                    if ((int)(su[3] & 0x0Fu) == nation && n39_is_ship_type(su[2]) &&
                        (int)su[0] == (int)c[0] && (int)su[1] == (int)c[1] && su[0x0C] > 0) {
                        int h, has_tools = 0;
                        for (h = 0; h < (int)su[0x0C] && h < 6; ++h) {
                            uint8_t nib = (h & 1) ? ((su[0x0Du + (uint32_t)(h >> 1)] >> 4) & 0x0Fu)
                                                  : (su[0x0Du + (uint32_t)(h >> 1)] & 0x0Fu);
                            if (nib == 14u || nib == 8u || nib == 15u || (boycott_c & (uint16_t)(1u << nib)) != 0u) {
                                has_tools = 1;
                                break;
                            }
                        }
                        if (has_tools) {
                            *out_key = (uint16_t)'u'; /* ovl_02:7386 ship_action_u: unload all ship cargo to warehouse */
                            return 1;
                        }
                    }
                }
            }
            /* Ocean Fisherman Food Shield: if Docks (bid 6) are built and we are at War (or Food < 30),
             * ensure at least 1 worker is fishing on an Ocean tile (unblockable by REF land units!)
             * so our Capital never starves to Pop=1 and keeps cranking Liberty Bells for Foreign Intervention! */
            if (cur_col == prim_col && (c[0x84u] & (1u << 6)) != 0u && pop >= 2 &&
                (indep_war || rd16s(c + 0x9Au) < 30) && s_colony_steps <= 6) {
                int w_f = 0, h_f = 0;
                const uint8_t *terr_f = n39_get_terrain_ptr(&w_f, &h_f);
                if (terr_f) {
                    int has_fisher = 0, free_ocean_slot = -1, land_worker_slot = -1, fi;
                    for (fi = 0; fi < 8; ++fi) {
                        int fdx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)fi];
                        int fdy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)fi];
                        int fx = (int)c[0] + fdx, fy = (int)c[1] + fdy;
                        int8_t widx = (int8_t)c[0x70u + (uint32_t)fi];
                        if (n39_tile_is_ocean(terr_f, w_f, h_f, fx, fy)) {
                            if (widx >= 0 && widx < pop) has_fisher = 1;
                            else if (free_ocean_slot < 0) free_ocean_slot = fi;
                        } else if (widx >= 0 && widx < pop && land_worker_slot < 0) {
                            land_worker_slot = fi;
                        }
                    }
                    if (!has_fisher && free_ocean_slot >= 0) {
                        int odx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)free_ocean_slot];
                        int ody = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)free_ocean_slot];
                        uint16_t ox = (uint16_t)(260 + odx * 24), oy = (uint16_t)(68 + ody * 24);
                        uint16_t sx = 0, sy = 0;
                        if (land_worker_slot >= 0) {
                            int ldx = (int)(int8_t)g_dos_ds[DS_COLONY_DX + (uint32_t)land_worker_slot];
                            int ldy = (int)(int8_t)g_dos_ds[DS_COLONY_DY + (uint32_t)land_worker_slot];
                            sx = (uint16_t)(260 + ldx * 24);
                            sy = (uint16_t)(68 + ldy * 24);
                        } else {
                            (void)find_colony_indoor_worker_xy(cur_col, 17, &sx, &sy);
                        }
                        if (sx > 0 && sy > 0) {
                            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, sx, sy, ox, oy);
                        }
                    }
                }
            }
            /* Smart Multi-Hold Value-Sorted Cargo Loading: drag the highest-value sellable
             * commodity from warehouse strip (g*19+9, 189) onto ship cargo box (160, 172)
             * until every free hold on our ship is filled with Silver/Rum/Cigars/Cash Crops! */
            if (s_colony_loaded_ship < 6) {
                int ship_free = 0;
                for (i = 0; i < (int)unit_count && i < 300; ++i) {
                    const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                    if ((int)(su[3] & 0x0Fu) == nation && n39_is_ship_type(su[2]) &&
                        (int)su[0] == (int)c[0] && (int)su[1] == (int)c[1]) {
                        int f = n39_ship_hold_capacity(su[2]) - (int)su[0x0C];
                        if (f > ship_free) ship_free = f;
                    }
                }
                if (ship_free > 0) {
                    int best_g = find_best_colony_sellable_good(cur_col, 25);
                    if (best_g >= 1) {
                        s_colony_loaded_ship++;
                        return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2,
                                         (uint16_t)(best_g * 19 + 9), 189, 160, 172);
                    }
                }
            }
            /* Grandmaster Multi-Colony Build Order (100% read-only lookup via find_nth_active_colony):
             *   1. Stockade(0) / Fort(1) (at Pop>=3) & Fortress(2) (at Pop>=8)
             *   2. Lumber Mill(36) (2x hammers!)
             *   3. Printing Press(19) (+50% bells!) -> Newspaper(20) (2x bells -> Foreign Intervention!)
             *   4. Custom House(18) (auto-exports all surplus goods every turn!)
             * Every colony builds real defenses & industry (no 1-colony cheese!). */
            if (!s_colony_changed_bld && s_colony_steps <= 8) {
                extern int16_t find_nth_active_colony(int16_t rank);
                /* Opening Build Order (controlled by NN rush_pol before Year 1570):
                 *   RushEcon (2): Lumber Mill(36) -> Printing Press(19) -> Stockade(0) -> Fort(1)...
                 *   Defense (0/1): Stockade(0) -> Fort(1) -> Printing Press(19) -> Newspaper(20)... */
                static const int bld_prio_econ[11] = {36, 19, 0, 18, 1, 20, 6, 15, 2, 3, 42};
                static const int bld_prio_def[11]  = {0, 36, 18, 1, 19, 20, 6, 15, 2, 3, 42};
                static const int bld_prio_hi[11]   = {0, 36, 18, 1, 19, 20, 15, 2, 3, 6, 42};
                /* Grandmaster (ms==5/6): build Stockade->Fort->Press->Newspaper->Docks->Fortress->CustomHouse! */
                static const int bld_prio_gm[11]   = {0, 1, 19, 20, 6, 2, 18, 36, 15, 3, 42};
                int diff_b = (int)g_dos_ds[0x53A6u];
                int docks_early = (n39_knob(5, 0.0, 1.0, (diff_b >= 3) ? 0.0 : 1.0) >= 0.5) ? 1 : 0;
                const int *bld_prio = (n39_active_macro_strat() == 5 || n39_active_macro_strat() == 6) ? bld_prio_gm
                                    : ((year < 1570u && rush_pol == 2) ? bld_prio_econ
                                    : (docks_early ? bld_prio_def : bld_prio_hi));
                int8_t bld_cur = (int8_t)c[0x94u];
                int total_items = 0, per_page, pi, r, want_row = -1, want_id = -1, cur_row = -1;
                for (r = 0; r < 40; ++r) {
                    if (find_nth_active_colony((int16_t)r) < -1) break;
                    total_items++;
                }
                per_page = (total_items > 22) ? 16 : total_items;
                for (r = 0; r < per_page; ++r) {
                    int16_t rid = find_nth_active_colony((int16_t)r);
                    if ((int)rid == (int)bld_cur && cur_row < 0) cur_row = r;
                }
                for (pi = 0; pi < 11 && want_row < 0; ++pi) {
                    int bid = bld_prio[pi];
                    /* 1994 check_unit_buildable:821 keeps building_in_production visible even after completion! */
                    if (bid < 42 && (c[0x84u + (uint32_t)(bid >> 3)] & (1u << (bid & 7))) != 0u) continue;
                    for (r = 0; r < per_page; ++r) {
                        int16_t rid = find_nth_active_colony((int16_t)r);
                        if ((int)rid == bid) { want_row = r; want_id = bid; break; }
                    }
                }
                if (want_row >= 0 && (int)bld_cur != want_id) {
                    /* ovl_02:6582 selects "More..." (row per_page) when has_current == 0 and total_items > 22! */
                    int start_row = (cur_row >= 0) ? cur_row : ((total_items > 22) ? per_page : 0);
                    s_colony_changed_bld = 1;
                    if (want_row >= start_row) {
                        s_pending_col_build_ups = 0;
                        s_pending_col_build_downs = (want_row - start_row) + 1;
                    } else {
                        s_pending_col_build_ups = start_row - want_row;
                        s_pending_col_build_downs = 1; /* K_ENTER after ups */
                    }
                    if (getenv("N39_DBG_BLD")) {
                        fprintf(stderr, "[DBG-BLD] T%u col=%d bld_cur=%d tot=%d pp=%d cur_r=%d want_r=%d want_id=%d start_r=%d ups=%d dns=%d\n",
                                (unsigned)turn, cur_col, (int)bld_cur, total_items, per_page, cur_row, want_row, want_id,
                                start_row, s_pending_col_build_ups, s_pending_col_build_downs);
                    }
                    *out_key = (uint16_t)'c';
                    return 1;
                }
            }
            if (!s_colony_tried_buy) {
                uint8_t bld = c[0x94u];
                int is_cap_key = (cur_col == prim_col &&
                                  (bld <= 2u || bld == 15u || bld == 18u || bld == 19u || bld == 20u || bld == 36u));
                int want_buy = 0;
                if (is_cap_key && pop >= 3 && gold >= 350 &&
                    (rush_pol != 0 || !(c[0x84u] & 0x06u) || year >= 1620u || art_cnt >= 2)) {
                    want_buy = 1;
                } else if (rush_pol == 1) {
                    /* RushDefense: Stockade asap (pop>=3, gold>=400) or Fort/Fortress (gold>=500) */
                    want_buy = ((bld == 0u && pop >= 3 && gold >= 400) ||
                                (bld <= 2u && gold >= 500 && (pop >= 3 || gold >= 1200)));
                } else if (rush_pol == 2) {
                    /* RushEcon: Defense + Press/Newspaper/CustomHouse/LumberMill/Carpenter/Armory */
                    want_buy = ((bld == 0u && pop >= 3 && gold >= 400) ||
                                ((bld <= 2u || bld == 11u || bld == 12u || bld == 15u || bld == 16u ||
                                  bld == 18u || bld == 19u || bld == 20u || bld == 23u || bld == 24u || bld == 36u) &&
                                 gold >= 500 && (pop >= 2 || gold >= 1200)));
                } else if (rush_pol != 0) {
                    want_buy = ((pop >= 3 || (pop >= 2 && (gold >= 1500 || mil_cnt < 4))) &&
                                (double)gold >= W->rush_buy_gold &&
                                (!mcts_on || (double)art_cnt >= W->rush_buy_min_art) &&
                                (bld <= 2u || bld == 11u || bld == 12u || bld == 15u || bld == 16u ||
                                 bld == 18u || bld == 19u || bld == 20u || bld == 36u));
                }
                if (want_buy) {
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

    /* 3. Europe Screen (ovl_04): sell cargo, purchase/recruit, board dock units, sail to New World */
    if (scr == SCR_EUROPE) {
        int free_holds = 0, cargo_holds = 0, passengers = 0;
        int eu_ship = find_europe_port_ship(nation, &free_holds, &cargo_holds, &passengers);
        int dock_cnt = (int)rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
        int32_t art_cost = 500 + (int32_t)art_bought * 100;
        int buy_ov = mcts_on ? native39_mcts_europe_buy_override() : -1;

        s_colony_steps = 0;
        s_europe_steps++;
        if (getenv("N39_DEBUG_EU")) {
            fprintf(stderr, "[EU-DBG] T%u step=%d eu_ship=%d free=%d cargo=%d pass=%d dock=%d bought=%d arm=%d brd=%d gold=%d\n",
                    (unsigned)turn, s_europe_steps, eu_ship, free_holds, cargo_holds, passengers, dock_cnt,
                    s_europe_bought, s_europe_arm_tries, s_europe_boarded, (int)gold);
            if (s_europe_steps == 1) {
                uint8_t dxy = (uint8_t)(nation - 20);
                int ui;
                for (ui = 0; ui < (int)unit_count && ui < 300; ++ui) {
                    const uint8_t *du = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui * UNIT_STRIDE;
                    if (du[0] == dxy && du[1] == dxy) {
                        fprintf(stderr, "  [EU-U] #%d ut=%u ord=%u flg=0x%02x prof=%u next=%d prev=%d\n",
                                ui, du[2], du[8], du[4], du[0x17], (int)rd16s(du + 0x18), (int)rd16s(du + 0x1A));
                    }
                }
            }
        }

        if (eu_ship < 0 && n39_count_my_ships(nation) == 0 && gold >= 1000 && s_europe_bought == 0 && s_europe_steps <= 4) {
            /* Emergency Caravel replacement if our only ship was sunk! */
            s_europe_bought = 1;
            s_pending_eu_purchase = 3; /* 2x Down + Enter -> Caravel */
            return emit_click(out_kind, out_x1, out_y1, 298, 104);
        }
        if (eu_ship >= 0 && s_europe_steps <= 24) {
            int max_buys = (gold >= 3000) ? 6 : ((gold >= 1500) ? 4 : 2);
            /* Step A: Unload & sell all trade cargo */
            if (!s_europe_sold && cargo_holds > 0) {
                s_europe_sold = 1;
                *out_key = (uint16_t)'u';
                return 1;
            }
            /* Step B-Pre: DRAGOON BEACHHEAD SLAUGHTER MACHINE!
             * Once we have >=2 Artillery and Pop>=5 (or Year>=1580), arm & mount waiting dock
             * immigrants/soldiers into 4-MP Hit-and-Run Dragoons (~250-400g!) BEFORE buying
             * expensive 700-1400g Artillery #3+ so we slaughter every 6-unit REF beachhead!
             * Under Grandmaster Multi-Colony plan (ms==5/6): build >=6 Artillery & Capital
             * Fort/Fortress/Press/Newspaper/CustomHouse rush-buy reserve FIRST! */
            {
                int ms_eu = n39_active_macro_strat();
                int gm_mode = (ms_eu == 5 || ms_eu == 6);
                int need_cap_key_bld = 0;
                if (gm_mode && prim_col >= 0) {
                    const uint8_t *pc_gm = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                    int has_ft = ((pc_gm[0x84u] & 0x06u) != 0u);
                    int has_fxs = ((pc_gm[0x84u] & 0x04u) != 0u);
                    int has_pn = ((pc_gm[0x86u] & 0x18u) == 0x18u);
                    int ppop = (int8_t)pc_gm[0x1F];
                    if (!has_ft || (ppop >= 8 && !has_fxs) || !has_pn) need_cap_key_bld = 1;
                    /* Priority 0 in Grandmaster mode: import 100 Tools FIRST when Capital needs Fort/Fortress! */
                    if (!s_europe_bought_tools && free_holds >= 1 && gold >= 250 && need_cap_key_bld) {
                        uint16_t boycott_gm = rd16(nat_rec + 0x20u);
                        int tools_have_gm = rd16s(pc_gm + 0x9Au + 14u * 2u);
                        if ((boycott_gm & (1u << 14)) == 0u && tools_have_gm < 100) {
                            s_europe_bought_tools = 1;
                            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 275, 189, 170, 170);
                        }
                    }
                }
                int min_art_for_drg = gm_mode ? 6 : 2;
                int32_t min_gold_for_drg = gm_mode
                    ? (need_cap_key_bld ? 1500 : 600)
                    : (int32_t)n39_knob(2, 200.0, 800.0, 350.0);
                if (dock_cnt > 0 && s_europe_arm_tries < 8 && prim_col >= 0 &&
                    art_cnt >= min_art_for_drg && (tot_pop_now >= 5 || year >= 1580u) &&
                    drag_cnt < (int)(n39_knob(3, 4.0, 28.0, 16.0) + 0.5) &&
                    gold >= min_gold_for_drg) {
                    int arm_slot = -1, arm_act = -1;
                    if (find_europe_dock_armable(nation, 1, 1, &arm_slot, &arm_act) >= 0) {
                        uint16_t cx_d = (arm_slot < 3) ? (uint16_t)(233 + arm_slot * 17 + 8)
                                                       : (uint16_t)(233 + (arm_slot - 3) * 17 + 8);
                        uint16_t cy_d = (arm_slot < 3) ? 146u : 169u;
                        int downs = (arm_act == 2) ? 0 : ((arm_act == 0 ? 1 : 2) + (arm_slot > 0 ? 1 : 0));
                        s_europe_arm_tries++;
                        s_pending_eu_arm = downs + 1;
                        return emit_click(out_kind, out_x1, out_y1, cx_d, cy_d);
                    }
                }
                /* In Grandmaster mode, reserve gold to rush-buy Stockade(512g), Fort(1360g),
                 * Fortress(2400g), or Press/Newspaper on arrival! */
                if (gm_mode && prim_col >= 0) {
                    const uint8_t *pc_r = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                    int rpop = (int8_t)pc_r[0x1F];
                    int has_stk = ((pc_r[0x84u] & 0x07u) != 0u);
                    int has_ft_r = ((pc_r[0x84u] & 0x06u) != 0u);
                    int has_fx_r = ((pc_r[0x84u] & 0x04u) != 0u);
                    if (rpop >= 3 && !has_stk && art_cnt >= 1 && gold >= 520 && gold < 1100) {
                        s_europe_bought = 99;
                    } else if (rpop >= 3 && !has_ft_r && art_cnt >= 2 && gold >= 1000 && gold < 2200) {
                        s_europe_bought = 99;
                    } else if (rpop >= 8 && !has_fx_r && art_cnt >= 5 && gold >= 1800 && gold < 3800) {
                        s_europe_bought = 99;
                    } else if (need_cap_key_bld && art_cnt >= 3 && gold >= 650 && gold < 1450) {
                        s_europe_bought = 99;
                    }
                }
                /* In Grandmaster mode, if we have >=5 Artillery and <3 Elder Statesmen, save gold 1350..1949
                 * to train an Elder Statesman (1950g) for wartime Foreign Intervention! */
                if (gm_mode && !need_cap_key_bld && art_cnt >= 5 && statesmen_cnt < 3 && gold >= 1350 && gold < 1950) {
                    s_europe_bought = 99;
                }
            }
            /* Gene 1: Reinvest windfall cash into Galleon/Merchantman + Royal University ('3')
             * Economy Specialists (Carpenter/Ore/Silver) + Elder Statesmen (17) + Veteran Soldiers (21)! */
            if (!mcts_on && s_europe_bought < max_buys && prim_col >= 0 && n39_policy_gene(nation, 1)) {
                int my_shp = n39_count_my_ships(nation);
                if (gold >= 3200 && my_shp < 3 && (n39_my_colony_count(nation) >= 2 || tot_pop_now >= 5)) {
                    s_europe_bought++;
                    s_pending_eu_purchase = 5; /* 4x Down + Enter -> Galleon (6 holds!) */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                }
                if (gold >= 2100 && my_shp < 3 && (n39_my_colony_count(nation) >= 2 || tot_pop_now >= 5)) {
                    s_europe_bought++;
                    s_pending_eu_purchase = 4; /* 3x Down + Enter -> Merchantman (4 holds!) */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                }
                if (dock_cnt < 12 && art_cnt >= 2) {
                    int train_cost = 0, train_row = -1;
                    if (statesmen_cnt < 3 && gold >= 1950) {
                        train_row = n39_royal_univ_row(17, &train_cost); /* Fill all 3 Town Hall slots with Elder Statesmen! */
                    } else if ((tot_pop_now >= 10 || year >= 1620u) && drag_cnt < 12 && gold >= 2100) {
                        train_row = n39_royal_univ_row(21, &train_cost); /* Veteran Soldier -> Veteran Dragoon! */
                    } else if (tot_pop_now < 12 && gold >= 1100) {
                        /* High-ROI Royal University economy bargains: Carpenter (1000g), Ore Miner (600g), Silver Miner (900g) */
                        static const int econ_profs[3] = {13, 6, 7};
                        train_row = n39_royal_univ_row(econ_profs[(tot_pop_now + s_europe_bought) % 3], &train_cost);
                    }
                    if (train_row > 0 && gold >= train_cost) {
                        s_europe_bought++;
                        s_pending_eu_train = train_row + 1; /* train_row x Down + Enter */
                        *out_key = (uint16_t)'3';
                        return 1;
                    }
                }
            }
            /* Step B: Apply MCTS Europe Purchase Choice (if active) or default / epsilon-greedy */
            if (mcts_on && buy_ov >= 0 && s_europe_bought == 0) {
                /* Mark this Europe visit's purchase decision done so save_gold / single-buy
                 * does NOT fall through to default Artillery buying on the next poll! */
                s_europe_bought = 99;
                native39_mcts_clear_europe_buy_override();
                if (buy_ov == 0 && gold >= art_cost && art_cnt < 16 && dock_cnt < 5) {
                    s_pending_eu_purchase = 2; /* 1x Down + Enter -> Artillery */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                } else if (buy_ov == 1 && gold >= n39_europe_recruit_cost(nation) && dock_cnt < 5) {
                    s_pending_eu_recruit = 1; /* Down + Enter -> Recruit immigrant */
                    *out_key = (uint16_t)'r';
                    return 1;
                } else if (buy_ov == 2 && gold >= 1000) {
                    s_pending_eu_purchase = 3; /* 2x Down + Enter -> Caravel */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                } else if (buy_ov == 3 && gold >= 2000) {
                    s_pending_eu_purchase = 4; /* 3x Down + Enter -> Merchantman */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                }
                /* buy_ov == 4 (Save gold): fall through to boarding & sailing! */
            } else if ((!mcts_on || buy_ov < 0) && s_europe_bought < max_buys && prim_col >= 0) {
                /* Default / rollout-distilled policy / stochastic playout Europe purchase */
                const Native39Weights *W = n39_weights();
                int rec_cost = n39_europe_recruit_cost(nation);
                int do_stoch = (in_child && (native39_mcts_playout_rand() % 100u) < 15u);
                double art_cap = n39_mlp_is_loaded() ? 28.0 : W->art_target;
                int can_art = ((double)art_cnt < art_cap && dock_cnt < 16 && gold >= art_cost);
                int can_rec = (gold >= rec_cost && dock_cnt < 4 && (tot_pop_now < (int)(n39_knob(4, 4.0, 16.0, 8.0) + 0.5) || mil_cnt >= 10));
                int can_ship = (gold >= 1000 && n39_count_my_ships(nation) < 4);
                int pi_pick = (!do_stoch && (W->use_learned_policy || n39_mlp_is_loaded()))
                                  ? n39_policy_pick_europe(nation, can_art, can_rec, can_ship)
                                  : -1;
                /* Gene 2 Early Scout Recruit: on Trip #1 before 1550, if dock is empty and we have no
                 * Scout yet, recruit 1 cheap immigrant (<=250g) so Step B3 immediately mounts a 4-MP Scout! */
                if (year < 1550u && dock_cnt == 0 && can_rec && rec_cost <= 250 && gold >= rec_cost + 100 &&
                    n39_policy_gene(nation, 2)) {
                    int sc_c = 0, ui_sc2;
                    for (ui_sc2 = 0; ui_sc2 < (int)unit_count && ui_sc2 < 300; ++ui_sc2) {
                        const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_sc2 * UNIT_STRIDE;
                        if ((int)(su[3] & 0x0Fu) == nation && su[2] == 5u) sc_c++;
                    }
                    if (sc_c == 0) pi_pick = 1;
                }
                /* Anti-Hoarding Guard: NEVER sit on >=2000g idle cash (e.g. Treasure Train windfall)! */
                if (pi_pick == 3 && gold >= 2000) {
                    if (can_art) pi_pick = 0;
                    else if (can_ship) pi_pick = 2;
                    else if (can_rec) pi_pick = 1;
                }
                if (pi_pick >= 0) {
                    if (pi_pick == 0 && can_art) {
                        /* Once we have >=6 Artillery (Fortress defense), prefer cheap Recruit -> Dragoon (~600-800g)
                         * over expensive 1100g+ Artillery until we have a strong Dragoon strike force! */
                        if (art_cnt >= 6 && drag_cnt < 10 && can_rec && rec_cost <= 500 && gold >= rec_cost + 600) {
                            s_europe_bought++;
                            s_pending_eu_recruit = 1;
                            *out_key = (uint16_t)'r';
                            return 1;
                        }
                        s_europe_bought++;
                        s_pending_eu_purchase = 2; /* Artillery */
                        return emit_click(out_kind, out_x1, out_y1, 298, 104);
                    } else if (pi_pick == 1 && can_rec) {
                        s_europe_bought++;
                        s_pending_eu_recruit = 1; /* Recruit immigrant */
                        *out_key = (uint16_t)'r';
                        return 1;
                    } else if (pi_pick == 2 && can_ship) {
                        s_europe_bought++;
                        /* Buy 4-hold Merchantman (2000g) when dock is crowded & we have >=2200g, else Caravel! */
                        s_pending_eu_purchase = (gold >= 2200 && dock_cnt >= 3) ? 4 : 3;
                        return emit_click(out_kind, out_x1, out_y1, 298, 104);
                    }
                    /* pi_pick == 3: Save gold -> fall through to board & sail! */
                    s_europe_bought = 99;
                } else if (do_stoch && s_europe_bought == 0 && gold >= 500) {
                    uint32_t r = native39_mcts_playout_rand() % 3u;
                    s_europe_bought = 99;
                    if (r == 0 && gold >= rec_cost && dock_cnt < 4) {
                        s_pending_eu_recruit = 1;
                        *out_key = (uint16_t)'r';
                        return 1;
                    } else if (r == 1 && gold >= art_cost && (double)art_cnt < W->art_target && dock_cnt < 4) {
                        s_pending_eu_purchase = 2;
                        return emit_click(out_kind, out_x1, out_y1, 298, 104);
                    }
                    /* r == 2: save gold */
                } else if (W->recruit_max_cost > 0.0 && (double)rec_cost <= W->recruit_max_cost &&
                           gold >= rec_cost && dock_cnt < 4 && (art_cnt >= 2 || gold >= art_cost + rec_cost)) {
                    s_europe_bought++;
                    s_pending_eu_recruit = 1;
                    *out_key = (uint16_t)'r';
                    return 1;
                } else if ((double)art_cnt < W->art_target && dock_cnt < 4 && gold >= art_cost) {
                    s_europe_bought++;
                    s_pending_eu_purchase = 2; /* 1x Down + Enter -> Artillery */
                    return emit_click(out_kind, out_x1, out_y1, 298, 104);
                }
            }
            /* Step B3: Activate "Board Next Ship" (order==0 -> 1, works even when prim_col < 0!)
             * AND mount 1 Early Scout (50 Horses = ~50-100g -> +200..600g per Indian village!)
             * AND Arm & Mount dock immigrants/soldiers into Dragoons once our early economy has boomed! */
            if (dock_cnt > 0 && s_europe_arm_tries < 8) {
                int arm_slot = -1, arm_act = -1;
                int scout_cnt = 0, ui_sc;
                for (ui_sc = 0; ui_sc < (int)unit_count && ui_sc < 300; ++ui_sc) {
                    const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_sc * UNIT_STRIDE;
                    if ((int)(su[3] & 0x0Fu) == nation && su[2] == 5u) scout_cnt++;
                }
                int want_scout = (prim_col >= 0 && year < 1580u && scout_cnt == 0 && gold >= 120 &&
                                  n39_policy_gene(nation, 2)) ? 1 : 0;
                int want_arm_col = (prim_col >= 0 && (tot_pop_now >= 10 || year >= 1620u) && art_cnt >= 2 && drag_cnt < 12) ? 1 : 0;
                int can_pay = (prim_col >= 0 && gold >= 600) ? 1 : 0;
                if (want_scout) {
                    /* Mount 1 Free Colonist on 50 Horses (~50-100g) to create a 4-MP Scout! */
                    uint8_t dxy_s = (uint8_t)(nation - 20);
                    int head_s = -1, cur_s, sl_s = 0, g_s = 0, ui_d;
                    for (ui_d = 0; ui_d < (int)unit_count && ui_d < 300; ++ui_d) {
                        const uint8_t *du = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_d * UNIT_STRIDE;
                        if (du[0] == dxy_s && du[1] == dxy_s && rd16s(du + 0x18u) < 0) { head_s = ui_d; break; }
                    }
                    cur_s = head_s;
                    while (cur_s >= 0 && cur_s < (int)unit_count && sl_s < 6 && g_s < 32) {
                        const uint8_t *du = g_dos_ds + DS_UNITS_BASE + (uint32_t)cur_s * UNIT_STRIDE;
                        g_s++;
                        if (du[2] < 13u || du[2] > 18u) {
                            if (du[2] == 0u && du[8] == 1u && du[0x17u] != 17u) {
                                arm_slot = sl_s;
                                arm_act = 1; /* Mount on 50 Horses -> Scout! */
                                break;
                            }
                            sl_s++;
                        }
                        cur_s = rd16s(du + 0x16u);
                    }
                }
                if (arm_slot >= 0 || find_europe_dock_armable(nation, want_arm_col, can_pay, &arm_slot, &arm_act) >= 0) {
                    uint16_t cx_d = (arm_slot < 3) ? (uint16_t)(233 + arm_slot * 17 + 8)
                                                   : (uint16_t)(233 + (arm_slot - 3) * 17 + 8);
                    uint16_t cy_d = (arm_slot < 3) ? 146u : 169u;
                    int downs = (arm_act == 2) ? 0 : ((arm_act == 0 ? 1 : 2) + (arm_slot > 0 ? 1 : 0));
                    s_europe_arm_tries++;
                    s_pending_eu_arm = downs + 1; /* downs x K_DOWN + K_ENTER */
                    return emit_click(out_kind, out_x1, out_y1, cx_d, cy_d);
                }
            }
            /* Step B4: Grandmaster Strategic Imports!
             *   1. Tools (commodity 14, x=275) for Fort/Fortress/Press/Newspaper/CustomHouse
             *   2. Muskets (commodity 15, x=294) & Horses (commodity 8, x=161) war stockpile
             *      so colonists auto-arm on defense & dismounted Dragoons can re-mount! */
            if (!s_europe_bought_tools && prim_col >= 0 && free_holds > dock_cnt && gold >= 250) {
                const uint8_t *pc_t = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                uint16_t boycott_e = rd16(nat_rec + 0x20u);
                int b_t = (int)(int8_t)pc_t[0x94u];
                int tools_have = rd16s(pc_t + 0x9Au + 14u * 2u);
                int tools_need = (b_t == 2) ? 200 : ((b_t == 42) ? 40 : 100);
                if ((boycott_e & (1u << 14)) == 0u &&
                    (b_t == 1 || b_t == 2 || b_t == 18 || b_t == 19 || b_t == 20 || b_t == 42) && tools_have < tools_need) {
                    s_europe_bought_tools = 1;
                    /* Europe Market commodity 14 (Tools) = (14*19+9, 189) = (275, 189) -> Ship Cargo Box (170, 170) */
                    return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 275, 189, 170, 170);
                }
                if (n39_policy_gene(nation, 1) && art_cnt >= 2 &&
                    gold >= ((n39_active_macro_strat() >= 4) ? 400 : (int32_t)n39_knob(7, 400.0, 2200.0, 1200.0)) &&
                    (tot_pop_now >= 5 || year >= 1620u)) {
                    int musk_have = rd16s(pc_t + 0x9Au + 15u * 2u);
                    int hors_have = rd16s(pc_t + 0x9Au + 8u * 2u);
                    if (musk_have < 200 && (boycott_e & (1u << 15)) == 0u) {
                        s_europe_bought_tools = 1;
                        return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 294, 189, 170, 170);
                    }
                    if (hors_have < 200 && (boycott_e & (1u << 8)) == 0u) {
                        s_europe_bought_tools = 1;
                        return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 161, 189, 170, 170);
                    }
                }
                /* Gene 2: Coastal Indian Village Trade Goods (cid 13, x=256, 100-200g -> +400..1200g TAX-FREE!) */
                if (n39_policy_gene(nation, 2) && year < 1640u &&
                    gold >= (int32_t)n39_knob(0, 150.0, 900.0, 350.0) &&
                    (boycott_e & (1u << 13)) == 0u) {
                    int w_v = 0, h_v = 0, vx_v = 0, vy_v = 0;
                    const uint8_t *terr_v = n39_get_terrain_ptr(&w_v, &h_v);
                    if (terr_v && find_coastal_peaceful_village(terr_v, w_v, h_v, nation, cx, cy, &vx_v, &vy_v)) {
                        s_europe_bought_tools = 1;
                        return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 256, 189, 170, 170);
                    }
                }
            }
            /* Step C: Sail ship back to New World! (ovl_04:europe_routine_2a92 automatically boards
             * all dock units with order==1 up to free_holds via euD_promote_unit_in_stack!) */
            return emit_drag(out_kind, out_x1, out_y1, out_x2, out_y2, 154, 155, 105, 145);
        }

        s_europe_steps = 0;
        s_europe_sold = 0;
        s_europe_bought = 0;
        s_europe_bought_tools = 0;
        s_europe_boarded = 0;
        s_europe_arm_tries = 0;
        if (mcts_on) native39_mcts_clear_europe_buy_override();
        *out_key = K_ESC;
        return 1;
    }

    /* 4. Modal Dialog (ovl_23) or open Menu (ovl_10) */
    if (scr == SCR_DIALOG || scr == SCR_OTHER) {
        if (s_pending_sail_eu) {
            s_pending_sail_eu = 0;
            *out_key = (uint16_t)'r';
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
            s_decl_step = 3;
            *out_key = K_DOWN;
            return 1;
        }
        if (s_decl_step == 3) {
            s_decl_step = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_eu_arm > 0) {
            if (s_pending_eu_arm > 1) {
                s_pending_eu_arm--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_eu_arm = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_eu_train > 0) {
            if (s_pending_eu_train > 1) {
                s_pending_eu_train--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_eu_train = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_eu_recruit > 0 || in_recruit) {
            if (s_pending_eu_recruit == 1) {
                s_pending_eu_recruit = 2;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_eu_recruit = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_eu_purchase > 0 || in_purchase) {
            /* @PURCHASE dialog: item 0 = None, item 1 = Art (2), 2 = Caravel (3), 3 = Merch (4) */
            if (s_pending_eu_purchase > 1) {
                s_pending_eu_purchase--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_eu_purchase = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (in_father) {
            /* Smart Founding Father Selection (driven by NN COLONIST_FOCUS):
             * Categories: 0=Trade (Stuyvesant/Fugger/De Witt/Smith), 1=Exploration (De Soto/Hudson/La Salle),
             * 2=Military (Washington/Cortes/Drake), 3=Political (Minuit/Jefferson/Pocahontas/Paine/Bolivar). */
            if (s_pending_father_downs < 0) {
                int ff_focus = n39_policy_pick_colonist_focus(nation);
                static const int ff_pol[3]  = {3, 0, 2}; /* Political -> Trade -> Military */
                static const int ff_trd[3]  = {0, 3, 2}; /* Trade -> Political -> Military (fast Stuyvesant/Smith!) */
                static const int ff_mil[3]  = {2, 3, 0}; /* Military -> Political -> Trade (fast Cortes/Washington!) */
                const int *cyc = (ff_focus == 2) ? ff_trd : ((ff_focus == 1) ? ff_mil : ff_pol);
                s_pending_father_downs = cyc[fathers % 3u];
            }
            if (s_pending_father_downs > 0) {
                s_pending_father_downs--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_father_downs = -1;
            *out_key = K_ENTER;
            return 1;
        }
        s_pending_father_downs = -1;
        if (s_pending_col_build_ups > 0) {
            if (getenv("N39_DBG_BLD")) fprintf(stderr, "[DBG-BLD] DLG UP (rem=%d) sym=%s\n", s_pending_col_build_ups, caller_sym ? caller_sym : "?");
            s_pending_col_build_ups--;
            *out_key = K_UP;
            return 1;
        }
        if (s_pending_col_build_downs > 0) {
            if (getenv("N39_DBG_BLD")) fprintf(stderr, "[DBG-BLD] DLG DN/ENT (rem=%d) sym=%s\n", s_pending_col_build_downs, caller_sym ? caller_sym : "?");
            if (s_pending_col_build_downs > 1) {
                s_pending_col_build_downs--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_col_build_downs = 0;
    s_pending_lumber_downs = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_lumber_downs > 0) {
            if (s_pending_lumber_downs > 1) {
                s_pending_lumber_downs--;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_lumber_downs = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_col_abandon > 0) {
            if (s_pending_col_abandon == 1) {
                s_pending_col_abandon = 2;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_col_abandon = 0;
    s_pending_tax_party = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (s_pending_col_buy || in_col_buy) {
            if (s_pending_col_buy == 1) {
                s_pending_col_buy = 2;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_col_buy = 0;
            *out_key = K_ENTER;
            return 1;
        }
        if (in_tax && prim_col >= 0 &&
            (g_dos_ds[DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE + 0x86u] & 0x04u) != 0u &&
            (int)(int8_t)nat_rec[1] >= (int)n39_knob(8, 10.0, 50.0, 15.0)) {
            /* Once Capital has a Custom House (bid 18: 0x86 & 0x04), boycotts are bypassed automatically!
             * Hold a Boston Tea Party on every tax hike >= 15% for FREE tax freeze + FREE Rebel Sentiment! */
            if (!s_pending_tax_party) {
                s_pending_tax_party = 1;
                *out_key = K_DOWN;
                return 1;
            }
            s_pending_tax_party = 0;
            *out_key = K_ENTER;
            return 1;
        }
        s_pending_tax_party = 0;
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
    if (!s_did_post_mapgen_reseed && !in_child) {
        uint32_t post_rng = dos_hal_get_post_mapgen_rng_seed();
        if (post_rng != 0u) {
            s_did_post_mapgen_reseed = 1;
            dos_hal_reseed_rollout(post_rng);
        }
    }
    /* LABELED RE MODEL PROBE ONLY (never active unless N39_PROBE_WAR="YEAR,ART,DRAG,FORT" is set).
     * Used strictly for backwards-induction analysis of required war-winning army sizes across D0..D4. */
    if (!s_probe_war_done && !in_child && prim_col >= 0 && !indep_war) {
        const char *pe = getenv("N39_PROBE_WAR");
        if (pe && pe[0]) {
            int p_yr = 1680, p_art = 0, p_drag = 0, p_fort = 2;
            if (sscanf(pe, "%d,%d,%d,%d", &p_yr, &p_art, &p_drag, &p_fort) >= 3 && (int)year >= p_yr) {
                extern int16_t create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y);
                uint8_t *pc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                int k;
                s_probe_war_done = 1;
                s_probe_war_force_decl = 1;
                if (p_fort >= 1) {
                    const int bids1[5] = {0, 1, 10, 18, 19}; /* Stockade, Fort, Lumber Mill, Press, Newspaper */
                    for (k = 0; k < 5; ++k) pc[0x84u + (unsigned)(bids1[k] >> 3)] |= (uint8_t)(1u << (bids1[k] & 7));
                }
                if (p_fort >= 2) {
                    pc[0x84u + (2u >> 3)] |= (uint8_t)(1u << (2u & 7)); /* Fortress */
                }
                for (k = 0; k < p_art; ++k) {
                    (void)create_unit(11, (int16_t)nation, (int16_t)cx, (int16_t)cy);
                }
                for (k = 0; k < p_drag; ++k) {
                    int16_t uid = create_unit(4, (int16_t)nation, (int16_t)cx, (int16_t)cy);
                    if (uid >= 0 && uid < 300) {
                        g_dos_ds[DS_UNITS_BASE + (uint32_t)uid * UNIT_STRIDE + 0x17u] = 20u; /* Veteran Soldier */
                    }
                }
                g_dos_ds[DS_REBEL_PCT] = 100u;
                g_dos_ds[DS_REBEL_PCT + 1u] = 0u;
                fprintf(stderr, "[RE-PROBE — NOT UI-LEGAL] Injected Yr=%u D%u: +%d Art, +%d VetDrag, Fort=%d | REF=%d/%d/%d\n",
                        (unsigned)year, (unsigned)g_dos_ds[DS_HEAD_BASE + 0x18u], p_art, p_drag, p_fort,
                        rd16s(g_dos_ds + DS_REF_COUNTS + 0u),
                        rd16s(g_dos_ds + DS_REF_COUNTS + 2u),
                        rd16s(g_dos_ds + DS_REF_COUNTS + 6u));
            }
        }
    }
    s_landfall_step = 0;
    s_expect_landfall_dialog = 0;
    s_europe_steps = 0;
    s_europe_sold = 0;
    s_europe_bought = 0;
    s_europe_bought_tools = 0;
    s_europe_boarded = 0;
    s_europe_arm_tries = 0;
    s_colony_steps = 0;
    s_colony_loaded_ship = 0;
    s_colony_tried_buy = 0;
    s_colony_changed_bld = 0;
    s_pending_eu_purchase = 0;
    s_pending_eu_recruit = 0;
    s_pending_eu_arm = 0;
    s_pending_eu_train = 0;
    s_pending_col_buy = 0;
    s_pending_col_build_ups = 0;
    s_pending_col_build_downs = 0;
    s_pending_lumber_downs = 0;
    s_pending_col_abandon = 0;
    s_pending_tax_party = 0;

    if (s_pending_sail_eu) {
        s_pending_sail_eu = 0;
        *out_key = (uint16_t)'r';
        return 1;
    }

    if (s_decl_step == 1) {
        s_decl_step = 2;
        return emit_click(out_kind, out_x1, out_y1, 50, 88);
    }

    /* Trigger Declaration of Independence (when NOT waiting under MCTS wait_15t) */
    if (!indep_war && rebel_pct >= 50u && prim_col >= 0 && (int)active_nat == nation) {
        int wait_until = mcts_on ? native39_mcts_indep_wait_until() : 0;
        if ((int)turn >= wait_until) {
            const Native39Weights *W = n39_weights();
            const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
            int has_fort = ((c[0x84u] & 0x06u) != 0);
            int has_stockade = ((c[0x84u] & 0x07u) != 0);
            int mlp_decl = n39_policy_should_declare(nation);
            int ready;
            if (mlp_decl >= 0) {
                int has_fortress = ((c[0x84u] & 0x04u) != 0);
                int diff_d = (int)g_dos_ds[0x53A6u];
                double d_sc = n39_knob(10, 0.5, 1.5, 1.0);
                int base_safe = (diff_d >= 4) ? (has_fortress ? 16 : 18) : ((diff_d >= 3) ? 12 : ((diff_d >= 2) ? 9 : 6));
                int min_safe_mil = (int)(base_safe * d_sc + 0.5);
                if (min_safe_mil < 3) min_safe_mil = 3;
                int force_mil = 6 + diff_d * 3; /* D1:9, D2:12, D3:15, D4:18 */
                ready = mlp_decl;
                /* On D1..D4 (Explorer..Viceroy), declaring without a Fort/Fortress or sufficient garrison is suicide! */
                if (ready && diff_d >= 1 && year < 1775u && (!has_fort || at_col_mil < min_safe_mil || (gold >= 900 && year < 1765u))) {
                    ready = 0;
                }
                /* Grandmaster Multi-Colony (ms==4/5/6) D4 Declaration Gate: require Col>=3, Fort/Fortress, Mil>=18! */
                if ((n39_active_macro_strat() == 4 || n39_active_macro_strat() == 5 || n39_active_macro_strat() == 6) &&
                    diff_d >= 4 && year < 1770u) {
                    int my_cols_d = n39_my_colony_count(nation);
                    if (my_cols_d < 3 || !has_fort || art_cnt < 4 || mil_cnt < 18) {
                        ready = 0;
                    } else if (year >= 1720u && (has_fortress || (has_fort && mil_cnt >= 22))) {
                        ready = 1;
                    }
                }
                /* Early War Blitz (ms==7): declare ASAP once Col>=3, Fort, Mil>=10 (or Stockade & Mil>=14), Year>=1710! */
                if (n39_active_macro_strat() == 7 && diff_d >= 4) {
                    int my_cols_d = n39_my_colony_count(nation);
                    int has_news_d = ((c[0x86u] & 0x10u) != 0u);
                    if (my_cols_d >= 3 && year >= 1710u &&
                        ((has_fort && has_news_d && mil_cnt >= 8) ||
                         (has_fort && mil_cnt >= 12 && year >= 1725u) ||
                         (has_stockade && mil_cnt >= 16))) {
                        ready = 1;
                    } else if (my_cols_d < 3 && year < 1775u) {
                        ready = 0;
                    }
                }
                /* Conversely, NEVER sleep into a Year-1800 peaceful timeout once we have Fort/Fortress + army! */
                if (!ready && diff_d >= 1 &&
                    ((diff_d == 1 && year >= 1715u && ((has_fort && at_col_mil >= 4) || at_col_mil >= 8)) ||
                     (has_fortress && at_col_mil >= force_mil && year >= 1680u && gold < 900) ||
                     (has_fort && at_col_mil >= force_mil + 2 && year >= 1715u && gold < 900) ||
                     (has_fort && at_col_mil >= min_safe_mil && year >= 1760u))) {
                    ready = 1;
                }
            } else {
                ready = (has_fort && (double)at_col_mil >= W->decl_fort_mil) ||
                        (has_stockade && (double)at_col_mil >= W->decl_stockade_mil) ||
                        ((double)at_col_mil >= W->decl_open_mil) ||
                        ((double)year >= W->decl_late_year && (double)at_col_mil >= W->decl_late_mil) ||
                        ((double)year >= W->decl_force_year);
            }
            if (in_child && (native39_mcts_playout_rand() % 100u) < 15u && at_col_mil >= 5) {
                ready = (native39_mcts_playout_rand() & 1u) != 0u;
            }
            if (ready || s_probe_war_force_decl) {
                s_probe_war_force_decl = 0;
                if (!in_child) {
                    fprintf(stderr, "[native39-ai] >>> DECLARING INDEPENDENCE in Year %u (Rebel=%u%%, Mil=%d, Art=%d, Fort=%d)! <<<\n",
                            (unsigned)year, (unsigned)rebel_pct, at_col_mil, art_cnt, has_fort);
                }
                s_decl_step = 1;
                return emit_click(out_kind, out_x1, out_y1, 20, 3);
            }
        }
    }

    /* Open Europe whenever an idle/repaired ship is waiting in Europe port OR all ships were sunk!
     * MUST run BEFORE the active_u < 0 check because when all land units are fortified and all ships
     * are in Europe port, the map waits on the end-of-turn prompt (active_u < 0)! */
    if (!indep_war && prim_col >= 0 && s_last_colony_turn != (int)turn &&
        (find_europe_port_ship(nation, NULL, NULL, NULL) >= 0 ||
         (gold >= 1000 && n39_count_my_ships(nation) == 0))) {
        s_last_colony_turn = (int)turn;
        *out_key = (uint16_t)'e';
        return 1;
    }

    if ((int)active_nat != nation || active_u < 0 || active_u >= (int)unit_count) {
        *out_key = K_SPACE;
        return 1;
    }

    {
        const uint8_t *u_chk = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        int cur_ux = (int)u_chk[0], cur_uy = (int)u_chk[1];
        if (active_u == s_last_unit && cur_ux == s_last_ux && cur_uy == s_last_uy) {
            s_same_unit_steps++;
            if (s_same_unit_steps > 3) {
                s_same_unit_steps = 0;
                *out_key = K_SPACE;
                return 1;
            }
        } else {
            s_last_unit = active_u;
            s_last_ux = cur_ux;
            s_last_uy = cur_uy;
            s_same_unit_steps = 0;
        }
    }

    {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        int ux = (int)u[0];
        int uy = (int)u[1];
        uint8_t utype = u[2];
        uint8_t uown = (uint8_t)(u[3] & 0x0Fu);
        uint8_t uflags = u[4];
        int w = 0, h = 0;
        const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
        int ncols = n39_my_colony_count(nation);
        int near_cx = cx, near_cy = cy;
        int near_col_d = (prim_col >= 0) ? n39_nearest_colony_dist(ux, uy, nation, &near_cx, &near_cy) : 9999;
        int combat_posture = mcts_on ? native39_mcts_combat_posture() : 0;

        if ((int)uown != nation || !terr) {
            *out_key = K_SPACE;
            return 1;
        }

        /* ── Ship logic ── */
        if (n39_is_ship_type(utype)) {
            int has_passenger = 0;
            int my_col_here = n39_colony_at(ux, uy, nation);
            int in_col = (my_col_here >= 0);
            int i;
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !n39_is_ship_type(pu[2]) && (pu[3] & 0x0Fu) == (uint8_t)nation &&
                    (int)pu[0] == ux && (int)pu[1] == uy) {
                    if (!in_col || pu[8] == 2u) {
                        has_passenger = 1;
                        break;
                    }
                }
            }

            if (has_passenger) {
                if (prim_col >= 0) {
                    int dcx = cx, dcy = cy;
                    if (in_col) {
                        *out_key = (uint16_t)'u';
                        return 1;
                    }
                    /* Sail to nearest coastal own colony (or primary colony) */
                    if (near_col_d < 9999) {
                        int d2x, d2y, coast = 0;
                        for (d2y = -1; d2y <= 1 && !coast; ++d2y)
                            for (d2x = -1; d2x <= 1 && !coast; ++d2x)
                                if (n39_tile_is_ocean(terr, w, h, near_cx + d2x, near_cy + d2y)) coast = 1;
                        if (coast) { dcx = near_cx; dcy = near_cy; }
                    }
                    /* War of Independence / Foreign Intervention Amphibious Landfall:
                     * IMMEDIATELY land Foreign Ally Continental Armies & Artillery on any adjacent
                     * open coast near our Capital so REF Man-O-War port blockades NEVER trap them at sea! */
                    if (indep_war && !in_col) {
                        int ldx = 0, ldy = 0, best_ld = 9999, dx, dy;
                        for (dy = -1; dy <= 1; ++dy) {
                            for (dx = -1; dx <= 1; ++dx) {
                                int nx = ux + dx, ny = uy + dy;
                                if (!dx && !dy) continue;
                                if (n39_tile_is_land(terr, w, h, nx, ny) && !n39_foreign_unit_or_tribe_at(nx, ny, nation)) {
                                    int dd = abs(nx - dcx) + abs(ny - dcy);
                                    if (dd < best_ld) { best_ld = dd; ldx = dx; ldy = dy; }
                                }
                            }
                        }
                        if ((ldx || ldy) && best_ld <= 10) {
                            s_expect_landfall_dialog = 1;
                            *out_key = n39_dir_to_key(ldx, ldy);
                            return 1;
                        }
                    }
                    {
                        uint16_t sk = n39_steer_ship_toward(terr, w, h, ux, uy, dcx, dcy, 1, nation);
                        if (sk != K_SPACE) {
                            *out_key = sk;
                            return 1;
                        }
                        {
                            int ldx = 0, ldy = 0, best_ld = 9999, dx, dy;
                            for (dy = -1; dy <= 1; ++dy) {
                                for (dx = -1; dx <= 1; ++dx) {
                                    int nx = ux + dx, ny = uy + dy;
                                    if (!dx && !dy) continue;
                                    if (n39_tile_is_land(terr, w, h, nx, ny) && !n39_foreign_unit_or_tribe_at(nx, ny, nation)) {
                                        int dd = abs(nx - dcx) + abs(ny - dcy);
                                        if (dd < best_ld) { best_ld = dd; ldx = dx; ldy = dy; }
                                    }
                                }
                            }
                            if (ldx || ldy) {
                                s_expect_landfall_dialog = 1;
                                *out_key = n39_dir_to_key(ldx, ldy);
                                return 1;
                            }
                        }
                        *out_key = K_SPACE;
                        return 1;
                    }
                }
                /* No colony yet: if adjacent to unoccupied land, make landfall! */
                {
                    int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
                    for (dy = -1; dy <= 1; ++dy) {
                        for (dx = -1; dx <= 1; ++dx) {
                            int nx = ux + dx, ny = uy + dy;
                            if (!dx && !dy) continue;
                            if (n39_tile_is_land(terr, w, h, nx, ny) && !n39_foreign_unit_or_tribe_at(nx, ny, nation)) {
                                int sc = n39_score_colony_site(terr, w, h, nx, ny, nation);
                                if (sc > best_sc) {
                                    best_sc = sc;
                                    best_dx = dx;
                                    best_dy = dy;
                                }
                            }
                        }
                    }
                    if (best_sc > -50 || ((best_dx || best_dy) && turn >= 4u)) {
                        s_expect_landfall_dialog = 1;
                        *out_key = n39_dir_to_key(best_dx, best_dy);
                        return 1;
                    }
                    {
                        int tx = ux - 8, ty = uy;
                        if (find_nearest_coastal_land(terr, w, h, ux, uy, nation, &tx, &ty)) {
                            *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, tx, ty, 0, nation);
                            return 1;
                        }
                    }
                    *out_key = (ux > 3 && n39_tile_is_ocean(terr, w, h, ux - 1, uy)) ? K_LEFT : K_SPACE;
                    return 1;
                }
            }

            if (prim_col >= 0 && !indep_war) {
                /* If carrying Trade Goods (cid 13), sail to nearest coastal peaceful Indian village & sell TAX-FREE! */
                if (u[0x0C] > 0) {
                    int h_tg, has_tg = 0;
                    for (h_tg = 0; h_tg < (int)u[0x0C] && h_tg < 6; ++h_tg) {
                        uint8_t nib = (h_tg & 1) ? ((u[0x0Du + (uint32_t)(h_tg >> 1)] >> 4) & 0x0Fu)
                                                 : (u[0x0Du + (uint32_t)(h_tg >> 1)] & 0x0Fu);
                        if (nib == 13u) { has_tg = 1; break; }
                    }
                    if (has_tg) {
                        int vx_t = -1, vy_t = -1;
                        if (find_coastal_peaceful_village(terr, w, h, nation, ux, uy, &vx_t, &vy_t)) {
                            if (abs(vx_t - ux) <= 1 && abs(vy_t - uy) <= 1) {
                                *out_key = n39_dir_to_key(vx_t - ux, vy_t - uy);
                                return 1;
                            }
                            {
                                uint16_t sk_t = n39_steer_ship_toward(terr, w, h, ux, uy, vx_t, vy_t, 1, nation);
                                if (sk_t != K_SPACE) {
                                    *out_key = sk_t;
                                    return 1;
                                }
                            }
                        }
                    }
                }
                const Native39Weights *W = n39_weights();
                int dock_waiting = count_europe_dock_units(nation);
                int32_t art_cost = 500 + (int32_t)art_bought * 100;
                int rec_cost = n39_europe_recruit_cost(nation);
                int check_col = (my_col_here >= 0) ? my_col_here : prim_col;
                double art_cap = n39_mlp_is_loaded() ? 28.0 : W->art_target;
                int rich_cx = cx, rich_cy = cy;
                int rich_col = find_richest_coastal_colony(terr, w, h, nation, 50, &rich_cx, &rich_cy);
                double dyn_eu_thresh = n39_policy_gene(nation, 0) ? 25.0 : W->eu_stock_thresh;
                int want_europe = (dock_waiting > 0) ||
                                  (gold >= art_cost && (double)art_cnt < art_cap) ||
                                  (W->recruit_max_cost > 0.0 && (double)rec_cost <= W->recruit_max_cost && gold >= rec_cost) ||
                                  (u[0x0C] > 0) ||
                                  (rich_col >= 0) ||
                                  ((double)colony_sellable_stock(check_col) >= dyn_eu_thresh);

                /* If ship arrived at Capital carrying Tools (14), ALWAYS open SCR_COLONY to unload them first! */
                if (in_col && my_col_here == prim_col && u[0x0C] > 0 && s_last_colony_turn != (int)turn) {
                    int h_t, has_t = 0;
                    for (h_t = 0; h_t < (int)u[0x0C] && h_t < 6; ++h_t) {
                        uint8_t nib = (h_t & 1) ? ((u[0x0Du + (uint32_t)(h_t >> 1)] >> 4) & 0x0Fu)
                                                : (u[0x0Du + (uint32_t)(h_t >> 1)] & 0x0Fu);
                        if (nib == 14u || nib == 8u || nib == 15u) { has_t = 1; break; }
                    }
                    if (has_t) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                }
                if (in_col && my_col_here == prim_col && s_last_colony_turn != (int)turn) {
                    const uint8_t *pc_s = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                    int p_pop_s = (int8_t)pc_s[0x1F];
                    int b_cur_s = (int)(int8_t)pc_s[0x94u];
                    int b_done_s = (b_cur_s < 0) || (b_cur_s < 42 && (pc_s[0x84u + (uint32_t)(b_cur_s >> 3)] & (1u << (b_cur_s & 7))) != 0);
                    int b_rush_s = (p_pop_s >= 3 && gold >= 350 && !b_done_s &&
                                    (b_cur_s <= 2 || b_cur_s == 18 || b_cur_s == 19 || b_cur_s == 20 || b_cur_s == 36));
                    if ((b_done_s || b_rush_s) && (int)turn >= s_last_colony_turn + 3) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                }
                if (want_europe) {
                    if (in_col && (int)u[0x0C] < n39_ship_hold_capacity(utype) &&
                        find_best_colony_sellable_good(check_col, 25) >= 1 &&
                        s_last_colony_turn != (int)turn) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                    /* Sail to richest coastal colony with >=50 sellable cargo before sailing to Europe! */
                    if (!in_col && u[0x0C] == 0 && rich_col >= 0 &&
                        dock_waiting < 2 && !(gold >= art_cost && (double)art_cnt < art_cap) &&
                        s_last_colony_turn != (int)turn) {
                        *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, rich_cx, rich_cy, 1, nation);
                        return 1;
                    }
                    if (n39_is_high_seas_tile(terr[uy * w + ux])) {
                        s_pending_sail_eu = 1;
                        *out_key = K_ALT_O;
                        return 1;
                    }
                    {
                        /* Steer to nearest reachable High Seas tile (prefer east sea lane) */
                        int hs_x = w - 2, hs_y = uy, best_d = 9999, rx, ry;
                        for (ry = 2; ry < h - 2; ++ry) {
                            for (rx = w - 8; rx < w - 1; ++rx) {
                                if (rx > 0 && n39_is_high_seas_tile(terr[ry * w + rx])) {
                                    int d = abs(rx - ux) + abs(ry - uy);
                                    if (d < best_d) { best_d = d; hs_x = rx; hs_y = ry; }
                                }
                            }
                        }
                        *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, hs_x, hs_y, 0, nation);
                        return 1;
                    }
                }
            }

            if (in_col && indep_war && my_col_here == prim_col && s_last_colony_turn != (int)turn) {
                const uint8_t *pc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)prim_col * COLONY_STRIDE;
                int p_pop = (int8_t)pc[0x1F], p_th = 0, pi;
                for (pi = 0; pi < p_pop && pi < 32; ++pi) if (pc[0x20u + (uint32_t)pi] == 17u) p_th++;
                int want_th = (p_pop >= 5) ? 3 : ((p_pop >= 3) ? 2 : 1);
                int ref_res_s = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                if (p_th < want_th || (at_col_mil >= 6 && ref_res_s <= 0)) {
                    *out_key = K_ENTER; /* Staff 3 Town Hall statesmen for Foreign Intervention OR Phase-2 wake-up! */
                    return 1;
                }
            }
            *out_key = indep_war ? (uint16_t)'s' : K_SPACE;
            return 1;
        }

        /* ── Land Unit Logic ── */
        if (n39_tile_is_ocean(terr, w, h, ux, uy)) {
            int best_dx = 0, best_dy = 0, best_sc = -999, dx, dy;
            for (dy = -1; dy <= 1; ++dy) {
                for (dx = -1; dx <= 1; ++dx) {
                    if (!dx && !dy) continue;
                    if (n39_tile_is_land(terr, w, h, ux + dx, uy + dy)) {
                        int sc = (n39_colony_at(ux + dx, uy + dy, nation) >= 0) ? 500 :
                                 n39_score_colony_site(terr, w, h, ux + dx, uy + dy, nation);
                        if (sc > best_sc) {
                            best_sc = sc;
                            best_dx = dx;
                            best_dy = dy;
                        }
                    }
                }
            }
            if (best_sc > -999) {
                *out_key = n39_dir_to_key(best_dx, best_dy);
                return 1;
            }
            *out_key = (uint16_t)'s';
            return 1;
        }

        /* 1. Civilian / Immigrant colonist (Gene 2: Active Pioneer tile improvements around prim_col!) */
        if (n39_can_found_colony_type(utype)) {
            if (!indep_war && prim_col >= 0 && utype == 2u && n39_policy_gene(nation, 2)) {
                const uint8_t *layer_b = (const uint8_t *)dos_hal_read_far_slot(0x0160u);
                if (layer_b) {
                    int on_ring = (abs(ux - cx) <= 1 && abs(uy - cy) <= 1 && !(ux == cx && uy == cy));
                    if (on_ring && n39_tile_is_land(terr, w, h, ux, uy)) {
                        uint8_t ta = terr[uy * w + ux];
                        uint8_t tb = layer_b[uy * w + ux];
                        uint8_t base = (uint8_t)(ta & 0x1Fu);
                        if ((ta & 0x08u) == 0u && (ta & 0x20u) == 0u && base != 0x18u && (tb & 0x40u) == 0u) {
                            *out_key = (uint16_t)'p'; /* Plow open fertile/river tile (stacks with River!) */
                            return 1;
                        }
                        if (((ta & 0x20u) != 0u || base == 0x0Au || base == 0x0Bu) && (tb & 0x08u) == 0u) {
                            *out_key = (uint16_t)'r'; /* Road Hills/Mountains/Conifer/Mixed Forest! */
                            return 1;
                        }
                    }
                    {
                        int best_tx = -1, best_ty = -1, best_pri = 0, dx, dy;
                        for (dy = -1; dy <= 1; ++dy) {
                            for (dx = -1; dx <= 1; ++dx) {
                                int nx = cx + dx, ny = cy + dy, pri = 0;
                                uint8_t ta, tb, base;
                                if (!dx && !dy) continue;
                                if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
                                if (n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
                                ta = terr[ny * w + nx];
                                tb = layer_b[ny * w + nx];
                                base = (uint8_t)(ta & 0x1Fu);
                                if (base == 0x18u) continue;
                                if ((ta & 0x08u) == 0u && (ta & 0x20u) == 0u && (tb & 0x40u) == 0u) {
                                    pri = ((ta & 0x40u) != 0u) ? 40 : 25; /* River plow = top priority! */
                                } else if (((ta & 0x20u) != 0u || base == 0x0Au || base == 0x0Bu) && (tb & 0x08u) == 0u) {
                                    pri = ((ta & 0x20u) != 0u) ? 30 : 20;
                                }
                                if (pri > best_pri) { best_pri = pri; best_tx = nx; best_ty = ny; }
                            }
                        }
                        if (best_tx >= 0) {
                            int sdx = 0, sdy = 0;
                            if (n39_bfs_next_land_step(terr, w, h, ux, uy, best_tx, best_ty, nation, 0, &sdx, &sdy)) {
                                *out_key = n39_dir_to_key(sdx, sdy);
                                return 1;
                            }
                        }
                    }
                }
            }
            if (ncols == 0) {
                int here_sc = n39_score_colony_site(terr, w, h, ux, uy, nation);
                int blocked_here = (ux == s_fail_found_x && uy == s_fail_found_y);
                /* If 'b' already failed on this tile (e.g. native-claimed or invalid), move instead of looping! */
                if (!blocked_here && s_same_unit_steps < 2 &&
                    (here_sc >= 15 || turn >= 5u) &&
                    n39_colony_at(ux, uy, -1) < 0 &&
                    !n39_foreign_unit_or_tribe_at(ux, uy, nation) &&
                    (terr[uy * w + ux] & 0x1Fu) != 0x18u) {
                    s_fail_found_x = ux;
                    s_fail_found_y = uy;
                    s_pending_colony_name = 1;
                    *out_key = (uint16_t)'b';
                    return 1;
                }
                {
                    int best_dx = 0, best_dy = 0, best_sc = (blocked_here || s_same_unit_steps >= 2) ? -999 : here_sc, dx, dy;
                    for (dy = -1; dy <= 1; ++dy) {
                        for (dx = -1; dx <= 1; ++dx) {
                            int nx = ux + dx, ny = uy + dy;
                            if (!dx && !dy) continue;
                            if (nx == s_fail_found_x && ny == s_fail_found_y) continue;
                            if (n39_tile_is_land(terr, w, h, nx, ny) && !n39_foreign_unit_or_tribe_at(nx, ny, nation)) {
                                int sc = n39_score_colony_site(terr, w, h, nx, ny, nation);
                                if (sc > best_sc) {
                                    best_sc = sc;
                                    best_dx = dx;
                                    best_dy = dy;
                                }
                            }
                        }
                    }
                    if (best_dx || best_dy) {
                        *out_key = n39_dir_to_key(best_dx, best_dy);
                        return 1;
                    }
                    if (!blocked_here && s_same_unit_steps < 2 && n39_colony_at(ux, uy, -1) < 0) {
                        s_fail_found_x = ux;
                        s_fail_found_y = uy;
                        s_pending_colony_name = 1;
                        *out_key = (uint16_t)'b';
                        return 1;
                    }
                }
            } else if (prim_col >= 0) {
                int here_col = n39_colony_at(ux, uy, nation);
                int is_statesman = (u[0x17u] == 17u);
                int want_expand = (!indep_war && !is_statesman && ncols < 10 &&
                                   (rebel_pct < (uint16_t)n39_knob(9, 20.0, 75.0, 60.0) || (g_dos_ds[0x53A6u] >= 4u && ncols < 3)) &&
                                   ((g_dos_ds[0x53A6u] >= 4u && n39_active_macro_strat() >= 1 && ncols < 3) ||
                                    ((!mcts_on || in_child) && (n39_weights()->use_learned_policy || n39_mlp_is_loaded()) &&
                                      n39_policy_should_expand(nation)) ||
                                    (in_child && (native39_mcts_playout_rand() % 100u) < 15u)));
                if (here_col >= 0) {
                    const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)here_col * COLONY_STRIDE;
                    int pop = (int8_t)c[0x1F];
                    int ms_exp = n39_active_macro_strat();
                    int exp_pop_gate = (ms_exp == 5 || ms_exp == 6)
                        ? ((here_col == prim_col) ? ((ncols < 2) ? 5 : ((ncols < 3) ? 7 : 9)) : 4)
                        : 3;
                    int exp_col_cap = (ms_exp == 5 || ms_exp == 6) ? 5 : 10;
                    if (want_expand && ncols < exp_col_cap && pop >= exp_pop_gate) {
                        int tx = -1, ty = -1, sdx = 0, sdy = 0;
                        if (find_best_expansion_site(terr, w, h, ux, uy, nation, &tx, &ty) &&
                            n39_bfs_next_land_step(terr, w, h, ux, uy, tx, ty, nation, 0, &sdx, &sdy)) {
                            *out_key = n39_dir_to_key(sdx, sdy);
                            return 1;
                        }
                    }
                    if (indep_war && here_col == prim_col && s_last_colony_turn != (int)turn) {
                        int ref_res_c = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                        rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                        rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                        if (ref_res_c <= 0 && at_col_mil >= 3) {
                            *out_key = K_ENTER;
                            return 1;
                        }
                    }
                    if (pop < 12 && !(indep_war && s_same_unit_steps >= 1)) {
                        *out_key = (uint16_t)'b';
                        return 1;
                    }
                    *out_key = indep_war ? K_SPACE : (uint16_t)'f';
                    return 1;
                }
                /* If expanding to a new resource colony, walk to best coastal site >=3 tiles away and found! */
                if (want_expand) {
                    int here_sc = n39_score_colony_site(terr, w, h, ux, uy, nation);
                    if (here_sc >= 18 && !(ux == s_fail_found_x && uy == s_fail_found_y) &&
                        s_same_unit_steps < 2 && n39_colony_at(ux, uy, -1) < 0 &&
                        !n39_foreign_unit_or_tribe_at(ux, uy, nation)) {
                        s_fail_found_x = ux;
                        s_fail_found_y = uy;
                        s_pending_colony_name = 1;
                        *out_key = (uint16_t)'b';
                        return 1;
                    }
                    {
                        int tx = -1, ty = -1, sdx = 0, sdy = 0;
                        if (find_best_expansion_site(terr, w, h, ux, uy, nation, &tx, &ty) &&
                            n39_bfs_next_land_step(terr, w, h, ux, uy, tx, ty, nation, 0, &sdx, &sdy)) {
                            *out_key = n39_dir_to_key(sdx, sdy);
                            return 1;
                        }
                    }
                }
                {
                    int step_dx = 0, step_dy = 0;
                    int gx = (near_col_d < 9999) ? near_cx : cx;
                    int gy = (near_col_d < 9999) ? near_cy : cy;
                    if (n39_bfs_next_land_step(terr, w, h, ux, uy, gx, gy, nation, 0, &step_dx, &step_dy)) {
                        *out_key = n39_dir_to_key(step_dx, step_dy);
                        return 1;
                    }
                }
            }
        }

        /* 1b. Early Scout (utype == 5): ride to nearest Lost City Rumor (Fountain of Youth = 8 free
         * immigrants, El Dorado = +4000g!) OR unvisited peaceful Indian village (+200..600g FREE)! */
        if (utype == 5u && !indep_war) {
            extern int16_t check_tile_has_rumor(int16_t x, int16_t y);
            int tcount = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
            int vtx = -1, vty = -1, best_vd = 9999, ti, rx, ry;
            if (u[0x17u] == 19u) {
                for (ry = (uy > 24 ? uy - 24 : 1); ry <= (uy + 24 < h - 1 ? uy + 24 : h - 2); ++ry) {
                    for (rx = (ux > 24 ? ux - 24 : 1); rx <= (ux + 24 < w - 1 ? ux + 24 : w - 2); ++rx) {
                        if (n39_tile_is_land(terr, w, h, rx, ry) &&
                            !n39_foreign_unit_or_tribe_at(rx, ry, nation) &&
                            check_tile_has_rumor((int16_t)rx, (int16_t)ry) != 0) {
                            int d = abs(rx - ux) + abs(ry - uy);
                            if (d > 0 && d < best_vd) {
                                best_vd = d;
                                vtx = rx;
                                vty = ry;
                            }
                        }
                    }
                }
            }
            if (tcount > 71) tcount = 71;
            for (ti = 0; ti < tcount; ++ti) {
                const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)ti * TRIBE_STRIDE;
                if (tr[4] == 0) continue;
                if ((tr[3] & 0x80u) != 0u) continue; /* Already visited! */
                if (uauto_native_is_hostile(nation, (int)tr[2])) continue;
                {
                    int d = abs((int)tr[0] - ux) + abs((int)tr[1] - uy);
                    if (d > 0 && d + 2 < best_vd) {
                        best_vd = d + 2;
                        vtx = (int)tr[0];
                        vty = (int)tr[1];
                    }
                }
            }
            /* Active Fog-of-War Exploration: once local villages & rumors are visited, push into
             * unexplored land tiles (Layer D bit 1<<(4+nation) == 0) to reveal distant villages & Silver! */
            if (vtx < 0 && n39_knob(6, 0.0, 1.0, 1.0) >= 0.5) {
                const uint8_t *vis_d = (const uint8_t *)dos_hal_read_far_slot(0x0168u);
                uint8_t exp_bit = (uint8_t)(1u << (4 + nation));
                if (vis_d) {
                    for (ry = (uy > 20 ? uy - 20 : 2); ry <= (uy + 20 < h - 2 ? uy + 20 : h - 3); ry += 2) {
                        for (rx = (ux > 20 ? ux - 20 : 2); rx <= (ux + 20 < w - 2 ? ux + 20 : w - 3); rx += 2) {
                            if ((vis_d[ry * w + rx] & exp_bit) == 0u &&
                                n39_tile_is_land(terr, w, h, rx, ry) &&
                                (terr[ry * w + rx] & 0x1Fu) != 0x18u) {
                                int d = abs(rx - ux) + abs(ry - uy);
                                if (d > 1 && d < best_vd) {
                                    best_vd = d;
                                    vtx = rx;
                                    vty = ry;
                                }
                            }
                        }
                    }
                }
            }
            if (vtx >= 0) {
                int sdx = 0, sdy = 0;
                if (n39_bfs_next_land_step(terr, w, h, ux, uy, vtx, vty, nation, 1, &sdx, &sdy)) {
                    *out_key = n39_dir_to_key(sdx, sdy);
                    return 1;
                }
            }
        }

        /* 1c. Treasure Train (utype == 12): walk straight into our nearest/primary coastal colony
         * to cash in El Dorado / Seven Cities windfalls (+2,000..+8,000g)! */
        if (utype == 12u && prim_col >= 0) {
            int gx = (near_col_d < 9999) ? near_cx : cx;
            int gy = (near_col_d < 9999) ? near_cy : cy;
            if (ux != gx || uy != gy) {
                int sdx = 0, sdy = 0;
                if (n39_bfs_next_land_step(terr, w, h, ux, uy, gx, gy, nation, 0, &sdx, &sdy)) {
                    *out_key = n39_dir_to_key(sdx, sdy);
                    return 1;
                }
            }
            *out_key = K_SPACE;
            return 1;
        }

        /* 2. Military Units: handle MCTS combat posture + War of Independence + hostile braves */
        if (n39_is_military_type(utype)) {
            int damaged = ((uflags & 0x08u) != 0);
            int in_any_col = (n39_colony_at(ux, uy, nation) >= 0);
            int in_prim_col = (prim_col >= 0 && ux == cx && uy == cy);
            /* Wartime Town-Hall Bell Maximizer: during War of Independence before Foreign Intervention
             * fires, ensure ALL our colonies actually staff their Town Halls (up to 3 Statesmen -> +24..+108 Bells/turn!)
             * instead of idling at +4 Bells/turn for 100 years! */
            if (indep_war && in_any_col && ((g_dos_ds[0x5382u] & 0x02u) == 0u) &&
                (int)turn >= s_last_colony_turn + 5) {
                int here_c_th = n39_colony_at(ux, uy, nation);
                if (here_c_th >= 0) {
                    const uint8_t *pc_th = g_dos_ds + DS_COLONIES_BASE + (uint32_t)here_c_th * COLONY_STRIDE;
                    int p_pop_w = (int)(int8_t)pc_th[0x1F];
                    int p_th_w = 0, pi_w;
                    for (pi_w = 0; pi_w < p_pop_w && pi_w < 32; ++pi_w) {
                        if (pc_th[0x20u + (uint32_t)pi_w] == 17u) p_th_w++;
                    }
                    int want_th_w = (p_pop_w >= 5) ? 3 : ((p_pop_w >= 3) ? 2 : 1);
                    if (p_pop_w >= 2 && p_th_w < want_th_w) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                }
            }
            /* Phase-2 Endgame Wake-Up Opener: once ALL King REF reserves have landed (ref_res<=0)
             * and >4 military units are still asleep/fortified inside our Capital, press Enter to
             * open SCR_COLONY and wake our fortified Dragoons & Soldiers for the endgame sweep! */
            if (indep_war && in_prim_col && at_col_mil >= 6 && s_last_colony_turn != (int)turn) {
                int ref_res_u = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                int interv_u = ((g_dos_ds[0x5382u] & 0x02u) != 0u) ? 1 : 0;
                if (ref_res_u <= 0) {
                    int fort_u = 0, ref_m_u = 0, ui_u;
                    for (ui_u = 0; ui_u < (int)unit_count && ui_u < 300; ++ui_u) {
                        const uint8_t *fu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_u * UNIT_STRIDE;
                        int uo_u = (int)(fu[3] & 0x0Fu);
                        if (uo_u == nation && (int)fu[0] == cx && (int)fu[1] == cy &&
                            n39_is_military_type(fu[2]) && fu[8] == 6u) fort_u++;
                        else if (king_nation >= 0 && uo_u == (int)king_nation &&
                                 (fu[2] == 6u || fu[2] == 8u || fu[2] == 11u)) ref_m_u++;
                    }
                    int wk_th_u = (ref_m_u <= 35) ? 2 : (int)(n39_knob(11, 3.0, 12.0, 6.0) + 0.5);
                    if (fort_u > wk_th_u && (interv_u || ref_m_u <= mil_cnt + 12 || at_col_mil >= 10 || ref_m_u <= 35)) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                }
            }
            /* Open any colony to immediately remount dismounted Soldiers (ut=1/9) on >=50 Horses! */
            if (in_any_col && (utype == 1u || utype == 9u) && s_last_colony_turn != (int)turn) {
                int hc_rem = n39_colony_at(ux, uy, nation);
                if (hc_rem >= 0) {
                    const uint8_t *pc_h = g_dos_ds + DS_COLONIES_BASE + (uint32_t)hc_rem * COLONY_STRIDE;
                    if (rd16s(pc_h + 0x9Au + 8u * 2u) >= 50) {
                        *out_key = K_ENTER;
                        return 1;
                    }
                }
            }
            int eff_posture = combat_posture;
            int i;

            /* Rollout-distilled/MLP combat posture (in fast play AND rollout children!) + 15% child exploration */
            if (eff_posture == 0 && (!mcts_on || in_child) &&
                (n39_weights()->use_learned_policy || n39_mlp_is_loaded()) && indep_war) {
                eff_posture = n39_policy_pick_combat(nation);
            }
            if (in_child && eff_posture == 0 && (native39_mcts_playout_rand() % 100u) < 15u) {
                eff_posture = 1 + (int)(native39_mcts_playout_rand() % 3u);
            }
            /* Endgame Cleanup: once ALL King REF reserves have landed (ref_res == 0) and we have
             * >=5 garrison units (or Foreign Intervention fired with >=3 units!), never stay trapped
             * in passive Fortify (1) or Reinforce (3) — switch to Sortie (2) to win the War! */
            if (indep_war && (eff_posture == 1 || eff_posture == 3) && !damaged &&
                (at_col_mil >= 5 || (((g_dos_ds[0x5382u] & 0x02u) != 0u) && at_col_mil >= 3))) {
                int ref_res_chk = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                  rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                  rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                if (ref_res_chk <= 0) eff_posture = 2;
            }

            /* Posture 1 = FORTIFY: retreat into nearest colony & fortify */
            if (eff_posture == 1) {
                /* Peacetime Multi-Colony Garrisoning: if our primary colony already has >=3 defenders,
                 * dispatch excess military units to any undefended secondary colony so 4-10 colony
                 * empires never lose outposts to native/European raids! */
                if (!indep_war && in_prim_col && at_col_mil >= 3 && s_same_unit_steps < 2) {
                    int ci_g, ccnt_g = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
                    int best_gx = -1, best_gy = -1, best_gd = 9999;
                    if (ccnt_g > 50) ccnt_g = 50;
                    for (ci_g = 0; ci_g < ccnt_g; ++ci_g) {
                        const uint8_t *cg = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci_g * COLONY_STRIDE;
                        if (ci_g == prim_col || (int8_t)cg[0x1F] <= 0 || (int)cg[0x1A] != nation) continue;
                        {
                            int gmil = 0, ui_g;
                            for (ui_g = 0; ui_g < (int)unit_count && ui_g < 300; ++ui_g) {
                                const uint8_t *gu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_g * UNIT_STRIDE;
                                if ((int)(gu[3] & 0x0Fu) == nation && n39_is_military_type(gu[2]) &&
                                    (int)gu[0] == (int)cg[0] && (int)gu[1] == (int)cg[1]) gmil++;
                            }
                            if (gmil == 0) {
                                int d = abs((int)cg[0] - ux) + abs((int)cg[1] - uy);
                                if (d < best_gd) { best_gd = d; best_gx = (int)cg[0]; best_gy = (int)cg[1]; }
                            }
                        }
                    }
                    if (best_gx >= 0) {
                        int sdx = 0, sdy = 0;
                        if (n39_bfs_next_land_step(terr, w, h, ux, uy, best_gx, best_gy, nation, 0, &sdx, &sdy)) {
                            *out_key = n39_dir_to_key(sdx, sdy);
                            return 1;
                        }
                    }
                }
                if (!in_any_col && near_col_d < 9999) {
                    int sdx = 0, sdy = 0;
                    if (n39_bfs_next_land_step(terr, w, h, ux, uy, near_cx, near_cy, nation, 0, &sdx, &sdy)) {
                        *out_key = n39_dir_to_key(sdx, sdy);
                        return 1;
                    }
                }
                if (indep_war && in_prim_col && utype != 11u) {
                    int fort_p1 = 0, ui_p1;
                    for (ui_p1 = 0; ui_p1 < (int)unit_count && ui_p1 < 300; ++ui_p1) {
                        const uint8_t *au = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_p1 * UNIT_STRIDE;
                        if (ui_p1 != active_u && (int)(au[3] & 0x0Fu) == nation &&
                            (int)au[0] == cx && (int)au[1] == cy &&
                            n39_is_military_type(au[2]) && (au[8] == 5u || au[8] == 6u)) fort_p1++;
                    }
                    if (fort_p1 >= 6) {
                        *out_key = K_SPACE;
                        return 1;
                    }
                }
                *out_key = (eff_posture == 2) ? K_SPACE : (uint16_t)'f';
                return 1;
            }

            /* Posture 3 = REINFORCE: march toward primary / threatened colony */
            if (eff_posture == 3 && prim_col >= 0) {
                int tx_col = cx, ty_col = cy;
                /* Check if any other own colony has hostile units nearby and fewer defenders */
                int ccnt = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu), ci;
                if (ccnt > 50) ccnt = 50;
                for (ci = 0; ci < ccnt; ++ci) {
                    const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
                    if ((int8_t)cc[0x1F] <= 0 || (int)cc[0x1A] != nation) continue;
                    for (i = 0; i < (int)unit_count && i < 300; ++i) {
                        const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                        if (n39_is_hostile_unit(eu, nation, indep_war, king_nation) &&
                            abs((int)eu[0] - (int)cc[0]) <= 3 && abs((int)eu[1] - (int)cc[1]) <= 3) {
                            tx_col = (int)cc[0];
                            ty_col = (int)cc[1];
                            break;
                        }
                    }
                }
                if (ux != tx_col || uy != ty_col) {
                    int sdx = 0, sdy = 0;
                    if (n39_bfs_next_land_step(terr, w, h, ux, uy, tx_col, ty_col, nation, 0, &sdx, &sdy)) {
                        *out_key = n39_dir_to_key(sdx, sdy);
                        return 1;
                    }
                }
                *out_key = (uint16_t)'f';
                return 1;
            }

            /* Posture 2 = SORTIE (or active War of Independence combat): attack adjacent / hunt hostile */
            if (eff_posture == 2 || (indep_war && king_nation >= 0)) {
                int best_dx = 0, best_dy = 0, best_prio = -1;
                for (i = 0; i < (int)unit_count && i < 300; ++i) {
                    const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                    if (!n39_is_hostile_unit(eu, nation, indep_war, king_nation)) continue;
                    {
                        int dx = (int)eu[0] - ux;
                        int dy = (int)eu[1] - uy;
                        if (abs(dx) <= 1 && abs(dy) <= 1 && (dx || dy)) {
                            int prio = (eu[2] == 11 ? 30 : (eu[2] == 7 ? 20 : 12));
                            if (eu[4] & 0x08u) prio += 15;
                            if (prio > best_prio) {
                                best_prio = prio;
                                best_dx = dx;
                                best_dy = dy;
                            }
                        }
                    }
                }
                {
                    const Native39Weights *W = n39_weights();
                    int ref_res = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                  rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                  rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                    int ref_land_cnt = 0, ui_r;
                    for (ui_r = 0; ui_r < (int)unit_count && ui_r < 300; ++ui_r) {
                        const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_r * UNIT_STRIDE;
                        if (indep_war && king_nation >= 0 && (int)(eu[3] & 0x0Fu) == (int)king_nation &&
                            (eu[2] == 6 || eu[2] == 8 || eu[2] == 11) &&
                            !n39_tile_is_ocean(terr, w, h, (int)eu[0], (int)eu[1])) {
                            ref_land_cnt++;
                        }
                    }
                    /* 0. GRANDMASTER DRAGOON / CONTINENTAL CAVALRY HIT-AND-RUN:
                     * ONLY while King REF reserves are still landing (ref_res > 0)! If a Dragoon/Cavalry
                     * just stepped out of our Fortress to kill a REF unit, IMMEDIATELY retreat back inside
                     * the Fortress on the same turn so it's untouchable! Once ref_res <= 0, DO NOT retreat —
                     * march out and finish the War! */
                    if (indep_war && (utype == 4u || utype == 7u) && !in_prim_col && prim_col >= 0 &&
                        ref_res > 0 && abs(ux - cx) <= 2 && abs(uy - cy) <= 2) {
                        int rdx = 0, rdy = 0;
                        if (n39_bfs_next_land_step(terr, w, h, ux, uy, cx, cy, nation, 0, &rdx, &rdy)) {
                            *out_key = n39_dir_to_key(rdx, rdy);
                            return 1;
                        }
                    }
                    /* 1. SIEGE-BREAKING COUNTERATTACK (controlled by NN COMBAT_POSTURE head!):
                     *   - Posture 2 (Sortie): attack ANY adjacent REF unit (stack>=1) when at_col_mil>=2!
                     *   - Posture 0 (Balanced): attack adjacent REF if stack>=2, OR at_col_mil>=5, OR ref_land<=mil+2!
                     *   - Posture 1 (Fortify): handled earlier (100% fortified defense). */
                    if (best_prio > 0 && !damaged) {
                        int tx_a = ux + best_dx, ty_a = uy + best_dy;
                        /* Artillery (utype==11) has a massive -75% open-field penalty in 1994 Colonization
                         * (1.75 attack in open field vs 17.5 defense fortified inside a Fortress!).
                         * NEVER march Artillery out of a Fortress into open terrain while REF reserves remain!
                         * Dragoons/Cavalry (4 MP) ONLY ambush flat open tiles (no Forest 0x08 / Hills 0x20)
                         * or damaged REF units while ref_res > 0; Soldiers hold the Fortress meat-grinder! */
                        int is_art = (utype == 11u);
                        int is_cav = (utype == 4u || utype == 7u);
                        uint8_t ta_atk = (terr && tx_a >= 0 && tx_a < w && ty_a >= 0 && ty_a < h) ? terr[ty_a * w + tx_a] : 0u;
                        int target_def_terrain = (((ta_atk & 0x28u) != 0u) || ((ta_atk & 0x1Fu) == 0x18u));
                        int target_is_king_col = (indep_war && king_nation >= 0 && n39_colony_at(tx_a, ty_a, (int)king_nation) >= 0);
                        int target_damaged = (best_prio >= 27); /* damaged bonus (+15) applied above */
                        if (!in_prim_col ||
                            target_is_king_col ||
                            (is_cav && at_col_mil >= 4 && (!target_def_terrain || target_damaged || ref_res <= 0)) ||
                            (!is_art && !is_cav &&
                             ((ref_res <= 0 && ((eff_posture == 2 && at_col_mil >= 2) || at_col_mil >= 5)) ||
                              (at_col_mil >= 8 && (!target_def_terrain || target_damaged)))) ||
                            (is_art && ref_res <= 0 && at_col_mil >= 3 && ref_land_cnt <= 24)) {
                            *out_key = n39_dir_to_key(best_dx, best_dy);
                            return 1;
                        }
                    }
                    /* 2. OPEN-FIELD HUNT (Dragoons/Soldiers hunt REF; Artillery marches out to finish
                     * King colonies or final stragglers once King REF reserves hit 0!) */
                    {
                        int is_art = (utype == 11u);
                        int interv_on = ((g_dos_ds[0x5382u] & 0x02u) != 0u) ? 1 : 0;
                        int safe_to_march = (indep_war && ref_res <= 0 && ref_land_cnt > 0 &&
                                             ((!is_art && (ref_land_cnt <= mil_cnt + 6 || at_col_mil >= 3 || interv_on)) ||
                                              (is_art && ((interv_on && at_col_mil >= 3 && ref_land_cnt <= 16) ||
                                                          (at_col_mil >= 4 &&
                                                           (ref_land_cnt <= mil_cnt + (interv_on ? 12 : 4) || ref_land_cnt <= (interv_on ? 24 : 14)))))));
                        /* Dragoons & Continental Cavalry (4 MP!) can sortie up to dist==2 from our Fortress,
                         * kill a landed REF unit, and retreat back into the Fortress on the SAME turn! */
                        int cav_raid_d = (indep_war && (utype == 4u || utype == 7u) && in_prim_col &&
                                          !damaged && at_col_mil >= 5) ? 3 : 0;
                        int max_hunt_d = safe_to_march ? 999 :
                                         ((!is_art && ref_res <= 0 && eff_posture == 2 && (!in_prim_col || at_col_mil >= 4)) ? 20 :
                                          ((!is_art && ref_res <= 0 && (double)at_col_mil >= W->war_hunt_mil && (!in_prim_col || at_col_mil >= 5)) ? 14 : cav_raid_d));
                        if (!damaged && max_hunt_d > 0 && (!in_prim_col || at_col_mil >= 4 || (ref_res <= 0 && ref_land_cnt <= mil_cnt && at_col_mil >= 2))) {
                        int near_tx = -1, near_ty = -1, best_d = max_hunt_d, found_ref = 0;
                        for (i = 0; i < (int)unit_count && i < 300; ++i) {
                            const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                            int is_ref = (indep_war && king_nation >= 0 && (int)(eu[3] & 0x0Fu) == (int)king_nation);
                            if (!n39_is_hostile_unit(eu, nation, indep_war, king_nation)) continue;
                            if (n39_tile_is_ocean(terr, w, h, (int)eu[0], (int)eu[1])) continue;
                            if (ref_res > 0 && in_prim_col) {
                                uint8_t et = terr[(int)eu[1] * w + (int)eu[0]];
                                if (((et & 0x28u) != 0u || (et & 0x1Fu) == 0x18u) && !(eu[4] & 0x08u)) continue;
                            }
                            if (found_ref && !is_ref) continue;
                            {
                                int d = abs((int)eu[0] - ux) + abs((int)eu[1] - uy);
                                if ((is_ref && !found_ref && d < max_hunt_d) || d < best_d) {
                                    best_d = d;
                                    near_tx = (int)eu[0];
                                    near_ty = (int)eu[1];
                                    if (is_ref) found_ref = 1;
                                }
                            }
                        }
                        /* Also recapture any King-owned colony during War of Independence! */
                        if (near_tx < 0 && indep_war && king_nation >= 0) {
                            int ccnt_k = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu), cik;
                            if (ccnt_k > 50) ccnt_k = 50;
                            for (cik = 0; cik < ccnt_k; ++cik) {
                                const uint8_t *kc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)cik * COLONY_STRIDE;
                                if ((int8_t)kc[0x1F] > 0 && (int)kc[0x1A] == (int)king_nation) {
                                    int d = abs((int)kc[0] - ux) + abs((int)kc[1] - uy);
                                    if (d < best_d) {
                                        best_d = d;
                                        near_tx = (int)kc[0];
                                        near_ty = (int)kc[1];
                                    }
                                }
                            }
                        }
                        if (near_tx >= 0) {
                            int sdx = 0, sdy = 0;
                            if (n39_bfs_next_land_step(terr, w, h, ux, uy, near_tx, near_ty, nation, 1, &sdx, &sdy)) {
                                *out_key = n39_dir_to_key(sdx, sdy);
                                return 1;
                            }
                        }
                    }
                }
                }
                /* Peacetime Multi-Colony Garrisoning: if our primary colony already has >=3 defenders,
                 * dispatch excess military units to any undefended secondary colony so 4-10 colony
                 * empires never lose outposts to native/European raids! */
                if (!indep_war && in_prim_col && at_col_mil >= 3 && s_same_unit_steps < 2) {
                    int ci_g, ccnt_g = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
                    int best_gx = -1, best_gy = -1, best_gd = 9999;
                    if (ccnt_g > 50) ccnt_g = 50;
                    for (ci_g = 0; ci_g < ccnt_g; ++ci_g) {
                        const uint8_t *cg = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci_g * COLONY_STRIDE;
                        if (ci_g == prim_col || (int8_t)cg[0x1F] <= 0 || (int)cg[0x1A] != nation) continue;
                        {
                            int gmil = 0, ui_g;
                            for (ui_g = 0; ui_g < (int)unit_count && ui_g < 300; ++ui_g) {
                                const uint8_t *gu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_g * UNIT_STRIDE;
                                if ((int)(gu[3] & 0x0Fu) == nation && n39_is_military_type(gu[2]) &&
                                    (int)gu[0] == (int)cg[0] && (int)gu[1] == (int)cg[1]) gmil++;
                            }
                            if (gmil == 0) {
                                int d = abs((int)cg[0] - ux) + abs((int)cg[1] - uy);
                                if (d < best_gd) { best_gd = d; best_gx = (int)cg[0]; best_gy = (int)cg[1]; }
                            }
                        }
                    }
                    if (best_gx >= 0) {
                        int sdx = 0, sdy = 0;
                        if (n39_bfs_next_land_step(terr, w, h, ux, uy, best_gx, best_gy, nation, 0, &sdx, &sdy)) {
                            *out_key = n39_dir_to_key(sdx, sdy);
                            return 1;
                        }
                    }
                }
                if (!in_any_col && near_col_d < 9999) {
                    int sdx = 0, sdy = 0;
                    if (n39_bfs_next_land_step(terr, w, h, ux, uy, near_cx, near_cy, nation, 0, &sdx, &sdy)) {
                        *out_key = n39_dir_to_key(sdx, sdy);
                        return 1;
                    }
                }
                /* Keep ALL Artillery & Soldiers FORTIFIED ('f') while King REF reserves remain (ref_res > 0)
                 * for the +50% Fortress meat-grinder! Once ALL King reserves have landed (ref_res <= 0)
                 * and Foreign Intervention fired (Int==1) or we outnumber/match the remaining REF,
                 * keep 4 core defenders fortified and leave ALL excess units (#5+) AWAKE (K_SPACE) to sweep! */
                if (indep_war && at_col_mil >= 2) {
                    int ref_res_k = rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                                    rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                                    rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
                    int interv_k = ((g_dos_ds[0x5382u] & 0x02u) != 0u) ? 1 : 0;
                    if (!damaged && (utype == 4u || utype == 7u)) {
                        *out_key = K_SPACE;
                        return 1;
                    }
                    {
                        int fort_here = 0, awake_other = 0, ui_a;
                        for (ui_a = 0; ui_a < (int)unit_count && ui_a < 300; ++ui_a) {
                            const uint8_t *au = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_a * UNIT_STRIDE;
                            if (ui_a != active_u && (int)(au[3] & 0x0Fu) == nation && (int)au[0] == cx && (int)au[1] == cy &&
                                n39_is_military_type(au[2])) {
                                if (au[8] == 5u || au[8] == 6u) fort_here++;
                                else awake_other++;
                            }
                        }
                        if (awake_other == 0 ||
                            (!damaged && utype != 11u && fort_here >= 6) ||
                            (!damaged && ref_res_k <= 0 && utype != 11u && fort_here >= 2) ||
                            (!damaged && ref_res_k <= 0 && fort_here >= 4 && (interv_k || at_col_mil >= 10))) {
                            *out_key = K_SPACE;
                            return 1;
                        }
                    }
                }
                *out_key = (uint16_t)'f';
                return 1;
            }
        }

        /* 3. Pre-war Military / Garrison units: walk into nearest/primary colony and FORTIFY ('f')
         * for the +50% defense bonus! Only Dragoons stay awake once Rebel>=45% and at_col_mil>=5. */
        if (prim_col >= 0) {
            int here_col = n39_colony_at(ux, uy, nation);
            if (here_col >= 0) {
                const Native39Weights *W = n39_weights();
                const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)here_col * COLONY_STRIDE;
                int pop = (int8_t)c[0x1F];
                int th_w = 0, i;
                int focus = n39_policy_pick_colonist_focus(nation);
                int target_th = (focus == 0) ? ((pop >= 4) ? 3 : ((pop >= 3) ? 2 : 1)) :
                                (focus == 1) ? ((fathers < 6 || pop >= 5) ? 1 : 0) :
                                (focus == 2) ? ((fathers < 5 && pop >= 2) ? 1 : 0) :
                                (((double)pop >= W->th_pop3_thresh) ? 3 : (((double)pop >= W->th_pop2_thresh) ? 2 : 1));
                for (i = 0; i < pop && i < 32; ++i) {
                    if (c[0x20u + (uint32_t)i] == 17u) th_w++;
                }
                int b_cur_l = (int)(int8_t)c[0x94u];
                int b_done_l = (b_cur_l < 0) || (b_cur_l < 42 && (c[0x84u + (uint32_t)(b_cur_l >> 3)] & (1u << (b_cur_l & 7))) != 0);
                int b_rush_l = (pop >= 3 && gold >= 350 && !b_done_l &&
                                (b_cur_l <= 2 || b_cur_l == 18 || b_cur_l == 19 || b_cur_l == 20 || b_cur_l == 36));
                int need_def_enter = ((b_done_l || b_rush_l ||
                                       (pop >= 3 && ((c[0x84u] & 0x06u) == 0u) && (b_cur_l > 2 || gold >= 400))) &&
                                      (int)turn >= s_last_colony_turn + 3);
                if (((th_w == 0 && pop > 0) ||
                     (th_w < target_th && pop >= th_w + 2 && (int)turn >= s_last_colony_turn + 6) ||
                     need_def_enter) &&
                    s_last_colony_turn != (int)turn) {
                    *out_key = K_ENTER;
                    return 1;
                }
                /* Peacetime Multi-Colony Coastal Garrisoning (ms==5/6): if Capital has >=5 defenders,
                 * send excess defenders to any undefended secondary colony (especially coastal ones)! */
                if (!indep_war && here_col == prim_col && at_col_mil >= 5 && s_same_unit_steps < 2 &&
                    (g_dos_ds[0x53A6u] >= 4u && n39_active_macro_strat() >= 1)) {
                    int ci_g, ccnt_g = (int)rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
                    int best_gx = -1, best_gy = -1, best_gd = 9999;
                    if (ccnt_g > 50) ccnt_g = 50;
                    for (ci_g = 0; ci_g < ccnt_g; ++ci_g) {
                        const uint8_t *cg = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci_g * COLONY_STRIDE;
                        int gmil = 0, ui_g, want_g = 1, odx, ody, is_coast = 0;
                        if (ci_g == prim_col || (int8_t)cg[0x1F] <= 0 || (int)cg[0x1A] != nation) continue;
                        for (ody = -1; ody <= 1; ++ody)
                            for (odx = -1; odx <= 1; ++odx)
                                if ((odx || ody) && n39_tile_is_ocean(terr, w, h, (int)cg[0] + odx, (int)cg[1] + ody)) is_coast = 1;
                        want_g = (is_coast && at_col_mil >= 10) ? 2 : 1;
                        for (ui_g = 0; ui_g < (int)unit_count && ui_g < 300; ++ui_g) {
                            const uint8_t *gu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_g * UNIT_STRIDE;
                            if ((int)(gu[3] & 0x0Fu) == nation && n39_is_military_type(gu[2]) &&
                                (int)gu[0] == (int)cg[0] && (int)gu[1] == (int)cg[1]) gmil++;
                        }
                        if (gmil < want_g) {
                            int d = abs((int)cg[0] - ux) + abs((int)cg[1] - uy) - (is_coast ? 8 : 0);
                            if (d < best_gd) { best_gd = d; best_gx = (int)cg[0]; best_gy = (int)cg[1]; }
                        }
                    }
                    if (best_gx >= 0) {
                        int sdx = 0, sdy = 0;
                        if (n39_bfs_next_land_step(terr, w, h, ux, uy, best_gx, best_gy, nation, 0, &sdx, &sdy)) {
                            *out_key = n39_dir_to_key(sdx, sdy);
                            return 1;
                        }
                    }
                }
                /* Keep 1 unit awake in EVERY garrisoned colony (and keep Dragoons awake after 1680)
                 * so no colony's army ever enters a permanent fortified coma when War starts! */
                int need_wake_for_bld = (!indep_war && here_col == prim_col && pop >= 3 &&
                                         ((c[0x84u] & 0x06u) == 0u || (pop >= 8 && (c[0x84u] & 0x04u) == 0u)));
                if ((rebel_pct >= 45u && at_col_mil >= 5) || need_wake_for_bld ||
                    (utype == 4u && year >= 1680u && at_col_mil >= 4) ||
                    (here_col >= 0 && year >= 1660u)) {
                    if (utype == 4u && ((rebel_pct >= 45u && at_col_mil >= 5) || (year >= 1680u && at_col_mil >= 4))) {
                        *out_key = K_SPACE;
                        return 1;
                    }
                    {
                        int awake_pre = 0, fort_pre = 0, ui_a;
                        for (ui_a = 0; ui_a < (int)unit_count && ui_a < 300; ++ui_a) {
                            const uint8_t *au = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui_a * UNIT_STRIDE;
                            if (ui_a != active_u && (int)(au[3] & 0x0Fu) == nation &&
                                (int)au[0] == (int)c[0] && (int)au[1] == (int)c[1] &&
                                n39_is_military_type(au[2])) {
                                if (au[8] == 5u || au[8] == 6u) fort_pre++;
                                else awake_pre++;
                            }
                        }
                        if (awake_pre == 0 || (utype != 11u && fort_pre >= 4 && year >= 1660u)) {
                            *out_key = K_SPACE;
                            return 1;
                        }
                    }
                }
                *out_key = (uint16_t)'f';
                return 1;
            }
            {
                int sdx = 0, sdy = 0;
                int gx = (near_col_d < 9999) ? near_cx : cx;
                int gy = (near_col_d < 9999) ? near_cy : cy;
                if (n39_bfs_next_land_step(terr, w, h, ux, uy, gx, gy, nation, 0, &sdx, &sdy)) {
                    *out_key = n39_dir_to_key(sdx, sdy);
                    return 1;
                }
            }
        }

        *out_key = (uint16_t)'f';
        return 1;
    }
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Per-Unit Automation Modes (100% read-only observer + UI-legal inputs):
 *   1 = Auto-Shuttle Europe (Ctrl+E, active ship)
 *   2 = Auto-Pioneer        (Ctrl+P, active pioneer)
 *   3 = Auto-Explore        (Ctrl+X, active scout/ship/land unit)
 * Any manual key/click while an automated unit is active cancels immediately.
 * ═══════════════════════════════════════════════════════════════════════════ */
#define DS_MAP_LAYER_B_FAR   0x0160u /* Layer B: improvements (0x08=road, 0x40=plowed) */
#define DS_MAP_LAYER_D_FAR   0x0168u /* Layer D: visibility ((1 << (4+nation)) = explored) */
#define DS_NATION_DIP_BASE   0x883Cu /* Nation[n] diplomacy bytes: 0x20=contact, 0x40=peace */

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

static const uint8_t *uauto_get_layer_b_ptr(void) {
    return (const uint8_t *)dos_hal_read_far_slot(DS_MAP_LAYER_B_FAR);
}

static const uint8_t *uauto_get_layer_d_ptr(void) {
    return (const uint8_t *)dos_hal_read_far_slot(DS_MAP_LAYER_D_FAR);
}

static int uauto_native_is_hostile(int nation, int tribe_nation) {
    uint8_t dip;
    if (nation < 0 || nation >= 4 || tribe_nation < 4 || tribe_nation >= 12) return 0;
    dip = g_dos_ds[DS_NATION_DIP_BASE + (uint32_t)nation * NATION_STRIDE + (uint32_t)tribe_nation];
    /* Contacted (0x20) and NOT at peace (!0x40) => at war with this tribe */
    return ((dip & 0x20u) != 0u && (dip & 0x40u) == 0u) ? 1 : 0;
}

static int uauto_tile_is_coastal(const uint8_t *terr, int w, int h, int x, int y) {
    int dx, dy;
    if (!terr || x < 1 || x >= w - 1 || y < 1 || y >= h - 1) return 0;
    for (dy = -1; dy <= 1; ++dy) {
        for (dx = -1; dx <= 1; ++dx) {
            if (!dx && !dy) continue;
            if (n39_is_ocean_tile(terr[(y + dy) * w + (x + dx)])) return 1;
        }
    }
    return 0;
}

static int uauto_find_nearest_coastal_colony(const uint8_t *terr, int w, int h, int x, int y,
                                             int nation, int min_sellable, int *out_cx, int *out_cy) {
    int count = (int)n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    int i, best = -1, best_d = 9999;
    if (count > 50) count = 50;
    for (i = 0; i < count; ++i) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
        if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
            int cx = (int)c[0x00], cy = (int)c[0x01];
            if (!uauto_tile_is_coastal(terr, w, h, cx, cy)) continue;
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

static uint16_t uauto_steer_land_toward(const uint8_t *terr, int w, int h, int ux, int uy,
                                        int tx, int ty, int nation) {
    int sdx = 0, sdy = 0;
    if (n39_bfs_next_land_step(terr, w, h, ux, uy, tx, ty, nation, 0, &sdx, &sdy)) {
        return n39_dir_to_key(sdx, sdy);
    }
    return K_SPACE;
}

static const char *uauto_mode_name(int mode) {
    switch (mode) {
        case UNIT_AUTO_SHUTTLE_EU: return "Shuttle-EU";
        case UNIT_AUTO_PIONEER:    return "Pioneer";
        case UNIT_AUTO_EXPLORE:    return "Explore";
        default: return "";
    }
}

static void uauto_prune_stale(void) {
    int ucount = (int)n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int nation = n39_human_nation();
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
    int16_t active_u = n39_rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    uint16_t unit_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int nation = n39_human_nation();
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
        if (mode == UNIT_AUTO_SHUTTLE_EU && !n39_is_ship_type(utype)) {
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
    int16_t active_u = n39_rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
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
    int16_t active_u = n39_rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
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
    int in_purchase = 0, in_recruit = 0, in_col_buy = 0;
    Native39Screen scr;
    int nation;
    int16_t active_u;
    uint16_t active_nat, unit_count, turn;
    int mode;

    *out_kind = 0;
    *out_key = 0;
    *out_x1 = *out_y1 = *out_x2 = *out_y2 = 0;

    uauto_prune_stale();
    scr = detect_screen(&caller_sym, &in_purchase, &in_recruit, &in_col_buy, NULL, NULL);
    if (scr == SCR_PRE_GAME) return 0;

    nation = n39_human_nation();
    active_u = n39_rd16s(g_dos_ds + DS_HEAD_BASE + 0x22u);
    active_nat = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x24u);
    unit_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    turn = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);

    /* Handle sub-screens ONLY when opened by our own per-unit automation! */
    if (scr == SCR_EUROPE && s_uauto_context == UNIT_AUTO_SHUTTLE_EU) {
        int free_holds = 0, cargo_holds = 0, passengers = 0;
        int eu_ship = find_europe_port_ship(nation, &free_holds, &cargo_holds, &passengers);
        int dock_cnt = (int)n39_rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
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
        const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
        const uint8_t *layer_b = uauto_get_layer_b_ptr();
        const uint8_t *layer_d = uauto_get_layer_d_ptr();
        if (!terr) return 0;

        /* ── Mode 1: Auto-Shuttle Europe (ships) ── */
        if (mode == UNIT_AUTO_SHUTTLE_EU) {
            int here_col = n39_colony_at(ux, uy, nation);
            int has_pass = 0, i;
            int ccx = -1, ccy = -1, near_col;
            if (!n39_is_ship_type(utype)) {
                s_uauto_mode[active_u] = UNIT_AUTO_NONE;
                return 0;
            }
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !n39_is_ship_type(pu[2]) && (pu[3] & 0x0Fu) == (uint8_t)nation &&
                    (int)pu[0] == ux && (int)pu[1] == uy && (here_col < 0 || pu[8] == 2u)) {
                    has_pass = 1;
                    break;
                }
            }
            near_col = uauto_find_nearest_coastal_colony(terr, w, h, ux, uy, nation, 0, &ccx, &ccy);
            if (has_pass && near_col >= 0) {
                if (here_col >= 0) {
                    *out_key = (uint16_t)'u';
                    return 1;
                }
                *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, ccx, ccy, 1, nation);
                return 1;
            }
            if (here_col >= 0 && (int)u[0x0C] < n39_ship_hold_capacity(utype) &&
                colony_sellable_stock(here_col) >= 40 && s_uauto_last_col_turn != (int)turn) {
                s_uauto_context = UNIT_AUTO_SHUTTLE_EU;
                *out_key = K_ENTER;
                return 1;
            }
            if (u[0x0C] > 0 || count_europe_dock_units(nation) > 0) {
                if (n39_is_high_seas_tile(terr[uy * w + ux])) {
                    s_uauto_context = UNIT_AUTO_SHUTTLE_EU;
                    s_uauto_pending_sail_eu = 1;
                    *out_key = K_ALT_O;
                    return 1;
                }
                *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, w - 2, uy, 0, nation);
                return 1;
            }
            /* Otherwise sail to nearest coastal colony with sellable stock >= 40 */
            {
                int lcx = -1, lcy = -1;
                int lcol = uauto_find_nearest_coastal_colony(terr, w, h, ux, uy, nation, 40, &lcx, &lcy);
                if (lcol >= 0 && (ux != lcx || uy != lcy)) {
                    *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, lcx, lcy, 1, nation);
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
                int cdist = n39_nearest_colony_dist(ux, uy, nation, NULL, NULL);
                /* If already on a tile near our colony that needs work, start work! */
                if (cdist <= 2 && (ta & 0x1Fu) != 0x18u) {
                    if (n39_colony_at(ux, uy, nation) < 0) {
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
                            if (!n39_tile_is_land(terr, w, h, x, y)) continue;
                            a = terr[y * w + x];
                            if ((a & 0x1Fu) == 0x18u) continue;
                            if (n39_foreign_unit_or_tribe_at(x, y, nation)) continue;
                            cd = n39_nearest_colony_dist(x, y, nation, NULL, NULL);
                            if (cd > 2) continue;
                            b = layer_b[y * w + x];
                            if ((n39_colony_at(x, y, nation) < 0 && ((a & 0x08u) != 0u || (b & 0x40u) == 0u)) ||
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
                        *out_key = uauto_steer_land_toward(terr, w, h, ux, uy, tx, ty, nation);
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
            if (n39_is_ship_type(utype)) {
                int tx = -1, ty = -1, best_d = 9999, x, y;
                if (layer_d) {
                    for (y = 2; y < h - 2; ++y) {
                        for (x = 2; x < w - 2; ++x) {
                            if (!n39_tile_is_ocean(terr, w, h, x, y)) continue;
                            if ((layer_d[y * w + x] & vis_bit) == 0u) {
                                int d = abs(x - ux) + abs(y - uy);
                                if (d < best_d) { best_d = d; tx = x; ty = y; }
                            }
                        }
                    }
                }
                if (tx >= 0) {
                    *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, tx, ty, 0, nation);
                    return 1;
                }
                *out_key = K_SPACE;
                return 1;
            }
            /* Land explorer: prioritize nearest unvisited peaceful native village! */
            {
                int tcount = (int)n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
                int tx = -1, ty = -1, best_d = 9999, i;
                if (tcount > 71) tcount = 71;
                for (i = 0; i < tcount; ++i) {
                    const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
                    if (tr[4] == 0) continue;
                    if ((tr[3] & 0x80u) != 0u) continue; /* Already visited! */
                    if (uauto_native_is_hostile(nation, (int)tr[2])) continue;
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
                        *out_key = n39_dir_to_key(dx, dy);
                        return 1;
                    }
                    *out_key = uauto_steer_land_toward(terr, w, h, ux, uy, tx, ty, nation);
                    return 1;
                }
            }
            /* Otherwise explore nearest fogged land tile */
            if (layer_d) {
                int tx = -1, ty = -1, best_d = 9999, x, y;
                for (y = 2; y < h - 2; ++y) {
                    for (x = 2; x < w - 2; ++x) {
                        if (!n39_tile_is_land(terr, w, h, x, y)) continue;
                        if ((terr[y * w + x] & 0x1Fu) == 0x18u) continue;
                        if ((layer_d[y * w + x] & vis_bit) == 0u) {
                            int d = abs(x - ux) + abs(y - uy);
                            if (d < best_d) { best_d = d; tx = x; ty = y; }
                        }
                    }
                }
                if (tx >= 0) {
                    *out_key = uauto_steer_land_toward(terr, w, h, ux, uy, tx, ty, nation);
                    return 1;
                }
            }
            *out_key = K_SPACE;
            return 1;
        }
    }
    return 0;
}
