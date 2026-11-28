/* Native C Recompilation Engine — emulates normal Colonization keyboard/mouse
 * inputs directly on top of the real decompiled game code:
 *   - src/resident/seg001.c (map bounds, terrain, owners, unit stacks, field15)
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

/* Real decompiled functions from ovl_08.c not yet declared in trade_route_harness.h */
extern void found_colony(int16_t unit_index);
extern void finish_clearcut_or_plow(int16_t unit_index);
extern void finish_road_construction(int16_t unit_index);
extern uint8_t *pioneer_terrain_at(int16_t x, int16_t y);
extern uint8_t *pioneer_flags_at(int16_t x, int16_t y);

/* ============================================================================
 * 1. Map & unit helper queries (read-only over real seg001.c state)
 * ============================================================================ */
static int is_ship(uint8_t t) { return (t >= 13U && t <= 18U) ? 1 : 0; }
static int is_pioneer(uint8_t t) { return (t == TR_UNIT_PIONEER) ? 1 : 0; }
static int is_colonist_founder(uint8_t t) {
  return (t == TR_UNIT_FREE_COLONIST || t == TR_UNIT_PIONEER) ? 1 : 0;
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
  if (terrain == 2 || terrain == 3 || terrain == 4) score = (int16_t)(score + 15); /* fertile plains/grass */
  if (tile_has_adjacent_ocean(x, y)) score = (int16_t)(score + 20);               /* coastal harbor bonus */
  (void)nation;
  return score;
}

/* Checks whether a ship unit has any land passenger stacked on the same tile. */
static int ship_has_passengers(int16_t ship_idx) {
  int16_t cur = find_unit_chain_tail_a((uint8_t)ship_idx);
  while (cur >= 0) {
    if (cur != ship_idx && !is_ship(Unit[cur].type)) return 1;
    cur = get_unit_next_link((uint8_t)cur);
  }
  return 0;
}

/* Counts colonies belonging to `nation`. */
static uint16_t count_owned_colonies(uint8_t nation) {
  uint16_t i, n = 0;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == nation) ++n;
  }
  return n;
}

/* Selects the next owned unit that has not yet acted this turn, or -1. */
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

/* Advances the turn: ticks ocean travel, refreshes colony production, resets acted flags. */
static void end_turn_and_tick(NativeEngine *eng) {
  uint16_t i;
  ++turn;
  if ((turn & 1U) == 0U) ++year;

  /* 1. Real ovl_08.c transatlantic transit + ship landings + treasure cash-ins */
  process_ocean_travel();
  ++eng->stats.ocean_ticks;

  /* 2. Real seg002.c colony field production + real warehouse-cap spoilage clamping!
   *    Computes authentic center-tile food + secondary crop yield via
   *    compute_field_production(), adds colonist labor output, and clamps
   *    non-food goods to get_difficulty_multiplier() (100 * (warehouse_tier + 1)). */
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].nation == eng->player_nation) {
      int16_t out_cargo = 0;
      int16_t food_yield;
      int16_t crop_yield;
      int16_t wh_cap;
      int16_t c;

      select_colony((uint8_t)i);
      /* Center tile on Colonization's 5x5 colony grid is (col=2, row=2). */
      food_yield = compute_field_production(2, 2, &out_cargo, 0);
      if (food_yield < 2) food_yield = 2;
      crop_yield = compute_field_production(2, 2, &out_cargo, 1);
      if (crop_yield < 1) crop_yield = 2;
      if (out_cargo < 1 || out_cargo >= 16) out_cargo = CARGO_SUGAR;

      Colony[i].stock[CARGO_FOOD] = (int16_t)(Colony[i].stock[CARGO_FOOD] + food_yield);
      Colony[i].stock[out_cargo]  = (int16_t)(Colony[i].stock[out_cargo] + crop_yield * Colony[i].population);

      /* Real warehouse spoilage clamp (Food is exempt, matching real Colonization) */
      wh_cap = get_difficulty_multiplier();
      for (c = 1; c < 16; ++c) {
        if (Colony[i].stock[c] > wh_cap) {
          Colony[i].stock[c] = wh_cap;
        }
      }
    }
  }

  /* 3. Periodic real ovl_08.c nation census rebuild */
  rebuild_nation_census((int16_t)eng->player_nation);

  eng_zero(eng->unit_acted, sizeof(eng->unit_acted));
  eng->unit_cursor = 0;
  ++eng->stats.turns_completed;
  select_next_unit(eng);
}

/* Ensures the player has a trade route suitable for `u` (land or sea), returning
 * the route index or -1 if fewer than 2 accessible stops exist. */
static int16_t ensure_route_for_unit(NativeEngine *eng, int16_t u) {
  uint8_t is_sea = (uint8_t)(is_ship(Unit[u].type) ? 1 : 0);
  int16_t cols[4];
  int n_cols = 0;
  uint16_t i;
  int16_t r;
  int16_t cargo_sugar[2] = { CARGO_SUGAR, CARGO_FURS };

  /* Reuse an existing route if one already exists with >= 2 stops */
  if (tr_get_route_count() > 0) {
    for (r = 0; r < tr_get_route_count(); ++r) {
      if (tr_get_route_stop_count(r) >= 2) {
        return r;
      }
    }
  }

  /* Gather accessible owned colonies via real ovl_18.c::is_trade_colony_accessible */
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
 * 2. Public Engine Lifecycle & Observation Builder
 * ============================================================================ */
int native_engine_init(NativeEngine *eng, const char *dump_path, uint8_t player_nation) {
  int from_file;
  int16_t ship, col_u, pio_u, wag_u;

  eng_zero(eng, sizeof(*eng));
  eng->screen = COL_SCREEN_MAP;
  eng->player_nation = player_nation;
  eng->selected_unit = -1;
  eng->pending_landfall_u = -1;
  eng->pending_found_u = -1;

  from_file = tr_init_from_snapshot(dump_path);
  tr_set_active_nation(player_nation);
  tr_set_player_control(player_nation, 0); /* human-controlled nation */
  tr_set_nation_treasury(player_nation, 1000);
  tr_set_nation_tax_rate(player_nation, 5);

  /* Spawn a balanced expedition for the autoplayer to play & fuzz right away:
   *  - A Caravel carrying a Free Colonist on coastal ocean near New Amsterdam
   *  - A Pioneer on land ready to found colonies / clear / plow / road
   *  - A Wagon Train at New Amsterdam ready for domestic trade routes
   */
  ship  = tr_spawn_unit(TR_UNIT_CARAVEL,       player_nation, 29, 33);
  col_u = tr_spawn_unit(TR_UNIT_FREE_COLONIST, player_nation, 29, 33); /* embarked on ship! */
  pio_u = tr_spawn_unit(TR_UNIT_PIONEER,       player_nation, 32, 31);
  wag_u = tr_spawn_unit(TR_UNIT_WAGON_TRAIN,   player_nation, 30, 32);
  Unit[col_u].order = 1; /* sentry aboard ship */
  Unit[pio_u].aux_16 = 60; /* pioneer tools */
  (void)ship; (void)wag_u;

  /* Seed starting stock at New Amsterdam (colony 1) */
  if (colony_count > 1) {
    tr_set_colony_stock(1, CARGO_SUGAR, 60);
    tr_set_colony_stock(1, CARGO_FURS,  40);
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
    }
  }

  /* Nearest owned colony distance and heading */
  {
    int16_t best_dist = 999;
    int16_t best_cx = -1, best_cy = -1;
    for (i = 0; i < colony_count; ++i) {
      if (Colony[i].nation == eng->player_nation) {
        int16_t dist = chebyshev_dist((int16_t)Unit[u].x, (int16_t)Unit[u].y,
                                      (int16_t)Colony[i].x, (int16_t)Colony[i].y);
        if (dist < best_dist) {
          best_dist = dist;
          best_cx = (int16_t)Colony[i].x;
          best_cy = (int16_t)Colony[i].y;
        }
      }
    }
    out->dist_to_nearest_colony = best_dist;
    if (best_cx >= 0 && best_dist > 0) {
      out->dir_to_nearest_colony = (int8_t)dir_toward((int16_t)Unit[u].x, (int16_t)Unit[u].y, best_cx, best_cy);
    }
  }

  /* Direction toward nearest high-seas column (x <= 2 or x >= map_size_x - 3) */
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
    if ((flags & 0x08U) == 0U) out->unit_can_road = 1; /* Bit 3 = road */
    if ((flags & 0x04U) == 0U) out->unit_can_plow = 1; /* Bit 2 = plowed */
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

      /* Avoid stepping into foreign units/colonies/villages in basic navigation */
      if (foreign_col >= 0 && foreign_col != (int16_t)eng->player_nation) continue;
      if (native_vil >= 0) continue;
      if (tile_u_owner >= 0 && tile_u_owner != (int16_t)eng->player_nation) continue;

      if (is_ship(Unit[u].type)) {
        if (nx_ocean || (foreign_col == (int16_t)eng->player_nation)) {
          out->dir_move_score[d] = (foreign_col == (int16_t)eng->player_nation) ? 25 : 10;
        } else if (out->unit_has_passengers) {
          /* Moving ship into land triggers Make Landfall prompt! */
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
 * 3. UI-Legal Input Dispatcher (drives REAL seg001 / ovl_08 / ovl_18 code!)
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
      found_colony(eng->pending_found_u); /* REAL ovl_08.c::found_colony()! */
      if (colony_count > before) {
        ++eng->stats.colonies_founded;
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
        /* Disembark all land passengers stacked with the ship onto the land tile */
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

  /* ---- Modal: Colony View (Escape closes safely back to Map) ---- */
  if (eng->screen == COL_SCREEN_COLONY_VIEW) {
    if (ev->kind == COL_INPUT_ESCAPE || ev->kind == COL_INPUT_ENTER) {
      eng->screen = COL_SCREEN_MAP;
      select_next_unit(eng);
    }
    return 0;
  }

  /* ---- Modal: Generic Dialog ---- */
  if (eng->screen == COL_SCREEN_DIALOG) {
    eng->screen = COL_SCREEN_MAP;
    return 0;
  }

  /* ---- Europe Harbor Screen ---- */
  if (eng->screen == COL_SCREEN_EUROPE) {
    if (u >= 0 && u < (int16_t)unit_count) {
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'u') {
        if (unload_best_cargo(u, 1) == 0) ++eng->stats.cargo_unloads;
        return 0;
      }
      if (ev->kind == COL_INPUT_KEY_CHAR && ev->key_char == 'l') {
        /* Buy 100 Tools in Europe if affordable */
        extern void ovl_04_thunk_1B42(int16_t, int16_t, int16_t, int16_t);
        ovl_04_thunk_1B42(u, CARGO_TOOLS, 1, 0);
        ++eng->stats.cargo_loads;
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

  /* Movement input (directions 0..7) */
  if (ev->kind == COL_INPUT_MOVE_DIR && ev->dir >= 0 && ev->dir < 8) {
    int16_t nx = (int16_t)((int16_t)Unit[u].x + x_offsets[ev->dir]);
    int16_t ny = (int16_t)((int16_t)Unit[u].y + y_offsets[ev->dir]);
    if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) != 0) {
      int nx_ocean = (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0);
      int16_t col_at = find_owned_colony_at(eng->player_nation, (uint8_t)nx, (uint8_t)ny);

      if (is_ship(Unit[u].type)) {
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
          /* Sailing onto high seas (terrain == 26) departs for Europe! */
          if (get_terrain_type_ex((uint8_t)nx, (uint8_t)ny) == 26 && Unit[u].holds_occupied > 0) {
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
    eng->unit_acted[u] = 1;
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

      case 'u': /* Unload best cargo at colony or Europe (REAL ovl_08.c!) */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0) {
          if (unload_best_cargo(u, 1) == 0) ++eng->stats.cargo_unloads;
        } else {
          int16_t col = find_owned_colony_at(eng->player_nation, Unit[u].x, Unit[u].y);
          if (col >= 0) {
            select_colony((uint8_t)col);
            if (unload_best_cargo(u, 0) == 0) ++eng->stats.cargo_unloads;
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
            advance_trade_route(u, 1); /* REAL ovl_08.c::advance_trade_route()! */
            ++eng->stats.route_steps;
          }
        }
        break;

      case 'e': /* Sail from Europe harbor */
        if (unit_at_route_destination(u, TR_DEST_EUROPE) != 0) {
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

  /* Mouse clicks on map safely advance unit focus */
  if (ev->kind == COL_INPUT_CLICK) {
    eng->unit_acted[u] = 1;
    select_next_unit(eng);
    if (eng->selected_unit < 0) end_turn_and_tick(eng);
  }
  return 0;
}

/* ============================================================================
 * 4. Strict Game-State Invariant Checker & FNV-1a State Checksum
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

  /* Verify every unit's bounds, cargo holds, and doubly-linked stack symmetry */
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

  /* Verify every colony sits on land with valid population & non-negative stocks */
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

  /* Verify trade routes have valid stop counts */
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
  h = fnv1a_u16(h, turn);
  h = fnv1a_u16(h, year);
  h = fnv1a_u32(h, (uint32_t)tr_get_nation_treasury(eng->player_nation));
  h = fnv1a_u16(h, colony_count);
  h = fnv1a_u16(h, unit_count);
  h = fnv1a_u16(h, (uint16_t)tr_get_route_count());

  for (i = 0; i < colony_count; ++i) {
    h = fnv1a_byte(h, Colony[i].x);
    h = fnv1a_byte(h, Colony[i].y);
    h = fnv1a_byte(h, Colony[i].nation);
    h = fnv1a_byte(h, (uint8_t)Colony[i].population);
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
