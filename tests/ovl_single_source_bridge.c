/* Single-source native runtime bridge for all 14 linked polymorphic CASM overlays. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "overlay_stubs.h"
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"

/* ============================================================================
 * 1. Unified 64 KB DOS DS + Pointer Translation + Synthetic ES Segment Table
 * ============================================================================ */
/* g_dos_ds[65536] is defined in tests/dos_snapshot.c */

#define MAX_NATIVE_PTR_HANDLES 256
static const void *g_ptr_handles[MAX_NATIVE_PTR_HANDLES];
static uint16_t g_ptr_handle_next = 0;

uint8_t *casm_native_ds_ptr(uint16_t off) {
  if (off >= 0x3144u && off < 0x5230u && (size_t)(off - 0x3144u) < sizeof(struct Unit) * DOS_MAX_UNITS)
    return ((uint8_t *)(void *)Unit) + (off - 0x3144u);
  if (off >= 0x5230u && off < 0x5230u + sizeof(struct UnitTypeProps) * 23u)
    return ((uint8_t *)(void *)UnitTypeProps) + (off - 0x5230u);
  if (off >= 0x540Eu && off < 0x54ECu && (size_t)(off - 0x540Eu) < sizeof(struct Player) * DOS_MAX_PLAYERS)
    return ((uint8_t *)(void *)Player) + (off - 0x540Eu);
  if (off >= 0x54ECu && off < 0x5AD6u && (size_t)(off - 0x54ECu) < sizeof(struct Tribe) * DOS_MAX_TRIBES)
    return ((uint8_t *)(void *)Tribe) + (off - 0x54ECu);
  if (off >= 0x5AD6u && off < 0x5D46u)
    return ((uint8_t *)(void *)NativeNation) + (off - 0x5AD6u);
  if (off >= 0x5D46u && off < 0x8808u && (size_t)(off - 0x5D46u) < sizeof(struct Colony) * DOS_MAX_COLONIES)
    return ((uint8_t *)(void *)Colony) + (off - 0x5D46u);
  if (off >= 0x8808u && off < 0x8808u + sizeof(struct Nation) * 4u)
    return ((uint8_t *)(void *)Nation) + (off - 0x8808u);
  if (off >= 0x00B4u && off < 0x00BDu)
    return ((uint8_t *)(void *)x_offsets) + (off - 0x00B4u);
  if (off >= 0x00BEu && off < 0x00C7u)
    return ((uint8_t *)(void *)y_offsets) + (off - 0x00BEu);
  if (off >= 0x00C8u && off < 0x00DDu)
    return ((uint8_t *)(void *)colony_x_coords) + (off - 0x00C8u);
  if (off >= 0x00DEu && off < 0x00F3u)
    return ((uint8_t *)(void *)colony_y_coords) + (off - 0x00DEu);
  if (off >= 0x9652u && off < 0x9652u + sizeof(struct FoundingFatherRecord) * 25u)
    return ((uint8_t *)(void *)founding_fathers) + (off - 0x9652u);
  if (off >= 0xF000u && off < 0xF000u + MAX_NATIVE_PTR_HANDLES) {
    const void *p = g_ptr_handles[off - 0xF000u];
    if (p) return (uint8_t *)(uintptr_t)p;
  }
  return g_dos_ds + off;
}

uint16_t casm_native_ptr_to_ds16(const void *ptr) {
  const uint8_t *b = (const uint8_t *)ptr;
  if (!b) return 0;
  if (b >= (const uint8_t *)Unit && b < (const uint8_t *)Unit + sizeof(struct Unit) * DOS_MAX_UNITS)
    return (uint16_t)(0x3144u + (size_t)(b - (const uint8_t *)Unit));
  if (b >= (const uint8_t *)UnitTypeProps && b < (const uint8_t *)UnitTypeProps + sizeof(struct UnitTypeProps) * 23u)
    return (uint16_t)(0x5230u + (size_t)(b - (const uint8_t *)UnitTypeProps));
  if (b >= (const uint8_t *)Player && b < (const uint8_t *)Player + sizeof(struct Player) * 4u)
    return (uint16_t)(0x540Eu + (size_t)(b - (const uint8_t *)Player));
  if (b >= (const uint8_t *)Tribe && b < (const uint8_t *)Tribe + sizeof(struct Tribe) * DOS_MAX_TRIBES)
    return (uint16_t)(0x54ECu + (size_t)(b - (const uint8_t *)Tribe));
  if (b >= (const uint8_t *)NativeNation && b < (const uint8_t *)NativeNation + sizeof(struct NativeNation) * 8u)
    return (uint16_t)(0x5AD6u + (size_t)(b - (const uint8_t *)NativeNation));
  if (b >= (const uint8_t *)Colony && b < (const uint8_t *)Colony + sizeof(struct Colony) * DOS_MAX_COLONIES)
    return (uint16_t)(0x5D46u + (size_t)(b - (const uint8_t *)Colony));
  if (b >= (const uint8_t *)Nation && b < (const uint8_t *)Nation + sizeof(struct Nation) * 4u)
    return (uint16_t)(0x8808u + (size_t)(b - (const uint8_t *)Nation));
  if (b >= g_dos_ds && b < g_dos_ds + 65536u)
    return (uint16_t)(b - g_dos_ds);
  {
    uint16_t slot = g_ptr_handle_next++ % MAX_NATIVE_PTR_HANDLES;
    g_ptr_handles[slot] = ptr;
    return (uint16_t)(0xF000u + slot);
  }
}

#define SEG_DS            0x1000u
#define SEG_SS            0x1001u
#define SEG_ROUTE_TABLE   0x1B22u
#define SEG_OVL20_SCRATCH 0x3000u
#define SEG_DYN_BASE      0x2000u
#define MAX_DYN_SEGS      256

static uint8_t g_ovl20_scratch[131072];
static uint8_t *g_dyn_seg_base[MAX_DYN_SEGS];
static uint16_t g_dyn_seg_next = 0;
static uint16_t g_dos_es = SEG_DS;
static uint16_t g_dos_ds_reg = SEG_DS;

static uint16_t register_dyn_seg(const void *base) {
  uint16_t i;
  for (i = 0; i < g_dyn_seg_next && i < MAX_DYN_SEGS; ++i) {
    if (g_dyn_seg_base[i] == (const uint8_t *)base) return (uint16_t)(SEG_DYN_BASE + i);
  }
  {
    uint16_t slot = g_dyn_seg_next % MAX_DYN_SEGS;
    g_dyn_seg_next++;
    g_dyn_seg_base[slot] = (uint8_t *)(uintptr_t)base;
    return (uint16_t)(SEG_DYN_BASE + slot);
  }
}

static uint8_t *resolve_seg_off(uint16_t seg, uint16_t off) {
  extern uint8_t *seg001_map_layer_a;
  extern uint8_t *seg001_map_layer_b;
  extern uint8_t *seg001_map_layer_c;
  extern uint8_t *seg001_map_layer_d;
  if (seg == 1u) return seg001_map_layer_a + off;
  if (seg == 2u) return seg001_map_layer_b + off;
  if (seg == 3u) return seg001_map_layer_c + off;
  if (seg == 4u) return seg001_map_layer_d + off;
  if (seg == SEG_DS || seg == SEG_SS || seg == 0) {
    return casm_native_ds_ptr(off);
  }
  if (seg == SEG_ROUTE_TABLE) {
    extern uint8_t ovl18_trade_routes[];
    return ovl18_trade_routes + off;
  }
  if (seg == SEG_OVL20_SCRATCH) {
    return g_ovl20_scratch + off;
  }
  if (seg >= SEG_DYN_BASE && seg < SEG_DYN_BASE + MAX_DYN_SEGS) {
    uint8_t *base = g_dyn_seg_base[seg - SEG_DYN_BASE];
    if (base) return base + off;
  }
  return g_dos_ds + off;
}

uint16_t dos_get_ds(void) { return g_dos_ds_reg; }
uint16_t dos_get_ss(void) { return SEG_SS; }
uint16_t dos_get_es(void) { return g_dos_es; }
void dos_set_es(uint16_t seg) { g_dos_es = seg; }
void dos_set_ds(uint16_t seg) { g_dos_ds_reg = seg; }

uint16_t dos_load_es_offset(const void *ptr) {
  if (!ptr) { g_dos_es = 0; return 0; }
  {
    const uint8_t *b = (const uint8_t *)ptr;
    uint16_t i, lim = g_dyn_seg_next < MAX_DYN_SEGS ? g_dyn_seg_next : MAX_DYN_SEGS;
    for (i = 0; i < lim; ++i) {
      if (g_dyn_seg_base[i] && b >= g_dyn_seg_base[i] && (size_t)(b - g_dyn_seg_base[i]) < 65536u) {
        g_dos_es = (uint16_t)(SEG_DYN_BASE + i);
        return (uint16_t)(b - g_dyn_seg_base[i]);
      }
    }
    if ((b >= (const uint8_t *)Unit && b < (const uint8_t *)Unit + sizeof(struct Unit) * DOS_MAX_UNITS) ||
        (b >= (const uint8_t *)Colony && b < (const uint8_t *)Colony + sizeof(struct Colony) * DOS_MAX_COLONIES) ||
        (b >= (const uint8_t *)Nation && b < (const uint8_t *)Nation + sizeof(struct Nation) * 4u) ||
        (b >= g_dos_ds && b < g_dos_ds + 65536u)) {
      g_dos_es = SEG_DS;
      return casm_native_ptr_to_ds16(ptr);
    }
    g_dos_es = register_dyn_seg(ptr);
    return 0;
  }
}

uint8_t *dos_make_far_ptr(uint16_t seg, uint16_t off) {
  return resolve_seg_off(seg, off);
}

uint32_t dos_relocated_address(uint16_t seg, uint16_t off) {
  return ((uint32_t)seg << 16) | (uint32_t)off;
}

uint8_t dos_es_load8(uint16_t off) { return *resolve_seg_off(g_dos_es, off); }
uint16_t dos_es_load16(uint16_t off) {
  uint8_t *p = resolve_seg_off(g_dos_es, off);
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
void dos_es_store8(uint16_t off, uint8_t value) { *resolve_seg_off(g_dos_es, off) = value; }
void dos_es_store16(uint16_t off, uint16_t value) {
  uint8_t *p = resolve_seg_off(g_dos_es, off);
  p[0] = (uint8_t)(value & 0xFFu);
  p[1] = (uint8_t)(value >> 8);
}
uint8_t dos_ds_load8(uint16_t off) { return *resolve_seg_off(g_dos_ds_reg, off); }
uint16_t dos_ds_load16(uint16_t off) {
  uint8_t *p = resolve_seg_off(g_dos_ds_reg, off);
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
void dos_ds_store8(uint16_t off, uint8_t value) { *resolve_seg_off(g_dos_ds_reg, off) = value; }
void dos_ds_store16(uint16_t off, uint16_t value) {
  uint8_t *p = resolve_seg_off(g_dos_ds_reg, off);
  p[0] = (uint8_t)(value & 0xFFu);
  p[1] = (uint8_t)(value >> 8);
}

void ovl_single_source_bridge_reset(void) {
  /* Preserve g_dos_ds populated from snap->ds in tr_bind_live_snap()! */
  memset(g_ovl20_scratch, 0, sizeof(g_ovl20_scratch));
  memset(g_ptr_handles, 0, sizeof(g_ptr_handles));
  g_ptr_handle_next = 0;
  memset(g_dyn_seg_base, 0, sizeof(g_dyn_seg_base));
  g_dyn_seg_next = 0;
  g_dos_es = SEG_DS;
  g_dos_ds_reg = SEG_DS;
  /* Point ovl_20 region scratch far pointer (DS:0x23C6/0x23C8) at g_ovl20_scratch */
  CASM_DS_U16(0x23C6) = 0;
  CASM_DS_U16(0x23C8) = SEG_OVL20_SCRATCH;
  /* Map plane size (58*72 = 4176) and 4 Ovl20Surface descriptors (0x85A8..0x85C7) */
  CASM_DS_U16(0x0180) = (uint16_t)(58u * 72u);
  {
    uint16_t si;
    for (si = 0; si < 4u; ++si) {
      uint16_t base = (uint16_t)(0x85A8u + si * 8u);
      CASM_DS_U16(base + 0u) = 72u;   /* height */
      CASM_DS_U16(base + 2u) = 58u;   /* stride */
      CASM_DS_U16(base + 4u) = 0u;    /* offset */
      CASM_DS_U16(base + 6u) = (uint16_t)(si + 1u); /* segment 1..4 -> map_layer_a..d */
    }
  }
  /* Default selected-record DS offsets (Nation[0], Colony[0], Tribe[0], NativeNation[0]) */
  CASM_DS_U16(0x84FC) = 0x8808u;
  CASM_DS_U16(0x8542) = 0x5D46u;
  CASM_DS_U16(0x8D4A) = 0x54ECu;
  CASM_DS_U16(0x8D4E) = 0x5AD6u;
}

void ovl_single_source_sync_ds(void) {
  extern uint8_t terrain_movement_cost_table[32 * 16];
  extern int8_t ovl20_cardinal_dx[4];
  extern int8_t ovl20_cardinal_dy[4];
  extern uint8_t ovl20_resource_score[16];
  static const int8_t assign_input[19] = {
    -1, 9, 10, 11, 12, -1, 14, -1, -1, 1, 2, 3, 4, -1, 6, -1, -1, -1, -1
  };
  static const uint8_t prod_groups[6][4] = {
    {  3, 15, 14, 15 }, { 39, 14,  6, 14 }, { 32, 12,  4, 12 },
    { 27,  9,  1,  9 }, { 24, 10,  2, 10 }, { 21, 11,  3, 11 }
  };
  static const int16_t prof_table[28][4] = {
    { 117, 118, 1, 1100 }, { 119, 120, 2,   -1 }, { 121, 122, 2,   -1 }, { 123, 124, 2,   -1 },
    { 125, 126, 1,   -1 }, { 127, 128, 1,  700 }, { 129, 130, 1,  600 }, { 131, 132, 1,  900 },
    { 133, 134, 1, 1000 }, { 135, 136, 2, 1100 }, { 137, 138, 2, 1200 }, { 139, 140, 2, 1300 },
    { 141, 142, 2,  950 }, { 143, 144, 1, 1000 }, { 145, 146, 2, 1050 }, { 147, 148, 2,  850 },
    { 149, 150, 3, 1500 }, { 151, 152, 3, 1900 }, { 153, 154, 4,   -1 }, { 155, 156, 4,   -1 },
    { 157, 158, 1, 1200 }, { 159, 160, 2, 2000 }, { 161, 162, 1,   -1 }, { 163, 164, 2,   -1 },
    { 165, 166, 3, 1400 }, { 167, 168, 4,   -1 }, { 169, 170, 4,   -1 }, { 171, 172, 4,   -1 }
  };
  static const int8_t market_props[16][9] = {
    {  1,  3,  1,  6,  7,   3,   2,  -1,  0 },
    {  4,  7,  3,  7,  1,   4,   6,  -8,  1 },
    {  3,  5,  2,  5,  1,   4,   8, -10,  1 },
    {  2,  5,  2,  5,  1,   4,   6, -11,  1 },
    {  4,  6,  2,  6,  1,   4,  20, -13,  1 },
    {  2,  2,  2,  2,  4,   3,   2,   0,  0 },
    {  3,  6,  2,  6,  2,   2,   4,  -7,  0 },
    { 20, 20,  2, 20,  0,   8,   1,  -8,  2 },
    {  2,  3,  2, 11,  0,   3,   2,  -3,  0 },
    { 11, 13,  1, 20,  0,   4,   4, -12,  1 },
    { 11, 13,  1, 20,  0,   4,   4, -11,  1 },
    { 11, 13,  1, 20,  0,   4,   4, -13,  1 },
    { 11, 13,  1, 20,  0,   4,   4, -11,  1 },
    {  2,  3,  2, 12,  0,   2,   3,   4,  0 },
    {  2,  2,  2,  9,  0,   2,   2,   5,  0 },
    {  3,  3,  2, 20,  0,   2,   2,   6,  0 }
  };
  static const uint8_t ship_purchase_table[7][6] = {
    { 0, 11, 2, 255, 244,  1 }, /* Artillery    500 */
    { 0, 13, 2, 255, 232,  3 }, /* Caravel     1000 */
    { 0, 14, 4, 255, 208,  7 }, /* Merchantman 2000 */
    { 0, 15, 6, 255, 184, 11 }, /* Galleon     3000 */
    { 0, 16, 3, 255, 208,  7 }, /* Privateer   2000 */
    { 0, 17, 8, 255, 136, 19 }, /* Frigate     5000 */
    { 0, 18, 6, 255, 136, 19 }  /* Man-O-War   5000 */
  };
  uint16_t si;

  memset(g_ovl20_scratch, 0, sizeof(g_ovl20_scratch));
  memset(g_ptr_handles, 0, sizeof(g_ptr_handles));
  g_ptr_handle_next = 0;
  memset(g_dyn_seg_base, 0, sizeof(g_dyn_seg_base));
  g_dyn_seg_next = 0;
  g_dos_es = SEG_DS;
  g_dos_ds_reg = SEG_DS;

  memcpy(g_dos_ds + 0x00A8u, ovl20_cardinal_dx, 4u);
  memcpy(g_dos_ds + 0x00AEu, ovl20_cardinal_dy, 4u);
  memcpy(g_dos_ds + 0x02B6u, assign_input, sizeof(assign_input));
  memcpy(g_dos_ds + 0x0864u, prod_groups, sizeof(prod_groups));
  memcpy(g_dos_ds + 0x2F76u, terrain_movement_cost_table, 32u * 16u);
  g_dos_ds[0x524Eu] = 102u;
  CASM_DS_U16(0x0180u) = (uint16_t)(map_size_x * map_size_y);
  CASM_DS_U16(0x23C6u) = 0u;
  CASM_DS_U16(0x23C8u) = SEG_OVL20_SCRATCH;
  CASM_DS_U16(0x83A6u) = 0x1492u;
  CASM_DS_U16(0x853Au) = map_size_x;
  CASM_DS_U16(0x853Cu) = map_size_y;
  for (si = 0; si < 4u; ++si) {
    uint16_t base = (uint16_t)(0x85A8u + si * 8u);
    uint16_t sbase = (uint16_t)(0x015Cu + si * 4u);
    CASM_DS_U16(base + 0u) = map_size_y;
    CASM_DS_U16(base + 2u) = map_size_x;
    CASM_DS_U16(base + 4u) = 0u;
    CASM_DS_U16(base + 6u) = (uint16_t)(si + 1u);
    CASM_DS_U16(sbase + 0u) = 0u;
    CASM_DS_U16(sbase + 2u) = (uint16_t)(si + 1u);
  }
  for (si = 0; si < 28u; ++si) {
    uint16_t base = (uint16_t)(0x8EA2u + si * 8u);
    CASM_DS_I16(base + 0u) = prof_table[si][0];
    CASM_DS_I16(base + 2u) = prof_table[si][1];
    CASM_DS_I16(base + 4u) = prof_table[si][2];
    CASM_DS_I16(base + 6u) = prof_table[si][3];
  }
  memcpy(g_dos_ds + 0x9652u, founding_fathers, sizeof(struct FoundingFatherRecord) * 25u);
  memcpy(g_dos_ds + 0x96FCu, market_props, sizeof(market_props));
  memcpy(g_dos_ds + 0x978Cu, ship_purchase_table, sizeof(ship_purchase_table));
  memcpy(g_dos_ds + 0x97B2u, ovl20_resource_score, 16u);
  CASM_DS_U16(0x84FCu) = (uint16_t)(0x8808u + (uint16_t)(active_nation & 3u) * 316u);
  CASM_DS_U16(0x8542u) = 0x5D46u;
  CASM_DS_U16(0x8D4Au) = 0x54ECu;
  CASM_DS_U16(0x8D4Eu) = 0x5AD6u;
  CASM_DS_U16(0x9E12u) = (uint16_t)(active_nation & 3u);
}

/* ============================================================================
 * 2. Real CRT Math, Memory, Map, and Gameplay Helpers
 * ============================================================================ */
int32_t crt_lmul_long(int32_t a, int32_t b) { return a * b; }
uint32_t ov06_lmul(uint32_t a, uint32_t b) { return a * b; }
int32_t ovl08_lmul(int32_t a, int32_t b) { return a * b; }
int32_t ovl12_warpath_lmul(int32_t a, int32_t b) { return a * b; }
int32_t euTrade_lmul(int32_t a, int32_t b) { return a * b; }

int32_t crt_signed_long_divide_words(uint16_t num_lo, uint16_t num_hi, uint16_t den_lo, uint16_t den_hi) {
  int32_t num = (int32_t)(((uint32_t)num_hi << 16) | num_lo);
  int32_t den = (int32_t)(((uint32_t)den_hi << 16) | den_lo);
  return den == 0 ? 0 : (num / den);
}

int32_t ov06_ldiv_assign(int32_t a, int32_t b) { return b == 0 ? 0 : (a / b); }
int32_t euTax_labs(int32_t v) { return v < 0 ? -v : v; }

uint8_t *crt_memcpy(uint8_t *dst, uint8_t *src, uint16_t count) {
  if (dst && src && count) memcpy(dst, src, count);
  return dst;
}

uint8_t *ov06_crt_strlwr(uint8_t *s) {
  uint8_t *p = s;
  if (!p) return p;
  while (*p) {
    if (*p >= 'A' && *p <= 'Z') *p = (uint8_t)(*p + ('a' - 'A'));
    ++p;
  }
  return s;
}

void ovl20_far_memset_words(uint16_t off, uint16_t seg, uint16_t val, uint16_t count) {
  uint8_t *p = resolve_seg_off(seg, off);
  uint16_t i;
  for (i = 0; i < count; ++i) {
    p[i * 2] = (uint8_t)(val & 0xFFu);
    p[i * 2 + 1] = (uint8_t)(val >> 8);
  }
}

void ovl03_update_nation_treasury32(uint16_t nation, int32_t delta) {
  if (nation < 4u) Nation[nation].gold += delta;
}
void ai_update_nation_treasury(int16_t nation, int32_t delta) {
  if (nation >= 0 && nation < 4) Nation[nation].gold += delta;
}
void eu23_treasury(int16_t nation, int32_t delta) {
  if (nation >= 0 && nation < 4) Nation[nation].gold += delta;
}
void euM_append_treasury(int16_t nation, int32_t delta) {
  if (nation >= 0 && nation < 4) Nation[nation].gold += delta;
}

void ovl12_set_random_seed32(uint32_t seed) {
  extern void ovl16_seed_random(uint16_t s);
  ovl16_seed_random((uint16_t)(seed ^ (seed >> 16)));
}

extern uint8_t screen_read_c(int16_t x, int16_t y);
int16_t ovl12_turn_screen_read_b_word(int16_t x, int16_t y) { return (int16_t)screen_read_b((uint8_t)x, (uint8_t)y); }
int16_t ov14_screen_read_b_word(int16_t x, int16_t y) { return (int16_t)screen_read_b((uint8_t)x, (uint8_t)y); }
int16_t ov06_screen_read_c_nibble(int16_t x, int16_t y) { return (int16_t)(screen_read_c(x, y) & 0x0Fu); }
int16_t ov06_read_visitor_nibble_hi(int16_t x, int16_t y) { return (int16_t)((screen_read_c(x, y) >> 4) & 0x0Fu); }
void ov06_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t val) { set_tile_visitor_nibble(x, y, val); }
void set_visitor_inner_18962(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; }
void ov06_select_tribe(int16_t idx) {
  if (idx >= 0 && idx < DOS_MAX_TRIBES) {
    current_tribe = &Tribe[idx];
    CASM_DS_U16(0x8D4A) = casm_native_ptr_to_ds16(current_tribe);
  }
}
uint32_t ov06_screen_ptr_c_u32(int16_t x, int16_t y) { return screen_ptr_c((uint8_t)x, (uint8_t)y); }
uint32_t ov06_screen_ptr_d_u32(int16_t x, int16_t y) { return screen_ptr_d((uint8_t)x, (uint8_t)y); }

int16_t check_directions_adjacent(uint16_t dir_a, uint16_t dir_b) {
  int16_t d = (int16_t)((dir_a - dir_b) & 7u);
  return (d == 0 || d == 1 || d == 7) ? 1 : 0;
}

int16_t validate_range(int16_t x, int16_t y) {
  return (x >= 0 && x < map_size_x && y >= 0 && y < map_size_y) ? 1 : 0;
}

int16_t get_unit_list_head(int16_t unit_index) {
  int16_t cur = unit_index, guard = 0;
  while (cur >= 0 && cur < (int16_t)unit_count && guard++ < DOS_MAX_UNITS) {
    int16_t prev = Unit[cur].prev_unit_idx;
    if (prev < 0 || prev >= (int16_t)unit_count) break;
    cur = prev;
  }
  return cur;
}

int16_t get_unit_prev_idx(int16_t unit_index) {
  if (unit_index < 0 || unit_index >= (int16_t)unit_count) return -1;
  return Unit[unit_index].prev_unit_idx;
}

extern int16_t delete_unit_from_array(int16_t arg_0);
int16_t remove_unit(int16_t unit_index) { return delete_unit_from_array(unit_index); }
int16_t route_region_at(int16_t x, int16_t y) { return (int16_t)(screen_read_c(x, y) & 0x0Fu); }
uint16_t route_name_count(uint8_t *s) { return s ? (uint16_t)strlen((const char *)s) : 0; }
extern int16_t ovl_07_thunk_1A20__far_191F_0A20(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner);
int16_t ov16_create_unit_kind(uint8_t creation_kind, int16_t x, int16_t y, int16_t owner, uint16_t creation_owner) {
  return ovl_07_thunk_1A20__far_191F_0A20((uint16_t)creation_kind, x, y, (uint16_t)owner, creation_owner);
}
int16_t euC_cp_create_unit(int16_t type, int16_t nation, int16_t x, int16_t y) { return create_unit(type, nation, x, y); }
int16_t euD_assign_or_detach_unit(int16_t u, int16_t x, int16_t y) { (void)u; (void)x; (void)y; return 0; }
int16_t euD_move_and_continue_unit(int16_t u, int16_t x, int16_t y) { return move_unit_to_tile(u, x, y); }
int16_t euD_promote_unit_in_stack(int16_t u) { (void)u; return 0; }
extern int16_t seg001_reg_ax, seg001_reg_dx, seg001_reg_bx, seg001_reg_cx;
extern int16_t check_unit_is_vulnerable(void);
extern int16_t find_nearest_unit_of_nation(void);
extern int16_t ov16_last_preview_score;
extern void ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
int16_t ai_turn_unit_is_busy(int16_t u) { seg001_reg_ax = u; return check_unit_is_vulnerable(); }
int32_t calc_related(int32_t dividend, int32_t divisor) { return divisor == 0 ? 0 : (dividend / divisor); }
void defense_helper_1896E(uint8_t *m, int16_t x, int16_t y, int16_t z) { (void)m; (void)x; (void)y; (void)z; }
int16_t resolve_attack_planner_result(int16_t u, int16_t x, int16_t y, int16_t redraw, int16_t spend_moves) {
  ov16_last_preview_score = 0;
  ov16_resolve_attack(u, x, y, redraw, spend_moves);
  return ov16_last_preview_score;
}
int16_t find_nearest_unit_for_planner(int16_t nation, int16_t u, int16_t x, int16_t y) {
  seg001_reg_ax = nation; seg001_reg_dx = u; seg001_reg_bx = x; seg001_reg_cx = y;
  return find_nearest_unit_of_nation();
}
int16_t order_report_owner_word(int16_t slot, int16_t owner_value) { (void)slot; (void)owner_value; return 0; }
int16_t scout_dialog_result = 0;

extern void ovl06_sorted_insert_words(uint16_t count, int16_t *scores, uint8_t *indices);
void sorted_insert_words(uint16_t count, uint16_t keys_off, uint16_t keys_seg, uint16_t idx_off, uint16_t idx_seg) {
  int16_t *keys = (int16_t *)(void *)resolve_seg_off(keys_seg, keys_off);
  uint8_t *data = resolve_seg_off(idx_seg, idx_off);
  ovl06_sorted_insert_words(count, keys, data);
}
void ov06_sorted_insert_words(int16_t count, int16_t *keys, uint8_t *idxs) {
  if (count > 0) ovl06_sorted_insert_words((uint16_t)count, keys, idxs);
}
void euC_td_sort(int16_t count, uint16_t keys_off, uint16_t keys_seg, uint16_t idx_off, uint16_t idx_seg) {
  sorted_insert_words(count, keys_off, keys_seg, idx_off, idx_seg);
}
void sort_nation_scores(int16_t count, int16_t *keys, int16_t *idxs) {
  int16_t i, j;
  for (i = 0; i < count; ++i) idxs[i] = i;
  for (i = 1; i < count; ++i) {
    int16_t cur = idxs[i];
    int16_t kv = keys[cur];
    j = i - 1;
    while (j >= 0 && keys[idxs[j]] < kv) { idxs[j + 1] = idxs[j]; --j; }
    idxs[j + 1] = cur;
  }
}

uint8_t *trade_itoa(int16_t val, uint8_t *buf, int16_t radix) {
  (void)radix;
  if (buf) { buf[0] = (uint8_t)('0' + (val % 10)); buf[1] = 0; }
  return buf;
}
int16_t compare_route_name_words(uint8_t *name, uint16_t b_off, uint16_t b_seg) {
  const char *a = (const char *)name;
  const char *b = (const char *)resolve_seg_off(b_seg, b_off);
  return (int16_t)strcmp(a, b);
}
void copy_route_caption_words(uint16_t dst_off, uint16_t dst_seg, uint16_t src_off, uint16_t src_seg) {
  char *d = (char *)resolve_seg_off(dst_seg, dst_off);
  const char *s = (const char *)resolve_seg_off(src_seg, src_off);
  strcpy(d, s);
}

static uint8_t g_ov06_dialog_buf[256];
static int16_t g_ov06_choices[16];
static int16_t g_ov06_choice_count = 0;

uint32_t ov06_open_dialog(uint8_t *section, uint8_t *key, int16_t mode) {
  uint16_t off;
  (void)section; (void)key; (void)mode;
  g_ov06_choice_count = 0;
  off = dos_load_es_offset(g_ov06_dialog_buf);
  return ((uint32_t)dos_get_es() << 16) | off;
}
void ov06_add_dialog_option(uint16_t dlg_off, uint16_t dlg_seg, uint8_t *text, int16_t choice_id) {
  (void)dlg_off; (void)dlg_seg; (void)text;
  if (g_ov06_choice_count < 16) g_ov06_choices[g_ov06_choice_count++] = choice_id;
}
int16_t ov06_run_dialog(uint16_t dlg_off, uint16_t dlg_seg) {
  (void)dlg_off; (void)dlg_seg;
  ovl_bridge_stats.father_dialogs++;
  if (ovl_bridge_stats.father_choice_override >= 1 && ovl_bridge_stats.father_choice_override <= 5) {
    return ovl_bridge_stats.father_choice_override;
  }
  if (g_ov06_choice_count > 0) return g_ov06_choices[0];
  return ovl_bridge_stats.king_dialog_response;
}
void ov06_close_dialog(uint16_t dlg_off, uint16_t dlg_seg) { (void)dlg_off; (void)dlg_seg; }

static uint8_t g_ov16_dialog_buf[256];
static int16_t g_ov16_choices[16];
static int16_t g_ov16_choice_count = 0;
uint32_t ov16_open_cargo_dialog(uint8_t *group, uint8_t *key, int16_t flags) {
  uint16_t off;
  (void)group; (void)key; (void)flags;
  g_ov16_choice_count = 0;
  off = dos_load_es_offset(g_ov16_dialog_buf);
  return ((uint32_t)dos_get_es() << 16) | off;
}
void ov16_add_cargo_item(uint16_t dlg_off, uint16_t dlg_seg, uint8_t *text, int16_t choice_id) {
  (void)dlg_off; (void)dlg_seg; (void)text;
  if (g_ov16_choice_count < 16) g_ov16_choices[g_ov16_choice_count++] = choice_id;
}
int16_t ov16_run_cargo_dialog(uint16_t dlg_off, uint16_t dlg_seg) {
  (void)dlg_off; (void)dlg_seg;
  return g_ov16_choice_count > 0 ? g_ov16_choices[0] : 0;
}
void ov16_sort_cargo_holds(int16_t count, int16_t *keys, uint8_t *data) {
  if (count > 0) ovl06_sorted_insert_words((uint16_t)count, keys, data);
}
int16_t euTax_run(void *dlg) { (void)dlg; ovl_bridge_stats.king_dialogs++; return ovl_bridge_stats.king_dialog_response; }
int16_t euTax_notice(uint16_t a, uint16_t b, uint16_t c) { (void)a; (void)b; (void)c; ovl_bridge_stats.king_dialogs++; return ovl_bridge_stats.king_dialog_response; }
int16_t euK_show_tax_event(int16_t a, int16_t b) { (void)a; (void)b; ovl_bridge_stats.king_dialogs++; return ovl_bridge_stats.king_dialog_response; }
int16_t run_dialog_with_override_impl(void *a, int16_t b, int16_t c) { (void)a; (void)b; (void)c; return 0; }

/* ============================================================================
 * 3. Real Cross-Overlay VROOMM Thunk & Veneer Forwarders
 * ============================================================================ */

extern int16_t calculate_ship_adjusted_strength(int16_t unit_index);
extern int16_t choose_ocean_travel_duration(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern int16_t count_europe_units(int16_t * count_output);
extern int16_t create_offmap_unit(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner);
extern int16_t create_special_unit(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner);
extern int16_t europe_routine_1ebc(int16_t unit, int16_t commodity, int16_t requested);
extern int16_t europe_routine_1f0c(int16_t unit_index, int16_t cargo_slot, int16_t max_amount);
extern int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first);
extern int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker);
extern int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank);
extern int16_t ovl19_compute_unit_movement_step(int16_t unit_index);
extern int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y);
extern int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit);
extern int16_t score_ai_nation(int16_t nation);
extern int16_t shift_word_with_feedback(uint16_t * input_word_ptr, int16_t feedback_mask);
extern uint16_t ovl20_label_map_regions(void);
extern uint8_t europe_routine_46d4(int16_t force_specialist);
extern void accumulate_nation_liberty_bells(int16_t nation, int16_t bells);
extern void advance_europe_text_position(void);
extern void announce_foreign_intervention(void);
extern void append_unit_type_to_dialog(int16_t unit_type);
extern void calculate_europe_trade_value(int16_t commodity, int16_t quantity);
extern void confirm_europe_purchase(void);
extern void consume_pioneer_tools(int16_t unit_index);
extern void copy_europe_display_rect(int16_t x, int16_t y, int16_t width, int16_t height);
extern void count_nation_professions(int16_t nation);
extern void draw_europe_background(void);
extern void draw_europe_unit_slots(int16_t unit, int16_t base_x, int16_t threshold, int16_t spacing, int16_t * counter, int16_t color);
extern void erase_europe_cursor(void);
extern void europe_routine_081c(void);
extern void europe_routine_0a26(int16_t redraw);
extern void europe_routine_0b64(int16_t restore_clip);
extern void europe_routine_0d48(int16_t index, int16_t base_x, int16_t threshold, int16_t spacing, int16_t * row, int16_t * x, int16_t * y, int16_t * width, int16_t * height);
extern void europe_routine_0f8c(int16_t redraw);
extern void europe_routine_1456(int16_t redraw);
extern void europe_routine_146c(int16_t index, int16_t base_x, int16_t * row, int16_t * x, int16_t * y, int16_t * width, int16_t * height);
extern void europe_routine_14e2(int16_t unit, int16_t base_x, int16_t * counter, int16_t color);
extern void europe_routine_15aa(int16_t redraw);
extern void europe_routine_1878(int16_t redraw);
extern void europe_routine_18fc(void);
extern void europe_routine_1960(void);
extern void europe_routine_19d8(int16_t mode, int16_t delay_lo, int16_t delay_hi);
extern void europe_routine_1a0c(int16_t text_id_index, int16_t delay_lo, int16_t delay_hi);
extern void europe_routine_1a30(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity);
extern void europe_routine_1b9e(int16_t commodity, int16_t quantity);
extern void europe_routine_1bd2(int16_t unit_index, int16_t drag_kind);
extern void europe_routine_1c64(int16_t unit, int16_t slot);
extern void europe_routine_1cac(int16_t unit, int16_t slot);
extern void europe_routine_1d80(int16_t cargo, int16_t quantity);
extern void europe_routine_1f8e(void);
extern void europe_routine_2a92(int16_t ship_rank);
extern void europe_routine_2edc(void);
extern void europe_routine_30aa(void);
extern void europe_routine_3694(void);
extern void europe_routine_4e8e(void);
extern void europe_routine_4f6e(int16_t key);
extern void europe_routine_5580(void);
extern void find_ocean_exit(int16_t unit_index);
extern void format_europe_unit_details(int16_t commodity);
extern void handle_colonial_unrest(int16_t nation_index);
extern void handle_king_new_war(void);
extern void handle_tax_options(uint8_t * dialog_key, int16_t tax_delta);
extern void land_returning_ship(int16_t unit_index);
extern void move_unit_by_offset(int16_t unit_index, uint8_t * offset_record);
extern void ovl03_process_colony_turn(int16_t colony);
extern void ovl03_remove_colony_and_reindex(int16_t colony);
extern void prepare_europe_message_area(void);
extern void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
extern void process_ocean_travel(void);
extern void rebuild_nation_census(int16_t nation);
extern void refresh_europe_display(void);
extern void remove_last_special_unit(void);
extern void remove_trade_route_stop(int16_t index);
extern void select_europe_nation(int16_t nation_index);
extern void select_trade_route_stop(int16_t index);
extern void show_europe_ship_options(int16_t ship, int16_t mode);
extern void show_europe_trade_confirmation(int16_t lost_city, int16_t fountain);
extern void show_europe_transaction_dialog(void);
extern void tick_ocean_transit(int16_t source_offset, int16_t target_offset);
extern void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter);
extern void update_europe_unit_selection(void);
extern void update_independence_sentiment(int16_t nation);
extern void wait_europe_timer(void);

int16_t append_unit_type_to_dialog_via_thunk(int16_t text_id_index) {
  append_unit_type_to_dialog((int16_t)text_id_index); return 0;
}
int16_t consume_pioneer_tools_veneer(int16_t unit_index) {
  consume_pioneer_tools((int16_t)unit_index); return 0;
}
int16_t euB_query_ship_slot_rect(int16_t slot, int16_t base_y, int16_t columns, int16_t rows, int16_t * x, int16_t * y, int16_t * w, int16_t * h, int16_t * bottom) {
  europe_routine_0d48((int16_t)slot, (int16_t)base_y, (int16_t)columns, (int16_t)rows, (int16_t *)x, (int16_t *)y, (int16_t *)w, (int16_t *)h, (int16_t *)bottom); return 0;
}
int16_t euC_show_europe_dialog_631d(int16_t mode, int16_t delay_lo, int16_t delay_hi) {
  europe_routine_1a0c((int16_t)mode, (int16_t)delay_lo, (int16_t)delay_hi); return 0;
}
int16_t europe_call_1a2e_2args(int16_t commodity, int16_t quantity) {
  calculate_europe_trade_value((int16_t)commodity, (int16_t)quantity); return 0;
}
int16_t europe_call_overlay_render_dispatch_1_638b(void) {
  draw_europe_background(); return 0;
}
int16_t europe_call_ovl_04_thunk_0582_62be(int16_t nation_index) {
  select_europe_nation((int16_t)nation_index); return 0;
}
int16_t europe_call_ovl_04_thunk_1AE0_62cd(int16_t dialog_key_offset, int16_t tax_delta) {
  handle_tax_options((uint8_t *)(void *)casm_native_ds_ptr((uint16_t)dialog_key_offset), (int16_t)tax_delta); return 0;
}
int16_t europe_call_ovl_04_thunk_1AFC_62d2(int16_t force_specialist) {
  return (int16_t)europe_routine_46d4((int16_t)force_specialist);
}
int16_t europe_call_ovl_04_thunk_1B0A_62d7(void) {
  erase_europe_cursor(); return 0;
}
int16_t europe_call_ovl_04_thunk_1B18_62dc(void) {
  wait_europe_timer(); return 0;
}
int16_t europe_call_ovl_04_thunk_1B88_62ff(int16_t ship_rank) {
  europe_routine_2a92((int16_t)ship_rank); return 0;
}
int16_t europe_call_ovl_04_thunk_1BB2_630e(void) {
  confirm_europe_purchase(); return 0;
}
int16_t europe_call_ovl_04_thunk_1BC0_6313(int16_t redraw) {
  europe_routine_1456((int16_t)redraw); return 0;
}
int16_t europe_call_ovl_04_thunk_1BEA_6322(void) {
  update_europe_unit_selection(); return 0;
}
int16_t europe_call_ovl_04_thunk_1C14_6331(int16_t commodity, int16_t quantity) {
  europe_routine_1d80((int16_t)commodity, (int16_t)quantity); return 0;
}
int16_t europe_call_ovl_04_thunk_1C22_6336(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity) {
  europe_routine_1a30((int16_t)commodity, (int16_t)unit_price, (int16_t)is_buy, (int16_t)quantity); return 0;
}
int16_t europe_call_ovl_04_thunk_1C30_633b(int16_t index, int16_t base_x, int16_t row_offset, int16_t x_offset, int16_t y_offset, int16_t width_offset, int16_t height_offset) {
  europe_routine_146c((int16_t)index, (int16_t)base_x, (int16_t *)(void *)casm_native_ds_ptr((uint16_t)row_offset), (int16_t *)(void *)casm_native_ds_ptr((uint16_t)x_offset), (int16_t *)(void *)casm_native_ds_ptr((uint16_t)y_offset), (int16_t *)(void *)casm_native_ds_ptr((uint16_t)width_offset), (int16_t *)(void *)casm_native_ds_ptr((uint16_t)height_offset)); return 0;
}
int16_t europe_call_ovl_04_thunk_1C76_6354(void) {
  europe_routine_081c(); return 0;
}
int16_t europe_call_ovl_04_thunk_1C84_6359(void) {
  handle_king_new_war(); return 0;
}
int16_t europe_call_ovl_04_thunk_1CA0_6363(int16_t key) {
  europe_routine_4f6e((int16_t)key); return 0;
}
int16_t europe_call_ovl_04_thunk_1CAE_6368(void) {
  europe_routine_2edc(); return 0;
}
int16_t europe_call_ovl_04_thunk_1CBC_636d(int16_t update_mode, int16_t commodity_filter) {
  update_europe_market_prices((int16_t)update_mode, (int16_t)commodity_filter); return 0;
}
int16_t europe_call_ovl_04_thunk_1CCA_6372(void) {
  show_europe_transaction_dialog(); return 0;
}
int16_t europe_call_ovl_04_thunk_1CE6_637c(int16_t x, int16_t y, int16_t width, int16_t height) {
  copy_europe_display_rect((int16_t)x, (int16_t)y, (int16_t)width, (int16_t)height); return 0;
}
int16_t europe_call_ovl_04_thunk_1D1E_6390(int16_t unit, int16_t dock_menu) {
  show_europe_ship_options((int16_t)unit, (int16_t)dock_menu); return 0;
}
int16_t europe_call_ovl_04_thunk_1D2C_6395(int16_t from_lost_city, int16_t from_crosses) {
  show_europe_trade_confirmation((int16_t)from_lost_city, (int16_t)from_crosses); return 0;
}
int16_t europe_call_ovl_04_thunk_1D3A_639a(int16_t commodity) {
  format_europe_unit_details((int16_t)commodity); return 0;
}
int16_t europe_call_ovl_04_thunk_1D56_63a4(int16_t unit, int16_t base_x, int16_t counter_offset, int16_t color) {
  europe_routine_14e2((int16_t)unit, (int16_t)base_x, (int16_t *)(void *)casm_native_ds_ptr((uint16_t)counter_offset), (int16_t)color); return 0;
}
int16_t europe_call_ovl_04_thunk_1D72_63ae(int16_t commodity, int16_t quantity) {
  europe_routine_1b9e((int16_t)commodity, (int16_t)quantity); return 0;
}
int16_t europe_call_ovl_04_thunk_1DAA_63c2(void) {
  europe_routine_3694(); return 0;
}
int16_t europe_call_ovl_04_thunk_1DD4_63d1(void) {
  europe_routine_18fc(); return 0;
}
int16_t europe_call_ovl_04_thunk_1DE2_63d6(int16_t redraw) {
  europe_routine_15aa((int16_t)redraw); return 0;
}
int16_t europe_call_ovl_04_thunk_1DF0_63db(int16_t unit, int16_t base_x, int16_t threshold, int16_t spacing, int16_t counter_offset, int16_t color) {
  draw_europe_unit_slots((int16_t)unit, (int16_t)base_x, (int16_t)threshold, (int16_t)spacing, (int16_t *)(void *)casm_native_ds_ptr((uint16_t)counter_offset), (int16_t)color); return 0;
}
int16_t europe_call_ovl_04_thunk_1DFE_63e0(void) {
  refresh_europe_display(); return 0;
}
int16_t europe_call_ovl_04_thunk_1E44_63f9(void) {
  europe_routine_1960(); return 0;
}
int16_t europe_call_ovl_04_thunk_1E52_63fe(int16_t unit, int16_t drag_kind) {
  europe_routine_1c64((int16_t)unit, (int16_t)drag_kind); return 0;
}
int16_t europe_call_ovl_04_thunk_1E60_6403(void) {
  europe_routine_4e8e(); return 0;
}
int16_t europe_call_ovl_04_thunk_1E6E_6408(void) {
  prepare_europe_message_area(); return 0;
}
int16_t europe_call_ovl_04_thunk_1E8A_6412(void) {
  advance_europe_text_position(); return 0;
}
int16_t europe_call_ovl_04_thunk_1E98_6417(void) {
  europe_routine_30aa(); return 0;
}
int16_t europe_call_ovl_04_thunk_1EA6_641c(int16_t unit, int16_t drag_kind) {
  europe_routine_1cac((int16_t)unit, (int16_t)drag_kind); return 0;
}
int16_t europe_call_ovl_04_thunk_1EB4_6421(void) {
  europe_routine_1f8e(); return 0;
}
int16_t europe_local_05fc(int16_t count_output_offset) {
  return (int16_t)count_europe_units((int16_t *)(void *)casm_native_ds_ptr((uint16_t)count_output_offset));
}
int16_t europe_local_0a26(int16_t redraw) {
  europe_routine_0a26((int16_t)redraw); return 0;
}
int16_t europe_local_0b64(int16_t redraw) {
  europe_routine_0b64((int16_t)redraw); return 0;
}
int16_t europe_local_0f8c(int16_t redraw) {
  europe_routine_0f8c((int16_t)redraw); return 0;
}
int16_t europe_local_1878(int16_t redraw) {
  europe_routine_1878((int16_t)redraw); return 0;
}
int16_t europe_local_5580(void) {
  europe_routine_5580(); return 0;
}
int16_t europe_show_unit_event_1db8(int16_t unit_index, int16_t event_id) {
  europe_routine_1bd2((int16_t)unit_index, (int16_t)event_id); return 0;
}
int16_t land_returning_ship_veneer(int16_t unit_index) {
  land_returning_ship((int16_t)unit_index); return 0;
}
void ovl_03_thunk_1254__far_191F_0254(int16_t colony) {
  ovl03_remove_colony_and_reindex((int16_t)colony);
}
void ovl_03_thunk_1950__far_191F_0950(int16_t colony) {
  ovl03_process_colony_turn((int16_t)colony);
}
extern int16_t order_create_colony(int16_t n, int16_t x, int16_t y, int16_t u);
int16_t ovl_03_thunk_19B2__far_191F_09B2(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank) {
  return (int16_t)order_create_colony((int16_t)nation, (int16_t)tile_x, (int16_t)tile_y, (int16_t)founder_rank);
}
void ovl_04_thunk_1A2E__far_191F_0A2E(int16_t arg_06, int16_t arg_08) {
  calculate_europe_trade_value((int16_t)arg_06, (int16_t)arg_08);
}
void ovl_04_thunk_1A90__far_191F_0A90(int16_t arg_06) {
  handle_colonial_unrest((int16_t)arg_06);
}
void ovl_04_thunk_1AE0__far_191F_0AE0(int16_t arg_06, int16_t arg_08) {
  handle_tax_options((uint8_t *)(void *)casm_native_ds_ptr((uint16_t)arg_06), (int16_t)arg_08);
}
void ovl_04_thunk_1C14__far_191F_0C14(int16_t arg_06, int16_t arg_08) {
  europe_routine_1d80((int16_t)arg_06, (int16_t)arg_08);
}
int16_t ovl_04_thunk_1D8E__far_191F_0D8E(int16_t arg_06, int16_t arg_08, int16_t arg_0a) {
  return (int16_t)europe_routine_1ebc((int16_t)arg_06, (int16_t)arg_08, (int16_t)arg_0a);
}
int16_t ovl_04_thunk_1DC6__far_191F_0DC6(int16_t arg_06, int16_t arg_08, int16_t arg_0a) {
  return (int16_t)europe_routine_1f0c((int16_t)arg_06, (int16_t)arg_08, (int16_t)arg_0a);
}
int16_t ovl_04_thunk_1EDA__far_191F_0EDA(int16_t input_word_offset, int16_t feedback_mask) {
  return (int16_t)shift_word_with_feedback((uint16_t *)(void *)casm_native_ds_ptr((uint16_t)input_word_offset), (int16_t)feedback_mask);
}
void ovl_06_thunk_1348__far_191F_0348(void) {
  announce_foreign_intervention();
}
void ovl_06_thunk_19F8__far_191F_09F8(int16_t nation, int16_t bells) {
  accumulate_nation_liberty_bells((int16_t)nation, (int16_t)bells);
}
void ovl_06_thunk_1A66__far_191F_0A66(int16_t nation) {
  update_independence_sentiment((int16_t)nation);
}
void ovl_07_thunk_1A06__far_191F_0A06(void) {
  remove_last_special_unit();
}
int16_t ovl_07_thunk_1A20__far_191F_0A20(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner) {
  return (int16_t)create_special_unit((uint16_t)creation_kind, (int16_t)x, (int16_t)y, (uint16_t)owner, (uint16_t)creation_owner);
}
void ovl_07_thunk_2150__far_1A1F_0150(int16_t unit_index, uint8_t * offset_record) {
  move_unit_by_offset((int16_t)unit_index, (uint8_t *)offset_record);
}
int16_t ovl_07_thunk_21A0__far_1A1F_01A0(int16_t unit_index, int16_t required_space, int16_t relink_first) {
  return (int16_t)find_transport_capacity((int16_t)unit_index, (int16_t)required_space, (int16_t)relink_first);
}
int16_t ovl_07_thunk_21CA__far_1A1F_01CA(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner) {
  return (int16_t)create_offmap_unit((uint16_t)unit_kind, (int16_t)x, (int16_t)y, (uint16_t)owner);
}
void ovl_08_thunk_12EA__far_191F_02EA(int16_t unit_index) {
  find_ocean_exit((int16_t)unit_index);
}
void ovl_08_thunk_1A74__far_191F_0A74(int16_t nation) {
  rebuild_nation_census((int16_t)nation);
}
void ovl_08_thunk_1A82__far_191F_0A82(void) {
  process_ocean_travel();
}
void ovl_08_thunk_1A9E__far_191F_0A9E(int16_t nation) {
  count_nation_professions((int16_t)nation);
}
int16_t ovl_08_thunk_1AEE__far_191F_0AEE(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
  return (int16_t)choose_ocean_travel_duration((int16_t)unit_index, (int16_t)destination_x, (int16_t)destination_y);
}
int16_t ovl_13_thunk_2494__far_1A1F_0494(int16_t nation) {
  return (int16_t)score_ai_nation((int16_t)nation);
}
void ovl_15_thunk_2192__far_1A1F_0192(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y) {
  process_nearby_diplomatic_contacts((int16_t)unit_index_arg, (int16_t)destination_x, (int16_t)destination_y);
}
int16_t ovl_15_thunk_2626__far_1A1F_0626(int16_t unit_index) {
  return (int16_t)calculate_ship_adjusted_strength((int16_t)unit_index);
}
void ovl_16_thunk_1A14__far_191F_0A14(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves) {
  ov16_resolve_attack((int16_t)attacker, (int16_t)target_x, (int16_t)target_y, (int16_t)redraw, (int16_t)spend_moves);
}
int16_t ovl_16_thunk_2458__far_1A1F_0458(int16_t chain_head, int16_t attacker) {
  return (int16_t)ov16_choose_best_defender((int16_t)chain_head, (int16_t)attacker);
}
void ovl_18_thunk_1A3C__far_191F_0A3C(int16_t arg_0) {
  remove_trade_route_stop(arg_0);
}
void ovl_18_thunk_1A4A__far_191F_0A4A(int16_t arg_0) {
  select_trade_route_stop(arg_0);
}
extern int16_t order_choose_goto_direction(int16_t unit_index);
int16_t ovl_19_thunk_2210__far_1A1F_0210(int16_t unit_index) {
  return (int16_t)order_choose_goto_direction((int16_t)unit_index);
}
int16_t ovl_19_thunk_259C__far_1A1F_059C(int16_t delta_x, int16_t delta_y) {
  return (int16_t)ovl19_direction_from_delta((int16_t)delta_x, (int16_t)delta_y);
}
int16_t ovl_19_thunk_25F0__far_1A1F_05F0(int16_t target_x, int16_t target_y, int16_t cost_limit) {
  return (int16_t)ovl19_score_local_path((int16_t)target_x, (int16_t)target_y, (int16_t)cost_limit);
}
uint16_t ovl_20_thunk_27DC__far_1A1F_07DC(void) {
  return (uint16_t)ovl20_label_map_regions();
}
int16_t show_europe_dialog_via_thunk(int16_t mode, int16_t delay_lo, int16_t delay_hi) {
  europe_routine_19d8((int16_t)mode, (int16_t)delay_lo, (int16_t)delay_hi); return 0;
}
int16_t tick_ocean_transit_veneer(int16_t source_offset, int16_t target_offset) {
  tick_ocean_transit((int16_t)source_offset, (int16_t)target_offset); return 0;
}

/* ============================================================================
 * 4. Headless UI / Dialog / Drawing / Audio Stubs
 * ============================================================================ */

void add_route_dialog_item(void * dialog, uint8_t far * caption, int16_t choice) {  (void)dialog; (void)caption; (void)choice; }
void add_route_dialog_item_words(uint16_t offset, uint16_t segment, uint8_t far * caption, int16_t choice) {  (void)offset; (void)segment; (void)caption; (void)choice; }
void ai_turn_poll_mouse(int16_t mode) {  (void)mode; }
void ai_turn_wait_mouse_release(int16_t mode, int16_t button_state) {  (void)mode; (void)button_state; }
int16_t append_far_dialog_text(int16_t field, uint16_t text_offset, uint16_t text_segment) {  (void)field; (void)text_offset; (void)text_segment; return 0; }
void append_route_label(uint8_t * dst, uint16_t resource_id) {  (void)dst; (void)resource_id; }
extern uint8_t far *get_route_cargo_byte_address(int16_t cargo_slot);
extern uint8_t far *get_trade_stop_name(int16_t index);
extern void set_stop_cargo_type(int16_t cargo_slot, int16_t cargo);
uint8_t far * call_route_cargo_address(int16_t cargo_slot) { return get_route_cargo_byte_address(cargo_slot); }
uint8_t far * call_route_stop_name(int16_t index) { return get_trade_stop_name(index); }
void call_write_route_cargo(int16_t cargo_slot, int16_t cargo) { set_stop_cargo_type(cargo_slot, cargo); }
int16_t check_key_pressed(void) {  return 0; }
int16_t check_rect_contains_07E8(int16_t x, int16_t y, int16_t w, int16_t h) {  (void)x; (void)y; (void)w; (void)h; return 0; }
void disable_route_choice_words(uint16_t offset, uint16_t segment, int16_t choice, int16_t disabled) {  (void)offset; (void)segment; (void)choice; (void)disabled; }
extern uint16_t ovl_13_constant_one(void);
extern int16_t purchase_ai_unit(int16_t candidate_index);
int16_t dispatch_ai_constant_one(int16_t candidate_index) { (void)candidate_index; return (int16_t)ovl_13_constant_one(); }
int16_t dispatch_great_message(int16_t field, uint16_t suffix_offset, int16_t line_index) {  (void)field; (void)suffix_offset; (void)line_index; return 0; }
int16_t dispatch_purchase_ai_unit(int16_t candidate_index, int16_t chance) { (void)chance; return purchase_ai_unit(candidate_index); }
int16_t draw_hline_clipped(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3, uint16_t arg_4, uint16_t arg_5, uint16_t arg_6, uint16_t arg_7) {  (void)arg_0; (void)arg_1; (void)arg_2; (void)arg_3; (void)arg_4; (void)arg_5; (void)arg_6; (void)arg_7; return 0; }
void draw_route_centered(uint8_t far * text, int16_t x, int16_t width, int16_t y, int16_t color) {  (void)text; (void)x; (void)width; (void)y; (void)color; }
void draw_route_filled_rect(uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment) {  (void)color; (void)width; (void)height; (void)offset; (void)segment; }
void draw_route_flip_image(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top) {  (void)x; (void)y; (void)left; (void)height; (void)width; (void)top; }
void draw_route_hline(int16_t y, int16_t x0, int16_t x1, uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment) {  (void)y; (void)x0; (void)x1; (void)color; (void)width; (void)height; (void)offset; (void)segment; }
void draw_route_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment) {  (void)left; (void)top; (void)right; (void)color; (void)bottom; (void)width; (void)height; (void)offset; (void)segment; }
void draw_route_sprite(int16_t sprite, uint8_t * surface, int16_t x, int16_t y, uint16_t sprite_offset_word, uint16_t sprite_segment_word) {  (void)sprite; (void)surface; (void)x; (void)y; (void)sprite_offset_word; (void)sprite_segment_word; }
int16_t draw_route_text(uint8_t far * text, int16_t x, int16_t y, int16_t color) {  (void)text; (void)x; (void)y; (void)color; return 0; }
void draw_route_vline(int16_t y0, int16_t y1, int16_t x, uint8_t color, uint16_t width, uint16_t height, uint16_t offset, uint16_t segment) {  (void)y0; (void)y1; (void)x; (void)color; (void)width; (void)height; (void)offset; (void)segment; }
int16_t e1696_draw_text(uint8_t far * text, int16_t x, int16_t y, uint8_t color) {  (void)text; (void)x; (void)y; (void)color; return 0; }
void e1696_fill_rect(int16_t x, int16_t fill_width, int16_t y, uint8_t color, int16_t height, int16_t surface_height, int16_t stride, int16_t buf_off, int16_t buf_seg) {  (void)x; (void)fill_width; (void)y; (void)color; (void)height; (void)surface_height; (void)stride; (void)buf_off; (void)buf_seg; }
void e1696_hline(int16_t first_x, int16_t last_x, int16_t row, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg) {  (void)first_x; (void)last_x; (void)row; (void)color; (void)width; (void)stride; (void)buf_off; (void)buf_seg; }
void e1696_vline(int16_t column, int16_t first_y, int16_t last_y, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg) {  (void)column; (void)first_y; (void)last_y; (void)color; (void)width; (void)stride; (void)buf_off; (void)buf_seg; }
void euAo_add_item(void * dialog, uint8_t * text, int16_t id) {  (void)dialog; (void)text; (void)id; }
void euAo_dialog_add_sprite(void * dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c) {  (void)dialog; (void)sprite_off; (void)sprite_seg; (void)sprite; (void)a; (void)b; (void)c; }
void euAo_free_dialog(void * dialog) {  (void)dialog; }
void * euAo_open_dialog(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
int16_t euAo_run_dialog(void * dialog) {  (void)dialog; return 0; }
void euAo_set_item_state(void * dialog, int16_t id, int16_t state) {  (void)dialog; (void)id; (void)state; }
void euC_cp_add_item(void * dialog, uint8_t * text, int16_t id) {  (void)dialog; (void)text; (void)id; }
void euC_cp_free_dialog(void * dialog) {  (void)dialog; }
void * euC_cp_open_dialog(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
int16_t euC_cp_run_dialog(void * dialog) {  (void)dialog; return 0; }
void euC_cp_set_item_state(void * dialog, int16_t id, int16_t state) {  (void)dialog; (void)id; (void)state; }
void euC_poll_mouse_input_state(int16_t mode) {  (void)mode; }
void euC_td_add_item(void * dialog, uint8_t * text, int16_t id) {  (void)dialog; (void)text; (void)id; }
void euC_td_free_dialog(void * dialog) {  (void)dialog; }
void * euC_td_open_dialog(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
int16_t euC_td_run_dialog(void * dialog) {  (void)dialog; return 0; }
void euC_td_set_item_state(void * dialog, int16_t id, int16_t state) {  (void)dialog; (void)id; (void)state; }
void euC_wait_mouse_release(int16_t mode, int16_t button_state) {  (void)mode; (void)button_state; }
void euD_dialog_add_sprite(uint32_t dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c) {  (void)dialog; (void)sprite_off; (void)sprite_seg; (void)sprite; (void)a; (void)b; (void)c; }
void euD_free_dialog(uint32_t dialog) {  (void)dialog; }
int16_t euD_get_unit_cargo_sprite(int16_t unit) {  (void)unit; return 0; }
uint32_t euD_load_dialog(uint8_t * section, uint16_t variant, uint8_t * key) {  (void)section; (void)variant; (void)key; return 0; }
int16_t euD_run_dialog(uint32_t dialog) {  (void)dialog; return 0; }
void euF_render(int16_t x, int16_t y, uint16_t * surface, int16_t spacing, uint8_t far * text, uint16_t font_offset, uint16_t font_segment) {  (void)x; (void)y; (void)surface; (void)spacing; (void)text; (void)font_offset; (void)font_segment; }
void euM_append_text_id(int16_t text_id) {  (void)text_id; }
int16_t euM_draw_centered_text(uint8_t far * text, int16_t x, int16_t width, int16_t color, int16_t y, int16_t h) {  (void)text; (void)x; (void)width; (void)color; (void)y; (void)h; return 0; }
void euQ_draw_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment) {  (void)left; (void)top; (void)right; (void)color; (void)bottom; (void)surface_height; (void)stride; (void)buffer_offset; (void)buffer_segment; }
void euQ_draw_sprite(int16_t sprite, int16_t x, uint16_t * surface, int16_t y, void * sheet) {  (void)sprite; (void)x; (void)surface; (void)y; (void)sheet; }
int16_t euQ_text_width(int16_t spacing, uint8_t far * text, uint16_t font_offset, uint16_t font_segment) {  (void)spacing; (void)text; (void)font_offset; (void)font_segment; return 0; }
void euR_draw_sprite(int16_t sprite, uint16_t * surface, int16_t x, int16_t y, void * sheet) {  (void)sprite; (void)surface; (void)x; (void)y; (void)sheet; }
void euS_add_item(void * dialog, uint8_t * text, int16_t id) {  (void)dialog; (void)text; (void)id; }
void euS_add_sprite(void * dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c) {  (void)dialog; (void)sprite_off; (void)sprite_seg; (void)sprite; (void)a; (void)b; (void)c; }
void euS_copy_text(int16_t text, uint8_t * output) {  (void)text; (void)output; }
void euS_draw_sprite(int16_t sprite, uint16_t * surface, int16_t x, int16_t y, void * sheet) {  (void)sprite; (void)surface; (void)x; (void)y; (void)sheet; }
void euS_draw_sprite_scaled(int16_t sprite, int16_t x, uint16_t * surface, int16_t scale, int16_t y, void * sheet) {  (void)sprite; (void)x; (void)surface; (void)scale; (void)y; (void)sheet; }
void euS_free_dialog(void * dialog) {  (void)dialog; }
int16_t euS_next_text(void) {  return 0; }
void * euS_open_dialog(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
int16_t euS_run_dialog(void * dialog) {  (void)dialog; return 0; }
void euTax_add(void * dialog, uint8_t far * text, int16_t id) {  (void)dialog; (void)text; (void)id; }
void euTax_format(uint8_t * text) {  (void)text; }
void euTax_free(void * dialog) {  (void)dialog; }
void euTax_next_text(void) {  }
void * euTax_open(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
void euTax_select_text(uint8_t * section, uint8_t * record) {  (void)section; (void)record; }
int16_t europe_call_ovl_04_thunk_1E28_63ef(void) {  return 0; }
void europe_display_and_wait_1(int16_t arg) {  (void)arg; }
int16_t europe_ovl_23_thunk_0652(uint16_t text_offset, int16_t mode) {  (void)text_offset; (void)mode; return 0; }
void free_route_dialog(void * dialog) {  (void)dialog; }
void free_route_dialog_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; }
int16_t fwd_0B22(uint8_t * filename) {  (void)filename; return 0; }
uint16_t get_sprite_display_index(uint16_t cargo_type) {  (void)cargo_type; return 0; }
void highlight_route_choice_words(uint16_t offset, uint16_t segment, int16_t choice) {  (void)offset; (void)segment; (void)choice; }
void independence_append_format(uint8_t * buffer, uint16_t format_id) {  (void)buffer; (void)format_id; }
int16_t load_and_draw_image(uint16_t destination_x, uint16_t source_x, uint16_t source_row, uint16_t height, uint16_t width, uint16_t destination_y) {  (void)destination_x; (void)source_x; (void)source_row; (void)height; (void)width; (void)destination_y; return 0; }
int16_t lookup_dialog_message(uint16_t section_offset, uint16_t key_offset) {  (void)section_offset; (void)key_offset; return 0; }
void * open_route_dialog_group_first(uint8_t * group, uint8_t * key, int16_t flags) {  (void)group; (void)key; (void)flags; return 0; }
uint16_t ov06_blit_rect(int16_t x, int16_t y, int16_t width, uint16_t height, uint16_t dst_height, uint16_t dst_stride, uint16_t dst_offset, uint16_t dst_segment, uint16_t src_height, uint16_t src_stride, uint16_t src_offset, uint16_t src_segment) {  (void)x; (void)y; (void)width; (void)height; (void)dst_height; (void)dst_stride; (void)dst_offset; (void)dst_segment; (void)src_height; (void)src_stride; (void)src_offset; (void)src_segment; return 0; }
void ov06_draw_sprite_clipped(int16_t frame_idx, void * surface, int16_t x_pos, int16_t y_pos, uint16_t sprite_off, uint16_t sprite_seg) {  (void)frame_idx; (void)surface; (void)x_pos; (void)y_pos; (void)sprite_off; (void)sprite_seg; }
void ov06_draw_sprite_scaled(int16_t x_pos, int16_t sprite_index, void * surface, int16_t scale_pct, int16_t y_pos, uint16_t sprite_off, uint16_t sprite_seg) {  (void)x_pos; (void)sprite_index; (void)surface; (void)scale_pct; (void)y_pos; (void)sprite_off; (void)sprite_seg; }
int16_t ov06_get_nation_adjective(int16_t nation) {  (void)nation; return 0; }
uint32_t ov06_load_father_sprite(uint8_t * name, int16_t mode) {  (void)name; (void)mode; return 0; }
int16_t ov06_load_image(uint8_t * name, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment, int16_t option, uint8_t far * palette) {  (void)name; (void)height; (void)stride; (void)offset; (void)segment; (void)option; (void)palette; return 0; }
void ov06_poll_mouse_input_state(int16_t mode) {  (void)mode; }
void ov06_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top) {  (void)x; (void)y; (void)left; (void)height; (void)width; (void)top; }
void ov06_set_music_track(int16_t track) {  (void)track; }
void ov06_upload_palette_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; }
void ov06_wait_for_mouse_release(int16_t mode, int16_t wait_flag) {  (void)mode; (void)wait_flag; }
void ov16_append_cargo_type_name(uint8_t * buffer, uint16_t format_id) {  (void)buffer; (void)format_id; }
void ov16_combat_hook_noop_veneer(int16_t nation) {  (void)nation; }
void ov16_report_coordinate_words(int16_t field, uint16_t low, uint16_t high) {  (void)field; (void)low; (void)high; }
void ov16_resolve_colony_raid_veneer(int16_t attacker_owner, int16_t nearest_colony, int16_t attacker_colony, int16_t unit_removed, int16_t attacker_type) {  (void)attacker_owner; (void)nearest_colony; (void)attacker_colony; (void)unit_removed; (void)attacker_type; }
int16_t ov16_status_text_prompt(uint16_t text_offset, int16_t mode) {  (void)text_offset; (void)mode; return 0; }
int16_t ovl01_show_landfall_message(void) {  return 0; }
struct Ovl23Choice  * ovl03_add_notice_choice_words(uint16_t offset, uint16_t segment, uint8_t * text, int16_t identifier) {  (void)offset; (void)segment; (void)text; (void)identifier; return 0; }
int16_t ovl03_show_notice_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; return 0; }
int16_t ovl12_draw_trade_text(uint8_t far * text, int16_t x, int16_t y, int16_t color) {  (void)text; (void)x; (void)y; (void)color; return 0; }
int16_t ovl12_format_trade_line(uint8_t * buf, uint16_t fmt, uint8_t far * name, int16_t b_value, int16_t a_value) {  (void)buf; (void)fmt; (void)name; (void)b_value; (void)a_value; return 0; }
uint32_t ovl12_load_dialog_1182_bx_ax_dx(uint8_t * section, uint8_t * key, uint16_t variant) {  (void)section; (void)key; (void)variant; return 0; }
extern uint8_t ovl20_read_pixel(int16_t x, int16_t y, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg);
extern void ovl20_write_pixel(int16_t x, int16_t y, uint16_t pixel, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg);
extern void ovl20_fill_rect(int16_t x, int16_t y, int16_t w, uint8_t color, int16_t h_px, uint16_t sh, uint16_t ss, uint16_t so, uint16_t seg);
void ovl20_fill_rect_solid(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg) {
  ovl20_fill_rect(x, y, width, color, height_px, surf_h, surf_stride, surf_off, surf_seg);
}
void ovl20_fill_rect_solid_daxb(int16_t y, int16_t x, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg) {
  ovl20_fill_rect(x, y, width, color, height_px, surf_h, surf_stride, surf_off, surf_seg);
}
void ovl20_puts(uint8_t * msg) {  (void)msg; }
uint8_t ovl20_read_pixel_da(int16_t y, int16_t x, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment) {
  return ovl20_read_pixel(x, y, height, stride, offset, segment);
}
void ovl20_write_pixel_bxa(uint16_t pixel, int16_t x, int16_t y, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment) {
  ovl20_write_pixel(x, y, pixel, height, stride, offset, segment);
}
void ovl20_write_pixel_daxb(int16_t y, int16_t x, uint16_t pixel, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment) {
  ovl20_write_pixel(x, y, pixel, height, stride, offset, segment);
}
int16_t ovl24_seek_record(void) {  return 0; }
int16_t ovl30_draw_tile_label(void) {  return 0; }
int16_t ovl_02_thunk_154C__far_191F_054C(int16_t arg_06, int16_t arg_08) {  (void)arg_06; (void)arg_08; return 0; }
extern int16_t ovl_02_thunk_1594(int16_t unit_id, int16_t cargo_id, int16_t ask_qty);
int16_t ovl_02_thunk_1594__far_191F_0594(int16_t arg_06, int16_t arg_08, int16_t arg_0a) {
  return ovl_02_thunk_1594(arg_06, arg_08, arg_0a);
}
int16_t ovl_02_thunk_15E8__far_191F_05E8(void) {  return 0; }
int16_t ovl_02_thunk_17B0__far_191F_07B0(int16_t arg_06, int16_t arg_08, int16_t arg_0a) {  (void)arg_06; (void)arg_08; (void)arg_0a; return 0; }
int16_t ovl_02_thunk_17D4__far_191F_07D4(int16_t message_index) {  (void)message_index; return 0; }
void ovl_06_thunk_209A(void) {  }
extern void ovl12_remove_village(int16_t tribe_index);
void ovl_12_thunk_1248__far_191F_0248(int16_t tribe_index) { ovl12_remove_village(tribe_index); }
int16_t ovl_12_thunk_216C(int16_t unit_index, int16_t arg_2, int16_t arg_3) {  (void)unit_index; (void)arg_2; (void)arg_3; return 0; }
void ovl_12_thunk_23A4(int16_t unit_index, int16_t arg_2, int16_t arg_3) {  (void)unit_index; (void)arg_2; (void)arg_3; }
void ovl_12_thunk_23B0(int16_t native_nation_index) {  (void)native_nation_index; }
void ovl_12_thunk_23BC(int16_t unit_index) {  (void)unit_index; }
void ovl_12_thunk_23C8(int16_t unit_index, int16_t nation_index, int16_t arg_3) {  (void)unit_index; (void)nation_index; (void)arg_3; }
int16_t ovl_12_thunk_23D4(int16_t unit_index) {  (void)unit_index; return 0; }
void ovl_12_thunk_23E0(int16_t tribe_index) {  (void)tribe_index; }
void ovl_12_thunk_23EC(int16_t unit_index, int16_t nation_index, int16_t arg_3) {  (void)unit_index; (void)nation_index; (void)arg_3; }
int16_t ovl_12_thunk_23F8(int16_t arg_1, int16_t arg_2, int16_t arg_3, int16_t arg_4) {  (void)arg_1; (void)arg_2; (void)arg_3; (void)arg_4; return 0; }
void ovl_12_thunk_2404(int16_t unit_index, int16_t nation_index, int16_t arg_3) {  (void)unit_index; (void)nation_index; (void)arg_3; }
int16_t ovl_12_thunk_2410(int16_t tribe_index) {  (void)tribe_index; return 0; }
int16_t ovl_12_thunk_241C(int16_t unit_index, int16_t nation_index, int16_t arg_3) {  (void)unit_index; (void)nation_index; (void)arg_3; return 0; }
int16_t ovl_12_thunk_2428(int16_t unit_index, int16_t nation_index, int16_t arg_3, int16_t arg_4) {  (void)unit_index; (void)nation_index; (void)arg_3; (void)arg_4; return 0; }
void ovl_12_thunk_2434__far_1A1F_0434(void) {  }
void ovl_12_thunk_244C(int16_t unit_index, int16_t arg_2, int16_t nation_index, int16_t arg_4) {  (void)unit_index; (void)arg_2; (void)nation_index; (void)arg_4; }
extern int16_t handle_diplomatic_encounter(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode);
int16_t ovl_15_thunk_25FC(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode) {
  return handle_diplomatic_encounter(nation, other_nation, unit_index, direction_offset, mode);
}
void ovl_16_thunk_26EC__far_1A1F_06EC(int16_t unused_type) {  (void)unused_type; }
void ovl_17_thunk_2704__far_1A1F_0704(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3, int16_t arg_4, int16_t arg_5, int16_t arg_6, int16_t arg_7, int16_t arg_8, int16_t arg_9, int16_t arg_10, int16_t arg_11, int16_t arg_12) {  (void)arg_0; (void)arg_1; (void)arg_2; (void)arg_3; (void)arg_4; (void)arg_5; (void)arg_6; (void)arg_7; (void)arg_8; (void)arg_9; (void)arg_10; (void)arg_11; (void)arg_12; }
int16_t ovl_18_thunk_271C(uint8_t * key) {  (void)key; return 0; }
void ovl_22_thunk_2062__far_1A1F_0062(int16_t father_id) {  (void)father_id; }
void ovl_23_thunk_0652(uint16_t text_offset, int16_t mode) {  (void)text_offset; (void)mode; }
int16_t ovl_23_thunk_116A__far_191F_016A(struct Ovl23Dialog * dialog) {  (void)dialog; return 0; }
struct Ovl23Choice * ovl_23_thunk_1176__far_191F_0176(struct Ovl23Dialog * dialog, uint8_t * text, int16_t identifier) {  (void)dialog; (void)text; (void)identifier; return 0; }
struct Ovl23Dialog * ovl_23_thunk_1182__far_191F_0182(uint8_t * file, uint16_t variant, uint8_t * section) {  (void)file; (void)variant; (void)section; return 0; }
int16_t ovl_23_thunk_119C__far_191F_019C(uint8_t * text_offset, int16_t context) {  (void)text_offset; (void)context; return 0; }
int16_t ovl_23_thunk_1436__far_191F_0436(uint8_t * file, int16_t initial, uint8_t * section) {
  (void)file; (void)section;
  CASM_DS_I16(0x9CC8) = initial;
  return 0;
}
void ovl_26_thunk_1ABA__far_191F_0ABA(int16_t nation, int16_t won, uint8_t * outcome_message) {  (void)nation; (void)won; (void)outcome_message; }
void ovl_27_thunk_1FDE__far_191F_0FDE(void) {  }
void ovl_30_thunk_112C__far_191F_012C(int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c) {  (void)arg_06; (void)arg_08; (void)arg_0a; (void)arg_0c; }
int16_t ovl_31_thunk_11A8__far_191F_01A8(int16_t arg_06, int16_t arg_08) {  (void)arg_06; (void)arg_08; return 0; }
int16_t render_cursor_to_buffer(int16_t arg_0, int16_t arg_1, int16_t arg_2) {  (void)arg_0; (void)arg_1; (void)arg_2; return 0; }
int16_t render_sprite_with_shadow(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3) {  (void)arg_0; (void)arg_1; (void)arg_2; (void)arg_3; return 0; }
int16_t route_measure_text_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; return 0; }
void route_poll_mouse_input(int16_t mode) {  (void)mode; }
void route_report_far_text_words(int16_t slot, uint16_t offset, uint16_t segment) {  (void)slot; (void)offset; (void)segment; }
void route_wait_mouse_release(int16_t active, int16_t mode) {  (void)active; (void)mode; }
int16_t run_route_dialog(void * dialog) {  (void)dialog; return 0; }
int16_t run_route_dialog_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; return 0; }
void set_route_dialog_font(uint16_t offset, uint16_t segment, uint16_t style) {  (void)offset; (void)segment; (void)style; }
int16_t show_diplomatic_message(uint16_t text_offset, int16_t nation) {  (void)text_offset; (void)nation; return 0; }
int16_t show_europe_dialog_32(int16_t repaint, int32_t timeout) {  (void)repaint; (void)timeout; return 0; }
int16_t show_native_message(uint16_t text_offset, int16_t native_index) {  (void)text_offset; (void)native_index; return 0; }
int16_t show_route_message_group_first(uint8_t * group, uint8_t * key, int16_t flags) {  (void)group; (void)key; (void)flags; return 0; }
void trade_append_format(uint8_t * buf, uint16_t fmt_id) {  (void)buf; (void)fmt_id; }
void trade_menu_add_item(uint8_t * menu, uint8_t * text, int16_t id) {  (void)menu; (void)text; (void)id; }
void trade_menu_close(uint8_t * menu) {  (void)menu; }
uint8_t  * trade_menu_open(uint8_t * section, uint8_t * key, int16_t mode) {  (void)section; (void)key; (void)mode; return 0; }
int16_t trade_menu_run(uint8_t * menu) {  (void)menu; return 0; }
void upload_full_vga_palette(uint8_t far * palette) {  (void)palette; }
struct Ovl23Choice  * visit_add_choice_words(uint16_t offset, uint16_t segment, uint8_t * text, int16_t identifier) {  (void)offset; (void)segment; (void)text; (void)identifier; return 0; }
int16_t visit_show_dialog_words(uint16_t offset, uint16_t segment) {  (void)offset; (void)segment; return 0; }
int16_t visit_sprintf_far(uint8_t * buffer, uint8_t * format, uint8_t * argument) {  (void)buffer; (void)format; (void)argument; return 0; }
int16_t visit_unit_type_attack_by_offset(void) {  return 0; }
int16_t visit_unit_type_by_offset(void) {  return 0; }
void vt_append_cargo_name(uint8_t * buf, int16_t fmt_id) {  (void)buf; (void)fmt_id; }
uint32_t vt_append_choice(uint32_t dialog, uint8_t far * text, int16_t identifier) {  (void)dialog; (void)text; (void)identifier; return 0; }
void vt_free_dialog(uint32_t dialog) {  (void)dialog; }
uint32_t vt_load_dialog(uint8_t * key, uint16_t variant, uint8_t * section) {  (void)key; (void)variant; (void)section; return 0; }
void vt_report_coordinate_words(int16_t field, uint16_t low, uint16_t high) {  (void)field; (void)low; (void)high; }
int16_t vt_run_dialog(uint32_t dialog) {  (void)dialog; return 0; }

/* Single-source seg001 / seg002 bridges into trade_route_harness & ovl_full_bridge */
extern void seg001_display_wrapped_text(uint8_t *t);
extern void seg001_check_game_time(void);
extern int16_t calc_bonuses_inner_18BE0(int16_t x, int16_t y);
extern void advance_turn_inner_18764(void);
extern void advance_turn_inner_187EA(int16_t n, int16_t e);
extern void trade_overlay_apply_credit(int16_t r, int16_t n, int16_t c, int16_t m);
extern int16_t trade_overlay_compute_amount(int16_t a, int16_t b, int16_t c, int16_t d);

void display_wrapped_text(uint8_t *text_ptr) { seg001_display_wrapped_text(text_ptr); }
void check_game_time(void) { seg001_check_game_time(); }
int16_t call_chain_0062_11B4(int16_t arg_0, int16_t arg_1) { (void)arg_0; (void)arg_1; return 0; }
int16_t restore_draw_clip(int16_t x, int16_t y, int16_t right, int16_t mode, int16_t width, int16_t bottom) {
  (void)x; (void)y; (void)right; (void)mode; (void)width; (void)bottom; return 0;
}
uint8_t *dos_far_ptr_from_u32(uint32_t v) {
  return dos_make_far_ptr((uint16_t)(v >> 16), (uint16_t)v);
}
void ovl_01_thunk_062C(void) {}
void ovl_03_thunk_061E(void) {}
void ovl_03_thunk_0644(void) {}
void ovl_04_thunk_05FA(int16_t nation, int16_t mode) { advance_turn_inner_187EA(nation, mode); }
void ovl_05_thunk_0574(void) { advance_turn_inner_18764(); }
void ovl_06_thunk_0668(void) {}
int16_t ovl_11_thunk_09F0(int16_t x, int16_t y) { return calc_bonuses_inner_18BE0(x, y); }
void ovl_11_thunk_0D6C(int16_t resource, int16_t nation, int16_t credit, int16_t mode) {
  trade_overlay_apply_credit(resource, nation, credit, mode);
}
int16_t ovl_11_thunk_0D78(int16_t value, int16_t nation, int16_t x, int16_t y) {
  return trade_overlay_compute_amount(value, nation, x, y);
}
void ovl_12_thunk_0676(void) {}
void ovl_13_thunk_0638(int16_t nation) { (void)nation; }
void ovl_15_thunk_0550(void) {}
void ovl_21_thunk_059A(void) {}
void ovl_26_thunk_05A8(void) {}
void ovl_29_thunk_0772(int16_t saved_bx, int16_t saved_dx, int16_t saved_ax, int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c) {
  set_visitor_inner_18962(saved_bx, saved_dx, saved_ax, arg_06, arg_08, arg_0a, arg_0c);
}
void ovl_30_thunk_077E(uint8_t *message, int16_t x, int16_t y, int16_t z) {
  defense_helper_1896E(message, x, y, z);
}
