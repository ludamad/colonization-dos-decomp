/* VROOMM module 04 — Europe screen, market pricing, shipping, arming, recruitment,
 * royal taxation, boycotts, and king events (25,664 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_04.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ── Module-local data layouts (matching original 16-bit DS tables) ──────── */

/* Full 316-byte (0x13C) European nation economic & market record at DS:0x8808. */
struct Ovl04NationState {
    uint8_t flags;                     /* +0x00: bit 0x04 inactive, 0x20 visited king, 0x40 dock arrived */
    int8_t tax_rate;                   /* +0x01: current royal tax percentage */
    uint8_t recruit[3];                /* +0x02..+0x04: 3 dock immigrant professions */
    uint8_t king_fund_count;           /* +0x05: number of royal treasury requests */
    uint8_t recruit_count;             /* +0x06: total immigrants recruited (capped at 180) */
    uint8_t father_flag_bytes[5];      /* +0x07..+0x0B: founding-father bitflags */
    uint16_t liberty_bells_total;      /* +0x0C */
    uint16_t liberty_bells_last_turn;  /* +0x0E */
    int16_t last_tax_delta;            /* +0x10 */
    int16_t current_father;            /* +0x12 */
    uint8_t field_14;                  /* +0x14 */
    uint8_t field_15;                  /* +0x15 */
    int16_t field_16;                  /* +0x16 */
    uint8_t field_18;                  /* +0x18 */
    uint8_t field_19;                  /* +0x19 */
    uint8_t field_1a;                  /* +0x1A */
    uint8_t field_1b[3];               /* +0x1B..+0x1D */
    uint16_t artillery_purchased;      /* +0x1E: artillery purchase surcharge counter */
    uint16_t boycott_bitmap;           /* +0x20: bit i = commodity i boycotted */
    int32_t royal_tax_collected;       /* +0x22..+0x25 */
    int32_t net_trade_proceeds;        /* +0x26..+0x29 */
    int32_t gold;                      /* +0x2A..+0x2D */
    int16_t crosses;                   /* +0x2E */
    int16_t crosses_needed;            /* +0x30 */
    uint8_t sea_entry_x;               /* +0x32 */
    uint8_t sea_entry_y;               /* +0x33 */
    uint8_t field_34[12];              /* +0x34..+0x3F */
    uint8_t field_40[4];               /* +0x40..+0x43 */
    uint8_t recruit_lfsr_state;        /* +0x44 */
    uint8_t recruit_lfsr_offset;       /* +0x45 */
    int16_t field_46;                  /* +0x46 */
    uint8_t field_48;                  /* +0x48 */
    uint8_t field_49;                  /* +0x49 */
    int16_t field_4a;                  /* +0x4A */
    int8_t market_price[16];           /* +0x4C..+0x5B: base commodity price */
    int16_t price_pressure[16];        /* +0x5C..+0x7B: accumulated price pressure */
    int32_t trade_value[16];           /* +0x7C..+0xBB: cumulative net gold traded */
    int32_t trade_volume_total[16];    /* +0xBC..+0xFB: cumulative volume traded */
    int32_t trade_volume_recent[16];   /* +0xFC..+0x13B: recent trade volume */
};

/* 9-byte commodity market parameter entry at DS:0x96FC (16 entries). */
struct Ovl04CommodityMarket {
    int8_t start_price_min;            /* +0x00 (DS:0x96FC) */
    int8_t start_price_max;            /* +0x01 (DS:0x96FD) */
    int8_t min_price;                  /* +0x02 (DS:0x96FE) */
    int8_t max_price;                  /* +0x03 (DS:0x96FF) */
    int8_t buy_spread;                 /* +0x04 (DS:0x9700) */
    int8_t threshold_up;               /* +0x05 (DS:0x9701) */
    int8_t threshold_down;             /* +0x06 (DS:0x9702) */
    int8_t pressure_decay;             /* +0x07 (DS:0x9703) */
    uint8_t volume_shift;              /* +0x08 (DS:0x9704) */
};

/* 8-byte profession metadata entry at DS:0x8EA2 (28 entries). */
struct Ovl04ProfessionInfo {
    uint16_t title_id;                 /* +0x00 (DS:0x8EA2) */
    uint16_t name_id;                  /* +0x02 (DS:0x8EA4) */
    uint16_t reserved_04;              /* +0x04 (DS:0x8EA6) */
    int16_t royal_train_cost;          /* +0x06 (DS:0x8EA8) */
};

/* 6-byte Europe unit/ship purchase catalog entry at DS:0x978D (6 entries). */
struct Ovl04PurchaseOption {
    uint8_t unit_type;                 /* +0x00 (DS:0x978D) */
    uint8_t pad_01[2];                 /* +0x01..+0x02 */
    int16_t base_cost;                 /* +0x03 (DS:0x9790) */
    uint8_t pad_05;                    /* +0x05 */
};

/* 14-byte unit-type display & capacity table entry at DS:0x5230. */
struct Ovl04UnitTypeEntry {
    uint16_t name_id;                  /* +0x00 (DS:0x5230) */
    uint8_t sprite_id;                 /* +0x02 (DS:0x5232) */
    uint8_t pad_03[4];                 /* +0x03..+0x06 */
    uint8_t cargo_capacity;            /* +0x07 (DS:0x5237) */
    uint8_t cargo_weight;              /* +0x08 (DS:0x5238) */
    uint8_t pad_09[5];                 /* +0x09..+0x0D */
};

/* 12-byte sprite dimension descriptor inside the sprite atlas at DS:0x083E. */
struct Ovl04SpriteAtlas {
    uint8_t header[0x3E];
    int16_t sprite_widths[64];         /* stride 12 bytes in original atlas */
};

/* ── Module-local DS globals and tables ─────────────────────────────────── */

extern struct Ovl04NationState ovl04_nations[4];            /* DS:0x8808 */
extern struct Ovl04NationState *europe_nation_record;       /* DS:0x84FC */
extern struct Ovl04CommodityMarket ovl04_commodity_market[16]; /* DS:0x96FC */
extern struct Ovl04ProfessionInfo ovl04_professions[28];    /* DS:0x8EA2 */
extern struct Ovl04PurchaseOption ovl04_purchase_catalog[6];/* DS:0x978D */
extern struct Ovl04UnitTypeEntry ovl04_unit_types[24];      /* DS:0x5230 */

extern int16_t europe_word_table_53ea[16];                  /* DS:0x53EA */
extern int16_t europe_word_table_53c8[4];                   /* DS:0x53C8 */
extern int16_t europe_word_table_838c[4];                   /* DS:0x838C */
extern int16_t europe_difficulty_palette_ids[5];            /* DS:0x8394 */
extern int16_t europe_word_table_8d42[4];                   /* DS:0x8D42 */
extern int16_t ovl04_nation_adjective_ids[4];               /* DS:0x8D0A */
extern int16_t europe_word_table_941c[4];                   /* DS:0x941C */
extern int16_t europe_word_table_97c0[16];                  /* DS:0x97C0 */
extern int16_t europe_word_table_9800[2];                   /* DS:0x9800 */
extern int16_t europe_unit_type_text_ids[24];               /* DS:0x93B2 */
extern int16_t europe_menu_string_ids[3];                   /* DS:0x93D8 */
extern int16_t ovl04_drag_hint_text_ids[32];                /* DS:0x2DBA */
extern uint8_t ovl04_cached_sell_prices[4][16];             /* DS:0x84BC */
extern uint8_t ovl04_nation_tax_weight[4];                  /* DS:0x9410 */
extern uint8_t ovl04_nation_strength[4];                    /* DS:0x942C */
extern uint8_t ovl04_nation_trade_matrix[4][16];            /* DS:0x94E6 */

extern uint8_t *europe_font_metrics_89e;                    /* DS:0x089E (far) */
extern uint8_t *europe_font_metrics_268a;                   /* DS:0x268A (far) */
extern uint16_t ovl04_font_89e_off;                         /* DS:0x089E */
extern uint16_t ovl04_font_89e_seg;                         /* DS:0x08A0 */
extern uint16_t ovl04_sprite_atlas_off;                     /* DS:0x083E */
extern uint16_t ovl04_sprite_atlas_seg;                     /* DS:0x0840 */
extern uint16_t ovl04_surface_desc[4];                      /* DS:0x2DA8..0x2DAE */
extern uint8_t ovl04_text_scratch_833c[80];                 /* DS:0x833C */

extern int16_t europe_word_014c;                            /* DS:0x014C */
extern int16_t ovl04_mouse_active_flag;                     /* DS:0x07EE */
extern uint8_t europe_byte_0828;                            /* DS:0x0828 */
extern int16_t europe_word_083a;                            /* DS:0x083A */
extern int16_t europe_word_083c;                            /* DS:0x083C */
extern int16_t europe_word_083e;                            /* DS:0x083E */
extern int16_t europe_word_0840;                            /* DS:0x0840 */
extern int16_t europe_word_0892;                            /* DS:0x0892 */
extern int16_t europe_word_0f9a;                            /* DS:0x0F9A */
extern uint8_t europe_byte_0f9e;                            /* DS:0x0F9E */
extern int16_t europe_word_0fa2;                            /* DS:0x0FA2 */
extern int16_t europe_word_0fa4;                            /* DS:0x0FA4 */
extern uint8_t europe_byte_0fa6;                            /* DS:0x0FA6 */
extern uint8_t europe_byte_0fa7;                            /* DS:0x0FA7 */
extern int16_t europe_word_0fc8;                            /* DS:0x0FC8 */
extern int16_t europe_word_1044;                            /* DS:0x1044 */
extern int16_t europe_word_1f5c;                            /* DS:0x1F5C */
extern int16_t europe_word_1f5e;                            /* DS:0x1F5E */
extern int16_t europe_word_1f66;                            /* DS:0x1F66 */
extern int16_t europe_word_1f68;                            /* DS:0x1F68 */
extern int16_t europe_word_2dac;                            /* DS:0x2DAC */
extern int16_t europe_word_2dae;                            /* DS:0x2DAE */
extern int16_t europe_word_2dc0;                            /* DS:0x2DC0 */
extern int16_t europe_word_2dc8;                            /* DS:0x2DC8 */
extern int16_t europe_word_2dcc;                            /* DS:0x2DCC */
extern int16_t europe_word_2dce;                            /* DS:0x2DCE */
extern int16_t europe_word_2dd0;                            /* DS:0x2DD0 */
extern int16_t europe_word_2dd4;                            /* DS:0x2DD4 */
extern int16_t europe_word_2dd6;                            /* DS:0x2DD6 */
extern int16_t europe_word_2de8;                            /* DS:0x2DE8 */
extern int16_t europe_word_2eb2;                            /* DS:0x2EB2 */
extern int16_t europe_word_2eb4;                            /* DS:0x2EB4 */
extern int16_t europe_word_2ec0;                            /* DS:0x2EC0 */
extern int16_t europe_word_2ec8;                            /* DS:0x2EC8 */
extern int16_t europe_word_2eca;                            /* DS:0x2ECA */
extern int16_t europe_word_2ecc;                            /* DS:0x2ECC */
extern int16_t europe_word_2ece;                            /* DS:0x2ECE */
extern int16_t europe_word_2ed0;                            /* DS:0x2ED0 */
extern int16_t europe_word_2ed2;                            /* DS:0x2ED2 */
extern int16_t europe_word_2ed4;                            /* DS:0x2ED4 */
extern int16_t europe_word_2f5e;                            /* DS:0x2F5E */
extern uint8_t europe_byte_5380;                            /* DS:0x5380 */
extern uint8_t europe_byte_5382;                            /* DS:0x5382 */
extern uint8_t europe_byte_5383;                            /* DS:0x5383 */
extern uint8_t europe_byte_5384;                            /* DS:0x5384 */
extern uint8_t europe_byte_5387;                            /* DS:0x5387 */
extern uint8_t europe_byte_538e;                            /* DS:0x538E */
extern uint8_t europe_byte_53a6;                            /* DS:0x53A6 */
extern uint8_t europe_byte_53a7;                            /* DS:0x53A7 */
extern uint8_t europe_byte_53a8;                            /* DS:0x53A8 */
extern int16_t europe_word_53c2;                            /* DS:0x53C2 */
extern int16_t europe_word_53d0;                            /* DS:0x53D0 */
extern int16_t ovl04_word_53d2;                             /* DS:0x53D2 */
extern int16_t europe_word_839e;                            /* DS:0x839E */
extern int16_t europe_word_83a0;                            /* DS:0x83A0 */
extern int16_t europe_word_83a2;                            /* DS:0x83A2 */
extern int16_t europe_word_83a4;                            /* DS:0x83A4 */
extern int16_t ovl04_random_seed_83a6;                      /* DS:0x83A6 */
extern int16_t europe_word_93a0;                            /* DS:0x93A0 */
extern int16_t europe_word_93aa;                            /* DS:0x93AA */
extern int16_t europe_word_93b0;                            /* DS:0x93B0 */
extern int32_t ovl04_dialog_num_0;                          /* DS:0x9CB0..0x9CB2 */
extern int16_t europe_word_9cc8;                            /* DS:0x9CC8 */
extern int16_t europe_nation_index;                         /* DS:0x9E12 */
extern int16_t europe_word_9e1c;                            /* DS:0x9E1C */
extern int16_t europe_word_9e1e;                            /* DS:0x9E1E */
extern int16_t europe_word_9e20;                            /* DS:0x9E20 */
extern int16_t europe_word_9e22;                            /* DS:0x9E22 */
extern int16_t europe_word_9e24;                            /* DS:0x9E24 */
extern int16_t europe_word_9e26;                            /* DS:0x9E26 */
extern int16_t europe_word_9e28;                            /* DS:0x9E28 */
extern int16_t europe_word_9e2a;                            /* DS:0x9E2A */
extern int16_t europe_word_9e2c;                            /* DS:0x9E2C */
extern int16_t europe_word_9e2e;                            /* DS:0x9E2E */
extern uint32_t ovl04_blink_deadline;                       /* DS:0x9E30..0x9E32 */
extern uint32_t ovl04_press_deadline;                       /* DS:0x9E34..0x9E36 */
extern int16_t europe_word_9e38;                            /* DS:0x9E38 */
extern int16_t europe_word_9e3a;                            /* DS:0x9E3A */
extern int16_t europe_word_9e3c;                            /* DS:0x9E3C */
extern int16_t europe_cursor_visible;                       /* DS:0x9E3E */
extern int16_t europe_word_9e40;                            /* DS:0x9E40 */
extern int16_t europe_word_9e42;                            /* DS:0x9E42 */
extern int16_t europe_word_9e44;                            /* DS:0x9E44 */

/* DS string literals / keys used by dialogs and text formatting. */
extern uint8_t ovl04_str_game[];                            /* DS:0x087C "GAME" */
extern uint8_t ovl04_str_priceup[];                         /* DS:0x0FA8 "PRICEUP" */
extern uint8_t ovl04_str_pricedown[];                       /* DS:0x0FB0 "PRICEDOWN" */
extern uint8_t ovl04_str_slash[];                           /* DS:0x0FC1 "/" */
extern uint8_t ovl04_str_0fc3[];                            /* DS:0x0FC3 */
extern uint8_t ovl04_str_0fc5[];                            /* DS:0x0FC5 */
extern uint8_t ovl04_str_0fca[];                            /* DS:0x0FCA (4042) */
extern uint8_t ovl04_str_0fcc[];                            /* DS:0x0FCC (4044) */
extern uint8_t ovl04_str_howmuch4[];                        /* DS:0x0FCE "HOWMUCH4" */
extern uint8_t ovl04_str_0fd7[];                            /* DS:0x0FD7 (4055) */
extern uint8_t ovl04_str_0fd9[];                            /* DS:0x0FD9 (4057) */
extern uint8_t ovl04_str_tutorial18[];                      /* DS:0x0FDB "TUTORIAL18" */
extern uint8_t ovl04_str_howmuch5[];                        /* DS:0x0FE6 "HOWMUCH5" */
extern uint8_t ovl04_str_0fef[];                            /* DS:0x0FEF (4079) */
extern uint8_t ovl04_str_0ff1[];                            /* DS:0x0FF1 (4081) */
extern uint8_t ovl04_str_howmuch3[];                        /* DS:0x0FF3 "HOWMUCH3" */
extern uint8_t ovl04_str_sailaway[];                        /* DS:0x0FFC "SAILAWAY" */
extern uint8_t ovl04_str_europeshipclick[];                 /* DS:0x1005 "EUROPESHIPCLICK" */
extern uint8_t ovl04_str_1015[];                            /* DS:0x1015 */
extern uint8_t ovl04_str_1027[];                            /* DS:0x1027 */
extern uint8_t ovl04_str_1033[];                            /* DS:0x1033 */
extern uint8_t ovl04_str_103a[];                            /* DS:0x103A */
extern uint8_t ovl04_str_1046[];                            /* DS:0x1046 */
extern uint8_t ovl04_str_1048[];                            /* DS:0x1048 */
extern uint8_t ovl04_str_europearm[];                       /* DS:0x104A "EUROPEARM" */
extern uint8_t ovl04_str_1054[];                            /* DS:0x1054 */
extern uint8_t ovl04_str_105f[];                            /* DS:0x105F */
extern uint8_t ovl04_str_106a[];                            /* DS:0x106A */
extern uint8_t ovl04_str_kingrecruit[];                     /* DS:0x1073 "KINGRECRUIT" */
extern uint8_t ovl04_str_107f[];                            /* DS:0x107F */
extern uint8_t ovl04_str_kingno[];                          /* DS:0x1084 "KINGNO" */
extern uint8_t ovl04_str_kingfund[];                        /* DS:0x108B "KINGFUND" */
extern uint8_t ovl04_str_kingtax[];                         /* DS:0x1094 "KINGTAX" */
extern uint8_t ovl04_str_kingnothing[];                     /* DS:0x109C "KINGNOTHING" */
extern uint8_t ovl04_str_kinglower[];                       /* DS:0x10A8 "KINGLOWER" */
extern uint8_t ovl04_str_kingraise[];                       /* DS:0x10B2 "KINGRAISE" */
extern uint8_t ovl04_str_10bc[];                            /* DS:0x10BC */
extern uint8_t ovl04_str_10c9[];                            /* DS:0x10C9 */
extern uint8_t ovl04_str_10d4[];                            /* DS:0x10D4 */
extern uint8_t ovl04_str_10dd[];                            /* DS:0x10DD */
extern uint8_t ovl04_str_10e7[];                            /* DS:0x10E7 */
extern uint8_t ovl04_str_lostcity0[];                       /* DS:0x10F1 "LOSTCITY0" */
extern uint8_t ovl04_str_recruitchoose[];                   /* DS:0x10FB "RECRUITCHOOSE" */
extern uint8_t ovl04_str_recruit[];                         /* DS:0x1109 "RECRUIT" */
extern uint8_t ovl04_str_purchase[];                        /* DS:0x1111 "PURCHASE" */
extern uint8_t ovl04_str_111a[];                            /* DS:0x111A */
extern uint8_t ovl04_str_111f[];                            /* DS:0x111F */
extern uint8_t ovl04_str_tutorial17[];                      /* DS:0x1129 "TUTORIAL17" */
extern uint8_t ovl04_str_1134[];                            /* DS:0x1134 */
extern uint8_t ovl04_str_113f[];                            /* DS:0x113F */
extern uint8_t ovl04_str_countries[];                       /* DS:0x114B "COUNTRIES" */
extern uint8_t ovl04_str_1155[];                            /* DS:0x1155 */
extern uint8_t ovl04_str_ordinal[];                         /* DS:0x115E "ORDINAL" */
extern uint8_t ovl04_str_1166[];                            /* DS:0x1166 */
extern uint8_t ovl04_str_countries2[];                      /* DS:0x116E "COUNTRIES" */
extern uint8_t ovl04_str_kingnavact[];                      /* DS:0x1178 "KINGNAVACT" */
extern uint8_t ovl04_str_kingstampact[];                    /* DS:0x1183 "KINGSTAMPACT" */
extern uint8_t ovl04_str_1190[];                            /* DS:0x1190 */
extern uint8_t ovl04_str_1197[];                            /* DS:0x1197 */

/* ── Typed external helper prototypes (module-local aliases avoiding stub conflicts) ── */

extern void europe_append_format(uint8_t *buffer, uint16_t format_id);
extern int16_t europe_draw_text(uint8_t *text, int16_t x, int16_t y, int16_t color);
extern void europe_draw_centered_text(uint8_t *text, int16_t x, int16_t width, int16_t row, int16_t color);
extern void europe_append_far_text(uint8_t *text);
extern void europe_render_buffer_text(uint8_t *text, int16_t x, int16_t y, int16_t col, int16_t row);
extern void europe_blit_rect(int16_t x, int16_t y, int16_t width, int16_t height, int16_t dest_height, int16_t dest_stride, int16_t dest_offset, int16_t dest_segment, int16_t src_height, int16_t src_stride, int16_t src_offset, int16_t src_segment);
extern void europe_draw_background_layer(int16_t sprite, int16_t mode, int16_t width, int16_t a, int16_t b, int16_t c, int16_t d);
extern void europe_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
extern int16_t europe_measure_string(uint8_t *text);
extern void europe_debit_nation(int16_t nation, int32_t cost);
extern void europe_load_cargo(int16_t unit, int16_t commodity, int16_t quantity);
extern void europe_render_dialog(int16_t redraw, uint8_t *text);
extern int16_t europe_show_king_message(uint8_t *resource, uint8_t *key, int16_t variant);

extern int16_t ovl04_clamp_value(int16_t value, int16_t min_val, int16_t max_val);
extern int16_t ovl04_validate_range(int16_t value, int16_t limit);
extern int16_t ovl04_check_rect_contains(int16_t x, int16_t y, int16_t width, int16_t height);
extern int16_t ovl04_calc_string_pixel_width(int16_t spacing, uint8_t *text, uint16_t font_off, uint16_t font_seg);
extern void ovl04_fill_rect_solid(int16_t x, int16_t y, int16_t width, int16_t color, int16_t height, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl04_draw_rect_outline(int16_t left, int16_t top, int16_t right, int16_t color, int16_t bottom, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl04_draw_hline_clipped(int16_t x0, int16_t x1, int16_t y, int16_t color, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl04_draw_vline_clipped(int16_t x, int16_t y0, int16_t y1, int16_t color, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl04_render_font_string(uint16_t *surface, int16_t x, int16_t y, int16_t spacing, uint8_t *text, uint16_t font_off, uint16_t font_seg);
extern int16_t ovl04_sprite_atlas_width(uint16_t atlas_off, uint16_t atlas_seg, int16_t entry_offset);
extern void ovl04_draw_sprite_clipped(uint16_t *surface, int16_t sprite_id, int16_t x, int16_t y, uint16_t atlas_off, uint16_t atlas_seg);
extern void ovl04_draw_sprite_scaled(uint16_t *surface, int16_t sprite_id, int16_t x, int16_t scale_pct, int16_t y, uint16_t atlas_off, uint16_t atlas_seg);
extern void ovl04_render_sprite_with_shadow(int16_t sprite_id, int16_t mode, uint16_t atlas_off, uint16_t atlas_seg);
extern void ovl04_draw_centered_dialog_text(uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t color1, int16_t color2);
extern int16_t ovl04_status_text_dialog(uint8_t *key, int16_t mode);
extern void ovl04_update_nation_treasury(int16_t nation, int32_t delta);
extern int16_t ovl04_create_unit(int16_t unit_type, int16_t nation, int16_t x, int16_t y);
extern void ovl04_move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y);
extern void ovl04_move_and_continue_unit(int16_t unit_idx, int16_t x, int16_t y);
extern void ovl04_distribute_cargo_to_unit(int16_t unit_idx, int16_t commodity, int16_t amount);
extern void ovl04_sorted_insert_words(int16_t count, int16_t *keys, uint8_t *values);
extern void ovl04_dialog_add_image(struct Ovl23Dialog *dialog, uint16_t atlas_off, uint16_t atlas_seg, int16_t sprite_or_unit, int16_t a, int16_t b, int16_t c);
extern void ovl04_dialog_free(struct Ovl23Dialog *dialog);
extern int16_t ovl04_random_in_range(int16_t low, int16_t high);
extern void ovl04_seed_rng(int16_t seed);
extern void ovl04_append_string_id(int16_t string_id);
extern void ovl04_format_and_print_int(int16_t value);
extern void ovl04_append_unit_type_format(uint8_t *buffer, uint16_t format_id);
extern int16_t ovl04_get_sorted_pos(int16_t unit_idx, int16_t slot);
extern int16_t ovl04_get_nibble(int16_t unit_idx, int16_t slot);
extern int16_t ovl04_sorted_list_reindex(int16_t unit_idx, int16_t slot);
extern int16_t ovl04_find_scored_unit_by_id(int16_t unit_idx, int16_t commodity);
extern int16_t ovl04_calc_colony_slot_score(int16_t unit_idx, int16_t commodity, int16_t *out_capacity);
extern int16_t ovl04_get_unit_prev_idx(int16_t unit_idx);
extern int16_t ovl04_find_unit_list_tail(int16_t unit_idx);
extern int16_t ovl04_get_unit_cargo_sprite(int16_t unit_idx);
extern void ovl04_place_unit_at_own_coords(int16_t unit_idx);
extern void ovl04_relink_unit_to_chain_head(int16_t unit_idx);
extern void ovl04_disband_excess_sea_units(int16_t unit_idx);
extern int16_t ovl04_get_colony_owner_status(int16_t unit_idx);
extern int16_t ovl04_get_unit_type_capability(int16_t unit_idx, enum UnitChainQuery query);
extern uint32_t ovl04_get_colony_treasury(int16_t nation);
extern int16_t ovl04_get_nation_bit_flag(int16_t nation, int16_t bit_index);
extern int16_t ovl04_get_type_value_b_cached(int16_t nation);
extern uint16_t ovl04_colony_flag_byte_get(int16_t nation_a, int16_t nation_b);
extern void ovl04_colony_flag_and_clear(int16_t nation_a, int16_t nation_b, int16_t mask);
extern void ovl04_colony_flag_or_set(int16_t nation_a, int16_t nation_b, int16_t mask);
extern int16_t ovl04_unit_type_check_c(int16_t profession_id);
extern void ovl04_render_cursor_to_buffer(int16_t mode, int16_t x, int16_t y);
extern void ovl04_call_chain_63F4_01E8(int16_t nation, uint8_t *buffer);
extern void ovl04_call_chain_63F4_01FC(int16_t nation);

/* ── Forward declarations for all functions in ovl_04 ───────────────────── */

void select_europe_nation(int16_t nation_index);
int16_t get_europe_adjusted_commodity_price(int16_t commodity);
int16_t get_europe_discounted_commodity_price(int16_t commodity);
void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter);
uint16_t is_commodity_boycotted(int16_t commodity);
int16_t count_europe_units(int16_t *count_output);
int16_t find_nth_europe_ship(int16_t ship_rank);
int16_t find_nth_europe_land_unit(int16_t unit_rank);
int16_t create_europe_unit(int16_t requested_type);
void update_europe_unit_selection(void);
void europe_routine_081c(void);
void copy_europe_display_rect(int16_t x, int16_t y, int16_t width, int16_t height);
void draw_europe_background(void);
void format_europe_unit_details(int16_t commodity);
void europe_routine_0a26(int16_t redraw);
void europe_routine_0b64(int16_t redraw);
void europe_routine_0d48(int16_t index, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height);
void draw_europe_unit_slots(int16_t unit_idx, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *slot_counter, int16_t highlight_color);
void europe_routine_0f5e(int16_t position_index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out);
void europe_routine_0f8c(int16_t redraw);
void europe_routine_127c(int16_t redraw);
void europe_routine_1382(int16_t redraw);
void europe_routine_1456(int16_t redraw);
void europe_routine_146c(int16_t index, int16_t base_x, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height);
void europe_routine_14e2(int16_t unit_idx, int16_t base_x, int16_t *slot_counter, int16_t highlight_color);
void europe_routine_15aa(int16_t redraw);
void europe_routine_1660(int16_t string_id, int16_t *width, int16_t *x, int16_t *height);
int16_t europe_routine_1696(int16_t string_id, int16_t x, int16_t y, int16_t flags);
void europe_routine_1878(int16_t redraw);
void europe_routine_18fc(void);
void refresh_europe_display(void);
void europe_routine_1960(void);
void wait_europe_timer(void);
void europe_routine_19d8(int16_t mode, int16_t delay_lo, int16_t delay_hi);
void append_unit_type_to_dialog(int16_t text_id_index);
void europe_routine_1a0c(int16_t text_id_index, int16_t delay_lo, int16_t delay_hi);
void europe_routine_1a30(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity);
int16_t europe_routine_1aba(void);
void europe_routine_1b9e(int16_t commodity, int16_t quantity);
void europe_routine_1bd2(int16_t unit_idx, int16_t drag_kind);
void europe_routine_1c64(int16_t unit_idx, int16_t drag_kind);
void europe_routine_1cac(int16_t unit_idx, int16_t drag_kind);
void erase_europe_cursor(void);
void ovl04_increment_commodity_price(int16_t commodity);
void ovl04_decrement_commodity_price(int16_t commodity);
int16_t europe_routine_1d44(int16_t amount);
void europe_routine_1d80(int16_t commodity, int16_t amount);
void calculate_europe_trade_value(int16_t commodity, int16_t amount);
int16_t europe_routine_1ebc(int16_t unit, int16_t commodity, int16_t requested);
int16_t europe_routine_1f0c(int16_t unit_idx, int16_t slot, int16_t max_amount);
void prepare_europe_message_area(void);
void advance_europe_text_position(void);
void europe_routine_1f8e(void);
int16_t europe_routine_1fa2(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount);
int16_t europe_routine_23c4(int16_t unit_idx, int16_t commodity, int16_t ask_amount);
int16_t europe_routine_285c(int16_t src_unit, int16_t dst_unit, int16_t src_slot, int16_t ask_amount);
void europe_routine_2a92(int16_t ship_rank);
void show_europe_ship_options(int16_t unit_idx, int16_t is_dock_menu);
int16_t request_boycott_relief(int16_t commodity);
void europe_routine_2edc(void);
void europe_routine_30aa(void);
void europe_routine_31c6(void);
void europe_routine_3228(int16_t region);
void europe_routine_3502(void);
void europe_routine_3694(void);
void show_arming_options(void);
void europe_routine_3c86(void);
void handle_tax_options(uint8_t *dialog_key, int16_t tax_delta);
void show_europe_transaction_dialog(void);
void handle_king_tax(void);
void handle_king_tax_change(void);
void europe_routine_462e(void);
void ovl04_handle_king_audience(void);
uint8_t europe_routine_46d4(int16_t force_specialist);
void show_europe_trade_confirmation(int16_t from_lost_city, int16_t from_crosses);
void confirm_europe_purchase(void);
void europe_routine_4df4(void);
void clear_europe_drag_on_click(void);
void europe_routine_4e8e(void);
void europe_routine_4f6e(int16_t key);
void europe_routine_5580(void);
void europe_routine_55b6(int16_t nation_index, int16_t arrived_unit);
int16_t europe_routine_584a(int16_t nation_index, int16_t *out_cross_delta);
void handle_king_new_war(void);
int16_t handle_king_events(void);
void handle_colonial_unrest(int16_t nation_index);
void europe_routine_6024(void);
int16_t shift_word_with_feedback(int16_t *input_word_ptr, int16_t feedback_mask);

/* ── Module-private helper ──────────────────────────────────────────────── */

static void ovl04_append_gold32(uint8_t *buffer, int32_t value) {
    uint32_t bits = (uint32_t)value;
    append_formatted_words_with_suffix(buffer, (uint16_t)(bits & 0xFFFFU), (uint16_t)(bits >> 16));
}

/* ── Function implementations ───────────────────────────────────────────── */

/* 1. Select the active European nation record (DS:0x84FC) and index (DS:0x9E12). */
void select_europe_nation(int16_t nation_index) {
    europe_nation_index = nation_index;
    europe_nation_record = &ovl04_nations[nation_index];
}

/* 2. Return the buy (ask) price for `commodity` in the selected nation's European market. */
int16_t get_europe_adjusted_commodity_price(int16_t commodity) {
    int16_t price = (int16_t)europe_nation_record->market_price[commodity]
                  + (int16_t)ovl04_commodity_market[commodity].buy_spread;
    if (price < 0) {
        price = 0;
    }
    return price;
}

/* 3. Return the sell (bid) price for `commodity` in the selected nation's European market. */
int16_t get_europe_discounted_commodity_price(int16_t commodity) {
    int16_t price = (int16_t)europe_nation_record->market_price[commodity] - 1;
    if (price < 0) {
        price = 0;
    }
    return price;
}

/* 4. Update European commodity prices and pressure accumulators for the active nation.
 *    `update_mode`: 0 = normal turn/trade update, non-zero = initialization/reclamp mode.
 *    `commodity_filter`: -1 = all commodities, >= 0 = only that commodity. */
void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter) {
    int32_t totals[16];
    int32_t group_total;
    int32_t target_price;
    int16_t commodity_index;
    int16_t source_nation;
    int16_t price_direction;
    int16_t price_midpoint;

    /* Aggregate world trade volume across all 4 European nations. */
    for (commodity_index = 0; commodity_index < 16; ++commodity_index) {
        totals[commodity_index] = (int32_t)europe_word_table_53ea[commodity_index];
        for (source_nation = 0; source_nation < 4; ++source_nation) {
            int32_t vol = ovl04_nations[source_nation].trade_volume_recent[commodity_index];
            if (vol < 0) {
                vol = 0;
            }
            totals[commodity_index] += vol;
        }
        if (update_mode == 0 && europe_nation_index == 0) {
            europe_word_table_53ea[commodity_index] =
                (int16_t)(europe_word_table_53ea[commodity_index] - (int16_t)(totals[commodity_index] >> 7));
        }
    }

    /* Finished goods (Rum=9, Cigars=10, Cloth=11, Coats=12) relative demand balancing. */
    group_total = totals[9] + totals[10] + totals[11] + totals[12];
    if (group_total < 1) {
        group_total = 1;
    }
    for (commodity_index = 9; commodity_index <= 12; ++commodity_index) {
        int32_t cur_price;
        if (commodity_filter >= 0 && commodity_index != commodity_filter) {
            continue;
        }
        if (totals[commodity_index] < 1) {
            totals[commodity_index] = 1;
        }
        target_price = (group_total * 3) / totals[commodity_index];
        cur_price = (int32_t)europe_nation_record->market_price[commodity_index];
        if (cur_price - target_price > 0) {
            price_direction = 1;
        } else if (cur_price - target_price < 0) {
            price_direction = -1;
        } else {
            price_direction = 0;
        }

        price_midpoint = (int16_t)(((int16_t)ovl04_commodity_market[commodity_index].threshold_down
                                  + (int16_t)ovl04_commodity_market[commodity_index].threshold_up) / 2);

        if (update_mode != 0) {
            int32_t min_p = (int32_t)ovl04_commodity_market[commodity_index].min_price;
            int32_t max_p = (int32_t)ovl04_commodity_market[commodity_index].max_price;
            if (target_price < min_p) {
                target_price = min_p;
            }
            if (target_price > max_p) {
                target_price = max_p;
            }
            europe_nation_record->market_price[commodity_index] = (int8_t)target_price;
        } else {
            europe_nation_record->price_pressure[commodity_index] =
                (int16_t)(europe_nation_record->price_pressure[commodity_index]
                          + price_direction * price_midpoint * 100);
        }
    }

    if (update_mode != 0) {
        return;
    }

    /* Raw cash crops (Sugar=1, Tobacco=2, Cotton=3, Furs=4) relative demand balancing. */
    group_total = (totals[4] >> 1) + totals[1] + totals[2] + totals[3];
    if (group_total < 1) {
        group_total = 1;
    }
    for (commodity_index = 1; commodity_index <= 4; ++commodity_index) {
        int32_t scaled_vol;
        int32_t cur_price;
        if (commodity_filter >= 0 && commodity_index != commodity_filter) {
            continue;
        }
        scaled_vol = totals[commodity_index];
        if (commodity_index == 4) {
            scaled_vol >>= 1;
        }
        if (scaled_vol < 1) {
            scaled_vol = 1;
        }
        target_price = (group_total * 3) / scaled_vol;
        if (commodity_index == 4) {
            if ((int16_t)year < 1700) {
                target_price += 1;
            }
            if ((int16_t)year < 1600) {
                target_price += 1;
            }
        }
        cur_price = (int32_t)europe_nation_record->market_price[commodity_index];
        if (cur_price - target_price > 0) {
            price_direction = 1;
        } else if (cur_price - target_price < 0) {
            price_direction = -1;
        } else {
            price_direction = 0;
        }
        price_midpoint = (int16_t)(((int16_t)ovl04_commodity_market[commodity_index].threshold_down
                                  + (int16_t)ovl04_commodity_market[commodity_index].threshold_up) / 2);
        europe_nation_record->price_pressure[commodity_index] =
            (int16_t)(europe_nation_record->price_pressure[commodity_index]
                      + price_midpoint * price_direction);
    }

    /* Apply pressure decay and price step transitions across all 16 commodities. */
    for (commodity_index = 0; commodity_index < 16; ++commodity_index) {
        int8_t effective_max_price;
        int16_t decay;
        int16_t up_threshold;
        int16_t down_threshold;
        int16_t cached_bid;
        int16_t is_human_nation;

        if (commodity_filter >= 0 && commodity_index != commodity_filter) {
            continue;
        }

        is_human_nation = (europe_nation_index < 4 && Player[europe_nation_index].control == 0) ? 1 : 0;
        effective_max_price = ovl04_commodity_market[commodity_index].max_price;

        /* AI nations' tools/muskets max price scales with turn & difficulty. */
        if (commodity_index >= 14 && !is_human_nation) {
            int16_t turn_adj = (int16_t)((int16_t)turn - 600) / 100;
            int8_t diff_adj = (int8_t)(((int8_t)difficulty - 4) * 2 + (int8_t)turn_adj);
            effective_max_price = (int8_t)(effective_max_price + diff_adj);
            if (commodity_filter < 0 && europe_nation_record->market_price[commodity_index] > effective_max_price) {
                europe_nation_record->price_pressure[commodity_index] =
                    (int16_t)(europe_nation_record->price_pressure[commodity_index]
                              + (int16_t)ovl04_commodity_market[commodity_index].threshold_down * 100);
            }
        }

        decay = (int16_t)ovl04_commodity_market[commodity_index].pressure_decay;
        if (europe_nation_index == 3 && (europe_byte_538e & 1) != 0) {
            decay <<= 1;
        }

        /* Check price increase (negative pressure below -100 * threshold_up). */
        up_threshold = (int16_t)(-100 * (int16_t)ovl04_commodity_market[commodity_index].threshold_up);
        europe_nation_record->price_pressure[commodity_index] =
            (int16_t)(europe_nation_record->price_pressure[commodity_index] + decay);

        if (europe_nation_record->price_pressure[commodity_index] <= up_threshold) {
            europe_nation_record->price_pressure[commodity_index] =
                (int16_t)(europe_nation_record->price_pressure[commodity_index] - up_threshold);
            if (europe_nation_record->market_price[commodity_index] < effective_max_price) {
                europe_nation_record->market_price[commodity_index] =
                    (int8_t)(europe_nation_record->market_price[commodity_index] + 1);
                if (is_human_nation) {
                    ovl_23_thunk_0438(0, (uint16_t)europe_word_table_97c0[commodity_index]);
                    ovl_23_thunk_0438(1, (uint16_t)europe_word_table_838c[europe_nation_index]);
                    ovl_23_thunk_09AE(0, (int32_t)get_europe_discounted_commodity_price(commodity_index));
                    ovl04_status_text_dialog(ovl04_str_priceup, 2);
                }
            }
        }

        /* Check price decrease (positive pressure >= 100 * threshold_down). */
        down_threshold = (int16_t)(100 * (int16_t)ovl04_commodity_market[commodity_index].threshold_down);
        if (europe_nation_record->price_pressure[commodity_index] >= down_threshold) {
            europe_nation_record->price_pressure[commodity_index] =
                (int16_t)(europe_nation_record->price_pressure[commodity_index] - down_threshold);
            if (europe_nation_record->market_price[commodity_index] > ovl04_commodity_market[commodity_index].min_price) {
                europe_nation_record->market_price[commodity_index] =
                    (int8_t)(europe_nation_record->market_price[commodity_index] - 1);
                if (is_human_nation) {
                    ovl_23_thunk_0438(0, (uint16_t)europe_word_table_97c0[commodity_index]);
                    ovl_23_thunk_0438(1, (uint16_t)europe_word_table_838c[europe_nation_index]);
                    ovl_23_thunk_09AE(0, (int32_t)get_europe_discounted_commodity_price(commodity_index));
                    ovl04_status_text_dialog(ovl04_str_pricedown, 2);
                }
            }
        }

        /* Undo per-turn decay when called for a single immediate trade update. */
        if (commodity_filter >= 0) {
            europe_nation_record->price_pressure[commodity_index] =
                (int16_t)(europe_nation_record->price_pressure[commodity_index] - decay);
        }

        /* Clamp AI military supply prices (Horses=8, Tools=14, Muskets=15). */
        if (!is_human_nation && (commodity_index == 15 || commodity_index == 14 || commodity_index == 8)) {
            int8_t ai_cap = (int8_t)((((4 - (int16_t)difficulty) * 3) >> 1) + 3);
            if (europe_nation_record->market_price[commodity_index] > ai_cap) {
                europe_nation_record->market_price[commodity_index] = ai_cap;
            }
        }

        /* Update cached bid-price table at DS:0x84BC. */
        cached_bid = (int16_t)europe_nation_record->market_price[commodity_index] - 1;
        if (cached_bid < 0) {
            cached_bid = 0;
        }
        ovl04_cached_sell_prices[europe_nation_index][commodity_index] = (uint8_t)cached_bid;
    }
}

/* 5. Return non-zero bitmask if `commodity` is boycotted by the selected nation. */
uint16_t is_commodity_boycotted(int16_t commodity) {
    uint16_t mask = (uint16_t)(1u << (uint8_t)commodity);
    return (uint16_t)(mask & europe_nation_record->boycott_bitmap);
}

/* 6. Count ships in the Europe dock tile; also writes damaged-ship count to `*count_output`. */
int16_t count_europe_units(int16_t *count_output) {
    int16_t ship_count = 0;
    int16_t unit_index;
    int16_t dock_coord = (int16_t)(europe_nation_index - 20);

    *count_output = 0;
    unit_index = find_unit_at_tile(dock_coord, dock_coord);
    while (unit_index >= 0) {
        uint8_t utype = Unit[unit_index].type;
        if (ovl04_unit_types[utype].cargo_capacity != 0) {
            if ((Unit[unit_index].flags & 0x80) != 0 && utype != 11) {
                ++(*count_output);
            }
            ++ship_count;
        }
        unit_index = ovl04_get_unit_prev_idx(unit_index);
    }
    return ship_count;
}

/* 7. Return the unit index of the `ship_rank`-th ship in the Europe dock, or -1. */
int16_t find_nth_europe_ship(int16_t ship_rank) {
    int16_t result_unit = -1;
    int16_t ship_rank_cursor = -1;
    int16_t dock_coord = (int16_t)(europe_nation_index - 20);
    int16_t unit_index = find_unit_at_tile(dock_coord, dock_coord);

    while (unit_index >= 0) {
        if (ovl04_unit_types[Unit[unit_index].type].cargo_capacity != 0) {
            ++ship_rank_cursor;
            if (ship_rank_cursor == ship_rank) {
                result_unit = unit_index;
            }
        }
        unit_index = ovl04_get_unit_prev_idx(unit_index);
    }
    return result_unit;
}

/* 8. Return the unit index of the `unit_rank`-th non-ship land unit on the Europe dock, or -1. */
int16_t find_nth_europe_land_unit(int16_t unit_rank) {
    int16_t result_unit = -1;
    int16_t rank_cursor = -1;
    int16_t dock_coord = (int16_t)(europe_nation_index - 20);
    int16_t unit_index = find_unit_at_tile(dock_coord, dock_coord);

    while (unit_index >= 0) {
        uint8_t utype = Unit[unit_index].type;
        if (utype < 13 || utype > 18) {
            ++rank_cursor;
            if (rank_cursor == unit_rank) {
                result_unit = unit_index;
            }
        }
        unit_index = ovl04_get_unit_prev_idx(unit_index);
    }
    return result_unit;
}

/* 9. Create a new colonist/specialist unit on the Europe dock for `requested_type` profession. */
int16_t create_europe_unit(int16_t requested_type) {
    int16_t unit_type = 0;
    int16_t unit_index;
    int16_t dock_coord;

    if (requested_type == 20) {
        unit_type = 2; /* Pioneer */
    }
    if (requested_type == 24) {
        unit_type = 3; /* Missionary */
    }
    if (requested_type == 22) {
        unit_type = 5; /* Scout */
    }
    if (requested_type == 21) {
        int16_t level = 1;
        unit_type = 1; /* Soldier */
        if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
            level = (int16_t)(uint8_t)difficulty;
        }
        if (ovl04_random_in_range(0, (int16_t)(level + 4)) == 0) {
            unit_type = 4; /* Dragoon */
        }
    }

    dock_coord = (int16_t)(europe_nation_index - 20);
    unit_index = ovl04_create_unit(unit_type, europe_nation_index, dock_coord, dock_coord);
    if (unit_index >= 0) {
        Unit[unit_index].order = 1;
        Unit[unit_index].profession = (uint8_t)requested_type;
        if (unit_type == 2) {
            Unit[unit_index].cargo_hold_4 = 100; /* 100 tools for Hardy Pioneer */
        }
    }
    return unit_index;
}

/* 10. Recompute the number of dock land units and clamp the active land-unit cursor. */
void update_europe_unit_selection(void) {
    int16_t dock_coord = (int16_t)(europe_nation_index - 20);
    int16_t unit_index = find_unit_at_tile(dock_coord, dock_coord);

    europe_word_9e2a = 0;
    while (unit_index >= 0) {
        uint8_t utype = Unit[unit_index].type;
        if (utype < 13 || utype > 18) {
            ++europe_word_9e2a;
        }
        unit_index = ovl04_get_unit_prev_idx(unit_index);
    }

    if (europe_word_9e2a != 0 && europe_word_9e2c >= europe_word_9e2a) {
        europe_word_9e2c = 0;
    }
}

/* 11. Refresh Europe ship count and land-unit selection counters. */
void europe_routine_081c(void) {
    europe_word_0fa2 = count_europe_units(&europe_word_0fa4);
    europe_word_9e20 = 0;
    europe_word_9e1c = 0;
    update_europe_unit_selection();
}

/* 12. Blit a rectangular slice from the Europe background buffer to the screen buffer. */
void copy_europe_display_rect(int16_t x, int16_t y, int16_t width, int16_t height) {
    europe_blit_rect(
        x, y, width, height,
        (int16_t)screen_height, (int16_t)screen_width, europe_word_2dac, europe_word_2dae,
        europe_word_839e, europe_word_83a0, europe_word_83a2, europe_word_83a4
    );
}

/* 13. Load and render the Europe harbor background art into the offscreen buffer. */
void draw_europe_background(void) {
    if (ovl_27_thunk_187A__far_191F_087A(0x0FBA, europe_word_839e, europe_word_83a0, europe_word_83a2, europe_word_83a4, 0) != 0) {
        europe_draw_background_layer((int16_t)-83, 2, 43, 0, 0, 0, 0);
    }
}

/* 14. Format and draw the commodity tooltip banner ("Name (Sell/Buy)" or "(Boycotted)"). */
void format_europe_unit_details(int16_t commodity) {
    uint8_t text_buffer[80];
    int16_t text_width;
    int16_t box_width;
    int16_t center_x;
    int16_t box_x;

    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_table_97c0[commodity]);
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_5E(text_buffer);

    if (is_commodity_boycotted(commodity) != 0) {
        europe_append_format(text_buffer, (uint16_t)europe_word_2ec0);
    } else {
        europe_append_format(text_buffer, (uint16_t)europe_word_2eb4);
        ovl_dispatch_50(text_buffer);
        append_int_to_buf(text_buffer, get_europe_discounted_commodity_price(commodity));
        ovl_dispatch_52(text_buffer);
        europe_append_format(text_buffer, (uint16_t)europe_word_2eb2);
        ovl_dispatch_50(text_buffer);
        append_int_to_buf(text_buffer, get_europe_adjusted_commodity_price(commodity));
    }

    ovl_dispatch_60(text_buffer);

    center_x = (int16_t)(commodity * 19 + 10);
    text_width = (int16_t)(ovl04_calc_string_pixel_width(0, text_buffer, ovl04_font_89e_off, ovl04_font_89e_seg) - 1);
    box_width = (int16_t)(text_width + 2);
    box_x = ovl04_clamp_value((int16_t)(center_x - (box_width >> 1)), 0, (int16_t)(305 - box_width));

    ovl04_fill_rect_solid(
        box_x, 193, box_width, 0, 7,
        ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
    );
    set_font_colors((uint16_t)-1, 15, 15, 15);
    ovl04_render_font_string(ovl04_surface_desc, (int16_t)(box_x + 1), 194, 0, text_buffer, ovl04_font_89e_off, ovl04_font_89e_seg);
}

/* 15. Render the top Europe status bar (port name, season/year, tax rate, and treasury). */
void europe_routine_0a26(int16_t redraw) {
    uint8_t text_buffer[80];
    uint8_t year_buffer[20];
    uint8_t *source;

    source = find_nth_string_in_buf((uint16_t)europe_word_table_838c[europe_nation_index]);
    crt_copy_far_string(text_buffer, source);
    ovl_dispatch_52(text_buffer);

    source = find_nth_string_in_buf((uint16_t)europe_word_table_8d42[europe_nation_index]);
    crt_far_strcat(text_buffer, source);
    ovl_dispatch_58(text_buffer);

    source = find_nth_string_in_buf((uint16_t)europe_word_table_9800[autumn]);
    crt_far_strcat(text_buffer, source);
    ovl_dispatch_52(text_buffer);

    itoa((int16_t)year, year_buffer, 10);
    crt_strcat(text_buffer, year_buffer);
    ovl_dispatch_58(text_buffer);

    europe_append_format(text_buffer, (uint16_t)europe_word_93b0);
    append_int_to_buf(text_buffer, (int16_t)europe_nation_record->tax_rate);
    ovl_dispatch_5C(text_buffer);
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_50(text_buffer);

    europe_append_format(text_buffer, (uint16_t)europe_word_93a0);
    ovl_dispatch_50(text_buffer);
    ovl04_call_chain_63F4_01E8(europe_nation_index, text_buffer);
    europe_render_dialog(redraw, text_buffer);
}

/* 16. Draw the bottom 16-commodity market strip with prices, boycott overlays, and selection box. */
void europe_routine_0b64(int16_t redraw) {
    uint8_t text_buffer[80];
    uint8_t price_buf[20];
    int16_t slot_x = 1;
    int16_t slot_y = 181;
    int16_t commodity;

    copy_europe_display_rect(0, 179, 320, 21);

    for (commodity = 0; commodity < 16; ++commodity) {
        int16_t sprite_width;
        int16_t draw_x;
        int16_t label_width;
        int16_t label_x;

        sprite_width = ovl04_sprite_atlas_width(ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg, (int16_t)(commodity * 12 + 0x152));
        draw_x = (int16_t)(slot_x - (sprite_width >> 1) + 9);
        ovl04_draw_sprite_clipped(ovl04_surface_desc, (int16_t)(commodity + 23), draw_x, slot_y, ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg);

        text_buffer[0] = 0;
        crt_format_word_into_buffer(get_europe_discounted_commodity_price(commodity), price_buf, 10);
        crt_strcat(text_buffer, price_buf);
        crt_strcat(text_buffer, ovl04_str_slash);
        crt_format_word_into_buffer(get_europe_adjusted_commodity_price(commodity), price_buf, 10);
        crt_strcat(text_buffer, price_buf);

        label_width = (int16_t)(ovl04_calc_string_pixel_width(0, text_buffer, ovl04_font_89e_off, ovl04_font_89e_seg) + 1);
        label_x = (int16_t)(slot_x - (label_width >> 1) + 8);
        europe_draw_text(text_buffer, (int16_t)(label_x + 1), 194, 47);

        if (is_commodity_boycotted(commodity) != 0) {
            ovl04_draw_sprite_clipped(
                ovl04_surface_desc, 56, (int16_t)(slot_x + 5), (int16_t)(slot_y + 3),
                ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
            );
        }

        if ((int16_t)europe_byte_0f9e == commodity) {
            uint8_t border_color = 10;
            if (mouse_previous_buttons != 0 && europe_word_9e3a == 0) {
                border_color = 14;
            }
            if (europe_word_0f9a == 0 && europe_word_9e40 != 0 && europe_byte_0fa7 == 0) {
                border_color = 14;
            }
            ovl04_draw_rect_outline(
                (int16_t)(slot_x - 1), (int16_t)(slot_y - 2),
                (int16_t)(slot_x + 18), (int16_t)border_color, (int16_t)(slot_y + 18),
                ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
            );
        }

        slot_x += 19;
    }

    europe_draw_text(find_nth_string_in_buf((uint16_t)europe_word_2f5e), 306, 179, 15);
    if (redraw != 0) {
        europe_restore_clip(0, 179, 0, 21, 320, 179);
    }
}

/* 17. Compute perspective-scaled slot geometry for ships in harbor / sea-lane panels. */
void europe_routine_0d48(
    int16_t index, int16_t base_x, int16_t threshold, int16_t spacing,
    int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height
) {
    int16_t remaining = index;
    int16_t column = 0;
    int16_t side;
    int16_t advance;

    *row = 0;
    if (remaining < 4) {
        column = remaining;
    } else {
        ++(*row);
        remaining -= 4;
        if (remaining < 8) {
            column = remaining;
        } else {
            ++(*row);
            remaining -= 8;
            if (remaining < threshold) {
                column = remaining;
            } else {
                ++(*row);
            }
        }
    }

    side = (int16_t)(16 >> (uint8_t)(*row));
    advance = side;
    if (*row == 0) {
        advance = (int16_t)(side + spacing);
    }
    if (*row == 2) {
        ++advance;
    }

    *height = side;
    *width = side;
    *x = (int16_t)(column * advance + base_x);

    switch (*row) {
        case 0:
            *y = 146;
            break;
        case 1:
            *x += 2;
            *width -= 2;
            *y = 137;
            break;
        case 2:
            ++(*x);
            --(*width);
            *y = 132;
            break;
        default:
            break;
    }
}

/* 18. Render a single ship/unit into the perspective-scaled slot grid and increment `*slot_counter`. */
void draw_europe_unit_slots(
    int16_t unit_idx, int16_t base_x, int16_t threshold, int16_t spacing,
    int16_t *slot_counter, int16_t highlight_color
) {
    int16_t x;
    int16_t row;
    int16_t y;
    int16_t width;
    int16_t height;

    europe_routine_0d48(*slot_counter, base_x, threshold, spacing, &row, &x, &y, &width, &height);

    if (row < 2) {
        int16_t scale_pct = (int16_t)(100 >> (uint8_t)row);
        int16_t draw_x = (row == 1) ? (int16_t)(x - 4) : x;
        render_unit_tile(draw_x, 0, unit_idx, scale_pct, 16, y);

        if (Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18
            && row == 0 && spacing < 2 && Unit[unit_idx].holds_occupied != 0) {
            int16_t first_cargo = ovl04_get_sorted_pos(unit_idx, 0);
            ovl04_draw_sprite_clipped(
                ovl04_surface_desc, (int16_t)(first_cargo + 23), x, y,
                ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
            );
        }
    } else if (row < 3) {
        int16_t scale_pct = (int16_t)(100 >> (uint8_t)row);
        int16_t sprite_id = (int16_t)ovl04_unit_types[Unit[unit_idx].type].sprite_id;
        ovl04_draw_sprite_scaled(
            ovl04_surface_desc, sprite_id,
            (int16_t)(x + (width >> 1) - 1), scale_pct, (int16_t)(y + height - 1),
            ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
        );
    }

    if (highlight_color >= 0 && row < 3) {
        ovl04_draw_rect_outline(
            (int16_t)(x - 1), (int16_t)(y - 1),
            (int16_t)(x + width), highlight_color, (int16_t)(y + height),
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
    }

    ++(*slot_counter);
}

/* 19. Compute cargo hold box coordinates for hold index `position_index` (0..5) under harbor panel. */
void europe_routine_0f5e(int16_t position_index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out) {
    *x_out = (int16_t)(position_index * 12 + 147);
    *y_out = 165;
    *width_out = 10;
    *height_out = 12;
}

/* 20. Render the center harbor panel (ships in port and the selected ship's 6 cargo holds). */
void europe_routine_0f8c(int16_t redraw) {
    uint8_t text_buffer[80];
    int16_t slot_counter;
    int16_t hold_x;
    int16_t hold_y;
    int16_t hold_w;
    int16_t hold_h;
    int16_t i;
    int16_t ship_unit;

    copy_europe_display_rect(143, 118, 81, 60);

    if (europe_word_0fa2 == 0) {
        europe_draw_centered_text(find_nth_string_in_buf((uint16_t)europe_word_2dd0), 143, 81, 120, 69);
        for (i = 0; i < 6; ++i) {
            europe_routine_0f5e(i, &hold_x, &hold_y, &hold_w, &hold_h);
            ovl04_draw_sprite_clipped(
                ovl04_surface_desc, 123, hold_x, hold_y,
                ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
            );
        }
    } else {
        ship_unit = find_nth_europe_ship(europe_word_9e1c);
        text_buffer[0] = 0;
        europe_append_format(text_buffer, (uint16_t)europe_word_2de8);
        ovl_dispatch_55(text_buffer);
        if (Unit[ship_unit].type != 14) {
            ovl_dispatch_50(text_buffer);
            ovl04_append_unit_type_format(text_buffer, ovl04_unit_types[Unit[ship_unit].type].name_id);
        }
        europe_draw_centered_text(text_buffer, 143, 81, 120, 69);

        if (Unit[ship_unit].type == 14) {
            text_buffer[0] = 0;
            ovl04_append_unit_type_format(text_buffer, ovl04_unit_types[Unit[ship_unit].type].name_id);
            europe_draw_centered_text(text_buffer, 143, 81, (int16_t)((uint8_t)europe_font_metrics_89e[0] + 121), 69);
        }

        slot_counter = 0;
        for (i = 0; i < europe_word_0fa2; ++i) {
            int16_t border_color = -1;
            ship_unit = find_nth_europe_ship(i);
            if (i == europe_word_9e1c || i == europe_word_9e20) {
                if (i == europe_word_9e1c) {
                    border_color = 10;
                }
                if (mouse_previous_buttons != 0 && europe_word_9e3a == 1 && europe_word_9e28 == 0) {
                    border_color = 15;
                }
                if (europe_word_0f9a == 1 && europe_word_9e40 != 0 && i == europe_word_9e20) {
                    border_color = 15;
                }
            }
            draw_europe_unit_slots(ship_unit, 146, 5, 2, &slot_counter, border_color);
        }

        /* Draw the 6 cargo hold slots for the selected ship. */
        ship_unit = find_nth_europe_ship(europe_word_9e1c);
        for (i = 0; i < 6; ++i) {
            europe_routine_0f5e(i, &hold_x, &hold_y, &hold_w, &hold_h);
            if ((int16_t)ovl04_unit_types[Unit[ship_unit].type].cargo_capacity <= i) {
                ovl04_draw_sprite_clipped(
                    ovl04_surface_desc, 123, hold_x, hold_y,
                    ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
                );
            } else {
                int16_t cargo_type = ovl04_get_sorted_pos(ship_unit, i);
                int16_t cargo_qty = ovl04_get_nibble(ship_unit, i);
                if (cargo_type >= 0) {
                    int16_t sprite_base = (cargo_qty >= 100) ? 23 : 39;
                    int16_t sprite_id = (int16_t)(sprite_base + cargo_type);
                    int16_t sprite_w = ovl04_sprite_atlas_width(
                        ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg,
                        (int16_t)(sprite_id * 12 + 0x3E)
                    );
                    int16_t icon_x = (int16_t)(hold_x + ((hold_w - 1) >> 1) - (sprite_w >> 1) + 1);
                    ovl04_draw_sprite_clipped(
                        ovl04_surface_desc, sprite_id, icon_x, hold_y,
                        ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
                    );
                }
            }
        }
    }

    if (redraw != 0) {
        europe_restore_clip(143, 118, 143, 60, 81, 118);
    }
}

/* 21. Render the inbound sea-lane panel ("Inbound to <Country>"). */
void europe_routine_127c(int16_t redraw) {
    uint8_t text_buffer[80];
    int16_t slot_counter = 0;
    int16_t unit_idx;
    int16_t tile_coord;

    copy_europe_display_rect(72, 118, 70, 51);
    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2dce);
    europe_draw_centered_text(text_buffer, 72, 70, 120, 69);

    text_buffer[0] = 0;
    crt_strcat(text_buffer, Player[europe_nation_index].country);
    europe_draw_centered_text(text_buffer, 72, 70, (int16_t)((uint8_t)europe_font_metrics_89e[0] + 121), 69);

    tile_coord = (int16_t)(europe_nation_index - 28);
    unit_idx = find_unit_at_tile(tile_coord, tile_coord);
    while (unit_idx >= 0) {
        draw_europe_unit_slots(unit_idx, 73, 13, 1, &slot_counter, -1);
        unit_idx = ovl04_get_unit_prev_idx(unit_idx);
    }

    tile_coord = (int16_t)(europe_nation_index - 24);
    unit_idx = find_unit_at_tile(tile_coord, tile_coord);
    while (unit_idx >= 0) {
        draw_europe_unit_slots(unit_idx, 73, 13, 1, &slot_counter, -1);
        unit_idx = ovl04_get_unit_prev_idx(unit_idx);
    }

    if (redraw != 0) {
        europe_restore_clip(72, 118, 72, 51, 70, 118);
    }
}


/* 22. Render the outbound sea-lane panel ("Sail to New World"). */
void europe_routine_1382(int16_t redraw) {
    uint8_t text_buffer[80];
    int16_t slot_counter = 0;
    int16_t unit_idx;
    int16_t tile_coord;

    copy_europe_display_rect(1, 118, 70, 51);
    crt_copy_far_string(text_buffer, find_nth_string_in_buf((uint16_t)europe_word_2dcc));
    europe_draw_centered_text(text_buffer, 1, 70, 120, 69);

    tile_coord = (int16_t)(europe_nation_index - 16);
    unit_idx = find_unit_at_tile(tile_coord, tile_coord);
    while (unit_idx >= 0) {
        draw_europe_unit_slots(unit_idx, 2, 13, 1, &slot_counter, -1);
        unit_idx = ovl04_get_unit_prev_idx(unit_idx);
    }

    tile_coord = (int16_t)(europe_nation_index - 12);
    unit_idx = find_unit_at_tile(tile_coord, tile_coord);
    while (unit_idx >= 0) {
        draw_europe_unit_slots(unit_idx, 2, 13, 1, &slot_counter, -1);
        unit_idx = ovl04_get_unit_prev_idx(unit_idx);
    }

    if (redraw != 0) {
        europe_restore_clip(1, 118, 1, 51, 70, 118);
    }
}

/* 23. Redraw both sea-lane panels (inbound and outbound). */
void europe_routine_1456(int16_t redraw) {
    europe_routine_127c(redraw);
    europe_routine_1382(redraw);
}

/* 24. Compute dock unit slot geometry for colonist index `index` on the right-hand docks. */
void europe_routine_146c(
    int16_t index, int16_t base_x,
    int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height
) {
    int16_t remaining = index;
    int16_t column = 0;

    *row = 0;
    if (remaining < 3) {
        column = remaining;
    } else {
        ++(*row);
        remaining -= 3;
        if (remaining < 5) {
            column = remaining;
        } else {
            ++(*row);
        }
    }

    *height = 16;
    *width = 16;
    *x = (int16_t)(column * 17 + base_x);

    if (*row == 0) {
        *y = 138;
    } else if (*row == 1) {
        *y = 161;
    }
}

/* 25. Render one unit onto the Europe docks panel and advance `*slot_counter`. */
void europe_routine_14e2(int16_t unit_idx, int16_t base_x, int16_t *slot_counter, int16_t highlight_color) {
    int16_t x;
    int16_t row;
    int16_t y;
    int16_t width;
    int16_t height;

    europe_routine_146c(*slot_counter, base_x, &row, &x, &y, &width, &height);

    if (row < 2) {
        render_unit_tile(x, 0, unit_idx, 100, 16, y);
        if (Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18
            && row == 0 && Unit[unit_idx].holds_occupied != 0) {
            int16_t first_cargo = ovl04_get_sorted_pos(unit_idx, 0);
            ovl04_draw_sprite_clipped(
                ovl04_surface_desc, (int16_t)(first_cargo + 23), x, y,
                ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
            );
        }
    }

    if (highlight_color >= 0 && row < 2) {
        ovl04_draw_rect_outline(
            (int16_t)(x - 1), (int16_t)(y - 1),
            (int16_t)(x + width), highlight_color, (int16_t)(y + height),
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
    }

    ++(*slot_counter);
}

/* 26. Render the right-hand docks panel (land units waiting in Europe). */
void europe_routine_15aa(int16_t redraw) {
    int16_t slot_counter = 0;
    int16_t unit_idx;
    int16_t tile_coord;

    copy_europe_display_rect(224, 120, 96, 59);

    tile_coord = (int16_t)(europe_nation_index - 20);
    unit_idx = find_unit_at_tile(tile_coord, tile_coord);
    while (unit_idx >= 0) {
        if (Unit[unit_idx].type < 13 || Unit[unit_idx].type > 18) {
            int16_t border_color = -1;
            if (europe_word_9e2c == slot_counter) {
                border_color = 10;
                if (mouse_previous_buttons != 0 && europe_word_9e3a == 4) {
                    border_color = 15;
                }
                if (europe_word_0f9a == 2 && europe_word_9e40 != 0) {
                    border_color = 15;
                }
            }
            europe_routine_14e2(unit_idx, 233, &slot_counter, border_color);
        }
        unit_idx = ovl04_get_unit_prev_idx(unit_idx);
    }

    if (redraw != 0) {
        europe_restore_clip(224, 120, 224, 59, 96, 120);
    }
}

/* 27. Measure a Europe action button's text width and fixed button box dimensions. */
void europe_routine_1660(int16_t string_id, int16_t *width, int16_t *box_width, int16_t *height) {
    int16_t line_height;

    *width = europe_measure_string(find_nth_string_in_buf((uint16_t)string_id));
    line_height = (int16_t)((uint8_t)europe_font_metrics_89e[0] - 1);
    *box_width = 37;
    *height = (int16_t)(line_height + 4);
}

/* 28. Render one beveled Europe action button (Recruit / Purchase / Train) and return its height. */
int16_t europe_routine_1696(int16_t string_id, int16_t x, int16_t y, int16_t flags) {
    uint8_t first_char_buf[80];
    uint8_t rest_buf[80];
    uint8_t text_color;
    int16_t fill_color;
    uint8_t top_left_color;
    uint8_t bottom_right_color;
    uint8_t hotkey_color;
    int16_t text_w;
    int16_t box_w;
    int16_t box_h;
    int16_t text_x;
    int16_t text_y;
    int16_t next_x;

    if ((flags & 1) != 0) {
        text_color = 0;
        fill_color = 15;
        top_left_color = 48;
        bottom_right_color = 57;
        hotkey_color = 7;
    } else {
        text_color = 15;
        fill_color = -1;
        top_left_color = 57;
        bottom_right_color = 48;
        hotkey_color = 14;
    }

    europe_routine_1660(string_id, &text_w, &box_w, &box_h);
    text_x = (int16_t)(((box_w - text_w) >> 1) + x);
    text_y = (int16_t)(y + 2);

    if ((flags & 2) == 0) {
        ovl04_draw_hline_clipped(
            x, (int16_t)(x + box_w - 1), (int16_t)(y + box_h - 1), (int16_t)bottom_right_color,
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
        ovl04_draw_vline_clipped(
            (int16_t)(x + box_w - 1), y, (int16_t)(y + box_h - 1), (int16_t)bottom_right_color,
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
        ovl04_draw_hline_clipped(
            x, (int16_t)(x + box_w - 1), y, (int16_t)top_left_color,
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
        ovl04_draw_vline_clipped(
            x, y, (int16_t)(y + box_h - 1), (int16_t)top_left_color,
            ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
        );
        if (fill_color >= 0) {
            ovl04_fill_rect_solid(
                (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(box_w - 2), fill_color, (int16_t)(box_h - 2),
                ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
            );
        }
    }

    crt_copy_far_string(first_char_buf, find_nth_string_in_buf((uint16_t)string_id));
    if (crt_util_0DA12(first_char_buf) != 0) {
        crt_strcpy(rest_buf, &first_char_buf[1]);
    } else {
        rest_buf[0] = 0;
    }
    first_char_buf[1] = 0;

    next_x = europe_draw_text(first_char_buf, text_x, text_y, (int16_t)hotkey_color);
    (void)europe_draw_text(rest_buf, next_x, text_y, (int16_t)text_color);
    return box_h;
}

/* 29. Render the 3-button Europe command column (Recruit, Purchase, Train). */
void europe_routine_1878(int16_t redraw) {
    int16_t x = 281;
    int16_t y = 89;
    int16_t index;

    copy_europe_display_rect(281, 89, 37, 32);

    for (index = 0; index < 3; ++index) {
        int16_t pressed = 0;
        if (europe_word_9e2e == index && mouse_previous_buttons != 0 && europe_word_9e3a == 5) {
            pressed = 1;
        }
        y = (int16_t)(y + europe_routine_1696(europe_menu_string_ids[index], x, y, pressed) + 2);
    }

    if (redraw != 0) {
        europe_restore_clip(281, 89, 281, 32, 37, 89);
    }
}

/* 30. Composite all Europe screen panels onto the offscreen surface and blit to screen. */
void europe_routine_18fc(void) {
    copy_europe_display_rect(0, 8, 320, 192);
    europe_routine_081c();
    europe_routine_0b64(0);
    europe_routine_0a26(0);
    europe_routine_0f8c(0);
    europe_routine_1456(0);
    europe_routine_15aa(0);
    europe_routine_1878(0);
    europe_restore_clip(0, 0, 0, 200, 320, 0);
}

/* 31. Redraw the Europe background and all foreground panels. */
void refresh_europe_display(void) {
    draw_europe_background();
    europe_routine_18fc();
}

/* 32. Toggle the selection highlight blink phase and redraw the currently focused panel. */
void europe_routine_1960(void) {
    europe_word_9e40 = (europe_word_9e40 == 0) ? 1 : 0;

    switch (europe_word_0f9a) {
        case 0:
            if (europe_byte_0fa7 == 0) {
                europe_routine_0b64(1);
            }
            break;
        case 1:
            europe_routine_0f8c(1);
            break;
        case 2:
            europe_routine_15aa(1);
            break;
        default:
            break;
    }
}

/* 33. Force highlight visible, refresh dynamic Europe panels, and schedule next blink tick. */
void wait_europe_timer(void) {
    europe_word_9e40 = 1;
    europe_routine_0f8c(1);
    europe_routine_0b64(1);
    europe_routine_0a26(1);
    europe_routine_15aa(1);
    ovl04_blink_deadline = (uint32_t)get_timer_count_indirect() + 20U;
}

/* 34. Display the currently built bottom status line for a timed duration. */
void europe_routine_19d8(int16_t mode, int16_t delay_lo, int16_t delay_hi) {
    init_timer_deadline_body(mode, delay_lo, delay_hi);
    render_text_dialog(1, 0, 0);
}

/* 35. Append a canned Europe status phrase from `europe_unit_type_text_ids` to the status bar. */
void append_unit_type_to_dialog(int16_t text_id_index) {
    ovl04_append_string_id(europe_unit_type_text_ids[text_id_index]);
}

/* 36. Show a single canned Europe status message with a timed duration. */
void europe_routine_1a0c(int16_t text_id_index, int16_t delay_lo, int16_t delay_hi) {
    display_and_wait(1);
    append_unit_type_to_dialog(text_id_index);
    europe_routine_19d8(3, delay_lo, delay_hi);
}

/* 37. Display a commodity buy/sell price preview in the bottom status bar. */
void europe_routine_1a30(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity) {
    display_and_wait(1);
    append_unit_type_to_dialog((is_buy != 0) ? 13 : 14);
    ovl04_append_string_id(europe_word_table_97c0[commodity]);
    append_unit_type_to_dialog(12);
    ovl04_format_and_print_int((int16_t)(quantity * unit_price));
    ovl04_append_string_id(europe_word_93a0);
    europe_append_far_text(ovl04_str_0fc3);
    ovl04_call_chain_63F4_01FC(europe_nation_index);
    truncate_overlay_string_tail();
    europe_append_far_text(ovl04_str_0fc5);
    europe_routine_19d8(1, 0, 0);
}

/* 38. Hit-test the current mouse coordinates against the Europe screen regions. */
int16_t europe_routine_1aba(void) {
    if (ovl04_check_rect_contains(305, 179, 15, 21) != 0) {
        return 11;
    }
    if (ovl04_check_rect_contains(281, 89, 37, 32) != 0) {
        return 5;
    }
    if (ovl04_check_rect_contains(0, 179, 305, 21) != 0) {
        return 0;
    }
    if (ovl04_check_rect_contains(143, 118, 81, 60) != 0) {
        return 1;
    }
    if (ovl04_check_rect_contains(72, 118, 70, 51) != 0) {
        return 2;
    }
    if (ovl04_check_rect_contains(1, 118, 70, 51) != 0) {
        return 3;
    }
    if (ovl04_check_rect_contains(224, 120, 96, 59) != 0) {
        return 4;
    }
    return 15;
}

/* 39. Begin dragging a commodity icon with a shadowed mouse cursor. */
void europe_routine_1b9e(int16_t commodity, int16_t quantity) {
    int16_t sprite_base = (quantity >= 100) ? 23 : 39;

    ovl04_render_sprite_with_shadow(
        (int16_t)(sprite_base + commodity), 0,
        ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
    );
    europe_cursor_visible = 1;
    europe_word_9e3a = 10;
}

/* 40. Show the status-bar hint describing an active unit drag operation. */
void europe_routine_1bd2(int16_t unit_idx, int16_t drag_kind) {
    display_and_wait(1);
    ovl04_append_string_id(ovl04_get_type_value_b_cached(europe_nation_index));
    ovl04_append_string_id((int16_t)ovl04_unit_types[Unit[unit_idx].type].name_id);
    ovl04_append_string_id(ovl04_drag_hint_text_ids[drag_kind]);

    if (drag_kind == 10) {
        europe_append_far_text(Player[europe_nation_index].country);
    } else if (drag_kind == 26) {
        ovl04_append_string_id(europe_word_table_838c[europe_nation_index]);
    }

    europe_routine_19d8(1, 0, 0);
}

/* 41. Begin dragging a ship sprite (drag state 8) and show its status hint. */
void europe_routine_1c64(int16_t unit_idx, int16_t drag_kind) {
    ovl04_render_sprite_with_shadow(
        (int16_t)ovl04_unit_types[Unit[unit_idx].type].sprite_id, 1,
        ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
    );
    europe_cursor_visible = 1;
    europe_word_9e3a = 8;
    europe_routine_1bd2(unit_idx, drag_kind);
}

/* 42. Begin dragging a colonist/land-unit sprite (drag state 9) and show its status hint. */
void europe_routine_1cac(int16_t unit_idx, int16_t drag_kind) {
    ovl04_render_sprite_with_shadow(
        (int16_t)ovl04_unit_types[Unit[unit_idx].type].sprite_id, 1,
        ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg
    );
    europe_cursor_visible = 1;
    europe_word_9e3a = 9;
    europe_routine_1bd2(unit_idx, drag_kind);
}

/* 43. Restore the background under the custom dragged-item cursor if visible. */
void erase_europe_cursor(void) {
    if (europe_cursor_visible != 0) {
        ovl04_render_cursor_to_buffer(1, europe_word_083a, europe_word_083c);
        europe_cursor_visible = 0;
    }
}

/* 44. Increment the active nation's base market price for `commodity` (raw gap +0x1D12). */
void ovl04_increment_commodity_price(int16_t commodity) {
    ++europe_nation_record->market_price[commodity];
}

/* 45. Decrement the active nation's base market price for `commodity`, floored at 0 (raw gap +0x1D28). */
void ovl04_decrement_commodity_price(int16_t commodity) {
    int16_t price = (int16_t)europe_nation_record->market_price[commodity] - 1;
    if (price < 0) {
        price = 0;
    }
    europe_nation_record->market_price[commodity] = (int8_t)price;
}

/* 46. Scale a traded commodity volume by the difficulty-based market sensitivity adjustment. */
int16_t europe_routine_1d44(int16_t amount) {
    int16_t adjustment;

    if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
        adjustment = (int16_t)((uint8_t)difficulty - 2);
    } else {
        adjustment = -2;
    }

    adjustment = (int16_t)(adjustment << 4);
    return (int16_t)((adjustment * amount) / 100);
}

/* 47. Record a European market purchase of `amount` units of `commodity` across all markets. */
void europe_routine_1d80(int16_t commodity, int16_t amount) {
    int16_t nation;
    int16_t buy_price;

    for (nation = 0; nation < 4; ++nation) {
        int16_t delta = (int16_t)(
            europe_routine_1d44(amount)
            + (int16_t)(amount << ovl04_commodity_market[commodity].volume_shift)
        );
        ovl04_nations[nation].price_pressure[commodity] =
            (int16_t)(ovl04_nations[nation].price_pressure[commodity] - delta);
    }

    europe_nation_record->trade_volume_total[commodity] -= (int32_t)amount;
    europe_nation_record->trade_volume_recent[commodity] -= (int32_t)amount;
    buy_price = get_europe_adjusted_commodity_price(commodity);
    europe_nation_record->trade_value[commodity] -= (int32_t)((int16_t)(buy_price * amount));
}

/* 48. Record a European market sale of `amount` units of `commodity` and accumulate net proceeds. */
void calculate_europe_trade_value(int16_t commodity, int16_t amount) {
    int16_t base_pressure;
    int16_t nation;
    int16_t gross_value;
    int32_t net_value;

    base_pressure = (int16_t)(
        europe_routine_1d44(amount)
        + (int16_t)(amount << ovl04_commodity_market[commodity].volume_shift)
    );

    for (nation = 0; nation < 4; ++nation) {
        int16_t pressure = base_pressure;
        if (nation == 3) {
            pressure = (int16_t)((base_pressure * 2) / 3);
        }
        ovl04_nations[nation].price_pressure[commodity] =
            (int16_t)(ovl04_nations[nation].price_pressure[commodity] + pressure);
    }

    europe_nation_record->trade_volume_total[commodity] += (int32_t)amount;
    europe_nation_record->trade_volume_recent[commodity] += (int32_t)amount;

    gross_value = (int16_t)(get_europe_discounted_commodity_price(commodity) * amount);
    net_value = ((int32_t)gross_value * (int32_t)(100 - (int16_t)europe_nation_record->tax_rate)) / 100;
    europe_nation_record->trade_value[commodity] += net_value;
}

/* 49. Debit the active nation and load up to 100 units of `commodity` onto `unit`. */
int16_t europe_routine_1ebc(int16_t unit, int16_t commodity, int16_t requested) {
    int16_t quantity = (requested > 100) ? 100 : requested;
    int16_t cost = (int16_t)(get_europe_adjusted_commodity_price(commodity) * quantity);

    europe_debit_nation(europe_nation_index, (int32_t)cost);
    europe_routine_1d80(commodity, quantity);
    europe_load_cargo(unit, commodity, quantity);
    return cost;
}

/* 50. Unload up to `max_amount` of cargo from `unit_idx` hold `slot` and return gross sale value. */
int16_t europe_routine_1f0c(int16_t unit_idx, int16_t slot, int16_t max_amount) {
    int16_t gross_value = 0;
    int16_t commodity = ovl04_sorted_list_reindex(unit_idx, slot);

    if (commodity >= 0) {
        if (nibble_table_base > max_amount) {
            ovl04_distribute_cargo_to_unit(unit_idx, commodity, (int16_t)(nibble_table_base - max_amount));
            nibble_table_base = max_amount;
        }
        gross_value = (int16_t)(get_europe_discounted_commodity_price(commodity) * nibble_table_base);
        calculate_europe_trade_value(commodity, nibble_table_base);
    }

    return gross_value;
}

/* 51. Clear the upper Europe message banner region and reset its text cursor Y to 12. */
void prepare_europe_message_area(void) {
    copy_europe_display_rect(0, 8, 320, 80);
    europe_word_0fc8 = 12;
}

/* 52. Advance the upper Europe message banner text cursor Y by one line. */
void advance_europe_text_position(void) {
    europe_word_0fc8 = (int16_t)(europe_word_0fc8 + (int16_t)(uint8_t)europe_font_metrics_268a[0] + 2);
}

/* 53. Blit the upper Europe message banner region to the screen. */
void europe_routine_1f8e(void) {
    europe_restore_clip(0, 8, 0, 80, 320, 8);
}

/* 54. Interactive purchase of `commodity` into `unit_idx` (with optional quantity prompt & receipt). */
int16_t europe_routine_1fa2(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount) {
    uint8_t text_buffer[80];
    int16_t quantity;
    int16_t total_cost;

    if (europe_word_0892 != 0 && europe_word_0fa2 == 0) {
        int16_t delay = (ovl04_mouse_active_flag == 0) ? 120 : 0;
        display_and_wait(1);
        append_unit_type_to_dialog(5);
        ovl04_append_string_id(europe_word_table_97c0[commodity]);
        truncate_overlay_string_tail();
        europe_append_far_text(ovl04_str_0fca);
        europe_routine_19d8(3, delay, 0);
        europe_word_9e3a = 15;
        return 1;
    }

    if (execute_trade == 0) {
        return 0;
    }

    if (ovl04_calc_colony_slot_score(unit_idx, commodity, &quantity) == 0) {
        display_and_wait(1);
        append_unit_type_to_dialog(4);
        ovl04_append_string_id(europe_word_table_97c0[commodity]);
        truncate_overlay_string_tail();
        europe_append_far_text(ovl04_str_0fcc);
        europe_routine_19d8(3, 120, 0);
        return 1;
    }

    if (quantity > 100) {
        quantity = 100;
    }

    if (ask_amount != 0) {
        int16_t clamped;
        ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]);
        ovl_23_thunk_0438(1, (int16_t)ovl04_unit_types[Unit[unit_idx].type].name_id);
        ovl_23_thunk_09AE(0, (int32_t)quantity);
        ovl_23_thunk_09AE(1, (int32_t)get_europe_adjusted_commodity_price(commodity));

        if (ovl_23_thunk_1436(ovl04_str_game, quantity, ovl04_str_howmuch4) != 0) {
            return 1;
        }
        clamped = ovl04_clamp_value(europe_word_9cc8, 0, quantity);
        if (clamped > quantity) {
            clamped = quantity;
        }
        quantity = clamped;
        if (quantity <= 0) {
            return 1;
        }
    }

    total_cost = (int16_t)(get_europe_adjusted_commodity_price(commodity) * quantity);
    if ((int32_t)ovl04_get_colony_treasury(europe_nation_index) < (int32_t)total_cost) {
        int16_t delay = (ovl04_mouse_active_flag == 0) ? 120 : 0;
        display_and_wait(1);
        ovl04_append_string_id(europe_word_table_97c0[commodity]);
        europe_append_far_text(ovl04_str_0fd7);
        truncate_overlay_string_tail();
        ovl04_format_and_print_int(total_cost);
        truncate_overlay_string_tail();
        europe_append_far_text(ovl04_str_0fd9);
        append_unit_type_to_dialog(8);
        europe_routine_19d8(3, delay, 0);
        europe_word_9e3a = 15;

        if (ask_amount == 0) {
            ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]);
            ovl_23_thunk_09AE(0, (int32_t)get_europe_adjusted_commodity_price(commodity));
            ovl_23_thunk_09AE(1, europe_nation_record->gold);
            ovl_23_thunk_03FE(ovl04_str_tutorial18);
        }
        return 1;
    }

    total_cost = europe_routine_1ebc(unit_idx, commodity, quantity);

    display_and_wait(1);
    ovl04_format_and_print_int((quantity > 100) ? 100 : quantity);
    ovl04_append_string_id(europe_word_table_97c0[commodity]);
    append_unit_type_to_dialog(0);
    ovl04_format_and_print_int(total_cost);
    europe_routine_19d8(1, 120, 0);

    prepare_europe_message_area();
    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2eca);
    ovl_dispatch_50(text_buffer);
    append_int_to_buf(text_buffer, (quantity > 100) ? 100 : quantity);
    ovl_dispatch_50(text_buffer);
    ovl04_append_unit_type_format(text_buffer, (uint16_t)europe_word_table_97c0[commodity]);
    ovl_dispatch_50(text_buffer);
    europe_append_format(text_buffer, (uint16_t)europe_word_2ecc);
    ovl_dispatch_50(text_buffer);
    append_int_to_buf(text_buffer, get_europe_adjusted_commodity_price(commodity));
    europe_append_format(text_buffer, (uint16_t)europe_word_2ece);
    ovl04_draw_centered_dialog_text(text_buffer, 0, 320, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2ed0);
    ovl_dispatch_55(text_buffer);
    ovl04_append_gold32(text_buffer, (int32_t)total_cost);
    ovl04_draw_centered_dialog_text(text_buffer, 0, 320, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    europe_routine_1f8e();

    if (europe_word_0892 != 0) {
        wait_europe_timer();
    }
    update_europe_market_prices(0, commodity);
    return 0;
}

/* 55. Interactive sale of `commodity` from `unit_idx` (with tax breakdown receipt). */
int16_t europe_routine_23c4(int16_t unit_idx, int16_t commodity, int16_t ask_amount) {
    uint8_t text_buffer[80];
    int16_t max_qty = 100;
    int16_t hold_slot;
    int16_t gross_value;
    int16_t tax_amount;
    int16_t net_amount;

    hold_slot = ovl04_find_scored_unit_by_id(unit_idx, commodity);
    if (hold_slot < 0) {
        if (europe_word_0892 != 0) {
            display_and_wait(1);
            append_unit_type_to_dialog(9);
            ovl04_append_string_id(europe_word_table_97c0[commodity]);
            append_unit_type_to_dialog(10);
            europe_routine_19d8(3, 120, 0);
        }
        return 1;
    }

    if (ask_amount != 0) {
        int16_t clamped;
        ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]);
        ovl_23_thunk_0438(1, (int16_t)ovl04_unit_types[Unit[unit_idx].type].name_id);
        ovl_23_thunk_0438(2, europe_word_table_838c[europe_nation_index]);
        ovl_23_thunk_09AE(0, (int32_t)nibble_table_base);
        ovl_23_thunk_09AE(1, (int32_t)get_europe_discounted_commodity_price(commodity));

        if (ovl_23_thunk_1436(ovl04_str_game, max_qty, ovl04_str_howmuch5) != 0) {
            return 1;
        }
        clamped = ovl04_clamp_value(europe_word_9cc8, 0, max_qty);
        if (clamped > max_qty) {
            clamped = max_qty;
        }
        max_qty = clamped;
        if (max_qty <= 0) {
            return 1;
        }
    }

    gross_value = europe_routine_1f0c(unit_idx, hold_slot, max_qty);
    tax_amount = (int16_t)(((int32_t)gross_value * (int32_t)europe_nation_record->tax_rate) / 100);
    net_amount = (int16_t)(gross_value - tax_amount);

    ovl04_update_nation_treasury(europe_nation_index, (int32_t)net_amount);
    europe_nation_record->royal_tax_collected += (int32_t)tax_amount;
    europe_nation_record->net_trade_proceeds += (int32_t)net_amount;

    display_and_wait(1);
    ovl04_format_and_print_int(nibble_table_base);
    ovl04_append_string_id(europe_word_table_97c0[commodity]);
    append_unit_type_to_dialog(1);
    ovl04_format_and_print_int(gross_value);
    truncate_overlay_string_tail();
    europe_append_far_text(ovl04_str_0fef);
    ovl04_format_and_print_int((int16_t)europe_nation_record->tax_rate);
    truncate_overlay_string_tail();
    append_unit_type_to_dialog(17);
    ovl04_format_and_print_int(tax_amount);
    truncate_overlay_string_tail();
    append_unit_type_to_dialog(18);
    ovl04_format_and_print_int(net_amount);
    europe_routine_19d8(1, 120, 0);

    prepare_europe_message_area();
    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2ec8);
    ovl_dispatch_50(text_buffer);
    append_int_to_buf(text_buffer, nibble_table_base);
    ovl_dispatch_50(text_buffer);
    ovl04_append_unit_type_format(text_buffer, (uint16_t)europe_word_table_97c0[commodity]);
    ovl_dispatch_50(text_buffer);
    europe_append_format(text_buffer, (uint16_t)europe_word_2ecc);
    ovl_dispatch_50(text_buffer);
    append_int_to_buf(text_buffer, get_europe_discounted_commodity_price(commodity));
    europe_append_format(text_buffer, (uint16_t)europe_word_2ece);
    ovl04_draw_centered_dialog_text(text_buffer, 0, 320, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2ed0);
    ovl_dispatch_55(text_buffer);
    europe_render_buffer_text(text_buffer, 150, europe_word_0fc8, 48, 54);

    text_buffer[0] = 0;
    ovl04_append_gold32(text_buffer, (int32_t)gross_value);
    europe_render_buffer_text(text_buffer, 200, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    text_buffer[0] = 0;
    append_int_to_buf(text_buffer, (int16_t)europe_nation_record->tax_rate);
    europe_append_format(text_buffer, (uint16_t)europe_word_2ed2);
    ovl_dispatch_55(text_buffer);
    europe_render_buffer_text(text_buffer, 150, europe_word_0fc8, 48, 54);

    text_buffer[0] = 0;
    ovl04_append_gold32(text_buffer, (int32_t)(-tax_amount));
    europe_render_buffer_text(text_buffer, 200, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    ovl04_draw_hline_clipped(
        100, 200, europe_word_0fc8, 0,
        ovl04_surface_desc[0], ovl04_surface_desc[1], ovl04_surface_desc[2], ovl04_surface_desc[3]
    );
    europe_word_0fc8 = (int16_t)(europe_word_0fc8 + 3);

    text_buffer[0] = 0;
    europe_append_format(text_buffer, (uint16_t)europe_word_2ed4);
    ovl_dispatch_55(text_buffer);
    europe_render_buffer_text(text_buffer, 150, europe_word_0fc8, 48, 54);

    text_buffer[0] = 0;
    ovl04_append_gold32(text_buffer, (int32_t)net_amount);
    europe_render_buffer_text(text_buffer, 200, europe_word_0fc8, 48, 54);

    advance_europe_text_position();
    europe_routine_1f8e();

    if (europe_word_0892 != 0) {
        wait_europe_timer();
    }
    update_europe_market_prices(0, commodity);
    return 0;
}

/* 56. Transfer cargo between two ships in Europe harbor (from `src_unit` hold `src_slot` to `dst_unit`). */
int16_t europe_routine_285c(int16_t src_unit, int16_t dst_unit, int16_t src_slot, int16_t ask_amount) {
    int16_t quantity;
    int16_t commodity;
    int16_t src_qty;

    commodity = ovl04_get_sorted_pos(src_unit, src_slot);
    if (ovl04_calc_colony_slot_score(dst_unit, commodity, &quantity) == 0) {
        commodity = ovl04_get_sorted_pos(dst_unit, src_slot);
        display_and_wait(1);
        append_unit_type_to_dialog(4);
        ovl04_append_string_id(europe_word_table_97c0[commodity]);
        truncate_overlay_string_tail();
        europe_append_far_text(ovl04_str_0ff1);
        europe_routine_19d8(3, 120, 0);
        return 1;
    }

    if (quantity > 100) {
        quantity = 100;
    }
    src_qty = ovl04_get_nibble(src_unit, src_slot);
    if (src_qty <= quantity) {
        quantity = ovl04_get_nibble(src_unit, src_slot);
    }

    if (ask_amount != 0) {
        int16_t clamped;
        commodity = ovl04_get_sorted_pos(src_unit, src_slot);
        ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]);
        ovl_23_thunk_0438(1, (int16_t)ovl04_unit_types[Unit[src_unit].type].name_id);
        ovl_23_thunk_0438(2, (int16_t)ovl04_unit_types[Unit[dst_unit].type].name_id);
        ovl_23_thunk_09AE(0, (int32_t)quantity);

        if (ovl_23_thunk_1436(ovl04_str_game, quantity, ovl04_str_howmuch3) != 0) {
            return 1;
        }
        clamped = ovl04_clamp_value(europe_word_9cc8, 0, quantity);
        if (clamped > quantity) {
            clamped = quantity;
        }
        quantity = clamped;
        if (quantity <= 0) {
            return 1;
        }
    }

    commodity = ovl04_sorted_list_reindex(src_unit, src_slot);
    if (commodity < 0) {
        europe_routine_1a0c(11, 120, 0);
        return 1;
    }

    if (quantity < nibble_table_base) {
        ovl04_distribute_cargo_to_unit(src_unit, commodity, (int16_t)(nibble_table_base - quantity));
        nibble_table_base = quantity;
    }
    ovl04_distribute_cargo_to_unit(dst_unit, commodity, nibble_table_base);

    display_and_wait(1);
    ovl04_format_and_print_int(nibble_table_base);
    ovl04_append_string_id(europe_word_table_97c0[commodity]);
    append_unit_type_to_dialog(2);
    ovl04_append_string_id((int16_t)ovl04_unit_types[Unit[dst_unit].type].name_id);
    europe_routine_19d8(1, 120, 0);
    wait_europe_timer();
    return 0;
}

/* 57. Confirm sending ship `ship_rank` to sail to the New World (shows loaded passengers & cargo). */
void europe_routine_2a92(int16_t ship_rank) {
    int16_t ship_unit;
    uint8_t saved_order;
    struct Ovl23Dialog *dialog;
    int16_t unit_idx;
    int16_t hold_idx;
    int16_t tile_coord;

    ship_unit = find_nth_europe_ship(ship_rank);
    saved_order = Unit[ship_unit].order;
    Unit[ship_unit].order = 0;
    ovl04_disband_excess_sea_units(ship_unit);

    europe_word_1f5e = 0;
    dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_sailaway);
    if (dialog != NULL) {
        promote_unit_in_stack(ship_unit, 0);

        unit_idx = ovl04_find_unit_list_tail(ship_unit);
        while (unit_idx >= 0) {
            int16_t sprite_id = ovl04_get_unit_cargo_sprite(unit_idx);
            ovl04_dialog_add_image(
                dialog, ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg, sprite_id, 0, 0, 0
            );
            unit_idx = ovl04_get_unit_prev_idx(unit_idx);
        }

        for (hold_idx = 0; hold_idx < (int16_t)Unit[ship_unit].holds_occupied; ++hold_idx) {
            int16_t cargo_type = ovl04_get_sorted_pos(ship_unit, hold_idx);
            ovl04_dialog_add_image(
                dialog, ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg,
                (int16_t)(cargo_type + 23), 0, 0, 0
            );
        }

        tile_coord = (int16_t)(europe_nation_index - 20);
        ovl04_move_and_continue_unit(ship_unit, tile_coord, tile_coord);

        if (ovl_23_thunk_116A(dialog) == 1) {
            ovl_08_thunk_1EC2__far_191F_0EC2(ship_unit);
            if (europe_word_0f9a == 1) {
                if (europe_word_0fa2 <= 1) {
                    europe_word_0f9a = 0;
                }
            } else if (europe_word_0f9a == 2) {
                update_europe_unit_selection();
                if (europe_word_9e2a == 0) {
                    europe_word_0f9a = 0;
                }
            }

            if ((int16_t)(europe_word_0fa2 - europe_word_0fa4) <= 1) {
                europe_word_9e38 = 0;
            }
            saved_order = 0;
        }
    }

    europe_word_1f5e = -1;
    Unit[ship_unit].order = saved_order;
    if (dialog != NULL) {
        ovl04_dialog_free(dialog);
    }
    europe_routine_18fc();
}

/* 58. Show the popup options dialog for a ship clicked in Europe harbor. */
void show_europe_ship_options(int16_t unit_idx, int16_t is_dock_menu) {
    uint8_t text_buffer[80];
    struct Ovl23Dialog *dialog;
    int16_t choice;
    int16_t option_idx;

    ovl_23_thunk_0438(0, (int16_t)ovl04_unit_types[Unit[unit_idx].type].name_id);
    text_buffer[0] = 0;
    ovl_23_thunk_0416(1, text_buffer);

    dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_europeshipclick);
    if (dialog != NULL) {
        dialog->flags |= 0x03;
        if (ovl_24_thunk_1928__far_191F_0928(ovl04_str_game, ovl04_str_1015) == 0) {
            ovl04_dialog_add_image(
                dialog, ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg, unit_idx, 0, 0, 0
            );

            for (option_idx = 1; option_idx <= 4; ++option_idx) {
                int16_t include_option = 0;
                uint8_t *line_text = ovl_24_thunk_191C();
                ovl_23_thunk_1910(line_text, text_buffer);

                switch (option_idx) {
                    case 1:
                    case 4:
                        include_option = 1;
                        break;
                    case 2:
                        if (is_dock_menu == 0 && (Unit[unit_idx].flags & 0x80) == 0) {
                            include_option = 1;
                        }
                        break;
                    case 3:
                        if (Unit[unit_idx].holds_occupied != 0 && is_dock_menu == 0) {
                            include_option = 1;
                        }
                        break;
                    default:
                        break;
                }

                if (include_option != 0) {
                    ovl_23_thunk_1176(dialog, text_buffer, option_idx);
                }
            }

            choice = ovl_23_thunk_116A(dialog);
            ovl04_dialog_free(dialog);
            dialog = NULL;

            if (choice >= 1 && choice < 4) {
                switch (choice) {
                    case 1:
                        ovl04_place_unit_at_own_coords(unit_idx);
                        europe_word_9e20 = 0;
                        europe_word_9e1c = 0;
                        break;
                    case 2:
                        europe_routine_2a92(europe_word_9e1c);
                        break;
                    case 3: {
                        int16_t hold = (int16_t)((uint8_t)Unit[unit_idx].holds_occupied - 1);
                        int16_t had_boycotted = 0;
                        while (hold >= 0) {
                            int16_t commodity;
                            had_boycotted = 0;
                            commodity = ovl04_get_sorted_pos(unit_idx, hold);
                            if (is_commodity_boycotted(commodity) != 0) {
                                had_boycotted = 1;
                            } else if (europe_routine_23c4(unit_idx, commodity, 0) != 0) {
                                break;
                            }
                            --hold;
                        }
                        if (had_boycotted != 0) {
                            ovl04_status_text_dialog(ovl04_str_1027, 2);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }
    }

    wait_europe_timer();
    if (dialog != NULL) {
        ovl04_dialog_free(dialog);
    }
}

/* 59. Prompt the player to pay royal back taxes to lift a boycott on `commodity`. */
int16_t request_boycott_relief(int16_t commodity) {
    int16_t fine;

    if (europe_nation_index >= 4 || Player[europe_nation_index].control != 0) {
        europe_nation_record->boycott_bitmap = 0;
        return 1;
    }

    ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]);
    ovl_23_thunk_0438(1, europe_word_table_838c[europe_nation_index]);

    fine = (int16_t)(get_europe_adjusted_commodity_price(commodity) * 500);
    ovl_23_thunk_09AE(0, (int32_t)fine);

    if (ovl04_status_text_dialog(ovl04_str_1033, 2) == 2) {
        if (europe_nation_record->gold < (int32_t)fine) {
            ovl_23_thunk_09AE(0, europe_nation_record->gold);
            ovl04_status_text_dialog(ovl04_str_103a, 2);
            return 0;
        }
        europe_nation_record->gold -= (int32_t)fine;
        europe_nation_record->royal_tax_collected += (int32_t)fine;
        europe_nation_record->boycott_bitmap &= (uint16_t)~(1U << (uint8_t)commodity);
    }

    return 0;
}


/* 60. Handle mouse hover, click, and drag-drop interactions on ships in Europe harbor. */
void europe_routine_2edc(void) {
    int16_t hit_ship = -1;
    int16_t idx;
    int16_t row;
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;

    for (idx = 0; idx < europe_word_0fa2 && hit_ship < 0; ++idx) {
        europe_routine_0d48(idx, 146, 5, 2, &row, &x, &y, &w, &h);
        if (ovl04_check_rect_contains(x, y, w, h) != 0) {
            hit_ship = idx;
        }
    }

    if (hit_ship < 0) {
        return;
    }

    if (europe_word_9e3a == 10) {
        if (mouse_click_event == 0) {
            return;
        }
        if (europe_word_9e22 == 0) {
            int16_t src_ship = find_nth_europe_ship(europe_word_9e1c);
            int16_t dst_ship = find_nth_europe_ship(hit_ship);
            (void)europe_routine_285c(src_ship, dst_ship, europe_word_9e1e, read_keyboard_shift_state());
        } else {
            int16_t dst_ship = find_nth_europe_ship(hit_ship);
            if (is_commodity_boycotted(europe_word_9e24) != 0
                && request_boycott_relief(europe_word_9e24) == 0) {
                return;
            }
            (void)europe_routine_1fa2(dst_ship, europe_word_9e24, 1, read_keyboard_shift_state());
        }
        return;
    }

    if (mouse_click_event != 0) {
        if (mouse_button_selector == 0) {
            show_europe_ship_options(find_nth_europe_ship(hit_ship), 0);
            return;
        }
        if (europe_word_0fa2 != 0) {
            int16_t unit_idx = find_nth_europe_ship(hit_ship);
            ovl_22_thunk_1942__far_191F_0942((int16_t)Unit[unit_idx].type);
            refresh_europe_display();
            return;
        }
    }

    if (europe_word_9e3a == 8 || mouse_any_event == 0) {
        return;
    }

    if (mouse_new_press != 0) {
        europe_word_1044 = europe_word_9e1c;
    }

    europe_word_0f9a = 1;
    if (europe_word_9e1c != hit_ship || europe_word_9e20 != hit_ship) {
        europe_word_9e20 = hit_ship;
        europe_word_9e1c = hit_ship;
        wait_europe_timer();
    }

    {
        int16_t unit_idx = find_nth_europe_ship(hit_ship);
        if ((Unit[unit_idx].flags & 0x80) == 0 || Unit[unit_idx].type == 11) {
            europe_routine_1c64(find_nth_europe_ship(europe_word_9e1c), 26);
        }
    }
}

/* 61. Handle mouse click, drag start, and drop on the 6 cargo hold slots of the active ship. */
void europe_routine_30aa(void) {
    int16_t hold_idx;
    int16_t ship_unit;
    int16_t commodity;

    if (europe_word_0fa2 == 0) {
        return;
    }

    hold_idx = (int16_t)(ovl04_clamp_value((int16_t)(mouse_x - 147), 0, 71) / 12);
    ship_unit = find_nth_europe_ship(europe_word_9e1c);
    commodity = ovl04_get_sorted_pos(ship_unit, hold_idx);

    if (europe_word_9e3a == 10) {
        if (mouse_click_event == 0 || europe_word_9e22 != 1) {
            return;
        }
        if (is_commodity_boycotted(europe_word_9e24) != 0
            && request_boycott_relief(europe_word_9e24) == 0) {
            return;
        }
        (void)europe_routine_1fa2(ship_unit, europe_word_9e24, 1, read_bios_shift_keys());
        return;
    }

    if (mouse_button_selector != 0) {
        if (mouse_click_event != 0 && commodity >= 0) {
            ovl_22_thunk_1934__far_191F_0934(commodity);
            refresh_europe_display();
        }
        return;
    }

    if (mouse_new_press == 0 || commodity < 0) {
        return;
    }

    europe_word_9e22 = 0;
    europe_word_9e24 = (int16_t)(uint8_t)commodity;
    europe_word_9e1e = (int16_t)(uint8_t)hold_idx;
    europe_word_9e26 = (int16_t)(uint8_t)ovl04_get_nibble(ship_unit, hold_idx);

    europe_routine_1a30(
        commodity,
        get_europe_discounted_commodity_price(commodity),
        0,
        europe_word_9e26
    );
    europe_routine_1b9e(commodity, europe_word_9e26);
}

/* 62. Dispatch mouse interaction within the center harbor panel (ship area vs cargo hold strip). */
void europe_routine_31c6(void) {
    uint8_t in_holds = (ovl04_check_rect_contains(147, 165, 72, 12) != 0) ? 1 : 0;

    if (mouse_new_press != 0 || europe_word_9e3a == 10) {
        europe_word_9e28 = (int16_t)in_holds;
    }

    if (europe_word_9e28 == 0) {
        europe_routine_2edc();
    } else if (europe_word_9e28 == 1 && (int16_t)in_holds == europe_word_9e28) {
        europe_routine_30aa();
    }
}

/* 63. Handle mouse clicks and drag-drops on the inbound/outbound sea-lane panels. */
void europe_routine_3228(int16_t region) {
    int16_t lane_offsets[2];
    int16_t base_x;
    int16_t hint_kind;
    int16_t ship_count = 0;
    int16_t lane;
    int16_t unit_idx;
    int16_t hit_unit;
    int16_t slot_idx;

    if (europe_word_9e3a == 8) {
        if (mouse_click_event != 0) {
            europe_routine_2a92(europe_word_9e1c);
        }
        return;
    }

    if (europe_word_9e3a == 9 && mouse_click_event != 0) {
        int16_t dragged = europe_word_9e42;
        Unit[dragged].order = 0;

        if (region != europe_word_9e44) {
            int16_t free_holds = (int16_t)(
                (uint8_t)ovl04_unit_types[Unit[dragged].type].cargo_capacity
                - (uint8_t)Unit[dragged].holds_occupied
            );
            int16_t cur = dragged;
            int16_t dest_tile;

            while (cur >= 0) {
                int16_t prev = Unit[cur].prev_unit_idx;
                if (cur == dragged) {
                    ovl04_move_unit_to_tile(cur, -2, -2);
                } else {
                    if (Unit[cur].type >= 13 && Unit[cur].type <= 18) {
                        break;
                    }
                    if ((uint8_t)ovl04_unit_types[Unit[cur].type].cargo_weight <= (uint8_t)free_holds) {
                        ovl04_move_unit_to_tile(cur, -2, -2);
                        free_holds = (int16_t)(free_holds - (int16_t)ovl04_unit_types[Unit[cur].type].cargo_weight);
                    }
                }
                cur = prev;
            }

            dest_tile = (region == 2)
                ? (int16_t)(europe_nation_index - 24)
                : (int16_t)(europe_nation_index - 12);
            ovl04_move_and_continue_unit(europe_word_9e42, dest_tile, dest_tile);
        }

        europe_routine_18fc();
        return;
    }

    if (europe_word_9e3a == 2) {
        lane_offsets[0] = -28;
        lane_offsets[1] = -24;
        base_x = 73;
        hint_kind = 10;
    } else if (europe_word_9e3a == 3) {
        lane_offsets[0] = -16;
        lane_offsets[1] = -12;
        base_x = 2;
        hint_kind = 9;
    } else {
        return;
    }

    for (lane = 0; lane < 2; ++lane) {
        int16_t coord = (int16_t)(lane_offsets[lane] + europe_nation_index);
        unit_idx = find_unit_at_tile(coord, coord);
        while (unit_idx >= 0) {
            ++ship_count;
            unit_idx = ovl04_get_unit_prev_idx(unit_idx);
        }
    }

    if (ship_count > 25) {
        ship_count = 25;
    }
    if (ship_count == 0) {
        europe_word_9e3a = 15;
        return;
    }

    hit_unit = -1;
    slot_idx = 0;
    for (lane = 0; lane < 2; ++lane) {
        int16_t coord = (int16_t)(lane_offsets[lane] + europe_nation_index);
        unit_idx = find_unit_at_tile(coord, coord);
        while (unit_idx >= 0 && hit_unit < 0) {
            int16_t row;
            int16_t x;
            int16_t y;
            int16_t w;
            int16_t h;
            europe_routine_0d48(slot_idx, base_x, 13, 1, &row, &x, &y, &w, &h);
            if (ovl04_check_rect_contains(x, y, w, h) != 0) {
                hit_unit = unit_idx;
            }
            ++slot_idx;
            unit_idx = ovl04_get_unit_prev_idx(unit_idx);
        }
    }

    if (mouse_button_selector != 0) {
        if (mouse_click_event != 0 && hit_unit >= 0) {
            ovl_22_thunk_1942__far_191F_0942((int16_t)Unit[hit_unit].type);
            refresh_europe_display();
        }
        return;
    }

    if (hit_unit < 0
        || Unit[hit_unit].type < 13 || Unit[hit_unit].type > 18
        || ((Unit[hit_unit].flags & 0x80) != 0 && Unit[hit_unit].type != 11)) {
        europe_word_9e3a = 15;
        return;
    }

    if (mouse_any_event != 0) {
        europe_word_9e44 = europe_word_9e3a;
        europe_word_9e42 = hit_unit;
        europe_routine_1cac(hit_unit, hint_kind);
    }
}

/* 64. Handle mouse hover, click, boycott check, and drag start on the bottom commodity strip. */
void europe_routine_3502(void) {
    int16_t commodity;

    if (europe_word_9e3a == 10) {
        if (mouse_click_event == 0 || europe_word_9e22 != 0) {
            return;
        }
        if (is_commodity_boycotted(europe_word_9e24) != 0
            && request_boycott_relief(europe_word_9e24) == 0) {
            return;
        }
        (void)europe_routine_23c4(
            find_nth_europe_ship(europe_word_9e1c),
            europe_word_9e24,
            read_keyboard_shift_state()
        );
        return;
    }

    commodity = (int16_t)(ovl04_clamp_value(mouse_x, 0, 305) / 19);
    if (commodity >= 16) {
        return;
    }

    if (mouse_any_event == 0) {
        europe_byte_0fa7 = 1;
        if (europe_byte_0fa6 == (uint8_t)commodity) {
            return;
        }
        europe_byte_0fa6 = (uint8_t)commodity;
        europe_routine_0b64(0);
        format_europe_unit_details(commodity);
        europe_restore_clip(0, 179, 0, 21, 305, 179);
        return;
    }

    if (europe_word_0f9a != 0 || europe_byte_0f9e != (uint8_t)commodity) {
        europe_word_0f9a = 0;
        europe_byte_0f9e = (uint8_t)commodity;
        wait_europe_timer();
    }

    if (mouse_button_selector != 0) {
        if (mouse_click_event != 0) {
            ovl_22_thunk_1934__far_191F_0934(commodity);
            refresh_europe_display();
        }
        return;
    }

    if (mouse_click_event != 0 && is_commodity_boycotted(commodity) != 0) {
        (void)request_boycott_relief(commodity);
        return;
    }

    if (is_commodity_boycotted(commodity) != 0) {
        return;
    }

    if (europe_routine_1fa2(find_nth_europe_ship(europe_word_9e1c), commodity, 0, 0) != 0) {
        return;
    }

    europe_word_9e22 = 1;
    europe_word_9e24 = (int16_t)(uint8_t)commodity;
    europe_word_9e26 = 100;
    europe_routine_1a30(commodity, get_europe_adjusted_commodity_price(commodity), 1, 100);
    europe_routine_1b9e(commodity, europe_word_9e26);
}

/* 65. Show the currently selected Europe dock unit's nation, type, and profession in the status bar. */
void europe_routine_3694(void) {
    int16_t unit_idx = find_nth_europe_land_unit(europe_word_9e2c);
    int16_t delay;

    display_and_wait(1);
    ovl04_append_string_id(nation_display_words[europe_nation_index]);
    ovl04_append_string_id((int16_t)ovl04_unit_types[Unit[unit_idx].type].name_id);

    if (ovl04_get_colony_owner_status(unit_idx) >= 0 && Unit[unit_idx].profession != 28) {
        europe_append_far_text(ovl04_str_1046);
        ovl04_append_string_id((int16_t)ovl04_professions[Unit[unit_idx].profession].title_id);
        europe_append_far_text(ovl04_str_1048);
    }

    delay = (ovl04_mouse_active_flag == 0) ? 120 : 0;
    europe_routine_19d8(1, delay, 0);
}

/* 66. Show the Europe dock unit action / arming / equipping / missionary dialog. */
void show_arming_options(void) {
    uint8_t text_buffer[80];
    struct Ovl23Dialog *dialog = NULL;
    int16_t unit_idx;
    int16_t buy_muskets;
    int16_t buy_tools;
    int16_t buy_horses;
    int16_t sell_muskets;
    int16_t sell_tools;
    int16_t sell_horses;
    int16_t option_idx;
    int16_t choice;

    unit_idx = find_nth_europe_land_unit(europe_word_9e2c);
    if (unit_idx < 0) {
        return;
    }

    buy_muskets = (int16_t)(get_europe_adjusted_commodity_price(15) * 50);
    buy_tools = (int16_t)(get_europe_adjusted_commodity_price(14) * 100);
    buy_horses = (int16_t)(get_europe_adjusted_commodity_price(8) * 50);
    sell_muskets = (int16_t)(get_europe_discounted_commodity_price(15) * 50);
    sell_tools = (int16_t)(get_europe_discounted_commodity_price(14) * 100);
    sell_horses = (int16_t)(get_europe_discounted_commodity_price(8) * 50);

    dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_europearm);
    if (dialog == NULL) {
        return;
    }

    ovl_23_thunk_09AE(
        0,
        (int32_t)((Unit[unit_idx].type == 1 || Unit[unit_idx].type == 4) ? sell_muskets : buy_muskets)
    );
    ovl_23_thunk_09AE(
        1,
        (int32_t)((Unit[unit_idx].type == 2) ? sell_tools : buy_tools)
    );
    ovl_23_thunk_09AE(
        2,
        (int32_t)((Unit[unit_idx].type == 5 || Unit[unit_idx].type == 4) ? sell_horses : buy_horses)
    );

    dialog->flags |= 0x03;
    if (ovl_24_thunk_1928__far_191F_0928(ovl04_str_game, ovl04_str_1054) != 0) {
        ovl04_dialog_free(dialog);
        return;
    }

    ovl04_dialog_add_image(
        dialog, ovl04_sprite_atlas_off, ovl04_sprite_atlas_seg, unit_idx, 0, 0, 0
    );

    for (option_idx = 1; option_idx <= 12; ++option_idx) {
        int16_t include_option = 0;
        int16_t option_cost = 0;
        uint8_t *line_text = ovl_24_thunk_191C();
        uint8_t u_type = Unit[unit_idx].type;
        uint8_t u_prof = Unit[unit_idx].profession;

        ovl_23_thunk_1910(line_text, text_buffer);

        switch (option_idx) {
            case 1:
                include_option = (Unit[unit_idx].order == 1) ? 1 : 0;
                break;
            case 2:
                include_option = (Unit[unit_idx].order != 1) ? 1 : 0;
                break;
            case 3:
                include_option = (europe_word_9e2c > 0) ? 1 : 0;
                break;
            case 4:
                include_option = (u_type == 0 || u_type == 5) ? 1 : 0;
                if (u_prof == 27) {
                    include_option = 0;
                }
                option_cost = buy_muskets;
                if (is_commodity_boycotted(15) != 0) {
                    include_option = 0;
                }
                break;
            case 5:
                include_option = (u_type == 1 || u_type == 4) ? 1 : 0;
                if (is_commodity_boycotted(15) != 0) {
                    include_option = 0;
                }
                break;
            case 6:
                include_option = (u_type == 0) ? 1 : 0;
                if (u_prof == 27 || is_commodity_boycotted(14) != 0) {
                    include_option = 0;
                }
                option_cost = buy_tools;
                break;
            case 7:
                include_option = (u_type == 2) ? 1 : 0;
                if (is_commodity_boycotted(14) != 0) {
                    include_option = 0;
                }
                break;
            case 8:
                include_option = (u_type == 0 || u_type == 1) ? 1 : 0;
                option_cost = buy_horses;
                if (u_prof == 27 || is_commodity_boycotted(8) != 0) {
                    include_option = 0;
                }
                break;
            case 9:
                include_option = (u_type == 5 || u_type == 4) ? 1 : 0;
                if (is_commodity_boycotted(8) != 0) {
                    include_option = 0;
                }
                break;
            case 10:
                include_option = (u_type == 0 && u_prof != 27) ? 1 : 0;
                break;
            case 11:
                include_option = (u_type == 3 && u_prof != 24) ? 1 : 0;
                break;
            case 12:
                include_option = 1;
                break;
            default:
                break;
        }

        if (include_option != 0) {
            ovl_23_thunk_1176(dialog, text_buffer, option_idx);
            if (option_cost != 0 && europe_nation_record->gold < (int32_t)option_cost) {
                ovl_23_thunk_11B6(dialog, option_idx, 1);
            }
        }
    }

    choice = ovl_23_thunk_116A(dialog);
    ovl04_dialog_free(dialog);

    switch (choice) {
        case 1:
            Unit[unit_idx].order = 0;
            break;
        case 2:
            Unit[unit_idx].order = 1;
            break;
        case 3:
            ovl04_place_unit_at_own_coords(unit_idx);
            europe_word_9e2c = 0;
            break;
        case 4:
            decode_sound_flags(88);
            Unit[unit_idx].type = (Unit[unit_idx].type == 5) ? 4 : 1;
            europe_nation_record->gold -= (int32_t)buy_muskets;
            europe_routine_1d80(15, 50);
            break;
        case 5:
            Unit[unit_idx].type = (Unit[unit_idx].type == 4) ? 5 : 0;
            europe_nation_record->gold += (int32_t)sell_muskets;
            calculate_europe_trade_value(15, 50);
            break;
        case 6:
            Unit[unit_idx].type = 2;
            Unit[unit_idx].cargo_hold_5 = 100;
            europe_nation_record->gold -= (int32_t)buy_tools;
            europe_routine_1d80(14, 100);
            break;
        case 7:
            Unit[unit_idx].type = 0;
            europe_nation_record->gold += (int32_t)sell_tools;
            calculate_europe_trade_value(14, 100);
            break;
        case 8:
            Unit[unit_idx].type = (Unit[unit_idx].type == 1) ? 4 : 5;
            decode_sound_flags(92);
            europe_routine_1d80(8, 50);
            europe_nation_record->gold -= (int32_t)buy_horses;
            break;
        case 9:
            Unit[unit_idx].type = (Unit[unit_idx].type == 4) ? 1 : 0;
            europe_nation_record->gold += (int32_t)sell_horses;
            calculate_europe_trade_value(8, 50);
            break;
        case 10:
            Unit[unit_idx].type = 3;
            decode_sound_flags((uint16_t)(-32732));
            break;
        case 11:
            Unit[unit_idx].type = 0;
            break;
        default:
            break;
    }
}

/* 67. Handle mouse clicks and cargo drops on the right-hand Europe docks panel. */
void europe_routine_3c86(void) {
    int16_t hit_slot;
    int16_t idx;

    if (europe_word_9e3a == 10) {
        if (mouse_click_event == 0 || europe_word_9e22 != 0) {
            return;
        }
        if (is_commodity_boycotted(europe_word_9e24) != 0
            && request_boycott_relief(europe_word_9e24) == 0) {
            return;
        }
        (void)europe_routine_23c4(
            find_nth_europe_ship(europe_word_9e1c),
            europe_word_9e24,
            read_keyboard_shift_state()
        );
        return;
    }

    hit_slot = -1;
    for (idx = 0; idx < europe_word_9e2a && hit_slot < 0; ++idx) {
        int16_t row;
        int16_t x;
        int16_t y;
        int16_t w;
        int16_t h;
        europe_routine_146c(idx, 233, &row, &x, &y, &w, &h);
        if (ovl04_check_rect_contains(x, y, w, h) != 0) {
            hit_slot = idx;
        }
    }

    if (hit_slot < 0 || mouse_any_event == 0) {
        return;
    }

    europe_word_0f9a = 2;
    europe_word_9e2c = hit_slot;
    if (mouse_new_press != 0) {
        europe_routine_3694();
    }

    if (mouse_click_event != 0 && ovl04_check_rect_contains(224, 120, 96, 59) != 0) {
        if (mouse_button_selector == 0) {
            show_arming_options();
        } else if (europe_word_9e2a != 0) {
            int16_t unit_idx = find_nth_europe_land_unit(europe_word_9e2c);
            ovl_22_thunk_1942__far_191F_0942((int16_t)Unit[unit_idx].type);
            refresh_europe_display();
        }
    }

    wait_europe_timer();
}

/* 68. Apply a royal tax rate change and offer the player a Boston Tea Party boycott option. */
void handle_tax_options(uint8_t *dialog_key, int16_t tax_delta) {
    uint8_t text_buffer[80];
    int16_t best_colony[16];
    int16_t best_stock[16];
    int16_t weights[16];
    uint16_t boycott_mask;
    int32_t total_weight = 0;
    int32_t roll;
    int16_t tea_commodity = -1;
    int16_t abs_delta;
    int16_t i;
    int16_t col;

    if (tax_delta < 0) {
        int8_t abs_byte = (int8_t)(-tax_delta);
        if (abs_byte > europe_nation_record->tax_rate) {
            tax_delta = (int16_t)(-europe_nation_record->tax_rate);
        }
    }

    europe_nation_record->tax_rate = (int8_t)(europe_nation_record->tax_rate + (int8_t)tax_delta);
    if (europe_nation_record->tax_rate > 75) {
        int16_t overflow = (int16_t)((int16_t)europe_nation_record->tax_rate - 75);
        europe_nation_record->tax_rate = (int8_t)(europe_nation_record->tax_rate - (int8_t)overflow);
        tax_delta = (int16_t)(tax_delta - overflow);
    }

    if (tax_delta == 0 || europe_nation_index >= 4 || Player[europe_nation_index].control != 0) {
        return;
    }

    for (i = 0; i < 16; ++i) {
        int32_t vol = europe_nation_record->trade_volume_total[i];
        if (vol < 0) {
            vol = -vol;
        }
        best_colony[i] = -1;
        best_stock[i] = 0;
        weights[i] = (int16_t)(vol / 100);
    }

    weights[15] >>= 2;
    weights[8] >>= 2;
    weights[14] >>= 1;
    weights[0] >>= 1;

    boycott_mask = europe_nation_record->boycott_bitmap;
    for (col = 0; col < (int16_t)colony_count; ++col) {
        if (Colony[col].nation != (uint8_t)europe_nation_index) {
            continue;
        }
        if ((Colony[col].production_bonus_flags & 0x40) == 0) {
            continue;
        }
        for (i = 0; i < 16; ++i) {
            if ((boycott_mask & (uint16_t)(1U << (uint8_t)i)) != 0) {
                continue;
            }
            if (Colony[col].stock[i] > best_stock[i]) {
                best_stock[i] = Colony[col].stock[i];
                best_colony[i] = col;
            }
        }
    }

    for (i = 0; i < 16; ++i) {
        if ((boycott_mask & (uint16_t)(1U << (uint8_t)i)) == 0 && best_stock[i] != 0) {
            total_weight += (int32_t)weights[i];
        }
    }

    roll = (int32_t)ovl04_random_in_range(1, (int16_t)total_weight);
    (void)roll;

    for (i = 0; i < 16; ++i) {
        if (best_stock[i] == 0) {
            continue;
        }
        total_weight -= (int32_t)weights[i];
        if (total_weight <= 0) {
            tea_commodity = i;
            break;
        }
    }

    abs_delta = (tax_delta > 0) ? tax_delta : (int16_t)(-tax_delta);
    ovl_23_thunk_09AE(0, (int32_t)abs_delta);
    ovl_23_thunk_09AE(1, (int32_t)europe_nation_record->tax_rate);

    if (tea_commodity < 0 || tax_delta < 0
        || (boycott_mask & (uint16_t)(1U << (uint8_t)tea_commodity)) != 0) {
        if (tax_delta < 0) {
            dispatch_music_track(2);
        } else {
            decode_sound_flags(62);
        }
        europe_word_1f5c = 8;
        ovl_23_thunk_03FE(dialog_key);
        return;
    }

    {
        int16_t tea_col = best_colony[tea_commodity];
        struct Ovl23Dialog *dialog;
        int16_t choice;

        crt_strcpy(text_buffer, Colony[tea_col].name);
        ovl_dispatch_50(text_buffer);
        ovl04_append_unit_type_format(text_buffer, (uint16_t)europe_word_table_97c0[tea_commodity]);
        ovl_23_thunk_0416(3, text_buffer);

        europe_word_1f5c = 8;
        dialog = ovl_23_thunk_1182(ovl04_str_game, 0, dialog_key);
        if (dialog == NULL) {
            return;
        }

        ovl_24_thunk_1928__far_191F_0928(ovl04_str_game, ovl04_str_105f);
        (void)ovl_24_thunk_191C();
        ovl_23_thunk_1176(dialog, ovl04_text_scratch_833c, 1);

        (void)ovl_24_thunk_191C();
        ovl_23_thunk_1910(ovl04_text_scratch_833c, text_buffer);
        ovl_23_thunk_1176(dialog, text_buffer, 2);

        decode_sound_flags(62);
        choice = ovl_23_thunk_116A(dialog);
        ovl04_dialog_free(dialog);
        init_display_and_redraw();

        if (choice == 2) {
            int16_t dumped = Colony[tea_col].stock[tea_commodity];
            if (dumped > 100) {
                dumped = 100;
            }
            europe_nation_record->tax_rate = (int8_t)(europe_nation_record->tax_rate - (int8_t)tax_delta);
            Colony[tea_col].stock[tea_commodity] = (int16_t)(Colony[tea_col].stock[tea_commodity] - dumped);
            Colony[tea_col].rebel_dividend += (uint32_t)dumped;

            ovl_23_thunk_09AE(0, (int32_t)dumped);
            ovl_23_thunk_0438(0, europe_word_table_97c0[tea_commodity]);
            ovl_23_thunk_0416(1, Colony[tea_col].name);
            ovl_23_thunk_0438(2, europe_word_table_838c[europe_nation_index]);
            decode_sound_flags(86);
            ovl04_status_text_dialog(ovl04_str_106a, 1);
            europe_nation_record->boycott_bitmap |= (uint16_t)(1U << (uint8_t)tea_commodity);
        }
    }
}

/* 69. Show the Royal University training dialog (sorted by cost) and train a specialist. */
void show_europe_transaction_dialog(void) {
    uint8_t text_buffer[80];
    uint8_t price_buf[20];
    int16_t costs[28];
    uint8_t prof_ids[28];
    int16_t trainable_count = 0;
    int16_t page = 0;
    int16_t page_count = 1;
    int16_t page_size = 20;
    int16_t i;

    for (i = 0; i < 28; ++i) {
        if (ovl04_professions[i].royal_train_cost > 0) {
            costs[trainable_count] = ovl04_professions[i].royal_train_cost;
            prof_ids[trainable_count] = (uint8_t)i;
            ++trainable_count;
        }
    }

    ovl04_sorted_insert_words(trainable_count, costs, prof_ids);

    for (;;) {
        struct Ovl23Dialog *dialog;
        int16_t choice;
        int16_t listed = 0;

        dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_kingrecruit);
        if (dialog == NULL) {
            return;
        }

        dialog->flags |= 0x01;
        dialog->text_margin = 8;

        if (page == 0) {
            ovl_23_thunk_1176(dialog, find_nth_string_in_buf((uint16_t)europe_word_2dc0), 1);
        } else {
            ovl_23_thunk_1176(dialog, find_nth_string_in_buf((uint16_t)europe_word_93aa), 98);
        }

        for (i = 0; i < trainable_count; ++i) {
            int16_t prof = (int16_t)prof_ids[i];
            if (listed >= (int16_t)(page * page_size) && listed < (int16_t)((page + 1) * page_size)) {
                int16_t train_cost = ovl04_professions[prof].royal_train_cost;
                int16_t item_id = (int16_t)(prof + 2);

                text_buffer[0] = 0;
                ovl04_append_unit_type_format(text_buffer, ovl04_professions[prof].name_id);
                ovl_dispatch_50(text_buffer);
                crt_strcat(text_buffer, ovl04_str_107f);
                europe_append_format(text_buffer, (uint16_t)europe_word_2dd4);
                ovl_dispatch_50(text_buffer);
                crt_format_word_into_buffer(train_cost, price_buf, 10);
                crt_strcat(text_buffer, price_buf);
                europe_append_format(text_buffer, (uint16_t)europe_word_2dd6);

                ovl_23_thunk_1176(dialog, text_buffer, item_id);
                if (europe_nation_record->gold < (int32_t)train_cost) {
                    ovl_23_thunk_11B6(dialog, item_id, 1);
                }
            }
            ++listed;
        }

        if (page < (int16_t)(page_count - 1)) {
            ovl_23_thunk_1176(dialog, find_nth_string_in_buf((uint16_t)europe_word_93aa), 99);
        }

        europe_word_1f66 = 1;
        choice = ovl_23_thunk_116A(dialog);
        ovl04_dialog_free(dialog);

        if (choice < 2) {
            return;
        }
        if (choice == 98) {
            --page;
        }
        if (choice == 99) {
            ++page;
        }

        if (europe_word_1f68 != 0 && choice != 98 && choice != 99) {
            ovl_22_thunk_18DE__far_191F_08DE((int16_t)(choice - 2));
            refresh_europe_display();
            continue;
        }
        if (choice >= 98) {
            continue;
        }

        {
            int16_t prof = (int16_t)(choice - 2);
            int16_t train_cost = ovl04_professions[prof].royal_train_cost;
            if (create_europe_unit(prof) >= 0) {
                europe_nation_record->gold -= (int32_t)train_cost;
                update_europe_unit_selection();
                wait_europe_timer();
            }
            return;
        }
    }
}

/* 70. Request royal treasury funds from the King in exchange for a tax rate increase. */
void handle_king_tax(void) {
    int16_t is_human = (europe_nation_index < 4 && Player[europe_nation_index].control == 0) ? 1 : 0;
    int16_t diff_level;
    int16_t grant_hundreds;
    int16_t grant_gold;
    int16_t tax_hike;

    if (europe_nation_record->tax_rate >= 60) {
        if (is_human != 0) {
            (void)europe_show_king_message(ovl04_str_game, ovl04_str_kingno, 0);
        }
        return;
    }

    diff_level = (is_human != 0) ? (int16_t)(uint8_t)difficulty : 0;
    grant_hundreds = (int16_t)(6 - (((int16_t)europe_nation_record->king_fund_count + 1) >> 1) - diff_level);
    if (grant_hundreds < 1) {
        grant_hundreds = 1;
    }
    grant_gold = (int16_t)(grant_hundreds * 100);
    ovl04_dialog_num_0 = (int32_t)grant_gold;

    if (is_human != 0 && europe_show_king_message(ovl04_str_game, ovl04_str_kingfund, 0) != 1) {
        return;
    }

    europe_nation_record->gold += (int32_t)grant_gold;
    tax_hike = (int16_t)((int16_t)europe_nation_record->king_fund_count + ((uint8_t)difficulty >> 1) + 5);
    handle_tax_options(ovl04_str_kingtax, tax_hike);
    ++europe_nation_record->king_fund_count;

    if (is_human != 0) {
        wait_europe_timer();
    }
}

/* 71. Petition the King for tax relief (may lower tax, do nothing, or provoke a tax hike). */
void handle_king_tax_change(void) {
    int16_t base_threshold;
    int16_t scaled_threshold;

    if (europe_nation_record->tax_rate > 1) {
        base_threshold = (int16_t)((((int16_t)(europe_byte_53a6 & 0xFE)) << 1) + 4);
        scaled_threshold = (int16_t)(base_threshold * ((int16_t)(turn / 400) + 1));

        if ((int8_t)(scaled_threshold + 5) < europe_nation_record->tax_rate) {
            if (europe_nation_record->tax_rate > (int8_t)scaled_threshold
                && ovl04_random_in_range(1, (int16_t)((uint8_t)difficulty + 1)) == 1) {
                int16_t drop = ovl04_random_in_range(1, (int16_t)(5 - (uint8_t)difficulty));
                handle_tax_options(ovl04_str_kinglower, (int16_t)(-drop));
                return;
            }
            (void)europe_show_king_message(ovl04_str_game, ovl04_str_kingnothing, 0);
            return;
        }
    }

    {
        int16_t hike = (int16_t)(ovl04_random_in_range(1, (int16_t)(uint8_t)difficulty) << 1);
        handle_tax_options(ovl04_str_kingraise, hike);
    }
}

/* 72. Greet the player at the Royal Palace with the King's title and nation name. */
void europe_routine_462e(void) {
    ovl_23_thunk_0438(0, europe_difficulty_palette_ids[(uint8_t)difficulty]);
    ovl_23_thunk_0416(1, Player[europe_nation_index].name);
    (void)europe_show_king_message(ovl04_str_game, ovl04_str_10bc, 0);
}

/* 73. Handle a royal audience visit to the King (raw gap +0x4668..+0x46D3). */
void ovl04_handle_king_audience(void) {
    int16_t choice;

    if ((europe_nation_record->flags & 0x20) != 0) {
        (void)europe_show_king_message(ovl04_str_game, ovl04_str_10c9, 0);
        return;
    }

    europe_nation_record->flags |= 0x20;
    europe_routine_462e();
    choice = europe_show_king_message(ovl04_str_game, ovl04_str_10d4, 0);

    switch (choice) {
        case 1:
            (void)europe_show_king_message(ovl04_str_game, ovl04_str_10dd, 0);
            break;
        case 2:
            show_europe_transaction_dialog();
            break;
        case 3:
            handle_king_tax();
            break;
        case 4:
            handle_king_tax_change();
            break;
        case 5:
            (void)europe_show_king_message(ovl04_str_game, ovl04_str_10e7, 0);
            break;
        default:
            break;
    }
}

/* 74. Roll a new immigrant profession for the Europe docks (respecting William Brewster & LFSR pool). */
uint8_t europe_routine_46d4(int16_t force_specialist) {
    int16_t attempts = 0;
    int16_t candidate = 28;
    int16_t i;

    if (force_specialist == 0) {
        int16_t diff_bias = (europe_nation_index < 4 && Player[europe_nation_index].control == 0)
            ? (int16_t)(uint8_t)difficulty
            : 1;
        int16_t threshold = (int16_t)((diff_bias + 3) >> 1);

        if (ovl04_random_in_range(1, 15) <= threshold) {
            /* Petty Criminal (26) unless Brewster (father 20) prevents criminals/servants -> Free Colonist (28). */
            return (uint8_t)(ovl04_get_nation_bit_flag(europe_nation_index, 20) != 0 ? 28 : 26);
        }
        if (ovl04_random_in_range(1, 10) <= threshold) {
            /* Indentured Servant (25) unless Brewster (father 20) -> Free Colonist (28). */
            return (uint8_t)(ovl04_get_nation_bit_flag(europe_nation_index, 20) != 0 ? 28 : 25);
        }
        if (ovl04_random_in_range(1, 8) <= threshold) {
            return 28;
        }
    }

    for (;;) {
        int16_t has_specialist_slot = 0;
        for (i = 0; i < 3; ++i) {
            if (ovl04_unit_type_check_c((int16_t)europe_nation_record->recruit[i]) == 0) {
                has_specialist_slot = 1;
            }
        }
        if (has_specialist_slot == 0) {
            return 28;
        }

        do {
            int16_t lfsr_word = (int16_t)europe_nation_record->recruit_lfsr_state;
            int16_t next_lfsr = shift_word_with_feedback(&lfsr_word, 20);
            europe_nation_record->recruit_lfsr_state = (uint8_t)next_lfsr;
            candidate = (int16_t)((uint8_t)(
                europe_nation_record->recruit_lfsr_state + europe_nation_record->recruit_lfsr_offset
            ) & 0x1F);
        } while (candidate < 0 || candidate >= 25);

        switch (candidate) {
            case 18:
            case 23:
                candidate = 13;
                break;
            case 19:
                candidate = 22;
                break;
            case 1:
                candidate = 8;
                break;
            case 2:
                candidate = 5;
                break;
            case 3:
                candidate = 0;
                break;
            case 4:
                candidate = 6;
                break;
            default:
                break;
        }

        ++attempts;
        if (attempts > 100) {
            return (uint8_t)candidate;
        }

        for (i = 0; i < 3; ++i) {
            if ((int16_t)europe_nation_record->recruit[i] == candidate) {
                break;
            }
        }
        if (i >= 3) {
            return (uint8_t)candidate;
        }
    }
}

/* 75. Show the Europe recruitment dialog (rush-recruit, Fountain of Youth, or Brewster cross choice). */
void show_europe_trade_confirmation(int16_t from_lost_city, int16_t from_crosses) {
    uint8_t text_buffer[80];
    int16_t base_cost;
    int16_t min_cost;
    int16_t recruit_cost;
    int16_t i;

    base_cost = (int16_t)(((int16_t)europe_nation_record->recruit_count + (int16_t)(uint8_t)difficulty + 7) * 20);
    min_cost = (int16_t)(base_cost / 5);
    if (min_cost < 100) {
        min_cost = 100;
    }

    {
        int32_t denom = -1L - (int32_t)europe_nation_record->crosses_needed;
        int32_t numer = (int32_t)(base_cost - min_cost) * (int32_t)europe_nation_record->crosses;
        recruit_cost = (int16_t)(base_cost + (int16_t)(numer / denom));
    }
    if (recruit_cost < 10) {
        recruit_cost = 10;
    }
    if (from_lost_city != 0 || from_crosses != 0) {
        recruit_cost = 0;
    }
    ovl04_dialog_num_0 = (int32_t)recruit_cost;

    for (;;) {
        struct Ovl23Dialog *dialog;
        int16_t chosen_slot;
        int16_t prof;

        if (from_lost_city != 0) {
            europe_word_1f5e = 3;
            dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_lostcity0);
        } else if (from_crosses != 0) {
            europe_word_1f5e = 4;
            ovl_23_thunk_0438(0, europe_word_table_838c[europe_nation_index]);
            dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_recruitchoose);
        } else {
            europe_word_1f5e = 2;
            dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_recruit);
        }

        if (dialog == NULL) {
            europe_word_1f5e = -1;
            return;
        }

        if (from_lost_city == 0 && from_crosses == 0) {
            dialog->flags |= 0x01;
        }
        dialog->text_margin = 8;

        if (from_lost_city == 0 && from_crosses == 0) {
            text_buffer[0] = 0;
            ovl_dispatch_5E(text_buffer);
            europe_append_format(text_buffer, (uint16_t)europe_word_2dc0);
            ovl_dispatch_60(text_buffer);
            ovl_23_thunk_1176(dialog, text_buffer, 0);
        }

        for (i = 0; i < 3; ++i) {
            int16_t display_prof = (int16_t)europe_nation_record->recruit[i];
            int16_t item_id = (int16_t)(i + 1);
            if (display_prof == 28) {
                display_prof = 19;
            }
            text_buffer[0] = 0;
            ovl04_append_unit_type_format(text_buffer, ovl04_professions[display_prof].name_id);
            ovl_23_thunk_1176(dialog, text_buffer, item_id);
            if (europe_nation_record->gold < (int32_t)recruit_cost) {
                ovl_23_thunk_11B6(dialog, item_id, 1);
            }
        }

        europe_word_1f68 = 0;
        if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
            europe_word_1f66 = 1;
            chosen_slot = (int16_t)(ovl_23_thunk_116A(dialog) - 1);
        } else {
            chosen_slot = 1;
        }

        if (chosen_slot < 0) {
            europe_word_1f5e = -1;
            ovl04_dialog_free(dialog);
            return;
        }

        prof = (int16_t)europe_nation_record->recruit[chosen_slot];
        if (europe_word_1f68 != 0) {
            int16_t pedia_prof = (prof == 28) ? 19 : prof;
            ovl04_dialog_free(dialog);
            ovl_22_thunk_18DE__far_191F_08DE(pedia_prof);
            refresh_europe_display();
            continue;
        }

        if (from_lost_city == 0) {
            europe_nation_record->crosses = 0;
        }

        if (create_europe_unit(prof) >= 0) {
            europe_nation_record->gold -= (int32_t)recruit_cost;
            europe_nation_record->recruit[chosen_slot] = europe_routine_46d4(0);
            if (from_lost_city == 0 && from_crosses == 0) {
                int16_t next_count = (int16_t)((uint8_t)europe_nation_record->recruit_count + 1);
                if (next_count > 180) {
                    next_count = 180;
                }
                europe_nation_record->recruit_count = (uint8_t)next_count;
                update_europe_unit_selection();
                wait_europe_timer();
            }
        }

        europe_word_1f5e = -1;
        ovl04_dialog_free(dialog);
        return;
    }
}

/* 76. Show the Europe ship & artillery purchase dialog and create the purchased unit. */
void confirm_europe_purchase(void) {
    uint8_t text_buffer[80];
    uint8_t price_buf[20];
    int16_t i;

    for (;;) {
        struct Ovl23Dialog *dialog;
        int16_t choice;
        int16_t catalog_idx;
        int16_t unit_type;
        int16_t cost;
        int16_t new_unit;
        int16_t dock_tile;

        europe_word_1f5e = 2;
        dialog = ovl_23_thunk_1182(ovl04_str_game, 0, ovl04_str_purchase);
        if (dialog == NULL) {
            europe_word_1f5e = -1;
            return;
        }

        dialog->flags |= 0x01;
        dialog->text_margin = 8;
        ovl_23_thunk_1176(dialog, find_nth_string_in_buf((uint16_t)europe_word_2dc0), 1);

        for (i = 0; i < 6; ++i) {
            int16_t item_id = (int16_t)(i + 2);
            unit_type = (int16_t)ovl04_purchase_catalog[i].unit_type;
            cost = ovl04_purchase_catalog[i].base_cost;
            if (unit_type == 11) {
                cost = (int16_t)(cost + (int16_t)(europe_nation_record->artillery_purchased * 100));
            }

            crt_copy_far_string(text_buffer, find_nth_string_in_buf(ovl04_unit_types[unit_type].name_id));
            ovl_dispatch_50(text_buffer);
            crt_strcat(text_buffer, ovl04_str_111a);
            europe_append_format(text_buffer, (uint16_t)europe_word_2dd4);
            ovl_dispatch_50(text_buffer);
            crt_format_word_into_buffer(cost, price_buf, 10);
            crt_strcat(text_buffer, price_buf);
            europe_append_format(text_buffer, (uint16_t)europe_word_2dd6);

            ovl_23_thunk_1176(dialog, text_buffer, item_id);
            if (europe_nation_record->gold < (int32_t)cost) {
                ovl_23_thunk_11B6(dialog, item_id, 1);
            }
        }

        europe_word_1f66 = 1;
        choice = ovl_23_thunk_116A(dialog);
        ovl04_dialog_free(dialog);

        if (choice < 2) {
            europe_word_1f5e = -1;
            return;
        }

        catalog_idx = (int16_t)(choice - 2);
        cost = ovl04_purchase_catalog[catalog_idx].base_cost;
        unit_type = (int16_t)ovl04_purchase_catalog[catalog_idx].unit_type;

        if (europe_word_1f68 != 0) {
            ovl_22_thunk_1942__far_191F_0942(unit_type);
            refresh_europe_display();
            continue;
        }

        if (unit_type == 11) {
            cost = (int16_t)(cost + (int16_t)(europe_nation_record->artillery_purchased * 100));
            ++europe_nation_record->artillery_purchased;
        }

        ovl_23_thunk_0438(0, (int16_t)ovl04_unit_types[unit_type].name_id);
        ovl_23_thunk_09AE(0, (int32_t)cost);
        if (ovl04_status_text_dialog(ovl04_str_111f, 2) == 1) {
            europe_nation_record->gold -= (int32_t)cost;
            dock_tile = (int16_t)(europe_nation_index - 20);
            new_unit = ovl04_create_unit(unit_type, europe_nation_index, dock_tile, dock_tile);
            if (new_unit >= 0) {
                if (Unit[new_unit].type >= 13 && Unit[new_unit].type <= 18) {
                    Unit[new_unit].order = 0;
                } else {
                    Unit[new_unit].order = 1;
                }
                Unit[new_unit].goto_x = europe_nation_record->sea_entry_x;
                Unit[new_unit].goto_y = europe_nation_record->sea_entry_y;
                europe_routine_18fc();
            }
        }

        europe_word_1f5e = -1;
        return;
    }
}

/* 77. Handle mouse clicks on the 3-button Europe command column (Recruit / Purchase / Train). */
void europe_routine_4df4(void) {
    int16_t row = (int16_t)(ovl04_clamp_value((int16_t)(mouse_y - 89), 0, 32) / 11);

    if (mouse_any_event == 0) {
        return;
    }

    if (mouse_new_press != 0 || mouse_click_event != 0 || row != europe_word_9e2e) {
        europe_word_9e2e = row;
        europe_routine_1878(1);
    }

    if (mouse_click_event == 0 || ovl04_check_rect_contains(281, 89, 37, 32) == 0) {
        return;
    }

    switch (europe_word_9e2e) {
        case 0:
            show_europe_trade_confirmation(0, 0);
            break;
        case 1:
            confirm_europe_purchase();
            break;
        case 2:
            show_europe_transaction_dialog();
            break;
        default:
            break;
    }
}

/* 78. Exit the Europe screen when clicking the Exit region (region 11). */
void clear_europe_drag_on_click(void) {
    if (europe_word_9e3a == 11 && mouse_click_event != 0) {
        europe_word_9e38 = 0;
    }
}

/* 79. Top-level Europe screen mouse event router (region hit-testing and drag routing). */
void europe_routine_4e8e(void) {
    int16_t region;

    if (mouse_new_press != 0 || mouse_any_event == 0) {
        europe_word_9e3a = europe_routine_1aba();
        europe_word_9e3c = europe_word_9e3a;
    }

    region = europe_word_9e3a;
    if (region == 10 || region == 8 || region == 9) {
        region = europe_routine_1aba();
        switch (region) {
            case 0:
                if (europe_word_9e3a != 10) {
                    region = 15;
                }
                break;
            case 1:
                if (europe_word_9e3a != 10 && europe_word_9e3a != 8) {
                    region = 15;
                }
                break;
            case 2:
            case 3:
                if (europe_word_9e3a != 8 && europe_word_9e3a != 9) {
                    region = 15;
                }
                break;
            default:
                region = 15;
                break;
        }
    }

    if (mouse_any_event == 0) {
        if (region != 0 || (europe_byte_5384 & 1) != 0) {
            return;
        }
    }

    switch (region) {
        case 0:
            europe_routine_3502();
            break;
        case 1:
            europe_routine_31c6();
            break;
        case 2:
        case 3:
            europe_routine_3228(region);
            break;
        case 4:
            europe_routine_3c86();
            break;
        case 5:
            europe_routine_4df4();
            break;
        case 11:
            clear_europe_drag_on_click();
            break;
        default:
            break;
    }
}

/* 80. Handle keyboard input while inside the Europe screen (hotkeys, reports, cheats, navigation). */
void europe_routine_4f6e(int16_t key) {
    int16_t did_action = 1;

    switch (key) {
        case 'R':
        case 'r':
        case '1':
            show_europe_trade_confirmation(0, 0);
            break;

        case 'P':
        case 'p':
        case '2':
            confirm_europe_purchase();
            break;

        case 'T':
        case 't':
        case '3':
            show_europe_transaction_dialog();
            break;

        case 0x09:
            for (;;) {
                int16_t valid = 1;
                ++europe_word_0f9a;
                if (europe_word_0f9a >= 3) {
                    europe_word_0f9a = 0;
                }
                if (europe_word_0f9a == 1 && europe_word_0fa2 == 0) {
                    valid = 0;
                } else if (europe_word_0f9a == 2 && europe_word_9e2a == 0) {
                    valid = 0;
                }
                if (valid != 0) {
                    break;
                }
            }
            wait_europe_timer();
            break;

        case 0x1B:
        case 'E':
        case 'e':
            europe_word_9e38 = 0;
            did_action = 0;
            break;

        case '+':
        case '=':
        case 'L':
        case 'l':
            if (europe_word_0fa2 == 0) {
                europe_routine_1a0c(5, 120, 0);
            } else {
                if (is_commodity_boycotted((int16_t)(uint8_t)europe_byte_0f9e) != 0
                    && request_boycott_relief((int16_t)(uint8_t)europe_byte_0f9e) == 0) {
                    return;
                }
                (void)europe_routine_1fa2(
                    find_nth_europe_ship(europe_word_9e1c),
                    (int16_t)(uint8_t)europe_byte_0f9e,
                    1,
                    (key == '+' || key == 'L') ? 1 : 0
                );
            }
            break;

        case '-':
        case '_':
            if (europe_word_0fa2 == 0) {
                europe_routine_1a0c(5, 120, 0);
            } else {
                if (is_commodity_boycotted((int16_t)(uint8_t)europe_byte_0f9e) != 0
                    && request_boycott_relief((int16_t)(uint8_t)europe_byte_0f9e) == 0) {
                    return;
                }
                (void)europe_routine_23c4(
                    find_nth_europe_ship(europe_word_9e1c),
                    (int16_t)(uint8_t)europe_byte_0f9e,
                    (key == '_') ? 1 : 0
                );
            }
            break;

        case 'U':
        case 'u':
            if (europe_word_0fa2 != 0) {
                ovl_08_thunk_11D0__far_191F_01D0(find_nth_europe_ship(europe_word_9e1c), 1);
                wait_europe_timer();
            }
            break;

        case 0x13B:
            if (europe_word_0f9a == 0) {
                ovl_22_thunk_1934__far_191F_0934((int16_t)(uint8_t)europe_byte_0f9e);
            } else if (europe_word_0f9a == 1 && europe_word_0fa2 != 0) {
                ovl_22_thunk_1942__far_191F_0942((int16_t)Unit[find_nth_europe_ship(europe_word_9e1c)].type);
            } else if (europe_word_0f9a == 2 && europe_word_9e2a != 0) {
                ovl_22_thunk_1942__far_191F_0942((int16_t)Unit[find_nth_europe_land_unit(europe_word_9e2c)].type);
            }
            refresh_europe_display();
            break;

        case 0x13C:
            ovl_05_thunk_140C__far_191F_040C(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x13D:
            ovl_05_thunk_13FE__far_191F_03FE(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x13E:
            ovl_05_thunk_13F0__far_191F_03F0(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x13F:
            ovl_05_thunk_13E2__far_191F_03E2(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x140:
            ovl_05_thunk_13D4__far_191F_03D4(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x141:
            ovl_05_thunk_13C6__far_191F_03C6(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x142:
            ovl_05_thunk_13B8__far_191F_03B8(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x143:
            ovl_05_thunk_141A__far_191F_041A(europe_nation_index);
            europe_routine_18fc();
            break;
        case 0x144:
            if ((europe_byte_5383 & 0x20) != 0) {
                advance_turn_inner_18764();
            } else {
                ovl_05_thunk_13AA__far_191F_03AA(1);
            }
            europe_routine_18fc();
            break;

        default:
            did_action = 0;
            break;
    }

    if (did_action != 0) {
        wait_europe_timer();
    }

    if ((europe_byte_5383 & 0x20) != 0) {
        if (key == '$') {
            europe_nation_record->gold += 1000;
            wait_europe_timer();
        } else if (key == '[') {
            --europe_nation_record->tax_rate;
            wait_europe_timer();
        } else if (key == ']') {
            ++europe_nation_record->tax_rate;
            wait_europe_timer();
        }
    }

    if (europe_word_0f9a == 0) {
        if (key == 0x148 || key == 0x14B) {
            europe_byte_0f9e = (uint8_t)ovl04_validate_range((int16_t)((uint8_t)europe_byte_0f9e - 1), 16);
            wait_europe_timer();
        } else if (key == 0x14D || key == 0x150) {
            europe_byte_0f9e = (uint8_t)ovl04_validate_range((int16_t)((uint8_t)europe_byte_0f9e + 1), 16);
            wait_europe_timer();
        } else if (key == 0x0D || key == 0x20) {
            if (is_commodity_boycotted((int16_t)(uint8_t)europe_byte_0f9e) != 0) {
                (void)request_boycott_relief((int16_t)(uint8_t)europe_byte_0f9e);
            }
        }
    } else if (europe_word_0f9a == 1) {
        if (key == 0x148) {
            if (europe_word_9e20 < 4) {
                europe_word_9e20 = (int16_t)(europe_word_9e20 + 4);
            } else if (europe_word_9e20 < 12) {
                europe_word_9e20 = (int16_t)(europe_word_9e20 + 8);
            } else if (europe_word_9e20 < 25) {
                europe_word_9e20 = (int16_t)(europe_word_9e20 - 12);
            } else {
                europe_word_9e20 = 0;
            }
            europe_word_9e20 = ovl04_validate_range(europe_word_9e20, europe_word_0fa2);
            europe_word_9e1c = europe_word_9e20;
            wait_europe_timer();
        } else if (key == 0x150) {
            if (europe_word_9e20 >= 12) {
                europe_word_9e20 = (int16_t)(europe_word_9e20 - 8);
            } else if (europe_word_9e20 >= 8) {
                europe_word_9e20 = 3;
            } else if (europe_word_9e20 >= 4) {
                europe_word_9e20 = (int16_t)(europe_word_9e20 - 4);
            } else {
                europe_word_9e20 = (int16_t)(europe_word_9e20 + 12);
            }
            europe_word_9e20 = ovl04_validate_range(europe_word_9e20, europe_word_0fa2);
            europe_word_9e1c = europe_word_9e20;
            wait_europe_timer();
        } else if (key == 0x14B) {
            europe_word_9e20 = ovl04_validate_range((int16_t)(europe_word_9e20 - 1), europe_word_0fa2);
            europe_word_9e1c = europe_word_9e20;
            wait_europe_timer();
        } else if (key == 0x14D) {
            europe_word_9e20 = ovl04_validate_range((int16_t)(europe_word_9e20 + 1), europe_word_0fa2);
            europe_word_9e1c = europe_word_9e20;
            wait_europe_timer();
        } else if (key == 0x0D || key == 0x20 || key == 'S' || key == 's') {
            int16_t open_menu = (europe_word_9e20 == europe_word_9e1c || key != 0x0D) ? 1 : 0;
            if (europe_word_9e20 != europe_word_9e1c) {
                europe_word_9e1c = europe_word_9e20;
                wait_europe_timer();
            }
            if (open_menu != 0) {
                int16_t ship_unit = find_nth_europe_ship(europe_word_9e1c);
                if ((Unit[ship_unit].flags & 0x80) == 0 || Unit[ship_unit].type == 11) {
                    show_europe_ship_options(ship_unit, 0);
                }
            }
        }
    } else if (europe_word_0f9a == 2) {
        if (key == 0x148) {
            if (europe_word_9e2c >= 6) {
                europe_word_9e2c = 2;
            } else if (europe_word_9e2c >= 3) {
                europe_word_9e2c = (int16_t)(europe_word_9e2c - 3);
            } else {
                europe_word_9e2c = (int16_t)(europe_word_9e2c + 3);
            }
            europe_word_9e2c = ovl04_validate_range(europe_word_9e2c, europe_word_9e2a);
        } else if (key == 0x150) {
            if (europe_word_9e2c < 3) {
                europe_word_9e2c = (int16_t)(europe_word_9e2c + 3);
            } else if (europe_word_9e2c >= 6) {
                europe_word_9e2c = 0;
            } else {
                europe_word_9e2c = (int16_t)(europe_word_9e2c - 3);
            }
            europe_word_9e2c = ovl04_validate_range(europe_word_9e2c, europe_word_9e2a);
        } else if (key == 0x14B) {
            europe_word_9e2c = ovl04_validate_range((int16_t)(europe_word_9e2c - 1), europe_word_9e2a);
        } else if (key == 0x14D) {
            europe_word_9e2c = ovl04_validate_range((int16_t)(europe_word_9e2c + 1), europe_word_9e2a);
        } else if (key == 0x0D || key == 0x20 || key == 'S' || key == 's') {
            show_arming_options();
        }
        wait_europe_timer();
    }
}

/* 81. Dispatch Europe mouse frame and clear commodity hover tooltip when pointer leaves the bar. */
void europe_routine_5580(void) {
    uint8_t was_hovering = europe_byte_0fa7;
    europe_byte_0fa7 = 0;
    europe_routine_4e8e();

    if (europe_byte_0fa7 == 0 && was_hovering != 0) {
        europe_routine_0b64(1);
    }
    if (europe_byte_0fa7 == 0) {
        europe_byte_0fa6 = 0xFE;
    }
}

/* 82. Main entry point and modal event loop for the Europe harbor screen. */
void europe_routine_55b6(int16_t nation_index, int16_t arrived_unit) {
    ovl_21_thunk_195E__far_191F_095E();
    select_europe_nation(nation_index);
    display_and_wait(0);
    set_quad_2CCA(0, 0, 320, 7);
    europe_word_0892 = 1;
    draw_europe_background();
    europe_routine_18fc();
    ovl04_blink_deadline = get_timer_count_indirect() + 20U;
    set_music_driver();

    europe_word_9e38 = 1;
    if (arrived_unit >= 0) {
        display_and_wait(0);
        ovl04_append_string_id(ovl04_nation_adjective_ids[Unit[arrived_unit].owner & 0x0F]);
        ovl04_append_string_id((int16_t)ovl04_unit_types[Unit[arrived_unit].type].name_id);
        ovl04_append_string_id(europe_word_2dc8);
        ovl04_append_string_id(europe_word_table_838c[europe_nation_index]);
        europe_routine_19d8(1, 120, 0);
    }

    if ((europe_byte_5382 & 0x80) != 0 && (europe_byte_5380 & 0x20) == 0) {
        ovl_23_thunk_0438(0, europe_word_table_838c[europe_nation_index]);
        ovl_23_thunk_1AC8__far_191F_0AC8(1, 0, europe_nation_index);
        ovl_23_thunk_0416(2, Player[europe_nation_index].country);
        ovl_23_thunk_03FE(ovl04_str_tutorial17);
        europe_byte_5380 |= 0x20;
    }

    if (europe_byte_0828 != 0) {
        uint32_t demo_start = get_timer_count_indirect();
        do {
            uint32_t now;
            select_music_for_state();
            poll_mouse_input_state();
            if (mouse_click_event != 0 || keyboard_buffer_has_key() != 0) {
                drain_AE7_queue();
                ovl_26_thunk_05B6(5);
                europe_word_9e38 = 0;
                europe_word_53c2 = 0;
            }
            wait_for_mouse_release((uint16_t)europe_word_9e38);
            now = get_timer_count_indirect();
            if ((int32_t)(now - demo_start) >= 600) {
                europe_word_9e38 = 0;
            }
        } while (europe_word_9e38 != 0);
    } else {
        do {
            uint32_t now;
            select_music_for_state();
            poll_mouse_input_state();
            now = get_timer_count_indirect();
            if (mouse_new_press != 0) {
                ovl04_press_deadline = now + 8U;
            }
            if ((int32_t)(now - ovl04_blink_deadline) >= 0) {
                europe_routine_1960();
                ovl04_blink_deadline = now + 20U;
            }
            if (keyboard_buffer_has_key() != 0) {
                int16_t key = read_key();
                if (europe_word_9e40 != 0) {
                    europe_routine_1960();
                }
                europe_routine_4f6e(key);
            }
            if (europe_cursor_visible != 0 && mouse_previous_buttons == 0) {
                erase_europe_cursor();
            }
            if (mouse_new_press != 0) {
                display_and_wait(0);
                europe_routine_0a26(1);
            }
            if (poll_timer_deadline() != 0) {
                europe_routine_0a26(1);
            }
            europe_routine_5580();
            wait_for_mouse_release((uint16_t)europe_word_9e38);
        } while (europe_word_9e38 != 0);
    }

    display_and_wait(0);
    ovl_21_thunk_196C__far_191F_096C();
    europe_word_0892 = 0;
    init_display_and_redraw();
}

/* 83. Compute crosses needed for next European immigrant and dock immigration cross delta. */
int16_t europe_routine_584a(int16_t nation_index, int16_t *out_cross_delta) {
    int16_t total = 0;
    int16_t i;

    *out_cross_delta = 2;

    for (i = 0; i < (int16_t)colony_count; ++i) {
        if (Colony[i].nation == (uint8_t)nation_index) {
            total = (int16_t)(total + (int16_t)Colony[i].population);
        }
    }

    for (i = 0; i < (int16_t)unit_count; ++i) {
        if ((Unit[i].owner & 0x0F) == (uint8_t)nation_index) {
            ++total;
            if ((uint8_t)(Unit[i].x - (uint8_t)nation_index) == (uint8_t)0xEC
                && ovl04_get_colony_owner_status(i) >= 0
                && (ovl04_nations[nation_index].flags & 0x40) != 0) {
                if (*out_cross_delta > 0) {
                    *out_cross_delta = -2;
                } else {
                    *out_cross_delta = (int16_t)(*out_cross_delta - 2);
                }
            }
        }
    }

    if (total < 4000) {
        total = (int16_t)(total << 1);
    }
    total = (int16_t)(total + 8);
    if (total > 4000) {
        total = 4000;
    }

    if (europe_nation_index >= 4 || Player[europe_nation_index].control != 0) {
        total = (int16_t)(((8 - (int16_t)(uint8_t)difficulty) * total) >> 3);
    }
    if (europe_nation_index == 0) {
        total = (int16_t)((total * 2) / 3);
    }

    return total;
}

/* 84. Check for European War of Succession events and grant royal war subsidies & soldiers. */
void handle_king_new_war(void) {
    int16_t nation = europe_nation_index;
    int16_t peace_count = 0;
    int16_t war_count = 0;
    int16_t enemy_score = 0;
    int16_t own_score = 0;
    int16_t other;
    int16_t k;
    int16_t target;
    int16_t grant_soldiers;
    int16_t grant_gold;
    int16_t max_soldiers;
    int16_t max_gold;

    if (nation >= 4 || Player[nation].control != 0) {
        return;
    }
    if (ovl04_get_nation_bit_flag(nation, 19) != 0) {
        return;
    }
    if ((int16_t)(((int16_t)(uint8_t)difficulty + 2) * (int16_t)turn) < 800) {
        return;
    }

    for (other = 0; other < 4; ++other) {
        uint16_t dip;
        if (other == nation || other == ovl04_word_53d2) {
            continue;
        }
        if ((ovl04_nations[other].flags & 0x04) != 0) {
            continue;
        }
        (void)ovl04_colony_flag_byte_get(nation, other);
        dip = ovl04_colony_flag_byte_get(nation, other);
        if ((dip & 0x40) != 0) {
            ++peace_count;
        }
        dip = ovl04_colony_flag_byte_get(nation, other);
        if ((dip & 0x60) == 0x20) {
            ++war_count;
            for (k = 1; k < 15; ++k) {
                if (ovl04_nation_trade_matrix[nation][k] != 0
                    && ovl04_nation_trade_matrix[other][k] != 0) {
                    enemy_score = (int16_t)(enemy_score + europe_word_table_941c[other]);
                    own_score = (int16_t)(own_score + europe_word_table_941c[nation]);
                }
            }
        }
    }

    if (peace_count == 0 || war_count != 0 || own_score < enemy_score) {
        return;
    }

    ovl04_seed_rng(ovl04_random_seed_83a6);
    {
        int16_t range_max = (int16_t)((((war_count + 2) << 1) - peace_count) * 20);
        if (ovl04_random_in_range(0, range_max) > (int16_t)(uint8_t)difficulty) {
            return;
        }
    }

    do {
        target = ovl04_random_in_range(0, 3);
    } while (
        target == nation
        || (ovl04_colony_flag_byte_get(nation, target) & 0x40) == 0
        || (ovl04_nations[target].flags & 0x04) != 0
    );

    grant_soldiers = 1;
    grant_gold = (int16_t)(((int16_t)(uint8_t)difficulty + 1) * 100);
    if (ovl04_nation_strength[nation] < ovl04_nation_strength[target]) {
        int16_t diff = (int16_t)((uint16_t)ovl04_nation_strength[target] - (uint16_t)ovl04_nation_strength[nation]);
        grant_soldiers = (int16_t)((diff >> 3) + 1);
        grant_gold = (int16_t)(grant_gold + (int16_t)(diff * 25));
    }

    max_soldiers = (int16_t)(6 - (int16_t)(uint8_t)difficulty);
    if (grant_soldiers > max_soldiers) {
        grant_soldiers = max_soldiers;
    }
    max_gold = (int16_t)((5 - (int16_t)(uint8_t)difficulty) * 500);
    if (grant_gold > max_gold) {
        grant_gold = max_gold;
    }

    ovl_23_thunk_0438(0, europe_difficulty_palette_ids[(uint8_t)difficulty]);
    ovl_23_thunk_0416(1, Player[nation].name);
    ovl_23_thunk_0438(2, ovl04_get_type_value_b_cached(target));
    ovl_23_thunk_09AE(0, (int32_t)grant_gold);
    ovl_23_thunk_09AE(1, (int32_t)grant_soldiers);
    ovl_23_thunk_1AD4__far_191F_0AD4(ovl04_str_1134);

    europe_nation_record->gold += (int32_t)grant_gold;
    for (k = 0; k < grant_soldiers; ++k) {
        int16_t dock_tile = (int16_t)(nation - 20);
        int16_t soldier = ovl04_create_unit(1, nation, dock_tile, dock_tile);
        if (soldier < 0) {
            break;
        }
        Unit[soldier].profession = 21;
    }

    ovl04_colony_flag_and_clear(nation, target, 64);
    ovl04_colony_flag_or_set(nation, target, 16);
    europe_word_table_53c8[target] = (int16_t)turn;
}

/* 85. Periodic royal tax / European royal event generator (returns 1 if a tax event fired). */
int16_t handle_king_events(void) {
    uint8_t text_buffer[80];
    int16_t interval;
    int16_t diff_adjust;
    int16_t period;
    int16_t roll;
    int16_t tax_delta;

    if (wagon_train_limit_by_nation[europe_nation_index] == 0 || (int16_t)turn < 30) {
        return 0;
    }

    interval = 18;
    if ((int16_t)year > 1600) {
        interval = 15;
    }
    if ((int16_t)year > 1700) {
        interval = (int16_t)(interval - 3);
    }
    if ((int16_t)year > 1750) {
        interval = (int16_t)(interval - 3);
    }

    if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
        diff_adjust = (int16_t)((uint8_t)difficulty - 2);
    } else {
        diff_adjust = 0;
    }

    period = (int16_t)(interval - (diff_adjust << 1));
    if (((int16_t)turn % period) != 0) {
        return 0;
    }

    if (europe_nation_record->tax_rate > 85) {
        return 0;
    }

    roll = ovl04_random_in_range(1, 1000);
    {
        int16_t gold_term = (int16_t)(europe_nation_record->gold / 100);
        int16_t tax_term = (int16_t)(((europe_word_53d0 << 1) - (int16_t)europe_nation_record->tax_rate) * 5);
        int16_t weight_term = (int16_t)ovl04_nation_tax_weight[europe_nation_index];
        int16_t turn_term = (int16_t)((int16_t)turn / 30);
        roll = (int16_t)(roll + tax_term + gold_term + weight_term + turn_term);
    }

    ovl_23_thunk_0438(0, europe_difficulty_palette_ids[(uint8_t)difficulty]);
    ovl_23_thunk_0416(1, Player[europe_nation_index].name);

    if (roll < 100) {
        int16_t reduction = ovl04_random_in_range(2, 5);
        if ((int16_t)europe_nation_record->tax_rate <= reduction) {
            reduction = (int16_t)europe_nation_record->tax_rate;
        }
        if (reduction <= 0) {
            return 0;
        }
        tax_delta = (int16_t)(-reduction);
        crt_strcpy(text_buffer, ovl04_str_113f);
        ovl_24_thunk_0422(ovl04_str_game, ovl04_str_countries, (int16_t)((int8_t)europe_byte_53a8 - 1));
        ovl_23_thunk_0416(2, ovl04_text_scratch_833c);
    } else if (roll < 650 && (int8_t)europe_byte_53a7 < 30) {
        int16_t wedding_num = (int16_t)((int8_t)europe_byte_53a7 + 1);
        if (wedding_num < 1) {
            wedding_num = 1;
        }
        europe_byte_53a7 = (uint8_t)wedding_num;
        tax_delta = 1;
        crt_strcpy(text_buffer, ovl04_str_1155);
        ovl_24_thunk_0422(ovl04_str_game, ovl04_str_ordinal, (int16_t)(wedding_num - 1));
        ovl_23_thunk_0416(2, ovl04_text_scratch_833c);
    } else if (roll < 950) {
        int16_t country_id;
        tax_delta = 2;
        crt_strcpy(text_buffer, ovl04_str_1166);
        do {
            country_id = ovl04_random_in_range(1, 8);
        } while ((int16_t)(int8_t)europe_byte_53a8 == country_id);
        europe_byte_53a8 = (uint8_t)country_id;
        ovl_24_thunk_0422(ovl04_str_game, ovl04_str_countries2, (int16_t)(country_id - 1));
        ovl_23_thunk_0416(2, ovl04_text_scratch_833c);
    } else if (roll < 1100) {
        tax_delta = ovl04_random_in_range(3, 4);
        crt_strcpy(text_buffer, ovl04_str_kingnavact);
    } else {
        tax_delta = ovl04_random_in_range(5, 8);
        ovl_23_thunk_0416(2, Player[europe_nation_index].country);
        crt_strcpy(text_buffer, ovl04_str_kingstampact);
    }

    europe_nation_record->last_tax_delta = tax_delta;
    handle_tax_options(text_buffer, tax_delta);
    return 1;
}

/* 86. End-of-turn European processing: market drift, crosses/immigration, and King events. */
void handle_colonial_unrest(int16_t nation_index) {
    int16_t cross_delta;
    int16_t crosses_needed;
    int16_t new_crosses;

    if ((europe_byte_5382 & 0x01) != 0) {
        return;
    }

    select_europe_nation(nation_index);
    ovl04_seed_rng(ovl04_random_seed_83a6);
    europe_nation_record->flags &= (uint8_t)~0x20;

    update_europe_market_prices(0, -1);

    crosses_needed = europe_routine_584a(europe_nation_index, &cross_delta);
    europe_nation_record->crosses_needed = crosses_needed;
    new_crosses = (int16_t)(europe_nation_record->crosses + cross_delta);
    if (new_crosses < 0) {
        new_crosses = 0;
    }
    europe_nation_record->crosses = new_crosses;

    if (new_crosses > crosses_needed) {
        if (nation_index < 4 && Player[nation_index].control == 0) {
            set_word_009A(2);
            if (audio_paused == 0) {
                set_music_track_with_notify(2);
            }
        }

        if (ovl04_get_nation_bit_flag(nation_index, 20) != 0) {
            show_europe_trade_confirmation(0, 1);
        } else {
            int16_t slot;
            int16_t prof;
            int16_t new_unit;

            europe_nation_record->crosses = 0;
            slot = ovl04_random_in_range(0, 2);
            prof = (int16_t)europe_nation_record->recruit[slot];
            europe_nation_record->recruit[slot] = europe_routine_46d4(((europe_byte_538e & 3) == 0) ? 1 : 0);

            new_unit = create_europe_unit(prof);
            if (new_unit >= 0) {
                ovl04_relink_unit_to_chain_head(new_unit);
                if (nation_index < 4 && Player[nation_index].control == 0) {
                    int16_t display_prof = (prof == 28) ? 19 : prof;
                    ovl_23_thunk_0438(0, europe_word_table_838c[nation_index]);
                    ovl_23_thunk_0438(1, (int16_t)ovl04_professions[display_prof].name_id);
                    ovl04_status_text_dialog(ovl04_str_1190, 4);
                    if ((europe_byte_5382 & 0x80) != 0 && (europe_byte_5387 & 1) == 0) {
                        ovl04_status_text_dialog(ovl04_str_1197, 0);
                        europe_byte_5387 |= 1;
                    }
                }
                europe_nation_record->flags |= 0x40;
            }
        }

        if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
            int16_t dock_tile = (int16_t)(europe_nation_index - 20);
            int16_t dock_head = find_unit_at_tile(dock_tile, dock_tile);
            if (ovl04_get_unit_type_capability(dock_head, CHAIN_QUERY_MAX_ACTIVE_SHIP_CARGO) != 0) {
                europe_word_014c = 1;
            }
        }
    }

    if (handle_king_events() == 0) {
        handle_king_new_war();
    }
}

/* 87. Initialize all 4 European nations' economic state, dock recruits, and starting market prices. */
void europe_routine_6024(void) {
    int16_t nation;
    int16_t commodity;
    int16_t i;

    ovl04_seed_rng(ovl04_random_seed_83a6);

    for (nation = 0; nation < 4; ++nation) {
        select_europe_nation(nation);
        europe_nation_record->flags = 0;
        europe_nation_record->gold = 0;

        if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
            if (difficulty == 0) {
                europe_nation_record->gold = 1000;
            } else if (difficulty == 1) {
                europe_nation_record->gold = 300;
            }
        }

        europe_nation_record->field_14 = 0;
        europe_nation_record->current_father = -1;
        europe_nation_record->liberty_bells_total = 0;
        europe_nation_record->liberty_bells_last_turn = 0;
        europe_nation_record->last_tax_delta = 0;
        for (i = 0; i < 4; ++i) {
            europe_nation_record->father_flag_bytes[i] = 0;
        }

        europe_nation_record->crosses = 0;
        europe_nation_record->field_4a = 0;
        europe_nation_record->field_49 = 0;
        europe_nation_record->field_48 = 0;
        europe_nation_record->recruit_lfsr_state = (uint8_t)ovl04_random_in_range(1, 32);
        europe_nation_record->recruit_lfsr_offset = (uint8_t)ovl04_random_in_range(0, 31);
        europe_nation_record->field_18 = 0;
        europe_nation_record->field_46 = 0;
        europe_nation_record->field_1b[0] = 0;
        europe_nation_record->field_1b[1] = 0;
        europe_nation_record->boycott_bitmap = 0;
        europe_nation_record->field_19 = 0;
        europe_nation_record->field_1a = 0;
        europe_nation_record->artillery_purchased = 0;
        europe_nation_record->tax_rate = 0;

        europe_nation_record->recruit[0] = ((uint8_t)difficulty >= 4) ? 26 : 25;
        europe_nation_record->recruit[1] = europe_routine_46d4(((uint8_t)difficulty < 3) ? 1 : 0);
        europe_nation_record->recruit[2] = europe_routine_46d4(1);

        if (europe_nation_index < 4 && Player[europe_nation_index].control == 0) {
            if (difficulty == 0) {
                europe_nation_record->recruit[0] = 13;
                europe_nation_record->recruit[1] = 0;
                europe_nation_record->recruit[2] = 22;
            } else if (difficulty == 1) {
                europe_nation_record->recruit[1] = 0;
                europe_nation_record->recruit[2] = 22;
            }
        }

        if (europe_nation_index == 2) {
            europe_nation_record->recruit[0] = 24;
        }

        europe_nation_record->royal_tax_collected = 0;
        europe_nation_record->net_trade_proceeds = 0;
        europe_nation_record->king_fund_count = 0;
        europe_nation_record->recruit_count = 0;
        europe_nation_record->field_16 = 0;

        for (commodity = 0; commodity < 16; ++commodity) {
            europe_nation_record->price_pressure[commodity] = 0;
            europe_nation_record->trade_value[commodity] = 0;
            europe_nation_record->trade_volume_total[commodity] = 0;
            europe_nation_record->trade_volume_recent[commodity] = 0;
        }

        for (i = 0; i < 4; ++i) {
            europe_nation_record->field_40[i] = 0;
        }
    }

    for (commodity = 0; commodity < 16; ++commodity) {
        int16_t min_start = (int16_t)ovl04_commodity_market[commodity].start_price_min;
        int16_t max_start = (int16_t)ovl04_commodity_market[commodity].start_price_max;
        int16_t start_price = (int16_t)(min_start + ovl04_random_in_range(0, (int16_t)(max_start - min_start)));

        for (nation = 0; nation < 4; ++nation) {
            ovl04_nations[nation].market_price[commodity] = (int8_t)start_price;
        }
    }

    for (nation = 0; nation < 4; ++nation) {
        select_europe_nation(nation);
        update_europe_market_prices(1, -1);
    }
}

/* 88. Advance a 16-bit LFSR word right by one bit with XOR feedback when bit 0 shifts out. */
int16_t shift_word_with_feedback(int16_t *input_word_ptr, int16_t feedback_mask) {
    uint16_t word = (uint16_t)(*input_word_ptr);
    uint16_t shifted = (uint16_t)(word >> 1);
    if ((word & 1U) != 0) {
        shifted ^= (uint16_t)feedback_mask;
    }
    return (int16_t)shifted;
}
