#include "portable_casm.h"
#include "overlay_stubs.h"

/*
 * Overlay 15: Native & European Diplomacy, Trade Visits, and Nearby Contact
 *
 * Portable C99 lift of all 15 functions from src/overlays/ovl_15.casm.
 */

/* ========================================================================= */
/* Overlay-local typed layouts for DS tables                                 */
/* ========================================================================= */

struct Ovl15NativeNation {
  uint8_t pad_00[2];
  uint8_t tech_level;      /* +0x02 */
  uint8_t flags;           /* +0x03 (bit 0x80: inactive/eliminated) */
  uint8_t pad_04[3];
  uint8_t muskets;         /* +0x07 */
  int8_t horses;           /* +0x08 (also DS:0x5ADE for base 0x5AD6) */
  uint8_t pad_09;
  int16_t horse_stock;     /* +0x0A */
  uint8_t pad_0c[0x22];
  int16_t attitude[4];     /* +0x2E (0: neutral, 1: demanding, 2: peaceful) */
  uint8_t pad_36[0x10];
  int16_t contact_cap[4];  /* +0x46 (clamped <= 20 on first contact) */
};

struct Ovl15TribeRow {
  uint8_t x;               /* +0x00 */
  uint8_t y;               /* +0x01 */
  uint8_t nation;          /* +0x02 */
  uint8_t state;           /* +0x03 (bit 0x04: capital/large settlement) */
  uint8_t population;      /* +0x04 */
  uint8_t mission;         /* +0x05 (low nibble: owner, bit 0x10: jesuit) */
  uint8_t last_bought;     /* +0x06 */
  uint8_t last_sold;       /* +0x07 */
  uint8_t pad_08[2];
  int16_t alarm[4];        /* +0x0A */
};

struct Ovl15NationState {
  uint8_t flags;           /* +0x00 (bit 0x04: rebel/independent) */
  int8_t tax_rate;         /* +0x01 */
  uint8_t pad_02[0x28];
  int32_t gold;            /* +0x2A */
  uint8_t pad_2e[4];
  uint8_t departure_x;     /* +0x32 */
  uint8_t departure_y;     /* +0x33 */
  uint8_t relation_flags[12]; /* +0x34 (0x02: war grudge, 0x08: refused, 0x80: piracy) */
  uint8_t relation_timer[12]; /* +0x40 */
  uint8_t pad_4c[0xF0];
};

struct Ovl15UnitTypeInfo {
  uint16_t name_resource_index; /* +0x00 */
  uint8_t pad_02[4];
  uint8_t combat_attack_base;   /* +0x06 */
  uint8_t pad_07[3];
  uint8_t cargo_capacity;       /* +0x0A */
  uint8_t pad_0b[3];
};

struct Ovl15UnitExtra {
  uint8_t pad_00[0x0B];
  uint8_t last_contact_dir;     /* +0x0B (DS:0x314F, stride 28) */
  uint8_t pad_0c[0x10];
};

/* ========================================================================= */
/* Typed DS globals and tables                                               */
/* ========================================================================= */

extern struct Ovl15NativeNation ovl15_native_nations[8]; /* DS:0x5AD6 (stride 0x4E) */
extern struct Ovl15NativeNation *ovl15_colony_row;       /* DS:0x8D4E */
extern struct Ovl15TribeRow *ovl15_tribe_row;            /* DS:0x8D4A */
extern struct Ovl15NationState ovl15_nations[4];         /* DS:0x8808 (stride 0x13C) */
extern struct Ovl15NationState *ovl15_active_nation_rec; /* DS:0x84FC */
extern struct Ovl15UnitTypeInfo ovl15_unit_types[];      /* DS:0x5230 (stride 14) */
extern struct Ovl15UnitExtra ovl15_unit_extra[];         /* DS:0x3144 (stride 28) */

extern uint8_t ovl15_commodity_price[4][16];             /* DS:0x84BC */
extern uint16_t ovl15_difficulty_names[];                /* DS:0x8394 */
extern uint16_t ovl15_native_level_names[][3];           /* DS:0x9636 (stride 6) */
extern uint8_t ovl15_native_settlement_counts[8];        /* DS:0x962A */
extern uint8_t ovl15_native_defense[8];                  /* DS:0x9184 */
extern uint16_t cargo_resource_names[16];                /* DS:0x97C0 */
extern uint16_t ovl15_cancel_resource_name;              /* DS:0x2DFA */

extern uint8_t ovl15_colony_pop[4];                      /* DS:0x940C */
extern uint8_t ovl15_nation_colonists[4];                /* DS:0x9410 */
extern uint16_t ovl15_nation_attack_total[4];            /* DS:0x941C */
extern uint8_t ovl15_nation_active_attack[4];            /* DS:0x942C */
extern uint8_t ovl15_region_units[4][16];                /* DS:0x94A6 */
extern uint8_t ovl15_region_colonies[4][16];             /* DS:0x94E6 */
extern uint8_t ovl15_region_colonists[4][16];            /* DS:0x9526 */
extern int8_t ovl15_nation_personality[4][3];            /* DS:0x9566 (stride 3) */
extern uint8_t ovl15_region_land_attack[4][16];          /* DS:0x9572 */
extern uint8_t ovl15_region_active_attack[4][16];        /* DS:0x95B2 */
extern uint8_t ovl15_nation_piracy_table[4][19];         /* DS:0x925C (stride 19) */

extern uint8_t ovl15_rank_order[4];                      /* DS:0xA150 */
extern uint8_t last_ranked_nation;                       /* DS:0xA153 */
extern uint8_t ovl15_rank_by_nation[4];                  /* DS:0x917C */
extern int16_t ovl15_last_contact_turn[4];               /* DS:0x53C8 */
extern int16_t ovl15_active_nation;                      /* DS:0x5394 */
extern int16_t ovl15_trade_context_word;                 /* DS:0x53D4 */
extern uint16_t ovl15_random_seed;                       /* DS:0x83A6 */
extern int16_t ovl15_current_colony_id_signed;           /* DS:0x8D52 */
extern uint16_t ovl15_diplomatic_flag;                   /* DS:0x1740 */
extern int16_t ovl15_defense_value_a;                    /* DS:0x8F8E */
extern int16_t ovl15_defense_value_b;                    /* DS:0x8F9A */
extern int16_t ovl15_cargo_scores[16];                   /* DS:0x9E78 */
extern int16_t ovl15_food_demand_9e58;                   /* DS:0x9E58 */
extern uint16_t diplomacy_event_active;                  /* DS:0x0B98 */
extern uint8_t diplomacy_event_flag;                     /* DS:0x0337 */

/* Dialog key strings in DS */
extern uint8_t dialog_key_usa_17e8[];                    /* DS:0x17E8 */
extern uint8_t dialog_key_indianpeace_17ec[];            /* DS:0x17EC */
extern uint8_t dialog_key_indiancome_17f8[];             /* DS:0x17F8 */
extern uint8_t dialog_key_indianwelcome_1803[];          /* DS:0x1803 */
extern uint8_t dialog_key_indianshun_1811[];             /* DS:0x1811 */
extern uint8_t dialog_key_indianbegfood_181c[];          /* DS:0x181C */
extern uint8_t dialog_key_indiansconvert_182a[];         /* DS:0x182A */
extern uint8_t dialog_key_indiangivefood_1839[];         /* DS:0x1839 */
extern uint8_t dialog_key_indiangivestuff_1848[];        /* DS:0x1848 */
extern uint8_t dialog_key_indiancomment_1858[];          /* DS:0x1858 */
extern uint8_t dialog_key_indiancity_1866[];             /* DS:0x1866 */
extern uint8_t dialog_key_indianwagons_1871[];           /* DS:0x1871 */
extern uint8_t dialog_key_great_187e[];                  /* DS:0x187E */
extern uint8_t dialog_key_game_087c[];                   /* DS:0x087C */
extern uint8_t dialog_key_meekness_1884[];               /* DS:0x1884 */
extern uint8_t dialog_key_signtreaty_188d[];             /* DS:0x188D */
extern uint8_t dialog_key_canceltreaty_1898[];           /* DS:0x1898 */
extern uint8_t dialog_key_declarewar_18a5[];             /* DS:0x18A5 */
extern uint8_t dialog_key_meek_18b0[];                   /* DS:0x18B0 */
extern uint8_t dialog_key_manly_18b5[];                  /* DS:0x18B5 */
extern uint8_t dialog_key_kings_18bb[];                  /* DS:0x18BB */
extern uint8_t dialog_key_deeds_18c1[];                  /* DS:0x18C1 */
extern uint8_t dialog_key_hello_18c7[];                  /* DS:0x18C7 */
extern uint8_t dialog_key_ahoy_18cd[];                   /* DS:0x18CD */
extern uint8_t dialog_key_first_18d2[];                  /* DS:0x18D2 */
extern uint8_t dialog_key_hellousa_18d8[];               /* DS:0x18D8 */
extern uint8_t dialog_key_apostates_18e1[];              /* DS:0x18E1 */
extern uint8_t dialog_key_heathen_18eb[];                /* DS:0x18EB */
extern uint8_t dialog_key_leader_18f3[];                 /* DS:0x18F3 */
extern uint8_t dialog_key_piracy_18fa[];                 /* DS:0x18FA */
extern uint8_t dialog_key_leader_1901[];                 /* DS:0x1901 */
extern uint8_t dialog_key_sieges_1908[];                 /* DS:0x1908 */
extern uint8_t dialog_key_leader_190f[];                 /* DS:0x190F */
extern uint8_t dialog_key_tribute_1916[];                /* DS:0x1916 */
extern uint8_t dialog_key_leader2_191e[];                /* DS:0x191E */
extern uint8_t dialog_key_wantstuff_1926[];              /* DS:0x1926 */
extern uint8_t dialog_key_provoke_1930[];                /* DS:0x1930 */
extern uint8_t dialog_key_leader2_1938[];                /* DS:0x1938 */
extern uint8_t dialog_key_warmanly_1940[];               /* DS:0x1940 */
extern uint8_t dialog_key_leader2_1949[];                /* DS:0x1949 */
extern uint8_t dialog_key_war_1951[];                    /* DS:0x1951 */
extern uint8_t dialog_key_leader2_1955[];                /* DS:0x1955 */
extern uint8_t dialog_key_worthy_195d[];                 /* DS:0x195D */
extern uint8_t dialog_key_peace_1964[];                  /* DS:0x1964 */
extern uint8_t dialog_key_meek_196a[];                   /* DS:0x196A */
extern uint8_t dialog_key_givecash_196f[];               /* DS:0x196F */
extern uint8_t dialog_key_war_1978[];                    /* DS:0x1978 */
extern uint8_t dialog_key_leader2_197c[];                /* DS:0x197C */
extern uint8_t dialog_key_oldpeace_1984[];               /* DS:0x1984 */
extern uint8_t dialog_key_peaceusa_198d[];               /* DS:0x198D */
extern uint8_t dialog_key_nothingwithdraw_1996[];        /* DS:0x1996 */
extern uint8_t dialog_key_withdraw_19a6[];               /* DS:0x19A6 */
extern uint8_t dialog_key_notwithdraw_19af[];            /* DS:0x19AF */
extern uint8_t dialog_key_maybewithdraw_19bb[];          /* DS:0x19BB */
extern uint8_t dialog_key_withdraw_19c9[];               /* DS:0x19C9 */
extern uint8_t dialog_key_war_19d2[];                    /* DS:0x19D2 */
extern uint8_t dialog_key_manly_19d6[];                  /* DS:0x19D6 */
extern uint8_t dialog_key_leader2_19dc[];                /* DS:0x19DC */
extern uint8_t dialog_key_gifts_19e4[];                  /* DS:0x19E4 */
extern uint8_t dialog_key_provoke_19ea[];                /* DS:0x19EA */
extern uint8_t dialog_key_threats_19f2[];                /* DS:0x19F2 */
extern uint8_t dialog_key_military_19fa[];               /* DS:0x19FA */
extern uint8_t dialog_key_nocontact_1a03[];              /* DS:0x1A03 */
extern uint8_t dialog_key_alreadysmite_1a0d[];           /* DS:0x1A0D */
extern uint8_t dialog_key_smiteindians_1a1a[];           /* DS:0x1A1A */
extern uint8_t dialog_key_smiteeurope_1a27[];            /* DS:0x1A27 */
extern uint8_t dialog_key_unfortunate_1a33[];            /* DS:0x1A33 */
extern uint8_t dialog_key_mercenary_1a3f[];              /* DS:0x1A3F */
extern uint8_t dialog_key_shiprun_1a49[];                /* DS:0x1A49 */
extern uint8_t dialog_key_shipslow_1a51[];               /* DS:0x1A51 */
extern uint8_t dialog_key_shipslow_1a5a[];               /* DS:0x1A5A */
extern uint8_t dialog_key_scoutcolony_1a64[];            /* DS:0x1A64 */
extern uint8_t dialog_key_nomayorsduringrev_1a70[];      /* DS:0x1A70 */
extern uint8_t dialog_key_lostourscouts_1a82[];          /* DS:0x1A82 */
extern uint8_t dialog_key_losttheirscouts_1a90[];        /* DS:0x1A90 */
extern uint8_t dialog_key_tradeatwar_1aa0[];             /* DS:0x1AA0 */
extern uint8_t dialog_key_leader2_1aab[];                /* DS:0x1AAB */
extern uint8_t dialog_key_trademercantilism_1ab3[];      /* DS:0x1AB3 */
extern uint8_t dialog_key_tradenocargo_1ac5[];           /* DS:0x1AC5 */
extern uint8_t dialog_key_tradewhich_1ad2[];             /* DS:0x1AD2 */
extern uint8_t dialog_key_tradenowant_1add[];            /* DS:0x1ADD */
extern uint8_t dialog_key_tradewith_1ae9[];              /* DS:0x1AE9 */
extern uint8_t dialog_key_nowarsduringrev_1af3[];        /* DS:0x1AF3 */

/* ========================================================================= */
/* Typed 64-bit portable extern wrappers for wide/pointer arguments          */
/* ========================================================================= */

extern void ovl15_sort_scores(int16_t count, int16_t *scores, uint8_t *order); /* 0x191F:0x0ED0 sorted_insert_words */
extern int16_t ovl15_random_in_range(int16_t min_val, int16_t max_val);        /* 0x181F:0x04D4 random_in_range */
extern int16_t ovl15_clamp_i16(int16_t val, int16_t min_val, int16_t max_val); /* 0x181F:0x035C clamp_value */
extern int16_t ovl15_show_status_dialog(uint8_t *text_key, int16_t mode);      /* 0x181F:0x0652 turn_overlay_status_text */
extern int16_t ovl15_refresh_map_region(int16_t x, int16_t y, int16_t w, int16_t h, int16_t mode); /* 0x181F:0x09BA */
extern int16_t ovl15_refresh_colony_view(int16_t mode);                        /* 0x181F:0x0E1C */
extern void ovl15_seed_random(uint16_t seed);                                  /* 0x181F:0x04CA */
extern void ovl15_free_dialog(struct Ovl23Dialog *dialog);                     /* 0x191F:0x01A8 ovl_31_thunk_11A8 */
extern int16_t ovl15_find_nearest_colony(int16_t x, int16_t y, int16_t nation, int16_t exclude_colony); /* 0x181F:0x0614 */
extern int16_t ovl15_move_and_continue_unit(int16_t unit_index, int16_t dest_x, int16_t dest_y); /* 0x181F:0x0948 */
extern int16_t ovl15_move_unit_to_tile(int16_t unit_index, int16_t dest_x, int16_t dest_y);      /* 0x181F:0x0880 */

/* Forward declarations for intra-overlay calls */
int16_t measure_nearby_unit_capabilities(int16_t *owner_out, int16_t *center_strength_out, int16_t *total_strength_out, int16_t target_nation);
void rank_european_nations(void);
int16_t set_peace_relationship(int16_t nation, int16_t other_nation);
int16_t handle_native_colony_interaction(int16_t nation, int16_t native_nation, int16_t unit_index, int16_t direction_offset);
void append_great_message(int16_t field, uint8_t *suffix, int16_t line_index);
void append_meekness_message(int16_t field, int16_t variant);
int16_t evaluate_nation_relationship(int16_t nation, int16_t other_nation);
void clear_orders_near_native_nation(int16_t native_nation, int16_t unit_owner);
void update_diplomatic_relationship(int16_t nation, int16_t other_nation);
int16_t handle_diplomatic_encounter(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode);
int16_t calculate_ship_adjusted_strength(int16_t unit_index);
void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
int16_t handle_scout_colony_visit(int16_t unit_index);
int16_t handle_colony_trade_visit(int16_t unit_index);
int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index);

/* ========================================================================= */
/* 1. measure_nearby_unit_capabilities (0x0000)                              */
/* ========================================================================= */

int16_t measure_nearby_unit_capabilities(int16_t *owner_out,
                                         int16_t *center_strength_out,
                                         int16_t *total_strength_out,
                                         int16_t target_nation) {
  int16_t center_strength;
  int16_t matched_owner = -1;
  int16_t total_strength = 0;
  int16_t total_support = 0;
  int16_t best_strength = 0;
  int16_t unit_index;
  int16_t direction_index;

  unit_index = find_unit_at_tile((int16_t)current_colony->x, (int16_t)current_colony->y);
  if (unit_index >= 0) {
    center_strength = get_unit_type_capability((uint8_t)unit_index, (enum UnitChainQuery)10);
  } else {
    center_strength = 0;
  }

  for (direction_index = 0; direction_index < 8; ++direction_index) {
    int16_t nx = (int16_t)current_colony->x + (int16_t)x_offsets[direction_index];
    int16_t ny = (int16_t)current_colony->y + (int16_t)y_offsets[direction_index];
    unit_index = find_unit_at_tile(nx, ny);
    if (unit_index < 0) {
      continue;
    }

    {
      int16_t unit_owner = (int16_t)(Unit[unit_index].owner & 0x0F);
      int16_t nearby_strength = get_unit_type_capability((uint8_t)unit_index, (enum UnitChainQuery)10);
      if (unit_owner == target_nation) {
        int16_t support = get_unit_type_capability((uint8_t)unit_index, (enum UnitChainQuery)11) >> 3;
        total_support += support;
        total_strength += nearby_strength;
        if (nearby_strength >= best_strength) {
          best_strength = nearby_strength;
          matched_owner = unit_owner;
        }
      }
    }
  }

  if (owner_out != 0) {
    *owner_out = matched_owner;
  }
  if (center_strength_out != 0) {
    *center_strength_out = center_strength;
  }
  if (total_strength_out != 0) {
    *total_strength_out = total_strength;
  }
  return total_support;
}

/* ========================================================================= */
/* 2. rank_european_nations (0x00F8)                                         */
/* ========================================================================= */

void rank_european_nations(void) {
  int16_t nation_scores[4];
  int16_t rank_index;

  for (rank_index = 0; rank_index < 4; ++rank_index) {
    int16_t score;
    ovl15_rank_order[rank_index] = (uint8_t)rank_index;
    score = (int16_t)crt_signed_long_divide(ovl15_nations[rank_index].gold, 100);
    score += (int16_t)((uint16_t)wagon_train_limit_by_nation[rank_index] << 1);
    score += (int16_t)ovl15_nation_colonists[rank_index];
    score += (int16_t)ovl15_nation_attack_total[rank_index];
    nation_scores[rank_index] = score;
  }

  ovl15_sort_scores(4, nation_scores, ovl15_rank_order);

  for (rank_index = 0; rank_index < 4; ++rank_index) {
    uint8_t nation_index = ovl15_rank_order[rank_index];
    ovl15_rank_by_nation[nation_index] = (uint8_t)rank_index;
  }
}

/* ========================================================================= */
/* 3. set_peace_relationship (0x0182)                                        */
/* ========================================================================= */

int16_t set_peace_relationship(int16_t nation, int16_t other_nation) {
  int16_t previous_flags = colony_flag_or_set((uint8_t)nation, (uint8_t)other_nation, 64);

  if (nation < 4 && Player[nation].control == 0) {
    int16_t native_index = other_nation - 4;
    report_tile_owner_value(0, get_type_value_a_cached((uint8_t)other_nation));
    report_tile_owner_value(1, get_type_value_a_cached((uint8_t)nation));
    ovl_23_thunk_119C(dialog_key_indianpeace_17ec, native_index);

    if ((int16_t)get_2d_table_word((uint8_t)(nation - 4), (uint8_t)other_nation) < 25) {
      report_tile_owner_value(0, get_type_value_b_cached((uint8_t)other_nation));
      ovl_23_thunk_119C(dialog_key_indiancome_17f8, native_index);
    }
  }

  return previous_flags;
}

/* ========================================================================= */
/* 4. handle_native_colony_interaction (0x022E)                              */
/* ========================================================================= */

static int16_t ovl15_native_music_track(int16_t native_id) {
  if (native_id == 0) {
    return 7;
  }
  if (native_id == 1) {
    return 6;
  }
  return 5;
}

int16_t handle_native_colony_interaction(int16_t nation,
                                         int16_t native_nation,
                                         int16_t unit_index,
                                         int16_t direction_offset) {
  int16_t wagon_unit = -1;
  int16_t colony_index = -1;
  int16_t handled = 0;
  int16_t friendly_visit = 0;
  int16_t gave_food = 0;
  int16_t acting_unit = unit_index;
  int16_t relationship_value;
  int16_t relationship_flags;
  int16_t origin_x, origin_y;
  int16_t target_x, target_y;
  int16_t unit_owner;
  int16_t tribe_alarm;
  int16_t village_angry;
  int16_t nation_hostile;
  int16_t friendly_roll;
  int16_t dialog_result;
  int16_t music_track;
  int16_t food_deficit;

  colony_set_current((uint8_t)(native_nation - 4));
  relationship_value = (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)nation);
  relationship_flags = (int16_t)colony_flag_byte_get((uint8_t)nation, (uint8_t)native_nation);

  /* First contact with this native nation */
  if ((relationship_flags & 32) == 0) {
    relationship_flags = colony_flag_or_set((uint8_t)nation, (uint8_t)native_nation, 32);
    if (ovl15_colony_row->contact_cap[nation] > 20) {
      ovl15_colony_row->contact_cap[nation] = 20;
    }

    relationship_value = (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)nation);
    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)native_nation));
    report_tile_owner_value(1, (int16_t)ovl15_native_level_names[ovl15_colony_row->tech_level][0]);
    report_tile_coordinate(0, (int32_t)ovl15_native_settlement_counts[current_colony_id]);

    if (nation < 4 && Player[nation].control == 0) {
      music_track = ovl15_native_music_track((int16_t)current_colony_id);
      if ((int16_t)turn < 20 && audio_paused != 0 && ovl15_current_colony_id_signed >= 2) {
        set_word_009A((uint8_t)music_track);
      } else {
        set_music_track_with_notify((uint8_t)music_track);
      }

      call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
      if (current_colony_id == 0) {
        dispatch_flag_action(5);
      } else if (current_colony_id == 1) {
        dispatch_flag_action(4);
      } else {
        dispatch_flag_action(3);
      }
      dialog_result = ovl_23_thunk_119C(dialog_key_indianwelcome_1803, (int16_t)current_colony_id);
    } else {
      dialog_result = 1;
    }

    if (dialog_result != 2) {
      relationship_flags = set_peace_relationship(nation, native_nation);
    } else {
      trade_overlay_apply_credit((int16_t)current_colony_id, nation, 100, 0);
      report_tile_owner_value(0, get_type_value_a_cached((uint8_t)native_nation));
      ovl_23_thunk_119C(dialog_key_indianshun_1811, (int16_t)current_colony_id);
    }

    handled = 1;
    ovl15_colony_row->attitude[nation] = 2;
    goto finish;
  }

  /* Subsequent contact: validate moving unit and adjacent target tile */
  origin_x = (int16_t)Unit[unit_index].x;
  origin_y = (int16_t)Unit[unit_index].y;
  target_x = origin_x + (int16_t)x_offsets[direction_offset];
  target_y = origin_y + (int16_t)y_offsets[direction_offset];

  if ((Unit[unit_index].flags & 0x08) != 0) {
    goto finish;
  }
  if (get_european_at_tile((uint8_t)origin_x, (uint8_t)origin_y) >= 0) {
    goto finish;
  }

  unit_owner = (int16_t)(Unit[unit_index].owner & 0x0F);
  unit_index = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);

  if (unit_owner < 4) {
    /* European unit moved adjacent to a native unit: only wagon trains interact */
    if (unit_index < 0 || Unit[unit_index].type != 12) {
      goto finish;
    }
    wagon_unit = acting_unit;
    direction_offset ^= 4;
  } else {
    /* Native brave approached a European wagon train or colony */
    if (unit_index >= 0 && Unit[unit_index].type == 12) {
      wagon_unit = unit_index;
    }
    colony_index = find_colony_at_coords_validated((uint8_t)target_x, (uint8_t)target_y);
    unit_index = acting_unit;
  }

  origin_x = (int16_t)Unit[unit_index].x;
  origin_y = (int16_t)Unit[unit_index].y;
  target_x = origin_x + (int16_t)x_offsets[direction_offset];
  target_y = origin_y + (int16_t)y_offsets[direction_offset];

  if ((int8_t)Unit[unit_index].colony_id < 0) {
    goto finish;
  }

  set_colony_by_route(Unit[unit_index].colony_id);
  tribe_alarm = ovl15_tribe_row->alarm[nation];
  village_angry = (tribe_alarm >= 128) ? 1 : 0;
  nation_hostile = (relationship_value >= 75) ? 1 : 0;
  if (ovl15_colony_row->attitude[nation] == 1) {
    village_angry = 1;
  }

  if (nation_hostile != 0) {
    goto finish;
  }

  if (village_angry != 0) {
    if (ovl15_random_in_range(1, 128) < tribe_alarm - 128) {
      goto finish;
    }
  }

  {
    int16_t roll = ovl15_random_in_range(1, 328);
    int16_t tension_excess = relationship_value - 25;
    if (tension_excess < 0) {
      tension_excess = 0;
    }
    friendly_roll = ((tension_excess << 2) + tribe_alarm <= roll) ? 1 : 0;
    friendly_visit = friendly_roll;
  }

  if (village_angry != 0 || nation_hostile != 0) {
    friendly_visit = 0;
  }
  if (friendly_visit != 0 && relationship_value >= 50) {
    friendly_visit = 0;
    ovl15_colony_row->attitude[nation] = 2;
  }

  if (nation < 4 && Player[nation].control == 0 && colony_index >= 0) {
    update_viewport_position((uint8_t)target_x, (uint8_t)target_y, 0);
    animate_unit_movement(acting_unit, 192, -1, origin_x, origin_y, target_x, target_y);
    ovl15_refresh_map_region(target_x, target_y, 2, 2, 1);
    if (ovl15_random_in_range(0, 8) == 0) {
      music_track = ovl15_native_music_track((int16_t)current_colony_id);
      set_word_009A((uint8_t)music_track);
    }
  }

  /* Evaluate native food surplus/deficit */
  ovl_12_thunk_2434();
  food_deficit = ovl15_food_demand_9e58 - ovl15_cargo_scores[0];

  /* Native settlement begs colony for food when in food deficit */
  if (food_deficit > 0 && nation_hostile == 0 && colony_index >= 0) {
    select_colony((uint8_t)colony_index);
    if (current_colony->stock[0] >= 75) {
      int16_t food_amount = current_colony->stock[0] >> 1;
      if (ovl15_random_in_range(1, 100) <= food_deficit) {
        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)native_nation));
        handled = 1;
        ovl_23_thunk_0416(1, current_colony->name);
        report_tile_coordinate(0, (int32_t)food_amount);
        report_tile_coordinate(1, (int32_t)current_colony->stock[0]);

        if (nation < 4 && Player[nation].control == 0) {
          call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
          dialog_result = ovl_23_thunk_119C(dialog_key_indianbegfood_181c, (int16_t)current_colony_id);
        } else {
          dialog_result = (nation == 2) ? 1 : 2;
        }

        if (dialog_result == 2) {
          int16_t credit_delta;
          current_colony->stock[0] -= food_amount;
          ovl15_tribe_row->alarm[nation] = 0;
          credit_delta = ((ovl15_tribe_row->state & 0x04) != 0) ? -10 : -5;
          while ((int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)nation) + credit_delta > 70) {
            credit_delta -= 5;
          }
          trade_overlay_apply_credit((int16_t)current_colony_id, nation, credit_delta, 0);
          gave_food = 1;
          if (friendly_visit == 0 && ovl15_random_in_range(0, (int16_t)difficulty) != 0) {
            goto finish;
          }
          friendly_visit = 1;
          ovl15_colony_row->attitude[nation] = 2;
        } else {
          int16_t penalty;
          ovl15_tribe_row->alarm[nation] += (ovl15_tribe_row->alarm[nation] >> 1);
          penalty = (((int16_t)difficulty + 1) >> 1) + 1;
          if ((ovl15_tribe_row->state & 0x04) != 0) {
            penalty <<= 1;
          }
          if (friendly_roll != 0) {
            penalty >>= 1;
          }
          trade_overlay_apply_credit((int16_t)current_colony_id, native_nation, penalty, 0);
          if (ovl15_colony_row->attitude[nation] == 2) {
            ovl15_colony_row->attitude[nation] = 0;
          }
          if (friendly_visit != 0) {
            goto finish;
          }
        }
      }
    }
  }

  /* Friendly gift / convert / food aid branch */
  if (friendly_visit != 0) {
    int16_t storage_limit;
    uint8_t cargo_order[16];
    int16_t cargo_index;
    int16_t random_choice;
    int16_t selected_cargo;
    int16_t gift_amount;

    if (colony_index < 0) {
      goto finish;
    }

    ovl15_colony_row->attitude[nation] = 2;
    select_colony((uint8_t)colony_index);
    storage_limit = get_difficulty_multiplier();
    ovl15_tribe_row->alarm[nation] = 0;
    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)native_nation));

    /* Chance for a mission to produce an Indian convert */
    if ((int16_t)(ovl15_tribe_row->mission & 0x0F) == nation) {
      int16_t convert_chance = (int16_t)ovl15_colony_row->tech_level + 2;
      if ((ovl15_tribe_row->mission & 0x10) != 0) {
        convert_chance <<= 1;
      }
      if (ovl15_random_in_range(0, 15) < convert_chance) {
        int16_t new_unit;
        if (nation < 4 && Player[nation].control == 0) {
          ovl_23_thunk_0416(0, current_colony->name);
          ovl_23_thunk_119C(dialog_key_indiansconvert_182a, (int16_t)current_colony_id);
        }
        new_unit = create_unit(0, current_colony->nation, current_colony->x, current_colony->y);
        unit_index = new_unit;
        if (new_unit < 0) {
          goto finish;
        }
        Unit[new_unit].profession = 27;
        handled = 1;
        goto finish;
      }
    }

    /* Native settlement gifts food to a starving colony */
    if (ovl15_cargo_scores[0] > ovl15_food_demand_9e58 && gave_food == 0 && current_colony->stock[0] <= 25) {
      int16_t gift_food = 75 - current_colony->stock[0];
      report_tile_coordinate(0, (int32_t)gift_food);
      current_colony->stock[0] += gift_food;
      if (nation < 4 && Player[nation].control == 0) {
        call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
        ovl_23_thunk_119C(dialog_key_indiangivefood_1839, (int16_t)current_colony_id);
      }
      handled = 1;
      goto finish;
    }

    /* Native settlement gifts surplus goods */
    ovl15_cargo_scores[0] = 0;
    for (cargo_index = 0; cargo_index < 16; ++cargo_index) {
      cargo_order[cargo_index] = (uint8_t)cargo_index;
      if (current_colony->stock[cargo_index] > storage_limit - 10) {
        ovl15_cargo_scores[cargo_index] = 1;
      }
    }
    ovl15_sort_scores(16, ovl15_cargo_scores, cargo_order);

    random_choice = ovl15_random_in_range(1, 3);
    for (;;) {
      int16_t candidate_accepted = 1;
      selected_cargo = (int16_t)(int8_t)cargo_order[16 - random_choice];
      if (selected_cargo == 7 && ovl15_colony_row->tech_level < 2) {
        candidate_accepted = 0;
      }
      if (selected_cargo == 0) {
        candidate_accepted = 0;
      }
      if (candidate_accepted != 0) {
        break;
      }
      ++random_choice;
    }

    gift_amount = (int16_t)(100 / ((int16_t)ovl15_commodity_price[current_colony->nation][selected_cargo] + 1));
    {
      int16_t score_cap = ovl15_cargo_scores[16 - random_choice] + 5;
      if (gift_amount > score_cap) {
        gift_amount = score_cap;
      }
      if (gift_amount > 100) {
        gift_amount = 100;
      }
      if (gift_amount < 5) {
        gift_amount = 5;
      }
      {
        int16_t room = storage_limit - current_colony->stock[selected_cargo];
        if (gift_amount > room) {
          gift_amount = room;
        }
      }
      if (gift_amount < 2) {
        gift_amount = 2;
      }
    }

    ovl_23_thunk_0416(1, current_colony->name);
    report_tile_coordinate(0, (int32_t)gift_amount);
    report_tile_owner_value(2, (int16_t)cargo_resource_names[selected_cargo]);
    current_colony->stock[selected_cargo] += gift_amount;

    if (nation < 4 && Player[nation].control == 0) {
      call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
      ovl_23_thunk_119C(dialog_key_indiangivestuff_1848, (int16_t)current_colony_id);
    }
    handled = 1;
    goto finish;
  }

  /* Demand tribute from a colony or wagon train if not already at attitude == 2 */
  if (ovl15_colony_row->attitude[nation] != 2 && (colony_index >= 0 || wagon_unit >= 0)) {
    if (colony_index >= 0) {
      int16_t selected_cargo = -1;
      int16_t best_score = 0;
      int16_t demand_qty = 0;
      int16_t cargo_index;

      select_colony((uint8_t)colony_index);
      for (cargo_index = 0; cargo_index < 16; ++cargo_index) {
        int16_t qty = current_colony->stock[cargo_index];
        int16_t candidate_score;
        int16_t weighted_score;
        if (qty > 100) {
          qty = 100;
        }
        candidate_score = (int16_t)ovl15_commodity_price[nation][cargo_index];
        if (cargo_index == 8) {
          candidate_score = candidate_score - (int16_t)ovl15_colony_row->horses + 10;
        }
        if (cargo_index == 15) {
          candidate_score += ovl15_random_in_range(1, 4) - (int16_t)ovl15_colony_row->tech_level
                           + (int16_t)difficulty + 4;
        }
        weighted_score = candidate_score * qty;
        if (weighted_score > best_score) {
          best_score = weighted_score;
          selected_cargo = cargo_index;
          demand_qty = qty;
        }
      }

      if (selected_cargo < 0) {
        /* Colony had nothing to demand; fall through to friendly comment */
        colony_index = -1;
      } else {
        ovl15_colony_row->attitude[nation] = 1;
        if (ovl15_random_in_range(0, (int16_t)difficulty + 1) == 0) {
          demand_qty >>= 1;
        }

        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)nation));
        report_tile_owner_value(1, get_type_value_b_cached((uint8_t)native_nation));
        report_tile_owner_value(2, (int16_t)cargo_resource_names[selected_cargo]);
        ovl_23_thunk_0416(3, current_colony->name);
        report_tile_coordinate(0, (int32_t)demand_qty);

        if (nation < 4 && Player[nation].control == 0) {
          music_track = ovl15_native_music_track((int16_t)current_colony_id);
          set_music_track_with_notify((uint8_t)music_track);
          call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
          dialog_result = ovl_23_thunk_119C(dialog_key_indiancity_1866, (int16_t)current_colony_id);
        } else {
          int16_t defender = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);
          dialog_result = (selected_cargo == 15) ? 1 : 2;
          if (get_unit_type_capability((uint8_t)defender, (enum UnitChainQuery)10) != 0) {
            dialog_result = 1;
          }
        }

        if (dialog_result == 2) {
          int16_t credit_delta;
          ovl15_tribe_row->alarm[nation] = 0;
          credit_delta = (int16_t)((best_score << 2) / -100);
          while ((int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)nation) + credit_delta > 70) {
            credit_delta -= 5;
          }
          trade_overlay_apply_credit((int16_t)current_colony_id, nation, credit_delta, 0);
          current_colony->stock[selected_cargo] -= demand_qty;

          if (selected_cargo == 15) {
            if (unit_type_check_b((uint8_t)unit_index) == 0) {
              Unit[unit_index].type += 1;
            } else {
              ovl15_colony_row->muskets += 1;
            }
          }
          if (selected_cargo == 8) {
            if (unit_type_check_a((uint8_t)unit_index) == 0) {
              Unit[unit_index].type += 2;
            } else {
              ovl15_colony_row->horse_stock += 50;
            }
            ovl15_colony_row->horses += 1;
          }
          handled = 1;
          goto finish;
        } else {
          ovl15_tribe_row->alarm[nation] += 128;
          handled = 1;
          goto finish;
        }
      }
    }

    if (colony_index < 0 && wagon_unit >= 0) {
      int16_t selected_cargo = get_sorted_pos((uint8_t)wagon_unit, 0);
      int16_t demand_qty = (int16_t)get_nibble((uint8_t)wagon_unit, 0);

      ovl15_colony_row->attitude[nation] = 1;
      report_tile_owner_value(0, get_type_value_b_cached((uint8_t)nation));
      report_tile_owner_value(1, get_type_value_b_cached((uint8_t)native_nation));
      report_tile_owner_value(2, (int16_t)cargo_resource_names[selected_cargo]);
      report_tile_coordinate(0, (int32_t)demand_qty);

      if (nation < 4 && Player[nation].control == 0) {
        music_track = ovl15_native_music_track((int16_t)current_colony_id);
        set_music_track_with_notify((uint8_t)music_track);
        update_viewport_position((uint8_t)target_x, (uint8_t)target_y, 0);
        animate_unit_movement(acting_unit, 192, -1, origin_x, origin_y, target_x, target_y);
        ovl15_refresh_map_region(target_x, target_y, 2, 2, 1);
        call_draw_self_rect(Unit[unit_index].x, Unit[unit_index].y);
        dialog_result = ovl_23_thunk_119C(dialog_key_indianwagons_1871, (int16_t)current_colony_id);
      } else {
        dialog_result = 1;
      }

      if (dialog_result == 1) {
        int16_t price = (int16_t)ovl15_commodity_price[nation][selected_cargo];
        int16_t credit_delta = (int16_t)(((price * demand_qty) << 2) / -100);
        ovl15_tribe_row->alarm[nation] = 0;
        trade_overlay_apply_credit((int16_t)current_colony_id, nation, credit_delta, 0);
        sorted_list_reindex((uint8_t)wagon_unit, 0);
        handled = 1;
        goto finish;
      } else {
        ovl15_tribe_row->alarm[nation] += 128;
        handled = 1;
        goto finish;
      }
    }
  }

  /* Peaceful comment when nothing was demanded */
  if (ovl15_colony_row->attitude[nation] == 2 || (colony_index < 0 && wagon_unit < 0)) {
    if (nation < 4 && Player[nation].control == 0) {
      report_tile_owner_value(0, get_type_value_b_cached((uint8_t)native_nation));
      report_tile_owner_value(1, get_type_value_a_cached((uint8_t)nation));
      ovl_23_thunk_119C(dialog_key_indiancomment_1858, (int16_t)current_colony_id);
    }
    ovl15_tribe_row->alarm[nation] = 0;
  }

finish:
  if (handled != 0 && (Unit[acting_unit].owner & 0x0F) >= 4) {
    update_unit_field_02((uint8_t)acting_unit);
  }
  return handled;
}

/* ========================================================================= */
/* 5. append_great_message (0x102A)                                          */
/* ========================================================================= */

void append_great_message(int16_t field, uint8_t *suffix, int16_t line_index) {
  uint8_t message_buffer[80];
  uint8_t *message_text = message_buffer;
  int16_t line_cursor;

  crt_strcpy(message_buffer, dialog_key_great_187e);
  crt_strcat(message_buffer, suffix);

  if (ovl_24_thunk_1928(dialog_key_game_087c, message_buffer) == 0) {
    for (line_cursor = 0; line_cursor <= line_index; ++line_cursor) {
      message_text = ovl_24_thunk_191C();
    }
  }

  ovl_23_thunk_0416((uint16_t)field, message_text);
  ovl_24_thunk_1FB8();
}

/* ========================================================================= */
/* 6. append_meekness_message (0x1092)                                       */
/* ========================================================================= */

void append_meekness_message(int16_t field, int16_t variant) {
  uint8_t message_buffer[80];
  uint8_t *message_text = message_buffer;

  if (ovl_24_thunk_1928(dialog_key_game_087c, dialog_key_meekness_1884) == 0) {
    int16_t line_count = ((uint16_t)variant < 1U) ? 2 : 1;
    int16_t line_cursor;
    for (line_cursor = 0; line_cursor < line_count; ++line_cursor) {
      message_text = ovl_24_thunk_191C();
    }
  }

  ovl_23_thunk_0416((uint16_t)field, message_text);
  ovl_24_thunk_1FB8();
}

/* ========================================================================= */
/* 7. evaluate_nation_relationship (0x10EC)                                  */
/* ========================================================================= */

int16_t evaluate_nation_relationship(int16_t nation, int16_t other_nation) {
  int16_t viewed_nation;
  int16_t relation_score;
  int16_t scan_index;
  int16_t our_strength_sum;
  int16_t their_strength_sum;
  int16_t contested_regions;

  if (last_ranked_nation == (uint8_t)display_lookup_primary_index) {
    return 0;
  }
  if ((int16_t)turn < 40) {
    return 0;
  }
  if (ovl15_colony_pop[nation] < 8 && ovl15_colony_pop[other_nation] < 8) {
    return 0;
  }

  viewed_nation = display_lookup_primary_index;
  if ((ovl15_nations[nation].flags & 0x04) != 0) {
    return 0;
  }
  if ((ovl15_nations[other_nation].flags & 0x04) != 0) {
    return 0;
  }

  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)viewed_nation) & 0x60) == 0x20) {
    if (ovl15_nation_attack_total[viewed_nation] > ovl15_nation_attack_total[nation]) {
      return 0;
    }
    if (ovl15_nation_colonists[viewed_nation] > ovl15_nation_colonists[nation]) {
      return 0;
    }
  }

  if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)viewed_nation) & 0x60) == 0x20) {
    if (ovl15_nation_attack_total[viewed_nation] > ovl15_nation_attack_total[other_nation]) {
      return 0;
    }
    if (ovl15_nation_colonists[viewed_nation] > ovl15_nation_colonists[nation]) {
      return 0;
    }
  }

  relation_score = 0;
  for (scan_index = 0; scan_index < 4; ++scan_index) {
    if (scan_index == nation || scan_index == other_nation) {
      continue;
    }
    if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)scan_index) & 0x60) == 0x20) {
      ++relation_score;
    }
  }

  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 0x60) != 0x20) {
    ++relation_score;
  }

  relation_score -= (int16_t)ovl15_nation_personality[nation][0];

  contested_regions = 0;
  our_strength_sum = 0;
  their_strength_sum = 1;

  for (scan_index = 1; scan_index < 15; ++scan_index) {
    if (ovl15_region_colonies[nation][scan_index] != 0) {
      int16_t combined = (int16_t)(ovl15_region_units[nation][scan_index] >> 1)
                       + (int16_t)(ovl15_region_land_attack[nation][scan_index] >> 1);
      if (combined < (int16_t)ovl15_region_land_attack[other_nation][scan_index]) {
        return 0;
      }
    }

    if (ovl15_region_land_attack[nation][scan_index] != 0
        && ovl15_region_units[other_nation][scan_index] != 0) {
      our_strength_sum += (int16_t)ovl15_region_land_attack[nation][scan_index];
      their_strength_sum += ((int16_t)ovl15_region_land_attack[other_nation][scan_index]
                          + (int16_t)ovl15_region_units[other_nation][scan_index]) >> 1;
      ++contested_regions;
    }
  }

  if (((our_strength_sum << 2) / their_strength_sum) < relation_score + 4 && contested_regions != 0) {
    return 0;
  }
  return 1;
}

/* ========================================================================= */
/* 8. clear_orders_near_native_nation (0x12D0)                               */
/* ========================================================================= */

void clear_orders_near_native_nation(int16_t native_nation, int16_t unit_owner) {
  int16_t unit_index;

  for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
    uint8_t owner = (uint8_t)(Unit[unit_index].owner & 0x0F);
    uint8_t unit_type = Unit[unit_index].type;
    int16_t unit_x, unit_y;
    int16_t adjacent_native = 0;
    int16_t dir;

    if (owner != (uint8_t)unit_owner) {
      continue;
    }
    if (unit_type >= 13 && unit_type <= 18) {
      continue;
    }
    if (ovl15_unit_types[unit_type].combat_attack_base <= 1) {
      continue;
    }

    unit_x = (int16_t)Unit[unit_index].x;
    unit_y = (int16_t)Unit[unit_index].y;
    if (check_bounds_2d((uint8_t)unit_x, (uint8_t)unit_y) == 0) {
      continue;
    }

    for (dir = 0; dir < 8 && adjacent_native == 0; ++dir) {
      int16_t nx = unit_x + (int16_t)x_offsets[dir];
      int16_t ny = unit_y + (int16_t)y_offsets[dir];
      if (get_indian_nation_at_tile((uint8_t)nx, (uint8_t)ny) == native_nation) {
        adjacent_native = 1;
      }
    }

    if (adjacent_native != 0 && (Unit[unit_index].order == 5 || Unit[unit_index].order == 6)) {
      Unit[unit_index].order = 0;
    }
  }
}

/* ========================================================================= */
/* 9. update_diplomatic_relationship (0x13B0)                                */
/* ========================================================================= */

void update_diplomatic_relationship(int16_t nation, int16_t other_nation) {
  uint16_t flags;

  if ((game_options & 0x01) != 0) {
    return;
  }

  if (((nation + (int16_t)turn + other_nation) % 3) != 0) {
    if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 32) != 0) {
      return;
    }
  }

  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 2) != 0) {
    return;
  }
  if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)nation) & 2) != 0) {
    return;
  }

  report_tile_owner_value(0, get_type_value_b_cached((uint8_t)nation));
  report_tile_owner_value(1, get_type_value_b_cached((uint8_t)other_nation));

  if (evaluate_nation_relationship(nation, other_nation) == 0
      && evaluate_nation_relationship(other_nation, nation) == 0) {
    if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) == 0) {
      ovl15_show_status_dialog(dialog_key_signtreaty_188d, 2);
      colony_flag_or_set((uint8_t)nation, (uint8_t)other_nation, 64);
      clear_orders_near_native_nation(nation, other_nation);
      clear_orders_near_native_nation(other_nation, nation);
      ovl15_nations[nation].relation_timer[other_nation] = 1;
      ovl15_nations[other_nation].relation_timer[nation] = 1;
    }
    return;
  }

  flags = colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation);
  if ((flags & 64) == 0 && (flags & 32) != 0) {
    return;
  }

  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0) {
    ovl15_show_status_dialog(dialog_key_canceltreaty_1898, 2);
  } else {
    ovl15_show_status_dialog(dialog_key_declarewar_18a5, 2);
  }

  ovl15_nations[nation].relation_timer[other_nation] = 0;
  ovl15_nations[other_nation].relation_timer[nation] = 0;
  colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 64);
}

/* ========================================================================= */
/* 10. handle_diplomatic_encounter (0x153E)                                  */
/* ========================================================================= */

int16_t handle_diplomatic_encounter(int16_t nation,
                                    int16_t other_nation,
                                    int16_t unit_index,
                                    int16_t direction_offset,
                                    int16_t mode) {
  int16_t selected_cargo = -1;
  int16_t handled = 0;
  int16_t player_leverage = 0;
  int16_t tribute_amount = 0;
  int16_t wants_war = 0;
  int16_t jealousy_flag = 0;
  int16_t manly = 0;
  int16_t encounter_mode = 0;
  int16_t refuse_peace = 0;
  int16_t withdrew_siege = 0;
  int16_t is_usa = 0;
  int16_t player_siege_strength = 0;
  int16_t other_siege_strength = 0;
  int16_t other_siege_present = 0;
  int16_t grudge_flag = 0;
  int16_t initial_wants_war = 0;
  int16_t last_contact_turn = 0;
  int16_t relationship_flags = 0;
  int16_t nearby_colony = -1;
  int16_t player_colony = -1;
  int16_t demand_cargo_qty = 0;
  int16_t war_load = 0;
  int16_t smite_target = -1;
  int16_t old_peace = 0;
  int16_t dialog_result = 0;
  uint8_t message_buffer[80];
  uint8_t descriptor_buffer[20];
  int16_t region;
  int16_t colony_idx;
  int16_t candidate;

  rank_european_nations();

  if (nation >= 4 || Player[nation].control != 0) {
    update_diplomatic_relationship(nation, other_nation);
    handled = 1;
    goto finalize_timer;
  }

  if ((game_options & 0x01) != 0) {
    goto finalize_timer;
  }

  encounter_mode = mode;
  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 32) == 0) {
    encounter_mode = 1;
    dispatch_flag_action(10);
  }

  if (ovl15_last_contact_turn[other_nation] + 16 <= (int16_t)turn) {
    encounter_mode = 1;
    colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 16);
  }

  relationship_flags = (int16_t)(colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 16);
  if (encounter_mode == 0) {
    goto finalize_timer;
  }

  switch (other_nation) {
    case 0: decode_sound_flags(0x8020); break;
    case 1: decode_sound_flags(0x8021); break;
    case 2: decode_sound_flags(0x8022); break;
    case 3: decode_sound_flags(0x8023); break;
    default: break;
  }

  if ((ovl15_nations[other_nation].flags & 0x04) != 0) {
    is_usa = 1;
  }

  turn_overlay_nation_turn_handler(nation);
  last_contact_turn = ovl15_last_contact_turn[other_nation];
  ovl15_last_contact_turn[other_nation] = (int16_t)turn;
  handled = 1;

  /* Evaluate regional military balance and leverage */
  for (region = 1; region < 15; ++region) {
    uint8_t colony_thresh = (wagon_train_limit_by_nation[other_nation] > 1) ? 1 : 0;
    if (ovl15_region_colonies[other_nation][region] > colony_thresh
        && ovl15_region_units[other_nation][region] < ovl15_region_active_attack[nation][region]) {
      int16_t shift = (difficulty < 1) ? 2 : 1;
      int16_t ratio = (int16_t)ovl15_region_active_attack[nation][region]
                    / ((int16_t)ovl15_region_units[other_nation][region] + 1);
      player_leverage += (int16_t)(ratio << shift);
      continue;
    }

    if (ovl15_region_active_attack[nation][region] != 0
        && ovl15_region_active_attack[other_nation][region] != 0) {
      wants_war = 1;
    }
    if (ovl15_region_active_attack[other_nation][region] != 0
        && ovl15_region_colonists[nation][region] > 4) {
      wants_war = 1;
    }

    if (ovl15_region_colonies[nation][region] != 0) {
      if (ovl15_region_colonies[other_nation][region] > 1) {
        tribute_amount += (int16_t)ovl15_region_active_attack[other_nation][region]
                        - (int16_t)ovl15_region_active_attack[nation][region];
      } else {
        tribute_amount += (int16_t)ovl15_region_active_attack[other_nation][region];
      }
    } else {
      int16_t diff = (int16_t)ovl15_region_active_attack[other_nation][region]
                   - (int16_t)ovl15_region_active_attack[nation][region];
      int16_t shift = (ovl15_region_colonies[other_nation][region] < 1) ? 2 : 1;
      tribute_amount += (diff >> shift);
    }
  }

  /* Evaluate colonies under siege by either nation */
  for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
    int16_t matched_owner = -1;
    int16_t center_strength = 0;
    int16_t total_strength = 0;
    int16_t nearby_support;

    select_colony((uint8_t)colony_idx);
    if (current_colony->nation != (uint8_t)nation
        && current_colony->nation != (uint8_t)other_nation) {
      continue;
    }

    nearby_support = measure_nearby_unit_capabilities(&matched_owner, &center_strength,
                                                      &total_strength, other_nation);
    if (matched_owner == other_nation) {
      tribute_amount += (nearby_support << 1);
      if (center_strength == 0 || total_strength > 1) {
        if (player_leverage != 0) {
          --player_leverage;
        }
        wants_war = 1;
      }
      {
        int16_t col_region = find_colony_at_tile(current_colony->x, current_colony->y);
        if (ovl15_region_colonies[other_nation][col_region] == 0) {
          nearby_support <<= 1;
        }
      }
      other_siege_strength += nearby_support;
      other_siege_present = 1;
    }

    if (matched_owner == nation) {
      player_siege_strength += nearby_support;
      tribute_amount -= (total_strength << 1);
    }
  }

  if (last_ranked_nation == (uint8_t)nation
      && (int16_t)turn >= 80
      && wagon_train_limit_by_nation[nation] > 3
      && wagon_train_limit_by_nation[other_nation] > 1) {
    jealousy_flag = 1;
  }

  grudge_flag = (int16_t)(ovl15_nations[other_nation].relation_flags[nation] & 0x02);
  if (jealousy_flag != 0
      || (grudge_flag != 0
          && (uint8_t)(ovl15_nation_active_attack[other_nation] * 3) > ovl15_nation_active_attack[nation])) {
    wants_war = 1;
    player_leverage = 0;
    tribute_amount = ovl15_clamp_i16(tribute_amount,
                                     (int16_t)((uint16_t)difficulty * 200U + 100U),
                                     9900);
  }

  if (relationship_flags != 0) {
    wants_war = 1;
  }
  if (player_leverage != 0) {
    wants_war = 0;
    manly = 0;
  }

  /* Founding Father Benjamin Franklin (bit 19) prevents European wars */
  if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
    jealousy_flag = 0;
    wants_war = 0;
    if (last_contact_turn < 0) {
      last_contact_turn = 0;
    }
  }

  if (grudge_flag == 0 && (10 - (int16_t)difficulty) * 10 > (int16_t)turn) {
    jealousy_flag = 0;
    wants_war = 0;
    if (last_contact_turn < 0) {
      last_contact_turn = 0;
    }
  }

  /* Scale tribute demand by difficulty, turn, and nation size */
  tribute_amount = (int16_t)(((((int16_t)difficulty + 8) * tribute_amount) * 10) / 100);
  if (grudge_flag != 0) {
    tribute_amount <<= 1;
  } else if (last_contact_turn < 0) {
    tribute_amount >>= 2;
  } else {
    if ((int16_t)turn < 50) {
      tribute_amount >>= 1;
    } else if ((int16_t)turn < 100) {
      tribute_amount -= (tribute_amount >> 2);
    }
    if (wagon_train_limit_by_nation[nation] <= 2 && ovl15_nation_colonists[nation] < 8) {
      tribute_amount >>= 1;
    }
  }

  tribute_amount = ovl15_clamp_i16((((int16_t)difficulty + 1) * tribute_amount) >> 3, 0, 400) * 50;
  if (relationship_flags != 0) {
    tribute_amount += ((int16_t)difficulty + 1) * 500;
  }

  if (ovl15_active_nation_rec->gold < (int32_t)tribute_amount) {
    int32_t cur_gold = ovl15_active_nation_rec->gold;
    if ((cur_gold << 1) > (int32_t)tribute_amount && cur_gold >= 300) {
      tribute_amount = (int16_t)crt_signed_long_divide(cur_gold, 50) * 50;
    }
  }

  if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
    tribute_amount >>= 1;
  }

  if (tribute_amount == 0
      || (uint8_t)(ovl15_nation_active_attack[other_nation] * 3) < ovl15_nation_active_attack[nation]) {
    wants_war = 0;
  }
  if (wants_war != 0) {
    manly = 1;
  }
  initial_wants_war = wants_war;

  /* Check if the other nation's unit is adjacent to a player colony to demand cargo */
  if ((int16_t)(Unit[unit_index].owner & 0x0F) == other_nation) {
    int16_t adj_x = (int16_t)Unit[unit_index].x + (int16_t)x_offsets[direction_offset];
    int16_t adj_y = (int16_t)Unit[unit_index].y + (int16_t)y_offsets[direction_offset];
    nearby_colony = ovl15_find_nearest_colony((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y,
                                              other_nation, -1);
    player_colony = find_colony_at_coords_validated((uint8_t)adj_x, (uint8_t)adj_y);

    if (player_colony >= 0 && nearby_colony >= 0) {
      int16_t other_storage;
      int16_t min_value;
      int16_t best_value = 0;

      select_colony((uint8_t)nearby_colony);
      other_storage = get_difficulty_multiplier();
      select_colony((uint8_t)player_colony);

      min_value = (tribute_amount / 10) * ((int16_t)difficulty - 2) + (tribute_amount >> 1);
      for (candidate = 0; candidate < 16; ++candidate) {
        int16_t room = other_storage - Colony[nearby_colony].stock[candidate];
        int16_t qty = (room > current_colony->stock[candidate]) ? current_colony->stock[candidate] : room;
        int16_t val = qty * (int16_t)ovl15_commodity_price[other_nation][candidate];
        if (val >= min_value && val >= best_value) {
          best_value = val;
          selected_cargo = candidate;
          demand_cargo_qty = qty;
        }
      }
    }
  }

  /* Count existing wars of other_nation and pick potential mercenary target */
  war_load = (grudge_flag != 0) ? -2 : 0;
  smite_target = -1;

  for (candidate = 0; candidate < 8; ++candidate) {
    colony_set_current((uint8_t)candidate);
    if ((ovl15_colony_row->flags & 0x80) != 0) {
      continue;
    }
    if ((int16_t)get_2d_table_word((uint8_t)candidate, (uint8_t)other_nation) >= 75
        || (colony_flag_byte_get((uint8_t)nation, (uint8_t)(candidate + 4)) & 2) != 0) {
      if ((int16_t)ovl15_nation_attack_total[other_nation] < (int16_t)ovl15_native_defense[candidate]) {
        ++war_load;
      }
      ++war_load;
      if ((int16_t)get_2d_table_word((uint8_t)candidate, (uint8_t)nation) < 75
          && (colony_flag_byte_get((uint8_t)nation, (uint8_t)(candidate + 4)) & 2) == 0) {
        smite_target = candidate + 4;
      }
    }
  }

  for (candidate = 0; candidate < 4; ++candidate) {
    if (candidate == nation || candidate == other_nation || candidate == display_lookup_secondary_index) {
      continue;
    }
    if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)candidate) & 0x60) == 0x20) {
      if ((int16_t)(ovl15_nation_attack_total[candidate] << 2) > (int16_t)ovl15_nation_attack_total[other_nation]) {
        ++war_load;
      }
      if (ovl15_nation_attack_total[candidate] > ovl15_nation_attack_total[other_nation]) {
        ++war_load;
      }
      if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)candidate) & 64) != 0) {
        smite_target = candidate;
      }
    }
  }

  war_load -= (int16_t)ovl15_nation_personality[other_nation][0];
  if (ovl15_nation_attack_total[other_nation] > ovl15_nation_attack_total[nation]) {
    --war_load;
  }

  if (jealousy_flag == 0) {
    int16_t peace_thresh = ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) == 0) ? 1 : 0;
    if (war_load > peace_thresh) {
      wants_war = 0;
      if (ovl15_random_in_range(0, 1) != 0) {
        tribute_amount = 0;
      }
    }
  }

  if (mode == 0 && wants_war == 0 && player_leverage != 0
      && (colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0) {
    goto finalize_timer;
  }

  if (wants_war != 0
      && (colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0
      && (grudge_flag != 0 || ovl15_nation_attack_total[other_nation] < ovl15_nation_attack_total[nation])) {
    refuse_peace = 1;
    wants_war = 0;
    manly = 0;
  }

  /* Greeting dialog */
  crt_strcpy(descriptor_buffer, (manly != 0) ? dialog_key_manly_18b5 : dialog_key_meek_18b0);
  message_buffer[0] = 0;
  append_unit_type_format(message_buffer, ovl15_difficulty_names[difficulty]);
  ovl_dispatch_50(message_buffer);
  crt_strcat(message_buffer, Player[nation].name);

  ovl_23_thunk_0416(0, message_buffer);
  ovl_23_thunk_0416(1, Player[other_nation].country);
  append_great_message(2, dialog_key_kings_18bb, other_nation);
  append_great_message(3, dialog_key_deeds_18c1, other_nation);

  crt_strcpy(message_buffer, dialog_key_hello_18c7);
  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 32) == 0) {
    if (Unit[unit_index].type >= 13 && Unit[unit_index].type <= 18) {
      crt_strcat(message_buffer, dialog_key_ahoy_18cd);
    } else {
      crt_strcat(message_buffer, dialog_key_first_18d2);
    }
  } else {
    crt_strcat(message_buffer, descriptor_buffer);
  }
  if (is_usa != 0) {
    crt_strcpy(message_buffer, dialog_key_hellousa_18d8);
  }
  ovl_23_thunk_2688(message_buffer, other_nation);

  /* Request to join war against a common foe */
  if (smite_target >= 0 && relationship_flags == 0
      && (colony_flag_byte_get((uint8_t)nation, (uint8_t)smite_target) & 32) != 0) {
    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)smite_target));
    if (smite_target < 4) {
      crt_strcpy(message_buffer, dialog_key_apostates_18e1);
      append_meekness_message(1, (manly < 1) ? 1 : 0);
      if (is_usa != 0) {
        crt_strcat(message_buffer, dialog_key_usa_17e8);
      }
    } else {
      crt_strcpy(message_buffer, dialog_key_heathen_18eb);
      report_tile_owner_value(1, get_type_value_b_cached((uint8_t)smite_target));
      if (is_usa != 0) {
        crt_strcat(message_buffer, dialog_key_usa_17e8);
        ovl_23_thunk_0416(0, Player[other_nation].country);
      } else {
        report_tile_owner_value(0, get_type_value_a_cached((uint8_t)smite_target));
      }
    }

    dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);
    if (dialog_result == 2) {
      wants_war = 0;
      if (ovl15_random_in_range(0, 1) != 0) {
        tribute_amount = 0;
      }
      if (smite_target < 4) {
        colony_flag_and_clear((uint8_t)nation, (uint8_t)smite_target, 64);
        ovl15_nations[smite_target].relation_flags[nation] |= 0x02;
      } else {
        trade_overlay_apply_credit(smite_target - 4, nation, 100, 0);
      }
    }
  }

  /* Demand to recall privateers */
  if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)nation) & 128) != 0
      && relationship_flags == 0
      && ovl15_nation_piracy_table[nation][0] != 0) {
    append_great_message(0, dialog_key_leader_18f3, other_nation);
    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)nation));
    ovl_23_thunk_0416(2, Player[other_nation].country);
    append_meekness_message(3, manly);
    crt_strcpy(message_buffer, dialog_key_piracy_18fa);
    if (is_usa != 0) {
      crt_strcat(message_buffer, dialog_key_usa_17e8);
      ovl_23_thunk_0416(0, Player[other_nation].country);
    }

    dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);
    if (dialog_result == 2) {
      int16_t saved_unit = unit_index;
      int16_t recalled = 0;
      int16_t u;
      for (u = 0; u < (int16_t)unit_count; ++u) {
        if ((int16_t)(Unit[u].owner & 0x0F) == nation && Unit[u].type == 16) {
          if (Unit[u].x != (uint8_t)(nation - 20)) {
            ++recalled;
          }
          disband_excess_sea_units((uint8_t)u);
          ovl15_move_and_continue_unit(u, nation - 20, nation - 20);
          Unit[u].goto_x = ovl15_nations[nation].departure_x;
          Unit[u].goto_y = ovl15_nations[nation].departure_y;
        }
      }
      ovl15_nations[other_nation].relation_flags[nation] &= (uint8_t)~0x80U;
      if (recalled != 0 && ovl15_random_in_range(0, recalled) != 0) {
        wants_war = 0;
      }
      tribute_amount /= (recalled + 1);
      unit_index = saved_unit;
    }
  }

  /* Demand to withdraw besieging player units */
  if (relationship_flags == 0) {
    int16_t pop_quarter = (int16_t)(ovl15_colony_pop[other_nation] >> 2);
    if (pop_quarter <= player_siege_strength
        || (player_siege_strength > 12 && ovl15_random_in_range(0, 4) == 0)) {
      append_great_message(0, dialog_key_leader_1901, other_nation);
      report_tile_owner_value(1, get_type_value_b_cached((uint8_t)nation));
      report_tile_owner_value(2, get_type_value_b_cached((uint8_t)other_nation));
      append_meekness_message(3, manly);
      crt_strcpy(message_buffer, dialog_key_sieges_1908);
      if (is_usa != 0) {
        crt_strcat(message_buffer, dialog_key_usa_17e8);
        ovl_23_thunk_0416(0, Player[other_nation].country);
      }

      dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);
      if (dialog_result == 2) {
        int16_t u;
        tribute_amount -= player_siege_strength * 100;
        if (tribute_amount < 0) {
          tribute_amount = 0;
        }
        withdrew_siege = 1;
        wants_war = 0;
        for (u = 0; u < (int16_t)unit_count; ++u) {
          int16_t ux, uy, dir, near_other = 0;
          if ((int16_t)(Unit[u].owner & 0x0F) != nation) {
            continue;
          }
          if (Unit[u].type >= 13 && Unit[u].type <= 18) {
            continue;
          }
          if (ovl15_unit_types[Unit[u].type].combat_attack_base <= 1) {
            continue;
          }
          ux = (int16_t)Unit[u].x;
          uy = (int16_t)Unit[u].y;
          if (check_bounds_2d((uint8_t)ux, (uint8_t)uy) == 0) {
            continue;
          }
          for (dir = 0; dir < 8 && near_other == 0; ++dir) {
            int16_t tx = ux + (int16_t)x_offsets[dir];
            int16_t ty = uy + (int16_t)y_offsets[dir];
            if (get_indian_nation_at_tile((uint8_t)tx, (uint8_t)ty) == other_nation) {
              near_other = 1;
            }
          }
          if (near_other != 0) {
            ovl15_move_unit_to_tile(u, nation - 20, nation - 20);
            Unit[u].goto_x = ovl15_nations[nation].departure_x;
            Unit[u].goto_y = ovl15_nations[nation].departure_y;
          }
        }
      }
    }
  }

  /* Demand gold tribute */
  if (tribute_amount != 0 && manly == 1 && ovl15_active_nation_rec->gold > (int32_t)tribute_amount) {
    append_great_message(0, dialog_key_leader_190f, other_nation);
    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)nation));
    ovl_23_thunk_0416(2, Player[other_nation].country);
    report_tile_coordinate(0, (int32_t)tribute_amount);
    crt_strcpy(message_buffer, dialog_key_tribute_1916);
    if (is_usa != 0) {
      crt_strcat(message_buffer, dialog_key_usa_17e8);
      ovl_23_thunk_0416(0, Player[other_nation].country);
    }

    dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);
    if (dialog_result == 2) {
      ovl15_active_nation_rec->gold -= (int32_t)tribute_amount;
      ovl15_nations[other_nation].gold += (int32_t)tribute_amount;
      wants_war = 0;
    }
    tribute_amount = 999;
  }

  /* Demand cargo from adjacent colony if gold tribute wasn't already asked */
  if (manly != 0 && tribute_amount != 999 && selected_cargo >= 0) {
    append_great_message(0, dialog_key_leader2_191e, other_nation);
    report_tile_coordinate(0, (int32_t)demand_cargo_qty);
    report_tile_owner_value(1, (int16_t)cargo_resource_names[selected_cargo]);
    report_tile_owner_value(2, get_type_value_b_cached((uint8_t)other_nation));
    crt_strcpy(message_buffer, dialog_key_wantstuff_1926);
    if (is_usa != 0) {
      crt_strcat(message_buffer, dialog_key_usa_17e8);
      ovl_23_thunk_0416(0, Player[other_nation].country);
    }

    dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);
    if (dialog_result == 2) {
      Colony[player_colony].stock[selected_cargo] -= demand_cargo_qty;
      Colony[nearby_colony].stock[selected_cargo] += demand_cargo_qty;
      wants_war = 0;
    }
  }

  /* War declaration outcomes */
  if (wants_war != 0
      && (colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0
      && tribute_amount > 100) {
    ovl_23_thunk_2688(dialog_key_provoke_1930, other_nation);
    colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 64);
  } else if (wants_war != 0 && tribute_amount == 999) {
    append_great_message(0, dialog_key_leader2_1938, other_nation);
    ovl_23_thunk_0416(1, Player[other_nation].country);
    set_music_track_with_notify(4);
    ovl_23_thunk_2688(dialog_key_warmanly_1940, other_nation);
    colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 64);
  } else if (wants_war != 0) {
    append_great_message(0, dialog_key_leader2_1949, other_nation);
    ovl_23_thunk_0416(1, Player[other_nation].country);
    crt_strcpy(message_buffer, dialog_key_war_1951);
    if (is_usa != 0) {
      crt_strcat(message_buffer, dialog_key_usa_17e8);
    }
    ovl_23_thunk_2688(message_buffer, other_nation);
  }

  /* Peace negotiation when currently at war and AI doesn't want war */
  old_peace = 0;
  if (wants_war == 0 && (colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) == 0) {
    append_great_message(0, dialog_key_leader2_1955, other_nation);
    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)nation));
    report_tile_owner_value(2, get_type_value_b_cached((uint8_t)other_nation));

    if (is_usa != 0) {
      dialog_result = 1;
    } else {
      dialog_result = ovl_23_thunk_2688(dialog_key_worthy_195d, other_nation);
    }

    if (dialog_result == 1) {
      colony_flag_or_set((uint8_t)nation, (uint8_t)other_nation, 64);
      ovl15_last_contact_turn[other_nation] = (int16_t)turn + 16;
      crt_strcpy(message_buffer, dialog_key_peace_1964);
    } else {
      if (grudge_flag == 0) {
        int16_t max_hundreds = (int16_t)crt_signed_long_divide(ovl15_nations[other_nation].gold, 100);
        int16_t offer = ovl15_clamp_i16((player_leverage - 2) << 1, 0, max_hundreds) * 100;
        if (offer != 0) {
          crt_strcpy(descriptor_buffer, dialog_key_meek_196a);
          manly = 0;
          report_tile_coordinate(0, (int32_t)offer);
          dialog_result = ovl_23_thunk_2688(dialog_key_givecash_196f, other_nation);
          if (dialog_result == 1) {
            colony_flag_or_set((uint8_t)nation, (uint8_t)other_nation, 64);
            ovl15_nations[other_nation].gold -= (int32_t)offer;
            ovl15_active_nation_rec->gold += (int32_t)offer;
          }
        }
      }

      if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) == 0) {
        crt_strcpy(message_buffer, dialog_key_war_1978);
        crt_strcat(message_buffer, descriptor_buffer);
        append_great_message(0, dialog_key_leader2_197c, other_nation);
        ovl_23_thunk_0416(1, Player[other_nation].country);
        set_music_track_with_notify(4);
        ovl_23_thunk_2688(message_buffer, other_nation);
      }
    }
  } else if (wants_war == 0) {
    crt_strcpy(message_buffer, dialog_key_oldpeace_1984);
    old_peace = 1;
  }

  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0) {
    clear_orders_near_native_nation(nation, other_nation);
    clear_orders_near_native_nation(other_nation, nation);
  }

  /* Peace-time menu: withdraw / demand gift / hire mercenary */
  if (wants_war == 0 && (colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0) {
    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)nation));
    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)other_nation));
    crt_strcat(message_buffer, descriptor_buffer);

    if (old_peace != 0) {
      report_tile_owner_value(2, (int16_t)ovl15_difficulty_names[difficulty]);
      ovl_23_thunk_0416(3, Player[nation].name);
    }
    if (is_usa != 0) {
      crt_strcpy(message_buffer, dialog_key_peaceusa_198d);
      ovl_23_thunk_0416(0, Player[other_nation].country);
      report_tile_owner_value(1, get_type_value_a_cached((uint8_t)nation));
    }

    dialog_result = ovl_23_thunk_2688(message_buffer, other_nation);

    /* Option 2: Demand enemy withdraw forces near our colonies */
    if (dialog_result == 2) {
      int16_t do_withdraw = 0;
      if (other_siege_present == 0) {
        ovl_23_thunk_2688(dialog_key_nothingwithdraw_1996, other_nation);
      } else if (player_leverage != 0 && refuse_peace == 0) {
        ovl_23_thunk_2688(dialog_key_withdraw_19a6, other_nation);
        do_withdraw = 1;
      } else {
        int16_t bribe = ((int16_t)difficulty + 2) * other_siege_strength * 25;
        if (grudge_flag != 0) {
          bribe <<= 1;
        }
        if (initial_wants_war != 0) {
          bribe += (bribe >> 1);
        }
        if (withdrew_siege != 0) {
          bribe -= player_siege_strength * 50;
        }
        if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
          bribe >>= 1;
        }
        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)other_nation));
        if (bribe < 100) {
          bribe = 100;
        }

        if ((int32_t)bribe > ovl15_active_nation_rec->gold || refuse_peace != 0) {
          ovl_23_thunk_2688(dialog_key_notwithdraw_19af, other_nation);
        } else {
          int16_t sub_choice;
          report_tile_coordinate(0, (int32_t)bribe);
          sub_choice = ovl_23_thunk_2688(dialog_key_maybewithdraw_19bb, other_nation);
          if (sub_choice == 1) {
            ovl15_active_nation_rec->gold -= (int32_t)bribe;
            ovl15_nations[other_nation].gold += (int32_t)bribe;
            do_withdraw = 1;
          } else if (sub_choice == 2) {
            int16_t combined_attack = (int16_t)ovl15_nation_active_attack[other_nation]
                                    + (int16_t)ovl15_nation_active_attack[nation];
            if (grudge_flag != 0) {
              combined_attack <<= 1;
            }
            if (ovl15_random_in_range(0, combined_attack) <= (int16_t)ovl15_nation_active_attack[nation]) {
              ovl_23_thunk_2688(dialog_key_withdraw_19c9, other_nation);
              do_withdraw = 1;
            } else {
              crt_strcpy(message_buffer, dialog_key_war_19d2);
              if (is_usa != 0) {
                crt_strcpy(descriptor_buffer, dialog_key_manly_19d6);
              }
              crt_strcat(message_buffer, descriptor_buffer);
              append_great_message(0, dialog_key_leader2_19dc, other_nation);
              ovl_23_thunk_0416(1, Player[other_nation].country);
              set_music_track_with_notify(4);
              ovl_23_thunk_2688(message_buffer, other_nation);
              colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 64);
            }
          }
        }
      }

      if (do_withdraw != 0) {
        int16_t u;
        ovl15_diplomatic_flag = 1;
        for (u = 0; u < (int16_t)unit_count; ++u) {
          int16_t ux, uy, dir, near_player = 0;
          if ((int16_t)(Unit[u].owner & 0x0F) != other_nation) {
            continue;
          }
          if (Unit[u].type >= 13 && Unit[u].type <= 18) {
            continue;
          }
          ux = (int16_t)Unit[u].x;
          uy = (int16_t)Unit[u].y;
          if (check_bounds_2d((uint8_t)ux, (uint8_t)uy) == 0) {
            continue;
          }
          for (dir = 0; dir < 8 && near_player == 0; ++dir) {
            int16_t tx = ux + (int16_t)x_offsets[dir];
            int16_t ty = uy + (int16_t)y_offsets[dir];
            if (get_indian_nation_at_tile((uint8_t)tx, (uint8_t)ty) == nation) {
              near_player = 1;
            }
          }
          if (near_player != 0) {
            ovl15_move_unit_to_tile(u, other_nation - 20, other_nation - 20);
            Unit[u].goto_x = ovl15_nations[other_nation].departure_x;
            Unit[u].goto_y = ovl15_nations[other_nation].departure_y;
          }
        }
      }
    }

    /* Option 3: Demand gift / tribute from the AI nation */
    if (dialog_result == 3) {
      int16_t max_hundreds;
      int16_t gift_gold;
      if (get_nation_bit_flag((uint8_t)nation, 19) != 0 && ovl15_random_in_range(0, 2) == 0) {
        ++player_leverage;
      }
      max_hundreds = (int16_t)crt_signed_long_divide(ovl15_nations[other_nation].gold, 100);
      gift_gold = ovl15_clamp_i16(player_leverage, 0, max_hundreds) * 100;
      if (gift_gold > 0) {
        report_tile_coordinate(0, (int32_t)gift_gold);
        ovl_23_thunk_2688(dialog_key_gifts_19e4, other_nation);
        ovl15_nations[other_nation].gold -= (int32_t)gift_gold;
        ovl15_active_nation_rec->gold += (int32_t)gift_gold;
      } else if (initial_wants_war != 0) {
        set_music_track_with_notify(4);
        colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 64);
        ovl_23_thunk_2688(dialog_key_provoke_19ea, other_nation);
      } else {
        ovl_23_thunk_2688(dialog_key_threats_19f2, other_nation);
      }
    }

    /* Option 4: Hire the AI nation to attack a third party */
    if (dialog_result == 4) {
      struct Ovl23Dialog *dialog = ovl_23_thunk_1182(dialog_key_game_087c, 0, dialog_key_military_19fa);
      int16_t has_entries = 0;

      if (dialog == 0) {
        goto finalize_timer;
      }

      for (candidate = 0; candidate < 12; ++candidate) {
        if (candidate < 4) {
          if (candidate == nation || candidate == other_nation) {
            continue;
          }
          if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)candidate) & 32) == 0) {
            continue;
          }
        } else {
          colony_set_current((uint8_t)candidate);
          if ((ovl15_colony_row->flags & 0x80) != 0) {
            continue;
          }
          if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)candidate) & 32) == 0) {
            continue;
          }
        }
        ovl_23_thunk_1176(dialog, find_nth_string_in_buf((uint16_t)get_type_value_a_cached((uint8_t)candidate)),
                          candidate + 1);
        has_entries = 1;
      }

      if (has_entries == 0) {
        ovl15_free_dialog(dialog);
        goto finalize_timer;
      }

      dialog_result = ovl_23_thunk_116A(dialog);
      ovl15_free_dialog(dialog);

      if (dialog_result > 0) {
        int16_t target_nation = dialog_result - 1;
        report_tile_owner_value(0, get_type_value_a_cached((uint8_t)target_nation));

        if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)target_nation) & 32) == 0) {
          ovl_23_thunk_2688(dialog_key_nocontact_1a03, other_nation);
        } else if ((colony_flag_byte_get((uint8_t)other_nation, (uint8_t)target_nation) & 64) == 0) {
          ovl_23_thunk_2688(dialog_key_alreadysmite_1a0d, other_nation);
        } else {
          int16_t merc_cost;
          if (target_nation >= 4) {
            int32_t base = crt_signed_long_divide(ovl15_nations[nation].gold, 50);
            colony_set_current((uint8_t)target_nation);
            base = base * (int32_t)ovl15_native_defense[current_colony_id] * 3;
            merc_cost = ovl15_clamp_i16((int16_t)crt_signed_long_divide(base, 50), 10, 200) * 50;
            if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
              merc_cost >>= 1;
            }
            report_tile_owner_value(0, get_type_value_b_cached((uint8_t)target_nation));
            report_tile_coordinate(0, (int32_t)merc_cost);
            dialog_result = ovl_23_thunk_2688(dialog_key_smiteindians_1a1a, other_nation);
          } else {
            int32_t base = crt_signed_long_divide(ovl15_nations[nation].gold, 50);
            int32_t weight = (int32_t)ovl15_nation_active_attack[target_nation]
                           + (int32_t)ovl15_nation_attack_total[target_nation];
            merc_cost = ovl15_clamp_i16((int16_t)crt_signed_long_divide(base * weight, 50), 10, 200) * 50;
            if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
              merc_cost >>= 1;
            }
            report_tile_owner_value(0, get_type_value_b_cached((uint8_t)target_nation));
            report_tile_coordinate(0, (int32_t)merc_cost);
            dialog_result = ovl_23_thunk_2688(dialog_key_smiteeurope_1a27, other_nation);
          }

          if (dialog_result == 1) {
            if (ovl15_active_nation_rec->gold < (int32_t)merc_cost) {
              ovl_23_thunk_2688(dialog_key_unfortunate_1a33, other_nation);
            } else {
              colony_flag_and_clear((uint8_t)other_nation, (uint8_t)target_nation, 64);
              if (target_nation < 4) {
                ovl15_nations[target_nation].relation_flags[other_nation] |= 0x02;
              } else {
                colony_flag_or_set((uint8_t)other_nation, (uint8_t)target_nation, 2);
              }
              report_tile_owner_value(0, get_type_value_a_cached((uint8_t)other_nation));
              report_tile_owner_value(1, get_type_value_a_cached((uint8_t)target_nation));
              set_music_track_with_notify(4);
              ovl_23_thunk_2688(dialog_key_mercenary_1a3f, other_nation);
              ovl15_active_nation_rec->gold -= (int32_t)merc_cost;
              ovl15_nations[other_nation].gold += (int32_t)merc_cost;
            }
          }
        }
      }
    }
  }

  if (refuse_peace != 0) {
    ovl15_nations[other_nation].relation_flags[nation] |= 0x08;
  }

finalize_timer:
  if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other_nation) & 64) != 0) {
    int16_t timer = (6 - (int16_t)difficulty) << 1;
    if (get_nation_bit_flag((uint8_t)nation, 19) != 0) {
      timer >>= 1;
    }
    ovl15_nations[other_nation].relation_timer[nation] = (uint8_t)timer;
  }

  return handled;
}

/* ========================================================================= */
/* 11. calculate_ship_adjusted_strength (0x312E)                             */
/* ========================================================================= */

int16_t calculate_ship_adjusted_strength(int16_t unit_index) {
  int16_t strength = (int16_t)((uint8_t)get_unit_combat_strength((uint8_t)unit_index)) + 3;

  if (Unit[unit_index].type == 16) {
    strength <<= 1;
  }
  if (Unit[unit_index].type == 15) {
    strength += 3;
  }
  strength -= (int16_t)((uint16_t)Unit[unit_index].holds_occupied << 2);
  if (strength < 1) {
    strength = 1;
  }
  return strength;
}

/* ========================================================================= */
/* 12. process_nearby_diplomatic_contacts (0x3180)                           */
/* ========================================================================= */

void process_nearby_diplomatic_contacts(int16_t unit_index_arg,
                                        int16_t destination_x,
                                        int16_t destination_y) {
  int16_t contact_handled[12];
  int16_t scan_index;
  int16_t unit_owner = (int16_t)(Unit[unit_index_arg].owner & 0x0F);
  int16_t unit_strength = (int16_t)((uint8_t)get_unit_combat_strength((uint8_t)unit_index_arg));
  int16_t destination_ocean = check_tile_is_ocean((uint8_t)destination_x, (uint8_t)destination_y);
  int16_t native_present = (get_indian_nation_at_tile((uint8_t)destination_x, (uint8_t)destination_y) >= 0) ? 1 : 0;
  int16_t direction_index;

  for (scan_index = 0; scan_index < 12; ++scan_index) {
    contact_handled[scan_index] = 0;
  }

  for (direction_index = 0; direction_index < 8; ++direction_index) {
    int16_t adj_x = destination_x + (int16_t)x_offsets[direction_index];
    int16_t adj_y = destination_y + (int16_t)y_offsets[direction_index];
    int16_t native_nation = get_tribe_at_tile((uint8_t)adj_x, (uint8_t)adj_y);
    int16_t chain_unit = find_or_report_unit_at_tile((uint8_t)adj_x, (uint8_t)adj_y);
    int16_t contact_nation = (chain_unit >= 0) ? (int16_t)(Unit[chain_unit].owner & 0x0F) : native_nation;
    int16_t acting_nation = unit_owner;
    int16_t other_nation = contact_nation;
    int16_t has_settlement;

    if (contact_nation >= 0 && acting_nation != other_nation) {
      /* Naval interception / ship slowdown when passing hostile warships */
      if (Unit[unit_index_arg].type >= 13 && Unit[unit_index_arg].type <= 18
          && destination_ocean != 0
          && check_tile_is_ocean((uint8_t)adj_x, (uint8_t)adj_y) != 0
          && chain_unit >= 0
          && ((colony_flag_byte_get((uint8_t)acting_nation, (uint8_t)other_nation) & 64) == 0
              || Unit[unit_index_arg].type == 16)) {
        int16_t saved_chain = chain_unit;
        while (chain_unit >= 0 && (int16_t)Unit[unit_index_arg].moves_spent < unit_strength) {
          if (Unit[chain_unit].type >= 13 && Unit[chain_unit].type <= 18) {
            int16_t penalty = 0;
            if (Unit[chain_unit].type == 16) {
              penalty = 4;
            } else if (Unit[chain_unit].type == 17) {
              penalty = 6;
            } else if (Unit[chain_unit].type == 18) {
              penalty = 8;
            }

            if (penalty != 0) {
              int16_t our_str = calculate_ship_adjusted_strength(unit_index_arg);
              int16_t enemy_str = calculate_ship_adjusted_strength(chain_unit) + 2;
              int16_t roll = ovl15_random_in_range(1, our_str + enemy_str);
              if (roll < our_str) {
                penalty = 0;
              } else if (roll == our_str) {
                penalty >>= 1;
              }

              if (penalty == 0) {
                if ((acting_nation < 4 && Player[acting_nation].control == 0)
                    || (other_nation < 4 && Player[other_nation].control == 0)) {
                  report_tile_owner_value(0, (int16_t)ovl15_unit_types[Unit[unit_index_arg].type].name_resource_index);
                  report_tile_owner_value(1, get_type_value_b_cached((uint8_t)other_nation));
                  report_tile_owner_value(2, get_type_value_b_cached((uint8_t)acting_nation));
                  report_tile_owner_value(3, (int16_t)ovl15_unit_types[Unit[chain_unit].type].name_resource_index);
                  ovl15_show_status_dialog(dialog_key_shiprun_1a49, 0);
                }
              } else {
                Unit[unit_index_arg].moves_spent = (uint8_t)(Unit[unit_index_arg].moves_spent + penalty);
                report_tile_owner_value(0, (int16_t)ovl15_unit_types[Unit[unit_index_arg].type].name_resource_index);
                report_tile_owner_value(1, get_type_value_b_cached((uint8_t)contact_nation));
                report_tile_owner_value(2, (int16_t)ovl15_unit_types[Unit[chain_unit].type].name_resource_index);
                if (acting_nation < 4 && Player[acting_nation].control == 0) {
                  ovl15_show_status_dialog(dialog_key_shipslow_1a51, 0);
                }
              }
            }
          }
          chain_unit = get_unit_next_link((uint8_t)chain_unit);
        }
        chain_unit = saved_chain;
      }

      /* Coastal fortress / fort bombardment slowdown on hostile ships */
      has_settlement = (native_nation >= 0) ? 1 : 0;
      if (Unit[unit_index_arg].type >= 13 && Unit[unit_index_arg].type <= 18
          && has_settlement != 0
          && (int16_t)Unit[unit_index_arg].moves_spent < unit_strength
          && ((colony_flag_byte_get((uint8_t)acting_nation, (uint8_t)other_nation) & 64) == 0
              || Unit[unit_index_arg].type == 16)) {
        int16_t colony_index = find_colony_at_coords_validated((uint8_t)adj_x, (uint8_t)adj_y);
        if (colony_index >= 0) {
          int16_t fort_name = -1;
          select_colony((uint8_t)colony_index);
          if (get_colony_flag_bit_cur(2) != 0) {
            Unit[unit_index_arg].moves_spent += 50;
            fort_name = ovl15_defense_value_b;
          } else if (get_colony_flag_bit_cur(1) != 0) {
            Unit[unit_index_arg].moves_spent += 2;
            fort_name = ovl15_defense_value_a;
          }
          if (fort_name >= 0) {
            report_tile_owner_value(0, (int16_t)ovl15_unit_types[Unit[unit_index_arg].type].name_resource_index);
            report_tile_owner_value(1, get_type_value_b_cached((uint8_t)contact_nation));
            report_tile_owner_value(2, fort_name);
            if (acting_nation < 4 && Player[acting_nation].control == 0) {
              ovl15_show_status_dialog(dialog_key_shipslow_1a5a, 0);
            }
          }
        }
      }

      /* Wake sentried adjacent units */
      if (native_present != 0 || has_settlement != 0
          || check_tile_is_ocean((uint8_t)adj_x, (uint8_t)adj_y) == destination_ocean) {
        if (chain_unit >= 0) {
          int16_t saved_chain = chain_unit;
          while (chain_unit >= 0) {
            if (Unit[chain_unit].order == 1) {
              if ((Unit[chain_unit].type >= 13 && Unit[chain_unit].type <= 18)
                  || check_tile_is_ocean(Unit[chain_unit].x, Unit[chain_unit].y) == 0) {
                Unit[chain_unit].order = 0;
              }
            }
            chain_unit = get_unit_next_link((uint8_t)chain_unit);
          }
          chain_unit = saved_chain;
        }
      }
    }

    /* Land diplomatic encounters and native-native horse sharing */
    if (destination_ocean != 0) {
      continue;
    }
    if (check_tile_is_ocean((uint8_t)adj_x, (uint8_t)adj_y) != 0) {
      continue;
    }
    if (contact_nation < 0 || unit_owner == contact_nation) {
      continue;
    }
    if (contact_handled[contact_nation] != 0) {
      continue;
    }

    if (chain_unit >= 0) {
      ovl15_unit_extra[chain_unit].last_contact_dir = (uint8_t)direction_index;
    }

    if (unit_owner >= 4 && contact_nation >= 4) {
      int16_t n_a = unit_owner - 4;
      int16_t n_b = contact_nation - 4;
      int8_t max_horses = ovl15_native_nations[n_a].horses;
      if (ovl15_native_nations[n_b].horses > max_horses) {
        max_horses = ovl15_native_nations[n_b].horses;
      }
      ovl15_native_nations[n_a].horses = max_horses;
      ovl15_native_nations[n_b].horses = max_horses;
      contact_handled[contact_nation] = 1;
      continue;
    }

    if (unit_owner < 4 && Player[unit_owner].control == 0) {
      /* Player is acting_nation */
    } else if (contact_nation < 4 && Player[contact_nation].control == 0) {
      swap_word_ptrs(&acting_nation, &other_nation);
    } else if (unit_owner >= 4 && contact_nation < 4) {
      swap_word_ptrs(&acting_nation, &other_nation);
    }

    if (other_nation >= 4) {
      contact_handled[contact_nation] =
          handle_native_colony_interaction(acting_nation, other_nation, unit_index_arg, direction_index);
    } else if ((game_options & 0x01) == 0) {
      contact_handled[contact_nation] =
          handle_diplomatic_encounter(acting_nation, other_nation, unit_index_arg, direction_index, 0);
    }

    if (contact_handled[contact_nation] != 0) {
      colony_flag_or_set((uint8_t)unit_owner, (uint8_t)contact_nation, 32);
    }
  }
}

/* ========================================================================= */
/* 13. handle_scout_colony_visit (0x37FE)                                    */
/* ========================================================================= */

int16_t handle_scout_colony_visit(int16_t unit_index) {
  int16_t handled = 0;
  int16_t unit_owner = (int16_t)(Unit[unit_index].owner & 0x0F);
  int16_t colony_nation = (int16_t)current_colony->nation;
  int16_t dialog_result;
  int16_t reward_threshold;

  if (unit_owner < 4 && Player[unit_owner].control == 0) {
    ovl_23_thunk_0416(0, current_colony->name);
    dialog_result = ovl15_show_status_dialog(dialog_key_scoutcolony_1a64, 3);
  } else {
    dialog_result = 3;
  }

  if (dialog_result != 3) {
    handled = 1;
  }
  if (dialog_result >= 3) {
    return handled;
  }

  if (dialog_result == 1) {
    if ((game_options & 0x01) != 0) {
      ovl15_show_status_dialog(dialog_key_nomayorsduringrev_1a70, 1);
      return handled;
    }
    {
      int16_t dx = (int16_t)current_colony->x - (int16_t)Unit[unit_index].x;
      int16_t dy = (int16_t)current_colony->y - (int16_t)Unit[unit_index].y;
      int16_t dir = ovl_19_thunk_259C(dx, dy);
      handle_diplomatic_encounter(unit_owner, colony_nation, unit_index, dir, 1);
      return handled;
    }
  }

  /* Spy on the colony */
  reward_threshold = (count_colony_flag_chain(0) + 6) << 1;
  if (Unit[unit_index].profession == 22) {
    reward_threshold >>= 1;
  }
  if (ovl15_active_nation < 4 && Player[ovl15_active_nation].control == 0) {
    reward_threshold += (int16_t)difficulty - 2;
  }

  ovl15_seed_random(ovl15_random_seed);
  if (ovl15_random_in_range(1, 36) <= reward_threshold) {
    ovl_23_thunk_0416(1, current_colony->name);
    report_tile_coordinate(0, 100);
    if (unit_owner < 4 && Player[unit_owner].control == 0) {
      report_tile_owner_value(0, get_type_value_b_cached((uint8_t)colony_nation));
      ovl15_show_status_dialog(dialog_key_lostourscouts_1a82, 3);
    } else if (colony_nation < 4 && Player[colony_nation].control == 0) {
      report_tile_owner_value(0, get_type_value_b_cached((uint8_t)unit_owner));
      ovl15_show_status_dialog(dialog_key_losttheirscouts_1a90, 3);
    }
    current_colony->stock[8] += 100;
    delete_unit_from_array((uint8_t)unit_index);
    ovl15_refresh_colony_view(1);
    return handled;
  }

  diplomacy_event_active = 1;
  diplomacy_event_flag = 1;
  turn_overlay_expeditionary_force((int16_t)current_colony_flag_id);
  diplomacy_event_active = 0;
  return handled;
}

/* ========================================================================= */
/* 14. handle_colony_trade_visit (0x39FE)                                    */
/* ========================================================================= */

int16_t handle_colony_trade_visit(int16_t unit_index) {
  int16_t handled = 1;
  int16_t unit_owner = (int16_t)(Unit[unit_index].owner & 0x0F);
  int16_t colony_nation = (int16_t)current_colony->nation;
  int16_t cargo_slot = 0;
  int16_t cargo_type;
  int16_t cargo_quantity;
  int16_t base_value;
  int16_t tax_cut;
  int16_t offer_amount;
  int16_t best_value = -1;
  int16_t best_cargo = -1;
  int16_t best_qty = 0;
  int16_t candidate;
  int16_t dialog_result;

  if (unit_owner >= 4 || Player[unit_owner].control != 0) {
    return handled;
  }

  if ((colony_flag_byte_get((uint8_t)unit_owner, (uint8_t)colony_nation) & 64) == 0) {
    turn_overlay_dialog(dialog_key_tradeatwar_1aa0);
    return handled;
  }

  /* Requires Founding Father Peter Stuyvesant / Jan de Witt (bit 4) for foreign trade */
  if (get_nation_bit_flag((uint8_t)unit_owner, 4) == 0) {
    append_great_message(0, dialog_key_leader2_1aab, colony_nation);
    ovl_23_thunk_2688(dialog_key_trademercantilism_1ab3, colony_nation);
    return handled;
  }

  if (Unit[unit_index].holds_occupied == 0) {
    ovl_23_thunk_2688(dialog_key_tradenocargo_1ac5, colony_nation);
    return handled;
  }

  if (Unit[unit_index].holds_occupied > 1) {
    struct Ovl23Dialog *dialog = ovl_23_thunk_1182(dialog_key_game_087c, 0, dialog_key_tradewhich_1ad2);
    uint8_t message_buffer[80];
    int16_t slot;

    if (dialog == 0) {
      return handled;
    }

    for (slot = 0; slot < (int16_t)Unit[unit_index].holds_occupied; ++slot) {
      cargo_type = get_sorted_pos((uint8_t)unit_index, (uint8_t)slot);
      cargo_quantity = (int16_t)get_nibble((uint8_t)unit_index, (uint8_t)slot);
      crt_format_word_into_buffer(cargo_quantity, message_buffer, 10);
      ovl_dispatch_50(message_buffer);
      append_unit_type_format(message_buffer, cargo_resource_names[cargo_type]);
      ovl_23_thunk_1176(dialog, message_buffer, slot + 1);
    }

    ovl_23_thunk_1176(dialog, find_nth_string_in_buf(ovl15_cancel_resource_name), 99);
    dialog_result = ovl_23_thunk_116A(dialog);
    ovl15_free_dialog(dialog);

    if (dialog_result == 0 || dialog_result == 99) {
      return handled;
    }
    cargo_slot = dialog_result - 1;
  }

  cargo_type = get_sorted_pos((uint8_t)unit_index, (uint8_t)cargo_slot);
  cargo_quantity = (int16_t)get_nibble((uint8_t)unit_index, (uint8_t)cargo_slot);

  base_value = (int16_t)ovl15_commodity_price[colony_nation][cargo_type] * cargo_quantity;
  tax_cut = (int16_t)((base_value * (int16_t)ovl15_nations[colony_nation].tax_rate) / 100);
  offer_amount = base_value - tax_cut;

  if ((game_options & 0x01) == 0
      && (colony_flag_byte_get((uint8_t)unit_owner, (uint8_t)colony_nation) & 2) != 0) {
    offer_amount >>= 1;
  }

  if ((game_options & 0x01) != 0 && colony_nation == ovl15_trade_context_word) {
    offer_amount += (int16_t)(((-5 - (int16_t)difficulty) * offer_amount) / 100);
  } else {
    int16_t pct = ovl15_random_in_range(10, ((int16_t)difficulty + 1) * 12);
    offer_amount += (int16_t)((pct * offer_amount) / -100);
  }
  if (offer_amount < 1) {
    offer_amount = 1;
  }

  for (candidate = 0; candidate < 16; ++candidate) {
    int16_t avail_qty;
    int16_t offer_value;
    int16_t unit_price;

    if ((game_options & 0x01) == 0) {
      if (candidate == 15 || candidate == 14 || candidate == 0 || candidate == 5) {
        continue;
      }
    }
    if (candidate == cargo_type) {
      continue;
    }

    avail_qty = current_colony->stock[candidate];
    if (avail_qty > 100) {
      avail_qty = 100;
    }

    if ((game_options & 0x01) != 0 && (cargo_type == 15 || cargo_type == 8)) {
      if (colony_nation == ovl15_trade_context_word) {
        avail_qty = 100;
      } else if (avail_qty < 50) {
        avail_qty = 50;
      }
    }

    unit_price = (int16_t)ovl15_commodity_price[colony_nation][candidate];
    offer_value = unit_price * avail_qty;
    while (offer_value > base_value) {
      --avail_qty;
      offer_value -= unit_price;
    }

    if (avail_qty > 0 && offer_value > best_value) {
      best_value = offer_value;
      best_qty = avail_qty;
      best_cargo = candidate;
    }
  }

  if (best_value < 0) {
    report_tile_owner_value(0, (int16_t)cargo_resource_names[cargo_type]);
    report_tile_coordinate(0, (int32_t)cargo_quantity);
    ovl_23_thunk_2688(dialog_key_tradenowant_1add, colony_nation);
    return handled;
  }

  report_tile_owner_value(1, (int16_t)cargo_resource_names[cargo_type]);
  report_tile_coordinate(1, (int32_t)cargo_quantity);
  report_tile_owner_value(0, (int16_t)cargo_resource_names[best_cargo]);
  report_tile_coordinate(0, (int32_t)best_qty);
  report_tile_coordinate(2, (int32_t)offer_amount);

  dialog_result = ovl_23_thunk_2688(dialog_key_tradewith_1ae9, colony_nation);
  if (dialog_result <= 2) {
    if (dialog_result == 1) {
      set_nibble_pair((uint8_t)unit_index, (uint8_t)cargo_slot, (uint8_t)best_cargo);
      set_nibble((uint8_t)unit_index, (uint8_t)cargo_slot, (uint8_t)best_qty);
    } else {
      sorted_list_reindex((uint8_t)unit_index, (uint8_t)cargo_slot);
      ovl15_nations[unit_owner].gold += (int32_t)offer_amount;
    }
    current_colony->stock[cargo_type] += cargo_quantity;
  }

  return handled;
}

/* ========================================================================= */
/* 15. handle_unit_enter_colony (0x3E52)                                     */
/* ========================================================================= */

int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index) {
  int16_t handled = 0;
  uint16_t initial_unit_count = unit_count;

  select_colony((uint8_t)colony_index);

  if (Unit[unit_index].type == 5) {
    handled = handle_scout_colony_visit(unit_index);
  } else if (ovl15_unit_types[Unit[unit_index].type].cargo_capacity != 0) {
    handled = handle_colony_trade_visit(unit_index);
  }

  if (unit_count != initial_unit_count) {
    return handled;
  }

  if ((game_options & 0x01) != 0 && handled == 0) {
    uint8_t col_nation = current_colony->nation;
    uint8_t unit_owner = (uint8_t)(Unit[unit_index].owner & 0x0F);

    if ((col_nation >= 4 || Player[col_nation].control != 0)
        && col_nation != (uint8_t)display_lookup_secondary_index
        && unit_owner < 4
        && Player[unit_owner].control == 0) {
      turn_overlay_dialog(dialog_key_nowarsduringrev_1af3);
      handled = 1;
    }
  }

  if (handled != 0) {
    update_unit_field_02((uint8_t)unit_index);
  }
  return handled;
}
