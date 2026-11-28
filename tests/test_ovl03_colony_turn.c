/* Native 64-bit ASan/UBSan test suite for REAL decompiled ovl_03.c
 * (colony turn processing, food growth -> new colonist spawn, hammer
 * completion of buildings & units, Liberty Bells -> Rebel Sentiment >= 50%,
 * warehouse spoilage clamping, real colony founding, and authentic
 * War of Independence Victory & Defeat via ovl03_process_endgame_state). */
#include <stdio.h>
#include "trade_route_harness.h"

static int g_failed = 0;

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    g_failed = 1; \
    return; \
  } \
} while (0)

static void test_found_colony_real_ovl03(void) {
  int16_t founder;
  int16_t col;
  uint16_t before_cols;

  tr_reset();
  tr_set_active_nation(3);
  tr_set_player_control(3, 0);
  before_cols = colony_count;

  /* Place a Dutch Free Colonist on a coastal land tile near New Amsterdam:
   * (30,32) is New Amsterdam; (30,33) is adjacent to coastal ocean bay (29,33). */
  founder = tr_spawn_unit(TR_UNIT_FREE_COLONIST, 3, 30, 33);
  CHECK(founder >= 0, "spawn founder");

  col = ovl03_found_colony(3, 30, 33, founder);
  CHECK(col == (int16_t)before_cols, "ovl03_found_colony appends new colony");
  CHECK(colony_count == (uint16_t)(before_cols + 1U), "colony_count incremented");
  CHECK(Colony[col].nation == 3, "colony owned by Dutch");
  CHECK(Colony[col].population >= 1, "founder joined colony population");
  /* Real ovl03_found_colony grants free Town Hall (bit 9) and Carpenter's House (bit 35). */
  select_colony((uint8_t)col);
  CHECK(get_colony_flag_bit_cur(BUILDING_TOWN_HALL) != 0, "free Town Hall granted");
  CHECK(get_colony_flag_bit_cur(BUILDING_CARPENTER_SHOP) != 0, "free Carpenter's House granted");
  /* Adjacent ocean tile (29,33) has region 1 -> coastal flag 0x40 & initial build Docks (6). */
  CHECK((Colony[col].production_bonus_flags & 0x40U) != 0, "coastal harbor flag 0x40 set");
  CHECK(Colony[col].building_in_production == BUILDING_DOCKS, "coastal colony defaults to Docks");
  printf("  [PASS] test_found_colony_real_ovl03 (real Town Hall, Carpenter, coastal flag)\n");
}

static void test_food_growth_and_building_completion(void) {
  int16_t col = 1; /* New Amsterdam (Dutch, pop=3, Docks=52h, 0t) */
  uint16_t units_before;
  int t;

  tr_reset();
  tr_set_active_nation(3);
  tr_set_player_control(3, 0);

  select_colony((uint8_t)col);
  /* Give plenty of lumber and 195 food so 1 turn crosses the 200-food growth threshold! */
  Colony[col].stock[CARGO_FOOD] = 198;
  Colony[col].stock[CARGO_LUMBER] = 80;
  Colony[col].hammers = 48;
  Colony[col].building_in_production = BUILDING_DOCKS; /* 52 hammers, 0 tools */
  units_before = unit_count;

  /* Run real ovl03_process_colony_turn for 2 turns */
  for (t = 0; t < 2; ++t) {
    ovl03_process_colony_turn(col);
  }

  select_colony((uint8_t)col);
  CHECK(unit_count > units_before, "200+ food surplus spawned a real new Free Colonist!");
  CHECK(get_colony_flag_bit_cur(BUILDING_DOCKS) != 0, "hammer accumulation completed real Docks building!");
  CHECK(Colony[col].stock[CARGO_FOOD] < 100, "200 food deducted on colonist spawn");
  printf("  [PASS] test_food_growth_and_building_completion (colonist spawned + Docks built!)\n");
}

static void test_liberty_bells_rebel_sentiment_and_spoilage(void) {
  int16_t col = 1;
  int16_t rebel_before, rebel_after;
  int t;

  tr_reset();
  tr_set_active_nation(3);
  tr_set_player_control(3, 0);

  select_colony((uint8_t)col);
  /* Assign worker 2 as Elder Statesman in Town Hall (occupation 17 = ASSIGN_STATESMANSHIP) */
  Colony[col].occupation[2] = ASSIGN_STATESMANSHIP;
  Colony[col].profession[2] = PROF_ELDER_STATESMAN;
  /* Overstuff Sugar past warehouse capacity (100) to test real spoilage clamp */
  Colony[col].stock[CARGO_SUGAR] = 160;
  Colony[col].stock[CARGO_FOOD] = 80;
  Colony[col].rebel_dividend = 0;
  Colony[col].rebel_divisor = 100;

  rebel_before = calc_colony_rebel_percent();
  CHECK(rebel_before == 0, "starts at 0% rebel sentiment");

  for (t = 0; t < 40; ++t) {
    /* Keep food topped up so focus stays on Bells & spoilage */
    if (Colony[col].stock[CARGO_FOOD] < 40) Colony[col].stock[CARGO_FOOD] = 80;
    ovl03_process_colony_turn(col);
  }

  select_colony((uint8_t)col);
  rebel_after = calc_colony_rebel_percent();
  CHECK(rebel_after >= 50, "real Elder Statesman Liberty Bells pushed Rebel Sentiment >= 50%!");
  CHECK((Colony[col].production_bonus_flags & 0x04U) != 0, "Rebel Majority flag 0x04 set!");
  CHECK(Colony[col].stock[CARGO_SUGAR] <= 100, "warehouse spoilage clamped excess Sugar to 100");
  printf("  [PASS] test_liberty_bells_rebel_sentiment_and_spoilage (rebels=%d%%, sugar=%d)\n",
         (int)rebel_after, (int)Colony[col].stock[CARGO_SUGAR]);
}

static void test_endgame_independence_victory_and_defeat(void) {
  int16_t ref_reg;

  /* 1. Authentic War of Independence VICTORY via real ovl03_process_endgame_state()
   *    (In Colonization, the King takes over one of the 4 European slots 0..3,
   *    here slot 2, removing any Spanish colonies in slot 2 first.) */
  tr_reset();
  tr_set_active_nation(3);
  tr_set_player_control(3, 0);
  ovl03_remove_colony_and_reindex(3); /* clear Spain (slot 2) colony Isabella */
  display_lookup_primary_index = 3;
  display_lookup_secondary_index = 2;
  ovl03_king_nation_byte = 2;
  ovl03_endgame_active = 1;
  ovl03_independence_pending = 0;

  /* Declare Independence (bit 0) with active REF forces: must NOT win yet! */
  game_options_low = 0x01U;
  ovl03_independence_stat_a = 6; /* 6 Regulars in Europe */
  ovl03_independence_stat_b = 4; /* 4 Cavalry in Europe */
  ovl03_independence_stat_c = 2; /* 2 Artillery in Europe */
  ref_reg = tr_spawn_unit(6, 2, 31, 32); /* King's Regular landed on map */
  CHECK(ref_reg >= 0, "spawn REF Regular");

  ovl03_process_endgame_state();
  CHECK((game_options_low & 0x08U) == 0, "cannot win while REF units & reserves remain");
  CHECK(ovl03_endgame_active == 1, "war continues");

  /* Defeat all REF land units & exhaust Europe REF reserves -> VICTORY! */
  delete_unit_from_array((uint8_t)ref_reg);
  ovl03_independence_stat_a = 0;
  ovl03_independence_stat_b = 0;
  ovl03_independence_stat_c = 0;
  ovl03_process_endgame_state();
  CHECK((game_options_low & 0x08U) != 0, "REAL ovl03_process_endgame_state() sets INDEPENDENCE VICTORY bit 0x08!");
  CHECK(ovl03_independence_pending == 1, "ovl03_independence_pending == 1 on victory");

  /* 2. Authentic Defeat when player loses all coastal colonies during War of Independence */
  tr_reset();
  tr_set_active_nation(3);
  tr_set_player_control(3, 0);
  ovl03_remove_colony_and_reindex(3);
  display_lookup_primary_index = 3;
  display_lookup_secondary_index = 2;
  ovl03_king_nation_byte = 2;
  ovl03_endgame_active = 1;
  game_options_low = 0x01U;
  ovl03_independence_stat_a = 5;
  /* Strip coastal flag 0x40 from Dutch colony (New Amsterdam = colony 1) -> 0 independent coastal ports */
  Colony[1].production_bonus_flags &= (uint8_t)~0x40U;
  ovl03_process_endgame_state();
  CHECK((game_options_low & 0x08U) == 0, "not a victory when all ports lost");
  CHECK(ovl03_endgame_active == 0, "ovl03_endgame_active becomes 0 on coastal port defeat");

  printf("  [PASS] test_endgame_independence_victory_and_defeat (real ovl_03 victory & defeat!)\n");
}

int main(void) {
  int from_file = tr_init_from_snapshot(NULL);
  printf("=== Native ovl_03.c Colony Turn & Endgame Test Suite (%s) ===\n",
         from_file ? "synthetic snapshot" : "MEMDUMP.BIN");
  test_found_colony_real_ovl03();
  test_food_growth_and_building_completion();
  test_liberty_bells_rebel_sentiment_and_spoilage();
  test_endgame_independence_victory_and_defeat();
  if (g_failed) return 1;
  printf("PASS: native 64-bit ovl_03.c colony turn & endgame test suite succeeded!\n");
  return 0;
}
