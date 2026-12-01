/* Comprehensive native 64-bit C game-logic test suite for Sid Meier's
 * Colonization trade routes, cargo holds, ocean transit, and nation census.
 *
 * Executes REAL decompiled C code from:
 *   - src/overlays/ovl_08.c (trade route execution, cargo helpers, ocean travel, census)
 *   - src/overlays/ovl_18.c (trade route CRUD, stop compaction, accessibility)
 *   - src/resident/seg001.c (map layers, tile ownership, unit stacks, field15 nibbles)
 *
 * Includes BOTH baseline behavioral verification AND before-and-after
 * reproductions of real verified bugs in original 1994 VICEROY.EXE.
 */
#include <stdio.h>
#include "trade_route_harness.h"

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "    FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    return 1; \
  } \
} while (0)

#define ASSERT_EQ(actual, expected, msg) do { \
  long long _a = (long long)(actual); \
  long long _e = (long long)(expected); \
  if (_a != _e) { \
    fprintf(stderr, "    FAIL [%s:%d]: %s (got %lld, expected %lld)\n", \
            __FILE__, __LINE__, msg, _a, _e); \
    return 1; \
  } \
} while (0)

#define RUN_TEST(fn) do { \
  int _rc; \
  ++g_tests_run; \
  tr_reset(); \
  _rc = fn(); \
  if (_rc == 0) { \
    ++g_tests_passed; \
    printf("  [PASS] %s\n", #fn); \
  } else { \
    ++g_tests_failed; \
    printf("  [FAIL] %s\n", #fn); \
  } \
} while (0)

/* ============================================================================
 * A. Trade-Route Data Model & ovl_18.c CRUD
 * ============================================================================ */

static int test_route_stop_cargo_nibble_packing(void) {
  int16_t unloads[6] = { CARGO_SUGAR, CARGO_TOBACCO, CARGO_COTTON, CARGO_FURS, CARGO_SILVER, CARGO_COATS };
  int16_t loads[6]   = { CARGO_FOOD, CARGO_LUMBER, CARGO_ORE, CARGO_TOOLS, CARGO_MUSKETS, CARGO_RUM };
  int16_t r = tr_create_route("Full Cargo Pack", 1);
  int i;

  ASSERT_EQ(r, 0, "first route has index 0");
  ASSERT_EQ(tr_add_stop(r, 1, unloads, 6, loads, 6), 0, "added stop 0");

  select_trade_route_record(r);
  select_trade_route_stop(0);
  ASSERT_EQ(get_stop_cargo_count(0), 6, "unload count == 6");
  ASSERT_EQ(get_stop_cargo_count(1), 6, "load count == 6");

  for (i = 0; i < 6; ++i) {
    ASSERT_EQ(get_stop_cargo_type((int16_t)i), unloads[i], "unload slot nibble roundtrip");
    ASSERT_EQ(get_stop_cargo_type((int16_t)(i + 6)), loads[i], "load slot nibble roundtrip");
  }

  /* set_stop_colony must reset both load and unload counts to 0 */
  set_stop_colony(TR_DEST_EUROPE);
  ASSERT_EQ(tr_get_route_stop_dest(r, 0), TR_DEST_EUROPE, "stop colony updated to Europe");
  ASSERT_EQ(get_stop_cargo_count(0), 0, "set_stop_colony clears unload count");
  ASSERT_EQ(get_stop_cargo_count(1), 0, "set_stop_colony clears load count");
  return 0;
}

static int test_colony_accessibility_land_and_sea(void) {
  int16_t col_a, col_b, col_inland, col_other_cont, col_foreign;
  int16_t wagon, ship, ship_in_europe;

  tr_set_active_nation(3); /* Dutch */
  col_a          = tr_add_colony("Port Alpha",  3, 20, 20, 4, 1); /* coastal, reg 4 */
  col_b          = tr_add_colony("Port Beta",   3, 24, 20, 4, 1); /* coastal, reg 4 */
  col_inland     = tr_add_colony("Inland Town", 3, 22, 22, 4, 0); /* inland,  reg 4 */
  col_other_cont = tr_add_colony("Far Island",  3, 40, 20, 9, 1); /* coastal, reg 9 */
  col_foreign    = tr_add_colony("French Fort", 1, 26, 20, 4, 1); /* foreign, reg 4 */

  wagon          = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  ship           = tr_spawn_unit(TR_UNIT_CARAVEL,     3, 19, 21); /* coastal ocean */
  ship_in_europe = tr_spawn_unit(TR_UNIT_GALLEON,     3, (uint8_t)(236 + 3), (uint8_t)(236 + 3));

  /* unit < 0 wildcard: any owned colony or Europe is accessible, foreign is not */
  ASSERT_EQ(is_trade_colony_accessible(col_a, -1), 1, "owned colony accessible with unit=-1");
  ASSERT_EQ(is_trade_colony_accessible(col_foreign, -1), 0, "foreign colony rejected");
  ASSERT_EQ(is_trade_colony_accessible(TR_DEST_EUROPE, -1), 1, "Europe accessible with unit=-1");

  /* Land wagon: same continent only (both coastal and inland), never other continent */
  ASSERT_EQ(is_trade_colony_accessible(col_b, wagon), 1, "wagon reaches same-continent coastal colony");
  ASSERT_EQ(is_trade_colony_accessible(col_inland, wagon), 1, "wagon reaches same-continent inland colony");
  ASSERT_EQ(is_trade_colony_accessible(col_other_cont, wagon), 0, "wagon cannot reach other continent");
  ASSERT_EQ(is_trade_colony_accessible(col_foreign, wagon), 0, "wagon cannot reach foreign colony");

  /* Ship: reaches coastal colonies in same ocean + Europe, never inland colonies */
  ASSERT_EQ(is_trade_colony_accessible(col_a, ship), 1, "ship reaches coastal colony A");
  ASSERT_EQ(is_trade_colony_accessible(col_other_cont, ship), 1, "ship reaches distant coastal colony");
  ASSERT_EQ(is_trade_colony_accessible(col_inland, ship), 0, "ship cannot reach inland colony");
  ASSERT_EQ(is_trade_colony_accessible(TR_DEST_EUROPE, ship), 1, "ship in ocean region 1 reaches Europe");
  ASSERT_EQ(is_trade_colony_accessible(col_a, ship_in_europe), 1, "ship in Europe reaches coastal colony");
  ASSERT_EQ(is_trade_colony_accessible(TR_DEST_EUROPE, ship_in_europe), 1, "ship in Europe reaches Europe");
  return 0;
}

static int test_remove_trade_route_stop_compaction_and_units(void) {
  int16_t c0, c1, c2, r, u_stop0, u_stop1, u_stop2, u_other_route, u_foreign, u_noncargo;

  tr_set_active_nation(3);
  c0 = tr_add_colony("Alpha", 3, 20, 20, 4, 1);
  c1 = tr_add_colony("Beta",  3, 24, 20, 4, 1);
  c2 = tr_add_colony("Gamma", 3, 28, 20, 4, 1);

  r = tr_create_route("Three Stop", 0);
  tr_add_stop(r, c0, 0, 0, 0, 0);
  tr_add_stop(r, c1, 0, 0, 0, 0);
  tr_add_stop(r, c2, 0, 0, 0, 0);
  tr_create_route("Other Route", 0);

  u_stop0       = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_stop1       = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_stop2       = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_other_route = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_foreign     = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 1, 20, 20);
  u_noncargo    = tr_spawn_unit(TR_UNIT_SOLDIER,     3, 20, 20);

  tr_assign_unit_route(u_stop0, 0, 0);
  tr_assign_unit_route(u_stop1, 0, 1);
  tr_assign_unit_route(u_stop2, 0, 2);
  tr_assign_unit_route(u_other_route, 1, 2);
  tr_assign_unit_route(u_foreign, 0, 2);
  set_unit_field15_lo(u_noncargo, 0);
  set_unit_field15_hi(u_noncargo, 2);

  /* Remove middle stop (index 1 -> c1) */
  select_trade_route_record(r);
  remove_trade_route_stop(1);

  ASSERT_EQ(tr_get_route_stop_count(r), 2, "stop_count decremented 3 -> 2");
  ASSERT_EQ(tr_get_route_stop_dest(r, 0), c0, "stop 0 remains c0");
  ASSERT_EQ(tr_get_route_stop_dest(r, 1), c2, "stop 1 compacted from c2");

  ASSERT_EQ(get_unit_field15_hi(u_stop0), 0, "unit at stop 0 unchanged");
  ASSERT_EQ(get_unit_field15_hi(u_stop1), 0, "unit at removed stop 1 decremented to 0");
  ASSERT_EQ(get_unit_field15_hi(u_stop2), 1, "unit at stop 2 decremented to 1");
  ASSERT_EQ(get_unit_field15_hi(u_other_route), 2, "unit on other route untouched");
  ASSERT_EQ(get_unit_field15_hi(u_foreign), 2, "foreign unit untouched");
  ASSERT_EQ(get_unit_field15_hi(u_noncargo), 2, "non-cargo unit untouched");

  /* Remove stop 0: unit already at stop 0 must clamp to 0 (not -1!) */
  remove_trade_route_stop(0);
  ASSERT_EQ(tr_get_route_stop_count(r), 1, "stop_count decremented 2 -> 1");
  ASSERT_EQ(get_unit_field15_hi(u_stop0), 0, "stop 0 clamped at 0");
  ASSERT_EQ(get_unit_field15_hi(u_stop2), 0, "stop 1 decremented to 0");
  return 0;
}

/* ============================================================================
 * B. Automated Land & Coastal Trade Route Execution (ovl_08.c)
 * ============================================================================ */

static int test_land_wagon_full_two_stop_cycle(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t load_sugar[1] = { CARGO_SUGAR };
  int16_t unload_sugar[1] = { CARGO_SUGAR };
  int steps;

  tr_set_active_nation(3);
  /* Place col_a & col_b on real connected land tiles of region 10 (identical in MEMDUMP & synthetic) */
  col_a = tr_add_colony("Sugar Mill", 3, 50, 44, 10, 0);
  col_b = tr_add_colony("Rum Port",   3, 52, 44, 10, 1);
  tr_set_colony_stock(col_a, CARGO_SUGAR, 80);
  tr_set_colony_stock(col_b, CARGO_SUGAR, 0);

  r = tr_create_route("Sugar Express", 0);
  tr_add_stop(r, col_a, 0, 0, load_sugar, 1);
  tr_add_stop(r, col_b, unload_sugar, 1, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 50, 44);
  tr_assign_unit_route(wagon, r, 0);

  /* Step 1: at col_a, loads 80 Sugar and advances stop 0 -> 1 */
  active_unit = wagon;
  advance_trade_route(wagon, 0);
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_SUGAR), 0, "col_a emptied of 80 Sugar");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 80, "wagon holds 80 Sugar");
  ASSERT_EQ(get_unit_field15_hi(wagon), 1, "stop advanced to 1 (col_b)");
  ASSERT_EQ(tr_spies.colony_loads, 1, "1 colony load recorded");

  /* Travel from (50,44) to (52,44) using REAL ovl_19 pathfinding + REAL ovl_07 movement! */
  steps = tr_run_unit_until_stop_changes(wagon, 10);
  ASSERT_TRUE(steps > 0, "wagon reached col_b and completed stop 1");
  ASSERT_EQ(Unit[wagon].x, 52, "wagon arrived at col_b x");
  ASSERT_EQ(Unit[wagon].y, 44, "wagon arrived at col_b y");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 0, "wagon unloaded all Sugar");
  ASSERT_EQ(Unit[wagon].holds_occupied, 0, "wagon holds empty");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 80, "col_b received exact 80 Sugar");
  ASSERT_EQ(get_unit_field15_hi(wagon), 0, "stop wrapped back to 0 (col_a)");
  ASSERT_EQ(tr_spies.colony_unloads, 1, "1 colony unload recorded");
  return 0;
}

static int test_three_stop_ship_cargo_priority_sorting(void) {
  int16_t col_a, col_b, col_c, r, ship;
  int16_t loads_a[3]   = { CARGO_FOOD, CARGO_SUGAR, CARGO_SILVER };
  int16_t unloads_b[2] = { CARGO_SILVER, CARGO_SUGAR };
  int16_t loads_b[1]   = { CARGO_RUM };
  int16_t unloads_c[1] = { CARGO_RUM };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Mining Bay",  3, 20, 20, 4, 1);
  col_b = tr_add_colony("Distillery",  3, 25, 20, 5, 1);
  col_c = tr_add_colony("Trade Hub",   3, 25, 25, 6, 1);

  /* Prices: Food=1, Sugar=5, Silver=19.
   * Stocks: Food=90 (score 90), Sugar=70 (score 350), Silver=60 (score 1140).
   * Caravel has 2 holds -> MUST pick Silver (1140) first, then Sugar (350), skipping Food (90)! */
  tr_set_colony_stock(col_a, CARGO_FOOD,   90);
  tr_set_colony_stock(col_a, CARGO_SUGAR,  70);
  tr_set_colony_stock(col_a, CARGO_SILVER, 60);
  tr_set_colony_stock(col_b, CARGO_RUM,    45);

  r = tr_create_route("Triangle Sea", 1);
  tr_add_stop(r, col_a, 0, 0, loads_a, 3);
  tr_add_stop(r, col_b, unloads_b, 2, loads_b, 1);
  tr_add_stop(r, col_c, unloads_c, 1, 0, 0);

  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, 20, 20); /* capacity 2 */
  tr_assign_unit_route(ship, r, 0);

  /* Stop 0 at col_a: loads Silver (60) and Sugar (70), leaves Food (90) */
  active_unit = ship;
  advance_trade_route(ship, 0);
  ASSERT_EQ(Unit[ship].holds_occupied, 2, "caravel filled both holds");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_SILVER), 60, "picked highest-score Silver");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_SUGAR), 70, "picked second-highest Sugar");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_FOOD), 0, "skipped lowest-score Food");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_FOOD), 90, "Food left untouched in col_a");
  ASSERT_EQ(get_unit_field15_hi(ship), 1, "advanced to stop 1 (col_b)");

  /* Sail to col_b: unloads Silver & Sugar, loads 45 Rum */
  ASSERT_TRUE(tr_run_unit_until_stop_changes(ship, 15) > 0, "reached col_b");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SILVER), 60, "col_b received 60 Silver");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 70, "col_b received 70 Sugar");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_RUM), 45, "ship loaded 45 Rum at col_b");
  ASSERT_EQ(get_unit_field15_hi(ship), 2, "advanced to stop 2 (col_c)");

  /* Sail to col_c: unloads 45 Rum, wraps back to stop 0 */
  ASSERT_TRUE(tr_run_unit_until_stop_changes(ship, 15) > 0, "reached col_c");
  ASSERT_EQ(tr_get_colony_stock(col_c, CARGO_RUM), 45, "col_c received 45 Rum");
  ASSERT_EQ(Unit[ship].holds_occupied, 0, "ship empty after stop 2");
  ASSERT_EQ(get_unit_field15_hi(ship), 0, "wrapped back to stop 0");
  return 0;
}

static int test_multi_hold_load_and_unload_same_commodity(void) {
  int16_t col_a, col_b, r, galleon;
  int16_t sugar[1] = { CARGO_SUGAR };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Plantation", 3, 20, 20, 4, 1);
  col_b = tr_add_colony("Warehouse",  3, 22, 20, 4, 1);
  tr_set_colony_warehouse_tier(col_b, 2); /* 300-ton Warehouse Expansion */
  tr_set_colony_stock(col_a, CARGO_SUGAR, 250);
  tr_set_colony_stock(col_b, CARGO_SUGAR, 0);

  r = tr_create_route("Bulk Sugar", 1);
  tr_add_stop(r, col_a, 0, 0, sugar, 1);
  tr_add_stop(r, col_b, sugar, 1, 0, 0);

  /* Galleon has 6 holds; 250 Sugar should fill 3 holds (100+100+50) in ONE stop */
  galleon = tr_spawn_unit(TR_UNIT_GALLEON, 3, 20, 20);
  tr_assign_unit_route(galleon, r, 0);

  active_unit = galleon;
  advance_trade_route(galleon, 0);
  ASSERT_EQ(Unit[galleon].holds_occupied, 3, "galleon loaded 3 holds (100+100+50)");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_SUGAR), 250, "all 250 Sugar loaded");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_SUGAR), 0, "col_a Sugar completely drained");

  /* Move to col_b and verify ALL 3 holds of Sugar unload in ONE stop */
  ASSERT_TRUE(tr_run_unit_until_stop_changes(galleon, 10) > 0, "reached col_b");
  ASSERT_EQ(Unit[galleon].holds_occupied, 0, "all 3 holds unloaded in single stop");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 250, "col_b received all 250 Sugar");
  ASSERT_EQ(tr_spies.colony_unloads, 3, "3 unload transfers performed in loop");
  return 0;
}

static int test_same_destination_loop_warning(void) {
  int16_t col_a, r, wagon;

  tr_set_active_nation(3);
  col_a = tr_add_colony("Loop City", 3, 20, 20, 4, 0);
  r = tr_create_route("Bad Loop", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);

  ASSERT_EQ(tr_spies.loop_warnings, 1, "same-destination route triggers route_loop_status_key warning");
  ASSERT_EQ(get_unit_field15_hi(wagon), 1, "stop still incremented");
  return 0;
}

static int test_non_order_2_guard_and_blocked_goto_preservation(void) {
  int16_t col_a, col_b, r, wagon, normal_unit;

  tr_set_active_nation(3);
  col_a = tr_add_colony("Start", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("End",   3, 25, 20, 4, 0);
  r = tr_create_route("Blocked Test", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);
  tr_add_stop(r, col_b, 0, 0, 0, 0);

  /* Non-order-2 unit passed to advance_trade_route gets order cleared to 0 */
  normal_unit = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  Unit[normal_unit].order = 6; /* goto */
  advance_trade_route(normal_unit, 0);
  ASSERT_EQ(Unit[normal_unit].order, 0, "advance_trade_route resets non-order-2 unit to 0");

  /* When pathfinder returns dir == 8 (temporarily blocked), trade route (order=2)
   * preserves order=2 while normal goto (order=6) cancels to order=0! */
  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 21, 20);
  tr_assign_unit_route(wagon, r, 1);
  Unit[wagon].goto_x = 25;
  Unit[wagon].goto_y = 20;
  tr_spies.force_goto_dir = 8;
  advance_goto_order(wagon);
  ASSERT_EQ(Unit[wagon].order, 2, "dir==8 preserves order==2 on trade-route unit");

  Unit[normal_unit].order = 6;
  Unit[normal_unit].goto_x = 25;
  Unit[normal_unit].goto_y = 20;
  advance_goto_order(normal_unit);
  ASSERT_EQ(Unit[normal_unit].order, 0, "dir==8 clears order==6 on normal goto unit");
  return 0;
}

/* ============================================================================
 * C. Transatlantic Europe Trade Routes & Ocean Travel (ovl_08.c)
 * ============================================================================ */

static int test_europe_destination_coord_check_all_nations(void) {
  int n;
  for (n = 0; n < 4; ++n) {
    int16_t u = tr_spawn_unit(TR_UNIT_CARAVEL, (uint8_t)n, (uint8_t)(236 + n), (uint8_t)(236 + n));
    ASSERT_EQ(unit_at_route_destination(u, TR_DEST_EUROPE), 1, "unit at 236+nation is in Europe");
    Unit[u].x = 20;
    Unit[u].y = 20;
    ASSERT_EQ(unit_at_route_destination(u, TR_DEST_EUROPE), 0, "on-map unit is not in Europe");
  }
  return 0;
}

static int test_find_ocean_exit_skips_enemy_occupied_high_seas(void) {
  int16_t ship, enemy;

  tr_set_active_nation(3);
  /* Place Dutch ship at (53, 30), just 2 tiles west of high seas column 55 */
  ship = tr_spawn_unit(TR_UNIT_GALLEON, 3, 53, 30);
  Unit[ship].order = 2;

  /* Block (55, 28..32) with Spanish warships so find_ocean_exit must choose another high-seas tile */
  enemy = tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 30);
  (void)enemy;
  tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 29);
  tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 31);
  tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 28);
  tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 32);

  find_ocean_exit(ship);
  ASSERT_EQ(get_terrain_type_ex(Unit[ship].goto_x, Unit[ship].goto_y), 26,
            "chosen exit is high seas (terrain 26)");
  ASSERT_TRUE(get_colony_owner_at_tile(Unit[ship].goto_x, Unit[ship].goto_y) < 0,
              "chosen high-seas exit is not enemy-occupied");
  ASSERT_EQ(Unit[ship].order, 2, "find_ocean_exit preserves order==2 for trade routes");
  ASSERT_EQ(Unit[ship].sprite, 69, "find_ocean_exit sets outbound sail sprite 69");
  return 0;
}

static int test_full_transatlantic_europe_roundtrip(void) {
  int16_t col_port, r, galleon;
  int16_t port_unloads[1] = { CARGO_TOOLS };
  int16_t port_loads[2]   = { CARGO_SILVER, CARGO_COATS };
  int16_t eur_unloads[2]  = { CARGO_SILVER, CARGO_COATS };
  int16_t eur_loads[1]    = { CARGO_TOOLS };
  int step;

  tr_set_active_nation(3);
  tr_set_player_control(3, 0); /* human */
  tr_set_nation_treasury(3, 500);
  tr_set_nation_tax_rate(3, 10); /* 10% royal tax */

  /* Coastal colony near eastern high seas (x=51, high seas at x=55) */
  col_port = tr_add_colony("New Amsterdam", 3, 51, 30, 8, 1);
  tr_set_colony_stock(col_port, CARGO_SILVER, 50); /* price 19 -> gross 950, tax 95, net 855 */
  tr_set_colony_stock(col_port, CARGO_COATS,  40); /* price 13 -> gross 520, tax 52, net 468 */
  tr_set_colony_stock(col_port, CARGO_TOOLS,   0);

  r = tr_create_route("Europe Run", 1);
  tr_add_stop(r, col_port,       port_unloads, 1, port_loads, 2);
  tr_add_stop(r, TR_DEST_EUROPE, eur_unloads,  2, eur_loads,  1);

  galleon = tr_spawn_unit(TR_UNIT_GALLEON, 3, 51, 30);
  tr_assign_unit_route(galleon, r, 0);

  /* 1. Stop 0 at home port: loads 50 Silver + 40 Coats, advances stop -> 1 (Europe) */
  active_unit = galleon;
  advance_trade_route(galleon, 0);
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_SILVER), 50, "loaded 50 Silver");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_COATS),  40, "loaded 40 Coats");
  ASSERT_EQ(get_unit_field15_hi(galleon), 1, "stop advanced to Europe (1)");

  /* 2. Sail east to high seas; on entering terrain 26, advance_goto_order calls depart_for_europe! */
  for (step = 0; step < 10; ++step) {
    advance_trade_route(galleon, (step == 0) ? 1 : 0);
    if (Unit[galleon].x == (uint8_t)(3 - 12)) break; /* outbound transit slot (-12 + nation) */
  }
  ASSERT_EQ(Unit[galleon].x, (uint8_t)(3 - 12), "ship entered outbound Europe transit lane");
  ASSERT_EQ(Unit[galleon].order, 2, "ship kept trade-route order during departure");

  /* 3. Tick ocean transit turns until ship arrives in Europe (-20 + nation = 239) */
  process_ocean_travel(); /* -12 -> -16 */
  process_ocean_travel(); /* -16 -> -20 (Europe!) */
  ASSERT_EQ(unit_at_route_destination(galleon, TR_DEST_EUROPE), 1, "ship arrived in Europe");

  /* 4. Execute Europe stop: sells Silver (net 855) + Coats (net 468), buys 100 Tools (price 1+1=2 -> cost 200) */
  advance_trade_route(galleon, 0);
  ASSERT_EQ(tr_spies.europe_sells, 2, "sold 2 holds in Europe");
  ASSERT_EQ(tr_spies.europe_buys,  1, "bought 1 hold of Tools in Europe");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_SILVER), 0, "Silver sold");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_COATS),  0, "Coats sold");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_TOOLS), 100, "bought 100 Tools in Europe");
  /* Treasury: 500 + 855 + 468 - 200 = 1623 */
  ASSERT_EQ(tr_get_nation_treasury(3), 1623, "exact Europe treasury after 10% tax and purchase");
  ASSERT_EQ(get_unit_field15_hi(galleon), 0, "stop wrapped back to col_port (0)");

  /* 5. Next advance_trade_route departs Europe (-24 + nation) */
  advance_trade_route(galleon, 0);
  ASSERT_EQ(Unit[galleon].x, (uint8_t)(3 - 24), "ship departed Europe on return lane (-24)");

  /* 6. Tick ocean travel: (-24 -> -28), (-28 -> -32 -> land_arrived_ships -> high seas!) */
  process_ocean_travel();
  process_ocean_travel();
  ASSERT_EQ(get_terrain_type_ex(Unit[galleon].x, Unit[galleon].y), 26, "ship landed back on high seas");

  /* 7. Sail back into col_port and unload 100 Tools! */
  ASSERT_TRUE(tr_run_unit_until_stop_changes(galleon, 15) > 0, "returned to col_port and unloaded");
  ASSERT_EQ(tr_get_colony_stock(col_port, CARGO_TOOLS), 100, "col_port received 100 Tools from Europe");
  ASSERT_EQ(tr_unit_cargo_total(galleon, CARGO_TOOLS), 0, "galleon unloaded all Tools");
  return 0;
}

static int test_land_returning_ship_avoids_enemy_blockade(void) {
  int16_t ship;

  tr_set_active_nation(3);
  /* Returning ship targeting (55, 30), currently in arrived queue (-32 + 3) */
  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, (uint8_t)(3 - 32), (uint8_t)(3 - 32));
  Unit[ship].goto_x = 55;
  Unit[ship].goto_y = 30;

  /* Place enemy Frigate right on (55, 30) */
  tr_spawn_unit(TR_UNIT_FRIGATE, 2, 55, 30);

  land_arrived_ships();
  ASSERT_EQ(get_terrain_type_ex(Unit[ship].x, Unit[ship].y), 26, "landed on high-seas tile");
  ASSERT_TRUE(Unit[ship].x != 55 || Unit[ship].y != 30, "avoided enemy-occupied (55,30)");
  return 0;
}

static int test_ocean_travel_duration_and_magellan_flag(void) {
  int16_t ship;
  extern uint8_t census_ship_count[];

  tr_set_active_nation(3);
  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, 55, 30);
  census_ship_count[3] = 4;
  tr_spies.force_random_roll = 95; /* >= 90 triggers storm delay (duration=2) */

  ASSERT_EQ(choose_ocean_travel_duration(ship, 55, 30), 2, "high roll with >=3 ships gives duration 2");

  /* With Ferdinand Magellan (nation bit flag 5), storm delay is suppressed! */
  Nation[3].father_flag_bytes[0] = (1U << 5);
  ASSERT_EQ(choose_ocean_travel_duration(ship, 55, 30), 1, "Magellan suppresses crossing delay to 1");
  return 0;
}

static int test_treasure_train_cash_in_tax_cap(void) {
  int16_t treasure;

  tr_set_active_nation(3);
  tr_set_nation_treasury(3, 1000);
  tr_set_nation_tax_rate(3, 75); /* > 50% must clamp to 50% for royal treasure transport! */

  /* Treasure unit in Europe arrival queue (-20 + 3), profession = 20 -> 2000 gold */
  treasure = tr_spawn_unit(TR_UNIT_TREASURE, 3, (uint8_t)(3 - 20), (uint8_t)(3 - 20));
  Unit[treasure].profession = 20;

  process_ocean_travel();
  /* 2000 gold with 50% capped tax = 1000 net -> treasury 1000 + 1000 = 2000 */
  ASSERT_EQ(tr_get_nation_treasury(3), 2000, "treasure tax capped at 50% (1000 net added)");
  return 0;
}

/* ============================================================================
 * D. Manual Cargo Helpers (unload_best_cargo & load_best_colony_cargo)
 * ============================================================================ */

static int test_unload_best_cargo_domestic_warehouse_checks(void) {
  int16_t col, ship;

  tr_set_active_nation(3);
  col = tr_add_colony("Small Port", 3, 20, 20, 4, 1);
  tr_set_colony_warehouse_tier(col, 0); /* 100 cap */
  tr_set_colony_stock(col, CARGO_SUGAR, 80);
  tr_set_colony_stock(col, CARGO_FOOD, 90);
  select_colony((uint8_t)col);

  ship = tr_spawn_unit(TR_UNIT_MERCHANTMAN, 3, 20, 20);
  tr_give_unit_cargo(ship, CARGO_SILVER, 100); /* high score -> kept */
  tr_give_unit_cargo(ship, CARGO_SUGAR,   50); /* lower score -> chosen first */

  /* 80 + 50 = 130 > 100 warehouse cap; user cancels (response != 2) */
  tr_spies.warehouse_prompt_response = 0;
  ASSERT_EQ(unload_best_cargo(ship, 0), 1, "cancel on warehouse full returns 1");
  ASSERT_EQ(tr_spies.warehouse_prompts, 1, "warehouse full prompt triggered");
  ASSERT_EQ(tr_get_colony_stock(col, CARGO_SUGAR), 80, "stock unchanged after cancel");

  /* User confirms (response == 2): Sugar unloads to 130 */
  tr_spies.warehouse_prompt_response = 2;
  ASSERT_EQ(unload_best_cargo(ship, 0), 0, "confirm on warehouse full returns 0");
  ASSERT_EQ(tr_get_colony_stock(col, CARGO_SUGAR), 130, "Sugar unloaded after confirmation");

  /* Food (cargo == 0) is exempt from warehouse capacity prompt! */
  tr_reset_spies();
  tr_spies.warehouse_prompt_response = 0;
  tr_give_unit_cargo(ship, CARGO_FOOD, 50);
  ASSERT_EQ(unload_best_cargo(ship, 0), 0, "Food unloads without warehouse prompt");
  ASSERT_EQ(tr_spies.warehouse_prompts, 0, "no warehouse prompt for Food");
  ASSERT_EQ(tr_get_colony_stock(col, CARGO_FOOD), 140, "Food added past 100 cap");
  return 0;
}

static int test_unload_best_cargo_europe_boycott_and_override(void) {
  int16_t ship;

  tr_set_active_nation(3);
  tr_set_nation_treasury(3, 0);
  tr_set_nation_tax_rate(3, 0);
  tr_set_boycott(3, CARGO_SUGAR, 1);

  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, (uint8_t)(236 + 3), (uint8_t)(236 + 3));
  tr_give_unit_cargo(ship, CARGO_SUGAR, 50);

  /* Boycotted + no override -> refused */
  tr_spies.boycott_override_response = 0;
  ASSERT_EQ(unload_best_cargo(ship, 1), 1, "boycotted cargo refused in Europe without override");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_SUGAR), 50, "Sugar still aboard");

  /* Boycotted + override (back taxes paid) -> sold! */
  tr_spies.boycott_override_response = 1;
  ASSERT_EQ(unload_best_cargo(ship, 1), 0, "override permits Europe sale");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_SUGAR), 0, "Sugar sold after override");
  ASSERT_EQ(tr_get_nation_treasury(3), 250, "50 Sugar * 5 = 250 gold");
  return 0;
}

static int test_load_best_colony_cargo_value_and_horse_reserve(void) {
  int16_t col, ship;

  tr_set_active_nation(3);
  col = tr_add_colony("Ranch Port", 3, 20, 20, 4, 1);
  tr_set_colony_stock(col, CARGO_FOOD,   0);
  tr_set_colony_stock(col, CARGO_HORSES, 80); /* < 102 -> weight forced to 0! */
  tr_set_colony_stock(col, CARGO_LUMBER, 50); /* price 1 -> weight 16, score 800 */
  select_colony((uint8_t)col);

  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, 20, 20);
  ASSERT_EQ(load_best_colony_cargo(ship), 0, "loaded best colony cargo");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_LUMBER), 50,
            "picked Lumber over Horses because colony has <102 Horses");
  ASSERT_EQ(tr_get_colony_stock(col, CARGO_HORSES), 80, "80 Horses preserved");

  /* With 150 Horses (>= 102), Horses get normal weight (2<<4=32, score 3200) and cap at 100 */
  tr_set_colony_stock(col, CARGO_HORSES, 150);
  ASSERT_EQ(load_best_colony_cargo(ship), 0, "loaded 100 Horses when stock >= 102");
  ASSERT_EQ(tr_unit_cargo_total(ship, CARGO_HORSES), 100, "loaded max 100 Horses");
  ASSERT_EQ(tr_get_colony_stock(col, CARGO_HORSES), 50, "50 Horses remain");

  /* Caravel is now full (2/2 holds) -> returns 1 and shows message box 21 */
  ASSERT_EQ(load_best_colony_cargo(ship), 1, "full ship refuses load");
  ASSERT_EQ(tr_spies.last_message_box_id, 21, "message box 21 shown for full holds");
  return 0;
}

/* ============================================================================
 * E. [ORIGINAL 1994 VICEROY.EXE BUG REPROS] Before-and-After Characterization
 *    Each test proves a real bug in shipping Colonization! When we patch a bug
 *    later via CASM/C, its corresponding characterization test flips cleanly.
 * ============================================================================ */

/* BUG #1 (ovl_18.c:486, ovl_18.casm +0x06E0):
 * remove_route_record_and_reindex_units calls set_unit_field15_hi (stop index)
 * instead of set_unit_field15_lo (route index) for every unit on routes > removed!
 * Result: units silently switch to the WRONG route (or past trade_route_count!),
 * AND their stop index is corrupted (even >= 4, reading OOB past stops[4]!). */
static int test_bug_repro_01_delete_route_corrupts_higher_route_units(void) {
  int16_t c0, c1, r0, r1, r2, r3, r4, r5;
  int16_t u_deleted, u_on_r2, u_on_r5;

  tr_set_active_nation(3);
  c0 = tr_add_colony("Alpha", 3, 20, 20, 4, 1);
  c1 = tr_add_colony("Beta",  3, 24, 20, 4, 1);

  r0 = tr_create_route("Route 0", 0); tr_add_stop(r0, c0, 0, 0, 0, 0); tr_add_stop(r0, c1, 0, 0, 0, 0);
  r1 = tr_create_route("Route 1", 0); tr_add_stop(r1, c0, 0, 0, 0, 0); tr_add_stop(r1, c1, 0, 0, 0, 0);
  r2 = tr_create_route("Route 2", 0); tr_add_stop(r2, c0, 0, 0, 0, 0); tr_add_stop(r2, c1, 0, 0, 0, 0);
  r3 = tr_create_route("Route 3", 0); tr_add_stop(r3, c0, 0, 0, 0, 0); tr_add_stop(r3, c1, 0, 0, 0, 0);
  r4 = tr_create_route("Route 4", 0); tr_add_stop(r4, c0, 0, 0, 0, 0); tr_add_stop(r4, c1, 0, 0, 0, 0);
  r5 = tr_create_route("Route 5", 0); tr_add_stop(r5, c0, 0, 0, 0, 0); tr_add_stop(r5, c1, 0, 0, 0, 0);

  u_deleted = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_on_r2   = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  u_on_r5   = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);

  tr_assign_unit_route(u_deleted, r0, 1);
  tr_assign_unit_route(u_on_r2,   r2, 0); /* route 2, stop 0 */
  tr_assign_unit_route(u_on_r5,   r5, 1); /* route 5, stop 1 */

  remove_route_record_and_reindex_units(r0);

  ASSERT_EQ(tr_get_route_count(), 5, "trade_route_count compacted 6 -> 5");
  ASSERT_EQ(Unit[u_deleted].order, 0, "unit on deleted route properly cleared to order 0");

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_DELETE_REINDEX)
  ASSERT_EQ(get_unit_field15_lo(u_on_r2), 1,
            "[PATCHED] u_on_r2 route index properly decremented 2 -> 1");
  ASSERT_EQ(get_unit_field15_hi(u_on_r2), 0,
            "[PATCHED] u_on_r2 stop index preserved at 0");
  ASSERT_EQ(get_unit_field15_lo(u_on_r5), 4,
            "[PATCHED] u_on_r5 route index properly decremented 5 -> 4");
  ASSERT_EQ(get_unit_field15_hi(u_on_r5), 1,
            "[PATCHED] u_on_r5 stop index preserved at 1");
#else
  /* ORIGINAL BUG VERIFIED:
   * Intended: u_on_r2 -> route=1, stop=0; u_on_r5 -> route=4, stop=1.
   * Actual in 1994 VICEROY.EXE: route index NEVER decremented, stop index clobbered with route-1! */
  ASSERT_EQ(get_unit_field15_lo(u_on_r2), 2,
            "[ORIGINAL BUG] u_on_r2 route index stuck at 2 instead of 1");
  ASSERT_EQ(get_unit_field15_hi(u_on_r2), 1,
            "[ORIGINAL BUG] u_on_r2 stop index clobbered from 0 to 1");
  ASSERT_EQ(get_unit_field15_lo(u_on_r5), 5,
            "[ORIGINAL BUG] u_on_r5 route index stuck at 5 (>= trade_route_count 5!)");
  ASSERT_EQ(get_unit_field15_hi(u_on_r5), 4,
            "[ORIGINAL BUG] u_on_r5 stop index clobbered to 4 (OOB past stops[4]!)");
#endif
  return 0;
}

/* BUG #2 (ovl_08.c:714):
 * Boycotted goods refuse to unload at your OWN DOMESTIC COLONIES because
 * order_cargo_trade_restricted(cargo) runs before checking destination == 0x3E7! */
static int test_bug_repro_02_boycott_blocks_domestic_colony_unload(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t unload_sugar[1] = { CARGO_SUGAR };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Cane Field", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Rum Town",   3, 24, 20, 4, 1);
  tr_set_colony_stock(col_b, CARGO_SUGAR, 0);
  tr_set_boycott(3, CARGO_SUGAR, 1); /* Boycotted in Europe! */

  r = tr_create_route("Domestic Sugar", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);
  tr_add_stop(r, col_b, unload_sugar, 1, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 24, 20); /* already at domestic col_b */
  tr_give_unit_cargo(wagon, CARGO_SUGAR, 100);
  tr_assign_unit_route(wagon, r, 1);

  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT)
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 100,
            "[PATCHED] boycotted Sugar cleanly unloads at domestic colony");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 0,
            "[PATCHED] wagon emptied Sugar at domestic colony");
#else
  /* ORIGINAL BUG VERIFIED: even at a domestic colony, 100 Sugar stays stuck in wagon! */
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 0,
            "[ORIGINAL BUG] boycotted Sugar refused to unload at domestic colony");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 100,
            "[ORIGINAL BUG] wagon left domestic colony still carrying boycotted Sugar");
#endif
  return 0;
}

/* BUG #3 (ovl_08.c:704-714):
 * advance_turn_inner_18772 (select_nation) is ONLY called when destination == 0x3E7,
 * so a foreign nation's boycott bleeds into your domestic route unload! */
static int test_bug_repro_03_stale_nation_boycott_bleeds_into_domestic_route(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t unload_furs[1] = { CARGO_FURS };

  tr_set_active_nation(3); /* Dutch: Furs NOT boycotted */
  tr_set_boycott(3, CARGO_FURS, 0);
  tr_set_boycott(1, CARGO_FURS, 1); /* French: Furs boycotted */
  tr_select_europe_nation(1);       /* Stale nation pointer left on France */

  col_a = tr_add_colony("Trapper", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Tailor",  3, 24, 20, 4, 1);
  tr_set_colony_stock(col_b, CARGO_FURS, 0);

  r = tr_create_route("Dutch Furs", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);
  tr_add_stop(r, col_b, unload_furs, 1, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 24, 20);
  tr_give_unit_cargo(wagon, CARGO_FURS, 80);
  tr_assign_unit_route(wagon, r, 1);

  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT)
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_FURS), 80,
            "[PATCHED] stale foreign boycott no longer blocks Dutch domestic unload");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_FURS), 0,
            "[PATCHED] Dutch wagon unloaded Furs cleanly");
#else
  /* ORIGINAL BUG VERIFIED: French boycott blocked Dutch domestic unload! */
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_FURS), 0,
            "[ORIGINAL BUG] stale foreign nation boycott blocked Dutch domestic unload");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_FURS), 80,
            "[ORIGINAL BUG] Dutch wagon kept Furs due to French boycott");
#endif
  return 0;
}

/* BUG #4 (ovl_08.c:749):
 * scores[cargo] = (int16_t)(weight * stock) wraps modulo 65536!
 * Case A: weight=16, stock=4096 -> 65536 -> wraps to 0 -> wagon leaves EMPTY!
 * Case B: Silver weight=20, stock=3280 -> 65600 -> wraps to 64 < Food score 100 -> picks Food instead of Silver! */
static int test_bug_repro_04_cargo_priority_16bit_multiplication_overflow(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t load_silver[1] = { CARGO_SILVER };
  int16_t load_both[2]   = { CARGO_FOOD, CARGO_SILVER };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Mega Vault", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Port",       3, 24, 20, 4, 1);

  /* Case A: 16 * 4096 == 65536 -> 0 (16-bit wraparound) */
  tr_set_cargo_price(3, CARGO_SILVER, 16);
  tr_set_colony_stock(col_a, CARGO_SILVER, 4096);

  r = tr_create_route("Overflow Zero", 0);
  tr_add_stop(r, col_a, 0, 0, load_silver, 1);
  tr_add_stop(r, col_b, 0, 0, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW)
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SILVER), 200,
            "[PATCHED] saturated 16*4096=32767 loaded full 200 Silver");
#else
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SILVER), 0,
            "[ORIGINAL BUG] 16*4096 wrapped to 0 so wagon left EMPTY with 4096 Silver waiting");
#endif

  /* Case B: Silver 20 * 3280 = 65600 -> wraps to 64; Food 1 * 100 = 100 -> picks Food! */
  tr_set_cargo_price(3, CARGO_SILVER, 20);
  tr_set_colony_stock(col_a, CARGO_SILVER, 3280);
  tr_set_colony_stock(col_a, CARGO_FOOD,   100);

  r = tr_create_route("Overflow Inversion", 0);
  tr_add_stop(r, col_a, 0, 0, load_both, 2);
  tr_add_stop(r, col_b, 0, 0, 0, 0);

  /* Give wagon 1 hold already occupied so it only has room for 1 more hold */
  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_give_unit_cargo(wagon, CARGO_RUM, 100);
  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW)
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SILVER), 100,
            "[PATCHED] saturated Silver (32767) beats Food (100)");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_FOOD), 0,
            "[PATCHED] Food not loaded ahead of Silver");
#else
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_FOOD), 100,
            "[ORIGINAL BUG] wrapped Silver (score 64) lost to Food (score 100)");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SILVER), 0,
            "[ORIGINAL BUG] 3280 tons of Silver ignored due to uint16 wrap");
#endif
  return 0;
}

/* BUG #5 (ovl_08.c:738):
 * advance_trade_route's load loop checks `holds_occupied != capacity`, so a unit
 * with all holds partially filled NEVER tops them off, even though
 * calc_colony_slot_score() & distribute_cargo_to_unit() explicitly allow topping up! */
static int test_bug_repro_05_partial_holds_never_topped_off(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t load_sugar[1] = { CARGO_SUGAR };
  int16_t avail_space = 0;

  tr_set_active_nation(3);
  col_a = tr_add_colony("Cane Depot", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Market",     3, 24, 20, 4, 1);
  tr_set_colony_stock(col_a, CARGO_SUGAR, 60);

  r = tr_create_route("Top-Off Test", 0);
  tr_add_stop(r, col_a, 0, 0, load_sugar, 1);
  tr_add_stop(r, col_b, 0, 0, 0, 0);

  /* Wagon Train (capacity 2) carrying 40 Sugar + 40 Tobacco (2/2 holds occupied, 60 tons free for Sugar!) */
  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_give_unit_cargo(wagon, CARGO_SUGAR,   40);
  tr_give_unit_cargo(wagon, CARGO_TOBACCO, 40);
  ASSERT_EQ(Unit[wagon].holds_occupied, 2, "wagon has 2 partial holds");
  ASSERT_TRUE(calc_colony_slot_score(wagon, CARGO_SUGAR, &avail_space) > 0 && avail_space == 60,
              "seg002 calc_colony_slot_score confirms 60 tons of top-off space for Sugar");

  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL)
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 100,
            "[PATCHED] wagon topped off partial Sugar hold 40 -> 100");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_SUGAR), 0,
            "[PATCHED] all 60 Sugar loaded cleanly");
#else
  /* ORIGINAL BUG VERIFIED: advance_trade_route skipped the load loop completely! */
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 40,
            "[ORIGINAL BUG] wagon refused to top off partial Sugar hold (still 40 instead of 100)");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_SUGAR), 60,
            "[ORIGINAL BUG] all 60 Sugar left sitting in colony");
#endif
  return 0;
}

/* BUG #6 (ovl_08.c:725 + ovl_02.c:3640):
 * Automated domestic route unloading calls ovl_02_thunk_1594 with colony UI closed
 * (DS:0x0890 == 0), bypassing warehouse capacity checks and overflowing a 100-ton
 * warehouse to 180 tons (which spoils at end of turn)! */
static int test_bug_repro_06_auto_route_overflows_colony_warehouse(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t unload_sugar[1] = { CARGO_SUGAR };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Origin",    3, 20, 20, 4, 0);
  col_b = tr_add_colony("Tiny Barn", 3, 24, 20, 4, 1);
  tr_set_colony_warehouse_tier(col_b, 0); /* 100-ton warehouse cap */
  tr_set_colony_stock(col_b, CARGO_SUGAR, 90);

  r = tr_create_route("Overflow Dump", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);
  tr_add_stop(r, col_b, unload_sugar, 1, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 24, 20);
  tr_give_unit_cargo(wagon, CARGO_SUGAR, 90);
  tr_assign_unit_route(wagon, r, 1);
  tr_spies.warehouse_prompt_response = 0; /* would cancel if asked */

  advance_trade_route(wagon, 0);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 100,
            "[PATCHED] smart unload capped at 100-ton warehouse capacity (zero spoilage!)");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 80,
            "[PATCHED] wagon safely retained remaining 80 Sugar in hold");
#else
  /* ORIGINAL BUG VERIFIED: unloaded straight past 100-ton cap to 180 without prompt or cap! */
  ASSERT_EQ(tr_spies.warehouse_prompts, 0, "[ORIGINAL BUG] no warehouse capacity check during auto route");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 180,
            "[ORIGINAL BUG] colony stock overflowed to 180 (> 100 warehouse cap -> spoilage!)");
#endif
  return 0;
}

/* BUG #7 (ovl_18.c:435-463 + ovl_08.c:760):
 * Removing the final remaining stop leaves stop_count == 0 while assigned units
 * keep order == 2, creating a divide-by-zero hazard at `(stop + 1) % stop_count`! */
static int test_bug_repro_07_removing_last_stop_leaves_zero_stop_active_route(void) {
  int16_t col_a, r, wagon;

  tr_set_active_nation(3);
  col_a = tr_add_colony("Solo Stop", 3, 20, 20, 4, 0);
  r = tr_create_route("Single Stop", 0);
  tr_add_stop(r, col_a, 0, 0, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r, 0);

  select_trade_route_record(r);
  remove_trade_route_stop(0);

  ASSERT_EQ(tr_get_route_stop_count(r), 0, "route now has stop_count == 0");
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD)
  ASSERT_EQ(Unit[wagon].order, 0, "[PATCHED] unit order cleared to 0 when last stop removed");
  /* Also verify advance_trade_route is safe even if a stale unit still points at 0-stop route */
  Unit[wagon].order = 2;
  advance_trade_route(wagon, 0);
  ASSERT_EQ(Unit[wagon].order, 0, "[PATCHED] advance_trade_route safely cleared 0-stop route without div-by-0");
#else
  /* ORIGINAL BUG VERIFIED: stop_count is now 0, yet wagon still has order == 2!
   * Calling advance_trade_route(wagon, 0) here would execute `(stop + 1) % 0` -> SIGFPE / DOS INT 0! */
  ASSERT_EQ(Unit[wagon].order, 2, "[ORIGINAL BUG] unit left on active order==2 pointing at 0-stop route");
#endif
  return 0;
}

/* ============================================================================
 * F. Nation Census Verification (rebuild_nation_census in ovl_08.c)
 * ============================================================================ */

static int test_rebuild_nation_census_counts_units_ships_and_colonies(void) {
  uint8_t base_units, base_colonies, base_ships, base_cap;

  tr_set_active_nation(3);
  rebuild_nation_census(3);
  base_units    = tr_census_owned_units(3);
  base_colonies = tr_census_owned_colonies(3);
  base_ships    = tr_census_ship_count(3);
  base_cap      = tr_census_ship_capacity(3);

  /* Add 1 colony, 1 wagon train, 1 Merchantman (4 holds), and 1 Galleon (6 holds) */
  tr_add_colony("Census Harbor", 3, 20, 20, 4, 1);
  tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_spawn_unit(TR_UNIT_MERCHANTMAN, 3, 19, 21);
  tr_spawn_unit(TR_UNIT_GALLEON,     3, 19, 21);

  rebuild_nation_census(3);
  ASSERT_EQ(tr_census_owned_colonies(3), base_colonies + 1, "census counted +1 colony");
  ASSERT_EQ(tr_census_owned_units(3),    base_units + 3,    "census counted +3 units");
  ASSERT_EQ(tr_census_ship_count(3),     base_ships + 2,    "census counted +2 ships");
  ASSERT_EQ(tr_census_ship_capacity(3),  base_cap + 10,     "census added 4+6=10 ship hold capacity");
  return 0;
}

/* ============================================================================
 * G. Extended Trade Routes & Suggest Route (COL_PATCH_TRADE_ROUTES_EXTENDED)
 * ============================================================================ */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
static int test_extended_64_routes_and_cross_boundary_delete(void) {
  int16_t col_a, col_b, wagon, i, r_high;
  int16_t sugar[1] = { CARGO_SUGAR };
  char name[32];

  tr_set_active_nation(3);
  col_a = tr_add_colony("Plantation", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Port Royal", 3, 22, 20, 4, 1);
  tr_set_colony_stock(col_a, CARGO_SUGAR, 100);
  tr_set_colony_stock(col_b, CARGO_SUGAR, 0);

  /* Create 20 routes (> stock 12-route limit!) */
  for (i = 0; i < 20; ++i) {
    snprintf(name, sizeof(name), "Ext Route %d", (int)i);
    int16_t r = tr_create_route(name, 0);
    ASSERT_EQ(r, i, "created extended route index cleanly");
    tr_add_stop(r, col_a, 0, 0, sugar, 1);
    tr_add_stop(r, col_b, sugar, 1, 0, 0);
  }
  ASSERT_EQ(tr_get_route_count(), 20, "20 routes active (> stock 12 limit)");

  /* Assign wagon to route 18 (lives in extended storage beyond DGROUP 0..11) */
  r_high = 18;
  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r_high, 0);
  ASSERT_EQ(get_unit_field15_lo(wagon), 18, "unit remembers route index 18 (>15!)");

  /* Delete route 10 -> shifts route 12 across the 11/12 DGROUP boundary and reindexes 18 -> 17 */
  remove_route_record_and_reindex_units(10);
  ASSERT_EQ(tr_get_route_count(), 19, "route count decremented 20 -> 19");
  ASSERT_EQ(get_unit_field15_lo(wagon), 17, "wagon route index shifted 18 -> 17 across boundary");

  /* Execute wagon on route 17: loads 100 Sugar at col_a, travels to col_b, delivers cleanly */
  ASSERT_TRUE(tr_run_unit_until_stop_changes(wagon, 10) > 0, "wagon loaded at stop 0 on route 17");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_SUGAR), 100, "wagon loaded 100 Sugar on route 17");
  ASSERT_TRUE(tr_run_unit_until_stop_changes(wagon, 10) > 0, "wagon arrived and unloaded at stop 1");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_SUGAR), 100, "Port Royal received 100 Sugar from route 17");
  return 0;
}

static int test_extended_16_commodities_per_stop(void) {
  int16_t col_a, col_b, r, wagon, c;
  int16_t all16[16];

  tr_set_active_nation(3);
  col_a = tr_add_colony("Mega Hub", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Mega Outpost", 3, 21, 20, 4, 1);
  for (c = 0; c < 16; ++c) {
    all16[c] = c;
    tr_set_colony_stock(col_a, c, 0);
    tr_set_colony_stock(col_b, c, 0);
  }
  /* Only commodity #12 (Coats) and #15 (Muskets) are stocked — both sit past stock slot 5! */
  tr_set_colony_stock(col_a, CARGO_COATS, 80);
  tr_set_colony_stock(col_a, CARGO_MUSKETS, 70);

  r = tr_create_route("All-16 Freight", 0);
  tr_add_stop(r, col_a, 0, 0, all16, 16);
  tr_add_stop(r, col_b, all16, 16, 0, 0);

  select_trade_route_record(r);
  select_trade_route_stop(0);
  ASSERT_EQ(get_stop_cargo_count(1), 16, "stop 0 holds all 16 load commodities");
  ASSERT_EQ(ovl18_get_stop_cargo_mask(1), 0xFFFFU, "full 16-bit load_mask set");
  ASSERT_EQ(ovl18_get_stop_cargo_ext(1, 15), 15, "slot 15 is Muskets");

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_COATS), 80, "loaded Coats from slot 12 (>6 cap)");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_MUSKETS), 70, "loaded Muskets from slot 15 (>6 cap)");

  /* Next step moves 1 tile to (21,20) AND immediately unloads on arrival! */
  Unit[wagon].moves_spent = 0;
  advance_trade_route(wagon, 1);
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_COATS), 80, "unloaded Coats from slot 12 on arrival");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_MUSKETS), 70, "unloaded Muskets from slot 15 on arrival");
  return 0;
}

static int test_extended_smart_reserves_and_arrival_exchange(void) {
  int16_t col_a, col_b, r, wagon;
  int16_t essentials[3] = { CARGO_FOOD, CARGO_HORSES, CARGO_TOOLS };

  tr_set_active_nation(3);
  col_a = tr_add_colony("Farmstead", 3, 20, 20, 4, 0);
  col_b = tr_add_colony("Frontier",  3, 21, 20, 4, 1);
  /* Food=80 (surplus 30 above 50 reserve), Horses=50 (0 surplus), Tools=45 (surplus 25 above 20 reserve) */
  tr_set_colony_stock(col_a, CARGO_FOOD, 80);
  tr_set_colony_stock(col_a, CARGO_HORSES, 50);
  tr_set_colony_stock(col_a, CARGO_TOOLS, 45);
  tr_set_colony_stock(col_b, CARGO_FOOD, 0);
  tr_set_colony_stock(col_b, CARGO_TOOLS, 0);

  r = tr_create_route("Supply Line", 0);
  tr_add_stop(r, col_a, 0, 0, essentials, 3);
  tr_add_stop(r, col_b, essentials, 3, 0, 0);

  wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20);
  tr_assign_unit_route(wagon, r, 0);
  advance_trade_route(wagon, 0);
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_FOOD), 50, "Food reserve (50) respected");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_HORSES), 50, "Horses reserve (50) respected");
  ASSERT_EQ(tr_get_colony_stock(col_a, CARGO_TOOLS), 20, "Tools reserve (20) respected");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_FOOD), 30, "loaded exact 30 Food surplus");
  ASSERT_EQ(tr_unit_cargo_total(wagon, CARGO_TOOLS), 25, "loaded exact 25 Tools surplus");
  ASSERT_EQ(get_unit_field15_hi(wagon), 1, "queued stop 1 immediately");

  /* Single step moves wagon (20,20)->(21,20) AND immediately unloads at col_b (no idle turn!) */
  Unit[wagon].moves_spent = 0;
  advance_trade_route(wagon, 1);
  ASSERT_EQ(Unit[wagon].x, 21, "wagon arrived at Frontier");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_FOOD), 30, "unloaded Food immediately on arrival");
  ASSERT_EQ(tr_get_colony_stock(col_b, CARGO_TOOLS), 25, "unloaded Tools immediately on arrival");
  ASSERT_EQ(get_unit_field15_hi(wagon), 0, "stop advanced back to 0 on arrival turn");
  return 0;
}

static int test_extended_suggest_route_factory_and_europe(void) {
  int16_t col_farm, col_mill, r1, r2;
  uint16_t load_mask, unload_mask;

  tr_set_active_nation(3);
  /* Clear any preexisting colonies from snapshot for clean test */
  colony_count = 0;
  col_farm = tr_add_colony("Cane Fields", 3, 20, 20, 4, 0); /* Inland Sugar producer */
  col_mill = tr_add_colony("Rum Harbor",  3, 24, 20, 4, 1); /* Coastal Rum Factory + export port */
  tr_set_colony_stock(col_farm, CARGO_SUGAR, 90);
  tr_set_colony_stock(col_mill, CARGO_SUGAR, 10);
  tr_set_colony_stock(col_mill, CARGO_RUM, 100);
  /* Give Rum Harbor a Rum Factory (building bit 29) */
  Colony[col_mill].buildings[29 >> 3] |= (uint8_t)(1U << (29 & 7));
  tr_set_cargo_price(3, CARGO_RUM, 12);
  tr_set_cargo_price(3, CARGO_SUGAR, 4);

  /* 1st suggestion (land hint=0): should suggest Sugar feeder Cane Fields -> Rum Harbor! */
  r1 = ovl18_suggest_trade_route(0);
  ASSERT_TRUE(r1 >= 0, "Suggest Route created land factory-feed route");
  ASSERT_EQ(tr_get_route_stop_dest(r1, 0), col_farm, "stop 0 is Cane Fields");
  ASSERT_EQ(tr_get_route_stop_dest(r1, 1), col_mill, "stop 1 is Rum Harbor");
  select_trade_route_record(r1);
  select_trade_route_stop(0);
  load_mask = ovl18_get_stop_cargo_mask(1);
  ASSERT_TRUE((load_mask & (1U << CARGO_SUGAR)) != 0U, "loads Sugar at Cane Fields");
  select_trade_route_stop(1);
  unload_mask = ovl18_get_stop_cargo_mask(0);
  ASSERT_TRUE((unload_mask & (1U << CARGO_SUGAR)) != 0U, "unloads Sugar at Rum Harbor");

  /* 2nd suggestion (sea hint=1): should suggest Rum Harbor -> Europe export! */
  r2 = ovl18_suggest_trade_route(1);
  ASSERT_TRUE(r2 >= 0 && r2 != r1, "Suggest Route created distinct coastal->Europe sea route");
  ASSERT_EQ(tr_get_route_stop_dest(r2, 0), col_mill, "sea stop 0 is coastal Rum Harbor");
  ASSERT_EQ(tr_get_route_stop_dest(r2, 1), TR_DEST_EUROPE, "sea stop 1 is Europe");
  select_trade_route_record(r2);
  select_trade_route_stop(0);
  load_mask = ovl18_get_stop_cargo_mask(1);
  ASSERT_TRUE((load_mask & (1U << CARGO_RUM)) != 0U, "sea route loads high-value Rum for Europe");
  return 0;
}
#endif

/* ============================================================================
 * Main runner
 * ============================================================================ */
int main(int argc, char **argv) {
  const char *dump_path = (argc > 1) ? argv[1] : "MEMDUMP.BIN";
  int from_file = tr_init_from_snapshot(dump_path);

  printf("=== Colonization Native Trade-Route & Game-Logic Test Suite (%s) ===\n",
         from_file ? dump_path : "<synthetic world>");

  /* A. Data model & ovl_18 CRUD */
  RUN_TEST(test_route_stop_cargo_nibble_packing);
  RUN_TEST(test_colony_accessibility_land_and_sea);
  RUN_TEST(test_remove_trade_route_stop_compaction_and_units);

  /* B. Automated land & coastal trade routes */
  RUN_TEST(test_land_wagon_full_two_stop_cycle);
  RUN_TEST(test_three_stop_ship_cargo_priority_sorting);
  RUN_TEST(test_multi_hold_load_and_unload_same_commodity);
  RUN_TEST(test_same_destination_loop_warning);
  RUN_TEST(test_non_order_2_guard_and_blocked_goto_preservation);

  /* C. Transatlantic Europe routes & ocean transit */
  RUN_TEST(test_europe_destination_coord_check_all_nations);
  RUN_TEST(test_find_ocean_exit_skips_enemy_occupied_high_seas);
  RUN_TEST(test_full_transatlantic_europe_roundtrip);
  RUN_TEST(test_land_returning_ship_avoids_enemy_blockade);
  RUN_TEST(test_ocean_travel_duration_and_magellan_flag);
  RUN_TEST(test_treasure_train_cash_in_tax_cap);

  /* D. Manual cargo helpers */
  RUN_TEST(test_unload_best_cargo_domestic_warehouse_checks);
  RUN_TEST(test_unload_best_cargo_europe_boycott_and_override);
  RUN_TEST(test_load_best_colony_cargo_value_and_horse_reserve);

  /* E. Verified original 1994 VICEROY.EXE trade-route bug repros */
  RUN_TEST(test_bug_repro_01_delete_route_corrupts_higher_route_units);
  RUN_TEST(test_bug_repro_02_boycott_blocks_domestic_colony_unload);
  RUN_TEST(test_bug_repro_03_stale_nation_boycott_bleeds_into_domestic_route);
  RUN_TEST(test_bug_repro_04_cargo_priority_16bit_multiplication_overflow);
  RUN_TEST(test_bug_repro_05_partial_holds_never_topped_off);
  RUN_TEST(test_bug_repro_06_auto_route_overflows_colony_warehouse);
  RUN_TEST(test_bug_repro_07_removing_last_stop_leaves_zero_stop_active_route);

  /* F. Nation census */
  RUN_TEST(test_rebuild_nation_census_counts_units_ships_and_colonies);

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
  /* G. Extended Trade Routes & Suggest Route */
  RUN_TEST(test_extended_64_routes_and_cross_boundary_delete);
  RUN_TEST(test_extended_16_commodities_per_stop);
  RUN_TEST(test_extended_smart_reserves_and_arrival_exchange);
  RUN_TEST(test_extended_suggest_route_factory_and_europe);
#endif

  printf("=== Summary: %d/%d passed (%d failed) ===\n",
         g_tests_passed, g_tests_run, g_tests_failed);
  return (g_tests_failed == 0) ? 0 : 1;
}
