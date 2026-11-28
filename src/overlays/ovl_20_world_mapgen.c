/* Portable 64-bit C99 source for ovl_20.c
 * Overlay 20: world map generation, region labeling & link graphs,
 * settlement tile scoring, river generation, and native settlement placement.
 * Covers all 15 functions from ovl_20.casm with zero raw integer-to-pointer casts.
 */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* -------------------------------------------------------------------------
 * Module-private types and DS-backed external state
 * ------------------------------------------------------------------------- */

struct Ovl20Surface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};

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

struct Ovl20Settlement {
  uint8_t x;
  uint8_t y;
  uint8_t nation;
  uint8_t flags;
  uint8_t pad_04[14];
};

struct Ovl20TribeNameRecord {
  uint16_t string_index;
  uint16_t word_02;
  uint16_t word_04;
};

struct Ovl20NationStart {
  uint8_t start_x;
  uint8_t start_y;
  uint8_t pad_02[314];
};

struct Ovl20PlayerAI {
  uint8_t is_ai;
  uint8_t pad_01[51];
};

struct Ovl20UnitHome {
  uint8_t pad_00[18];
  uint8_t home_settlement;
  uint8_t pad_13[9];
};

/* Direction / site offset tables */
extern int8_t ovl20_cardinal_dx[4];              /* DS:0x00A8 */
extern int8_t ovl20_cardinal_dy[4];              /* DS:0x00AE */
extern int8_t ovl20_adjacent_dx[9];              /* DS:0x00B4 */
extern int8_t ovl20_adjacent_dy[9];              /* DS:0x00BE */
extern int8_t ovl20_site_dx[21];                 /* DS:0x00C8 */
extern int8_t ovl20_site_dy[21];                 /* DS:0x00DE */

/* Map plane buffers and dimensions */
extern uint8_t far *ovl20_terrain_plane;         /* DS:0x015C */
extern uint8_t far *ovl20_land_plane;            /* DS:0x0160 */
extern uint8_t far *ovl20_region_plane;          /* DS:0x0164 */
extern uint8_t far *ovl20_shape_plane;           /* DS:0x0168 */
extern uint16_t ovl20_plane_bytes;               /* DS:0x0180 */
extern uint16_t ovl20_world_seed;                /* DS:0x0190 */
extern uint16_t ovl20_world_seed_aux;            /* DS:0x0192 */
extern int16_t ovl20_building_links;             /* DS:0x1DD4 */
extern uint8_t ovl20_region_overflow_msg[];      /* DS:0x1E46 */
extern uint8_t ovl20_cache_write_mode[3];        /* DS:0x1E5C */
extern uint8_t ovl20_cache_write_filename[12];   /* DS:0x1E5F */
extern uint8_t ovl20_cache_read_mode[3];         /* DS:0x1E6E */
extern uint8_t ovl20_cache_read_filename[12];    /* DS:0x1E71 */
extern int16_t ovl20_land_amount;                /* DS:0x1E7E */
extern int16_t ovl20_land_shape;                 /* DS:0x1E80 */
extern int16_t ovl20_temperature;                /* DS:0x1E82 */
extern int16_t ovl20_climate;                    /* DS:0x1E84 */
extern int16_t ovl20_variation;                  /* DS:0x1E86 */
extern uint8_t ovl20_tribes_key[7];              /* DS:0x1E88 */
extern uint8_t ovl20_names_key[6];               /* DS:0x1E8F */
extern uint8_t ovl20_default_tribe_file[];       /* DS:0x1E95 "TRIBE.TXT" */
extern uint8_t ovl20_tribe_filename_suffix[];    /* DS:0x1E9F */
extern uint8_t ovl20_america_map[9];             /* DS:0x2166 "AMER2.MP" */
extern int16_t ovl20_america_flag;               /* DS:0x2174 */
extern uint16_t *ovl20_region_scratch_words;     /* DS:0x23C6 (16384 counts + grid) */
extern int8_t ovl20_walk_right;                  /* DS:0x2D1E */
extern int8_t ovl20_walk_bottom;                 /* DS:0x2D1F */
extern int8_t ovl20_walk_left;                   /* DS:0x2D20 */
extern int8_t ovl20_walk_top;                    /* DS:0x2D21 */
extern int16_t ovl20_land_tally;                 /* DS:0x2D22 */
extern uint8_t ovl20_terrain_score[];            /* DS:0x2F79 */
extern struct Ovl20UnitHome ovl20_unit_records[];/* DS:0x3138 */
extern int16_t ovl20_custom_map_flag;            /* DS:0x5388 */
extern struct Ovl20PlayerAI ovl20_player_ai[4];  /* DS:0x543F */
extern struct Ovl20Settlement ovl20_settlements[]; /* DS:0x54EC */
extern struct Ovl20TribeProfile ovl20_profiles[8]; /* DS:0x5AD6 */
extern uint16_t ovl20_native_seed;               /* DS:0x83A6 */
extern struct Ovl20Surface ovl20_terrain_surface;/* DS:0x85A8 */
extern struct Ovl20Surface ovl20_land_surface;   /* DS:0x85B0 */
extern struct Ovl20Surface ovl20_region_surface; /* DS:0x85B8 */
extern struct Ovl20Surface ovl20_shape_surface;  /* DS:0x85C0 */
extern uint16_t ovl20_region_sizes[16];          /* DS:0x85C8 */
extern uint8_t ovl20_land_links[270];            /* DS:0x85E8 */
extern uint8_t ovl20_ocean_links[270];           /* DS:0x86F6 */
extern struct Ovl20NationStart ovl20_nation_starts[4]; /* DS:0x883A */
extern struct Ovl20TribeNameRecord ovl20_tribe_names[8]; /* DS:0x8D14 */
extern struct Ovl20Settlement *ovl20_current_settlement; /* DS:0x8D4A */
extern struct Ovl20TribeProfile *ovl20_current_profile;  /* DS:0x8D4E */
extern int16_t ovl20_created_tribe_nation;       /* DS:0x8D50 */
extern int16_t ovl20_site_score;                 /* DS:0x8DB8 */
extern uint16_t ovl20_region_good_tiles[16];     /* DS:0x945E */
extern uint8_t ovl20_profile_has_site[8];        /* DS:0x962A */
extern uint8_t ovl20_resource_score[];           /* DS:0x97B2 */
extern uint8_t ovl20_coarse_occupied[270];       /* DS:0x9FAA */
extern uint8_t ovl20_candidate_x[256];           /* DS:0xA372 */
extern uint8_t ovl20_candidate_y[256];           /* DS:0xA472 */

/* External resident / cross-overlay helpers */
extern void ovl20_initialize_seed(uint16_t seed);
extern void ovl20_report_region_overflow(uint8_t *msg);
extern struct CrtStream *ovl20_open_cache(uint8_t *mode, uint8_t far *filename);
extern int16_t ovl20_check_file_exists(uint8_t *filename);
extern uint8_t ovl20_read_pixel(int16_t x, int16_t y, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
extern void ovl20_write_pixel(int16_t x, int16_t y, uint16_t pixel, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
extern void ovl20_fill_surface(uint8_t color, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment);
extern void ovl20_fill_rect(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg);
extern void ovl20_draw_rect_outline(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height_px, uint16_t surf_h, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg);
extern uint8_t *ovl20_screen_ptr_a(int16_t x, int16_t y);
extern uint8_t *ovl20_screen_ptr_d(int16_t x, int16_t y);

/* Forward declarations for internal overlay calls */
uint16_t ovl20_label_map_regions(void);
int16_t ovl20_find_region_tile(int16_t *out_x, int16_t start_y, int16_t start_x, int16_t ocean, int16_t *out_y);
void ovl20_stamp_land_corner(int16_t x, int16_t y);
void ovl20_walk_land_64(int16_t x, int16_t y);
void ovl20_walk_land_branches(int16_t x, int16_t y);
void ovl20_walk_land_16(int16_t x, int16_t y);
void ovl20_add_land_patch(int16_t isolated);
int16_t ovl20_place_ocean_diagonal_gap(int16_t x, int16_t y);
void ovl20_generate_rivers(void);

/* -------------------------------------------------------------------------
 * 1. ovl20_label_map_regions
 * Connected-component labeling of ocean (pass 1) and land (pass 0) regions,
 * compacting region IDs into 1..15 and storing sizes in ovl20_region_sizes[].
 * ------------------------------------------------------------------------- */
uint16_t ovl20_label_map_regions(void) {
  uint16_t *counts = ovl20_region_scratch_words;
  uint16_t *grid = ovl20_region_scratch_words + 16384;
  uint16_t overflow_mask = 0;
  int16_t ocean_pass;
  int16_t region_index;

  ovl20_fill_surface(0,
      ovl20_region_surface.height, ovl20_region_surface.stride,
      ovl20_region_surface.offset, ovl20_region_surface.segment);

  for (ocean_pass = 1; ocean_pass >= 0; --ocean_pass) {
    int16_t y;
    int16_t x;
    int16_t next_id = 0;
    int16_t region_id = 0;
    int16_t in_run = 0;

    crt_far_memset((uint8_t *)counts, 0, 32768);
    crt_far_memset((uint8_t *)grid, 0, (uint16_t)((uint16_t)map_size_y * (uint16_t)map_size_x * 2));

    for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
      for (x = (int16_t)map_size_x - 2; x >= 1; --x) {
        if (!check_bounds_2d(x, y) || check_tile_is_ocean(x, y) != ocean_pass) {
          in_run = 0;
          region_id = 0;
          continue;
        }

        {
          int16_t neighbor_delta;
          for (neighbor_delta = -1; neighbor_delta <= 1; ++neighbor_delta) {
            int16_t neighbor_id = (int16_t)grid[(y - 1) * (int16_t)map_size_x + x + neighbor_delta];
            if (neighbor_id == 0) {
              continue;
            }
            if (region_id == 0 || neighbor_id == region_id) {
              region_id = neighbor_id;
            } else {
              int16_t old_id = (neighbor_id >= region_id) ? neighbor_id : region_id;
              int16_t merged_id = (neighbor_id > region_id) ? region_id : neighbor_id;
              int16_t merge_y;
              int16_t scan_x;

              counts[merged_id] = (uint16_t)(counts[merged_id] + counts[old_id]);
              counts[old_id] = 0;
              for (merge_y = 1; merge_y <= y; ++merge_y) {
                for (scan_x = 1; scan_x <= (int16_t)map_size_x; ++scan_x) {
                  int32_t cell_idx = (int32_t)merge_y * (int16_t)map_size_x + scan_x;
                  if ((int16_t)grid[cell_idx] == old_id) {
                    grid[cell_idx] = (uint16_t)merged_id;
                  }
                }
              }
              region_id = merged_id;
            }
          }
        }

        if (region_id == 0) {
          if (in_run == 0) {
            next_id = 0;
            if ((y == 1 || (int16_t)map_size_y - y == 2) && ocean_pass == 0) {
              next_id = 16;
            }
            do {
              ++next_id;
            } while (counts[next_id] != 0 && next_id < 16386);
            if (next_id >= 16384) {
              next_id = 16383;
              ovl20_report_region_overflow(ovl20_region_overflow_msg);
              read_key();
            }
          }
          region_id = next_id;
        }

        grid[y * (int16_t)map_size_x + x] = (uint16_t)region_id;
        ++counts[region_id];
        in_run = 1;
      }
      process_intro_screen_events();
    }

    /* Compact region IDs > 15 into free slots 1..15 and write to region plane. */
    {
      int32_t idx = 0;
      for (y = 0; y < (int16_t)map_size_y; ++y) {
        for (x = 0; x < (int16_t)map_size_x; ++x, ++idx) {
          uint16_t cell = grid[idx];
          if (cell == 0) {
            continue;
          }
          if (cell > 15) {
            int16_t count_entry = (int16_t)counts[cell];
            if (count_entry > 0) {
              next_id = 0;
              do {
                ++next_id;
              } while (counts[next_id] != 0);
              if (next_id <= 15) {
                counts[next_id] = counts[cell];
                counts[cell] = (uint16_t)(-next_id);
                cell = (uint16_t)next_id;
                grid[idx] = cell;
              } else {
                overflow_mask |= (uint16_t)(1u << (uint16_t)ocean_pass);
                cell = 15;
                grid[idx] = 15;
              }
            } else {
              cell = (uint16_t)(-count_entry);
              grid[idx] = cell;
            }
          }
          ovl20_region_plane[idx] = (uint8_t)cell;
        }
        process_intro_screen_events();
      }
    }
  }

  for (region_index = 0; region_index < 16; ++region_index) {
    ovl20_region_sizes[region_index] = counts[region_index];
  }
  ovl_27_thunk_1AAC__far_191F_0AAC();
  return overflow_mask;
}

/* -------------------------------------------------------------------------
 * 2. ovl20_find_region_tile
 * Finds the first matching land/ocean tile inside a 2x2 cell at (start_x, start_y).
 * ------------------------------------------------------------------------- */
int16_t ovl20_find_region_tile(int16_t *out_x, int16_t start_y, int16_t start_x, int16_t ocean, int16_t *out_y) {
  int16_t found = 0;
  int16_t region_result = -1;
  int16_t candidate_x;
  int16_t candidate_y;

  for (candidate_x = start_x; candidate_x <= start_x + 1 && !found; ++candidate_x) {
    for (candidate_y = start_y; candidate_y <= start_y + 1 && !found; ++candidate_y) {
      if (check_tile_is_ocean(candidate_x, candidate_y) != ocean) {
        continue;
      }
      region_result = (uint8_t)screen_read_c_nibble((uint8_t)candidate_x, (uint8_t)candidate_y);
      if (ocean != 0 && region_result != 1) {
        continue;
      }
      *out_x = candidate_x;
      *out_y = candidate_y;
      found = 1;
    }
  }
  return region_result;
}

/* -------------------------------------------------------------------------
 * 3. ovl20_build_region_links
 * Builds 15x18 coarse land and ocean reachability bitmasks and tallies
 * total & fertile tiles per region.
 * ------------------------------------------------------------------------- */
void ovl20_build_region_links(void) {
  int16_t pass;
  int16_t y;
  int16_t x;

  ovl20_building_links = 1;

  for (pass = 0; pass < 2; ++pass) {
    uint8_t *links = (pass != 0) ? ovl20_ocean_links : ovl20_land_links;
    int16_t ocean = (pass != 0) ? 1 : 0;
    int16_t grid_x = 0;
    int16_t row_offset = 0;

    crt_memset_and_labs(links, 0, 270);

    for (x = 1; x < 61; x += 4, ++grid_x, row_offset += 18) {
      int16_t grid_y = 0;
      for (y = 1; y < 73; y += 4, ++grid_y) {
        int16_t found_x = 0;
        int16_t found_y = 0;
        int16_t region_id = ovl20_find_region_tile(&found_x, y, x, ocean, &found_y);
        int16_t direction;

        if (region_id < 0) {
          continue;
        }
        for (direction = 0; direction < 4; ++direction) {
          int16_t target_x = x + ((int16_t)ovl20_adjacent_dx[direction] << 2);
          int16_t target_y = y + ((int16_t)ovl20_adjacent_dy[direction] << 2);
          int16_t other_x = 0;
          int16_t other_y = 0;
          int16_t dist;

          if (!check_bounds_2d(target_x, target_y)) {
            continue;
          }
          if (ovl20_find_region_tile(&other_x, target_y, target_x, ocean, &other_y) != region_id) {
            continue;
          }
          dist = ovl_19_thunk_227E__far_1A1F_027E(found_x, found_y, other_x, 9, ocean, other_y);
          if (dist > 0 && dist < 8) {
            int16_t nx = grid_x + ovl20_adjacent_dx[direction];
            int16_t ny = grid_y + ovl20_adjacent_dy[direction];
            links[row_offset + grid_y] |= (uint8_t)(1u << direction);
            if (nx >= 0 && ny >= 0 && nx < 15 && ny < 18) {
              links[nx * 18 + ny] |= (uint8_t)(1u << ((direction + 4) & 7));
            }
          }
        }
      }
      process_intro_screen_events();
    }
  }

  ovl20_building_links = 0;
  casm_memset_words(ovl20_region_good_tiles, 0, 16);
  casm_memset_words(ovl20_region_sizes, 0, 16);

  for (y = 0; y <= (int16_t)map_size_y; ++y) {
    for (x = (int16_t)map_size_x - 1; x >= 0; --x) {
      int16_t terrain;
      int16_t region_id;
      if (!check_bounds_2d(x, y)) {
        continue;
      }
      terrain = get_terrain_type_ex((uint8_t)x, (uint8_t)y);
      region_id = find_colony_at_tile((uint8_t)x, (uint8_t)y);
      if (region_id < 0) {
        continue;
      }
      if (terrain < 24) {
        int16_t base = terrain & 7;
        if (base >= 2 && base <= 5) {
          ++ovl20_region_good_tiles[region_id];
        }
      }
      ++ovl20_region_sizes[region_id];
    }
    process_intro_screen_events();
  }
}

/* -------------------------------------------------------------------------
 * 4. ovl20_write_region_cache
 * ------------------------------------------------------------------------- */
int16_t ovl20_write_region_cache(void) {
  int16_t failed = 1;
  struct CrtStream *stream = ovl20_open_cache(ovl20_cache_write_mode, ovl20_cache_write_filename);
  if (stream != 0) {
    if (crt_fwrite(ovl20_land_links, 270, 1, stream) != 0 &&
        crt_fwrite(ovl20_ocean_links, 270, 1, stream) != 0 &&
        crt_fwrite((uint8_t *)ovl20_region_good_tiles, 32, 1, stream) != 0) {
      failed = 0;
    }
    file_close_impl(stream);
  }
  return failed;
}

/* -------------------------------------------------------------------------
 * 5. ovl20_read_region_cache
 * ------------------------------------------------------------------------- */
int16_t ovl20_read_region_cache(void) {
  int16_t failed = 1;
  struct CrtStream *stream = ovl20_open_cache(ovl20_cache_read_mode, ovl20_cache_read_filename);
  if (stream != 0) {
    if (crt_fread(ovl20_land_links, 270, 1, stream) != 0 &&
        crt_fread(ovl20_ocean_links, 270, 1, stream) != 0 &&
        crt_fread((uint8_t *)ovl20_region_good_tiles, 32, 1, stream) != 0) {
      failed = 0;
    }
    file_close_impl(stream);
  }
  return failed;
}

/* -------------------------------------------------------------------------
 * 6. ovl20_score_settlement_tiles
 * Evaluates settlement suitability (0..15) for every map tile into layer D.
 * ------------------------------------------------------------------------- */
void ovl20_score_settlement_tiles(void) {
  int16_t y;
  int16_t x;

  for (y = 0; y < (int16_t)map_size_y; ++y) {
    for (x = 0; x < (int16_t)map_size_x; ++x) {
      int16_t total_score = 0;
      int16_t adjacent_ocean;
      int16_t final_score;
      int16_t terrain;
      int16_t clamped;

      if (check_bounds_2d(x, y) && !check_tile_is_ocean(x, y)) {
        int16_t work_slot;
        for (work_slot = 0; work_slot < 21; ++work_slot) {
          int16_t tile_x = x + ovl20_site_dx[work_slot];
          int16_t tile_y = y + ovl20_site_dy[work_slot];
          int16_t value;
          int16_t weight;
          int16_t res_type;
          uint8_t pixel;

          if (!check_bounds_2d(tile_x, tile_y)) {
            continue;
          }
          terrain = get_terrain_type_ex((uint8_t)tile_x, (uint8_t)tile_y);
          res_type = get_tile_resource_type((uint8_t)tile_x, (uint8_t)tile_y);
          if (res_type != -1) {
            value = (uint8_t)ovl20_resource_score[res_type];
          } else if (terrain == 25) {
            int16_t d;
            value = 2;
            for (d = 0; d < 8; ++d) {
              if (!check_tile_is_ocean(tile_x + ovl20_adjacent_dx[d], tile_y + ovl20_adjacent_dy[d])) {
                value += 2;
              }
            }
            value >>= 2;
          } else {
            value = (uint8_t)ovl20_terrain_score[terrain << 4];
          }

          pixel = (uint8_t)screen_read_a((uint8_t)tile_x, (uint8_t)tile_y);
          if ((pixel & 64) != 0) {
            ++value;
          }

          weight = 2;
          if (work_slot < 4) {
            weight = 5;
            if (terrain == 25) {
              value = (value + 1) >> 1;
            }
          }
          if (work_slot < 8) {
            weight += 2;
          }
          if (work_slot < 12) {
            ++weight;
          }
          if (work_slot < 20) {
            ++weight;
          }
          if (work_slot == 20) {
            weight = 4;
          }

          total_score += (int16_t)((int32_t)weight * value) >> 1;
        }
      }

      adjacent_ocean = find_best_adjacent_terrain(x, y);
      if (adjacent_ocean != 0) {
        uint8_t sea_region = screen_read_c_nibble((uint8_t)best_adjacent_x, (uint8_t)best_adjacent_y);
        if (sea_region != 1) {
          adjacent_ocean = 0;
        }
      }
      if (adjacent_ocean == 0) {
        total_score >>= 1;
      }

      final_score = total_score;
      if (get_terrain_type_ex((uint8_t)x, (uint8_t)y) == 27) {
        final_score = 0;
      }
      if (get_terrain_type_ex((uint8_t)x, (uint8_t)y) == 28) {
        final_score >>= 1;
      }
      clamped = clamp_value(final_score / 10, 0, 15);
      *ovl20_screen_ptr_d(x, y) = (uint8_t)clamped;
    }
    process_intro_screen_events();
  }
}

/* -------------------------------------------------------------------------
 * 7. ovl20_stamp_land_corner
 * ------------------------------------------------------------------------- */
void ovl20_stamp_land_corner(int16_t x, int16_t y) {
  if (x != 0 && y != 0 && x < (int16_t)map_size_x && y < (int16_t)map_size_y) {
    ovl20_write_pixel(x, y, 1,
        ovl20_shape_surface.height, ovl20_shape_surface.stride,
        ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    if (x < (int16_t)map_size_x - 1) {
      ovl20_write_pixel(x + 1, y, 1,
          ovl20_shape_surface.height, ovl20_shape_surface.stride,
          ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    }
    if (y < (int16_t)map_size_y - 1) {
      ovl20_write_pixel(x, y + 1, 1,
          ovl20_shape_surface.height, ovl20_shape_surface.stride,
          ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    }
  }
  process_intro_screen_events();
}

/* -------------------------------------------------------------------------
 * 8. ovl20_walk_land_64
 * ------------------------------------------------------------------------- */
void ovl20_walk_land_64(int16_t x, int16_t y) {
  int16_t remaining = random_in_range(1, 64) + 2;
  while (remaining-- > 0) {
    int16_t dir_idx;
    if (x <= ovl20_walk_left || x >= ovl20_walk_right ||
        y <= ovl20_walk_top || y >= ovl20_walk_bottom) {
      break;
    }
    ovl20_stamp_land_corner(x, y);
    dir_idx = (random_in_range(1, 4) << 1) - 1;
    x += x_offsets[dir_idx];
    y += y_offsets[dir_idx];
  }
  process_intro_screen_events();
}

/* -------------------------------------------------------------------------
 * 9. ovl20_walk_land_branches
 * ------------------------------------------------------------------------- */
void ovl20_walk_land_branches(int16_t x, int16_t y) {
  int16_t remaining = random_in_range(1, 48) + 2;
  while (remaining-- > 0) {
    int16_t dir_idx;
    if (x <= ovl20_walk_left || x >= ovl20_walk_right ||
        y <= ovl20_walk_top || y >= ovl20_walk_bottom) {
      break;
    }
    ovl20_stamp_land_corner(x, y);
    if (random_in_range(1, 4) == 1) {
      ovl20_stamp_land_corner(x + 1, y + 1);
    }
    if (random_in_range(1, 4) == 1) {
      ovl20_stamp_land_corner(x - 1, y + 1);
    }
    if (random_in_range(1, 4) == 1) {
      ovl20_stamp_land_corner(x + 1, y - 1);
    }
    if (random_in_range(1, 4) == 1) {
      ovl20_stamp_land_corner(x - 1, y - 1);
    }
    dir_idx = (random_in_range(1, 4) << 1) - 1;
    x += x_offsets[dir_idx];
    y += y_offsets[dir_idx];
  }
  process_intro_screen_events();
}

/* -------------------------------------------------------------------------
 * 10. ovl20_walk_land_16
 * ------------------------------------------------------------------------- */
void ovl20_walk_land_16(int16_t x, int16_t y) {
  int16_t remaining = random_in_range(1, 16) + 2;
  while (remaining-- > 0) {
    int16_t dir_idx;
    if (x <= ovl20_walk_left || x >= ovl20_walk_right ||
        y <= ovl20_walk_top || y >= ovl20_walk_bottom) {
      break;
    }
    ovl20_write_pixel(x, y, 1,
        ovl20_shape_surface.height, ovl20_shape_surface.stride,
        ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    dir_idx = (random_in_range(1, 4) - 1) << 1;
    x += x_offsets[dir_idx];
    y += y_offsets[dir_idx];
  }
  process_intro_screen_events();
}

/* -------------------------------------------------------------------------
 * 11. ovl20_add_land_patch
 * ------------------------------------------------------------------------- */
void ovl20_add_land_patch(int16_t isolated) {
  int16_t x;
  int16_t y;
  int32_t idx;

  ovl20_fill_surface(0,
      ovl20_shape_surface.height, ovl20_shape_surface.stride,
      ovl20_shape_surface.offset, ovl20_shape_surface.segment);

  do {
    x = random_in_range(1, (int16_t)map_size_x - 16) + 7;
    y = random_in_range(1, (int16_t)map_size_y - 8) + 3;
  } while (isolated != 0 &&
           ovl20_read_pixel(x, y,
               ovl20_land_surface.height, ovl20_land_surface.stride,
               ovl20_land_surface.offset, ovl20_land_surface.segment) != 0);

  if (isolated != 0) {
    int16_t repeat_count = random_in_range(1, 10);
    ovl20_walk_land_16(x, y);
    if (repeat_count >= 7) {
      ovl20_walk_land_16(x, y);
    }
    if (repeat_count >= 8) {
      ovl20_walk_land_16(x, y);
    }
  } else if (ovl20_land_shape >= 2) {
    ovl20_walk_land_branches(x, y);
  } else {
    ovl20_walk_land_64(x, y);
  }

  idx = 0;
  for (y = 0; y < (int16_t)map_size_y; ++y) {
    for (x = 0; x < (int16_t)map_size_x; ++x, ++idx) {
      if (ovl20_shape_plane[idx] != 0) {
        ++ovl20_land_plane[idx];
        ++ovl20_land_tally;
      }
    }
  }
  process_intro_screen_events();
}

/* -------------------------------------------------------------------------
 * 12. ovl20_place_ocean_diagonal_gap
 * ------------------------------------------------------------------------- */
int16_t ovl20_place_ocean_diagonal_gap(int16_t x, int16_t y) {
  if (!check_bounds_2d(x, y)) {
    return 0;
  }
  if (ovl20_read_pixel(x - 1, y - 1,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment) == 25) {
    return 0;
  }
  if (ovl20_read_pixel(x - 1, y + 1,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment) == 25) {
    return 0;
  }
  if (ovl20_read_pixel(x + 1, y - 1,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment) == 25) {
    return 0;
  }
  if (ovl20_read_pixel(x + 1, y + 1,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment) == 25) {
    return 0;
  }
  ovl20_write_pixel(x, y, 25,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  return 1;
}

/* -------------------------------------------------------------------------
 * 13. ovl20_generate_rivers
 * Carves rivers (minor bit 0x40, major bit 0x80) and moistens surrounding
 * source tiles.
 * ------------------------------------------------------------------------- */
void ovl20_generate_rivers(void) {
  int16_t river_count = 0;
  int16_t attempts = 0;

  do {
    int16_t x;
    int16_t y;
    int16_t source_x;
    int16_t source_y;
    int16_t branch_x = 0;
    int16_t branch_y = 0;
    int16_t tile;
    int16_t heading;
    int16_t turn_side;
    int16_t river_length = 0;
    int16_t connected = 0;

    crt_far_memcpy(ovl20_shape_plane, ovl20_terrain_plane, ovl20_plane_bytes);
    ++attempts;

    do {
      x = random_in_range(1, (int16_t)map_size_x - 2);
      y = random_in_range(1, (int16_t)map_size_y - 2);
      tile = ovl20_read_pixel(x, y,
          ovl20_shape_surface.height, ovl20_shape_surface.stride,
          ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    } while ((tile & 32) != 0 || check_tile_is_ocean(x, y) != 0);

    source_x = x;
    source_y = y;
    heading = random_in_range(0, 3) << 1;
    turn_side = random_in_range(0, 1);

    do {
      int16_t direction;
      int16_t roll;
      int16_t next_direction;

      tile |= 0x40;
      ovl20_write_pixel(x, y, (uint16_t)tile,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      ++river_length;
      connected = 0;

      for (direction = 0; direction < 4 && !connected; ++direction) {
        int16_t neighbor_x = x + ovl20_cardinal_dx[direction];
        int16_t neighbor_y = y + ovl20_cardinal_dy[direction];
        int16_t shape_tile;

        if (check_tile_is_ocean(neighbor_x, neighbor_y) != 0) {
          connected = 1;
        } else {
          shape_tile = ovl20_read_pixel(neighbor_x, neighbor_y,
              ovl20_shape_surface.height, ovl20_shape_surface.stride,
              ovl20_shape_surface.offset, ovl20_shape_surface.segment);
          if ((shape_tile & 64) != 0) {
            connected = 1;
          }
        }

        if (connected) {
          tile = ovl20_read_pixel(neighbor_x, neighbor_y,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          tile |= 0x40;
          ovl20_write_pixel(neighbor_x, neighbor_y, (uint16_t)tile,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          branch_x = x;
          branch_y = y;
        }
      }

      roll = random_in_range(0, 99);
      if (roll < 60) {
        next_direction = heading;
      } else {
        if (roll > 95) {
          turn_side = (turn_side == 0) ? 1 : 0;
        }
        if (turn_side != 0) {
          next_direction = (heading + 2) % 8;
        } else {
          next_direction = (heading + 6) % 8;
        }
        turn_side = (turn_side == 0) ? 1 : 0;
      }
      heading = next_direction;

      y += ovl20_adjacent_dy[heading];
      x += ovl20_adjacent_dx[heading];
      tile = ovl20_read_pixel(x, y,
          ovl20_shape_surface.height, ovl20_shape_surface.stride,
          ovl20_shape_surface.offset, ovl20_shape_surface.segment);
    } while (!connected && check_bounds_2d(x, y) && (tile & 64) == 0 && (tile & 32) == 0);

    if ((!connected && (tile & 64) == 0) || river_length < 3) {
      crt_far_memcpy(ovl20_terrain_plane, ovl20_shape_plane, ovl20_plane_bytes);
    } else {
      int16_t direction;
      ++river_count;

      /* Optionally widen mouth of river into a major river (bit 0x80). */
      if (connected && random_in_range(1, (ovl20_climate + 6) << 1) > 6) {
        int16_t branch_length = random_in_range(1, (ovl20_climate << 1) + 3);
        tile = ovl20_read_pixel(branch_x, branch_y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        while (branch_length > 0) {
          int16_t next_dir = -1;
          tile |= 0x80;
          ovl20_write_pixel(branch_x, branch_y, (uint16_t)tile,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          for (direction = 0; direction < 4 && next_dir < 0; ++direction) {
            int16_t nx = branch_x + ovl20_cardinal_dx[direction];
            int16_t ny = branch_y + ovl20_cardinal_dy[direction];
            tile = ovl20_read_pixel(nx, ny,
                ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
                ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
            if ((tile & 64) != 0 && (tile & 128) == 0) {
              next_dir = direction;
              branch_x = nx;
              branch_y = ny;
            }
          }
          --branch_length;
          if (next_dir < 0) {
            break;
          }
        }
      }

      /* Randomly add forest around the river source. */
      for (direction = 0; direction < 20; ++direction) {
        int16_t sx = source_x + ovl20_site_dx[direction];
        int16_t sy = source_y + ovl20_site_dy[direction];
        tile = ovl20_read_pixel(sx, sy,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        if ((uint8_t)(tile & 0x1F) < 16 && random_in_range(0, 1) != 0) {
          tile += 8;
          ovl20_write_pixel(sx, sy, (uint16_t)tile,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
      }
    }
    process_intro_screen_events();
  } while (attempts < 512 && ((ovl20_climate + ovl20_land_amount + 2) << 3) > river_count);
}

/* -------------------------------------------------------------------------
 * 14. ovl20_generate_world_map
 * Full procedural world-map generator (or post-processing pass when
 * existing_map != 0): landmasses, latitude biomes, rainfall sweep,
 * mountain/forest variation, rivers, arctic borders, high-seas lanes,
 * Pacific sea-lane bits, and European starting ship coordinates.
 * ------------------------------------------------------------------------- */
void ovl20_generate_world_map(int16_t existing_map) {
  int16_t x;
  int16_t y;
  int16_t iteration;
  int16_t polar_side = 0;
  int8_t ship_order_bytes[4];

  ovl20_world_seed = (uint16_t)random_in_range(1, 32767);
  ovl20_world_seed_aux = 0;

  if (existing_map == 0) {
    int16_t nonempty_regions = 0;
    int16_t remaining_patches;

    ovl20_land_tally = 0;
    ovl20_fill_surface(25,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    ovl20_fill_surface(0,
        ovl20_land_surface.height, ovl20_land_surface.stride,
        ovl20_land_surface.offset, ovl20_land_surface.segment);

    ovl20_walk_left = 3;
    ovl20_walk_right = (int8_t)(map_size_x - 6);
    ovl20_walk_top = 0;
    ovl20_walk_bottom = (int8_t)map_size_y;
    polar_side = random_in_range(0, 1);
    if (polar_side != 0) {
      ovl20_walk_top = 5;
    } else {
      ovl20_walk_bottom = (int8_t)(map_size_y - 6);
    }

    do {
      ovl20_add_land_patch(0);
    } while ((ovl20_land_shape + ovl20_land_amount + 1) * 320 > ovl20_land_tally);

    ovl20_label_map_regions();

    for (iteration = 0; iteration < 16; ++iteration) {
      if (ovl20_region_sizes[iteration] != 0) {
        ++nonempty_regions;
      }
    }
    remaining_patches = 15 - nonempty_regions;
    if (remaining_patches > 0) {
      if (ovl20_land_shape > 0) {
        remaining_patches = remaining_patches - random_in_range(0, remaining_patches);
      }
      for (iteration = 0; iteration < remaining_patches; ++iteration) {
        ovl20_add_land_patch(1);
      }
    }

    /* Eliminate diagonal checkerboard ocean/land pinches (patterns 6 and 9). */
    for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
      for (x = 1; x < (int16_t)map_size_x - 1; ++x) {
        uint8_t pattern = 0;
        if (ovl20_read_pixel(x, y,
                ovl20_land_surface.height, ovl20_land_surface.stride,
                ovl20_land_surface.offset, ovl20_land_surface.segment) != 0) {
          pattern |= 1;
        }
        if (ovl20_read_pixel(x + 1, y,
                ovl20_land_surface.height, ovl20_land_surface.stride,
                ovl20_land_surface.offset, ovl20_land_surface.segment) != 0) {
          pattern |= 2;
        }
        if (ovl20_read_pixel(x, y + 1,
                ovl20_land_surface.height, ovl20_land_surface.stride,
                ovl20_land_surface.offset, ovl20_land_surface.segment) != 0) {
          pattern |= 4;
        }
        if (ovl20_read_pixel(x + 1, y + 1,
                ovl20_land_surface.height, ovl20_land_surface.stride,
                ovl20_land_surface.offset, ovl20_land_surface.segment) != 0) {
          pattern |= 8;
        }
        if (pattern == 6 || pattern == 9) {
          ovl20_write_pixel(x + 1, y, 1,
              ovl20_land_surface.height, ovl20_land_surface.stride,
              ovl20_land_surface.offset, ovl20_land_surface.segment);
          ovl20_write_pixel(x, y + 1, 1,
              ovl20_land_surface.height, ovl20_land_surface.stride,
              ovl20_land_surface.offset, ovl20_land_surface.segment);
          ovl20_write_pixel(x + 1, y + 1, 1,
              ovl20_land_surface.height, ovl20_land_surface.stride,
              ovl20_land_surface.offset, ovl20_land_surface.segment);
          if (x != 0) {
            --x;
          }
          if (y != 0) {
            --y;
          }
        }
      }
    }
    process_intro_screen_events();

    /* Pass 1: Latitude-based base terrain assignment. */
    for (y = 0; y < (int16_t)map_size_y; ++y) {
      for (x = 0; x < (int16_t)map_size_x; ++x) {
        int16_t land_height = ovl20_read_pixel(x, y,
            ovl20_land_surface.height, ovl20_land_surface.stride,
            ovl20_land_surface.offset, ovl20_land_surface.segment);
        int16_t jitter_check = ((int16_t)map_size_y >> 1) - random_in_range(1, 16) - y + 8;
        int16_t jitter2 = random_in_range(1, 16);
        int16_t lat_dist = ((int16_t)map_size_y >> 1) - jitter2 - y + 8;
        int16_t terrain_byte;

        if (jitter_check <= 0) {
          lat_dist = -lat_dist;
        }
        lat_dist += (1 - ovl20_temperature) << 1;
        if (lat_dist < 0) {
          lat_dist = 0;
        }
        lat_dist >>= 2;

        switch (lat_dist) {
          case 0: terrain_byte = 5; break;
          case 1: terrain_byte = 4; break;
          case 2: terrain_byte = 1; break;
          case 3: terrain_byte = 3; break;
          case 4:
          case 5: terrain_byte = 2; break;
          default: terrain_byte = 0; break;
        }

        if (land_height == 0) {
          terrain_byte = 25;
        }
        if (land_height >= 2) {
          terrain_byte |= 0x20;
        }
        if (land_height >= 3) {
          terrain_byte |= 0x80;
        }
        ovl20_write_pixel(x, y, (uint16_t)terrain_byte,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
      process_intro_screen_events();
    }

    /* Pass 2: Eastward and westward moisture / rain-shadow sweeps. */
    for (y = 0; y < (int16_t)map_size_y; ++y) {
      int16_t lat_dist = ((int16_t)map_size_y >> 1) - y;
      int16_t lat_band;
      int16_t climate_budget;

      if (lat_dist <= 0) {
        lat_dist = -lat_dist;
      }
      lat_band = ((int16_t)map_size_y >> 2) - lat_dist;
      if (lat_band <= 0) {
        lat_band = -lat_band;
      }
      climate_budget = random_in_range(0, lat_band + (ovl20_climate << 2));

      /* West-to-east sweep */
      for (x = 0; x < (int16_t)map_size_x; ++x) {
        int16_t tile = ovl20_read_pixel(x, y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        int16_t terrain = tile & 0x1F;

        if (tile == 25) {
          int16_t cap = ((int16_t)map_size_y >> 2) - lat_dist;
          if (cap <= 0) {
            cap = -cap;
          }
          cap += ovl20_climate << 2;
          if (cap > climate_budget) {
            ++climate_budget;
          }
        } else {
          if ((tile & 0x80) != 0) {
            climate_budget -= 3;
          } else if ((tile & 0x20) != 0) {
            tile &= 0x5F;
          } else if (climate_budget < 0) {
            switch (terrain) {
              case 0:
                ovl20_write_pixel(x, y, 2,
                    ovl20_land_surface.height, ovl20_land_surface.stride,
                    ovl20_land_surface.offset, ovl20_land_surface.segment);
                break;
              case 2:
                terrain = 0;
                break;
              case 3: {
                int16_t mag = (climate_budget > 0) ? climate_budget : -climate_budget;
                if (random_in_range(0, mag) != 0) {
                  terrain = 1;
                } else {
                  terrain = 2;
                  --climate_budget;
                }
                break;
              }
              case 4:
                terrain = 3;
                break;
              default:
                break;
            }
          } else if (climate_budget > 0) {
            switch (terrain) {
              case 0:
                terrain = 2;
                break;
              case 2:
                terrain = 3;
                break;
              case 3:
                terrain = 4;
                break;
              case 4:
                climate_budget -= 2;
                if (random_in_range(0, 3) == 0) {
                  terrain = 6;
                }
                break;
              case 5:
                climate_budget -= 2;
                if (random_in_range(0, 3) == 0) {
                  terrain = 7;
                }
                break;
              default:
                break;
            }
          }

          if (climate_budget > 0) {
            climate_budget -= random_in_range(1, 7 - (ovl20_climate << 1));
          } else if (climate_budget < 0) {
            ++climate_budget;
          }
        }

        tile = (tile & 0xE0) | terrain;
        ovl20_write_pixel(x, y, (uint16_t)tile,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }

      /* East-to-west sweep */
      climate_budget = 0;
      for (x = (int16_t)map_size_x - 1; x >= 0; --x) {
        int16_t tile = ovl20_read_pixel(x, y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        int16_t terrain = tile & 0x1F;

        if (terrain == 25) {
          if ((lat_dist >> 1) + ovl20_climate > climate_budget) {
            ++climate_budget;
          }
        } else {
          if ((tile & 0x80) != 0) {
            climate_budget -= 3;
          } else if ((tile & 0x20) != 0) {
            tile &= 0x5F;
          } else if (climate_budget > 0) {
            switch (terrain) {
              case 0:
                terrain = 2;
                break;
              case 1:
              case 2:
                terrain = 3;
                break;
              case 3:
                terrain = 4;
                break;
              case 4:
                climate_budget -= 2;
                if (random_in_range(0, 1) == 0) {
                  terrain = 6;
                }
                break;
              case 5:
                climate_budget -= 2;
                terrain = 7;
                break;
              default:
                break;
            }
          }

          if (climate_budget > 0) {
            climate_budget -= random_in_range(1, 7 - (ovl20_climate << 1));
          } else if (climate_budget < 0) {
            ++climate_budget;
          }
        }

        tile = (tile & 0xE0) | terrain;
        ovl20_write_pixel(x, y, (uint16_t)tile,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
      process_intro_screen_events();
    }

    /* Pass 3: Terrain variation / hills / mountains / coastal gaps. */
    x = 0;
    y = 0;
    for (iteration = 0; iteration < (ovl20_variation + 1) * 800; ++iteration) {
      int16_t tile;
      int16_t terrain;
      int16_t forest_chance = 0;
      int16_t hill_chance = 0;

      if ((iteration & 1) == 0) {
        x = random_in_range(1, (int16_t)map_size_x - 2);
        y = random_in_range(1, (int16_t)map_size_y - 2);
      } else {
        int16_t dir = random_in_range(0, 8);
        x += ovl20_adjacent_dx[dir];
        y += ovl20_adjacent_dy[dir];
      }

      tile = ovl20_read_pixel(x, y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      terrain = tile & 0x1F;

      if ((tile & 0x80) != 0) {
        if (ovl20_place_ocean_diagonal_gap(x, y) != 0) {
          tile &= 0x5F;
        }
      } else if ((tile & 0x20) != 0) {
        tile |= 0x80;
        ovl20_write_pixel(x, y, 1,
            ovl20_land_surface.height, ovl20_land_surface.stride,
            ovl20_land_surface.offset, ovl20_land_surface.segment);
      } else {
        switch (terrain) {
          case 0:
            forest_chance = 1;
            hill_chance = 0;
            if (random_in_range(0, 1) == 0) {
              terrain = 2;
            }
            break;
          case 1:
            forest_chance = 1;
            hill_chance = 1;
            if (random_in_range(0, 1) == 0) {
              terrain = 3;
            }
            break;
          case 2:
          case 3:
            if (terrain == 3 && random_in_range(0, 2) == 0) {
              terrain = 2;
            }
            hill_chance = 2;
            forest_chance = 2;
            if (random_in_range(0, 1) == 0) {
              ovl20_write_pixel(x, y, 2,
                  ovl20_land_surface.height, ovl20_land_surface.stride,
                  ovl20_land_surface.offset, ovl20_land_surface.segment);
            }
            break;
          case 4:
            forest_chance = 3;
            hill_chance = 1;
            if (random_in_range(0, 1) == 0) {
              terrain = 6;
            }
            if (random_in_range(0, 1) == 0) {
              ovl20_write_pixel(x, y, 1,
                  ovl20_land_surface.height, ovl20_land_surface.stride,
                  ovl20_land_surface.offset, ovl20_land_surface.segment);
            }
            break;
          case 5:
            forest_chance = 3;
            hill_chance = 2;
            if (random_in_range(0, 1) == 0) {
              terrain = 7;
            }
            if (random_in_range(0, 1) == 0) {
              ovl20_write_pixel(x, y, 1,
                  ovl20_land_surface.height, ovl20_land_surface.stride,
                  ovl20_land_surface.offset, ovl20_land_surface.segment);
            }
            break;
          case 6:
            forest_chance = 5;
            hill_chance = 3;
            if (random_in_range(0, 1) == 0) {
              terrain = 4;
            }
            if (random_in_range(0, 1) == 0) {
              ovl20_write_pixel(x, y, 2,
                  ovl20_land_surface.height, ovl20_land_surface.stride,
                  ovl20_land_surface.offset, ovl20_land_surface.segment);
            }
            break;
          case 7:
            forest_chance = 5;
            hill_chance = 3;
            if (random_in_range(0, 1) != 0) {
              terrain = 5;
            }
            if (random_in_range(0, 1) != 0) {
              ovl20_write_pixel(x, y, 2,
                  ovl20_land_surface.height, ovl20_land_surface.stride,
                  ovl20_land_surface.offset, ovl20_land_surface.segment);
            }
            break;
          default:
            break;
        }
      }

      if (forest_chance != 0 && random_in_range(0, forest_chance) == 0) {
        tile |= 0x20;
        if (hill_chance != 0 && random_in_range(0, hill_chance) == 0) {
          tile |= 0x80;
        }
      }

      tile = (tile & 0xE0) | terrain;
      ovl20_write_pixel(x, y, (uint16_t)tile,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }
    process_intro_screen_events();

    /* Pass 4: Forest density pass (+8 light / +16 dense). */
    for (y = 0; y < (int16_t)map_size_y; ++y) {
      process_intro_screen_events();
      for (x = 0; x < (int16_t)map_size_x; ++x) {
        int16_t tile = ovl20_read_pixel(x, y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        uint8_t land_val;
        if (tile == 25) {
          continue;
        }
        land_val = ovl20_read_pixel(x, y,
            ovl20_land_surface.height, ovl20_land_surface.stride,
            ovl20_land_surface.offset, ovl20_land_surface.segment);
        if (land_val == 1) {
          if (random_in_range(0, 8) == 0) {
            tile += 8;
          } else {
            tile += 16;
          }
        } else if (find_best_adjacent_terrain(x, y) != 0) {
          if (random_in_range(0, 1) == 0) {
            tile += 8;
          } else if (random_in_range(0, 4) != 0) {
            tile += 16;
          }
        }
        ovl20_write_pixel(x, y, (uint16_t)tile,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
    }

    /* Pass 5: Rivers, polar ocean band, arctic cap scatter, sea lanes. */
    ovl20_generate_rivers();

    if (polar_side != 0) {
      ovl20_fill_rect(0, 0, (int16_t)map_size_x, 25, 4,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    } else {
      ovl20_fill_rect(0, (int16_t)map_size_y - 4, (int16_t)map_size_x, 25, 4,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }

    ovl20_draw_rect_outline(2, 0, (int16_t)map_size_x - 3, 25, (int16_t)map_size_y - 1,
        ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
        ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);

    for (iteration = 0; iteration < 40; ++iteration) {
      ovl20_write_pixel(random_in_range(1, (int16_t)map_size_x) - 1, 1, 24,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      ovl20_write_pixel(random_in_range(1, (int16_t)map_size_x) - 1, (int16_t)map_size_y - 2, 24,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
    }

    /* Mark eastern high seas (terrain 26) up to first landfall. */
    for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
      int16_t flag = 1;
      for (x = (int16_t)map_size_x - 1; flag && x >= ((int16_t)map_size_x >> 1); --x) {
        if (!check_tile_is_ocean(x, y)) {
          flag = 0;
        } else {
          int16_t tile = ovl20_read_pixel(x, y,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          ovl20_write_pixel(x, y, (uint16_t)((tile & 0xE0) + 26),
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
      }
      process_intro_screen_events();
    }

    /* Pull coastal buffer (terrain 25) 3 tiles out from easternmost land. */
    for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
      int16_t land_x = -1;
      for (x = (int16_t)map_size_x - 1; land_x < 0 && x >= 1; --x) {
        if (!check_tile_is_ocean(x, y)) {
          land_x = x;
        }
      }
      if (land_x >= 0) {
        int16_t ny;
        x = land_x + 3;
        if (x > (int16_t)map_size_x - 2) {
          x = (int16_t)map_size_x - 2;
        }
        for (ny = y - 3; ny <= y + 3; ++ny) {
          if (!check_bounds_2d(x, ny)) {
            continue;
          }
          while (!check_tile_is_ocean(x, ny) && x < (int16_t)map_size_x - 2) {
            ++x;
          }
          if (check_tile_is_ocean(x, ny)) {
            int16_t tile = ovl20_read_pixel(x, ny,
                ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
                ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
            ovl20_write_pixel(x, ny, (uint16_t)((tile & 0xE0) | 25),
                ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
                ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          }
        }
      }
      process_intro_screen_events();
    }

    /* Convert any inland sea-lane tiles west of the coastal buffer back to ocean (25). */
    for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
      int16_t in_high_seas = 1;
      for (x = (int16_t)map_size_x - 1; x >= 1; --x) {
        if (in_high_seas) {
          uint8_t t = ovl20_read_pixel(x, y,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          if ((t & 0x1F) != 26) {
            in_high_seas = 0;
          }
        } else if (check_tile_is_ocean(x, y)) {
          int16_t tile = ovl20_read_pixel(x, y,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
          ovl20_write_pixel(x, y, (uint16_t)((tile & 0xE0) | 25),
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
      }
      process_intro_screen_events();
    }

    /* Polar tundra/arctic fringing along top & bottom 3 rows. */
    for (iteration = 0; iteration < 2; ++iteration) {
      for (x = 0; x < (int16_t)map_size_x; ++x) {
        int16_t row1 = (iteration != 0) ? 1 : (int16_t)map_size_y - 2;
        int16_t row2 = (iteration != 0) ? 2 : (int16_t)map_size_y - 3;
        int16_t row3 = (iteration != 0) ? 3 : (int16_t)map_size_y - 4;

        if (!check_tile_is_ocean(x, row1)) {
          ovl20_write_pixel(x, row1, 24,
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
        if (!check_tile_is_ocean(x, row2)) {
          int16_t t = get_terrain_type_ex((uint8_t)x, (uint8_t)row2);
          int16_t polar_base = (random_in_range(0, 1) >= 1) ? 24 : 0;
          ovl20_write_pixel(x, row2, (uint16_t)((t & 0xE0) | polar_base),
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
        if (random_in_range(0, 1) != 0 && !check_tile_is_ocean(x, row3)) {
          int16_t t = get_terrain_type_ex((uint8_t)x, (uint8_t)row3);
          ovl20_write_pixel(x, row3, (uint16_t)(t & 0xE0),
              ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
              ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        }
      }
    }
    process_intro_screen_events();
  }

  /* Post-processing (both fresh and custom maps): map border, scrub hills/forests. */
  ovl20_draw_rect_outline(0, 0, (int16_t)map_size_x - 1, 26, (int16_t)map_size_y - 1,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  ovl20_draw_rect_outline(1, 0, (int16_t)map_size_x - 2, 26, (int16_t)map_size_y - 1,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  ovl20_fill_rect(0, 0, (int16_t)map_size_x, 24, 1,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
  ovl20_fill_rect(0, (int16_t)map_size_y - 1, (int16_t)map_size_x, 24, 1,
      ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
      ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);

  for (x = 0; x < (int16_t)map_size_x; ++x) {
    for (y = 0; y < (int16_t)map_size_y; ++y) {
      int16_t raw_tile = ovl20_read_pixel(x, y,
          ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
          ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      int16_t tile = raw_tile & 0x1F;
      if (tile >= 24) {
        continue;
      }
      if ((raw_tile & 0x20) != 0) {
        ovl20_write_pixel(x, y, (uint16_t)((raw_tile & 0xE0) | (tile & 7)),
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      } else if (tile >= 16 && tile < 24) {
        int16_t cur = ovl20_read_pixel(x, y,
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
        ovl20_write_pixel(x, y, (uint16_t)(cur - 8),
            ovl20_terrain_surface.height, ovl20_terrain_surface.stride,
            ovl20_terrain_surface.offset, ovl20_terrain_surface.segment);
      }
    }
    process_intro_screen_events();
  }

  ovl20_label_map_regions();

  ovl20_fill_surface(0,
      ovl20_land_surface.height, ovl20_land_surface.stride,
      ovl20_land_surface.offset, ovl20_land_surface.segment);
  ovl20_fill_surface(0,
      ovl20_shape_surface.height, ovl20_shape_surface.stride,
      ovl20_shape_surface.offset, ovl20_shape_surface.segment);

  /* Mark Pacific ocean tiles (bit 0x20 in map layer). */
  for (y = 1; y < (int16_t)map_size_y - 1; ++y) {
    int16_t limit = (existing_map != 0) ? ((int16_t)map_size_x - 16) : ((int16_t)map_size_x >> 1);
    for (x = 1; x < limit && check_tile_is_ocean(x, y); ++x) {
      set_map_layer_bit(x, y, 32, 1);
    }
    process_intro_screen_events();
  }

  /* Mark deep-ocean fish-suppress bit (0x04) where no land exists in 20-tile neighborhood. */
  for (y = 0; y < (int16_t)map_size_y; ++y) {
    for (x = 0; x < (int16_t)map_size_x; ++x) {
      int16_t found_land = 0;
      int16_t slot;
      if (!check_tile_is_ocean(x, y)) {
        continue;
      }
      if (get_tile_resource_type((uint8_t)x, (uint8_t)y) == -1) {
        continue;
      }
      for (slot = 0; slot < 20 && !found_land; ++slot) {
        int16_t nx = x + ovl20_site_dx[slot];
        int16_t ny = y + ovl20_site_dy[slot];
        if (check_bounds_2d(nx, ny) && !check_tile_is_ocean(nx, ny)) {
          found_land = 1;
        }
      }
      if (!found_land) {
        set_map_layer_bit(x, y, 4, 1);
      }
    }
    process_intro_screen_events();
  }

  /* Custom non-America map special mountain/feature anchors. */
  if (existing_map != 0 && ovl20_america_flag == 0) {
    *ovl20_screen_ptr_a(21, 1) |= 0xA0;
    *ovl20_screen_ptr_a(43, 68) |= 0xA0;
  }

  /* Assign randomized north-to-south starting latitudes to the 4 European powers. */
  crt_memset_and_labs((uint8_t *)ship_order_bytes, -1, 4);
  for (iteration = 0; iteration < 4; ++iteration) {
    int16_t nation = (iteration + display_lookup_primary_index) % 4;
    int16_t slot;
    for (;;) {
      if (iteration == 0 && existing_map == 0) {
        slot = random_in_range(1, 2);
      } else {
        slot = random_in_range(0, 3);
      }
      if (ship_order_bytes[slot] < 0) {
        ship_order_bytes[slot] = (int8_t)nation;
        break;
      }
    }
    process_intro_screen_events();
  }

  for (iteration = 0; iteration < 4; ++iteration) {
    int16_t nation = ship_order_bytes[iteration];
    y = ((int16_t)map_size_y / 5) * (iteration + 1);
    x = (int16_t)map_size_x - 2;
    while (x > 2 && get_terrain_type_ex((uint8_t)x, (uint8_t)y) == 26) {
      --x;
    }
    ++x;
    ovl20_nation_starts[nation].start_x = (uint8_t)x;
    ovl20_nation_starts[nation].start_y = (uint8_t)y;
  }
}

/* -------------------------------------------------------------------------
 * 15. ovl20_initialize_native_settlements
 * Initializes the 8 native tribe profiles, places capitals & villages
 * (either from TRIBE.TXT / AMER2.MP or procedurally), spawns initial
 * braves, and computes nearby-mountain terrain values.
 * ------------------------------------------------------------------------- */
void ovl20_initialize_native_settlements(void) {
  uint8_t filename_buf[82];
  uint8_t tribe_upper_buf[82];
  int16_t profile_index;
  int16_t index;
  int16_t placed_count = 0;
  int16_t target_count = 270;
  int16_t load_from_file = 0;
  int16_t file_sites = 0;

  ovl20_initialize_seed(ovl20_native_seed);
  ovl_24_thunk_1928__far_191F_0928(ovl20_names_key, ovl20_tribes_key);
  crt_memset_and_labs(ovl20_coarse_occupied, 0, 270);

  for (profile_index = 0; profile_index < 8; ++profile_index) {
    ovl20_profile_has_site[profile_index] = 0;
  }

  for (profile_index = 0; profile_index < 8; ++profile_index) {
    struct Ovl20TribeProfile *profile;
    colony_set_current((uint8_t)profile_index);
    ovl_24_thunk_191C__far_191F_091C();
    ovl_24_thunk_288A__far_1A1F_088A();
    ovl_24_thunk_288A__far_1A1F_088A();
    ovl_24_thunk_288A__far_1A1F_088A();
    profile = ovl20_current_profile;
    profile->growth_weight = (uint8_t)ovl_24_thunk_288A__far_1A1F_088A();
    profile->home_y = 1;
    profile->home_x = 1;
    profile->initial_state[0] = 0;
    profile->initial_state[1] = 0;
    profile->initial_state[2] = 0;
    profile->initial_state[3] = 0;
    profile->initial_state[4] = 0;
    profile->counter_a = 0;
    profile->nearby_terrain_value = 0;

    for (index = 0; index < 4; ++index) {
      int16_t relation_base = 0;
      if (ovl20_player_ai[index].is_ai == 0) {
        relation_base = (int16_t)((uint16_t)difficulty << 1);
      }
      profile->initial_relation[index] = (uint16_t)(random_in_range(0, 14) + relation_base);
      profile->relation_flags[index] = 0;
    }
    for (index = 0; index < 12; ++index) {
      profile->status_bytes[index] = 0;
    }
    for (index = 0; index < 16; ++index) {
      profile->stock_values[index] = 0;
    }
  }

  process_intro_screen_events();

  if (ovl20_custom_map_flag != 0) {
    load_from_file = 1;
    crt_strcpy(filename_buf, ovl20_default_tribe_file);
    if (ovl20_america_flag != 0) {
      crt_strcpy(filename_buf, ovl20_america_map);
      crt_strcat(filename_buf, ovl20_tribe_filename_suffix);
    }
    if (!ovl20_check_file_exists(filename_buf)) {
      load_from_file = 0;
    }
  }

  /* Place tribe capitals (from script file or random procedural search). */
  for (profile_index = 0; profile_index < 8; ++profile_index) {
    process_intro_screen_events();
    if (load_from_file != 0) {
      uint8_t *tribe_str = find_nth_string_in_buf(ovl20_tribe_names[profile_index].string_index);
      crt_far_strcpy(tribe_upper_buf, tribe_str);
      crt_far_strupr(tribe_upper_buf);
      if (ovl_24_thunk_1928__far_191F_0928(filename_buf, tribe_upper_buf) == 0) {
        int16_t first_file_site = 1;
        int16_t more_file_sites = 1;
        while (more_file_sites) {
          int16_t x;
          int16_t y;
          ovl_24_thunk_191C__far_191F_091C();
          x = (int16_t)ovl_24_thunk_288A__far_1A1F_088A();
          y = (int16_t)ovl_24_thunk_288A__far_1A1F_088A();
          if (x <= 0) {
            more_file_sites = 0;
            continue;
          }
          {
            int16_t attempts = 0;
            int16_t accepted = 0;
            int16_t cand_x = x;
            int16_t cand_y = y;
            while (!accepted && attempts < 100) {
              int16_t terrain;
              int16_t min_score;
              ++attempts;
              cand_x = x + random_in_range(-1, 1) + random_in_range(-1, 1);
              cand_y = y + random_in_range(-1, 1) + random_in_range(-1, 1);
              if (!check_bounds_2d(cand_x, cand_y)) {
                continue;
              }
              if ((screen_read_b((uint8_t)cand_x, (uint8_t)cand_y) & 3) != 0) {
                continue;
              }
              terrain = get_terrain_type_ex((uint8_t)cand_x, (uint8_t)cand_y);
              if (terrain >= 24) {
                continue;
              }
              terrain &= 7;
              if (terrain < 2 && terrain != 0) {
                continue;
              }
              if (terrain > 6) {
                continue;
              }
              update_trade_tile_display((uint8_t)cand_x, (uint8_t)cand_y, (uint8_t)-1, (uint8_t)-1);
              if (attempts < 33) {
                min_score = 3;
              } else if (attempts < 66) {
                min_score = 2;
              } else {
                min_score = 1;
              }
              if (ovl20_site_score > min_score) {
                accepted = 1;
              }
            }
            if (accepted) {
              int16_t created_index = ovl_12_thunk_2440__far_1A1F_0440(profile_index + 4, cand_x, cand_y);
              if (first_file_site) {
                ovl20_settlements[created_index].flags |= 0x04;
                first_file_site = 0;
              }
              ++file_sites;
            }
          }
        }
      }
    } else {
      int16_t attempts = 0;
      int16_t accepted = 0;
      int16_t x = 0;
      int16_t y = 0;

      while (!accepted && attempts < 12000) {
        int16_t site_score;
        ++attempts;
        x = random_in_range(8, (int16_t)map_size_x - 8);
        y = random_in_range(12, (int16_t)map_size_y - 12);
        if (check_tile_is_ocean(x, y)) {
          continue;
        }
        if (((uint8_t)screen_read_a((uint8_t)x, (uint8_t)y) & 32) != 0) {
          continue;
        }
        update_trade_tile_display((uint8_t)x, (uint8_t)y, (uint8_t)-1, (uint8_t)-1);
        site_score = ovl20_site_score;
        if (site_score == 0) {
          continue;
        }
        if (90 - (attempts >> 2) > site_score) {
          continue;
        }
        if (site_score < 8 && (8 - site_score) * 1000 > attempts) {
          continue;
        }
        if (profile_index < 2 && (x << 3) > attempts) {
          continue;
        }
        if (ovl20_coarse_occupied[(x / 5) * 18 + (y / 5)] != 0 && attempts < 10000) {
          continue;
        }
        accepted = 1;
      }

      if (accepted) {
        int16_t created_index;
        ovl20_profiles[profile_index].home_x = (uint8_t)x;
        ovl20_profiles[profile_index].home_y = (uint8_t)y;
        created_index = ovl_12_thunk_2440__far_1A1F_0440(profile_index + 4, x, y);
        set_colony_by_route((uint8_t)created_index);
        ovl20_current_settlement->flags |= 0x04;
        ++ovl20_profile_has_site[profile_index];
        ovl20_coarse_occupied[(x / 5) * 18 + (y / 5)] = 1;
        ++placed_count;
      }
    }
  }

  /* Procedural expansion: place remaining satellite native settlements. */
  if (load_from_file == 0) {
    int16_t attempts = 0;
    while (placed_count < target_count && attempts < (target_count << 3) && (int16_t)tribe_count < 84) {
      int16_t gx;
      int16_t gy;
      int16_t accepted = 0;

      do {
        profile_index = random_in_range(0, 7);
      } while (ovl20_profile_has_site[profile_index] == 0);

      gx = ovl20_profiles[profile_index].home_x / 5;
      gy = ovl20_profiles[profile_index].home_y / 5;
      ++attempts;

      while (!accepted) {
        int16_t dir = random_in_range(0, 7);
        gx += ovl20_adjacent_dx[dir];
        gy += ovl20_adjacent_dy[dir];
        if (gx < 0 || gx >= 15 || gy < 0 || gy >= 18) {
          break;
        }
        if (ovl20_coarse_occupied[gx * 18 + gy] == 0) {
          accepted = 1;
        }
      }

      if (!accepted) {
        continue;
      }

      {
        int16_t base_x = gx * 5;
        int16_t base_y = gy * 5;
        int16_t cand_x;
        int16_t cand_y;
        int16_t candidate_count = 0;

        for (cand_y = base_y + 1; cand_y < base_y + 4; ++cand_y) {
          for (cand_x = base_x + 1; cand_x < base_x + 4; ++cand_x) {
            int16_t terrain;
            int16_t neighbor_occupied = 0;
            int16_t neighbor_idx;

            if (!check_bounds_2d(cand_x, cand_y)) {
              continue;
            }
            if ((screen_read_b((uint8_t)cand_x, (uint8_t)cand_y) & 3) != 0) {
              continue;
            }
            terrain = get_terrain_type_ex((uint8_t)cand_x, (uint8_t)cand_y);
            if (terrain >= 24) {
              continue;
            }
            terrain &= 7;
            if ((terrain < 2 && terrain != 0) || terrain > 6) {
              continue;
            }

            for (neighbor_idx = 0; neighbor_idx < 9 && !neighbor_occupied; ++neighbor_idx) {
              int16_t nx = cand_x + ovl20_adjacent_dx[neighbor_idx];
              int16_t ny = cand_y + ovl20_adjacent_dy[neighbor_idx];
              if ((screen_read_b((uint8_t)nx, (uint8_t)ny) & 3) != 0) {
                neighbor_occupied = 1;
              }
            }
            if (!neighbor_occupied) {
              ovl20_candidate_x[candidate_count] = (uint8_t)cand_x;
              ovl20_candidate_y[candidate_count] = (uint8_t)cand_y;
              ++candidate_count;
            }
          }
        }

        if (candidate_count > 0) {
          int16_t pick = random_in_range(0, candidate_count - 1);
          int16_t sx = ovl20_candidate_x[pick];
          int16_t sy = ovl20_candidate_y[pick];
          update_trade_tile_display((uint8_t)sx, (uint8_t)sy, (uint8_t)-1, (uint8_t)-1);
          ovl_12_thunk_2440__far_1A1F_0440(ovl20_created_tribe_nation, sx, sy);
        }

        ovl20_coarse_occupied[(base_x / 5) * 18 + (base_y / 5)] = 1;
        ++placed_count;
        process_intro_screen_events();
      }
    }
  }

  /* Spawn an initial brave unit near each native settlement. */
  for (index = 0; index < (int16_t)tribe_count; ++index) {
    uint8_t region = screen_read_c_nibble(ovl20_settlements[index].x, ovl20_settlements[index].y);
    int16_t attempts = 0;
    int16_t accepted = 0;
    int16_t x = 0;
    int16_t y = 0;

    while (!accepted && attempts < 100) {
      x = ovl20_settlements[index].x + random_in_range(-2, 2);
      y = ovl20_settlements[index].y + random_in_range(-2, 2);
      accepted = check_bounds_2d(x, y);
      if (accepted) {
        if (screen_read_c_nibble((uint8_t)x, (uint8_t)y) != region) {
          accepted = 0;
        }
        if (check_tile_is_ocean(x, y)) {
          accepted = 0;
        }
        if ((screen_read_b((uint8_t)x, (uint8_t)y) & 3) != 0) {
          accepted = 0;
        }
      }
      ++attempts;
    }

    if (accepted) {
      int16_t created_unit = create_unit(19, ovl20_settlements[index].nation, (uint8_t)x, (uint8_t)y);
      if (created_unit >= 0) {
        ovl20_unit_records[created_unit].home_settlement = (uint8_t)index;
      }
    }
    process_intro_screen_events();
  }

  /* Accumulate nearby mountain terrain value (terrain 27) for each settlement's tribe. */
  for (index = 0; index < (int16_t)tribe_count; ++index) {
    int16_t sy;
    int16_t sx;
    set_colony_by_route((uint8_t)index);
    for (sy = (int16_t)current_tribe->y - 2; sy <= (int16_t)current_tribe->y + 2; ++sy) {
      for (sx = (int16_t)current_tribe->x - 2; sx <= (int16_t)current_tribe->x + 2; ++sx) {
        if (check_bounds_2d(sx, sy) && get_terrain_type_ex((uint8_t)sx, (uint8_t)sy) == 27) {
          ovl20_current_profile->nearby_terrain_value =
              (uint16_t)(ovl20_current_profile->nearby_terrain_value + ovl20_current_profile->growth_weight);
        }
      }
    }
  }
}
