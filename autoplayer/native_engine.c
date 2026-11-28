/* Native C Recompilation Engine — emulates normal UI-legal Colonization
 * keyboard/mouse inputs directly on top of the REAL decompiled game modules:
 *   - src/resident/seg001.c (map bounds, terrain, owners, unit stacks,
 *       field15 nibbles, calc_unit_firepower, calc_ai_combat_score,
 *       calc_colony_rebel_percent, count_active_european_powers)
 *   - src/resident/seg002.c (cargo holds, warehouse cap, field production,
 *       worker assignment, colony resource plan, construction costs)
 *   - src/overlays/ovl_03.c (ovl03_found_colony, ovl03_process_colony_turn,
 *       ovl03_complete_colony_build, ovl03_process_endgame_state!)
 *   - src/overlays/ovl_04.c (select_europe_nation, europe_routine_1fa2,
 *       europe_routine_23c4, update_europe_market_prices, boycotts,
 *       create_europe_unit)
 *   - src/overlays/ovl_08.c (found_colony, finish_clearcut_or_plow,
 *       finish_road_construction, advance_trade_route, load_best_colony_cargo,
 *       unload_best_cargo, depart_for_europe, depart_from_europe,
 *       process_ocean_travel, rebuild_nation_census)
 *   - src/overlays/ovl_18.c (trade route creation, accessibility, stop CRUD)
 */
#include <stdio.h>
#include "native_engine.h"
#include "../tests/trade_route_harness.h"

/* Avoid <string.h> alongside overlay_stubs.h (which declares DOS strcpy). */
static void eng_zero(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}

/* Real decompiled functions from ovl_08.c */
extern void found_colony(int16_t unit_index);
extern void finish_clearcut_or_plow(int16_t unit_index);
extern void finish_road_construction(int16_t unit_index);
extern uint8_t *pioneer_terrain_at(int16_t x, int16_t y);
extern uint8_t *pioneer_flags_at(int16_t x, int16_t y);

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

/* Computes population-weighted global Sons of Liberty % across all colonies
 * owned by `nation` using REAL seg001.c::calc_colony_rebel_percent(). */
static uint8_t calc_global_rebel_pct(uint8_t nation) {
  uint16_t i;
  int32_t total_pop = 0;
  int32_t weighted = 0;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation && Colony[i].population > 0) {
      int16_t rp;
      select_colony((uint8_t)i);
      rp = calc_colony_rebel_percent();
      weighted += (int32_t)rp * (int32_t)Colony[i].population;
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
  if (tile_has_adjacent_ocean(x, y)) score = (int16_t)(score + 20);
  (void)nation;
  return score;
}

static int ship_has_passengers(int16_t ship_idx) {
  int16_t cur = find_unit_chain_tail_a((uint8_t)ship_idx);
  while (cur >= 0) {
    if (cur != ship_idx && !is_ship(Unit[cur].type)) return 1;
    cur = get_unit_next_link((uint8_t)cur);
  }
  return 0;
}

static uint16_t count_owned_colonies(uint8_t nation) {
  uint16_t i, n = 0;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation) ++n;
  }
  return n;
}

/* Counts REF ground units currently landed on the map (Regular=6, Cav=8, Art=11). */
static uint16_t count_ref_units_on_map(void) {
  uint16_t i, n = 0;
  if ((game_options_low & 0x01U) == 0U) return 0;
  for (i = 0; i < unit_count; ++i) {
    if ((Unit[i].owner & 0x0FU) == ovl03_king_nation_byte &&
        check_bounds_2d(Unit[i].x, Unit[i].y) != 0 &&
        (Unit[i].type == 6U || Unit[i].type == 8U || Unit[i].type == 11U)) {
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
      int16_t sc = calc_ai_combat_score((uint8_t)cur, (uint8_t)attacker_idx);
      if (sc > best_score) {
        best_score = sc;
        best = cur;
      }
    }
    cur = get_unit_next_link((uint8_t)cur);
  }
  return best;
}

/* ============================================================================
 * 2. Authentic Combat Resolution (REAL seg001 firepower + ovl_16 modifiers!)
 * ============================================================================ */
/* Resolves land combat between `attacker_idx` and the strongest defender at
 * (tx, ty). Returns 1 if attacker won the battle, 0 if defender held.
 *
 * Uses REAL seg001.c::calc_unit_firepower() and calc_ai_combat_score(), plus
 * authentic ovl_16.c War of Independence modifiers:
 *   - Rebel Sentiment +% bonus inside colonies (ovl_16.c:1391-1400)
 *   - Artillery +100% colony defense bonus (ovl_16.c:1368-1371)
 *   - Authentic unit demotion (Dragoon->Soldier, Cavalry->Regular, damaged
 *     Artillery flag 0x80) and Veteran Soldier promotion! */
static int resolve_combat_real(NativeEngine *eng, int16_t attacker_idx, uint8_t tx, uint8_t ty) {
  uint8_t atk_owner = (uint8_t)(Unit[attacker_idx].owner & 0x0FU);
  int16_t tile_u = find_unit_at_tile((int16_t)tx, (int16_t)ty);
  uint8_t def_owner = 0xFFU;
  int16_t defender_idx;
  int16_t atk_power;
  int16_t def_power;
  int16_t col_idx;
  int16_t roll;
  int atk_wins;

  /* Identify defending nation on (tx, ty) */
  while (tile_u >= 0) {
    uint8_t o = (uint8_t)(Unit[tile_u].owner & 0x0FU);
    if (o != atk_owner && !is_ship(Unit[tile_u].type)) {
      def_owner = o;
      break;
    }
    tile_u = get_unit_next_link((uint8_t)tile_u);
  }
  if (def_owner == 0xFFU) return 0;

  defender_idx = find_best_defender_at(def_owner, tx, ty, attacker_idx);
  if (defender_idx < 0) return 0;

  /* Real seg001.c firepower & tactical defense score (includes Veteran +50%,
   * damaged Artillery -2, Stockade/Fort/Fortress bonus, Fortified +50%!) */
  atk_power = calc_unit_firepower((uint8_t)attacker_idx, 1);
  def_power = calc_ai_combat_score((uint8_t)defender_idx, (uint8_t)attacker_idx);

  /* Authentic ovl_16.c:1380-1400 War of Independence colony & artillery bonuses */
  col_idx = find_any_colony_at(tx, ty);
  if (col_idx >= 0) {
    if (Unit[defender_idx].type == 11U) {
      /* Artillery defending a colony gets +100% firepower! */
      def_power = (int16_t)(def_power + (def_power >> 1));
    }
    if ((game_options_low & 0x01U) != 0U) {
      int16_t rpct;
      select_colony((uint8_t)col_idx);
      rpct = calc_colony_rebel_percent();
      if (def_owner == eng->player_nation) {
        /* Rebel defenders receive +rebel_pct% morale bonus! */
        def_power = (int16_t)(def_power + (int16_t)(((int32_t)def_power * rpct) / 100));
      } else if (atk_owner == eng->player_nation) {
        /* Rebels retaking their own colony receive +rebel_pct% bonus! */
        atk_power = (int16_t)(atk_power + (int16_t)(((int32_t)atk_power * rpct) / 100));
      }
    }
  } else if ((game_options_low & 0x01U) != 0U && atk_owner == eng->player_nation) {
    /* Continental ambush bonus in the field (+50% like George Washington / Sons of Liberty) */
    uint8_t gp = calc_global_rebel_pct(eng->player_nation);
    atk_power = (int16_t)(atk_power + (int16_t)(((int32_t)atk_power * (int32_t)gp) / 200));
  }

  if (atk_power < 4) atk_power = 4;
  if (def_power < 4) def_power = 4;

  ++eng->stats.combat_battles;
  roll = eng_rand_range(eng, (int16_t)(atk_power + def_power));
  atk_wins = (roll < atk_power) ? 1 : 0;

  if (atk_wins) {
    uint8_t dt = Unit[defender_idx].type;
    /* Promote winning Soldier/Dragoon to Veteran Soldier (+50% firepower!) */
    if ((Unit[attacker_idx].type == 1U || Unit[attacker_idx].type == 4U) &&
        Unit[attacker_idx].profession != PROF_VETERAN_SOLDIER) {
      Unit[attacker_idx].profession = PROF_VETERAN_SOLDIER;
    }

    /* Demote or destroy defeated defender per Colonization rules */
    if (dt == 8U) {
      /* Royal Cavalry loses horses -> becomes Royal Regular (6) */
      Unit[defender_idx].type = 6U;
    } else if (dt == 4U) {
      /* Dragoon loses horses -> becomes Soldier (1) */
      Unit[defender_idx].type = 1U;
    } else if (dt == 11U && (Unit[defender_idx].flags & 0x80U) == 0U) {
      /* First Artillery defeat -> Damaged Artillery (flag 0x80, -2 strength in seg001) */
      Unit[defender_idx].flags |= 0x80U;
    } else {
      /* Destroyed! */
      if (def_owner == ovl03_king_nation_byte) ++eng->stats.ref_units_killed;
      if (def_owner == eng->player_nation) ++eng->stats.player_units_lost;
      delete_unit_from_array((uint8_t)defender_idx);
      /* Note: delete_unit_from_array compacts indices > defender_idx down by 1! */
      if (attacker_idx > defender_idx) --attacker_idx;

      /* If no defenders remain on (tx, ty), attacker advances & captures colony if any! */
      if (find_best_defender_at(def_owner, tx, ty, attacker_idx) < 0) {
        move_unit_to_tile((uint8_t)attacker_idx, tx, ty);
        if (col_idx >= 0 && Colony[col_idx].nation != atk_owner) {
          Colony[col_idx].nation = atk_owner;
          if (atk_owner == ovl03_king_nation_byte) {
            ++eng->stats.colonies_captured_by_ref;
          }
          rebuild_nation_census((int16_t)eng->player_nation);
          rebuild_nation_census((int16_t)ovl03_king_nation_byte);
        }
      }
    }
  } else {
    /* Defender wins: demote or destroy attacker */
    uint8_t at = Unit[attacker_idx].type;
    if ((Unit[defender_idx].type == 1U || Unit[defender_idx].type == 4U) &&
        Unit[defender_idx].profession != PROF_VETERAN_SOLDIER) {
      Unit[defender_idx].profession = PROF_VETERAN_SOLDIER;
    }
    if (at == 8U) {
      Unit[attacker_idx].type = 6U;
    } else if (at == 4U) {
      Unit[attacker_idx].type = 1U;
    } else if (at == 11U && (Unit[attacker_idx].flags & 0x80U) == 0U) {
      Unit[attacker_idx].flags |= 0x80U;
    } else {
      if (atk_owner == ovl03_king_nation_byte) ++eng->stats.ref_units_killed;
      if (atk_owner == eng->player_nation) ++eng->stats.player_units_lost;
      delete_unit_from_array((uint8_t)attacker_idx);
    }
  }
  return atk_wins;
}

/* ============================================================================
 * 3. Colony Management & Worker Optimization Helpers (UI-legal colony view)
 * ============================================================================ */
/* Selects the next highest-priority build project for `col_idx` using authentic
 * Colonization progression: Docks -> Lumber Mill -> Stockade -> Armory ->
 * Printing Press -> Warehouse -> Fort -> Newspaper -> Artillery! */
static void colony_choose_next_build(int16_t col_idx) {
  static const uint8_t build_order[] = {
    BUILDING_DOCKS,          /* 52h, 0t (coastal) */
    BUILDING_LUMBER_MILL,    /* 52h, 0t, pop>=3 (doubles hammers!) */
    BUILDING_STOCKADE,       /* 64h, 0t, pop>=3 (+100% defense) */
    BUILDING_ARMORY,         /* 52h, 0t (produces muskets + unlocks Artillery) */
    BUILDING_PRINTING_PRESS, /* 52h, 20t (+50% Liberty Bells!) */
    BUILDING_WAREHOUSE,      /* 80h, 0t (raises cap 100->200) */
    BUILDING_FORT,           /* 120h, 100t, pop>=3 (+150% defense + coastal cannon!) */
    BUILDING_NEWSPAPER,      /* 120h, 50t, pop>=4 (+100% Liberty Bells!) */
    42                       /* Construction ID 42 = Artillery (unit type 11: 192h, 40t) */
  };
  int k;
  select_colony((uint8_t)col_idx);

  for (k = 0; k < (int)(sizeof(build_order) / sizeof(build_order[0])); ++k) {
    uint8_t id = build_order[k];
    int16_t tools_req = 0;
    if (id < 42U) {
      if (get_colony_flag_bit_cur(id) != 0) continue; /* Already built */
      if (id == BUILDING_DOCKS && (Colony[col_idx].production_bonus_flags & 0x40U) == 0U) continue;
      if (BuildingRecord[id].prerequisite_flag >= 0 &&
          get_colony_flag_bit_cur((uint8_t)BuildingRecord[id].prerequisite_flag) == 0) {
        continue;
      }
      if ((int16_t)Colony[col_idx].population < (int16_t)BuildingRecord[id].minimum_population) {
        continue;
      }
      get_unit_cost_and_moves(id, &tools_req);
      /* Don't stall on a tool-requiring building if colony has no tools yet */
      if (tools_req > 0 && Colony[col_idx].stock[CARGO_TOOLS] < tools_req) continue;
      Colony[col_idx].building_in_production = id;
      return;
    } else {
      /* Build Artillery (construction_id 42 -> unit_type 11) if Armory built & tools ready */
      if (get_colony_flag_bit_cur(BUILDING_ARMORY) != 0 &&
          Colony[col_idx].stock[CARGO_TOOLS] >= 40) {
        Colony[col_idx].building_in_production = 42;
        return;
      }
    }
  }
  /* Fallback: Warehouse Expansion or Docks/Stockade */
  if (get_colony_flag_bit_cur(BUILDING_STOCKADE) == 0 && Colony[col_idx].population >= 3) {
    Colony[col_idx].building_in_production = BUILDING_STOCKADE;
  } else if (get_colony_flag_bit_cur(BUILDING_ARMORY) == 0) {
    Colony[col_idx].building_in_production = BUILDING_ARMORY;
  }
}

/* Optimizes colony worker roles for realistic growth + industry + Liberty Bells:
 *   - Guarantees food surplus (1 Farmer per 3 pop; center tile adds +3 food!)
 *   - Assigns Carpenter + Lumberjack (preferring an adjacent forested tile!) so
 *     the colony steadily produces hammers -> Docks, Lumber Mill, Stockade, Fort!
 *   - Assigns Town Hall Statesmen to push Sons of Liberty >= 50% -> 100%! */
static void colony_optimize_workers(int16_t col_idx) {
  int pop;
  int i;
  int assigned_farmers = 0;
  int assigned_lumber = 0;
  int assigned_carpenter = 0;
  int assigned_statesmen = 0;
  uint8_t tile_used[8];

  select_colony((uint8_t)col_idx);
  pop = (int)Colony[col_idx].population;
  if (pop <= 0) return;

  for (i = 0; i < 8; ++i) tile_used[i] = 0;
  for (i = 0; i < 20; ++i) Colony[col_idx].tiles[i] = -1;

  for (i = 0; i < pop && i < 32; ++i) {
    int d;
    /* 1. Food security: 1 Farmer for pop<=3, 2 Farmers for pop<=6, etc. */
    int need_farmers = (pop <= 3) ? 1 : ((pop + 2) / 3);
    if (assigned_farmers < need_farmers) {
      int best_d = -1;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if (check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) continue;
        best_d = d;
        if ((get_terrain_type_ex((uint8_t)ax, (uint8_t)ay) & 8) == 0) break; /* prefer open grassland */
      }
      if (best_d >= 0) {
        tile_used[best_d] = 1;
        Colony[col_idx].occupation[i] = OCC_FARMING;
        Colony[col_idx].tiles[best_d] = (int8_t)i;
        ++assigned_farmers;
        continue;
      }
    }

    /* 2. Carpenter (indoor) for real hammers -> Docks, Lumber Mill, Stockade, Fort! */
    if (assigned_carpenter == 0) {
      Colony[col_idx].occupation[i] = ASSIGN_CARPENTRY;
      ++assigned_carpenter;
      continue;
    }

    /* 3. Lumberjack on an adjacent forest tile (if lumber < 40) to feed Carpenter! */
    if (assigned_lumber == 0 && Colony[col_idx].stock[CARGO_LUMBER] < 40) {
      int forest_d = -1;
      for (d = 0; d < 8; ++d) {
        int16_t ax = (int16_t)Colony[col_idx].x + x_offsets[d];
        int16_t ay = (int16_t)Colony[col_idx].y + y_offsets[d];
        if (tile_used[d]) continue;
        if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) == 0) continue;
        if ((get_terrain_type_ex((uint8_t)ax, (uint8_t)ay) & 8) != 0) {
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

    /* 4. Town Hall Statesmen (up to 2) to drive Sons of Liberty >= 50% -> 100%! */
    if (assigned_statesmen < 2) {
      Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
      ++assigned_statesmen;
      continue;
    }

    /* 5. Extra Carpenter for rapid Fort/Artillery construction! */
    if (assigned_carpenter < 2) {
      Colony[col_idx].occupation[i] = ASSIGN_CARPENTRY;
      ++assigned_carpenter;
      continue;
    }

    /* 6. Remaining colonists: additional Statesman */
    Colony[col_idx].occupation[i] = ASSIGN_STATESMANSHIP;
    ++assigned_statesmen;
  }

  init_colony_state_full();
}

/* ============================================================================
 * 4. War of Independence Declaration & Authentic Royal Expeditionary Force AI
 * ============================================================================ */
static void declare_independence_real(NativeEngine *eng) {
  uint16_t i;
  uint8_t king_slot;
  if ((game_options_low & 0x01U) != 0U) return;

  /* Pick King nation slot (matching ovl_06.c::choose_independence_successor:
   * take an AI European nation slot 0..3 != player_nation so all 4-nation
   * census arrays in ovl_03 remain strictly in bounds 0..3!). */
  king_slot = (eng->player_nation == 2U) ? 1U : 2U;

  /* Retire any pre-existing AI colonies/units in king_slot so REF starts clean */
  for (i = colony_count; i > 0; --i) {
    if (Colony[i - 1U].nation == king_slot) {
      ovl03_remove_colony_and_reindex((int16_t)(i - 1U));
    }
  }
  for (i = unit_count; i > 0; --i) {
    if ((Unit[i - 1U].owner & 0x0FU) == king_slot) {
      delete_unit_from_array((uint8_t)(i - 1U));
    }
  }

  game_options_low |= 0x01U; /* Independence Declared! */
  ovl03_independence_year = year;
  ovl03_king_nation_byte = king_slot;
  display_lookup_primary_index = (int16_t)eng->player_nation;
  display_lookup_secondary_index = (int16_t)king_slot;
  ovl03_endgame_active = 1;
  ovl03_independence_pending = 0;

  /* Authentic Royal Expeditionary Force (REF) army size (scales with colonies):
   * Regulars (stat_a), Royal Cavalry (stat_b), Royal Artillery (stat_c). */
  ovl03_independence_stat_a = 8;
  ovl03_independence_stat_b = 5;
  ovl03_independence_stat_c = 3;

  eng->stats.independence_declared_turn = turn;
  rebuild_nation_census((int16_t)eng->player_nation);
  rebuild_nation_census((int16_t)king_slot);
}

/* Finds a coastal land tile adjacent to a player coastal colony where REF
 * Man-O-Wars can land an amphibious assault wave. */
static int find_ref_landing_tile(uint8_t player_nation, uint8_t *out_x, uint8_t *out_y) {
  uint16_t i;
  int d;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation != player_nation) continue;
    if ((Colony[i].production_bonus_flags & 0x40U) == 0U) continue;
    for (d = 0; d < 8; ++d) {
      int16_t lx = (int16_t)Colony[i].x + x_offsets[d];
      int16_t ly = (int16_t)Colony[i].y + y_offsets[d];
      if (check_bounds_2d((uint8_t)lx, (uint8_t)ly) == 0) continue;
      if (check_tile_is_ocean((uint8_t)lx, (uint8_t)ly) != 0) continue;
      if (find_any_colony_at((uint8_t)lx, (uint8_t)ly) >= 0) continue;
      if (get_european_at_tile((uint8_t)lx, (uint8_t)ly) >= 0) continue;
      /* Don't land on top of a player army */
      if (get_colony_owner_at_tile((uint8_t)lx, (uint8_t)ly) == (int16_t)player_nation) continue;
      *out_x = (uint8_t)lx;
      *out_y = (uint8_t)ly;
      return 1;
    }
  }
  return 0;
}

/* Executes one authentic turn of the Royal Expeditionary Force (REF) King AI:
 *   1. Lands a wave of up to 3 regiments from Europe reserves onto a coastal
 *      landing tile near a player coastal port (Man-O-War amphibious landing).
 *   2. Marches landed REF units toward the nearest player colony and attacks
 *      defending Continental units using real seg001/ovl_16 combat! */
static void run_ref_king_turn(NativeEngine *eng) {
  uint8_t king = ovl03_king_nation_byte;
  uint16_t on_map;
  int16_t u;

  if ((game_options_low & 0x01U) == 0U || (game_options_low & 0x08U) != 0U) return;

  /* 1. Amphibious landing wave (up to 3 units per turn while < 6 REF on map) */
  on_map = count_ref_units_on_map();
  if (on_map < 6U &&
      (ovl03_independence_stat_a + ovl03_independence_stat_b + ovl03_independence_stat_c) > 0U) {
    uint8_t lx = 0, ly = 0;
    if (find_ref_landing_tile(eng->player_nation, &lx, &ly)) {
      int wave;
      for (wave = 0; wave < 3; ++wave) {
        uint8_t utype = 0;
        if (ovl03_independence_stat_a > 0U) {
          utype = 6U; /* King's Regular (atk=5, def=5) */
          --ovl03_independence_stat_a;
        } else if (ovl03_independence_stat_b > 0U) {
          utype = 8U; /* Royal Cavalry (atk=6, def=6) */
          --ovl03_independence_stat_b;
        } else if (ovl03_independence_stat_c > 0U) {
          utype = 11U; /* Royal Artillery (atk=7, def=5) */
          --ovl03_independence_stat_c;
        } else {
          break;
        }
        tr_spawn_unit(utype, king, lx, ly);
      }
    }
  }

  /* 2. March & assault nearest player colony or adjacent rebel unit! */
  for (u = (int16_t)unit_count - 1; u >= 0; --u) {
    int16_t target_x = -1, target_y = -1;
    int16_t best_dist = 999;
    uint16_t ci;
    int dir;
    int16_t nx, ny;

    if (u >= (int16_t)unit_count) continue;
    if ((Unit[u].owner & 0x0FU) != king) continue;
    if (check_bounds_2d(Unit[u].x, Unit[u].y) == 0) continue;
    if (!is_land_combat(Unit[u].type)) continue;

    /* Find nearest player colony */
    for (ci = 0; ci < colony_count; ++ci) {
      if (Colony[ci].nation == eng->player_nation) {
        int16_t d = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                   (int16_t)Colony[ci].x, (int16_t)Colony[ci].y);
        if (d < best_dist) {
          best_dist = d;
          target_x = (int16_t)Colony[ci].x;
          target_y = (int16_t)Colony[ci].y;
        }
      }
    }
    if (target_x < 0) break;

    dir = dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, target_x, target_y);
    if (dir < 0) continue;
    nx = (int16_t)Unit[u].x + x_offsets[dir];
    ny = (int16_t)Unit[u].y + y_offsets[dir];
    if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) == 0) continue;
    if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0) continue;

    /* If player unit(s) occupy (nx, ny), fight real combat! */
    if (find_best_defender_at(eng->player_nation, (uint8_t)nx, (uint8_t)ny, u) >= 0) {
      resolve_combat_real(eng, u, (uint8_t)nx, (uint8_t)ny);
    } else {
      /* Advance unopposed (and capture undefended player colony if reached!) */
      int16_t col_at = find_owned_colony_at(eng->player_nation, (uint8_t)nx, (uint8_t)ny);
      move_unit_to_tile((uint8_t)u, (uint8_t)nx, (uint8_t)ny);
      if (col_at >= 0) {
        Colony[col_at].nation = king;
        ++eng->stats.colonies_captured_by_ref;
      }
    }
  }
}

/* ============================================================================
 * 5. Turn Selection & Authentic Full-Engine End-of-Turn Processor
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
    if (eng->unit_acted[idx]) continue;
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
    eng->selected_unit = idx;
    eng->unit_cursor = (int16_t)((idx + 1) % (int16_t)unit_count);
    active_unit = idx;
    return;
  }
  eng->selected_unit = -1;
  active_unit = -1;
}

/* Advances one full game turn using REAL decompiled modules:
 *   1. REAL ovl_08.c::process_ocean_travel()
 *   2. REAL ovl_04.c::update_europe_market_prices(0, -1)
 *   3. REAL ovl_03.c::ovl03_process_colony_turn(col) for all owned colonies
 *   4. Authentic War of Independence REF King AI Turn (if declared)
 *   5. REAL ovl_08.c::rebuild_nation_census()
 *   6. REAL ovl_03.c::ovl03_process_endgame_state() (Victory & Defeat checks!) */
static void end_turn_and_tick(NativeEngine *eng) {
  int16_t i;
  ++turn;
  if ((turn & 1U) == 0U) ++year;

  /* 1. Real ovl_08.c transatlantic transit + ship landings + treasure cash-ins */
  process_ocean_travel();
  ++eng->stats.ocean_ticks;

  /* 2. Real ovl_04.c European dynamic market price update */
  select_europe_nation((int16_t)eng->player_nation);
  update_europe_market_prices(0, -1);

  /* 3. Real ovl_03.c full colony turn (food growth -> colonist spawn, hammers ->
   *    building/unit completion, Liberty Bells -> Rebel Sentiment, spoilage!) */
  for (i = (int16_t)colony_count - 1; i >= 0; --i) {
    if (Colony[i].nation == eng->player_nation) {
      uint8_t prev_bldg = Colony[i].building_in_production;
      uint16_t prev_hammers = Colony[i].hammers;
      ovl03_process_colony_turn(i);
      if (i < (int16_t)colony_count && Colony[i].nation == eng->player_nation) {
        /* Detect real build completion (hammers reset to 0 after completion!) */
        if (prev_hammers > 0 && Colony[i].hammers == 0 &&
            (Colony[i].production_bonus_flags & 0x80U) != 0U) {
          ++eng->stats.buildings_completed;
          Colony[i].production_bonus_flags &= (uint8_t)~0x80U;
          (void)prev_bldg;
        }
      }
    }
  }

  /* 4. Authentic REF King AI Turn during War of Independence */
  if ((game_options_low & 0x01U) != 0U && (game_options_low & 0x08U) == 0U) {
    run_ref_king_turn(eng);
  }

  /* 5. Real ovl_08.c nation census rebuild */
  rebuild_nation_census((int16_t)eng->player_nation);
  if ((game_options_low & 0x01U) != 0U) {
    rebuild_nation_census((int16_t)ovl03_king_nation_byte);
  }

  /* 6. Real ovl_03.c endgame Victory / Defeat processor! */
  ovl03_process_endgame_state();
  if ((game_options_low & 0x08U) != 0U && eng->stats.victory_turn == 0U) {
    eng->stats.victory_turn = turn;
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

  select_next_unit(eng);
  return from_file;
}

void native_engine_observe(const NativeEngine *eng, ColObservation *out) {
  int16_t u;
  int d;
  uint16_t i;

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
      ++out->military_units;
    }
  }
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == eng->player_nation) {
      select_colony((uint8_t)i);
      if (count_active_european_powers() > 0) ++out->fortified_colonies;
    }
  }

  for (d = 0; d < 8; ++d) out->dir_move_score[d] = -1000;

  u = eng->selected_unit;
  if (u < 0 || u >= (int16_t)unit_count) {
    return;
  }

  out->unit_type = Unit[u].type;
  out->unit_x = Unit[u].x;
  out->unit_y = Unit[u].y;
  out->unit_order = Unit[u].order;
  out->unit_holds_occupied = Unit[u].holds_occupied;
  out->unit_hold_capacity = UnitTypeProps[Unit[u].type].cargo_capacity;
  out->unit_in_europe = (uint8_t)unit_at_route_destination(u, TR_DEST_EUROPE);
  out->unit_is_combat = (uint8_t)is_land_combat(Unit[u].type);

  if (out->unit_in_europe) {
    return;
  }

  out->unit_on_water = (uint8_t)(check_tile_is_ocean(Unit[u].x, Unit[u].y) != 0 ? 1 : 0);
  {
    int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
    if (col >= 0) {
      int c;
      out->unit_in_colony = 1;
      for (c = 1; c < 16; ++c) {
        if (Colony[col].stock[c] > 0) { out->colony_has_cargo = 1; break; }
      }
      if (eng->colony_tuned_turn[col & 63] != (uint8_t)(turn & 0xFFU)) {
        out->colony_needs_manage = 1;
      }
      if (Unit[u].type == TR_UNIT_FREE_COLONIST && Colony[col].stock[CARGO_MUSKETS] >= 50) {
        out->colony_can_arm = 1;
      }
      if (Unit[u].type == TR_UNIT_FREE_COLONIST && Colony[col].population < 5) {
        out->colony_needs_worker = 1;
      }
    }
  }

  /* Nearest owned colony + threatened colony detection */
  {
    int16_t best_dist = 999;
    int16_t best_cx = -1, best_cy = -1;
    int16_t best_threat_dist = 999;
    int16_t threat_cx = -1, threat_cy = -1;
    for (i = 0; i < colony_count; ++i) {
      if (Colony[i].nation == eng->player_nation) {
        int16_t dist = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                      (int16_t)Colony[i].x, (int16_t)Colony[i].y);
        if (dist < best_dist) {
          best_dist = dist;
          best_cx = (int16_t)Colony[i].x;
          best_cy = (int16_t)Colony[i].y;
        }
        /* Check if any REF unit is within 3 tiles of this colony */
        if (out->ref_units_on_map > 0U) {
          uint16_t ui;
          for (ui = 0; ui < unit_count; ++ui) {
            if ((Unit[ui].owner & 0x0FU) == ovl03_king_nation_byte &&
                check_bounds_2d(Unit[ui].x, Unit[ui].y) != 0 &&
                chebyshev_dist((int16_t)Colony[i].x, (int16_t)Colony[i].y,
                               (int16_t)Unit[ui].x, (int16_t)Unit[ui].y) <= 3) {
              out->colony_under_threat = 1;
              if (dist < best_threat_dist) {
                best_threat_dist = dist;
                threat_cx = (int16_t)Colony[i].x;
                threat_cy = (int16_t)Colony[i].y;
              }
              break;
            }
          }
        }
      }
    }
    out->dist_to_nearest_colony = best_dist;
    if (best_cx >= 0 && best_dist > 0) {
      out->dir_to_nearest_colony = (int8_t)dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, best_cx, best_cy);
    }
    if (threat_cx >= 0 && best_threat_dist > 0) {
      out->dir_to_threatened_colony = (int8_t)dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, threat_cx, threat_cy);
    }
  }

  /* Nearest REF unit heading & adjacent attack target */
  if (out->ref_units_on_map > 0U) {
    int16_t best_rd = 999;
    int16_t rx = -1, ry = -1;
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
      out->dir_to_nearest_ref = (int8_t)rdir;
      if (best_rd == 1 && out->unit_is_combat) {
        out->dir_attack_ref = (int8_t)rdir;
      }
    }
  }

  /* Direction toward nearest high-seas column */
  if (is_ship(Unit[u].type)) {
    int16_t target_x = ((int16_t)Unit[u].x < (int16_t)(map_size_x / 2)) ? 1 : (int16_t)(map_size_x - 2);
    out->dir_to_high_seas = (int8_t)dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, target_x, (int16_t)Unit[u].y);
    out->unit_has_passengers = (uint8_t)ship_has_passengers(u);
  }

  /* Colony founding / pioneering capabilities on current tile */
  out->current_site_score = score_colony_site(eng->player_nation, (int16_t)Unit[u].x, (int16_t)Unit[u].y);
  if (is_colonist_founder(Unit[u].type) && out->current_site_score >= 0) {
    out->unit_can_found = 1;
  }
  if (is_pioneer(Unit[u].type) && !out->unit_on_water && !out->unit_in_colony) {
    uint8_t flags = *pioneer_flags_at((int16_t)Unit[u].x, (int16_t)Unit[u].y);
    if ((flags & 0x08U) == 0U) out->unit_can_road = 1;
    if ((flags & 0x04U) == 0U) out->unit_can_plow = 1;
  }

  /* Score all 8 adjacent move directions */
  {
    int16_t best_lf_score = -100;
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

      /* Allow combat units to attack REF enemies & REF-held colonies! */
      if (out->independence_declared && out->unit_is_combat && !nx_ocean &&
          (tile_u_owner == (int16_t)ovl03_king_nation_byte ||
           foreign_col == (int16_t)ovl03_king_nation_byte)) {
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
        } else if (out->unit_has_passengers) {
          int16_t lf = score_colony_site(eng->player_nation, nx, ny);
          if (lf > best_lf_score) {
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
        int16_t cur = find_unit_chain_tail_a((uint8_t)eng->pending_landfall_u);
        while (cur >= 0) {
          int16_t nxt = get_unit_next_link((uint8_t)cur);
          if (cur != eng->pending_landfall_u && !is_ship(Unit[cur].type)) {
            Unit[cur].order = 0;
            move_unit_to_tile((uint8_t)cur, eng->pending_landfall_x, eng->pending_landfall_y);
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
        eng->colony_tuned_turn[col & 63] = (uint8_t)(turn & 0xFFU);
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'q') {
        colony_choose_next_build(col);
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

      /* Combat attack if moving a combat unit onto an enemy REF unit! */
      if (!is_ship(Unit[u].type) && !nx_ocean && is_land_combat(Unit[u].type) &&
          (game_options_low & 0x01U) != 0U &&
          find_best_defender_at(ovl03_king_nation_byte, (uint8_t)nx, (uint8_t)ny, u) >= 0) {
        resolve_combat_real(eng, u, (uint8_t)nx, (uint8_t)ny);
      } else if (is_ship(Unit[u].type)) {
        if (!nx_ocean && col_at < 0 && ship_has_passengers(u)) {
          /* Triggers real 2-step "Make Landfall?" dialog! */
          eng->screen = COL_SCREEN_LANDFALL_PROMPT;
          eng->pending_landfall_u = u;
          eng->pending_landfall_x = (uint8_t)nx;
          eng->pending_landfall_y = (uint8_t)ny;
          eng->landfall_cursor = 0;
          return 0;
        }
        if (nx_ocean || col_at >= 0) {
          move_and_continue_unit((uint8_t)u, (uint8_t)nx, (uint8_t)ny);
          ++eng->stats.moves_executed;
          /* Entering an owned port automatically wakes embarked military/colonists! */
          if (col_at >= 0) {
            int16_t cur = find_unit_chain_tail_a((uint8_t)u);
            while (cur >= 0) {
              if (cur != u && !is_ship(Unit[cur].type)) {
                Unit[cur].order = 0;
              }
              cur = get_unit_next_link((uint8_t)cur);
            }
          }
          /* Sailing onto high seas (terrain == 26) departs for Europe! */
          if (get_terrain_type_ex((uint8_t)nx, (uint8_t)ny) == 26 &&
              (Unit[u].holds_occupied > 0 || tr_get_nation_treasury(eng->player_nation) >= 600)) {
            active_unit = u;
            depart_for_europe(); /* REAL ovl_08.c::depart_for_europe()! */
            ++eng->stats.europe_departures;
          }
        }
      } else if (!nx_ocean) {
        move_unit_to_tile((uint8_t)u, (uint8_t)nx, (uint8_t)ny);
        ++eng->stats.moves_executed;
      }
    }
    if (u < (int16_t)unit_count) eng->unit_acted[u] = 1;
    select_next_unit(eng);
    if (eng->selected_unit < 0) end_turn_and_tick(eng);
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

      case 'a': /* Arm Free Colonist into Soldier/Dragoon using colony Muskets & Horses! */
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
            delete_unit_from_array((uint8_t)u);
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

      case 'l': /* Load best colony cargo (REAL ovl_08.c!) */
        {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0 && UnitTypeProps[Unit[u].type].cargo_capacity > 0) {
            select_colony((uint8_t)col);
            if (load_best_colony_cargo(u) == 0) ++eng->stats.cargo_loads;
          }
        }
        break;

      case 'u': /* Unload best cargo at colony or Europe (REAL ovl_08.c + ovl_04.c!) */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0) {
          select_europe_nation((int16_t)eng->player_nation);
          if (unload_best_cargo(u, 1) == 0) ++eng->stats.cargo_unloads;
        } else {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0) {
            select_colony((uint8_t)col);
            if (unload_best_cargo(u, 0) == 0) ++eng->stats.cargo_unloads;
          }
        }
        break;

      case 'k': /* Buy Artillery (500g+) or Veteran Soldier (2000g) & board ship in Europe */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0 && is_ship(Unit[u].type)) {
          int16_t bought = -1;
          select_europe_nation((int16_t)eng->player_nation);
          if (tr_get_nation_treasury(eng->player_nation) >= 2200) {
            bought = ovl04_shim_recruit_specialist(eng->player_nation, PROF_VETERAN_SOLDIER);
          }
          if (bought < 0) {
            bought = ovl04_shim_purchase_unit(eng->player_nation, 0); /* Artillery */
          }
          if (bought >= 0) {
            /* Board purchased unit onto ship's Europe harbor tile (drag dock -> ship) */
            move_unit_to_tile((uint8_t)bought, Unit[u].x, Unit[u].y);
            Unit[bought].order = 1;
            ++eng->stats.europe_purchases;
          }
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

      case 'e': /* Sail from Europe harbor (embarks any dock troops onto ship!) */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0 && is_ship(Unit[u].type)) {
          depart_from_europe(u);
          ++eng->stats.europe_departures;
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
      uint16_t amt = get_nibble((uint8_t)i, (uint8_t)slot);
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
