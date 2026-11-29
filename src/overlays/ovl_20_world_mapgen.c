/* Readable standalone C99 source for overlay 20 (geography generation,
 * region links, tile suitability and native settlement placement).
 * Original module payload: 11,776 bytes at file offset 0x63880.
 * Keep public thunk names and module-relative offsets stable. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern uint16_t ovl20_label_map_regions(void);
extern int16_t ovl20_find_region_tile(int16_t *out_x, int16_t start_y, int16_t start_x, int16_t ocean, int16_t *out_y);
extern void ovl20_build_region_links(void);
extern int16_t ovl20_write_region_cache(void);
extern int16_t ovl20_read_region_cache(void);
extern void ovl20_score_settlement_tiles(void);
extern void ovl20_stamp_land_corner(int16_t x, int16_t y);
extern void ovl20_walk_land_64(int16_t x, int16_t y);
extern void ovl20_walk_land_branches(int16_t x, int16_t y);
extern void ovl20_walk_land_16(int16_t x, int16_t y);
extern void ovl20_add_land_patch(int16_t isolated);
extern int16_t ovl20_place_ocean_diagonal_gap(int16_t x, int16_t y);
extern void ovl20_generate_rivers(void);
extern void ovl20_generate_world_map(int16_t existing_map);
extern void ovl20_initialize_native_settlements(void);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* The two-pass region labeler, world generator and settlement placement share
 * DOS map planes. Register-lane temporaries (notably accumulator) and dispatch
 * thunks preserve the original Borland calling convention and byte layout.
 * Event-pump results in accumulator represent the clobbered AX lane. */
/* DS:0x8D14 name records are six bytes; this word index base is
  0x8D14 / 2. The other bases are signed 16-bit DS displacements. */
enum Ovl20TableDisplacements {
  OVL20_TRIBE_NAME_WORD_BASE = 0x468A,
  OVL20_REGION_SIZES_BASE = -0x7A38,
  OVL20_COARSE_OCCUPIED_BASE = -0x6056
};
/* Region IDs are stored in a four-bit plane; coarse links use a 15 by 18 grid. */
enum Ovl20MapLimits {
  OVL20_REGION_LIMIT = 15,
  OVL20_REGION_SLOTS = 16,
  OVL20_REGION_SCRATCH_WORDS = 16384,
  OVL20_REGION_SCRATCH_LAST = 16383,
  OVL20_COARSE_LINK_BYTES = 270,
  OVL20_RIVER_ATTEMPT_LIMIT = 512,
  OVL20_NATIVE_SITE_ATTEMPT_LIMIT = 12000,
  OVL20_SETTLEMENT_LIMIT = 84,
  OVL20_TERRAIN_ARCTIC = 24
};

/* Settlement terrain scores and packed record fields. */
#ifdef __CASM__
/* @casm-mem addr=0x97B2 */
extern uint8_t ovl20_resource_score[];
#else
#define ovl20_resource_score (((uint8_t *)(void *)(g_dos_ds + 0x97B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F79 */
extern uint8_t ovl20_terrain_score[];
#else
#define ovl20_terrain_score (((uint8_t *)(void *)(g_dos_ds + 0x2F79)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54EC */
extern uint8_t ovl20_tribe_x_at_offset[];
#else
#define ovl20_tribe_x_at_offset (((uint8_t *)(void *)((uint8_t *)(void *)Tribe)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54ED */
extern uint8_t ovl20_tribe_y_at_offset[];
#else
#define ovl20_tribe_y_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54EE */
extern uint8_t ovl20_tribe_nation_at_offset[];
#else
#define ovl20_tribe_nation_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void ovl20_initialize_seed(uint16_t seed);
#else
#define ovl20_initialize_seed call_palette_update
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E88 */
extern uint8_t ovl20_tribes_key[7];
#else
#define ovl20_tribes_key (((uint8_t *)(void *)(g_dos_ds + 0x1E88)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E8F */
extern uint8_t ovl20_names_key[6];
#else
#define ovl20_names_key (((uint8_t *)(void *)(g_dos_ds + 0x1E8F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2166 */
extern uint8_t ovl20_america_map[9];
#else
#define ovl20_america_map (((uint8_t *)(void *)(g_dos_ds + 0x2166)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E9F */
extern uint8_t ovl20_tribe_filename_suffix[];
#else
#define ovl20_tribe_filename_suffix (((uint8_t *)(void *)(g_dos_ds + 0x1E9F)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl20Surface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl20TribeProfile {
  uint8_t home_x;
  uint8_t home_y;
  uint8_t growth_weight;
  uint8_t pad_03;
  uint8_t initial_state[5];
  uint8_t pad_09;
  uint16_t counter_a;
  uint16_t nearby_terrain_value;
  uint16_t stock_values[16];
  uint8_t pad_2e[8];
  uint8_t relation_flags[4];
  uint8_t status_bytes[12];
  uint16_t initial_relation[4];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

/* Map plane storage, generation settings, and scratch state. */
#ifdef __CASM__
/* @casm-mem addr=0x015C note="Packed far offset:segment pointer." */
extern uint8_t far *ovl20_terrain_plane;
#else
extern uint8_t *seg001_map_layer_a;
#define ovl20_terrain_plane ((uint8_t far *)(void *)seg001_map_layer_a)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0160 note="Packed far offset:segment pointer." */
extern uint8_t far *ovl20_land_plane;
#else
extern uint8_t *seg001_map_layer_b;
#define ovl20_land_plane ((uint8_t far *)(void *)seg001_map_layer_b)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0164 note="Packed far offset:segment pointer." */
extern uint8_t far *ovl20_region_plane;
#else
extern uint8_t *seg001_map_layer_c;
#define ovl20_region_plane ((uint8_t far *)(void *)seg001_map_layer_c)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0168 note="Packed far offset:segment pointer." */
extern uint8_t far *ovl20_shape_plane;
#else
extern uint8_t *seg001_map_layer_d;
#define ovl20_shape_plane ((uint8_t far *)(void *)seg001_map_layer_d)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0180 */
extern uint16_t ovl20_plane_bytes;
#else
#define ovl20_plane_bytes ((((casm_u_u16 *)(void *)(g_dos_ds + 0x0180))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0190 */
extern uint16_t ovl20_world_seed;
#else
#define ovl20_world_seed ((*(uint16_t *)(void *)&resource_seed))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0192 */
extern uint16_t ovl20_world_seed_aux;
#else
#define ovl20_world_seed_aux ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)terrain_resource_table)))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD4 */
extern int16_t ovl20_building_links;
#else
#define ovl20_building_links ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E7E */
extern int16_t ovl20_land_amount;
#else
#define ovl20_land_amount ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1E7E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E80 */
extern int16_t ovl20_land_shape;
#else
#define ovl20_land_shape ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1E80))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E82 */
extern int16_t ovl20_temperature;
#else
#define ovl20_temperature ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1E82))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E84 */
extern int16_t ovl20_climate;
#else
#define ovl20_climate ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1E84))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E86 */
extern int16_t ovl20_variation;
#else
#define ovl20_variation ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1E86))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D1E */
extern int8_t ovl20_walk_right;
#else
#define ovl20_walk_right ((*(int8_t *)(void *)(g_dos_ds + 0x2D1E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D1F */
extern int8_t ovl20_walk_bottom;
#else
#define ovl20_walk_bottom ((*(int8_t *)(void *)(g_dos_ds + 0x2D1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D20 */
extern int8_t ovl20_walk_left;
#else
#define ovl20_walk_left ((*(int8_t *)(void *)(g_dos_ds + 0x2D20)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D21 */
extern int8_t ovl20_walk_top;
#else
#define ovl20_walk_top ((*(int8_t *)(void *)(g_dos_ds + 0x2D21)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D22 */
extern int16_t ovl20_land_tally;
#else
#define ovl20_land_tally ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2D22))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ovl20_native_seed;
#else
#define ovl20_native_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85A8 */
extern struct Ovl20Surface ovl20_terrain_surface;
#else
#define ovl20_terrain_surface ((*(struct Ovl20Surface *)(void *)(g_dos_ds + 0x85A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85B0 */
extern struct Ovl20Surface ovl20_land_surface;
#else
#define ovl20_land_surface ((*(struct Ovl20Surface *)(void *)(g_dos_ds + 0x85B0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85B8 */
extern struct Ovl20Surface ovl20_region_surface;
#else
#define ovl20_region_surface ((*(struct Ovl20Surface *)(void *)(g_dos_ds + 0x85B8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85C0 */
extern struct Ovl20Surface ovl20_shape_surface;
#else
#define ovl20_shape_surface ((*(struct Ovl20Surface *)(void *)(g_dos_ds + 0x85C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85C8 */
extern uint16_t ovl20_region_sizes[16];
#else
#define ovl20_region_sizes (((uint16_t *)(void *)(g_dos_ds + 0x85C8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85E8 */
extern uint8_t ovl20_land_links[270];
#else
#define ovl20_land_links (((uint8_t *)(void *)(g_dos_ds + 0x85E8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x86F6 */
extern uint8_t ovl20_ocean_links[270];
#else
#define ovl20_ocean_links (((uint8_t *)(void *)(g_dos_ds + 0x86F6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5AD6 */
extern struct Ovl20TribeProfile ovl20_profiles[8];
#else
#define ovl20_profiles (((struct Ovl20TribeProfile *)(void *)((uint8_t *)(void *)NativeNation)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4E */
extern struct Ovl20TribeProfile *ovl20_profile;
#else
#define ovl20_profile (((struct Ovl20TribeProfile *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4E))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x945E */
extern uint16_t ovl20_region_good_tiles[16];
#else
#define ovl20_region_good_tiles (((uint16_t *)(void *)(g_dos_ds + 0x945E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x962A */
extern uint8_t ovl20_profile_has_site[8];
#else
#define ovl20_profile_has_site (((uint8_t *)(void *)(g_dos_ds + 0x962A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9FAA */
extern uint8_t ovl20_coarse_occupied[270];
#else
#define ovl20_coarse_occupied (((uint8_t *)(void *)(g_dos_ds + 0x9FAA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA372 */
extern uint8_t ovl20_candidate_x[256];
#else
#define ovl20_candidate_x (((uint8_t *)(void *)(g_dos_ds + 0xA372)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA472 */
extern uint8_t ovl20_candidate_y[256];
#else
#define ovl20_candidate_y (((uint8_t *)(void *)(g_dos_ds + 0xA472)))
#endif
/* @casm-stub addr=0x1A1F:0x0868 cc=far-callee reg-args=ax,dx */
extern uint8_t ovl20_read_pixel(int16_t x, int16_t y, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x0872 cc=far-callee reg-args=ax,dx,bx */
extern void ovl20_write_pixel(int16_t x, int16_t y, uint16_t pixel, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);

/* Same-segment dispatch thunks preserve the original VROOMM call path. */
#ifdef __CASM__
/* @casm-stub addr=0x2488 seg=0x008D cc=far-caller */
extern void ovl20_dispatch_walk_land_branches(int16_t x, int16_t y);
#else
#define ovl20_dispatch_walk_land_branches ovl20_walk_land_branches
#endif
#ifdef __CASM__
/* @casm-stub addr=0x248D seg=0x008D cc=far-caller */
extern void ovl20_dispatch_walk_land_16(int16_t x, int16_t y);
#else
#define ovl20_dispatch_walk_land_16 ovl20_walk_land_16
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2492 seg=0x008D cc=far-caller */
extern void ovl20_dispatch_add_land_patch(int16_t isolated);
#else
#define ovl20_dispatch_add_land_patch ovl20_add_land_patch
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2497 seg=0x008D cc=far-caller */
extern int16_t ovl20_dispatch_place_ocean_diagonal_gap(int16_t x, int16_t y);
#else
#define ovl20_dispatch_place_ocean_diagonal_gap ovl20_place_ocean_diagonal_gap
#endif
#ifdef __CASM__
/* @casm-stub addr=0x249C seg=0x008D cc=far-caller */
extern void ovl20_dispatch_generate_rivers(void);
#else
#define ovl20_dispatch_generate_rivers ovl20_generate_rivers
#endif
#ifdef __CASM__
/* @casm-stub addr=0x24A1 seg=0x008D cc=far-caller */
extern void ovl20_dispatch_walk_land_64(int16_t x, int16_t y);
#else
#define ovl20_dispatch_walk_land_64 ovl20_walk_land_64
#endif

#ifdef __CASM__
/* @casm-mem addr=0x00A8 */
extern int8_t ovl20_cardinal_dx[4];
#else
#define ovl20_cardinal_dx (((int8_t *)(void *)(g_dos_ds + 0x00A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00AE */
extern int8_t ovl20_cardinal_dy[4];
#else
#define ovl20_cardinal_dy (((int8_t *)(void *)(g_dos_ds + 0x00AE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E46 */
extern uint8_t ovl20_region_overflow_msg[];
#else
#define ovl20_region_overflow_msg (((uint8_t *)(void *)(g_dos_ds + 0x1E46)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x853A note="Low byte of map_size_x." */
extern uint8_t ovl20_map_size_x_lo;
#else
#define ovl20_map_size_x_lo ((*(uint8_t *)(void *)(g_dos_ds + 0x853A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x853C note="Low byte of map_size_y." */
extern uint8_t ovl20_map_size_y_lo;
#else
#define ovl20_map_size_y_lo ((*(uint8_t *)(void *)(g_dos_ds + 0x853C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883A note="Nation record (stride 316) start x; seen as [bx-0x77c6] at +0x244B." */
extern uint8_t ovl20_nation_start_x[];
#else
#define ovl20_nation_start_x (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x32)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883B note="Nation record (stride 316) start y; seen as [bx-0x77c5] at +0x2452." */
extern uint8_t ovl20_nation_start_y[];
#else
#define ovl20_nation_start_y (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x33)))
#endif
/* Register-order variants retain Borland argument evaluation order. */
/* @casm-stub addr=0x1A1F:0x0872 cc=far-callee reg-args=dx,ax,bx */
extern void ovl20_write_pixel_daxb(int16_t y, int16_t x, uint16_t pixel, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void ovl20_fill_rect_solid(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=dx,ax,bx */
extern void ovl20_fill_rect_solid_daxb(int16_t y, int16_t x, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=bx,ax,dx */
extern void ovl20_draw_rect_outline(int16_t right, int16_t top, int16_t left, uint8_t color, int16_t bottom, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg);
/* @casm-stub addr=0x181F:0x070E cc=far-caller */
extern uint8_t far *ovl20_screen_ptr_a(int16_t x, int16_t y);
#ifdef __CASM__
/* @casm-mem addr=0x1E95 */
extern uint8_t ovl20_default_tribe_file[];
#else
#define ovl20_default_tribe_file (((uint8_t *)(void *)(g_dos_ds + 0x1E95)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2174 */
extern int16_t ovl20_america_flag;
#else
#define ovl20_america_flag ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2174))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x23C6 */
extern uint16_t ovl20_region_scratch_off;
#else
#define ovl20_region_scratch_off ((((casm_u_u16 *)(void *)(g_dos_ds + 0x23C6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x23C8 */
extern uint16_t ovl20_region_scratch_seg;
#else
#define ovl20_region_scratch_seg ((((casm_u_u16 *)(void *)(g_dos_ds + 0x23C8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern uint8_t ovl20_unit_home_at_offset[];
#else
#define ovl20_unit_home_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5388 */
extern int16_t ovl20_custom_map_flag;
#else
#define ovl20_custom_map_flag ((((casm_u_i16 *)(void *)(g_dos_ds + 0x5388))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ovl20_player_ai_bytes[];
#else
#define ovl20_player_ai_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54EF */
extern uint8_t ovl20_tribe_flags_at_offset[];
#else
#define ovl20_tribe_flags_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D14 */
extern uint8_t ovl20_tribe_name_bytes[];
#else
#define ovl20_tribe_name_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8D14)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D50 */
extern int16_t ovl20_created_tribe_nation;
#else
#define ovl20_created_tribe_nation ((*(int16_t *)(void *)&current_colony_id_plus4))
#endif
/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void ovl20_puts(uint8_t *msg);
/* @casm-stub addr=0x0D1D:0x11FA cc=far-caller */
extern void ovl20_far_memset_words(uint16_t offset, uint16_t segment, int16_t value, uint16_t count);
/* @casm-stub addr=0x181F:0x0484 cc=far-callee reg-args=ax */
extern void ovl20_fill_surface(uint8_t color, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x0868 cc=far-callee reg-args=dx,ax */
extern uint8_t ovl20_read_pixel_da(int16_t y, int16_t x, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x0872 cc=far-callee reg-args=bx,ax,dx */
extern void ovl20_write_pixel_bxa(uint16_t pixel, int16_t x, int16_t y, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);

/* Region-link cache file data (DS strings in viceroy/data.casm). */
#ifdef __CASM__
/* @casm-mem addr=0x1E5C */
extern uint8_t ovl20_cache_write_mode[3];
#else
#define ovl20_cache_write_mode (((uint8_t *)(void *)(g_dos_ds + 0x1E5C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E5F */
extern uint8_t ovl20_cache_write_filename[12];
#else
#define ovl20_cache_write_filename (((uint8_t *)(void *)(g_dos_ds + 0x1E5F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E6E */
extern uint8_t ovl20_cache_read_mode[3];
#else
#define ovl20_cache_read_mode (((uint8_t *)(void *)(g_dos_ds + 0x1E6E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E71 */
extern uint8_t ovl20_cache_read_filename[12];
#else
#define ovl20_cache_read_filename (((uint8_t *)(void *)(g_dos_ds + 0x1E71)))
#endif
/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ovl20_open_cache(uint8_t *mode, uint8_t far *filename);

/* resident image 0x1A9CC; target 0000:0000 */

/* Label ocean and land components, merge overlapping runs, and compact IDs into 1..15. */
/* @casm-func addr=0x0000 seg=0x0000 size=855 cc=far-caller save-regs=si locals="scan_x, neighbor_id, in_run, merge_y, overflow_mask, region_id, neighbor_delta, old_id, unused_region_word, x, region_index, merged_id, y, ocean_pass, uint16_t cell_segment, uint16_t cell_offset, uint16_t counts_segment, uint16_t counts_offset, uint16_t output_segment, uint16_t output_offset, uint16_t grid_segment, uint16_t grid_offset, next_id" label=ovl_20_thunk_27DC */
uint16_t ovl20_label_map_regions(void) {
  int16_t accumulator;
  uint8_t low_byte;
  int16_t record_offset;
  /* @casm loc=si */ int16_t table_offset;
  int16_t scan_x;
  int16_t neighbor_id;
  int16_t in_run;
  int16_t merge_y;
  int16_t overflow_mask;
  int16_t region_id;
  int16_t neighbor_delta;
  int16_t old_id;
  int16_t unused_region_word;
  int16_t x;
  int16_t region_index;
  int16_t merged_id;
  int16_t y;
  int16_t ocean_pass;
  uint16_t cell_segment;
  uint16_t cell_offset;
  uint16_t counts_segment;
  uint16_t counts_offset;
  uint16_t output_segment;
  uint16_t output_offset;
  uint16_t grid_segment;
  uint16_t grid_offset;
  int16_t next_id;
  /* @casm form=sub-zero */ accumulator = 0;
  overflow_mask = accumulator;
  {
    uint16_t s_lo = ovl20_region_scratch_off;
    uint16_t s_hi = ovl20_region_scratch_seg;
    counts_offset = s_lo;
    counts_segment = s_hi;
    /* @casm form=imm8 */ s_lo += 0x8000U;
    grid_offset = s_lo;
    grid_segment = s_hi;
  }
  (/* @casm order=rtl form=sub-zero */ ovl20_fill_surface(0, ovl20_region_surface.height,
      ovl20_region_surface.stride, ovl20_region_surface.offset,
      ovl20_region_surface.segment));
  ocean_pass = 1;
  /* @casm branch=near pad=nop */ goto check_region_pass;
scan_adjacent_regions:
  neighbor_delta = -1;
  /* @casm branch=short pad=nop */ goto check_neighbor;
advance_merge_column:
  /* @casm form=inc */ ++scan_x;
check_merge_column:
  accumulator = scan_x;
  if ((int16_t)map_size_x >= accumulator) {
    accumulator = map_size_x;
    accumulator = (int16_t)((int32_t)accumulator * merge_y);
    record_offset = accumulator;
    record_offset += scan_x;
    record_offset <<= 1;
    record_offset += (int16_t)grid_offset;
    dos_set_es(grid_segment);
    cell_offset = (uint16_t)record_offset;
    cell_segment = dos_get_es();
    accumulator = old_id;
    if ((int16_t)dos_es_load16((uint16_t)record_offset) != accumulator) goto advance_merge_column;
    accumulator = merged_id;
    dos_es_store16((uint16_t)record_offset, (uint16_t)accumulator);
    /* @casm branch=short pad=nop */ goto advance_merge_column;
  }
  /* @casm form=inc */ ++merge_y;
check_merge_row:
  accumulator = y;
  if (merge_y <= accumulator) {
    scan_x = 1;
    goto check_merge_column;
  }
adopt_merged_region:
  accumulator = merged_id;
  neighbor_id = accumulator;
  region_id = accumulator;
advance_neighbor:
  /* @casm form=inc */ ++neighbor_delta;
check_neighbor:
  if (neighbor_delta <= 1) {
    accumulator = y;
    /* @casm form=dec */ --accumulator;
    accumulator = (int16_t)((int32_t)accumulator * (int16_t)map_size_x);
    record_offset = accumulator;
    record_offset += x;
    record_offset += neighbor_delta;
    record_offset <<= 1;
    table_offset = (int16_t)grid_offset;
    dos_set_es(grid_segment);
    accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
    neighbor_id = accumulator;
    if (/* @casm form=or */ accumulator == 0) goto advance_neighbor;
    merged_id = accumulator;
    if (region_id == 0) goto adopt_merged_region;
    if (accumulator == region_id) goto adopt_merged_region;
    if (accumulator < region_id) {
      accumulator = region_id;
    }
    old_id = accumulator;
    record_offset = accumulator;
    record_offset <<= 1;
    table_offset = (int16_t)counts_offset;
    dos_set_es(counts_segment);
    accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
    {
      /* @casm loc=cx form=dir-r */ int16_t saved_idx = record_offset;
      record_offset = neighbor_id;
      if (record_offset > region_id) {
        record_offset = region_id;
      }
      merged_id = record_offset;
      record_offset <<= 1;
      dos_es_store16((uint16_t)(record_offset + table_offset), (/* @casm form=add */ dos_es_load16((uint16_t)(record_offset + table_offset)) + (uint16_t)accumulator));
      record_offset = saved_idx;
      dos_es_store16((uint16_t)(record_offset + table_offset), 0);
    }
    merge_y = 1;
    /* @casm branch=near pad=nop */ goto check_merge_row;
  }
  if (region_id != 0) goto write_grid_cell;
  if (in_run != 0) goto reuse_run_id;
  next_id = 0;
  if (y != 1) {
    accumulator = map_size_y;
    accumulator -= y;
    if (accumulator != 2) goto find_unused_region;
  }
  if (ocean_pass == 0) {
    next_id = OVL20_REGION_SLOTS;
  }
find_unused_region:
  /* @casm form=inc */ ++next_id;
  record_offset = next_id;
  record_offset <<= 1;
  table_offset = (int16_t)counts_offset;
  dos_set_es(counts_segment);
  if ((int16_t)dos_es_load16((uint16_t)(record_offset + table_offset)) != 0) {
    if (next_id < 16386) goto find_unused_region;
  }
  if (next_id >= OVL20_REGION_SCRATCH_WORDS) {
    next_id = OVL20_REGION_SCRATCH_LAST;
    ovl20_puts(ovl20_region_overflow_msg);
    read_key();
  }
reuse_run_id:
  accumulator = next_id;
  region_id = accumulator;
write_grid_cell:
  accumulator = map_size_x;
  accumulator = (int16_t)((int32_t)accumulator * y);
  record_offset = accumulator;
  record_offset += x;
  record_offset <<= 1;
  record_offset += (int16_t)grid_offset;
  dos_set_es(grid_segment);
  cell_offset = (uint16_t)record_offset;
  cell_segment = dos_get_es();
  accumulator = region_id;
  dos_es_store16((uint16_t)record_offset, (uint16_t)accumulator);
  record_offset = accumulator;
  record_offset <<= 1;
  table_offset = (int16_t)counts_offset;
  dos_set_es(counts_segment);
  dos_es_store16((uint16_t)(record_offset + table_offset), (/* @casm form=inc */ dos_es_load16((uint16_t)(record_offset + table_offset)) + 1));
  in_run = 1;
advance_scan_column:
  /* @casm form=dec */ --x;
check_scan_column:
  if (x >= 1) {
    if (/* @casm form=or */ check_bounds_2d(x, y) != 0) {
      /* @casm branch=near */ if (check_tile_is_ocean(x, y) == ocean_pass) goto scan_adjacent_regions;
    }
    /* @casm form=sub-zero */ accumulator = 0;
    in_run = accumulator;
    region_id = accumulator;
    goto advance_scan_column;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_scan_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator > y) {
    accumulator = map_size_x;
    /* @casm form=dec */ --accumulator;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    /* @casm branch=short pad=nop */ goto check_scan_column;
  }
  {
    uint16_t high_word;
    accumulator = (int16_t)grid_offset;
    high_word = grid_segment;
    cell_offset = (uint16_t)accumulator;
    cell_segment = high_word;
  }
  {
    uint32_t rp = casm_far_address(ovl20_region_plane);
    output_offset = (uint16_t)rp;
    output_segment = (uint16_t)(rp >> 16);
  }
  y = 0;
  /* @casm branch=near pad=nop */ goto check_output_row;
recover_compacted_id:
  record_offset = (int16_t)cell_offset;
  dos_set_es(cell_segment);
  record_offset = (int16_t)dos_es_load16((uint16_t)record_offset);
  record_offset <<= 1;
  dos_set_es(counts_segment);
  accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
  accumulator = (/* @casm form=not-inc */ -accumulator);
store_compacted_id:
  record_offset = (int16_t)cell_offset;
  dos_set_es(cell_segment);
  dos_es_store16((uint16_t)record_offset, (uint16_t)accumulator);
  /* @casm branch=short pad=nop */ goto write_region_pixel;
find_compact_slot:
  next_id = 0;
  do {
    /* @casm form=inc */ ++next_id;
    record_offset = next_id;
    record_offset <<= 1;
  } while ((int16_t)dos_es_load16((uint16_t)(record_offset + table_offset)) != 0);
  if (next_id <= OVL20_REGION_LIMIT) {
    record_offset = (int16_t)cell_offset;
    dos_set_es(cell_segment);
    record_offset = (int16_t)dos_es_load16((uint16_t)record_offset);
    record_offset <<= 1;
    dos_set_es(counts_segment);
    accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
    {
      /* @casm loc=cx form=dir-r */ int16_t saved_idx = record_offset;
      record_offset = next_id;
      record_offset <<= 1;
      dos_es_store16((uint16_t)(record_offset + table_offset), (uint16_t)accumulator);
      accumulator = next_id;
      accumulator = -accumulator;
      record_offset = saved_idx;
      dos_es_store16((uint16_t)(record_offset + table_offset), (uint16_t)accumulator);
    }
    accumulator = next_id;
    goto store_compacted_id;
  }
  {
    /* @casm loc=cl */ uint8_t shift_count = (uint8_t)ocean_pass;
    accumulator = 1;
    accumulator <<= shift_count;
  }
  overflow_mask |= accumulator;
  record_offset = (int16_t)cell_offset;
  dos_set_es(cell_segment);
  dos_es_store16((uint16_t)record_offset, OVL20_REGION_LIMIT);
write_region_pixel:
  record_offset = (int16_t)cell_offset;
  dos_set_es(cell_segment);
  low_byte = dos_es_load8((uint16_t)record_offset);
  record_offset = (int16_t)output_offset;
  dos_set_es(output_segment);
  dos_es_store8((uint16_t)record_offset, low_byte);
advance_output_cell:
  cell_offset += 2;
  /* @casm form=inc */ ++output_offset;
  /* @casm form=inc */ ++x;
check_output_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    record_offset = (int16_t)cell_offset;
    dos_set_es(cell_segment);
    if ((int16_t)dos_es_load16((uint16_t)record_offset) == 0) goto advance_output_cell;
    if (dos_es_load16((uint16_t)record_offset) <= OVL20_REGION_LIMIT) goto write_region_pixel;
    record_offset = (int16_t)dos_es_load16((uint16_t)record_offset);
    record_offset <<= 1;
    table_offset = (int16_t)counts_offset;
    dos_set_es(counts_segment);
    /* @casm branch=near */ if ((int16_t)dos_es_load16((uint16_t)(record_offset + table_offset)) > 0) goto find_compact_slot;
    /* @casm branch=near */ if (/* @casm flags=reuse */ accumulator <= 0) goto recover_compacted_id;
    accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
    goto store_compacted_id;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_output_row:
  accumulator = y;
  if ((int16_t)map_size_y > accumulator) {
    x = 0;
    goto check_output_column;
  }
  /* @casm form=dec */ --ocean_pass;
check_region_pass:
  if (ocean_pass >= 0) {
    ovl20_far_memset_words(counts_offset, counts_segment, 0, 32768U);
    accumulator = map_size_y;
    accumulator = (int16_t)((int32_t)accumulator * (int16_t)map_size_x);
    accumulator <<= 1;
    ovl20_far_memset_words(grid_offset, grid_segment, 0, (uint16_t)accumulator);
    /* @casm form=sub-zero */ accumulator = 0;
    next_id = accumulator;
    region_id = accumulator;
    in_run = accumulator;
    y = 1;
    /* @casm branch=near pad=nop */ goto check_scan_row;
  }
  region_index = 0;
  dos_set_es(counts_segment);
  do {
    record_offset = region_index;
    record_offset <<= 1;
    table_offset = (int16_t)counts_offset;
    accumulator = (int16_t)dos_es_load16((uint16_t)(record_offset + table_offset));
    *(uint16_t *)((uint8_t *)ovl20_region_sizes + record_offset) = (uint16_t)accumulator;
    /* @casm form=inc */ ++region_index;
  } while (region_index < OVL20_REGION_SLOTS);
  ovl_27_thunk_1AAC__far_191F_0AAC();
  return (uint16_t)overflow_mask;
}
/* +0x0357 */
/* @casm-pad bytes=1 byte=0x90 */

/* Find a representative tile in the 2-by-2 sample around a coarse-grid point. */
/* @casm-func addr=0x0358 seg=0x0000 size=127 cc=near-callee reg-args=bx,dx,ax spill-args=out_x,start_y,start_x save-regs=di,si locals="spill_out_x, spill_start_y, found, region_result, reserved_search_word" raw-reg-locals="int16_t accumulator=ax, int16_t candidate_x=di, int16_t candidate_y=si" label=find_region_tile_entry,.find_region_tile_entry */
int16_t ovl20_find_region_tile(int16_t *out_x, int16_t start_y, int16_t start_x, int16_t ocean, int16_t *out_y) {
  int16_t accumulator;
  int16_t candidate_x;
  /* @casm loc=si */ int16_t candidate_y;
  int16_t found;
  int16_t region_result;
  found = 0;
  region_result = -1;
  candidate_x = start_x;
check_candidate_column:
  accumulator = start_x;
  /* @casm form=inc */ ++accumulator;
  if (accumulator < candidate_x) goto return_region;
  accumulator = start_y;
  if (found != 0) goto next_candidate_column;
  candidate_y = accumulator;
check_candidate_row:
  accumulator = start_y;
  /* @casm form=inc */ ++accumulator;
  if (accumulator < candidate_y) goto next_candidate_column;
  accumulator = check_tile_is_ocean(candidate_x, candidate_y);
  if (accumulator == ocean) {
    accumulator = (uint8_t)screen_read_c_nibble(candidate_x, candidate_y);
    region_result = accumulator;
    if (ocean != 0) {
      if (accumulator != 1) goto next_candidate_row;
    }
    *out_x = candidate_x;
    *out_y = candidate_y;
    found = 1;
  }
next_candidate_row:
  /* @casm form=inc */ ++candidate_y;
  if (found == 0) goto check_candidate_row;
next_candidate_column:
  /* @casm form=inc */ ++candidate_x;
  if (found == 0) goto check_candidate_column;
return_region:
  return region_result;
}
/* +0x03D7 */
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1A9DA; target 0035:0088 */

/* Build bidirectional coarse region links, then recount usable region tiles. */
/* @casm-func addr=0x03D8 seg=0x0000 size=527 cc=far-caller save-regs=di,si locals="grid_y, region_id, sample_y, direction, neighbor_y, y, sample_x, grid_x, x, ocean, row_offset, found_x, found_y, other_x, other_y, link_table_offset, pass" raw-reg-locals="int16_t ocean_value=di, int16_t table_offset=si" label=ovl_20_thunk_27EA */
void ovl20_build_region_links(void) {
  int16_t ocean_value;
  int16_t table_offset;
  int16_t accumulator;
  int16_t high_word;
  int16_t record_offset;
  /* @casm loc=cx */ int16_t fill_count;
  /* @casm loc=cl */ uint8_t shift_count;
  uint8_t low_byte;
  int16_t grid_y;
  int16_t region_id;
  int16_t sample_y;
  int16_t direction;
  int16_t neighbor_y;
  int16_t y;
  int16_t sample_x;
  int16_t grid_x;
  int16_t x;
  int16_t ocean;
  int16_t row_offset;
  int16_t found_x;
  int16_t found_y;
  int16_t other_x;
  int16_t other_y;
  int16_t link_table_offset;
  int16_t pass;
  ovl20_building_links = 1;
  pass = 0;
select_link_table:
  if (pass != 0) {
  #ifdef __CASM__
    table_offset = (uint16_t)ovl20_ocean_links;
  #else
    table_offset = (int16_t)0x86F6; /* DS base of ovl20_ocean_links. */
  #endif
    ocean_value = 1;
    /* @casm branch=short pad=nop */ goto clear_link_table;
  }
#ifdef __CASM__
  table_offset = (uint16_t)ovl20_land_links;
#else
  table_offset = (int16_t)0x85E8; /* DS base of ovl20_land_links. */
#endif
  /* @casm form=sub-zero */ ocean_value = 0;
clear_link_table:
#ifdef __CASM__
  crt_memset_and_labs((void *)(uint16_t)table_offset, 0, OVL20_COARSE_LINK_BYTES);
#else
  crt_memset_and_labs(pass ? ovl20_ocean_links : ovl20_land_links, 0, OVL20_COARSE_LINK_BYTES);
#endif
  /* @casm form=sub-zero */ accumulator = 0;
  grid_x = accumulator;
  row_offset = accumulator;
  x = 1;
  ocean = ocean_value;
  link_table_offset = table_offset;
begin_link_column:
  grid_y = 0;
  y = 1;
  sample_x = x;
sample_coarse_cell:
  high_word = y;
  sample_y = high_word;
  accumulator = x;
  accumulator = ovl20_find_region_tile(&found_x, high_word, accumulator, ocean, &found_y);
  region_id = accumulator;
  /* @casm branch=near */ if (/* @casm form=or */ accumulator < 0) goto next_coarse_row;
  direction = 0;
test_link_direction:
  record_offset = direction;
#ifdef __CASM__
  accumulator = (/* @casm order=rtl */ check_bounds_2d(
    (ocean_value = ((ocean_value = ((ocean_value = x_offsets[record_offset]) << 2)) + sample_x)),
    (table_offset = ((int16_t)y_offsets[record_offset] << 2) + sample_y)));
#else
  ocean_value = (int16_t)(x_offsets[record_offset] * 4 + sample_x);
  table_offset = (int16_t)(y_offsets[record_offset] * 4 + sample_y);
  accumulator = check_bounds_2d(ocean_value, table_offset);
#endif
  /* @casm branch=near */ if (/* @casm form=or */ accumulator == 0) goto next_link_direction;
  accumulator = ocean_value;
  high_word = table_offset;
  accumulator = ovl20_find_region_tile(&other_x, high_word, accumulator, ocean, &other_y);
  if (accumulator != region_id) goto next_link_direction;
  table_offset = ovl_19_thunk_227E__far_1A1F_027E(found_x, found_y, other_x, 9, ocean, other_y);
  if (/* @casm form=or */ table_offset <= 0) goto next_link_direction;
  if (table_offset >= 8) goto next_link_direction;
  shift_count = (uint8_t)direction;
  low_byte = (uint8_t)(1U << shift_count);
  record_offset = grid_y;
  record_offset += link_table_offset;
  table_offset = row_offset;
#ifdef __CASM__
  *(uint8_t *)(uint16_t)(record_offset + table_offset) |= low_byte;
#else
  {
    uint16_t offset = (uint16_t)(record_offset + table_offset);
    dos_ds_store8(offset, dos_ds_load8(offset) | low_byte);
  }
#endif
  record_offset = direction;
  accumulator = x_offsets[record_offset];
  table_offset = accumulator;
  table_offset += grid_x;
  accumulator = y_offsets[record_offset];
  accumulator += grid_y;
  neighbor_y = accumulator;
  if (/* @casm form=or */ table_offset >= 0) {
    if (/* @casm form=or */ accumulator >= 0) {
      if (table_offset < 15) {
        if (accumulator < 18) {
          shift_count = (uint8_t)direction;
          shift_count -= 252;
          shift_count &= 7;
          low_byte = (uint8_t)(1U << shift_count);
          record_offset = table_offset * 18;
          record_offset += link_table_offset;
          table_offset = neighbor_y;
        #ifdef __CASM__
          *(uint8_t *)(uint16_t)(record_offset + table_offset) |= low_byte;
        #else
          {
            uint16_t offset = (uint16_t)(record_offset + table_offset);
            dos_ds_store8(offset, dos_ds_load8(offset) | low_byte);
          }
        #endif
        }
      }
    }
  }
next_link_direction:
  /* @casm form=inc */ ++direction;
  /* @casm branch=near */ if (direction < 4) goto test_link_direction;
next_coarse_row:
  /* @casm form=inc */ ++grid_y;
  y += 4;
  /* @casm branch=near */ if (y < 73) goto sample_coarse_cell;
  process_intro_screen_events();
  row_offset += 18;
  /* @casm form=inc */ ++grid_x;
  x += 4;
  /* @casm branch=near */ if (x < 61) goto begin_link_column;
  /* @casm form=inc */ ++pass;
  /* @casm branch=near */ if (pass < 2) goto select_link_table;
  ovl20_building_links = 0;
  /* @casm form=sub-zero */ accumulator = 0;
#ifdef __CASM__
  record_offset = (int16_t)(uint16_t)ovl20_region_good_tiles;
#else
  record_offset = (int16_t)0x945E; /* DS base of ovl20_region_good_tiles. */
#endif
  fill_count = 16;
  ocean_value = record_offset;
#ifdef __CASM__
  /* @casm form=no-cld */ casm_memset_words((uint16_t *)(uint16_t)ocean_value, (uint16_t)accumulator, (uint16_t)fill_count);
  record_offset = (int16_t)(uint16_t)ovl20_region_sizes;
#else
  casm_memset_words(ovl20_region_good_tiles, (uint16_t)accumulator, (uint16_t)fill_count);
  record_offset = (int16_t)0x85C8; /* DS base of ovl20_region_sizes. */
#endif
  fill_count = 16;
#ifdef __CASM__
  /* @casm form=no-cld seg=reuse */ casm_memset_words((uint16_t *)(uint16_t)record_offset, (uint16_t)accumulator, (uint16_t)fill_count);
#else
  casm_memset_words(ovl20_region_sizes, (uint16_t)accumulator, (uint16_t)fill_count);
#endif
  /* @casm form=sub-zero */ table_offset = 0;
  if ((int16_t)map_size_y >= accumulator) {
    do {
      ocean_value = map_size_x;
      if ((/* @casm form=dec */ --ocean_value) >= 0) {
        sample_y = table_offset;
        do {
          if (/* @casm form=or */ check_bounds_2d(ocean_value, sample_y) != 0) {
            table_offset = get_terrain_type_ex(ocean_value, sample_y);
            accumulator = find_colony_at_tile(ocean_value, sample_y);
            grid_y = accumulator;
            if (/* @casm form=or */ accumulator >= 0) {
              if (table_offset < OVL20_TERRAIN_ARCTIC) {
                table_offset &= 7;
                if (table_offset >= 2) {
                  if (table_offset <= 5) {
                    record_offset = accumulator;
                    record_offset <<= 1;
                    /* @casm form=inc */ ++(*(uint16_t *)((uint8_t *)ovl20_region_good_tiles + record_offset));
                  }
                }
              }
              record_offset = grid_y;
              record_offset <<= 1;
              /* @casm form=inc */ ++(*(uint16_t *)((uint8_t *)ovl20_region_sizes + record_offset));
            }
          }
        } while ((/* @casm form=dec */ --ocean_value) >= 0);
        table_offset = sample_y;
      }
      process_intro_screen_events();
      /* @casm form=inc */ ++table_offset;
    } while ((int16_t)map_size_y >= table_offset);
  }
  return;
}
/* +0x05E7 */
/* @casm-pad bytes=1 byte=0x90 */

/* Serialize region counts and land/ocean link tables to the map cache. */
/* @casm-func addr=0x05E8 seg=0x0000 size=106 cc=far-caller save-regs=di,si no-prologue */
int16_t ovl20_write_region_cache(void) {
  int16_t failed = 1;
  struct CrtStream *stream;
  stream = (/* @casm form=lea order=rtl */ ovl20_open_cache(ovl20_cache_write_mode, ovl20_cache_write_filename));
  if (/* @casm form=or */ stream != 0) {
    if (/* @casm form=or */ crt_fwrite(ovl20_land_links, OVL20_COARSE_LINK_BYTES, 1, stream) != 0) {
      if (/* @casm form=or */ crt_fwrite(ovl20_ocean_links, OVL20_COARSE_LINK_BYTES, 1, stream) != 0) {
        if (/* @casm form=or */ crt_fwrite((uint8_t *)ovl20_region_good_tiles, 32, 1, stream) != 0) {
          /* @casm form=sub-zero */ failed = 0;
        }
      }
    }
  }
  if (/* @casm form=or */ stream != 0) {
    file_close_impl(stream);
  }
  return failed;
}

/* Restore the cached region counts and links. */
/* @casm-func addr=0x0652 seg=0x0000 size=106 cc=far-caller save-regs=di,si no-prologue */
int16_t ovl20_read_region_cache(void) {
  int16_t failed = 1;
  struct CrtStream *stream;
  stream = (/* @casm form=lea order=rtl */ ovl20_open_cache(ovl20_cache_read_mode, ovl20_cache_read_filename));
  if (/* @casm form=or */ stream != 0) {
    if (/* @casm form=or */ crt_fread(ovl20_land_links, OVL20_COARSE_LINK_BYTES, 1, stream) != 0) {
      if (/* @casm form=or */ crt_fread(ovl20_ocean_links, OVL20_COARSE_LINK_BYTES, 1, stream) != 0) {
        if (/* @casm form=or */ crt_fread((uint8_t *)ovl20_region_good_tiles, 32, 1, stream) != 0) {
          /* @casm form=sub-zero */ failed = 0;
        }
      }
    }
  }
  if (/* @casm form=or */ stream != 0) {
    file_close_impl(stream);
  }
  return failed;
}

/* resident image 0x1A9E8; target 006B:000C */

/* Score nearby terrain and resources for native and colonial settlement sites. */
/* @casm-func addr=0x06BC seg=0x0000 size=535 cc=far-caller save-regs=di,si locals="adjacent_score, tile_score, weight, tile_y, tile_x, y, work_slot, total_score, terrain, x" label=ovl_20_thunk_27F8 */
void ovl20_score_settlement_tiles(void) {
  /* DI holds the map column and later a neighbor score; SI holds the row
    and later the score accumulator. The frame slots preserve the coordinates. */
  int16_t value;
  /* @casm loc=si */ int16_t row_or_score;
  int16_t accumulator;
  int16_t record_offset;
  int16_t score_weight;
  uint8_t pixel;
  int16_t adjacent_score;
  int16_t tile_score;
  int16_t weight;
  int16_t tile_y;
  int16_t tile_x;
  int16_t y;
  int16_t work_slot;
  int16_t total_score;
  int16_t terrain;
  int16_t x;
  uint32_t score_address;
  /* @casm form=sub-zero */ row_or_score = 0;
  /* @casm branch=near */ if ((int16_t)map_size_y <= row_or_score) goto done;
start_row:
  /* @casm form=sub-zero */ value = 0;
  /* @casm branch=near */ if ((int16_t)map_size_x <= value) goto next_row;
  y = row_or_score;
start_tile:
  total_score = 0;
  accumulator = check_bounds_2d(value, y);
  /* @casm branch=near */ if (/* @casm form=or */ accumulator == 0) goto evaluate_adjacent;
  accumulator = check_tile_is_ocean(value, y);
  /* @casm branch=near */ if (/* @casm form=or */ accumulator != 0) goto evaluate_adjacent;
  x = value;
  work_slot = accumulator;
neighbor:
  record_offset = work_slot;
  accumulator = colony_y_coords[record_offset];
  accumulator += y;
  tile_y = accumulator;
  tile_score = 0;
  /* AX still contains tile_y; the original pushes it before computing tile_x. */
  accumulator = (/* @casm order=rtl */ check_bounds_2d((tile_x = colony_x_coords[record_offset] + x), accumulator));
  /* @casm branch=near */ if (/* @casm form=or */ accumulator == 0) goto next_neighbor;
  terrain = get_terrain_type_ex(tile_x, tile_y);
  accumulator = get_tile_resource_type(tile_x, tile_y);
  weight = accumulator;
  if ((/* @casm form=inc */ ++accumulator) != 0) {
    record_offset = weight;
    accumulator = (uint8_t)ovl20_resource_score[record_offset];
    tile_score = accumulator;
    goto use_score;
  }
  if (terrain == TERRAIN_OCEAN) {
    score_weight = 2;
    /* @casm form=sub-zero */ row_or_score = 0;
    adjacent_score = score_weight;
    value = score_weight;
    do {
      accumulator = (/* @casm order=rtl */ check_tile_is_ocean(tile_x + x_offsets[row_or_score], tile_y + y_offsets[row_or_score]));
      if (/* @casm form=or */ accumulator == 0) {
        /* @casm form=inc */ ++value;
        /* @casm form=inc */ ++value;
      }
      /* @casm form=inc */ ++row_or_score;
    } while (row_or_score < 8);
    adjacent_score = value;
    score_weight = value;
    value >>= 2;
    goto check_feature;
  }
  record_offset = terrain;
  record_offset <<= 4;
  accumulator = (uint8_t)ovl20_terrain_score[record_offset];
use_score:
  value = accumulator;
check_feature:
  pixel = (uint8_t)screen_read_a(tile_x, tile_y);
  if ((pixel & TILE_FLAG_RIVER_MAJOR) != 0) { /* @casm form=inc */ ++value; }
  score_weight = 2;
  if (work_slot < 4) {
    score_weight = 5;
    if (terrain == TERRAIN_OCEAN) {
      accumulator = (/* @casm form=lea */ value + 1);
      accumulator >>= 1;
      value = accumulator;
    }
  }
  if (work_slot < 8) {
    /* @casm form=inc */ ++score_weight;
    /* @casm form=inc */ ++score_weight;
  }
  if (work_slot < 12) {
    /* @casm form=inc */
    ++score_weight;
  }
  if (work_slot < COLONY_RING_TILE_COUNT) {
    /* @casm form=inc */
    ++score_weight;
  }
  weight = score_weight;
  if (work_slot == COLONY_RING_TILE_COUNT) {
    weight = 4;
  }
  accumulator = weight;
  accumulator = (int16_t)((int32_t)accumulator * value);
  accumulator >>= 1;
  value = accumulator;
  total_score += value;
next_neighbor:
  /* @casm form=inc */ ++work_slot;
  /* @casm branch=near */ if (work_slot < 21) goto neighbor;
  value = x;
evaluate_adjacent:
  accumulator = find_best_adjacent_terrain(value, y);
  adjacent_score = accumulator;
  if (/* @casm form=or */ accumulator != 0) {
    pixel = screen_read_c_nibble(best_adjacent_x, best_adjacent_y);
    /* Single-case decrement dispatch preserves DEC AL followed directly by JE. */
    /* @casm switch=dec-chain */ switch (pixel) {
    case 1: goto halve_if_needed;
    default: adjacent_score = 0; break;
    }
  }
halve_if_needed:
  if (adjacent_score == 0) {
    total_score >>= 1;
  }
  row_or_score = total_score;
  accumulator = get_terrain_type_ex(value, y);
  if (accumulator == 27) {
    /* @casm form=sub-zero */ row_or_score = 0;
  }
  accumulator = get_terrain_type_ex(value, y);
  if (accumulator == 28) {
    row_or_score >>= 1;
  }
  {
    int16_t dividend;
    /* @casm loc=cx */ int16_t divisor;
    dividend = row_or_score;
    divisor = 10;
    tile_score = (/* @casm order=rtl */ clamp_value(dividend / divisor, 0, 15));
  }
  score_address = screen_ptr_d(value, y);
  dos_set_es((uint16_t)(score_address >> 16));
  record_offset = (uint16_t)score_address;
  pixel = (uint8_t)tile_score;
  dos_es_store8(record_offset, pixel);
  /* @casm form=inc */ ++value;
  /* @casm branch=near */ if ((int16_t)map_size_x > value) goto start_tile;
  row_or_score = y;
next_row:
  process_intro_screen_events();
  /* @casm form=inc */ ++row_or_score;
  /* @casm branch=near */ if ((int16_t)map_size_y > row_or_score) goto start_row;
done:
  return;
}
/* +0x08D3 */
/* @casm-pad bytes=1 byte=0x90 */

/* Stamp a small land corner into the temporary shape plane. */
/* @casm-func addr=0x08D4 seg=0x008D size=151 cc=near-caller raw-reg-locals="int16_t accumulator=ax" label=stamp_land_corner_entry,.stamp_land_corner_entry */
void ovl20_stamp_land_corner(int16_t x, int16_t y) {
  int16_t accumulator;
  /* @casm branch=near */ if (x == 0) goto done;
  if (y != 0) {
    accumulator = map_size_x;
    if (x < accumulator) {
      accumulator = map_size_y;
      if (y < accumulator) {
        ovl20_write_pixel(x, y, 1,
            ovl20_shape_surface.height, ovl20_shape_surface.stride,
            ovl20_shape_surface.offset, ovl20_shape_surface.segment);
        accumulator = map_size_x;
        /* @casm form=dec */ --accumulator;
        if (accumulator > x) {
          (ovl20_write_pixel(/* @casm form=inc */ (x + 1), y, 1,
              ovl20_shape_surface.height, ovl20_shape_surface.stride,
              ovl20_shape_surface.offset, ovl20_shape_surface.segment));
        }
        accumulator = map_size_y;
        /* @casm form=dec */ --accumulator;
        if (accumulator > y) {
          (ovl20_write_pixel(x, /* @casm form=inc */ (y + 1), 1,
              ovl20_shape_surface.height, ovl20_shape_surface.stride,
              ovl20_shape_surface.offset, ovl20_shape_surface.segment));
        }
      }
    }
  }
done:
  process_intro_screen_events();
  return;
}
/* +0x096B */
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1AA4A; target 008D:009C */

/* Grow a mainland shape with a bounded random walk. */
/* @casm-func addr=0x096C seg=0x008D size=122 cc=far-caller locals="remaining, reserved_walk_word_a, reserved_walk_word_b" raw-reg-locals="int16_t accumulator=ax, int16_t direction_index=bx" label=ovl_20_thunk_285A */
void ovl20_walk_land_64(int16_t x, int16_t y) {
  int16_t accumulator;
  int16_t direction_index;
  int16_t remaining;
  accumulator = random_in_range(1, 64);
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  remaining = accumulator;
  /* @casm branch=short pad=nop */ goto check_remaining_steps;
walk_tile:
  accumulator = (int8_t)ovl20_walk_left;
  if (accumulator >= x) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_right;
  if (accumulator <= x) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_top;
  if (accumulator >= y) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_bottom;
  if (accumulator <= y) goto finish_walk;
  ovl20_stamp_land_corner(x, y);
  accumulator = random_in_range(1, 4);
  direction_index = accumulator;
  direction_index <<= 1;
  /* @casm form=dec */ --direction_index;
  accumulator = x_offsets[direction_index];
  x += accumulator;
  accumulator = y_offsets[direction_index];
  y += accumulator;
check_remaining_steps:
  accumulator = remaining;
  /* @casm form=dec */ --remaining;
  if (/* @casm form=or */ accumulator != 0) goto walk_tile;
finish_walk:
  accumulator = process_intro_screen_events();
  return;
}
/* resident image 0x1A9F6; target 008D:0116 */

/* Grow an irregular mainland shape with occasional diagonal branches. */
/* @casm-func addr=0x09E6 seg=0x008D size=261 cc=far-caller locals="remaining, reserved_walk_word_a, reserved_walk_word_b" raw-reg-locals="int16_t accumulator=ax, int16_t direction_index=bx" label=ovl_20_thunk_2806 */
void ovl20_walk_land_branches(int16_t x, int16_t y) {
  int16_t accumulator;
  int16_t direction_index;
  int16_t remaining;
  accumulator = random_in_range(1, 48);
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  remaining = accumulator;
  goto next_iteration;
walk:
  accumulator = (int8_t)ovl20_walk_left;
  /* @casm branch=near */ if (accumulator >= x) goto done;
  accumulator = (int8_t)ovl20_walk_right;
  /* @casm branch=near */ if (accumulator <= x) goto done;
  accumulator = (int8_t)ovl20_walk_top;
  /* @casm branch=near */ if (accumulator >= y) goto done;
  accumulator = (int8_t)ovl20_walk_bottom;
  /* @casm branch=near */ if (accumulator <= y) goto done;
  ovl20_stamp_land_corner(x, y);
  accumulator = random_in_range(1, 4);
  if ((/* @casm form=dec */ --accumulator) == 0) {
    (/* @casm order=rtl */ ovl20_stamp_land_corner(/* @casm form=inc */ x + 1, /* @casm form=inc */ y + 1));
  }
  accumulator = random_in_range(1, 4);
  if ((/* @casm form=dec */ --accumulator) == 0) {
    (/* @casm order=rtl */ ovl20_stamp_land_corner(/* @casm form=dec */ x - 1, /* @casm form=inc */ y + 1));
  }
  accumulator = random_in_range(1, 4);
  if ((/* @casm form=dec */ --accumulator) == 0) {
    (/* @casm order=rtl */ ovl20_stamp_land_corner(/* @casm form=inc */ x + 1, /* @casm form=dec */ y - 1));
  }
  accumulator = random_in_range(1, 4);
  if ((/* @casm form=dec */ --accumulator) == 0) {
    (/* @casm order=rtl */ ovl20_stamp_land_corner(/* @casm form=dec */ x - 1, /* @casm form=dec */ y - 1));
  }
  accumulator = random_in_range(1, 4);
  direction_index = accumulator;
  direction_index <<= 1;
  /* @casm form=dec */ --direction_index;
  accumulator = x_offsets[direction_index];
  x += accumulator;
  accumulator = y_offsets[direction_index];
  y += accumulator;
next_iteration:
  accumulator = remaining;
  /* @casm form=dec */ --remaining;
  /* @casm branch=near */ if (/* @casm form=or */ accumulator != 0) goto walk;
done:
  accumulator = process_intro_screen_events();
  return;
}
/* +0x0AEB */
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1AA04; target 008D:021C */

/* Grow a short island walk in the shape plane. */
/* @casm-func addr=0x0AEC seg=0x008D size=140 cc=far-caller locals="remaining, reserved_walk_word_a, reserved_walk_word_b" raw-reg-locals="int16_t accumulator=ax, int16_t direction_index=bx" label=ovl_20_thunk_2814 */
void ovl20_walk_land_16(int16_t x, int16_t y) {
  int16_t accumulator;
  int16_t direction_index;
  int16_t remaining;
  accumulator = random_in_range(1, 16);
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  remaining = accumulator;
  /* @casm branch=short pad=nop */ goto check_remaining_steps;
walk_tile:
  accumulator = (int8_t)ovl20_walk_left;
  if (accumulator >= x) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_right;
  if (accumulator <= x) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_top;
  if (accumulator >= y) goto finish_walk;
  accumulator = (int8_t)ovl20_walk_bottom;
  if (accumulator <= y) goto finish_walk;
  ovl20_write_pixel(x, y, 1,
      ovl20_shape_surface.height, ovl20_shape_surface.stride,
      ovl20_shape_surface.offset, ovl20_shape_surface.segment);
  accumulator = random_in_range(1, 4);
  direction_index = accumulator;
  /* @casm form=dec */ --direction_index;
  direction_index <<= 1;
  accumulator = x_offsets[direction_index];
  x += accumulator;
  accumulator = y_offsets[direction_index];
  y += accumulator;
check_remaining_steps:
  accumulator = remaining;
  /* @casm form=dec */ --remaining;
  if (/* @casm form=or */ accumulator != 0) goto walk_tile;
finish_walk:
  accumulator = process_intro_screen_events();
  return;
}
/* resident image 0x1AA12; target 008D:02A8 */

/* Choose a patch origin, grow its shape, and merge it into the land plane. */
/* @casm-func addr=0x0B78 seg=0x008D size=315 cc=far-caller locals="int16_t repeat_count, uint16_t shape_segment, uint16_t shape_offset, uint16_t land_segment, uint16_t land_offset, int16_t x, int16_t y, int16_t reserved_patch_word_a, int16_t reserved_patch_word_b" label=ovl_20_thunk_2822 */
void ovl20_add_land_patch(int16_t isolated) {
  int16_t accumulator;
  uint8_t pixel;
  int16_t repeat_count, x, y;
  uint16_t shape_segment, shape_offset, land_segment, land_offset;
  uint16_t offset;
  (/* @casm order=rtl form=sub-zero */ ovl20_fill_surface(0, ovl20_shape_surface.height,
      ovl20_shape_surface.stride, ovl20_shape_surface.offset,
      ovl20_shape_surface.segment));
choose_patch_origin:
  accumulator = map_size_x;
  accumulator -= 16;
  accumulator = random_in_range(1, accumulator);
  accumulator += 7;
  x = accumulator;
  accumulator = map_size_y;
  accumulator -= 8;
  accumulator = random_in_range(1, accumulator);
  accumulator += 3;
  y = accumulator;
  if (isolated != 0) {
    pixel = ovl20_read_pixel(x, y, ovl20_land_surface.height,
        ovl20_land_surface.stride, ovl20_land_surface.offset,
        ovl20_land_surface.segment);
    if (/* @casm form=or */ pixel != 0) goto choose_patch_origin;
  }
  if (isolated != 0) {
    repeat_count = random_in_range(1, 10);
    ovl20_dispatch_walk_land_16(x, y);
    if (repeat_count >= 7) {
      ovl20_dispatch_walk_land_16(x, y);
    }
    if (repeat_count < 8) goto merge_shape_into_land;
    (/* @casm form=shared-call */ ovl20_dispatch_walk_land_16(x, y));
    /* @casm branch=short pad=nop */ goto merge_shape_into_land;
  }
  if (ovl20_land_shape >= 2) {
    (/* @casm form=shared-call */ ovl20_dispatch_walk_land_branches(x, y));
    /* @casm branch=short pad=nop */ goto merge_shape_into_land;
  }
  (/* @casm form=shared-call */ ovl20_dispatch_walk_land_64(x, y));
merge_shape_into_land:
  {
    uint32_t shape;
    uint32_t land;
    shape = casm_far_address(ovl20_shape_plane);
    shape_offset = (uint16_t)shape;
    shape_segment = (uint16_t)(shape >> 16);
    land = casm_far_address(ovl20_land_plane);
    land_offset = (uint16_t)land;
    land_segment = (uint16_t)(land >> 16);
  }
  y = 0;
  goto check_merge_row;
next_merge_column:
  /* @casm form=inc */ ++x;
check_merge_column:
  accumulator = x;
  if ((int16_t)map_size_x > accumulator) {
    offset = shape_offset;
    dos_set_es(shape_segment);
    /* @casm form=inc */ ++shape_offset;
    if (dos_es_load8(offset) != 0) {
      offset = land_offset;
      dos_set_es(land_segment);
      dos_es_store8(offset, (/* @casm form=inc */ (dos_es_load8(offset) + 1)));
      /* @casm form=inc */ ++ovl20_land_tally;
    }
    /* @casm form=inc */ ++land_offset;
    /* @casm branch=short pad=nop */ goto next_merge_column;
  }
  /* @casm form=inc */ ++y;
check_merge_row:
  accumulator = y;
  if ((int16_t)map_size_y > accumulator) {
    x = 0;
    /* @casm branch=short pad=nop */ goto check_merge_column;
  }
  accumulator = process_intro_screen_events();
  return;
}
/* +0x0CB3 */
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1AA20; target 008D:03E4 */

/* Fill a diagonal ocean gap only when the surrounding diagonals permit it. */
/* @casm-func addr=0x0CB4 seg=0x008D size=194 cc=far-caller raw-reg-locals="int16_t accumulator=ax" label=ovl_20_thunk_2830 */
int16_t ovl20_place_ocean_diagonal_gap(int16_t x, int16_t y) {
  int16_t accumulator;
  uint8_t pixel;
  accumulator = /* @casm form=reset-sp */ check_bounds_2d(x, y);
  if (/* @casm form=or */ accumulator != 0) goto check_diagonals;
reject:
  /* @casm form=sub-zero */ accumulator = 0;
  return accumulator;
check_diagonals:
  pixel = (ovl20_read_pixel(/* @casm form=dec */ (x - 1), /* @casm form=dec */ (y - 1),
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  if (pixel == TERRAIN_OCEAN) goto reject;
  pixel = (ovl20_read_pixel(/* @casm form=dec */ (x - 1), /* @casm form=inc */ (y + 1),
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  if (pixel == TERRAIN_OCEAN) goto reject;
  pixel = (ovl20_read_pixel(/* @casm form=inc */ (x + 1), /* @casm form=dec */ (y - 1),
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  if (pixel == TERRAIN_OCEAN) goto reject;
  pixel = (ovl20_read_pixel(/* @casm form=inc */ (x + 1), /* @casm form=inc */ (y + 1),
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  /* @casm branch=near */ if (pixel == TERRAIN_OCEAN) goto reject;
  ovl20_write_pixel(x, y, TERRAIN_OCEAN,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  return 1;
}
/* resident image 0x1AA3C; target 008D:04A6 */

/* Grow river paths, retain connected rivers, and branch eligible waterways. */
/* @casm-func addr=0x0D76 seg=0x008D size=1050 cc=far-caller locals="neighbor_x, tile, neighbor_y, reserved_river_word, direction, connected, next_direction, attempts, x, turn_side, branch_length, branch_x, y, source_x, branch_y, source_y, river_count, river_length, heading" raw-reg-locals="int16_t accumulator=ax" label=ovl_20_thunk_284C */
void ovl20_generate_rivers(void) {
  int16_t accumulator;
  uint8_t low_byte;
  int16_t record_offset;
  /* @casm loc=cx */ int16_t divisor;
  int16_t neighbor_x;
  int16_t tile;
  int16_t neighbor_y;
  int16_t reserved_river_word;
  int16_t direction;
  int16_t connected;
  int16_t next_direction;
  int16_t attempts;
  int16_t x;
  int16_t turn_side;
  int16_t branch_length;
  /* @casm init=uninit */ int16_t branch_x;
  int16_t y;
  int16_t source_x;
  /* @casm init=uninit */ int16_t branch_y;
  int16_t source_y;
  int16_t river_count;
  int16_t river_length;
  int16_t heading;
  /* @casm form=sub-zero */ accumulator = 0;
  river_count = accumulator;
  attempts = accumulator;
start_river_attempt:
  crt_far_memcpy(ovl20_shape_plane, ovl20_terrain_plane, ovl20_plane_bytes);
  /* @casm form=inc */ ++attempts;
  river_length = 0;
choose_river_source:
  accumulator = map_size_x;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  x = random_in_range(1, accumulator);
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  y = random_in_range(1, accumulator);
read_source_pixel:
  accumulator = (uint8_t)ovl20_read_pixel(x, y,
      ovl20_shape_surface.height, ovl20_shape_surface.stride,
      ovl20_shape_surface.offset, ovl20_shape_surface.segment);
  tile = accumulator;
  if (((uint8_t)tile & 32) != 0) goto choose_river_source;
  if (/* @casm form=or */ check_tile_is_ocean(x, y) != 0) goto choose_river_source;
  accumulator = x;
  source_x = accumulator;
  accumulator = y;
  source_y = accumulator;
  accumulator = random_in_range(0, 3);
  accumulator <<= 1;
  heading = accumulator;
  turn_side = random_in_range(0, 1);
mark_river_tile:
  tile |= TILE_FLAG_RIVER_MAJOR;
  ovl20_write_pixel_bxa(tile, x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  /* @casm form=inc */ ++river_length;
  /* @casm form=sub-zero */ accumulator = 0;
  connected = accumulator;
  direction = accumulator;
  goto check_river_connection;
check_river_neighbor:
  /* @casm branch=near */ if (direction >= 4) goto choose_river_heading;
  record_offset = direction;
  accumulator = (/* @casm order=rtl */ check_tile_is_ocean(
    (neighbor_x = ovl20_cardinal_dx[record_offset] + x),
    (neighbor_y = ovl20_cardinal_dy[record_offset] + y)));
  if (/* @casm form=or */ accumulator == 0) {
    if ((ovl20_read_pixel(neighbor_x, neighbor_y,
        ovl20_shape_surface.height, ovl20_shape_surface.stride,
        ovl20_shape_surface.offset, ovl20_shape_surface.segment) & TILE_FLAG_RIVER_MAJOR) == 0) goto next_river_neighbor;
  }
  connected = 1;
  accumulator = (uint8_t)ovl20_read_pixel(neighbor_x, neighbor_y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  tile = accumulator;
mark_connected_river:
  tile |= TILE_FLAG_RIVER_MAJOR;
  ovl20_write_pixel_bxa(tile, neighbor_x, neighbor_y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  accumulator = x;
  branch_x = accumulator;
  accumulator = y;
  branch_y = accumulator;
next_river_neighbor:
  /* @casm form=inc */ ++direction;
check_river_connection:
  /* @casm branch=near */ if (connected == 0) goto check_river_neighbor;
choose_river_heading:
  accumulator = random_in_range(0, 99);
  if (accumulator < 60) {
    accumulator = heading;
    next_direction = accumulator;
    /* @casm branch=short pad=nop */ goto advance_river;
  }
  if (accumulator > 95) {
    accumulator = -(int16_t)((uint16_t)turn_side < 1);
    accumulator = -accumulator;
    turn_side = accumulator;
  }
  if (turn_side != 0) {
    accumulator = heading;
    /* @casm form=inc */ ++accumulator;
    /* @casm form=inc */ ++accumulator;
    /* @casm branch=short pad=nop */ goto wrap_heading;
  }
  accumulator = heading;
  accumulator += 6;
wrap_heading:
  divisor = 8;
  next_direction = accumulator % divisor;
  accumulator = -(int16_t)((uint16_t)turn_side < 1);
  accumulator = -accumulator;
  turn_side = accumulator;
advance_river:
  accumulator = next_direction;
  heading = accumulator;
  {
    int16_t idx = accumulator;
    int16_t ny;
    y += y_offsets[idx];
    ny = y;
    x += x_offsets[idx];
    accumulator = (uint8_t)ovl20_read_pixel_da(
      ny, x,
      ovl20_shape_surface.height, ovl20_shape_surface.stride, ovl20_shape_surface.offset, ovl20_shape_surface.segment);
  }
  tile = accumulator;
  if (connected == 0) {
    if (/* @casm form=or */ check_bounds_2d(x, y) != 0) {
      if (((uint8_t)tile & TILE_FLAG_RIVER_MAJOR) == 0) {
        /* @casm branch=near */ if (((uint8_t)tile & 32) == 0) goto mark_river_tile;
      }
    }
  }
  if (connected == 0) {
    if (((uint8_t)tile & TILE_FLAG_RIVER_MAJOR) == 0) goto restore_terrain;
  }
  if (river_length >= 3) goto accept_river;
restore_terrain:
  crt_far_memcpy(ovl20_terrain_plane, ovl20_shape_plane, ovl20_plane_bytes);
  goto next_river_attempt;
accept_river:
  /* @casm form=inc */ ++river_count;
  /* @casm branch=near */ if (connected == 0) goto begin_source_cleanup;
  accumulator = ovl20_climate;
  accumulator += 6;
  accumulator <<= 1;
  accumulator = random_in_range(1, accumulator);
  /* @casm branch=near */ if (accumulator <= 6) goto begin_source_cleanup;
  accumulator = ovl20_climate;
  accumulator <<= 1;
  accumulator += 3;
  branch_length = random_in_range(1, accumulator);
  accumulator = (uint8_t)ovl20_read_pixel(branch_x, branch_y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  tile = accumulator;
mark_branch_tile:
  tile |= 0x80;
  ovl20_write_pixel_bxa(tile, branch_x, branch_y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  next_direction = -1;
  direction = 0;
  /* @casm branch=short pad=nop */ goto search_branch_neighbor;
next_branch_neighbor:
  /* @casm form=inc */ ++direction;
search_branch_neighbor:
  if (next_direction < 0) {
    if (direction < 4) {
      record_offset = direction;
      accumulator = ovl20_cardinal_dy[record_offset];
      accumulator += branch_y;
      y = accumulator;
      {
        int16_t call_y = accumulator;
        int16_t call_x = ovl20_cardinal_dx[record_offset];
        call_x += branch_x;
        x = call_x;
        accumulator = (uint8_t)ovl20_read_pixel(call_x, call_y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
      tile = accumulator;
      if (((uint8_t)accumulator & TILE_FLAG_RIVER_MAJOR) == 0) goto next_branch_neighbor;
      if (((uint8_t)tile & 128) != 0) goto next_branch_neighbor;
      accumulator = direction;
      next_direction = accumulator;
      accumulator = x;
      branch_x = accumulator;
      accumulator = y;
      branch_y = accumulator;
    }
  }
  /* @casm form=dec */ --branch_length;
  if (/* @casm form=cmp-zero */ branch_length > 0) {
    if (next_direction >= 0) {
      /* @casm branch=near */
      goto mark_branch_tile;
    }
  }
begin_source_cleanup:
  direction = 0;
inspect_source_neighbor:
  record_offset = direction;
  accumulator = colony_y_coords[record_offset];
  accumulator += source_y;
  y = accumulator;
  {
    int16_t call_y = accumulator;
    int16_t call_x = colony_x_coords[record_offset];
    call_x += source_x;
    x = call_x;
    accumulator = (uint8_t)ovl20_read_pixel(call_x, call_y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  }
  tile = accumulator;
  low_byte = (uint8_t)accumulator;
  low_byte &= TERRAIN_INDEX_MASK;
  if (low_byte >= 16) goto next_source_neighbor;
  if (/* @casm form=or */ random_in_range(0, 1) == 0) goto next_source_neighbor;
  accumulator = tile;
  accumulator += 8;
  tile = accumulator;
write_river_bank:
  ovl20_write_pixel(x, y, tile,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
next_source_neighbor:
  /* @casm form=inc */ ++direction;
  if (direction < COLONY_RING_TILE_COUNT) goto inspect_source_neighbor;
next_river_attempt:
  process_intro_screen_events();
  if (attempts < 512) {
    accumulator = ovl20_climate;
    accumulator += ovl20_land_amount;
    /* @casm form=inc */ ++accumulator;
    /* @casm form=inc */ ++accumulator;
    accumulator <<= 3;
    /* @casm branch=near */ if (accumulator > river_count) goto start_river_attempt;
  }
  return;
}
/* resident image 0x1AA2E; target 008D:08C0 */
/* SUB AL,AL after surface pushes is now supported (see add_land_patch). */

/* Generate terrain and climate, apply features and sea lanes, then place European starts. */
/* @casm-func addr=0x1190 seg=0x008D size=4856 cc=far-caller save-regs=di,si locals="flag, neighbor_x, latitude_distance, neighbor_y, int8_t ship_order_bytes[4], polar_side, climate_budget, terrain, random_slot, tile, work_slot, nonempty_regions, raw_tile, x, forest_chance, iteration, y, hill_chance, nation, remaining_patches, direction, pattern, reserved_world_word_a, climate_delta, latitude_band, reserved_world_word_b, reserved_world_word_c, reserved_world_word_d, reserved_world_word_e" label=ovl_20_thunk_283E */
void ovl20_generate_world_map(int16_t existing_map) {
  int16_t accumulator;
  uint8_t low_byte;
  int16_t record_offset;
  /* @casm loc=cx */ int16_t work_value;
  int16_t table_offset;
  int16_t saved_y;
  int16_t flag;
  /* @casm init=uninit */ int16_t neighbor_x;
  int16_t latitude_distance;
  int16_t neighbor_y;
  int8_t ship_order_bytes[4];
  int16_t polar_side;
  int16_t climate_budget;
  int16_t terrain;
  int16_t random_slot;
  int16_t tile;
  int16_t work_slot;
  int16_t nonempty_regions;
  int16_t raw_tile;
  /* @casm init=uninit */ int16_t x;
  /* @casm init=uninit */ int16_t forest_chance;
  int16_t iteration;
  int16_t y;
  /* @casm init=uninit */ int16_t hill_chance;
  int16_t nation;
  int16_t remaining_patches;
  int16_t direction;
  int16_t pattern;
  int16_t reserved_world_word_a;
  int16_t climate_delta;
  int16_t latitude_band;
  int16_t reserved_world_word_b;
  int16_t reserved_world_word_c;
  int16_t reserved_world_word_d;
  int16_t reserved_world_word_e;

  ovl20_world_seed = random_in_range(1, 32767);
  ovl20_world_seed_aux = 0;
  /* @casm branch=near */ if (existing_map != 0) goto draw_map_border;
  ovl20_land_tally = 0;
  (ovl20_fill_surface(TERRAIN_OCEAN, ovl20_terrain_surface.height,
      ovl20_terrain_surface.stride, ovl20_terrain_surface.offset,
      ovl20_terrain_surface.segment));
  (/* @casm order=rtl form=sub-zero */ ovl20_fill_surface(0, ovl20_land_surface.height,
      ovl20_land_surface.stride, ovl20_land_surface.offset,
      ovl20_land_surface.segment));
  ovl20_walk_left = 3;
  low_byte = ovl20_map_size_x_lo;
  low_byte -= 6;
  ovl20_walk_right = (int8_t)low_byte;
  ovl20_walk_top = 0;
  low_byte = ovl20_map_size_y_lo;
  ovl20_walk_bottom = (int8_t)low_byte;
  accumulator = random_in_range(0, 1);
  polar_side = accumulator;
  if (/* @casm form=or */ accumulator != 0) {
    ovl20_walk_top = 5;
    /* @casm branch=short pad=nop */ goto grow_continent;
  }
  low_byte = ovl20_map_size_y_lo;
  low_byte -= 6;
  ovl20_walk_bottom = (int8_t)low_byte;
grow_continent:
  ovl20_dispatch_add_land_patch(0);
  accumulator = ovl20_land_shape;
  accumulator += ovl20_land_amount;
  /* @casm form=inc */ ++accumulator;
  accumulator *= 320;
  if (accumulator > ovl20_land_tally) goto grow_continent;
  ovl_20_thunk_27DC__far_1A1F_07DC();
  /* @casm form=sub-zero */ accumulator = 0;
  nonempty_regions = accumulator;
  iteration = accumulator;
  /* @casm loop=bottom-test */
  while (iteration < 16) {
    record_offset = iteration;
    record_offset <<= 1;
    if (*(uint16_t *)((uint8_t *)ovl20_region_sizes + record_offset) != 0) {
      /* @casm form=inc */ ++nonempty_regions;
    }
    /* @casm form=inc */ ++iteration;
  }
  accumulator = 15;
  accumulator -= nonempty_regions;
  remaining_patches = accumulator;
  if (/* @casm form=or */ accumulator <= 0) goto begin_diagonal_cleanup;
  if (ovl20_land_shape > 0) {
    accumulator = random_in_range(0, accumulator);
    accumulator -= remaining_patches;
    accumulator = -accumulator;
    remaining_patches = accumulator;
  }
  iteration = 0;
  goto check_patch_count;
grow_island_patch:
  ovl20_dispatch_add_land_patch(1);
  /* @casm form=inc */ ++iteration;
check_patch_count:
  accumulator = iteration;
  if (remaining_patches > accumulator) goto grow_island_patch;
begin_diagonal_cleanup:
  y = 1;
  goto check_diagonal_row;
next_diagonal_column:
  /* @casm form=inc */ ++x;
check_diagonal_column:
  accumulator = map_size_x;
  /* @casm form=dec */ --accumulator;
  /* @casm branch=near */ if (accumulator > x) {
    pattern = 0;
    if (/* @casm form=or */ ovl20_read_pixel(x, y,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment) != 0) {
      pattern = 1;
    }
    if (/* @casm form=or */ (ovl20_read_pixel(/* @casm form=inc */ (x + 1), y,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment)) != 0) {
      pattern |= 2;
    }
    if (/* @casm form=or */ (ovl20_read_pixel_da(/* @casm form=inc */ (y + 1), x,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment)) != 0) {
      pattern |= 4;
    }
    if (/* @casm form=or */ (ovl20_read_pixel(/* @casm form=inc */ (x + 1), /* @casm form=inc */ (y + 1),
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment)) != 0) {
      pattern |= 8;
    }
    if (pattern != 6) {
      /* @casm branch=near */ if (pattern != 9) goto next_diagonal_column;
    }
    {
      int16_t low_word;
      (/* @casm order=rtl */ ovl20_write_pixel((table_offset = (low_word = /* @casm form=inc */ (x + 1))), y, 1,
          ovl20_land_surface.height, ovl20_land_surface.stride,
          ovl20_land_surface.offset, ovl20_land_surface.segment));
    }
    {
      int16_t high_word;
      (/* @casm order=rtl */ ovl20_write_pixel_daxb((saved_y = (high_word = /* @casm form=inc */ (y + 1))), x, 1,
          ovl20_land_surface.height, ovl20_land_surface.stride,
          ovl20_land_surface.offset, ovl20_land_surface.segment));
    }
    ovl20_write_pixel(table_offset, saved_y, 1,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment);
    if (x != 0) {
      /* @casm form=dec */ --x;
    }
    /* @casm branch=near */ if (y == 0) goto next_diagonal_column;
    /* @casm form=dec */ --y;
    goto next_diagonal_column;
  }
  /* @casm form=inc */ ++y;
check_diagonal_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator > y) {
    x = 1;
    goto check_diagonal_column;
  }
  process_intro_screen_events();
  y = 0;
  /* @casm branch=near pad=nop */ goto check_terrain_row;
choose_latitude_pattern:
  work_value = random_in_range(1, 16);
  accumulator = map_size_y;
  accumulator >>= 1;
  accumulator -= work_value;
  accumulator -= y;
  accumulator += 8;
  accumulator = (/* @casm form=not-inc */ -accumulator);
adjust_latitude_temperature:
  latitude_distance = accumulator;
  accumulator = 1;
  accumulator -= ovl20_temperature;
  accumulator <<= 1;
  latitude_distance += accumulator;
  accumulator = latitude_distance;
  if (/* @casm form=or */ accumulator < 0) {
    /* @casm form=sub-zero */ accumulator = 0;
  }
  latitude_distance = accumulator;
  latitude_distance >>= 2;
  accumulator = latitude_distance;
  goto select_latitude_terrain;
latitude_terrain_5:
  pattern = 5;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
latitude_terrain_4:
  pattern = 4;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
latitude_terrain_1:
  pattern = 1;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
latitude_terrain_3:
  pattern = 3;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
latitude_terrain_2:
  pattern = 2;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
latitude_terrain_0:
  pattern = 0;
  /* @casm branch=short pad=nop */ goto apply_ocean_pattern;
select_latitude_terrain:
  /* @casm switch=dense form=switch-head pad=nop */
  switch (accumulator) {
    case 0: goto latitude_terrain_5;
    case 1: goto latitude_terrain_4;
    case 2: goto latitude_terrain_1;
    case 3: goto latitude_terrain_3;
    case 4: goto latitude_terrain_2;
    case 5: goto latitude_terrain_2;
    default: goto latitude_terrain_0;
  }
apply_ocean_pattern:
  if (tile == 0) {
    pattern = TERRAIN_OCEAN;
  }
  if (tile >= 2) {
    pattern |= 32;
  }
  if (tile >= 3) {
    pattern |= 128;
  }
  ovl20_write_pixel(x, y, pattern,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  /* @casm form=inc */ ++x;
check_terrain_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    accumulator = (uint8_t)ovl20_read_pixel(x, y,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment);
    tile = accumulator;
    pattern = TERRAIN_OCEAN;
    accumulator = random_in_range(1, 16);
    work_value = map_size_y;
    work_value >>= 1;
    work_value -= accumulator;
    work_value -= y;
    work_value += 8;
    /* @casm branch=near */ if (/* @casm form=or */ work_value <= 0) goto choose_latitude_pattern;
    work_value = random_in_range(1, 16);
    accumulator = map_size_y;
    accumulator >>= 1;
    accumulator -= work_value;
    accumulator -= y;
    accumulator += 8;
    goto adjust_latitude_temperature;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_terrain_row:
  accumulator = map_size_y;
  if (y < accumulator) {
    x = 0;
    goto check_terrain_column;
  }
  y = 0;
  goto check_climate_row;
distance_from_equator:
  accumulator = map_size_y;
  accumulator >>= 1;
  accumulator -= y;
  accumulator = (/* @casm form=not-inc */ -accumulator);
calculate_climate_budget:
  latitude_distance = accumulator;
  accumulator = map_size_y;
  accumulator >>= 2;
  accumulator -= latitude_distance;
  latitude_band = accumulator;
  if (/* @casm form=or */ accumulator <= 0) {
    accumulator = map_size_y;
    accumulator >>= 2;
    accumulator -= latitude_distance;
    accumulator = (/* @casm form=not-inc */ -accumulator);
  }
  work_value = ovl20_climate;
  work_value <<= 2;
  accumulator += work_value;
  climate_budget = random_in_range(0, accumulator);
  x = 0;
  /* @casm branch=near pad=nop */ goto check_climate_column;
calculate_outer_climate:
  accumulator = map_size_y;
  accumulator >>= 2;
  accumulator -= latitude_distance;
  accumulator = (/* @casm form=not-inc */ -accumulator);
adjust_outer_climate:
  work_value = ovl20_climate;
  work_value <<= 2;
  accumulator += work_value;
  /* @casm branch=near */ if (accumulator <= climate_budget) goto write_climate_tile;
  /* @casm branch=near */ goto restore_dry_budget;
check_dense_overlap:
  if (((uint8_t)tile & 128) != 0) {
    climate_budget -= 3;
    /* @casm branch=near pad=nop */ goto update_wet_budget;
  }
  if (((uint8_t)tile & 32) != 0) {
    tile &= (int16_t)0xFF5F;
    /* @casm branch=near pad=nop */ goto update_wet_budget;
  }
  if (climate_budget >= 0) goto check_wet_climate;
  if (/* @casm form=or */ accumulator == 0) goto mark_dry_feature;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  if (accumulator == 0) goto dry_terrain_0;
  /* @casm form=dec */ --accumulator;
  if (accumulator == 0) goto choose_dry_terrain;
  /* @casm form=dec */ --accumulator;
  /* @casm branch=near */ if (accumulator != 0) goto update_wet_budget;
dry_terrain_3:
  terrain = 3;
  /* @casm branch=near pad=nop */ goto update_wet_budget;
choose_dry_terrain:
  if (climate_budget > 0) {
    accumulator = climate_budget;
    /* @casm branch=short pad=nop */ goto choose_dry_variant;
  }
  accumulator = climate_budget;
  accumulator = (/* @casm form=not-inc */ -accumulator);
choose_dry_variant:
  if (/* @casm form=or */ random_in_range(0, accumulator) != 0) {
    terrain = 1;
    goto update_wet_budget;
  }
  terrain = 2;
  /* @casm form=dec */ --climate_budget;
  goto update_wet_budget;
dry_terrain_0:
  terrain = 0;
  /* @casm branch=short pad=nop */ goto update_wet_budget;
mark_dry_feature:
  ovl20_write_pixel(x, y, 2,
      ovl20_land_surface.height, ovl20_land_surface.stride,
      ovl20_land_surface.offset, ovl20_land_surface.segment);
  goto update_wet_budget;
check_wet_climate:
  if (climate_budget > 0) {
    if (/* @casm form=or */ accumulator == 0) goto wet_terrain_2;
    /* @casm form=dec */ --accumulator;
    /* @casm form=dec */ --accumulator;
    if (accumulator == 0) goto dry_terrain_3;
    /* @casm form=dec */ --accumulator;
    if (accumulator == 0) goto wet_terrain_4;
    /* @casm form=dec */ --accumulator;
    if (accumulator == 0) goto choose_wet_terrain;
    /* @casm form=dec */ --accumulator;
    if (accumulator == 0) {
      climate_budget -= 2;
      if (/* @casm form=or */ random_in_range(0, 3) == 0) {
        terrain = 7;
      }
    }
  }
update_wet_budget:
  if (climate_budget <= 0) goto check_dry_budget;
  accumulator = ovl20_climate;
  accumulator <<= 1;
  accumulator -= 7;
  accumulator = -accumulator;
  accumulator = random_in_range(1, accumulator);
  climate_budget -= accumulator;
  goto write_climate_tile;
choose_wet_terrain:
  climate_budget -= 2;
  if (/* @casm form=or */ random_in_range(0, 3) != 0) goto update_wet_budget;
  terrain = 6;
  /* @casm branch=short pad=nop */ goto update_wet_budget;
wet_terrain_4:
  terrain = 4;
  /* @casm branch=short pad=nop */ goto update_wet_budget;
wet_terrain_2:
  terrain = 2;
  /* @casm branch=short pad=nop */ goto update_wet_budget;
check_dry_budget:
  if (climate_budget >= 0) goto write_climate_tile;
restore_dry_budget:
  /* @casm form=inc */ ++climate_budget;
write_climate_tile:
  {
    int16_t packed;
    packed = (uint8_t)tile & 0xE0;
    packed |= terrain;
    tile = packed;
    (ovl20_write_pixel_bxa(packed, x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  /* @casm form=inc */ ++x;
check_climate_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    accumulator = (uint8_t)ovl20_read_pixel(x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    tile = accumulator;
    /* @casm form=imm16 */ accumulator &= TERRAIN_INDEX_MASK;
    terrain = accumulator;
    /* @casm branch=near */ if (tile != TERRAIN_OCEAN) goto check_dense_overlap;
    accumulator = map_size_y;
    accumulator >>= 2;
    accumulator -= latitude_distance;
    climate_delta = accumulator;
    /* @casm branch=near */ if (/* @casm form=or */ accumulator <= 0) goto calculate_outer_climate;
    /* @casm branch=near pad=nop */ goto adjust_outer_climate;
  }
  climate_budget = 0;
  /* @casm form=dec */ --accumulator;
  x = accumulator;
  goto check_reverse_column;
reverse_dense_overlap:
  if (((uint8_t)tile & 128) != 0) {
    climate_budget -= 3;
    goto reverse_update_wet_budget;
  }
  if (((uint8_t)tile & 32) != 0) {
    tile &= (int16_t)0xFF5F;
    goto reverse_update_wet_budget;
  }
  if (climate_budget < 0) goto reverse_update_wet_budget;
  if (climate_budget <= 0) goto reverse_update_wet_budget;
  goto select_reverse_wet_terrain;
reverse_wet_terrain_7:
  climate_budget -= 2;
  terrain = 7;
  /* @casm branch=short pad=nop */ goto reverse_update_wet_budget;
reverse_wet_terrain_6:
  climate_budget -= 2;
  if (/* @casm form=or */ random_in_range(0, 1) != 0) goto reverse_update_wet_budget;
  terrain = 6;
  /* @casm branch=short pad=nop */ goto reverse_update_wet_budget;
reverse_wet_terrain_4:
  terrain = 4;
  /* @casm branch=short pad=nop */ goto reverse_update_wet_budget;
reverse_wet_terrain_3:
  terrain = 3;
  /* @casm branch=short pad=nop */ goto reverse_update_wet_budget;
reverse_wet_terrain_2:
  terrain = 2;
  /* @casm branch=short pad=nop */ goto reverse_update_wet_budget;
select_reverse_wet_terrain:
  /* @casm switch=dense form=switch-head pad=nop */
  switch (accumulator) {
    case 0: goto reverse_wet_terrain_2;
    case 1: goto reverse_wet_terrain_3;
    case 2: goto reverse_wet_terrain_3;
    case 3: goto reverse_wet_terrain_4;
    case 4: goto reverse_wet_terrain_6;
    case 5: goto reverse_wet_terrain_7;
    default: goto reverse_update_wet_budget;
  }
reverse_update_wet_budget:
  if (climate_budget <= 0) goto reverse_check_dry_budget;
  accumulator = ovl20_climate;
  accumulator <<= 1;
  accumulator -= 7;
  accumulator = -accumulator;
  accumulator = random_in_range(1, accumulator);
  climate_budget -= accumulator;
  goto write_reverse_climate_tile;
reverse_check_dry_budget:
  if (climate_budget >= 0) goto write_reverse_climate_tile;
reverse_restore_dry_budget:
  /* @casm form=inc */ ++climate_budget;
write_reverse_climate_tile:
  {
    int16_t packed;
    packed = (uint8_t)tile & 0xE0;
    packed |= terrain;
    tile = packed;
    (ovl20_write_pixel_bxa(packed, x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  /* @casm form=dec */ --x;
check_reverse_column:
  if (x >= 0) {
    accumulator = (uint8_t)ovl20_read_pixel(x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    tile = accumulator;
    /* @casm form=imm16 */ accumulator &= TERRAIN_INDEX_MASK;
    terrain = accumulator;
    /* @casm branch=near */ if (accumulator != TERRAIN_OCEAN) goto reverse_dense_overlap;
    accumulator = latitude_distance;
    accumulator >>= 1;
    accumulator += ovl20_climate;
    if (accumulator <= climate_budget) goto write_reverse_climate_tile;
    goto reverse_restore_dry_budget;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_climate_row:
  accumulator = map_size_y;
  if (y < accumulator) {
    accumulator >>= 1;
    accumulator -= y;
    climate_delta = accumulator;
    /* @casm branch=near */ if (/* @casm form=or */ accumulator <= 0) goto distance_from_equator;
    /* @casm branch=near */ goto calculate_climate_budget;
  }
  iteration = 0;
  goto check_variation_iteration;
choose_variation_tile:
  accumulator = map_size_x;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  x = random_in_range(1, accumulator);
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  y = random_in_range(1, accumulator);
read_variation_tile:
  accumulator = (uint8_t)ovl20_read_pixel(x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  tile = accumulator;
  /* @casm form=imm16 */ accumulator &= TERRAIN_INDEX_MASK;
  terrain = accumulator;
  if (((uint8_t)tile & 128) != 0) {
    /* @casm branch=near */ if (/* @casm form=or */ ovl20_dispatch_place_ocean_diagonal_gap(x, y) == 0) goto choose_forest_feature;
    accumulator = tile;
    accumulator &= (int16_t)0xFF5F;
    tile = accumulator;
    /* @casm branch=near pad=nop */ goto choose_forest_feature;
  }
  if (((uint8_t)tile & 32) == 0) goto choose_feature_chances;
  tile |= 128;
mark_land_feature:
  (/* @casm form=shared-call */ ovl20_write_pixel(x, y, 1,
      ovl20_land_surface.height, ovl20_land_surface.stride,
      ovl20_land_surface.offset, ovl20_land_surface.segment));
finish_land_feature:
  /* @casm branch=near pad=nop */ goto choose_forest_feature;
choose_feature_chances:
  /* @casm form=sub-zero */ accumulator = 0;
  forest_chance = accumulator;
  hill_chance = accumulator;
  accumulator = terrain;
  goto select_feature_chances;
feature_terrain_0:
  accumulator = 1;
  forest_chance = accumulator;
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm order=rtl */ random_in_range((hill_chance = 0), accumulator)) != 0) goto choose_forest_feature;
  terrain = 2;
  goto choose_forest_feature;
feature_terrain_1:
  accumulator = 1;
  forest_chance = accumulator;
  hill_chance = accumulator;
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, accumulator) != 0) goto choose_forest_feature;
  terrain = 3;
  /* @casm branch=near pad=nop */ goto choose_forest_feature;
feature_terrain_3:
  if (terrain == 3) {
    if (/* @casm form=or */ random_in_range(0, 2) == 0) {
      terrain = 2;
    }
  }
  accumulator = 2;
  hill_chance = accumulator;
  forest_chance = accumulator;
choose_hill_feature:
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, 1) != 0) goto choose_forest_feature;
mark_hill_feature:
  (/* @casm form=shared-call */ ovl20_write_pixel(x, y, 2,
      ovl20_land_surface.height, ovl20_land_surface.stride,
      ovl20_land_surface.offset, ovl20_land_surface.segment));
  /* @casm pad=nop */ goto finish_land_feature;
feature_terrain_4:
  forest_chance = 3;
  accumulator = 1;
  hill_chance = accumulator;
  if (/* @casm form=or */ random_in_range(0, accumulator) != 0) goto choose_land_feature;
  terrain = 6;
  /* @casm branch=short pad=nop */ goto choose_land_feature;
feature_terrain_5:
  forest_chance = 3;
  hill_chance = 2;
  if (/* @casm form=or */ random_in_range(0, 1) == 0) {
    terrain = 7;
  }
choose_land_feature:
  if (/* @casm form=or */ random_in_range(0, 1) != 0) goto choose_forest_feature;
  goto mark_land_feature;
feature_terrain_6:
  forest_chance = 5;
  hill_chance = 3;
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, 1) != 0) goto choose_hill_feature;
  terrain = 4;
  /* @casm branch=near pad=nop */ goto choose_hill_feature;
feature_terrain_7:
  forest_chance = 5;
  hill_chance = 3;
  if (/* @casm form=or */ random_in_range(0, 1) != 0) {
    terrain = 5;
  }
  if (/* @casm form=or */ random_in_range(0, 1) == 0) goto choose_forest_feature;
  goto mark_hill_feature;
select_feature_chances:
  /* @casm switch=dense form=switch-head pad=nop */
  switch (accumulator) {
    case 0: goto feature_terrain_0;
    case 1: goto feature_terrain_1;
    case 2: goto feature_terrain_3;
    case 3: goto feature_terrain_3;
    case 4: goto feature_terrain_4;
    case 5: goto feature_terrain_5;
    case 6: goto feature_terrain_6;
    case 7: goto feature_terrain_7;
    default: goto choose_forest_feature;
  }
choose_forest_feature:
  if (forest_chance != 0) {
    accumulator = random_in_range(0, forest_chance);
    if (/* @casm form=or */ accumulator == 0) {
      tile |= 32;
      if (hill_chance != accumulator) {
        if (/* @casm form=or */ random_in_range(accumulator, hill_chance) == 0) {
          tile |= 128;
        }
      }
    }
  }
  {
    int16_t packed;
    packed = (uint8_t)tile & 0xE0;
    packed |= terrain;
    tile = packed;
    (ovl20_write_pixel_bxa(packed, x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  /* @casm form=inc */ ++iteration;
check_variation_iteration:
  accumulator = ovl20_variation;
  /* @casm form=inc */ ++accumulator;
  accumulator *= 800;
  if (accumulator > iteration) {
    /* @casm branch=near */ if (((uint8_t)iteration & 1) == 0) goto choose_variation_tile;
    record_offset = random_in_range(0, 8);
    direction = record_offset;
    accumulator = x_offsets[(uint16_t)record_offset];
    x += accumulator;
    accumulator = y_offsets[(uint16_t)record_offset];
    y += accumulator;
    /* @casm branch=near pad=nop */ goto read_variation_tile;
  }
  process_intro_screen_events();
  y = 0;
  /* @casm branch=near pad=nop */ goto check_feature_row;
choose_adjacent_feature:
  if (/* @casm form=or */ find_best_adjacent_terrain(x, y) == 0) goto write_feature_tile;
  if (/* @casm form=or */ random_in_range(0, 1) == 0) {
    tile += 8;
    goto write_feature_tile;
  }
  if (/* @casm form=or */ random_in_range(0, 4) == 0) goto write_feature_tile;
set_highland:
  tile += 16;
write_feature_tile:
  ovl20_write_pixel(x, y, tile,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
next_feature_column:
  /* @casm form=inc */ ++x;
check_feature_column:
  accumulator = map_size_x;
  if (x >= accumulator) goto next_feature_row;
  accumulator = (uint8_t)ovl20_read_pixel(x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  tile = accumulator;
  if (accumulator == TERRAIN_OCEAN) goto next_feature_column;
  low_byte = ovl20_read_pixel(x, y,
      ovl20_land_surface.height, ovl20_land_surface.stride,
      ovl20_land_surface.offset, ovl20_land_surface.segment);
  /* @casm switch=dec-chain */ switch (low_byte) {
    case 1: goto choose_rare_feature;
    default: /* @casm branch=near */ goto choose_adjacent_feature;
  }
choose_rare_feature:
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, 8) != 0) goto set_highland;
  accumulator = tile;
  accumulator += 8;
  tile = accumulator;
  /* @casm branch=near pad=nop */ goto write_feature_tile;
next_feature_row:
  /* @casm form=inc */ ++y;
check_feature_row:
  accumulator = map_size_y;
  if (y < accumulator) {
    process_intro_screen_events();
    x = 0;
    goto check_feature_column;
  }
  ovl20_dispatch_generate_rivers();
  if (polar_side != 0) {
    (/* @casm form=shared-call */ ovl20_fill_rect_solid(0, 0, map_size_x, TERRAIN_OCEAN, 4,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
    /* @casm branch=short pad=nop */ goto outline_eastern_border;
  }
  {
    int16_t top;
    int16_t left;
    top = map_size_y;
    top -= 4;
    /* @casm form=sub-zero */ left = 0;
    (/* @casm form=shared-call */ ovl20_fill_rect_solid_daxb(top, left, map_size_x, TERRAIN_OCEAN, 4,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
outline_eastern_border:
  {
    int16_t right;
    right = map_size_x;
    right -= 3;
    (ovl20_draw_rect_outline(right, 2, 0, TERRAIN_OCEAN, /* @casm form=dec */ (map_size_y - 1),
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  iteration = 0;
  do {
    (/* @casm order=rtl stage=after-push */ ovl20_write_pixel(/* @casm form=dec */ (random_in_range(1, map_size_x) - 1), 1, 24,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
    (/* @casm order=rtl stage=after-push */ ovl20_write_pixel_daxb(/* @casm form=dec */ ((/* @casm loc=dx */ map_size_y) - 2), /* @casm form=dec */ (random_in_range(1, map_size_x) - 1), 24,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
    /* @casm form=inc */ ++iteration;
  } while (iteration < 40);
  y = 1;
  /* @casm branch=short pad=nop */ goto check_east_scan_row;
found_eastern_ocean:
  flag = 0;
move_east_scan_west:
  /* @casm form=dec */ --x;
check_east_scan:
  if (flag != 0) {
    accumulator = map_size_x;
    accumulator >>= 1;
    if (accumulator <= x) {
      if (/* @casm form=or */ check_tile_is_ocean(x, y) == 0) goto found_eastern_ocean;
      tile = ((accumulator = (uint8_t)ovl20_read_pixel(x, y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment)));
      {
        int16_t packed;
        packed = (uint8_t)tile & 0xE0;
        packed += TERRAIN_HIGH_SEAS;
        ovl20_write_pixel_bxa(packed, x, y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
      /* @casm branch=short pad=nop */ goto move_east_scan_west;
    }
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_east_scan_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator > y) {
    flag = 1;
    accumulator = map_size_x;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    goto check_east_scan;
  }
  y = 1;
  goto check_sea_row;
search_east_land:
  if (x < 1) goto check_land_found;
  if (/* @casm form=or */ check_tile_is_ocean(x, y) == 0) {
    accumulator = x;
    flag = accumulator;
  }
  /* @casm form=dec */ --x;
check_land_search:
  if (flag < 0) goto search_east_land;
check_land_found:
  /* @casm branch=near */ if (flag < 0) goto next_sea_row;
  accumulator = flag;
  accumulator += 3;
  work_value = map_size_x;
  /* @casm form=dec */ --work_value;
  /* @casm form=dec */ --work_value;
  if (accumulator > work_value) {
    accumulator = work_value;
  }
  x = accumulator;
  accumulator = y;
  accumulator -= 3;
  neighbor_y = accumulator;
  goto check_margin_row;
reset_sea_margin:
  accumulator = map_size_x;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
  if (accumulator <= x) goto extend_eastern_sea;
  /* @casm form=inc */ ++x;
check_sea_margin:
  if (/* @casm form=or */ check_tile_is_ocean(x, neighbor_y) == 0) goto reset_sea_margin;
extend_eastern_sea:
  if (/* @casm form=or */ check_tile_is_ocean(x, neighbor_y) != 0) {
    tile = ((accumulator = (uint8_t)ovl20_read_pixel(x, neighbor_y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment)));
    {
      int16_t packed;
      packed = (uint8_t)tile & 0xE0;
      packed |= TERRAIN_OCEAN;
      ovl20_write_pixel_bxa(packed, x, neighbor_y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }
  }
next_margin_row:
  /* @casm form=inc */ ++neighbor_y;
check_margin_row:
  accumulator = y;
  accumulator += 3;
  if (accumulator >= neighbor_y) {
    if (/* @casm form=or */ check_bounds_2d(x, neighbor_y) == 0) goto next_margin_row;
    /* @casm branch=near pad=nop */ goto check_sea_margin;
  }
next_sea_row:
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_sea_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator > y) {
    flag = -1;
    accumulator = map_size_x;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    goto check_land_search;
  }
  y = 1;
  /* @casm branch=near pad=nop2 */ goto check_high_seas_row;
check_high_seas_tile:
  if (/* @casm form=or */ check_tile_is_ocean(x, y) != 0) {
    tile = ((accumulator = (uint8_t)ovl20_read_pixel(x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment)));
    {
      int16_t packed;
      packed = (uint8_t)tile & 0xE0;
      packed |= TERRAIN_OCEAN;
      ovl20_write_pixel_bxa(packed, x, y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }
  }
next_high_seas_column:
  /* @casm form=dec */ --x;
check_high_seas_column:
  if (x >= 1) {
    if (flag == 0) goto check_high_seas_tile;
    low_byte = ovl20_read_pixel(x, y,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    low_byte &= TERRAIN_INDEX_MASK;
    if (low_byte == TERRAIN_HIGH_SEAS) goto next_high_seas_column;
    flag = 0;
    goto next_high_seas_column;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_high_seas_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator > y) {
    flag = 1;
    accumulator = map_size_x;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    /* @casm branch=short pad=nop */ goto check_high_seas_column;
  }
  iteration = 0;
  goto check_polar_pass;
south_polar_edge:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  /* @casm form=dec */ --accumulator;
check_polar_edge:
  y = accumulator;
  if (/* @casm form=or */ check_tile_is_ocean(x, accumulator) == 0) {
    ovl20_write_pixel(x, y, 24,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  }
  if (iteration != 0) {
    accumulator = 2;
    /* @casm branch=short pad=nop */ goto check_inner_edge;
  }
  accumulator = map_size_y;
  accumulator -= 3;
check_inner_edge:
  y = accumulator;
  if (/* @casm form=or */ check_tile_is_ocean(x, accumulator) == 0) {
    tile = get_terrain_type_ex(x, y);
    accumulator = random_in_range(0, 1);
    accumulator = -(int16_t)((uint16_t)accumulator >= 1);
    accumulator &= 24;
    {
      work_value = (uint8_t)tile & 0xE0;
      accumulator |= work_value;
    }
    tile = accumulator;
    (/* @casm stage=before-push */ ovl20_write_pixel(x, y, tile,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  if (iteration != 0) {
    accumulator = 3;
    goto check_next_inner_edge;
  }
  accumulator = map_size_y;
  accumulator -= 4;
check_next_inner_edge:
  y = accumulator;
  if (/* @casm form=or */ random_in_range(0, 1) != 0) {
    if (/* @casm form=or */ check_tile_is_ocean(x, y) == 0) {
      tile = get_terrain_type_ex(x, y);
    #ifdef __CASM__
      neighbor_x = neighbor_x;
    #endif
      tile &= 224;
      ovl20_write_pixel_bxa(tile, x, y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }
  }
  /* @casm form=inc */ ++x;
check_polar_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    /* @casm branch=near */ if (iteration == 0) goto south_polar_edge;
    accumulator = 1;
    /* @casm branch=near pad=nop */ goto check_polar_edge;
  }
  /* @casm form=inc */ ++iteration;
check_polar_pass:
  if (iteration < 2) {
    x = 0;
    goto check_polar_column;
  }
  process_intro_screen_events();
draw_map_border:
  {
    int16_t right;
    right = map_size_x;
    /* @casm form=dec */ --right;
    (ovl20_draw_rect_outline(right, 0, 0, TERRAIN_HIGH_SEAS, /* @casm form=dec */ (map_size_y - 1),
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  {
    int16_t right;
    right = map_size_x;
    /* @casm form=dec */ --right;
    /* @casm form=dec */ --right;
    (ovl20_draw_rect_outline(right, 1, 0, TERRAIN_HIGH_SEAS, /* @casm form=dec */ (map_size_y - 1),
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  }
  ovl20_fill_rect_solid(0, 0, map_size_x, 24, 1,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  {
    int16_t top;
    int16_t left;
    top = map_size_y;
    /* @casm form=dec */ --top;
    /* @casm form=sub-zero */ left = 0;
    ovl20_fill_rect_solid_daxb(top, left, map_size_x, 24, 1,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  }
  x = 0;
  /* @casm branch=near pad=nop */ goto check_cleanup_column;
check_terrain_16_to_23:
  if (accumulator >= 16) {
    if (accumulator < OVL20_TERRAIN_ARCTIC) goto remove_highland_variant;
  }
next_cleanup_row:
  /* @casm form=inc */ ++y;
check_cleanup_row:
  accumulator = map_size_y;
  /* @casm branch=near */ if (y >= accumulator) goto next_cleanup_column;
  accumulator = (uint8_t)ovl20_read_pixel_da(y, x,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  raw_tile = accumulator;
  accumulator &= TERRAIN_INDEX_MASK;
  tile = accumulator;
  if (accumulator >= OVL20_TERRAIN_ARCTIC) goto next_cleanup_row;
  if (((uint8_t)raw_tile & 32) == 0) goto check_terrain_16_to_23;
  raw_tile &= 224;
  record_offset = raw_tile;
  tile &= 7;
  record_offset |= tile;
  (/* @casm form=shared-call */ ovl20_write_pixel_bxa(record_offset, x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
finish_cleanup_tile:
  /* @casm branch=short pad=nop2 */ goto next_cleanup_row;
remove_highland_variant:
  accumulator = (uint8_t)ovl20_read_pixel(x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  tile = accumulator;
reduce_terrain_variant:
  tile += -8;
  (/* @casm form=shared-call */ ovl20_write_pixel_bxa(tile, x, y,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment));
  /* @casm pad=nop */ goto finish_cleanup_tile;
next_cleanup_column:
  process_intro_screen_events();
  /* @casm form=inc */ ++x;
check_cleanup_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    y = 0;
    goto check_cleanup_row;
  }
  ovl_20_thunk_27DC__far_1A1F_07DC();
  (/* @casm order=rtl form=sub-zero */ ovl20_fill_surface(0, ovl20_land_surface.height,
      ovl20_land_surface.stride, ovl20_land_surface.offset,
      ovl20_land_surface.segment));
  (/* @casm order=rtl form=sub-zero */ ovl20_fill_surface(0, ovl20_shape_surface.height,
      ovl20_shape_surface.stride, ovl20_shape_surface.offset,
      ovl20_shape_surface.segment));
  y = 1;
  goto check_ocean_row;
calculate_west_limit:
  accumulator = map_size_x;
  accumulator >>= 1;
check_ocean_limit:
  if (accumulator > x) {
    if (/* @casm form=or */ check_tile_is_ocean(x, y) != 0) goto mark_ocean_tile;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_ocean_row:
  accumulator = map_size_y;
  /* @casm form=dec */ --accumulator;
  if (accumulator <= y) goto begin_coastal_pass;
  x = 1;
  goto choose_ocean_limit;
mark_ocean_tile:
  set_map_layer_bit(x, y, 32, 1);
  /* @casm form=inc */ ++x;
choose_ocean_limit:
  if (existing_map == 0) goto calculate_west_limit;
  accumulator = map_size_x;
  accumulator -= 16;
  /* @casm branch=short pad=nop */ goto check_ocean_limit;
begin_coastal_pass:
  y = 0;
  goto check_coastal_row;
inspect_coastal_neighbor:
  if (work_slot >= COLONY_RING_TILE_COUNT) goto mark_open_ocean;
  record_offset = work_slot;
  if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d(
      (neighbor_x = colony_x_coords[record_offset] + x),
      (neighbor_y = colony_y_coords[record_offset] + y))) == 0) goto next_coastal_neighbor;
  if (/* @casm form=or */ check_tile_is_ocean(neighbor_x, neighbor_y) == 0) {
    flag = 1;
  }
next_coastal_neighbor:
  /* @casm form=inc */ ++work_slot;
check_coastal_neighbor:
  if (flag == 0) goto inspect_coastal_neighbor;
mark_open_ocean:
  if (flag == 0) {
    set_map_layer_bit(x, y, 4, 1);
  }
next_coastal_column:
  /* @casm form=inc */ ++x;
check_coastal_column:
  accumulator = map_size_x;
  if (x < accumulator) {
    if (/* @casm form=or */ check_tile_is_ocean(x, y) == 0) goto next_coastal_column;
    accumulator = get_tile_resource_type(x, y);
    /* @casm form=inc */ ++accumulator;
    if (accumulator == 0) goto next_coastal_column;
    /* @casm form=sub-zero */ accumulator = 0;
    flag = accumulator;
    work_slot = accumulator;
    /* @casm branch=short pad=nop */ goto check_coastal_neighbor;
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++y;
check_coastal_row:
  accumulator = map_size_y;
  if (y < accumulator) {
    x = 0;
    /* @casm branch=short pad=nop */ goto check_coastal_column;
  }
  if (existing_map != 0) {
    if (ovl20_america_flag == 0) {
      {
        /* @casm wide=dx:ax */ uint8_t far *p = ovl20_screen_ptr_a(21, 1);
        *p |= 0xA0;
      }
      {
        /* @casm wide=dx:ax */ uint8_t far *p = ovl20_screen_ptr_a(43, 68);
        *p |= 0xA0;
      }
    }
  }
  crt_memset_and_labs((uint8_t *)ship_order_bytes, -1, 4);
  iteration = 0;
  goto check_ship_iteration;
choose_first_ship_slot:
  accumulator = (/* @casm form=shared-call order=rtl */ random_in_range(1, 2));
check_ship_slot:
  random_slot = accumulator;
  table_offset = accumulator;
  if (ship_order_bytes[table_offset] < 0) {
    accumulator = 1;
    goto check_slot_available;
  }
  /* @casm form=sub-zero */ accumulator = 0;
check_slot_available:
  flag = accumulator;
  if (/* @casm form=or */ accumulator == 0) goto retry_ship_slot;
  low_byte = (uint8_t)nation;
  ship_order_bytes[table_offset] = (int8_t)low_byte;
  process_intro_screen_events();
  /* @casm form=inc */ ++iteration;
check_ship_iteration:
  if (iteration >= 4) goto begin_ship_placement;
  accumulator = iteration;
  accumulator += display_lookup_primary_index;
  work_value = 4;
  nation = accumulator % work_value;
  flag = 0;
retry_ship_slot:
  if (iteration == 0) {
    if (existing_map == 0) goto choose_first_ship_slot;
  }
  accumulator = (/* @casm form=shared-call order=rtl */ random_in_range(0, 3));
  goto check_ship_slot;
begin_ship_placement:
  iteration = 0;
  /* @casm branch=short pad=nop */ goto check_ship_placement;
find_high_seas_start:
  if (get_terrain_type_ex(x, y) != TERRAIN_HIGH_SEAS) goto store_nation_start;
  /* @casm form=dec */ --x;
check_start_column:
  if (x > 2) goto find_high_seas_start;
store_nation_start:
  /* @casm form=inc */ ++x;
  low_byte = (uint8_t)x;
  record_offset = nation * 316;
  ovl20_nation_start_x[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)y;
  ovl20_nation_start_y[(uint16_t)record_offset] = low_byte;
  /* @casm form=inc */ ++iteration;
check_ship_placement:
  if (iteration < 4) {
    table_offset = iteration;
    accumulator = ship_order_bytes[table_offset];
    nation = accumulator;
    accumulator = map_size_y;
    work_value = 5;
    accumulator = accumulator / work_value;
    /* @casm form=lea */ work_value = table_offset + 1;
    accumulator = (int16_t)((int32_t)accumulator * work_value);
    y = accumulator;
    accumulator = map_size_x;
    /* @casm form=dec */ --accumulator;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    goto check_start_column;
  }
  return;
}
/* +0x2488 | relocated resident target 0x1A9F6: ovl_20_thunk_2806 | RELOC +0x248B */
/* @casm-thunk target=0x1a1f:0x806 label=dispatch_walk_land_branches_entry */
/* +0x248D | relocated resident target 0x1AA04: ovl_20_thunk_2814 | RELOC +0x2490 */
/* @casm-thunk target=0x1a1f:0x814 label=dispatch_walk_land_16_entry */
/* +0x2492 | relocated resident target 0x1AA12: ovl_20_thunk_2822 | RELOC +0x2495 */
/* @casm-thunk target=0x1a1f:0x822 label=dispatch_add_land_patch_entry */
/* +0x2497 | relocated resident target 0x1AA20: ovl_20_thunk_2830 | RELOC +0x249A */
/* @casm-thunk target=0x1a1f:0x830 label=dispatch_place_ocean_diagonal_gap_entry */
/* +0x249C | relocated resident target 0x1AA3C: ovl_20_thunk_284C | RELOC +0x249F */
/* @casm-thunk target=0x1a1f:0x84c label=dispatch_generate_rivers_entry */
/* +0x24A1 | relocated resident target 0x1AA4A: ovl_20_thunk_285A | RELOC +0x24A4 */
/* @casm-thunk target=0x1a1f:0x85a label=dispatch_walk_land_64_entry */
/* resident image 0x1AA6C; target 024A:0006 */

/* Initialize native profiles, choose settlements, create units, and mark nearby claims. */
/* @casm-func addr=0x24A6 seg=0x008D size=2387 cc=far-caller save-regs=si locals="min_score, candidate_x, accepted, uint8_t tribe_name_buf[80], candidate_y, uint8_t file_name_buf[80], placed_count, site_score, more_file_sites, neighbor_index, neighbor_x, profile_index, neighbor_occupied, x_jitter, neighbor_y, y_jitter, file_sites, attempts, x, load_from_file, target_count, y, index, terrain, created_index, first_file_site, region, site_result, candidate_count, direction, relation_base" label=ovl_20_thunk_287C */
void ovl20_initialize_native_settlements(void) {
  int16_t accumulator;
  uint8_t low_byte;
  /* @casm loc=bx */ int16_t record_offset;
  int16_t table_offset;
  int16_t min_score;
  int16_t candidate_x;
  int16_t accepted;
  uint8_t tribe_name_buf[80];
  int16_t candidate_y;
  uint8_t file_name_buf[80];
  int16_t placed_count;
  int16_t site_score;
  int16_t more_file_sites;
  int16_t neighbor_index;
  int16_t neighbor_x;
  int16_t profile_index;
  int16_t neighbor_occupied;
  int16_t x_jitter;
  int16_t neighbor_y;
  int16_t y_jitter;
#ifdef __CASM__
  /* @casm init=uninit */ int16_t file_sites;
#else
  int16_t file_sites = 0;
#endif
  int16_t attempts;
  int16_t x;
  int16_t load_from_file;
  int16_t target_count;
  int16_t y;
  int16_t index;
  int16_t terrain;
  int16_t created_index;
  int16_t first_file_site;
  int16_t region;
  int16_t site_result;
  int16_t candidate_count;
  int16_t direction;
  int16_t relation_base;
  ovl20_initialize_seed(ovl20_native_seed);
  ovl_24_thunk_1928__far_191F_0928(ovl20_names_key, ovl20_tribes_key);
  target_count = OVL20_COARSE_LINK_BYTES;
  crt_memset_and_labs(ovl20_coarse_occupied, 0, OVL20_COARSE_LINK_BYTES);
  /* @casm form=sub-zero */ accumulator = 0;
  placed_count = accumulator;
  profile_index = accumulator;
  /* @casm branch=short pad=nop */ goto check_profile_clear;
clear_profile_site:
  record_offset = profile_index;
  ovl20_profile_has_site[(uint16_t)record_offset] = 0;
  /* @casm form=inc */ ++profile_index;
check_profile_clear:
  if (profile_index < 8) goto clear_profile_site;
  profile_index = 0;
  /* @casm branch=near pad=nop */ goto check_profile_initialization;
initialize_relation_base:
  relation_base = 0;
initialize_relation:
  accumulator = random_in_range(0, 14);
  accumulator += relation_base;
  table_offset = index;
  table_offset <<= 1;
  record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
#ifdef __CASM__
  *(int16_t *)((uint8_t *)(uint16_t)record_offset + table_offset + 0x46) = accumulator;
#else
  ovl20_profile->initial_relation[index] = (uint16_t)accumulator;
#endif
  record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
  table_offset = index;
#ifdef __CASM__
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->relation_flags[table_offset] = 0;
#else
  ovl20_profile->relation_flags[table_offset] = 0;
#endif
  /* @casm form=inc */ ++index;
check_relation_index:
  if (index < 4) {
    if (index >= 4) goto initialize_relation_base;
    record_offset = index * PLAYER_STRIDE;
    if (ovl20_player_ai_bytes[(uint16_t)record_offset] != 0) goto initialize_relation_base;
    accumulator = difficulty;
    accumulator <<= 1;
    relation_base = accumulator;
    /* @casm branch=short pad=nop */ goto initialize_relation;
  }
  index = 0;
  do {
    record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
    table_offset = index;
  #ifdef __CASM__
    ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->status_bytes[table_offset] = 0;
  #else
    ovl20_profile->status_bytes[table_offset] = 0;
  #endif
    /* @casm form=inc */ ++index;
  } while (index < 12);
  index = 0;
  do {
    table_offset = index;
    table_offset <<= 1;
    record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
  #ifdef __CASM__
    *(uint16_t *)((uint8_t *)(uint16_t)record_offset + table_offset + 0x0E) = 0;
  #else
    ovl20_profile->stock_values[index] = 0;
  #endif
    /* @casm form=inc */ ++index;
  } while (index < 16);
  /* @casm form=inc */ ++profile_index;
check_profile_initialization:
  if (profile_index >= 8) goto select_tribe_file;
  colony_set_current(profile_index);
  ovl_24_thunk_191C__far_191F_091C();
  ovl_24_thunk_288A__far_1A1F_088A();
  ovl_24_thunk_288A__far_1A1F_088A();
  ovl_24_thunk_288A__far_1A1F_088A();
  accumulator = (int16_t)ovl_24_thunk_288A__far_1A1F_088A();
  record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
#ifdef __CASM__
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->growth_weight = (uint8_t)accumulator;
#else
  ovl20_profile->growth_weight = (uint8_t)accumulator;
#endif
  low_byte = 1;
  record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
#ifdef __CASM__
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->home_y = low_byte;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->home_x = low_byte;
#else
  ovl20_profile->home_y = low_byte;
  ovl20_profile->home_x = low_byte;
#endif
  /* @casm form=sub-zero */ low_byte = 0;
#ifdef __CASM__
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->initial_state[0] = low_byte;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->initial_state[1] = low_byte;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->initial_state[2] = low_byte;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->initial_state[3] = low_byte;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->initial_state[4] = low_byte;
#else
  ovl20_profile->initial_state[0] = low_byte;
  ovl20_profile->initial_state[1] = low_byte;
  ovl20_profile->initial_state[2] = low_byte;
  ovl20_profile->initial_state[3] = low_byte;
  ovl20_profile->initial_state[4] = low_byte;
#endif
  /* @casm form=sub-zero */ accumulator = 0;
#ifdef __CASM__
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->counter_a = (uint16_t)accumulator;
  ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->nearby_terrain_value = (uint16_t)accumulator;
#else
  ovl20_profile->counter_a = (uint16_t)accumulator;
  ovl20_profile->nearby_terrain_value = (uint16_t)accumulator;
#endif
  index = accumulator;
  /* @casm branch=near pad=nop */ goto check_relation_index;
select_tribe_file:
  process_intro_screen_events();
  load_from_file = 0;
  if (ovl20_custom_map_flag != 0) {
    load_from_file = 1;
    crt_strcpy(file_name_buf, ovl20_default_tribe_file);
    if (ovl20_america_flag != 0) {
      crt_strcpy(file_name_buf, ovl20_america_map);
      crt_strcat(file_name_buf, ovl20_tribe_filename_suffix);
    }
    accumulator = fwd_0B22(file_name_buf);
    if (/* @casm form=or */ accumulator == 0) {
      load_from_file = accumulator;
    }
  }
  profile_index = 0;
  goto check_tribe_profile;
read_tribe_home:
  record_offset = profile_index;
  accumulator = record_offset;
  record_offset <<= 1;
  record_offset += accumulator;
  record_offset <<= 1;
  {
    uint8_t far *name_ptr = (/* @casm order=rtl */ find_nth_string_in_buf(*(uint16_t *)(ovl20_tribe_name_bytes + record_offset)));
    crt_far_strcpy((uint8_t far *)tribe_name_buf, name_ptr);
  }
  crt_far_strupr((uint8_t far *)tribe_name_buf);
  /* @casm branch=near */ if (/* @casm form=or */ ovl_24_thunk_1928__far_191F_0928(file_name_buf, tribe_name_buf) == 0) goto begin_file_sites;
next_tribe_profile:
  /* @casm form=inc */ ++profile_index;
check_tribe_profile:
  /* @casm branch=near */ if (profile_index >= 8) goto choose_additional_settlements;
  attempts = 0;
  process_intro_screen_events();
  if (load_from_file != 0) goto read_tribe_home;
  /* @casm form=sub-zero */ accumulator = 0;
  accepted = accumulator;
  attempts = accumulator;
choose_tribe_site:
  /* @casm form=inc */ ++attempts;
  accumulator = map_size_x;
  accumulator -= 8;
  accumulator = random_in_range(8, accumulator);
  x = accumulator;
  accumulator = map_size_y;
  accumulator -= 12;
  accumulator = random_in_range(12, accumulator);
  y = accumulator;
  /* @casm branch=near */ if (/* @casm form=or */ check_tile_is_ocean(x, accumulator) != 0) goto check_tribe_site_attempt;
  /* @casm branch=near */ if (((uint8_t)screen_read_a(x, y) & 32) != 0) goto check_tribe_site_attempt;
  site_result = update_trade_tile_display(x, y, -1, -1);
  accumulator = nearest_colony_distance;
  site_score = accumulator;
  if (/* @casm form=or */ accumulator == 0) goto check_tribe_site_attempt;
  accumulator = attempts;
  accumulator >>= 2;
  accumulator -= 90;
  accumulator = -accumulator;
  if (accumulator > site_score) goto check_tribe_site_attempt;
  if (site_score < 8) {
    accumulator = 8;
    accumulator -= site_score;
    accumulator *= 1000;
    if (accumulator > attempts) goto check_tribe_site_attempt;
  }
  if (profile_index < 2) {
    accumulator = x;
    accumulator <<= 3;
    if (accumulator > attempts) goto check_tribe_site_attempt;
  }
  {
    /* @casm loc=cx */ int16_t five;
    accumulator = y;
    five = 5;
    accumulator = accumulator / five;
    record_offset = accumulator;
    accumulator = x;
    accumulator = accumulator / five;
    table_offset = accumulator * TRIBE_STRIDE;
    if (ovl20_coarse_occupied[record_offset + table_offset] == 0) goto accept_tribe_site;
  }
  if (attempts < 10000) goto check_tribe_site_attempt;
accept_tribe_site:
  accepted = 1;
check_tribe_site_attempt:
  if (accepted == 0) {
    /* @casm branch=near */ if (attempts < 12000) goto choose_tribe_site;
  }
  /* @casm branch=near */ if (accepted == 0) goto next_tribe_profile;
  low_byte = (uint8_t)x;
  record_offset = profile_index * TRIBE_GROUP_STRIDE;
  ((uint8_t *)ovl20_profiles)[record_offset] = low_byte;
  low_byte = (uint8_t)y;
  ((uint8_t *)ovl20_profiles)[record_offset + 1] = low_byte;
  accumulator = (/* @casm order=rtl */ ovl_12_thunk_2440__far_1A1F_0440(profile_index + 4, x, y));
  created_index = accumulator;
  set_colony_by_route(accumulator);
  ((uint8_t *)current_tribe)[3] |= 4;
  record_offset = profile_index;
  /* @casm form=inc */ ++ovl20_profile_has_site[(uint16_t)record_offset];
  {
    /* @casm loc=cx */ int16_t five;
    accumulator = y;
    five = 5;
    accumulator = accumulator / five;
    record_offset = accumulator;
    accumulator = x;
    accumulator = accumulator / five;
    table_offset = accumulator * TRIBE_STRIDE;
    *(uint8_t *)((uint8_t *)ovl20_coarse_occupied + record_offset + table_offset) = 1;
  }
  /* @casm form=inc */ ++placed_count;
  /* @casm branch=near pad=nop */ goto next_tribe_profile;
begin_file_sites:
  accumulator = 1;
  first_file_site = accumulator;
  more_file_sites = accumulator;
read_file_site:
  ovl_24_thunk_191C__far_191F_091C();
  x = (int16_t)ovl_24_thunk_288A__far_1A1F_088A();
  y = (int16_t)ovl_24_thunk_288A__far_1A1F_088A();
  /* @casm branch=near */ if (x <= 0) goto end_file_sites;
  attempts = 0;
choose_file_site_jitter:
  /* @casm form=inc */ ++attempts;
  table_offset = random_in_range(-1, 1);
  table_offset += (/* @casm order=rtl */ random_in_range(-1, 1));
  x_jitter = table_offset;
  accumulator = table_offset;
  accumulator += x;
  candidate_x = accumulator;
  table_offset = random_in_range(-1, 1);
  table_offset += (/* @casm order=rtl */ random_in_range(-1, 1));
  y_jitter = table_offset;
  table_offset += y;
  candidate_y = table_offset;
  accepted = 0;
  /* @casm branch=near */ if (/* @casm form=or */ check_bounds_2d(candidate_x, table_offset) == 0) goto check_file_site_attempt;
  if ((screen_read_b(candidate_x, candidate_y) & 3) != 0) goto check_file_site_attempt;
  accumulator = get_terrain_type_ex(candidate_x, candidate_y);
  terrain = accumulator;
  if (accumulator >= OVL20_TERRAIN_ARCTIC) goto check_file_site_attempt;
  terrain &= 7;
  if (terrain >= 2) {
    if (terrain <= 6) goto score_file_site;
  }
  if (terrain != 0) goto check_file_site_attempt;
score_file_site:
  neighbor_occupied = update_trade_tile_display(candidate_x, candidate_y, -1, -1);
  if (attempts < 33) {
    min_score = 3;
    /* @casm branch=short pad=nop */ goto check_file_site_score;
  }
  if (attempts < 66) {
    min_score = 2;
    goto check_file_site_score;
  }
  min_score = 1;
check_file_site_score:
  accumulator = min_score;
  if (nearest_colony_distance > accumulator) {
    accepted = 1;
  }
check_file_site_attempt:
  if (accepted == 0) {
    /* @casm branch=near */ if (attempts < 100) goto choose_file_site_jitter;
  }
  if (accepted == 0) goto check_more_file_sites;
  accumulator = (/* @casm order=rtl */ ovl_12_thunk_2440__far_1A1F_0440(profile_index + 4, candidate_x, candidate_y));
  created_index = accumulator;
  if (first_file_site != 0) {
    record_offset = accumulator * TRIBE_STRIDE;
    ovl20_tribe_flags_at_offset[(uint16_t)record_offset] |= 4;
    first_file_site = 0;
  }
  /* @casm form=inc */ ++file_sites;
  goto check_more_file_sites;
end_file_sites:
  more_file_sites = 0;
check_more_file_sites:
  /* @casm branch=near */ if (more_file_sites != 0) goto read_file_site;
  /* @casm branch=near pad=nop */ goto next_tribe_profile;
choose_additional_settlements:
  /* @casm branch=near */ if (load_from_file != 0) goto begin_native_units;
  attempts = 0;
  /* @casm branch=near pad=nop */ goto check_placed_count;
check_additional_attempts:
  accumulator = target_count;
  accumulator <<= 3;
  /* @casm branch=near */ if (accumulator <= attempts) goto begin_native_units;
  /* @casm branch=near */ if ((int16_t)tribe_count >= 84) goto begin_native_units;
  do {
    accumulator = random_in_range(0, 7);
    profile_index = accumulator;
    record_offset = accumulator;
  } while (ovl20_profile_has_site[(uint16_t)record_offset] == 0);
  record_offset = accumulator * TRIBE_GROUP_STRIDE;
  {
    uint8_t hx = ((uint8_t *)ovl20_profiles)[record_offset];
    /* @casm loc=cl */ uint8_t five = 5;
    x = (int16_t)((uint16_t)hx / (uint16_t)five);
    hx = ((uint8_t *)ovl20_profiles)[record_offset + 1];
    y = (int16_t)((uint16_t)hx / (uint16_t)five);
  }
  accepted = 0;
  /* @casm form=inc */ ++attempts;
choose_neighbor_direction:
  record_offset = random_in_range(0, 7);
  direction = record_offset;
  accumulator = x_offsets[(uint16_t)record_offset];
  x += accumulator;
  accumulator = y_offsets[(uint16_t)record_offset];
  y += accumulator;
  if (x >= 0) {
    if (x < 15) {
      if (y >= 0) {
        if (y < 18) {
          table_offset = x * TRIBE_STRIDE;
          record_offset = y;
          if (ovl20_coarse_occupied[record_offset + table_offset] == 0) {
            accepted = 1;
          }
          if (accepted == 0) goto choose_neighbor_direction;
        }
      }
    }
  }
  /* @casm branch=near */ if (accepted == 0) goto check_placed_count;
  candidate_count = 0;
  accumulator = 5;
  accumulator = (int16_t)((int32_t)accumulator * x);
  x = accumulator;
  accumulator = 5;
  accumulator = (int16_t)((int32_t)accumulator * y);
  y = accumulator;
  /* @casm form=inc */ ++accumulator;
  candidate_y = accumulator;
  goto check_candidate_row;
check_neighbor_occupancy:
  if (neighbor_index >= 9) goto check_candidate_occupancy;
  record_offset = neighbor_index;
  low_byte = (/* @casm order=rtl */ screen_read_b(
    (neighbor_x = x_offsets[record_offset] + candidate_x),
    (neighbor_y = y_offsets[record_offset] + candidate_y)));
  if ((low_byte & 3) != 0) {
    neighbor_occupied = 1;
  }
  /* @casm form=inc */ ++neighbor_index;
check_neighbor_occupied:
  if (neighbor_occupied == 0) goto check_neighbor_occupancy;
check_candidate_occupancy:
  if (neighbor_occupied == 0) goto save_candidate;
next_candidate_column:
  /* @casm form=inc */ ++candidate_x;
check_candidate_column:
  accumulator = x;
  accumulator += 4;
  if (accumulator <= candidate_x) goto next_candidate_row;
  if (/* @casm form=or */ check_bounds_2d(candidate_x, candidate_y) == 0) goto next_candidate_column;
  if ((screen_read_b(candidate_x, candidate_y) & 3) != 0) goto next_candidate_column;
  accumulator = get_terrain_type_ex(candidate_x, candidate_y);
  terrain = accumulator;
  if (accumulator >= OVL20_TERRAIN_ARCTIC) goto next_candidate_column;
  terrain &= 7;
  if (terrain >= 2) {
    if (terrain <= 6) goto begin_neighbor_occupancy;
  }
  if (terrain != 0) goto next_candidate_column;
begin_neighbor_occupancy:
  /* @casm form=sub-zero */ accumulator = 0;
  neighbor_occupied = accumulator;
  neighbor_index = accumulator;
  /* @casm branch=short pad=nop */ goto check_neighbor_occupied;
save_candidate:
  low_byte = (uint8_t)candidate_x;
  record_offset = candidate_count;
  ovl20_candidate_x[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)candidate_y;
  ovl20_candidate_y[(uint16_t)record_offset] = low_byte;
  /* @casm form=inc */ ++candidate_count;
  /* @casm branch=near pad=nop */ goto next_candidate_column;
next_candidate_row:
  /* @casm form=inc */ ++candidate_y;
check_candidate_row:
  accumulator = y;
  accumulator += 4;
  if (accumulator > candidate_y) {
    accumulator = x;
    /* @casm form=inc */ ++accumulator;
    candidate_x = accumulator;
    goto check_candidate_column;
  }
  if (candidate_count != 0) {
    accumulator = candidate_count;
    /* @casm form=dec */ --accumulator;
    record_offset = random_in_range(0, accumulator);
    created_index = record_offset;
    accumulator = ovl20_candidate_x[(uint16_t)record_offset];
    candidate_x = accumulator;
    {
      /* @casm loc=cx form=sub-zero */ int16_t native_y = ovl20_candidate_y[(uint16_t)record_offset];
      candidate_y = native_y;
      update_trade_tile_display(accumulator, native_y, -1, -1);
    }
    created_index = ovl_12_thunk_2440__far_1A1F_0440(ovl20_created_tribe_nation, candidate_x, candidate_y);
  }
  {
    /* @casm loc=cx */ int16_t five;
    accumulator = y;
    five = 5;
    accumulator = accumulator / five;
    record_offset = accumulator;
    accumulator = x;
    accumulator = accumulator / five;
    table_offset = accumulator * TRIBE_STRIDE;
    *(uint8_t *)((uint8_t *)ovl20_coarse_occupied + record_offset + table_offset) = 1;
  }
  /* @casm form=inc */ ++placed_count;
  process_intro_screen_events();
check_placed_count:
  accumulator = placed_count;
  /* @casm branch=near */ if (target_count > accumulator) goto check_additional_attempts;
begin_native_units:
  index = 0;
  /* @casm branch=near pad=nop */ goto check_native_unit;
begin_native_unit_site:
  attempts = 0;
  record_offset = accumulator * TRIBE_STRIDE;
  accumulator = (uint8_t)(screen_read_c_nibble(
    (uint16_t)ovl20_tribe_x_at_offset[(uint16_t)record_offset],
    (uint16_t)ovl20_tribe_y_at_offset[(uint16_t)record_offset]));
  region = accumulator;
choose_native_unit_site:
  accumulator = random_in_range(-2, 2);
  record_offset = index * TRIBE_STRIDE;
  {
    /* @casm loc=cx form=sub-zero */ uint16_t candidate = ovl20_tribe_x_at_offset[(uint16_t)record_offset];
    candidate += (uint16_t)accumulator;
    x = (int16_t)candidate;
  }
  table_offset = record_offset;
  accumulator = (/* @casm order=rtl */ random_in_range(-2, 2));
  {
    /* @casm loc=cx form=sub-zero */ uint16_t candidate = ovl20_tribe_y_at_offset[(uint16_t)table_offset];
    accumulator += (int16_t)candidate;
  }
  y = accumulator;
  accumulator = check_bounds_2d(x, accumulator);
  accepted = accumulator;
  if (/* @casm form=or */ accumulator != 0) {
    if (screen_read_c_nibble(x, y) != (uint8_t)region) {
      accepted = 0;
    }
    if (/* @casm form=or */ check_tile_is_ocean(x, y) != 0) {
      accepted = 0;
    }
    if ((screen_read_b(x, y) & 3) != 0) {
      accepted = 0;
    }
  }
  /* @casm form=inc */ ++attempts;
  if (accepted == 0) {
    /* @casm branch=near */ if (attempts < 100) goto choose_native_unit_site;
  }
  if (accepted != 0) {
    accumulator = (/* @casm order=rtl */ create_unit(UNIT_TYPE_NATIVE_MIN, ((uint16_t)ovl20_tribe_nation_at_offset[(uint16_t)((record_offset = index * TRIBE_STRIDE))]), x, y));
    created_index = accumulator;
    if (/* @casm form=or */ accumulator >= 0) {
      record_offset = accumulator * UNIT_STRIDE;
      low_byte = (uint8_t)index;
      ovl20_unit_home_at_offset[(uint16_t)record_offset] = low_byte;
    }
  }
  process_intro_screen_events();
  /* @casm form=inc */ ++index;
check_native_unit:
  accumulator = index;
  /* @casm branch=near */ if ((int16_t)tribe_count > accumulator) goto begin_native_unit_site;
  index = 0;
  goto check_settlement_claim;
next_claim_column:
  /* @casm form=inc */ ++x;
check_claim_column:
#ifdef __CASM__
  record_offset = (int16_t)(uint16_t)current_tribe;
#endif
#ifdef __CASM__
  accumulator = ((struct Tribe *)(uint16_t)record_offset)->x;
#else
  accumulator = current_tribe->x;
#endif
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  if (accumulator >= x) {
    if (/* @casm form=or */ check_bounds_2d(x, y) == 0) goto next_claim_column;
    accumulator = get_terrain_type_ex(x, y);
    terrain = accumulator;
    if (accumulator != 27) goto next_claim_column;
    record_offset = (int16_t)(uint16_t)current_colony_row_ptr;
  #ifdef __CASM__
    accumulator = ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->growth_weight;
    ((struct Ovl20TribeProfile *)(uint16_t)record_offset)->nearby_terrain_value += (uint16_t)accumulator;
  #else
    accumulator = ovl20_profile->growth_weight;
    ovl20_profile->nearby_terrain_value += (uint16_t)accumulator;
  #endif
    /* @casm branch=short pad=nop */ goto next_claim_column;
  }
  /* @casm form=inc */ ++y;
check_claim_row:
#ifdef __CASM__
  accumulator = ((struct Tribe *)(uint16_t)record_offset)->y;
#else
  accumulator = current_tribe->y;
#endif
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  if (accumulator >= y) {
  #ifdef __CASM__
    accumulator = ((struct Tribe *)(uint16_t)record_offset)->x;
  #else
    accumulator = current_tribe->x;
  #endif
    /* @casm form=dec */ --accumulator;
    /* @casm form=dec */ --accumulator;
    x = accumulator;
    /* @casm branch=short pad=nop */ goto check_claim_column;
  }
  /* @casm form=inc */ ++index;
check_settlement_claim:
  accumulator = index;
  if ((int16_t)tribe_count > accumulator) {
    set_colony_by_route(accumulator);
  #ifdef __CASM__
    record_offset = (int16_t)(uint16_t)current_tribe;
  #endif
  #ifdef __CASM__
    accumulator = ((struct Tribe *)(uint16_t)record_offset)->y;
  #else
    accumulator = current_tribe->y;
  #endif
    /* @casm form=dec */ --accumulator;
    /* @casm form=dec */ --accumulator;
    y = accumulator;
    goto check_claim_row;
  }
  return;
}
/* +0x2DF9 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-pad bytes=6 byte=0x00 */
