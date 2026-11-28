/* VROOMM module 02 — Colony screen rendering, worker management, cargo transfers,
 * production/build panels, and interactive colony UI event loop (29,184 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_02.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ============================================================================
 * Module-local DS data symbols (original DS offsets noted in comments)
 * ============================================================================ */

/* Colony panel state & selection globals */
extern int16_t ovl02_ds_0070_word;                 /* DS:0x0070 */
extern uint16_t ovl02_sprite_set_a_off;            /* DS:0x0174 */
extern uint16_t ovl02_sprite_set_a_seg;            /* DS:0x0176 */
extern int16_t ovl02_ds_017c_word;                 /* DS:0x017C */
extern int16_t ovl02_ds_017e_word;                 /* DS:0x017E */
extern uint8_t ovl02_zone_slot_count[5];           /* DS:0x0224 */
extern uint8_t ovl02_zone_slot_base[5];            /* DS:0x022A */
extern int8_t ovl02_zone_width[6];                 /* DS:0x0230 */
extern int8_t ovl02_zone_height[6];                /* DS:0x0236 */
extern int8_t ovl02_zone_worker_x[6];              /* DS:0x023C */
extern int8_t ovl02_zone_worker_y[6];              /* DS:0x0242 */
extern int8_t ovl02_zone_worker_span[6];           /* DS:0x0248 */
extern int8_t ovl02_ds_024b_byte;                  /* DS:0x024B */
extern int8_t ovl02_zone_prod_x[6];                /* DS:0x024E */
extern int8_t ovl02_zone_prod_y[6];                /* DS:0x0254 */
extern int8_t ovl02_zone_prod_span[6];             /* DS:0x025A */
extern int8_t ovl02_empty_zone_sprite[6];          /* DS:0x0260 */
extern int16_t ovl02_building_slot_xy[30];         /* DS:0x0266 (15 pairs of x, y) */
extern int16_t ovl02_ds_032e_word;                 /* DS:0x032E (active focus panel) */
extern int16_t ovl02_ds_0330_word;                 /* DS:0x0330 (focused work-tile x) */
extern int16_t ovl02_ds_0332_word;                 /* DS:0x0332 (focused work-tile y) */
extern int16_t ovl02_ds_0334_word;                 /* DS:0x0334 (blink phase) */
extern uint8_t ovl02_colony_option;                /* DS:0x0336 */
extern uint8_t ovl02_message_choice;               /* DS:0x0337 (right-panel tab 0..2) */
extern uint8_t ovl02_ds_0338_byte;                 /* DS:0x0338 (saved right-panel tab) */
extern uint8_t ovl02_ds_0339_byte;                 /* DS:0x0339 (hovered tab button) */
extern uint8_t ovl02_ds_033a_byte;                 /* DS:0x033A (selected cargo slot) */
extern int16_t ovl02_ds_0342_word;                 /* DS:0x0342 (hovered build button) */
extern int16_t ovl02_ds_0344_word;                 /* DS:0x0344 (hovered building slot) */
extern int16_t ovl02_ds_0346_word;                 /* DS:0x0346 (hovered tile packed) */
extern int16_t ovl02_ds_0348_word;                 /* DS:0x0348 (hovered stock cargo) */
extern int16_t ovl02_ds_034a_word;                 /* DS:0x034A (hovered work tile) */
extern int16_t ovl02_ds_034c_word;                 /* DS:0x034C (drag source mode) */
extern int16_t ovl02_ds_034e_word;                 /* DS:0x034E (last outside colonist) */
extern int16_t ovl02_panel_mode;                   /* DS:0x0350 (hovered UI region) */
extern int16_t ovl02_ds_0352_word;                 /* DS:0x0352 */
extern int16_t ovl02_ds_0354_word;                 /* DS:0x0354 */
extern int16_t ovl02_ds_0356_word;                 /* DS:0x0356 */
extern int16_t ovl02_ds_0358_word;                 /* DS:0x0358 */
extern int16_t ovl02_ds_035a_word;                 /* DS:0x035A */
extern int16_t ovl02_ds_035c_word;                 /* DS:0x035C */
extern uint8_t ovl02_ds_0828_byte;                 /* DS:0x0828 */
extern uint8_t ovl02_ds_0835_byte;                 /* DS:0x0835 */
extern uint16_t ovl02_ds_083e_word;                /* DS:0x083E (icons sprite off) */
extern uint16_t ovl02_ds_0840_word;                /* DS:0x0840 (icons sprite seg) */
extern uint16_t ovl02_ds_0842_word;                /* DS:0x0842 (buildings sprite off) */
extern uint16_t ovl02_ds_0844_word;                /* DS:0x0844 (buildings sprite seg) */
extern uint8_t ovl02_str_game[];                   /* DS:0x087C "GAME" */
extern int16_t ovl02_ds_0890_word;                 /* DS:0x0890 (colony screen active flag) */
extern uint16_t ovl02_ds_089e_word;                /* DS:0x089E (font off) */
extern uint16_t ovl02_ds_08a0_word;                /* DS:0x08A0 (font seg) */
extern int16_t ovl02_ds_0b98_word;                 /* DS:0x0B98 (preview/capture mode) */
extern uint8_t ovl02_ds_0b9a_byte;                 /* DS:0x0B9A (hovered building cache) */
extern uint8_t ovl02_ds_0b9b_byte;                 /* DS:0x0B9B (building hover active) */
extern uint8_t ovl02_ds_0b9c_byte;                 /* DS:0x0B9C (hovered cargo cache) */
extern uint8_t ovl02_ds_0b9d_byte;                 /* DS:0x0B9D (cargo hover active) */
extern uint8_t ovl02_ds_0b9e_byte;                 /* DS:0x0B9E (hovered work tile cache) */
extern uint8_t ovl02_ds_0b9f_byte;                 /* DS:0x0B9F (work tile hover active) */
extern int16_t ovl02_build_refresh;                /* DS:0x8D52 (colony loop running) */
extern uint8_t ovl02_str_comma_sp_ba7[];           /* DS:0x0BA7 ", " */
extern uint8_t ovl02_str_comma_sp_ba9[];           /* DS:0x0BA9 ", " */
extern uint8_t ovl02_str_comma_sp_bab[];           /* DS:0x0BAB ", " */
extern uint8_t ovl02_str_tutorial16[];             /* DS:0x0BAD "TUTORIAL16" */
extern uint8_t ovl02_str_msg_0bba[];               /* DS:0x0BBA */
extern uint8_t ovl02_str_msg_0bc7[];               /* DS:0x0BC7 */
extern uint8_t ovl02_str_msg_0bd5[];               /* DS:0x0BD5 */
extern uint8_t ovl02_str_msg_0bdf[];               /* DS:0x0BDF */
extern uint8_t ovl02_str_msg_0be9[];               /* DS:0x0BE9 */
extern uint8_t ovl02_str_msg_0bee[];               /* DS:0x0BEE */
extern uint8_t ovl02_str_msg_0bf6[];               /* DS:0x0BF6 */
extern uint8_t ovl02_str_msg_0bf8[];               /* DS:0x0BF8 */
extern uint8_t ovl02_str_msg_0c01[];               /* DS:0x0C01 */
extern uint8_t ovl02_str_msg_0c09[];               /* DS:0x0C09 */
extern uint8_t ovl02_str_msg_0c11[];               /* DS:0x0C11 */
extern uint8_t ovl02_str_msg_0c1a[];               /* DS:0x0C1A */
extern uint8_t ovl02_str_msg_0c20[];               /* DS:0x0C20 */
extern uint8_t ovl02_str_msg_0c29[];               /* DS:0x0C29 */
extern uint8_t ovl02_str_msg_0c31[];               /* DS:0x0C31 */
extern uint8_t ovl02_str_msg_0c3b[];               /* DS:0x0C3B */
extern uint8_t ovl02_str_msg_0c47[];               /* DS:0x0C47 */
extern uint8_t ovl02_str_msg_0c56[];               /* DS:0x0C56 */
extern uint8_t ovl02_str_msg_0c5f[];               /* DS:0x0C5F */
extern uint8_t ovl02_str_msg_0c68[];               /* DS:0x0C68 */
extern uint8_t ovl02_str_msg_0c74[];               /* DS:0x0C74 */
extern uint8_t ovl02_str_msg_0c7c[];               /* DS:0x0C7C */
extern uint8_t ovl02_str_indianland[];             /* DS:0x0C82 "INDIANLAND" */
extern uint8_t ovl02_str_indianbribe[];            /* DS:0x0C8D "INDIANBRIBE" */
extern uint8_t ovl02_str_tutorial7[];              /* DS:0x0C99 "TUTORIAL7" */
extern uint8_t ovl02_str_pipe_pad[];               /* DS:0x0CA3 "|   " */
extern uint8_t ovl02_str_plus_pad[];               /* DS:0x0CA8 */
extern uint8_t ovl02_str_slash_pad[];              /* DS:0x0CAC */
extern uint8_t ovl02_str_lobotomize[];             /* DS:0x0CAE "LOBOTOMIZE" */
extern uint8_t ovl02_str_colon_pad[];              /* DS:0x0CB9 */
extern uint8_t ovl02_str_msg_0cc2[];               /* DS:0x0CC2 */
extern uint8_t ovl02_str_msg_0ccc[];               /* DS:0x0CCC */
extern uint8_t ovl02_str_msg_0cd6[];               /* DS:0x0CD6 */
extern uint8_t ovl02_str_msg_0ce2[];               /* DS:0x0CE2 */
extern uint8_t ovl02_str_msg_0cee[];               /* DS:0x0CEE */
extern uint8_t ovl02_str_msg_0cf4[];               /* DS:0x0CF4 */
extern uint8_t ovl02_str_msg_0cfb[];               /* DS:0x0CFB */
extern uint8_t ovl02_str_msg_0d06[];               /* DS:0x0D06 */
extern uint8_t ovl02_str_msg_0d10[];               /* DS:0x0D10 */
extern uint8_t ovl02_str_msg_0d19[];               /* DS:0x0D19 */
extern uint8_t ovl02_str_msg_0d20[];               /* DS:0x0D20 */
extern uint8_t ovl02_str_msg_0d26[];               /* DS:0x0D26 */
extern uint8_t ovl02_str_msg_0d2c[];               /* DS:0x0D2C */
extern uint8_t ovl02_str_msg_0d36[];               /* DS:0x0D36 */
extern uint8_t ovl02_str_msg_0d42[];               /* DS:0x0D42 */
extern uint8_t ovl02_str_msg_0d4b[];               /* DS:0x0D4B */
extern uint8_t ovl02_str_msg_0d51[];               /* DS:0x0D51 */
extern uint8_t ovl02_str_msg_0d5e[];               /* DS:0x0D5E */
extern uint8_t ovl02_str_msg_0d69[];               /* DS:0x0D69 */
extern uint8_t ovl02_str_msg_0d72[];               /* DS:0x0D72 */
extern uint8_t ovl02_str_msg_0d7e[];               /* DS:0x0D7E */
extern uint8_t ovl02_str_msg_0d88[];               /* DS:0x0D88 */
extern uint8_t ovl02_str_msg_0d92[];               /* DS:0x0D92 */
extern uint8_t ovl02_str_msg_0d9d[];               /* DS:0x0D9D */
extern uint8_t ovl02_str_msg_0da7[];               /* DS:0x0DA7 */
extern uint8_t ovl02_str_msg_0db5[];               /* DS:0x0DB5 */
extern uint8_t ovl02_str_msg_0dc3[];               /* DS:0x0DC3 */
extern uint8_t ovl02_str_msg_0dd0[];               /* DS:0x0DD0 */
extern uint8_t ovl02_str_msg_0ddd[];               /* DS:0x0DDD */
extern uint8_t ovl02_str_msg_0dea[];               /* DS:0x0DEA */
extern uint8_t ovl02_str_msg_0df2[];               /* DS:0x0DF2 */
extern uint8_t ovl02_str_msg_0dfa[];               /* DS:0x0DFA */
extern uint8_t ovl02_str_msg_0e02[];               /* DS:0x0E02 */
extern uint8_t ovl02_str_msg_0e09[];               /* DS:0x0E09 */
extern uint8_t ovl02_str_msg_0e13[];               /* DS:0x0E13 */
extern uint8_t ovl02_str_msg_0e1e[];               /* DS:0x0E1E */
extern uint8_t ovl02_str_msg_0e29[];               /* DS:0x0E29 */
extern uint8_t ovl02_str_msg_0e34[];               /* DS:0x0E34 */
extern uint8_t ovl02_str_msg_0e3b[];               /* DS:0x0E3B */
extern uint8_t ovl02_str_msg_0e44[];               /* DS:0x0E44 */
extern uint8_t ovl02_str_msg_0e50[];               /* DS:0x0E50 */
extern uint8_t ovl02_str_msg_0e5c[];               /* DS:0x0E5C */
extern uint8_t ovl02_str_msg_0e68[];               /* DS:0x0E68 */
extern uint8_t ovl02_str_msg_0e73[];               /* DS:0x0E73 */
extern uint8_t ovl02_str_msg_0e7d[];               /* DS:0x0E7D */
extern uint8_t ovl02_str_msg_0e86[];               /* DS:0x0E86 */
extern uint8_t ovl02_str_msg_0e90[];               /* DS:0x0E90 */
extern uint8_t ovl02_str_msg_0e9b[];               /* DS:0x0E9B */
extern uint8_t ovl02_str_msg_0ea7[];               /* DS:0x0EA7 */
extern uint8_t ovl02_str_msg_0eb3[];               /* DS:0x0EB3 */
extern uint8_t ovl02_str_msg_0ec0[];               /* DS:0x0EC0 */
extern uint8_t ovl02_str_msg_0ecd[];               /* DS:0x0ECD */
extern uint8_t ovl02_str_msg_0ed8[];               /* DS:0x0ED8 */
extern uint8_t ovl02_str_msg_0ee4[];               /* DS:0x0EE4 */
extern uint8_t ovl02_str_msg_0eef[];               /* DS:0x0EEF */
extern uint8_t ovl02_str_msg_0ef9[];               /* DS:0x0EF9 */
extern uint8_t ovl02_str_msg_0f03[];               /* DS:0x0F03 */
extern uint8_t ovl02_str_msg_0f0c[];               /* DS:0x0F0C */
extern uint8_t ovl02_str_msg_0f15[];               /* DS:0x0F15 */
extern uint8_t ovl02_str_msg_0f1f[];               /* DS:0x0F1F */
extern uint8_t ovl02_str_msg_0f29[];               /* DS:0x0F29 */
extern uint8_t ovl02_str_msg_0f34[];               /* DS:0x0F34 */
extern uint8_t ovl02_str_msg_0f3d[];               /* DS:0x0F3D */
extern uint8_t ovl02_str_msg_0f48[];               /* DS:0x0F48 */
extern uint8_t ovl02_str_msg_0f54[];               /* DS:0x0F54 */
extern uint8_t ovl02_str_msg_0f5d[];               /* DS:0x0F5D */
extern uint8_t ovl02_str_msg_0f67[];               /* DS:0x0F67 */
extern uint8_t ovl02_str_msg_0f72[];               /* DS:0x0F72 */
extern uint8_t ovl02_str_msg_0f7d[];               /* DS:0x0F7D */
extern uint8_t ovl02_str_msg_0f89[];               /* DS:0x0F89 */
extern uint8_t ovl02_str_msg_0f94[];               /* DS:0x0F94 */
extern uint8_t ovl02_str_msg_0fa0[];               /* DS:0x0FA0 */
extern uint8_t ovl02_str_msg_0fab[];               /* DS:0x0FAB */
extern uint8_t ovl02_str_msg_0fb5[];               /* DS:0x0FB5 */
extern uint8_t ovl02_str_msg_0fc1[];               /* DS:0x0FC1 */
extern uint8_t ovl02_str_msg_0fcb[];               /* DS:0x0FCB */
extern uint8_t ovl02_str_msg_0fd6[];               /* DS:0x0FD6 */
extern uint8_t ovl02_str_msg_0fe2[];               /* DS:0x0FE2 */
extern uint8_t ovl02_str_msg_0fee[];               /* DS:0x0FEE */
extern uint8_t ovl02_str_msg_0ff8[];               /* DS:0x0FF8 */
extern uint8_t ovl02_str_msg_1004[];               /* DS:0x1004 */
extern uint8_t ovl02_str_msg_100f[];               /* DS:0x100F */
extern uint8_t ovl02_str_msg_1019[];               /* DS:0x1019 */
extern uint8_t ovl02_str_msg_1023[];               /* DS:0x1023 */

extern int16_t ovl02_ds_1f5c_word;                 /* DS:0x1F5C */
extern int16_t ovl02_ds_1f66_word;                 /* DS:0x1F66 */
extern int16_t ovl02_ds_1f68_word;                 /* DS:0x1F68 */
extern uint16_t ovl02_main_surface[4];             /* DS:0x2DA8..0x2DAE */
extern uint16_t ovl02_word_2dac;                   /* DS:0x2DAC */
extern uint16_t ovl02_word_2dae;                   /* DS:0x2DAE */
extern uint16_t ovl02_word_2db4;                   /* DS:0x2DB4 (major river label) */
extern uint16_t ovl02_word_2db6;                   /* DS:0x2DB6 (minor river label) */
extern uint16_t ovl02_word_2dc0;                   /* DS:0x2DC0 (free colonist label) */
extern uint16_t ovl02_word_2dd0;                   /* DS:0x2DD0 (cargo panel empty label) */
extern uint16_t ovl02_word_2de8;                   /* DS:0x2DE8 ("Cargo" label) */
extern uint16_t ovl02_word_2df8;                   /* DS:0x2DF8 ("Plowed" label) */
extern uint16_t ovl02_word_2e0a;                   /* DS:0x2E0A (arctic/ocean label) */
extern uint16_t ovl02_word_2e10;                   /* DS:0x2E10 ("Needs" label) */
extern uint16_t ovl02_word_2e12;                   /* DS:0x2E12 ("Clear Specialty" label) */
extern uint16_t ovl02_word_2e2e;                   /* DS:0x2E2E ("tons" label) */
extern uint16_t ovl02_word_2e38;                   /* DS:0x2E38 (colony continent label) */
extern uint16_t ovl02_word_2e60;                   /* DS:0x2E60 ("Road" label) */
extern uint16_t ovl02_word_2eae;                   /* DS:0x2EAE (empty slot label) */
extern uint16_t ovl02_word_2eb0;                   /* DS:0x2EB0 (stockade slot label) */
extern uint16_t ovl02_word_2f5e;                   /* DS:0x2F5E ("Exit" label) */

extern uint8_t ovl02_terrain_yield_table[32][16];  /* DS:0x2F7B */
extern struct Unit ovl02_units[];                  /* DS:0x3144 (Unit[] base) */
extern uint16_t ovl02_unit_type_name_res[];        /* DS:0x5230 (stride 14, +0x00) */
extern uint8_t ovl02_unit_type_icon[];             /* DS:0x5232 (stride 14, +0x02) */
extern uint8_t ovl02_unit_type_attack[];           /* DS:0x5236 (stride 14, +0x06) */
extern uint8_t ovl02_unit_type_cargo_cap[];        /* DS:0x5237 (stride 14, +0x07) */
extern uint8_t ovl02_str_buyme1[];                 /* DS:0x0D22 "BUYME1" */
extern uint8_t ovl02_str_buyme0[];                 /* DS:0x0D29 "BUYME0" */
extern uint8_t ovl02_str_renamecolony[];           /* DS:0x0D30 "RENAMECOLONY" */
extern uint8_t ovl02_str_tutorial4[];              /* DS:0x0D3D "TUTORIAL4" */
extern uint8_t ovl02_str_tutorial12[];             /* DS:0x0D47 "TUTORIAL12" */
extern uint8_t ovl02_ds_5380_byte;                 /* DS:0x5380 (tutorial flags 1) */
extern uint8_t ovl02_ds_5382_byte;                 /* DS:0x5382 (game option flags) */
extern uint8_t ovl02_ds_5383_byte;                 /* DS:0x5383 (cheat/debug flags) */
extern uint8_t ovl02_ds_5384_byte;                 /* DS:0x5384 (tooltip option flags) */
extern uint8_t ovl02_ds_5386_byte;                 /* DS:0x5386 (tutorial flags 3) */
extern uint8_t ovl02_ds_5387_byte;                 /* DS:0x5387 (tutorial flags 2) */
extern int16_t ovl02_game_year;                    /* DS:0x538A */
extern int16_t ovl02_ds_53c2_word;                 /* DS:0x53C2 (attract demo state) */
extern uint16_t ovl02_bg_surface[4];               /* DS:0x839E..0x83A4 */
extern uint16_t ovl02_word_839e;                   /* DS:0x839E */
extern uint16_t ovl02_word_83a0;                   /* DS:0x83A0 */
extern uint16_t ovl02_word_83a2;                   /* DS:0x83A2 */
extern uint16_t ovl02_word_83a4;                   /* DS:0x83A4 */
extern struct Colony *ovl02_current_colony;        /* DS:0x8542 */
extern int8_t ovl02_nation_tax_rate[];             /* DS:0x8809 (stride 0x13C) */
extern int32_t ovl02_nation_gold[];                /* DS:0x8832 (stride 0x13C) */
extern int8_t ovl02_nation_tool_price[];           /* DS:0x8862 (stride 0x13C) */
extern int16_t ovl02_ds_8d4c_word;                 /* DS:0x8D4C (indian land tile ref) */
extern int16_t ovl02_ds_8d56_word;                 /* DS:0x8D56 (last clicked panel) */
extern int16_t ovl02_ds_8d58_word;                 /* DS:0x8D58 (drag press armed) */
extern uint32_t ovl02_census_deadline_a;           /* DS:0x8D5A..0x8D5C */
extern uint32_t ovl02_census_deadline_b;           /* DS:0x8D5E..0x8D60 */
extern uint8_t ovl02_slot_zone[15];                /* DS:0x8D62 */
extern int16_t ovl02_ds_8d7e_word;                 /* DS:0x8D7E (hovered colonist) */
extern int8_t ovl02_tile_indian_owner[25];         /* DS:0x8D9E (5x5 native owner grid) */
extern int16_t ovl02_ds_8dc6_word;                 /* DS:0x8DC6 (active colony index) */
extern uint8_t ovl02_tile_status_grid[25];         /* DS:0x8DF0 (5x5 tile status flags) */
extern int16_t ovl02_message_context_a;            /* DS:0x8E82 */
extern int16_t ovl02_message_context_b;            /* DS:0x8E84 */
extern int16_t ovl02_message_context_pending;      /* DS:0x8E86 */
extern struct UnitTypeTable ovl02_prof_table[];    /* DS:0x8EA2 (stride 8) */
extern struct BuildingRecord ovl02_buildings[];    /* DS:0x8F82 (stride 12) */
extern int8_t ovl02_building_zone[];               /* DS:0x8F87 (stride 12, +0x05) */
extern uint8_t ovl02_nation_colony_count[4];       /* DS:0x9298 */
extern uint16_t ovl02_word_939a;                   /* DS:0x939A */
extern uint16_t ovl02_word_93a0;                   /* DS:0x93A0 */
extern uint16_t ovl02_word_93a2;                   /* DS:0x93A2 */
extern uint16_t ovl02_word_93a4;                   /* DS:0x93A4 */
extern uint16_t ovl02_word_93aa;                   /* DS:0x93AA */
extern uint16_t ovl02_word_93ae;                   /* DS:0x93AE */
extern uint16_t ovl02_indexed_msg_res[];           /* DS:0x93B2 */
extern uint16_t ovl02_cargo_name_res[20];          /* DS:0x97C0 */
extern uint16_t ovl02_word_97dc;                   /* DS:0x97DC (tools name res) */
extern uint16_t ovl02_season_name_res[2];          /* DS:0x9800 */
extern uint8_t ovl02_rename_buf[32];               /* DS:0x9820 */
extern uint8_t ovl02_nation_region_table[4][16];   /* DS:0x9870 */
extern int32_t ovl02_dialog_num_0;                 /* DS:0x9CB0..0x9CB3 */
extern int32_t ovl02_dialog_num_1;                 /* DS:0x9CB4..0x9CB7 */
extern uint8_t ovl02_dialog_str_0[64];             /* DS:0x9CD2 */
extern uint8_t ovl02_dialog_str_1[64];             /* DS:0x9D12 */
extern uint8_t ovl02_ds_a88b_byte;                 /* DS:0xA88B */
extern uint8_t ovl02_ds_a88c_byte;                 /* DS:0xA88C (cargo drag source) */
extern uint8_t ovl02_ds_a88d_byte;                 /* DS:0xA88D (dragged cargo/hold id) */
extern uint8_t ovl02_ds_a88e_byte;                 /* DS:0xA88E (dragged cargo qty) */
extern int8_t ovl02_ds_a890_byte;                  /* DS:0xA890 (roster spacing) */

/* ============================================================================
 * Typed external resident/overlay helper prototypes (ovl02_* prefixed to avoid
 * conflicting signatures with auto-generated placeholder stubs in overlay_stubs.h)
 * ============================================================================ */

/* Struct field accessors for Colony / Unit / Player / Sprite sheet metadata */
extern uint8_t ovl02_colony_get_field_1b(const struct Colony *col);
extern int8_t ovl02_colony_get_ai_slot(const struct Colony *col, int16_t idx);
extern uint8_t ovl02_colony_get_field_96(const struct Colony *col);
extern int16_t ovl02_colony_get_bought_hammers(const struct Colony *col);
extern void ovl02_colony_set_bought_hammers(struct Colony *col, int16_t val);
extern void ovl02_colony_inc_indian_bribe_count(void); /* current_colony_row_ptr + 0x05 */
extern uint8_t ovl02_player_get_control(int16_t nation); /* Player[nation].control DS:0x543F */
extern uint8_t ovl02_unit_get_type(int16_t unit_id);     /* Unit[u].type DS:0x3146 */
extern void ovl02_unit_set_type(int16_t unit_id, uint8_t type);
extern uint8_t ovl02_unit_get_owner(int16_t unit_id);    /* Unit[u].owner DS:0x3147 */
extern uint8_t ovl02_unit_get_order(int16_t unit_id);    /* Unit[u].order DS:0x314C */
extern void ovl02_unit_set_order(int16_t unit_id, uint8_t order);
extern uint8_t ovl02_unit_get_holds_used(int16_t unit_id); /* Unit[u].holds_occupied DS:0x3150 */
extern uint8_t ovl02_unit_get_tools(int16_t unit_id);    /* Unit[u].cargo_hold_5 DS:0x3159 */
extern int16_t ovl02_unit_type_get_name_res(int16_t unit_type);  /* DS:0x5230 + type*14 */
extern uint8_t ovl02_unit_type_get_icon(int16_t unit_type);      /* DS:0x5232 + type*14 */
extern uint8_t ovl02_unit_type_get_attack(int16_t unit_type);    /* DS:0x5236 + type*14 */
extern uint8_t ovl02_unit_type_get_cargo_cap(int16_t unit_type); /* DS:0x5237 + type*14 */
extern int16_t ovl02_sprite_width(int16_t sprite_id);    /* icons_sheet[sprite_id].width */
extern int16_t ovl02_sprite_height(int16_t sprite_id);   /* icons_sheet[sprite_id].height */
extern uint8_t ovl02_font_line_height(void);             /* DS:0x089E font header byte 0 */
extern int8_t ovl02_nation_get_tax_rate(int16_t nation); /* Nation[n].tax_rate DS:0x8809 */
extern int8_t ovl02_nation_get_tool_price(int16_t nation); /* DS:0x8862 */

/* Resident & graphics/UI primitives */
extern int16_t ovl02_find_unit_at_tile(int16_t x, int16_t y);                    /* 0x189D0 */
extern int16_t ovl02_get_unit_capability(int16_t unit_id, int16_t mode);         /* 0x18AAC */
extern uint16_t ovl02_colony_flag_byte_get(int16_t nation_a, int16_t nation_b);  /* 0x18C28 */
extern int16_t ovl02_get_colony_status_at_rank(int16_t rank);                    /* 0x18DFE */
extern int16_t ovl02_get_player_field_40(int16_t rank);                          /* 0x18E44 */
extern void ovl02_set_player_field_40(int16_t rank, int16_t prof);               /* 0x18E9E */
extern int16_t ovl02_get_player_category(int16_t rank, int16_t target_occ);      /* 0x18CFA */
extern int16_t ovl02_get_colony_flag_bit_cur(int16_t building_id);               /* 0x18BEC */
extern int16_t ovl02_count_colonists_by_occ(int16_t occ);                        /* 0x18D72 */
extern int16_t ovl02_get_state_nibble(int16_t rank);                             /* 0x18F0C */
extern void ovl02_set_state_nibble(int16_t rank, int16_t nibble);                /* 0x18C6E */
extern void ovl02_sorted_insert_bytes(int16_t count, uint8_t *keys, uint8_t *order); /* 0x19A60 */
extern int16_t ovl02_get_colony_random_tile(void);                               /* 0x18F52 */
extern int16_t ovl02_random_in_range(int16_t lo, int16_t hi);                    /* 0x186C4 */
extern int16_t ovl02_load_bg_image(int16_t res_id, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3, int16_t flags); /* ovl_27_thunk_187A */
extern int16_t ovl02_update_colony_dialog(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g);
extern void ovl02_append_res_string(uint8_t *buf, uint16_t res_id);              /* 0x1835E */
extern void ovl02_append_space(uint8_t *buf);                                    /* 0x18368 ovl_dispatch_50 */
extern void ovl02_append_lparen(uint8_t *buf);                                   /* 0x1830E ovl_dispatch_5E */
extern void ovl02_append_rparen(uint8_t *buf);                                   /* 0x18318 ovl_dispatch_60 */
extern void ovl02_append_percent(uint8_t *buf);                                  /* 0x182FA ovl_dispatch_5C */
extern void ovl02_append_comma_space(uint8_t *buf);                              /* 0x183CC ovl_dispatch_58 */
extern void ovl02_append_colon(uint8_t *buf);                                    /* 0x183AE ovl_dispatch_55 */
extern void ovl02_append_dash(uint8_t *buf);                                     /* 0x183A4 ovl_dispatch_52 */
extern int16_t ovl02_calc_string_width(int16_t spacing, const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x183F4 */
extern int16_t ovl02_clamp_i16(int16_t val, int16_t lo, int16_t hi);             /* 0x1854C */
extern void ovl02_fill_rect_solid(int16_t x, int16_t y, int16_t w, int16_t color, int16_t h, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3); /* 0x182AA */
extern void ovl02_set_font_colors(int16_t bg, int16_t fg, int16_t shadow, int16_t hi); /* 0x183E0 */
extern void ovl02_render_font_string(uint16_t *surface, int16_t x, int16_t y, int16_t spacing, const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x183EA */
extern int16_t ovl02_get_terrain_type(int16_t x, int16_t y);                     /* 0x1897C */
extern uint8_t ovl02_screen_read_c_nibble(int16_t x, int16_t y);                 /* 0x188A4 */
extern void ovl02_append_terrain_name(uint8_t *buf, int16_t terrain_type);       /* 0x183D6 load_and_set_font */
extern uint8_t ovl02_get_tile_data(int16_t x, int16_t y);                        /* 0x1891C */
extern uint8_t ovl02_get_tile_flags(int16_t x, int16_t y);                       /* 0x18944 */
extern void ovl02_blit_rect_buffers(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t *dst_surf, uint16_t *src_surf); /* 0x18634 */
extern int16_t ovl02_get_max_production_tier(void);                              /* 0x18E4E */
extern void ovl02_copy_buffer_tone(uint16_t *dst_surf, uint16_t *src_surf, int16_t sx, int16_t sy, int16_t dx, int16_t dy, int16_t w, int16_t h); /* 0x18700 */
extern int16_t ovl02_check_bounds_2d(int16_t x, int16_t y);                      /* 0x184F2 */
extern uint8_t ovl02_screen_read_d(int16_t x, int16_t y);                        /* 0x1893A */
extern int16_t ovl02_get_tile_resource(int16_t x, int16_t y);                    /* 0x18908 */
extern void ovl02_draw_sprite_clipped(uint16_t *surface, int16_t sprite_id, int16_t x, int16_t y, uint16_t sheet_off, uint16_t sheet_seg); /* 0x18444 */
extern void ovl02_draw_sprite_scaled(uint16_t *surface, int16_t sprite_id, int16_t x, int16_t y, int16_t scale, uint16_t sheet_off, uint16_t sheet_seg); /* 0x184E8 */
extern void ovl02_blit_tile_overlay_b(uint16_t *surface, int16_t x, int16_t y, int16_t w, int16_t h, int16_t flag); /* 0x186F6 */
extern void ovl02_blit_tile_overlay_a(uint16_t *surface, int16_t x, int16_t y, int16_t w, int16_t h, int16_t flag); /* 0x186EC */
extern void ovl02_draw_rect_outline(int16_t x1, int16_t y1, int16_t x2, int16_t color, int16_t y2, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3); /* 0x182BE */
extern int16_t ovl02_get_unit_next_link(int16_t unit_id);                        /* 0x184D4 */
extern void ovl02_render_unit_tile(int16_t unit_id, int16_t x, int16_t y, int16_t clip_x, int16_t clip_w, int16_t scale); /* 0x184AC */
extern void ovl02_draw_icon_row(int16_t sprite_id, int16_t count, int16_t total, int16_t x, int16_t y, int16_t w, int16_t h, int16_t flag_a, int16_t flag_b); /* 0x18426 draw_scrollbar */
extern int16_t ovl02_compute_field_prod(int16_t tx, int16_t ty, int16_t *out_cargo, int16_t use_worker); /* 0x18D2C */
extern int8_t ovl02_get_colony_field_70(int16_t tx, int16_t ty);                 /* 0x18ED0 */
extern int16_t ovl02_get_colonist_sprite(int16_t rank);                          /* 0x18C64 consume_food_for_unit */
extern void ovl02_render_colonist_sprite(int16_t sprite_id, int16_t x, int16_t y, int16_t flags); /* 0x1843A */
extern void ovl02_flush_screen_rect(int16_t x, int16_t y, int16_t x2, int16_t y2, int16_t w, int16_t h); /* 0x182D2 */
extern int16_t ovl02_find_colony_continent(int16_t x, int16_t y);                /* 0x18912 */
extern uint8_t *ovl02_find_nth_string(uint16_t res_id);                          /* 0x18212 */
extern void ovl02_append_nation_name(int16_t nation, uint8_t *buf);              /* 0x18D0E */
extern int16_t ovl02_render_header_bar(int16_t flush, const uint8_t *text);      /* 0x182A0 */
extern int16_t ovl02_calc_layout_spacing(int16_t sprite_id, int16_t count, int16_t max_count, int16_t *x_inout, int16_t y, int16_t span, int16_t span2, int16_t *out_a, int16_t *out_b, int16_t pad); /* 0x18430 */
extern int16_t ovl02_colony_owner_is_alive(int16_t unit_id);                     /* 0x18D18 */
extern int16_t ovl02_get_colony_owner_status(int16_t unit_id);                   /* 0x18D68 */
extern int16_t ovl02_find_colony_by_rank(int16_t unit_id);                       /* 0x18E3A */
extern int16_t ovl02_get_building_occ(int16_t building_id);                      /* 0x18CBE get_byte_02CA */
extern int16_t ovl02_count_building_slots(int16_t building_id);                  /* 0x18D9A */
extern int16_t ovl02_follow_chain_to_end(int16_t building_id);                   /* 0x18C78 */
extern int16_t ovl02_draw_colored_text(const uint8_t *text, int16_t x, int16_t y, int16_t color); /* 0x1832C */
extern void ovl02_clear_display_list(void);                                      /* 0x18408 */
extern void ovl02_render_display_row(int16_t x, int16_t y, int16_t width, int16_t flags); /* 0x1841C */
extern int16_t ovl02_get_build_cost(int16_t build_id, int16_t *tools_out);       /* 0x18CB4 */
extern uint8_t *ovl02_get_build_name(int16_t build_id);                          /* 0x18F3E */
extern void ovl02_draw_centered_text(const uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t color); /* 0x182F0 */
extern int16_t ovl02_get_unit_cargo_sprite(int16_t unit_id);                     /* 0x184CA */
extern int16_t ovl02_measure_str_089e(const uint8_t *text);                      /* 0x18304 */
extern void ovl02_draw_hline(int16_t x1, int16_t x2, int16_t y, int16_t color, uint16_t *surface); /* 0x19AAC */
extern void ovl02_draw_vline(int16_t x, int16_t y1, int16_t y2, int16_t color, uint16_t *surface); /* 0x19AA2 */
extern int16_t ovl02_find_nth_ship_at_colony(int16_t n);                         /* 0x18D22 */
extern int16_t ovl02_get_ship_cargo_type(int16_t unit_id, int16_t hold);         /* 0x18DD6 get_sorted_pos */
extern int16_t ovl02_get_ship_cargo_qty(int16_t unit_id, int16_t hold);          /* 0x18E58 get_nibble */
extern int16_t ovl02_get_player_flag_bit(int16_t cargo_id);                      /* 0x18EEE */
extern int16_t ovl02_get_warehouse_cap(void);                                    /* 0x18F2A */
extern void ovl02_format_number_2digits(int16_t val, int16_t digits, uint8_t *buf); /* 0x1908A */
extern void ovl02_init_colony_state_full(void);                                  /* 0x18E12 */
extern void ovl02_run_census_and_plan(void);                                     /* 0x18DEA */
extern uint32_t ovl02_get_timer_ticks(void);                                     /* 0x0C0C6 */
extern void ovl02_init_timer_deadline(int16_t a, int16_t b, int16_t c);          /* init_timer_deadline_body */
extern void ovl02_append_notice_res(uint16_t res_id);                            /* 0x18264 */
extern int16_t ovl02_display_and_wait(int16_t flag);                             /* 0x18246 */
extern int16_t ovl02_show_status_dialog(const uint8_t *key, int16_t mode);       /* 0x18842 */
extern int16_t ovl02_get_type_value_b(int16_t nation);                           /* 0x18B94 */
extern void ovl02_colony_set_current(int16_t colony_id);                         /* 0x18C32 */
extern int32_t ovl02_get_colony_treasury(int16_t nation);                        /* 0x18C82 */
extern void ovl02_free_dialog(struct Ovl23Dialog *dlg);                          /* ovl_31_thunk_11A8 */
extern void ovl02_spend_treasury(int16_t nation, int32_t amount);                /* 0x18CE6 */
extern void ovl02_set_colony_tile_terrain(int16_t tx, int16_t ty, int16_t flag); /* 0x18E80 */
extern int16_t ovl02_clear_tile_for_cargo(int16_t rank);                         /* 0x18C96 */
extern int16_t ovl02_assign_colonist_to_slot(int16_t rank, int16_t occ);         /* 0x18E26 */
extern int16_t ovl02_unit_type_check_c(int16_t prof);                            /* 0x18E8A */
extern int16_t ovl02_fill_production_slots(int16_t *slots_out, int16_t occ);     /* 0x18D36 */
extern int16_t ovl02_find_nth_outside_unit(int16_t n);                           /* 0x18DB8 */
extern int16_t ovl02_count_units_in_list(int16_t unit_id);                       /* 0x18ADE */
extern int16_t ovl02_find_tile_by_cargo(int16_t rank, int16_t *tx_out, int16_t *ty_out); /* 0x18F20 */
extern int16_t ovl02_reassign_colony_tiles(int16_t rank, int16_t occ);           /* 0x18D5E */
extern int16_t ovl02_calc_cargo_prod_score(int16_t rank, int16_t *cargo_out);    /* 0x18EC6 */
extern int16_t ovl02_has_founding_father(int16_t nation, int16_t father_id);     /* 0x189A4 */
extern void ovl02_assign_colonist_to_tile(int16_t tx, int16_t ty, uint8_t rank); /* 0x18F34 */
extern int16_t ovl02_tile_is_ocean(int16_t x, int16_t y);                        /* 0x18958 */
extern int16_t ovl02_check_rect_contains(int16_t x, int16_t y, int16_t w, int16_t h); /* 0x07E8 */
extern int16_t ovl02_poll_mouse_drag(int16_t *x_out, int16_t *y_out);            /* 0x18476 / mouse drag */
extern void ovl02_draw_sprite_shadow_prim(uint16_t *surface, int16_t sprite_id, int16_t x, int16_t y, uint16_t sheet_off, uint16_t sheet_seg);
extern void ovl02_set_cursor_sprite(int16_t sprite_id, int16_t hot_x, int16_t hot_y); /* 0x18462 / cursor */
extern void ovl02_restore_default_cursor(void);                                  /* 0x18458 */
extern int16_t ovl02_calc_colony_slot_score(int16_t building_id, int16_t mode, int16_t *score_out); /* 0x18D4A */
extern int16_t ovl02_distribute_cargo_to_unit(int16_t unit_id, int16_t cargo_id, int16_t qty); /* 0x18B38 */
extern int16_t ovl02_unload_cargo_from_unit(int16_t unit_id, int16_t hold, int16_t qty); /* 0x18B42 */
extern void ovl02_set_unit_order_ex(int16_t unit_id, int16_t order);             /* 0x18A8E */
extern int16_t ovl02_check_unit_can_be_damaged(void);                            /* 0x18AB6 */
extern int16_t ovl02_count_available_unit_types(void);                           /* 0x18AC0 */
extern void ovl02_copy_screen_to_vga(int16_t flag);                              /* 0x182C8 */
extern void ovl02_set_colony_flag_bit(int16_t cargo_id, int16_t val);            /* 0x18EF8 */
extern int16_t ovl02_get_key_event(void);                                        /* keyboard poll */
extern void ovl02_wait_retrace_or_tick(void);
extern int16_t ovl02_rename_colony_prompt(void);
extern int16_t ovl02_select_next_colony(int16_t delta);
extern void ovl02_select_build_project_dialog(void);
extern void ovl02_set_unit_home_or_trade(int16_t unit_id, int16_t mode);
extern void ovl02_disband_or_clear_unit(int16_t unit_id);
extern void ovl02_drain_input_queue(void);
extern int16_t ovl02_call_ovl05_action(int16_t thunk_id, int16_t arg);
extern void ovl02_play_sound_effect(uint16_t sound_id);
extern void ovl02_clear_colony_overlay_state(void);
extern int16_t ovl02_classify_build_item(int16_t build_id, int16_t *sub_idx_out);  /* 0x18EB2 */
extern int16_t ovl02_read_shift_state(void);                                       /* 0x18592 */
extern int16_t ovl02_validate_range(int16_t value, int16_t modulo);                /* 0x1857E */
extern void ovl02_select_colony(int16_t colony_id);                                /* 0x18BD6 */
extern void ovl02_set_game_flag_bit(int16_t flag_id, int16_t val);                 /* 0x18DAE */
extern void ovl02_update_colony_tile_owners(void);                                 /* 0x18E62 */
extern int16_t ovl02_find_nth_cargo_unit_in_chain(int16_t head_unit, int16_t idx); /* 0x18B1A */
extern void ovl02_colony_inc_field_95(struct Colony *col);
extern void ovl02_colony_inc_field_96(struct Colony *col);
extern void ovl02_set_quad_2cca(int16_t x, int16_t y, int16_t w, int16_t h);       /* 0x18296 */
extern void ovl02_wait_for_input_event(void);                                      /* 0x185B0 */
extern void ovl02_set_music_driver(void);                                          /* 0x1866A */
extern void ovl02_select_music_for_state(void);                                    /* 0x18660 */
extern void ovl02_poll_mouse_input_state(void);                                    /* 0x18656 */
extern int16_t ovl02_keyboard_queue_ready(void);                                   /* 0x182E6 */
extern int16_t ovl02_read_key(void);                                               /* 0x185D0 */
extern void ovl02_notify_tile_event(int16_t mode);                                 /* 0x187A6 */
extern void ovl02_wait_for_mouse_release(int16_t active);                          /* 0x1864C */
extern int16_t ovl02_poll_timer_deadline(void);                                    /* 0x1828C */
extern void ovl02_init_display_and_redraw(void);                                   /* 0x1875A */

/* ============================================================================
 * Forward declarations for all 80 functions in ovl_02
 * ============================================================================ */

int16_t ovl02_measure_nearby_unit_strength(int16_t *strongest_owner_out, int16_t *friendly_strength_out, int16_t *opposing_strength_out);
int16_t ovl02_compare_colony_status(int16_t player, int16_t status);
int16_t ovl02_maintain_sorted_colony_nibbles(void);
int16_t ovl02_choose_random_colony_tiles(void);
int16_t ovl02_open_colony_action(void);
int16_t ovl02_show_colony_dialog(void);
int16_t ovl02_format_colony_detail_text(int16_t building_id, int16_t panel_x, int16_t panel_y, int16_t zone);
int16_t ovl02_format_colony_production_text(int16_t cargo_id);
int16_t ovl02_format_colony_tile_text(int16_t packed_tile);
int16_t ovl02_blit_colony_rectangle(int16_t x, int16_t y, int16_t width, int16_t height);
int16_t ovl02_render_colony_tier(void);
int16_t ovl02_draw_colony_work_tiles(int16_t flush_screen);
int16_t ovl02_format_colony_status_text(int16_t flush_flag);
int16_t ovl02_draw_colony_owner_list(int16_t x, int16_t y, int16_t count);
int16_t ovl02_draw_colony_occupation_list(int16_t occupation, int16_t x, int16_t y, int16_t zone);
int16_t ovl02_count_visible_colony_owners(int16_t building_id, int16_t *cargo_out, int16_t *sprite_out, int16_t *flag_out);
int16_t ovl02_draw_colony_owner_scroll_list(int16_t building_id, int16_t x, int16_t y, int16_t zone);
int16_t ovl02_draw_colony_sprite(int16_t x, int16_t y, int16_t zone);
int16_t ovl02_draw_colony_tile_panel(int16_t flush_screen);
int16_t ovl02_populate_colony_display_list(int16_t flush_screen);
int16_t ovl02_render_colony_display_list(void);
int16_t ovl02_format_build_item_detail(void);
int16_t ovl02_lookup_colony_text(int16_t text_id, int16_t *width_out, int16_t *height_out);
int16_t ovl02_draw_colony_text_grid(int16_t text_id, int16_t x, int16_t y, int16_t flags);
int16_t ovl02_routine_21da(void);
int16_t ovl02_refresh_colony_panel_image(void);
int16_t ovl02_render_build_item_detail(void);
int16_t ovl02_get_colony_slot_rectangle(int16_t index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out);
int16_t ovl02_draw_colony_build_and_units(int16_t flush_screen);
int16_t ovl02_draw_colony_panel_image(int16_t flush_screen);
int16_t ovl02_draw_colony_rect_outline(int16_t cargo_id, int16_t color);
int16_t ovl02_render_colony_stock_display(int16_t flush_screen);
int16_t ovl02_routine_2b2c(int16_t count, int16_t base_sprite, int16_t *width_out, int16_t *height_out, int16_t *total_height_out);
int16_t ovl02_draw_colony_sprite_grid(int16_t active_idx, int16_t count, int16_t base_sprite);
int16_t ovl02_draw_build_panel_image(int16_t flush_screen, int16_t use_hover);
int16_t ovl02_initialize_colony_panel(int16_t flush_screen);
int16_t ovl02_show_and_refresh_colony_panel(void);
int16_t ovl02_routine_2d1c(void);
int16_t ovl02_refresh_colony_census_deadlines(void);
int16_t ovl02_poll_colony_census_deadline(void);
int16_t ovl02_show_timed_text(int16_t arg_06, int16_t arg_08, int16_t arg_0a);
int16_t ovl02_append_indexed_message(int16_t message_index);
int16_t ovl02_show_colony_message(int16_t message_index, int16_t duration, int16_t flags);
int16_t ovl02_show_colony_indexed_notice(int16_t cargo_id, int16_t unused_flag, int16_t is_loading);
int16_t ovl02_set_colony_message_context(int16_t context_a, int16_t context_b);
int16_t ovl02_choose_colony_rank_action(int16_t colonist_rank, int16_t target_occ);
int16_t ovl02_handle_colony_worker_choices(int16_t outside_only);
int16_t ovl02_assign_worker_to_colony_tile(void);
int16_t ovl02_hit_test_colony_build_panel(void);
int16_t ovl02_consume_colony_worker_food(void);
int16_t ovl02_draw_worker_shadow(int16_t colonist_rank);
int16_t ovl02_draw_colony_sprite_shadow(int16_t cargo_id, int16_t quantity);
void ovl02_clear_colony_cursor(void);
int16_t ovl02_find_colony_cargo_tile(void);
int16_t ovl02_show_colony_flag_dialog(void);
int16_t ovl02_select_colony_worker_from_list(void);
int16_t ovl02_handle_colony_tile_assignment(void);
int16_t ovl02_hit_test_build_selection(void);
int16_t ovl02_show_colony_slot_score(int16_t unit_id, int16_t cargo_id, int16_t mode, int16_t ask_qty);
int16_t ovl02_handle_warehouse_capacity_notice(int16_t unit_id, int16_t cargo_id, int16_t ask_qty);
int16_t ovl02_distribute_colony_cargo(int16_t src_unit, int16_t dst_unit, int16_t hold_idx, int16_t ask_qty);
int16_t ovl02_show_ship_options(void);
int16_t ovl02_select_colony_ship(void);
int16_t ovl02_select_colony_cargo_quantity(void);
int16_t ovl02_hit_test_colony_rect(void);
int16_t ovl02_show_unit_options(void);
int16_t ovl02_select_cargo_unit(void);
int16_t ovl02_format_cargo_unit_details(struct Ovl23Dialog *dlg, int16_t item_id);
int16_t ovl02_routine_5bd2(void);
int16_t ovl02_show_colony_purchase_offer(void);
int16_t ovl02_hit_test_colony_image(void);
int16_t ovl02_toggle_colony_option(void);
int16_t ovl02_dispatch_colony_option(void);
int16_t ovl02_handle_colony_unit_selection(void);
int16_t ovl02_copy_colony_text(void);
void ovl02_invalidate_build_on_click(void);
int16_t ovl02_routine_628a(void);
int16_t ovl02_handle_colony_screen_action(int16_t key_code);
int16_t ovl02_routine_6c46(int16_t arg_04);
int16_t ovl02_run_colony_screen(int16_t colony_index);

/* ============================================================================
 * Functions 1–20: Threat evaluation, worker sorting, and core panel rendering
 * ============================================================================ */

/* 1. ovl02_measure_nearby_unit_strength (0x0000) */
int16_t ovl02_measure_nearby_unit_strength(
    int16_t *strongest_owner_out,
    int16_t *friendly_strength_out,
    int16_t *opposing_strength_out)
{
    struct Colony *col = ovl02_current_colony;
    int16_t unit_index;
    int16_t friendly_strength = 0;
    int16_t opposing_strength = 0;
    int16_t strongest_unit = 0;
    int16_t strongest_owner = -1;
    int16_t net_strength;
    int16_t dir;

    unit_index = ovl02_find_unit_at_tile((int16_t)col->x, (int16_t)col->y);
    if (unit_index >= 0) {
        friendly_strength = ovl02_get_unit_capability(unit_index, 10);
    }

    for (dir = 0; dir < 8; ++dir) {
        int16_t nx = (int16_t)col->x + (int16_t)x_offsets[dir];
        int16_t ny = (int16_t)col->y + (int16_t)y_offsets[dir];
        int16_t owner;
        int16_t capability;

        unit_index = ovl02_find_unit_at_tile(nx, ny);
        if (unit_index < 0) {
            continue;
        }
        owner = (int16_t)(ovl02_unit_get_owner(unit_index) & 0x0F);
        if (owner >= 4) {
            continue;
        }
        capability = ovl02_get_unit_capability(unit_index, 10);
        if (owner == (int16_t)col->nation) {
            friendly_strength = (int16_t)(friendly_strength + capability);
        } else if ((ovl02_colony_flag_byte_get((int16_t)col->nation, owner) & 0x40) == 0) {
            opposing_strength = (int16_t)(opposing_strength + capability);
            if (strongest_unit <= capability) {
                strongest_unit = capability;
                strongest_owner = owner;
            }
        }
    }

    net_strength = (int16_t)(opposing_strength - friendly_strength);
    if (net_strength < 0) {
        net_strength = 0;
    }

    if (strongest_owner_out != NULL) {
        *strongest_owner_out = strongest_owner;
    }
    if (friendly_strength_out != NULL) {
        *friendly_strength_out = friendly_strength;
    }
    if (opposing_strength_out != NULL) {
        *opposing_strength_out = opposing_strength;
    }
    return net_strength;
}

/* 2. ovl02_compare_colony_status (0x011E) */
int16_t ovl02_compare_colony_status(int16_t player, int16_t status) {
    struct Colony *col = ovl02_current_colony;
    int16_t result = 0;
    int16_t colony_status = ovl02_get_colony_status_at_rank(player);
    int16_t player_prof = ovl02_get_player_field_40(player);
    int16_t category;
    int16_t occ_counts[25];
    int16_t i;

    if (colony_status == status) {
        return 0;
    }

    category = ovl02_get_player_category(player, status);
    if (category == 2) {
        if (ovl02_get_colony_flag_bit_cur(0) != 0 && (int8_t)col->population <= 3) {
            return 21;
        }
        if (status != 21 && status != 23 &&
            ovl02_measure_nearby_unit_strength(NULL, NULL, NULL) != 0) {
            return 20;
        }
        if (col->population == 1) {
            return 3;
        }
    }

    if (category == 3 && (int8_t)col->population >= 32) {
        return 4;
    }

    if (status == 8 && ovl02_get_colony_flag_bit_cur(6) == 0) {
        return 13;
    }

    if (status == 18) {
        int16_t teachers = ovl02_count_colonists_by_occ(18);
        if (ovl02_get_colony_flag_bit_cur(14) != 0) {
            if (teachers >= 3) {
                return 7;
            }
        } else if (ovl02_get_colony_flag_bit_cur(13) != 0) {
            if (teachers >= 2) {
                return 8;
            }
        } else if (ovl02_get_colony_flag_bit_cur(12) != 0) {
            if (teachers >= 1) {
                return 9;
            }
        }

        if (player_prof == 28) {
            player_prof = 25;
        }
        if (ovl02_prof_table[player_prof].teaching_category > 3) {
            return 16;
        }
        if (ovl02_prof_table[player_prof].teaching_category == 3 &&
            ovl02_get_colony_flag_bit_cur(14) == 0) {
            return 18;
        }
        if (ovl02_prof_table[player_prof].teaching_category == 2 &&
            ovl02_get_colony_flag_bit_cur(13) == 0) {
            return 17;
        }
    }

    for (i = 0; i < 25; ++i) {
        occ_counts[i] = 0;
    }
    for (i = 0; i < (int8_t)col->population; ++i) {
        if (i != player) {
            int16_t occ = ovl02_get_colony_status_at_rank(i);
            if (occ >= 0 && occ < 25) {
                ++occ_counts[occ];
            }
        }
    }
    if (status >= 0 && status < 25 && occ_counts[status] >= 3 && status > 9) {
        result = 22;
    }
    return result;
}

/* 3. ovl02_maintain_sorted_colony_nibbles (0x0332) */
int16_t ovl02_maintain_sorted_colony_nibbles(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t pop = (int8_t)col->population;
    uint8_t order[32];
    uint8_t saved_prof[32];
    uint8_t saved_occ[32];
    uint8_t inv_order[32];
    uint8_t saved_nibbles[32];
    int16_t i;

    if (pop < 2) {
        return 0;
    }

    for (i = 0; i < pop; ++i) {
        order[i] = (uint8_t)i;
        saved_prof[i] = col->profession[i];
        saved_nibbles[i] = (uint8_t)ovl02_get_state_nibble(i);
        saved_occ[i] = col->occupation[i];
    }

    ovl02_sorted_insert_bytes(pop, saved_occ, order);

    for (i = 0; i < pop; ++i) {
        inv_order[order[i]] = (uint8_t)i;
    }

    for (i = 0; i < pop; ++i) {
        int16_t dst = (int16_t)inv_order[i];
        col->profession[dst] = saved_prof[i];
        col->occupation[i] = saved_occ[i];
        ovl02_set_state_nibble(dst, (int16_t)saved_nibbles[i]);
    }

    if (production_query_colonist_slot >= 0 && production_query_colonist_slot < 32) {
        production_query_colonist_slot = (int16_t)inv_order[production_query_colonist_slot];
    }

    for (i = 0; i < 20; ++i) {
        int8_t worker = (int8_t)col->tiles[i];
        if (worker >= 0) {
            col->tiles[i] = inv_order[(uint8_t)worker];
        }
    }

    return 0;
}

/* 4. ovl02_choose_random_colony_tiles (0x0434) */
int16_t ovl02_choose_random_colony_tiles(void) {
    int16_t group_slot[15];
    int16_t zone_used[5];
    int16_t i;
    int16_t j;

    ovl02_get_colony_random_tile();

    for (i = 0; i < 15; ++i) {
        building_cargo_map[i] = -1;
        cargo_building_map[i] = -1;
        group_slot[i] = -1;
    }
    for (i = 0; i < 5; ++i) {
        zone_used[i] = 0;
    }

    for (i = 0; i < 5; ++i) {
        int16_t count = (int16_t)ovl02_zone_slot_count[i];
        int16_t base = (int16_t)ovl02_zone_slot_base[i];
        for (j = 0; j < count; ++j) {
            ovl02_slot_zone[base + j] = (uint8_t)i;
        }
    }

    for (i = 0; i < 15; ++i) {
        int16_t zone = (int16_t)ovl02_slot_zone[i];
        int16_t base = (int16_t)ovl02_zone_slot_base[zone];
        int16_t count = (int16_t)ovl02_zone_slot_count[zone];
        int16_t slot;
        do {
            slot = (int16_t)(ovl02_random_in_range(0, (int16_t)(count - 1)) + base);
        } while (building_cargo_map[slot] >= 0);
        building_cargo_map[slot] = (int8_t)i;
    }

    for (i = 0; i < 42; ++i) {
        int16_t group = (int16_t)ovl02_buildings[i].cargo_map_index;
        if (group_slot[group] < 0) {
            int16_t zone = (int16_t)ovl02_building_zone[i];
            int16_t slot = (int16_t)(zone_used[zone] + (int16_t)ovl02_zone_slot_base[zone]);
            ++zone_used[zone];
            group_slot[group] = slot;
        }
    }

    for (i = 0; i < 42; ++i) {
        if (ovl02_get_colony_flag_bit_cur(i) != 0 || i == 0) {
            int16_t group = (int16_t)ovl02_buildings[i].cargo_map_index;
            int16_t mapped = (int16_t)building_cargo_map[group_slot[group]];
            cargo_building_map[mapped] = (int8_t)i;
        }
    }

    return 0;
}

/* 5. ovl02_open_colony_action (0x05B0) */
int16_t ovl02_open_colony_action(void) {
    return ovl02_choose_random_colony_tiles();
}

/* 6. ovl02_show_colony_dialog (0x05B6) */
int16_t ovl02_show_colony_dialog(void) {
    int16_t result = ovl02_load_bg_image(
        2976, ovl02_word_839e, ovl02_word_83a0, ovl02_word_83a2, ovl02_word_83a4, 1);
    if (result == 0) {
        return 0;
    }
    return ovl02_update_colony_dialog(-83, 2, 44, 0, 0, 0, 0);
}

/* 7. ovl02_format_colony_detail_text (0x05EE) */
int16_t ovl02_format_colony_detail_text(
    int16_t building_id,
    int16_t panel_x,
    int16_t panel_y,
    int16_t zone)
{
    uint8_t text_buf[80];
    int16_t zone_w = (int16_t)ovl02_zone_width[zone];
    int16_t zone_h = (int16_t)ovl02_zone_height[zone];
    int16_t text_w;
    int16_t box_w;
    int16_t box_h = 7;
    int16_t box_x;
    int16_t box_y;

    text_buf[0] = 0;
    if (building_id >= 0) {
        if (ovl02_get_colony_flag_bit_cur(building_id) != 0) {
            ovl02_append_res_string(text_buf, ovl02_buildings[building_id].name_resource_index);
        }
        if (zone == 3) {
            ovl02_append_space(text_buf);
            ovl02_append_res_string(text_buf, ovl02_word_2eb0);
        }
    } else {
        ovl02_append_res_string(text_buf, ovl02_word_2eae);
    }

    text_w = ovl02_calc_string_width(0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    box_w = (int16_t)(text_w + 1);
    box_x = (int16_t)(panel_x + (zone_w >> 1) - (box_w >> 1));
    box_y = panel_y;
    if (zone == 2 || zone == 4 || building_id < 0) {
        box_y = (int16_t)(box_y + (zone_h >> 1) - (box_h >> 1));
    }

    box_x = ovl02_clamp_i16(box_x, 0, (int16_t)(199 - box_w));
    ovl02_fill_rect_solid(
        box_x, box_y, box_w, 0, box_h,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    ovl02_set_font_colors(-1, 15, 15, 15);
    ovl02_render_font_string(
        ovl02_main_surface, (int16_t)(box_x + 1), (int16_t)(box_y + 1),
        0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    return 0;
}

/* 8. ovl02_format_colony_production_text (0x0722) */
int16_t ovl02_format_colony_production_text(int16_t cargo_id) {
    struct Colony *col = ovl02_current_colony;
    uint8_t text_buf[80];
    int16_t center_x = (int16_t)(cargo_id * 19 + 10);
    int16_t text_w;
    int16_t box_w;
    int16_t box_x;

    text_buf[0] = 0;
    ovl02_append_res_string(text_buf, ovl02_cargo_name_res[cargo_id]);
    ovl02_append_space(text_buf);
    ovl02_append_lparen(text_buf);
    append_int_to_buf(text_buf, col->stock[cargo_id]);
    ovl02_append_space(text_buf);
    ovl02_append_res_string(text_buf, ovl02_word_2e2e);
    ovl02_append_rparen(text_buf);

    text_w = ovl02_calc_string_width(0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    box_w = (int16_t)(text_w + 1);
    box_x = ovl02_clamp_i16((int16_t)(center_x - (box_w >> 1)), 0, (int16_t)(305 - box_w));

    ovl02_fill_rect_solid(
        box_x, 193, box_w, 0, 7,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    ovl02_set_font_colors(-1, 15, 15, 15);
    ovl02_render_font_string(
        ovl02_main_surface, (int16_t)(box_x + 1), 194,
        0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    return 0;
}

/* 9. ovl02_format_colony_tile_text (0x0842) */
int16_t ovl02_format_colony_tile_text(int16_t packed_tile) {
    struct Colony *col = ovl02_current_colony;
    uint8_t text_buf[80];
    int16_t local_x;
    int16_t local_y;
    int16_t map_x;
    int16_t map_y;
    int16_t terrain;
    int16_t text_w;
    int16_t box_w;
    int16_t box_x;
    int16_t box_y;

    if (packed_tile < 0) {
        return 0;
    }
    local_y = (int16_t)(packed_tile >> 3);
    local_x = (int16_t)(packed_tile & 7);
    if ((ovl02_tile_status_grid[local_x * 5 + local_y] & 0x10) != 0) {
        return 0;
    }

    map_y = (int16_t)((int16_t)col->y + local_y - 2);
    map_x = (int16_t)((int16_t)col->x + local_x - 2);
    text_buf[0] = 0;

    terrain = ovl02_get_terrain_type(map_x, map_y);
    if (terrain == 25 && ovl02_screen_read_c_nibble(map_x, map_y) != 1) {
        ovl02_append_res_string(text_buf, ovl02_word_2e0a);
    } else {
        ovl02_append_terrain_name(text_buf, terrain);
    }

    if ((ovl02_get_tile_data(map_x, map_y) & 0x40) != 0) {
        crt_strcat(text_buf, ovl02_str_comma_sp_ba7);
        if ((ovl02_get_tile_data(map_x, map_y) & 0x80) != 0) {
            ovl02_append_res_string(text_buf, ovl02_word_2db4);
        } else {
            ovl02_append_res_string(text_buf, ovl02_word_2db6);
        }
    }

    if ((ovl02_get_tile_flags(map_x, map_y) & 0x0A) != 0 || (map_x == 2 && map_y == 2)) {
        crt_strcat(text_buf, ovl02_str_comma_sp_ba9);
        ovl02_append_res_string(text_buf, ovl02_word_2df8);
    }

    if ((ovl02_get_tile_flags(map_x, map_y) & 0x40) != 0) {
        crt_strcat(text_buf, ovl02_str_comma_sp_bab);
        ovl02_append_res_string(text_buf, ovl02_word_2e60);
    }

    box_y = (int16_t)(local_y * 24 + 8);
    text_w = ovl02_calc_string_width(0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    box_w = (int16_t)(text_w + 1);
    box_x = ovl02_clamp_i16(
        (int16_t)(local_x * 24 + 212 - (box_w >> 1)),
        200,
        (int16_t)(320 - box_w));

    ovl02_fill_rect_solid(
        box_x, box_y, box_w, 0, 7,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    ovl02_set_font_colors(-1, 15, 15, 15);
    ovl02_render_font_string(
        ovl02_main_surface, (int16_t)(box_x + 1), (int16_t)(box_y + 1),
        0, text_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
    return 0;
}

/* 10. ovl02_blit_colony_rectangle (0x0A3E) */
int16_t ovl02_blit_colony_rectangle(int16_t x, int16_t y, int16_t width, int16_t height) {
    ovl02_blit_rect_buffers(x, y, width, height, ovl02_main_surface, ovl02_bg_surface);
    return 0;
}

/* 11. ovl02_render_colony_tier (0x0A74) */
int16_t ovl02_render_colony_tier(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t tier;
    int16_t slot_count;
    int16_t i;

    ovl02_ds_017c_word = (int16_t)col->x;
    ovl02_ds_017e_word = (int16_t)col->y;

    tier = ovl02_get_max_production_tier();
    ovl_21_thunk_18A4(tier);
    ovl_21_thunk_1896();
    ovl_21_thunk_1888();

    ovl02_copy_buffer_tone(ovl02_bg_surface, ovl02_bg_surface, 0, 0, 200, 8, 80, 80);

    tier = ovl02_get_max_production_tier();
    slot_count = (int16_t)colony_work_slot_count_by_tier[tier];

    for (i = 0; i < slot_count; ++i) {
        int16_t mx = (int16_t)col->x + (int16_t)colony_x_coords[i];
        int16_t my = (int16_t)col->y + (int16_t)colony_y_coords[i];
        int16_t resource;

        if (ovl02_check_bounds_2d(mx, my) == 0) {
            continue;
        }
        if (col->nation < 4) {
            uint8_t vis = ovl02_screen_read_d(mx, my);
            if (((16 << col->nation) & (int16_t)vis) == 0) {
                continue;
            }
        }
        resource = ovl02_get_tile_resource(mx, my);
        if (resource != -1) {
            int16_t draw_x = (int16_t)(colony_x_coords[i] * 24 + 252);
            int16_t draw_y = (int16_t)(colony_y_coords[i] * 24 + 60);
            ovl02_draw_sprite_clipped(
                ovl02_bg_surface, (int16_t)(resource + 90), draw_x, draw_y,
                ovl02_sprite_set_a_off, ovl02_sprite_set_a_seg);
        }
    }

    return 0;
}

/* 12. ovl02_draw_colony_work_tiles (0x0BA8) */
int16_t ovl02_draw_colony_work_tiles(int16_t flush_screen) {
    struct Colony *col = ovl02_current_colony;
    int16_t ty;
    int16_t tx;

    ovl02_ds_0070_word = (int16_t)ovl02_colony_option;
    ovl02_blit_tile_overlay_b(ovl02_main_surface, 200, 8, 120, 120, (int16_t)ovl02_ds_0835_byte);
    ovl02_blit_colony_rectangle(224, 32, 72, 72);
    ovl02_draw_rect_outline(
        199, 7, 320, 0, 128,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    ovl02_draw_rect_outline(
        223, 31, 296, 0, 104,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);

    for (ty = 0; ty < 5; ++ty) {
        for (tx = 0; tx < 5; ++tx) {
            int16_t px = (int16_t)(tx * 24 + 200);
            int16_t py = (int16_t)(ty * 24 + 8);
            uint8_t status;
            int16_t cargo_id = -1;
            int16_t yield;
            int16_t sprite_id;
            int16_t worker;

            if (tx == 0 || ty == 0 || tx == 4 || ty == 4) {
                continue;
            }

            status = ovl02_tile_status_grid[tx * 5 + ty];
            if ((status & 0x40) != 0) {
                ovl02_draw_rect_outline(
                    px, py, (int16_t)(px + 23), 12, (int16_t)(py + 23),
                    screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
            }

            if (status == 0 && ovl02_tile_indian_owner[tx * 5 + ty] >= 0) {
                ovl02_draw_sprite_clipped(
                    ovl02_main_surface, 0x6D, (int16_t)(px + 8), (int16_t)(py + 4),
                    ovl02_ds_083e_word, ovl02_ds_0840_word);
            }

            if ((status & 0x80) != 0) {
                int16_t mx = (int16_t)((int16_t)col->x + tx - 2);
                int16_t my = (int16_t)((int16_t)col->y + ty - 2);
                int16_t u = ovl02_find_unit_at_tile(mx, my);
                while (u >= 0) {
                    if (ovl02_unit_type_get_attack(ovl02_unit_get_type(u)) > 1) {
                        break;
                    }
                    u = ovl02_get_unit_next_link(u);
                }
                if (u >= 0) {
                    ovl02_render_unit_tile(u, (int16_t)(px + 4), (int16_t)(py + 4), 224, 16, 100);
                }
            }

            if ((status & 0x08) != 0) {
                ovl02_draw_icon_row(
                    23, (int16_t)planning_food_baseline, (int16_t)planning_food_baseline,
                    px, py, 24, 16, 0, 0);
                if (planning_best_cargo >= 0) {
                    ovl02_draw_icon_row(
                        (int16_t)(planning_best_cargo + 23),
                        (int16_t)planning_best_cargo_score,
                        (int16_t)planning_best_cargo_score,
                        px, (int16_t)(py + 13), 24, 16, 0, 0);
                }
            }

            yield = ovl02_compute_field_prod(tx, ty, &cargo_id, 1);
            sprite_id = (int16_t)(cargo_id + 23);
            worker = (int16_t)ovl02_get_colony_field_70(tx, ty);
            if (ovl02_get_colony_status_at_rank(worker) == 8) {
                sprite_id = 58;
            }

            if (yield > 0) {
                ovl02_draw_icon_row(
                    sprite_id, yield, yield,
                    px, py, 24, (yield > 2) ? 16 : 24, 0, 0);
            } else if (cargo_id >= 0) {
                int16_t sw = ovl02_sprite_width((int16_t)(cargo_id + 23));
                ovl02_draw_sprite_clipped(
                    ovl02_main_surface, sprite_id,
                    (int16_t)(px + ((16 - sw) >> 1)), (int16_t)(py + 1),
                    ovl02_ds_083e_word, ovl02_ds_0840_word);
                ovl02_draw_sprite_clipped(
                    ovl02_main_surface, 65, px, py,
                    ovl02_ds_083e_word, ovl02_ds_0840_word);
            }

            if (cargo_id >= 0) {
                int16_t w_sprite = ovl02_get_colonist_sprite(worker);
                ovl02_render_colonist_sprite(w_sprite, (int16_t)(px + 12), (int16_t)(py + 6), 3);
            }

            if (ovl02_ds_0b98_word == 0) {
                int16_t tile_worker = (int16_t)ovl02_get_colony_field_70(tx, ty);
                if (production_query_colonist_slot == tile_worker &&
                    (mouse_previous_buttons == 0 || ovl02_panel_mode != 0)) {
                    ovl02_draw_rect_outline(
                        px, py, (int16_t)(px + 23), 10, (int16_t)(py + 23),
                        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
                }

                if (((ovl02_ds_0334_word != 0 || mouse_previous_buttons != 0) && ovl02_ds_032e_word == 0) ||
                    (mouse_previous_buttons != 0 && ovl02_panel_mode == 0 &&
                     (uint8_t)ovl02_get_colony_field_70(ovl02_ds_0330_word, ovl02_ds_0332_word) ==
                         (uint8_t)ovl02_ds_8d7e_word)) {
                    if (tx == ovl02_ds_0330_word && ty == ovl02_ds_0332_word) {
                        ovl02_draw_rect_outline(
                            px, py, (int16_t)(px + 23), 15, (int16_t)(py + 23),
                            screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
                    }
                }
            }
        }
    }

    ovl02_ds_0070_word = 0;
    if (flush_screen != 0) {
        ovl02_flush_screen_rect(200, 8, 200, 8, 120, 120);
    }
    return 0;
}

/* 13. ovl02_format_colony_status_text (0x0FCE) */
int16_t ovl02_format_colony_status_text(int16_t flush_flag) {
    struct Colony *col = ovl02_current_colony;
    uint8_t text_buf[80];
    int16_t show_ai_debug = 0;

    if (col->nation >= 4 || ovl02_player_get_control((int16_t)col->nation) != 0) {
        if (ovl02_ds_0b98_word == 0 && ovl02_ds_0828_byte == 0) {
            show_ai_debug = 1;
        }
    }

    if (show_ai_debug != 0) {
        int16_t continent;
        int16_t i;

        text_buf[0] = 0;
        append_padded_int_to_buf(text_buf, (int16_t)ovl02_colony_get_field_1b(col));
        ovl02_append_space(text_buf);

        for (i = 0; i < 4; ++i) {
            if (i == 1) {
                int16_t cargo_idx = (int16_t)ovl02_colony_get_ai_slot(col, 1);
                ovl02_append_res_string(text_buf, ovl02_cargo_name_res[cargo_idx]);
            } else {
                append_int_to_buf(text_buf, (int16_t)ovl02_colony_get_ai_slot(col, i));
            }
            ovl02_append_space(text_buf);
        }

        ovl02_append_res_string(text_buf, ovl02_word_2e38);
        ovl02_append_space(text_buf);
        continent = ovl02_find_colony_continent((int16_t)col->x, (int16_t)col->y);
        append_int_to_buf(text_buf, continent);
        ovl02_append_colon(text_buf);
        append_int_to_buf(text_buf, (int16_t)ovl02_nation_region_table[col->nation][continent]);
    } else {
        crt_strcpy(text_buf, col->name);
        ovl02_append_comma_space(text_buf);
        ovl02_append_space(text_buf);
        ovl02_append_res_string(text_buf, ovl02_season_name_res[autumn]);
        ovl02_append_dash(text_buf);
        append_int_to_buf(text_buf, ovl02_game_year);
        ovl02_append_comma_space(text_buf);
    }

    crt_far_strcat(text_buf, ovl02_find_nth_string(ovl02_word_93a0));
    ovl02_append_space(text_buf);
    ovl02_append_nation_name((int16_t)col->nation, text_buf);
    return ovl02_render_header_bar(flush_flag, text_buf);
}

/* 14. ovl02_draw_colony_owner_list (0x11B2) */
int16_t ovl02_draw_colony_owner_list(int16_t x, int16_t y, int16_t count) {
    struct Colony *col = ovl02_current_colony;
    int16_t drawn = 0;
    int16_t out_a = 0;
    int16_t out_b = 0;
    int16_t step;
    int16_t unit_id;

    step = ovl02_calc_layout_spacing(
        0x67, count, count, &x, y,
        (int16_t)ovl02_ds_024b_byte, (int16_t)ovl02_ds_024b_byte,
        &out_a, &out_b, 2);

    unit_id = ovl02_find_unit_at_tile((int16_t)col->x, (int16_t)col->y);
    while (unit_id >= 0) {
        if (ovl02_colony_owner_is_alive(unit_id) != 0) {
            ++drawn;
            if (drawn <= (int16_t)census_alive_count) {
                int16_t rank;
                int16_t sprite_id;
                int16_t selected_slot;

                (void)ovl02_get_colony_owner_status(unit_id);
                rank = ovl02_find_colony_by_rank(unit_id);
                sprite_id = ovl02_get_colonist_sprite(rank);
                ovl02_render_colonist_sprite(sprite_id, x, y, 7);

                if (mouse_previous_buttons != 0 && ovl02_panel_mode == 0) {
                    selected_slot = ovl02_ds_8d7e_word;
                } else {
                    selected_slot = production_query_colonist_slot;
                }
                if (selected_slot == rank) {
                    int16_t sw = ovl02_sprite_width(sprite_id);
                    int16_t sh = ovl02_sprite_height(sprite_id);
                    ovl02_draw_rect_outline(
                        (int16_t)(x - 1), (int16_t)(y + 1),
                        (int16_t)(x + sw + 2), 10, (int16_t)(y + sh),
                        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
                }
                x = (int16_t)(x + step);
            }
        }
        unit_id = ovl02_get_unit_next_link(unit_id);
    }

    return 0;
}

/* 15. ovl02_draw_colony_occupation_list (0x12CC) */
int16_t ovl02_draw_colony_occupation_list(int16_t occupation, int16_t x, int16_t y, int16_t zone) {
    struct Colony *col = ovl02_current_colony;
    int16_t occ_count = ovl02_count_colonists_by_occ(occupation);
    int16_t span = (int16_t)ovl02_zone_worker_span[zone];
    int16_t out_a = 0;
    int16_t out_b = 0;
    int16_t step;
    int16_t rank;

    step = ovl02_calc_layout_spacing(
        (int16_t)(occupation + 82), occ_count, occ_count,
        &x, y, span, span, &out_a, &out_b, 2);

    for (rank = 0; rank < (int8_t)col->population; ++rank) {
        int16_t sprite_id;
        int16_t selected_slot;

        if (ovl02_get_colony_status_at_rank(rank) != occupation) {
            continue;
        }
        sprite_id = ovl02_get_colonist_sprite(rank);
        ovl02_render_colonist_sprite(sprite_id, x, (int16_t)(y + 1), 7);

        if (mouse_previous_buttons != 0 && ovl02_panel_mode == 0) {
            selected_slot = ovl02_ds_8d7e_word;
        } else {
            selected_slot = production_query_colonist_slot;
        }
        if (selected_slot == rank) {
            int16_t sw = ovl02_sprite_width(sprite_id);
            int16_t sh = ovl02_sprite_height(sprite_id);
            ovl02_draw_rect_outline(
                (int16_t)(x - 1), (int16_t)(y + 2),
                (int16_t)(x + sw + 2), 10, (int16_t)(y + sh + 1),
                screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
        }
        x = (int16_t)(x + step);
    }

    return 0;
}

/* 16. ovl02_count_visible_colony_owners (0x13C2) */
int16_t ovl02_count_visible_colony_owners(
    int16_t building_id,
    int16_t *cargo_out,
    int16_t *sprite_out,
    int16_t *flag_out)
{
    int16_t cargo_id = -1;
    int16_t yield = 0;
    int16_t sprite_id = 0;
    int16_t extra_flag = 0;
    int16_t occ;

    if (building_id == 19 || building_id == 20) {
        yield = (int16_t)planning_bonus_accumulator;
        sprite_id = 63;
    } else if (building_id == 17) {
        yield = prod_delta_table[8];
        sprite_id = 31;
    } else {
        occ = ovl02_get_building_occ(building_id);
        if (occ >= 0 && ovl02_count_building_slots(building_id) >= 0) {
            switch (occ) {
                case 9:
                case 10:
                case 11:
                case 12:
                case 14:
                case 15:
                    cargo_id = occ;
                    sprite_id = (int16_t)(occ + 23);
                    break;
                case 13:
                    cargo_id = 16;
                    sprite_id = 55;
                    break;
                case 16:
                    cargo_id = 17;
                    sprite_id = 57;
                    break;
                case 17:
                    cargo_id = 18;
                    sprite_id = 63;
                    break;
                default:
                    break;
            }
            if (cargo_id > 0) {
                yield = prod_delta_table[cargo_id];
            }
            if (occ == 17) {
                yield = (int16_t)(yield - (int16_t)planning_bonus_accumulator);
            }
        }
    }

    if (cargo_out != NULL) {
        *cargo_out = cargo_id;
    }
    if (sprite_out != NULL) {
        *sprite_out = sprite_id;
    }
    if (flag_out != NULL) {
        *flag_out = extra_flag;
    }
    return yield;
}

/* 17. ovl02_draw_colony_owner_scroll_list (0x14D4) */
int16_t ovl02_draw_colony_owner_scroll_list(int16_t building_id, int16_t x, int16_t y, int16_t zone) {
    struct Colony *col = ovl02_current_colony;
    int16_t y_offset = 0;
    int16_t sprite_id = (int16_t)(building_id + 1);
    int16_t occ;
    int16_t tier_value = 0;

    ovl02_ds_0070_word = (int16_t)ovl02_colony_option;

    if (building_id == 0 && ovl02_get_colony_flag_bit_cur(0) == 0) {
        sprite_id = 17;
    }
    if (building_id == 15 || building_id == 17) {
        if (ovl02_get_colony_flag_bit_cur(15) != 0) {
            if (ovl02_get_colony_flag_bit_cur(17) != 0) {
                sprite_id = 48;
            }
        } else {
            sprite_id = 47;
        }
    }

    ovl02_draw_sprite_clipped(
        ovl02_main_surface, sprite_id, x, y,
        ovl02_ds_0842_word, ovl02_ds_0844_word);

    occ = ovl02_get_building_occ(building_id);
    if (building_id == 15 && ovl02_get_colony_flag_bit_cur(17) != 0) {
        building_id = 17;
    }

    if (occ >= 0 || building_id == 19 || building_id == 20 || building_id == 17) {
        int16_t slot_count = ovl02_count_building_slots(building_id);
        int16_t cargo_out = 0;
        int16_t prod_sprite = 0;
        int16_t prod_flag = 0;
        int16_t prod_yield = ovl02_count_visible_colony_owners(
            building_id, &cargo_out, &prod_sprite, &prod_flag);

        if (building_id == 17) {
            y_offset = 9;
        }
        if (prod_yield != 0) {
            int16_t span = (int16_t)ovl02_zone_prod_span[zone];
            ovl02_draw_icon_row(
                prod_sprite, prod_yield, prod_yield,
                (int16_t)(x + (int16_t)ovl02_zone_prod_x[zone]),
                (int16_t)(y + (int16_t)ovl02_zone_prod_y[zone] + y_offset),
                span, span, prod_flag, 0);
        }

        if (slot_count > 0) {
            (void)ovl02_follow_chain_to_end(building_id);
            ovl02_draw_colony_occupation_list(
                occ,
                (int16_t)(x + (int16_t)ovl02_zone_worker_x[zone]),
                (int16_t)(y + (int16_t)ovl02_zone_worker_y[zone]),
                zone);
        } else if (slot_count < 0 && ovl02_follow_chain_to_end(building_id) == 0) {
            ovl02_draw_colony_owner_list(
                (int16_t)(x + (int16_t)ovl02_zone_worker_x[zone]),
                (int16_t)(y + (int16_t)ovl02_zone_worker_y[zone]),
                (int16_t)(-slot_count));
        }
    }

    if (building_id == 17 && ovl02_get_colony_flag_bit_cur(15) != 0) {
        building_id = 15;
    }
    if (building_id == 15) {
        tier_value = (int16_t)col->storage_capacity_tier;
    }
    if (building_id == 30) {
        tier_value = (int16_t)ovl02_colony_get_field_96(col);
    }

    if (tier_value > 1) {
        uint8_t num_buf[80];
        crt_format_word_into_buffer(tier_value, num_buf, 10);
        ovl02_draw_colored_text(
            num_buf,
            (int16_t)(x + ((int16_t)ovl02_zone_width[zone] >> 1) - 1),
            (int16_t)(y + ((int16_t)ovl02_zone_height[zone] >> 1) - 3),
            15);
    }

    ovl02_ds_0070_word = 0;
    return 0;
}

/* 18. ovl02_draw_colony_sprite (0x16F2) */
int16_t ovl02_draw_colony_sprite(int16_t x, int16_t y, int16_t zone) {
    int16_t sprite_id = (int16_t)ovl02_empty_zone_sprite[zone];
    if (sprite_id != 0) {
        ovl02_draw_sprite_clipped(
            ovl02_main_surface, sprite_id, x, y,
            ovl02_ds_0842_word, ovl02_ds_0844_word);
    }
    return 0;
}

/* 19. ovl02_draw_colony_tile_panel (0x171C) */
int16_t ovl02_draw_colony_tile_panel(int16_t flush_screen) {
    int16_t slot;

    ovl02_draw_rect_outline(
        -1, 7, 199, 0, 128,
        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    ovl02_blit_tile_overlay_a(ovl02_main_surface, 0, 8, 199, 120, 7);

    for (slot = 0; slot < 15; ++slot) {
        int16_t sx = ovl02_building_slot_xy[slot * 2];
        int16_t sy = (int16_t)(ovl02_building_slot_xy[slot * 2 + 1] + 8);
        int16_t zone = (int16_t)ovl02_slot_zone[slot];
        int16_t building_id = (int16_t)cargo_building_map[slot];

        if (building_id < 0) {
            ovl02_draw_colony_sprite(sx, sy, zone);
        } else {
            ovl02_draw_colony_owner_scroll_list(building_id, sx, sy, zone);
        }
    }

    if (flush_screen != 0) {
        ovl02_flush_screen_rect(0, 8, 0, 8, 199, 120);
    }
    return 0;
}

/* 20. ovl02_populate_colony_display_list (0x17D0) */
int16_t ovl02_populate_colony_display_list(int16_t flush_screen) {
    struct Colony *col = ovl02_current_colony;
    int16_t total_people = (int16_t)((int8_t)col->population + (int16_t)census_alive_count);
    int16_t total_width = 0;
    int16_t extra_gap;
    int16_t cur_x = 1;
    int16_t cur_y = 143;
    int16_t debt = 0;
    int16_t i;
    int16_t rebel_pct;
    int16_t tory_pct;
    int16_t tory_count;
    int16_t rebel_count;
    int16_t threshold;
    int16_t text_color;

    ovl02_blit_colony_rectangle(0, 130, 120, 48);

    for (i = 0; i < total_people; ++i) {
        int16_t sprite_id;
        (void)ovl02_get_colony_status_at_rank(i);
        sprite_id = ovl02_get_colonist_sprite(i);
        total_width = (int16_t)(total_width + ovl02_sprite_width(sprite_id));
    }

    ovl02_ds_a890_byte = 2;
    extra_gap = (census_alive_count != 0) ? 4 : 0;
    while ((int16_t)ovl02_ds_a890_byte * (total_people - 1) + extra_gap + total_width >= 96) {
        --ovl02_ds_a890_byte;
    }

    ++cur_x;
    --cur_y;

    for (i = 0; i < total_people; ++i) {
        int16_t sprite_id;
        int16_t step;

        (void)ovl02_get_colony_status_at_rank(i);
        sprite_id = ovl02_get_colonist_sprite(i);
        ovl02_draw_sprite_clipped(
            ovl02_main_surface, sprite_id, cur_x, cur_y,
            ovl02_ds_083e_word, ovl02_ds_0840_word);

        if (ovl02_ds_0b98_word == 0) {
            if (production_query_colonist_slot == i) {
                int16_t box_color = (ovl02_ds_032e_word == 1 && mouse_previous_buttons == 0) ? 15 : 10;
                if (!((ovl02_ds_032e_word == 1 && ovl02_ds_0334_word == 0 && mouse_any_event == 0) ||
                      (mouse_previous_buttons != 0 && ovl02_panel_mode == 0))) {
                    int16_t sw = ovl02_sprite_width(sprite_id);
                    int16_t sh = ovl02_sprite_height(sprite_id);
                    ovl02_draw_rect_outline(
                        (int16_t)(cur_x - 1), (int16_t)(cur_y + 1),
                        (int16_t)(cur_x + sw), box_color, (int16_t)(cur_y + sh),
                        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
                }
            }

            if (ovl02_ds_8d7e_word == i && mouse_previous_buttons != 0 &&
                ovl02_ds_032e_word == 1 && ovl02_panel_mode == 0) {
                int16_t sw = ovl02_sprite_width(sprite_id);
                int16_t sh = ovl02_sprite_height(sprite_id);
                ovl02_draw_rect_outline(
                    (int16_t)(cur_x - 1), (int16_t)(cur_y + 1),
                    (int16_t)(cur_x + sw), 15, (int16_t)(cur_y + sh),
                    screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
            }
        }

        step = (int16_t)((int16_t)ovl02_ds_a890_byte + ovl02_sprite_width(sprite_id));
        if (step < 1) {
            debt = (int16_t)(debt + (1 - step));
            step = 1;
        }
        while (step > 1 && debt > 0) {
            --step;
            --debt;
        }
        cur_x = (int16_t)(cur_x + step);
        if (i == (int8_t)col->population - 1) {
            cur_x = (int16_t)(cur_x + 4);
        }
    }

    /* Food, crosses, and liberty bells summary row */
    ovl02_ds_0070_word = (int16_t)ovl02_colony_option;
    cur_y = 163;
    ovl02_clear_display_list();
    if (overflow_table[0] == 0) {
        int16_t fish = (int16_t)field_fishing_yield;
        int16_t fish_consumed = (fish > cap_table[0]) ? cap_table[0] : fish;
        int16_t fish_left = (int16_t)(fish - fish_consumed);
        int16_t surplus;
        if (fish_left < 0) {
            fish_left = 0;
        }
        append_display_entry(0x4017, (uint16_t)(cap_table[0] - fish_consumed), (uint16_t)cap_table[0]);
        surplus = (int16_t)(prod_delta_table[0] - cap_table[0]);
        append_display_entry(0x4017, (uint16_t)(surplus - fish_left), (uint16_t)surplus);
    } else {
        append_display_entry(0x4017, (uint16_t)(prod_delta_table[0] - (int16_t)field_fishing_yield), (uint16_t)prod_delta_table[0]);
        append_display_entry(0x8017, 0, (uint16_t)overflow_table[0]);
    }

    if (prod_delta_table[17] != 0) {
        append_display_entry(57, 0, (uint16_t)prod_delta_table[17]);
    }
    if (prod_delta_table[18] != 0) {
        append_display_entry(63, 0, (uint16_t)prod_delta_table[18]);
    }
    ovl02_render_display_row(2, cur_y, 118, 4);

    /* Rebel / Tory percentage readout */
    rebel_pct = calc_colony_rebel_percent();
    tory_pct = (int16_t)(100 - rebel_pct);
    tory_count = (int16_t)((tory_pct * (int8_t)col->population + 50) / 100);
    rebel_count = (int16_t)((int8_t)col->population - tory_count);
    cur_y = 132;

    threshold = (int16_t)(10 - (int16_t)difficulty);
    if (col->nation >= 4 || ovl02_player_get_control((int16_t)col->nation) != 0) {
        threshold = 50;
    }

    text_color = 15;
    if (tory_count >= threshold) {
        text_color = 4;
    }
    if (tory_count >= (threshold << 1)) {
        text_color = 12;
    }

    if (rebel_pct != 0) {
        uint8_t num_buf[80];
        int16_t label_x;

        ovl02_draw_sprite_clipped(
            ovl02_main_surface, 0x7C, 2, cur_y,
            ovl02_ds_083e_word, ovl02_ds_0840_word);
        label_x = (int16_t)(ovl02_sprite_width(0x7C) + 2);
        crt_format_word_into_buffer(rebel_pct, num_buf, 10);
        ovl02_append_percent(num_buf);
        ovl02_append_space(num_buf);
        ovl02_append_lparen(num_buf);
        append_int_to_buf(num_buf, rebel_count);
        ovl02_append_rparen(num_buf);
        ovl02_draw_colored_text(num_buf, label_x, (int16_t)(cur_y + 1), text_color);
    }

    if (tory_pct != 0) {
        uint8_t num_buf[80];
        int16_t flag_x;
        int16_t text_w;

        crt_format_word_into_buffer(tory_pct, num_buf, 10);
        ovl02_append_percent(num_buf);
        ovl02_append_space(num_buf);
        ovl02_append_lparen(num_buf);
        append_int_to_buf(num_buf, tory_count);
        ovl02_append_rparen(num_buf);

        flag_x = (int16_t)(117 - ovl02_sprite_width(0x7D));
        text_w = ovl02_calc_string_width(0, num_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word);
        ovl02_draw_colored_text(num_buf, (int16_t)(flag_x - text_w), (int16_t)(cur_y + 1), text_color);
        ovl02_draw_sprite_clipped(
            ovl02_main_surface, 0x7D, flag_x, cur_y,
            ovl02_ds_083e_word, ovl02_ds_0840_word);
    }

    ovl02_ds_0070_word = 0;
    if (flush_screen != 0) {
        ovl02_flush_screen_rect(0, 130, 0, 130, 120, 48);
    }
    return 0;
}

/* ============================================================================
 * Functions 21–47: Build/stock panels, census timers, and worker assignment UI
 * ============================================================================ */

/* 21. ovl02_render_colony_display_list (0x1CCE) */
int16_t ovl02_render_colony_display_list(void) {
    int16_t row_y = 134;
    int16_t i;

    ovl02_ds_0070_word = (int16_t)ovl02_colony_option;

    /* Row 1: raw goods (excluding food=0 and lumber=5) */
    ovl02_clear_display_list();
    for (i = 0; i <= 7; ++i) {
        if (prod_delta_table[i] != 0 && i != 5 && i != 0) {
            append_display_entry(
                (uint16_t)(i + 23),
                (uint16_t)cap_table[i],
                (uint16_t)(prod_delta_table[i] + cap_table[i]));
        }
    }
    ovl02_render_display_row(213, row_y, 89, 2);
    row_y = (int16_t)(row_y + 14);

    /* Row 2: manufactured goods (8..15) */
    ovl02_clear_display_list();
    for (i = 8; i <= 15; ++i) {
        int16_t deficit = 0;
        if (profession_cargo_map[i] >= 0) {
            deficit = unit_prod_table[(uint8_t)profession_cargo_map[i]];
        }
        if (prod_delta_table[i] != 0 || deficit != 0) {
            int16_t total = prod_delta_table[i];
            if (total < deficit) {
                total = deficit;
            }
            append_display_entry((uint16_t)(i + 23), (uint16_t)deficit, (uint16_t)total);
        }
    }
    ovl02_render_display_row(213, row_y, 89, 2);
    row_y = (int16_t)(row_y + 14);

    /* Row 3: lumber (cargo 5) and hammers (slot 16) */
    ovl02_clear_display_list();
    if ((uint16_t)cap_table[5] < (uint16_t)prod_delta_table[5]) {
        if (cap_table[5] != 0) {
            append_display_entry(28, 0, (uint16_t)cap_table[5]);
        }
        append_display_entry(28, 0, (uint16_t)(prod_delta_table[5] - cap_table[5]));
    } else {
        if (prod_delta_table[5] != 0) {
            append_display_entry(28, 0, (uint16_t)prod_delta_table[5]);
        }
        if (overflow_table[5] != 0) {
            append_display_entry(0x801C, 0, (uint16_t)overflow_table[5]);
        }
    }

    if (prod_delta_table[16] != unit_prod_table[5]) {
        append_display_entry(55, 0, (uint16_t)(prod_delta_table[16] - unit_prod_table[5]));
    }
    if (unit_prod_table[5] != 0) {
        append_display_entry(0x8037, 0, (uint16_t)unit_prod_table[5]);
    }
    ovl02_render_display_row(213, row_y, 89, 4);

    ovl02_ds_0070_word = 0;
    return 0;
}

/* 22. ovl02_format_build_item_detail (0x1E46) */
int16_t ovl02_format_build_item_detail(void) {
    struct Colony *col = ovl02_current_colony;
    uint8_t title_buf[80];
    int16_t tools_needed = 0;
    int16_t row_y = 158;
    int16_t draw_x = 213;
    int16_t x_step = 18;
    int16_t per_row = 5;
    int16_t icon_w = 16;
    int16_t icon_h = 16;
    int16_t col_idx = 0;
    int16_t row_idx = 0;
    int16_t unit_num = 0;
    int16_t y_adj = 0;
    int16_t unit_id;

    if (ovl02_ds_0b98_word != 0) {
        uint8_t *name_ptr;
        title_buf[0] = 0;
        (void)ovl02_get_build_cost((int16_t)(int8_t)col->building_in_production, &tools_needed);
        name_ptr = ovl02_get_build_name((int16_t)(int8_t)col->building_in_production);
        if (name_ptr != NULL) {
            crt_far_strcat(title_buf, name_ptr);
        }
        ovl02_draw_centered_text(title_buf, 211, 91, 132, 57);
    } else {
        ovl02_draw_centered_text(ovl02_find_nth_string(ovl02_word_939a), 211, 91, 132, 57);
    }

    unit_id = ovl02_find_unit_at_tile((int16_t)col->x, (int16_t)col->y);
    while (unit_id >= 0) {
        uint8_t u_type = ovl02_unit_get_type(unit_id);
        if (ovl02_unit_type_get_cargo_cap(u_type) == 0) {
            int16_t cur_y = row_y;
            if (row_idx == 0) {
                ovl02_render_unit_tile(unit_id, draw_x, cur_y, 0, 16, 100);
            } else {
                int16_t spr = ovl02_get_unit_cargo_sprite(unit_id);
                ovl02_draw_sprite_scaled(
                    ovl02_main_surface, spr,
                    (int16_t)(draw_x + (icon_w >> 1)), (int16_t)(cur_y + icon_h - 1),
                    35, ovl02_ds_083e_word, ovl02_ds_0840_word);
            }

            if (unit_num == (int16_t)census_threshold && ovl02_ds_0b98_word == 0) {
                int16_t border_color = 10;
                if (mouse_previous_buttons != 0 && ovl02_panel_mode == 4) {
                    border_color = 15;
                }
                if (ovl02_ds_032e_word == 3 && ovl02_ds_0334_word != 0) {
                    border_color = 15;
                }
                ovl02_draw_rect_outline(
                    (int16_t)(draw_x - 1), (int16_t)(row_y - y_adj - 1),
                    (int16_t)(draw_x + icon_w), border_color, (int16_t)(row_y + icon_h),
                    screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
            }

            draw_x = (int16_t)(draw_x + x_step);
            ++col_idx;
            if (col_idx >= per_row) {
                col_idx = 0;
                ++row_idx;
                if (row_idx >= 3) {
                    break;
                }
                row_y = (row_idx == 1) ? 152 : 144;
                draw_x = 213;
                per_row = 17;
                icon_w = 3;
                x_step = 5;
                icon_h = 5;
                y_adj = 1;
            }
            ++unit_num;
        }
        unit_id = ovl02_get_unit_next_link(unit_id);
    }

    return 0;
}

/* 23. ovl02_lookup_colony_text (0x2054) */
int16_t ovl02_lookup_colony_text(int16_t text_id, int16_t *width_out, int16_t *height_out) {
    int16_t str_w = ovl02_measure_str_089e(ovl02_find_nth_string((uint16_t)text_id));
    int16_t font_h = (int16_t)((int16_t)ovl02_font_line_height() - 1);

    *width_out = (int16_t)(str_w + 6);
    *height_out = (int16_t)(font_h + 4);
    return (int16_t)(font_h + 4);
}

/* 24. ovl02_draw_colony_text_grid (0x208C) */
int16_t ovl02_draw_colony_text_grid(int16_t text_id, int16_t x, int16_t y, int16_t flags) {
    int16_t w = 0;
    int16_t h = 0;
    uint8_t text_color;
    int16_t fill_color;
    uint8_t hi_color;
    uint8_t lo_color;

    if ((flags & 1) == 0) {
        text_color = 15;
        fill_color = -1;
        hi_color = 0x39;
        lo_color = 0x30;
    } else {
        text_color = 0;
        fill_color = 15;
        hi_color = 0x30;
        lo_color = 0x39;
    }

    ovl02_lookup_colony_text(text_id, &w, &h);

    ovl02_draw_hline(x, (int16_t)(x + w - 1), (int16_t)(y + h - 1), (int16_t)lo_color, ovl02_main_surface);
    ovl02_draw_vline((int16_t)(x + w - 1), y, (int16_t)(y + h - 1), (int16_t)lo_color, ovl02_main_surface);
    ovl02_draw_hline(x, (int16_t)(x + w - 1), y, (int16_t)hi_color, ovl02_main_surface);
    ovl02_draw_vline(x, y, (int16_t)(y + h - 1), (int16_t)hi_color, ovl02_main_surface);

    if (fill_color >= 0) {
        ovl02_fill_rect_solid(
            (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(w - 2), fill_color, (int16_t)(h - 2),
            screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    }

    ovl02_draw_colored_text(
        ovl02_find_nth_string((uint16_t)text_id),
        (int16_t)(x + 3), (int16_t)(y + 2), (int16_t)text_color);
    return 0;
}

/* 25. ovl02_routine_21da (0x21DA) */
int16_t ovl02_routine_21da(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t hovered = -1;

    if (mouse_previous_buttons != 0 && ovl02_panel_mode == 4) {
        hovered = ovl02_ds_0342_word;
    }

    ovl02_blit_colony_rectangle(216, 138, 30, 9);
    ovl02_blit_colony_rectangle(270, 138, 30, 9);

    if ((int8_t)col->building_in_production >= 0) {
        ovl02_draw_colony_text_grid((int16_t)ovl02_word_93a2, 216, 138, (hovered == 0) ? 1 : 0);
    }
    ovl02_draw_colony_text_grid((int16_t)ovl02_word_93a4, 270, 138, (hovered == 1) ? 1 : 0);
    return 0;
}

/* 26. ovl02_refresh_colony_panel_image (0x2262) */
int16_t ovl02_refresh_colony_panel_image(void) {
    int16_t btn_flags;

    if (mouse_previous_buttons != 0 && ovl02_panel_mode == 4) {
        return 0;
    }

    ovl02_blit_colony_rectangle(270, 138, 30, 9);
    btn_flags = (int16_t)(((ovl02_ds_0334_word == 0) ? 1 : 0) | 2);
    ovl02_draw_colony_text_grid((int16_t)ovl02_word_93a4, 270, 138, btn_flags);
    ovl02_flush_screen_rect(270, 138, 270, 138, 30, 9);
    return 0;
}

/* 27. ovl02_render_build_item_detail (0x22B6) */
int16_t ovl02_render_build_item_detail(void) {
    struct Colony *col = ovl02_current_colony;
    uint8_t text_buf[80];
    int16_t tools_needed = 0;
    int16_t hammer_cost;
    uint8_t *name_ptr;
    int16_t hammer_w;
    int16_t row_h;
    int16_t max_per_row;
    int16_t per_row;
    int16_t num_rows;
    int16_t hammers_left;
    int16_t draw_y;
    int16_t row;

    text_buf[0] = 0;
    hammer_cost = ovl02_get_build_cost((int16_t)(int8_t)col->building_in_production, &tools_needed);
    name_ptr = ovl02_get_build_name((int16_t)(int8_t)col->building_in_production);
    if (name_ptr != NULL) {
        crt_far_strcat(text_buf, name_ptr);
    }

    ovl02_draw_centered_text(text_buf, 211, 91, 132, 57);
    ovl02_routine_21da();

    hammer_w = ovl02_sprite_width(55);
    max_per_row = (int16_t)(90 / (hammer_w + 1));
    row_h = (int16_t)(ovl02_sprite_height(55) >> 1);
    per_row = max_per_row;
    num_rows = (int16_t)(((hammer_cost - 1) / max_per_row) + 1);
    if (num_rows > 4) {
        num_rows = 4;
        per_row = (int16_t)(((hammer_cost - 1) / 4) + 1);
    }

    hammers_left = col->hammers;
    draw_y = 146;
    for (row = 0; row < num_rows; ++row) {
        int16_t row_filled = (hammers_left > per_row) ? per_row : hammers_left;
        ovl02_draw_icon_row(55, row_filled, per_row, 212, draw_y, 89, 0, 0, 1);
        hammers_left = (int16_t)(hammers_left - row_filled);
        draw_y = (int16_t)(draw_y + row_h);
    }

    if (tools_needed != 0) {
        int16_t color;
        text_buf[0] = 0;
        ovl02_append_lparen(text_buf);
        ovl02_append_res_string(text_buf, ovl02_word_2e10);
        ovl02_append_space(text_buf);
        append_int_to_buf(text_buf, tools_needed);
        ovl02_append_space(text_buf);
        ovl02_append_res_string(text_buf, ovl02_word_97dc);
        ovl02_append_rparen(text_buf);

        color = (col->stock[14] >= tools_needed) ? 7 : 15;
        ovl02_draw_centered_text(text_buf, 211, 91, 170, color);
    }

    return 0;
}

/* 28. ovl02_get_colony_slot_rectangle (0x2484) */
int16_t ovl02_get_colony_slot_rectangle(
    int16_t index,
    int16_t *x_out,
    int16_t *y_out,
    int16_t *width_out,
    int16_t *height_out)
{
    int16_t x_position = (int16_t)(index * 12 + 127);
    *x_out = x_position;
    *y_out = 165;
    *width_out = 10;
    *height_out = 22;
    return x_position;
}

/* 29. ovl02_draw_colony_build_and_units (0x24B2) */
int16_t ovl02_draw_colony_build_and_units(int16_t flush_screen) {
    int16_t i;

    ovl02_blit_colony_rectangle(121, 130, 84, 48);

    if (scored_unit_count == 0) {
        ovl02_draw_centered_text(ovl02_find_nth_string(ovl02_word_2dd0), 121, 84, 132, 57);
        for (i = 0; i < 6; ++i) {
            int16_t sx = 0, sy = 0, sw = 0, sh = 0;
            ovl02_get_colony_slot_rectangle(i, &sx, &sy, &sw, &sh);
            ovl02_draw_sprite_clipped(
                ovl02_main_surface, 0x7B, sx, sy,
                ovl02_ds_083e_word, ovl02_ds_0840_word);
        }
    } else {
        uint8_t header_buf[80];
        int16_t selected_unit;
        int16_t row_y = 147;
        int16_t draw_x = 130;
        int16_t per_row = 4;
        int16_t icon_w = 16;
        int16_t icon_h = 16;
        int16_t col_idx = 0;
        int16_t row_idx = 0;
        int16_t ship_idx;

        header_buf[0] = 0;
        ovl02_append_res_string(header_buf, ovl02_word_2de8);
        ovl02_append_colon(header_buf);

        selected_unit = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
        crt_far_strcat(
            header_buf,
            ovl02_find_nth_string((uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(selected_unit))));
        ovl02_draw_centered_text(header_buf, 121, 84, 132, 57);

        for (ship_idx = 0; ship_idx < scored_unit_count; ++ship_idx) {
            int16_t u = ovl02_find_nth_ship_at_colony(ship_idx);
            int16_t cur_y = row_y;
            uint8_t u_type = ovl02_unit_get_type(u);

            if (u_type >= 13 && u_type <= 18 && row_idx == 0) {
                --cur_y;
                if (ship_idx != 0) {
                    --cur_y;
                }
            }

            if (row_idx == 0) {
                ovl02_render_unit_tile(u, draw_x, cur_y, 0, 16, 100);
            } else {
                ovl02_draw_sprite_scaled(
                    ovl02_main_surface,
                    (int16_t)ovl02_unit_type_get_icon(u_type),
                    (int16_t)(draw_x + (icon_w >> 1)),
                    (int16_t)(cur_y + icon_h - 1),
                    25, ovl02_ds_083e_word, ovl02_ds_0840_word);
            }

            if ((ship_idx == production_cache_scratch_a || ship_idx == production_cache_scratch_b) &&
                ovl02_ds_0b98_word == 0) {
                uint8_t border_color = 0;
                if (ship_idx == production_cache_scratch_a) {
                    border_color = 10;
                }
                if (mouse_previous_buttons != 0 && ovl02_panel_mode == 8 && ovl02_ds_a88b_byte == 0) {
                    border_color = 15;
                }
                if (ovl02_ds_032e_word == 2 && ovl02_ds_0334_word != 0 &&
                    ship_idx == production_cache_scratch_b) {
                    border_color = 15;
                }
                if (border_color != 0) {
                    ovl02_draw_rect_outline(
                        (int16_t)(draw_x - 1), (int16_t)(cur_y - 1),
                        (int16_t)(draw_x + icon_w), (int16_t)border_color, (int16_t)(cur_y + icon_h),
                        screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
                }
            }

            draw_x = (int16_t)(draw_x + ((row_idx == 0) ? 18 : 5));
            ++col_idx;
            if (col_idx >= per_row) {
                col_idx = 0;
                ++row_idx;
                if (row_idx > 1) {
                    break;
                }
                draw_x = 124;
                row_y = 139;
                per_row = 16;
                icon_w = 3;
                icon_h = 4;
            }
        }

        /* Draw 6 cargo hold slots for active ship */
        selected_unit = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
        for (i = 0; i < 6; ++i) {
            int16_t sx = 0, sy = 0, sw = 0, sh = 0;
            uint8_t cap = ovl02_unit_type_get_cargo_cap(ovl02_unit_get_type(selected_unit));

            ovl02_get_colony_slot_rectangle(i, &sx, &sy, &sw, &sh);
            if ((int16_t)cap <= i) {
                ovl02_draw_sprite_clipped(
                    ovl02_main_surface, 0x7B, sx, sy,
                    ovl02_ds_083e_word, ovl02_ds_0840_word);
            } else {
                int16_t cargo_type = ovl02_get_ship_cargo_type(selected_unit, i);
                int16_t cargo_qty = ovl02_get_ship_cargo_qty(selected_unit, i);
                if (cargo_type >= 0) {
                    int16_t spr = (int16_t)((cargo_qty < 100 ? 39 : 23) + cargo_type);
                    int16_t spr_w = ovl02_sprite_width(spr);
                    int16_t cx = (int16_t)(sx + ((sw - 1) >> 1) - (spr_w >> 1) + 1);
                    ovl02_draw_sprite_clipped(
                        ovl02_main_surface, spr, cx, sy,
                        ovl02_ds_083e_word, ovl02_ds_0840_word);
                }
            }
        }
    }

    if (flush_screen != 0) {
        ovl02_flush_screen_rect(121, 130, 121, 130, 84, 48);
    }
    return 0;
}

/* 30. ovl02_draw_colony_panel_image (0x284C) */
int16_t ovl02_draw_colony_panel_image(int16_t flush_screen) {
    ovl02_blit_colony_rectangle(211, 130, 91, 48);

    switch (ovl02_message_choice) {
        case 0:
            ovl02_render_colony_display_list();
            break;
        case 1:
            ovl02_format_build_item_detail();
            break;
        case 2:
            ovl02_render_build_item_detail();
            break;
        default:
            break;
    }

    if (flush_screen != 0) {
        ovl02_flush_screen_rect(211, 130, 211, 130, 91, 48);
    }
    return 0;
}

/* 31. ovl02_draw_colony_rect_outline (0x289E) */
int16_t ovl02_draw_colony_rect_outline(int16_t cargo_id, int16_t color) {
    int16_t x = (int16_t)(cargo_id * 19 + 1);
    if (ovl02_ds_0b98_word == 0) {
        ovl02_draw_rect_outline(
            (int16_t)(x - 1), 179, (int16_t)(x + 18), color, 199,
            screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
    }
    return 0;
}

/* 32. ovl02_render_colony_stock_display (0x28D6) */
int16_t ovl02_render_colony_stock_display(int16_t flush_screen) {
    struct Colony *col = ovl02_current_colony;
    int16_t slot_x = 1;
    int16_t cargo_id;

    ovl02_blit_colony_rectangle(0, 179, 320, 21);

    for (cargo_id = 0; cargo_id < 16; ++cargo_id) {
        uint8_t num_buf[80];
        uint8_t tmp_buf[20];
        int16_t spr_id = (int16_t)(cargo_id + 23);
        int16_t spr_w = ovl02_sprite_width(spr_id);
        int16_t icon_x = (int16_t)(slot_x + 9 - (spr_w >> 1));
        int16_t text_w;
        int16_t text_x;
        int16_t stock = col->stock[cargo_id];
        int16_t hundreds = (int16_t)(stock / 100);
        int16_t remainder = (int16_t)(stock % 100);
        int16_t hi_color = 0x94;
        int16_t lo_color = 61;

        ovl02_draw_sprite_clipped(
            ovl02_main_surface, spr_id, icon_x, 181,
            ovl02_ds_083e_word, ovl02_ds_0840_word);

        num_buf[0] = 0;
        crt_format_word_into_buffer(stock, tmp_buf, 10);
        crt_strcat(num_buf, tmp_buf);

        text_w = (int16_t)(ovl02_calc_string_width(0, num_buf, ovl02_ds_089e_word, ovl02_ds_08a0_word) + 1);
        text_x = (int16_t)(slot_x + 9 - (text_w >> 1));

        if (ovl02_get_colony_flag_bit_cur(18) != 0 && ovl02_get_player_flag_bit(cargo_id) != 0) {
            lo_color = 10;
        }
        if (cargo_id != 0 && stock > ovl02_get_warehouse_cap()) {
            hi_color = 12;
            lo_color = 4;
        }

        if (hundreds > 0) {
            crt_format_word_into_buffer(hundreds, num_buf, 10);
            text_x = ovl02_draw_colored_text(num_buf, (int16_t)(text_x + 1), 194, hi_color);
            num_buf[0] = 0;
            ovl02_format_number_2digits(remainder, 2, num_buf);
            ovl02_draw_colored_text(num_buf, text_x, 194, lo_color);
        } else {
            crt_format_word_into_buffer(remainder, num_buf, 10);
            ovl02_draw_colored_text(num_buf, (int16_t)(text_x + 1), 194, lo_color);
        }

        slot_x = (int16_t)(slot_x + 19);
    }

    for (cargo_id = 0; cargo_id < 16; ++cargo_id) {
        if ((int16_t)ovl02_ds_033a_byte == cargo_id) {
            ovl02_draw_colony_rect_outline(cargo_id, 10);
            if (mouse_previous_buttons != 0 && ovl02_panel_mode == 5) {
                ovl02_draw_colony_rect_outline(cargo_id, 14);
            }
            if (ovl02_ds_032e_word == 4 && ovl02_ds_0334_word != 0 && ovl02_ds_0b9d_byte == 0) {
                ovl02_draw_colony_rect_outline(cargo_id, 14);
            }
        }
    }

    ovl02_draw_colored_text(ovl02_find_nth_string(ovl02_word_2f5e), 306, 179, 15);
    if (flush_screen != 0) {
        ovl02_flush_screen_rect(0, 179, 0, 179, 320, 21);
    }
    return 0;
}

/* 33. ovl02_routine_2b2c (0x2B2C) */
int16_t ovl02_routine_2b2c(
    int16_t count,
    int16_t base_sprite,
    int16_t *width_out,
    int16_t *height_out,
    int16_t *total_height_out)
{
    int16_t w = ovl02_sprite_width(base_sprite);
    int16_t h = ovl02_sprite_height(base_sprite);
    int16_t total_h = (int16_t)((h + 2) * count - 2);

    *width_out = w;
    *height_out = h;
    *total_height_out = total_h;
    return total_h;
}

/* 34. ovl02_draw_colony_sprite_grid (0x2B66) */
int16_t ovl02_draw_colony_sprite_grid(int16_t active_idx, int16_t count, int16_t base_sprite) {
    int16_t spr_w = 0;
    int16_t spr_h = 0;
    int16_t total_h = 0;
    int16_t i;

    ovl02_routine_2b2c(count, base_sprite, &spr_w, &spr_h, &total_h);

    for (i = 0; i < count; ++i) {
        int16_t x = 303;
        int16_t y = (int16_t)(i * (spr_h + 2) + 132);

        if (i == active_idx) {
            ovl02_draw_rect_outline(
                x, y, (int16_t)(spr_w + 302), 63, (int16_t)(y + spr_h - 1),
                screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
            ovl02_draw_sprite_clipped(
                ovl02_main_surface, (int16_t)(base_sprite + i),
                (int16_t)(x + 1), (int16_t)(y + 1),
                ovl02_ds_083e_word, ovl02_ds_0840_word);
        } else {
            ovl02_draw_rect_outline(
                (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(x + spr_w), 63, (int16_t)(y + spr_h),
                screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
            ovl02_draw_sprite_clipped(
                ovl02_main_surface, (int16_t)(base_sprite + i), x, y,
                ovl02_ds_083e_word, ovl02_ds_0840_word);
        }
    }
    return 0;
}

/* 35. ovl02_draw_build_panel_image (0x2C3C) */
int16_t ovl02_draw_build_panel_image(int16_t flush_screen, int16_t use_hover) {
    ovl02_blit_colony_rectangle(303, 132, 17, 45);
    if (ovl02_ds_0b98_word == 0) {
        int16_t active = (int16_t)(use_hover != 0 ? ovl02_ds_0339_byte : ovl02_message_choice);
        ovl02_draw_colony_sprite_grid(active, 3, 68);
    }
    if (flush_screen != 0) {
        ovl02_flush_screen_rect(303, 132, 303, 132, 17, 45);
    }
    return 0;
}

/* 36. ovl02_initialize_colony_panel (0x2C92) */
int16_t ovl02_initialize_colony_panel(int16_t flush_screen) {
    ovl02_init_colony_state_full();
    ovl02_maintain_sorted_colony_nibbles();
    ovl02_render_colony_tier();
    ovl02_blit_colony_rectangle(0, 0, 320, 200);
    ovl02_format_colony_status_text(0);
    ovl02_draw_colony_work_tiles(0);
    ovl02_populate_colony_display_list(0);
    ovl02_render_colony_stock_display(0);
    ovl02_draw_build_panel_image(0, 0);
    ovl02_draw_colony_build_and_units(0);
    ovl02_draw_colony_panel_image(0);
    ovl02_draw_colony_tile_panel(0);
    if (flush_screen != 0) {
        ovl02_flush_screen_rect(0, 0, 0, 0, 320, 200);
    }
    return 0;
}

/* 37. ovl02_show_and_refresh_colony_panel (0x2D0E) */
int16_t ovl02_show_and_refresh_colony_panel(void) {
    ovl02_show_colony_dialog();
    return ovl02_initialize_colony_panel(1);
}

/* 38. ovl02_routine_2d1c (0x2D1C) */
int16_t ovl02_routine_2d1c(void) {
    struct Colony *col = ovl02_current_colony;

    ovl02_ds_0334_word = (ovl02_ds_0334_word == 0) ? 1 : 0;

    switch (ovl02_ds_032e_word) {
        case 0:
            if (ovl02_ds_0b9f_byte == 0) {
                ovl02_draw_colony_work_tiles(1);
            }
            break;
        case 1:
            ovl02_populate_colony_display_list(1);
            break;
        case 2:
            ovl02_draw_colony_build_and_units(1);
            break;
        case 3:
            ovl02_draw_colony_panel_image(1);
            break;
        case 4:
            if (ovl02_ds_0b9d_byte == 0) {
                ovl02_render_colony_stock_display(1);
            }
            break;
        default:
            break;
    }

    if (ovl02_message_choice == 2 && (col->production_bonus_flags & 0x80) != 0) {
        ovl02_refresh_colony_panel_image();
    }
    return 0;
}

/* 39. ovl02_refresh_colony_census_deadlines (0x2D90) */
int16_t ovl02_refresh_colony_census_deadlines(void) {
    ovl02_ds_0334_word = 1;
    ovl02_run_census_and_plan();
    ovl02_populate_colony_display_list(1);
    ovl02_draw_colony_tile_panel(1);
    ovl02_draw_colony_work_tiles(1);
    ovl02_draw_colony_panel_image(1);
    ovl02_draw_colony_build_and_units(1);
    ovl02_render_colony_stock_display(1);
    ovl02_format_colony_status_text(1);

    if ((ovl02_ds_5382_byte & 0x80) != 0 && (ovl02_ds_5380_byte & 0x10) == 0 &&
        (overflow_table[0] != 0 || unit_prod_table[0] != 0)) {
        ovl_23_thunk_03FE(ovl02_str_tutorial16);
        ovl02_ds_5380_byte |= 0x10;
    }

    ovl02_census_deadline_a = ovl02_get_timer_ticks() + 20U;
    ovl02_census_deadline_b = ovl02_get_timer_ticks() + 8U;
    return 0;
}

/* 40. ovl02_poll_colony_census_deadline (0x2E2A) */
int16_t ovl02_poll_colony_census_deadline(void) {
    ovl02_ds_0334_word = 1;
    ovl02_run_census_and_plan();
    ovl02_populate_colony_display_list(1);
    ovl02_draw_colony_tile_panel(1);
    ovl02_draw_colony_work_tiles(1);
    ovl02_draw_build_panel_image(1, 0);
    ovl02_draw_colony_panel_image(1);
    ovl02_draw_colony_build_and_units(1);
    ovl02_render_colony_stock_display(1);
    ovl02_format_colony_status_text(1);
    ovl02_census_deadline_a = ovl02_get_timer_ticks() + 20U;
    return 0;
}

/* 41. ovl02_show_timed_text (0x2E92) */
int16_t ovl02_show_timed_text(int16_t arg_06, int16_t arg_08, int16_t arg_0a) {
    ovl02_init_timer_deadline(arg_06, arg_08, arg_0a);
    return ovl02_render_header_bar(1, NULL);
}

/* 42. ovl02_append_indexed_message (0x2EB2) */
int16_t ovl02_append_indexed_message(int16_t message_index) {
    ovl02_append_notice_res(ovl02_indexed_msg_res[message_index]);
    return 0;
}

/* 43. ovl02_show_colony_message (0x2EC6) */
int16_t ovl02_show_colony_message(int16_t message_index, int16_t duration, int16_t flags) {
    ovl02_display_and_wait(1);
    ovl02_append_indexed_message(message_index);
    return ovl02_show_timed_text(3, duration, flags);
}

/* 44. ovl02_show_colony_indexed_notice (0x2EEA) */
int16_t ovl02_show_colony_indexed_notice(int16_t cargo_id, int16_t unused_flag, int16_t is_loading) {
    (void)unused_flag;
    ovl02_display_and_wait(1);
    ovl02_append_indexed_message(is_loading != 0 ? 15 : 16);
    ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
    return ovl02_show_timed_text(1, 0, 0);
}

/* 45. ovl02_set_colony_message_context (0x2F26) */
int16_t ovl02_set_colony_message_context(int16_t context_a, int16_t context_b) {
    ovl02_message_context_pending = 1;
    ovl02_message_context_a = context_a;
    ovl02_message_context_b = context_b;
    return context_b;
}

/* 46. ovl02_choose_colony_rank_action (0x2F3E) */
int16_t ovl02_choose_colony_rank_action(int16_t colonist_rank, int16_t target_occ) {
    struct Colony *col = ovl02_current_colony;
    int16_t failed = 1;
    int16_t old_occ = ovl02_get_colony_status_at_rank(colonist_rank);
    int16_t prof = ovl02_get_player_field_40(colonist_rank);
    int16_t display_occ = (target_occ == 23) ? 21 : target_occ;
    int16_t err = ovl02_compare_colony_status(colonist_rank, target_occ);
    uint8_t msg_buf[80];
    int16_t new_rank;

    switch (err) {
        case 1:
            ovl_23_thunk_03FE(ovl02_str_msg_0bdf);
            break;
        case 2:
            ovl_23_thunk_03FE(ovl02_str_msg_0bd5);
            break;
        case 3:
            crt_copy_far_string(ovl02_dialog_str_0, col->name);
            crt_strcpy(msg_buf, ovl02_str_msg_0bee);
            if (ovl02_nation_colony_count[col->nation] < 2 && ovl02_game_year > 1575) {
                crt_strcat(msg_buf, ovl02_str_msg_0bf6);
            }
            if (ovl02_show_status_dialog(msg_buf, 5) == 1) {
                err = 0;
            }
            break;
        case 4:
            ovl_23_thunk_0416(0, col->name);
            ovl02_show_status_dialog(ovl02_str_msg_0be9, 5);
            break;
        case 5: {
            int16_t cur_prof = ovl02_get_player_field_40(colonist_rank);
            uint16_t res_a = (cur_prof == 28) ? ovl02_word_2dc0 : ovl02_prof_table[cur_prof].base_name_resource_index;
            crt_copy_far_string(msg_buf, ovl02_find_nth_string(res_a));
            crt_strupr(msg_buf);
            crt_copy_far_string(ovl02_dialog_str_0, msg_buf);

            crt_copy_far_string(msg_buf, ovl02_find_nth_string(ovl02_prof_table[display_occ].base_name_resource_index));
            crt_strupr(msg_buf);
            crt_copy_far_string(ovl02_dialog_str_1, msg_buf);

            if (ovl02_show_status_dialog(ovl02_str_msg_0bf8, 5) == 1) {
                err = 0;
            }
            break;
        }
        case 6:
        case 14:
        case 15:
            crt_copy_far_string(msg_buf, ovl02_find_nth_string(ovl02_prof_table[display_occ].base_name_resource_index));
            crt_strupr(msg_buf);
            crt_copy_far_string(ovl02_dialog_str_0, msg_buf);
            if (err == 14) {
                crt_strcpy(msg_buf, ovl02_str_msg_0c09);
            } else if (err == 15) {
                crt_strcpy(msg_buf, ovl02_str_msg_0c11);
            } else {
                crt_strcpy(msg_buf, ovl02_str_msg_0c01);
            }
            if (ovl02_show_status_dialog(msg_buf, 5) == 1) {
                err = 0;
            }
            break;
        case 7:
            ovl02_show_status_dialog(ovl02_str_msg_0c1a, 5);
            break;
        case 8:
            ovl02_show_status_dialog(ovl02_str_msg_0c20, 5);
            break;
        case 9:
            ovl02_show_status_dialog(ovl02_str_msg_0c29, 5);
            break;
        case 10:
            ovl02_show_status_dialog(ovl02_str_msg_0c68, 5);
            break;
        case 11:
            ovl02_show_status_dialog(ovl02_str_msg_0c5f, 5);
            break;
        case 12:
            ovl02_show_status_dialog(ovl02_str_msg_0c56, 5);
            break;
        case 13:
            ovl02_show_status_dialog(ovl02_str_msg_0c74, 0);
            break;
        case 16:
            ovl02_show_status_dialog(ovl02_str_msg_0c31, 5);
            break;
        case 17: {
            int16_t cur_prof = ovl02_get_player_field_40(colonist_rank);
            ovl_23_thunk_0438(0, ovl02_prof_table[cur_prof].base_name_resource_index);
            ovl02_show_status_dialog(ovl02_str_msg_0c3b, 5);
            break;
        }
        case 18: {
            int16_t cur_prof = ovl02_get_player_field_40(colonist_rank);
            ovl_23_thunk_0438(0, ovl02_prof_table[cur_prof].base_name_resource_index);
            ovl02_show_status_dialog(ovl02_str_msg_0c47, 5);
            break;
        }
        case 19:
            break;
        case 20:
            ovl02_show_status_dialog(ovl02_str_msg_0c7c, 1);
            break;
        case 21:
            ovl02_show_status_dialog(ovl02_str_msg_0bba, 5);
            break;
        case 22:
            ovl02_show_status_dialog(ovl02_str_msg_0bc7, 5);
            break;
        default:
            break;
    }

    if (err != 0) {
        ovl02_message_context_pending = 0;
        return failed;
    }

    /* Check Indian-owned tile prompt when assigning a field tile */
    if (ovl02_message_context_pending != 0) {
        int16_t tribe = (int16_t)ovl02_tile_indian_owner[ovl02_message_context_a * 5 + ovl02_message_context_b];
        if (tribe >= 0 && (ovl02_colony_flag_byte_get(tribe, (int16_t)col->nation) & 0x40) != 0) {
            int16_t mx = (int16_t)((int16_t)col->x + ovl02_message_context_a - 2);
            int16_t my = (int16_t)((int16_t)col->y + ovl02_message_context_b - 2);
            int16_t price;
            struct Ovl23Dialog *dlg;

            ovl_23_thunk_0438(0, (uint16_t)ovl02_get_type_value_b(tribe));
            ovl_11_thunk_0D84(mx, my, -1, -1);
            ovl02_colony_set_current((int16_t)(tribe - 4));
            price = ovl_11_thunk_0D78(ovl02_ds_8d4c_word, (int16_t)col->nation, mx, my);
            ovl_23_thunk_09AE(1, (int32_t)price);
            ovl02_ds_1f5c_word = (int16_t)current_colony_id;

            dlg = ovl_23_thunk_1182(ovl02_str_game, 0, ovl02_str_indianland);
            if (dlg != NULL) {
                int16_t choice;
                if ((int32_t)price > ovl02_get_colony_treasury((int16_t)col->nation)) {
                    ovl_23_thunk_11B6(dlg, 2, 1);
                }
                choice = ovl_23_thunk_116A(dlg);
                ovl02_free_dialog(dlg);

                if (choice == 1) {
                    ovl02_message_context_pending = 0;
                    return failed;
                }
                if (choice == 2) {
                    ovl02_spend_treasury((int16_t)col->nation, (int32_t)price);
                    ovl02_colony_inc_indian_bribe_count();
                    ovl02_tile_indian_owner[ovl02_message_context_a * 5 + ovl02_message_context_b] = -1;
                    ovl02_set_colony_tile_terrain(ovl02_message_context_a, ovl02_message_context_b, 1);
                    ovl_23_thunk_119C(ovl02_str_indianbribe, (int16_t)current_colony_id);
                }
            }
        }
    }

    if (target_occ >= 9 && colonist_rank < (int8_t)col->population) {
        ovl02_clear_tile_for_cargo(colonist_rank);
    }

    new_rank = ovl02_assign_colonist_to_slot(colonist_rank, target_occ);

    if ((target_occ == 24 || target_occ == 16) && prof == target_occ) {
        decode_sound_flags(0x8024);
    }

    if ((ovl02_ds_5382_byte & 0x80) != 0 && (ovl02_ds_5387_byte & 4) == 0 &&
        (int8_t)col->population >= 3 && ovl02_get_colony_flag_bit_cur(0) == 0) {
        ovl_23_thunk_0416(0, col->name);
        ovl02_show_status_dialog(ovl02_str_tutorial7, 1);
        ovl02_ds_5387_byte |= 4;
    }

    if (old_occ >= 19) {
        ovl02_ds_034e_word = new_rank;
    } else if (target_occ >= 19) {
        ovl02_ds_034e_word = -1;
    }

    production_query_colonist_slot = new_rank;
    ovl02_ds_8d7e_word = new_rank;

    if (col->population == 0) {
        ovl02_build_refresh = 0;
    }
    failed = 0;

    ovl02_message_context_pending = 0;
    return failed;
}

/* 47. ovl02_handle_colony_worker_choices (0x348C) */
int16_t ovl02_handle_colony_worker_choices(int16_t outside_only) {
    struct Colony *col = ovl02_current_colony;
    int16_t force_outside = 0;
    int16_t has_field_tile = 0;
    int16_t keep_outside_slot = 0;
    int16_t field_tx = 0;
    int16_t field_ty = 0;
    struct Ovl23Dialog *dlg = NULL;

    for (;;) {
        int16_t can_clear_specialty = 1;
        int16_t first_occ;
        int16_t occ_span;
        int16_t orig_occ;
        int16_t orig_prof = 0;
        int16_t refunded_stock[16];
        int16_t equip_slots[6];
        uint8_t equip_cost[16];
        int16_t field_yield[9];
        int16_t best_yield[19];
        int16_t best_cargo[19];
        int16_t equip_count;
        int16_t avail_count = 0;
        int16_t preserve_mounted = 0;
        int16_t page = 0;
        int16_t num_pages = 1;
        int16_t per_page = 25;
        int16_t choice = 0;
        int16_t final_occ;
        int16_t i;

        if ((int8_t)col->population <= production_query_colonist_slot &&
            (int8_t)col->population >= 32) {
            outside_only = 1;
            force_outside = 1;
        }

        if (ovl02_unit_type_check_c(ovl02_get_player_field_40(production_query_colonist_slot)) == 0) {
            can_clear_specialty = 0;
        }

        ovl02_ds_0334_word = 0;
        ovl02_routine_2d1c();

        if (outside_only != 0) {
            first_occ = 19;
            occ_span = 6;
        } else {
            first_occ = 0;
            occ_span = 25;
        }

        orig_occ = ovl02_get_colony_status_at_rank(production_query_colonist_slot);

        for (i = 0; i < 16; ++i) {
            refunded_stock[i] = 0;
            equip_cost[i] = 0;
        }

        equip_count = ovl02_fill_production_slots(equip_slots, orig_occ);
        for (i = 0; i < equip_count; ++i) {
            if (equip_slots[i] == 14) {
                int16_t u = ovl02_find_nth_outside_unit(
                    (int16_t)(production_query_colonist_slot - (int8_t)col->population));
                refunded_stock[14] = (int16_t)(refunded_stock[14] + (int16_t)ovl02_unit_get_tools(u));
            } else if (equip_slots[i] != 0) {
                refunded_stock[equip_slots[i]] = (int16_t)(refunded_stock[equip_slots[i]] + 50);
            }
        }
        for (i = 0; i < 16; ++i) {
            col->stock[i] = (int16_t)(col->stock[i] + refunded_stock[i]);
        }

        equip_cost[14] = (uint8_t)ovl02_clamp_i16((int16_t)((col->stock[14] / 20) * 20), 20, 100);
        equip_cost[8] = 50;
        equip_cost[15] = 50;

        for (i = first_occ; i < first_occ + occ_span; ++i) {
            if (check_can_produce((enum WorkerAssignment)i) != 0 || i == orig_occ) {
                ++avail_count;
            }
        }

        if ((int8_t)col->population <= production_query_colonist_slot &&
            (orig_occ == 21 || orig_occ == 23)) {
            int16_t u = ovl02_find_nth_outside_unit(
                (int16_t)(production_query_colonist_slot - (int8_t)col->population));
            uint8_t ut = ovl02_unit_get_type(u);
            if (ut == 9 || ut == 7) {
                preserve_mounted = 1;
            }
        }

        ovl02_ds_035c_word = 1;
        if ((int8_t)col->population <= production_query_colonist_slot) {
            int16_t u = ovl02_find_nth_outside_unit(
                (int16_t)(production_query_colonist_slot - (int8_t)col->population));
            (void)ovl02_count_units_in_list(u);
        }

        if (force_outside == 0) {
            if (ovl02_find_tile_by_cargo(production_query_colonist_slot, &field_tx, &field_ty) != 0) {
                has_field_tile = 1;
                for (i = 0; i <= 8; ++i) {
                    int16_t dummy_cargo = 0;
                    production_query_colonist_slot = ovl02_assign_colonist_to_slot(production_query_colonist_slot, i);
                    field_yield[i] = ovl02_compute_field_prod(field_tx, field_ty, &dummy_cargo, 0);
                }
            }

            for (i = 0; i < 19; ++i) {
                ovl02_clear_tile_for_cargo(production_query_colonist_slot);
                production_query_colonist_slot = ovl02_assign_colonist_to_slot(production_query_colonist_slot, i);
                if (i < 9) {
                    best_cargo[i] = (i < 8) ? i : 0;
                    if (ovl02_reassign_colony_tiles(production_query_colonist_slot, i) != 0) {
                        best_yield[i] = 0;
                    } else {
                        best_yield[i] = worker_assignment_best_yield;
                    }
                } else {
                    best_yield[i] = ovl02_calc_cargo_prod_score(production_query_colonist_slot, &best_cargo[i]);
                    if (i == 17) {
                        if (ovl02_has_founding_father((int16_t)col->nation, 15) != 0) {
                            best_yield[i] = (int16_t)(best_yield[i] + (best_yield[i] >> 1));
                        }
                        if (ovl02_has_founding_father((int16_t)col->nation, 17) != 0) {
                            int16_t tax = (int16_t)ovl02_nation_get_tax_rate((int16_t)col->nation);
                            best_yield[i] = (int16_t)(best_yield[i] + (tax * best_yield[i]) / 100);
                        }
                        if (ovl02_get_colony_flag_bit_cur(20) != 0) {
                            best_yield[i] = (int16_t)(best_yield[i] << 1);
                        } else if (ovl02_get_colony_flag_bit_cur(19) != 0) {
                            best_yield[i] = (int16_t)(best_yield[i] + (best_yield[i] >> 1));
                        }
                    }
                }
            }
        }

        if (has_field_tile != 0) {
            ovl02_assign_colonist_to_tile(field_tx, field_ty, (uint8_t)production_query_colonist_slot);
        }
        if (orig_occ == 20) {
            col->stock[14] = (int16_t)(col->stock[14] - refunded_stock[14]);
            refunded_stock[14] = 0;
        }
        production_query_colonist_slot = ovl02_assign_colonist_to_slot(production_query_colonist_slot, orig_occ);

        if (avail_count > 16) {
            num_pages = 2;
            per_page = 16;
        }

        /* Paginated choice dialog loop */
        do {
            uint8_t line_buf[88];
            int16_t skip_cnt;
            int16_t cur_occ;
            int16_t rem_slots;
            int16_t header_prof;
            int16_t header_occ;
            uint32_t font_handle = ((uint32_t)ovl02_ds_08a0_word << 16) | (uint32_t)ovl02_ds_089e_word;

            dlg = ovl_23_thunk_123C(0x800, font_handle);
            if (dlg == NULL) {
                goto cleanup;
            }
            dlg->flags |= 0x01;
            dlg->choice_padding = 8;
            ovl_23_thunk_18D2(dlg, 0xBE);

            /* Build header: "<Job> <ExpertName> (<CurrentOcc>):" */
            line_buf[0] = 0;
            ovl02_append_res_string(line_buf, ovl02_word_93ae);
            header_prof = ovl02_get_player_field_40(production_query_colonist_slot);
            ovl02_append_space(line_buf);
            if (header_prof == 28) {
                header_prof = 19;
            }
            ovl02_append_res_string(line_buf, ovl02_prof_table[header_prof].expert_plural_name_resource_index);
            header_occ = ovl02_get_colony_status_at_rank(production_query_colonist_slot);
            if (header_occ != header_prof && header_occ != 19) {
                ovl02_append_lparen(line_buf);
                ovl02_append_res_string(line_buf, ovl02_prof_table[header_occ].base_name_resource_index);
                ovl02_append_rparen(line_buf);
            }
            ovl02_append_colon(line_buf);
            ovl_23_thunk_18C6(dlg, line_buf);

            skip_cnt = (int16_t)(page * per_page);
            cur_occ = first_occ;
            while (skip_cnt > 0) {
                while (check_can_produce((enum WorkerAssignment)cur_occ) == 0 && cur_occ != orig_occ) {
                    ++cur_occ;
                }
                ++cur_occ;
                --skip_cnt;
            }
            while (check_can_produce((enum WorkerAssignment)cur_occ) == 0 && cur_occ != orig_occ) {
                ++cur_occ;
            }

            if (num_pages > 1 && page > 0) {
                ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_93aa), 98);
            }
            if (can_clear_specialty != 0 && page == 0 && outside_only == 0) {
                ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_2e12), 97);
            }
            if (outside_only != 0 && page == 0 && orig_occ < first_occ) {
                line_buf[0] = 0;
                ovl02_append_res_string(line_buf, ovl02_prof_table[orig_occ].base_name_resource_index);
                ovl_23_thunk_1176(dlg, line_buf, (int16_t)(orig_occ + 1));
                if (orig_prof == orig_occ) {
                    ovl_23_thunk_133C(dlg, (int16_t)(orig_occ + 1), 1);
                }
                ovl_23_thunk_18EC(dlg, (int16_t)(orig_occ + 1));
            }

            rem_slots = per_page;
            for (i = cur_occ; rem_slots > 0 && i < 25; ++i) {
                int16_t prod_status = check_can_produce((enum WorkerAssignment)i);
                if (i == orig_occ) {
                    prod_status = -2;
                }
                if (prod_status == 0) {
                    continue;
                }

                line_buf[0] = 0;
                ovl02_append_res_string(line_buf, ovl02_prof_table[i].base_name_resource_index);
                crt_strcat(line_buf, ovl02_str_pipe_pad);

                if (i < 19 && i != 18) {
                    crt_strcat(line_buf, ovl02_str_plus_pad);
                    if (has_field_tile != 0 && i <= 8) {
                        append_int_to_buf(line_buf, field_yield[i]);
                        crt_strcat(line_buf, ovl02_str_slash_pad);
                    }
                    append_int_to_buf(line_buf, best_yield[i]);
                    ovl02_append_space(line_buf);
                    ovl02_append_res_string(line_buf, ovl02_cargo_name_res[best_cargo[i]]);
                }

                equip_count = ovl02_fill_production_slots(equip_slots, i);
                if (equip_count >= 0 && i != orig_occ) {
                    int16_t k;
                    for (k = 0; k < equip_count; ++k) {
                        int16_t c_id = equip_slots[k];
                        ovl02_append_space(line_buf);
                        ovl02_append_lparen(line_buf);
                        append_int_to_buf(line_buf, (int16_t)equip_cost[c_id]);
                        ovl02_append_space(line_buf);
                        crt_far_strcat(line_buf, ovl02_find_nth_string(ovl02_cargo_name_res[c_id]));
                        ovl02_append_rparen(line_buf);
                    }
                }

                ovl_23_thunk_1176(dlg, line_buf, (int16_t)(i + 1));
                orig_prof = ovl02_get_player_field_40(production_query_colonist_slot);

                if (prod_status == -1) {
                    ovl_23_thunk_11B6(dlg, (int16_t)(i + 1), 1);
                } else if (i == orig_prof || (i == 23 && orig_prof == 21)) {
                    ovl_23_thunk_133C(dlg, (int16_t)(i + 1), 1);
                }

                if (i == orig_occ) {
                    ovl_23_thunk_18EC(dlg, (int16_t)(i + 1));
                }
                --rem_slots;
            }

            if (num_pages > 1 && page == 0) {
                ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_93aa), 98);
            }

            ovl02_ds_1f66_word = 1;
            choice = ovl_23_thunk_116A(dlg);
            ovl02_free_dialog(dlg);
            dlg = NULL;

            if (choice == 98) {
                page = (int16_t)(1 - page);
            }
            if (ovl02_ds_1f68_word != 0 && choice == 97) {
                choice = 98;
            }
        } while (choice == 98);

        /* Right-click Colopedia help on a profession entry */
        if (ovl02_ds_1f68_word != 0) {
            ovl02_ds_1f68_word = 0;
            if (choice > 0) {
                for (i = 0; i < 16; ++i) {
                    col->stock[i] = (int16_t)(col->stock[i] - refunded_stock[i]);
                }
                ovl_22_thunk_18DE((int16_t)(choice - 1));
                ovl02_show_and_refresh_colony_panel();
                continue;
            }
        }

        for (i = 0; i < 16; ++i) {
            col->stock[i] = (int16_t)(col->stock[i] - refunded_stock[i]);
        }
        ovl02_ds_035c_word = 0;

        if (choice == 97) {
            ovl_23_thunk_0438(0, ovl02_prof_table[orig_prof].expert_plural_name_resource_index);
            if (ovl02_show_status_dialog(ovl02_str_lobotomize, 5) == 1) {
                ovl02_set_player_field_40(production_query_colonist_slot, 28);
            }
            final_occ = orig_occ;
        } else if (choice > 0) {
            final_occ = (int16_t)(choice - 1);
            if (ovl02_choose_colony_rank_action(production_query_colonist_slot, final_occ) == 0 &&
                orig_occ >= 9 && final_occ < 9) {
                ovl02_reassign_colony_tiles(production_query_colonist_slot, final_occ);
            }
        } else {
            final_occ = orig_occ;
            production_query_colonist_slot = ovl02_assign_colonist_to_slot(production_query_colonist_slot, orig_occ);
        }

        if (preserve_mounted != 0 && (final_occ == 21 || final_occ == 23)) {
            int16_t u = ovl02_find_nth_outside_unit(
                (int16_t)(production_query_colonist_slot - (int8_t)col->population));
            ovl02_unit_set_type(u, (final_occ == 21) ? 9 : 7);
        }

        ovl02_refresh_colony_census_deadlines();
        if (keep_outside_slot != 0) {
            ovl02_ds_034e_word = production_query_colonist_slot;
        } else if (final_occ >= 19) {
            ovl02_ds_034e_word = -1;
        }
        break;
    }

cleanup:
    ovl02_ds_035c_word = 0;
    if (dlg != NULL) {
        ovl02_free_dialog(dlg);
    }
    return 0;
}

/* ============================================================================
 * Functions 48–69: Drag/drop, hit testing, cargo loading/unloading, unit menus
 * ============================================================================ */

/* Additional module-local DS globals & helpers used in functions 48–80 */
extern uint16_t ovl02_word_07ee;                   /* DS:0x07EE */
extern uint16_t ovl02_word_083a;                   /* DS:0x083A */
extern uint16_t ovl02_word_083c;                   /* DS:0x083C */
extern int16_t ovl02_ds_0890_word;                 /* DS:0x0890 (interactive UI flag) */
extern uint8_t ovl02_ds_0b9a_byte;                 /* DS:0x0B9A (last hovered building) */
extern uint8_t ovl02_ds_0b9b_byte;                 /* DS:0x0B9B (building tooltip active) */
extern uint8_t ovl02_str_custom[];                 /* DS:0x0CB9 "CUSTOM" */
extern uint8_t ovl02_str_dot_cc0[];                /* DS:0x0CC0 "." */
extern uint8_t ovl02_str_dot_cc2[];                /* DS:0x0CC2 "." */
extern uint8_t ovl02_str_howmuch1[];               /* DS:0x0CC4 "HOWMUCH1" */
extern uint8_t ovl02_str_howmuch2[];               /* DS:0x0CCD "HOWMUCH2" */
extern uint8_t ovl02_str_warehousefull[];          /* DS:0x0CD6 "WAREHOUSEFULL" */
extern uint8_t ovl02_str_howmuch3[];               /* DS:0x0CE4 "HOWMUCH3" */
extern uint8_t ovl02_str_colonyunit_ced[];         /* DS:0x0CED "COLONYUNIT" */
extern uint8_t ovl02_str_shipoptions[];            /* DS:0x0CF8 "SHIPOPTIONS" */
extern int16_t ovl02_ds_0d04_word;                 /* DS:0x0D04 (ship click cache) */
extern uint8_t ovl02_str_colonyunit_d06[];         /* DS:0x0D06 "COLONYUNIT" */
extern uint8_t ovl02_str_unitoptions[];            /* DS:0x0D11 "UNITOPTIONS" */
extern uint8_t ovl02_str_pipe_d1d[];               /* DS:0x0D1D "|   " */
extern uint16_t ovl02_word_2eb8;                   /* DS:0x2EB8 ("Built" label) */
extern int16_t ovl02_ds_8d56_word;                 /* DS:0x8D56 (drag active flag) */
extern int16_t ovl02_ds_8d58_word;                 /* DS:0x8D58 (drag press armed) */
extern int16_t ovl02_ds_8dc4_word;                 /* DS:0x8DC4 (last loaded qty) */
extern uint16_t ovl02_word_93a6;                   /* DS:0x93A6 ("Build What?" title) */
extern uint16_t ovl02_word_93a8;                   /* DS:0x93A8 ("Nothing" choice) */
extern uint16_t ovl02_word_97e0;                   /* DS:0x97E0 ("hammers" label) */
extern int16_t ovl02_ds_9cc8_word;                 /* DS:0x9CC8 (dialog numeric input) */
extern int8_t ovl02_ds_a88a_byte;                  /* DS:0xA88A (hovered tab group) */
extern uint8_t ovl02_ds_a88c_byte;                 /* DS:0xA88C (cargo drag source) */
extern uint8_t ovl02_ds_a88d_byte;                 /* DS:0xA88D (dragged cargo type) */
extern uint8_t ovl02_ds_a88e_byte;                 /* DS:0xA88E (dragged cargo qty) */
extern uint8_t ovl02_ds_a88f_byte;                 /* DS:0xA88F (dragged hold slot) */

extern void ovl02_render_sprite_shadow_cursor(int16_t sprite_id, int16_t mode, uint16_t sheet_off, uint16_t sheet_seg); /* 0x19AE8 */
extern void ovl02_render_cursor_to_buffer(int16_t mode, uint16_t off, uint16_t seg);
extern int16_t ovl02_scrollbar_hit_test(int16_t sprite_id, int16_t count, int16_t max_count, int16_t x, int16_t y, int16_t span, int16_t span2, int16_t pad); /* 0x183FE */
extern int16_t ovl02_find_nth_colonist_by_occ(int16_t occ, int16_t n); /* 0x18EE4 */
extern void ovl02_set_player_flag_bit(int16_t cargo_id, int16_t val); /* 0x18F16 */
extern void ovl02_append_notice_space(void);       /* 0x18278 */
extern void ovl02_append_notice_str(const uint8_t *str); /* 0x1825A */
extern void ovl02_format_and_print_int(int16_t val); /* 0x1826E */
extern int16_t ovl02_transfer_cargo_to_unit(int16_t unit_id, int16_t cargo_id, int16_t qty); /* 0x18CC8 */
extern int16_t ovl02_find_cargo_hold(int16_t unit_id, int16_t cargo_id); /* 0x18E1C */
extern int16_t ovl02_remove_cargo_hold(int16_t unit_id, int16_t hold_idx); /* 0x18CDC */
extern int16_t ovl02_read_shift_state(void);       /* 0x18592 */
extern void ovl02_place_unit_at_own_coords(int16_t unit_id); /* 0x18A8E */
extern int16_t ovl02_find_nth_garrison_unit(int16_t head_unit, int16_t idx); /* 0x18B1A */
extern int16_t ovl02_classify_build_item(int16_t item_id, int16_t *out_idx); /* 0x18EB2 */
extern int16_t ovl02_find_nth_buildable_item(int16_t idx); /* 0x18D54 */

/* 48. ovl02_assign_worker_to_colony_tile (0x3FA6) */
int16_t ovl02_assign_worker_to_colony_tile(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t tx = ovl02_ds_0330_word;
    int16_t ty = ovl02_ds_0332_word;

    if (ovl02_tile_status_grid[tx * 5 + ty] == 0) {
        int8_t worker = ovl02_get_colony_field_70(tx, ty);
        if (worker == -1) {
            int16_t cur_occ;
            int16_t target_occ;

            ovl02_set_colony_message_context(tx, ty);
            cur_occ = ovl02_get_colony_status_at_rank(production_query_colonist_slot);
            if (cur_occ >= 9 || cur_occ == 0 || cur_occ == 8) {
                int16_t mx = (int16_t)((int16_t)col->x + tx - 2);
                int16_t my = (int16_t)((int16_t)col->y + ty - 2);
                target_occ = (ovl02_tile_is_ocean(mx, my) != 0) ? 8 : 0;
            } else {
                target_occ = cur_occ;
            }

            if (ovl02_choose_colony_rank_action(production_query_colonist_slot, target_occ) == 0) {
                ovl02_clear_tile_for_cargo(production_query_colonist_slot);
                ovl02_assign_colonist_to_tile(tx, ty, (uint8_t)production_query_colonist_slot);
            }
        } else if ((uint8_t)worker != (uint8_t)production_query_colonist_slot) {
            production_query_colonist_slot = (int16_t)worker;
        } else {
            ovl02_handle_colony_worker_choices(0);
        }
    }

    ovl02_refresh_colony_census_deadlines();
    return 0;
}

/* 49. ovl02_hit_test_colony_build_panel (0x40A0) */
int16_t ovl02_hit_test_colony_build_panel(void) {
    if (ovl02_check_rect_contains(200, 8, 120, 120) != 0) {
        return 1;
    }
    if (ovl02_check_rect_contains(305, 179, 15, 21) != 0) {
        return 9;
    }
    if (ovl02_check_rect_contains(0, 130, 120, 48) != 0) {
        return 0;
    }
    if (ovl02_check_rect_contains(0, 8, 199, 120) != 0) {
        return 2;
    }
    if (ovl02_check_rect_contains(303, 132, 17, 45) != 0) {
        return 3;
    }
    if (ovl02_check_rect_contains(0, 179, 305, 21) != 0) {
        return 5;
    }
    if (ovl02_check_rect_contains(211, 130, 91, 48) != 0) {
        return 4;
    }
    if (ovl02_check_rect_contains(121, 130, 84, 48) != 0) {
        return 8;
    }
    if (ovl02_check_rect_contains(0, 0, 320, 7) != 0) {
        return 10;
    }
    return 20;
}

/* 50. ovl02_consume_colony_worker_food (0x41C0) */
int16_t ovl02_consume_colony_worker_food(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t total_people = (int16_t)((int8_t)col->population + (int16_t)census_alive_count);
    int16_t result = (int16_t)(total_people - 1);
    int16_t cur_x = 2;
    int16_t debt = 0;
    int16_t i;

    for (i = 0; i < total_people; ++i) {
        int16_t spr = ovl02_get_colonist_sprite(i);
        int16_t step = (int16_t)((int16_t)ovl02_ds_a890_byte + ovl02_sprite_width(spr));
        if (step < 1) {
            debt = (int16_t)(debt + (1 - step));
            step = 1;
        }
        while (step > 1 && debt > 0) {
            --step;
            --debt;
        }
        cur_x = (int16_t)(cur_x + step);
        if (i == (int8_t)col->population - 1) {
            cur_x = (int16_t)(cur_x + 4);
        }
        if (cur_x > mouse_x) {
            result = i;
            break;
        }
    }
    return result;
}

/* 51. ovl02_draw_worker_shadow (0x4284) */
int16_t ovl02_draw_worker_shadow(int16_t colonist_rank) {
    int16_t spr = ovl02_get_colonist_sprite(colonist_rank);
    ovl02_render_sprite_shadow_cursor(spr, 1, ovl02_ds_083e_word, ovl02_ds_0840_word);
    ovl02_ds_0344_word = 1;
    ovl02_panel_mode = 6;
    production_query_colonist_slot = colonist_rank;
    ovl02_ds_8d7e_word = colonist_rank;
    return ovl02_refresh_colony_census_deadlines();
}

/* 52. ovl02_draw_colony_sprite_shadow (0x42BE) */
int16_t ovl02_draw_colony_sprite_shadow(int16_t cargo_id, int16_t quantity) {
    int16_t spr = (int16_t)((quantity < 100 ? 39 : 23) + cargo_id);
    ovl02_render_sprite_shadow_cursor(spr, 0, ovl02_ds_083e_word, ovl02_ds_0840_word);
    ovl02_ds_0344_word = 1;
    ovl02_panel_mode = 7;
    return 0;
}

/* 53. ovl02_clear_colony_cursor (0x42F2) */
void ovl02_clear_colony_cursor(void) {
    if (ovl02_ds_0344_word != 0) {
        ovl02_render_cursor_to_buffer(1, ovl02_word_083a, ovl02_word_083c);
        ovl02_ds_0344_word = 0;
    }
}

/* 54. ovl02_find_colony_cargo_tile (0x4310) */
int16_t ovl02_find_colony_cargo_tile(void) {
    int16_t hit_slot = ovl02_consume_colony_worker_food();

    if (ovl02_panel_mode == 6) {
        if (mouse_click_event != 0 && ovl02_ds_8d56_word != 0) {
            return ovl02_handle_colony_worker_choices(0);
        }
        return 0;
    }

    if (ovl02_ds_8d7e_word != hit_slot || ovl02_ds_032e_word != 1) {
        int16_t tx = 0;
        int16_t ty = 0;

        ovl02_ds_032e_word = 1;
        ovl02_ds_8d7e_word = hit_slot;
        if (ovl02_find_tile_by_cargo(hit_slot, &tx, &ty) != 0) {
            ovl02_ds_0330_word = tx;
            ovl02_ds_0332_word = ty;
        }
        ovl02_refresh_colony_census_deadlines();
        if (mouse_new_press == 0) {
            ovl02_ds_8d58_word = 0;
        }
    }

    if (mouse_previous_buttons != 0 && mouse_button_selector == 0 && ovl02_ds_8d58_word != 0) {
        if (ovl02_get_timer_ticks() >= ovl02_census_deadline_b) {
            ovl02_draw_worker_shadow(ovl02_ds_8d7e_word);
        }
    }

    if (mouse_click_event != 0 && ovl02_hit_test_colony_build_panel() == 0) {
        if (ovl02_ds_8d7e_word != production_query_colonist_slot) {
            production_query_colonist_slot = ovl02_ds_8d7e_word;
        } else if (mouse_button_selector == 0) {
            ovl02_handle_colony_worker_choices(0);
        }
        ovl02_refresh_colony_census_deadlines();
        if (mouse_button_selector != 0) {
            int16_t prof = ovl02_get_player_field_40(production_query_colonist_slot);
            if (prof == 28) {
                prof = 19;
            }
            ovl_22_thunk_18DE(prof);
            ovl02_show_and_refresh_colony_panel();
        }
    }
    return 0;
}

/* 55. ovl02_show_colony_flag_dialog (0x4424) */
int16_t ovl02_show_colony_flag_dialog(void) {
    struct Ovl23Dialog *dlg = ovl_23_thunk_1182(ovl02_str_game, 0, ovl02_str_custom);
    int16_t i;

    if (dlg != NULL) {
        for (i = 0; i < 16; ++i) {
            ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_cargo_name_res[i]), (int16_t)(i + 1));
            ovl_23_thunk_1262((uint16_t)(i + 1), ovl02_get_player_flag_bit(i));
        }
        ovl_23_thunk_116A(dlg);
        for (i = 0; i < 16; ++i) {
            ovl02_set_player_flag_bit(i, (int16_t)ovl_23_thunk_1306((uint16_t)(i + 1)));
        }
    }

    ovl02_poll_colony_census_deadline();
    if (dlg != NULL) {
        ovl02_free_dialog(dlg);
    }
    return 0;
}

/* 56. ovl02_select_colony_worker_from_list (0x44D4) */
int16_t ovl02_select_colony_worker_from_list(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t hit_building = -1;
    int16_t hit_worker_idx = -1;
    int16_t hit_worker_rank = -1;
    int16_t hit_occ = -1;
    int16_t slot;

    if (ovl02_hit_test_colony_build_panel() != 2) {
        return 0;
    }

    for (slot = 0; slot < 15 && hit_building < 0; ++slot) {
        int16_t sx = ovl02_building_slot_xy[slot * 2];
        int16_t sy = (int16_t)(ovl02_building_slot_xy[slot * 2 + 1] + 8);
        int16_t zone = (int16_t)ovl02_slot_zone[slot];
        int16_t zw = (int16_t)ovl02_zone_width[zone];
        int16_t zh = (int16_t)ovl02_zone_height[zone];

        if (ovl02_check_rect_contains(sx, sy, zw, zh) == 0) {
            continue;
        }
        hit_building = (int16_t)cargo_building_map[slot];

        if (mouse_any_event == 0) {
            ovl02_ds_0b9b_byte = 1;
            if ((uint8_t)hit_building != ovl02_ds_0b9a_byte) {
                ovl02_ds_0b9a_byte = (uint8_t)hit_building;
                ovl02_draw_colony_tile_panel(0);
                ovl02_format_colony_detail_text(hit_building, sx, sy, zone);
                ovl02_flush_screen_rect(0, 8, 0, 8, 199, 120);
            }
            return 0;
        }

        if (hit_building >= 0) {
            hit_occ = ovl02_get_building_occ(hit_building);
            if (hit_occ >= 0) {
                int16_t cap = ovl02_count_building_slots(hit_building);
                int16_t abs_cap = (cap > 0) ? cap : (int16_t)(-cap);
                int16_t span = (int16_t)ovl02_zone_worker_span[zone];

                hit_worker_idx = ovl02_scrollbar_hit_test(
                    (int16_t)(hit_occ + 82), abs_cap, abs_cap,
                    (int16_t)(sx + (int16_t)ovl02_zone_worker_x[zone]),
                    (int16_t)(sy + (int16_t)ovl02_zone_worker_y[zone]),
                    span, span, 2);

                if (ovl02_follow_chain_to_end(hit_building) == 0) {
                    if (hit_worker_idx >= 0) {
                        hit_worker_rank = (int16_t)((int8_t)col->population + hit_worker_idx);
                    }
                } else if (hit_worker_idx >= 0) {
                    hit_worker_rank = ovl02_find_nth_colonist_by_occ(hit_occ, hit_worker_idx);
                }
            }
        }
    }

    if (hit_building < 0) {
        return 0;
    }

    /* Dropping a dragged worker onto a building */
    if (ovl02_panel_mode == 6) {
        if (mouse_click_event != 0 && hit_occ >= 0) {
            if (hit_occ == 21) {
                if (ovl02_get_colony_status_at_rank(production_query_colonist_slot) < 19) {
                    return ovl02_handle_colony_worker_choices(1);
                }
            } else {
                ovl02_choose_colony_rank_action(production_query_colonist_slot, hit_occ);
                ovl02_refresh_colony_census_deadlines();
            }
        }
        return 0;
    }

    /* Hovering/holding mouse on a worker inside a building */
    if (mouse_previous_buttons != 0 && hit_worker_idx >= 0) {
        if (ovl02_ds_8d7e_word != hit_worker_rank) {
            ovl02_ds_032e_word = 1;
            ovl02_ds_8d7e_word = hit_worker_rank;
            if (mouse_new_press == 0) {
                ovl02_ds_8d58_word = 0;
            }
            ovl02_refresh_colony_census_deadlines();
        } else if (ovl02_ds_8d58_word != 0 && mouse_button_selector == 0) {
            if (ovl02_get_timer_ticks() >= ovl02_census_deadline_b) {
                ovl02_draw_worker_shadow(hit_worker_rank);
            }
        }
    }

    if (mouse_click_event == 0) {
        return 0;
    }

    if (hit_worker_idx >= 0) {
        if (production_query_colonist_slot != hit_worker_rank) {
            production_query_colonist_slot = hit_worker_rank;
            ovl02_ds_8d7e_word = hit_worker_rank;
            ovl02_refresh_colony_census_deadlines();
        } else if (mouse_button_selector == 0) {
            ovl02_handle_colony_worker_choices(0);
        }

        if (mouse_button_selector != 0) {
            int16_t prof = ovl02_get_player_field_40(production_query_colonist_slot);
            if (prof == 28) {
                prof = 19;
            }
            ovl_22_thunk_18DE(prof);
            ovl02_show_and_refresh_colony_panel();
        }
        return 0;
    }

    if (mouse_button_selector != 0) {
        ovl_22_thunk_1902(hit_building);
        ovl02_show_and_refresh_colony_panel();
        return 0;
    }

    if (hit_occ >= 0) {
        if (hit_occ == 21) {
            return ovl02_handle_colony_worker_choices(1);
        }
        ovl02_choose_colony_rank_action(production_query_colonist_slot, hit_occ);
        ovl02_refresh_colony_census_deadlines();
    } else if (ovl02_follow_chain_to_end(hit_building) == 18) {
        ovl02_show_colony_flag_dialog();
    }

    return 0;
}

/* 57. ovl02_handle_colony_tile_assignment (0x47BC) */
int16_t ovl02_handle_colony_tile_assignment(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t rel_y = (int16_t)(mouse_y - 8);
    int16_t rel_x = (int16_t)(mouse_x - 200);
    int16_t tx;
    int16_t ty;

    if (rel_y > 119) {
        rel_y = 119;
    }
    if (rel_x > 119) {
        rel_x = 119;
    }
    tx = (int16_t)(rel_x / 24);
    ty = (int16_t)(rel_y / 24);

    if (tx == 0 || ty == 0 || tx == 4 || ty == 4) {
        return 0;
    }

    /* Dropping dragged worker onto a field tile */
    if (ovl02_panel_mode == 6) {
        if (mouse_click_event != 0 &&
            ovl02_get_colony_field_70(tx, ty) < 0 &&
            ovl02_tile_status_grid[tx * 5 + ty] == 0) {
            int16_t cur_occ;
            int16_t target_occ;

            ovl02_ds_0330_word = tx;
            ovl02_ds_0332_word = ty;
            ovl02_set_colony_message_context(tx, ty);
            cur_occ = ovl02_get_colony_status_at_rank(production_query_colonist_slot);
            if (cur_occ >= 9 || cur_occ == 8 || cur_occ == 0) {
                int16_t mx = (int16_t)((int16_t)col->x + tx - 2);
                int16_t my = (int16_t)((int16_t)col->y + ty - 2);
                target_occ = (ovl02_tile_is_ocean(mx, my) != 0) ? 8 : 0;
            } else {
                target_occ = cur_occ;
            }
            if (ovl02_choose_colony_rank_action(production_query_colonist_slot, target_occ) == 0) {
                ovl02_clear_tile_for_cargo(production_query_colonist_slot);
                ovl02_assign_colonist_to_tile(tx, ty, (uint8_t)production_query_colonist_slot);
            }
            ovl02_refresh_colony_census_deadlines();
        }
        return 0;
    }

    /* Hovering with no mouse button -> terrain tooltip */
    if (mouse_any_event == 0) {
        int16_t packed = (int16_t)((ty << 3) + tx);
        ovl02_ds_0b9f_byte = 1;
        if ((uint8_t)packed != ovl02_ds_0b9e_byte) {
            ovl02_ds_0b9e_byte = (uint8_t)packed;
            ovl02_draw_colony_work_tiles(0);
            ovl02_format_colony_tile_text(packed);
            ovl02_flush_screen_rect(200, 8, 200, 8, 120, 120);
        }
        return 0;
    }

    if (tx != ovl02_ds_0330_word || ty != ovl02_ds_0332_word || ovl02_ds_032e_word != 0) {
        ovl02_ds_032e_word = 0;
        ovl02_ds_0330_word = tx;
        ovl02_ds_0332_word = ty;
        if (mouse_new_press == 0) {
            ovl02_ds_8d58_word = 0;
        }
        ovl02_refresh_colony_census_deadlines();
    }

    if (mouse_previous_buttons != 0 && mouse_button_selector == 0 && ovl02_ds_8d58_word != 0) {
        if (ovl02_get_timer_ticks() >= ovl02_census_deadline_b) {
            int8_t w = ovl02_get_colony_field_70(tx, ty);
            if (w >= 0) {
                ovl02_draw_worker_shadow((int16_t)w);
            }
        }
    }

    if (mouse_click_event != 0 && ovl02_hit_test_colony_build_panel() == 1) {
        if (mouse_button_selector == 0) {
            return ovl02_assign_worker_to_colony_tile();
        }
        if (ovl02_tile_status_grid[tx * 5 + ty] != 0x10) {
            int16_t mx = (int16_t)((int16_t)col->x + tx - 2);
            int16_t my = (int16_t)((int16_t)col->y + ty - 2);
            ovl_22_thunk_1428(ovl02_get_terrain_type(mx, my));
            ovl02_show_and_refresh_colony_panel();
        }
    }

    return 0;
}

/* 58. ovl02_hit_test_build_selection (0x4A1C) */
int16_t ovl02_hit_test_build_selection(void) {
    int16_t spr_w = 0;
    int16_t spr_h = 0;
    int16_t total_h = 0;
    int16_t hit_group = -1;
    int16_t hit_idx = -1;
    int16_t i;

    ovl02_routine_2b2c(3, 68, &spr_w, &spr_h, &total_h);

    if (ovl02_check_rect_contains(303, 132, 17, 45) != 0) {
        hit_group = 0;
        for (i = 0; i < 3 && hit_idx < 0; ++i) {
            int16_t y = (int16_t)(i * (spr_h + 2) + 132);
            if (ovl02_check_rect_contains(303, y, spr_w, spr_h) != 0) {
                hit_idx = i;
            }
        }
    }

    if (mouse_new_press != 0 || ovl02_ds_a88a_byte < 0) {
        ovl02_ds_a88a_byte = (int8_t)hit_group;
        ovl02_ds_0339_byte = ovl02_message_choice;
    }

    if (mouse_any_event != 0 && (int16_t)ovl02_ds_a88a_byte == hit_group && hit_idx >= 0) {
        if (ovl02_ds_0339_byte != (uint8_t)hit_idx) {
            ovl02_ds_0339_byte = (uint8_t)hit_idx;
            ovl02_draw_build_panel_image(1, 1);
        }
    }

    if (mouse_click_event != 0) {
        if ((int16_t)ovl02_ds_a88a_byte == hit_group && hit_idx >= 0) {
            if (ovl02_message_choice != ovl02_ds_0339_byte) {
                if (hit_group == 0) {
                    ovl02_ds_0338_byte = ovl02_message_choice;
                }
                ovl02_message_choice = ovl02_ds_0339_byte;
            } else {
                ovl02_message_choice = ovl02_ds_0338_byte;
            }
        }
        if (ovl02_build_refresh != 0) {
            if (ovl02_ds_032e_word == 3 && ovl02_message_choice != 1) {
                ovl02_ds_032e_word = 1;
            }
            ovl02_poll_colony_census_deadline();
        }
    }
    return 0;
}

/* 59. ovl02_show_colony_slot_score (0x4B62) */
int16_t ovl02_show_colony_slot_score(
    int16_t unit_id,
    int16_t cargo_id,
    int16_t do_transfer,
    int16_t ask_qty)
{
    struct Colony *col = ovl02_current_colony;
    int16_t space = 0;

    if (col->stock[cargo_id] < 1) {
        int16_t dur = (ovl02_word_07ee == 0) ? 120 : 0;
        ovl02_display_and_wait(1);
        ovl02_append_indexed_message(6);
        ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
        ovl02_append_indexed_message(7);
        ovl02_show_timed_text(3, dur, 0);
        ovl02_panel_mode = 20;
        return 1;
    }

    if (ovl02_ds_0890_word != 0 && scored_unit_count == 0) {
        int16_t dur = (ovl02_word_07ee == 0) ? 120 : 0;
        ovl02_display_and_wait(1);
        ovl02_append_indexed_message(5);
        ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
        ovl02_append_notice_space();
        ovl02_append_notice_str(ovl02_str_dot_cc0);
        ovl02_show_timed_text(3, dur, 0);
        ovl02_panel_mode = 20;
        return 1;
    }

    if (do_transfer == 0) {
        return 0;
    }

    if (ovl02_calc_colony_slot_score(unit_id, cargo_id, &space) == 0) {
        ovl02_display_and_wait(1);
        ovl02_append_indexed_message(4);
        ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
        ovl02_append_notice_space();
        ovl02_append_notice_str(ovl02_str_dot_cc2);
        ovl02_show_timed_text(3, 120, 0);
        return 1;
    }

    if (space > 100) {
        space = 100;
    }
    if (col->stock[cargo_id] < space) {
        space = col->stock[cargo_id];
    }

    if (ask_qty != 0) {
        ovl_23_thunk_0438(0, ovl02_cargo_name_res[cargo_id]);
        ovl_23_thunk_0438(1, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(unit_id)));
        ovl_23_thunk_09AE(0, (int32_t)space);
        if (ovl_23_thunk_1436(ovl02_str_howmuch1, space, ovl02_str_game) != 0) {
            return 1;
        }
        space = ovl02_clamp_i16(ovl02_ds_9cc8_word, 0, space);
        if (space <= 0) {
            return 1;
        }
    }

    (void)ovl02_transfer_cargo_to_unit(unit_id, cargo_id, space);
    ovl02_display_and_wait(1);
    ovl02_format_and_print_int(ovl02_ds_8dc4_word);
    ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
    ovl02_append_indexed_message(2);
    ovl02_append_notice_res((uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(unit_id)));
    ovl02_show_timed_text(1, 120, 0);

    if (ovl02_ds_0890_word != 0) {
        ovl02_poll_colony_census_deadline();
    }
    return 0;
}

/* 60. ovl02_handle_warehouse_capacity_notice (0x4DA6) */
int16_t ovl02_handle_warehouse_capacity_notice(int16_t unit_id, int16_t cargo_id, int16_t ask_qty) {
    struct Colony *col = ovl02_current_colony;
    int16_t leftover = 0;
    int16_t hold_idx = ovl02_find_cargo_hold(unit_id, cargo_id);
    int16_t wh_cap;
    int16_t unload_qty;

    if (hold_idx < 0) {
        if (ovl02_ds_0890_word != 0) {
            ovl02_display_and_wait(1);
            ovl02_append_indexed_message(9);
            ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
            ovl02_append_indexed_message(10);
            ovl02_show_timed_text(3, 120, 0);
        }
        return 1;
    }

    if (ask_qty != 0) {
        int16_t chosen;
        ovl_23_thunk_0438(0, ovl02_cargo_name_res[cargo_id]);
        ovl_23_thunk_0438(1, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(unit_id)));
        ovl_23_thunk_0416(2, col->name);
        ovl_23_thunk_09AE(0, (int32_t)nibble_table_base);
        if (ovl_23_thunk_1436(ovl02_str_howmuch2, nibble_table_base, ovl02_str_game) != 0) {
            return 1;
        }
        chosen = ovl02_clamp_i16(ovl02_ds_9cc8_word, 0, nibble_table_base);
        leftover = (int16_t)(nibble_table_base - chosen);
        if (chosen < nibble_table_base) {
            nibble_table_base = chosen;
        }
        if (chosen <= 0) {
            return 1;
        }
    }

    wh_cap = ovl02_get_warehouse_cap();
    if (col->stock[cargo_id] + nibble_table_base > wh_cap &&
        cargo_id != 0 && ovl02_ds_0890_word != 0) {
        ovl_23_thunk_0416(0, col->name);
        ovl_23_thunk_0438(1, ovl02_cargo_name_res[cargo_id]);
        ovl_23_thunk_09AE(0, (int32_t)col->stock[cargo_id]);
        ovl_23_thunk_09AE(1, (int32_t)wh_cap);
        ovl_23_thunk_09AE(2, (int32_t)nibble_table_base);
        if (ovl02_show_status_dialog(ovl02_str_warehousefull, 5) != 2) {
            return 1;
        }
    }

    unload_qty = nibble_table_base;
    ovl02_remove_cargo_hold(unit_id, hold_idx);
    col->stock[cargo_id] = (int16_t)(col->stock[cargo_id] + unload_qty);
    ovl02_distribute_cargo_to_unit(unit_id, cargo_id, leftover);
    nibble_table_base = unload_qty;

    ovl02_display_and_wait(1);
    ovl02_format_and_print_int(nibble_table_base);
    ovl02_append_notice_res(ovl02_cargo_name_res[cargo_id]);
    ovl02_append_indexed_message(2);
    ovl02_append_notice_str(col->name);
    ovl02_show_timed_text(1, 120, 0);

    if (ovl02_ds_0890_word != 0) {
        ovl02_poll_colony_census_deadline();
    }
    return 0;
}

/* 61. ovl02_distribute_colony_cargo (0x4FEC) */
int16_t ovl02_distribute_colony_cargo(
    int16_t src_unit,
    int16_t dst_unit,
    int16_t hold_idx,
    int16_t ask_qty)
{
    int16_t space = 0;
    int16_t cargo_id = ovl02_get_ship_cargo_type(src_unit, hold_idx);
    int16_t hold_qty;
    int16_t removed_cargo;

    if (ovl02_calc_colony_slot_score(dst_unit, cargo_id, &space) == 0) {
        ovl02_show_colony_message(4, 120, 0);
        return 1;
    }

    if (space > 100) {
        space = 100;
    }
    hold_qty = ovl02_get_ship_cargo_qty(src_unit, hold_idx);
    if (hold_qty <= space) {
        space = hold_qty;
    }

    if (ask_qty != 0) {
        cargo_id = ovl02_get_ship_cargo_type(src_unit, hold_idx);
        ovl_23_thunk_0438(0, ovl02_cargo_name_res[cargo_id]);
        ovl_23_thunk_0438(1, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(src_unit)));
        ovl_23_thunk_0438(2, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(dst_unit)));
        ovl_23_thunk_09AE(0, (int32_t)space);
        if (ovl_23_thunk_1436(ovl02_str_howmuch3, space, ovl02_str_game) != 0) {
            return 1;
        }
        space = ovl02_clamp_i16(ovl02_ds_9cc8_word, 0, space);
        if (space <= 0) {
            return 1;
        }
    }

    removed_cargo = ovl02_remove_cargo_hold(src_unit, hold_idx);
    if (removed_cargo < 0) {
        ovl02_show_colony_message(11, 120, 0);
        return 1;
    }

    if (space < nibble_table_base) {
        ovl02_distribute_cargo_to_unit(src_unit, removed_cargo, (int16_t)(nibble_table_base - space));
        nibble_table_base = space;
    }
    ovl02_distribute_cargo_to_unit(dst_unit, removed_cargo, nibble_table_base);

    if (ovl02_unit_get_order(dst_unit) != 2) {
        ovl02_unit_set_order(dst_unit, 0);
    }

    ovl02_display_and_wait(1);
    ovl02_format_and_print_int(nibble_table_base);
    ovl02_append_notice_res(ovl02_cargo_name_res[removed_cargo]);
    ovl02_append_indexed_message(2);
    ovl02_append_notice_res((uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(dst_unit)));
    ovl02_show_timed_text(1, 120, 0);
    ovl02_poll_colony_census_deadline();
    return 0;
}

/* 62. ovl02_show_ship_options (0x51EC) */
int16_t ovl02_show_ship_options(void) {
    struct Ovl23Dialog *dlg = NULL;
    int16_t unit_id = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
    uint8_t extra_buf[80];
    int16_t opt;
    int16_t choice;

    if (unit_id < 0) {
        return 0;
    }

    if (ovl02_check_unit_can_be_damaged() != 0) {
        active_unit = unit_id;
    }

    ovl_23_thunk_0438(0, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(unit_id)));
    extra_buf[0] = 0;

    if (ovl02_unit_get_type(unit_id) == 10) {
        uint32_t treasure_gold = (uint32_t)unit_field_15[unit_id * 28] * 100U;
        ovl02_append_space(extra_buf);
        ovl02_append_lparen(extra_buf);
        append_formatted_words_with_suffix(
            extra_buf, (uint16_t)(treasure_gold & 0xFFFFU), (uint16_t)(treasure_gold >> 16));
        ovl02_append_rparen(extra_buf);
    }

    ovl_23_thunk_0416(1, extra_buf);
    dlg = ovl_23_thunk_1182(ovl02_str_game, 0, ovl02_str_colonyunit_ced);
    if (dlg == NULL) {
        return 0;
    }
    dlg->flags |= 0x03;

    if (ovl_24_thunk_1928(ovl02_str_game, ovl02_str_shipoptions) != 0) {
        ovl02_free_dialog(dlg);
        return 0;
    }

    {
        uint32_t sheet_ptr = ((uint32_t)ovl02_ds_0840_word << 16) | (uint32_t)ovl02_ds_083e_word;
        ovl_23_thunk_1230(dlg, sheet_ptr, (uint16_t)unit_id, NULL, 0);
    }

    for (opt = 1; opt <= 6; ++opt) {
        uint8_t *raw_line = ovl_24_thunk_191C();
        int16_t enabled = 0;
        uint8_t order = ovl02_unit_get_order(unit_id);

        ovl_23_thunk_1910(raw_line, extra_buf);
        switch (opt) {
            case 1:
                enabled = (production_cache_scratch_a > 0) ? 1 : 0;
                break;
            case 2:
                enabled = (order >= 1) ? 1 : 0;
                break;
            case 3:
                enabled = (order == 1) ? 0 : 1;
                break;
            case 4:
                enabled = (order != 5 && order != 6 && ovl02_unit_get_type(unit_id) != 12) ? 1 : 0;
                break;
            case 5:
                enabled = (int16_t)ovl02_unit_get_holds_used(unit_id);
                break;
            case 6:
                enabled = 1;
                break;
            default:
                break;
        }
        if (enabled != 0) {
            ovl_23_thunk_1176(dlg, extra_buf, opt);
        }
    }

    choice = ovl_23_thunk_116A(dlg);
    ovl02_free_dialog(dlg);

    switch (choice) {
        case 1:
            ovl02_place_unit_at_own_coords(unit_id);
            colony_iteration_cursor = (uint16_t)unit_id;
            production_cache_scratch_b = 0;
            production_cache_scratch_a = 0;
            break;
        case 2:
            ovl02_unit_set_order(unit_id, 0);
            break;
        case 3:
            ovl02_unit_set_order(unit_id, 1);
            break;
        case 4:
            ovl02_unit_set_order(unit_id, 5);
            break;
        case 5:
            while (ovl02_unit_get_holds_used(unit_id) != 0) {
                int16_t c_id = ovl02_get_ship_cargo_type(unit_id, 0);
                if (ovl02_handle_warehouse_capacity_notice(unit_id, c_id, 0) != 0) {
                    break;
                }
            }
            break;
        default:
            break;
    }

    return 0;
}

/* 63. ovl02_select_colony_ship (0x548E) */
int16_t ovl02_select_colony_ship(void) {
    int16_t row = (mouse_y < 147) ? 1 : 0;
    int16_t idx;

    if (row == 0) {
        idx = (int16_t)(ovl02_clamp_i16((int16_t)(mouse_x - 130), 0, 71) / 18);
    } else {
        idx = (int16_t)(((ovl02_clamp_i16((int16_t)(mouse_x - 124), 0, 78) + 1) / 5) + 4);
    }

    if (idx > scored_unit_count - 1) {
        idx = (int16_t)(scored_unit_count - 1);
    }

    if (ovl02_panel_mode == 7) {
        if (mouse_click_event != 0) {
            if (ovl02_ds_a88c_byte == 0) {
                int16_t src_u = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
                int16_t dst_u = ovl02_find_nth_ship_at_colony(idx);
                int16_t shift = ovl02_read_shift_state();
                ovl02_distribute_colony_cargo(src_u, dst_u, (int16_t)ovl02_ds_a88f_byte, shift);
            } else {
                int16_t dst_u = ovl02_find_nth_ship_at_colony(idx);
                int16_t shift = ovl02_read_shift_state();
                ovl02_show_colony_slot_score(dst_u, (int16_t)ovl02_ds_a88d_byte, 1, shift);
            }
        }
        return 0;
    }

    if (mouse_new_press != 0) {
        ovl02_ds_0d04_word = production_cache_scratch_a;
    }

    if (mouse_any_event != 0) {
        ovl02_ds_032e_word = 2;
        production_cache_scratch_b = idx;
        production_cache_scratch_a = idx;
        ovl02_poll_colony_census_deadline();
    }

    if (mouse_click_event != 0) {
        if (mouse_button_selector == 0) {
            if (ovl02_ds_0d04_word == production_cache_scratch_a) {
                return ovl02_show_ship_options();
            }
        } else if (scored_unit_count != 0) {
            int16_t u = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
            ovl_22_thunk_1942((int16_t)ovl02_unit_get_type(u));
            ovl02_show_and_refresh_colony_panel();
        }
    }

    return 0;
}

/* 64. ovl02_select_colony_cargo_quantity (0x55DA) */
int16_t ovl02_select_colony_cargo_quantity(void) {
    int16_t hold_idx;
    int16_t unit_id;
    int16_t cargo_id;

    if (scored_unit_count == 0) {
        return 0;
    }

    hold_idx = (int16_t)(ovl02_clamp_i16((int16_t)(mouse_x - 127), 0, 71) / 12);
    unit_id = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
    cargo_id = ovl02_get_ship_cargo_type(unit_id, hold_idx);

    if (ovl02_panel_mode == 7) {
        if (mouse_click_event != 0 && ovl02_ds_a88c_byte == 1) {
            int16_t shift = ovl02_read_shift_state();
            return ovl02_show_colony_slot_score(unit_id, (int16_t)ovl02_ds_a88d_byte, 1, shift);
        }
        return 0;
    }

    if (mouse_new_press != 0 && cargo_id >= 0 && mouse_button_selector == 0) {
        uint8_t qty;
        ovl02_show_colony_indexed_notice(cargo_id, 0, 0);
        ovl02_ds_a88c_byte = 0;
        ovl02_ds_a88d_byte = (uint8_t)cargo_id;
        ovl02_ds_a88f_byte = (uint8_t)hold_idx;
        qty = (uint8_t)ovl02_get_ship_cargo_qty(unit_id, hold_idx);
        ovl02_ds_a88e_byte = qty;
        ovl02_draw_colony_sprite_shadow(cargo_id, (int16_t)qty);
    }

    if (mouse_click_event != 0 && cargo_id >= 0 && mouse_button_selector != 0) {
        ovl_22_thunk_1934(cargo_id);
        ovl02_show_and_refresh_colony_panel();
    }

    return 0;
}

/* 65. ovl02_hit_test_colony_rect (0x56CE) */
int16_t ovl02_hit_test_colony_rect(void) {
    uint8_t in_holds;

    if (mouse_any_event != 0 && ovl02_ds_032e_word != 2) {
        ovl02_ds_032e_word = 2;
        ovl02_poll_colony_census_deadline();
    }

    in_holds = (ovl02_check_rect_contains(127, 165, 72, 22) != 0) ? 1 : 0;
    if (mouse_new_press != 0 || ovl02_panel_mode == 7) {
        ovl02_ds_a88b_byte = in_holds;
    }

    if (ovl02_ds_a88b_byte == 0) {
        return ovl02_select_colony_ship();
    }
    if (ovl02_ds_a88b_byte == 1 && ovl02_ds_a88b_byte == in_holds) {
        return ovl02_select_colony_cargo_quantity();
    }
    return 0;
}

/* 66. ovl02_show_unit_options (0x5746) */
int16_t ovl02_show_unit_options(void) {
    struct Ovl23Dialog *dlg = NULL;
    int16_t unit_id = ovl02_find_nth_garrison_unit((int16_t)colony_iteration_cursor, (int16_t)census_threshold);
    uint8_t extra_buf[80];
    int16_t opt;
    int16_t choice;

    if (unit_id < 0) {
        return 0;
    }

    if (ovl02_check_unit_can_be_damaged() != 0) {
        active_unit = unit_id;
    }

    ovl_23_thunk_0438(0, (uint16_t)ovl02_unit_type_get_name_res(ovl02_unit_get_type(unit_id)));
    extra_buf[0] = 0;

    if (ovl02_colony_owner_is_alive(unit_id) != 0) {
        int8_t prof = (int8_t)unit_field_15[unit_id * 28];
        if (prof != 28) {
            ovl02_append_space(extra_buf);
            ovl02_append_lparen(extra_buf);
            ovl02_append_res_string(extra_buf, ovl02_prof_table[(uint8_t)prof].expert_plural_name_resource_index);
            ovl02_append_rparen(extra_buf);
        }
    }

    ovl_23_thunk_0416(1, extra_buf);
    dlg = ovl_23_thunk_1182(ovl02_str_game, 0, ovl02_str_colonyunit_d06);
    if (dlg == NULL) {
        return 0;
    }
    dlg->flags |= 0x03;

    if (ovl_24_thunk_1928(ovl02_str_game, ovl02_str_unitoptions) != 0) {
        ovl02_free_dialog(dlg);
        return 0;
    }

    {
        uint32_t sheet_ptr = ((uint32_t)ovl02_ds_0840_word << 16) | (uint32_t)ovl02_ds_083e_word;
        ovl_23_thunk_1230(dlg, sheet_ptr, (uint16_t)unit_id, NULL, 0);
    }

    for (opt = 1; opt <= 5; ++opt) {
        uint8_t *raw_line = ovl_24_thunk_191C();
        int16_t enabled = 0;
        uint8_t order = ovl02_unit_get_order(unit_id);

        ovl_23_thunk_1910(raw_line, extra_buf);
        switch (opt) {
            case 1:
                enabled = (unit_id != (int16_t)colony_iteration_cursor) ? 1 : 0;
                break;
            case 2:
                enabled = (order >= 1) ? 1 : 0;
                break;
            case 3:
                enabled = (order == 1) ? 0 : 1;
                break;
            case 4:
                enabled = (order != 5 && order != 6) ? 1 : 0;
                break;
            case 5:
                enabled = 1;
                break;
            default:
                break;
        }
        if (enabled != 0) {
            ovl_23_thunk_1176(dlg, extra_buf, opt);
        }
    }

    choice = ovl_23_thunk_116A(dlg);
    ovl02_free_dialog(dlg);

    switch (choice) {
        case 1:
            ovl02_place_unit_at_own_coords(unit_id);
            colony_iteration_cursor = (uint16_t)unit_id;
            census_threshold = 0;
            break;
        case 2:
            ovl02_unit_set_order(unit_id, 0);
            break;
        case 3:
            ovl02_unit_set_order(unit_id, 1);
            break;
        case 4:
            ovl02_unit_set_order(unit_id, 5);
            decode_sound_flags(88);
            break;
        default:
            break;
    }

    return 0;
}

/* 67. ovl02_select_cargo_unit (0x59A0) */
int16_t ovl02_select_cargo_unit(void) {
    int16_t row;
    int16_t idx;

    if (mouse_y >= 158) {
        row = 0;
        idx = (int16_t)(ovl02_clamp_i16((int16_t)(mouse_x - 213), 0, 89) / 18);
    } else {
        row = (mouse_y >= 152) ? 1 : 2;
        idx = (int16_t)(((ovl02_clamp_i16((int16_t)(mouse_x - 213), 0, 83) + 1) / 5) + row * 17 - 12);
    }

    if (idx > (int16_t)census_flag_c - 1) {
        idx = (int16_t)(census_flag_c - 1);
    }

    if (mouse_any_event != 0) {
        ovl02_ds_032e_word = 3;
        census_threshold = (uint16_t)idx;
        if (mouse_click_event != 0) {
            if (mouse_button_selector == 0) {
                ovl02_show_unit_options();
            } else if (census_alive_count != 0) {
                int16_t u = ovl02_find_nth_garrison_unit((int16_t)colony_iteration_cursor, (int16_t)census_threshold);
                ovl_22_thunk_1942((int16_t)ovl02_unit_get_type(u));
                ovl02_show_and_refresh_colony_panel();
            }
        }
        ovl02_refresh_colony_census_deadlines();
    }
    return 0;
}

/* 68. ovl02_format_cargo_unit_details (0x5A68) */
int16_t ovl02_format_cargo_unit_details(struct Ovl23Dialog *dlg, int16_t item_id) {
    struct Colony *col = ovl02_current_colony;
    int16_t choice_id = (int16_t)(item_id + 2);
    uint8_t text_buf[80];
    int16_t tools_needed = 0;
    int16_t kind;
    int16_t hammer_cost;
    int16_t rem_hammers;

    if (item_id == -1) {
        ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_93a8), choice_id);
        return 0;
    }

    kind = ovl02_classify_build_item(item_id, NULL);
    hammer_cost = ovl02_get_build_cost(item_id, &tools_needed);

    crt_copy_far_string(text_buf, ovl02_get_build_name(item_id));
    crt_strupr(text_buf);
    ovl02_append_space(text_buf);
    crt_strcat(text_buf, ovl02_str_pipe_d1d);
    ovl02_append_lparen(text_buf);

    rem_hammers = (int16_t)(hammer_cost - col->hammers);
    if (rem_hammers < 0) {
        rem_hammers = 0;
    }

    if (kind == 1 && ovl02_get_colony_flag_bit_cur(item_id) != 0) {
        ovl02_append_res_string(text_buf, ovl02_word_2eb8);
        tools_needed = 0;
    } else {
        append_int_to_buf(text_buf, rem_hammers);
        ovl02_append_space(text_buf);
        ovl02_append_res_string(text_buf, ovl02_word_97e0);
    }
    ovl02_append_rparen(text_buf);

    if (tools_needed != 0) {
        ovl02_append_lparen(text_buf);
        append_int_to_buf(text_buf, tools_needed);
        ovl02_append_space(text_buf);
        ovl02_append_res_string(text_buf, ovl02_word_97dc);
        ovl02_append_rparen(text_buf);
    }

    ovl_23_thunk_1176(dlg, text_buf, choice_id);
    return 0;
}

/* 69. ovl02_routine_5bd2 (0x5BD2) */
int16_t ovl02_routine_5bd2(void) {
    struct Colony *col = ovl02_current_colony;
    int16_t num_pages = 1;
    int16_t running = 1;
    int16_t selected_seen = 0;
    int16_t total_items = ovl02_count_available_unit_types();
    int16_t per_page = total_items;
    int16_t page = 0;

    if (total_items > 22) {
        num_pages = 2;
        per_page = 16;
    }

    while (running != 0) {
        uint32_t font_handle = ((uint32_t)ovl02_ds_08a0_word << 16) | (uint32_t)ovl02_ds_089e_word;
        struct Ovl23Dialog *dlg = ovl_23_thunk_123C(0x800, font_handle);
        int16_t base_idx;
        int16_t i;
        int16_t choice;

        if (dlg == NULL) {
            break;
        }
        dlg->flags |= 0x01;
        ovl_23_thunk_18C6(dlg, ovl02_find_nth_string(ovl02_word_93a6));

        if (page > 0) {
            ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_93aa), 98);
        }

        base_idx = (int16_t)(per_page * page);
        for (i = 0; i < per_page; ++i) {
            int16_t item_id = ovl02_find_nth_buildable_item((int16_t)(base_idx + i));
            if (item_id >= -1) {
                ovl02_format_cargo_unit_details(dlg, item_id);
                if ((int8_t)col->building_in_production == item_id) {
                    ovl_23_thunk_18EC(dlg, (int16_t)(item_id + 2));
                    ovl_23_thunk_133C(dlg, (int16_t)(item_id + 2), 1);
                    selected_seen = 1;
                }
            }
        }

        if (page < num_pages - 1) {
            ovl_23_thunk_1176(dlg, ovl02_find_nth_string(ovl02_word_93aa), 99);
            if (selected_seen == 0) {
                ovl_23_thunk_18EC(dlg, 101);
                ovl_23_thunk_133C(dlg, 101, 1);
                selected_seen = 1;
            }
        }

        if (selected_seen == 0 && page != 0) {
            ovl_23_thunk_18EC(dlg, 100);
            ovl_23_thunk_133C(dlg, 100, 1);
        }

        ovl02_ds_1f66_word = 1;
        choice = ovl_23_thunk_116A(dlg);
        ovl02_free_dialog(dlg);

        if (choice == 98) {
            --page;
        } else if (choice == 99) {
            ++page;
        } else {
            running = 0;
            if (choice > 0) {
                if (ovl02_ds_1f68_word != 0) {
                    int16_t sub_idx = 0;
                    int16_t kind = ovl02_classify_build_item((int16_t)(choice - 2), &sub_idx);
                    if (kind == 1) {
                        ovl_22_thunk_1902(sub_idx);
                    } else if (kind == 2) {
                        ovl_22_thunk_1942(sub_idx);
                    }
                    ovl02_show_and_refresh_colony_panel();
                    running = 1;
                } else {
                    col->building_in_production = (uint8_t)(choice - 2);
                    col->production_bonus_flags &= 0x7F;
                }
            }
        }
    }

    ovl02_poll_colony_census_deadline();
    return 0;
}


/* ============================================================================
 * Functions 70–80: Purchase offers, UI hit-testing, key dispatch, and main loop
 * ============================================================================ */

/* 70. ovl02_show_colony_purchase_offer (0x5E44) */
int16_t ovl02_show_colony_purchase_offer(void)
{
    struct Colony *col = ovl02_current_colony;
    int16_t sub_idx = 0;
    int16_t tools_needed = 0;
    int16_t kind;
    int16_t hammer_cost;
    int16_t missing_tools;
    int16_t missing_hammers;
    int16_t gold_cost;
    int32_t treasury;
    int16_t choice;

    kind = ovl02_classify_build_item((int8_t)col->building_in_production, &sub_idx);
    hammer_cost = ovl02_get_build_cost((int8_t)col->building_in_production, &tools_needed);

    missing_tools = (int16_t)(tools_needed - col->stock[14]);
    if (missing_tools < 0) {
        missing_tools = 0;
    }
    if (kind == 0) {
        return 0;
    }

    missing_hammers = (int16_t)(hammer_cost - col->hammers);
    if (missing_hammers < 0) {
        missing_hammers = 0;
    }
    if (missing_hammers <= 0 && missing_tools == 0) {
        return 0;
    }

    /* Base rush cost: 13 gold per missing hammer, plus tools if needed; doubled at 0 hammers */
    gold_cost = (int16_t)(missing_hammers * 13);
    if (missing_tools != 0) {
        int16_t tool_price = (int16_t)((int16_t)ovl02_nation_get_tool_price(col->nation) + 4);
        gold_cost = (int16_t)(gold_cost + tool_price * missing_tools);
    }
    if (col->hammers == 0) {
        gold_cost = (int16_t)(gold_cost << 1);
    }

    crt_strcpy(ovl02_dialog_str_0, ovl02_get_build_name((int8_t)col->building_in_production));
    ovl02_dialog_num_0 = (int32_t)gold_cost;
    treasury = ovl02_get_colony_treasury(col->nation);
    ovl02_dialog_num_1 = treasury;

    if (ovl02_get_colony_treasury(col->nation) >= (int32_t)gold_cost) {
        choice = ovl02_show_status_dialog(ovl02_str_buyme1, 5);
    } else {
        ovl02_show_status_dialog(ovl02_str_buyme0, 5);
        choice = 0;
    }

    if (choice == 2) {
        int16_t delta_hammers = (int16_t)(hammer_cost - col->hammers);
        if (delta_hammers > 0) {
            ovl02_colony_set_bought_hammers(
                col, (int16_t)(ovl02_colony_get_bought_hammers(col) + delta_hammers));
        }
        col->hammers = hammer_cost;
        ovl02_spend_treasury(col->nation, (int32_t)gold_cost);
        if (tools_needed != 0) {
            col->stock[14] = (int16_t)(col->stock[14] + missing_tools);
        }
        ovl02_poll_colony_census_deadline();
    }

    return 0;
}

/* 71. ovl02_hit_test_colony_image (0x5FC6) */
int16_t ovl02_hit_test_colony_image(void)
{
    struct Colony *col = ovl02_current_colony;
    int16_t prev_hover = ovl02_ds_0342_word;
    int16_t btn_w = 0;
    int16_t btn_h = 0;

    ovl02_ds_0342_word = -1;

    if ((int8_t)col->building_in_production >= 0) {
        ovl02_lookup_colony_text((int16_t)ovl02_word_93a2, &btn_w, &btn_h);
        if (ovl02_check_rect_contains(216, 138, btn_w, btn_h) != 0) {
            ovl02_ds_0342_word = 0;
        }
    }

    ovl02_lookup_colony_text((int16_t)ovl02_word_93a4, &btn_w, &btn_h);
    if (ovl02_check_rect_contains(270, 138, btn_w, btn_h) != 0) {
        ovl02_ds_0342_word = 1;
    }

    if (ovl02_ds_0342_word != prev_hover || mouse_input_changed != 0) {
        ovl02_routine_21da();
        ovl02_flush_screen_rect(211, 130, 211, 130, 91, 48);
    }

    if (mouse_click_event != 0) {
        if (ovl02_ds_0342_word == 0) {
            return ovl02_show_colony_purchase_offer();
        }
        if (ovl02_ds_0342_word == 1) {
            return ovl02_routine_5bd2();
        }
    }

    return 0;
}

/* 72. ovl02_toggle_colony_option (0x609E) */
int16_t ovl02_toggle_colony_option(void)
{
    if (mouse_click_event != 0) {
        ovl02_colony_option = (ovl02_colony_option == 0) ? 1 : 0;
        return ovl02_refresh_colony_census_deadlines();
    }
    return 0;
}

/* 73. ovl02_dispatch_colony_option (0x60B6) */
int16_t ovl02_dispatch_colony_option(void)
{
    switch (ovl02_message_choice) {
    case 0:
        return ovl02_toggle_colony_option();
    case 1:
        return ovl02_select_cargo_unit();
    case 2:
        return ovl02_hit_test_colony_image();
    default:
        return 0;
    }
}

/* 74. ovl02_handle_colony_unit_selection (0x60DC) */
int16_t ovl02_handle_colony_unit_selection(void)
{
    struct Colony *col = ovl02_current_colony;
    int16_t cargo_id;

    if (ovl02_panel_mode == 7) {
        if (mouse_click_event != 0 && ovl02_ds_a88c_byte == 0) {
            int16_t ship_unit = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
            int16_t shift_held = ovl02_read_shift_state();
            return ovl02_handle_warehouse_capacity_notice(
                ship_unit, (int16_t)ovl02_ds_a88d_byte, shift_held);
        }
        return 0;
    }

    cargo_id = (int16_t)(ovl02_clamp_i16(mouse_x, 0, 305) / 19);
    if (cargo_id >= 16) {
        return 0;
    }

    if (mouse_any_event == 0) {
        ovl02_ds_0b9d_byte = 1;
        if (ovl02_ds_0b9c_byte != (uint8_t)cargo_id) {
            ovl02_ds_0b9c_byte = (uint8_t)cargo_id;
            ovl02_render_colony_stock_display(0);
            ovl02_format_colony_production_text(cargo_id);
            ovl02_flush_screen_rect(0, 179, 0, 179, 305, 21);
        }
        return 0;
    }

    if (ovl02_ds_032e_word != 4 || ovl02_ds_033a_byte != (uint8_t)cargo_id) {
        ovl02_ds_032e_word = 4;
        ovl02_ds_033a_byte = (uint8_t)cargo_id;
        ovl02_poll_colony_census_deadline();
    }

    if (mouse_button_selector != 0) {
        if (mouse_click_event != 0) {
            ovl_22_thunk_1934(cargo_id);
            ovl02_show_and_refresh_colony_panel();
        }
        return 0;
    }

    if (ovl02_show_colony_slot_score(
            ovl02_find_nth_ship_at_colony(production_cache_scratch_a), cargo_id, 0, 0) == 0) {
        int16_t drag_qty;
        ovl02_show_colony_indexed_notice(cargo_id, 0, 1);
        ovl02_ds_a88c_byte = 1;
        ovl02_ds_a88d_byte = (uint8_t)cargo_id;
        drag_qty = col->stock[cargo_id];
        if (drag_qty > 100) {
            drag_qty = 100;
        }
        ovl02_ds_a88e_byte = (uint8_t)drag_qty;
        ovl02_draw_colony_sprite_shadow(cargo_id, drag_qty);
    }

    return 0;
}

/* 75. ovl02_copy_colony_text (0x622C) */
int16_t ovl02_copy_colony_text(void)
{
    struct Colony *col = ovl02_current_colony;

    if (ovl02_panel_mode == 10 && mouse_click_event != 0) {
        ovl_23_thunk_1120(ovl02_str_renamecolony, col->name, ovl02_str_game, 23);
        if (ovl02_rename_buf[0] != 0) {
            crt_strcpy(col->name, ovl02_rename_buf);
            ovl02_poll_colony_census_deadline();
        }
    }
    return 0;
}

/* 76. ovl02_invalidate_build_on_click (0x6274) */
void ovl02_invalidate_build_on_click(void)
{
    if (ovl02_panel_mode == 9 && mouse_click_event != 0) {
        ovl02_build_refresh = 0;
    }
}

/* 77. ovl02_routine_628a (0x628A) */
int16_t ovl02_routine_628a(void)
{
    int16_t target_panel;

    if (mouse_new_press != 0 || mouse_any_event == 0) {
        ovl02_panel_mode = ovl02_hit_test_colony_build_panel();
        ovl02_ds_8d56_word = ovl02_panel_mode;
    }

    target_panel = ovl02_panel_mode;
    if (target_panel == 6 || target_panel == 7) {
        int16_t hovered = ovl02_hit_test_colony_build_panel();
        target_panel = hovered;
        if (hovered == 8 || hovered == 5) {
            if (ovl02_panel_mode != 7) {
                target_panel = 20;
            }
        } else if (hovered >= 0 && hovered <= 2) {
            if (ovl02_panel_mode != 6) {
                target_panel = 20;
            }
        } else {
            target_panel = 20;
        }
    }

    /* Filter hover-only updates by user tooltip settings */
    if (mouse_any_event == 0) {
        if (target_panel == 2) {
            if ((ovl02_ds_5384_byte & 0x02) != 0) {
                return 0;
            }
        } else if (target_panel == 5 || target_panel == 1) {
            if ((ovl02_ds_5384_byte & 0x01) != 0) {
                return 0;
            }
        } else {
            return 0;
        }
    }

    switch (target_panel) {
    case 0:
        return ovl02_find_colony_cargo_tile();
    case 1:
        return ovl02_handle_colony_tile_assignment();
    case 2:
        return ovl02_select_colony_worker_from_list();
    case 3:
        return ovl02_hit_test_build_selection();
    case 4:
        return ovl02_dispatch_colony_option();
    case 5:
        return ovl02_handle_colony_unit_selection();
    case 8:
        return ovl02_hit_test_colony_rect();
    case 9:
        ovl02_invalidate_build_on_click();
        return 0;
    case 10:
        return ovl02_copy_colony_text();
    default:
        return 0;
    }
}

/* 78. ovl02_handle_colony_screen_action (0x6372) */
int16_t ovl02_handle_colony_screen_action(int16_t key_code)
{
    struct Colony *col = ovl02_current_colony;
    int16_t handled = 1;

    /* Global colony screen hotkeys */
    switch (key_code) {
    case 0x1B: /* ESC: exit colony screen */
        ovl02_build_refresh = 0;
        handled = 0;
        break;

    case 0x09: /* TAB: cycle active focus panel */
        ovl02_ds_032e_word = ovl02_validate_range((int16_t)(ovl02_ds_032e_word + 1), 5);
        if (ovl02_ds_032e_word == 2 && scored_unit_count == 0) {
            ++ovl02_ds_032e_word;
        }
        if (ovl02_ds_032e_word == 3 && (ovl02_message_choice != 1 || census_flag_c == 0)) {
            ++ovl02_ds_032e_word;
        }
        ovl02_refresh_colony_census_deadlines();
        break;

    case '1':
    case '2':
    case '3':
        ovl02_ds_0338_byte = (uint8_t)(key_code - '1');
        ovl02_message_choice = ovl02_ds_0338_byte;
        if (ovl02_ds_032e_word == 3 && ovl02_message_choice != 1) {
            ovl02_ds_032e_word = 1;
        }
        ovl02_poll_colony_census_deadline();
        break;

    case '+':
    case '=':
        if (scored_unit_count == 0) {
            ovl02_show_colony_message(5, 120, 0);
        } else {
            int16_t ask_qty = (key_code == '+') ? 1 : 0;
            int16_t ship = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
            ovl02_show_colony_slot_score(ship, (int16_t)ovl02_ds_033a_byte, 1, ask_qty);
        }
        break;

    case '-':
    case '_':
        if (scored_unit_count == 0) {
            ovl02_show_colony_message(5, 120, 0);
        } else {
            int16_t ask_qty = (key_code == '_') ? 1 : 0;
            int16_t ship = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
            ovl02_handle_warehouse_capacity_notice(ship, (int16_t)ovl02_ds_033a_byte, ask_qty);
        }
        break;

    case 'B':
    case 'b':
    case 'C':
    case 'c':
        if (ovl02_message_choice != 2) {
            ovl02_message_choice = 2;
            if (ovl02_ds_032e_word == 3) {
                ovl02_ds_032e_word = 1;
            }
            ovl02_poll_colony_census_deadline();
        }
        if (key_code == 'B' || key_code == 'b') {
            ovl02_show_colony_purchase_offer();
        } else {
            ovl02_routine_5bd2();
        }
        break;

    case 'L':
    case 'l':
        if (scored_unit_count != 0) {
            ovl_08_thunk_11DE(ovl02_find_nth_ship_at_colony(production_cache_scratch_a));
            ovl02_poll_colony_census_deadline();
        }
        break;

    case 'M':
    case 'm':
        ovl02_message_choice = (uint8_t)(((int16_t)ovl02_message_choice + 1) % 3);
        ovl02_ds_0338_byte = ovl02_message_choice;
        if (ovl02_ds_032e_word == 3 && ovl02_message_choice != 1) {
            ovl02_ds_032e_word = 1;
        }
        ovl02_poll_colony_census_deadline();
        break;

    case 'N':
    case 'n':
        ovl02_colony_option = (ovl02_colony_option == 0) ? 1 : 0;
        ovl02_refresh_colony_census_deadlines();
        break;

    case 'U':
    case 'u':
        if (scored_unit_count != 0) {
            ovl_08_thunk_11D0(ovl02_find_nth_ship_at_colony(production_cache_scratch_a), 0);
            ovl02_poll_colony_census_deadline();
        }
        break;

    case 0x13B: /* F1: context-sensitive Colopedia */
        switch (ovl02_ds_032e_word) {
        case 0: {
            int16_t tx = ovl02_ds_0330_word;
            int16_t ty = ovl02_ds_0332_word;
            if (ovl02_tile_status_grid[tx * 5 + ty] != 0x10) {
                int16_t map_x = (int16_t)((int16_t)col->x + tx - 2);
                int16_t map_y = (int16_t)((int16_t)col->y + ty - 2);
                ovl_22_thunk_1428(ovl02_get_terrain_type(map_x, map_y));
            }
            break;
        }
        case 1: {
            int16_t prof = ovl02_get_player_field_40(production_query_colonist_slot);
            if (prof == 28) {
                prof = 19;
            }
            ovl_22_thunk_18DE(prof);
            break;
        }
        case 2:
            if (scored_unit_count != 0) {
                int16_t ship = ovl02_find_nth_ship_at_colony(production_cache_scratch_a);
                ovl_22_thunk_1942((int16_t)ovl02_unit_get_type(ship));
            }
            break;
        case 3:
            if (census_alive_count != 0) {
                int16_t garrison = ovl02_find_nth_cargo_unit_in_chain(
                    colony_iteration_cursor, census_threshold);
                ovl_22_thunk_1942((int16_t)ovl02_unit_get_type(garrison));
            }
            break;
        case 4:
            ovl_22_thunk_1934((int16_t)ovl02_ds_033a_byte);
            break;
        default:
            break;
        }
        ovl02_show_and_refresh_colony_panel();
        handled = 0;
        break;

    case 0x13C: /* F2..F10: advisor overlays */
    case 0x13D:
    case 0x13E:
    case 0x13F:
    case 0x140:
    case 0x141:
    case 0x142:
    case 0x143:
    case 0x144: {
        int16_t saved_colony = current_colony_flag_id;
        int16_t nation = (int16_t)col->nation;
        if (key_code == 0x13C) {
            ovl_05_thunk_140C(nation);
        } else if (key_code == 0x13D) {
            ovl_05_thunk_13FE(nation);
        } else if (key_code == 0x13E) {
            ovl_05_thunk_13F0(nation);
        } else if (key_code == 0x13F) {
            ovl_05_thunk_13E2(nation);
        } else if (key_code == 0x140) {
            ovl_05_thunk_13D4(nation);
        } else if (key_code == 0x141) {
            ovl_05_thunk_13C6(nation);
        } else if (key_code == 0x142) {
            ovl_05_thunk_13B8(nation);
        } else if (key_code == 0x143) {
            ovl_05_thunk_141A(nation);
        } else if (key_code == 0x144) {
            if ((ovl02_ds_5383_byte & 0x20) != 0) {
                ovl_05_thunk_0574();
            } else {
                ovl_05_thunk_13AA(1);
            }
        }
        ovl02_select_colony(saved_colony);
        ovl02_initialize_colony_panel(1);
        break;
    }

    default:
        handled = 0;
        break;
    }

    /* Debug / cheat mode hotkeys when bit 0x20 of DS:0x5383 is enabled */
    if ((ovl02_ds_5383_byte & 0x20) != 0) {
        switch (key_code) {
        case ' ':
            ovl_03_thunk_1950(ovl02_ds_8dc6_word);
            ovl02_initialize_colony_panel(1);
            break;

        case '!': {
            int16_t i;
            for (i = 0; i < 6; ++i) {
                col->buildings[i] = 0xFF;
            }
            ovl02_set_game_flag_bit(16, 0);
            ovl02_set_game_flag_bit(31, 0);
            ovl02_set_game_flag_bit(11, 0);
            ovl02_set_game_flag_bit(10, 0);
            ovl02_set_game_flag_bit(30, 0);
            ovl02_colony_inc_field_95(col);
            ovl02_colony_inc_field_96(col);
            ovl02_choose_random_colony_tiles();
            ovl02_initialize_colony_panel(1);
            break;
        }

        case '$':
            ovl02_nation_gold[col->nation] += 1000;
            ovl02_poll_colony_census_deadline();
            break;

        case '%':
            col->stock[ovl02_ds_033a_byte] = (int16_t)(col->stock[ovl02_ds_033a_byte] + 100);
            ovl02_poll_colony_census_deadline();
            break;

        case '^': {
            int16_t next_stock = (int16_t)(col->stock[ovl02_ds_033a_byte] - 100);
            if (next_stock < 0) {
                next_stock = 0;
            }
            col->stock[ovl02_ds_033a_byte] = next_stock;
            ovl02_poll_colony_census_deadline();
            break;
        }

        case 'S':
        case 's': {
            int16_t occ = ovl02_get_colony_status_at_rank(production_query_colonist_slot);
            ovl02_set_player_field_40(production_query_colonist_slot, occ);
            ovl02_initialize_colony_panel(1);
            break;
        }

        case 'T':
        case 't': {
            int16_t new_slot = (int8_t)col->population;
            col->population = (uint8_t)(col->population + 1);
            ovl02_assign_colonist_to_slot(new_slot, 0);
            ovl02_set_player_field_40(new_slot, 28);
            ovl02_initialize_colony_panel(1);
            break;
        }

        default:
            break;
        }
    }

    if (handled != 0) {
        ovl02_poll_colony_census_deadline();
    }

    /* Active focus-panel keyboard navigation */
    if (ovl02_ds_032e_word == 1) {
        if (key_code == 13) {
            return ovl02_handle_colony_worker_choices(0);
        }
        if (key_code == 0x14B) {
            int16_t total = (int16_t)((int8_t)col->population + census_alive_count);
            production_query_colonist_slot = ovl02_validate_range(
                (int16_t)(production_query_colonist_slot - 1), total);
            return ovl02_refresh_colony_census_deadlines();
        }
        if (key_code == 0x14D) {
            int16_t total = (int16_t)((int8_t)col->population + census_alive_count);
            production_query_colonist_slot = ovl02_validate_range(
                (int16_t)(production_query_colonist_slot + 1), total);
            return ovl02_refresh_colony_census_deadlines();
        }
        return 0;
    }

    if (ovl02_ds_032e_word == 0) {
        int16_t dx = 0;
        int16_t dy = 0;
        switch (key_code) {
        case 13:
            ovl02_assign_worker_to_colony_tile();
            break;
        case 0x147: dx = -1; dy = -1; break;
        case 0x148: dx = 0;  dy = -1; break;
        case 0x149: dx = 1;  dy = -1; break;
        case 0x14B: dx = -1; dy = 0;  break;
        case 0x14D: dx = 1;  dy = 0;  break;
        case 0x14F: dx = -1; dy = 1;  break;
        case 0x150: dx = 0;  dy = 1;  break;
        case 0x151: dx = 1;  dy = 1;  break;
        default:
            break;
        }
        if (dx != 0 || dy != 0) {
            ovl02_ds_0330_word = (int16_t)(
                ovl02_validate_range((int16_t)(ovl02_ds_0330_word + dx - 1), 3) + 1);
            ovl02_ds_0332_word = (int16_t)(
                ovl02_validate_range((int16_t)(ovl02_ds_0332_word + dy - 1), 3) + 1);
            ovl02_ds_0334_word = 0;
            return ovl02_routine_2d1c();
        }
        return 0;
    }

    if (ovl02_ds_032e_word == 4) {
        if (key_code == 0x148 || key_code == 0x14B) {
            ovl02_ds_033a_byte = (uint8_t)ovl02_validate_range(
                (int16_t)((int16_t)ovl02_ds_033a_byte - 1), 16);
            return ovl02_poll_colony_census_deadline();
        }
        if (key_code == 0x14D || key_code == 0x150) {
            ovl02_ds_033a_byte = (uint8_t)ovl02_validate_range(
                (int16_t)((int16_t)ovl02_ds_033a_byte + 1), 16);
            return ovl02_poll_colony_census_deadline();
        }
        return 0;
    }

    if (ovl02_ds_032e_word == 2) {
        switch (key_code) {
        case 13:
        case ' ':
        case 'S':
        case 's':
            production_cache_scratch_a = production_cache_scratch_b;
            ovl02_show_ship_options();
            break;

        case 0x148: /* Up */
            if (production_cache_scratch_b < 4) {
                production_cache_scratch_b = (int16_t)(production_cache_scratch_b + 4);
            } else if (production_cache_scratch_b < 8) {
                production_cache_scratch_b = (int16_t)(production_cache_scratch_b - 4);
            } else {
                production_cache_scratch_b = 0;
            }
            production_cache_scratch_b = ovl02_validate_range(
                production_cache_scratch_b, scored_unit_count);
            production_cache_scratch_a = production_cache_scratch_b;
            break;

        case 0x150: /* Down */
            if (production_cache_scratch_b >= 8) {
                production_cache_scratch_b = 3;
            } else if (production_cache_scratch_b < 4) {
                production_cache_scratch_b = (int16_t)(production_cache_scratch_b + 4);
            } else {
                production_cache_scratch_b = (int16_t)(production_cache_scratch_b - 4);
            }
            production_cache_scratch_b = ovl02_validate_range(
                production_cache_scratch_b, scored_unit_count);
            production_cache_scratch_a = production_cache_scratch_b;
            break;

        case 0x14B: /* Left */
            production_cache_scratch_b = ovl02_validate_range(
                (int16_t)(production_cache_scratch_b - 1), scored_unit_count);
            production_cache_scratch_a = production_cache_scratch_b;
            break;

        case 0x14D: /* Right */
            production_cache_scratch_b = ovl02_validate_range(
                (int16_t)(production_cache_scratch_b + 1), scored_unit_count);
            production_cache_scratch_a = production_cache_scratch_b;
            break;

        default:
            break;
        }
        return ovl02_poll_colony_census_deadline();
    }

    if (ovl02_ds_032e_word == 3 && ovl02_message_choice == 1) {
        switch (key_code) {
        case 13:
            ovl02_show_unit_options();
            break;

        case 0x148: /* Up */
            if (census_threshold < 5) {
                census_threshold = (int16_t)(census_threshold + 5);
            } else if (census_threshold < 22) {
                census_threshold = (int16_t)(census_threshold + 17);
            } else {
                census_threshold = 4;
            }
            census_threshold = ovl02_validate_range(census_threshold, census_flag_c);
            break;

        case 0x150: /* Down */
            if (census_threshold >= 22) {
                census_threshold = (int16_t)(census_threshold - 17);
            } else if (census_threshold >= 5) {
                census_threshold = 0;
            } else {
                census_threshold = 22;
            }
            census_threshold = ovl02_validate_range(census_threshold, census_flag_c);
            break;

        case 0x14B: /* Left */
            census_threshold = ovl02_validate_range(
                (int16_t)(census_threshold - 1), census_flag_c);
            break;

        case 0x14D: /* Right */
            census_threshold = ovl02_validate_range(
                (int16_t)(census_threshold + 1), census_flag_c);
            break;

        default:
            break;
        }
        return ovl02_poll_colony_census_deadline();
    }

    return 0;
}

/* 79. ovl02_routine_6c46 (0x6C46) */
int16_t ovl02_routine_6c46(int16_t arg_04)
{
    uint8_t prev_bldg_hover = ovl02_ds_0b9b_byte;
    uint8_t prev_cargo_hover = ovl02_ds_0b9d_byte;
    uint8_t prev_tile_hover = ovl02_ds_0b9f_byte;
    (void)arg_04;

    ovl02_ds_0b9b_byte = 0;
    ovl02_ds_0b9d_byte = 0;
    ovl02_ds_0b9f_byte = 0;

    ovl02_routine_628a();

    if (ovl02_ds_0b9b_byte == 0 && prev_bldg_hover != 0) {
        ovl02_draw_colony_tile_panel(1);
    }
    if (ovl02_ds_0b9d_byte == 0 && prev_cargo_hover != 0) {
        ovl02_render_colony_stock_display(1);
    }
    if (ovl02_ds_0b9f_byte == 0 && prev_tile_hover != 0) {
        ovl02_draw_colony_work_tiles(1);
    }

    if (ovl02_ds_0b9b_byte == 0) {
        ovl02_ds_0b9a_byte = 0xFE;
    }
    if (ovl02_ds_0b9d_byte == 0) {
        ovl02_ds_0b9c_byte = 0xFE;
    }
    if (ovl02_ds_0b9f_byte == 0) {
        ovl02_ds_0b9e_byte = 0xFE;
    }

    return 0;
}

/* 80. ovl02_run_colony_screen (0x6CD4) */
int16_t ovl02_run_colony_screen(int16_t colony_index)
{
    struct Colony *col;

    ovl_21_thunk_195E();
    ovl02_display_and_wait(0);
    ovl02_set_quad_2cca(0, 0, 320, 7);
    ovl02_select_colony(colony_index);
    col = ovl02_current_colony;

    production_query_colonist_slot = 0;
    ovl02_update_colony_tile_owners();
    ovl02_ds_0890_word = 1;
    ovl02_show_colony_dialog();

    if (ovl02_ds_034a_word >= 0) {
        ovl02_set_game_flag_bit(ovl02_ds_034a_word, 0);
    }
    ovl02_open_colony_action();
    ovl02_initialize_colony_panel(1);

    if (ovl02_ds_034a_word >= 0) {
        ovl02_set_game_flag_bit(ovl02_ds_034a_word, 1);
        ovl02_open_colony_action();
        ovl02_initialize_colony_panel(0);
        ovl02_play_sound_effect(84);
        ovl02_copy_screen_to_vga(8);
    }

    if (ovl02_ds_0b98_word != 0) {
        ovl02_wait_for_input_event();
        ovl02_ds_034e_word = -1;
        ovl02_ds_0070_word = 0;
        ovl_21_thunk_196C();
        ovl02_ds_0890_word = 0;
        ovl02_init_display_and_redraw();
        return 0;
    }

    /* First-visit tutorial hint 4: explain colonist terrain yield choices */
    if ((ovl02_ds_5382_byte & 0x80) != 0 && (ovl02_ds_5386_byte & 0x80) == 0) {
        int16_t occ = ovl02_get_colony_status_at_rank(0);
        int16_t primary_cargo;
        int16_t alt_cargo = 0;

        if (occ == 13) {
            primary_cargo = 16;
            alt_cargo = 0;
        } else {
            int16_t tx = 0;
            int16_t ty = 0;
            int16_t terrain;
            int16_t cargo;

            primary_cargo = occ;
            ovl02_find_tile_by_cargo(0, &tx, &ty);
            tx = (int16_t)(tx + (int16_t)col->x - 2);
            ty = (int16_t)(ty + (int16_t)col->y - 2);
            terrain = ovl02_get_terrain_type(tx, ty);
            for (cargo = 0; cargo < 8; ++cargo) {
                if (ovl02_terrain_yield_table[terrain][cargo] != 0 && cargo != occ) {
                    alt_cargo = cargo;
                }
            }
        }

        ovl_23_thunk_0438(0, ovl02_cargo_name_res[primary_cargo]);
        ovl_23_thunk_0438(1, ovl02_cargo_name_res[alt_cargo]);
        ovl02_show_status_dialog(ovl02_str_tutorial4, 5);
        ovl02_ds_5386_byte |= 0x80;
    }

    /* First-visit tutorial hint 12: explain ships docked in port */
    if ((ovl02_ds_5382_byte & 0x80) != 0 && (ovl02_ds_5387_byte & 0x80) == 0) {
        int16_t has_ship = 0;
        int16_t unit = ovl02_find_unit_at_tile((int16_t)col->x, (int16_t)col->y);
        while (unit >= 0) {
            uint8_t utype = ovl02_unit_get_type(unit);
            if (utype >= 13 && utype <= 18) {
                has_ship = 1;
            }
            unit = ovl02_get_unit_next_link(unit);
        }
        if (has_ship != 0) {
            ovl_23_thunk_0416(0, col->name);
            ovl02_show_status_dialog(ovl02_str_tutorial12, 5);
            ovl02_ds_5387_byte |= 0x80;
        }
    }

    ovl02_build_refresh = 1;
    ovl02_census_deadline_a = ovl02_get_timer_ticks() + 20;
    ovl02_set_music_driver();

    if (ovl02_ds_0828_byte != 0) {
        /* Demo / attract mode: auto-close after 600 ticks or any input */
        uint32_t start_ticks = ovl02_get_timer_ticks();
        do {
            uint32_t elapsed;
            ovl02_select_music_for_state();
            ovl02_poll_mouse_input_state();
            if (mouse_click_event != 0 || ovl02_keyboard_queue_ready() != 0) {
                ovl02_drain_input_queue();
                ovl02_notify_tile_event(5);
                ovl02_build_refresh = 0;
                ovl02_ds_53c2_word = 0;
            }
            ovl02_wait_for_mouse_release(ovl02_build_refresh);
            elapsed = ovl02_get_timer_ticks() - start_ticks;
            if ((int32_t)elapsed >= 600) {
                ovl02_build_refresh = 0;
            }
        } while (ovl02_build_refresh != 0);
    } else {
        /* Interactive colony UI event loop */
        do {
            uint32_t now;
            ovl02_select_music_for_state();
            ovl02_poll_mouse_input_state();
            now = ovl02_get_timer_ticks();

            if (mouse_new_press != 0) {
                ovl02_census_deadline_b = now + 8;
                ovl02_ds_8d58_word = 1;
            }

            if ((int32_t)(now - ovl02_census_deadline_a) >= 0) {
                ovl02_routine_2d1c();
                ovl02_census_deadline_a = now + 20;
            }

            if (ovl02_keyboard_queue_ready() != 0) {
                int16_t key = ovl02_read_key();
                if (ovl02_ds_0334_word != 0) {
                    ovl02_routine_2d1c();
                }
                ovl02_handle_colony_screen_action(key);
            }

            if (ovl02_ds_0344_word != 0 && mouse_previous_buttons == 0) {
                ovl02_clear_colony_cursor();
            }

            if (mouse_new_press != 0) {
                ovl02_display_and_wait(0);
                ovl02_format_colony_status_text(1);
            }

            if (ovl02_poll_timer_deadline() != 0) {
                ovl02_format_colony_status_text(1);
            }

            ovl02_routine_6c46(0);
            ovl02_wait_for_mouse_release(ovl02_build_refresh);
        } while (ovl02_build_refresh != 0);
    }

    ovl02_clear_colony_cursor();
    ovl02_display_and_wait(0);
    if (ovl02_ds_0348_word != 0) {
        ovl_03_thunk_1254(current_colony_flag_id);
    }

    ovl02_ds_034e_word = -1;
    ovl02_ds_0070_word = 0;
    ovl_21_thunk_196C();
    ovl02_ds_0890_word = 0;
    ovl02_init_display_and_redraw();
    return 0;
}
