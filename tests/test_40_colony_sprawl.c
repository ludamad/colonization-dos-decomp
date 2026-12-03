/* 40-Colony Sprawl Economic & Trade Route Stress Test (Native 37-Module Engine)
 *
 * Tests against the REAL compiled 1994 Colonization C99 engine (with COL_PATCH_ALL):
 *   1. Single-colony vs All-colony auto-route wiring (ovl02_autowire_trade_routes_for_colony)
 *   2. Extended trade route capacity (> 12 vanilla cap, up to 64 routes)
 *   3. Save/Load persistence of > 12 routes + unit route assignments ("CR64" trailer)
 *   4. Extended per-nation unit cap (> 200 vanilla cap, up to 254 per nation)
 *   5. 25-turn full-engine economic simulation comparing:
 *        - Baseline (40 colonies, NO auto-routes)
 *        - Auto-Wired Sprawl (24 Feeders -> 10 Factory Hubs -> 3 Custom House Ports + 3 Sea Ports -> Europe)
 *      measuring real colony production, raw-input ferrying, manufactured output,
 *      Custom House sales, Europe ship sales, and net treasury gold growth.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <execinfo.h>
#include <unistd.h>
#include "dos_hal.h"

static void segv_handler(int sig) {
    void *bt[24];
    int n = backtrace(bt, 24);
    fprintf(stderr, "\n[CRASH] signal %d:\n", sig);
    backtrace_symbols_fd(bt, n, 2);
    _exit(128 + sig);
}
#define rand col_game_rand
#include "overlay_stubs.h"
#undef rand
extern int16_t read_save_game(uint8_t *filename);
extern int16_t save_game_to_slot(int16_t slot);
extern int16_t create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y);
extern int16_t get_unit_field15_lo(int16_t unit_index);
extern int16_t set_unit_field15_lo(int16_t unit_index, int16_t value);
extern int16_t get_unit_field15_hi(int16_t unit_index);
extern int16_t set_unit_field15_hi(int16_t unit_index, int16_t value);
extern int16_t ovl02_autowire_trade_routes_for_colony(int16_t only_colony);
extern int16_t ovl02_autowire_trade_routes(void);
extern void ovl03_process_colony_turn(int16_t colony);
extern void advance_trade_route(int16_t unit_index, int16_t force_destination);
extern void advance_goto_order(int16_t unit_index);
extern void tick_ocean_transit(int16_t source_offset, int16_t target_offset);
extern int16_t ovl02_selected_colony_offset;
extern int8_t col_patch_unit_route[600];
extern uint8_t col_patch_unit_route_inited;
extern uint8_t col_patch_unit_auto[600];
extern void col_patch_toggle_unit_auto(int16_t unit_index, int16_t mode);

static uint8_t *seg_ptr(uint16_t seg, uint16_t off) {
    return g_dos_ram + ((uint32_t)seg << 4) + (uint32_t)off;
}

static int32_t get_gold(int nation) {
    return (int32_t)get_colony_treasury((int16_t)nation);
}

static void set_gold(int nation, int32_t v) {
    int32_t cur = get_gold(nation);
    update_nation_treasury((int16_t)nation, (int16_t)(v - cur), 0);
}

/* Map plane helpers (DS:0x015C = terrain, 0x0160 = flags, 0x0164 = owner, 0x0168 = vis) */
static uint8_t *map_plane_ptr(uint16_t ds_off) {
    uint16_t off = (uint16_t)(g_dos_ds[ds_off] | ((uint16_t)g_dos_ds[ds_off + 1u] << 8));
    uint16_t seg = (uint16_t)(g_dos_ds[ds_off + 2u] | ((uint16_t)g_dos_ds[ds_off + 3u] << 8));
    return seg_ptr(seg, off);
}

static uint16_t get_map_w(void) {
    return (uint16_t)(g_dos_ds[0x853Au] | ((uint16_t)g_dos_ds[0x853Bu] << 8));
}

static uint16_t get_map_h(void) {
    return (uint16_t)(g_dos_ds[0x853Cu] | ((uint16_t)g_dos_ds[0x853Du] << 8));
}

static void set_building(struct Colony *c, int b) {
    c->buildings[b >> 3] |= (uint8_t)(1u << (b & 7));
}

typedef struct {
    int32_t start_gold;
    int32_t end_gold;
    int32_t gold_gained;
    int32_t raw_in_hubs_end;
    int32_t mfg_in_ports_end;
    int32_t total_mfg_stock_end;
    int32_t total_raw_stock_end;
    int32_t routes_created;
    int32_t wagons_assigned;
    int32_t ships_assigned;
    int32_t europe_trips_completed;
} EconMetrics;

static void build_40_colony_sprawl(int nation) {
    uint16_t mw = get_map_w();
    uint16_t mh = get_map_h();
    uint8_t *p_terr = map_plane_ptr(0x015Cu);
    uint8_t *p_flag = map_plane_ptr(0x0160u);
    uint8_t *p_own  = map_plane_ptr(0x0164u);
    uint8_t *p_vis  = map_plane_ptr(0x0168u);
    int x, y, i, k;

    /* Reset colonies, units, tribes, routes, and player treasury to a clean benchmark state */
    colony_count = 0;
    unit_count = 0;
    trade_route_count = 0;
    g_dos_ds[0x53A0u] = 0; g_dos_ds[0x53A1u] = 0; /* tribe_count = 0 (clear MEMDUMP villages) */
    memset(g_dos_ds + 0x54ECu, 0, 71u * 18u);
    memset(Colony, 0, sizeof(struct Colony) * 50u);
    memset(Unit, 0, sizeof(struct Unit) * 300u);
    for (i = 0; i < 300; ++i) {
        Unit[i].next_unit_idx = -1;
        Unit[i].prev_unit_idx = -1;
    }
    memset(seg_ptr(0x1B22u, 0), 0, 64u * 74u);
    for (i = 0; i < 300; ++i) col_patch_unit_route[i] = -1;
    col_patch_unit_route_inited = 1;
    /* Open all 8 directional coarse-grid edges in DS:0x85E8 (land) and DS:0x86F6 (ocean)
     * so ovl_19 pathfinding matches our freshly painted continent & ocean. */
    memset(g_dos_ds + 0x85E8u, 0xFF, 270u);
    memset(g_dos_ds + 0x86F6u, 0xFF, 270u);
    /* Clear per-nation unit counts at DS:0x8CFC */
    for (i = 0; i < 4; ++i) g_dos_ds[0x8CFCu + i] = 0;

    /* Give nation clean starting gold, human control, active nation = nation, and keep FF bells below threshold */
    set_gold(nation, 1000);
    g_dos_ds[0x5394u] = (uint8_t)nation; g_dos_ds[0x5395u] = 0; /* order_active_nation */
    g_dos_ds[0x540Eu + (uint32_t)nation * 52u + 0x31u] = 0; /* human controlled */
    g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x10u] = 0; /* liberty_bells_total = 0 */
    g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x11u] = 0;
    g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x12u] = 0xFFu; /* chosen father = -1 */
    g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x13u] = 0xFFu;
    g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x14u] = 25; /* all FFs recruited */

    /* Paint a clean, road-connected continent (x=4..36, y=4..66) + ocean/sea-lane east (x=37..54) */
    for (y = 2; y < (int)mh - 2; ++y) {
        for (x = 2; x < (int)mw - 2; ++x) {
            size_t idx = (size_t)y * mw + (size_t)x;
            /* Plane 3 (0x0168): exploration bitmask (explored by all 4 nations) */
            p_vis[idx] = 0xFFu;
            if (x >= 37) {
                /* Ocean (0x19) at x=37..40, High Seas / Europe lane (0x1A) at x=41+ */
                p_terr[idx] = (x >= 41) ? 0x1Au : 0x19u;
                p_flag[idx] = 0x00u;
                p_own[idx]  = 0xF1u; /* Plane 2 (0x0164): ocean region 1 (Atlantic!), unowned (0xF) */
            } else {
                /* Fertile land with roads (0x08) and plowed (0x40) so production & wagons thrive */
                static const uint8_t k_terr[5] = { 0x03u, 0x02u, 0x04u, 0x0Bu, 0x06u };
                p_terr[idx] = k_terr[(y / 3) % 5];
                p_flag[idx] = 0x48u; /* road (0x08) + plowed (0x40) */
                p_own[idx]  = (uint8_t)((nation << 4) | 0x01u); /* owner=nation, landmass region=1 */
            }
        }
    }

    /* ── 24 Feeder Colonies (indices 0..23): 4 columns (x=10,14,18,22) x 6 rows (y=8,17,26,35,44,53) ── */
    for (i = 0; i < 24; ++i) {
        int col_x = 10 + (i % 4) * 4;
        int col_y = 8 + (i / 4) * 9;
        struct Colony *c = &Colony[colony_count++];
        /* Cycle primary raw good: Sugar(1), Tobacco(2), Cotton(3), Furs(4), Ore(6) */
        static const uint8_t k_raw_occ[5] = { 1, 2, 3, 4, 6 };
        uint8_t raw_g = k_raw_occ[i % 5];

        c->x = (uint8_t)col_x;
        c->y = (uint8_t)col_y;
        snprintf((char *)c->name, sizeof(c->name), "Feed%02d", i + 1);
        c->nation = (uint8_t)nation;
        c->production_bonus_flags = 0x00u; /* inland */
        c->population = 4;
        /* Colonist 0: Farmer (food), Colonists 1..3: Raw producers */
        c->occupation[0] = 0; c->profession[0] = 0;
        for (k = 1; k < 4; ++k) {
            c->occupation[k] = raw_g;
            c->profession[k] = raw_g;
        }
        for (k = 0; k < 20; ++k) c->tiles[k] = -1;
        c->tiles[0] = 0; c->tiles[1] = 1; c->tiles[2] = 2; c->tiles[3] = 3;
        set_building(c, 12); /* Warehouse */
        c->storage_capacity_tier = 1;
        c->stock[0] = 100;      /* plenty of food */
        c->stock[raw_g] = 80;   /* initial raw output ready for pickup */
        c->aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x10u); /* Feeder role */

        p_flag[(size_t)col_y * mw + (size_t)col_x] |= 0x02u; /* colony tile bit */

        /* Station 1 idle Wagon Train at this Feeder */
        {
            int16_t u = create_unit(12, nation, col_x, col_y);
            if (u >= 0) Unit[u].order = 0;
        }
    }

    /* ── 10 Factory Hub Colonies (indices 24..33): x=28, y=7,13,19,25,31,37,43,49,55,61 ── */
    for (i = 0; i < 10; ++i) {
        int col_x = 28 + (i & 1) * 3;
        int col_y = 7 + i * 6;
        struct Colony *c = &Colony[colony_count++];

        c->x = (uint8_t)col_x;
        c->y = (uint8_t)col_y;
        snprintf((char *)c->name, sizeof(c->name), "Hub%02d", i + 1);
        c->nation = (uint8_t)nation;
        c->production_bonus_flags = 0x00u; /* inland */
        c->population = 6;
        /* 1 Farmer + 5 Master Factory Workers: Distiller(9), Tobacconist(10), Weaver(11), FurTrader(12), Blacksmith(14) */
        c->occupation[0] = 0;  c->profession[0] = 0;
        c->occupation[1] = 9;  c->profession[1] = 9;
        c->occupation[2] = 10; c->profession[2] = 10;
        c->occupation[3] = 11; c->profession[3] = 11;
        c->occupation[4] = 12; c->profession[4] = 12;
        c->occupation[5] = 14; c->profession[5] = 14;
        for (k = 0; k < 20; ++k) c->tiles[k] = -1;
        c->tiles[0] = 0;
        /* Give Factory Hubs full factory buildings + Warehouse Expansion */
        set_building(c, 12); /* Warehouse */
        set_building(c, 13); /* Warehouse Expansion */
        set_building(c, 22); /* Rum Distillery */
        set_building(c, 23); /* Rum Factory */
        set_building(c, 25); /* Tobacconist's Shop */
        set_building(c, 26); /* Cigar Factory */
        set_building(c, 28); /* Weaver's Shop */
        set_building(c, 29); /* Textile Mill */
        set_building(c, 31); /* Fur Trading Post */
        set_building(c, 32); /* Fur Factory */
        set_building(c, 20); /* Blacksmith's Shop */
        set_building(c, 21); /* Iron Works */
        c->storage_capacity_tier = 2;
        c->stock[0] = 150;
        /* Start hubs with ZERO raw inputs so ALL manufacturing proves Feeder->Hub ferrying! */
        c->aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x20u); /* Factory Hub role */

        p_flag[(size_t)col_y * mw + (size_t)col_x] |= 0x02u;

        /* Station 1 idle Wagon Train at this Hub */
        {
            int16_t u = create_unit(12, nation, col_x, col_y);
            if (u >= 0) Unit[u].order = 0;
        }
    }

    /* ── 6 Export Port Colonies (indices 34..39): coastal at x=36, y=10,19,28,37,46,55 ── */
    for (i = 0; i < 6; ++i) {
        int col_x = 36;
        int col_y = 10 + i * 9;
        int has_custom_house = (i < 3) ? 1 : 0; /* 3 Custom House Ports + 3 Sea-Export Ports */
        struct Colony *c = &Colony[colony_count++];

        c->x = (uint8_t)col_x;
        c->y = (uint8_t)col_y;
        snprintf((char *)c->name, sizeof(c->name), has_custom_house ? "CHPrt%d" : "SeaPt%d", (i % 3) + 1);
        c->nation = (uint8_t)nation;
        c->production_bonus_flags = 0x40u; /* coastal! */
        c->population = 2;
        c->occupation[0] = 0; c->profession[0] = 0;
        c->occupation[1] = 0; c->profession[1] = 0;
        for (k = 0; k < 20; ++k) c->tiles[k] = -1;
        c->tiles[0] = 0; c->tiles[1] = 1;
        set_building(c, 12); /* Warehouse */
        set_building(c, 13); /* Warehouse Expansion */
        set_building(c, 14); /* Docks */
        c->storage_capacity_tier = 2;
        if (has_custom_house) {
            set_building(c, 18); /* Custom House! */
            /* Export finished goods + silver (bits 7, 9, 10, 11, 12, 14) */
            c->aux_flags_8a = (uint16_t)((1u << 7) | (1u << 9) | (1u << 10) | (1u << 11) | (1u << 12) | (1u << 14));
        }
        c->stock[0] = 150;
        c->aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x30u); /* Export Port role */

        p_flag[(size_t)col_y * mw + (size_t)col_x] |= 0x02u;

        /* Station 1 Galleon (type 15, 6 cargo holds) at each non-Custom-House Sea Port */
        if (!has_custom_house) {
            int16_t u = create_unit(15, nation, col_x, col_y);
            if (u >= 0) Unit[u].order = 0;
        }
    }

    /* Point ovl02_selected_colony_offset at Colony[0] */
    ovl02_selected_colony_offset = (int16_t)((uint8_t *)&Colony[0] - g_dos_ds);
}

static EconMetrics run_sprawl_sim(int nation, int enable_autowire, int num_turns) {
    EconMetrics m;
    int t, ci, u, step, g;
    memset(&m, 0, sizeof(m));

    build_40_colony_sprawl(nation);
    m.start_gold = get_gold(nation);

    if (enable_autowire) {
        m.routes_created = ovl02_autowire_trade_routes();
        for (u = 0; u < (int)unit_count; ++u) {
            if (Unit[u].order == 2) {
                if (Unit[u].type == 12) m.wagons_assigned++;
                else if (Unit[u].type >= 13 && Unit[u].type <= 15) m.ships_assigned++;
            }
        }
    }

    for (t = 0; t < num_turns; ++t) {
        /* Keep liberty_bells_total = 0 and chosen father = -1 so no FF UI popup fires */
        g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x10u] = 0;
        g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x11u] = 0;
        g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x12u] = 0xFFu;
        g_dos_ds[0x8808u + (uint32_t)nation * 316u + 0x13u] = 0xFFu;
        /* 1. Process every colony turn (real ovl_03 production, manufacturing, Custom House sales)
         * Set player_control=1 around ovl03_process_colony_turn to suppress human modal popups. */
        g_dos_ds[0x540Eu + (uint32_t)nation * 52u + 0x31u] = 1;
        for (ci = 0; ci < (int)colony_count; ++ci) {
            /* Keep food topped up so colonies focus purely on raw/mfg trade economics */
            if (Colony[ci].stock[0] < 80) Colony[ci].stock[0] = 100;
            ovl03_process_colony_turn((int16_t)ci);
            /* Feeders also produce steady raw output on their worked tiles (guarantee non-zero yield
             * even if underlying save's tile bonus/river differs) */
            if (ci < 24) {
                static const uint8_t k_raw_occ[5] = { 1, 2, 3, 4, 6 };
                uint8_t rg = k_raw_occ[ci % 5];
                if (Colony[ci].stock[rg] < 180) Colony[ci].stock[rg] += 18;
            }
        }
        g_dos_ds[0x540Eu + (uint32_t)nation * 52u + 0x31u] = 0;

        /* 2. Tick ocean transit for any ships sailing to Europe (exact real ovl_08 calls!) */
        tick_ocean_transit(-16, -20);
        tick_ocean_transit(-12, -16);

        /* 3. Process all trade-route units (real ovl_08 advance_trade_route) */
        if (enable_autowire) {
            g_dos_ds[0x540Eu + (uint32_t)nation * 52u + 0x31u] = 1; /* suppress modal Europe/landfall dialogs */
            for (u = 0; u < (int)unit_count; ++u) {
                if (Unit[u].order != 2) continue;
                Unit[u].moves_spent = 0;
                /* Allow up to 8 movement/exchange steps per turn (wagons on roads = 6, galleons = 6) */
                for (step = 0; step < 8; ++step) {
                    int prev_x = Unit[u].x;
                    int prev_y = Unit[u].y;
                    int prev_order = Unit[u].order;
                    int32_t prev_gold = get_gold(nation);
                    if (Unit[u].order != 2) break;
                    /* Allow ships docked in Europe (x == 236 + nation) to sell & depart; skip mid-ocean transit */
                    if (Unit[u].x >= 200 && Unit[u].x != (uint8_t)(236 + nation)) break;
                    active_unit = (int16_t)u;
                    advance_trade_route((int16_t)u, 0);
                    if (get_gold(nation) > prev_gold && Unit[u].type >= 13) {
                        m.europe_trips_completed++;
                    }
                    if (Unit[u].x == prev_x && Unit[u].y == prev_y && Unit[u].order == prev_order) {
                        break;
                    }
                }
            }
            g_dos_ds[0x540Eu + (uint32_t)nation * 52u + 0x31u] = 0;
            if (t < 8 || t == 14) {
                printf("  [T%02d] u0(FeedWgn): (%d,%d)->(%d,%d) ord=%d rid=%d stop=%d holds=%d | u24(HubWgn): (%d,%d)->(%d,%d) ord=%d rid=%d holds=%d | u34(Ship): (%d,%d)->(%d,%d) ord=%d rid=%d stop=%d holds=%d | gold=%d\n",
                       t + 1,
                       Unit[0].x, Unit[0].y, Unit[0].goto_x, Unit[0].goto_y, Unit[0].order, get_unit_field15_lo(0), get_unit_field15_hi(0), Unit[0].holds_occupied,
                       Unit[24].x, Unit[24].y, Unit[24].goto_x, Unit[24].goto_y, Unit[24].order, get_unit_field15_lo(24), Unit[24].holds_occupied,
                       Unit[34].x, Unit[34].y, Unit[34].goto_x, Unit[34].goto_y, Unit[34].order, get_unit_field15_lo(34), get_unit_field15_hi(34), Unit[34].holds_occupied,
                       get_gold(nation));
            }
        }
    }

    m.end_gold = get_gold(nation);
    m.gold_gained = m.end_gold - m.start_gold;
    for (ci = 0; ci < (int)colony_count; ++ci) {
        for (g = 1; g <= 6; ++g) {
            m.total_raw_stock_end += Colony[ci].stock[g];
            if (ci >= 24 && ci < 34) m.raw_in_hubs_end += Colony[ci].stock[g];
        }
        for (g = 9; g <= 14; ++g) {
            if (g == 13) continue;
            m.total_mfg_stock_end += Colony[ci].stock[g];
            if (ci >= 34) m.mfg_in_ports_end += Colony[ci].stock[g];
        }
    }
    return m;
}

int main(int argc, char **argv) {
    const char *data_dir = (argc > 1) ? argv[1] : "/Users/adomurad/sources/colonize/var/live-game";
    DosSdlConfig cfg;
    int nation = 0;
    int failures = 0;

    signal(SIGSEGV, segv_handler);
    signal(SIGBUS, segv_handler);
    signal(SIGALRM, segv_handler);
    alarm(15);
    setvbuf(stdout, NULL, _IONBF, 0);

    memset(&cfg, 0, sizeof(cfg));
    cfg.headless = 1;
    cfg.scale = 1;

    if (dos_hal_init(data_dir, &cfg) != 0) {
        fprintf(stderr, "FATAL: dos_hal_init(%s) failed\n", data_dir);
        return 2;
    }
    if (dos_hal_load_memdump("/Users/adomurad/sources/colonize/MEMDUMP.BIN") != 0) {
        fprintf(stderr, "FATAL: dos_hal_load_memdump failed\n");
        return 2;
    }
    {
        extern void crt_init_io(void);
        crt_init_io();
    }

    printf("=== 40-Colony Sprawl & Extended Limits Verification ===\n");

    /* ── TEST 1: Single-colony scoping vs Empire-wide wiring (>12 routes!) ── */
    build_40_colony_sprawl(nation);
    {
        int16_t single = ovl02_autowire_trade_routes_for_colony(0);
        int16_t rest = ovl02_autowire_trade_routes();
        printf("[TEST 1] Single-colony wire(0): +%d route (total=%u); Empire-wide wire: +%d routes (total=%u)\n",
               single, (unsigned)trade_route_count, rest, (unsigned)trade_route_count);
        if (single != 1) {
            fprintf(stderr, "FAIL: expected 1 route for single colony, got %d\n", single);
            failures++;
        }
        /* 24 Feeders + 10 Hubs + 3 non-CH Sea Ports = 37 routes (3 CH Ports skip redundant ship routes!) */
        if (trade_route_count != 37) {
            fprintf(stderr, "FAIL: expected 37 total routes (24 Feed + 10 Hub + 3 SeaPort), got %u\n",
                    (unsigned)trade_route_count);
            failures++;
        }
    }

    /* ── TEST 2: Save/Load persistence of 37 routes (>12) via CR64 trailer ── */
    {
        int16_t saved_u_rid = get_unit_field15_lo(25); /* unit assigned to route >= 12 */
        uint8_t saved_r25_name[32];
        memcpy(saved_r25_name, seg_ptr(0x1B22u, 25u * 74u), 32);

        if (save_game_to_slot(9) != 0) {
            fprintf(stderr, "FAIL: save_game_to_slot(9) failed\n");
            failures++;
        } else {
            /* Wipe routes 12..63 and col_patch_unit_route before reloading */
            memset(seg_ptr(0x1B22u, 12u * 74u), 0, 52u * 74u);
            memset(col_patch_unit_route, -1, 600u);
            if (read_save_game((uint8_t *)"COLONY09.SAV") != 0) {
                fprintf(stderr, "FAIL: read_save_game(COLONY09.SAV) failed\n");
                failures++;
            } else {
                int16_t loaded_u_rid = get_unit_field15_lo(25);
                int name_ok = (memcmp(saved_r25_name, seg_ptr(0x1B22u, 25u * 74u), 32) == 0);
                printf("[TEST 2] CR64 Save/Load: routes=%u, route[25]='%s' (match=%d), unit[25].rid=%d (expected %d)\n",
                       (unsigned)trade_route_count, (const char *)seg_ptr(0x1B22u, 25u * 74u),
                       name_ok, loaded_u_rid, saved_u_rid);
                if (trade_route_count != 37 || !name_ok || loaded_u_rid != saved_u_rid) {
                    fprintf(stderr, "FAIL: CR64 extended route persistence mismatch!\n");
                    failures++;
                }
            }
        }
    }

    /* ── TEST 3: Relocated Unit[600] (DS:0xA900): 500 per-nation + 600 global + .SAV roundtrip ── */
    {
        int created_n0 = 0, created_n1 = 0, i;
        int16_t u540_x_before;
        for (i = 0; i < 460; ++i) {
            if (create_unit(12, nation, 10, 10) >= 0) created_n0++;
        }
        for (i = 0; i < 95; ++i) {
            if (create_unit(12, 1, 12, 12) >= 0) created_n1++;
        }
        u540_x_before = (unit_count > 540) ? (int16_t)Unit[540].x : -1;
        /* Save & reload a 550+ unit game to prove .SAV roundtrip with relocated Unit[600] */
        if (save_game_to_slot(9) != 0 || read_save_game((uint8_t *)"COLONY09.SAV") != 0) {
            fprintf(stderr, "FAIL: 550+ unit save/load roundtrip failed!\n");
            failures++;
        }
        printf("[TEST 3] Relocated Unit[600] @DS:0xA900: n0=+%d, n1=+%d -> total=%u (exp >550), unit[540].x=%d(exp %d)\n",
               created_n0, created_n1, (unsigned)unit_count,
               (unit_count > 540) ? (int)Unit[540].x : -1, (int)u540_x_before);
        if (unit_count <= 550 || created_n0 < 450 || created_n1 < 80 ||
            (unit_count > 540 && (int16_t)Unit[540].x != u540_x_before)) {
            fprintf(stderr, "FAIL: 600-unit global / 500 per-nation cap or save/load failed!\n");
            failures++;
        }
    }

    /* ── TEST 4: 25-Turn 40-Colony Economic Comparison (Baseline vs Auto-Wired) ── */
    {
        EconMetrics base = run_sprawl_sim(nation, 0, 25);
        EconMetrics wired = run_sprawl_sim(nation, 1, 25);

        printf("\n=== 25-Turn 40-Colony Sprawl Economic Results ===\n");
        printf("  Metric                     | Baseline (No Routes) | Auto-Wired (40 Cols)\n");
        printf("  ---------------------------+----------------------+---------------------\n");
        printf("  Routes created             | %20d | %20d\n", base.routes_created, wired.routes_created);
        printf("  Wagons / Ships assigned    | %10d / %-7d | %10d / %-7d\n",
               base.wagons_assigned, base.ships_assigned, wired.wagons_assigned, wired.ships_assigned);
        printf("  Starting Gold              | %20d | %20d\n", base.start_gold, wired.start_gold);
        printf("  Ending Gold                | %20d | %20d\n", base.end_gold, wired.end_gold);
        printf("  Net Gold Earned (CH + Eur) | %20d | %20d\n", base.gold_gained, wired.gold_gained);
        printf("  Raw Inputs in Hubs (end)   | %20d | %20d\n", base.raw_in_hubs_end, wired.raw_in_hubs_end);
        printf("  Mfg Goods in Ports (end)   | %20d | %20d\n", base.mfg_in_ports_end, wired.mfg_in_ports_end);
        printf("  Total Mfg Stockpile (end)  | %20d | %20d\n", base.total_mfg_stock_end, wired.total_mfg_stock_end);
        printf("  Europe Sea Sales Events    | %20d | %20d\n", base.europe_trips_completed, wired.europe_trips_completed);

        if (wired.routes_created < 30) {
            fprintf(stderr, "FAIL: expected >= 30 routes in 40-colony sprawl, got %d\n", wired.routes_created);
            failures++;
        }
        if (wired.gold_gained <= base.gold_gained + 5000) {
            fprintf(stderr, "FAIL: Auto-Wired gold gain (%d) did not strongly beat baseline (%d)!\n",
                    wired.gold_gained, base.gold_gained);
            failures++;
        }
        if (wired.total_mfg_stock_end + wired.gold_gained <= base.total_mfg_stock_end + base.gold_gained) {
            fprintf(stderr, "FAIL: Auto-Wired economic output did not beat baseline!\n");
            failures++;
        }
    }

    /* ── TEST 5: Early 2-Colony Start (1 Inland Feeder + 1 Coastal Port, NO Factory Hub!) ── */
    {
        uint16_t mw = get_map_w();
        uint8_t *p_flag = map_plane_ptr(0x0160u);
        int16_t w, r;
        int has_raw_in_eur_route = 0;
        build_40_colony_sprawl(nation);
        /* Shrink to just 2 colonies: clear old colony/unit bits first! */
        { int idx; for (idx = 0; idx < (int)mw * (int)get_map_h(); ++idx) p_flag[idx] &= (uint8_t)~0x03u; }
        colony_count = 2;
        unit_count = 0;
        trade_route_count = 0;
        memset(Colony, 0, sizeof(struct Colony) * 50u);
        memset(Unit, 0, sizeof(struct Unit) * 300u);
        for (r = 0; r < 300; ++r) { Unit[r].next_unit_idx = -1; Unit[r].prev_unit_idx = -1; col_patch_unit_route[r] = -1; }
        memset(seg_ptr(0x1B22u, 0), 0, 64u * 74u);

        Colony[0].x = 30; Colony[0].y = 20; strcpy((char *)Colony[0].name, "SugarF");
        Colony[0].nation = (uint8_t)nation; Colony[0].population = 2;
        Colony[0].occupation[0] = 0; Colony[0].occupation[1] = 1; /* Sugar */
        Colony[0].stock[0] = 100; Colony[0].stock[1] = 100;
        Colony[0].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x10u); /* Feeder */
        p_flag[20u * mw + 30u] |= 0x02u;

        Colony[1].x = 36; Colony[1].y = 20; strcpy((char *)Colony[1].name, "PortA");
        Colony[1].nation = (uint8_t)nation; Colony[1].production_bonus_flags = 0x40u; /* coastal */
        Colony[1].population = 2; Colony[1].occupation[0] = 0; Colony[1].occupation[1] = 0;
        Colony[1].stock[0] = 100; Colony[1].stock[1] = 120; /* raw Sugar ready for Europe */
        Colony[1].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x30u); /* Export Port, NO Custom House */
        p_flag[20u * mw + 36u] |= 0x02u;

        create_unit(12, nation, 30, 20); /* Wagon at Feeder */
        create_unit(13, nation, 36, 20); /* Caravel at Port */
        ovl02_selected_colony_offset = (int16_t)((uint8_t *)&Colony[0] - g_dos_ds);

        w = ovl02_autowire_trade_routes();
        /* Verify route 1 (PortA:Port-Eur) includes Sugar(1) so early raw crops actually ship! */
        for (r = 0; r < (int16_t)trade_route_count; ++r) {
            uint8_t *rb = seg_ptr(0x1B22u, (uint16_t)(r * 74));
            if (rb[32] == 1) { /* Sea route */
                int k;
                for (k = 0; k < 6; ++k) {
                    uint8_t cval = (k & 1) ? (uint8_t)(rb[37 + (k >> 1)] >> 4) : (uint8_t)(rb[37 + (k >> 1)] & 0x0F);
                    if (cval == 1) has_raw_in_eur_route = 1;
                }
            }
        }
        printf("[TEST 5] Early 2-Colony (No Hub): wired=%d routes, sea_route_ships_raw_sugar=%d, wagon_ord=%d, ship_ord=%d\n",
               w, has_raw_in_eur_route, Unit[0].order, Unit[1].order);
        if (w != 2 || !has_raw_in_eur_route || Unit[0].order != 2 || Unit[1].order != 2) {
            fprintf(stderr, "FAIL: Early 2-colony raw export wiring failed!\n");
            failures++;
        }
    }

    /* ── TEST 6: Island Archipelago (Cross-Sea Ship Link + No Stranded Wagon Assignment) ── */
    {
        uint16_t mw = get_map_w();
        uint8_t *p_own = map_plane_ptr(0x0164u);
        uint8_t *p_flag = map_plane_ptr(0x0160u);
        int16_t w;
        int r;
        int sea_feeder_ok = 0;
        build_40_colony_sprawl(nation);
        { int idx; for (idx = 0; idx < (int)mw * (int)get_map_h(); ++idx) p_flag[idx] &= (uint8_t)~0x03u; }
        colony_count = 3;
        unit_count = 0;
        trade_route_count = 0;
        memset(Colony, 0, sizeof(struct Colony) * 50u);
        memset(Unit, 0, sizeof(struct Unit) * 300u);
        for (r = 0; r < 300; ++r) { Unit[r].next_unit_idx = -1; Unit[r].prev_unit_idx = -1; col_patch_unit_route[r] = -1; }
        memset(seg_ptr(0x1B22u, 0), 0, 64u * 74u);

        /* Island 1 (region 1): Coastal Export Port at (36,20) with Custom House (aux_flags_8a=0!) */
        p_own[20u * mw + 36u] = (uint8_t)((nation << 4) | 0x01u);
        Colony[0].x = 36; Colony[0].y = 20; strcpy((char *)Colony[0].name, "MainP");
        Colony[0].nation = (uint8_t)nation; Colony[0].production_bonus_flags = 0x40u;
        Colony[0].population = 2; set_building(&Colony[0], 18); /* Custom House, aux_flags_8a == 0! */
        Colony[0].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x30u);
        p_flag[20u * mw + 36u] |= 0x02u;

        /* Island 2 (region 3): Coastal Feeder at (46,20) -> MUST get Sea route (route[32]==1) + Ship! */
        p_own[20u * mw + 46u] = (uint8_t)((nation << 4) | 0x03u);
        Colony[1].x = 46; Colony[1].y = 20; strcpy((char *)Colony[1].name, "IslFd");
        Colony[1].nation = (uint8_t)nation; Colony[1].production_bonus_flags = 0x40u;
        Colony[1].population = 2; Colony[1].occupation[1] = 1; Colony[1].stock[1] = 80;
        Colony[1].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x10u);
        p_flag[20u * mw + 46u] |= 0x02u;

        /* Island 2 (region 3): Inland Feeder at (48,20) -> CANNOT cross ocean, must NOT get broken land route! */
        p_own[20u * mw + 48u] = (uint8_t)((nation << 4) | 0x03u);
        Colony[2].x = 48; Colony[2].y = 20; strcpy((char *)Colony[2].name, "InlFd");
        Colony[2].nation = (uint8_t)nation; Colony[2].production_bonus_flags = 0x00u; /* inland */
        Colony[2].population = 2; Colony[2].occupation[1] = 2;
        Colony[2].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x10u);
        p_flag[20u * mw + 48u] |= 0x02u;

        create_unit(12, nation, 46, 20); /* Wagon on Island 2 (must NOT be put on sea route) */
        create_unit(14, nation, 46, 20); /* Merchantman at Island 2 coastal feeder */
        ovl02_selected_colony_offset = (int16_t)((uint8_t *)&Colony[0] - g_dos_ds);

        w = ovl02_autowire_trade_routes();
        if (trade_route_count == 1) {
            uint8_t *rb = seg_ptr(0x1B22u, 0);
            if (rb[32] == 1 && *((int16_t *)(rb + 34)) == 1 && *((int16_t *)(rb + 44)) == 0) {
                sea_feeder_ok = 1;
            }
        }
        printf("[TEST 6] Island + Custom House auto-config: wired=%d, sea_feeder_ok=%d, wagon_ord=%d(exp 0), ship_ord=%d(exp 2), CH_mask=0x%04X\n",
               w, sea_feeder_ok, Unit[0].order, Unit[1].order, (unsigned)Colony[0].aux_flags_8a);
        if (w != 1 || !sea_feeder_ok || Unit[0].order != 0 || Unit[1].order != 2 || Colony[0].aux_flags_8a == 0) {
            fprintf(stderr, "FAIL: Island sea-link or Custom House auto-export check failed!\n");
            failures++;
        }
    }

    /* ── TEST 7: Role Upgrade Re-Wiring In-Place + Manual Route Preservation ── */
    {
        int16_t w1, w2;
        uint8_t *r_man, *r_auto;
        build_40_colony_sprawl(nation);
        /* Add a manual player route at slot 0 (0 -> 39) before auto-wiring Colony 0 */
        r_man = seg_ptr(0x1B22u, 0);
        strcpy((char *)r_man, "My Custom");
        r_man[32] = 0; r_man[33] = 2;
        *((int16_t *)(r_man + 34)) = 0;
        *((int16_t *)(r_man + 44)) = 39;
        trade_route_count = 1;

        w1 = ovl02_autowire_trade_routes_for_colony(0); /* creates slot 1: Feed01:Feed-Hub */
        /* Now upgrade Colony 0 from Feeder (0x10) -> Factory Hub (0x20) and re-wire! */
        Colony[0].aux_8f = (uint8_t)(0x40u | 0x0Fu | 0x20u);
        w2 = ovl02_autowire_trade_routes_for_colony(0); /* must REUSE slot 1 -> Feed01:Hub-Port! */
        r_auto = seg_ptr(0x1B22u, 74);
        printf("[TEST 7] Role Upgrade Re-wire: w1=%d w2=%d total_routes=%u(exp 2), manual='%s', updated='%s'\n",
               w1, w2, (unsigned)trade_route_count, (const char *)r_man, (const char *)r_auto);
        if (trade_route_count != 2 || strcmp((const char *)r_man, "My Custom") != 0 ||
            strstr((const char *)r_auto, ":Hub-Port") == NULL) {
            fprintf(stderr, "FAIL: Role upgrade did not cleanly update auto-route in place or touched manual route!\n");
            failures++;
        }
    }

    /* ── TEST 8: Auto-Pioneer Preserves Bonus Forests & Auto-Scout Seeks Rumors ── */
    {
        uint16_t mw = get_map_w(), mh = get_map_h();
        uint8_t *p_terr = map_plane_ptr(0x015Cu);
        uint8_t *p_flag = map_plane_ptr(0x0160u);
        uint8_t *p_own  = map_plane_ptr(0x0164u);
        uint8_t *p_vis  = map_plane_ptr(0x0168u);
        int16_t bonus_x = -1, bonus_y = -1;
        int16_t plain_f_x = -1, plain_f_y = -1;
        int16_t rumor_x = -1, rumor_y = -1;
        int16_t x, y, u_bon, u_plain, u_scout;
        uint8_t ord_bon = 0, ord_plain = 0;

        memset(p_terr, 12, (size_t)mw * mh); /* Conifer Forest (12 -> Prime Timber on bonus tiles) */
        memset(p_flag, 0, (size_t)mw * mh);
        memset(p_own, 0xF0, (size_t)mw * mh); /* High nibble 0xF = unvisited (-1) for rumors */
        memset(p_vis, 0xF0, (size_t)mw * mh); /* All explored initially */
        unit_count = 0;
        colony_count = 0;
        resource_seed = 7;
        player_array[nation].control = 1; /* non-interactive move path */

        /* Find one Conifer Forest tile WITH Prime Timber (10) and one WITHOUT bonus */
        for (y = 6; y < 20; ++y) {
            for (x = 8; x < 20; ++x) {
                int16_t r = get_tile_resource_type(x, y);
                if (r == RESOURCE_TIMBER && bonus_x < 0) {
                    bonus_x = x; bonus_y = y;
                } else if (r == RESOURCE_NONE && plain_f_x < 0 &&
                           (bonus_x < 0 || abs(x - bonus_x) > 3)) {
                    plain_f_x = x; plain_f_y = y;
                }
            }
        }
        /* Manual pioneer (default opt-in=0) must NOT auto-clear or auto-road on arrival */
        {
            int16_t u_man = create_unit(2, (int16_t)nation, (int16_t)(bonus_x - 1), (int16_t)(bonus_y + 2));
            Unit[u_man].order = 3;
            Unit[u_man].goto_x = (uint8_t)bonus_x;
            Unit[u_man].goto_y = (uint8_t)(bonus_y + 2);
            advance_goto_order(u_man);
            if (Unit[u_man].order != 0) {
                fprintf(stderr, "FAIL: Manual pioneer was unexpectedly automated (ord=%u)!\n", (unsigned)Unit[u_man].order);
                failures++;
            }
        }

        /* Opted-in Auto-Pioneer stepping onto Prime Timber forest -> must pick Road (9), NOT Clear (8) */
        u_bon = create_unit(2, (int16_t)nation, (int16_t)(bonus_x - 1), bonus_y);
        col_patch_unit_auto[u_bon] = 2;
        Unit[u_bon].order = 3;
        Unit[u_bon].goto_x = (uint8_t)bonus_x;
        Unit[u_bon].goto_y = (uint8_t)bonus_y;
        advance_goto_order(u_bon);
        ord_bon = Unit[u_bon].order;

        /* Opted-in Auto-Pioneer stepping onto plain non-bonus forest -> must still Clear (8) */
        u_plain = create_unit(2, (int16_t)nation, (int16_t)(plain_f_x - 1), plain_f_y);
        col_patch_unit_auto[u_plain] = 2;
        Unit[u_plain].order = 3;
        Unit[u_plain].goto_x = (uint8_t)plain_f_x;
        Unit[u_plain].goto_y = (uint8_t)plain_f_y;
        advance_goto_order(u_plain);
        ord_plain = Unit[u_plain].order;

        /* Find an unvisited Lost City Rumor tile on the map, then place opted-in Auto-Scout 2 tiles away */
        for (y = 10; y < 40 && rumor_x < 0; ++y) {
            for (x = 12; x < 45 && rumor_x < 0; ++x) {
                if (check_tile_has_rumor(x, y) != 0) {
                    rumor_x = x; rumor_y = y;
                }
            }
        }
        /* Mark an adjacent tile unexplored so generic exploration would otherwise pick it */
        if (rumor_x >= 12) {
            p_vis[(rumor_y - 1) * mw + (rumor_x - 1)] = 0x00u;
            u_scout = create_unit(5, (int16_t)nation, (int16_t)(rumor_x - 2), rumor_y);
            col_patch_unit_auto[u_scout] = 1;
            Unit[u_scout].order = 3;
            Unit[u_scout].goto_x = (uint8_t)(rumor_x - 1);
            Unit[u_scout].goto_y = (uint8_t)rumor_y;
            advance_goto_order(u_scout);
        } else {
            u_scout = 0;
        }

        printf("[TEST 8] Auto-Pioneer & Auto-Scout: prime_timber(%d,%d) ord=%u(exp 9), plain_forest(%d,%d) ord=%u(exp 8), scout_rumor(%d,%d) -> goto(%u,%u)\n",
               bonus_x, bonus_y, (unsigned)ord_bon,
               plain_f_x, plain_f_y, (unsigned)ord_plain,
               rumor_x, rumor_y, (unsigned)Unit[u_scout].goto_x, (unsigned)Unit[u_scout].goto_y);
        if (bonus_x < 0 || plain_f_x < 0 || rumor_x < 0 ||
            ord_bon != 9 || ord_plain != 8 ||
            Unit[u_scout].order != 3 || Unit[u_scout].goto_x != (uint8_t)rumor_x || Unit[u_scout].goto_y != (uint8_t)rumor_y) {
            fprintf(stderr, "FAIL: Auto-Pioneer preserve or Auto-Scout rumor-seeking failed!\n");
            failures++;
        }
    }

    dos_hal_shutdown();
    if (failures == 0) {
        printf("\nALL 40-COLONY SPRAWL TESTS PASSED!\n");
        return 0;
    }
    fprintf(stderr, "\n%d TEST(S) FAILED!\n", failures);
    return 1;
}
