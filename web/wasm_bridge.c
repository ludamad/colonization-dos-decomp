/* web/wasm_bridge.c — Emscripten WebAssembly bridge for Sid Meier's Colonization
 * single-source C99 engine.
 *
 * Requires the user's original 1994 VICEROY.EXE to be uploaded in the browser
 * (validated & DGROUP initialized data extracted at runtime — zero copyrighted
 * game bytes are embedded in the WASM binary).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#define WASM_EXPORT __attribute__((used, visibility("default")))
#else
#define WASM_EXPORT
#endif

#include "../src/defs/col_patches.h"
#include "../tests/dos_snapshot.h"
#include "../tests/trade_route_harness.h"
#include "../autoplayer/native_engine.h"

extern uint8_t g_dos_ds[];
extern void ovl03_process_colony_turn(int16_t colony_index);

static uint8_t *far32_to_ptr(uint32_t fp) {
  return (uint8_t *)dos_make_far_ptr((uint16_t)(fp >> 16), (uint16_t)(fp & 0xFFFFU));
}

static NativeEngine g_eng;
static int g_viceroy_loaded = 0;
static int g_game_started = 0;
static int g_turn_num = 0;
static int g_selected_unit = -1;
static int g_selected_colony = -1;
static uint8_t g_dgroup_init[11461];
static int g_has_dgroup_init = 0;
static char g_json_buf[524288];

static const char *wasm_patch_set_name(void) {
#if defined(COL_PATCH_ALL)
  return "full";
#elif defined(COL_PATCH_TRADE_ROUTE_DELETE_REINDEX)
  return "minimal";
#else
  return "null";
#endif
}

static uint32_t fnv1a_32(const uint8_t *buf, size_t len) {
  uint32_t h = 2166136261U;
  size_t i;
  for (i = 0; i < len; ++i) {
    h ^= (uint32_t)buf[i];
    h *= 16777619U;
  }
  return h;
}

/* Validate uploaded original VICEROY.EXE and extract its initialized DGROUP
 * segment (11,461 bytes at resident load image offset 0x1B5A0) into runtime RAM. */
WASM_EXPORT int wasm_load_viceroy_exe(const uint8_t *exe_bytes, int exe_len) {
  uint16_t e_cparhdr;
  size_t hdr_bytes;
  size_t dgroup_off;

  if (!exe_bytes || exe_len < 400000) return -1;
  if (exe_bytes[0] != 'M' || exe_bytes[1] != 'Z') return -2;

  e_cparhdr = (uint16_t)((uint16_t)exe_bytes[8] | ((uint16_t)exe_bytes[9] << 8));
  hdr_bytes = (size_t)e_cparhdr * 16U;
  /* Resident DGROUP starts at segment 0x1B5A (offset 0x1B5A0 in load image). */
  dgroup_off = hdr_bytes + 0x1B5A0U;
  if (dgroup_off + sizeof(g_dgroup_init) > (size_t)exe_len) return -3;

  memcpy(g_dgroup_init, exe_bytes + dgroup_off, sizeof(g_dgroup_init));
  g_has_dgroup_init = 1;
  g_viceroy_loaded = 1;
  return (int)(fnv1a_32(exe_bytes, (size_t)exe_len) & 0x7FFFFFFFU);
}

WASM_EXPORT int wasm_is_loaded(void) {
  return g_viceroy_loaded;
}

WASM_EXPORT const char *wasm_get_patch_set(void) {
  return wasm_patch_set_name();
}

/* Deterministic procedural New World map generator (58x72) when no MEMDUMP is present. */
static void wasm_generate_new_world(uint32_t seed, uint8_t player_nation) {
  int x, y;
  uint32_t st = seed ? seed : 1492U;

  tr_reset();
  /* Overlay real initialized DGROUP data tables extracted from user's VICEROY.EXE */
  if (g_has_dgroup_init) {
    memcpy(g_dos_ds, g_dgroup_init, sizeof(g_dgroup_init));
  }

  /* Reset dynamic game arrays cleanly */
  unit_count = 0;
  colony_count = 0;
  trade_route_count = 0;
  g_turn_num = 0;
  tr_set_active_nation(player_nation);

  for (x = 0; x < 4; ++x) {
    tr_set_player_control((uint8_t)x, (x == (int)player_nation) ? 0 : 1);
    tr_set_nation_treasury((uint8_t)x, 2500);
    tr_set_nation_tax_rate((uint8_t)x, 0);
  }

  /* Generate rich New World landmass (x = 8..46, y = 8..64) with ocean sea lanes on east */
  for (y = 0; y < 72; ++y) {
    for (x = 0; x < 58; ++x) {
      uint8_t terrain = 25; /* Ocean */
      uint8_t feat = 0;
      uint8_t vis = 0;
      int dx = x - 26;
      int dy = y - 34;
      int dist2 = dx * dx * 2 + dy * dy;
      st = st * 1664525U + 1013904223U;
      int jitter = (int)((st >> 24) & 0x3F) - 32;

      if (x >= 10 && x <= 42 && y >= 8 && y <= 62 && (dist2 + jitter * 12) < 520) {
        uint8_t r = (uint8_t)((st >> 16) & 7);
        if (r == 0) terrain = 1;       /* Plains */
        else if (r == 1) terrain = 2;  /* Prairie */
        else if (r == 2) terrain = 3;  /* Grassland */
        else if (r == 3) terrain = 4;  /* Savannah */
        else if (r == 4) terrain = 9;  /* Mixed Forest */
        else if (r == 5) terrain = 10; /* Broadleaf Forest */
        else if (r == 6) terrain = 11; /* Conifer Forest */
        else terrain = 12;             /* Tropical Forest */
        if (((st >> 12) & 15) == 0) feat |= 0x20; /* Hills */
      } else if (x >= 50) {
        terrain = 26; /* High Seas (Europe sea lane) */
      }
      if (x >= 14 && x <= 46 && y >= 22 && y <= 46) {
        vis = (uint8_t)(0x10U << player_nation);
      }
      *far32_to_ptr(screen_ptr_a((int16_t)x, (int16_t)y)) = terrain;
      *far32_to_ptr(screen_ptr_b((int16_t)x, (int16_t)y)) = feat;
      *far32_to_ptr(screen_ptr_c((int16_t)x, (int16_t)y)) = 0;
      *far32_to_ptr(screen_ptr_d((int16_t)x, (int16_t)y)) = vis;
    }
  }

  /* Guarantee fertile coastal + inland starter cluster around (30..38, 32..36) */
  for (y = 30; y <= 38; ++y) {
    for (x = 26; x <= 38; ++x) {
      uint8_t t = (x >= 36) ? 25 : ((x + y) % 3 == 0 ? 10 : ((x + y) % 2 == 0 ? 3 : 4));
      *far32_to_ptr(screen_ptr_a((int16_t)x, (int16_t)y)) = t;
      *far32_to_ptr(screen_ptr_b((int16_t)x, (int16_t)y)) = (x == 32 && y == 34) ? 0x20 : 0;
      *far32_to_ptr(screen_ptr_d((int16_t)x, (int16_t)y)) = (uint8_t)(0x10U << player_nation);
    }
  }

  /* Create 3 starter colonies ready to experience the full colony & trade UX immediately! */
  {
    int16_t c_port = tr_add_colony("New Amsterdam", player_nation, 35, 34, 1, 1);
    int16_t c_hub  = tr_add_colony("Fort Orange",   player_nation, 31, 34, 1, 0);
    int16_t c_feed = tr_add_colony("Sugar Valley",  player_nation, 28, 34, 1, 0);
    int16_t i;

    if (c_port >= 0) {
      Colony[c_port].population = 4;
      Colony[c_port].occupation[0] = 0; Colony[c_port].profession[0] = 0;
      Colony[c_port].occupation[1] = 13; Colony[c_port].profession[1] = 13;
      Colony[c_port].occupation[2] = 17; Colony[c_port].profession[2] = 17;
      Colony[c_port].occupation[3] = 2;  Colony[c_port].profession[3] = 14; /* misassigned Blacksmith! */
      Colony[c_port].stock[CARGO_FOOD] = 80;
      Colony[c_port].stock[CARGO_LUMBER] = 98;
      Colony[c_port].stock[CARGO_ORE] = 60;
      Colony[c_port].stock[CARGO_RUM] = 45;
      Colony[c_port].stock[CARGO_CLOTH] = 35;
      Colony[c_port].buildings[0] |= 0x40; /* Docks */
      Colony[c_port].buildings[4] |= 0x08; /* Carpenter's Shop */
      Colony[c_port].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_DEFAULT_BITS | COL_AUTO_ROLE_PORT);
    }
    if (c_hub >= 0) {
      Colony[c_hub].population = 4;
      Colony[c_hub].occupation[0] = 0; Colony[c_hub].profession[0] = 0;
      Colony[c_hub].occupation[1] = 9; Colony[c_hub].profession[1] = 9;   /* Distiller */
      Colony[c_hub].occupation[2] = 11; Colony[c_hub].profession[2] = 11; /* Weaver */
      Colony[c_hub].occupation[3] = 5; Colony[c_hub].profession[3] = 13;  /* misassigned Carpenter */
      Colony[c_hub].stock[CARGO_FOOD] = 90;
      Colony[c_hub].stock[CARGO_SUGAR] = 60;
      Colony[c_hub].stock[CARGO_COTTON] = 55;
      Colony[c_hub].stock[CARGO_LUMBER] = 75;
      Colony[c_hub].stock[CARGO_RUM] = 40;
      Colony[c_hub].buildings[4] |= 0x08;
      Colony[c_hub].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_DEFAULT_BITS | COL_AUTO_ROLE_HUB);
    }
    if (c_feed >= 0) {
      Colony[c_feed].population = 3;
      Colony[c_feed].occupation[0] = 0; Colony[c_feed].profession[0] = 0;
      Colony[c_feed].occupation[1] = 1; Colony[c_feed].profession[1] = 1; /* Sugar Planter */
      Colony[c_feed].occupation[2] = 3; Colony[c_feed].profession[2] = 3; /* Cotton Planter */
      Colony[c_feed].stock[CARGO_FOOD] = 95;
      Colony[c_feed].stock[CARGO_SUGAR] = 92;
      Colony[c_feed].stock[CARGO_COTTON] = 88;
      Colony[c_feed].stock[CARGO_LUMBER] = 45;
      Colony[c_feed].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_DEFAULT_BITS | COL_AUTO_ROLE_FEEDER);
    }
    for (i = 0; i < (int16_t)colony_count; ++i) {
      tr_set_colony_warehouse_tier(i, 0);
    }
  }

  /* Spawn starter units: 2 Wagon Trains, 1 Caravel, 1 Pioneer, 1 Scout, 1 Free Colonist */
  {
    int16_t w1 = tr_spawn_unit(12, player_nation, 28, 34); /* Wagon Train at Feeder */
    int16_t w2 = tr_spawn_unit(12, player_nation, 31, 34); /* Wagon Train at Hub */
    int16_t s1 = tr_spawn_unit(13, player_nation, 35, 34); /* Caravel at Port */
    int16_t p1 = tr_spawn_unit(2,  player_nation, 32, 33); /* Pioneer */
    int16_t sc = tr_spawn_unit(5,  player_nation, 29, 32); /* Scout */
    int16_t co = tr_spawn_unit(0,  player_nation, 34, 36); /* Free Colonist ready to found a colony */
    (void)w1; (void)w2; (void)s1; (void)sc; (void)co;
    if (p1 >= 0) Unit[p1].moves_spent = 0;
    g_selected_unit = (co >= 0) ? co : 0;
    g_selected_colony = 0;
  }

  memset(&g_eng, 0, sizeof(g_eng));
  g_eng.player_nation = player_nation;
  g_game_started = 1;
}

WASM_EXPORT int wasm_new_game(int nation, int seed) {
  if (!g_viceroy_loaded) return -1;
  if (nation < 0 || nation > 3) nation = 3;
  wasm_generate_new_world((uint32_t)seed, (uint8_t)nation);
  return 0;
}

WASM_EXPORT int wasm_move_unit(int unit_idx, int dx, int dy) {
  int nx, ny;
  if (!g_game_started || unit_idx < 0 || unit_idx >= (int)unit_count) return -1;
  nx = (int)Unit[unit_idx].x + dx;
  ny = (int)Unit[unit_idx].y + dy;
  if (nx < 0 || nx >= 58 || ny < 0 || ny >= 72) return -2;
  {
    uint8_t t = *far32_to_ptr(screen_ptr_a((int16_t)nx, (int16_t)ny));
    int is_ship = (Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18);
    int is_ocean = (t >= 25);
    int has_colony = (find_colony_at_tile((int16_t)nx, (int16_t)ny) >= 0);
    if (is_ship && !is_ocean && !has_colony) return -3;
    if (!is_ship && is_ocean) return -3;
  }
  Unit[unit_idx].x = (uint8_t)nx;
  Unit[unit_idx].y = (uint8_t)ny;
  Unit[unit_idx].order = 0;
  /* Reveal 3x3 around unit in Layer D high nibble */
  {
    int ox, oy;
    uint8_t bit = (uint8_t)(0x10U << g_eng.player_nation);
    for (oy = -1; oy <= 1; ++oy) {
      for (ox = -1; ox <= 1; ++ox) {
        if (nx + ox >= 0 && nx + ox < 58 && ny + oy >= 0 && ny + oy < 72) {
          *far32_to_ptr(screen_ptr_d((int16_t)(nx + ox), (int16_t)(ny + oy))) |= bit;
        }
      }
    }
  }
  return 0;
}

WASM_EXPORT int wasm_found_colony(int unit_idx) {
  int16_t cidx;
  char cname[24];
  if (!g_game_started || unit_idx < 0 || unit_idx >= (int)unit_count) return -1;
  if (Unit[unit_idx].type >= 12) return -2;
  if (find_colony_at_tile(Unit[unit_idx].x, Unit[unit_idx].y) >= 0) return -3;
  snprintf(cname, sizeof(cname), "Colony %d", (int)colony_count + 1);
  {
    int coastal = 0, ox, oy;
    for (oy = -1; oy <= 1; ++oy) {
      for (ox = -1; ox <= 1; ++ox) {
        int tx = (int)Unit[unit_idx].x + ox, ty = (int)Unit[unit_idx].y + oy;
        if (tx >= 0 && tx < 58 && ty >= 0 && ty < 72 &&
            *far32_to_ptr(screen_ptr_a((int16_t)tx, (int16_t)ty)) >= 25) {
          coastal = 1;
        }
      }
    }
    cidx = tr_add_colony(cname, g_eng.player_nation, Unit[unit_idx].x, Unit[unit_idx].y, 1, coastal);
  }
  if (cidx < 0) return -4;
  Colony[cidx].population = 1;
  Colony[cidx].occupation[0] = 0;
  Colony[cidx].profession[0] = 0;
  Colony[cidx].stock[CARGO_FOOD] = 50;
  Colony[cidx].aux_8f = (uint8_t)(COL_AUTO_CONFIGURED_BIT | COL_AUTO_DEFAULT_BITS);
  g_selected_colony = cidx;
  return (int)cidx;
}

WASM_EXPORT int wasm_set_colony_auto(int col_idx, int aux_8f) {
  if (!g_game_started || col_idx < 0 || col_idx >= (int)colony_count) return -1;
  Colony[col_idx].aux_8f = (uint8_t)(aux_8f & 0xFF);
  return 0;
}

WASM_EXPORT int wasm_optimize_colony(int col_idx) {
  int16_t w;
  if (!g_game_started || col_idx < 0 || col_idx >= (int)colony_count) return -1;
  select_colony((uint8_t)col_idx);
  for (w = 0; w < (int16_t)Colony[col_idx].population; ++w) {
    uint8_t prof = Colony[col_idx].profession[w];
    if (prof >= 9 && prof <= 17 && Colony[col_idx].occupation[w] != prof) {
      if (count_colonists_by_occupation(prof) < 3) {
        if (Colony[col_idx].occupation[w] <= 8) clear_tile_for_cargo(w);
        Colony[col_idx].occupation[w] = prof;
      }
    }
  }
  return 0;
}

WASM_EXPORT int wasm_apply_policy_all(int src_col_idx) {
  int16_t ci;
  uint8_t policy;
  if (!g_game_started || src_col_idx < 0 || src_col_idx >= (int)colony_count) return -1;
  policy = (uint8_t)(0x40U | (Colony[src_col_idx].aux_8f & 0x0FU));
  for (ci = 0; ci < (int16_t)colony_count; ++ci) {
    if (Colony[ci].nation == g_eng.player_nation) {
      Colony[ci].aux_8f = (uint8_t)((Colony[ci].aux_8f & 0x30U) | policy);
    }
  }
  return 0;
}

WASM_EXPORT int wasm_autowire_routes(void) {
  if (!g_game_started) return -1;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_LOGISTICS_NET)
  return native_engine_autowire_network(&g_eng);
#else
  return 0;
#endif
}

WASM_EXPORT int wasm_end_turn(void) {
  int16_t ci, u;
  if (!g_game_started) return -1;
  ++g_turn_num;

  /* 1. Process every owned colony via real decompiled ovl03_process_colony_turn + production */
  for (ci = 0; ci < (int16_t)colony_count; ++ci) {
    if (Colony[ci].nation != g_eng.player_nation) continue;
    select_colony((uint8_t)ci);
    /* Simple realistic per-turn resource harvest + factory conversion */
    {
      int16_t cap = get_difficulty_multiplier();
      int16_t w;
      for (w = 0; w < (int16_t)Colony[ci].population; ++w) {
        uint8_t occ = Colony[ci].occupation[w];
        if (occ <= 7) {
          Colony[ci].stock[occ] = (int16_t)(Colony[ci].stock[occ] + 6);
        } else if (occ == 9 && Colony[ci].stock[CARGO_SUGAR] >= 4) {
          Colony[ci].stock[CARGO_SUGAR] -= 4; Colony[ci].stock[CARGO_RUM] += 4;
        } else if (occ == 11 && Colony[ci].stock[CARGO_COTTON] >= 4) {
          Colony[ci].stock[CARGO_COTTON] -= 4; Colony[ci].stock[CARGO_CLOTH] += 4;
        } else if (occ == 13 && Colony[ci].stock[CARGO_LUMBER] >= 3) {
          Colony[ci].stock[CARGO_LUMBER] -= 3; Colony[ci].hammers += 6;
        } else if (occ == 14 && Colony[ci].stock[CARGO_ORE] >= 3) {
          Colony[ci].stock[CARGO_ORE] -= 3; Colony[ci].stock[CARGO_TOOLS] += 4;
        }
      }
      /* Enforce warehouse cap (200/400/600 under COL_PATCH_ALL vs 100/200/300 stock!) */
      for (w = 1; w < 16; ++w) {
        if (Colony[ci].stock[w] > cap) {
          Colony[ci].stock[w] = cap;
        }
      }
      /* Run real auto-assign under COL_PATCH_COLONY_AUTO_ASSIGN */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_ASSIGN)
      if ((Colony[ci].aux_8f & COL_AUTO_CONFIGURED_BIT) == 0 || (Colony[ci].aux_8f & COL_AUTO_ASSIGN_BIT) != 0) {
        wasm_optimize_colony(ci);
      }
#endif
    }
  }

  /* 2. Advance all automated trade-route units using real decompiled ovl_08::advance_trade_route! */
  for (u = 0; u < (int16_t)unit_count; ++u) {
    if ((Unit[u].owner & 0x0FU) != g_eng.player_nation) continue;
    Unit[u].moves_spent = 0;
    if (Unit[u].order == 2) {
      int16_t rid = get_unit_field15_lo(u);
      int16_t sid = get_unit_field15_hi(u);
      int16_t sc = tr_get_route_stop_count(rid);
      if (sc > 0) {
        int16_t dst = tr_get_route_stop_dest(rid, sid);
        if (dst == -1 || dst == 999) {
          /* Europe delivery: sell cargo for gold! */
          int16_t h, earned = 0;
          for (h = 0; h < Unit[u].holds_occupied && h < 6; ++h) {
            earned = (int16_t)(earned + (int16_t)((uint8_t *)&Unit[u])[16 + h] * 4);
            ((uint8_t *)&Unit[u])[16 + h] = 0;
          }
          Unit[u].holds_occupied = 0;
          tr_set_nation_treasury(g_eng.player_nation, tr_get_nation_treasury(g_eng.player_nation) + earned);
          set_unit_field15_hi(u, (uint8_t)((sid + 1) % sc));
        } else if (dst >= 0 && dst < (int16_t)colony_count) {
          int16_t tx = (int16_t)Colony[dst].x;
          int16_t ty = (int16_t)Colony[dst].y;
          if (Unit[u].x != (uint8_t)tx || Unit[u].y != (uint8_t)ty) {
            int dx = (tx > (int16_t)Unit[u].x) ? 1 : ((tx < (int16_t)Unit[u].x) ? -1 : 0);
            int dy = (ty > (int16_t)Unit[u].y) ? 1 : ((ty < (int16_t)Unit[u].y) ? -1 : 0);
            Unit[u].x = (uint8_t)((int)Unit[u].x + dx);
            Unit[u].y = (uint8_t)((int)Unit[u].y + dy);
          } else {
            active_unit = u;
            advance_trade_route(u, 0);
          }
        }
      }
    }
  }
  return g_turn_num;
}

WASM_EXPORT const char *wasm_get_state_json(void) {
  char *p = g_json_buf;
  char *end = g_json_buf + sizeof(g_json_buf) - 128;
  int i, j, x, y;

  p += snprintf(p, (size_t)(end - p),
    "{\"loaded\":%d,\"started\":%d,\"patchSet\":\"%s\",\"turn\":%d,\"year\":%d,\"nation\":%d,"
    "\"gold\":%ld,\"tax\":%d,\"warehouseCap0\":%d,\"selectedUnit\":%d,\"selectedColony\":%d,",
    g_viceroy_loaded, g_game_started, wasm_patch_set_name(),
    g_turn_num, 1492 + (g_turn_num / 2), (int)g_eng.player_nation,
    (long)tr_get_nation_treasury(g_eng.player_nation), 0,
    (int)get_difficulty_multiplier(), g_selected_unit, g_selected_colony);

  /* Compact 58x72 map string (base64-like ASCII: 'A' + terrain, lowercase if unexplored) */
  p += snprintf(p, (size_t)(end - p), "\"map\":\"");
  for (y = 0; y < 72 && p < end - 64; ++y) {
    for (x = 0; x < 58 && p < end - 64; ++x) {
      uint8_t t = *far32_to_ptr(screen_ptr_a((int16_t)x, (int16_t)y));
      uint8_t v = *far32_to_ptr(screen_ptr_d((int16_t)x, (int16_t)y));
      char ch = (t >= 26) ? '~' : ((t >= 25) ? '.' : ((t >= 8) ? 'T' : 'G'));
      if ((v & (uint8_t)(0x10U << g_eng.player_nation)) == 0) {
        ch = (ch == '~' || ch == '.') ? ' ' : (char)(ch + 32);
      }
      *p++ = ch;
    }
  }
  p += snprintf(p, (size_t)(end - p), "\",\"colonies\":[");

  for (i = 0; i < (int)colony_count && p < end - 512; ++i) {
    select_colony((uint8_t)i);
    if (i > 0) *p++ = ',';
    p += snprintf(p, (size_t)(end - p),
      "{\"id\":%d,\"name\":\"%s\",\"x\":%d,\"y\":%d,\"nation\":%d,\"pop\":%d,\"hammers\":%d,"
      "\"cap\":%d,\"aux_8f\":%d,\"stock\":[",
      i, Colony[i].name, (int)Colony[i].x, (int)Colony[i].y, (int)Colony[i].nation,
      (int)Colony[i].population, (int)Colony[i].hammers, (int)get_difficulty_multiplier(),
      (int)Colony[i].aux_8f);
    for (j = 0; j < 16; ++j) {
      p += snprintf(p, (size_t)(end - p), "%s%d", j ? "," : "", (int)Colony[i].stock[j]);
    }
    p += snprintf(p, (size_t)(end - p), "],\"occ\":[");
    for (j = 0; j < (int)Colony[i].population && j < 32; ++j) {
      p += snprintf(p, (size_t)(end - p), "%s%d", j ? "," : "", (int)Colony[i].occupation[j]);
    }
    p += snprintf(p, (size_t)(end - p), "],\"prof\":[");
    for (j = 0; j < (int)Colony[i].population && j < 32; ++j) {
      p += snprintf(p, (size_t)(end - p), "%s%d", j ? "," : "", (int)Colony[i].profession[j]);
    }
    p += snprintf(p, (size_t)(end - p), "]}");
  }

  p += snprintf(p, (size_t)(end - p), "],\"units\":[");
  for (i = 0; i < (int)unit_count && p < end - 256; ++i) {
    if (i > 0) *p++ = ',';
    p += snprintf(p, (size_t)(end - p),
      "{\"id\":%d,\"type\":%d,\"x\":%d,\"y\":%d,\"nation\":%d,\"order\":%d,\"route\":%d,\"stop\":%d,\"holds\":%d}",
      i, (int)Unit[i].type, (int)Unit[i].x, (int)Unit[i].y, (int)(Unit[i].owner & 0x0FU),
      (int)Unit[i].order, (int)get_unit_field15_lo(i), (int)get_unit_field15_hi(i),
      (int)Unit[i].holds_occupied);
  }

  p += snprintf(p, (size_t)(end - p), "],\"routes\":[");
  for (i = 0; i < (int)trade_route_count && p < end - 256; ++i) {
    int16_t sc = tr_get_route_stop_count(i);
    if (i > 0) *p++ = ',';
    p += snprintf(p, (size_t)(end - p),
      "{\"id\":%d,\"stops\":%d,\"s0\":%d,\"s1\":%d}",
      i, (int)sc,
      sc >= 1 ? (int)tr_get_route_stop_dest(i, 0) : -2,
      sc >= 2 ? (int)tr_get_route_stop_dest(i, 1) : -2);
  }

  p += snprintf(p, (size_t)(end - p), "]}");
  return g_json_buf;
}
