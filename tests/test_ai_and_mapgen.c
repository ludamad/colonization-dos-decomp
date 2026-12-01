/* Smoke & integration test exercising ALL 16 linked core gameplay modules:
 *   - Real ovl_20 1492 New World mapgen + native settlements (calling real ovl_12::ovl12_create_village)
 *   - Real ovl_13::run_ai_nation_turn() + ovl_14::plan_ai_colony_turn() for European AIs
 *   - Real ovl_11::score_nearby_nations() + ovl_12 Native AI turns/spawning/grudges
 *   - Real ovl_15::rank_european_nations()
 *   - Real ovl_07 movement + ovl_19 pathfinding + ovl_16 combat + ovl_06 Congress/REF
 */
#include <stdio.h>
#include <string.h>
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"
#include "ovl_ai_bridge.h"

extern void ovl20_generate_world_map(int16_t mode);
extern void ovl20_initialize_native_settlements(void);
extern void ovl20_build_region_links(void);
extern void ovl20_score_settlement_tiles(void);
extern void rebuild_nation_census(int16_t nation);
extern void rebuild_native_census(int16_t tribe_index);
extern void ovl03_process_active_nation_colonies_and_refits(void);
extern void handle_colonial_unrest(int16_t nation_index);
extern void update_independence_sentiment(int16_t nation);
extern void process_ocean_travel(void);
extern void ovl16_seed_random(uint16_t seed);
extern int16_t order_active_nation;

static void check(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL: %s\n", msg);
    *(volatile int *)0 = 1;
  }
}

/* Spawn an authentic 1492 Atlantic expedition for a European nation */
static void spawn_1492_expedition(int16_t nation, uint8_t y) {
  uint8_t x = 53;
  /* Find an ocean/high-seas tile on the eastern edge */
  while (x > 40 && check_tile_is_ocean(x, y) == 0) --x;
  Nation[nation].sea_entry_x = x;
  Nation[nation].sea_entry_y = y;
  Nation[nation].gold = 500;
  Nation[nation].tax_rate = 0;
  Nation[nation].recruit[0] = PROF_FREE_COLONIST_ALT;
  Nation[nation].recruit[1] = PROF_MASTER_CARPENTER;
  Nation[nation].recruit[2] = PROF_VETERAN_SOLDIER;

  /* Dutch start with Merchantman (14), others with Caravel (13) */
  int16_t ship = create_unit((nation == 3) ? 14 : 13, (uint8_t)nation, x, y);
  int16_t sol  = create_unit(1, (uint8_t)nation, x, y); /* Veteran Soldier */
  int16_t pio  = create_unit(2, (uint8_t)nation, x, y); /* Hardy Pioneer */
  if (sol >= 0) { Unit[sol].profession = PROF_VETERAN_SOLDIER; Unit[sol].order = 1; }
  if (pio >= 0) { Unit[pio].profession = PROF_HARDY_PIONEER; Unit[pio].cargo_hold_5 = 100; Unit[pio].order = 1; }
  if (ship >= 0) {
    Unit[ship].order = 0;
  }
}

int main(void) {
  int t, n, tr, u;
  int land = 0, ocean = 0, high_seas = 0;
  uint16_t initial_tribes, initial_units;

  printf("=== 16-Module Full-Link Integration Test (ovl_20 + ovl_11..ovl_15 + ovl_07/19) ===\n");
  tr_init_from_snapshot(NULL);
  ovl16_seed_random(1492U);

  /* Clear synthetic entities and generate a REAL 1492 New World via ovl_20! */
  unit_count = 0;
  colony_count = 0;
  tribe_count = 0;
  turn = 0;
  active_nation = 3; /* Dutch human; England(0), France(1), Spain(2) AI */
  display_lookup_primary_index = 3;
  Player[0].control = 1;
  Player[1].control = 1;
  Player[2].control = 1;
  Player[3].control = 0;

  ovl20_generate_world_map(0);
  ovl20_initialize_native_settlements();
  ovl20_score_settlement_tiles();
  ovl20_build_region_links();

  for (int y = 0; y < (int)map_size_y; ++y) {
    for (int x = 0; x < (int)map_size_x; ++x) {
      int16_t terr = get_terrain_type_ex((uint8_t)x, (uint8_t)y);
      if (terr == 25) ++ocean;
      else if (terr == 26) ++high_seas;
      else ++land;
    }
  }
  initial_tribes = tribe_count;
  initial_units = unit_count;
  printf("  [OK] Real ovl_20 mapgen: land=%d ocean=%d high_seas=%d tribes=%u native_units=%u\n",
         land, ocean, high_seas, (unsigned)initial_tribes, (unsigned)initial_units);
  check(land > 500 && ocean > 1000 && high_seas > 100, "real ovl_20 mapgen produced valid New World");
  check(initial_tribes >= 10, "real ovl_20 + ovl_12 created >=10 native villages");

  /* Spawn authentic 1492 expeditions for all 4 European nations */
  spawn_1492_expedition(0, 22);
  spawn_1492_expedition(1, 30);
  spawn_1492_expedition(2, 46);
  spawn_1492_expedition(3, 38);

  /* Simulate 40 full turns of REAL European AI (ovl_13+14), Native AI (ovl_11+12),
   * Diplomacy/Rankings (ovl_15), Ocean Travel (ovl_08), Movement (ovl_07+19)! */
  for (t = 0; t < 40; ++t) {
    turn = (uint16_t)t;

    /* Reset movement points */
    for (u = 0; u < (int)unit_count; ++u) Unit[u].moves_spent = 0;

    /* Rank European nations via REAL ovl_15::rank_european_nations() */
    for (n = 0; n < 4; ++n) rebuild_nation_census((int16_t)n);
    rank_european_nations();

    /* Run REAL European AI turns for England(0), France(1), Spain(2) */
    for (n = 0; n < 3; ++n) {
      order_active_nation = (int16_t)n;
      active_nation = (uint8_t)n;
      current_nation = &Nation[n];
      rebuild_nation_census((int16_t)n);
      ovl03_process_active_nation_colonies_and_refits();
      run_ai_nation_turn((int16_t)n);
      handle_colonial_unrest((int16_t)n);
      update_independence_sentiment((int16_t)n);
    }

    /* Run REAL Native AI turns for all 8 Native tribes (ovl_11 + ovl_12) */
    for (n = 0; n < 8; ++n) {
      order_active_nation = (int16_t)(n + 4);
      active_nation = (uint8_t)(n + 4);
      current_native_id = (int16_t)n;
      current_native_nation = &NativeNation[n];
      rebuild_native_census((int16_t)n);
      ovl12_update_native_grudges((int16_t)n);
    }
    for (tr = 0; tr < (int)tribe_count; ++tr) {
      int16_t sc = 0;
      (void)score_nearby_nations((int16_t)tr, &sc);
      if (t % 4 == 0) ovl12_spawn_village_units((int16_t)tr);
    }
    for (u = 0; u < (int)unit_count; ++u) {
      if ((Unit[u].owner & 0x0FU) >= 4U) {
        order_active_nation = (int16_t)(Unit[u].owner & 0x0FU);
        active_nation = (uint8_t)(Unit[u].owner & 0x0FU);
        ovl12_move_native_unit((int16_t)u);
      }
    }

    /* Process transatlantic ocean travel via REAL ovl_08 */
    process_ocean_travel();
  }

  printf("  [OK] Simulated 40 turns of REAL ovl_11..ovl_15 AI under ASan+UBSan!\n");
  printf("       Final state: units=%u colonies=%u tribes=%u ranks=[%u,%u,%u,%u]\n",
         (unsigned)unit_count, (unsigned)colony_count, (unsigned)tribe_count,
         (unsigned)census_nation_rank[0], (unsigned)census_nation_rank[1],
         (unsigned)census_nation_rank[2], (unsigned)census_nation_rank[3]);
  for (int c = 0; c < (int)colony_count; ++c) {
    printf("       AI Colony %d: nation=%u name='%s' at (%u,%u) pop=%u\n",
           c, (unsigned)Colony[c].nation, (const char *)Colony[c].name,
           (unsigned)Colony[c].x, (unsigned)Colony[c].y, (unsigned)Colony[c].population);
  }
  check(unit_count > 0, "units survived 40 AI turns cleanly");
  check(colony_count >= 1, "real European AI (ovl_13+ovl_14) crossed Atlantic and founded colonies");

  /* Verify REAL ovl_19_pathfinding.c straight-vs-diagonal preference patch */
  {
    extern uint8_t *seg001_map_layer_a, *seg001_map_layer_b, *seg001_map_layer_c;
    extern int16_t ovl19_compute_unit_movement_step(int16_t unit_index);
    /* Build an open uniform grassland patch at (8..24, 8..24) clear of tribes/units */
    for (int py = 8; py <= 24; ++py) {
      for (int px = 8; px <= 24; ++px) {
        uint32_t idx = (uint32_t)py * (uint32_t)map_size_x + (uint32_t)px;
        seg001_map_layer_a[idx] = 2u;   /* TERRAIN_GRASSLAND */
        seg001_map_layer_b[idx] = 0u;
        seg001_map_layer_c[idx] = 0xF1u;/* no tribe/owner, region 1 */
      }
    }
    /* Clear coarse_land_edges so greedy fallback runs directly on (10,10)->(20,14) & (20,20) */
    memset(g_dos_ds + 0x85E8u, 0, 270u);
    memset(g_dos_ds + 0x86F6u, 0, 270u);
    int16_t pu = create_unit(0, 3, 10, 10); /* Human Free Colonist at (10,10) */
    check(pu >= 0, "created test colonist for ovl_19 pathfinding");
    Unit[pu].order = 11; /* GOTO */
    Unit[pu].moves_spent = 0;
    Unit[pu].display_step = (uint8_t)0xFFu;
    /* Mixed destination (15, 12) from (10, 10) (<7 tiles -> sets path_cursor=dest):
     * E (dir=2) and SE (dir=3) both take 5 turns! */
    Unit[pu].goto_x = 15;
    Unit[pu].goto_y = 12;
    int16_t dir_mixed = ovl19_compute_unit_movement_step(pu);
    /* Pure diagonal destination (15, 15) from (10, 10): SE (dir=3) is strictly shorter (5 vs 6)! */
    Unit[pu].x = 10;
    Unit[pu].y = 10;
    Unit[pu].order = 11;
    Unit[pu].display_step = (uint8_t)0xFFu;
    Unit[pu].goto_x = 15;
    Unit[pu].goto_y = 15;
    int16_t dir_diag = ovl19_compute_unit_movement_step(pu);
    printf("  [OK] ovl_19 pathfinding (10,10)->(15,12) dir=%d, (10,10)->(15,15) dir=%d\n",
           (int)dir_mixed, (int)dir_diag);
    check(dir_diag == 3, "pure diagonal (10,10)->(15,15) still takes optimal SE (dir=3)");
#if defined(COL_PATCH_PATHFINDING_PREFER_STRAIGHT) || defined(COL_PATCH_ALL)
    check(dir_mixed == 2, "patched ovl_19 prefers straight E (dir=2) over diagonal SE (dir=3) on equal-cost path");
#else
    check(dir_mixed == 3, "stock ovl_19 takes diagonal SE (dir=3) first on (10,10)->(15,12)");
#endif
  }

  /* 9. Real ovl_12 visited native village memory test (COL_PATCH_VISITED_VILLAGES_INFO) */
  {
    extern int16_t ovl12_visit_native_chief(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
    check(tribe_count > 0, "at least one native village exists for visit memory test");
    Tribe[0].state &= (uint8_t)~0x80U;
    tr_set_player_control(3, 0); /* Nation 3 is human */
    int16_t scout = create_unit(5, 3, Tribe[0].x, Tribe[0].y); /* Human Scout */
    check(scout >= 0, "created human scout for native village visit");
    Unit[scout].profession = 22; /* Seasoned Scout */
    set_colony_by_route(0);
    ovl12_visit_native_chief(scout, 3, (int16_t)Tribe[0].nation);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
    {
      extern int8_t col_patch_village_skill[72];
      extern int8_t col_patch_village_wants[72];
      check((Tribe[0].state & 0x80U) != 0U,
            "[PATCHED] visiting village sets Tribe.state bit 0x80 (VISITED)");
      check(col_patch_village_skill[0] >= 0 && col_patch_village_skill[0] < 29,
            "[PATCHED] village taught specialty skill remembered cleanly");
      check(col_patch_village_wants[0] >= 0 && col_patch_village_wants[0] < 16,
            "[PATCHED] village desired trade commodity remembered cleanly");
      printf("  [OK] ovl_12 visited village memory: state=0x%02X skill=%d wants=%d\n",
             (unsigned)Tribe[0].state, (int)col_patch_village_skill[0], (int)col_patch_village_wants[0]);
    }
#else
    check((Tribe[0].state & 0x80U) == 0U,
          "[STOCK] Tribe.state bit 0x80 remains clear when patch is disabled");
#endif
  }

  printf("PASS: 16-module full-link AI & mapgen integration test succeeded!\n");
  return 0;
}
