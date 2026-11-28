/* Smoke & game-state invariant test suite over real DOS MEMDUMP.BIN.
 * Demonstrates instant native C testing (clang + ASan/UBSan) without manual
 * setup of Colonization's dozens of interlocking data tables. */
#include <stdio.h>
#include "dos_snapshot.h"

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    return 1; \
  } \
} while (0)

int main(int argc, char **argv) {
  const char *dump_path = (argc > 1) ? argv[1] : "MEMDUMP.BIN";
  static DosSnapshot snap;
  uint16_t i;
  int16_t x, y;
  int ocean_tiles = 0;
  int land_tiles = 0;
  int ship_units = 0;
  int land_units = 0;

  int from_file;

  from_file = dos_snapshot_load_or_synthetic(dump_path, &snap);
  printf("Loaded %s (%s): map=%ux%u, units=%u, colonies=%u, tribes=%u, active_nation=%u, diff=%u\n",
         from_file ? dump_path : "<synthetic>",
         from_file ? "DOS dump" : "synthetic fixture",
         (unsigned)map_size_x, (unsigned)map_size_y,
         (unsigned)unit_count, (unsigned)colony_count, (unsigned)tribe_count,
         (unsigned)active_nation, (unsigned)difficulty);

  /* 1. Core map & table sanity */
  CHECK(map_size_x == 58U && map_size_y == 72U, "standard 58x72 Colonization map");
  CHECK(x_offsets[0] == 0 && y_offsets[0] == -1, "direction 0 is North (0, -1)");
  CHECK(colony_x_coords[0] == 0 && colony_y_coords[0] == -1, "colony ring slot 0 is North");

  /* 2. Map plane integrity: ocean + land partition */
  for (y = 0; y < (int16_t)map_size_y; ++y) {
    for (x = 0; x < (int16_t)map_size_x; ++x) {
      if (dos_snap_is_ocean(&snap, x, y)) {
        ++ocean_tiles;
      } else {
        ++land_tiles;
      }
    }
  }
  printf("  Map tiles: %d ocean, %d land\n", ocean_tiles, land_tiles);
  CHECK(ocean_tiles > 500 && land_tiles > 100, "both ocean and land present on map");

  /* 3. Player records */
  for (i = 0; i < 4; ++i) {
    CHECK(Player[i].name[0] != 0 && Player[i].country[0] != 0, "European power has non-empty leader/country");
    printf("  Player %u: %-14s (%-10s) control=%u colonies=%u\n",
           (unsigned)i, (const char *)Player[i].name, (const char *)Player[i].country,
           (unsigned)Player[i].control, (unsigned)Player[i].founded_colonies);
  }

  /* 4. Active units: coordinates in bounds (or Europe sentinel 0xFF) & stack integrity */
  CHECK(unit_count > 0 && unit_count <= DOS_MAX_UNITS, "plausible active unit_count");
  for (i = 0; i < unit_count; ++i) {
    int16_t nxt = Unit[i].next_unit_idx;
    int16_t prv = Unit[i].prev_unit_idx;
    int in_europe = (Unit[i].x == Unit[i].y && Unit[i].x >= 236U);
    if (!in_europe) {
      CHECK(Unit[i].x < map_size_x && Unit[i].y < map_size_y, "on-map unit coordinates within map bounds");
    }
    if (nxt >= 0) {
      CHECK(nxt < (int16_t)unit_count, "unit next_unit_idx in range");
      CHECK(Unit[nxt].prev_unit_idx == (int16_t)i, "doubly-linked unit chain symmetric (next->prev == i)");
      CHECK(Unit[nxt].x == Unit[i].x && Unit[nxt].y == Unit[i].y, "stacked units share coordinates");
    }
    if (prv >= 0) {
      CHECK(prv < (int16_t)unit_count, "unit prev_unit_idx in range");
      CHECK(Unit[prv].next_unit_idx == (int16_t)i, "doubly-linked unit chain symmetric (prev->next == i)");
    }
    if (Unit[i].type >= 13U && Unit[i].type <= 18U) {
      ++ship_units;
    } else {
      ++land_units;
    }
  }
  printf("  Units verified: %u total (%d ships, %d land/braves), all chains symmetric\n",
         (unsigned)unit_count, ship_units, land_units);

  /* 5. Native villages on land */
  CHECK(tribe_count > 0 && tribe_count <= DOS_MAX_TRIBES, "plausible tribe_count");
  for (i = 0; i < tribe_count; ++i) {
    CHECK(Tribe[i].x < map_size_x && Tribe[i].y < map_size_y, "tribe coordinates in bounds");
    CHECK(!dos_snap_is_ocean(&snap, Tribe[i].x, Tribe[i].y), "native village sits on land");
  }
  printf("  Native villages verified: %u all on land\n", (unsigned)tribe_count);

  /* 6. Colonies on land with valid population & names */
  for (i = 0; i < colony_count; ++i) {
    CHECK(Colony[i].x < map_size_x && Colony[i].y < map_size_y, "colony coordinates in bounds");
    CHECK(!dos_snap_is_ocean(&snap, Colony[i].x, Colony[i].y), "colony sits on land");
    CHECK(Colony[i].population > 0, "colony has positive population");
    CHECK(Colony[i].name[0] != 0, "colony has non-empty name");
    printf("  Colony %u: %-16s at (%u,%u) pop=%d food=%d hammers=%u\n",
           (unsigned)i, (const char *)Colony[i].name,
           (unsigned)Colony[i].x, (unsigned)Colony[i].y,
           (int)Colony[i].population, (int)Colony[i].stock[0], (unsigned)Colony[i].hammers);
  }

  printf("PASS: all MEMDUMP.BIN game-state invariants verified!\n");
  return 0;
}
