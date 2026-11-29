/* Portable DOS memory-dump snapshot loader and global game-state backing store. */
#include <stdio.h>
#include "dos_snapshot.h"

static void zero_bytes(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}

static void copy_bytes(void *dst, const void *src, size_t n) {
  uint8_t *d = (uint8_t *)dst;
  const uint8_t *s = (const uint8_t *)src;
  size_t i;
  for (i = 0; i < n; ++i) d[i] = s[i];
}

/* Backing definitions for core game-state globals declared in overlay_stubs.h */
struct Unit Unit[DOS_MAX_UNITS];
struct Colony Colony[DOS_MAX_COLONIES];
struct Player Player[DOS_MAX_PLAYERS];
struct Tribe Tribe[DOS_MAX_TRIBES];
uint8_t g_dos_ds[65536];

int8_t x_offsets[9];
int8_t y_offsets[9];
int8_t colony_x_coords[21];
int8_t colony_y_coords[21];

uint8_t active_nation;
uint16_t tribe_count;
uint16_t unit_count;
uint16_t colony_count;
uint8_t difficulty;
uint16_t map_size_x;
uint16_t map_size_y;

static uint16_t rd_u16(const uint8_t *buf, uint32_t off) {
  return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off + 1U] << 8));
}

static int16_t rd_i16(const uint8_t *buf, uint32_t off) {
  return (int16_t)rd_u16(buf, off);
}

static uint32_t rd_u32(const uint8_t *buf, uint32_t off) {
  return (uint32_t)rd_u16(buf, off) | ((uint32_t)rd_u16(buf, off + 2U) << 16);
}

static uint32_t far_ptr_to_linear(const uint8_t *ds, uint16_t ds_off) {
  uint16_t off = rd_u16(ds, ds_off);
  uint16_t seg = rd_u16(ds, (uint16_t)(ds_off + 2U));
  return ((uint32_t)seg << 4) + (uint32_t)off;
}

void dos_snapshot_hydrate_globals(const DosSnapshot *snap) {
  const uint8_t *ds = snap->ds;
  uint16_t i;
  uint16_t j;

  /* Direction & colony ring offsets (DS:0x00B4..0x00F1) */
  for (i = 0; i < 8; ++i) {
    x_offsets[i] = (int8_t)ds[0x00B4U + i];
    y_offsets[i] = (int8_t)ds[0x00BEU + i];
  }
  for (i = 0; i < 20; ++i) {
    colony_x_coords[i] = (int8_t)ds[0x00C8U + i];
    colony_y_coords[i] = (int8_t)ds[0x00DEU + i];
  }

  /* Core counters & map dimensions */
  active_nation = ds[0x5394U];
  tribe_count   = rd_u16(ds, 0x539AU);
  unit_count    = rd_u16(ds, 0x539CU);
  colony_count  = rd_u16(ds, 0x539EU);
  difficulty    = ds[0x53A6U];
  map_size_x    = rd_u16(ds, 0x853AU);
  map_size_y    = rd_u16(ds, 0x853CU);

  /* Units (DS:0x3144, stride 28) */
  zero_bytes(Unit, sizeof(Unit));
  for (i = 0; i < DOS_MAX_UNITS; ++i) {
    uint32_t base = 0x3144UL + (uint32_t)i * 28UL;
    if (base + 28UL > DOS_DS_SIZE) break;
    Unit[i].x              = ds[base + 0x00U];
    Unit[i].y              = ds[base + 0x01U];
    Unit[i].type           = ds[base + 0x02U];
    Unit[i].owner          = ds[base + 0x03U];
    Unit[i].flags          = ds[base + 0x04U];
    Unit[i].moves_spent    = ds[base + 0x05U];
    Unit[i].colony_id      = ds[base + 0x06U];
    Unit[i].sprite         = ds[base + 0x07U];
    Unit[i].order          = ds[base + 0x08U];
    Unit[i].goto_x         = ds[base + 0x09U];
    Unit[i].goto_y         = ds[base + 0x0AU];
    Unit[i].holds_occupied = ds[base + 0x0CU];
    Unit[i].cargo_01       = ds[base + 0x0DU];
    Unit[i].cargo_23       = ds[base + 0x0EU];
    Unit[i].cargo_45       = ds[base + 0x0FU];
    Unit[i].cargo_hold_0   = ds[base + 0x10U];
    Unit[i].cargo_hold_1   = ds[base + 0x11U];
    Unit[i].cargo_hold_2   = ds[base + 0x12U];
    Unit[i].cargo_hold_4   = ds[base + 0x14U];
    Unit[i].cargo_hold_5   = ds[base + 0x15U];
    Unit[i].aux_16         = ds[base + 0x16U];
    Unit[i].profession     = ds[base + 0x17U];
    Unit[i].next_unit_idx  = rd_i16(ds, base + 0x18U);
    Unit[i].prev_unit_idx  = rd_i16(ds, base + 0x1AU);
  }

  /* Players (DS:0x540E, stride 52) */
  zero_bytes(Player, sizeof(Player));
  for (i = 0; i < DOS_MAX_PLAYERS; ++i) {
    uint32_t base = 0x540EUL + (uint32_t)i * 52UL;
    copy_bytes(Player[i].name, ds + base + 0x00U, 24);
    copy_bytes(Player[i].country, ds + base + 0x18U, 24);
    Player[i].control          = ds[base + 0x31U];
    Player[i].founded_colonies = ds[base + 0x32U];
    Player[i].diplomacy        = ds[base + 0x33U];
  }

  /* Native Villages / Tribes (DS:0x54EC, stride 18) */
  zero_bytes(Tribe, sizeof(Tribe));
  for (i = 0; i < DOS_MAX_TRIBES; ++i) {
    uint32_t base = 0x54ECUL + (uint32_t)i * 18UL;
    if (base + 18UL > DOS_DS_SIZE) break;
    Tribe[i].x                 = ds[base + 0x00U];
    Tribe[i].y                 = ds[base + 0x01U];
    Tribe[i].nation            = ds[base + 0x02U];
    Tribe[i].state             = ds[base + 0x03U];
    Tribe[i].population        = ds[base + 0x04U];
    Tribe[i].mission           = ds[base + 0x05U];
    Tribe[i].last_cargo_bought = ds[base + 0x08U];
    Tribe[i].last_cargo_sold   = ds[base + 0x09U];
  }

  /* Colonies (DS:0x5D46, stride 202) */
  zero_bytes(Colony, sizeof(Colony));
  for (i = 0; i < DOS_MAX_COLONIES; ++i) {
    uint32_t base = 0x5D46UL + (uint32_t)i * 202UL;
    if (base + 202UL > DOS_DS_SIZE) break;
    Colony[i].x                      = ds[base + 0x00U];
    Colony[i].y                      = ds[base + 0x01U];
    copy_bytes(Colony[i].name, ds + base + 0x02U, 24);
    Colony[i].nation                 = ds[base + 0x1AU];
    Colony[i].threat_flags           = ds[base + 0x1BU];
    Colony[i].production_bonus_flags = ds[base + 0x1CU];
    Colony[i].status_1d              = ds[base + 0x1DU];
    Colony[i].population             = (int8_t)ds[base + 0x1FU];
    copy_bytes(Colony[i].occupation, ds + base + 0x20U, 32);
    copy_bytes(Colony[i].profession, ds + base + 0x40U, 32);
    copy_bytes(Colony[i].colonist_state_nibbles, ds + base + 0x60U, 16);
    for (j = 0; j < 20; ++j) {
      Colony[i].tiles[j] = (int8_t)ds[base + 0x70U + j];
    }
    copy_bytes(Colony[i].buildings, ds + base + 0x84U, 6);
    Colony[i].aux_flags_8a           = rd_u16(ds, base + 0x8AU);
    Colony[i].aux_8c                 = ds[base + 0x8CU];
    Colony[i].aux_8d                 = ds[base + 0x8DU];
    Colony[i].aux_8e                 = ds[base + 0x8EU];
    Colony[i].aux_8f                 = ds[base + 0x8FU];
    Colony[i].export_mask            = rd_u16(ds, base + 0x90U);
    Colony[i].hammers                = rd_u16(ds, base + 0x92U);
    Colony[i].building_in_production = ds[base + 0x94U];
    Colony[i].storage_capacity_tier  = ds[base + 0x95U];
    Colony[i].school_tier            = ds[base + 0x96U];
    Colony[i].depletion_progress     = ds[base + 0x97U];
    Colony[i].road_bonus_word        = rd_u16(ds, base + 0x98U);
    for (j = 0; j < 16; ++j) {
      Colony[i].stock[j] = rd_i16(ds, base + 0x9AU + (uint32_t)j * 2UL);
    }
    copy_bytes(Colony[i].known_population, ds + base + 0xBAU, 4);
    copy_bytes(Colony[i].known_fortification_level, ds + base + 0xBEU, 4);
    Colony[i].rebel_dividend = rd_u32(ds, base + 0xC2U);
    Colony[i].rebel_divisor  = rd_u32(ds, base + 0xC6U);
  }
}

int dos_snapshot_load_file(const char *path, DosSnapshot *snap) {
  static uint8_t ram[DOS_RAM_BYTES];
  FILE *fp;
  size_t got;
  uint32_t lin_a, lin_b, lin_c, lin_d;

  zero_bytes(snap, sizeof(*snap));
  fp = fopen(path, "rb");
  if (!fp) return -1;
  got = fread(ram, 1, sizeof(ram), fp);
  fclose(fp);
  if (got < DOS_CAPTURED_DS_BASE + DOS_DS_SIZE) return -2;

  copy_bytes(snap->ds, ram + DOS_CAPTURED_DS_BASE, DOS_DS_SIZE);
  snap->map_w = rd_u16(snap->ds, 0x853AU);
  snap->map_h = rd_u16(snap->ds, 0x853CU);
  snap->map_bytes = (uint16_t)(snap->map_w * snap->map_h);
  if (snap->map_bytes == 0 || snap->map_bytes > DOS_MAX_MAP_BYTES) return -3;

  lin_a = far_ptr_to_linear(snap->ds, 0x015CU);
  lin_b = far_ptr_to_linear(snap->ds, 0x0160U);
  lin_c = far_ptr_to_linear(snap->ds, 0x0164U);
  lin_d = far_ptr_to_linear(snap->ds, 0x0168U);

  if (lin_a + snap->map_bytes <= got) copy_bytes(snap->plane_a, ram + lin_a, snap->map_bytes);
  if (lin_b + snap->map_bytes <= got) copy_bytes(snap->plane_b, ram + lin_b, snap->map_bytes);
  if (lin_c + snap->map_bytes <= got) copy_bytes(snap->plane_c, ram + lin_c, snap->map_bytes);
  if (lin_d + snap->map_bytes <= got) copy_bytes(snap->plane_d, ram + lin_d, snap->map_bytes);

  dos_snapshot_hydrate_globals(snap);
  return 0;
}

static void wr_u16(uint8_t *buf, uint32_t off, uint16_t v) {
  buf[off] = (uint8_t)(v & 0xFFU);
  buf[off + 1U] = (uint8_t)((v >> 8) & 0xFFU);
}

static void wr_str(uint8_t *buf, uint32_t off, const char *s, uint32_t max_len) {
  uint32_t i = 0;
  while (i + 1U < max_len && s[i] != '\0') {
    buf[off + i] = (uint8_t)s[i];
    ++i;
  }
  buf[off + i] = 0;
}

void dos_snapshot_init_synthetic(DosSnapshot *snap) {
  static const int8_t dx8[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
  static const int8_t dy8[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
  /* Authentic 16 commodity base prices (Food..Muskets) */
  static const uint8_t base_prices[16] = {
    1, 5, 3, 1, 5, 1, 3, 19, 2, 11, 9, 10, 13, 1, 1, 2
  };
  /* Authentic 14-byte UnitTypeProps table at DS:0x5230 (indices 0..23):
   *   +0x00 name_id (u16), +0x04 move_budget (moves*3), +0x05 defense,
   *   +0x06 attack, +0x07 cargo_capacity (= 0x5234+3), +0x09 hammer_base (*32),
   *   +0x0A tool_base (*10). */
  static const uint8_t hold_caps[24] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 2, 4, 6, 2, 4, 6, 0, 0, 0, 0, 0
  };
  static const uint8_t move_pts[24] = {
    3, 3, 3, 6, 12, 12, 3, 12, 12, 3, 3, 3,
    6, 12, 15, 18, 24, 18, 15, 3, 6, 6, 9, 3
  };
  static const uint8_t def_pts[24] = {
    1, 2, 1, 1, 3, 1, 5, 5, 6, 4, 0, 5,
    1, 2, 6, 10, 8, 16, 24, 1, 2, 2, 3, 0
  };
  static const uint8_t atk_pts[24] = {
    0, 2, 0, 0, 3, 1, 5, 5, 6, 4, 0, 7,
    0, 0, 0, 0, 8, 16, 24, 0, 0, 0, 0, 0
  };
  static const uint8_t ham_base[24] = {
    1, 2, 2, 1, 3, 2, 3, 3, 4, 3, 4, 6,
    1, 4, 6, 10, 8, 16, 32, 1, 2, 2, 3, 0
  };
  static const uint8_t tool_base[24] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4,
    0, 4, 8, 10, 12, 20, 90, 0, 0, 0, 0, 0
  };
  /* Four coastal colonies on distinct landmasses around ocean region 1 */
  static const uint8_t col_x[4] = { 50, 30, 38, 43 };
  static const uint8_t col_y[4] = { 43, 32, 58, 11 };
  static const uint8_t col_nat[4] = { 1, 3, 0, 2 };
  static const uint8_t col_reg[4] = { 10, 8, 12, 2 };
  static const char *col_names[4] = {
    "Quebec", "New Amsterdam", "Jamestown", "Isabella"
  };
  uint16_t x, y, i, n;
  uint8_t *ds = snap->ds;

  zero_bytes(snap, sizeof(*snap));
  snap->map_w = 58;
  snap->map_h = 72;
  snap->map_bytes = (uint16_t)(58U * 72U);

  /* Direction & colony ring offsets */
  for (i = 0; i < 8; ++i) {
    ds[0x00B4U + i] = (uint8_t)dx8[i];
    ds[0x00BEU + i] = (uint8_t)dy8[i];
    ds[0x00C8U + i] = (uint8_t)dx8[i];
    ds[0x00DEU + i] = (uint8_t)dy8[i];
  }

  /* Core header scalars */
  wr_u16(ds, 0x5376U, 1492);
  wr_u16(ds, 0x5378U, 1);
  wr_u16(ds, 0x537AU, 0);
  ds[0x5394U] = 3; /* active_nation = Dutch */
  ds[0x5396U] = 3; /* view_nation = Dutch */
  wr_u16(ds, 0x5398U, 0xFFFFU);
  wr_u16(ds, 0x539AU, 2); /* tribe_count */
  wr_u16(ds, 0x539CU, 4); /* unit_count */
  wr_u16(ds, 0x539EU, 4); /* colony_count */
  ds[0x53A6U] = 0; /* difficulty */
  wr_u16(ds, 0x853AU, 58);
  wr_u16(ds, 0x853CU, 72);

  /* UnitTypeProps (DS:0x5230, stride 14; 23 valid types 0..22 = 0x5230..0x5371;
   * note 0x5376..0x537B holds year/turn/autumn so NEVER iterate past 22!). */
  for (i = 0; i < 23; ++i) {
    uint32_t base = 0x5230UL + (uint32_t)i * 14UL;
    wr_u16(ds, base + 0x00U, (uint16_t)(193U + i));
    ds[base + 0x04U] = move_pts[i];
    ds[base + 0x05U] = def_pts[i];
    ds[base + 0x06U] = atk_pts[i];
    ds[base + 0x07U] = hold_caps[i];
    ds[base + 0x09U] = ham_base[i];
    ds[base + 0x0AU] = tool_base[i];
  }

  /* Authentic 42-entry BuildingRecord table at DS:0x8F82 (stride 12):
   *   +0x00 name_id, +0x02 -1, +0x03 prerequisite_flag, +0x04 next_flag,
   *   +0x06 cargo_map_index, +0x07 tool_cost_base (*10), +0x08 min_pop,
   *   +0x0A hammer_cost (u16). */
  {
    static const struct {
      int8_t pre, nxt, cmap, tcost, minpop;
      uint16_t hcost;
    } bldgs[42] = {
      /* 0..2  Stockade, Fort, Fortress */
      { -1,  1,  0,  0,  3,  64 }, {  0,  2,  0, 10,  3, 120 }, {  1, -1,  0, 20,  8, 320 },
      /* 3..5  Armory, Magazine, Arsenal */
      { -1,  4,  1,  0,  1,  52 }, {  3,  5,  1,  5,  8, 120 }, {  4, -1,  1, 10,  8, 240 },
      /* 6..8  Docks, Drydock, Shipyard */
      { -1,  7,  2,  0,  1,  52 }, {  6,  8,  2,  5,  4,  80 }, {  7, -1,  2, 10,  8, 240 },
      /* 9..11 Town Hall, Town Hall 2, Town Hall 3 */
      { -1, -1,  3,  0,  1,  64 }, {  9, 11,  3,  5,  4,  64 }, { 10, -1,  3, 10,  8, 120 },
      /* 12..14 Schoolhouse, College, University */
      { -1, 13,  4,  0,  4,  64 }, { 12, 14,  4,  5,  8, 160 }, { 13, -1,  4, 10, 10, 200 },
      /* 15..16 Warehouse, Warehouse Expansion */
      { -1, 16,  5,  0,  1,  80 }, { 15, -1,  5,  2,  1,  80 },
      /* 17..20 Stable, Custom House, Printing Press, Newspaper */
      { -1, -1,  5,  0,  1,  64 }, { -1, -1,  6,  5,  1, 160 },
      { -1, 20,  7,  2,  1,  52 }, { 19, -1,  7,  5,  4, 120 },
      /* 21..23 Weaver's House, Shop, Textile Mill */
      { -1, 22,  8,  0,  1,  64 }, { 21, 23,  8,  2,  1,  64 }, { 22, -1,  8, 10,  8, 160 },
      /* 24..26 Tobacconist's House, Shop, Cigar Factory */
      { -1, 25,  9,  0,  1,  64 }, { 24, 26,  9,  2,  1,  64 }, { 25, -1,  9, 10,  8, 160 },
      /* 27..29 Rum Distiller's House, Distillery, Factory */
      { -1, 28, 10,  0,  1,  64 }, { 27, 29, 10,  2,  1,  64 }, { 28, -1, 10, 10,  8, 160 },
      /* 30..31 Capitol, Capitol Expansion */
      { 11, 31,  3, 10, 16, 400 }, { 30, -1,  3, 10, 16, 400 },
      /* 32..34 Fur Trader's House, Trading Post, Factory */
      { -1, 33, 11,  0,  1,  56 }, { 32, 34, 11,  2,  1,  56 }, { 33, -1, 11, 10,  6, 160 },
      /* 35..36 Carpenter's House, Lumber Mill */
      { -1, 36, 12,  0,  1,  39 }, { 35, -1, 12,  0,  3,  52 },
      /* 37..38 Church, Cathedral */
      { -1, 38, 13,  0,  3,  64 }, { 37, -1, 13, 10,  8, 176 },
      /* 39..41 Blacksmith's House, Shop, Iron Works */
      { -1, 40, 14,  0,  1,  64 }, { 39, 41, 14,  2,  1,  64 }, { 40, -1, 14, 10,  8, 240 }
    };
    for (i = 0; i < 42; ++i) {
      uint32_t boff = 0x8F82UL + (uint32_t)i * 12UL;
      wr_u16(ds, boff + 0x00U, (uint16_t)(75U + i));
      ds[boff + 0x02U] = 0xFFU;
      ds[boff + 0x03U] = (uint8_t)bldgs[i].pre;
      ds[boff + 0x04U] = (uint8_t)bldgs[i].nxt;
      ds[boff + 0x06U] = (uint8_t)bldgs[i].cmap;
      ds[boff + 0x07U] = (uint8_t)bldgs[i].tcost;
      ds[boff + 0x08U] = (uint8_t)bldgs[i].minpop;
      wr_u16(ds, boff + 0x0AU, bldgs[i].hcost);
    }
  }

  /* Commodity prices (DS:0x84BC, 4 nations x 16 commodities) */
  for (n = 0; n < 4; ++n) {
    for (i = 0; i < 16; ++i) {
      ds[0x84BCU + n * 16U + i] = base_prices[i];
    }
  }

  /* Authentic seg002 colony production & profession lookup tables */
  {
    static const int8_t prof_cargo[20]   = { -1,-1,-1,-1,-1,-1,-1,-1, 8, 1, 2, 3, 4,-1, 6,14, 5,-1,-1,-1 };
    static const int8_t occ_bldg[9]      = { -1, 9,10,11,12,-1,14,-1,-1 };
    static const int8_t sl_02ca[19]      = { 21,21,21,15,15,15,-1,-1,-1,17,17,17,18,18,18,-1,-1,-1,-1 };
    static const int8_t bldg_type[19]    = { -1,-1,-1,-1,-1,-1,-1,-1,-1,27,24,21,32,35,39, 3,37, 9,12 };
    static const int8_t pstat[25]        = { -1,-1,-1,-1,-1,-1,-1,-1,27,24,21,32,35,39, 3,37, 9,12, 0, 0, 2, 1, 5, 4, 3 };
    static const int8_t pstat2[24]       = { 19,21,20,24,23,22,-1,23,-1,21,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 0 };
    static const uint8_t work_tier[5]    = { 0, 4, 8, 12, 20 };
    static const int8_t cargo_bldg[16]   = { 27,39,24,21,-1,-1,32,-1,35,-1,-1, 9,-1, 0,-1, 0 };
    static const int8_t bldg_cargo[16]   = {  5, 4, 3, 2, 0, 6, 1, 7,10, 9, 8,11,12,13,14, 0 };
    for (i = 0; i < 20; ++i) ds[0x02A2U + i] = (uint8_t)prof_cargo[i];
    for (i = 0; i < 9;  ++i) ds[0x02B6U + i] = (uint8_t)occ_bldg[i];
    for (i = 0; i < 19; ++i) ds[0x02CAU + i] = (uint8_t)sl_02ca[i];
    for (i = 0; i < 19; ++i) ds[0x02F4U + i] = (uint8_t)bldg_type[i];
    for (i = 0; i < 25; ++i) ds[0x02F5U + i] = (uint8_t)pstat[i];
    for (i = 0; i < 24; ++i) ds[0x030EU + i] = (uint8_t)pstat2[i];
    for (i = 0; i < 5;  ++i) ds[0x0329U + i] = work_tier[i];
    for (i = 0; i < 16; ++i) ds[0x8E82U + i] = (uint8_t)cargo_bldg[i];
    for (i = 0; i < 16; ++i) ds[0x8E92U + i] = (uint8_t)bldg_cargo[i];
    /* Base grassland/plains/forest food+sugar+tobacco yields at DS:0x2F7B (stride 16) */
    for (i = 0; i < 29; ++i) {
      uint32_t tb = 0x2F7BUL + (uint32_t)i * 16UL;
      ds[tb + 0] = (i == 25 || i == 26) ? 2U : 3U; /* food/fish */
      ds[tb + 1] = (i == 2 || i == 3) ? 3U : 1U;   /* sugar */
      ds[tb + 2] = (i == 2) ? 3U : 1U;             /* tobacco */
      ds[tb + 4] = ((i & 8U) != 0U) ? 4U : 1U;     /* furs in forest */
      ds[tb + 5] = ((i & 8U) != 0U) ? 6U : 0U;     /* lumber in forest */
    }
  }

  /* Players (DS:0x540E, stride 52) */
  {
    static const char *leaders[4] = { "Walter Raleigh", "Jacques Cartier", "Christopher Columbus", "Michiel de Ruyter" };
    static const char *countries[4] = { "England", "France", "Spain", "Netherlands" };
    for (n = 0; n < 4; ++n) {
      uint32_t base = 0x540EUL + (uint32_t)n * 52UL;
      wr_str(ds, base + 0x00U, leaders[n], 24);
      wr_str(ds, base + 0x18U, countries[n], 24);
      ds[base + 0x31U] = (n == 3) ? 0U : 1U; /* Dutch human, others AI */
      ds[base + 0x32U] = 1U;
    }
  }

  /* Fill map: high seas (26) on east/west border columns (0..2, 55..57),
   * coastal ocean (25) everywhere else, all in ocean region 1. */
  for (y = 0; y < snap->map_h; ++y) {
    for (x = 0; x < snap->map_w; ++x) {
      uint32_t idx = (uint32_t)y * snap->map_w + (uint32_t)x;
      uint8_t terrain = (x <= 2 || x >= 55) ? 26U : 25U;
      snap->plane_a[idx] = terrain;
      snap->plane_b[idx] = 0;
      snap->plane_c[idx] = 1U; /* ocean region 1 */
      snap->plane_d[idx] = 0xF0U;
    }
  }

  /* Carve four 9x9 landmasses (grassland + forested border tiles) centered around
   * each colony, leaving an adjacent ocean tile at (cx-1, cy+1) so every colony
   * is coastal. */
  for (i = 0; i < 4; ++i) {
    int16_t cx = (int16_t)col_x[i];
    int16_t cy = (int16_t)col_y[i];
    int16_t dx, dy;
    uint32_t base = 0x5D46UL + (uint32_t)i * 202UL;

    for (dy = -4; dy <= 4; ++dy) {
      for (dx = -4; dx <= 4; ++dx) {
        int16_t tx = (int16_t)(cx + dx);
        int16_t ty = (int16_t)(cy + dy);
        uint32_t tidx;
        if (dx == -1 && dy == 1) continue; /* coastal ocean bay */
        if (dx <= -2 && dy >= 0) continue; /* open sea channel */
        if (tx < 3 || tx >= 55 || ty < 1 || ty >= 71) continue;
        tidx = (uint32_t)ty * snap->map_w + (uint32_t)tx;
        /* Make east tile (dx==1, dy==0) and outer ring forested (bit 3 = 0x08 -> broadleaf 10)
         * so every starting colony has an adjacent forest for Lumberjacks! */
        snap->plane_a[tidx] = ((dx == 4 || dy == -4 || (dx == 1 && dy == 0)) ? 10U : 2U);
        snap->plane_c[tidx] = col_reg[i];
      }
    }

    /* Mark settlement bit (0x02) in plane_b + owner nibble (col_nat << 4) in plane_c */
    snap->plane_b[(uint32_t)cy * snap->map_w + (uint32_t)cx] |= 0x02U;
    snap->plane_c[(uint32_t)cy * snap->map_w + (uint32_t)cx] =
      (uint8_t)((col_nat[i] << 4) | (col_reg[i] & 0x0FU));

    /* Colony record (with Town Hall + Carpenter's House + coastal harbor flag + 3 workers) */
    ds[base + 0x00U] = col_x[i];
    ds[base + 0x01U] = col_y[i];
    wr_str(ds, base + 0x02U, col_names[i], 24);
    ds[base + 0x1AU] = col_nat[i];
    ds[base + 0x1CU] = 0x40U; /* coastal harbor bit (has sea access to Europe/REF) */
    ds[base + 0x1FU] = 3;     /* population */
    /* Initial worker assignments: 0=Farmer (tile 0=N), 1=Lumberjack (tile 2=E), 2=Carpenter (indoor) */
    ds[base + 0x20U + 0] = 0;  /* OCC_FARMING */
    ds[base + 0x20U + 1] = 5;  /* OCC_LUMBERJACK */
    ds[base + 0x20U + 2] = 13; /* ASSIGN_CARPENTRY */
    ds[base + 0x40U + 0] = 19; /* PROF_FREE_COLONIST */
    ds[base + 0x40U + 1] = 19; /* PROF_FREE_COLONIST */
    ds[base + 0x40U + 2] = 19; /* PROF_FREE_COLONIST */
    {
      int tj;
      for (tj = 0; tj < 20; ++tj) ds[base + 0x70U + (uint32_t)tj] = 0xFFU;
      ds[base + 0x70U + 0] = 0; /* worker 0 on tile 0 (N) */
      ds[base + 0x70U + 2] = 1; /* worker 1 on tile 2 (E) */
    }
    /* Starting free buildings: Town Hall (bit 9 -> byte 1 bit 1) + Carpenter's House (bit 35 -> byte 4 bit 3) */
    ds[base + 0x84U + 1] = 0x02U;
    ds[base + 0x84U + 4] = 0x08U;
    ds[base + 0x94U] = 6;     /* initial build: Docks */
    ds[base + 0x95U] = 0;     /* warehouse tier 0 = 100 cap */
    wr_u16(ds, base + 0x9AU, 50); /* 50 food */
    wr_u16(ds, base + 0x9AU + 5U * 2U, 20); /* 20 lumber */
    /* rebel_divisor = 100, rebel_dividend = 0 */
    wr_u16(ds, base + 0xC6U, 100);
  }

  /* Two native villages on land (region 8 and region 10) */
  {
    static const uint8_t tx[2] = { 33, 52 };
    static const uint8_t ty[2] = { 30, 41 };
    static const uint8_t tnat[2] = { 5, 6 };
    for (i = 0; i < 2; ++i) {
      uint32_t tbase = 0x54ECUL + (uint32_t)i * 18UL;
      uint32_t tidx = (uint32_t)ty[i] * snap->map_w + (uint32_t)tx[i];
      ds[tbase + 0x00U] = tx[i];
      ds[tbase + 0x01U] = ty[i];
      ds[tbase + 0x02U] = tnat[i];
      ds[tbase + 0x04U] = 4;
      snap->plane_b[tidx] |= 0x02U;
      snap->plane_c[tidx] = (uint8_t)((tnat[i] << 4) | (snap->plane_c[tidx] & 0x0FU));
    }
  }

  /* Four baseline units: u[0],u[1] standalone ships; u[2]<->u[3] stacked Caravel+Soldier at (33,41) */
  {
    static const uint8_t ux[4] = { 29, 49, 33, 33 };
    static const uint8_t uy[4] = { 33, 44, 41, 41 };
    static const uint8_t ut[4] = { 13, 13, 13, 1 };
    static const uint8_t uo[4] = { 3, 1, 3, 3 };
    static const int16_t unxt[4] = { -1, -1, 3, -1 };
    static const int16_t uprv[4] = { -1, -1, -1, 2 };
    for (i = 0; i < 4; ++i) {
      uint32_t ubase = 0x3144UL + (uint32_t)i * 28UL;
      uint32_t tidx = (uint32_t)uy[i] * snap->map_w + (uint32_t)ux[i];
      ds[ubase + 0x00U] = ux[i];
      ds[ubase + 0x01U] = uy[i];
      ds[ubase + 0x02U] = ut[i];
      ds[ubase + 0x03U] = uo[i];
      wr_u16(ds, ubase + 0x18U, (uint16_t)unxt[i]);
      wr_u16(ds, ubase + 0x1AU, (uint16_t)uprv[i]);
      snap->plane_b[tidx] |= 0x01U;
      snap->plane_c[tidx] = (uint8_t)((uo[i] << 4) | (snap->plane_c[tidx] & 0x0FU));
    }
  }

  dos_snapshot_hydrate_globals(snap);
}

int dos_snapshot_load_or_synthetic(const char *path, DosSnapshot *snap) {
  if (path != NULL && dos_snapshot_load_file(path, snap) == 0) {
    return 1;
  }
  dos_snapshot_init_synthetic(snap);
  return 0;
}

uint8_t dos_snap_tile_a(const DosSnapshot *snap, int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= (int16_t)snap->map_w || y >= (int16_t)snap->map_h) return 0;
  return snap->plane_a[(uint32_t)y * snap->map_w + (uint32_t)x];
}

uint8_t dos_snap_tile_b(const DosSnapshot *snap, int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= (int16_t)snap->map_w || y >= (int16_t)snap->map_h) return 0;
  return snap->plane_b[(uint32_t)y * snap->map_w + (uint32_t)x];
}

uint8_t dos_snap_tile_c(const DosSnapshot *snap, int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= (int16_t)snap->map_w || y >= (int16_t)snap->map_h) return 0;
  return snap->plane_c[(uint32_t)y * snap->map_w + (uint32_t)x];
}

uint8_t dos_snap_tile_d(const DosSnapshot *snap, int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= (int16_t)snap->map_w || y >= (int16_t)snap->map_h) return 0;
  return snap->plane_d[(uint32_t)y * snap->map_w + (uint32_t)x];
}

int dos_snap_is_ocean(const DosSnapshot *snap, int16_t x, int16_t y) {
  uint8_t base = (uint8_t)(dos_snap_tile_a(snap, x, y) & 0x1FU);
  return (base == 25U || base == 26U) ? 1 : 0;
}
