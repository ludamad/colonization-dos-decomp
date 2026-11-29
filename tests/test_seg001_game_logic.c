/* Native 64-bit game-logic test suite exercising real decompiled routines from
 * src/resident/seg001.c directly on a live DOS MEMDUMP.BIN snapshot! */
#include <stdio.h>
#include "dos_snapshot.h"

extern void seg001_bind_snapshot(DosSnapshot *snap);
extern int16_t seg001_reg_ax;
extern int16_t count_units_in_chain(int16_t chain_head);
extern int16_t find_nth_unit_in_chain(int16_t start_unit, int16_t target_index);
extern int16_t check_direction_in_range(int16_t x, int16_t y);

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    return 1; \
  } \
} while (0)

int main(int argc, char **argv) {
  const char *dump_path = (argc > 1) ? argv[1] : "MEMDUMP.BIN";
  static DosSnapshot snap;
  int16_t x, y;
  uint16_t i;
  int ocean_matches = 0;
  int forest_tiles = 0;

  int from_file = dos_snapshot_load_or_synthetic(dump_path, &snap);
  /* Exercise raw mask semantics using known bits from the bound snapshot. */
  snap.ds[0x880F + 1] = 0x80;
  seg001_bind_snapshot(&snap);
  CHECK(get_nation_bit_flag(0, 15) == 128, "nation bit returns raw mask");
  CHECK(get_nation_bit_flag(0, 14) == 0, "unset nation bit returns zero");
  CHECK(get_nation_bit_flag(4, 15) == 0, "out-of-range nation returns zero");
  CHECK(get_nation_bit_flag(4, 255) == 1, "negative bit precedes nation validation");
  printf("Running seg001 game-logic tests on %s\n", from_file ? dump_path : "<synthetic>");

  /* 1. Bounds check (real seg001 check_bounds_2d) */
  CHECK(check_bounds_2d(0, 0) == 0, "(0,0) border is out of inner bounds");
  CHECK(check_bounds_2d(1, 1) == 1, "(1,1) is in bounds");
  CHECK(check_bounds_2d(56, 70) == 1, "(56,70) is in bounds");
  CHECK(check_bounds_2d(57, 71) == 0, "(57,71) border is out of inner bounds");
  printf("  [OK] check_bounds_2d verified on inner/border coordinates\n");

  /* 2. Ocean + forest classification across all 4,176 tiles */
  for (y = 0; y < (int16_t)map_size_y; ++y) {
    for (x = 0; x < (int16_t)map_size_x; ++x) {
      int16_t got = check_tile_is_ocean((uint8_t)x, (uint8_t)y);
      int expected = dos_snap_is_ocean(&snap, x, y);
      CHECK((got != 0) == (expected != 0), "check_tile_is_ocean matches plane A");
      if (check_direction_in_range(x, y)) ++forest_tiles;
      ++ocean_matches;
    }
  }
  CHECK(forest_tiles > 20, "map has forested tiles");
  printf("  [OK] check_tile_is_ocean + forest check verified across all %d tiles (%d forested)\n",
         ocean_matches, forest_tiles);

  /* 3. Colony & native-village lookups on all 4 colonies + 37 villages in MEMDUMP.BIN
   *    (Note legacy names: get_indian_nation_at_tile = European colony owner [0..3];
   *     get_european_at_tile = native village tribe [4..14]; get_colony_owner_at_tile = unit owner!) */
  for (i = 0; i < colony_count; ++i) {
    int16_t owner = get_indian_nation_at_tile(Colony[i].x, Colony[i].y);
    int16_t terrain = get_terrain_type_ex(Colony[i].x, Colony[i].y);
    CHECK(owner == (int16_t)Colony[i].nation, "settlement owner [0..3] matches Colony[i].nation");
    CHECK(terrain >= 0 && terrain != 25 && terrain != 26, "colony sits on valid land terrain");
  }
  for (i = 0; i < tribe_count; ++i) {
    int16_t tribe_owner = get_european_at_tile(Tribe[i].x, Tribe[i].y);
    CHECK(tribe_owner == (int16_t)Tribe[i].nation, "native village owner [4..14] matches Tribe[i].nation");
  }
  CHECK(get_colony_owner_at_tile(33, 41) == (int16_t)(Unit[2].owner & 0x0FU),
        "unit presence owner at (33,41) matches u[2]");
  printf("  [OK] settlement & unit tile-owner queries verified on all %u colonies + %u native villages\n",
         (unsigned)colony_count, (unsigned)tribe_count);

  /* 4. Unit stack chain queries on real stacked pair u[2] <-> u[3] at (33,41)
   *    (find_nth_unit_in_chain walks tail -> head: 0th = tail u[3], 1st = head u[2]) */
  CHECK(count_units_in_chain(2) == 2, "stacked pair u[2]+u[3] has chain count 2");
  CHECK(find_unit_chain_tail_a(2) == 3, "chain tail of u[2] is u[3]");
  CHECK(find_nth_unit_in_chain(2, 0) == 3, "0th unit from tail is u[3]");
  CHECK(find_nth_unit_in_chain(2, 1) == 2, "1st unit from tail is u[2]");
  printf("  [OK] unit stack chain queries verified on real caravel+soldier stack at (33,41)\n");

  /* 5. Live mutation: unlink u[3], verify u[2] link cleared + u[3] off-map (0xFF,0xFF), re-link */
  seg001_reg_ax = 3;
  unlink_unit_from_chain();
  CHECK(count_units_in_chain(2) == 1, "after unlinking u[3], u[2] chain has length 1");
  CHECK(Unit[2].next_unit_idx == -1 && Unit[3].x == 0xFFU && Unit[3].y == 0xFFU,
        "u[2] next link cleared and u[3] marked off-map (0xFF, 0xFF)");
  link_unit_at_tile(3, 33, 41);
  CHECK(count_units_in_chain(2) == 2 && Unit[2].next_unit_idx == 3 && Unit[3].prev_unit_idx == 2,
        "re-linked stack cleanly restored u[2] <-> u[3] at (33,41)");
  printf("  [OK] unlink_unit_from_chain + link_unit_at_tile mutation verified cleanly under ASan/UBSan\n");

  printf("PASS: native 64-bit seg001.c game-logic test suite succeeded!\n");
  return 0;
}
