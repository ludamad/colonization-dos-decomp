/* VROOMM module 16 — In-game combat resolution, defender selection, cargo looting,
 * colony raids, unit promotion, and treasure cashing (14,288 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_16.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Overlay-local data structures. */
struct Ovl16UnitType {
    uint16_t name_resource_index;  /* +0x00 (DS:0x5230) */
    uint8_t sprite_kind;           /* +0x02 (DS:0x5232) */
    uint8_t pad_03[2];
    uint8_t combat_defense_base;   /* +0x05 (DS:0x5235) */
    uint8_t combat_attack_base;    /* +0x06 (DS:0x5236) */
    uint8_t cargo_capacity;        /* +0x07 (DS:0x5237) */
    uint8_t transport_weight;      /* +0x08 (DS:0x5238) */
    uint8_t pad_09[2];
    uint8_t ship_sink_attack;      /* +0x0B (DS:0x523B) */
    uint8_t ship_hull_strength;    /* +0x0C (DS:0x523C) */
    uint8_t pad_0d;
};

struct Ovl16Colony {
    uint8_t x;                     /* +0x00 */
    uint8_t y;                     /* +0x01 */
    uint8_t name[24];              /* +0x02 */
    uint8_t nation;                /* +0x1A */
    uint8_t pad_1b[4];
    int8_t population;             /* +0x1F */
    uint8_t pad_20[116];
    int8_t building_in_production; /* +0x94 */
    uint8_t warehouse_tier;        /* +0x95 */
    uint8_t capitol_tier;          /* +0x96 */
    uint8_t pad_97[3];
    int16_t stock[16];             /* +0x9A */
    uint8_t pad_ba[8];
    int32_t rebel_dividend;        /* +0xC2 */
};

struct Ovl16Nation {
    uint8_t flags;                 /* +0x00 (DS:0x8808) */
    uint8_t tax_rate;              /* +0x01 (DS:0x8809) */
    uint8_t pad_02[22];
    uint8_t villages_burned;       /* +0x18 (DS:0x8820) */
    uint8_t pad_19[9];
    int32_t tax_total;             /* +0x22 (DS:0x882A) */
    int32_t revenue_total;         /* +0x26 (DS:0x882E) */
    int32_t treasury;              /* +0x2A (DS:0x8832) */
    uint8_t pad_2e[4];
    uint8_t home_x;                /* +0x32 (DS:0x883A) */
    uint8_t home_y;                /* +0x33 (DS:0x883B) */
    uint8_t diplomacy_flags[4];    /* +0x34 (DS:0x883C) */
};

struct Ovl16NativeNation {
    uint8_t pad_00[2];
    uint8_t tech_level;            /* +0x02 */
    uint8_t flags;                 /* +0x03 */
    uint8_t pad_04[3];
    uint8_t muskets;               /* +0x07 */
    uint8_t horses;                /* +0x08 */
    uint8_t pad_09;
    int16_t horse_stock;           /* +0x0A */
    uint8_t pad_0c[66];
};

struct Ovl16Tribe {
    uint8_t x;                     /* +0x00 */
    uint8_t y;                     /* +0x01 */
    uint8_t nation;                /* +0x02 */
    uint8_t state;                 /* +0x03 (bit 2 = 0x04: capital) */
    uint8_t population;            /* +0x04 */
    int8_t mission;                /* +0x05 */
    uint8_t pad_06[4];
    int16_t credit[4];             /* +0x0A */
};

struct Ovl16Building {
    uint16_t name_resource_index;  /* +0x00 (DS:0x8F82) */
    uint8_t pad_02;
    int8_t prerequisite_flag;      /* +0x03 (DS:0x8F85) */
    int8_t next_flag;              /* +0x04 (DS:0x8F86) */
    uint8_t pad_05[7];
};

struct Ovl16ShipTaxEntry {
    uint8_t pad_00;
    uint8_t unit_type;             /* +0x01 (DS:0x978D) */
    int8_t tax_drop;               /* +0x02 (DS:0x978E) */
    uint8_t pad_03[3];
};

struct Ovl16TribeName {
    uint16_t name_resource_index;  /* +0x00 (DS:0x9634) */
    uint8_t pad_02[4];
};

struct Ovl16Dialog;

/* DS-resident tables and globals (original DS offsets noted in comments). */
extern uint8_t ovl16_dialog_game[];                 /* DS:0x087C "GAME" */
extern uint16_t ovl16_ds_1b04_word;                 /* DS:0x1B04 */
extern uint16_t ovl16_ds_1b06_word;                 /* DS:0x1B06 */
extern uint8_t ovl16_dialog_pick[];                 /* DS:0x1B08 */
extern uint8_t ovl16_key_lootcapture[];             /* DS:0x1B13 */
extern uint8_t ovl16_key_wagoncapture[];            /* DS:0x1B1F */
extern uint8_t ovl16_key_colonistcapture2[];        /* DS:0x1B2C */
extern uint8_t ovl16_key_colonistcapture[];         /* DS:0x1B3D */
extern uint8_t ovl16_key_demote[];                  /* DS:0x1B4D */
extern uint8_t ovl16_key_artillery[];               /* DS:0x1B54 */
extern uint8_t ovl16_key_artillery2[];              /* DS:0x1B5E */
extern uint8_t ovl16_key_cargocapture[];            /* DS:0x1B69 */
extern uint8_t ovl16_key_shipdamage[];              /* DS:0x1B76 */
extern uint8_t ovl16_key_shipsunk[];                /* DS:0x1B81 */
extern uint8_t ovl16_key_raidwreak[];               /* DS:0x1B8A */
extern uint8_t ovl16_key_raidstores[];              /* DS:0x1B94 */
extern uint8_t ovl16_key_raidburn[];                /* DS:0x1B9F */
extern uint8_t ovl16_key_raidship[];                /* DS:0x1BA8 */
extern uint8_t ovl16_key_raidgold[];                /* DS:0x1BB1 */
extern uint8_t ovl16_key_raidnothing[];             /* DS:0x1BBA */
extern uint8_t ovl16_key_continental[];             /* DS:0x1BC6 */
extern uint8_t ovl16_key_veteran[];                 /* DS:0x1BD2 */
extern uint8_t ovl16_key_valor[];                   /* DS:0x1BDA */
extern uint8_t ovl16_key_cashtreasure[];            /* DS:0x1BE0 */
extern uint8_t ovl16_key_kinggalleon[];             /* DS:0x1BED */
extern uint8_t ovl16_key_kinggalleon_suffix_a[];    /* DS:0x1BF9 */
extern uint8_t ovl16_key_kinggalleon_suffix_b[];    /* DS:0x1BFB */
extern uint8_t ovl16_key_lootcash[];                /* DS:0x1BFD */
extern uint8_t ovl16_key_half[];                    /* DS:0x1C06 */
extern uint8_t ovl16_key_evasive[];                 /* DS:0x1C0B */
extern uint8_t ovl16_key_europewin[];               /* DS:0x1C13 */
extern uint8_t ovl16_key_europelose[];              /* DS:0x1C1D */
extern uint8_t ovl16_key_burned[];                  /* DS:0x1C28 */
extern uint8_t ovl16_key_burned2[];                 /* DS:0x1C2F */
extern uint8_t ovl16_key_burned3[];                 /* DS:0x1C37 */
extern uint8_t ovl16_key_howtowin[];                /* DS:0x1C3F */
extern uint8_t ovl16_key_captured3[];               /* DS:0x1C48 */
extern uint8_t ovl16_key_captured[];                /* DS:0x1C52 */
extern uint8_t ovl16_key_captured2[];               /* DS:0x1C5B */
extern uint8_t ovl16_key_indianburncolony[];        /* DS:0x1C65 */
extern uint8_t ovl16_key_indianburncolony2[];       /* DS:0x1C76 */
extern uint8_t ovl16_key_indianwincolony[];         /* DS:0x1C88 */
extern uint8_t ovl16_key_indianwincolony2[];        /* DS:0x1C98 */
extern uint8_t ovl16_key_indianwin0[];              /* DS:0x1CA9 */
extern uint8_t ovl16_key_indianlose[];              /* DS:0x1CB4 */
extern uint8_t ovl16_key_indianslaves[];            /* DS:0x1CBF */
extern uint8_t ovl16_key_loot[];                    /* DS:0x1CCC */
extern uint8_t ovl16_key_loot2[];                   /* DS:0x1CD1 */
extern uint8_t ovl16_key_indianbow[];               /* DS:0x1CD7 */
extern uint8_t ovl16_key_bad_defense[];             /* DS:0x1CE1 */
extern uint16_t ovl16_ds_2ddc_word;                 /* DS:0x2DDC */
extern uint16_t ovl16_ds_2dfa_word;                 /* DS:0x2DFA */
extern uint16_t ovl16_ds_2e4c_word;                 /* DS:0x2E4C */
extern uint16_t ovl16_ds_2e4e_word;                 /* DS:0x2E4E */
extern struct Ovl16UnitType ovl16_unit_types[];     /* DS:0x5230 (stride 14) */
extern uint8_t ovl16_galleon_cargo_capacity;        /* DS:0x5325 */
extern uint8_t ovl16_game_options_low;              /* DS:0x5382 */
extern uint8_t ovl16_game_options_high;             /* DS:0x5383 */
extern uint8_t ovl16_hint_flags;                    /* DS:0x5386 */
extern uint16_t ovl16_debug_reveal;                 /* DS:0x53A2 */
extern int16_t ovl16_nation_peace_timer[4];         /* DS:0x53C8 */
extern struct Ovl16Tribe ovl16_tribes[];            /* DS:0x54EC (stride 18) */
extern struct Ovl16NativeNation ovl16_native_nations[8]; /* DS:0x5AD6 (stride 78, owner-4) */
extern struct Ovl16Colony ovl16_colonies[];         /* DS:0x5D46 (stride 202) */
extern uint16_t ovl16_nation_name_resource_ids[4];  /* DS:0x838C */
extern uint16_t ovl16_king_title_ids[5];            /* DS:0x8394 */
extern uint16_t ovl16_rng_seed_word;                /* DS:0x83A6 */
extern uint8_t ovl16_cargo_price_bytes[4][16];      /* DS:0x84BC */
extern struct Ovl16Colony *ovl16_current_colony;    /* DS:0x8542 */
extern struct Ovl16Nation ovl16_nations[4];         /* DS:0x8808 (stride 316) */
extern uint16_t ovl16_combat_flags_a;               /* DS:0x8D00 */
extern uint16_t ovl16_combat_flags_b;               /* DS:0x8D02 */
extern int16_t ovl16_combat_bonus_word;             /* DS:0x8D04 */
extern struct Ovl16Tribe *ovl16_current_tribe;      /* DS:0x8D4A */
extern struct Ovl16NativeNation *ovl16_current_native_nation; /* DS:0x8D4E */
extern int16_t ovl16_current_native_id;             /* DS:0x8D52 */
extern int16_t ovl16_last_cargo_amount;             /* DS:0x8DC4 */
extern uint8_t ovl16_current_colony_idx;            /* DS:0x8DC6 */
extern struct Ovl16Building ovl16_buildings[42];    /* DS:0x8F82 (stride 12) */
extern uint16_t ovl16_warehouse_expansion_name;     /* DS:0x9042 */
extern uint16_t ovl16_capitol_expansion_name;       /* DS:0x90F6 */
extern uint8_t ovl16_unit_type_counts[4][19];       /* DS:0x924C */
extern uint8_t ovl16_owned_colonies[4];             /* DS:0x9298 */
extern uint8_t ovl16_colony_pop_clamped[4];         /* DS:0x940C */
extern uint8_t ovl16_colonist_count[4];             /* DS:0x9410 */
extern uint8_t ovl16_ship_capacity[4];              /* DS:0x9414 */
extern uint8_t ovl16_ship_count[4];                 /* DS:0x9418 */
extern uint8_t ovl16_armed_ship_count[4];           /* DS:0x9424 */
extern struct Ovl16TribeName ovl16_tribe_settlement_names[5]; /* DS:0x9634 (stride 6) */
extern struct Ovl16ShipTaxEntry ovl16_ship_tax_table[7]; /* DS:0x978C (stride 6) */
extern uint16_t ovl16_commodity_name_resource_ids[16]; /* DS:0x97C0 */
extern int32_t ovl16_raid_gold_amount;              /* DS:0x9CB0 */
extern uint16_t ovl16_loot_all_mode;                /* DS:0xA154 */
extern uint16_t ovl16_combat_flags_c;               /* DS:0xA156 */
extern uint16_t ovl16_combat_flags_d;               /* DS:0xA158 */

/* External resident / cross-overlay helpers with typed signatures. */
extern void ovl16_append_cargo_type_name(uint8_t *buffer, uint16_t format_id);            /* 181F:016E */
extern void ovl16_sort_cargo_holds(int16_t count, int16_t *keys, uint8_t *data);          /* 191F:0ED0 */
extern struct Ovl16Dialog *ovl16_open_cargo_dialog(uint8_t *group, uint8_t *key, int16_t flags); /* 191F:0182 */
extern void ovl16_add_cargo_item(struct Ovl16Dialog *dialog, uint8_t *text, int16_t choice); /* 191F:0176 */
extern int16_t ovl16_run_cargo_dialog(struct Ovl16Dialog *dialog);                        /* 191F:016A */
extern void ovl16_close_cargo_dialog(struct Ovl16Dialog *dialog);                         /* 191F:01A8 */
extern int16_t ovl16_random_in_range(int16_t low, int16_t high);                          /* 181F:04D4 */
extern void ovl16_seed_random(uint16_t seed);                                             /* 181F:04CA */
extern int16_t ovl16_get_indoor_production_code(int16_t profession);                      /* 181F:02C6 */
extern int16_t ovl16_show_king_dialog(uint8_t *key);                                      /* 181F:0652 */
extern void ovl16_notify_bad_defense(uint8_t *key, int16_t x, int16_t y, int16_t code);   /* 181F:077E */
extern void ovl16_show_combat_animation(int16_t attacker, int16_t defender,
                                        int16_t from_x, int16_t from_y,
                                        int16_t to_x, int16_t to_y,
                                        int16_t attacker_owner, int16_t defender_owner,
                                        uint16_t arg8, uint16_t arg9,
                                        int16_t attack_power, int16_t defense_power,
                                        int16_t roll);                                    /* 1A1F:0704 */

/* Forward declarations for module-local functions. */
int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker);
int16_t ov16_choose_loot_cargo(int16_t cargo_unit, int16_t receiving_unit);
int16_t ov16_resolve_defeated_unit(int16_t loser, int16_t winner, int16_t show_message,
                                   int16_t tile_x, int16_t tile_y);
void ov16_resolve_unit_chain(int16_t chain_head, int16_t winner, int16_t show_message,
                             int16_t tile_x, int16_t tile_y);
void ov16_resolve_colony_raid(int16_t colony_entity, int16_t raider, int16_t tribe_index,
                              int16_t force_raid);
int16_t ov16_promoted_profession(int16_t profession);
void ov16_maybe_promote_unit(int16_t unit_index, int16_t promotion_adjustment,
                             int16_t success_threshold);
void ov16_combat_hook_noop(int16_t nation);
void ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
int16_t ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y,
                            int16_t redraw, int16_t spend_moves);

/* 1. Walk the unit chain backwards, score defenders, and enforce land/ocean compatibility. */
int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker) {
    int16_t best_unit = -1;
    int16_t valid_tile = 0;
    int16_t native_tile = 0;
    uint16_t best_score = 0;
    int16_t tile_x = 0;
    int16_t tile_y = 0;
    int16_t tile_ocean = 0;
    int16_t candidate;

    if (chain_head >= 0) {
        tile_x = (int16_t)Unit[chain_head].x;
        tile_y = (int16_t)Unit[chain_head].y;
        native_tile = (get_indian_nation_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) ? 1 : 0;
        if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
            tile_ocean = check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y);
            valid_tile = 1;
        }
    }

    candidate = find_unit_chain_tail_a((uint8_t)chain_head);
    while (candidate >= 0) {
        int16_t firepower = calc_unit_firepower((uint8_t)candidate, 0);
        int16_t ai_score = calc_ai_combat_score((uint8_t)candidate, (uint8_t)attacker);
        uint16_t score = (uint16_t)(((ai_score & 0xFF) << 8) - firepower + 255);
        uint8_t unit_type = Unit[candidate].type;
        int16_t skip = 0;

        if (unit_type == 11) {
            if (native_tile != 0) {
                if ((Unit[attacker].owner & 0x0F) >= 4) {
                    score <<= 1;
                }
            } else if (Unit[candidate].order != 5 && Unit[candidate].order != 6) {
                score >>= 3;
            }
        }

        if (native_tile != 0 && UnitTypeProps[unit_type].combat_attack_base == 0) {
            skip = 1;
        }

        if (skip == 0 && valid_tile != 0) {
            int16_t candidate_is_ship = (unit_type >= 13 && unit_type <= 18) ? 1 : 0;
            if (tile_ocean != candidate_is_ship) {
                skip = 1;
            }
        }

        if (skip == 0 && score >= best_score) {
            best_score = score;
            best_unit = candidate;
        }

        candidate = get_unit_next_link((uint8_t)candidate);
    }

    return best_unit;
}

/* 2. Choose which cargo hold to loot from a defeated ship (human dialog or AI value sort). */
int16_t ov16_choose_loot_cargo(int16_t cargo_unit, int16_t receiving_unit) {
    uint8_t cargo_text[80];
    int16_t cargo_values[6];
    uint8_t cargo_hold_indices[6];
    struct Ovl16Dialog *dialog = NULL;
    int16_t selected_hold = -1;
    int16_t owner = (int16_t)(Unit[receiving_unit].owner & 15);
    int16_t hold_count = (int16_t)Unit[cargo_unit].holds_occupied;
    int16_t hold;
    int16_t cargo_type;
    int16_t amount;

    ovl16_loot_all_mode = 0;
    if (hold_count == 0) {
        return selected_hold;
    }

    selected_hold = 0;
    ovl16_loot_all_mode = 1;
    if (ovl_07_thunk_21A0(receiving_unit, 1, 1) >= hold_count) {
        return selected_hold;
    }

    if (owner < 4 && Player[owner].control == 0) {
        dialog = ovl16_open_cargo_dialog(ovl16_dialog_game, ovl16_dialog_pick, 0);
        if (dialog == NULL) {
            return selected_hold;
        }

        ovl16_add_cargo_item(dialog, find_nth_string_in_buf(ovl16_ds_2dfa_word), 99);
        for (hold = 0; hold < hold_count; ++hold) {
            cargo_type = get_sorted_pos((uint8_t)cargo_unit, (uint8_t)hold);
            cargo_text[0] = 0;
            amount = (int16_t)get_nibble((uint8_t)cargo_unit, (uint8_t)hold);
            append_int_to_buf(cargo_text, amount);
            ovl_dispatch_50(cargo_text);
            ovl16_append_cargo_type_name(cargo_text, ovl16_commodity_name_resource_ids[cargo_type]);
            ovl16_add_cargo_item(dialog, cargo_text, (int16_t)(hold + 1));
        }

        selected_hold = ovl16_run_cargo_dialog(dialog);
        ovl16_close_cargo_dialog(dialog);
        if (selected_hold == 99) {
            return -1;
        }
        if (selected_hold > 0) {
            ovl16_loot_all_mode = 0;
            return (int16_t)(selected_hold - 1);
        }
        return 0;
    }

    for (hold = 0; hold < hold_count; ++hold) {
        cargo_type = get_sorted_pos((uint8_t)cargo_unit, (uint8_t)hold);
        amount = (int16_t)get_nibble((uint8_t)cargo_unit, (uint8_t)hold);
        cargo_hold_indices[hold] = (uint8_t)hold;
        cargo_values[hold] = (int16_t)((int16_t)ovl16_cargo_price_bytes[owner][cargo_type] * amount);
    }
    ovl16_sort_cargo_holds(hold_count, cargo_values, cargo_hold_indices);
    selected_hold = (int16_t)(int8_t)cargo_hold_indices[hold_count - 1];
    return selected_hold;
}

/* 3. Resolve a defeated unit: capture, demotion, artillery damage, cargo loot, ship damage/sinking. */
int16_t ov16_resolve_defeated_unit(int16_t loser, int16_t winner, int16_t show_message,
                                   int16_t tile_x, int16_t tile_y) {
    int16_t unit_removed = 0;
    int16_t is_ship = 0;
    int16_t any_ocean = 0;
    int16_t allow_capture = 1;
    int16_t loser_owner;
    int16_t winner_owner = 0;
    int16_t winner_type;
    int16_t capturable = 0;
    int16_t winner_x = 0;
    int16_t winner_y = 0;
    int16_t demoted_type;
    int16_t ship_damaged = 0;
    int16_t repair_colony;
    int16_t best_dist;
    int16_t repair_x = 0;
    int16_t repair_y = 0;
    int16_t i;

    if (loser >= 300) {
        return 0;
    }

    loser_owner = (int16_t)(Unit[loser].owner & 15);
    if (winner < 0) {
        winner_type = 16;
        goto check_ship_damage;
    }

    winner_owner = (int16_t)(Unit[winner].owner & 15);
    winner_type = (int16_t)Unit[winner].type;

    if (Unit[loser].type == 10 || Unit[loser].type == 0 || Unit[loser].type == 12) {
        capturable = 1;
    }

    winner_x = (int16_t)Unit[winner].x;
    winner_y = (int16_t)Unit[winner].y;
    if (check_bounds_2d((uint8_t)winner_x, (uint8_t)winner_y) != 0) {
        any_ocean |= check_tile_is_ocean((uint8_t)winner_x, (uint8_t)winner_y);
    }
    if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
        any_ocean |= check_tile_is_ocean(Unit[loser].x, Unit[loser].y);
    }

    /* Native armed/mounted units returning arms/horses to their tribe on defeat. */
    if (loser_owner >= 4) {
        if ((Unit[loser].flags & 16) != 0 || ovl16_random_in_range(0, 1) != 0) {
            if (Unit[loser].type == 20 || Unit[loser].type == 22) {
                ++ovl16_native_nations[loser_owner - 4].muskets;
            }
            if (Unit[loser].type == 21 || Unit[loser].type == 22) {
                ovl16_native_nations[loser_owner - 4].horse_stock += 25;
            }
        }
    }

    if (UnitTypeProps[winner_type].combat_attack_base == 0) {
        capturable = 0;
    }
    if ((Unit[winner].type >= 13 && Unit[winner].type <= 18) || any_ocean != 0) {
        capturable = 0;
    }

    if (capturable != 0 && check_bounds_2d((uint8_t)winner_x, (uint8_t)winner_y) != 0 &&
        any_ocean != 0) {
        if (winner_type != 15) {
            allow_capture = 0;
        } else {
            int16_t free_holds = (int16_t)ovl16_unit_types[Unit[winner].type].cargo_capacity -
                                 (int16_t)Unit[winner].holds_occupied;
            int16_t needed_holds = (int16_t)ovl16_unit_types[Unit[loser].type].transport_weight;
            if (free_holds < needed_holds) {
                allow_capture = 0;
            }
        }
    }

    /* Capture colonist, wagon train, or treasure train. */
    if (capturable != 0 && winner_owner < 4 && allow_capture != 0) {
        unlink_unit_from_tile((uint8_t)loser);
        set_unit_field1_lo((uint8_t)loser, (uint8_t)winner_owner);
        link_unit_at_tile((uint8_t)loser, (uint8_t)winner_x, (uint8_t)winner_y);
        Unit[loser].order = 0;
        if (show_message != 0) {
            report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
            report_tile_owner_value(1, get_type_value_b_cached((uint8_t)winner_owner));
            report_tile_coordinate(0, (int32_t)((int16_t)(int8_t)Unit[loser].profession * 100));
            if (Unit[loser].type == 12) {
                advance_turn_inner_18842(ovl16_key_wagoncapture, 1);
            } else if (Unit[loser].type == 0) {
                if (Unit[loser].profession == 21) {
                    Unit[loser].profession = 28;
                    advance_turn_inner_18842(ovl16_key_colonistcapture2, 1);
                } else {
                    advance_turn_inner_18842(ovl16_key_colonistcapture, 1);
                }
            } else if (Unit[loser].type == 10) {
                advance_turn_inner_18842(ovl16_key_lootcapture, 1);
            }
        }
        if (any_ocean != 0) {
            Unit[loser].order = 1;
        }
        return 0;
    }

    /* Demote land combat units or damage artillery. */
    if ((Unit[winner].type < 13 || Unit[winner].type > 18) && any_ocean == 0) {
        demoted_type = -1;
        if (Unit[loser].type == 4) {
            demoted_type = 1;
        }
        if (Unit[loser].type == 1) {
            demoted_type = 0;
        }
        if (Unit[loser].type == 9) {
            demoted_type = 0;
        }
        if (Unit[loser].type == 7) {
            demoted_type = 9;
        }
        if (Unit[loser].type == 8) {
            demoted_type = 6;
        }

        if (demoted_type >= 0) {
            if (demoted_type == 0 && Unit[loser].profession == 24) {
                demoted_type = 3;
            }
            if (show_message != 0) {
                report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
                report_tile_owner_value(1, ovl16_unit_types[Unit[loser].type].name_resource_index);
                report_tile_owner_value(2, ovl16_unit_types[demoted_type].name_resource_index);
                advance_turn_inner_18842(ovl16_key_demote, 1);
            }
            Unit[loser].type = (uint8_t)demoted_type;
            return 0;
        }

        if (Unit[loser].type == 11) {
            if ((Unit[loser].flags & 0x80) == 0) {
                if (show_message != 0) {
                    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
                    report_tile_owner_value(1, ovl16_unit_types[Unit[loser].type].name_resource_index);
                    advance_turn_inner_18842(ovl16_key_artillery, 1);
                }
                Unit[loser].flags |= 0x80;
                return 0;
            }
            if (show_message != 0) {
                report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
                report_tile_owner_value(1, ovl16_unit_types[Unit[loser].type].name_resource_index);
                advance_turn_inner_18842(ovl16_key_artillery2, 1);
            }
        }
    }

    /* Naval cargo looting when both winner and loser are ships. */
    if (Unit[loser].type >= 13 && Unit[loser].type <= 18 &&
        Unit[winner].type >= 13 && Unit[winner].type <= 18) {
        if (show_message != 0) {
            decode_sound_flags(77);
        }
        while (ovl_07_thunk_21A0(winner, 1, 1) != 0) {
            int16_t picked = ov16_choose_loot_cargo(loser, winner);
            int16_t cargo_transfer_result;
            if (picked < 0) {
                break;
            }
            cargo_transfer_result = sorted_list_reindex((uint8_t)loser, (uint8_t)picked);
            distribute_cargo_to_unit((uint8_t)winner, (uint8_t)cargo_transfer_result,
                                     (uint8_t)ovl16_last_cargo_amount);
            if (show_message != 0 && ovl16_loot_all_mode != 0) {
                report_tile_coordinate(0, (int32_t)nibble_table_base);
                report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
                report_tile_owner_value(1, ovl16_commodity_name_resource_ids[cargo_transfer_result]);
                report_tile_owner_value(2, get_type_value_b_cached((uint8_t)winner_owner));
                report_tile_owner_value(3, ovl16_unit_types[winner_type].name_resource_index);
                advance_turn_inner_18842(ovl16_key_cargocapture, 0);
            }
        }
        Unit[loser].holds_occupied = 0;
    }

check_ship_damage:
    ship_damaged = 0;
    if (Unit[loser].type >= 13 && Unit[loser].type <= 18) {
        uint8_t loser_type = Unit[loser].type;

        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)loser_owner));
        report_tile_owner_value(1, ovl16_unit_types[loser_type].name_resource_index);
        ship_damaged = 1;
        is_ship = 1;

        if (ovl16_unit_types[winner_type].ship_sink_attack != 0) {
            int16_t sink_power = (int16_t)ovl16_unit_types[winner_type].ship_sink_attack;
            int16_t hull_str = (int16_t)ovl16_unit_types[loser_type].ship_hull_strength;
            if (ovl16_random_in_range(1, (int16_t)(sink_power + hull_str)) > hull_str) {
                ship_damaged = 0;
            }

            if (ovl16_unit_types[loser_type].combat_attack_base == 0) {
                int16_t remaining_cap =
                    (int16_t)ovl16_ship_capacity[loser_owner] -
                    (int16_t)ovl16_unit_types[loser_type].cargo_capacity -
                    (int16_t)((uint16_t)ovl16_unit_type_counts[loser_owner][17] *
                              ovl16_galleon_cargo_capacity) -
                    (int16_t)ovl16_unit_type_counts[loser_owner][16];
                if ((int16_t)ovl16_ship_count[loser_owner] -
                        (int16_t)ovl16_armed_ship_count[loser_owner] > 8) {
                    ship_damaged = 0;
                }
                if (loser_type == 13 && (int16_t)turn >= 80) {
                    ship_damaged = 0;
                }
                if (clamp_value((uint8_t)(ovl16_colonist_count[loser_owner] >> 2), 3, 6) >
                    remaining_cap) {
                    ship_damaged = 1;
                }
            } else if ((ovl16_game_options_low & 1) == 0) {
                int16_t same_type_count = (int16_t)ovl16_unit_type_counts[loser_owner][loser_type];
                if (same_type_count > (int16_t)ovl16_owned_colonies[loser_owner] ||
                    ovl16_armed_ship_count[loser_owner] > 8) {
                    ship_damaged = 0;
                }
                if (loser_type == 17 && winner_type == 17 &&
                    (int16_t)ovl16_unit_type_counts[winner_owner][17] < same_type_count) {
                    ship_damaged = 0;
                }
                if (same_type_count < 2 && ovl16_owned_colonies[loser_owner] != 0) {
                    ship_damaged = 1;
                }
            }

            if ((ovl16_game_options_low & 1) != 0 &&
                loser_owner == display_lookup_secondary_index &&
                loser_type == 18 &&
                ovl16_unit_type_counts[loser_owner][18] < 2) {
                ship_damaged = 1;
            }
            if (winner < 0) {
                ship_damaged = 1;
            }
            if (ship_damaged == 0) {
                ovl16_ship_capacity[loser_owner] =
                    (uint8_t)(ovl16_ship_capacity[loser_owner] -
                              ovl16_unit_types[loser_type].cargo_capacity);
                --ovl16_unit_type_counts[loser_owner][loser_type];
                if (ovl16_unit_types[loser_type].combat_attack_base != 0) {
                    --ovl16_armed_ship_count[loser_owner];
                }
            }
        }
    }

    /* Send damaged ship to nearest drydock/shipyard or back to Europe. */
    if (ship_damaged != 0) {
        int16_t damage_turns;
        int16_t loser_def;

        repair_colony = 999;
        best_dist = 9999;
        for (i = 0; i < (int16_t)colony_count; ++i) {
            int16_t dist;
            if (ovl16_colonies[i].nation != (uint8_t)loser_owner) {
                continue;
            }
            if (get_colony_flag_bit((uint8_t)i, 7) == 0) {
                continue;
            }
            dist = calc_weighted_distance_a((uint8_t)tile_x, (uint8_t)tile_y,
                                            ovl16_colonies[i].x, ovl16_colonies[i].y);
            if (dist <= best_dist && dist != 0) {
                best_dist = dist;
                repair_colony = i;
                repair_x = (int16_t)ovl16_colonies[i].x;
                repair_y = (int16_t)ovl16_colonies[i].y;
            }
        }

        if (repair_colony == 999) {
            repair_x = (int16_t)(loser_owner - 20);
            repair_y = repair_x;
            if ((ovl16_game_options_low & 1) != 0 && loser_owner == display_lookup_primary_index) {
                ship_damaged = 0;
                goto check_sunk_or_delete;
            }
            {
                int16_t port_nation = (loser_owner == display_lookup_secondary_index)
                                          ? display_lookup_primary_index
                                          : loser_owner;
                report_tile_owner_value(2, (int16_t)ovl16_nation_name_resource_ids[port_nation]);
            }
        } else {
            ovl_23_thunk_0416(2, ovl16_colonies[repair_colony].name);
        }

        Unit[loser].flags |= 0x80;
        Unit[loser].aux_16 = 0;
        Unit[loser].holds_occupied = 0;
        Unit[loser].order = 0;
        Unit[loser].goto_x = ovl16_nations[loser_owner].home_x;
        Unit[loser].goto_y = ovl16_nations[loser_owner].home_y;

        damage_turns = (int16_t)ovl16_unit_types[winner_type].combat_defense_base;
        if (Unit[winner].type < 13 || Unit[winner].type > 18) {
            damage_turns <<= 1;
        }
        loser_def = (int16_t)ovl16_unit_types[Unit[loser].type].combat_defense_base;
        if (loser_def > damage_turns) {
            Unit[loser].aux_16 = (uint8_t)(loser_def - damage_turns);
        }
        if (Unit[loser].type == 17 && Unit[loser].aux_16 < 4) {
            Unit[loser].aux_16 = 4;
        }
        if (Unit[loser].type == 18 && Unit[loser].aux_16 < 8) {
            Unit[loser].aux_16 = 8;
        }

        unlink_unit_from_tile((uint8_t)loser);
        link_unit_at_tile((uint8_t)loser, (uint8_t)repair_x, (uint8_t)repair_y);
        if (show_message != 0) {
            advance_turn_inner_18842(ovl16_key_shipdamage, 0);
        }
        return 0;
    }

check_sunk_or_delete:
    if (ship_damaged != 0) {
        return 0;
    }

    if (is_ship != 0) {
        report_tile_owner_value(2, get_type_value_b_cached((uint8_t)winner_owner));
        report_tile_owner_value(3, ovl16_unit_types[winner_type].name_resource_index);
        if (show_message != 0) {
            decode_sound_flags(87);
            if (loser_owner < 4 && Player[loser_owner].control == 0) {
                dispatch_music_track(1);
            }
            if (winner_owner < 4 && Player[winner_owner].control == 0) {
                dispatch_music_track(4);
            }
            advance_turn_inner_18842(ovl16_key_shipsunk, 0);
        }
    }

    /* Tax-rate rebate check when a flagged royal/European-purchased unit is lost. */
    if ((Unit[loser].flags & 64) != 0) {
        int16_t matched = -1;
        int16_t idx = 0;

        while (matched < 0 && idx < 6) {
            if (ovl16_ship_tax_table[idx].unit_type == Unit[loser].type) {
                matched = idx;
            }
            ++idx;
        }
        if (matched > 0) {
            int16_t drop = (int16_t)(int8_t)ovl16_nations[loser_owner].tax_rate;
            if (drop > (int16_t)ovl16_ship_tax_table[idx].tax_drop) {
                drop = (int16_t)ovl16_ship_tax_table[idx].tax_drop;
            }
            if (drop > 0) {
                ovl16_nations[loser_owner].tax_rate =
                    (uint8_t)(ovl16_nations[loser_owner].tax_rate - (uint8_t)drop);
                if (loser_owner < 4 && Player[loser_owner].control == 0) {
                    report_tile_owner_value(0, (int16_t)ovl16_king_title_ids[difficulty]);
                    ovl_23_thunk_0416(1, Player[loser_owner].name);
                    report_tile_owner_value(2, ovl16_unit_types[Unit[loser].type].name_resource_index);
                    report_tile_coordinate(0, (int32_t)drop);
                    report_tile_coordinate(1, (int32_t)(int8_t)ovl16_nations[loser_owner].tax_rate);
                }
            }
        }
    }

    delete_unit_from_array((uint8_t)loser);
    unit_removed = 1;
    return unit_removed;
}

/* 4. Walk a tile's unit chain backward, resolving each defeated unit and adjusting shifted indices. */
void ov16_resolve_unit_chain(int16_t chain_head, int16_t winner, int16_t show_message,
                             int16_t tile_x, int16_t tile_y) {
    int16_t cursor = find_unit_list_tail((uint8_t)chain_head);

    while (cursor >= 0) {
        int16_t next_unit = get_unit_next_link((uint8_t)cursor);
        if (ov16_resolve_defeated_unit(cursor, winner, show_message, tile_x, tile_y) != 0) {
            if (next_unit > cursor) {
                --next_unit;
            }
            if (winner > cursor) {
                --winner;
            }
        }
        cursor = next_unit;
    }
}

/* 5. Select and apply a native raid outcome on a European colony (stores, building, ship, or gold). */
void ov16_resolve_colony_raid(int16_t colony_entity, int16_t raider, int16_t tribe_index,
                              int16_t force_raid) {
    int16_t native_idx = (int16_t)(colony_entity - 4);
    int16_t colony_owner;
    int16_t raid_threshold;
    int16_t raid_roll;
    int16_t raid_outcome;
    int16_t cargo_roll = 0;
    int16_t building_id = 0;
    int16_t scanned_unit = -1;
    int16_t stolen_amount = 0;
    int32_t gold_stolen = 0;
    int16_t tries;

    colony_set_current((uint8_t)native_idx);
    select_colony((uint8_t)raider);
    colony_owner = (int16_t)ovl16_current_colony->nation;
    report_tile_owner_value(0, get_type_value_a_cached((uint8_t)colony_entity));
    ovl_23_thunk_0416(1, ovl16_current_colony->name);

    raid_threshold = (int16_t)(count_colony_flag_chain(0) * 3 + 1);
    ovl16_seed_random(ovl16_rng_seed_word);
    raid_roll = (int16_t)(ovl16_random_in_range(0, 12) - 1);
    if (colony_owner < 4 && Player[colony_owner].control == 0) {
        raid_roll += (int16_t)((int16_t)difficulty - 2);
    }

    if (raid_roll < raid_threshold && force_raid == 0) {
        raid_outcome = 0;
    } else {
        raid_outcome = ovl16_random_in_range(1, 4);
        if ((2 - (int16_t)difficulty) * 40 > (int16_t)turn &&
            difficulty <= 1 &&
            (raid_outcome == 2 || raid_outcome == 3)) {
            raid_outcome = 0;
        }
        if (raid_outcome == 2) {
            int16_t burn_cap = (colony_owner < 4 && Player[colony_owner].control == 0)
                                   ? (int16_t)difficulty
                                   : 1;
            if (ovl16_random_in_range(0, 8) > burn_cap + 2) {
                raid_outcome = 1;
            }
            if (get_colony_flag_bit_cur(1) != 0) {
                raid_outcome = 1;
            }
        }
        if (raid_outcome == 4 && get_colony_flag_bit_cur(0) != 0) {
            raid_outcome = 1;
        }
        if (raid_outcome == 3 && get_colony_flag_bit_cur(2) != 0) {
            raid_outcome = 0;
        }
        if (raid_outcome == 1 && get_colony_flag_bit_cur(0) != 0 &&
            ovl16_random_in_range(0, 8) > (int16_t)difficulty) {
            raid_outcome = 0;
        }

        if (raid_outcome == 1) {
            /* Pick a stocked commodity (>= 10 units) to pillage. */
            tries = 0;
            do {
                ++tries;
                cargo_roll = ovl16_random_in_range(0, 15);
                if (ovl16_current_native_nation->horses == 0 && tries == 1 &&
                    ovl16_current_colony->stock[cargo_roll] > 52 &&
                    ovl16_random_in_range(0, 1) == 0) {
                    cargo_roll = 8;
                }
                if (cargo_roll == 15) {
                    (void)ovl16_random_in_range(0, 200);
                }
            } while (tries < 100 && ovl16_current_colony->stock[cargo_roll] < 10);
            if (tries >= 100) {
                raid_outcome = 0;
            }
        } else if (raid_outcome == 2) {
            /* Pick an existing eligible building to burn. */
            int16_t prod_cat = classify_unit_type((uint8_t)ovl16_current_colony->building_in_production, NULL);
            int16_t valid_bldg;

            tries = 0;
            do {
                valid_bldg = 1;
                ++tries;
                building_id = ovl16_random_in_range(0, 41);
                if (building_id == 35) {
                    valid_bldg = 0;
                }
                if (follow_chain_to_end((uint8_t)building_id) == 9) {
                    valid_bldg = 0;
                }
                if (prod_cat == 1 &&
                    follow_chain_to_end((uint8_t)building_id) ==
                        follow_chain_to_end((uint8_t)ovl16_current_colony->building_in_production)) {
                    valid_bldg = 0;
                }
                if (building_id == 39 || building_id == 21 || building_id == 24 ||
                    building_id == 27 || building_id == 0 || building_id == 1 ||
                    building_id == 2 || building_id == 32) {
                    valid_bldg = 0;
                }
            } while (tries < 100 && (get_colony_flag_bit_cur((uint8_t)building_id) == 0 || valid_bldg == 0));

            if (tries >= 100 || valid_bldg == 0) {
                raid_outcome = 0;
            } else {
                /* Walk to highest upgraded building in the same chain. */
                for (;;) {
                    int16_t next_b = (int16_t)ovl16_buildings[building_id].next_flag;
                    if (next_b >= 0 && get_colony_flag_bit_cur((uint8_t)next_b) != 0) {
                        building_id = next_b;
                    } else {
                        break;
                    }
                }
            }
        } else if (raid_outcome == 3) {
            /* Find a ship docked in the colony. */
            scanned_unit = find_unit_at_tile((int16_t)ovl16_current_colony->x,
                                             (int16_t)ovl16_current_colony->y);
            if (chain_has_native_unit((uint8_t)scanned_unit) == 0) {
                raid_outcome = 0;
            } else {
                while (Unit[scanned_unit].type < 13 || Unit[scanned_unit].type > 18) {
                    scanned_unit = get_unit_next_link((uint8_t)scanned_unit);
                }
            }
        } else if (raid_outcome == 4) {
            /* Compute gold stolen proportional to colony population / total colonists. */
            int32_t denom = (int32_t)ovl16_colonist_count[colony_owner] + 1;
            int32_t max_gold = ((int32_t)ovl16_current_colony->population *
                                ovl16_nations[colony_owner].treasury) / denom + 10;
            if (max_gold > 32767) {
                max_gold = 32767;
            }
            gold_stolen = (int32_t)ovl16_random_in_range(50, (int16_t)max_gold);
            if (ovl16_nations[colony_owner].treasury < gold_stolen || gold_stolen < 50) {
                raid_outcome = 0;
            }
        }
    }

    report_tile_owner_value(3, get_type_value_b_cached((uint8_t)colony_owner));
    if ((colony_owner >= 4 || Player[colony_owner].control != 0) && raid_outcome != 0) {
        advance_turn_inner_18842(ovl16_key_raidwreak, 3);
    }

    if (colony_owner < 4 && Player[colony_owner].control == 0) {
        if (raid_outcome == 0) {
            set_word_009A(2);
        } else {
            request_music_track(50);
        }
    }

    if (raid_outcome == 1) {
        if (ovl16_current_colony->stock[cargo_roll] != 0) {
            int16_t half_stock = (int16_t)(ovl16_current_colony->stock[cargo_roll] >> 1);
            int16_t low_bound = (half_stock > 10) ? 10 : half_stock;

            report_tile_owner_value(2, (int16_t)ovl16_commodity_name_resource_ids[cargo_roll]);
            stolen_amount = ovl16_random_in_range(low_bound, half_stock);
            if (stolen_amount > ovl16_current_colony->stock[cargo_roll]) {
                stolen_amount = ovl16_current_colony->stock[cargo_roll];
            }
            if (stolen_amount < 1) {
                stolen_amount = 1;
            }
            ovl16_current_colony->stock[cargo_roll] -= stolen_amount;
            if (colony_owner < 4 && Player[colony_owner].control == 0) {
                decode_sound_flags(79);
                advance_turn_inner_18842(ovl16_key_raidstores, 5);
            }
            if (cargo_roll == 8) {
                ++ovl16_current_native_nation->horses;
                ovl16_current_native_nation->horse_stock += 25;
            }
            if (cargo_roll == 15) {
                ++ovl16_current_native_nation->muskets;
                if (stolen_amount >= 50) {
                    ++ovl16_current_native_nation->muskets;
                }
            }
            if ((colony_flag_byte_get((uint8_t)current_colony_id_plus4, (uint8_t)colony_owner) & 2) == 0) {
                trade_overlay_apply_credit(native_idx, colony_owner, -4, 0);
            }
        }
    } else if (raid_outcome == 2) {
        report_tile_owner_value(2, (int16_t)ovl16_buildings[building_id].name_resource_index);
        if (building_id == 15) {
            --ovl16_current_colony->warehouse_tier;
            if (ovl16_current_colony->warehouse_tier == 0) {
                set_game_flag_bit(15, 0);
            } else {
                report_tile_owner_value(2, (int16_t)ovl16_warehouse_expansion_name);
            }
        } else if (building_id == 30) {
            --ovl16_current_colony->capitol_tier;
            if (ovl16_current_colony->capitol_tier == 0) {
                set_game_flag_bit(30, 0);
            }
            report_tile_owner_value(2, (int16_t)ovl16_capitol_expansion_name);
        } else {
            if (ovl16_buildings[building_id].prerequisite_flag < 0) {
                int16_t status_idx = get_byte_02CA((uint8_t)building_id);
                if (status_idx >= 0) {
                    int16_t slot;
                    for (slot = 0; slot < (int16_t)ovl16_current_colony->population; ++slot) {
                        if (get_colony_status_at_rank((uint8_t)slot) == status_idx) {
                            assign_colonist_to_slot((uint8_t)slot, 13);
                        }
                    }
                }
            }
            set_game_flag_bit((uint8_t)building_id, 0);
        }
        if (colony_owner < 4 && Player[colony_owner].control == 0) {
            decode_sound_flags(83);
            advance_turn_inner_18842(ovl16_key_raidburn, 5);
        }
        if ((colony_flag_byte_get((uint8_t)current_colony_id_plus4, (uint8_t)colony_owner) & 2) == 0) {
            trade_overlay_apply_credit(native_idx, colony_owner, -12, 0);
        }
    } else if (raid_outcome == 3) {
        report_tile_owner_value(2, (int16_t)ovl16_unit_types[Unit[scanned_unit].type].name_resource_index);
        if (colony_owner < 4 && Player[colony_owner].control == 0) {
            decode_sound_flags(75);
            decode_sound_flags(77);
            advance_turn_inner_18842(ovl16_key_raidship, 5);
        }
        ov16_resolve_defeated_unit(scanned_unit, -1, 1,
                                   (int16_t)Unit[scanned_unit].x,
                                   (int16_t)Unit[scanned_unit].y);
        if ((colony_flag_byte_get((uint8_t)current_colony_id_plus4, (uint8_t)colony_owner) & 2) == 0) {
            trade_overlay_apply_credit(native_idx, colony_owner, -16, 0);
        }
    } else if (raid_outcome == 4) {
        ovl16_raid_gold_amount = gold_stolen;
        ovl16_nations[colony_owner].treasury -= gold_stolen;
        if (colony_owner < 4 && Player[colony_owner].control == 0) {
            decode_sound_flags(78);
            advance_turn_inner_18842(ovl16_key_raidgold, 5);
        }
        if ((colony_flag_byte_get((uint8_t)current_colony_id_plus4, (uint8_t)colony_owner) & 2) == 0) {
            trade_overlay_apply_credit(native_idx, colony_owner, -8, 0);
        }
    } else {
        if (colony_owner < 4 && Player[colony_owner].control == 0) {
            decode_sound_flags(91);
            advance_turn_inner_18842(ovl16_key_raidnothing, 5);
        }
    }

    ovl16_tribes[tribe_index].credit[colony_owner] = 0;
}

/* 6. Return the promoted profession for a victorious soldier/dragoon (-1 signals Continental upgrade). */
int16_t ov16_promoted_profession(int16_t profession) {
    int16_t result = 21;

    if (((uint8_t)game_options & 1) != 0 && profession == 21) {
        result = -1;
    }
    if (profession == 26) {
        result = 25;
    }
    if (profession == 25) {
        result = 28;
    }
    if (profession == 27) {
        result = 27;
    }
    return result;
}

/* 7. Roll for combat promotion of `unit_index` and notify human players on success. */
void ov16_maybe_promote_unit(int16_t unit_index, int16_t promotion_adjustment,
                             int16_t success_threshold) {
    int16_t old_profession;
    int16_t new_profession;
    int16_t promotion_range;
    uint8_t owner;

    if (Unit[unit_index].type != 1 && Unit[unit_index].type != 4) {
        return;
    }

    if (Unit[unit_index].profession == 21) {
        if ((ovl16_game_options_low & 1) == 0) {
            return;
        }
        if ((Nation[display_lookup_primary_index].flags & 8) == 0) {
            return;
        }
    } else if (unit_type_check_c(Unit[unit_index].profession) != 0) {
        return;
    }

    promotion_range = (int16_t)(success_threshold + promotion_adjustment);
    owner = (uint8_t)(Unit[unit_index].owner & 15);
    if (owner < 4 && Player[owner].control == 0) {
        promotion_range += (int16_t)difficulty;
    } else {
        promotion_range -= (int16_t)difficulty;
    }

    old_profession = (int16_t)(int8_t)Unit[unit_index].profession;
    if (old_profession == 26) {
        promotion_range -= 10;
    }
    if (old_profession == 25) {
        promotion_range -= 5;
    }

    /* George Washington (father 11) guarantees combat promotion. */
    if (get_nation_bit_flag(owner, 11) == 0) {
        if (ovl16_random_in_range(1, promotion_range) > success_threshold) {
            return;
        }
    }

    new_profession = ov16_promoted_profession(old_profession);
    if (new_profession == old_profession) {
        return;
    }

    if (new_profession < 0) {
        owner = (uint8_t)(Unit[unit_index].owner & 15);
        if (owner >= 4 || Player[owner].control != 0) {
            return;
        }
        Unit[unit_index].type = (Unit[unit_index].type == 1) ? 9 : 7;
    } else {
        Unit[unit_index].profession = (uint8_t)new_profession;
    }

    owner = (uint8_t)(Unit[unit_index].owner & 15);
    if (owner < 4 && Player[owner].control == 0) {
        report_tile_owner_value(0, (int16_t)ovl16_unit_types[Unit[unit_index].type].name_resource_index);
        if (new_profession < 0) {
            advance_turn_inner_18842(ovl16_key_continental, 1);
        } else if (new_profession == 21) {
            advance_turn_inner_18842(ovl16_key_veteran, 1);
        } else {
            report_tile_owner_value(1, get_unit_table_b((uint8_t)old_profession));
            report_tile_owner_value(2, get_unit_table_b((uint8_t)new_profession));
            advance_turn_inner_18842(ovl16_key_valor, 1);
        }
    }
}

/* 8. Combat hook placeholder (no-op in original binary). */
void ov16_combat_hook_noop(int16_t nation) {
    (void)nation;
}

/* 9. Cash a treasure train via the King's galleon (or directly after Independence) and remove it. */
void ov16_cash_treasure(int16_t treasure_unit, int16_t nation) {
    uint8_t dialog_text[80];
    uint16_t treasure_value = (uint16_t)(100U * (uint16_t)Unit[treasure_unit].profession);
    int16_t tax_percent;
    int32_t tax_amount;

    if ((ovl16_game_options_low & 1) != 0) {
        report_tile_coordinate(0, (int32_t)treasure_value);
        advance_turn_inner_18842(ovl16_key_cashtreasure, 2);
        dispatch_music_track(2);
    } else {
        report_tile_owner_value(0, (int16_t)ovl16_king_title_ids[difficulty]);
        ovl_23_thunk_0416(1, Player[nation].name);
        ovl_23_thunk_1AC8(2, 0, (uint16_t)nation);
        report_tile_coordinate(0, (int32_t)(int8_t)Nation[nation].tax_rate);
        crt_strcpy(dialog_text, ovl16_key_kinggalleon);
        if (get_nation_bit_flag((uint8_t)nation, 10) != 0) {
            crt_strcat(dialog_text, ovl16_key_kinggalleon_suffix_a);
        } else {
            crt_strcat(dialog_text, ovl16_key_kinggalleon_suffix_b);
        }
        request_music_track(62);
        if (ovl16_show_king_dialog(dialog_text) != 1) {
            return;
        }

        tax_percent = (int16_t)(int8_t)Nation[nation].tax_rate;
        if (get_nation_bit_flag((uint8_t)nation, 10) == 0) {
            int16_t min_rate = (int16_t)(((int16_t)difficulty + 10) * 5);
            tax_percent <<= 1;
            if (min_rate > tax_percent) {
                tax_percent = min_rate;
            }
        }
        if (tax_percent > 90) {
            tax_percent = 90;
        }

        tax_amount = ((int32_t)treasure_value * (int32_t)tax_percent) / 100;
        report_tile_coordinate(0, (int32_t)treasure_value);
        report_tile_coordinate(1, (int32_t)tax_percent);
        treasure_value = (uint16_t)(treasure_value - (uint16_t)tax_amount);
        report_tile_coordinate(2, (int32_t)treasure_value);
        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)nation));
        report_tile_owner_value(1, (int16_t)ovl16_nation_name_resource_ids[nation]);
        dispatch_music_track(2);
        advance_turn_inner_18842(ovl16_key_lootcash, 2);
        ovl16_nations[nation].tax_total += tax_amount;
    }

    ovl16_nations[nation].treasury += (int32_t)treasure_value;
    ovl16_nations[nation].revenue_total += (int32_t)treasure_value;
    delete_unit_from_array((uint8_t)treasure_unit);
}

/* 10. Main combat resolver: select defender, compute combat strengths and modifiers,
 * animate combat, resolve outcomes (captures, raids, village looting), and emit messages. */
int16_t ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y,
                            int16_t redraw, int16_t spend_moves) {
    uint8_t combat_message[80];
    int16_t colony_index = -1;
    int16_t target_unit = -1;
    int16_t mission_info = -1;
    int16_t outcome_code = 0;
    int16_t settlement_destroyed = 0;
    int16_t no_defender = 0;
    int16_t movement_cost = 0;
    int16_t native_took_muskets = 0;
    int16_t native_took_horses = 0;
    int16_t raid_victory_flag = 0;
    int16_t converted_slaves = 0;
    int16_t unit_removed = 0;
    int16_t attacker_type;
    int16_t movement_left;
    int16_t attacker_owner;
    int16_t attacker_colony;
    int16_t attacker_is_ship;
    int16_t defender_chain;
    int16_t defender;
    int16_t tribe_index;
    int16_t defense_error;
    int16_t defender_owner;
    int16_t defender_type;
    int16_t defender_is_ship;
    int16_t attack_power;
    int16_t defense_power;
    int16_t colonist_slot = 0;
    int16_t colonist_prof = 0;
    int16_t attacker_original_x;
    int16_t attacker_original_y;
    int16_t combat_roll;
    int16_t attacker_won;
    int16_t village_is_capital = 0;
    int16_t rect_x = 0;
    int16_t rect_y = 0;
    int16_t rect_w = 0;
    int16_t rect_h = 0;
    int16_t nearest_colony;
    int16_t scanned_unit;

    attacker_type = (int16_t)Unit[attacker].type;
    movement_left = (int16_t)((uint8_t)get_unit_combat_strength((uint8_t)attacker)) -
                    (int16_t)Unit[attacker].moves_spent;
    if (spend_moves != 0) {
        Unit[attacker].moves_spent = (uint8_t)(Unit[attacker].moves_spent + 3);
    }

    attacker_owner = (int16_t)(Unit[attacker].owner & 15);
    attacker_colony = (int16_t)(int8_t)Unit[attacker].colony_id;
    attacker_is_ship = (attacker_type >= 13 && attacker_type <= 18) ? 1 : 0;

    defender_chain = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);
    defender = ov16_choose_best_defender(defender_chain, attacker_owner);

    ovl16_combat_flags_a = 0;
    ovl16_combat_flags_c = 0;
    ovl16_combat_flags_b = 0;
    ovl16_combat_flags_d = 0;

    if (movement_left < 3) {
        movement_cost = movement_left;
        if (spend_moves != 0) {
            if (attacker_owner >= 4 || Player[attacker_owner].control != 0) {
                return 0;
            }
            report_tile_coordinate(0, (int32_t)movement_left);
            if (advance_turn_inner_18842(ovl16_key_half, 1) != 1) {
                return 0;
            }
        }
        if (movement_left == 2) {
            ovl16_combat_flags_a |= 0x0100U;
        }
        if (movement_left == 1) {
            ovl16_combat_flags_c |= 0x0008U;
        }
    }

    if (spend_moves != 0) {
        update_unit_field_02((uint8_t)attacker);
    }

    tribe_index = get_tribe_at_tile((uint8_t)target_x, (uint8_t)target_y);
    colony_index = find_colony_at_coords_validated((uint8_t)target_x, (uint8_t)target_y);

    if (defender < 0) {
        no_defender = 1;
        if (tribe_index < 0) {
            defense_error = 1;
            goto handle_bad_defense;
        }
        if (colony_index < 0) {
            target_unit = calc_bonuses_inner_18BE0(target_x, target_y);
            if (target_unit < 0) {
                defense_error = 2;
                goto handle_bad_defense;
            }
        }

        if (colony_index >= 0) {
            int16_t sprite_kind;
            int16_t base_def;
            int16_t synth_unit;

            select_colony((uint8_t)colony_index);
            colonist_slot = ovl16_random_in_range(0, (int16_t)(ovl16_current_colony->population - 1));
            colonist_prof = get_player_field_40((uint8_t)colonist_slot);
            base_def = (int16_t)ovl16_unit_types[0].combat_defense_base;
            ovl16_combat_flags_b |= 0x0200U;
            sprite_kind = ovl16_get_indoor_production_code(colonist_prof);
            if (get_nation_bit_flag((uint8_t)tribe_index, 12) != 0 &&
                ovl16_current_colony->stock[15] >= 50) {
                sprite_kind = 75;
                ++base_def;
                ovl16_combat_flags_b |= 0x0400U;
            }
            synth_unit = ovl_07_thunk_1A20((uint16_t)sprite_kind, target_x, target_y,
                                           (uint16_t)tribe_index, (uint16_t)base_def);
            Unit[synth_unit].profession = (uint8_t)colonist_prof;
            defender = synth_unit;
        } else {
            int16_t brave_type = 19;
            int16_t base_def;
            int16_t synth_unit;

            set_colony_by_route((uint8_t)target_unit);
            if (ovl16_current_native_nation->muskets != 0) {
                brave_type = 20;
            }
            if (ovl16_current_native_nation->horse_stock >= 25) {
                brave_type += 2;
            }
            mission_info = (int16_t)ovl16_current_tribe->mission;
            base_def = (int16_t)ovl16_unit_types[brave_type].combat_defense_base;
            synth_unit = ovl_07_thunk_1A20((uint16_t)ovl16_unit_types[brave_type].sprite_kind,
                                           target_x, target_y,
                                           (uint16_t)tribe_index, (uint16_t)base_def);
            ovl16_unit_types[Unit[synth_unit].type].name_resource_index =
                ovl16_unit_types[brave_type].name_resource_index;
            defender = synth_unit;
        }
    }

    if (defender < 0) {
        defense_error = 3;
        goto handle_bad_defense;
    }

    defender_owner = (int16_t)(Unit[defender].owner & 15);
    defender_type = (int16_t)Unit[defender].type;
    defense_power = calc_ai_combat_score((uint8_t)defender, (uint8_t)attacker);
    defender_is_ship = (defender_type >= 13 && defender_type <= 18) ? 1 : 0;

    attack_power = calc_unit_firepower((uint8_t)attacker, 1);
    attack_power = (int16_t)(((ovl16_combat_bonus_word + 4) * attack_power) >> 2);
    attack_power = (int16_t)((attack_power * 3) >> 1);

    if (attacker_owner < 4 && Player[attacker_owner].control == 0) {
        attack_power += (int16_t)(4 - (int16_t)difficulty);
    }
    if (defender_owner < 4 && Player[defender_owner].control == 0) {
        defense_power += (int16_t)(4 - (int16_t)difficulty);
    }

    if (movement_cost != 0) {
        attack_power = (int16_t)((attack_power * movement_cost) / 3);
    }

    if (attacker_is_ship == 0 && defender_is_ship == 0 &&
        UnitTypeProps[attacker_type].combat_attack_base > 1 &&
        UnitTypeProps[defender_type].combat_defense_base < 2) {
        defense_power >>= 1;
    }

    /* Artillery in open terrain vs fortified / in-settlement modifiers. */
    if (tribe_index < 0) {
        if (attacker_type == 11 &&
            ((Unit[defender].order != 5 && Unit[defender].order != 6) || defender_owner >= 4)) {
            attack_power >>= 2;
            ovl16_combat_flags_a |= 0x0800U;
        }
        if (defender_type == 11 &&
            ((Unit[defender].order != 5 && Unit[defender].order != 6) || defender_owner >= 4)) {
            ovl16_combat_flags_b |= 0x0800U;
            defense_power >>= 2;
        }
    } else if (defender_type == 11 && attacker_owner >= 4) {
        ovl16_combat_flags_d |= 0x0001U;
        defense_power <<= 1;
    }

    /* Spanish bonus (+50%) when attacking native settlements. */
    if (attacker_owner == 2 && defender_owner >= 4 && tribe_index >= 0) {
        attack_power += (int16_t)(attack_power >> 1);
        ovl16_combat_flags_a |= 0x1000U;
    }

    /* War of Independence modifiers. */
    if ((ovl16_game_options_low & 1) != 0 && attacker_owner < 4) {
        if (colony_index >= 0) {
            int16_t colony_rebel_percent;
            int16_t flag_bit;

            if (attacker_owner == display_lookup_secondary_index ||
                (ovl16_game_options_low & 2) != 0) {
                ovl16_combat_flags_a |= 0x8000U;
                attack_power += (int16_t)(attack_power >> 1);
            }
            select_colony((uint8_t)colony_index);
            colony_rebel_percent = calc_colony_rebel_percent();
            if (attacker_owner == display_lookup_secondary_index) {
                flag_bit = 2;
                colony_rebel_percent = (int16_t)(100 - colony_rebel_percent);
            } else {
                flag_bit = 4;
            }
            if (colony_rebel_percent != 0) {
                ovl16_combat_flags_c |= (uint16_t)flag_bit;
                attack_power += (int16_t)((colony_rebel_percent * attack_power) / 100);
            }
        } else if (attacker_owner == display_lookup_secondary_index &&
                   check_tile_is_ocean((uint8_t)target_x, (uint8_t)target_y) == 0) {
            attack_power += (int16_t)(((int16_t)difficulty * attack_power) / 20);
        }

        if (attacker_owner == display_lookup_secondary_index) {
            (void)get_indian_nation_at_tile((uint8_t)target_x, (uint8_t)target_y);
        }
    }

    /* AI combat-odds preview mode (spend_moves == 0): clean up synthetic defender and return score. */
    if (spend_moves == 0) {
        if (no_defender != 0) {
            ovl_07_thunk_1A06();
        }
        return (int16_t)((attack_power << 3) / (defense_power + 1));
    }

    /* Early-game / low-difficulty human protection modifiers. */
    if (difficulty <= 1) {
        if ((ovl16_game_options_low & 1) == 0 || colony_index < 0 ||
            (attacker_type >= 13 && attacker_type <= 18)) {
            if (defender_owner < 4 && Player[defender_owner].control == 0 &&
                (int16_t)turn < 80 && colony_index >= 0) {
                if (difficulty == 0) {
                    attack_power -= (int16_t)(attack_power >> 2);
                } else {
                    attack_power >>= 1;
                }
                if (no_defender != 0 && difficulty == 0) {
                    attack_power = 0;
                }
            }
            if (defender_owner < 4 && Player[defender_owner].control == 0 &&
                (attacker_owner < 4 || (int16_t)turn < 80)) {
                attack_power >>= 1;
            }
        }
    }
    if (difficulty == 0 && attacker_owner < 4 && Player[attacker_owner].control == 0) {
        attack_power <<= 1;
    }

    /* Last-colony native mercy and large-colony human defense bonus. */
    if (colony_index >= 0) {
        if (attacker_owner >= 4 && ovl16_owned_colonies[defender_owner] == 1) {
            attack_power = 0;
        }
        if (defender_owner < 4 && Player[defender_owner].control == 0) {
            int16_t col_pop = (int16_t)ovl16_colonies[colony_index].population;
            if ((int16_t)(ovl16_colony_pop_clamped[defender_owner] >> 1) <= col_pop) {
                defense_power += (int16_t)((4 - (int16_t)difficulty) << 2);
            }
        }
    }

    attacker_original_x = (int16_t)Unit[attacker].x;
    attacker_original_y = (int16_t)Unit[attacker].y;
    assign_or_detach_unit((uint8_t)attacker);
    place_unit_at_own_coords((uint8_t)attacker);

    combat_roll = ovl16_random_in_range(1, (int16_t)(defense_power + attack_power));
    attacker_won = (combat_roll <= attack_power) ? 1 : 0;

    /* Unarmed braves cannot defeat human artillery. */
    if (attacker_owner >= 4 && defender_owner < 4 && Player[defender_owner].control == 0 &&
        attacker_type == 19 && defender_type == 11) {
        attacker_won = 0;
        unit_removed = 1;
    }

    /* Optional combat sound, analysis window, and movement animation. */
    if (redraw != 0) {
        int16_t played_native_cry = 0;
        int16_t anim_flags;

        if (attacker_owner >= 4 && defender_owner < 4 && Player[defender_owner].control == 0) {
            decode_sound_flags((uint16_t)(attacker_type + 0x3B));
            played_native_cry = get_flag_bit_540A(13);
            dispatch_flag_action(13);
        }

        if ((ovl16_game_options_high & 2) != 0 &&
            ((attacker_owner < 4 && Player[attacker_owner].control == 0) ||
             (defender_owner < 4 && Player[defender_owner].control == 0) ||
             ovl16_debug_reveal != 0)) {
            call_draw_self_rect((uint8_t)target_x, (uint8_t)target_y);
            ovl16_show_combat_animation(attacker, defender,
                                        attacker_original_x, attacker_original_y,
                                        target_x, target_y,
                                        attacker_owner, defender_owner,
                                        ovl16_ds_1b06_word, ovl16_ds_1b04_word,
                                        attack_power, defense_power, combat_roll);
            played_native_cry = 0;
        }

        if (played_native_cry == 0) {
            uint16_t sfx;
            if (attacker_is_ship != 0 || attacker_type == 11 || defender_type == 11) {
                sfx = 66;
            } else if (attacker_type == 4 || attacker_type == 5 ||
                       attacker_type == 8 || attacker_type == 7) {
                sfx = 76;
            } else if (UnitTypeProps[attacker_type].combat_attack_base > 1 ||
                       UnitTypeProps[defender_type].combat_attack_base > 1) {
                sfx = 65;
            } else {
                sfx = 64;
            }
            decode_sound_flags(sfx);
        }

        anim_flags = 192;
        if (get_tribe_at_tile((uint8_t)target_x, (uint8_t)target_y) < 0 || attacker_won != 0) {
            anim_flags |= 0x10;
        }
        if ((Unit[attacker].owner & 15) != view_nation) {
            anim_flags |= 0x20;
        }
        animate_unit_movement(attacker, anim_flags, defender,
                              attacker_original_x, attacker_original_y,
                              target_x, target_y);
    }

    /* Naval evasion check when a weaker ship is attacked by a stronger ship. */
    if (attacker_is_ship != 0 && defender_is_ship != 0 &&
        ovl16_unit_types[defender_type].combat_attack_base <
            ovl16_unit_types[attacker_type].combat_attack_base) {
        int16_t atk_speed = ovl_15_thunk_2626(attacker);
        int16_t def_speed = ovl_15_thunk_2626(defender);
        if (ovl16_random_in_range(1, (int16_t)(def_speed + atk_speed)) <= def_speed) {
            move_and_continue_unit((uint8_t)attacker, (uint8_t)attacker_original_x,
                                   (uint8_t)attacker_original_y);
            if (redraw != 0) {
                set_active_unit_inner_18BAA(attacker_original_x, attacker_original_y, 1, 1, 1);
                report_tile_owner_value(0, get_type_value_b_cached((uint8_t)defender_owner));
                report_tile_owner_value(1, (int16_t)ovl16_unit_types[defender_type].name_resource_index);
                report_tile_owner_value(2, get_type_value_b_cached((uint8_t)attacker_owner));
                report_tile_owner_value(3, (int16_t)ovl16_unit_types[attacker_type].name_resource_index);
                advance_turn_inner_18842(ovl16_key_evasive, 0);
            }
            return 0;
        }
    }

    if (no_defender != 0) {
        ovl_07_thunk_1A06();
    }

    /* Apply win/loss effects to units, colonies, and native villages. */
    if (attacker_won != 0) {
        relink_unit_to_chain_head((uint8_t)attacker);
        if (attacker_owner >= 4 && colony_index >= 0 &&
            (ovl16_current_colony->population > 1 || no_defender == 0)) {
            raid_victory_flag = 1;
            Unit[attacker].flags |= 0x10;
        }
        if (no_defender != 0 && colony_index >= 0 && attacker_owner < 4) {
            outcome_code = 1;
        }

        if (no_defender == 0) {
            if (redraw != 0) {
                uint16_t win_sfx;
                if (attacker_is_ship != 0 || attacker_type == 11) {
                    win_sfx = 67;
                } else if (tribe_index >= 0) {
                    win_sfx = 73;
                } else {
                    win_sfx = 64;
                }
                decode_sound_flags(win_sfx);
            }

            if (UnitTypeProps[attacker_type].combat_attack_base == 0 ||
                (attacker_type >= 13 && attacker_type <= 18) ||
                (defender_type >= 13 && defender_type <= 18)) {
                ov16_resolve_unit_chain(defender, attacker, redraw, target_x, target_y);
            } else {
                ov16_resolve_defeated_unit(defender, attacker, redraw, target_x, target_y);
            }
        } else if (colony_index >= 0) {
            int16_t is_european_attacker = (attacker_owner < 4) ? 1 : 0;
            if (ovl16_current_colony->population > 1 || is_european_attacker != 0) {
                if (is_european_attacker == 0) {
                    copy_tile_assignments_forward((uint8_t)colonist_slot);
                }
                if (redraw != 0) {
                    decode_sound_flags((outcome_code != 0) ? 75 : 74);
                }
            } else {
                scanned_unit = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);
                if (scanned_unit >= 0) {
                    ov16_resolve_unit_chain(scanned_unit, attacker, redraw, target_x, target_y);
                }
                if (redraw != 0) {
                    decode_sound_flags(74);
                }
                if (attacker_owner >= 4) {
                    colony_set_current((uint8_t)(attacker_owner - 4));
                    if (ovl16_current_colony->stock[8] != 0) {
                        ++ovl16_current_native_nation->horses;
                    }
                    if (ovl16_current_colony->stock[15] != 0) {
                        ++ovl16_current_native_nation->muskets;
                    }
                }
                ovl_23_thunk_0416(3, ovl16_current_colony->name);
                ovl_03_thunk_1254(colony_index);
                settlement_destroyed = 1;
            }
        } else {
            village_is_capital = (int16_t)(ovl16_current_tribe->state & 4);
            if (ovl16_current_tribe->population > 1) {
                --ovl16_current_tribe->population;
                if (redraw != 0) {
                    decode_sound_flags(72);
                }
            } else {
                if (attacker_owner < 4 && Player[attacker_owner].control == 0) {
                    ovl16_current_native_nation->flags |= 64;
                }
                ovl_12_thunk_1248(target_unit);
                settlement_destroyed = 1;
                if (redraw != 0) {
                    decode_sound_flags(74);
                }
                if ((mission_info & 0x0F) == attacker_owner) {
                    scanned_unit = create_unit(3, (uint8_t)attacker_owner,
                                               (uint8_t)target_x, (uint8_t)target_y);
                    if (scanned_unit >= 0 && (mission_info & 0x10) != 0) {
                        Unit[scanned_unit].profession = 24;
                    }
                }
            }
        }

        attacker = find_unit_at_tile(-2, -2);
        attacker = find_unit_chain_tail_b((uint8_t)attacker);
        ov16_maybe_promote_unit(attacker, attack_power, defense_power);

        /* Native units capturing horses or muskets from defeated European units. */
        if (attacker_owner >= 4 && defender_owner < 4 &&
            no_defender == 0 && raid_victory_flag == 0) {
            if ((defender_type == 4 || defender_type == 5) &&
                (attacker_type == 19 || attacker_type == 20)) {
                native_took_horses = 1;
                Unit[attacker].type = (uint8_t)(Unit[attacker].type + 2);
                update_unit_field_02((uint8_t)attacker);
                ++ovl16_native_nations[attacker_owner - 4].horses;
            } else if (defender_type == 1 && (attacker_type == 21 || attacker_type == 19)) {
                native_took_muskets = 1;
                ++Unit[attacker].type;
            }
        }
        relink_unit_to_chain_head((uint8_t)attacker);
    }

    if (attacker_won == 0 || raid_victory_flag != 0) {
        if (attacker_won == 0) {
            ov16_maybe_promote_unit(defender, defense_power, attack_power);
            ov16_resolve_unit_chain(attacker, defender, redraw,
                                    attacker_original_x, attacker_original_y);
        } else {
            remove_all_units_in_chain((uint8_t)attacker);
        }
        scanned_unit = find_unit_at_tile(-2, -2);
        if (scanned_unit >= 0) {
            move_and_continue_unit((uint8_t)attacker, (uint8_t)attacker_original_x,
                                   (uint8_t)attacker_original_y);
        }
        if (attacker_won != 0 && redraw != 0) {
            decode_sound_flags((attacker_is_ship != 0) ? 68 : 69);
        }
    } else {
        move_and_continue_unit((uint8_t)attacker, (uint8_t)attacker_original_x,
                               (uint8_t)attacker_original_y);
    }

    if (redraw != 0) {
        rect_y = (target_y <= attacker_original_y) ? target_y : attacker_original_y;
        rect_x = (target_x <= attacker_original_x) ? target_x : attacker_original_x;
        rect_w = (int16_t)(target_x - rect_x + 2);
        rect_h = (int16_t)(target_y - rect_y + 2);

        if (raid_victory_flag == 0 && attacker_won != 0) {
            set_active_unit_inner_18BAA(attacker_original_x, attacker_original_y, 1, 1, 1);
        }
        if (attacker_won == 0) {
            set_active_unit_inner_18BAA(target_x, target_y, 1, 1, 1);
        }
        if (settlement_destroyed != 0) {
            set_related_1900C(0);
        }
        set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
        copy_screen_to_vga(8);
    }

    report_tile_owner_value(0, get_type_value_a_cached((uint8_t)attacker_owner));
    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)defender_owner));
    nearest_colony = find_nearest_colony((uint8_t)target_x, (uint8_t)target_y, (uint8_t)-1, (uint8_t)-1);
    if (nearest_colony >= 0) {
        if (settlement_destroyed == 0) {
            ovl_23_thunk_0416(3, ovl16_current_colony->name);
        }
    } else {
        report_tile_owner_value(3, (int16_t)ovl16_ds_2ddc_word);
    }

    /* European vs human European battle report (non-capture, non-burn). */
    if (attacker_owner < 4 && defender_owner < 4 && Player[defender_owner].control == 0 &&
        settlement_destroyed == 0 && outcome_code == 0) {
        if (no_defender != 0) {
            report_tile_owner_value(2, get_unit_table_a((uint8_t)colonist_prof));
        } else {
            report_tile_owner_value(2, (int16_t)ovl16_unit_types[defender_type].name_resource_index);
        }
        if (attacker_won != 0) {
            report_tile_owner_value(4, (int16_t)ovl16_ds_2e4c_word);
            advance_turn_inner_18842(ovl16_key_europewin, 1);
        } else {
            report_tile_owner_value(4, (int16_t)((defender_type < 7) ? ovl16_ds_2e4c_word : ovl16_ds_2e4e_word));
            set_music_track_with_notify(4);
            advance_turn_inner_18842(ovl16_key_europelose, 1);
        }
    }

    /* European vs European colony capture, burning, or naval occupation. */
    if (attacker_owner < 4 && defender_owner < 4) {
        int16_t colony_captured = (outcome_code != 0 && settlement_destroyed == 0) ? 1 : 0;
        int16_t ship_won = (attacker_is_ship != 0 && defender_is_ship != 0 && attacker_won != 0) ? 1 : 0;

        if (settlement_destroyed != 0) {
            report_tile_owner_value(0, get_type_value_a_cached((uint8_t)attacker_owner));
            report_tile_owner_value(1, get_type_value_a_cached((uint8_t)defender_owner));
            if (defender_owner < 4 && Player[defender_owner].control == 0) {
                set_music_track_with_notify(1);
                dispatch_flag_action(11);
                advance_turn_inner_18842(ovl16_key_burned, 1);
            } else if (attacker_owner < 4 && Player[attacker_owner].control == 0) {
                set_music_track_with_notify(4);
                advance_turn_inner_18842(ovl16_key_burned2, 1);
            } else {
                advance_turn_inner_18842(ovl16_key_burned3, 2);
            }
        }

        if (colony_captured != 0 || ship_won != 0) {
            int16_t anim_flags;

            assign_or_detach_unit((uint8_t)attacker);
            relink_unit_to_chain_head((uint8_t)attacker);
            scanned_unit = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);
            ov16_resolve_unit_chain(scanned_unit, attacker, redraw, target_x, target_y);
            attacker = find_unit_at_tile(-2, -2);
            attacker = find_unit_chain_tail_b((uint8_t)attacker);

            if (redraw != 0) {
                if ((ovl16_game_options_low & 1) != 0) {
                    set_music_track_with_notify(3);
                }
                anim_flags = ((Unit[attacker].owner & 15) == view_nation) ? 192 : 224;
                animate_unit_movement(attacker, anim_flags, -1,
                                      attacker_original_x, attacker_original_y,
                                      target_x, target_y);
            }

            move_and_continue_unit((uint8_t)attacker, (uint8_t)target_x, (uint8_t)target_y);
            set_tile_visitor_nibble((uint8_t)target_x, (uint8_t)target_y, (uint8_t)attacker_owner);

            if (colony_captured != 0) {
                int16_t dir;
                uint8_t old_owner;
                int8_t pop;

                if (attacker_owner < 4 && Player[attacker_owner].control == 0) {
                    set_music_track_with_notify(4);
                } else if (defender_owner < 4 && Player[defender_owner].control == 0) {
                    set_music_track_with_notify(1);
                }

                if ((ovl16_game_options_low & 1) != 0) {
                    if (attacker_owner == display_lookup_secondary_index) {
                        ovl16_game_options_low |= 64;
                    }
                    if (attacker_owner == display_lookup_primary_index &&
                        (ovl16_hint_flags & 1) == 0) {
                        ovl16_hint_flags |= 1;
                        advance_turn_inner_18842(ovl16_key_howtowin, 1);
                    }
                }

                old_owner = ovl16_current_colony->nation;
                --ovl16_owned_colonies[old_owner];
                pop = ovl16_current_colony->population;
                ovl16_colony_pop_clamped[old_owner] =
                    (uint8_t)(ovl16_colony_pop_clamped[old_owner] - (uint8_t)pop);
                ovl16_current_colony->nation = (uint8_t)attacker_owner;
                ++ovl16_owned_colonies[attacker_owner];
                ovl16_colony_pop_clamped[attacker_owner] =
                    (uint8_t)(ovl16_colony_pop_clamped[attacker_owner] + (uint8_t)pop);
                ovl16_current_colony->rebel_dividend =
                    (ovl16_current_colony->rebel_dividend * 2) / 3;

                for (dir = 0; dir < 8; ++dir) {
                    int16_t nx = (int16_t)(target_x + (int16_t)x_offsets[dir]);
                    int16_t ny = (int16_t)(target_y + (int16_t)y_offsets[dir]);
                    if (check_tile_has_tribe((uint8_t)nx, (uint8_t)ny) < 0) {
                        set_tile_visitor_nibble((uint8_t)nx, (uint8_t)ny, (uint8_t)attacker_owner);
                    }
                }

                if ((ovl16_game_options_low & 1) != 0 &&
                    attacker_owner == display_lookup_secondary_index) {
                    for (dir = 0; dir < 8; ++dir) {
                        int16_t nx = (int16_t)(target_x + (int16_t)x_offsets[dir]);
                        int16_t ny = (int16_t)(target_y + (int16_t)y_offsets[dir]);
                        scanned_unit = find_unit_at_tile(nx, ny);
                        if (scanned_unit >= 0 &&
                            (Unit[scanned_unit].owner & 15) == (uint8_t)attacker_owner) {
                            while (scanned_unit > 0) {
                                Unit[scanned_unit].colony_id = ovl16_current_colony_idx;
                                scanned_unit = get_unit_next_link((uint8_t)scanned_unit);
                            }
                        }
                    }
                }
            }

            if (redraw != 0) {
                set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 1);
            }
        }

        if (colony_captured != 0 && redraw != 0) {
            int16_t total_def_pop;
            int16_t col_i;

            report_tile_owner_value(0, get_type_value_a_cached((uint8_t)attacker_owner));
            ovl_23_thunk_0416(2, ovl16_current_colony->name);
            total_def_pop = (int16_t)ovl16_current_colony->population;
            for (col_i = 0; col_i < (int16_t)colony_count; ++col_i) {
                if (ovl16_colonies[col_i].nation == (uint8_t)defender_owner) {
                    total_def_pop += (int16_t)ovl16_colonies[col_i].population;
                }
            }
            if (total_def_pop < 1) {
                total_def_pop = 1;
            }

            if ((ovl16_game_options_low & 1) == 0) {
                int32_t plunder = ((int32_t)ovl16_current_colony->population *
                                   ovl16_nations[defender_owner].treasury) / (int32_t)total_def_pop;
                ovl16_nations[defender_owner].treasury -= plunder;
                ovl16_nations[attacker_owner].treasury += plunder;
                report_tile_coordinate(0, plunder);
            }

            ovl16_nation_peace_timer[attacker_owner] = 0;
            ovl16_nation_peace_timer[defender_owner] = 0;
            if ((ovl16_nations[attacker_owner].diplomacy_flags[defender_owner] & 2) != 0) {
                ovl16_nations[attacker_owner].diplomacy_flags[defender_owner] &= (uint8_t)(~2U);
            } else {
                ovl16_nations[defender_owner].diplomacy_flags[attacker_owner] |= 2;
            }

            if ((defender_owner < 4 && Player[defender_owner].control == 0) ||
                (attacker_owner < 4 && Player[attacker_owner].control == 0)) {
                if ((ovl16_game_options_low & 1) != 0) {
                    advance_turn_inner_18842(ovl16_key_captured3, 1);
                } else {
                    advance_turn_inner_18842(ovl16_key_captured, 1);
                }
            } else {
                advance_turn_inner_18842(ovl16_key_captured2, 2);
            }

            if (attacker_owner < 4 && Player[attacker_owner].control == 0) {
                turn_overlay_expeditionary_force(colony_index);
            }
        }
    }

    /* Native attacking European colony or unit: raid, colony burn, or tension adjustment. */
    if (attacker_owner >= 4 && defender_owner < 4) {
        colony_set_current((uint8_t)(attacker_owner - 4));
        if (nearest_colony >= 0 && nearest_colony_distance == 0 && attacker_won == 0) {
            ov16_resolve_colony_raid(attacker_owner, nearest_colony, attacker_colony, unit_removed);
        } else {
            int16_t credit_delta = 0;

            ovl16_tribes[attacker_colony].credit[defender_owner] = 0;
            if (raid_victory_flag != 0) {
                report_tile_owner_value(2, get_unit_table_a((uint8_t)colonist_prof));
                if (settlement_destroyed != 0) {
                    if (defender_owner < 4 && Player[defender_owner].control == 0) {
                        decode_sound_flags(83);
                        request_music_track(50);
                        dispatch_flag_action(11);
                        advance_turn_inner_18842(ovl16_key_indianburncolony, 1);
                    } else {
                        advance_turn_inner_18842(ovl16_key_indianburncolony2, 3);
                    }
                    credit_delta = -50;
                } else {
                    int16_t diff_term;
                    if (defender_owner < 4 && Player[defender_owner].control == 0) {
                        request_music_track(50);
                        advance_turn_inner_18842(ovl16_key_indianwincolony, 1);
                        diff_term = (int16_t)difficulty;
                    } else {
                        advance_turn_inner_18842(ovl16_key_indianwincolony2, 3);
                        diff_term = 0;
                    }
                    credit_delta = (int16_t)(diff_term - 10);
                }
            } else {
                if (no_defender != 0) {
                    report_tile_owner_value(2, get_unit_table_a((uint8_t)colonist_prof));
                } else {
                    report_tile_owner_value(2, (int16_t)ovl16_unit_types[defender_type].name_resource_index);
                }
                if (attacker_won != 0) {
                    int16_t diff_term;
                    crt_strcpy(combat_message, ovl16_key_indianwin0);
                    if (native_took_muskets != 0) {
                        combat_message[9] = '1';
                    }
                    if (native_took_horses != 0) {
                        combat_message[9] = '2';
                    }
                    if (native_took_muskets != 0 || native_took_horses != 0) {
                        report_tile_owner_value(4, get_type_value_b_cached((uint8_t)attacker_owner));
                    }
                    if (defender_owner < 4 && Player[defender_owner].control == 0) {
                        request_music_track(50);
                        advance_turn_inner_18842(combat_message, 1);
                        diff_term = (int16_t)(difficulty >> 1);
                    } else {
                        diff_term = 0;
                    }
                    credit_delta = (int16_t)(diff_term - 5);
                } else {
                    report_tile_owner_value(4, (int16_t)((defender_type < 7) ? ovl16_ds_2e4c_word : ovl16_ds_2e4e_word));
                    if (defender_owner < 4 && Player[defender_owner].control == 0) {
                        set_music_track_with_notify(4);
                        advance_turn_inner_18842(ovl16_key_indianlose, 1);
                    }
                }
            }

            if (credit_delta != 0 &&
                (colony_flag_byte_get((uint8_t)current_colony_id_plus4, (uint8_t)defender_owner) & 2) == 0) {
                trade_overlay_apply_credit((int16_t)current_colony_id, defender_owner, credit_delta, 0);
            }
        }
    }

    /* European victory over native village: converts, treasure loot, and capital capitulation. */
    if (attacker_owner < 4 && defender_owner >= 4 && attacker_won != 0) {
        if (no_defender != 0 && mission_info >= 0 && (mission_info & 0x0F) == attacker_owner) {
            int16_t convert_chance = ((mission_info & 0x10) != 0) ? 8 : 4;
            if (attacker_owner == 2) {
                convert_chance += 4;
            }
            if (get_nation_bit_flag((uint8_t)attacker_owner, 23) != 0) {
                convert_chance += 4;
            }
            if (get_nation_bit_flag((uint8_t)attacker_owner, 24) != 0) {
                convert_chance -= 4;
            }
            converted_slaves = (ovl16_random_in_range(0, 12) < convert_chance) ? 1 : 0;
            if (converted_slaves != 0) {
                if (Player[attacker_owner].control == 0) {
                    report_tile_owner_value(0, get_type_value_a_cached((uint8_t)defender_owner));
                    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)attacker_owner));
                    advance_turn_inner_18842(ovl16_key_indianslaves, 1);
                }
                scanned_unit = create_unit(0, (uint8_t)attacker_owner,
                                           (uint8_t)attacker_original_x,
                                           (uint8_t)attacker_original_y);
                if (scanned_unit >= 0) {
                    Unit[scanned_unit].profession = 27;
                    if (redraw != 0 && settlement_destroyed == 0) {
                        set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
                        copy_screen_to_vga(8);
                    }
                }
            }
        }

        if (settlement_destroyed != 0) {
            int16_t has_cortes;
            int16_t is_spanish;
            int16_t loot_roll = 0;
            int16_t settlement_kind;
            uint8_t tech_level;

            if (Player[attacker_owner].control == 0) {
                set_music_track_with_notify(4);
            }
            ++ovl16_nations[attacker_owner].villages_burned;
            colony_set_current((uint8_t)(defender_owner - 4));
            has_cortes = get_nation_bit_flag((uint8_t)attacker_owner, 10);
            is_spanish = (attacker_owner == 2) ? 1 : 0;
            tech_level = ovl16_current_native_nation->tech_level;

            if (tech_level == 0) {
                int16_t chance_max = (is_spanish < 1) ? 6 : 3;
                if (ovl16_random_in_range(0, chance_max) == 0 ||
                    village_is_capital != 0 || has_cortes != 0) {
                    loot_roll = ovl16_random_in_range(2, 4);
                }
                if (village_is_capital != 0) {
                    loot_roll <<= 1;
                }
                if (has_cortes != 0) {
                    loot_roll += (int16_t)(loot_roll >> 1);
                }
            } else if (tech_level == 1) {
                if (ovl16_random_in_range(0, 2) == 0 ||
                    village_is_capital != 0 || has_cortes != 0) {
                    loot_roll = ovl16_random_in_range(3, 8);
                }
                if (village_is_capital != 0) {
                    loot_roll <<= 1;
                }
                if (has_cortes != 0) {
                    loot_roll += (int16_t)(loot_roll >> 1);
                }
            } else if (tech_level == 2) {
                int16_t base = (village_is_capital != 0)
                                   ? ovl16_random_in_range(4, 10)
                                   : ovl16_random_in_range(2, 6);
                if (has_cortes >= 1) {
                    base += 6;
                }
                if (is_spanish >= 1) {
                    base += 3;
                }
                loot_roll = (int16_t)(base * 10);
            } else if (tech_level == 3) {
                int16_t factor = (village_is_capital < 1) ? 16 : 25;
                loot_roll = (int16_t)(ovl16_random_in_range(0, 4) + 2);
                if (has_cortes >= 1) {
                    factor += 10;
                }
                if (is_spanish >= 1) {
                    factor += 5;
                }
                loot_roll = (int16_t)(factor * loot_roll);
            }

            settlement_kind = (village_is_capital != 0) ? 4 : (int16_t)tech_level;
            report_tile_owner_value(0, get_type_value_b_cached((uint8_t)attacker_owner));
            report_tile_owner_value(1, get_type_value_b_cached((uint8_t)defender_owner));
            report_tile_owner_value(2, (int16_t)ovl16_tribe_settlement_names[settlement_kind].name_resource_index);

            if (loot_roll != 0) {
                scanned_unit = create_unit(10, (uint8_t)attacker_owner,
                                           (uint8_t)target_x, (uint8_t)target_y);
                if (scanned_unit >= 0) {
                    Unit[scanned_unit].profession = (uint8_t)loot_roll;
                    report_tile_coordinate(0, (int32_t)(loot_roll * 100));
                    set_music_track_with_notify(2);
                    advance_turn_inner_18842(ovl16_key_loot, 1);
                    ov16_combat_hook_noop(attacker_owner);
                } else {
                    loot_roll = 0;
                }
            } else {
                advance_turn_inner_18842(ovl16_key_loot2, 1);
            }

            if (redraw != 0) {
                set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
                if (loot_roll != 0 || converted_slaves != 0) {
                    copy_screen_to_vga(8);
                }
            }

            if (village_is_capital != 0) {
                int16_t tension_delta = (int16_t)(15 - (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)attacker_owner));
                int16_t t_idx;

                if (tension_delta < 0) {
                    trade_overlay_apply_credit(ovl16_current_native_id, attacker_owner, tension_delta, 0);
                }
                for (t_idx = 0; t_idx < (int16_t)tribe_count; ++t_idx) {
                    if (ovl16_tribes[t_idx].nation == (uint8_t)ovl16_current_native_id) {
                        ovl16_tribes[t_idx].credit[attacker_owner] = 0;
                    }
                }
                if (Player[attacker_owner].control == 0) {
                    report_tile_owner_value(0, get_type_value_b_cached((uint8_t)defender_owner));
                    report_tile_owner_value(1, get_type_value_b_cached((uint8_t)attacker_owner));
                    ovl_23_thunk_119C(ovl16_key_indianbow, ovl16_current_native_id);
                }
            }
        }
    }

    return 0;

handle_bad_defense:
    ovl16_notify_bad_defense(ovl16_key_bad_defense, target_x, target_y, defense_error);
    if (check_bounds_2d((uint8_t)target_x, (uint8_t)target_y) != 0) {
        scanned_unit = find_or_report_unit_at_tile((uint8_t)target_x, (uint8_t)target_y);
        if (scanned_unit >= 0) {
            remove_all_units_in_chain((uint8_t)scanned_unit);
        }
        scanned_unit = find_colony_at_coords_validated((uint8_t)target_x, (uint8_t)target_y);
        if (scanned_unit >= 0) {
            ovl_03_thunk_1254(scanned_unit);
        }
        scanned_unit = calc_bonuses_inner_18BE0(target_x, target_y);
        if (scanned_unit >= 0) {
            ovl_12_thunk_1248(scanned_unit);
        }
        set_map_layer_bit((uint8_t)target_x, (uint8_t)target_y, 1, 0);
        set_map_layer_bit((uint8_t)target_x, (uint8_t)target_y, 2, 0);
        if (redraw != 0) {
            set_related_1900C(0);
            copy_screen_to_vga(8);
        }
    }
    return 0;
}
