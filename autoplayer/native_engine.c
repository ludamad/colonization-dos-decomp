/* Native C Recompilation Engine — emulates normal UI-legal Colonization
 * keyboard/mouse inputs directly on top of ALL 16 REAL decompiled 1994 modules:
 *   - src/resident/seg001_map_units_combat.c
 *   - src/resident/seg002_colony_economy.c
 *   - src/overlays/ovl_03_colony_turn_endgame.c
 *   - src/overlays/ovl_04_europe_market.c
 *   - src/overlays/ovl_06_independence_congress.c
 *   - src/overlays/ovl_07_unit_movement.c
 *   - src/overlays/ovl_08_orders_routes_ocean.c
 *   - src/overlays/ovl_11_native_missions.c
 *   - src/overlays/ovl_12_native_ai_trade.c
 *   - src/overlays/ovl_13_european_ai.c
 *   - src/overlays/ovl_14_ai_colony_planner.c
 *   - src/overlays/ovl_15_diplomacy.c
 *   - src/overlays/ovl_16_combat.c
 *   - src/overlays/ovl_18_trade_route_editor.c
 *   - src/overlays/ovl_19_pathfinding.c
 *   - src/overlays/ovl_20_world_mapgen.c
 */
#include <stdio.h>
#include "native_engine.h"
#include "../tests/trade_route_harness.h"
#include "../tests/ovl_full_bridge.h"
#include "../tests/ovl_ai_bridge.h"

/* Avoid <string.h> alongside overlay_stubs.h (which declares DOS strcpy). */
static void eng_zero(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}

/* Real decompiled functions from ovl_08 & ovl_20 */
extern void found_colony(int16_t unit_index);
extern void finish_clearcut_or_plow(int16_t unit_index);
extern void finish_road_construction(int16_t unit_index);
extern uint8_t *pioneer_terrain_at(int16_t x, int16_t y);
extern uint8_t *pioneer_flags_at(int16_t x, int16_t y);
extern void ovl20_generate_world_map(int16_t existing_map);
extern void ovl20_initialize_native_settlements(void);
extern void ovl20_score_settlement_tiles(void);
extern void ovl20_build_region_links(void);
extern void ovl03_process_active_nation_colonies_and_refits(void);
extern void rebuild_native_census(int16_t tribe_index);
extern void ovl16_seed_random(uint16_t seed);
extern int16_t order_active_nation;

/* Deterministic combat/REF xorshift32 PRNG (ensures bit-exact replay tapes). */
static uint32_t eng_rand_u32(NativeEngine *eng) {
  uint32_t x = eng->combat_rng;
  if (x == 0U) x = 0x17761492U;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  eng->combat_rng = x;
  return x;
}

static int16_t eng_rand_range(NativeEngine *eng, int16_t bound) {
  if (bound <= 1) return 0;
  return (int16_t)(eng_rand_u32(eng) % (uint32_t)bound);
}

/* ============================================================================
 * 1. Map, Unit, Colony & Strategic Helper Queries (read-only over real state)
 * ============================================================================ */
static int is_ship(uint8_t t) { return (t >= 13U && t <= 18U) ? 1 : 0; }
static int is_pioneer(uint8_t t) { return (t == TR_UNIT_PIONEER) ? 1 : 0; }
static int is_colonist_founder(uint8_t t) {
  return (t == TR_UNIT_FREE_COLONIST || t == TR_UNIT_PIONEER) ? 1 : 0;
}
static int is_land_combat(uint8_t t) {
  /* 1=Soldier, 4=Dragoon, 6=Regular, 7=Continental Army, 8=Cavalry,
   * 9=Continental Cavalry, 11=Artillery */
  return (t == 1U || t == 4U || t == 6U || t == 7U || t == 8U || t == 9U || t == 11U) ? 1 : 0;
}

static int16_t abs_i16(int16_t v) { return (v < 0) ? (int16_t)-v : v; }

static int16_t chebyshev_dist(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
  int16_t dx = abs_i16((int16_t)(x1 - x2));
  int16_t dy = abs_i16((int16_t)(y1 - y2));
  return (dx > dy) ? dx : dy;
}

static int dir_toward(int16_t x, int16_t y, int16_t tx, int16_t ty) {
  int16_t dx = (tx > x) ? 1 : ((tx < x) ? -1 : 0);
  int16_t dy = (ty > y) ? 1 : ((ty < y) ? -1 : 0);
  int d;
  if (dx == 0 && dy == 0) return -1;
  for (d = 0; d < 8; ++d) {
    if (x_offsets[d] == dx && y_offsets[d] == dy) return d;
  }
  return -1;
}

static int16_t find_owned_colony_at(uint8_t nation, uint8_t x, uint8_t y);

/* Pure read-only BFS (zero game-global mutations!) that returns the first step
 * direction (0..7) for a ship or land unit to reach either a target tile (tx, ty)
 * or (when tx < 0) the nearest high-seas tile (terrain == 26). Navigates cleanly
 * around peninsulas, bays, and islands on both synthetic and 1492 ovl_20 maps! */
static int bfs_first_dir(int16_t sx, int16_t sy, int16_t tx, int16_t ty,
                         int is_naval, uint8_t nation) {
  uint8_t first_dir[58 * 72];
  uint16_t qx[58 * 72];
  uint16_t qy[58 * 72];
  uint16_t head = 0, tail = 0;
  int16_t mw = (int16_t)map_size_x;
  int16_t mh = (int16_t)map_size_y;
  int d;

  if (mw <= 0 || mh <= 0 || mw > 58 || mh > 72) return -1;
  if (sx < 0 || sx >= mw || sy < 0 || sy >= mh) return -1;
  if (tx >= 0 && sx == tx && sy == ty) return -1;
  eng_zero(first_dir, sizeof(first_dir));
  first_dir[sy * mw + sx] = 0xFFU; /* visited origin */

  for (d = 0; d < 8; ++d) {
    int16_t nx = (int16_t)(sx + x_offsets[d]);
    int16_t ny = (int16_t)(sy + y_offsets[d]);
    int ok = 0;
    if (nx < 0 || nx >= mw || ny < 0 || ny >= mh) continue;
    if (tx >= 0 && nx == tx && ny == ty) return d;
    if (is_naval) {
      if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0) ok = 1;
      else if (find_owned_colony_at(nation, (uint8_t)nx, (uint8_t)ny) >= 0) ok = 1;
    } else {
      if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) == 0) {
        int16_t fc = get_indian_nation_at_tile((uint8_t)nx, (uint8_t)ny);
        int16_t nv = get_european_at_tile((uint8_t)nx, (uint8_t)ny);
        if ((fc < 0 || fc == (int16_t)nation) && nv < 0) ok = 1;
      }
    }
    if (!ok) continue;
    if (tx < 0 && is_naval && get_terrain_type_ex((uint8_t)nx, (uint8_t)ny) == 26) {
      return d;
    }
    first_dir[ny * mw + nx] = (uint8_t)(d + 1);
    qx[tail] = (uint16_t)nx;
    qy[tail] = (uint16_t)ny;
    ++tail;
  }

  while (head < tail) {
    int16_t cx = (int16_t)qx[head];
    int16_t cy = (int16_t)qy[head];
    uint8_t fd = first_dir[cy * mw + cx];
    ++head;
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)(cx + x_offsets[d]);
      int16_t ny = (int16_t)(cy + y_offsets[d]);
      int idx;
      if (nx < 0 || nx >= mw || ny < 0 || ny >= mh) continue;
      idx = ny * mw + nx;
      if (first_dir[idx] != 0U) continue;
      if (tx >= 0 && nx == tx && ny == ty) return (int)(fd - 1U);
      if (is_naval) {
        if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) == 0) continue;
        if (tx < 0 && get_terrain_type_ex((uint8_t)nx, (uint8_t)ny) == 26) {
          return (int)(fd - 1U);
        }
      } else {
        if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0) continue;
        {
          int16_t fc = get_indian_nation_at_tile((uint8_t)nx, (uint8_t)ny);
          int16_t nv = get_european_at_tile((uint8_t)nx, (uint8_t)ny);
          if ((fc >= 0 && fc != (int16_t)nation) || nv >= 0) continue;
        }
      }
      first_dir[idx] = fd;
      qx[tail] = (uint16_t)nx;
      qy[tail] = (uint16_t)ny;
      ++tail;
    }
  }
  return -1;
}

static int16_t find_owned_colony_at(uint8_t nation, uint8_t x, uint8_t y) {
  uint16_t i;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation && Colony[i].x == x && Colony[i].y == y) {
      return (int16_t)i;
    }
  }
  return -1;
}

static int16_t find_any_colony_at(uint8_t x, uint8_t y) {
  uint16_t i;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].x == x && Colony[i].y == y) return (int16_t)i;
  }
  return -1;
}

static int tile_has_adjacent_ocean(int16_t x, int16_t y) {
  int d;
  for (d = 0; d < 8; ++d) {
    int16_t ax = (int16_t)(x + x_offsets[d]);
    int16_t ay = (int16_t)(y + y_offsets[d]);
    if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) != 0 &&
        check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) {
      return 1;
    }
  }
  return 0;
}

/* Pure read-only population-weighted global Sons of Liberty % (exact formula
 * matching seg001::calc_colony_rebel_percent without mutating current_colony!). */
static uint8_t calc_global_rebel_pct(uint8_t nation) {
  uint16_t i;
  int32_t total_pop = 0;
  int32_t weighted = 0;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation && Colony[i].population > 0) {
      int32_t div = (int32_t)Colony[i].rebel_divisor;
      int32_t rp = 0;
      if (div > 0) {
        rp = ((int32_t)Colony[i].rebel_dividend * 100) / div;
      }
      if (get_nation_bit_flag(nation, 18) != 0 && nation < 4U &&
          Player[nation].control == 0) {
        rp += 20;
      }
      if (rp < 0) rp = 0;
      if (rp > 100) rp = 100;
      weighted += rp * (int32_t)Colony[i].population;
      total_pop += (int32_t)Colony[i].population;
    }
  }
  if (total_pop <= 0) return 0;
  return (uint8_t)(weighted / total_pop);
}

/* Evaluates colony site quality for tile (x, y); negative if ineligible. */
static int16_t score_colony_site(uint8_t nation, int16_t x, int16_t y) {
  int16_t terrain;
  int16_t score = 15;
  uint16_t i;

  if (check_bounds_2d((uint8_t)x, (uint8_t)y) == 0) return -100;
  if (check_tile_is_ocean((uint8_t)x, (uint8_t)y) != 0) return -100;
  if (get_indian_nation_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -100;
  if (get_european_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -100;

  /* Avoid founding directly adjacent to another colony (distance < 2). */
  for (i = 0; i < colony_count; ++i) {
    if (chebyshev_dist(x, y, (int16_t)Colony[i].x, (int16_t)Colony[i].y) < 2) {
      return -50;
    }
  }

  terrain = get_terrain_type_ex((uint8_t)x, (uint8_t)y);
  if (terrain == 2 || terrain == 3 || terrain == 4) score = (int16_t)(score + 15);
  /* Prefer coastal ports (+20) so our ships can directly export goods & deliver Tools/Troops,
   * and so losing 1 port never triggers instant ovl_03 coastal-loss defeat! */
  if (tile_has_adjacent_ocean(x, y)) score = (int16_t)(score + 20);
  /* Prefer sites with adjacent forest (terrain 8..23) for Lumber/Forts + land tiles for growth!
   * Penalize treeless sites (-28 if forests == 0) so we never trap a colony at 0 lumber/hammers! */
  {
    int d, forests = 0, land_adj = 0, ore_adj = 0;
    for (d = 0; d < 8; ++d) {
      int16_t ax = (int16_t)(x + x_offsets[d]);
      int16_t ay = (int16_t)(y + y_offsets[d]);
      if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) != 0 &&
          check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) == 0) {
        int16_t at = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
        ++land_adj;
        if (at >= 8 && at < 24 && forests < 3) {
          score = (int16_t)(score + 14);
          ++forests;
        }
        if ((at == 27 || at == 28 || at == 1 || at == 7) && ore_adj < 2) {
          score = (int16_t)(score + 6);
          ++ore_adj;
        }
      }
    }
    if (forests == 0) score = (int16_t)(score - 28);
    if (land_adj <= 1) score = (int16_t)(score - 15);
  }
  (void)nation;
  return score;
}

static int ship_has_passengers(int16_t ship_idx) {
  int on_ocean = (check_bounds_2d(Unit[ship_idx].x, Unit[ship_idx].y) != 0 &&
                  check_tile_is_ocean(Unit[ship_idx].x, Unit[ship_idx].y) != 0);
  int16_t cur = find_unit_chain_tail_a(ship_idx);
  while (cur >= 0) {
    if (cur != ship_idx && !is_ship(Unit[cur].type)) {
      /* On ocean, any land unit on the ship's tile is a passenger.
       * In Europe harbor OR docked inside an owned colony, ONLY land units explicitly
       * embarked/sentry (order == 1) are aboard the ship — NEVER colony garrisons (order 0/6)! */
      if (on_ocean || Unit[cur].order == 1U) return 1;
    }
    cur = get_unit_next_link(cur);
  }
  return 0;
}

static uint8_t count_owned_ships(uint8_t nation) {
  uint16_t i;
  uint8_t n = 0;
  for (i = 0; i < unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == nation && is_ship(Unit[i].type)) ++n;
  }
  return n;
}

static uint16_t count_owned_colonies(uint8_t nation) {
  uint16_t i, n = 0;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation) ++n;
  }
  return n;
}

/* Counts REF ground combat units currently landed on the map plus King-held colonies. */
static uint16_t count_ref_units_on_map(void) {
  uint16_t i, n = 0;
  if ((game_options_low & 0x01U) == 0U) return 0;
  for (i = 0; i < unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == ovl03_king_nation_byte &&
        check_bounds_2d(Unit[i].x, Unit[i].y) != 0 &&
        is_land_combat(Unit[i].type)) {
      ++n;
    }
  }
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == ovl03_king_nation_byte) {
      ++n;
    }
  }
  return n;
}

/* Finds the strongest defending unit belonging to `target_owner` on tile (tx, ty). */
static int16_t find_best_defender_at(uint8_t target_owner, uint8_t tx, uint8_t ty, int16_t attacker_idx) {
  int16_t cur = find_unit_at_tile((int16_t)tx, (int16_t)ty);
  int16_t best = -1;
  int16_t best_score = -1;
  while (cur >= 0) {
    if ((Unit[cur].owner & 0x0FU) == target_owner && !is_ship(Unit[cur].type)) {
      int16_t sc = calc_ai_combat_score(cur, attacker_idx);
      if (sc > best_score) {
        best_score = sc;
        best = cur;
      }
    }
    cur = get_unit_next_link(cur);
  }
  return best;
}

/* ============================================================================
 * 2. REAL 1994 Combat Resolution (delegates 100% to ovl_16_combat.c::ov16_resolve_attack)
 * ============================================================================ */
static uint16_t count_nation_units_total(uint8_t nation) {
  uint16_t i, n = 0;
  for (i = 0; i < unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == nation) ++n;
  }
  return n;
}

/* Executes authentic 1994 combat via REAL src/overlays/ovl_16_combat.c::ov16_resolve_attack()!
 * Zero custom combat formulas: uses the exact decompiled King +50% colony bonus,
 * Tory (100 - rebel_pct)% bonus, Artillery -75% open-terrain penalty / +100% vs Natives,
 * Fort/Fortress defense, George Washington promotion, demotion, colony capture & looting! */
static int resolve_combat_real(NativeEngine *eng, int16_t attacker_idx, uint8_t tx, uint8_t ty) {
  uint16_t player_before = count_nation_units_total(eng->player_nation);
  uint16_t ref_before = (royal_nation >= 0) ? count_nation_units_total((uint8_t)royal_nation) : 0;
  uint16_t cols_before = count_owned_colonies(eng->player_nation);
  int16_t res;

  if (attacker_idx < 0 || attacker_idx >= (int16_t)unit_count) return 0;
  /* Zero movement cheat: let REAL ovl_16 apply authentic partial-move scaling! */
  ++eng->stats.combat_battles;
  ov16_resolve_attack(attacker_idx, (int16_t)tx, (int16_t)ty, 0, 1);
  res = 1;

  /* Update telemetry from actual unit/colony outcomes mutated by ovl_16 */
  {
    uint16_t player_after = count_nation_units_total(eng->player_nation);
    uint16_t ref_after = (royal_nation >= 0) ? count_nation_units_total((uint8_t)royal_nation) : 0;
    uint16_t cols_after = count_owned_colonies(eng->player_nation);
    if (player_after < player_before) {
      eng->stats.player_units_lost += (uint32_t)(player_before - player_after);
    }
    if (ref_after < ref_before) {
      eng->stats.ref_units_killed += (uint32_t)(ref_before - ref_after);
    }
    if (cols_after < cols_before) {
      eng->stats.colonies_captured_by_ref += (uint32_t)(cols_before - cols_after);
    }
  }
  return (res != 0) ? 1 : 0;
}

/* ============================================================================
 * 3. Colony Management & Worker Optimization Helpers (UI-legal colony view)
 * ============================================================================ */
/* Selects the next highest-priority build project for `col_idx` using authentic
 * Colonization progression: Docks -> Lumber Mill -> Stockade -> Armory ->
 * Printing Press -> Warehouse -> Magazine -> Fort -> Newspaper -> Fortress -> Artillery! */
static void colony_choose_next_build(int16_t col_idx) {
  static const uint8_t build_order[] = {
    BUILDING_DOCKS,             /* 52h, 0t (coastal — unlocks 4-food Fishermen!) */
    BUILDING_LUMBER_MILL,       /* 52h, 0t, pop>=3 (doubles hammers — skipped if 0 adjacent forests!) */
    BUILDING_STOCKADE,          /* 64h, 0t, pop>=3 (+100% defense, prereq for Fort) */
    BUILDING_WAREHOUSE,         /* 80h, 0t (raises stock cap 100->200 — skipped if treeless so Fort isn't blocked!) */
    BUILDING_FORT,              /* 120h, 100t, pop>=3 (+150% defense + coastal cannon!) */
    BUILDING_ARMORY,            /* 52h, 0t (produces muskets + unlocks Artillery) */
    BUILDING_PRINTING_PRESS,    /* 52h, 20t (+50% Liberty Bells!) */
    BUILDING_NEWSPAPER,         /* 120h, 50t, pop>=4 (+100% Liberty Bells -> 90%+ rebels strips King Tory bonus!) */
    42,                         /* Construction ID 42 = Artillery (192h, 40t -> fort & REF crusher!) */
    BUILDING_FORTRESS,          /* 320h, 200t, pop>=8 (+200% defense!) */
    BUILDING_MAGAZINE,          /* 120h, 50t, pop>=8 (doubles muskets!) */
    BUILDING_FUR_TRADING_POST,  /* 64h, 0t (doubles Coats output!) */
    BUILDING_RUM_DISTILLERY,    /* 64h, 0t (doubles Rum output!) */
    BUILDING_CHURCH             /* 64h, 20t (Crosses -> free Europe immigrants!) */
  };
  int k, d, adj_forests = 0;
  uint16_t ui, mil_cnt = 0;
  select_colony((uint8_t)col_idx);
  for (d = 0; d < 8; ++d) {
    int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
    int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
    if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) != 0 &&
        check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) == 0) {
      int16_t ft = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
      if (ft >= 8 && ft < 24) ++adj_forests;
    }
  }
  for (ui = 0; ui < unit_count; ++ui) {
    if ((Unit[ui].owner & 0x0FU) == Colony[col_idx].nation && is_land_combat(Unit[ui].type)) {
      ++mil_cnt;
    }
  }

  for (k = 0; k < (int)(sizeof(build_order) / sizeof(build_order[0])); ++k) {
    uint8_t id = build_order[k];
    int16_t tools_req = 0;
    if (id < 42U) {
      if (get_colony_flag_bit_cur(id) != 0) continue; /* Already built */
      if (id == BUILDING_DOCKS && (Colony[col_idx].production_bonus_flags & 0x40U) == 0U) continue;
      /* Never waste time building Lumber Mill or Warehouse ahead of Fort in a treeless colony! */
      if ((id == BUILDING_LUMBER_MILL ||
           (id == BUILDING_WAREHOUSE && get_colony_flag_bit_cur(BUILDING_FORT) == 0)) &&
          adj_forests == 0 && Colony[col_idx].stock[CARGO_LUMBER] < 10) {
        continue;
      }
      if (BuildingRecord[id].prerequisite_flag >= 0 &&
          get_colony_flag_bit_cur((uint8_t)BuildingRecord[id].prerequisite_flag) == 0) {
        continue;
      }
      if ((int16_t)Colony[col_idx].population < (int16_t)BuildingRecord[id].minimum_population) {
        continue;
      }
      get_unit_cost_and_moves(id, &tools_req);
      /* NEVER skip BUILDING_FORT just because tools < 100: locking Fort in production
       * lets hammers bank to 120, stops Artillery from burning our Tools before Fort
       * finishes, and enables Colony View Rush-Buy ('y') to complete the Fort immediately! */
      if (id != BUILDING_FORT && tools_req > 0 && Colony[col_idx].stock[CARGO_TOOLS] < tools_req) {
        continue;
      }
      Colony[col_idx].building_in_production = id;
      return;
    } else {
      /* Build Artillery (construction_id 42 -> unit_type 11) continuously while army < 54,
       * AFTER coastal colonies have completed their Fort so Artillery never starves Fort Tools! */
      int is_coastal = ((Colony[col_idx].production_bonus_flags & 0x40U) != 0U);
      int has_fort = (get_colony_flag_bit_cur(BUILDING_FORT) != 0);
      if (mil_cnt < 54U && get_colony_flag_bit_cur(BUILDING_ARMORY) != 0 &&
          (!is_coastal || has_fort) &&
          Colony[col_idx].stock[CARGO_TOOLS] >= 40) {
        Colony[col_idx].building_in_production = 42;
        return;
      }
    }
  }
  /* Fallback: build Artillery if Armory built (even while accumulating Ore/Tools), else Stockade / Armory */
  if (get_colony_flag_bit_cur(BUILDING_ARMORY) != 0) {
    Colony[col_idx].building_in_production = 42;
  } else if (get_colony_flag_bit_cur(BUILDING_STOCKADE) == 0 && Colony[col_idx].population >= 3) {
    Colony[col_idx].building_in_production = BUILDING_STOCKADE;
  } else if (get_colony_flag_bit_cur(BUILDING_ARMORY) == 0) {
    Colony[col_idx].building_in_production = BUILDING_ARMORY;
  }
}

/* Returns 1 if cargo type `c` is a profitable cash export to Europe (not Food, Lumber, Ore, Tools, Muskets). */
static int is_export_cargo(int16_t c) {
  return (c == CARGO_SUGAR || c == CARGO_TOBACCO || c == CARGO_COTTON ||
          c == CARGO_FURS  || c == CARGO_SILVER  || c == CARGO_RUM    ||
          c == CARGO_CIGARS|| c == CARGO_CLOTH   || c == CARGO_COATS) ? 1 : 0;
}

static int is_import_cargo(int16_t c) {
  return (c == CARGO_TOOLS || c == CARGO_MUSKETS || c == CARGO_HORSES) ? 1 : 0;
}

static int ship_has_import_cargo(int16_t ship_idx) {
  uint8_t s;
  for (s = 0; s < Unit[ship_idx].holds_occupied; ++s) {
    int16_t ct = get_sorted_pos(ship_idx, s);
    if (is_import_cargo(ct)) return 1;
  }
  return 0;
}

static int ship_has_export_cargo(int16_t ship_idx) {
  uint8_t s;
  for (s = 0; s < Unit[ship_idx].holds_occupied; ++s) {
    int16_t ct = get_sorted_pos(ship_idx, s);
    if (is_export_cargo(ct)) return 1;
  }
  return 0;
}

/* Loads the highest-value non-boycotted export commodity from current_colony onto ship `u`.
 * Uses real seg002/seg001 cargo hold helpers; never strips colony Tools/Muskets/Lumber/Ore!
 * Prefers full loads (>=60 raw or >=40 refined) so ships earn 1000-4000g per crossing! */
static int load_best_export_cargo(int16_t u, uint8_t nation) {
  int16_t best_c = -1;
  int32_t best_val = 0;
  int16_t c;
  uint16_t boyc = (nation < 4U) ? Nation[nation].boycott_bitmap : 0U;

  if (!current_colony) return 1;
  for (c = 1; c <= 12; ++c) {
    int16_t amt, min_amt;
    int32_t val;
    if (!is_export_cargo(c)) continue;
    if ((boyc & (uint16_t)(1U << (uint16_t)c)) != 0U) continue;
    amt = current_colony->stock[c];
    min_amt = (c >= CARGO_SILVER) ? 25 : 35;
    if (amt < min_amt) continue;
    if (amt > 100) amt = 100;
    val = (int32_t)amt * (int32_t)(cargo_price_bytes[nation & 3U][c] + 1U);
    if (val > best_val) {
      best_val = val;
      best_c = c;
    }
  }
  if (best_c < 0) return 1;
  {
    int16_t space = 0;
    int16_t slot = calc_colony_slot_score(u, (uint8_t)best_c, &space);
    int16_t take;
    if (slot < 0 || space <= 0) return 1;
    take = current_colony->stock[best_c];
    if (take > space) take = space;
    if (take <= 0) return 1;
    current_colony->stock[best_c] = (int16_t)(current_colony->stock[best_c] - take);
    tr_give_unit_cargo(u, best_c, take);
    return 0;
  }
}

/* Optimizes colony worker roles for realistic growth + export economy + domestic war industry + Liberty Bells:
 *   - Food surplus (Farmers / coastal Fishermen) so colonies grow organically to pop 6..10
 *   - Lumberjack + Carpenter for Docks, Lumber Mill, Stockade, Fort, Fortress, Artillery
 *   - Pre-war Export Economy (Silver/Furs/Sugar/Tobacco/Cotton + Coats/Rum/Cigars/Cloth) -> Europe Gold!
 *   - Ore Miner + Blacksmith + Gunsmith (when Armory is built) for domestic Tools & Muskets!
 *   - Town Hall Statesmen for Founding Fathers, >=75% Rebel Sentiment, & Foreign Intervention! */
static void colony_optimize_workers(int16_t col_idx) {
  int pop;
  int i;
  int assigned_farmers = 0;
  int assigned_lumber = 0;
  int assigned_carpenter = 0;
  int assigned_exporter = 0;
  int assigned_artisan = 0;
  int assigned_ore = 0;
  int assigned_smith = 0;
  int assigned_gunsmith = 0;
  int assigned_statesmen = 0;
  int has_armory;
  int has_docks;
  int has_fort;
  int pre_war = ((game_options_low & 0x01U) == 0U);
  int16_t col_reb_now;
  uint16_t ui_mil, mil_cnt = 0;
  uint16_t boyc = (Colony[col_idx].nation < 4U) ? Nation[Colony[col_idx].nation].boycott_bitmap : 0U;
  uint8_t tile_used[8];

  select_colony((uint8_t)col_idx);
  pop = (int)Colony[col_idx].population;
  if (pop <= 0) return;

  has_armory = (get_colony_flag_bit_cur(BUILDING_ARMORY) != 0);
  has_docks  = (get_colony_flag_bit_cur(BUILDING_DOCKS) != 0);
  has_fort   = (get_colony_flag_bit_cur(BUILDING_FORT) != 0);
  col_reb_now = calc_colony_rebel_percent();
  for (ui_mil = 0; ui_mil < unit_count; ++ui_mil) {
    if ((Unit[ui_mil].owner & 0x0FU) == Colony[col_idx].nation && is_land_combat(Unit[ui_mil].type)) {
      ++mil_cnt;
    }
  }
  for (i = 0; i < 8; ++i) tile_used[i] = 0;
  for (i = 0; i < 20; ++i) Colony[col_idx].tiles[i] = -1;

  for (i = 0; i < pop && i < 32; ++i) {
    int d;
    /* 1. Food security: 1 food worker for pop<=3, 2 for pop<=7 (when food>=40 with Docks
     *    Fishermen = 4 food each!), 3 otherwise; plus emergency farmer only when food < 25! */
    int need_farmers = (pop <= 3) ? 1 : ((pop <= 7 && Colony[col_idx].stock[CARGO_FOOD] >= 40) ? 2 : 3);
    if (Colony[col_idx].stock[CARGO_FOOD] < 25 && need_farmers < pop - 1) {
      ++need_farmers;
    }
    if (assigned_farmers < need_farmers) {
      int best_d = -1;
      int best_is_fish = 0;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        int ocean;
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        ocean = (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0);
        if (ocean && !has_docks) continue;
        best_d = d;
        best_is_fish = ocean;
        if (ocean && has_docks) break; /* Docks Fisherman produces 4 food/turn! */
        if (!ocean && (get_terrain_type_ex((uint8_t)ax, (uint8_t)ay) & 8) == 0) break;
      }
      if (best_d >= 0) {
        tile_used[best_d] = 1;
        Colony[col_idx].occupation[i] = best_is_fish ? ASSIGN_FISHING : OCC_FARMING;
        Colony[col_idx].tiles[best_d] = (int8_t)i;
        ++assigned_farmers;
        continue;
      }
    }

    /* 1b. Revolutionary Liberty Bell Priority!
     *     Once a colony has its Fort (or we have >=12 army or it's year>=1660) and pop >= 4,
     *     dedicate 1-3 Town Hall Statesmen after food so Liberty Bells NEVER stall below 50%! */
    if ((pop >= 4 && ((has_fort && mil_cnt >= 6U) || mil_cnt >= 14U || year >= 1660U)) ||
        (!pre_war && pop >= 3)) {
      int urgent_statesmen = 0;
      if (!pre_war && col_reb_now < 90) {
        urgent_statesmen = (pop >= 6) ? 2 : 1;
      } else if (col_reb_now < 65) {
        urgent_statesmen = (mil_cnt >= 18U && pop >= 6) ? 3 : ((pop >= 5) ? 2 : 1);
      } else if (col_reb_now < 80) {
        urgent_statesmen = 1;
      }
      if (assigned_statesmen < urgent_statesmen) {
        Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
        ++assigned_statesmen;
        continue;
      }
    }

    /* 2. Pre-war Primary Cash-Crop / Fur / Silver Exporter FIRST (so export gold NEVER
     *    freezes during late-game buildup -> funds 10+ Europe Artillery, Tools & Muskets!) */
    if (pre_war && assigned_exporter == 0 && pop >= 4) {
      int best_d = -1;
      uint8_t best_occ = OCC_FUR_TRAPPING;
      int best_score = 0;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        int16_t t;
        uint8_t cand_occ = 0;
        int16_t cand_cargo = 0;
        int cand_score = 0;
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
        t = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
        if (t == 27) { cand_occ = OCC_SILVER_MINING; cand_cargo = CARGO_SILVER; cand_score = 40; }
        else if (t >= 8 && t < 24 &&
                 (assigned_lumber > 0 || Colony[col_idx].stock[CARGO_LUMBER] >= 35)) {
          cand_occ = OCC_FUR_TRAPPING; cand_cargo = CARGO_FURS; cand_score = 26;
        }
        else if (t == 5 || t == 6) { cand_occ = OCC_SUGAR_PLANTING; cand_cargo = CARGO_SUGAR; cand_score = 24; }
        else if (t == 4) { cand_occ = OCC_TOBACCO_PLANTING; cand_cargo = CARGO_TOBACCO; cand_score = 22; }
        else if (t == 3) { cand_occ = OCC_COTTON_PLANTING; cand_cargo = CARGO_COTTON; cand_score = 20; }
        if (cand_score > 0 && (boyc & (uint16_t)(1U << (uint16_t)cand_cargo)) == 0U &&
            cand_score > best_score) {
          best_score = cand_score;
          best_d = d;
          best_occ = cand_occ;
        }
      }
      if (best_d >= 0) {
        tile_used[best_d] = 1;
        Colony[col_idx].occupation[i] = best_occ;
        Colony[col_idx].tiles[best_d] = (int8_t)i;
        ++assigned_exporter;
        continue;
      }
    }

    /* 2b. Domestic Tools bottleneck breaker!
     *    If colony ALREADY has >= 120 hammers banked (enough for Fort/Newspaper/Artillery!)
     *    but lacks Tools (< 50), stop piling up wasted hammers and put workers on
     *    Ore Miner + Blacksmith so we NEVER stall at 800 hammers & 0 tools! */
    if ((Colony[col_idx].hammers >= 40 || Colony[col_idx].building_in_production == 42) &&
        Colony[col_idx].stock[CARGO_TOOLS] < 50) {
      if (assigned_smith == 0 && Colony[col_idx].stock[CARGO_ORE] >= 6) {
        Colony[col_idx].occupation[i] = ASSIGN_BLACKSMITHING;
        ++assigned_smith;
        continue;
      }
      if (assigned_ore == 0 && Colony[col_idx].stock[CARGO_ORE] < 30) {
        int ore_d = -1;
        for (d = 0; d < 8; ++d) {
          int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
          int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
          int16_t t;
          if (tile_used[d]) continue;
          if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
          if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
          t = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
          if (t == 27 || t == 28 || t == 0 || t == 1 || t == 6 || t == 7 || (t & 8) != 0) {
            ore_d = d;
            if (t == 27 || t == 28 || t == 1 || t == 7) break;
          }
        }
        if (ore_d >= 0) {
          tile_used[ore_d] = 1;
          Colony[col_idx].occupation[i] = ASSIGN_ORE_MINING;
          Colony[col_idx].tiles[ore_d] = (int8_t)i;
          ++assigned_ore;
          continue;
        }
      }
    }

    /* 3. Primary Carpenter (skip if already >= 220 hammers banked waiting on Tools,
     *    or if colony has < 3 lumber so a Lumberjack gets assigned first to feed wood!) */
    if (assigned_carpenter == 0 &&
        Colony[col_idx].stock[CARGO_LUMBER] >= 3 &&
        !(Colony[col_idx].hammers >= 220 && Colony[col_idx].stock[CARGO_TOOLS] < 40)) {
      Colony[col_idx].occupation[i] = ASSIGN_CARPENTRY;
      ++assigned_carpenter;
      continue;
    }

    /* 4. Lumberjack on an adjacent forest tile (when lumber < 45 & not capped on hammers) */
    if (assigned_lumber == 0 && Colony[col_idx].stock[CARGO_LUMBER] < 45 &&
        !(Colony[col_idx].hammers >= 220 && Colony[col_idx].stock[CARGO_TOOLS] < 40)) {
      int forest_d = -1;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        int16_t ft;
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
        ft = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
        if (ft >= 8 && ft < 24) {
          forest_d = d;
          break;
        }
      }
      if (forest_d >= 0) {
        tile_used[forest_d] = 1;
        Colony[col_idx].occupation[i] = OCC_LUMBERJACK;
        Colony[col_idx].tiles[forest_d] = (int8_t)i;
        ++assigned_lumber;
        continue;
      }
    }

    /* 4. Primary Town Hall Statesman (always 1 -> steady Founding Fathers & Rebel Sentiment) */
    if (assigned_statesmen == 0) {
      Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
      ++assigned_statesmen;
      continue;
    }

    /* 5. Primary Cash-Crop / Fur / Silver Exporter BEFORE 2nd Statesman so our fleet
     *    NEVER runs dry of export gold -> funds 10+ Europe Artillery, Tools & Muskets! */
    if (pre_war && assigned_exporter == 0) {
      int best_d = -1;
      uint8_t best_occ = OCC_FUR_TRAPPING;
      int best_score = 0;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        int16_t t;
        uint8_t cand_occ = 0;
        int16_t cand_cargo = 0;
        int cand_score = 0;
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
        t = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
        if (t == 27) { cand_occ = OCC_SILVER_MINING; cand_cargo = CARGO_SILVER; cand_score = 40; }
        else if (t >= 8 && t < 24 &&
                 (assigned_lumber > 0 || Colony[col_idx].stock[CARGO_LUMBER] >= 35)) {
          cand_occ = OCC_FUR_TRAPPING; cand_cargo = CARGO_FURS; cand_score = 26;
        }
        else if (t == 5 || t == 6) { cand_occ = OCC_SUGAR_PLANTING; cand_cargo = CARGO_SUGAR; cand_score = 24; }
        else if (t == 4) { cand_occ = OCC_TOBACCO_PLANTING; cand_cargo = CARGO_TOBACCO; cand_score = 22; }
        else if (t == 3) { cand_occ = OCC_COTTON_PLANTING; cand_cargo = CARGO_COTTON; cand_score = 20; }
        if (cand_score > 0 && (boyc & (uint16_t)(1U << (uint16_t)cand_cargo)) == 0U &&
            cand_score > best_score) {
          best_score = cand_score;
          best_d = d;
          best_occ = cand_occ;
        }
      }
      if (best_d >= 0) {
        tile_used[best_d] = 1;
        Colony[col_idx].occupation[i] = best_occ;
        Colony[col_idx].tiles[best_d] = (int8_t)i;
        ++assigned_exporter;
        continue;
      }
    }

    /* 6. 2nd Town Hall Statesman (drives Rebel Sentiment to 85-100% -> strips King Tory bonus!) */
    {
      int16_t col_reb = calc_colony_rebel_percent();
      int want_statesmen = (!pre_war || col_reb < 85) ? 2 : 1;
      if (assigned_statesmen < want_statesmen) {
        Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
        ++assigned_statesmen;
        continue;
      }
    }

    /* 7. Pre-War Artisan Refining (doubles raw Fur/Sugar/Tobacco/Cotton value -> Coats/Rum/Cigars/Cloth!) */
    if (pre_war && assigned_artisan == 0) {
      static const uint8_t raw_c[4] = { CARGO_FURS, CARGO_SUGAR, CARGO_TOBACCO, CARGO_COTTON };
      static const uint8_t fin_c[4] = { CARGO_COATS, CARGO_RUM, CARGO_CIGARS, CARGO_CLOTH };
      static const uint8_t art_occ[4] = { ASSIGN_FUR_TRADING, ASSIGN_RUM_DISTILLING, ASSIGN_CIGAR_MAKING, ASSIGN_WEAVING };
      int k;
      for (k = 0; k < 4; ++k) {
        if (Colony[col_idx].stock[raw_c[k]] >= 12 &&
            (boyc & (uint16_t)(1U << fin_c[k])) == 0U) {
          Colony[col_idx].occupation[i] = art_occ[k];
          ++assigned_artisan;
          break;
        }
      }
      if (assigned_artisan > 0) continue;
    }

    /* 8. 2nd Carpenter once Fort + Lumber Mill + Armory built & Tools>=40 -> rapid Artillery! */
    if (assigned_carpenter < 2 && has_armory &&
        get_colony_flag_bit_cur(BUILDING_LUMBER_MILL) != 0 &&
        get_colony_flag_bit_cur(BUILDING_FORT) != 0 &&
        Colony[col_idx].stock[CARGO_TOOLS] >= 40 &&
        Colony[col_idx].stock[CARGO_LUMBER] >= 12) {
      Colony[col_idx].occupation[i] = ASSIGN_CARPENTRY;
      ++assigned_carpenter;
      continue;
    }

    /* 6. Domestic War Industry (Ore -> Tools -> Muskets) without inflating King's REF!
     *    Wait until Fort is built before letting Gunsmith consume Tools! */
    if (assigned_gunsmith == 0 && has_armory &&
        get_colony_flag_bit_cur(BUILDING_FORT) != 0 &&
        Colony[col_idx].stock[CARGO_TOOLS] >= 50 &&
        Colony[col_idx].stock[CARGO_MUSKETS] < 150) {
      Colony[col_idx].occupation[i] = ASSIGN_GUNSMITHING;
      ++assigned_gunsmith;
      continue;
    }
    if (assigned_smith == 0 && Colony[col_idx].stock[CARGO_ORE] >= 6 &&
        Colony[col_idx].stock[CARGO_TOOLS] < 120) {
      Colony[col_idx].occupation[i] = ASSIGN_BLACKSMITHING;
      ++assigned_smith;
      continue;
    }
    if (assigned_ore == 0 && Colony[col_idx].stock[CARGO_ORE] < 30) {
      int ore_d = -1;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        int16_t t;
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
        t = get_terrain_type_ex((uint8_t)ax, (uint8_t)ay);
        if (t == 27 || t == 28 || t == 0 || t == 1 || t == 6 || t == 7) {
          ore_d = d;
          break;
        }
      }
      if (ore_d >= 0) {
        tile_used[ore_d] = 1;
        Colony[col_idx].occupation[i] = ASSIGN_ORE_MINING;
        Colony[col_idx].tiles[ore_d] = (int8_t)i;
        ++assigned_ore;
        continue;
      }
    }

    /* 7. Extra Town Hall Statesmen (up to 3) -> fast Founding Fathers & 80..100% Rebel Sentiment! */
    if (assigned_statesmen < 3) {
      Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
      ++assigned_statesmen;
      continue;
    }

    /* 8. Extra Carpenter */
    if (assigned_carpenter < 2) {
      Colony[col_idx].occupation[i] = ASSIGN_CARPENTRY;
      ++assigned_carpenter;
      continue;
    }
    Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
    ++assigned_statesmen;
  }

  init_colony_state_full();
}

/* ============================================================================
 * 4. REAL 1994 Declaration of Independence & REF Turn (ovl_06 + ovl_16!)
 * ============================================================================ */
static void declare_independence_real(NativeEngine *eng) {
  int n;
  if ((game_options_low & 0x01U) != 0U) return;

  /* Rebuild census for all 4 nations before real ovl_06::declare_independence()
   * selects the King successor slot & computes Foreign Intervention force pools! */
  for (n = 0; n < 4; ++n) rebuild_nation_census((int16_t)n);
  display_lookup_primary_index = (int16_t)eng->player_nation;
  ovl03_independence_year = year;
  ovl03_endgame_active = 1;
  ovl03_independence_pending = 0;

  /* REAL ovl_06_independence_congress.c::declare_independence() & mobilize_rebels()!
   * Uses authentic REF army size (royal_force_counts[0..3] grown by royal taxes +
   * yearly budget via grow_royal_expeditionary_force), seizes off-map ships, retires
   * rival nations, computes Foreign Intervention pool, and mobilizes Continentals! */
  declare_independence();
  mobilize_rebels((int16_t)eng->player_nation);

  eng->stats.independence_declared_turn = turn;
  rebuild_nation_census((int16_t)eng->player_nation);
  if (royal_nation >= 0 && royal_nation < 4) {
    rebuild_nation_census(royal_nation);
  }
}

/* ============================================================================
 * 5. Turn Selection & 100% REAL 16-Module End-of-Turn Processor (ZERO FAKE AI!)
 * ============================================================================ */
static void select_next_unit(NativeEngine *eng) {
  uint16_t scan;
  if (unit_count == 0) {
    eng->selected_unit = -1;
    active_unit = -1;
    return;
  }
  for (scan = 0; scan < unit_count; ++scan) {
    int16_t idx = (int16_t)((eng->unit_cursor + (int16_t)scan) % (int16_t)unit_count);
    uint8_t owner = (uint8_t)(Unit[idx].owner & 0x0FU);
    if (owner != eng->player_nation) continue;
    /* Acted flag marks explicit skip/wait or exhausted move budget */
    if (eng->unit_acted[idx]) continue;
    /* Skip units whose authentic movement budget is exhausted (e.g., 1/3 move roads!) */
    if (Unit[idx].moves_spent >= (uint8_t)get_unit_combat_strength(idx)) {
      eng->unit_acted[idx] = 1;
      continue;
    }
    /* Skip damaged ships (flags & 0x80) currently undergoing real ovl_03 drydock/Europe repair */
    if (is_ship(Unit[idx].type) && (Unit[idx].flags & 0x80U) != 0U) {
      continue;
    }
    /* Skip ships currently in mid-ocean transit lanes (-12, -16, -24, -28, -32) */
    if (check_bounds_2d(Unit[idx].x, Unit[idx].y) == 0 &&
        unit_at_route_destination(idx, TR_DEST_EUROPE) == 0) {
      continue;
    }
    /* Skip land units waiting on Europe dock (they board ships there) */
    if (!is_ship(Unit[idx].type) && unit_at_route_destination(idx, TR_DEST_EUROPE) != 0) {
      continue;
    }
    /* Skip land passengers still aboard a ship on water */
    if (!is_ship(Unit[idx].type) &&
        check_bounds_2d(Unit[idx].x, Unit[idx].y) != 0 &&
        check_tile_is_ocean(Unit[idx].x, Unit[idx].y) != 0) {
      continue;
    }
    /* Authentic Colonization fortified garrison sleep: fortified combat units inside
     * an owned colony stay asleep unless an enemy is nearby, the colony needs tuning,
     * or we are ready to Declare Independence! */
    if (Unit[idx].order == 6U && is_land_combat(Unit[idx].type) &&
        check_bounds_2d(Unit[idx].x, Unit[idx].y) != 0) {
      int16_t col = find_owned_colony_at(eng->player_nation, Unit[idx].x, Unit[idx].y);
      if (col >= 0) {
        int wake = 0;
        uint16_t ui;
        if (eng->colony_tuned_turn[col & 63] == 0U ||
            (uint16_t)(turn + 1U - eng->colony_tuned_turn[col & 63]) >= 4U) {
          wake = 1;
        }
        if (!wake && (game_options_low & 0x01U) == 0U &&
            calc_global_rebel_pct(eng->player_nation) >= 50U) {
          wake = 1;
        }
        /* During War of Independence, wake surplus garrison (>=5 non-Artillery, or >=7 Artillery)
         * to march out, liberate King-held colonies, and crush remaining REF units! */
        if (!wake && (game_options_low & 0x01U) != 0U && count_ref_units_on_map() > 0U) {
          uint16_t gar = 0;
          for (ui = 0; ui < unit_count; ++ui) {
            if ((Unit[ui].owner & 0x0FU) == eng->player_nation &&
                Unit[ui].x == Colony[col].x && Unit[ui].y == Colony[col].y &&
                is_land_combat(Unit[ui].type)) ++gar;
          }
          if ((Unit[idx].type != 11U && gar >= 5U) || gar >= 7U) wake = 1;
        }
        if (!wake) {
          for (ui = 0; ui < unit_count; ++ui) {
            uint8_t uo = (uint8_t)(Unit[ui].owner & 0x0FU);
            if (uo == eng->player_nation || check_bounds_2d(Unit[ui].x, Unit[ui].y) == 0) continue;
            if (is_ship(Unit[ui].type)) continue;
            if ((((game_options_low & 0x01U) != 0U && uo == ovl03_king_nation_byte) ||
                 (uo < 4U && (colony_flag_byte_get(eng->player_nation, uo) & 0x20U) != 0U)) &&
                chebyshev_dist((int16_t)Unit[idx].x, (int16_t)Unit[idx].y,
                               (int16_t)Unit[ui].x, (int16_t)Unit[ui].y) <= 2) {
              wake = 1;
              break;
            }
          }
        }
        if (!wake) {
          eng->unit_acted[idx] = 1;
          continue;
        }
      }
    }
    eng->selected_unit = idx;
    eng->unit_cursor = (int16_t)((idx + 1) % (int16_t)unit_count);
    active_unit = idx;
    return;
  }
  eng->selected_unit = -1;
  active_unit = -1;
}

/* Advances one full game turn using ALL 16 REAL decompiled 1994 modules:
 *   1. REAL ovl_08::process_ocean_travel()
 *   2. REAL ovl_04::handle_colonial_unrest(player) (market drift, crosses, King taxes!)
 *   3. REAL ovl_03::ovl03_process_colony_turn() for player colonies
 *   4. REAL ovl_06::update_independence_sentiment(player) (Founding Fathers / REF growth / Foreign Intervention)
 *   5. REAL ovl_15::rank_european_nations()
 *   6. REAL ovl_13::run_ai_nation_turn(n) + ovl_14::plan_ai_colony_turn() + ovl_03 + ovl_04 + ovl_06
 *      for ALL AI European nations AND the King (royal_nation) during the War of Independence!
 *      (ZERO custom run_ref_king_turn — the REAL 1994 ovl_13 AI commands the REF!)
 *   7. REAL ovl_11 + ovl_12 Native AI turns (tribal census, grudges, village spawning, brave AI!)
 *   8. REAL ovl_08::rebuild_nation_census() + REAL ovl_03::ovl03_process_endgame_state()! */
static void end_turn_and_tick(NativeEngine *eng) {
  int16_t i, n, tr;
  uint16_t player_before = count_nation_units_total(eng->player_nation);
  uint16_t ref_before = (royal_nation >= 0 && royal_nation < 4)
                        ? count_nation_units_total((uint8_t)royal_nation) : 0;
  uint16_t cols_before = count_owned_colonies(eng->player_nation);
  uint32_t anim_before = ovl_bridge_stats.combat_animations;

  ++turn;
  if ((turn & 1U) == 0U) ++year;

  /* 1-4. Real 1994 ovl_03 full per-nation start-of-turn pipeline for human player!
   *      ovl03_process_active_nation_colonies_and_refits() authentically runs in order:
   *        - unit reveal + convert survival + drydock/Europe ship refit/repair
   *        - ovl_04::handle_colonial_unrest(player) (market drift, crosses, King tax hikes)
   *        - ovl_08::process_ocean_travel() (transatlantic transit + landings)
   *        - ovl_03::ovl03_process_colony_turn() for every player colony (incl. Fort fire!)
   *        - ovl_08::rebuild_nation_census(player)
   *        - ovl_06::update_independence_sentiment(player) (Founding Fathers / REF growth / Foreign Intervention) */
  order_active_nation = (int16_t)eng->player_nation;
  active_nation = eng->player_nation;
  current_nation = &Nation[eng->player_nation];
  select_europe_nation((int16_t)eng->player_nation);
  display_lookup_primary_index = (int16_t)eng->player_nation;
  ++eng->stats.ocean_ticks;
  {
    uint16_t prev_ham[DOS_MAX_COLONIES];
    uint16_t ci;
    for (ci = 0; ci < colony_count && ci < DOS_MAX_COLONIES; ++ci) {
      prev_ham[ci] = Colony[ci].hammers;
    }
    ovl03_process_active_nation_colonies_and_refits();
    for (ci = 0; ci < colony_count && ci < DOS_MAX_COLONIES; ++ci) {
      if (Colony[ci].nation == eng->player_nation &&
          prev_ham[ci] > 0 && Colony[ci].hammers == 0 &&
          (Colony[ci].production_bonus_flags & 0x80U) != 0U) {
        ++eng->stats.buildings_completed;
        Colony[ci].production_bonus_flags &= (uint8_t)~0x80U;
      }
    }
  }

  /* 5. Real ovl_15 European power rankings */
  for (n = 0; n < 4; ++n) rebuild_nation_census(n);
  rank_european_nations();

  /* 6. Real ovl_03 + ovl_04 + ovl_06 + ovl_08 + ovl_13 + ovl_14 AI turns for ALL rival
   *    European nations AND for the King (royal_nation) during War of Independence!
   *    CRITICAL 1994 TURN ORDER: Reset existing AI/King unit moves BEFORE calling
   *    ovl03_process_active_nation_colonies_and_refits(), because ovl_06's
   *    land_royal_expeditionary_force() calls update_unit_field_02() to exhaust the
   *    moves of newly landed REF troops on their landing turn (just like DOS)! */
  for (n = 0; n < 4; ++n) {
    if (n == (int16_t)eng->player_nation) continue;
    if (Player[n].control == 2) continue; /* withdrawn/eliminated European power (War of Succession) */
    if ((game_options_low & 0x01U) != 0U) {
      /* During War of Independence, only the King's nation (royal_nation) acts */
      if (n != royal_nation) continue;
      if ((game_options_low & 0x08U) != 0U) continue;
    }
    order_active_nation = n;
    active_nation = (uint8_t)n;
    current_nation = &Nation[n];
    select_europe_nation(n);
    /* Reset existing AI/King unit moves for this turn BEFORE REF landings */
    for (i = 0; i < (int16_t)unit_count; ++i) {
      if ((int16_t)(Unit[i].owner & 0x0FU) == n) Unit[i].moves_spent = 0;
    }
    rebuild_nation_census(n);
    /* Runs ovl_04 market/tax, ovl_08 ocean travel (returns empty King Man-O-Wars to Europe!),
     * ovl_03 colonies/refits, AND ovl_06 REF landing/Tory uprising ONCE per turn! */
    ovl03_process_active_nation_colonies_and_refits();
    /* REAL ovl_13::run_ai_nation_turn() commands rival empires AND the King's REF! */
    run_ai_nation_turn(n);
  }

  /* 7. Real ovl_11 + ovl_12 Native AI turns for all 8 tribes */
  if (tribe_count > 0) {
    for (n = 0; n < 8; ++n) {
      order_active_nation = (int16_t)(n + 4);
      active_nation = (uint8_t)(n + 4);
      current_native_id = n;
      current_native_nation = &NativeNation[n];
      rebuild_native_census(n);
      for (i = 0; i < (int16_t)unit_count; ++i) {
        if ((int16_t)(Unit[i].owner & 0x0FU) == (n + 4)) Unit[i].moves_spent = 0;
      }
      ovl12_update_native_grudges(n);
    }
    if ((turn & 3U) == 0U) {
      for (tr = 0; tr < (int16_t)tribe_count; ++tr) {
        int16_t sc = 0;
        (void)score_nearby_nations(tr, &sc);
        ovl12_spawn_village_units(tr);
      }
    }
  }

  /* Track real combat battles & casualties caused during AI/King/Native turns! */
  {
    uint16_t player_after = count_nation_units_total(eng->player_nation);
    uint16_t ref_after = (royal_nation >= 0 && royal_nation < 4)
                         ? count_nation_units_total((uint8_t)royal_nation) : 0;
    uint16_t cols_after = count_owned_colonies(eng->player_nation);
    if (ovl_bridge_stats.combat_animations > anim_before) {
      eng->stats.combat_battles += (ovl_bridge_stats.combat_animations - anim_before);
      if (player_after < player_before) {
        eng->stats.player_units_lost += (uint32_t)(player_before - player_after);
      }
      if (ref_after < ref_before) {
        eng->stats.ref_units_killed += (uint32_t)(ref_before - ref_after);
      }
      if (cols_after < cols_before) {
        eng->stats.colonies_captured_by_ref += (uint32_t)(cols_before - cols_after);
      }
    }
  }

  /* Restore human nation context */
  order_active_nation = (int16_t)eng->player_nation;
  active_nation = eng->player_nation;
  current_nation = &Nation[eng->player_nation];
  select_europe_nation((int16_t)eng->player_nation);
  display_lookup_primary_index = (int16_t)eng->player_nation;

  /* 8. Real ovl_08 nation census rebuild + real ovl_03 endgame Victory/Defeat check! */
  rebuild_nation_census((int16_t)eng->player_nation);
  if ((game_options_low & 0x01U) != 0U && royal_nation >= 0 && royal_nation < 4) {
    rebuild_nation_census(royal_nation);
  }
  ovl03_process_endgame_state();
  if ((game_options_low & 0x08U) != 0U && eng->stats.victory_turn == 0U) {
    eng->stats.victory_turn = turn;
  }

  /* Reset human unit movement points for the new turn */
  for (i = 0; i < (int16_t)unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == eng->player_nation) {
      Unit[i].moves_spent = 0;
    }
  }

  eng_zero(eng->unit_acted, sizeof(eng->unit_acted));
  eng->unit_cursor = 0;
  ++eng->stats.turns_completed;
  select_next_unit(eng);
}

/* Ensures the player has a trade route suitable for `u` (land or sea). */
static int16_t ensure_route_for_unit(NativeEngine *eng, int16_t u) {
  uint8_t is_sea = (uint8_t)(is_ship(Unit[u].type) ? 1 : 0);
  int16_t cols[4];
  int n_cols = 0;
  uint16_t i;
  int16_t r;
  int16_t cargo_sugar[2] = { CARGO_SUGAR, CARGO_FURS };

  if (tr_get_route_count() > 0) {
    for (r = 0; r < tr_get_route_count(); ++r) {
      if (tr_get_route_stop_count(r) >= 2) {
        return r;
      }
    }
  }

  for (i = 0; i < colony_count && n_cols < 2; ++i) {
    if (Colony[i].nation == eng->player_nation &&
        is_trade_colony_accessible((int16_t)i, u) != 0) {
      cols[n_cols++] = (int16_t)i;
    }
  }
  if (n_cols == 0) return -1;
  if (n_cols == 1 && is_sea && is_trade_colony_accessible(TR_DEST_EUROPE, u) != 0) {
    cols[n_cols++] = TR_DEST_EUROPE;
  }
  if (n_cols < 2) return -1;

  r = tr_create_route(is_sea ? "Auto Sea Route" : "Auto Land Route", is_sea);
  if (r < 0) return -1;
  tr_add_stop(r, cols[0], 0, 0, cargo_sugar, 2);
  tr_add_stop(r, cols[1], cargo_sugar, 2, 0, 0);
  return r;
}

/* ============================================================================
 * 6. Public Engine Lifecycle & Observation Builder
 * ============================================================================ */
int native_engine_init(NativeEngine *eng, const char *dump_path, uint8_t player_nation) {
  int from_file;
  int16_t ship, col_u, pio_u, wag_u, sol_u;

  eng_zero(eng, sizeof(*eng));
  eng->screen = COL_SCREEN_MAP;
  eng->player_nation = player_nation;
  eng->selected_unit = -1;
  eng->open_colony_idx = -1;
  eng->pending_landfall_u = -1;
  eng->pending_found_u = -1;
  eng->combat_rng = 0x17761492U;

  from_file = tr_init_from_snapshot(dump_path);
  tr_set_active_nation(player_nation);
  tr_set_player_control(player_nation, 0); /* human-controlled nation */
  tr_set_nation_treasury(player_nation, 1200);
  tr_set_nation_tax_rate(player_nation, 5);

  /* Balanced starting New World expedition:
   *  - Caravel + embarked Free Colonist on coastal ocean near New Amsterdam
   *  - Hardy Pioneer on land ready to found colonies / clear / plow / road
   *  - Wagon Train at New Amsterdam for domestic trade routes
   *  - Veteran Soldier garrisoning New Amsterdam (authentic starting military) */
  ship  = tr_spawn_unit(TR_UNIT_CARAVEL,       player_nation, 29, 33);
  col_u = tr_spawn_unit(TR_UNIT_FREE_COLONIST, player_nation, 29, 33);
  pio_u = tr_spawn_unit(TR_UNIT_PIONEER,       player_nation, 32, 31);
  wag_u = tr_spawn_unit(TR_UNIT_WAGON_TRAIN,   player_nation, 30, 32);
  sol_u = tr_spawn_unit(TR_UNIT_SOLDIER,       player_nation, 30, 32);
  Unit[col_u].order = 1; /* sentry aboard ship */
  Unit[pio_u].aux_16 = 60; /* pioneer tools */
  Unit[sol_u].profession = PROF_VETERAN_SOLDIER;
  (void)ship; (void)wag_u;

  /* Seed starting stock at New Amsterdam (colony 1) */
  if (colony_count > 1) {
    tr_set_colony_stock(1, CARGO_SUGAR, 60);
    tr_set_colony_stock(1, CARGO_FURS,  40);
    tr_set_colony_stock(1, CARGO_LUMBER, 40);
    tr_set_colony_stock(1, CARGO_TOOLS,  60);
    tr_set_colony_stock(1, CARGO_MUSKETS, 50);
  }
  /* Ensure score_settlement_tiles is populated for real ovl_13 AI on synthetic map too */
  ovl20_score_settlement_tiles();
  ovl20_build_region_links();

  select_next_unit(eng);
  return from_file;
}

static void spawn_1492_nation_expedition(uint8_t nation, uint8_t y) {
  uint8_t x = (uint8_t)(map_size_x - 3);
  int16_t ship, sol, pio;
  while (x > 40 && check_tile_is_ocean(x, y) == 0) --x;
  Nation[nation].sea_entry_x = x;
  Nation[nation].sea_entry_y = y;
  Nation[nation].gold = 0;
  Nation[nation].tax_rate = 0;
  Nation[nation].recruit[0] = PROF_FREE_COLONIST_ALT;
  Nation[nation].recruit[1] = PROF_MASTER_CARPENTER;
  Nation[nation].recruit[2] = PROF_VETERAN_SOLDIER;

  /* Authentic 1492 Colonization start: Dutch get Merchantman (14), others Caravel (13) */
  ship = create_unit((nation == 3U) ? 14U : 13U, nation, x, y);
  sol  = create_unit(1U, nation, x, y);
  pio  = create_unit(2U, nation, x, y);
  if (sol >= 0) { Unit[sol].profession = PROF_VETERAN_SOLDIER; Unit[sol].order = 1; }
  if (pio >= 0) { Unit[pio].profession = PROF_HARDY_PIONEER; Unit[pio].cargo_hold_5 = 100; Unit[pio].order = 1; }
  if (ship >= 0) { Unit[ship].order = 0; }
}

int native_engine_init_1492(NativeEngine *eng, uint16_t map_seed, uint8_t player_nation) {
  static const uint8_t start_y[4] = { 20, 30, 48, 38 };
  uint8_t n;

  eng_zero(eng, sizeof(*eng));
  eng->screen = COL_SCREEN_MAP;
  eng->player_nation = player_nation;
  eng->selected_unit = -1;
  eng->open_colony_idx = -1;
  eng->pending_landfall_u = -1;
  eng->pending_found_u = -1;
  eng->combat_rng = (map_seed != 0U) ? ((uint32_t)map_seed * 2654435761U) : 0x17761492U;

  tr_init_from_snapshot(NULL);
  ovl16_seed_random(map_seed ? map_seed : 1492U);

  /* Clear synthetic entities and generate a 100% REAL 1492 New World via ovl_20! */
  unit_count = 0;
  colony_count = 0;
  tribe_count = 0;
  turn = 0;
  year = 1492;
  active_nation = player_nation;
  display_lookup_primary_index = (int16_t)player_nation;
  order_active_nation = (int16_t)player_nation;
  for (n = 0; n < 4U; ++n) {
    Player[n].control = (n == player_nation) ? 0U : 1U;
    Player[n].founded_colonies = 0;
  }

  ovl20_generate_world_map(0);
  ovl20_initialize_native_settlements();
  ovl20_score_settlement_tiles();
  ovl20_build_region_links();

  for (n = 0; n < 4U; ++n) {
    spawn_1492_nation_expedition(n, start_y[n]);
  }
  current_nation = &Nation[player_nation];
  for (n = 0; n < 4U; ++n) rebuild_nation_census((int16_t)n);
  select_next_unit(eng);
  return 0;
}

void native_engine_observe(const NativeEngine *eng, ColObservation *out) {
  int16_t u;
  int d;
  uint16_t i;
  struct Colony *saved_colony = current_colony;
  uint16_t saved_colony_id = current_colony_id;
  uint16_t saved_colony_flag_id = current_colony_flag_id;

  eng_zero(out, sizeof(*out));
  out->screen = eng->screen;
  out->turn = turn;
  out->year = year;
  out->active_nation = eng->player_nation;
  out->treasury = tr_get_nation_treasury(eng->player_nation);
  out->colony_count = colony_count;
  out->owned_colonies = count_owned_colonies(eng->player_nation);
  out->unit_count = unit_count;
  out->route_count = (uint16_t)tr_get_route_count();
  out->active_unit = eng->selected_unit;
  out->best_landfall_dir = -1;
  out->dir_to_nearest_colony = -1;
  out->dir_to_high_seas = -1;
  out->dist_to_nearest_colony = 999;
  out->dir_to_nearest_ref = -1;
  out->dist_to_nearest_ref = 999;
  out->dir_attack_ref = -1;
  out->dir_to_threatened_colony = -1;

  /* Strategic telemetry */
  out->global_rebel_pct = calc_global_rebel_pct(eng->player_nation);
  out->independence_declared = (uint8_t)(((game_options_low & 0x01U) != 0U) ? 1 : 0);
  out->independence_won = (uint8_t)(((game_options_low & 0x08U) != 0U) ? 1 : 0);
  out->game_lost = (uint8_t)((ovl03_endgame_active == 0U && !out->independence_won) ? 1 : 0);
  out->ref_units_on_map = count_ref_units_on_map();
  out->ref_reserves_europe = (uint16_t)(ovl03_independence_stat_a +
                                        ovl03_independence_stat_b +
                                        ovl03_independence_stat_c);

  for (i = 0; i < unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == eng->player_nation && is_land_combat(Unit[i].type)) {
      uint8_t t = Unit[i].type;
      uint16_t w = (t == 11U) ? 3U : ((t == 4U || t == 7U || t == 10U || t == 9U) ? 2U : 1U);
      ++out->military_units;
      out->military_power = (uint16_t)(out->military_power + w);
    }
  }
  /* Count FORT-grade COASTAL colonies (Fort +150% / Fortress +200% = bits 1..2).
   * Stockades (+100%) are upgraded via Warehouse -> Fort before declaring Independence! */
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == eng->player_nation &&
        (Colony[i].buildings[0] & 0x06U) != 0U &&
        (Colony[i].production_bonus_flags & 0x40U) != 0U) {
      ++out->fortified_colonies;
    }
  }

  for (d = 0; d < 8; ++d) out->dir_move_score[d] = -1000;
  out->dir_to_nearest_land = -1;

  /* Count free Crosses immigrants waiting on the Europe dock (visible in Europe Advisor) */
  {
    uint8_t eur_coord = (uint8_t)(236U + (eng->player_nation & 3U));
    for (i = 0; i < unit_count; ++i) {
      if ((Unit[i].owner & 0x0FU) == eng->player_nation &&
          !is_ship(Unit[i].type) &&
          Unit[i].x == eur_coord && Unit[i].y == eur_coord &&
          Unit[i].order == 0U) {
        if (out->europe_dock_waiting < 255U) ++out->europe_dock_waiting;
      }
    }
  }

  u = eng->selected_unit;
  if (u < 0 || u >= (int16_t)unit_count) {
    current_colony = saved_colony;
    current_colony_id = saved_colony_id;
    current_colony_flag_id = saved_colony_flag_id;
    return;
  }

  out->artillery_price = (uint16_t)(500U + (uint16_t)Nation[eng->player_nation & 3U].artillery_purchased * 100U);
  out->owned_ships = count_owned_ships(eng->player_nation);
  /* Check if any owned colony genuinely needs Tools (<100 pre-Fort or <40 for Artillery),
   * Tools are NOT boycotted, we can ACTUALLY afford 100 Tools in Europe, and no ship is
   * already inbound with imports or docked in Europe! */
  {
    int need_sup = 0, inbound = 0;
    uint16_t boyc = (eng->player_nation < 4U) ? Nation[eng->player_nation].boycott_bitmap : 0U;
    int32_t tools_cost = 100L * (int32_t)(cargo_price_bytes[eng->player_nation & 3U][CARGO_TOOLS] + 2U);
    if ((boyc & (uint16_t)(1U << CARGO_TOOLS)) == 0U && out->treasury >= tools_cost) {
      for (i = 0; i < colony_count; ++i) {
        if (Colony[i].nation == eng->player_nation) {
          int has_fort = (get_colony_flag_bit((uint8_t)i, BUILDING_FORT) != 0);
          if ((!has_fort && Colony[i].stock[CARGO_TOOLS] < 100) ||
              Colony[i].stock[CARGO_TOOLS] < 40) {
            need_sup = 1;
            break;
          }
        }
      }
    }
    if (need_sup) {
      for (i = 0; i < unit_count; ++i) {
        if ((Unit[i].owner & 0x0FU) == eng->player_nation && is_ship(Unit[i].type) &&
            (ship_has_import_cargo((int16_t)i) ||
             check_bounds_2d(Unit[i].x, Unit[i].y) == 0)) {
          inbound = 1;
          break;
        }
      }
    }
    out->empire_needs_war_supplies = (need_sup && !inbound) ? 1U : 0U;
  }
  out->unit_type = Unit[u].type;
  out->unit_x = Unit[u].x;
  out->unit_y = Unit[u].y;
  out->unit_order = Unit[u].order;
  out->unit_holds_occupied = Unit[u].holds_occupied;
  out->unit_hold_capacity = UnitTypeProps[Unit[u].type].cargo_capacity;
  out->unit_in_europe = (uint8_t)unit_at_route_destination(u, TR_DEST_EUROPE);
  out->unit_is_combat = (uint8_t)is_land_combat(Unit[u].type);
  if (is_ship(Unit[u].type)) {
    int16_t free_slots;
    if (check_bounds_2d(Unit[u].x, Unit[u].y) != 0 && check_tile_is_ocean(Unit[u].x, Unit[u].y) == 0) {
      /* Docked in a coastal colony port: count cargo holds + embarked sentry passengers
       * (order == 1), NOT fortified colony garrison units sharing the port tile! */
      int16_t cap = (int16_t)UnitTypeProps[Unit[u].type].cargo_capacity - (int16_t)Unit[u].holds_occupied;
      int16_t cur = find_unit_at_tile(Unit[u].x, Unit[u].y);
      int guard = 0;
      while (cur >= 0 && cur < (int16_t)unit_count && guard++ < 64) {
        if (cur != u && !is_ship(Unit[cur].type) && Unit[cur].order == 1U) --cap;
        cur = get_unit_next_link(cur);
      }
      free_slots = cap;
    } else {
      free_slots = find_transport_capacity(u, 1, 0);
    }
    out->unit_has_passengers = (uint8_t)ship_has_passengers(u);
    out->unit_has_import_cargo = (uint8_t)ship_has_import_cargo(u);
    out->unit_has_export_cargo = (uint8_t)ship_has_export_cargo(u);
    out->unit_free_slots = (free_slots > 0) ? (uint8_t)free_slots : 0U;
  }

  if (out->unit_in_europe) {
    current_colony = saved_colony;
    current_colony_id = saved_colony_id;
    current_colony_flag_id = saved_colony_flag_id;
    return;
  }

  out->unit_on_water = (uint8_t)(check_tile_is_ocean(Unit[u].x, Unit[u].y) != 0 ? 1 : 0);
  {
    int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
    if (col >= 0) {
      int c;
      uint16_t ui;
      out->unit_in_colony = 1;
      out->colony_pop = Colony[col].population;
      for (ui = 0; ui < unit_count; ++ui) {
        if ((Unit[ui].owner & 0x0FU) == eng->player_nation &&
            Unit[ui].x == Colony[col].x && Unit[ui].y == Colony[col].y &&
            is_land_combat(Unit[ui].type)) {
          ++out->colony_garrison_count;
        }
      }
      if (is_ship(Unit[u].type)) {
        uint16_t boyc = (eng->player_nation < 4U) ? Nation[eng->player_nation].boycott_bitmap : 0U;
        for (c = 1; c <= 12; ++c) {
          int16_t min_amt = (c >= CARGO_SILVER) ? 25 : 35;
          if (is_export_cargo((int16_t)c) && (boyc & (uint16_t)(1U << (uint16_t)c)) == 0U &&
              Colony[col].stock[c] >= min_amt) {
            out->colony_has_cargo = 1;
            break;
          }
        }
      } else {
        for (c = 1; c < 16; ++c) {
          if (Colony[col].stock[c] > 0) { out->colony_has_cargo = 1; break; }
        }
      }
      if (eng->colony_tuned_turn[col & 63] == 0U ||
          (uint16_t)(turn + 1U - eng->colony_tuned_turn[col & 63]) >= 4U) {
        out->colony_needs_manage = 1;
      }
      if (Unit[u].type == TR_UNIT_FREE_COLONIST && Colony[col].stock[CARGO_MUSKETS] >= 50) {
        out->colony_can_arm = 1;
      }
      if ((Unit[u].type == TR_UNIT_SOLDIER || Unit[u].type == 9U) &&
          Colony[col].stock[CARGO_HORSES] >= 50) {
        out->colony_can_arm = 1;
      }
      if (Unit[u].type == TR_UNIT_FREE_COLONIST && Colony[col].population < 9) {
        out->colony_needs_worker = 1;
      }
    }
  }

  /* Nearest owned colony + threatened colony detection (handles both REF & hostile AI!) */
  {
    int16_t best_dist = 999;
    int16_t best_cx = -1, best_cy = -1;
    int16_t best_garrison_score = 9999;
    int16_t best_threat_dist = 999;
    int16_t threat_cx = -1, threat_cy = -1;
    for (i = 0; i < colony_count; ++i) {
      if (Colony[i].nation == eng->player_nation) {
        int16_t dist = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                      (int16_t)Colony[i].x, (int16_t)Colony[i].y);
        int16_t is_coastal = ((Colony[i].production_bonus_flags & 0x40U) != 0U) ? 1 : 0;
        /* Smart naval & garrison target selection:
         *  - Ship carrying Tools/Muskets -> coastal port with LOWEST tools (feeds every fort/armory!)
         *  - Ship empty/loading exports -> coastal port with HIGHEST export stock!
         *  - Ship carrying troops -> least-defended coastal port!
         *  - Combat units -> least-defended coastal port! */
        if (is_ship(Unit[u].type)) {
          if (is_coastal) {
            int16_t sscore;
            if (out->unit_has_import_cargo) {
              /* Route Muskets to lowest-muskets port, Tools to lowest-tools port! */
              int has_musk = 0;
              uint8_t s;
              for (s = 0; s < Unit[u].holds_occupied; ++s) {
                if (get_sorted_pos(u, s) == CARGO_MUSKETS) { has_musk = 1; break; }
              }
              sscore = (int16_t)((has_musk ? Colony[i].stock[CARGO_MUSKETS] : Colony[i].stock[CARGO_TOOLS]) * 2 + dist);
            } else if (out->unit_has_passengers) {
              uint16_t ui, def_cnt = 0;
              for (ui = 0; ui < unit_count; ++ui) {
                if ((Unit[ui].owner & 0x0FU) == eng->player_nation &&
                    Unit[ui].x == Colony[i].x && Unit[ui].y == Colony[i].y &&
                    is_land_combat(Unit[ui].type)) ++def_cnt;
              }
              sscore = (int16_t)(def_cnt * 20 + dist);
            } else {
              int32_t exp_val = (int32_t)Colony[i].stock[CARGO_RUM] * 12 +
                                (int32_t)Colony[i].stock[CARGO_COATS] * 12 +
                                (int32_t)Colony[i].stock[CARGO_CIGARS] * 12 +
                                (int32_t)Colony[i].stock[CARGO_CLOTH] * 12 +
                                (int32_t)Colony[i].stock[CARGO_SILVER] * 18 +
                                (int32_t)Colony[i].stock[CARGO_SUGAR] * 5 +
                                (int32_t)Colony[i].stock[CARGO_FURS] * 5 +
                                (int32_t)Colony[i].stock[CARGO_TOBACCO] * 4 +
                                (int32_t)Colony[i].stock[CARGO_COTTON] * 4;
              sscore = (int16_t)(dist * 10 - (int16_t)(exp_val / 40) + (exp_val == 0 ? 500 : 0));
            }
            if (sscore < best_garrison_score) {
              best_garrison_score = sscore;
              best_dist = dist; best_cx = (int16_t)Colony[i].x; best_cy = (int16_t)Colony[i].y;
            }
          }
        } else if (out->unit_is_combat) {
          uint16_t ui, def_cnt = 0;
          int16_t gscore;
          for (ui = 0; ui < unit_count; ++ui) {
            if ((Unit[ui].owner & 0x0FU) == eng->player_nation &&
                Unit[ui].x == Colony[i].x && Unit[ui].y == Colony[i].y &&
                is_land_combat(Unit[ui].type)) {
              ++def_cnt;
            }
          }
          /* Balance defenders across coastal Fort choke points, strongly preferring completed Forts! */
          int16_t has_fort = (get_colony_flag_bit((uint8_t)i, BUILDING_FORT) != 0) ? 1 : 0;
          gscore = (int16_t)(def_cnt * 12 + dist - (is_coastal ? 20 : 0) - (has_fort ? 24 : 0));
          if (gscore < best_garrison_score) {
            best_garrison_score = gscore;
            best_dist = dist; best_cx = (int16_t)Colony[i].x; best_cy = (int16_t)Colony[i].y;
          }
        } else if (dist < best_dist) {
          best_dist = dist; best_cx = (int16_t)Colony[i].x; best_cy = (int16_t)Colony[i].y;
        }
        /* Check if any REF or hostile AI combat unit is within 4 tiles of this colony,
         * and request reinforcement whenever defenders < enemies_near + 2 (or < 4)! */
        {
          uint16_t ui, col_def = 0, enemies_near = 0;
          for (ui = 0; ui < unit_count; ++ui) {
            if ((Unit[ui].owner & 0x0FU) == eng->player_nation &&
                Unit[ui].x == Colony[i].x && Unit[ui].y == Colony[i].y &&
                is_land_combat(Unit[ui].type)) ++col_def;
          }
          for (ui = 0; ui < unit_count; ++ui) {
            uint8_t uo = (uint8_t)(Unit[ui].owner & 0x0FU);
            int hostile = 0;
            if (uo == eng->player_nation) continue;
            if (check_bounds_2d(Unit[ui].x, Unit[ui].y) == 0) continue;
            if (is_ship(Unit[ui].type)) continue;
            if (out->independence_declared && uo == ovl03_king_nation_byte) hostile = 1;
            else if (uo < 4U && (colony_flag_byte_get(eng->player_nation, uo) & 0x20U) != 0U &&
                     is_land_combat(Unit[ui].type)) hostile = 1;
            if (hostile &&
                chebyshev_dist((int16_t)Colony[i].x, (int16_t)Colony[i].y,
                               (int16_t)Unit[ui].x, (int16_t)Unit[ui].y) <= 4) {
              out->colony_under_threat = 1;
              ++enemies_near;
            }
          }
          if (enemies_near > 0U) {
            uint16_t need_def = (enemies_near + 2U > 4U) ? (uint16_t)(enemies_near + 2U) : 4U;
            if (col_def < need_def && dist < best_threat_dist) {
              best_threat_dist = dist;
              threat_cx = (int16_t)Colony[i].x;
              threat_cy = (int16_t)Colony[i].y;
            }
          }
        }
      }
    }
    out->dist_to_nearest_colony = best_dist;
    if (best_cx >= 0 && best_dist > 0) {
      int bd = bfs_first_dir((int16_t)Unit[u].x, (int16_t)Unit[u].y, best_cx, best_cy,
                             is_ship(Unit[u].type), eng->player_nation);
      out->dir_to_nearest_colony = (int8_t)((bd >= 0) ? bd : dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, best_cx, best_cy));
    }
    if (threat_cx >= 0 && best_threat_dist > 0) {
      int td = bfs_first_dir((int16_t)Unit[u].x, (int16_t)Unit[u].y, threat_cx, threat_cy,
                             is_ship(Unit[u].type), eng->player_nation);
      out->dir_to_threatened_colony = (int8_t)((td >= 0) ? td : dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, threat_cx, threat_cy));
    }
  }

  /* Nearest REF unit or King-held colony heading & adjacent attack target */
  if (out->ref_units_on_map > 0U) {
    int16_t best_rd = 999;
    int16_t rx = -1, ry = -1;
    /* Prioritize liberating any King-held colony, or hunting nearest King combat unit! */
    for (i = 0; i < colony_count; ++i) {
      if (Colony[i].nation == ovl03_king_nation_byte) {
        int16_t rd = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                    (int16_t)Colony[i].x, (int16_t)Colony[i].y);
        if (rd < best_rd) {
          best_rd = rd;
          rx = (int16_t)Colony[i].x;
          ry = (int16_t)Colony[i].y;
        }
      }
    }
    for (i = 0; i < unit_count; ++i) {
      if ((Unit[i].owner & 0x0FU) == ovl03_king_nation_byte &&
          check_bounds_2d(Unit[i].x, Unit[i].y) != 0 &&
          is_land_combat(Unit[i].type)) {
        int16_t rd = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                    (int16_t)Unit[i].x, (int16_t)Unit[i].y);
        if (rd < best_rd) {
          best_rd = rd;
          rx = (int16_t)Unit[i].x;
          ry = (int16_t)Unit[i].y;
        }
      }
    }
    out->dist_to_nearest_ref = best_rd;
    if (rx >= 0 && best_rd > 0) {
      int rdir = dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, rx, ry);
      int bdir = (best_rd > 1) ? bfs_first_dir((int16_t)Unit[u].x, (int16_t)Unit[u].y, rx, ry, 0, eng->player_nation) : rdir;
      out->dir_to_nearest_ref = (int8_t)((bdir >= 0) ? bdir : rdir);
      if (best_rd == 1 && out->unit_is_combat) {
        out->dir_attack_ref = (int8_t)rdir;
      }
    }
  }

  /* Direction toward nearest reachable high-seas tile (terrain == 26) via pure read-only BFS */
  if (is_ship(Unit[u].type)) {
    int hdir = bfs_first_dir((int16_t)Unit[u].x, (int16_t)Unit[u].y, -1, -1, 1, eng->player_nation);
    if (hdir < 0) {
      int16_t target_x = ((int16_t)Unit[u].x < (int16_t)(map_size_x / 2)) ? 1 : (int16_t)(map_size_x - 2);
      hdir = dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, target_x, (int16_t)Unit[u].y);
    }
    out->dir_to_high_seas = (int8_t)hdir;
    out->unit_has_passengers = (uint8_t)ship_has_passengers(u);
  }

  /* Colony founding / pioneering capabilities on current tile */
  out->current_site_score = score_colony_site(eng->player_nation, (int16_t)Unit[u].x, (int16_t)Unit[u].y);
  if (is_colonist_founder(Unit[u].type) && out->current_site_score >= 0) {
    out->unit_can_found = 1;
  }
  if (is_pioneer(Unit[u].type) && !out->unit_on_water && !out->unit_in_colony) {
    uint8_t flags = *pioneer_flags_at((int16_t)Unit[u].x, (int16_t)Unit[u].y);
    int16_t cur_t = get_terrain_type_ex(Unit[u].x, Unit[u].y);
    if ((flags & 0x08U) == 0U) out->unit_can_road = 1;
    /* Plow open fields/grasslands/savannah/prairie for +food/+crops; never clear-cut
     * forests (terrain 8..23) near colonies so Lumber/Fur production never drops to 0! */
    if ((flags & 0x04U) == 0U && (cur_t < 8 || cur_t >= 24)) out->unit_can_plow = 1;
  }

  /* Score all 8 adjacent move directions */
  {
    int16_t best_lf_score = -100;
    int16_t min_lf_accept = (out->owned_colonies == 0U && turn < 14U) ? 25 : 0;
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)((int16_t)Unit[u].x + x_offsets[d]);
      int16_t ny = (int16_t)((int16_t)Unit[u].y + y_offsets[d]);
      int nx_ocean;
      int16_t foreign_col, native_vil, tile_u_owner;

      if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) == 0) continue;
      nx_ocean = (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0);
      foreign_col = get_indian_nation_at_tile((uint8_t)nx, (uint8_t)ny);
      native_vil = get_european_at_tile((uint8_t)nx, (uint8_t)ny);
      tile_u_owner = get_colony_owner_at_tile((uint8_t)nx, (uint8_t)ny);

      /* Allow combat units to attack REF enemies & REF-held colonies (or hostile AI at war)! */
      if (out->unit_is_combat && !nx_ocean &&
          ((out->independence_declared &&
            (tile_u_owner == (int16_t)ovl03_king_nation_byte ||
             foreign_col == (int16_t)ovl03_king_nation_byte)) ||
           (tile_u_owner >= 0 && tile_u_owner != (int16_t)eng->player_nation &&
            (colony_flag_byte_get(eng->player_nation, (uint8_t)tile_u_owner) & 0x20U) != 0U))) {
        out->dir_move_score[d] = 50;
        if (out->dir_attack_ref < 0) out->dir_attack_ref = (int8_t)d;
        continue;
      }

      if (foreign_col >= 0 && foreign_col != (int16_t)eng->player_nation) continue;
      if (native_vil >= 0) continue;
      if (tile_u_owner >= 0 && tile_u_owner != (int16_t)eng->player_nation) continue;

      if (is_ship(Unit[u].type)) {
        if (nx_ocean || (foreign_col == (int16_t)eng->player_nation)) {
          out->dir_move_score[d] = (foreign_col == (int16_t)eng->player_nation) ? 25 : 10;
        } else if (out->unit_on_water && out->unit_has_passengers) {
          int16_t lf = score_colony_site(eng->player_nation, nx, ny);
          if (lf >= min_lf_accept && lf > best_lf_score) {
            best_lf_score = lf;
            out->best_landfall_dir = (int8_t)d;
          }
          out->dir_move_score[d] = 5;
        }
      } else {
        if (!nx_ocean) {
          int16_t s = score_colony_site(eng->player_nation, nx, ny);
          out->dir_move_score[d] = (s > 0) ? s : 5;
        }
      }
    }
  }
  current_colony = saved_colony;
  current_colony_id = saved_colony_id;
  current_colony_flag_id = saved_colony_flag_id;
}

/* ============================================================================
 * 7. UI-Legal Input Dispatcher (drives REAL seg001/002 + ovl_03/04/08/18!)
 * ============================================================================ */
int native_engine_apply_input(NativeEngine *eng, const ColInputEvent *ev) {
  int16_t u = eng->selected_unit;
  ++eng->stats.total_steps;

  /* Safety gate: NEVER allow Escape on COL_SCREEN_MAP (triggers Exit to DOS!) */
  if (eng->screen == COL_SCREEN_MAP && ev->kind == COL_INPUT_ESCAPE) {
    fprintf(stderr, "SAFETY VIOLATION: COL_INPUT_ESCAPE sent on COL_SCREEN_MAP!\n");
    return -1;
  }

  /* ---- Modal: Colony Naming Dialog (ONLY Enter allowed!) ---- */
  if (eng->screen == COL_SCREEN_COLONY_NAME) {
    if (ev->kind != COL_INPUT_ENTER) {
      fprintf(stderr, "SAFETY VIOLATION: non-Enter sent during COL_SCREEN_COLONY_NAME!\n");
      return -2;
    }
    if (eng->pending_found_u >= 0 && eng->pending_found_u < (int16_t)unit_count) {
      uint16_t before = colony_count;
      found_colony(eng->pending_found_u); /* REAL ovl_08.c -> ovl_03.c::ovl03_found_colony()! */
      if (colony_count > before) {
        ++eng->stats.colonies_founded;
        eng->open_colony_idx = (int16_t)(colony_count - 1U);
        eng->screen = COL_SCREEN_COLONY_VIEW;
      } else {
        eng->screen = COL_SCREEN_MAP;
      }
    } else {
      eng->screen = COL_SCREEN_MAP;
    }
    eng->pending_found_u = -1;
    select_next_unit(eng);
    return 0;
  }

  /* ---- Modal: Landfall Prompt (Down -> Enter disembarks passengers!) ---- */
  if (eng->screen == COL_SCREEN_LANDFALL_PROMPT) {
    if (ev->kind == COL_INPUT_DOWN) {
      eng->landfall_cursor = 1;
      return 0;
    }
    if (ev->kind == COL_INPUT_ENTER) {
      if (eng->landfall_cursor == 1 && eng->pending_landfall_u >= 0 &&
          eng->pending_landfall_u < (int16_t)unit_count) {
        int16_t cur = find_unit_chain_tail_a(eng->pending_landfall_u);
        while (cur >= 0) {
          int16_t nxt = get_unit_next_link(cur);
          if (cur != eng->pending_landfall_u && !is_ship(Unit[cur].type)) {
            Unit[cur].order = 0;
            move_unit_to_tile(cur, eng->pending_landfall_x, eng->pending_landfall_y);
          }
          cur = nxt;
        }
        eng->unit_acted[eng->pending_landfall_u] = 1;
        ++eng->stats.landfalls_completed;
      }
      eng->screen = COL_SCREEN_MAP;
      eng->pending_landfall_u = -1;
      eng->landfall_cursor = 0;
      select_next_unit(eng);
      return 0;
    }
    eng->screen = COL_SCREEN_MAP;
    eng->pending_landfall_u = -1;
    eng->landfall_cursor = 0;
    return 0;
  }

  /* ---- Modal: Colony View (w=optimize workers, q=choose build, Esc=close) ---- */
  if (eng->screen == COL_SCREEN_COLONY_VIEW) {
    int16_t col = eng->open_colony_idx;
    if (col >= 0 && col < (int16_t)colony_count && Colony[col].nation == eng->player_nation) {
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'w') {
        colony_optimize_workers(col);
        colony_choose_next_build(col);
        eng->colony_tuned_turn[col & 63] = (uint16_t)(turn + 1U);
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'q') {
        colony_choose_next_build(col);
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'y' &&
          (game_options_low & 0x01U) == 0U) {
        /* Authentic 1994 Colonization Colony View "Buy" (rush-buy remaining hammers/tools):
         * 4g/hammer (x2 if 0 hammers invested) + Europe buy price per missing Tool! */
        uint8_t bld = Colony[col].building_in_production;
        if (bld == BUILDING_DOCKS || bld == BUILDING_LUMBER_MILL || bld == BUILDING_STOCKADE ||
            bld == BUILDING_WAREHOUSE || bld == BUILDING_FORT || bld == BUILDING_ARMORY ||
            bld == BUILDING_PRINTING_PRESS || bld == BUILDING_NEWSPAPER) {
          int16_t tools_req = 0;
          int16_t ham_req = get_unit_cost_and_moves(bld, &tools_req);
          if (ham_req > 0 &&
              ((int16_t)Colony[col].hammers < ham_req || Colony[col].stock[CARGO_TOOLS] < tools_req)) {
            int32_t ham_rem = (ham_req > (int16_t)Colony[col].hammers)
                              ? (int32_t)(ham_req - (int16_t)Colony[col].hammers) : 0L;
            int32_t tools_rem = (tools_req > Colony[col].stock[CARGO_TOOLS])
                                ? (int32_t)(tools_req - Colony[col].stock[CARGO_TOOLS]) : 0L;
            int32_t mult = (Colony[col].hammers == 0U) ? 8L : 4L;
            int32_t tool_unit_cost = (int32_t)(cargo_price_bytes[eng->player_nation & 3U][CARGO_TOOLS] + 2U);
            int32_t cost = ham_rem * mult + tools_rem * tool_unit_cost;
            int32_t gold = tr_get_nation_treasury(eng->player_nation);
            /* Rush-buy Fort/Stockade (and Docks if treeless/stalled at 0 lumber!) immediately;
             * for other buildings keep a 2000g reserve so we NEVER drain Europe Artillery gold! */
            int32_t reserve = (bld == BUILDING_FORT || bld == BUILDING_STOCKADE) ? 0L :
                              ((bld == BUILDING_DOCKS && Colony[col].stock[CARGO_LUMBER] == 0) ? 200L : 2000L);
            if (cost > 0 && gold >= cost + reserve) {
              tr_set_nation_treasury(eng->player_nation, gold - cost);
              Colony[col].hammers = (uint16_t)ham_req;
              if (tools_rem > 0 && Colony[col].stock[CARGO_TOOLS] < tools_req) {
                Colony[col].stock[CARGO_TOOLS] = tools_req;
              }
            }
          }
        }
        return 0;
      }
    }
    if (ev->kind == COL_INPUT_ESCAPE || ev->kind == COL_INPUT_ENTER) {
      eng->screen = COL_SCREEN_MAP;
      eng->open_colony_idx = -1;
      select_next_unit(eng);
    }
    return 0;
  }

  /* ---- Modal: Generic Dialog ---- */
  if (eng->screen == COL_SCREEN_DIALOG) {
    eng->screen = COL_SCREEN_MAP;
    return 0;
  }

  /* ---- Europe Harbor Screen (REAL ovl_04.c buy/sell/recruit + ovl_08 sail) ---- */
  if (eng->screen == COL_SCREEN_EUROPE) {
    if (u >= 0 && u < (int16_t)unit_count) {
      select_europe_nation((int16_t)eng->player_nation);
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'u') {
        if (unload_best_cargo(u, 1) == 0) ++eng->stats.cargo_unloads;
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'l') {
        /* Buy Muskets if preparing for Independence, else Tools! */
        int16_t want_cargo = (calc_global_rebel_pct(eng->player_nation) >= 25U)
                             ? CARGO_MUSKETS : CARGO_TOOLS;
        if (europe_routine_1fa2(u, want_cargo, 1, 0) == 0) {
          ++eng->stats.cargo_loads;
        }
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'k') {
        /* Purchase Artillery (500g+) or Veteran Soldier (2000g) in Europe harbor! */
        int16_t bought = -1;
        if (tr_get_nation_treasury(eng->player_nation) >= 2200) {
          bought = ovl04_shim_recruit_specialist(eng->player_nation, PROF_VETERAN_SOLDIER);
        }
        if (bought < 0) {
          bought = ovl04_shim_purchase_unit(eng->player_nation, 0); /* Artillery */
        }
        if (bought >= 0) {
          /* Embark newly purchased unit onto ship in Europe dock */
          Unit[bought].order = 1;
          ++eng->stats.europe_purchases;
        }
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'e') {
        depart_from_europe(u); /* REAL ovl_08.c::depart_from_europe()! */
        eng->unit_acted[u] = 1;
        eng->screen = COL_SCREEN_MAP;
        select_next_unit(eng);
        return 0;
      }
    }
    if (ev->kind == COL_INPUT_ESCAPE) {
      eng->screen = COL_SCREEN_MAP;
    }
    return 0;
  }

  /* ---- Main Map Screen ---- */
  if (ev->kind == COL_INPUT_SPACE || u < 0 || u >= (int16_t)unit_count) {
    if (u >= 0 && u < (int16_t)unit_count) {
      eng->unit_acted[u] = 1;
      select_next_unit(eng);
      if (eng->selected_unit < 0) {
        end_turn_and_tick(eng);
      }
    } else {
      end_turn_and_tick(eng);
    }
    return 0;
  }

  /* Movement / Attack input (directions 0..7) */
  if (ev->kind == COL_INPUT_MOVE_DIR && ev->dir >= 0 && ev->dir < 8) {
    int16_t nx = (int16_t)((int16_t)Unit[u].x + x_offsets[ev->dir]);
    int16_t ny = (int16_t)((int16_t)Unit[u].y + y_offsets[ev->dir]);
    if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) != 0) {
      int nx_ocean = (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0);
      int16_t col_at = find_owned_colony_at(eng->player_nation, (uint8_t)nx, (uint8_t)ny);

      /* Combat attack if moving a combat unit onto an enemy REF unit, REF-held colony,
       * or hostile unit at war! */
      {
        int16_t enemy_owner = get_colony_owner_at_tile((uint8_t)nx, (uint8_t)ny);
        int is_hostile_enemy = (enemy_owner >= 0 && enemy_owner != (int16_t)eng->player_nation &&
          (((game_options_low & 0x01U) != 0U && enemy_owner == (int16_t)ovl03_king_nation_byte) ||
           (colony_flag_byte_get(eng->player_nation, (uint8_t)enemy_owner) & 0x20U) != 0U));
        if (!is_ship(Unit[u].type) && !nx_ocean && is_land_combat(Unit[u].type) &&
            (is_hostile_enemy ||
             ((game_options_low & 0x01U) != 0U &&
              find_owned_colony_at(ovl03_king_nation_byte, (uint8_t)nx, (uint8_t)ny) >= 0))) {
          resolve_combat_real(eng, u, (uint8_t)nx, (uint8_t)ny);
          if (u < (int16_t)unit_count) {
            Unit[u].moves_spent = (uint8_t)get_unit_combat_strength(u);
            eng->unit_acted[u] = 1;
          }
        } else if (is_ship(Unit[u].type)) {
        if (!nx_ocean && col_at < 0 &&
            check_tile_is_ocean(Unit[u].x, Unit[u].y) != 0 && ship_has_passengers(u)) {
          /* Triggers real 2-step "Make Landfall?" dialog (only from ocean tiles)! */
          eng->screen = COL_SCREEN_LANDFALL_PROMPT;
          eng->pending_landfall_u = u;
          eng->pending_landfall_x = (uint8_t)nx;
          eng->pending_landfall_y = (uint8_t)ny;
          eng->landfall_cursor = 0;
          return 0;
        }
        if (nx_ocean || col_at >= 0) {
          uint8_t prev_mv = Unit[u].moves_spent;
          execute_unit_movement(u, nx, ny); /* REAL ovl_07 movement + fog reveal! */
          if (u < (int16_t)unit_count && Unit[u].moves_spent == prev_mv) {
            Unit[u].moves_spent = (uint8_t)(Unit[u].moves_spent + 3U);
          }
          ++eng->stats.moves_executed;
          /* Entering an owned port automatically wakes embarked military/colonists! */
          if (col_at >= 0 && u < (int16_t)unit_count) {
            int16_t cur = find_unit_chain_tail_a(u);
            while (cur >= 0) {
              if (cur != u && !is_ship(Unit[cur].type)) {
                Unit[cur].order = 0;
              }
              cur = get_unit_next_link(cur);
            }
          }
          /* Sailing onto high seas (terrain == 26) departs for Europe when carrying export cargo,
           * enough gold to buy Artillery, OR enough gold to afford 100 Tools! */
          {
            int32_t art_cost = 500 + (int32_t)Nation[eng->player_nation & 3U].artillery_purchased * 100;
            int32_t tools_cost = 100L * (int32_t)(cargo_price_bytes[eng->player_nation & 3U][CARGO_TOOLS] + 2U);
            int32_t gold = tr_get_nation_treasury(eng->player_nation);
            uint8_t eur_coord = (uint8_t)(236U + (eng->player_nation & 3U));
            int dock_waiting = 0;
            uint16_t di;
            for (di = 0; di < unit_count; ++di) {
              if ((Unit[di].owner & 0x0FU) == eng->player_nation &&
                  !is_ship(Unit[di].type) &&
                  Unit[di].x == eur_coord && Unit[di].y == eur_coord &&
                  Unit[di].order == 0U) {
                dock_waiting = 1;
                break;
              }
            }
            if (u < (int16_t)unit_count && get_terrain_type_ex((uint8_t)nx, (uint8_t)ny) == 26 &&
                count_owned_colonies(eng->player_nation) > 0 &&
                !ship_has_import_cargo(u) &&
                (Unit[u].holds_occupied > 0 || gold >= art_cost || gold >= tools_cost || dock_waiting)) {
              active_unit = u;
              depart_for_europe(); /* REAL ovl_08::depart_for_europe()! */
              eng->unit_acted[u] = 1;
              ++eng->stats.europe_departures;
            }
          }
        } else {
          eng->unit_acted[u] = 1;
        }
      } else if (!nx_ocean) {
        uint8_t prev_mv = Unit[u].moves_spent;
        execute_unit_movement(u, nx, ny); /* REAL ovl_07 terrain move costs (road=1, mtn=9)! */
        if (u < (int16_t)unit_count && Unit[u].moves_spent == prev_mv) {
          Unit[u].moves_spent = (uint8_t)(Unit[u].moves_spent + 3U);
        }
        ++eng->stats.moves_executed;
      } else {
        eng->unit_acted[u] = 1;
      }
      }
    } else {
      eng->unit_acted[u] = 1;
    }
    if (u < (int16_t)unit_count &&
        Unit[u].moves_spent >= (uint8_t)get_unit_combat_strength(u)) {
      eng->unit_acted[u] = 1;
    }
    /* Keep multi-move unit selected if it still has authentic movement points left! */
    if (u < (int16_t)unit_count && !eng->unit_acted[u] &&
        check_bounds_2d(Unit[u].x, Unit[u].y) != 0) {
      eng->selected_unit = u;
      active_unit = u;
    } else {
      select_next_unit(eng);
      if (eng->selected_unit < 0) end_turn_and_tick(eng);
    }
    return 0;
  }

  /* Character commands */
  if (ev->kind == COL_INPUT_KEY_CHAR) {
    switch (ev->key_char) {
      case 'b': /* Build colony -> opens Colony Naming modal (requires Enter next!) */
        if (is_colonist_founder(Unit[u].type) &&
            score_colony_site(eng->player_nation, (int16_t)Unit[u].x, (int16_t)Unit[u].y) >= 0) {
          eng->screen = COL_SCREEN_COLONY_NAME;
          eng->pending_found_u = u;
          return 0;
        }
        break;

      case 'c': /* Open Colony View for colony at unit's tile */
        {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0) {
            eng->open_colony_idx = col;
            eng->screen = COL_SCREEN_COLONY_VIEW;
            return 0;
          }
        }
        break;

      case 'a': /* Arm Free Colonist with Muskets/Horses, or mount Soldier/Continental with Horses! */
        {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0 && Unit[u].type == TR_UNIT_FREE_COLONIST &&
              Colony[col].stock[CARGO_MUSKETS] >= 50) {
            Colony[col].stock[CARGO_MUSKETS] = (int16_t)(Colony[col].stock[CARGO_MUSKETS] - 50);
            if (Colony[col].stock[CARGO_HORSES] >= 50) {
              Colony[col].stock[CARGO_HORSES] = (int16_t)(Colony[col].stock[CARGO_HORSES] - 50);
              Unit[u].type = 4U; /* Dragoon! */
            } else {
              Unit[u].type = TR_UNIT_SOLDIER; /* Soldier! */
            }
            ++eng->stats.units_armed;
          } else if (col >= 0 && (Unit[u].type == TR_UNIT_SOLDIER || Unit[u].type == 9U) &&
                     Colony[col].stock[CARGO_HORSES] >= 50) {
            Colony[col].stock[CARGO_HORSES] = (int16_t)(Colony[col].stock[CARGO_HORSES] - 50);
            Unit[u].type = (Unit[u].type == 9U) ? 7U : 4U; /* Continental Cavalry or Dragoon! */
            ++eng->stats.units_armed;
          }
        }
        break;

      case 'j': /* Join colony workforce (adds Free Colonist to colony population!) */
        {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0 && Unit[u].type == TR_UNIT_FREE_COLONIST && Colony[col].population < 12) {
            int p = (int)Colony[col].population;
            Colony[col].occupation[p] = ASSIGN_STATESMANSHIP;
            Colony[col].profession[p] = (Unit[u].profession > 0) ? Unit[u].profession : PROF_FREE_COLONIST;
            ++Colony[col].population;
            delete_unit_from_array(u);
            colony_optimize_workers(col);
            colony_choose_next_build(col);
            select_next_unit(eng);
            if (eng->selected_unit < 0) end_turn_and_tick(eng);
            return 0;
          }
        }
        break;

      case 'f': /* Fortify unit (order = 6 -> real +50% defense in seg001!) */
        if (is_land_combat(Unit[u].type)) {
          Unit[u].order = 6U;
        }
        break;

      case 'i': /* Declare Independence! (Legal ONLY when global Rebel Sentiment >= 50%!) */
        if ((game_options_low & 0x01U) == 0U &&
            calc_global_rebel_pct(eng->player_nation) >= 50U) {
          declare_independence_real(eng);
          return 0;
        }
        break;

      case 'p': /* Pioneer clear forest / plow field (REAL ovl_08.c!) */
        if (is_pioneer(Unit[u].type) && check_tile_is_ocean(Unit[u].x, Unit[u].y) == 0) {
          finish_clearcut_or_plow(u);
          ++eng->stats.tiles_plowed;
        }
        break;

      case 'r': /* Pioneer build road (REAL ovl_08.c!) */
        if (is_pioneer(Unit[u].type) && check_tile_is_ocean(Unit[u].x, Unit[u].y) == 0) {
          finish_road_construction(u);
          ++eng->stats.roads_built;
        }
        break;

      case 'l': /* Load best colony export cargo (REAL ovl_08.c!) or buy Muskets/Tools/Horses in Europe (REAL ovl_04.c!) */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0 && is_ship(Unit[u].type)) {
          select_europe_nation((int16_t)eng->player_nation);
          if (find_transport_capacity(u, 1, 0) > 0 && !ship_has_import_cargo(u)) {
            uint16_t ci;
            uint16_t boyc = (eng->player_nation < 4U) ? Nation[eng->player_nation].boycott_bitmap : 0U;
            int need_fort_tools = 0, need_art_tools = 0, need_muskets = 0, need_horses = 0;
            int16_t want_cargo = -1;
            for (ci = 0; ci < colony_count; ++ci) {
              if (Colony[ci].nation == eng->player_nation) {
                int has_fort = (get_colony_flag_bit((uint8_t)ci, BUILDING_FORT) != 0);
                if (!has_fort && Colony[ci].stock[CARGO_TOOLS] < 100) need_fort_tools = 1;
                if (Colony[ci].stock[CARGO_TOOLS] < 40) need_art_tools = 1;
                if (Colony[ci].stock[CARGO_MUSKETS] < 150) need_muskets = 1;
                if (Colony[ci].stock[CARGO_MUSKETS] >= 50 && Colony[ci].stock[CARGO_HORSES] < 50) need_horses = 1;
              }
            }
            /* Prioritize non-boycotted Fort Tools -> Artillery Tools -> Muskets -> Horses! */
            if ((need_fort_tools || need_art_tools) && (boyc & (uint16_t)(1U << CARGO_TOOLS)) == 0U) {
              want_cargo = CARGO_TOOLS;
            } else if (need_muskets && (boyc & (uint16_t)(1U << CARGO_MUSKETS)) == 0U) {
              want_cargo = CARGO_MUSKETS;
            } else if (need_horses && (boyc & (uint16_t)(1U << CARGO_HORSES)) == 0U) {
              want_cargo = CARGO_HORSES;
            } else if ((boyc & (uint16_t)(1U << CARGO_TOOLS)) == 0U) {
              want_cargo = CARGO_TOOLS;
            }
            if (want_cargo >= 0 && europe_routine_1fa2(u, want_cargo, 1, 0) == 0) {
              ++eng->stats.cargo_loads;
              return 0; /* Keep ship in Europe to depart */
            }
          }
          depart_from_europe(u);
          ++eng->stats.europe_departures;
        } else {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0 && UnitTypeProps[Unit[u].type].cargo_capacity > 0) {
            select_colony((uint8_t)col);
            if (is_ship(Unit[u].type)) {
              if (load_best_export_cargo(u, eng->player_nation) == 0) ++eng->stats.cargo_loads;
            } else {
              if (load_best_colony_cargo(u) == 0) ++eng->stats.cargo_loads;
            }
          }
        }
        break;

      case 'u': /* Unload best cargo at colony or Europe (REAL ovl_08.c + ovl_04.c!) */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0) {
          select_europe_nation((int16_t)eng->player_nation);
          if (unload_best_cargo(u, 1) == 0) {
            ++eng->stats.cargo_unloads;
            return 0; /* Stay in Europe harbor to sell remaining holds & purchase troops/Tools! */
          }
        } else {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0) {
            select_colony((uint8_t)col);
            if (unload_best_cargo(u, 0) == 0) ++eng->stats.cargo_unloads;
          }
        }
        break;

      case 'k': /* Buy Merchantman (if <2 ships), Artillery (500g+), or Veteran Soldier (2000g) in Europe */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0 && is_ship(Unit[u].type)) {
          int16_t bought = -1;
          select_europe_nation((int16_t)eng->player_nation);
          /* Expand fleet to a 2nd ship (Merchantman at 2000g+, or 2nd Caravel at 1050g+ once
           * we've bought 2+ Artillery!) to double transatlantic gold & war-supply shipping! */
          if (count_owned_ships(eng->player_nation) < 2U &&
              Nation[eng->player_nation & 3U].artillery_purchased >= 2U &&
              tr_get_nation_treasury(eng->player_nation) >= 1050) {
            int16_t ship_kind = (tr_get_nation_treasury(eng->player_nation) >= 2050) ? 2 : 1;
            int16_t new_ship = ovl04_shim_purchase_unit(eng->player_nation, ship_kind);
            if (new_ship >= 0) {
              ++eng->stats.europe_purchases;
              return 0;
            }
          }
          if (find_transport_capacity(u, 1, 0) > 0) {
            /* Prefer Artillery (500g..1800g) as the strongest fort defender & REF killer! */
            bought = ovl04_shim_purchase_unit(eng->player_nation, 0); /* Artillery */
            if (bought < 0 && tr_get_nation_treasury(eng->player_nation) >= 2000) {
              bought = ovl04_shim_recruit_specialist(eng->player_nation, PROF_VETERAN_SOLDIER);
            }
            if (bought >= 0) {
              move_unit_to_tile(bought, Unit[u].x, Unit[u].y);
              Unit[bought].order = 1;
              ++eng->stats.europe_purchases;
              return 0; /* Keep ship selected in Europe to buy another troop or depart */
            }
          }
          /* Could not afford another unit or ship full: sail back to the New World! */
          depart_from_europe(u);
          ++eng->stats.europe_departures;
        }
        break;

      case 't': /* Assign & step automated trade route (REAL ovl_18.c + ovl_08.c!) */
        if (UnitTypeProps[Unit[u].type].cargo_capacity > 0) {
          if (Unit[u].order != 2) {
            int16_t r = ensure_route_for_unit(eng, u);
            if (r >= 0) {
              tr_assign_unit_route(u, r, 0);
            }
          }
          if (Unit[u].order == 2) {
            active_unit = u;
            advance_trade_route(u, 1);
            ++eng->stats.route_steps;
          }
        }
        break;

      case 'e': /* Sail from Europe harbor (boards waiting dock immigrants up to capacity!), OR buy replacement ship! */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0 && is_ship(Unit[u].type)) {
          /* Embark any waiting Crosses immigrants on the Europe dock onto free ship slots */
          int16_t free_slots = find_transport_capacity(u, 1, 0);
          int16_t cur = find_unit_chain_tail_a(u);
          while (cur >= 0 && free_slots > 0) {
            if (cur != u && !is_ship(Unit[cur].type) && Unit[cur].order == 0U) {
              Unit[cur].order = 1U;
              --free_slots;
            }
            cur = get_unit_next_link(cur);
          }
          depart_from_europe(u);
          ++eng->stats.europe_departures;
        } else if ((game_options_low & 0x01U) == 0U && count_owned_ships(eng->player_nation) == 0U &&
                   tr_get_nation_treasury(eng->player_nation) >= 1000) {
          int16_t new_ship = (tr_get_nation_treasury(eng->player_nation) >= 2000)
                             ? ovl04_shim_purchase_unit(eng->player_nation, 2) /* Merchantman */
                             : ovl04_shim_purchase_unit(eng->player_nation, 1); /* Caravel */
          if (new_ship >= 0) {
            ++eng->stats.europe_purchases;
          }
        }
        break;

      default:
        break;
    }

    if (u < (int16_t)unit_count) eng->unit_acted[u] = 1;
    select_next_unit(eng);
    if (eng->selected_unit < 0) end_turn_and_tick(eng);
    return 0;
  }

  if (ev->kind == COL_INPUT_CLICK) {
    eng->unit_acted[u] = 1;
    select_next_unit(eng);
    if (eng->selected_unit < 0) end_turn_and_tick(eng);
  }
  return 0;
}

/* ============================================================================
 * 8. Strict Game-State Invariant Checker & FNV-1a State Checksum
 * ============================================================================ */
int native_engine_check_invariants(NativeEngine *eng) {
  uint16_t i;
  int16_t c, r;

  ++eng->stats.invariant_checks;

  if (unit_count > DOS_MAX_UNITS) {
    fprintf(stderr, "INVARIANT FAIL: unit_count=%u > %u\n", (unsigned)unit_count, (unsigned)DOS_MAX_UNITS);
    ++eng->stats.invariant_failures;
    return 1;
  }
  if (colony_count > DOS_MAX_COLONIES) {
    fprintf(stderr, "INVARIANT FAIL: colony_count=%u > %u\n", (unsigned)colony_count, (unsigned)DOS_MAX_COLONIES);
    ++eng->stats.invariant_failures;
    return 2;
  }
  if (tr_get_route_count() < 0 || tr_get_route_count() > TR_MAX_ROUTES) {
    fprintf(stderr, "INVARIANT FAIL: trade_route_count=%d OOB\n", (int)tr_get_route_count());
    ++eng->stats.invariant_failures;
    return 3;
  }

  for (i = 0; i < unit_count; ++i) {
    int16_t nxt = Unit[i].next_unit_idx;
    int16_t prv = Unit[i].prev_unit_idx;
    int off_map = (Unit[i].x == Unit[i].y && (int8_t)Unit[i].x < 0);
    uint8_t cap = (Unit[i].type < 24U) ? UnitTypeProps[Unit[i].type].cargo_capacity : 0U;
    int16_t slot;

    if (!off_map && (Unit[i].x >= map_size_x || Unit[i].y >= map_size_y)) {
      fprintf(stderr, "INVARIANT FAIL: Unit[%u] coords (%u,%u) out of map bounds!\n",
              (unsigned)i, (unsigned)Unit[i].x, (unsigned)Unit[i].y);
      ++eng->stats.invariant_failures;
      return 4;
    }
    if (Unit[i].holds_occupied > cap) {
      fprintf(stderr, "INVARIANT FAIL: Unit[%u] holds_occupied=%u > capacity=%u!\n",
              (unsigned)i, (unsigned)Unit[i].holds_occupied, (unsigned)cap);
      ++eng->stats.invariant_failures;
      return 5;
    }
    for (slot = 0; slot < (int16_t)Unit[i].holds_occupied; ++slot) {
      uint16_t amt = get_nibble(i, (uint8_t)slot);
      if (amt > 100U) {
        fprintf(stderr, "INVARIANT FAIL: Unit[%u] hold %d amount=%u > 100!\n",
                (unsigned)i, (int)slot, (unsigned)amt);
        ++eng->stats.invariant_failures;
        return 6;
      }
    }
    if (nxt >= 0) {
      if (nxt >= (int16_t)unit_count || Unit[nxt].prev_unit_idx != (int16_t)i) {
        fprintf(stderr, "INVARIANT FAIL: Unit[%u].next=%d asymmetric!\n", (unsigned)i, (int)nxt);
        ++eng->stats.invariant_failures;
        return 7;
      }
      if (Unit[nxt].x != Unit[i].x || Unit[nxt].y != Unit[i].y) {
        fprintf(stderr, "INVARIANT FAIL: stacked Unit[%u] (%u,%u) != Unit[%d] (%u,%u)!\n",
                (unsigned)i, (unsigned)Unit[i].x, (unsigned)Unit[i].y,
                (int)nxt, (unsigned)Unit[nxt].x, (unsigned)Unit[nxt].y);
        ++eng->stats.invariant_failures;
        return 8;
      }
    }
    if (prv >= 0) {
      if (prv >= (int16_t)unit_count || Unit[prv].next_unit_idx != (int16_t)i) {
        fprintf(stderr, "INVARIANT FAIL: Unit[%u].prev=%d asymmetric!\n", (unsigned)i, (int)prv);
        ++eng->stats.invariant_failures;
        return 9;
      }
    }
  }

  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].x >= map_size_x || Colony[i].y >= map_size_y ||
        check_tile_is_ocean(Colony[i].x, Colony[i].y) != 0) {
      fprintf(stderr, "INVARIANT FAIL: Colony[%u] at (%u,%u) invalid/ocean!\n",
              (unsigned)i, (unsigned)Colony[i].x, (unsigned)Colony[i].y);
      ++eng->stats.invariant_failures;
      return 10;
    }
    if (Colony[i].population <= 0 || Colony[i].name[0] == 0) {
      fprintf(stderr, "INVARIANT FAIL: Colony[%u] pop=%d name empty!\n",
              (unsigned)i, (int)Colony[i].population);
      ++eng->stats.invariant_failures;
      return 11;
    }
    for (c = 0; c < 16; ++c) {
      if (Colony[i].stock[c] < 0) {
        fprintf(stderr, "INVARIANT FAIL: Colony[%u].stock[%d] = %d < 0!\n",
                (unsigned)i, (int)c, (int)Colony[i].stock[c]);
        ++eng->stats.invariant_failures;
        return 12;
      }
    }
  }

  for (r = 0; r < tr_get_route_count(); ++r) {
    int16_t sc = tr_get_route_stop_count(r);
    if (sc < 0 || sc > 4) {
      fprintf(stderr, "INVARIANT FAIL: route %d stop_count=%d OOB!\n", (int)r, (int)sc);
      ++eng->stats.invariant_failures;
      return 13;
    }
  }

  return 0;
}

static uint64_t fnv1a_byte(uint64_t h, uint8_t b) {
  h ^= (uint64_t)b;
  return h * 1099511628211ULL;
}

static uint64_t fnv1a_u16(uint64_t h, uint16_t v) {
  h = fnv1a_byte(h, (uint8_t)(v & 0xFFU));
  return fnv1a_byte(h, (uint8_t)((v >> 8) & 0xFFU));
}

static uint64_t fnv1a_u32(uint64_t h, uint32_t v) {
  h = fnv1a_u16(h, (uint16_t)(v & 0xFFFFU));
  return fnv1a_u16(h, (uint16_t)((v >> 16) & 0xFFFFU));
}

uint64_t native_engine_state_checksum(const NativeEngine *eng) {
  uint64_t h = 14695981039346656037ULL;
  uint16_t i;
  int16_t c;

  h = fnv1a_byte(h, (uint8_t)eng->screen);
  h = fnv1a_byte(h, game_options_low);
  h = fnv1a_u16(h, turn);
  h = fnv1a_u16(h, year);
  h = fnv1a_u32(h, (uint32_t)tr_get_nation_treasury(eng->player_nation));
  h = fnv1a_u16(h, colony_count);
  h = fnv1a_u16(h, unit_count);
  h = fnv1a_u16(h, (uint16_t)tr_get_route_count());
  h = fnv1a_u16(h, ovl03_independence_stat_a);
  h = fnv1a_u16(h, ovl03_independence_stat_b);
  h = fnv1a_u16(h, ovl03_independence_stat_c);

  for (i = 0; i < colony_count; ++i) {
    h = fnv1a_byte(h, Colony[i].x);
    h = fnv1a_byte(h, Colony[i].y);
    h = fnv1a_byte(h, Colony[i].nation);
    h = fnv1a_byte(h, (uint8_t)Colony[i].population);
    h = fnv1a_u16(h, Colony[i].hammers);
    for (c = 0; c < 16; ++c) h = fnv1a_u16(h, (uint16_t)Colony[i].stock[c]);
  }
  for (i = 0; i < unit_count; ++i) {
    h = fnv1a_byte(h, Unit[i].x);
    h = fnv1a_byte(h, Unit[i].y);
    h = fnv1a_byte(h, Unit[i].type);
    h = fnv1a_byte(h, Unit[i].owner);
    h = fnv1a_byte(h, Unit[i].order);
    h = fnv1a_byte(h, Unit[i].holds_occupied);
    h = fnv1a_byte(h, Unit[i].profession);
  }
  return h;
}
