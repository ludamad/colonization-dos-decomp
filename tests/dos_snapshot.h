/* Portable DOS memory-dump snapshot loader for Colonization game-logic tests.
 * Compiles cleanly under both modern 64-bit clang (with ASan/UBSan) and
 * Borland C++ 3.1 (C89). Zero raw integer-to-pointer casts. */
#ifndef COLONIZE_DOS_SNAPSHOT_H
#define COLONIZE_DOS_SNAPSHOT_H

#include "../src/overlays/portable_casm.h"
#include "../src/overlays/overlay_stubs.h"

#define DOS_RAM_BYTES        0x100000UL
#define DOS_DS_SIZE          0x10000U
#define DOS_CAPTURED_DS_BASE 0x237E0UL
#define DOS_MAX_UNITS        300
#define DOS_MAX_COLONIES     48
#define DOS_MAX_PLAYERS      4
#define DOS_MAX_TRIBES       84
#define DOS_MAX_MAP_BYTES    8192

typedef struct DosSnapshot {
  uint8_t ds[DOS_DS_SIZE];
  uint8_t plane_a[DOS_MAX_MAP_BYTES]; /* terrain & features (layer A) */
  uint8_t plane_b[DOS_MAX_MAP_BYTES]; /* units / colonies / roads (layer B) */
  uint8_t plane_c[DOS_MAX_MAP_BYTES]; /* region / owner nibbles (layer C) */
  uint8_t plane_d[DOS_MAX_MAP_BYTES]; /* settlement scores / visibility (layer D) */
  uint16_t map_w;
  uint16_t map_h;
  uint16_t map_bytes;
} DosSnapshot;

/* Loads a 1 MB DOS RAM capture (e.g. MEMDUMP.BIN) into `snap` and hydrates the
 * global game-state structs/arrays declared in overlay_stubs.h.
 * Returns 0 on success, non-zero on error. */
int dos_snapshot_load_file(const char *path, DosSnapshot *snap);

/* Initializes a deterministic, self-contained synthetic 58x72 world snapshot
 * (4 European nations, 4 coastal colonies on distinct continents, shared ocean
 * region, high-seas border lanes, realistic UnitTypeProps and commodity prices)
 * so the full test suite runs cleanly with zero external binary files. */
void dos_snapshot_init_synthetic(DosSnapshot *snap);

/* Loads `path` if present (or returns synthetic world if file is absent).
 * Returns 1 if loaded from `path`, 0 if initialized synthetically. */
int dos_snapshot_load_or_synthetic(const char *path, DosSnapshot *snap);

/* Hydrates global game-state structs/arrays from snap->ds. */
void dos_snapshot_hydrate_globals(const DosSnapshot *snap);

/* Map tile helpers operating on the active loaded snapshot. */
uint8_t dos_snap_tile_a(const DosSnapshot *snap, int16_t x, int16_t y);
uint8_t dos_snap_tile_b(const DosSnapshot *snap, int16_t x, int16_t y);
uint8_t dos_snap_tile_c(const DosSnapshot *snap, int16_t x, int16_t y);
uint8_t dos_snap_tile_d(const DosSnapshot *snap, int16_t x, int16_t y);
int dos_snap_is_ocean(const DosSnapshot *snap, int16_t x, int16_t y);

#endif /* COLONIZE_DOS_SNAPSHOT_H */
