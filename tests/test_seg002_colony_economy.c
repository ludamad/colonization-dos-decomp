/* Native 64-bit game-logic test suite exercising REAL decompiled routines from
 * src/resident/seg002.c (colony economy, warehouse capacity, cargo hold
 * distribution/compaction, colonist state nibbles, terrain yields, and
 * construction classification) linked against real seg001.c! */
#include <stdio.h>
#include "trade_route_harness.h"

/* Real seg002.c routines tested directly */
extern int16_t get_difficulty_multiplier(void);
extern int16_t get_state_nibble(uint8_t index);
extern int16_t set_state_nibble(uint8_t index, uint8_t value);
extern int16_t get_terrain_production_bonus(enum SpecialResource res, enum FieldOccupation occ);
extern int16_t compute_field_production(uint8_t col, uint8_t row, int16_t *out_cargo_ptr, uint8_t flag);
extern int16_t classify_unit_type(uint8_t construction_id, int16_t *out_index_ptr);
extern int16_t receive_cargo_from_unit(int16_t unit_idx, int16_t cargo_type);
extern int16_t nibble_table_base;

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    return 1; \
  } \
} while (0)

static int test_warehouse_capacity_tiers(void) {
  int16_t col = tr_add_colony("Warehouse Test", 3, 20, 20, 4, 1);
  select_colony((uint8_t)col);

  Colony[col].storage_capacity_tier = 0;
  CHECK(get_difficulty_multiplier() == 100, "tier 0 (base colony) == 100 cap");
  Colony[col].storage_capacity_tier = 1;
  CHECK(get_difficulty_multiplier() == 200, "tier 1 (Warehouse) == 200 cap");
  Colony[col].storage_capacity_tier = 2;
  CHECK(get_difficulty_multiplier() == 300, "tier 2 (Warehouse Expansion) == 300 cap");
  printf("  [PASS] test_warehouse_capacity_tiers (real seg002 get_difficulty_multiplier)\n");
  return 0;
}

static int test_cargo_hold_transfer_topoff_and_compaction(void) {
  int16_t col = tr_add_colony("Cargo Port", 3, 20, 20, 4, 1);
  int16_t galleon = tr_spawn_unit(TR_UNIT_GALLEON, 3, 20, 20); /* 6 holds */
  int16_t space = 0;
  int16_t slot;

  select_colony((uint8_t)col);
  tr_set_colony_stock(col, CARGO_SUGAR, 240);
  tr_set_colony_stock(col, CARGO_SILVER, 60);

  /* Transfer 40 Sugar -> hold 0 = (Sugar, 40) */
  transfer_cargo_to_unit((uint8_t)galleon, CARGO_SUGAR, 40);
  CHECK(Unit[galleon].holds_occupied == 1, "1 hold occupied after 40 Sugar");
  CHECK(get_sorted_pos((uint8_t)galleon, 0) == CARGO_SUGAR, "hold 0 is Sugar");
  CHECK(get_nibble((uint8_t)galleon, 0) == 40, "hold 0 qty is 40");
  CHECK(Colony[col].stock[CARGO_SUGAR] == 200, "colony Sugar reduced 240 -> 200");

  /* Transfer 80 more Sugar -> tops off hold 0 to 100 and opens hold 1 = 20! */
  transfer_cargo_to_unit((uint8_t)galleon, CARGO_SUGAR, 80);
  CHECK(Unit[galleon].holds_occupied == 2, "2 holds occupied after 40+80 Sugar");
  CHECK(get_nibble((uint8_t)galleon, 0) == 100, "hold 0 topped off to 100");
  CHECK(get_nibble((uint8_t)galleon, 1) == 20, "hold 1 got remaining 20");

  /* Transfer 60 Silver -> hold 2 = (Silver, 60) */
  transfer_cargo_to_unit((uint8_t)galleon, CARGO_SILVER, 60);
  CHECK(Unit[galleon].holds_occupied == 3, "3 holds occupied");
  slot = find_scored_unit_by_id((uint8_t)galleon, CARGO_SILVER);
  CHECK(slot == 2 && nibble_table_base == 60, "find_scored_unit_by_id found Silver=60 at hold 2");

  /* Remove hold 0 (Sugar 100) via receive_cargo_from_unit(unit, hold_slot=0) -> compacts hold 1->0, hold 2->1 */
  receive_cargo_from_unit(galleon, 0);
  CHECK(Unit[galleon].holds_occupied == 2, "2 holds left after unloading hold 0");
  CHECK(Colony[col].stock[CARGO_SUGAR] == 220, "colony received 100 Sugar back");
  CHECK(get_sorted_pos((uint8_t)galleon, 0) == CARGO_SUGAR && get_nibble((uint8_t)galleon, 0) == 20,
        "hold 1 compacted to hold 0");
  CHECK(get_sorted_pos((uint8_t)galleon, 1) == CARGO_SILVER && get_nibble((uint8_t)galleon, 1) == 60,
        "hold 2 compacted to hold 1");

  /* Verify calc_colony_slot_score on full wagon with partial hold (top-off space) */
  {
    int16_t wagon = tr_spawn_unit(TR_UNIT_WAGON_TRAIN, 3, 20, 20); /* 2 holds */
    distribute_cargo_to_unit((uint8_t)wagon, CARGO_SUGAR, 35);
    distribute_cargo_to_unit((uint8_t)wagon, CARGO_FURS, 50);
    CHECK(calc_colony_slot_score((uint8_t)wagon, CARGO_SUGAR, &space) == 1 && space == 65,
          "full wagon reports 65 tons top-off space for Sugar");
    CHECK(calc_colony_slot_score((uint8_t)wagon, CARGO_SILVER, &space) == 0 && space == 0,
          "full wagon reports 0 space for non-matching Silver");
  }

  printf("  [PASS] test_cargo_hold_transfer_topoff_and_compaction (real seg002 cargo engine)\n");
  return 0;
}

static int test_colonist_training_nibbles_and_field_yields(void) {
  int16_t col = tr_add_colony("Schoolhouse", 3, 20, 20, 4, 1);
  int16_t out_cargo = -1;
  int16_t yield;

  select_colony((uint8_t)col);
  Colony[col].population = 4;

  /* Verify packed 4-bit colonist training nibbles at Colony +0x60 */
  set_state_nibble(0, 7);
  set_state_nibble(1, 13);
  set_state_nibble(2, 25); /* clamped to 15! */
  set_state_nibble(3, 4);
  CHECK(get_state_nibble(0) == 7,  "colonist 0 nibble == 7");
  CHECK(get_state_nibble(1) == 13, "colonist 1 nibble == 13");
  CHECK(get_state_nibble(2) == 15, "colonist 2 nibble clamped to 15");
  CHECK(get_state_nibble(3) == 4,  "colonist 3 nibble == 4");
  CHECK(get_state_nibble(4) == 0,  "out-of-population slot returns 0");

  /* Verify real seg002 terrain production bonus table (-1 = 2x prime crop doubling!) */
  CHECK(get_terrain_production_bonus(RESOURCE_SUGAR_SITE, OCC_SUGAR_PLANTING) == -1,
        "prime sugar site returns -1 (2x doubling sentinel)");
  CHECK(get_terrain_production_bonus(RESOURCE_COTTON_SITE, OCC_COTTON_PLANTING) == -1,
        "prime cotton site returns -1 (2x doubling sentinel)");
  CHECK(get_terrain_production_bonus(RESOURCE_SILVER, OCC_SILVER_MINING) == 2,
        "silver bonus site adds +2 silver");
  CHECK(get_terrain_production_bonus(RESOURCE_FUR, OCC_FUR_TRAPPING) == 3,
        "beaver fur bonus site adds +3 furs");
  CHECK(get_terrain_production_bonus(RESOURCE_FISH, OCC_FISHING) == 3,
        "fishery bonus site adds +3 fish");
  CHECK(get_terrain_production_bonus(RESOURCE_NONE, OCC_FARMING) == 0,
        "no resource gives 0 bonus");

  /* Verify real seg002 compute_field_production on colony 5x5 grid center tile (2,2) */
  yield = compute_field_production(2, 2, &out_cargo, 0);
  CHECK(yield > 0, "grassland colony center tile (2,2) produces positive food yield");

  /* Verify construction classification (0..41 buildings, 42..48 buildable units 11..17) */
  {
    int16_t out_idx = -1;
    CHECK(classify_unit_type(10, &out_idx) == CONSTRUCTION_BUILDING && out_idx == 10,
          "id 10 classified as CONSTRUCTION_BUILDING (10)");
    CHECK(classify_unit_type(43, &out_idx) == CONSTRUCTION_UNIT && out_idx == TR_UNIT_WAGON_TRAIN,
          "id 43 classified as CONSTRUCTION_UNIT -> Wagon Train (12)");
    CHECK(classify_unit_type((uint8_t)-1, &out_idx) == CONSTRUCTION_INVALID,
          "id -1 classified as CONSTRUCTION_INVALID");
  }

  printf("  [PASS] test_colonist_training_nibbles_and_field_yields (real seg002 production)\n");
  return 0;
}

int main(int argc, char **argv) {
  const char *dump_path = (argc > 1) ? argv[1] : "MEMDUMP.BIN";
  int from_file = tr_init_from_snapshot(dump_path);

  printf("=== Native seg002.c Colony Economy & Cargo Test Suite (%s) ===\n",
         from_file ? dump_path : "<synthetic>");

  tr_reset(); if (test_warehouse_capacity_tiers() != 0) return 1;
  tr_reset(); if (test_cargo_hold_transfer_topoff_and_compaction() != 0) return 1;
  tr_reset(); if (test_colonist_training_nibbles_and_field_yields() != 0) return 1;

  printf("PASS: native 64-bit seg002.c colony economy & cargo test suite succeeded!\n");
  return 0;
}
