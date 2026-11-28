#include "portable_casm.h"
#include "overlay_stubs.h"

/* =========================================================================
 * Overlay 12 (Native Villages, Native AI, Missions, Trade, Training, Visits)
 * Complete 64-bit portable C89/C99 lift of all 19 functions in ovl_12.casm.
 * ========================================================================= */

/* Full 18-byte native village (Tribe) record at DS:0x54EC. */
struct Ovl12Tribe {
  uint8_t x;                    /* +0x00 */
  uint8_t y;                    /* +0x01 */
  uint8_t nation;               /* +0x02 (4..11) */
  uint8_t state;                /* +0x03: bit0=can_spawn, bit1=trained, bit2=capital, bit3=chief_visited, bit4=extorted */
  uint8_t population;           /* +0x04 */
  uint8_t mission;              /* +0x05: 0xFF=none, low nibble=nation, 0x10=Jesuit */
  int8_t  growth_progress;      /* +0x06 */
  int8_t  haggle_lockout_cargo; /* +0x07: 0xFF=none, 0xFE=buy lockout, or cargo id */
  int8_t  last_cargo_bought;    /* +0x08 */
  int8_t  last_cargo_sold;      /* +0x09 */
  int16_t alarm[4];             /* +0x0A..+0x11: local alarm per European nation */
};

/* Full 78-byte native nation record at DS:0x5AD6 (pointed to by DS:0x8D4E). */
struct Ovl12NativeNation {
  uint8_t pad_00[2];            /* +0x00..+0x01 */
  uint8_t tech_level;           /* +0x02 (DS:0x5AD8): 0..3 civilization tier */
  uint8_t flags;                /* +0x03 (DS:0x5AD9): 0x20=grudge_triggered, 0x40=grudge_forced, 0x80=eliminated */
  uint8_t pad_04[3];            /* +0x04..+0x06 */
  int8_t  muskets_stock;        /* +0x07 */
  int8_t  horses_stock;         /* +0x08 */
  uint8_t pad_09;               /* +0x09 */
  int16_t horse_breeding_pts;   /* +0x0A */
  int16_t silver_reserve;       /* +0x0C */
  int16_t trade_balance[16];    /* +0x0E..+0x2D */
  int16_t raid_status[4];       /* +0x2E..+0x35 (DS:0x5B04) */
  int8_t  mission_pressure[4];  /* +0x36..+0x39 */
  uint8_t pad_3a[20];           /* +0x3A..+0x4D */
};

/* Unit type properties (14-byte stride at DS:0x5236). */
struct Ovl12UnitTypeInfo {
  uint8_t attack_strength;      /* +0x00 (DS:0x5236) */
  uint8_t cargo_capacity;       /* +0x01 (DS:0x5237) */
  uint8_t pad_02[12];
};

/* Extended 28-byte Unit view at DS:0x3144 including native last_direction (+0x0B). */
struct Ovl12Unit {
  uint8_t  x;                   /* +0x00 */
  uint8_t  y;                   /* +0x01 */
  uint8_t  type;                /* +0x02 */
  uint8_t  owner;               /* +0x03 */
  uint8_t  flags;               /* +0x04 */
  uint8_t  moves_spent;         /* +0x05 */
  int8_t   home_village;        /* +0x06 (colony_id) */
  uint8_t  sprite;              /* +0x07 */
  uint8_t  order;               /* +0x08 */
  uint8_t  goto_x;              /* +0x09 */
  uint8_t  goto_y;              /* +0x0A */
  int8_t   last_dir;            /* +0x0B (DS:0x314F) */
  uint8_t  holds_occupied;      /* +0x0C (DS:0x3150) */
  uint8_t  cargo_01;            /* +0x0D */
  uint8_t  cargo_23;            /* +0x0E */
  uint8_t  cargo_45;            /* +0x0F */
  uint8_t  cargo_hold_0;        /* +0x10 */
  uint8_t  cargo_hold_1;        /* +0x11 */
  int16_t  native_turn_stamp;   /* +0x12 (DS:0x3156) */
  uint8_t  cargo_hold_4;        /* +0x14 (DS:0x3158) */
  uint8_t  cargo_hold_5;        /* +0x15 */
  uint8_t  aux_16;              /* +0x16 (DS:0x315A) */
  uint8_t  profession;          /* +0x17 (DS:0x315B) */
  int16_t  next_unit_idx;       /* +0x18 (DS:0x315C) */
  int16_t  prev_unit_idx;       /* +0x1A (DS:0x315E) */
};

/* European nation record (316-byte stride at DS:0x8808). */
struct Ovl12NationRecord {
  uint8_t pad_00[0x2A];
  int32_t treasury;             /* +0x2A (DS:0x8832) */
  uint8_t pad_2e[0x13C - 0x2E];
};

/* Profession string table entry (8-byte stride at DS:0x8EA2). */
struct Ovl12ProfessionStrings {
  uint16_t singular_id;         /* +0x00 (DS:0x8EA2) */
  uint16_t plural_id;           /* +0x02 (DS:0x8EA4) */
  uint16_t pad_04[2];
};

/* Native tribe-type string entry (6-byte stride at DS:0x9632). */
struct Ovl12TribeTypeStrings {
  uint16_t settlement_name_id;  /* +0x00 (DS:0x9632) */
  uint16_t dwelling_name_id;    /* +0x02 (DS:0x9634) */
  uint16_t pad_04;
};

/* Terrain defense table entry (16-byte stride at DS:0x2F77). */
struct Ovl12TerrainProps {
  uint8_t defense_bonus;        /* +0x00 (DS:0x2F77) */
  uint8_t pad_01[15];
};

/* Opaque UI menu dialog handle returned by ovl_23_thunk_1182. */
struct Ovl12MenuDialog;

/* =========================================================================
 * External Data Segment Globals (DS:0xXXXX)
 * ========================================================================= */

extern int8_t  ovl12_dx8[9];                         /* DS:0x00B4 (8 dirs + self) */
extern int8_t  ovl12_dy8[9];                         /* DS:0x00BE (8 dirs + self) */
extern uint8_t ovl12_native_banner_colors[8];        /* DS:0x084C */
extern uint8_t ovl12_debug_flags;                    /* DS:0x0894 */
extern int16_t ovl12_warpath_target_tribe;           /* DS:0x1F5C */
extern uint16_t ovl12_str_id_trade_none;             /* DS:0x2DFA */
extern uint16_t ovl12_str_id_wagon_hold;             /* DS:0x2E0C */
extern uint16_t ovl12_str_id_ship_hold;              /* DS:0x2E0E */
extern struct Ovl12TerrainProps ovl12_terrain_props[32]; /* DS:0x2F77 */
extern struct Ovl12Unit ovl12_units[];               /* DS:0x3144 */
extern struct Ovl12UnitTypeInfo ovl12_unit_types[24];/* DS:0x5236 */
extern uint8_t ovl12_game_flags;                     /* DS:0x5382 */
extern int16_t ovl12_turn_base_offset;               /* DS:0x538E */
extern int16_t ovl12_active_native_nation_plus4;     /* DS:0x5394 */
extern int16_t ovl12_active_player_nation;           /* DS:0x5398 */
extern int16_t ovl12_ai_debug_show_all;              /* DS:0x53A2 */
extern uint8_t ovl12_player_leader_names[4][52];     /* DS:0x540E (Player[n].name) */
extern struct Ovl12Tribe ovl12_tribes[84];           /* DS:0x54EC */
extern struct Ovl12NativeNation ovl12_native_nations[8]; /* DS:0x5AD6 */
extern uint16_t ovl12_mission_fallback_str_ids[4];   /* DS:0x838C */
extern uint16_t ovl12_difficulty_title_str_ids[5];   /* DS:0x8394 */
extern uint16_t ovl12_rng_seed_word;                 /* DS:0x83A6 */
extern uint8_t  ovl12_cargo_market_prices[4][16];    /* DS:0x84BC */
extern struct Ovl12NationRecord ovl12_nations[4];    /* DS:0x8808 */
extern struct Ovl12Tribe *ovl12_current_tribe;       /* DS:0x8D4A */
extern int16_t ovl12_current_tribe_index;            /* DS:0x8D4C */
extern struct Ovl12NativeNation *ovl12_current_native_nation; /* DS:0x8D4E */
extern uint32_t ovl12_map_seed;                      /* DS:0x8D80 */
extern struct Ovl12ProfessionStrings ovl12_profession_strings[32]; /* DS:0x8EA2 */
extern uint16_t ovl12_saved_rng_seed_word;           /* DS:0x917A */
extern uint8_t  ovl12_euro_defense_total[4];         /* DS:0x917C */
extern uint8_t  ovl12_native_defense_total[8];       /* DS:0x9184 */
extern uint8_t  ovl12_native_region_defense[8][16];  /* DS:0x91CC */
extern uint16_t ovl12_menu_str_trade;                /* DS:0x932A */
extern uint16_t ovl12_menu_str_gift;                 /* DS:0x932C */
extern uint16_t ovl12_menu_str_establish_mission;    /* DS:0x932E */
extern uint16_t ovl12_menu_str_denounce_mission;     /* DS:0x9330 */
extern uint16_t ovl12_menu_str_live_among;           /* DS:0x9332 */
extern uint16_t ovl12_menu_str_speak_chief;          /* DS:0x9334 */
extern uint16_t ovl12_menu_str_incite_war;           /* DS:0x9336 */
extern uint16_t ovl12_menu_str_demand_tribute;       /* DS:0x9338 */
extern uint16_t ovl12_menu_str_attack;               /* DS:0x933A */
extern uint16_t ovl12_menu_str_cancel;               /* DS:0x933C */
extern uint16_t ovl12_trade_mood_str_ids[4];         /* DS:0x9340 */
extern uint8_t  ovl12_nation_colonist_count[4];      /* DS:0x9410 */
extern uint16_t ovl12_nation_attack_total[4];        /* DS:0x941C */
extern uint8_t  ovl12_region_active_attack[4][16];   /* DS:0x95B2 */
extern uint8_t  ovl12_native_population[8];          /* DS:0x9622 */
extern uint8_t  ovl12_native_village_count[8];       /* DS:0x962A */
extern struct Ovl12TribeTypeStrings ovl12_tribe_type_strings[4]; /* DS:0x9632 */
extern uint16_t ovl12_cargo_name_str_ids[16];        /* DS:0x97C0 */
extern uint16_t ovl12_mission_nation_str_ids[4];     /* DS:0x97F8 */
extern uint16_t ovl12_mission_season_str_ids[2];     /* DS:0x9800 */
extern int32_t  ovl12_dialog_num_0;                  /* DS:0x9CB0 */
extern int32_t  ovl12_dialog_num_1;                  /* DS:0x9CB4 */
extern int32_t  ovl12_dialog_num_2;                  /* DS:0x9CB8 */
extern int16_t  ovl12_trade_buy_demand[16];          /* DS:0x9E58 */
extern int16_t  ovl12_trade_sell_supply[16];         /* DS:0x9E78 */

/* =========================================================================
 * External Resident / Cross-Overlay Helpers (typed portable wrappers)
 * ========================================================================= */

extern uint8_t *ovl12_tile_layer_ptr(int16_t tile_x, int16_t tile_y);
extern int16_t  ovl12_set_map_layer_bit(int16_t x, int16_t y, int16_t bit, int16_t value);
extern int16_t  ovl12_remove_unit(int16_t unit_index);
extern int16_t  ovl12_set_colony_by_route(int16_t tribe_index);
extern int16_t  ovl12_colony_set_current(int16_t native_nation);
extern int16_t  ovl12_select_colony(int16_t colony_index);
extern int16_t  ovl12_screen_read_a(int16_t x, int16_t y);
extern uint8_t  ovl12_screen_read_b(int16_t x, int16_t y);
extern uint8_t  ovl12_screen_read_c_nibble(int16_t x, int16_t y);
extern uint8_t  ovl12_screen_read_d(int16_t x, int16_t y);
extern int8_t   ovl12_read_visitor_nibble_hi(int16_t x, int16_t y);
extern int16_t  ovl12_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation);
extern int16_t  ovl12_check_entity_at_or_adjacent(int16_t x, int16_t y, int16_t nation);
extern int16_t  ovl12_find_adjacent_colony_owner(int16_t x, int16_t y, int16_t nation);
extern int16_t  ovl12_set_unit_field1_hi(int16_t unit_index, int16_t nation);
extern int16_t  ovl12_call_draw_self_rect(int16_t x, int16_t y);
extern int16_t  ovl12_find_nearest_colony(int16_t x, int16_t y, int16_t nation, int16_t region);
extern int16_t  ovl12_weighted_distance_components(int16_t dx, int16_t dy);
extern int16_t  ovl12_calc_weighted_distance_a(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
extern int16_t  ovl12_check_tile_is_ocean(int16_t x, int16_t y);
extern int16_t  ovl12_check_tile_has_rumor(int16_t x, int16_t y);
extern int16_t  ovl12_check_tile_has_tribe(int16_t x, int16_t y);
extern int16_t  ovl12_check_bounds_2d(int16_t x, int16_t y);
extern int16_t  ovl12_get_terrain_type_ex(int16_t x, int16_t y);
extern int16_t  ovl12_get_colony_owner_at_tile(int16_t x, int16_t y);
extern int16_t  ovl12_get_tribe_at_tile(int16_t x, int16_t y);
extern int16_t  ovl12_get_tile_resource_type(int16_t x, int16_t y);
extern int16_t  ovl12_find_unit_at_tile(int16_t x, int16_t y);
extern int16_t  ovl12_get_unit_next_link(int16_t unit_index);
extern int16_t  ovl12_find_unit_list_tail(int16_t unit_index);
extern int16_t  ovl12_find_colony_at_coords_validated(int16_t x, int16_t y);
extern int16_t  ovl12_find_colony_at_tile(int16_t x, int16_t y);
extern uint16_t ovl12_get_2d_table_word(int16_t native_nation, int16_t euro_nation);
extern uint16_t ovl12_colony_flag_byte_get(int16_t nation_a, int16_t nation_b);
extern void     ovl12_colony_flag_or_set(int16_t nation_a, int16_t nation_b, int16_t mask);
extern int16_t  ovl12_get_percent_tier(int16_t value);
extern int16_t  ovl12_random_in_range(int16_t low, int16_t high);
extern void     ovl12_seed_rng(uint16_t seed);
extern void     ovl12_seed_rng32(uint32_t seed);
extern int16_t  ovl12_clamp_value(int16_t value, int16_t min_val, int16_t max_val);
extern int16_t  ovl12_get_unit_type_capability(int16_t unit_index, enum UnitChainQuery query);
extern uint8_t  ovl12_get_unit_defense_rating(int16_t unit_index);
extern int16_t  ovl12_check_directions_adjacent(int16_t dir_a, int16_t dir_b);
extern int16_t  ovl12_unit_type_check_a(int16_t unit_index);
extern int16_t  ovl12_unit_type_check_b(int16_t unit_index);
extern int16_t  ovl12_calc_unit_firepower(int16_t unit_index, int16_t mode);
extern int16_t  ovl12_calc_ai_combat_score(int16_t defender_idx, int16_t attacker_idx);
extern int16_t  ovl12_ovl16_select_defender(int16_t unit_index, int16_t attacker_nation);
extern void     ovl12_ovl30_debug_tile_score(int16_t x, int16_t y, int16_t score, int16_t color);
extern int16_t  ovl12_update_unit_field_02(int16_t unit_index);
extern int16_t  ovl12_check_viewport_scroll(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t mode);
extern int16_t  ovl12_get_type_value_a_cached(int16_t nation);
extern int16_t  ovl12_get_type_value_b_cached(int16_t nation);
extern void     ovl12_ovl15_raid_action(int16_t unit_index, int16_t x, int16_t y);
extern int16_t  ovl12_ovl19_pathfind_step(int16_t unit_index);
extern void     ovl12_ovl07_execute_move(int16_t unit_index, int16_t direction);
extern int16_t  ovl12_create_unit(int16_t type, int16_t nation, int16_t x, int16_t y);
extern int16_t  ovl12_get_nation_bit_flag(int16_t nation, int16_t father_id);
extern int16_t  ovl12_check_unit_is_vulnerable(int16_t unit_index);
extern int8_t   ovl12_get_colony_field_70(int16_t col_x, int16_t col_y);
extern int16_t  ovl12_get_colony_owner_status(int16_t unit_index);
extern void     ovl12_sorted_insert_words(int16_t count, const int16_t *values, uint8_t *indices);
extern int16_t  ovl12_get_sorted_pos(int16_t unit_index, int16_t hold_slot);
extern uint16_t ovl12_get_nibble(int16_t unit_index, int16_t hold_slot);
extern int16_t  ovl12_sorted_list_reindex(int16_t unit_index, int16_t hold_slot);
extern void     ovl12_distribute_cargo_to_unit(int16_t unit_index, int16_t cargo_type, int16_t amount);
extern void     ovl12_set_music_track(int16_t track);
extern void     ovl12_set_music_track_with_notify(int16_t track);
extern void     ovl12_dispatch_flag_action(int16_t flag_id);
extern void     ovl12_explore_unit_visibility(int16_t unit_index, int16_t radius);
extern void     ovl12_update_viewport_position(int16_t x, int16_t y, int16_t mode);
extern void     ovl12_set_dialog_number(int16_t slot, int32_t value);
extern void     ovl12_show_status_text(const char *key, int16_t mode);
extern void     ovl12_show_dialog_by_key(const char *key);
extern int16_t  ovl12_show_native_dialog(const char *key, int16_t native_nation);
extern struct Ovl12MenuDialog *ovl12_menu_open(const char *section, const char *key, int16_t flags);
extern void     ovl12_menu_add_item(struct Ovl12MenuDialog *dlg, const uint8_t *label, int16_t item_id);
extern int16_t  ovl12_menu_run(struct Ovl12MenuDialog *dlg);
extern void     ovl12_menu_close(struct Ovl12MenuDialog *dlg);
extern void     ovl12_format_word_into_buffer(int16_t value, char *buf, int16_t radix);
extern void     ovl12_append_space(char *buf);
extern void     ovl12_append_string_id(char *buf, uint16_t str_id);
extern void     ovl12_sprintf(char *dst, const char *fmt, ...);
extern void     ovl12_strcpy(char *dst, const char *src);
extern void     ovl12_strcat(char *dst, const char *src);
extern void     ovl12_draw_colored_text(const char *text, int16_t x, int16_t y, int16_t color);
extern void     ovl12_restore_draw_clip(int16_t x, int16_t y, int16_t h, int16_t w, int16_t mode);
extern void     ovl12_debug_printf(const char *fmt, ...);

/* Forward declarations for intra-overlay calls (replacing _via_thunk). */
int16_t ovl12_village_population_limit(int16_t tribe_index);
int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y);
void    ovl12_remove_village(int16_t tribe_index);
void    ovl12_remove_nation_villages(int16_t native_nation_index);
int16_t ovl12_process_native_unit_turn(int16_t unit_index);
void    ovl12_move_native_unit(int16_t unit_index);
void    ovl12_spawn_village_units(int16_t tribe_index);
void    ovl12_update_native_grudges(int16_t native_nation_index);
void    ovl12_update_village_tile(void);
void    ovl12_process_village_mission(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
void    ovl12_process_mission_heresy(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
void    ovl12_evaluate_native_trade(void);
void    ovl12_trade_with_village(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation);
int16_t ovl12_handle_wagon_relations(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation);
int16_t ovl12_handle_native_training(int16_t unit_index, int16_t nation_index, int16_t tribe_nation, int16_t query_only);
int16_t ovl12_visit_native_chief(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
void    ovl12_handle_native_extortion(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
void    ovl12_handle_native_warpath(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y);

/* =========================================================================
 * 1. ovl12_village_population_limit (0000:0000)
 * ========================================================================= */
int16_t ovl12_village_population_limit(int16_t tribe_index) {
  int16_t native_nation = (int16_t)ovl12_tribes[tribe_index].nation - 4;
  int16_t tech_level = (int16_t)ovl12_native_nations[native_nation].tech_level;
  int16_t population_limit = (tech_level << 1) + 3;

  if ((ovl12_tribes[tribe_index].state & 4) != 0) {
    population_limit += tech_level + 1;
  }
  return population_limit;
}

/* =========================================================================
 * 2. ovl12_create_village (0000:0038)
 * ========================================================================= */
int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y) {
  int16_t tribe_index;
  struct Ovl12Tribe *village;
  uint8_t *tile;

  if ((int16_t)tribe_count >= 84) {
    return -1;
  }

  tribe_index = (int16_t)tribe_count;
  ++tribe_count;

  ovl12_set_colony_by_route(tribe_index);
  ovl12_colony_set_current(nation - 4);

  village = ovl12_current_tribe;
  village->nation = (uint8_t)nation;
  village->x = (uint8_t)tile_x;
  village->y = (uint8_t)tile_y;
  village->population = (uint8_t)ovl12_village_population_limit(tribe_index);
  village->mission = 0xFF;
  village->growth_progress = 0;

  tile = ovl12_tile_layer_ptr(tile_x, tile_y);
  *tile |= 2;

  ovl12_set_tile_visitor_nibble(tile_x, tile_y, nation);

  ovl12_tribes[tribe_index].state = 0;
  ovl12_tribes[tribe_index].haggle_lockout_cargo = -1;
  ovl12_tribes[tribe_index].last_cargo_bought = -1;
  ovl12_tribes[tribe_index].last_cargo_sold = -1;

  return tribe_index;
}

/* =========================================================================
 * 3. ovl12_remove_village (0000:00E0)
 * ========================================================================= */
void ovl12_remove_village(int16_t tribe_index) {
  int16_t idx;

  ovl12_set_colony_by_route(tribe_index);
  ovl12_set_map_layer_bit(
      (int16_t)ovl12_tribes[tribe_index].x,
      (int16_t)ovl12_tribes[tribe_index].y,
      2,
      0);

  /* Remove native units belonging to this village and shift higher indices down. */
  for (idx = (int16_t)unit_count - 1; idx >= 0; --idx) {
    uint8_t owner = (uint8_t)(ovl12_units[idx].owner & 0x0F);
    if (owner < 4) {
      continue;
    }
    if ((int16_t)ovl12_units[idx].home_village == tribe_index) {
      ovl12_remove_unit(idx);
    } else if ((int16_t)ovl12_units[idx].home_village > tribe_index) {
      --ovl12_units[idx].home_village;
    }
  }

  /* Compact the tribe array. */
  for (idx = tribe_index; idx < (int16_t)tribe_count - 1; ++idx) {
    ovl12_tribes[idx] = ovl12_tribes[idx + 1];
  }
  --tribe_count;

  --ovl12_native_village_count[current_colony_id];
  if (ovl12_native_village_count[current_colony_id] != 0) {
    int16_t neg_divisor = -1 - (int16_t)ovl12_native_village_count[current_colony_id];
    struct Ovl12NativeNation *nat = ovl12_current_native_nation;
    nat->horses_stock = (int8_t)(nat->horses_stock + ((int16_t)nat->horses_stock / neg_divisor));
    nat->horse_breeding_pts = (int16_t)(nat->horse_breeding_pts + (nat->horse_breeding_pts / neg_divisor));
  } else {
    ovl12_current_native_nation->flags |= 0x80;
    draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached((int16_t)current_colony_id_plus4));
    ovl12_show_status_text("TRIBEDESTROYED", 3); /* DS:0x14D4 */
  }
}

/* =========================================================================
 * 4. ovl12_remove_nation_villages (0000:01E2)
 * ========================================================================= */
void ovl12_remove_nation_villages(int16_t native_nation_index) {
  uint8_t village_nation = (uint8_t)(native_nation_index + 4);
  int16_t tribe_index;

  for (tribe_index = (int16_t)tribe_count - 1; tribe_index >= 0; --tribe_index) {
    if (ovl12_tribes[tribe_index].nation == village_nation) {
      ovl12_remove_village(tribe_index);
    }
  }
}

/* =========================================================================
 * 5. ovl12_process_native_unit_turn (0000:021A)
 * ========================================================================= */
int16_t ovl12_process_native_unit_turn(int16_t unit_index) {
  int16_t turn_metric;
  int16_t unit_x;
  int16_t unit_y;
  int16_t unit_nation;
  int16_t native_nation;
  int16_t cur_tile_road_flags;
  int16_t cur_tile_river_flag;
  int16_t adj_threat_present;
  int16_t adj_threat_owner;
  int16_t best_dir = 8;
  uint8_t cur_region;
  int16_t debug_draw = 0;
  int16_t nearest_colony;
  int16_t home_tribe;
  int16_t colony_dist_to_home = -1;
  int16_t village_threat_count = 0;
  int16_t village_threat_nation = -1;
  int16_t any_hostile_count = 0;
  int16_t best_score = -1;
  int16_t best_flags = 0;
  int16_t saw_attack_candidate = 0;
  int16_t dir;
  int16_t nation_idx;
  int16_t target_x = 0;
  int16_t target_y = 0;
  int16_t target_owner = -1;

  turn_metric = (int16_t)((int16_t)turn / -25) + ovl12_turn_base_offset;
  unit_x = (int16_t)ovl12_units[unit_index].x;
  unit_y = (int16_t)ovl12_units[unit_index].y;
  unit_nation = (int16_t)(ovl12_units[unit_index].owner & 0x0F);
  native_nation = unit_nation - 4;

  ovl12_colony_set_current(native_nation);
  cur_tile_road_flags = (int16_t)(ovl12_screen_read_b(unit_x, unit_y) & 0x0A);
  cur_tile_river_flag = (int16_t)(ovl12_screen_read_a(unit_x, unit_y) & 0x40);
  adj_threat_present = ovl12_check_entity_at_or_adjacent(unit_x, unit_y, unit_nation);
  adj_threat_owner = adjacent_owner;
  cur_region = ovl12_screen_read_c_nibble(unit_x, unit_y);

  if ((ovl12_debug_flags & 2) != 0) {
    if (ovl12_ai_debug_show_all != 0 ||
        display_lookup_primary_index >= 4 ||
        (((uint16_t)16u << (ovl12_active_player_nation & 0x0F)) & ovl12_screen_read_d(unit_x, unit_y)) != 0) {
      ovl12_set_unit_field1_hi(unit_index, display_lookup_primary_index);
      debug_draw = 1;
    }
  }
  if (debug_draw != 0) {
    ovl12_call_draw_self_rect(unit_x, unit_y);
  }

  nearest_colony = ovl12_find_nearest_colony(unit_x, unit_y, -1, (int16_t)cur_region);
  home_tribe = (int16_t)ovl12_units[unit_index].home_village;
  if (home_tribe < 0 || home_tribe >= (int16_t)tribe_count) {
    ovl12_remove_unit(unit_index);
    return -1;
  }

  ovl12_set_colony_by_route(home_tribe);
  (void)ovl12_weighted_distance_components(
      unit_x - (int16_t)ovl12_tribes[home_tribe].x,
      unit_y - (int16_t)ovl12_tribes[home_tribe].y);

  if (home_tribe >= 0 &&
      ovl12_screen_read_c_nibble((int16_t)ovl12_tribes[home_tribe].x, (int16_t)ovl12_tribes[home_tribe].y) != cur_region) {
    home_tribe = -1;
  }

  if (nearest_colony >= 0) {
    int16_t min_pop_range;
    colony_dist_to_home = ovl12_calc_weighted_distance_a(
        (int16_t)Colony[nearest_colony].x,
        (int16_t)Colony[nearest_colony].y,
        (int16_t)ovl12_current_tribe->x,
        (int16_t)ovl12_current_tribe->y);
    min_pop_range = (int16_t)(Colony[nearest_colony].population >> 1);
    if (min_pop_range < 2) {
      min_pop_range = 2;
    }
    if (min_pop_range < colony_dist_to_home) {
      colony_dist_to_home = -1;
    }
  }

  /* Scan 8 tiles around home village for threatening European military units. */
  for (dir = 0; dir < 8; ++dir) {
    int16_t sx = (int16_t)ovl12_current_tribe->x + (int16_t)ovl12_dx8[dir];
    int16_t sy = (int16_t)ovl12_current_tribe->y + (int16_t)ovl12_dy8[dir];
    int16_t vis_owner = (int16_t)ovl12_read_visitor_nibble_hi(sx, sy);
    int16_t u_iter;
    int16_t combat_units = 0;
    int16_t col_at_tile;

    if (vis_owner < 0 || vis_owner >= 4) {
      continue;
    }
    if (ovl12_check_tile_is_ocean(sx, sy) != 0) {
      continue;
    }
    u_iter = ovl12_find_unit_at_tile(sx, sy);
    if (u_iter < 0) {
      continue;
    }
    while (u_iter >= 0) {
      uint8_t utype = ovl12_units[u_iter].type;
      if (utype < 13 || utype > 18) {
        if (ovl12_unit_types[utype].attack_strength > 1) {
          ++combat_units;
        }
      }
      u_iter = ovl12_get_unit_next_link(u_iter);
    }
    if (combat_units > 0) {
      col_at_tile = ovl12_find_colony_at_coords_validated(sx, sy);
      if (col_at_tile >= 0) {
        combat_units -= (int16_t)(Colony[col_at_tile].population >> 2);
      }
    }
    if (combat_units > 0) {
      village_threat_count += combat_units;
      village_threat_nation = vis_owner;
    }
  }

  if (village_threat_count < 2) {
    village_threat_count = 0;
    village_threat_nation = -1;
  }

  /* Count how many European nations are hostile to this tribe or village. */
  for (nation_idx = 0; nation_idx < 4; ++nation_idx) {
    int16_t home_idx = (int16_t)ovl12_units[unit_index].home_village;
    if ((int16_t)ovl12_get_2d_table_word(native_nation, nation_idx) >= 75) {
      ++any_hostile_count;
    }
    if (ovl12_tribes[home_idx].alarm[nation_idx] >= 128) {
      ++any_hostile_count;
    }
  }

  /* Evaluate all 9 candidate moves (8 directions + 8=stay put). */
  for (dir = 0; dir < 9; ++dir) {
    int16_t nx = unit_x + (int16_t)ovl12_dx8[dir];
    int16_t ny = unit_y + (int16_t)ovl12_dy8[dir];
    int16_t score = 200;
    int16_t move_flags = 0;
    int16_t terrain = ovl12_get_terrain_type_ex(nx, ny);
    int16_t tile_visitor;
    int16_t tile_unit_owner;
    int16_t tile_tribe_owner;
    int16_t tile_road_flags;
    int16_t tile_river_flag;
    int16_t tile_has_resource;
    int16_t local_alarm = 0;
    int16_t is_locally_hostile = 0;
    int16_t is_tribe_at_war = 0;
    int16_t foreign_presence = 0;
    int16_t foreign_owner;
    int16_t adj_best_nation = -1;
    int16_t adj_best_score = -1;
    int16_t dist_to_home;
    int16_t tension = 0;
    int16_t can_upgrade_at_village = 0;

    if (terrain == 25 || terrain == 26) {
      continue;
    }
    if (ovl12_check_tile_has_rumor(nx, ny) != 0) {
      continue;
    }
    if (terrain == 24) {
      continue;
    }

    tile_visitor = (int16_t)ovl12_read_visitor_nibble_hi(nx, ny);
    tile_unit_owner = ovl12_get_colony_owner_at_tile(nx, ny);
    tile_tribe_owner = ovl12_get_tribe_at_tile(nx, ny);
    tile_road_flags = (int16_t)(ovl12_screen_read_b(nx, ny) & 0x0A);
    tile_river_flag = (int16_t)(ovl12_screen_read_a(nx, ny) & 0x40);
    tile_has_resource = (ovl12_get_tile_resource_type(nx, ny) != -1) ? 1 : 0;

    if (tile_visitor >= 0 && tile_visitor != unit_nation) {
      int16_t home_idx = (int16_t)ovl12_units[unit_index].home_village;
      move_flags |= 0x01;
      local_alarm = ovl12_tribes[home_idx].alarm[tile_visitor];
      if (tile_visitor < 4) {
        is_locally_hostile = (local_alarm >= 128) ? 1 : 0;
        is_tribe_at_war = ((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, tile_visitor) >= 75) ? 1 : 0;
        if (is_tribe_at_war != 0 || tile_visitor == village_threat_nation) {
          is_locally_hostile = 1;
        }
      }
      if (is_tribe_at_war != 0) {
        move_flags |= 0x04;
      }
      if (is_locally_hostile != 0) {
        move_flags |= 0x40;
      }
    }

    foreign_owner = (tile_unit_owner >= 0) ? tile_unit_owner : tile_tribe_owner;
    if (foreign_owner == unit_nation) {
      foreign_owner = -1;
    }
    if (foreign_owner >= 0) {
      move_flags |= 0x02;
      foreign_presence = 1;
    }

    /* If no direct foreign presence, check adjacent tiles for European settlements or wagons. */
    if (foreign_presence == 0) {
      int16_t adir;
      for (adir = 0; adir < 8; ++adir) {
        int16_t ax = nx + (int16_t)ovl12_dx8[adir];
        int16_t ay = ny + (int16_t)ovl12_dy8[adir];
        int16_t base_bonus = 100;
        int16_t found_owner;

        if (ax == unit_x && ay == unit_y) {
          continue;
        }
        found_owner = ovl12_get_tribe_at_tile(ax, ay);
        if (found_owner < 0) {
          int16_t u_adj = ovl12_find_unit_at_tile(ax, ay);
          if (u_adj < 0) {
            continue;
          }
          if ((int16_t)(ovl12_units[u_adj].owner & 0x0F) == unit_nation) {
            continue;
          }
          if (ovl12_units[u_adj].type != 12) {
            continue;
          }
          found_owner = (int16_t)(ovl12_units[u_adj].owner & 0x0F);
          base_bonus >>= 1;
        }
        if (found_owner >= 0 && found_owner < 4) {
          base_bonus += (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, found_owner) >> 1;
          if (base_bonus >= adj_best_score) {
            adj_best_score = base_bonus;
            adj_best_nation = found_owner;
          }
        }
      }
    }

    dist_to_home = ovl12_calc_weighted_distance_a(
        nx, ny,
        (int16_t)ovl12_current_tribe->x,
        (int16_t)ovl12_current_tribe->y);

    if (adj_best_nation >= 0) {
      int16_t home_idx = (int16_t)ovl12_units[unit_index].home_village;
      local_alarm = ovl12_tribes[home_idx].alarm[adj_best_nation];
      is_locally_hostile = (local_alarm >= 128) ? 1 : 0;
      is_tribe_at_war = ((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, adj_best_nation) >= 75) ? 1 : 0;
      if (is_locally_hostile == 0 && is_tribe_at_war == 0) {
        if ((turn_metric - ovl12_units[unit_index].native_turn_stamp) < (dist_to_home << 1) + 5) {
          continue;
        }
      }
      adj_best_score += (turn_metric - ovl12_units[unit_index].native_turn_stamp) << 1;
      score += adj_best_score;
      if (is_tribe_at_war == 0) {
        move_flags |= 0x80;
      }
    }

    /* Approach nearest European colony when peaceful gift/visit timer expires. */
    if (foreign_presence == 0 && adj_best_nation < 0 && colony_dist_to_home >= 0) {
      uint8_t col_owner = Colony[nearest_colony].nation;
      int16_t threshold = (int16_t)(ovl12_nation_colonist_count[col_owner] >> 3) + (colony_dist_to_home << 1) + 5;
      if (threshold <= (turn_metric - ovl12_units[unit_index].native_turn_stamp)) {
        int16_t col_dist = ovl12_weighted_distance_components(
            nx - (int16_t)Colony[nearest_colony].x,
            ny - (int16_t)Colony[nearest_colony].y);
        if (col_dist < 12) {
          score += (12 - col_dist) * 10;
        }
      }
    }

    /* Evaluate attacking / raiding a tile with foreign units or settlement. */
    if (foreign_presence != 0) {
      if (tile_visitor >= 4) {
        continue;
      }
      tension = (int16_t)ovl12_get_2d_table_word(native_nation, tile_visitor);
      if (tension > 100) {
        tension = 100;
      }
      if (tile_unit_owner >= 0 || tile_tribe_owner >= 0) {
        int16_t attack_ok = 0;
        int16_t wagon_target = 0;
        int16_t treasure_target = 0;
        int16_t is_single_unit = (ovl12_get_unit_type_capability(unit_index, CHAIN_QUERY_COUNT_ALL) == 1) ? 1 : 0;

        if (tile_unit_owner >= 0) {
          int16_t u_target = ovl12_find_unit_at_tile(nx, ny);
          score += (int16_t)ovl12_terrain_props[terrain].defense_bonus << 2;

          while (u_target >= 0) {
            uint8_t ttype = ovl12_units[u_target].type;
            switch (ttype) {
              case 0:
                score += 5;
                attack_ok = is_single_unit;
                break;
              case 1:
              case 4:
                if (dist_to_home <= 1) {
                  score += (village_threat_count + 5) << 2;
                }
                break;
              case 2:
                score += 10;
                attack_ok = is_single_unit;
                break;
              case 5:
                score += 10;
                break;
              case 10:
                if (is_single_unit != 0) {
                  score += 50;
                  attack_ok = 1;
                }
                treasure_target = 1;
                break;
              case 11:
                score += 35;
                wagon_target = 1;
                attack_ok = is_single_unit;
                break;
              case 12:
                score += 2;
                if (ovl12_units[u_target].holds_occupied != 0) {
                  wagon_target = 1;
                  move_flags |= 0x10;
                  score += 8;
                }
                if (wagon_target != 0 || ovl12_random_in_range(50, 100) < tension) {
                  if (ovl12_units[u_target].next_unit_idx < 0 && ovl12_units[u_target].prev_unit_idx < 0) {
                    score += 10;
                    wagon_target = 1;
                    attack_ok = 1;
                  }
                }
                break;
              default:
                break;
            }
            u_target = ovl12_get_unit_next_link(u_target);
          }
        }

        if (tile_tribe_owner >= 0) {
          if (tension >= 75) {
            score += 20;
          }
          if (tension >= 50) {
            score += 10;
          }
        }

        if (tension <= 25 && is_locally_hostile == 0) {
          if (attack_ok == 0 || treasure_target == 0 || ovl12_random_in_range(0, 7) != 0) {
            continue;
          }
        } else {
          if (tile_tribe_owner < 0 && local_alarm >= 32) {
            is_locally_hostile = 1;
          }
        }

        score -= (50 - tension);
        (void)(4 - ovl12_get_percent_tier(tension));

        if (attack_ok == 0 && is_locally_hostile == 0) {
          continue;
        }
        move_flags |= 0x08;
        saw_attack_candidate = 1;
      } else {
        score -= (50 - tension);
      }
    }

    /* Check if stepping onto own village allows equipping muskets or horses. */
    if (tile_tribe_owner == unit_nation) {
      if (ovl12_current_native_nation->muskets_stock > 0 &&
          (ovl12_units[unit_index].type == 19 || ovl12_units[unit_index].type == 21)) {
        score += 20;
        can_upgrade_at_village = 1;
      }
      if (ovl12_current_native_nation->horse_breeding_pts >= 25 &&
          ovl12_get_unit_defense_rating(unit_index) <= 3) {
        score += 20;
        can_upgrade_at_village = 1;
      }
    }

    /* Avoid stacking friendly braves on open ground; evaluate staying put (dir == 8). */
    if (dir != 8) {
      if (tile_unit_owner >= 0 && tile_unit_owner == unit_nation) {
        int16_t u_stack = ovl12_find_unit_at_tile(nx, ny);
        int16_t u_next = ovl12_get_unit_next_link(u_stack);
        if (u_next >= 0 && tile_tribe_owner < 0) {
          continue;
        }
        score -= 40;
      }

      /* Directional momentum preference. */
      if ((int16_t)ovl12_units[unit_index].last_dir == dir) {
        score += 4;
      } else if (ovl12_check_directions_adjacent(dir, (int16_t)ovl12_units[unit_index].last_dir) != 0) {
        score += 3;
      } else if (((int16_t)ovl12_units[unit_index].last_dir ^ 4) == dir) {
        score -= 6;
      }

      /* Road / river travel bonus. */
      if ((tile_road_flags != 0 && cur_tile_road_flags != 0) ||
          ((dir & 1) == 0 && tile_river_flag != 0 && cur_tile_river_flag != 0)) {
        score += 4;
      }
    } else {
      score += (1 - ovl12_get_unit_type_capability(unit_index, CHAIN_QUERY_COUNT_ALL)) * 40;
      if (saw_attack_candidate != 0 ||
          ovl12_random_in_range(0, ((int16_t)ovl12_current_native_nation->tech_level + 1) << 2) == 0) {
        score -= 25;
      }

      if (any_hostile_count == 0) {
        if (adj_threat_present != 0) {
          if (adj_threat_owner < 4) {
            int16_t t = (int16_t)ovl12_get_2d_table_word(native_nation, adj_threat_owner);
            if (ovl12_get_percent_tier(t) > 0) {
              score += ((t - 50) >> 1) + 8;
            }
          }
        } else if (can_upgrade_at_village == 0) {
          continue;
        }
      } else if (adj_threat_present != 0 && adj_threat_owner < 4) {
        int16_t t = (int16_t)ovl12_get_2d_table_word(native_nation, adj_threat_owner);
        if (t >= 95) {
          score += 16;
        } else if (ovl12_get_percent_tier(t) > 0) {
          score += ((t - 50) >> 1) + 5;
        }
      }
    }

    /* Leash distance penalty from home village. */
    if (home_tribe >= 0) {
      int16_t leash_dist = ovl12_weighted_distance_components(
          nx - (int16_t)ovl12_tribes[home_tribe].x,
          ny - (int16_t)ovl12_tribes[home_tribe].y);
      if (leash_dist > 2) {
        int16_t penalty = leash_dist * 3;
        if (any_hostile_count != 0) {
          penalty >>= 1;
        }
        if (ovl12_unit_type_check_b(unit_index) != 0) {
          penalty >>= 1;
        }
        if (ovl12_unit_type_check_a(unit_index) != 0) {
          penalty >>= 2;
        }
        score -= penalty;
      }
    }

    /* Check adjacency to European colonies. */
    if (ovl12_find_adjacent_colony_owner(nx, ny, unit_nation) != 0) {
      if (adjacent_owner < 4) {
        uint16_t rel_flags = ovl12_colony_flag_byte_get(unit_nation, adjacent_owner);
        if ((rel_flags & 0x20) == 0) {
          score += 50;
        }
        tension = (int16_t)ovl12_get_2d_table_word(native_nation, adjacent_owner);
        if (ovl12_get_percent_tier(tension) > 0) {
          score += (tension - 50) >> 2;
        }
      } else {
        score -= 25;
      }
    }

    /* Combat & colony-targeting scoring. */
    if (any_hostile_count == 0) {
      if (tile_visitor < 0) {
        score += 5;
      }
      if (nearest_colony >= 0 && ovl12_screen_read_c_nibble(nx, ny) == cur_region) {
        int16_t cdist = ovl12_weighted_distance_components(
            nx - (int16_t)Colony[nearest_colony].x,
            ny - (int16_t)Colony[nearest_colony].y);
        int16_t col_tension = (int16_t)ovl12_get_2d_table_word(native_nation, (int16_t)Colony[nearest_colony].nation);
        if (cdist < 12) {
          int16_t tier_plus1 = ovl12_get_percent_tier(col_tension) + 1;
          if (tier_plus1 < 1) {
            tier_plus1 = 1;
          }
          score += (tier_plus1 * (12 - cdist)) >> 2;
        }
      }
    } else {
      if (is_locally_hostile != 0 || is_tribe_at_war != 0) {
        int16_t col_at_target;
        score += 5;
        if (tile_has_resource != 0) {
          score += 10;
        }
        col_at_target = ovl12_find_colony_at_coords_validated(nx, ny);
        if (col_at_target >= 0) {
          ovl12_select_colony(col_at_target);
          score += 500;
        } else if (tile_unit_owner >= 0) {
          int16_t defender = ovl12_ovl16_select_defender(ovl12_find_unit_at_tile(nx, ny), unit_nation);
          int16_t atk_fp = (ovl12_calc_unit_firepower(unit_index, 1) * 3) >> 1;
          int16_t def_score = ovl12_calc_ai_combat_score(defender, unit_index);
          int16_t u_iter;

          if (ovl12_units[defender].type == 11) {
            def_score >>= 3;
          }
          u_iter = ovl12_find_unit_list_tail(defender);
          while (u_iter >= 0) {
            switch (ovl12_units[u_iter].type) {
              case 0:
                score += 4;
                break;
              case 1:
                score -= 2;
                break;
              case 2:
              case 3:
              case 5:
                score += 8;
                break;
              case 4:
                score -= 1;
                break;
              case 10:
              case 11:
              case 12:
                score += 16;
                break;
              default:
                break;
            }
            u_iter = ovl12_get_unit_next_link(u_iter);
          }

          if (def_score <= atk_fp) {
            score += (atk_fp - def_score) + 30;
          } else {
            score += (atk_fp - def_score) << 1;
          }
        }
      } else if (tile_tribe_owner >= 0) {
        continue;
      }

      if (nearest_colony >= 0 && ovl12_screen_read_c_nibble(nx, ny) == cur_region) {
        int16_t cdist = ovl12_weighted_distance_components(
            nx - (int16_t)Colony[nearest_colony].x,
            ny - (int16_t)Colony[nearest_colony].y);
        int16_t col_owner = (int16_t)Colony[nearest_colony].nation;
        uint16_t rel_flags = ovl12_colony_flag_byte_get(unit_nation, col_owner);
        int16_t col_tension = (int16_t)ovl12_get_2d_table_word(native_nation, col_owner);
        if (col_tension < 75) {
          if (cdist < 12) {
            int16_t tier_plus1 = ovl12_get_percent_tier(col_tension) + 1;
            if (tier_plus1 < 1) {
              tier_plus1 = 1;
            }
            score += (tier_plus1 * (12 - cdist)) >> 2;
          }
        } else if ((rel_flags & 0x20) != 0) {
          score -= cdist << 1;
        }
      }
    }

    score += ovl12_random_in_range(1, 5);
    if (score < 0) {
      score = 0;
    }

    if (debug_draw != 0) {
      ovl12_ovl30_debug_tile_score(nx, ny, score, 15);
    }

    if (score > best_score) {
      best_score = score;
      best_dir = dir;
      best_flags = move_flags;
    }
  }

  if (debug_draw != 0) {
    read_key();
  }

  ovl12_units[unit_index].last_dir = (int8_t)best_dir;
  if (best_dir == 8) {
    if (ovl12_units[unit_index].order == 5 || ovl12_units[unit_index].order == 6) {
      ovl12_units[unit_index].order = 6;
    } else {
      ovl12_units[unit_index].order = 5;
    }

    /* Equip muskets or horses if standing in own village. */
    if (ovl12_get_tribe_at_tile(unit_x, unit_y) == unit_nation) {
      if (ovl12_current_native_nation->muskets_stock > 0 &&
          (ovl12_units[unit_index].type == 19 || ovl12_units[unit_index].type == 21)) {
        ++ovl12_units[unit_index].type;
        if (ovl12_random_in_range(0, (int16_t)difficulty) == 0) {
          --ovl12_current_native_nation->muskets_stock;
        }
      }
      if (ovl12_current_native_nation->horse_breeding_pts >= 25 &&
          ovl12_get_unit_defense_rating(unit_index) <= 3) {
        ovl12_units[unit_index].type = (uint8_t)(ovl12_units[unit_index].type + 2);
        ovl12_current_native_nation->horse_breeding_pts -= 25;
      }
    }
  } else {
    ovl12_units[unit_index].order = 0;
  }

  /* Raid cooldown check against target nation. */
  if ((best_flags & 0x0A) != 0) {
    target_x = unit_x + (int16_t)ovl12_dx8[best_dir];
    target_y = unit_y + (int16_t)ovl12_dy8[best_dir];
    target_owner = (int16_t)ovl12_read_visitor_nibble_hi(target_x, target_y);
    if (target_owner >= 0 && target_owner < 4) {
      if (ovl12_current_native_nation->raid_status[target_owner] == 2) {
        best_dir = 8;
        ovl12_update_unit_field_02(unit_index);
        return best_dir;
      }
      ovl12_current_native_nation->raid_status[target_owner] = 1;
    }
  }

  /* Require at least 3 movement points left to execute an attack. */
  if ((best_flags & 0x0A) != 0) {
    int16_t remaining = (int16_t)ovl12_get_unit_defense_rating(unit_index) - (int16_t)ovl12_units[unit_index].moves_spent;
    if (remaining < 3) {
      best_dir = 8;
      ovl12_update_unit_field_02(unit_index);
      return best_dir;
    }
  }

  /* Notify human player if a raid is approaching one of their colonies. */
  if ((best_flags & 0x08) != 0 && target_owner >= 0 && target_owner < 4 && Player[target_owner].control == 0) {
    int16_t near_col = ovl12_find_nearest_colony(target_x, target_y, target_owner, -1);
    if (near_col >= 0) {
      ovl12_check_viewport_scroll(target_x, target_y, target_x, target_y, 0);
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_a_cached(unit_nation));
      ovl_23_thunk_0416(1, Colony[near_col].name);
      draw_related_18628(2, (uint16_t)ovl12_get_type_value_b_cached(unit_nation));
      ovl12_show_status_text("INDIANRAID", 1); /* DS:0x14DC */
    }
  }

  if ((best_flags & 0x0A) != 0 || (best_flags & 0x04) != 0) {
    ovl12_units[unit_index].flags &= (uint8_t)~0x08;
    best_flags &= ~0x80;
  }

  /* Execute pending peaceful visit / gift action if flag bit 3 was armed. */
  if ((ovl12_units[unit_index].flags & 0x08) != 0) {
    ovl12_units[unit_index].flags &= (uint8_t)~0x08;
    ovl12_ovl15_raid_action(unit_index, (int16_t)ovl12_units[unit_index].x, (int16_t)ovl12_units[unit_index].y);
    best_dir = 8;
    ovl12_update_unit_field_02(unit_index);
    return best_dir;
  }

  if ((best_flags & 0x80) != 0) {
    ovl12_units[unit_index].native_turn_stamp = (int16_t)turn;
    ovl12_units[unit_index].flags |= 0x08;
  }

  /* Pathfind toward a peaceful colony if gift timer has elapsed. */
  if ((best_flags & 0x8A) == 0 && colony_dist_to_home >= 0) {
    uint8_t col_owner = Colony[nearest_colony].nation;
    int16_t threshold = (int16_t)(ovl12_nation_colonist_count[col_owner] >> 3) + (colony_dist_to_home << 2) + 10;
    if (threshold <= (turn_metric - ovl12_units[unit_index].native_turn_stamp)) {
      int16_t path_dir;
      ovl12_units[unit_index].goto_x = Colony[nearest_colony].x;
      ovl12_units[unit_index].goto_y = Colony[nearest_colony].y;
      path_dir = ovl12_ovl19_pathfind_step(unit_index);
      if (path_dir >= 0) {
        int16_t px = unit_x + (int16_t)ovl12_dx8[path_dir];
        int16_t py = unit_y + (int16_t)ovl12_dy8[path_dir];
        int16_t p_tribe = ovl12_get_tribe_at_tile(px, py);
        int16_t p_unit = ovl12_get_colony_owner_at_tile(px, py);
        if ((p_tribe < 0 || p_tribe == unit_nation) &&
            (p_unit < 0 || p_unit == unit_nation)) {
          best_dir = path_dir;
          if (best_dir == 8) {
            ovl12_update_unit_field_02(unit_index);
          }
          return best_dir;
        }
      }
    }
  }

  /* Don't enter foreign territory mid-turn if not raiding/attacking. */
  if ((best_flags & 0x1A) == 0 && (best_flags & 0x01) != 0 && ovl12_units[unit_index].moves_spent != 0) {
    best_dir = 8;
    ovl12_update_unit_field_02(unit_index);
    return best_dir;
  }

  if (best_dir == 8) {
    ovl12_update_unit_field_02(unit_index);
  }
  return best_dir;
}

/* =========================================================================
 * 6. ovl12_move_native_unit (0000:14FE)
 * ========================================================================= */
void ovl12_move_native_unit(int16_t unit_index) {
  int16_t action = ovl12_process_native_unit_turn(unit_index);
  if (action != 8) {
    if (action >= 0) {
      ovl12_ovl07_execute_move(unit_index, action);
    }
    return;
  }
  ovl12_update_unit_field_02(unit_index);
}

/* =========================================================================
 * 7. ovl12_spawn_village_units (0000:152E)
 * ========================================================================= */
void ovl12_spawn_village_units(int16_t tribe_index) {
  int16_t growth_mode = 0;
  int16_t pop_limit;
  int16_t nation_idx;
  int16_t pressure_nation;
  int16_t pressure_score = 0;
  int16_t mission_owner;
  int16_t capital_shift;

  ovl12_set_colony_by_route(tribe_index);
  pop_limit = ovl12_village_population_limit(tribe_index);

  if (ovl12_current_tribe->population < (uint8_t)pop_limit) {
    growth_mode = 2;
  }
  if ((ovl12_current_tribe->state & 1) != 0) {
    growth_mode = 1;
  }

  if (growth_mode != 0) {
    ovl12_current_tribe->growth_progress = (int8_t)(ovl12_current_tribe->growth_progress + (int8_t)ovl12_current_tribe->population);
    if (ovl12_current_tribe->growth_progress >= 20) {
      ovl12_current_tribe->growth_progress = 0;
      if (growth_mode == 2) {
        ++ovl12_current_tribe->population;
      } else {
        int16_t unit_type = 19;
        int16_t created_unit;
        if (ovl12_current_native_nation->muskets_stock > 0) {
          if (ovl12_random_in_range(0, (int16_t)difficulty) == 0) {
            --ovl12_current_native_nation->muskets_stock;
          }
          ++unit_type;
        }
        if (ovl12_current_native_nation->horse_breeding_pts >= 50) {
          ovl12_current_native_nation->horse_breeding_pts -= 50;
          unit_type += 2;
        }
        created_unit = ovl12_create_unit(
            unit_type,
            (int16_t)ovl12_current_tribe->nation,
            (int16_t)ovl12_current_tribe->x,
            (int16_t)ovl12_current_tribe->y);
        if (created_unit >= 0) {
          ovl12_units[created_unit].home_village = (int8_t)tribe_index;
          ovl12_current_tribe->state &= (uint8_t)~1;
        }
      }
    }
  }

  /* Natural cooling of alarm / mission pressure unless independence declared. */
  if ((ovl12_game_flags & 1) == 0) {
    for (nation_idx = 0; nation_idx < 4; ++nation_idx) {
      if ((ovl12_colony_flag_byte_get(nation_idx, (int16_t)current_colony_id_plus4) & 0x20) != 0) {
        int16_t tension = (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_idx);
        int16_t tier = ovl12_get_percent_tier(tension);
        int16_t tier_sq = tier * tier;
        int16_t cooling = 0;
        int16_t roll_idx;

        for (roll_idx = 0; roll_idx < tier_sq + 1; ++roll_idx) {
          if (ovl12_random_in_range(0, 12 - tier_sq) == 0) {
            ++cooling;
          }
        }
        ovl12_current_native_nation->mission_pressure[nation_idx] =
            (int8_t)(ovl12_current_native_nation->mission_pressure[nation_idx] + (int8_t)cooling);
      }
    }
  }

  /* Evaluate European colony pressure & active mission influence. */
  pressure_nation = ovl_11_thunk_0316(ovl12_current_tribe_index, &pressure_score);
  mission_owner = (int16_t)(int8_t)ovl12_current_tribe->mission;
  if (mission_owner >= 0) {
    mission_owner &= 0x0F;
  }

  if (mission_owner >= 0 || pressure_nation >= 0) {
    capital_shift = ((ovl12_current_tribe->state & 4) != 0) ? 1 : 0;

    if (mission_owner >= 0) {
      int16_t mission_power = ((ovl12_current_tribe->mission & 0x10) != 0) ? 4 : 2;
      mission_power <<= capital_shift;

      if (ovl12_get_nation_bit_flag(mission_owner, 24) != 0) {
        mission_power <<= 1;
      }
      if (ovl12_get_nation_bit_flag(mission_owner, 23) != 0) {
        mission_power >>= 1;
      }

      ovl12_current_native_nation->mission_pressure[mission_owner] =
          (int8_t)(ovl12_current_native_nation->mission_pressure[mission_owner] + (int8_t)mission_power);

      ovl12_current_tribe->alarm[mission_owner] -= mission_power * 3;
      if (ovl12_current_tribe->alarm[mission_owner] < 0) {
        ovl12_current_tribe->alarm[mission_owner] = 0;
      }
    }

    if (pressure_nation >= 0) {
      int16_t alarm_gain = pressure_score << capital_shift;
      ovl12_current_native_nation->mission_pressure[pressure_nation] =
          (int8_t)(ovl12_current_native_nation->mission_pressure[pressure_nation] - (int8_t)alarm_gain);
      if (pressure_nation == mission_owner) {
        alarm_gain >>= 1;
      }
      alarm_gain += (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, pressure_nation) / 5;
      ovl12_current_tribe->alarm[pressure_nation] += alarm_gain;
    }

    if (mission_owner >= 0) {
      while (ovl12_current_native_nation->mission_pressure[mission_owner] >= 8) {
        ovl12_current_native_nation->mission_pressure[mission_owner] -= 8;
        trade_overlay_apply_credit((int16_t)current_colony_id, mission_owner, -1, 3);
      }
    }

    if (pressure_nation >= 0) {
      while (ovl12_current_native_nation->mission_pressure[pressure_nation] <= -8) {
        ovl12_current_native_nation->mission_pressure[pressure_nation] += 8;
        trade_overlay_apply_credit((int16_t)current_colony_id, pressure_nation, 1, 5);
      }
    }
  }

  for (nation_idx = 0; nation_idx < 4; ++nation_idx) {
    while (ovl12_current_native_nation->mission_pressure[nation_idx] >= 8) {
      ovl12_current_native_nation->mission_pressure[nation_idx] -= 8;
      trade_overlay_apply_credit((int16_t)current_colony_id, nation_idx, -1, 0);
    }
  }
}

/* =========================================================================
 * 8. ovl12_update_native_grudges (0000:1816)
 * ========================================================================= */
void ovl12_update_native_grudges(int16_t native_nation_index) {
  int16_t debug_trace = 0;
  int16_t idx;
  int16_t moved_any;

  ovl12_seed_rng(ovl12_rng_seed_word);
  ovl12_active_native_nation_plus4 = native_nation_index + 4;
  ovl12_colony_set_current(native_nation_index);
  draw_fill_offscreen(ovl12_native_banner_colors[native_nation_index]);

  /* During War of Independence, tribes with grudges may rally against the rebel player. */
  if ((ovl12_game_flags & 1) != 0 && (ovl12_current_native_nation->flags & 0x20) == 0) {
    int16_t tension = (int16_t)ovl12_get_2d_table_word(native_nation_index, display_lookup_primary_index);
    int16_t trigger_grudge = 0;

    if (tension >= 25 && tension >= ovl12_random_in_range(1, 400)) {
      trigger_grudge = 1;
    }
    if ((ovl12_current_native_nation->flags & 0x40) != 0) {
      trigger_grudge = 1;
    }

    if (trigger_grudge != 0 && ovl12_random_in_range(0, (5 - (int16_t)difficulty) << 1) == 0) {
      uint8_t v_count;
      int8_t capped_muskets;
      int8_t capped_horses;

      draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached((int16_t)current_colony_id_plus4));
      draw_related_18628(1, (uint16_t)ovl12_get_type_value_a_cached((int16_t)current_colony_id_plus4));
      ovl12_show_dialog_by_key("INDIANGRUDGE");

      trade_overlay_apply_credit((int16_t)current_colony_id, display_lookup_primary_index, 100, 0);
      trade_overlay_apply_credit((int16_t)current_colony_id, display_lookup_secondary_index, -100, 0);
      ovl_11_thunk_2398__far_1A1F_0398((int16_t)current_colony_id, display_lookup_primary_index);

      v_count = ovl12_native_village_count[current_colony_id];
      capped_muskets = ((int8_t)v_count > ovl12_current_native_nation->muskets_stock)
          ? ovl12_current_native_nation->muskets_stock
          : (int8_t)v_count;
      ovl12_current_native_nation->muskets_stock = (int8_t)(capped_muskets << 2);

      capped_horses = ((int8_t)v_count > ovl12_current_native_nation->horses_stock)
          ? ovl12_current_native_nation->horses_stock
          : (int8_t)v_count;
      ovl12_current_native_nation->horses_stock = capped_horses;
      ovl12_current_native_nation->horse_breeding_pts = (int16_t)((int16_t)capped_horses * 25);
      ovl12_current_native_nation->flags |= 0x20;
    }
  }

  if (ovl12_current_native_nation->muskets_stock < 0) {
    ovl12_current_native_nation->muskets_stock = 0;
  }

  /* Process village growth, spawning, and mission pressure for every village of this nation. */
  for (idx = 0; idx < (int16_t)tribe_count; ++idx) {
    if (ovl12_tribes[idx].nation == active_nation) {
      if (debug_trace != 0) {
        ovl12_debug_printf("village %d", idx);
      }
      ovl12_spawn_village_units(idx);
      select_music_for_state();
    }
  }

  /* Decay per-commodity trade balance toward zero. */
  for (idx = 0; idx < 16; ++idx) {
    int16_t bal = ovl12_current_native_nation->trade_balance[idx];
    int16_t decay = (int16_t)ovl12_current_native_nation->tech_level + 1;
    if (bal > 0) {
      bal -= decay;
      if (bal < 0) {
        bal = 0;
      }
      ovl12_current_native_nation->trade_balance[idx] = bal;
    } else if (bal < 0) {
      bal += decay;
      if (bal > 0) {
        bal = 0;
      }
      ovl12_current_native_nation->trade_balance[idx] = bal;
    }
  }

  if (debug_trace != 0) {
    ovl12_debug_printf("ovl08");
  }
  ovl_08_thunk_2270__far_1A1F_0270(native_nation_index);
  select_music_for_state();

  /* Breed horses. */
  if (ovl12_current_native_nation->horses_stock != 0) {
    int16_t max_pts = ((int16_t)ovl12_native_population[native_nation_index] + 25) << 1;
    int16_t pts = ovl12_current_native_nation->horse_breeding_pts + (int16_t)ovl12_current_native_nation->horses_stock;
    if (pts > max_pts) {
      pts = max_pts;
    }
    ovl12_current_native_nation->horse_breeding_pts = pts;
  }

  /* Reset per-turn move attempt counters for units of this nation. */
  for (idx = 0; idx < (int16_t)unit_count; ++idx) {
    if ((int16_t)(ovl12_units[idx].owner & 0x0F) == ovl12_active_native_nation_plus4) {
      ovl12_units[idx].aux_16 = 0;
    }
  }

  /* Run native unit movement passes until no unit can still act. */
  do {
    select_music_for_state();
    moved_any = 0;
    for (idx = 0; idx < (int16_t)unit_count && moved_any == 0; ++idx) {
      while (ovl12_check_unit_is_vulnerable(idx) != 0) {
        ++ovl12_units[idx].aux_16;
        if (ovl12_units[idx].aux_16 <= 20) {
          if (debug_trace != 0) {
            ovl12_debug_printf("unit %d (%d,%d)", idx, ovl12_units[idx].x, ovl12_units[idx].y);
          }
          ovl12_move_native_unit(idx);
          moved_any = 1;
        } else {
          ovl12_update_unit_field_02(idx);
          ovl12_units[idx].aux_16 = 0;
        }
      }
    }
  } while (moved_any != 0);

  if (debug_trace != 0) {
    ovl12_debug_printf("done");
  }
  ovl12_colony_set_current(native_nation_index);
}

/* =========================================================================
 * 9. ovl12_update_village_tile (0000:1B3A)
 * ========================================================================= */
void ovl12_update_village_tile(void) {
  int16_t nation_idx;
  int16_t visitor_nation;
  int16_t colony_idx;

  /* Clear per-turn raid status words for all 8 native nations x 4 European nations. */
  for (nation_idx = 0; nation_idx < 8; ++nation_idx) {
    for (visitor_nation = 0; visitor_nation < 4; ++visitor_nation) {
      ovl12_native_nations[nation_idx].raid_status[visitor_nation] = 0;
    }
  }

  /* Run the turn update for every surviving native nation. */
  for (nation_idx = 0; nation_idx < 8; ++nation_idx) {
    if ((ovl12_native_nations[nation_idx].flags & 0x80) == 0) {
      ovl12_update_native_grudges(nation_idx);
    }
  }

  /* Reclaim worked colony tiles from native land ownership if no village stands there. */
  for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
    int16_t col_owner;
    int16_t col_x;
    int16_t col_y;
    int16_t tile_count;
    int16_t tile_idx;

    ovl12_select_colony(colony_idx);
    col_owner = (int16_t)current_colony->nation;
    col_x = (int16_t)current_colony->x;
    col_y = (int16_t)current_colony->y;
    tile_count = (int16_t)colony_work_slot_count_by_tier[get_max_production_tier()];

    for (tile_idx = 0; tile_idx < tile_count; ++tile_idx) {
      int16_t tx = col_x + (int16_t)colony_x_coords[tile_idx];
      int16_t ty = col_y + (int16_t)colony_y_coords[tile_idx];
      int16_t tile_owner;

      if (current_colony->tiles[tile_idx] < 0) {
        continue;
      }
      tile_owner = (int16_t)ovl12_read_visitor_nibble_hi(tx, ty);
      if (tile_owner < 4 || tile_owner == col_owner) {
        continue;
      }
      if (ovl12_check_tile_has_tribe(tx, ty) >= 0) {
        continue;
      }
      ovl12_set_tile_visitor_nibble(tx, ty, col_owner);
    }
  }
}

/* =========================================================================
 * 10. ovl12_process_village_mission (0000:1C5A)
 * ========================================================================= */
void ovl12_process_village_mission(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  char text[40];
  int16_t original_nation = (int16_t)current_colony_id;
  int16_t original_village = ovl12_current_tribe_index;
  int16_t mission_count = 0;
  int16_t credit;
  int16_t village_idx;
  int16_t nearest_colony;
  int16_t tier;

  for (village_idx = 0; village_idx < (int16_t)tribe_count; ++village_idx) {
    ovl12_set_colony_by_route(village_idx);
    if ((int16_t)current_colony_id == original_nation &&
        (int16_t)(ovl12_current_tribe->mission & 0x0F) == nation_index) {
      ++mission_count;
    }
  }
  ovl12_set_colony_by_route(original_village);

  if (ovl12_get_nation_bit_flag(nation_index, 23) != 0) {
    mission_count <<= 1;
  }
  if (ovl12_get_nation_bit_flag(nation_index, 24) != 0) {
    mission_count >>= 1;
  }
  if (ovl12_get_nation_bit_flag(nation_index, 16) != 0) {
    mission_count >>= 1;
  }
  if (nation_index == 1) {
    mission_count >>= 1;
  }

  tier = ovl12_get_percent_tier((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index));
  switch (tier) {
    case 0:
      credit = (mission_count << 3) - 25;
      break;
    case 1:
      credit = (mission_count << 3) - 15;
      break;
    case 2:
      credit = (mission_count << 3) - 10;
      break;
    default:
      credit = (mission_count << 3) - 5;
      break;
  }

  if ((ovl12_current_tribe->state & 4) != 0) {
    if (credit > 0) {
      credit += 8;
    } else if (credit < 0) {
      credit -= 8;
    }
  }

  ovl12_strcpy(text, "MISSION0");
  if (credit >= -5 && tier < 1) {
    tier = 1;
  }
  if (credit > 0 && tier < 2) {
    tier = 2;
  }
  if (credit >= 10) {
    tier = 3;
  }
  text[7] = (char)(text[7] + (char)tier);

  nearest_colony = ovl12_find_nearest_colony(
      (int16_t)ovl12_current_tribe->x,
      (int16_t)ovl12_current_tribe->y,
      nation_index,
      -1);

  turn_overlay_set_nation_palette(0, (int16_t)ovl12_mission_nation_str_ids[nation_index]);
  if (nearest_colony >= 0) {
    ovl_23_thunk_0416(1, Colony[nearest_colony].name);
  } else {
    turn_overlay_set_nation_palette(1, (int16_t)ovl12_mission_fallback_str_ids[nation_index]);
  }
  turn_overlay_set_nation_palette(2, (int16_t)ovl12_mission_season_str_ids[autumn]);

  ovl12_dialog_num_0 = (int32_t)year;
  draw_related_18628(3, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));

  if (nation_index < 4 && Player[nation_index].control == 0) {
    decode_sound_flags(0x8024);
    ovl12_show_status_text(text, 4);
  }

  ovl12_current_tribe->mission = (uint8_t)nation_index;
  if (ovl12_units[unit_index].profession == 24 || ovl12_get_nation_bit_flag(nation_index, 22) != 0) {
    ovl12_current_tribe->mission |= 0x10;
  }

  ovl12_remove_unit(unit_index);
  trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, credit, 0);
}

/* =========================================================================
 * 11. ovl12_process_mission_heresy (0000:1EC4)
 * ========================================================================= */
void ovl12_process_mission_heresy(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t defender_nation = (int16_t)(ovl12_current_tribe->mission & 0x0F);
  int16_t original_village = ovl12_current_tribe_index;
  int16_t defender_weight = 0;
  int16_t attacker_weight = 0;
  int16_t defender_credit = 0;
  int16_t attacker_credit = 0;
  int16_t village_idx;
  int16_t attacker_is_jesuit;
  int16_t defender_is_jesuit;
  int16_t is_capital;

  for (village_idx = 0; village_idx < (int16_t)tribe_count; ++village_idx) {
    int16_t village_score = 0;
    int16_t pressure_score = 0;
    int16_t pressure_nation;

    ovl12_set_colony_by_route(village_idx);
    if ((int16_t)ovl12_current_tribe->nation != tribe_nation) {
      continue;
    }

    pressure_nation = ovl_11_thunk_0316(village_idx, &pressure_score);
    if (pressure_nation == defender_nation) {
      attacker_weight += pressure_score;
    } else if (pressure_nation == nation_index) {
      defender_weight += pressure_score;
    } else {
      village_score += pressure_score;
    }

    if ((int8_t)ovl12_current_tribe->mission >= 0) {
      int16_t m_owner = (int16_t)(ovl12_current_tribe->mission & 0x0F);
      int16_t m_jesuit = (int16_t)(ovl12_current_tribe->mission & 0x10);
      (void)m_owner;
      village_score += (int16_t)ovl12_current_tribe->population;
      if (m_jesuit != 0) {
        village_score <<= 1;
      }
      if ((ovl12_current_tribe->state & 4) != 0) {
        village_score <<= 1;
      }
      if (defender_nation == nation_index) {
        defender_weight += village_score;
      } else if (nation_index == m_owner) {
        attacker_weight += village_score;
      } else {
        attacker_credit += village_score;
        defender_credit += village_score;
      }
    }
  }

  ovl12_set_colony_by_route(original_village);

  attacker_is_jesuit = (ovl12_units[unit_index].profession == 3) ? 1 : 0;
  defender_is_jesuit = (ovl12_current_tribe->mission & 0x10) ? 1 : 0;
  is_capital = (ovl12_current_tribe->state & 4) ? 1 : 0;

  attacker_weight += (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, defender_nation) << (is_capital ? 4 : 0);
  defender_weight += (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index) >> (is_capital ? 0 : 1);

  attacker_credit += ovl12_get_percent_tier(defender_weight) + 1;
  defender_credit += ovl12_get_percent_tier(attacker_weight) + 1;

  if (is_capital != 0) {
    attacker_weight += ovl12_random_in_range(1, 20);
    defender_weight += ovl12_random_in_range(1, 20);
    defender_credit <<= 1;
    attacker_credit <<= 1;
  }
  if (attacker_is_jesuit != 0) {
    attacker_weight <<= 1;
    defender_credit <<= 1;
  }
  if (defender_is_jesuit != 0) {
    defender_weight <<= 1;
    attacker_credit <<= 1;
  }

  draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
  draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(defender_nation));
  draw_related_18628(2, (uint16_t)ovl12_get_type_value_b_cached((int16_t)current_colony_id_plus4));

  if (ovl12_random_in_range(1, defender_weight + attacker_weight) <= attacker_weight) {
    decode_sound_flags(0x8024);
    ovl12_show_status_text("HERESY1", 4); /* DS:0x153B */
    ovl12_current_tribe->mission = (uint8_t)(nation_index | (attacker_is_jesuit ? 0x10 : 0));
    attacker_credit = -attacker_credit;
  } else {
    decode_sound_flags(83);
    ovl12_show_status_text("HERESY2", 4); /* DS:0x1543 */
    defender_credit = -defender_credit;
  }

  ovl12_remove_unit(unit_index);
  trade_overlay_apply_credit((int16_t)current_colony_id, defender_nation, defender_credit, 0);
  trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, attacker_credit, 0);
}

/* =========================================================================
 * 12. ovl12_evaluate_native_trade (0000:2154)
 * ========================================================================= */
void ovl12_evaluate_native_trade(void) {
  uint8_t blocked_grid[25];
  int16_t i;
  int16_t col_idx;
  int16_t tx;
  int16_t ty;
  int16_t silver_sites = 0;
  int16_t ore_sites = 0;
  int16_t boreal_forest_score = 0;
  int16_t temperate_forest_score = 0;
  int16_t cold_factor = 0;
  int16_t warm_factor = 0;
  int16_t food_terrain_score = 0;
  int16_t sugar_score = 0;
  int16_t ocean_accum = 0;
  int16_t cotton_score = 0;
  int16_t tobacco_score = 0;
  int16_t ore_terrain_score = 0;
  int16_t pop_plus1;
  int16_t pop_sq;
  int16_t tech_level;

  for (i = 0; i < 25; ++i) {
    blocked_grid[i] = 0;
  }

  /* Mark tiles in the 5x5 neighborhood already claimed/worked by European colonies. */
  for (col_idx = 0; col_idx < (int16_t)colony_count; ++col_idx) {
    int16_t gy;
    int16_t gx;
    ovl12_select_colony(col_idx);
    for (gy = 0; gy < 5; ++gy) {
      for (gx = 0; gx < 5; ++gx) {
        int16_t rel_y = (int16_t)ovl12_current_tribe->y - (int16_t)current_colony->y + gy;
        int16_t rel_x = (int16_t)ovl12_current_tribe->x - (int16_t)current_colony->x + gx;
        if (ovl12_check_bounds_2d(rel_x - 2, rel_y - 2) == 0) {
          continue;
        }
        if (rel_x < 0 || rel_x >= 5 || rel_y < 0 || rel_y >= 5) {
          continue;
        }
        if (gx != 2 || gy != 2) {
          if (ovl12_get_colony_field_70(gx, gy) < 0) {
            continue;
          }
        }
        blocked_grid[gy * 5 + gx] = 1;
      }
    }
  }

  /* Scan unblocked tiles in the 5x5 grid around the village. */
  for (ty = (int16_t)ovl12_current_tribe->y - 2; ty <= (int16_t)ovl12_current_tribe->y + 2; ++ty) {
    for (tx = (int16_t)ovl12_current_tribe->x - 2; tx <= (int16_t)ovl12_current_tribe->x + 2; ++tx) {
      int16_t gx;
      int16_t gy;
      int16_t terrain;

      if (ovl12_check_bounds_2d(tx, ty) == 0) {
        continue;
      }
      gy = (ty - (int16_t)ovl12_current_tribe->y) + 2;
      gx = (tx - (int16_t)ovl12_current_tribe->x) + 2;
      if (blocked_grid[gy * 5 + gx] != 0) {
        continue;
      }

      terrain = ovl12_get_terrain_type_ex(tx, ty);
      if (terrain == 27) {
        ++silver_sites;
      }
      if (terrain == 28) {
        ++ore_sites;
      }
      if (terrain == 24) {
        cold_factor += 4;
      }

      if ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24)) {
        int16_t base_t = (terrain < 16) ? (terrain - 8) : (terrain - 16);
        ++food_terrain_score;
        if (base_t < 3) {
          ++boreal_forest_score;
          cold_factor += 2;
        } else {
          ++temperate_forest_score;
          ++warm_factor;
          if (base_t == 5) {
            sugar_score += 2;
          }
          if (base_t == 4) {
            tobacco_score += 2;
          }
          if (base_t == 3) {
            cotton_score += 2;
          }
        }
      } else if (terrain == 25 || terrain == 26) {
        ocean_accum += (int16_t)ovl12_current_native_nation->tech_level + 1;
        while (ocean_accum >= 3) {
          food_terrain_score += 2;
          ocean_accum -= 3;
        }
      } else if (terrain < 8) {
        if (terrain == 5) {
          sugar_score += 4;
        }
        if (terrain == 7) {
          sugar_score += 2;
        }
        if (terrain == 4) {
          tobacco_score += 4;
        }
        if (terrain == 6) {
          tobacco_score += 2;
        }
        if (terrain == 3) {
          cotton_score += 4;
        }
        if (terrain == 0) {
          ore_terrain_score += 2;
        }
        if (terrain == 2) {
          ++cotton_score;
          food_terrain_score += 2;
        }
        if (terrain > 1) {
          food_terrain_score += 2;
          if (terrain < 6) {
            ++food_terrain_score;
            if ((terrain & 4) == 0) {
              cold_factor += 2;
            } else {
              warm_factor += 2;
            }
          } else {
            ++ore_terrain_score;
          }
        } else if (terrain == 1) {
          warm_factor += 4;
        } else if (terrain == 0) {
          cold_factor += 3;
        }
      }
    }
  }

  pop_plus1 = (int16_t)ovl12_current_tribe->population + 1;
  pop_sq = pop_plus1 * pop_plus1;

  for (i = 0; i < 16; ++i) {
    ovl12_trade_buy_demand[i] = 0;
    ovl12_trade_sell_supply[i] = 0;
  }

  tech_level = (int16_t)ovl12_current_native_nation->tech_level;

  /* Food supply & demand. */
  ovl12_trade_sell_supply[CARGO_FOOD] += (int16_t)(((tech_level + pop_plus1) * food_terrain_score) / (7 - tech_level));
  ovl12_trade_buy_demand[CARGO_FOOD] = (int16_t)((pop_sq << 2) >> ((tech_level > 1) ? 1 : 0));

  /* Silver and Ore supply (for agrarian+ nations). */
  if (tech_level >= 1) {
    if (tech_level >= 2) {
      int16_t v_cnt = (int16_t)ovl12_native_village_count[current_colony_id];
      int16_t silver_bonus;
      if (v_cnt < 1) {
        v_cnt = 1;
      }
      ovl12_trade_sell_supply[CARGO_SILVER] = (int16_t)(ovl12_current_native_nation->silver_reserve / v_cnt);
      silver_bonus = silver_sites << 2;
      if (tech_level > 2) {
        silver_bonus <<= 1;
      }
      ovl12_trade_sell_supply[CARGO_SILVER] += silver_bonus;
    }
    ovl12_trade_sell_supply[CARGO_ORE] += (ore_sites << 1) + silver_sites + ore_terrain_score;
  }

  /* Furs & Coats. */
  ovl12_trade_sell_supply[CARGO_FURS] += (int16_t)(((boreal_forest_score << 1) + (temperate_forest_score >> 1)) / (tech_level + 1));
  ovl12_trade_sell_supply[CARGO_COATS] = (int16_t)((((ovl12_trade_sell_supply[CARGO_FURS] + tech_level) << 1) / 4) << 1);

  /* Tobacco & Sugar supply. */
  ovl12_trade_sell_supply[CARGO_TOBACCO] += tobacco_score;
  ovl12_trade_sell_supply[CARGO_SUGAR] += sugar_score;

  /* Cloth demand, Cotton supply, Cloth supply, Cotton demand. */
  ovl12_trade_buy_demand[CARGO_CLOTH] = (int16_t)((tech_level + pop_plus1) * pop_plus1 + (warm_factor >> 1) + cold_factor);
  ovl12_trade_sell_supply[CARGO_COTTON] += cotton_score;
  ovl12_trade_sell_supply[CARGO_CLOTH] = (int16_t)((((tech_level + ovl12_trade_sell_supply[CARGO_COTTON]) << 1) / 4) << 1);
  ovl12_trade_buy_demand[CARGO_COTTON] = ovl12_trade_sell_supply[CARGO_CLOTH] + warm_factor;

  /* Tobacco, Cigars, Coats, Rum, Trade Goods, Tools, Muskets, Horses demands & supplies. */
  ovl12_trade_buy_demand[CARGO_TOBACCO] = (int16_t)((6 - tech_level) * pop_plus1 + (cold_factor << 1) + 5);
  ovl12_trade_buy_demand[CARGO_CIGARS] = (int16_t)(((pop_plus1 << 1) - tech_level + 7) << 1);
  ovl12_trade_buy_demand[CARGO_COATS] = (int16_t)((cold_factor << 3) + ovl12_trade_sell_supply[CARGO_FURS]);
  ovl12_trade_buy_demand[CARGO_RUM] = (int16_t)(((((tech_level << 1) + pop_plus1) << 1) + warm_factor) << 1);
  ovl12_trade_buy_demand[CARGO_GOODS] = (int16_t)((tech_level + 2) * (pop_plus1 + 3) + 8);
  ovl12_trade_buy_demand[CARGO_TOOLS] = (int16_t)((tech_level * pop_plus1) << ((cold_factor >> 1) + 1));
  ovl12_trade_buy_demand[CARGO_MUSKETS] = (int16_t)((7 - (int16_t)ovl12_current_native_nation->muskets_stock - tech_level) << 2);

  {
    int16_t horse_div = ((int16_t)ovl12_native_village_count[current_colony_id] >> 1) + 1;
    ovl12_trade_sell_supply[CARGO_HORSES] = (int16_t)(ovl12_current_native_nation->horse_breeding_pts / horse_div);
  }
  ovl12_trade_buy_demand[CARGO_HORSES] = (int16_t)((9 - (int16_t)ovl12_current_native_nation->horses_stock - tech_level) << 2);
  ovl12_trade_sell_supply[CARGO_MUSKETS] = 0;

  /* Clamp buy demands to [0, 50]. */
  for (i = 0; i < 16; ++i) {
    ovl12_trade_buy_demand[i] = ovl12_clamp_value(ovl12_trade_buy_demand[i], 0, 50);
  }

  /* Capital village multipliers. */
  if ((ovl12_current_tribe->state & 4) != 0) {
    for (i = 0; i <= 7; ++i) {
      ovl12_trade_buy_demand[i] <<= 1;
    }
    for (i = 13; i <= 15; ++i) {
      ovl12_trade_buy_demand[i] += ovl12_trade_buy_demand[i] >> 1;
    }
    for (i = 7; i < 16; ++i) {
      ovl12_trade_sell_supply[i] <<= 1;
    }
  }

  /* Adjust supply & demand by historical trade balance and cross-dampen. */
  for (i = 0; i < 16; ++i) {
    int16_t orig_sell = ovl12_trade_sell_supply[i];
    int16_t orig_buy = ovl12_trade_buy_demand[i];
    int16_t bal = ovl12_current_native_nation->trade_balance[i];
    int16_t cur_sell;
    int16_t min_val;

    if (bal > 0) {
      ovl12_trade_buy_demand[i] = (int16_t)(orig_buy + (((-50 - bal) / 100) << 1));
    } else if (bal < 0) {
      ovl12_trade_sell_supply[i] = (int16_t)(ovl12_trade_sell_supply[i] + (((bal + 50) / 100) << 1));
    }

    if ((ovl12_debug_flags & 4) != 0 &&
        (ovl12_trade_sell_supply[i] != 0 || ovl12_trade_buy_demand[i] != 0)) {
      char dbg_buf[64];
      ovl12_sprintf(
          dbg_buf,
          "%s %d %d",
          find_nth_string_in_buf(ovl12_cargo_name_str_ids[i]),
          (int)ovl12_trade_sell_supply[i],
          (int)ovl12_trade_buy_demand[i]);
      ovl12_draw_colored_text(dbg_buf, 1, (int16_t)((i + 1) << 3), 15);
    }

    cur_sell = ovl12_trade_sell_supply[i];
    ovl12_trade_sell_supply[i] -= ovl12_trade_buy_demand[i] >> 1;
    min_val = (orig_sell > 0) ? 1 : 0;
    if (ovl12_trade_sell_supply[i] < min_val) {
      ovl12_trade_sell_supply[i] = min_val;
    }

    ovl12_trade_buy_demand[i] -= cur_sell >> 1;
    min_val = (orig_buy > 0) ? 1 : 0;
    if (ovl12_trade_buy_demand[i] < min_val) {
      ovl12_trade_buy_demand[i] = min_val;
    }
  }

  if ((ovl12_debug_flags & 4) != 0) {
    ovl12_restore_draw_clip(0, 0, 200, 320, 0);
    read_key();
  }
}

/* =========================================================================
 * 13. ovl12_trade_with_village (0000:2820)
 * ========================================================================= */
void ovl12_trade_with_village(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation) {
  uint8_t sorted_buy_idx[16];
  uint8_t sorted_sell_idx[16];
  int16_t offer_slot[3];
  int16_t cargo_type = -1;
  int16_t allow_buy_phase = 1;
  int16_t is_human;
  int16_t i;
  int16_t hold_slot = 0;
  int16_t cargo_amount = 0;
  int16_t tension;
  int16_t orig_food_supply;

  (void)village_index;

  is_human = (nation_index >= 0 && nation_index < 4 && Player[nation_index].control == 0) ? 1 : 0;

  if (is_human != 0 && ovl12_random_in_range(0, 3) == 0) {
    ovl12_set_music_track(5);
    if (current_colony_id == 0) {
      ovl12_set_music_track(7);
    }
    if (current_colony_id == 1) {
      ovl12_set_music_track(6);
    }
  }

  if (ovl12_units[unit_index].type < 13 || ovl12_units[unit_index].type > 18) {
    ovl12_units[unit_index].cargo_hold_4 = 0;
  }

  for (i = 0; i < 16; ++i) {
    sorted_buy_idx[i] = (uint8_t)i;
    sorted_sell_idx[i] = (uint8_t)i;
  }

  ovl12_seed_rng(ovl12_rng_seed_word);
  ovl12_evaluate_native_trade();

  orig_food_supply = ovl12_trade_sell_supply[CARGO_FOOD];
  ovl12_trade_sell_supply[CARGO_FOOD] = 0;
  if (orig_food_supply > ovl12_trade_sell_supply[CARGO_GOODS]) {
    ovl12_trade_buy_demand[CARGO_FOOD] = 0;
  }

  ovl12_sorted_insert_words(16, ovl12_trade_sell_supply, sorted_sell_idx);
  for (i = 1; i <= 3; ++i) {
    int16_t idx = (int16_t)sorted_sell_idx[16 - i];
    ovl12_trade_buy_demand[idx] = 0;
    if (idx == 0) {
      sorted_sell_idx[16 - i] = CARGO_COATS;
    }
  }

  /* Negative nation_index means caller only wanted supply/demand evaluated. */
  if (nation_index < 0) {
    return;
  }

  /* ---- Phase 1: Selling European cargo to the village ---- */
  if (ovl12_units[unit_index].holds_occupied != 0) {
    hold_slot = 0;
    if (ovl12_units[unit_index].holds_occupied > 1) {
      if (is_human == 0) {
        hold_slot = ovl12_random_in_range(0, (int16_t)ovl12_units[unit_index].holds_occupied - 1);
      } else {
        struct Ovl12MenuDialog *dlg = ovl12_menu_open("GAME", "TRADEWHICH", 0);
        int16_t choice;
        if (dlg == (struct Ovl12MenuDialog *)0) {
          goto clamp_alarm_and_exit;
        }
        for (i = 0; i < (int16_t)ovl12_units[unit_index].holds_occupied; ++i) {
          char item_buf[40];
          cargo_type = ovl12_get_sorted_pos(unit_index, i);
          cargo_amount = (int16_t)ovl12_get_nibble(unit_index, i);
          ovl12_format_word_into_buffer(cargo_amount, item_buf, 10);
          ovl12_append_space(item_buf);
          ovl12_append_string_id(item_buf, ovl12_cargo_name_str_ids[cargo_type]);
          ovl12_menu_add_item(dlg, (const uint8_t *)item_buf, i + 1);
        }
        ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_str_id_trade_none), 99);
        choice = ovl12_menu_run(dlg);
        ovl12_menu_close(dlg);
        if (choice == 0 || choice == 99) {
          goto clamp_alarm_and_exit;
        }
        hold_slot = choice - 1;
      }
    }
    cargo_type = ovl12_get_sorted_pos(unit_index, hold_slot);
    cargo_amount = (int16_t)ovl12_get_nibble(unit_index, hold_slot);
  }

  tension = (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index);

  if (cargo_type >= 0) {
    if (is_human != 0) {
      if ((int16_t)ovl12_current_tribe->last_cargo_bought == cargo_type ||
          (int16_t)ovl12_current_tribe->last_cargo_sold == cargo_type ||
          ovl12_trade_buy_demand[cargo_type] == 0) {
        turn_overlay_set_nation_palette(0, (int16_t)ovl12_cargo_name_str_ids[cargo_type]);
        if (ovl12_current_tribe->last_cargo_bought >= 0) {
          ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_bought] = 0;
        }
        if (ovl12_current_tribe->last_cargo_sold >= 0) {
          ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_sold] = 0;
        }
        ovl12_sorted_insert_words(16, ovl12_trade_buy_demand, sorted_buy_idx);
        turn_overlay_set_nation_palette(1, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[15]]);
        turn_overlay_set_nation_palette(2, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[14]]);
        turn_overlay_set_nation_palette(3, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[13]]);
        ovl12_show_native_dialog("BADCARGO", (int16_t)current_colony_id);
        goto clamp_alarm_and_exit;
      }
      if ((int16_t)ovl12_current_tribe->haggle_lockout_cargo == cargo_type) {
        turn_overlay_set_nation_palette(0, (int16_t)ovl12_cargo_name_str_ids[cargo_type]);
        ovl12_show_native_dialog("BADHAGGLE1", (int16_t)current_colony_id);
        goto clamp_alarm_and_exit;
      }
    }

    {
      int16_t rand_bonus = ovl12_random_in_range(1, 5);
      int16_t base_rate = (cargo_type > 8) ? 7 : 6;
      int16_t tension_penalty;
      int16_t unit_price;
      int16_t offer_gold;
      int16_t mood_idx;
      int16_t patience;
      int16_t gift_scale = cargo_amount;
      int16_t ask_more_gold;
      int16_t haggle_round = 0;
      int16_t repeat_haggle;
      char dlg_key[16];

      if (cargo_type == CARGO_GOODS) {
        base_rate -= ovl12_random_in_range(0, 7);
      }
      if (cargo_type == CARGO_MUSKETS) {
        base_rate += 12 - (int16_t)ovl12_current_native_nation->muskets_stock;
      }
      if (cargo_type == CARGO_HORSES) {
        base_rate += 10 - (int16_t)ovl12_current_native_nation->horses_stock;
      }
      if (cargo_type == CARGO_TOOLS) {
        ++base_rate;
      }

      tension_penalty = ovl12_get_percent_tier(tension) << 1;
      if (cargo_type == CARGO_MUSKETS || cargo_type == CARGO_HORSES) {
        tension_penalty = 0;
      }
      if (ovl12_trade_buy_demand[cargo_type] >= 20) {
        tension_penalty >>= 1;
      }

      unit_price = (base_rate - (int16_t)difficulty - tension_penalty + rand_bonus + 4) << 1;
      {
        int16_t weighted = (int16_t)(unit_price * ovl12_trade_buy_demand[cargo_type]);
        int32_t total;
        if (weighted < 0) {
          weighted = 0;
        }
        total = (int32_t)(weighted + rand_bonus * 5) * (int32_t)cargo_amount;
        offer_gold = (int16_t)((total / 100) / 2);
        if (offer_gold < 1) {
          offer_gold = 1;
        }
      }

      {
        int16_t desire_raw = ovl12_trade_buy_demand[cargo_type] - tension_penalty + 4;
        mood_idx = desire_raw / 10;
        if (mood_idx > 3) {
          mood_idx = 3;
        }
        if (mood_idx < 0) {
          mood_idx = 0;
        }
        patience = ovl12_random_in_range(0, 1) + (desire_raw >> 2);
      }

      ask_more_gold = ((ovl12_trade_buy_demand[cargo_type] + 1) << 2) + offer_gold;

      turn_overlay_set_nation_palette(0, (int16_t)ovl12_trade_mood_str_ids[mood_idx]);
      turn_overlay_set_nation_palette(1, (int16_t)ovl12_cargo_name_str_ids[cargo_type]);
      ovl12_strcpy(dlg_key, "TRADE0");

      do {
        int16_t choice;
        repeat_haggle = 0;
        ovl12_dialog_num_0 = (int32_t)offer_gold;
        ovl12_dialog_num_1 = (int32_t)ask_more_gold;
        dlg_key[5] = (char)('0' + haggle_round);

        if (is_human != 0) {
          choice = ovl12_show_native_dialog(dlg_key, (int16_t)current_colony_id);
        } else {
          choice = (tension >= 50) ? 3 : 1;
        }

        if (choice == 1) {
          /* Accept offer and sell cargo. */
          ovl12_sorted_list_reindex(unit_index, hold_slot);
          ovl12_nations[nation_index].treasury += (int32_t)offer_gold;
          ovl12_current_native_nation->trade_balance[cargo_type] += nibble_table_base;
          ovl12_current_tribe->haggle_lockout_cargo = -1;

          if (patience > 0) {
            trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, (int16_t)-(patience << 1), 0);
            ovl12_current_tribe->alarm[nation_index] -= nibble_table_base;
            if (ovl12_current_tribe->alarm[nation_index] < 0) {
              ovl12_current_tribe->alarm[nation_index] = 0;
            }
            if (nibble_table_base == 100) {
              ovl12_current_tribe->alarm[nation_index] = 0;
            }
          }

          if (unit_index == 15 || unit_index == 8) {
            ovl12_current_tribe->last_cargo_bought = -1;
          } else {
            ovl12_current_tribe->last_cargo_bought = (int8_t)cargo_type;
          }

          if (cargo_type == CARGO_MUSKETS) {
            if (cargo_amount >= 25) {
              ++ovl12_current_native_nation->muskets_stock;
            }
            if (cargo_amount >= 50) {
              ++ovl12_current_native_nation->muskets_stock;
            }
          }
          if (cargo_type == CARGO_HORSES) {
            ovl12_current_native_nation->horse_breeding_pts += cargo_amount >> 2;
            if (cargo_amount >= 25) {
              ++ovl12_current_native_nation->horses_stock;
            }
            if (cargo_amount >= 50) {
              ++ovl12_current_native_nation->horses_stock;
            }
          }
        } else if (choice == 2) {
          /* Haggle for a higher price. */
          gift_scale >>= 1;
          if (patience > 0 && ovl12_random_in_range(1, patience << 3) > (int16_t)difficulty) {
            int16_t demand = ovl12_trade_buy_demand[cargo_type];
            int16_t bump = ovl12_random_in_range((demand >> 1) + 1, (demand << 1) + 1);
            --patience;
            bump = (int16_t)(((int32_t)bump * (int32_t)cargo_amount) / 100);
            if (bump < 1) {
              bump = 1;
            }
            offer_gold += bump;
            if (offer_gold >= ask_more_gold) {
              ask_more_gold = offer_gold + 10;
            }
            haggle_round = 1;
            repeat_haggle = 1;
          } else {
            ovl12_current_tribe->haggle_lockout_cargo = (int8_t)cargo_type;
            trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, (tension_penalty >> 1) + 1, 0);
            if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x40) != 0) {
              ovl12_show_native_dialog("BADHAGGLE2", (int16_t)current_colony_id); /* DS:0x157C */
            }
            allow_buy_phase = 0;
          }
        } else if (choice == 3) {
          /* Offer cargo as a gift (only allowed on initial offer round). */
          if (haggle_round != 0) {
            allow_buy_phase = 0;
          } else {
            ovl12_sorted_list_reindex(unit_index, hold_slot);
            ovl12_current_tribe->haggle_lockout_cargo = -1;
            if (unit_index == 15 || unit_index == 8) {
              ovl12_current_tribe->last_cargo_bought = -1;
            } else {
              ovl12_current_tribe->last_cargo_bought = (int8_t)cargo_type;
            }

            if (patience >= 0) {
              ++patience;
              trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, (int16_t)-(patience << 2), 0);
              ovl12_current_tribe->alarm[nation_index] -= nibble_table_base << 1;
              if (ovl12_current_tribe->alarm[nation_index] < 0) {
                ovl12_current_tribe->alarm[nation_index] = 0;
              }
              if (nibble_table_base == 100) {
                ovl12_current_tribe->alarm[nation_index] = 0;
              }
            }
            if (cargo_type == CARGO_MUSKETS) {
              ++ovl12_current_native_nation->muskets_stock;
            }
            if (cargo_type == CARGO_HORSES) {
              ovl12_current_native_nation->horse_breeding_pts += nibble_table_base >> 2;
              ++ovl12_current_native_nation->horses_stock;
            }
          }
        } else {
          allow_buy_phase = 0;
        }
      } while (repeat_haggle != 0);
    }
  }

  /* ---- Phase 2: Buying native goods from the village ---- */
  {
    uint8_t utype = ovl12_units[unit_index].type;
    int16_t free_holds = (int16_t)ovl12_unit_types[utype].cargo_capacity - (int16_t)ovl12_units[unit_index].holds_occupied;
    if (free_holds < 1) {
      allow_buy_phase = 0;
    }
  }
  if (allow_buy_phase == 0) {
    goto clamp_alarm_and_exit;
  }

  if (ovl12_current_tribe->last_cargo_bought >= 0) {
    ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_bought] = 0;
  }
  if (ovl12_current_tribe->last_cargo_sold >= 0) {
    ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_sold] = 0;
  }
  ovl12_sorted_insert_words(16, ovl12_trade_buy_demand, sorted_buy_idx);

  if ((int16_t)sorted_buy_idx[15] != cargo_type && (int16_t)sorted_buy_idx[14] != cargo_type) {
    turn_overlay_set_nation_palette(0, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[15]]);
    turn_overlay_set_nation_palette(1, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[14]]);
    turn_overlay_set_nation_palette(2, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[13]]);
    if (is_human != 0) {
      ovl12_show_native_dialog("DEMAND", (int16_t)current_colony_id); /* DS:0x1587 */
    }
  }

  if (is_human != 0 && (uint8_t)ovl12_current_tribe->haggle_lockout_cargo == 0xFE) {
    ovl12_show_native_dialog("BADHAGGLE3", (int16_t)current_colony_id);
    goto clamp_alarm_and_exit;
  }

  if (cargo_type < 0) {
    if (is_human != 0) {
      ovl12_show_native_dialog("DEFICIT", (int16_t)current_colony_id);
    }
    goto clamp_alarm_and_exit;
  }

  /* Pick top 3 tradable goods the village has for sale. */
  {
    int16_t offered_count = 0;
    int16_t choice;
    int16_t chosen_sorted_idx;
    int16_t buy_price;
    int16_t haggle_round = 0;
    int16_t repeat_haggle;
    char dlg_key[16];

    for (i = 0; i < 16 && offered_count < 3; ++i) {
      int16_t cand = (int16_t)sorted_sell_idx[15 - i];
      if (cand == CARGO_MUSKETS || cand == CARGO_FOOD || cand == CARGO_TOOLS || cand == CARGO_GOODS) {
        continue;
      }
      turn_overlay_set_nation_palette(offered_count, (int16_t)ovl12_cargo_name_str_ids[cand]);
      offer_slot[offered_count] = 15 - i;
      ++offered_count;
    }

    if (is_human != 0) {
      choice = ovl12_show_native_dialog("BUYWHICH", (int16_t)current_colony_id); /* DS:0x15A0 */
    } else {
      int16_t best_price = -9999;
      choice = 1;
      for (i = 0; i < offered_count; ++i) {
        int16_t cand = (int16_t)sorted_sell_idx[offer_slot[i]];
        int16_t mkt_price = (int16_t)ovl12_cargo_market_prices[nation_index][cand];
        if (mkt_price > best_price) {
          best_price = mkt_price;
          choice = i + 1;
        }
      }
    }

    if (choice < 1 || choice > 3) {
      goto clamp_alarm_and_exit;
    }

    chosen_sorted_idx = offer_slot[choice - 1];
    cargo_type = (int16_t)sorted_sell_idx[chosen_sorted_idx];

    if (ovl12_units[unit_index].type >= 13 && ovl12_units[unit_index].type <= 18) {
      nibble_table_base >>= 2;
    }

    buy_price = 200;
    if (cargo_type >= 8) {
      buy_price = (8 - (int16_t)ovl12_current_native_nation->tech_level) * 50;
    }
    if (cargo_type >= 7) {
      buy_price += (int16_t)ovl12_cargo_market_prices[nation_index][cargo_type] * (((int16_t)difficulty << 1) + 15);
    }

    buy_price += ovl12_random_in_range(0, buy_price);
    buy_price -= ovl12_trade_sell_supply[chosen_sorted_idx] << 2;
    buy_price += (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index) << 2;
    buy_price = (int16_t)(((int32_t)nibble_table_base * (int32_t)buy_price) / 100);
    buy_price += ((int16_t)difficulty + ovl12_random_in_range(0, 2)) * 10;
    if (buy_price < 50) {
      buy_price = 50;
    }

    turn_overlay_set_nation_palette(0, (int16_t)ovl12_cargo_name_str_ids[cargo_type]);
    ovl12_dialog_num_2 = (int32_t)nibble_table_base;
    ovl12_set_dialog_number(3, ovl12_nations[nation_index].treasury);
    if (ovl12_units[unit_index].type >= 13 && ovl12_units[unit_index].type <= 18) {
      turn_overlay_set_nation_palette(1, (int16_t)ovl12_str_id_ship_hold);
    } else {
      turn_overlay_set_nation_palette(1, (int16_t)ovl12_str_id_wagon_hold);
    }

    ovl12_strcpy(dlg_key, "BUY0");
    haggle_round = 0;

    do {
      int16_t counter_offer = buy_price >> 1;
      int16_t discount_step = buy_price >> 2;
      int16_t buy_choice = 1;

      repeat_haggle = 0;
      if (counter_offer < 10) {
        counter_offer = 10;
      }
      if (discount_step < 1) {
        discount_step = 1;
      }

      ovl12_dialog_num_0 = (int32_t)buy_price;
      ovl12_dialog_num_1 = (int32_t)counter_offer;
      dlg_key[3] = (char)('0' + haggle_round);

      if (is_human != 0) {
        buy_choice = ovl12_show_native_dialog(dlg_key, (int16_t)current_colony_id);
      }

      if (buy_choice == 1) {
        if (ovl12_nations[nation_index].treasury >= (int32_t)buy_price) {
          int16_t goodwill;
          ovl12_nations[nation_index].treasury -= (int32_t)buy_price;
          ovl12_current_tribe->last_cargo_sold = (cargo_type == CARGO_RUM) ? -1 : (int8_t)cargo_type;
          ovl12_current_native_nation->trade_balance[cargo_type] -= nibble_table_base;
          ovl12_distribute_cargo_to_unit(unit_index, cargo_type, nibble_table_base);
          goodwill = ovl12_random_in_range(0, (buy_price / 25) + 1);
          trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, (int16_t)-goodwill, 0);
        } else {
          ovl12_dialog_num_0 = ovl12_nations[nation_index].treasury;
          if (is_human != 0) {
            ovl12_show_native_dialog("NOMONEY", (int16_t)current_colony_id); /* DS:0x15AE */
          }
          trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, 1, 0);
        }
      } else if (buy_choice == 2) {
        int16_t max_roll = (ovl12_trade_sell_supply[chosen_sorted_idx] / 25) + 8;
        int16_t roll = ovl12_random_in_range(0, max_roll);
        if (buy_price > 10 && roll > (int16_t)difficulty + 1) {
          buy_price -= discount_step;
          if (buy_price < 10) {
            buy_price = 10;
          }
          if (ovl12_random_in_range(1, 8 - (int16_t)difficulty) == 1) {
            trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, 1, 0);
          }
          if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x40) != 0) {
            haggle_round = 1;
            repeat_haggle = 1;
          }
        } else {
          trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, 2, 0);
          if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x40) != 0) {
            ovl12_current_tribe->haggle_lockout_cargo = (int8_t)-2; /* 0xFE */
            ovl12_show_native_dialog("BADHAGGLE4", (int16_t)current_colony_id); /* DS:0x15B8 */
          }
        }
      }
    } while (repeat_haggle != 0);
  }

clamp_alarm_and_exit:
  if (ovl12_current_tribe->alarm[nation_index] < 0) {
    ovl12_current_tribe->alarm[nation_index] = 0;
  }
}

/* =========================================================================
 * 14. ovl12_handle_wagon_relations (0000:359C)
 * ========================================================================= */
int16_t ovl12_handle_wagon_relations(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t tension = (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index);
  int16_t roll = ovl12_random_in_range(0, 500);

  draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));

  if (roll <= tension) {
    ovl12_show_status_text("WAGONKILLED", 3); /* DS:0x15C3 */
    ovl12_remove_unit(unit_index);
    return 1;
  }
  if (roll <= (tension << 1)) {
    ovl12_show_native_dialog("WAGONTURNED", (int16_t)current_colony_id); /* DS:0x15CE */
    return 0;
  }

  ovl12_show_native_dialog("WAGONWELCOME", (int16_t)current_colony_id); /* DS:0x15DA */
  ovl12_trade_with_village(unit_index, village_index, nation_index, tribe_nation);
  return 0;
}

/* =========================================================================
 * 15. ovl12_handle_native_training (0000:3646)
 * ========================================================================= */
int16_t ovl12_handle_native_training(int16_t unit_index, int16_t nation_index, int16_t tribe_nation, int16_t query_only) {
  int16_t is_human = (nation_index < 4 && Player[nation_index].control == 0) ? 1 : 0;
  uint32_t village_seed;
  uint8_t tech_level;
  int16_t total_weight = 0;
  int16_t roll;
  int16_t skill;
  int16_t i;
  char suffix[16];
  char dlg_key[32];
  int16_t unit_prof;

  if (is_human != 0 && ovl12_random_in_range(0, 3) == 0) {
    ovl12_set_music_track(5);
    if (current_colony_id == 0) {
      ovl12_set_music_track(7);
    }
    if (current_colony_id == 1) {
      ovl12_set_music_track(6);
    }
  }

  ovl12_evaluate_native_trade();
  ovl12_seed_rng(ovl12_saved_rng_seed_word);

  village_seed = ((uint32_t)ovl12_current_tribe->y << 8) + (uint32_t)ovl12_current_tribe->x + ovl12_map_seed;
  ovl12_seed_rng32(village_seed);

  ovl12_trade_sell_supply[CARGO_HORSES] = 0;
  tech_level = ovl12_current_native_nation->tech_level;

  if (tech_level < 1) {
    ovl12_trade_sell_supply[CARGO_COATS] = 0;
    ovl12_trade_sell_supply[CARGO_ORE] = 0;
    ovl12_trade_sell_supply[CARGO_FOOD] >>= 1;
  }
  if (tech_level < 2) {
    ovl12_trade_sell_supply[CARGO_CLOTH] = 0;
    ovl12_trade_sell_supply[CARGO_CIGARS] = 0;
    ovl12_trade_sell_supply[CARGO_SILVER] = 0;
    ovl12_trade_sell_supply[CARGO_FOOD] -= ovl12_trade_sell_supply[CARGO_FOOD] >> 2;
  }
  if (tech_level < 3) {
    ovl12_trade_sell_supply[CARGO_RUM] = 0;
  }
  if (tech_level == 3) {
    ovl12_trade_sell_supply[CARGO_SILVER] += ovl12_trade_sell_supply[CARGO_SILVER] >> 1;
  }

  for (i = 0; i < 16; ++i) {
    total_weight += ovl12_trade_sell_supply[i];
  }

  roll = ovl12_random_in_range(1, total_weight);
  skill = -1;
  do {
    ++skill;
    roll -= ovl12_trade_sell_supply[skill];
  } while (roll > 0 && skill < 15);

  if (skill == 4 && (((int16_t)ovl12_current_tribe->x + (int16_t)ovl12_current_tribe->y) % 3) == 0) {
    skill = PROF_SEASONED_SCOUT;
  }

  if (skill == 0) {
    int16_t ocean_tiles = 0;
    for (i = 0; i < 20; ++i) {
      int16_t tx = (int16_t)ovl12_current_tribe->x + (int16_t)colony_x_coords[i];
      int16_t ty = (int16_t)ovl12_current_tribe->y + (int16_t)colony_y_coords[i];
      if (ovl12_check_tile_is_ocean(tx, ty) != 0) {
        ++ocean_tiles;
      }
    }
    if (ovl12_random_in_range(1, 20) < ocean_tiles) {
      skill = PROF_EXPERT_FISHERMAN;
    }
  }

  ovl12_seed_rng(ovl12_rng_seed_word);
  if (query_only != 0) {
    return skill;
  }

  unit_prof = (int16_t)(int8_t)ovl12_units[unit_index].profession;
  draw_related_18628(0, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));
  turn_overlay_set_nation_palette(1, (int16_t)ovl12_profession_strings[skill].singular_id);

  if (ovl12_get_percent_tier((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index)) > 1) {
    ovl12_strcpy(suffix, "NO"); /* DS:0x15E7 */
    trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, 3, 0);
    if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x60) == 0x20) {
      return skill;
    }
  } else if (unit_prof == PROF_PETTY_CRIMINAL) {
    ovl12_strcpy(suffix, "CRIMINAL");
  } else if (unit_prof == PROF_INDIAN_CONVERT) {
    ovl12_show_dialog_by_key("TEACHCONVERT");
    return skill;
  } else if (unit_prof != PROF_FREE_COLONIST_ALT && unit_prof != PROF_INDENTURED_SERVANT) {
    turn_overlay_set_nation_palette(1, (int16_t)ovl12_profession_strings[unit_prof].singular_id);
    ovl12_strcpy(suffix, "MASTER");
  } else if ((ovl12_current_tribe->state & 2) != 0 && (ovl12_current_tribe->state & 4) == 0) {
    ovl12_strcpy(suffix, "ALREADY");
  } else {
    ovl12_seed_rng(ovl12_rng_seed_word);
    if (ovl12_get_percent_tier((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index)) > 0 &&
        ovl12_random_in_range(1, 1000) < (int16_t)difficulty * 200 + 100) {
      ovl12_strcpy(suffix, "SLOW");
    } else if (is_human != 0 && ovl12_show_native_dialog("LEARNSURE", (int16_t)current_colony_id) != 1) {
      ovl12_strcpy(suffix, "LATER");
    } else {
      ovl12_strcpy(suffix, "DONE");
      ovl12_units[unit_index].profession = (uint8_t)skill;
      ovl12_current_tribe->state |= 2;
    }
  }

  ovl12_strcpy(dlg_key, "LEARN");
  ovl12_strcat(dlg_key, suffix);
  if (is_human != 0) {
    ovl12_show_native_dialog(dlg_key, (int16_t)current_colony_id);
  }
  return skill;
}

/* =========================================================================
 * 16. ovl12_visit_native_chief (0000:39EA)
 * ========================================================================= */
int16_t ovl12_visit_native_chief(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t unit_lost = 0;
  int16_t is_seasoned = (ovl12_units[unit_index].profession == PROF_SEASONED_SCOUT) ? 1 : 0;
  int16_t tension = (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index);
  int16_t fortune_roll = 0;
  int16_t execute_scout = 0;

  if (tension >= 75) {
    execute_scout = 1;
  } else {
    fortune_roll = ovl12_random_in_range(0, is_seasoned * 40 + 100);
    if (tension >= 25 && (tension >> 2) >= fortune_roll) {
      execute_scout = 1;
    } else if (current_colony_id == 2 &&
               ovl12_random_in_range(0, (8 - (int16_t)difficulty) << is_seasoned) == 0) {
      execute_scout = 1;
    }
  }

  if (execute_scout != 0) {
    if (ovl12_get_nation_bit_flag(nation_index, 6) != 0) {
      /* Hernando de Soto prevents scout execution. */
      draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
      if (nation_index < 4 && Player[nation_index].control == 0) {
        ovl12_show_native_dialog("CHIEFBORED", (int16_t)current_colony_id);
      }
      return unit_lost;
    }
    unit_lost = 1;
    draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));
    if (nation_index < 4 && Player[nation_index].control == 0) {
      decode_sound_flags(85);
      ovl12_show_native_dialog("CHIEFKILL", (int16_t)current_colony_id); /* DS:0x1668 */
    }
    ovl12_remove_unit(unit_index);
    return unit_lost;
  }

  /* Report village skill & top 3 desired goods to human player. */
  if (nation_index < 4 && Player[nation_index].control == 0) {
    uint8_t sorted_buy_idx[16];
    int16_t skill = ovl12_handle_native_training(unit_index, nation_index, tribe_nation, 1);
    int16_t i;

    ovl12_trade_with_village(unit_index, ovl12_current_tribe_index, -1, tribe_nation);
    for (i = 0; i < 16; ++i) {
      sorted_buy_idx[i] = (uint8_t)i;
    }
    if (ovl12_current_tribe->last_cargo_bought >= 0) {
      ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_bought] = 0;
    }
    if (ovl12_current_tribe->last_cargo_sold >= 0) {
      ovl12_trade_buy_demand[ovl12_current_tribe->last_cargo_sold] = 0;
    }
    ovl12_sorted_insert_words(16, ovl12_trade_buy_demand, sorted_buy_idx);

    turn_overlay_set_nation_palette(0, (int16_t)ovl12_profession_strings[skill].plural_id);
    turn_overlay_set_nation_palette(1, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[15]]);
    turn_overlay_set_nation_palette(2, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[14]]);
    turn_overlay_set_nation_palette(3, (int16_t)ovl12_cargo_name_str_ids[sorted_buy_idx[13]]);
    ovl12_show_native_dialog("CHIEFINFO", (int16_t)current_colony_id); /* DS:0x1630 */
  }

  draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));

  if (fortune_roll <= tension || (ovl12_current_tribe->state & 8) != 0) {
    draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
    if (nation_index < 4 && Player[nation_index].control == 0) {
      ovl12_show_native_dialog("CHIEFBORED", (int16_t)current_colony_id);
    }
    return unit_lost;
  }

  ovl12_current_tribe->state |= 8;
  switch (ovl12_random_in_range(1, 3)) {
    case 1:
      if (is_seasoned == 0) {
        uint8_t tech_level = ovl12_current_native_nation->tech_level;
        turn_overlay_set_nation_palette(1, (int16_t)ovl12_tribe_type_strings[tech_level].dwelling_name_id);
        ovl12_units[unit_index].profession = PROF_SEASONED_SCOUT;
        if (nation_index < 4 && Player[nation_index].control == 0) {
          ovl12_show_native_dialog("CHIEFSEASON", (int16_t)current_colony_id); /* DS:0x163B */
          set_related_1900C(1);
          ovl12_show_status_text("WELLSEASONED", 3);
        }
        break;
      }
      /* Fall through to map reveal if already a Seasoned Scout. */
      /* FALLTHROUGH */
    case 2:
      if (nation_index < 4 && Player[nation_index].control == 0) {
        ovl12_update_viewport_position((int16_t)ovl12_units[unit_index].x, (int16_t)ovl12_units[unit_index].y, 0);
        ovl12_show_native_dialog("CHIEFMAP", (int16_t)current_colony_id); /* DS:0x1654 */
      }
      ovl12_explore_unit_visibility(unit_index, 6);
      if (nation_index < 4 && Player[nation_index].control == 0) {
        uint32_t start_ticks;
        set_related_1900C(0);
        ovl_21_thunk_1288__far_191F_0288();
        start_ticks = get_timer_count_indirect();
        while (get_timer_count_indirect() < start_ticks + 60u) {
          /* Brief pause to display revealed map area. */
        }
      }
      break;
    case 3: {
      int16_t die_max = 10 - (int16_t)difficulty;
      int16_t dice_sum = ovl12_random_in_range(1, die_max) +
                         ovl12_random_in_range(1, die_max) +
                         ovl12_random_in_range(1, die_max);
      int16_t gift_gold = (int16_t)((dice_sum * ovl12_random_in_range(1, 6)) << 2);
      gift_gold = (int16_t)(gift_gold * ((int16_t)ovl12_current_native_nation->tech_level + 1));

      draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
      ovl12_set_dialog_number(0, (int32_t)gift_gold);
      if (nation_index < 4 && Player[nation_index].control == 0) {
        ovl12_show_native_dialog("CHIEFGOLD", (int16_t)current_colony_id); /* DS:0x165E */
      }
      ovl12_nations[nation_index].treasury += (int32_t)gift_gold;
      break;
    }
    default:
      draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
      if (nation_index < 4 && Player[nation_index].control == 0) {
        ovl12_show_native_dialog("CHIEFBORED", (int16_t)current_colony_id);
      }
      break;
  }

  return unit_lost;
}

/* =========================================================================
 * 17. ovl12_handle_native_extortion (0000:3E20)
 * ========================================================================= */
void ovl12_handle_native_extortion(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t ux = (int16_t)ovl12_units[unit_index].x;
  int16_t uy = (int16_t)ovl12_units[unit_index].y;
  int16_t region = ovl12_find_colony_at_tile(ux, uy);
  int16_t tension = (int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index);
  int16_t euro_power;
  int16_t native_power;
  int16_t alarm_penalty;
  int16_t intimidated;
  int16_t nearest_col;

  euro_power = (int16_t)ovl12_region_active_attack[nation_index][region] +
               (int16_t)(ovl12_nation_attack_total[nation_index] >> 1);
  if (nation_index == 2) {
    euro_power += euro_power >> 1;
  }
  if (ovl12_get_nation_bit_flag(nation_index, 10) != 0) {
    euro_power += euro_power >> 1;
  }

  native_power = (((int16_t)ovl12_native_region_defense[current_colony_id][region] +
                   (int16_t)(ovl12_native_defense_total[current_colony_id] >> 1)) << 1) +
                 (tension >> 1);

  if (nation_index < 4 && Player[nation_index].control == 0) {
    alarm_penalty = (int16_t)difficulty + 1;
  } else {
    alarm_penalty = 1;
  }

  intimidated = (ovl12_random_in_range(0, native_power) < ovl12_random_in_range(0, euro_power)) ? 1 : 0;
  nearest_col = ovl12_find_nearest_colony(ux, uy, nation_index, region);
  if (nearest_col < 0) {
    intimidated = 0;
  }

  if ((intimidated == 0 && euro_power <= native_power) || tension >= 75) {
    if (nation_index < 4 && Player[nation_index].control == 0) {
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));
      ovl12_show_native_dialog("EXTORTLAUGH", (int16_t)current_colony_id);
    }
    trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, alarm_penalty, 0);
    return;
  }

  if (intimidated == 0 && tension >= 50) {
    if (nation_index < 4 && Player[nation_index].control == 0) {
      turn_overlay_set_nation_palette(0, (int16_t)ovl12_difficulty_title_str_ids[difficulty]);
      ovl_23_thunk_0416(1, ovl12_player_leader_names[nation_index]);
      draw_related_18628(2, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));
      ovl12_show_native_dialog("EXTORTNO", (int16_t)current_colony_id);
    }
    trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, alarm_penalty, 0);
    return;
  }

  if ((ovl12_current_tribe->state & 0x10) != 0 || intimidated == 0) {
    if (nation_index < 4 && Player[nation_index].control == 0) {
      turn_overlay_set_nation_palette(0, (int16_t)ovl12_difficulty_title_str_ids[difficulty]);
      draw_related_18628(1, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));
      ovl12_show_native_dialog("EXTORTEMPTY", (int16_t)current_colony_id); /* DS:0x1692 */
    }
    alarm_penalty = 0;
    trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, alarm_penalty, 0);
    return;
  }

  /* Village yields tribute into the nearest European colony warehouse. */
  {
    uint8_t sorted_sell_idx[16];
    int16_t i;
    int16_t max_cap;
    int16_t cargo_id;
    int16_t cap_room;
    int16_t max_tribute;
    int16_t tribute_amount;

    alarm_penalty <<= 1;
    ovl12_current_tribe->state |= 0x10;
    ovl12_evaluate_native_trade();

    for (i = 0; i < 16; ++i) {
      sorted_sell_idx[i] = (uint8_t)i;
    }
    ovl12_sorted_insert_words(16, ovl12_trade_sell_supply, sorted_sell_idx);
    ovl12_select_colony(nearest_col);
    max_cap = get_difficulty_multiplier();

    cargo_id = (int16_t)sorted_sell_idx[15];
    cap_room = max_cap - current_colony->stock[cargo_id];
    max_tribute = ovl12_trade_sell_supply[CARGO_MUSKETS] * 3 + 10;
    if (max_tribute > 100) {
      max_tribute = 100;
    }
    tribute_amount = (cap_room > max_tribute) ? max_tribute : cap_room;
    if (tribute_amount < 10) {
      tribute_amount = 10;
    }

    turn_overlay_set_nation_palette(0, (int16_t)ovl12_difficulty_title_str_ids[difficulty]);
    draw_related_18628(1, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));
    ovl12_set_dialog_number(0, (int32_t)tribute_amount);
    turn_overlay_set_nation_palette(2, (int16_t)ovl12_cargo_name_str_ids[cargo_id]);
    ovl_23_thunk_0416(3, current_colony->name);

    if (nation_index < 4 && Player[nation_index].control == 0) {
      ovl12_show_native_dialog("EXTORTYES", (int16_t)current_colony_id); /* DS:0x169D */
    }
    current_colony->stock[cargo_id] += tribute_amount;
  }

  trade_overlay_apply_credit((int16_t)current_colony_id, nation_index, alarm_penalty, 0);
}

/* =========================================================================
 * 18. ovl12_handle_native_warpath (0000:417E)
 * ========================================================================= */
void ovl12_handle_native_warpath(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int32_t price;
  int16_t original_village = ovl12_current_tribe_index;
  int16_t village_idx;
  int16_t target_nation;

  {
    int32_t tension_term = (int32_t)ovl12_get_2d_table_word((int16_t)current_colony_id, nation_index) + 75;
    int32_t v_count = (int32_t)ovl12_native_village_count[current_colony_id];
    int32_t def_term = (int32_t)((ovl12_native_defense_total[current_colony_id] >> 2) & 0xFE) - (v_count << 1);
    int32_t strength_term = (v_count << 3) + def_term +
                            ((int32_t)ovl12_current_native_nation->muskets_stock << 1) +
                            ((int32_t)ovl12_current_native_nation->horses_stock << 1);
    price = tension_term * strength_term;
    if (nation_index == 1) {
      price = (price << 1) / 3;
    }
  }

  /* Subtract discounts for missions maintained among this tribe. */
  for (village_idx = 0; village_idx < (int16_t)tribe_count; ++village_idx) {
    ovl12_set_colony_by_route(village_idx);
    if ((int16_t)ovl12_current_tribe->nation != tribe_nation) {
      continue;
    }
    if ((int16_t)(ovl12_current_tribe->mission & 0x0F) == nation_index) {
      int32_t discount = ((ovl12_current_tribe->mission & 0x10) != 0) ? 1000 : 250;
      if ((ovl12_current_tribe->state & 4) != 0) {
        discount <<= 1;
      }
      price -= discount;
    }
  }
  ovl12_set_colony_by_route(original_village);

  if (ovl12_units[unit_index].profession == PROF_JESUIT_MISSIONARY) {
    price -= 1500;
  }
  if ((ovl12_current_tribe->state & 4) != 0) {
    price -= 500;
  }
  if (price < 500) {
    price = 500;
  }

  if (nation_index < 4 && Player[nation_index].control == 0) {
    if ((ovl12_game_flags & 1) != 0) {
      target_nation = display_lookup_secondary_index;
    } else {
      struct Ovl12MenuDialog *dlg;
      int16_t n;
      int16_t choice;

      ovl12_warpath_target_tribe = (int16_t)current_colony_id;
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));
      dlg = ovl12_menu_open("GAME", "INDIANWARPATH", 0);
      if (dlg == (struct Ovl12MenuDialog *)0) {
        return;
      }
      for (n = 0; n < 4; ++n) {
        if (n == nation_index || n == display_lookup_secondary_index) {
          continue;
        }
        ovl12_menu_add_item(dlg, find_nth_string_in_buf((uint16_t)ovl12_get_type_value_a_cached(n)), n + 1);
      }
      choice = ovl12_menu_run(dlg);
      if (choice < 1) {
        choice = 1;
      }
      target_nation = choice - 1;
    }

    if ((ovl12_colony_flag_byte_get(tribe_nation, target_nation) & 0x20) == 0) {
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_a_cached(target_nation));
      ovl12_show_native_dialog("NOCONTACT", (int16_t)current_colony_id);
      return;
    }

    draw_related_18628(0, (uint16_t)ovl12_get_type_value_a_cached(target_nation));
    ovl12_set_dialog_number(0, price);
    if (ovl12_show_native_dialog("WARPATHPRICE", (int16_t)current_colony_id) != 1) { /* DS:0x16C1 */
      return;
    }

    if (ovl12_nations[nation_index].treasury < price) {
      ovl12_show_native_dialog("UNFORTUNATE", (int16_t)current_colony_id);
      return;
    }

    if ((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, target_nation) >= 75) {
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_a_cached(target_nation));
      ovl12_show_native_dialog("ALREADYSMITE", (int16_t)current_colony_id);
      return;
    }
  } else {
    target_nation = display_lookup_primary_index;
    if ((ovl12_colony_flag_byte_get(tribe_nation, target_nation) & 0x20) == 0) {
      return;
    }
    if ((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, target_nation) >= 75) {
      return;
    }
    if (ovl12_nations[nation_index].treasury < price) {
      return;
    }
  }

  draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));
  draw_related_18628(1, (uint16_t)ovl12_get_type_value_b_cached(nation_index));
  draw_related_18628(2, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));
  draw_related_18628(3, (uint16_t)ovl12_get_type_value_b_cached(target_nation));
  ovl12_show_status_text("WARPATHGO", 1); /* DS:0x16E9 */

  trade_overlay_apply_credit((int16_t)current_colony_id, target_nation, 100, 0);
  ovl12_nations[nation_index].treasury -= price;
}

/* =========================================================================
 * 19. ovl12_visit_native_village (0000:4528)
 * ========================================================================= */
int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y) {
  int16_t result_code = 1;
  int16_t attack_option_added = 0;
  int16_t orig_unit_count = (int16_t)unit_count;
  int16_t village_index = calc_bonuses_inner_18BE0(tile_x, tile_y);
  int16_t nation_index;
  int16_t tribe_nation;
  int16_t tension;
  int16_t local_alarm;
  int16_t action = 0;
  uint8_t utype;

  ovl12_set_colony_by_route(village_index);
  nation_index = (int16_t)(ovl12_units[unit_index].owner & 0x0F);
  tribe_nation = (int16_t)ovl12_current_tribe->nation;
  tension = (int16_t)ovl12_get_2d_table_word(tribe_nation - 4, nation_index);
  local_alarm = ovl12_current_tribe->alarm[nation_index];

  if (nation_index < 4 && Player[nation_index].control == 0 && audio_paused == 0) {
    if (current_colony_id == 0) {
      ovl12_set_music_track_with_notify(7);
    } else if (current_colony_id == 1) {
      ovl12_set_music_track_with_notify(6);
    } else {
      ovl12_set_music_track_with_notify(5);
    }
  }

  /* Ships visiting a coastal village require prior contact and non-hostile relations. */
  utype = ovl12_units[unit_index].type;
  if (utype >= 13 && utype <= 18) {
    if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x20) == 0) {
      ovl12_show_dialog_by_key("DONTKNOWSHIPS");
      goto finish_visit;
    }
    if (tension >= 75 || local_alarm >= 64) {
      draw_related_18628(0, (uint16_t)ovl12_get_type_value_b_cached(tribe_nation));
      ovl12_show_native_dialog("ANGRYSHIP", (int16_t)current_colony_id); /* DS:0x1705 */
      goto finish_visit;
    }
  }

  /* AI vs Human decision dispatch. */
  if (nation_index >= 4 || Player[nation_index].control != 0) {
    switch (utype) {
      case 1:
      case 4:
      case 11:
        (void)ovl12_find_colony_at_tile((int16_t)ovl12_units[unit_index].x, (int16_t)ovl12_units[unit_index].y);
        action = 9;
        break;
      case 3:
        if ((int16_t)ovl12_get_2d_table_word((int16_t)current_colony_id, ovl12_active_player_nation) < 75 &&
            (ovl12_colony_flag_byte_get(ovl12_active_player_nation, tribe_nation) & 0x20) != 0 &&
            ovl12_euro_defense_total[nation_index] < ovl12_euro_defense_total[ovl12_active_player_nation] &&
            ovl12_nations[nation_index].treasury >= 1500 &&
            (ovl12_random_in_range(0, 4) != 0 || (int8_t)ovl12_current_tribe->mission >= 0)) {
          action = 7;
        } else if ((int8_t)ovl12_current_tribe->mission < 0) {
          action = 3;
        } else if ((int16_t)(ovl12_current_tribe->mission & 0x0F) == nation_index) {
          goto finish_visit;
        } else {
          action = 4;
        }
        break;
      case 5:
        action = 6;
        break;
      case 12:
        action = 1;
        break;
      default:
        if (ovl12_get_colony_owner_status(unit_index) < 0) {
          goto finish_visit;
        }
        if (ovl12_units[unit_index].profession != PROF_FREE_COLONIST_ALT &&
            ovl12_units[unit_index].profession != PROF_INDENTURED_SERVANT) {
          goto finish_visit;
        }
        if (tension >= 75) {
          goto finish_visit;
        }
        action = 5;
        break;
    }
  } else {
    char dlg_key[40];
    struct Ovl12MenuDialog *dlg;
    uint8_t tech_level = ovl12_current_native_nation->tech_level;

    ovl12_dispatch_flag_action(7);
    turn_overlay_set_nation_palette(0, (int16_t)ovl12_tribe_type_strings[tech_level].dwelling_name_id);
    draw_related_18628(1, (uint16_t)ovl12_get_type_value_a_cached(tribe_nation));

    ovl12_strcpy(dlg_key, "VILLAGE");
    if (tension >= 75) {
      ovl12_strcat(dlg_key, "WAR"); /* DS:0x1718 */
    } else if (tension >= 50) {
      ovl12_strcat(dlg_key, "MAD"); /* DS:0x171C */
    } else if (tension >= 25 || local_alarm >= 128) {
      ovl12_strcat(dlg_key, "MEDIUM");
    } else if (current_colony_id == 2) {
      ovl12_strcat(dlg_key, "SAVAGE");
    } else {
      ovl12_strcat(dlg_key, "HAPPY");
    }

    if (tension >= 50) {
      if (current_colony_id == 0) {
        ovl12_set_music_track_with_notify(7);
      } else if (current_colony_id == 1) {
        ovl12_set_music_track_with_notify(6);
      } else {
        ovl12_set_music_track_with_notify(5);
      }
    }

    dlg = ovl12_menu_open("GAME", dlg_key, 0);
    if (dlg == (struct Ovl12MenuDialog *)0) {
      goto finish_visit;
    }

    /* Trade / Wagon option. */
    if (utype == 12 || (utype >= 13 && utype <= 18)) {
      if (tension < 75) {
        ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_trade), 1);
      } else {
        ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_gift), 2);
      }
    }

    /* Scout: Speak with Chief. */
    if (utype == 5) {
      ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_speak_chief), 6);
    }

    /* Armed non-ship units with attack > 1: Attack village immediately listed first. */
    if ((utype < 13 || utype > 18) && ovl12_unit_types[utype].attack_strength > 1) {
      ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_attack), 9);
      attack_option_added = 1;
    }

    /* Peace-contact options (Missionary, Live Among Natives, Demand Tribute). */
    if ((ovl12_colony_flag_byte_get(nation_index, tribe_nation) & 0x40) != 0) {
      if (utype == 3) {
        if ((int8_t)ovl12_current_tribe->mission < 0) {
          ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_establish_mission), 3);
        } else if ((int16_t)(ovl12_current_tribe->mission & 0x0F) != nation_index) {
          char fmt_buf[40];
          char label_buf[64];
          int16_t rival_owner = (int16_t)(ovl12_current_tribe->mission & 0x0F);
          crt_far_strcpy((uint8_t *)fmt_buf, find_nth_string_in_buf(ovl12_menu_str_denounce_mission));
          ovl12_sprintf(
              label_buf,
              fmt_buf,
              find_nth_string_in_buf((uint16_t)ovl12_get_type_value_a_cached(rival_owner)));
          ovl12_menu_add_item(dlg, (const uint8_t *)label_buf, 4);
        }
        ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_incite_war), 7);
      } else {
        if (ovl12_get_colony_owner_status(unit_index) >= 0 &&
            ovl12_unit_types[utype].attack_strength < 2 &&
            utype != 5 &&
            ovl12_get_colony_owner_status(unit_index) != PROF_INDIAN_CONVERT) {
          ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_live_among), 5);
        }
      }

      if (ovl12_unit_types[utype].attack_strength != 0 && (utype < 13 || utype > 18)) {
        ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_demand_tribute), 8);
      }
    }

    if (attack_option_added == 0 && ovl12_unit_types[utype].attack_strength != 0 && (utype < 13 || utype > 18)) {
      ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_attack), 9);
    }

    ovl12_menu_add_item(dlg, find_nth_string_in_buf(ovl12_menu_str_cancel), 10);
    action = ovl12_menu_run(dlg);
    ovl12_menu_close(dlg);
  }

  /* Dispatch chosen village interaction action (1..9). */
  switch (action) {
    case 1:
      ovl12_trade_with_village(unit_index, village_index, nation_index, tribe_nation);
      break;
    case 2:
      if (ovl12_handle_wagon_relations(unit_index, village_index, nation_index, tribe_nation) != 0) {
        result_code = 2;
      }
      break;
    case 3:
      result_code = 2;
      ovl12_process_village_mission(unit_index, nation_index, tribe_nation);
      break;
    case 4:
      ovl12_process_mission_heresy(unit_index, nation_index, tribe_nation);
      break;
    case 5:
      ovl12_handle_native_training(unit_index, nation_index, tribe_nation, 0);
      break;
    case 6:
      if (ovl12_visit_native_chief(unit_index, nation_index, tribe_nation) != 0) {
        result_code = 2;
      }
      break;
    case 7:
      ovl12_handle_native_warpath(unit_index, nation_index, tribe_nation);
      break;
    case 8:
      ovl12_handle_native_extortion(unit_index, nation_index, tribe_nation);
      break;
    case 9:
      ovl12_colony_flag_or_set(nation_index, tribe_nation, 4);
      result_code = 0;
      break;
    default:
      break;
  }

finish_visit:
  set_related_1900C(1);
  if ((int16_t)unit_count != orig_unit_count) {
    return 2;
  }
  if (result_code == 1) {
    ovl12_update_unit_field_02(unit_index);
  }
  return result_code;
}
