#include "portable_casm.h"
#include "overlay_stubs.h"

/*
 * Overlay 26: Startup, Game Menus, Save/Load I/O, Rules Loader, and New Game Setup
 *
 * Portable C99 lift of all 28 functions from src/overlays/ovl_26.casm.
 */

/* ========================================================================= */
/* Overlay-local typed layouts for DS tables and graphics surfaces           */
/* ========================================================================= */

struct Ovl26Surface {
  uint16_t height;
  uint16_t stride;
  uint8_t *pixels;
};

struct Ovl26KingSprite {
  uint8_t pad_00[0x46];
  int16_t anchor_y;  /* +0x46 */
  int16_t anchor_x;  /* +0x48 */
};

struct Ovl26GameHead {
  uint8_t raw_00[0x0A];
  int16_t year;      /* +0x0A (DS:0x538A) */
  int16_t autumn;    /* +0x0C (DS:0x538C) */
  uint8_t raw_0e[0x18];
  uint8_t difficulty; /* +0x26 (DS:0x53A6) */
  uint8_t raw_27[0x67];
};

struct Ovl26SavePlayer {
  uint8_t name[24];     /* +0x00 */
  uint8_t country[24];  /* +0x18 */
  uint8_t flags_30;     /* +0x30 (DS:0x543E) */
  uint8_t control;      /* +0x31 (DS:0x543F) */
  uint16_t extra_32;    /* +0x32 (DS:0x5440) */
};

struct Ovl26NationState {
  uint8_t pad_00[0x2A];
  int32_t gold;               /* +0x2A (DS:0x8832) */
  uint8_t pad_2e[4];
  uint8_t departure_x;        /* +0x32 (DS:0x883A) */
  uint8_t departure_y;        /* +0x33 (DS:0x883B) */
  uint8_t relation_flags[12]; /* +0x34 (DS:0x883C) */
  uint8_t pad_40[0xFC];
};

struct Ovl26TerrainProps {
  uint16_t name_id;           /* +0x00 (DS:0x2F74) */
  uint8_t movement;           /* +0x02 (DS:0x2F76) */
  uint8_t defense;            /* +0x03 (DS:0x2F77) */
  uint8_t rule_04;            /* +0x04 (DS:0x2F78) */
  uint8_t rule_05;            /* +0x05 (DS:0x2F79) */
  uint8_t max_yield;          /* +0x06 (DS:0x2F7A) */
  uint8_t yields[9];          /* +0x07 (DS:0x2F7B) */
};

struct Ovl26BuildingRecord {
  uint16_t name_id;           /* +0x00 (DS:0x8F82) */
  int8_t unclassified_code_02;/* +0x02 (DS:0x8F84) */
  int8_t prerequisite_flag;   /* +0x03 (DS:0x8F85) */
  int8_t next_flag;           /* +0x04 (DS:0x8F86) */
  uint8_t slot_type;          /* +0x05 (DS:0x8F87) */
  int8_t cargo_map_index;     /* +0x06 (DS:0x8F88) */
  uint8_t tool_cost_base;     /* +0x07 (DS:0x8F89) */
  uint8_t minimum_population; /* +0x08 (DS:0x8F8A) */
  uint8_t field_09;           /* +0x09 (DS:0x8F8B) */
  uint16_t hammer_cost;       /* +0x0A (DS:0x8F8C) */
};

struct Ovl26RuleLink {
  uint8_t kind;               /* +0x00 (DS:0x978C) */
  uint8_t flags;              /* +0x01 (DS:0x978D) */
  uint8_t successor;          /* +0x02 (DS:0x978E) */
  uint8_t category;           /* +0x03 (DS:0x978F) */
  uint16_t extra;             /* +0x04 (DS:0x9790) */
};

struct Ovl26UnitTypeFull {
  uint16_t name_id;           /* +0x00 (DS:0x5230) */
  uint8_t field_02;           /* +0x02 (DS:0x5232) */
  uint8_t field_03;           /* +0x03 (DS:0x5233) */
  uint8_t move_budget;        /* +0x04 (DS:0x5234) */
  uint8_t combat_defense_base;/* +0x05 (DS:0x5235) */
  uint8_t combat_attack_base; /* +0x06 (DS:0x5236) */
  uint8_t pop_score;          /* +0x07 (DS:0x5237) */
  uint8_t field_08;           /* +0x08 (DS:0x5238) */
  uint8_t hammer_cost;        /* +0x09 (DS:0x5239) */
  uint8_t tool_cost;          /* +0x0A (DS:0x523A) */
  uint8_t field_0b;           /* +0x0B (DS:0x523B) */
  uint8_t field_0c;           /* +0x0C (DS:0x523C) */
  uint8_t field_0d;           /* +0x0D (DS:0x523D) */
};

struct Ovl26ClassEntry {
  uint16_t name_id;           /* +0x00 (DS:0x9602) */
  uint16_t value;             /* +0x02 (DS:0x9604) */
};

struct Ovl26ProfessionEntry {
  uint16_t name_a;            /* +0x00 (DS:0x8EA2) */
  uint16_t name_b;            /* +0x02 (DS:0x8EA4) */
  uint16_t field_04;          /* +0x04 (DS:0x8EA6) */
  uint16_t field_06;          /* +0x06 (DS:0x8EA8) */
};

struct Ovl26CargoMeta {
  uint8_t fields[9];          /* DS:0x96FC (stride 9); field[1] = weight at DS:0x96FD */
};

struct Ovl26LevelEntry {
  uint16_t names[3];          /* DS:0x9632 (stride 6) */
};

struct Ovl26TribeNameEntry {
  uint16_t names[3];          /* DS:0x8D12 (stride 6) */
};

struct Ovl26FatherEntry {
  uint16_t name_id;           /* +0x00 (DS:0x9652) */
  uint8_t attrs[4];           /* +0x02..+0x05 (DS:0x9654..0x9657) */
};

struct Ovl26FindBlock {
  uint8_t reserved[30];
  uint8_t filename[13];       /* offset +0x1E in DOS find_t */
};

struct Ovl26MapDimensions {
  int16_t width;
  int16_t height;
};

/* ========================================================================= */
/* Typed DS globals, surfaces, tables, and strings                           */
/* ========================================================================= */

extern struct Ovl10Dialog *ovl26_menu_dialog;            /* DS:0x0896 */
extern uint8_t *ovl26_menu_font;                         /* DS:0x089E */
extern uint8_t *ovl26_intro_font;                        /* DS:0x268A */
extern uint8_t *ovl26_active_font;                       /* DS:0x1F9E */
extern uint16_t ovl26_dialog_font_kind;                  /* DS:0x1FA2 */
extern uint8_t *ovl26_cursor_resource;                   /* DS:0x083A */

extern struct Ovl26Surface ovl26_scratch_surface;        /* DS:0x8330 */
extern struct Ovl26Surface ovl26_screen_surface;         /* DS:0x2DA8 */
extern struct Ovl26Surface ovl26_background_surface;     /* DS:0x839E */
extern struct Ovl26Surface ovl26_wood_surface;           /* DS:0x93F0 */
extern struct Ovl26Surface ovl26_parch_surface;          /* DS:0x93F8 */
extern struct Ovl26Surface ovl26_open_surface;           /* DS:0x9400 */
extern struct Ovl26Surface ovl26_map_surface;            /* DS:0x85A8 */
extern struct Ovl26Surface *ovl26_dialog_bg_surface;     /* DS:0x1F6C */
extern struct Ovl26Surface *ovl26_dialog_bg_copy_a;      /* DS:0x14BA */
extern struct Ovl26Surface *ovl26_dialog_bg_copy_b;      /* DS:0x082C */
extern struct Ovl26Surface *ovl26_parch_bg_ptr;          /* DS:0x082E */

extern uint8_t ovl26_vga_palette_buf[768];               /* VRAM 0xA000:0xFC00 */
extern uint8_t ovl26_vga_framebuffer[];                  /* VRAM 0xA000:0x0000 */

extern uint8_t *ovl26_map_terrain_layer;                 /* DS:0x015C */
extern uint8_t *ovl26_map_mask_layer;                    /* DS:0x0160 */
extern uint8_t *ovl26_map_visitor_layer;                 /* DS:0x0164 */
extern uint8_t *ovl26_map_fourth_layer;                  /* DS:0x0168 */
extern uint8_t *ovl26_terrain_sprite_sheet;              /* DS:0x016C */
extern uint32_t ovl26_map_layer_bytes;                   /* DS:0x0180 */
extern uint16_t ovl26_map_cursor_offset;                 /* DS:0x85A4 */
extern uint16_t ovl26_map_cursor_layer;                  /* DS:0x85A6 */
extern uint16_t ovl26_ds_018c;                           /* DS:0x018C */

extern int16_t intro_text_x;                             /* DS:0x1F4A */
extern int16_t intro_text_width;                         /* DS:0x1F4C */
extern int16_t intro_text_right;                         /* DS:0x1F4E */
extern int16_t intro_text_y;                             /* DS:0x1F50 */
extern int16_t intro_text_bottom;                        /* DS:0x1F52 */
extern uint16_t ovl26_multi_select_mask;                 /* DS:0x1F54 */
extern uint8_t ovl26_dialog_flags_1f56;                  /* DS:0x1F56 */
extern int16_t intro_style_primary;                      /* DS:0x1F40 */
extern int16_t intro_style_secondary;                    /* DS:0x1F42 */
extern int16_t intro_style_accent;                       /* DS:0x1F44 */
extern int16_t intro_style_border;                       /* DS:0x1F46 */
extern int16_t intro_style_background;                   /* DS:0x1F48 */
extern int16_t intro_display_restore;                    /* DS:0x1F64 */

extern uint8_t ovl26_dialog_default_left;                /* DS:0x0830 */
extern uint8_t ovl26_dialog_default_right;               /* DS:0x0831 */
extern uint8_t ovl26_dialog_default_width;               /* DS:0x0832 */
extern uint8_t dialog_default_y;                         /* DS:0x0833 */
extern uint8_t ovl26_dialog_default_bottom;              /* DS:0x0834 */
extern uint8_t ovl26_dialog_default_primary;             /* DS:0x0835 */
extern uint8_t ovl26_dialog_default_accent;              /* DS:0x0837 */
extern uint8_t ovl26_dialog_default_border;              /* DS:0x0838 */
extern uint8_t ovl26_dialog_default_background;          /* DS:0x0839 */

extern uint16_t ovl26_ds_14a4;                           /* DS:0x14A4 */
extern uint16_t ovl26_ds_14a8;                           /* DS:0x14A8 */
extern uint16_t ovl26_ds_14ae;                           /* DS:0x14AE */
extern uint16_t ovl26_ds_14b0;                           /* DS:0x14B0 */
extern uint16_t ovl26_ds_14b2;                           /* DS:0x14B2 */
extern uint16_t ovl26_ds_14b4;                           /* DS:0x14B4 */
extern uint16_t ovl26_ds_14b6;                           /* DS:0x14B6 */
extern uint16_t ovl26_ds_14b8;                           /* DS:0x14B8 */

extern uint16_t ovl26_sound_opt_a0;                      /* DS:0x00A0 */
extern uint16_t ovl26_sound_opt_a4;                      /* DS:0x00A4 */
extern uint16_t ovl26_ds_0104;                           /* DS:0x0104 */
extern uint16_t ovl26_map_gen_error_code;                /* DS:0x0158 */
extern int16_t save_format_selector;                     /* DS:0x015A */
extern int16_t save_format_version;                      /* DS:0x081A */
extern uint16_t ovl26_error_code;                        /* DS:0x0822 */
extern uint8_t ovl26_autoplay_flag;                      /* DS:0x0828 */
extern uint8_t ovl26_end_turn_flag;                      /* DS:0x0829 */
extern uint8_t ovl26_skip_intro_video_flag;              /* DS:0x082A */
extern uint16_t ovl26_pedia_misc_count;                  /* DS:0x0846 */
extern uint16_t ovl26_colony_flag_state;                 /* DS:0x0372 */
extern uint16_t ovl26_word_table_1e7e[5];                /* DS:0x1E7E */
extern uint16_t ovl26_custom_map_flag;                   /* DS:0x2174 */
extern uint8_t ovl26_sound_cfg_driver;                   /* DS:0x2608 */
extern int16_t ovl26_sound_cfg_param;                    /* DS:0x260A */
extern int16_t ovl26_sound_cfg_words[6];                 /* DS:0x260C..0x2616 */
extern uint16_t ovl26_save_summary_format_id;            /* DS:0x2DE0 */

extern uint16_t ovl26_head_flags_lo;                     /* DS:0x5380 */
extern uint8_t ovl26_head_flags_hi;                      /* DS:0x5381 */
extern uint8_t ovl26_game_options_low;                   /* DS:0x5382 */
extern uint8_t ovl26_cheat_options_byte;                 /* DS:0x5383 */
extern uint16_t ovl26_sound_options_word;                /* DS:0x5386 */
extern uint16_t ovl26_head_save_slot;                    /* DS:0x5388 */
extern uint16_t ovl26_active_nation;                     /* DS:0x5394 */
extern uint16_t ovl26_view_nation;                       /* DS:0x5396 */
extern uint16_t ovl26_show_all_nations;                  /* DS:0x53A2 */
extern int16_t ovl26_forced_view_nation;                 /* DS:0x53A4 */
extern uint8_t ovl26_indian_nation_count;                /* DS:0x53A7 */
extern uint8_t ovl26_european_power_count;               /* DS:0x53A8 */
extern uint8_t ovl26_father_owners[25];                  /* DS:0x53A9 */
extern uint16_t ovl26_game_active;                       /* DS:0x53C2 */
extern int16_t ovl26_nation_relations[4];                /* DS:0x53C8 */
extern uint16_t ovl26_rebel_sentiment_pct;               /* DS:0x53D0 */
extern int16_t ovl26_last_colony_viewed;                 /* DS:0x53D4 */
extern int16_t ovl26_last_unit_viewed;                   /* DS:0x53D6 */
extern uint16_t ovl26_last_tribe_viewed;                 /* DS:0x53D8 */
extern uint16_t ovl26_ref_forces[4];                     /* DS:0x53DA (regulars, dragoons, artillery, man-o-war) */
extern uint16_t ovl26_ref_losses[4];                     /* DS:0x53E2 */
extern uint16_t ovl26_price_accumulators[16];            /* DS:0x53EA */
extern uint8_t ovl26_extra_flags_540a[4];                /* DS:0x540A */

extern uint16_t game_random_seed;                        /* DS:0x83A6 */
extern uint16_t ovl26_seed_extra_83a8;                   /* DS:0x83A8 */
extern uint16_t ovl26_saved_video_mode;                  /* DS:0x83AA */
extern uint16_t ovl26_mouse_enabled;                     /* DS:0x83AC */
extern uint16_t ovl26_seed_extra_917a;                   /* DS:0x917A */
extern uint32_t ovl26_bios_start_ticks;                  /* DS:0x8D80 */
extern uint16_t ovl26_map_scroll_rows;                   /* DS:0x017C */
extern uint16_t ovl26_map_scroll_cols;                   /* DS:0x017E */
extern uint16_t ovl26_map_overlay_count;                 /* DS:0x0184 */
extern uint16_t ovl26_visible_cols;                      /* DS:0x853E */
extern uint16_t ovl26_visible_rows;                      /* DS:0x8540 */
extern uint8_t ovl26_map_filename_buf[];                 /* DS:0x8554 */
extern uint8_t ovl26_resource_line_buf[];                /* DS:0x833C */

/* Game data arrays and save-block buffers */
extern struct Ovl26SavePlayer ovl26_players[4];          /* DS:0x540E */
extern struct Ovl26NationState ovl26_nations[4];         /* DS:0x8808 */
extern struct Ovl26TerrainProps ovl26_terrain_props[29]; /* DS:0x2F74 */
extern struct Ovl26BuildingRecord ovl26_buildings[42];   /* DS:0x8F82 */
extern struct Ovl26RuleLink ovl26_rule_links[];          /* DS:0x978C */
extern struct Ovl26UnitTypeFull ovl26_unit_types[23];    /* DS:0x5230 */
extern struct Ovl26ClassEntry ovl26_classes[8];          /* DS:0x9602 */
extern struct Ovl26ProfessionEntry ovl26_professions[28];/* DS:0x8EA2 */
extern struct Ovl26CargoMeta ovl26_cargo_meta[16];       /* DS:0x96FC */
extern struct Ovl26LevelEntry ovl26_levels[5];           /* DS:0x9632 */
extern struct Ovl26TribeNameEntry ovl26_tribe_names[8];  /* DS:0x8D12 */
extern struct Ovl26FatherEntry ovl26_fathers[25];        /* DS:0x9652 */

extern uint8_t ovl26_building_category_slots[];          /* DS:0x8D62 */
extern uint8_t ovl26_nation_personality[4][3];           /* DS:0x9566 */
extern uint8_t ovl26_country_flags[4];                   /* DS:0x0848 */
extern uint8_t ovl26_tribe_colors[8];                    /* DS:0x084C */
extern uint8_t ovl26_resource_weights[14];               /* DS:0x97B2 */
extern uint8_t ovl26_order_hotkeys[13];                  /* DS:0x54DE */
extern uint8_t ovl26_slot_occupied[10];                  /* DS:0xA60C */
extern uint8_t ovl26_default_nation_name[];              /* DS:0x9820 */
extern uint8_t ovl26_last_save_filename[];               /* DS:0x9CD2 */

extern uint16_t ovl26_other_terrain_names[5];            /* DS:0x2DB0 */
extern uint16_t ovl26_misc_resource_names[221];          /* DS:0x2DBA */
extern uint16_t ovl26_home_port_names[4];                /* DS:0x838C */
extern uint16_t ovl26_difficulty_names[5];               /* DS:0x8394 */
extern uint16_t ovl26_owner_names[4];                    /* DS:0x8D0A */
extern uint16_t ovl26_country_names[4];                  /* DS:0x8D42 */
extern uint16_t ovl26_resource_names[14];                /* DS:0x930C */
extern uint16_t ovl26_action_names[10];                  /* DS:0x932A */
extern uint16_t ovl26_value_names[4];                    /* DS:0x9340 */
extern uint16_t ovl26_attitude_names[5];                 /* DS:0x9348 */
extern uint16_t ovl26_attitudinal_names[5];              /* DS:0x9352 */
extern uint16_t ovl26_pedia_misc_names[];                /* DS:0x935C */
extern uint16_t ovl26_colony_misc_names[3];              /* DS:0x9398 */
extern uint16_t ovl26_colony_title_names[10];            /* DS:0x939E */
extern uint16_t ovl26_colony_message_names[19];          /* DS:0x93B2 */
extern uint16_t ovl26_europe_label_names[3];             /* DS:0x93D8 */
extern uint16_t ovl26_route_resource_names[9];           /* DS:0x93DE */
extern uint16_t ovl26_father_category_names[6];          /* DS:0x96E8 */
extern uint16_t ovl26_info_resource_names[4];            /* DS:0x96F4 */
extern uint16_t cargo_resource_names[20];                /* DS:0x97C0 */
extern uint16_t ovl26_nation_abbrev_names[4];            /* DS:0x97F0 */
extern uint16_t ovl26_mission_names[4];                  /* DS:0x97F8 */
extern uint16_t ovl26_season_names[2];                   /* DS:0x9800 */
extern uint16_t ovl26_order_names[13];                   /* DS:0x9804 */

/* Raw save-game serialization blocks (exact sizes & DS offsets) */
extern struct Ovl26MapDimensions ovl26_save_map_dims;    /* DS:0x853A (4 bytes) */
extern uint8_t ovl26_save_game_head[142];                /* DS:0x5380 */
extern uint8_t ovl26_save_players_raw[208];              /* DS:0x540E */
extern uint8_t ovl26_save_block_948e[24];                /* DS:0x948E */
extern uint8_t ovl26_save_colonies_raw[];                /* DS:0x5D46 (202 * colony_count) */
extern uint8_t ovl26_save_units_raw[];                   /* DS:0x3144 (28 * unit_count) */
extern uint8_t ovl26_save_nations_raw[1264];             /* DS:0x8808 */
extern uint8_t ovl26_save_tribes_raw[];                  /* DS:0x54EC (18 * tribe_count) */
extern uint8_t ovl26_save_block_5ad6[624];               /* DS:0x5AD6 */
extern uint8_t ovl26_save_block_8cfc[4];                 /* DS:0x8CFC */
extern uint8_t ovl26_save_block_9408[4];                 /* DS:0x9408 */
extern uint8_t ovl26_save_block_940c[4];                 /* DS:0x940C */
extern uint8_t ovl26_save_block_9410[4];                 /* DS:0x9410 */
extern uint8_t ovl26_save_block_9180[4];                 /* DS:0x9180 */
extern uint8_t ovl26_save_block_9414[4];                 /* DS:0x9414 */
extern uint8_t ovl26_save_block_9418[4];                 /* DS:0x9418 */
extern uint8_t ovl26_save_block_941c[8];                 /* DS:0x941C */
extern uint8_t ovl26_save_block_9424[4];                 /* DS:0x9424 */
extern uint8_t ovl26_save_block_9428[4];                 /* DS:0x9428 */
extern uint8_t ovl26_save_block_942c[4];                 /* DS:0x942C */
extern uint8_t ovl26_save_block_924c[76];                /* DS:0x924C */
extern uint8_t ovl26_save_block_947e[16];                /* DS:0x947E */
extern uint8_t ovl26_save_block_95f2[16];                /* DS:0x95F2 */
extern uint8_t ovl26_save_block_94a6[64];                /* DS:0x94A6 */
extern uint8_t ovl26_save_block_94e6[64];                /* DS:0x94E6 */
extern uint8_t ovl26_save_block_95b2[64];                /* DS:0x95B2 */
extern uint8_t ovl26_save_block_9526[64];                /* DS:0x9526 */
extern uint8_t ovl26_save_block_918c[64];                /* DS:0x918C */
extern uint8_t ovl26_save_block_9572[64];                /* DS:0x9572 */
extern uint8_t ovl26_save_block_944e[8];                 /* DS:0x944E */
extern uint8_t ovl26_save_block_0336[1];                 /* DS:0x0336 */
extern uint8_t ovl26_save_block_9184[8];                 /* DS:0x9184 */
extern uint8_t ovl26_save_block_9622[8];                 /* DS:0x9622 */
extern uint8_t ovl26_save_block_962a[8];                 /* DS:0x962A */
extern uint8_t ovl26_save_block_91cc[128];               /* DS:0x91CC */
extern uint8_t ovl26_save_block_86f6[270];               /* DS:0x86F6 */
extern uint8_t ovl26_save_block_85e8[270];               /* DS:0x85E8 */
extern uint8_t ovl26_save_block_945e[32];                /* DS:0x945E */
extern uint8_t ovl26_save_block_85c8[32];                /* DS:0x85C8 */
extern uint8_t ovl26_save_block_0190[2];                 /* DS:0x0190 */
extern uint8_t ovl26_save_far_block_888[888];            /* Far segment 0x1B22:0x0000 */

/* Resource keys, menu separators, and file strings in DS */
extern uint8_t ovl26_key_game_087c[];                    /* DS:0x087C */
extern uint8_t ovl26_key_names_0882[];                   /* DS:0x0882 */
extern uint8_t ovl26_key_labels_0888[];                  /* DS:0x0888 */
extern uint8_t ovl26_key_game_2098[];                    /* DS:0x2098 */
extern uint8_t ovl26_key_menu_209d[];                    /* DS:0x209D */
extern uint8_t ovl26_menu_sep_20a2[];                    /* DS:0x20A2 */
extern uint8_t ovl26_menu_sep_20a3[];                    /* DS:0x20A3 */
extern uint8_t ovl26_menu_sep_20a4[];                    /* DS:0x20A4 */
extern uint8_t ovl26_menu_sep_20a5[];                    /* DS:0x20A5 */
extern uint8_t ovl26_key_view_20a6[];                    /* DS:0x20A6 */
extern uint8_t ovl26_menu_sep_20ab[];                    /* DS:0x20AB */
extern uint8_t ovl26_menu_sep_20ac[];                    /* DS:0x20AC */
extern uint8_t ovl26_menu_sep_20ad[];                    /* DS:0x20AD */
extern uint8_t ovl26_menu_sep_20ae[];                    /* DS:0x20AE */
extern uint8_t ovl26_key_orders_20af[];                  /* DS:0x20AF */
extern uint8_t ovl26_menu_sep_20b6[];                    /* DS:0x20B6 */
extern uint8_t ovl26_menu_sep_20b7[];                    /* DS:0x20B7 */
extern uint8_t ovl26_menu_sep_20b8[];                    /* DS:0x20B8 */
extern uint8_t ovl26_menu_sep_20b9[];                    /* DS:0x20B9 */
extern uint8_t ovl26_key_reports_20ba[];                 /* DS:0x20BA */
extern uint8_t ovl26_menu_sep_20c2[];                    /* DS:0x20C2 */
extern uint8_t ovl26_menu_sep_20c3[];                    /* DS:0x20C3 */
extern uint8_t ovl26_menu_sep_20c4[];                    /* DS:0x20C4 */
extern uint8_t ovl26_key_trade_20c5[];                   /* DS:0x20C5 */
extern uint8_t ovl26_key_cheat_20cb[];                   /* DS:0x20CB */
extern uint8_t ovl26_menu_sep_20cf[];                    /* DS:0x20CF */
extern uint8_t ovl26_menu_sep_20d0[];                    /* DS:0x20D0 */
extern uint8_t ovl26_menu_sep_20d1[];                    /* DS:0x20D1 */
extern uint8_t ovl26_menu_sep_20d2[];                    /* DS:0x20D2 */
extern uint8_t ovl26_key_pedia_20d3[];                   /* DS:0x20D3 */
extern uint8_t ovl26_menu_sep_20d9[];                    /* DS:0x20D9 */
extern uint8_t ovl26_key_terrain_20da[];                 /* DS:0x20DA */
extern uint8_t ovl26_colony_prefix_20e2[];               /* DS:0x20E2 */
extern uint8_t ovl26_save_ext_20e9[];                    /* DS:0x20E9 */
extern uint8_t ovl26_empty_slot_20ee[];                  /* DS:0x20EE */
extern uint8_t ovl26_key_savegame_20f6[];                /* DS:0x20F6 */
extern uint8_t ovl26_key_savegood_20ff[];                /* DS:0x20FF */
extern uint8_t ovl26_key_savemem_2108[];                 /* DS:0x2108 */
extern uint8_t ovl26_key_saveerr_2110[];                 /* DS:0x2110 */
extern uint8_t ovl26_key_loadgame_211a[];                /* DS:0x211A */
extern uint8_t ovl26_key_loadgood_2123[];                /* DS:0x2123 */
extern uint8_t ovl26_key_loadnot_212c[];                 /* DS:0x212C */
extern uint8_t ovl26_key_loadold_2134[];                 /* DS:0x2134 */
extern uint8_t ovl26_key_loadsize_213c[];                /* DS:0x213C */
extern uint8_t ovl26_key_loadmem_2145[];                 /* DS:0x2145 */
extern uint8_t ovl26_key_loaderr_214d[];                 /* DS:0x214D */
extern uint8_t ovl26_label_prev_2158[];                  /* DS:0x2158 */
extern uint8_t ovl26_label_next_215f[];                  /* DS:0x215F */
extern uint8_t ovl26_key_amer2_mp_2166[];                /* DS:0x2166 */
extern int8_t ovl26_save_write_mode_2176[];              /* DS:0x2176 */
extern uint8_t ovl26_save_sig_217a[];                    /* DS:0x217A */
extern int8_t ovl26_save_inspect_mode_2183[];            /* DS:0x2183 */
extern int8_t ovl26_save_read_mode_2186[];               /* DS:0x2186 */
extern uint8_t ovl26_key_startbg_2189[];                 /* DS:0x2189 */
extern uint8_t ovl26_key_leadername_2192[];              /* DS:0x2192 */
extern uint8_t ovl26_key_nation0a_219d[];                /* DS:0x219D */
extern uint8_t ovl26_key_multi_21a6[];                   /* DS:0x21A6 */
extern uint8_t ovl26_key_seasons_21ac[];                 /* DS:0x21AC */
extern uint8_t ovl26_key_unforested_21b4[];              /* DS:0x21B4 */
extern uint8_t ovl26_key_forested_21bf[];                /* DS:0x21BF */
extern uint8_t ovl26_key_other_21c8[];                   /* DS:0x21C8 */
extern uint8_t ovl26_key_othernames_21ce[];              /* DS:0x21CE */
extern uint8_t ovl26_key_resource_21da[];                /* DS:0x21DA */
extern uint8_t ovl26_key_country_21e3[];                 /* DS:0x21E3 */
extern uint8_t ovl26_key_nationality_21eb[];             /* DS:0x21EB */
extern uint8_t ovl26_key_nationabbrev_21f7[];            /* DS:0x21F7 */
extern uint8_t ovl26_key_homeport_2204[];                /* DS:0x2204 */
extern uint8_t ovl26_key_colonyname_220d[];              /* DS:0x220D */
extern uint8_t ovl26_key_leadername_2218[];              /* DS:0x2218 */
extern uint8_t ovl26_key_mission_2223[];                 /* DS:0x2223 */
extern uint8_t ovl26_key_difficulty_222b[];              /* DS:0x222B */
extern uint8_t ovl26_key_class_2236[];                   /* DS:0x2236 */
extern uint8_t ovl26_key_building_223c[];                /* DS:0x223C */
extern uint8_t ovl26_key_scenario_2245[];                /* DS:0x2245 */
extern uint8_t ovl26_key_professions_224e[];             /* DS:0x224E */
extern uint8_t ovl26_key_cargo_2252[];                   /* DS:0x2252 */
extern uint8_t ovl26_key_unit_2258[];                    /* DS:0x2258 */
extern uint8_t ovl26_key_orders_225d[];                  /* DS:0x225D */
extern uint8_t ovl26_key_actions_2264[];                 /* DS:0x2264 */
extern uint8_t ovl26_key_values_226c[];                  /* DS:0x226C */
extern uint8_t ovl26_key_attitude_2273[];                /* DS:0x2273 */
extern uint8_t ovl26_key_attitudinal_227c[];             /* DS:0x227C */
extern uint8_t ovl26_key_levels_2288[];                  /* DS:0x2288 */
extern uint8_t ovl26_key_tribes_228f[];                  /* DS:0x228F */
extern uint8_t ovl26_key_founding_2296[];                /* DS:0x2296 */
extern uint8_t ovl26_key_fathers_229f[];                 /* DS:0x229F */
extern uint8_t ovl26_key_colors_22a7[];                  /* DS:0x22A7 */
extern uint8_t ovl26_key_info_22ae[];                    /* DS:0x22AE */
extern uint8_t ovl26_key_misc_22b3[];                    /* DS:0x22B3 */
extern uint8_t ovl26_key_route_22b8[];                   /* DS:0x22B8 */
extern uint8_t ovl26_key_cmisc_22be[];                   /* DS:0x22BE */
extern uint8_t ovl26_key_ctitle_22c4[];                  /* DS:0x22C4 */
extern uint8_t ovl26_key_cmessage_22cb[];                /* DS:0x22CB */
extern uint8_t ovl26_key_eurolabel_22d4[];               /* DS:0x22D4 */
extern uint8_t ovl26_key_miscellaneous_22de[];           /* DS:0x22DE */
extern uint8_t ovl26_key_pedia_22ec[];                   /* DS:0x22EC */
extern uint8_t ovl26_key_kinglss_22f2[];                 /* DS:0x22F2 */
extern uint8_t ovl26_key_englnd_22fa[];                  /* DS:0x22FA */
extern uint8_t ovl26_key_france_2301[];                  /* DS:0x2301 */
extern uint8_t ovl26_key_spain_2308[];                   /* DS:0x2308 */
extern uint8_t ovl26_key_dutch_230e[];                   /* DS:0x230E */
extern uint8_t ovl26_key_king1_2314[];                   /* DS:0x2314 */
extern uint8_t ovl26_key_kinglose_231a[];                /* DS:0x231A */
extern uint8_t ovl26_key_kingwin_2323[];                 /* DS:0x2323 */
extern uint8_t ovl26_key_fontking_232b[];                /* DS:0x232B */
extern uint8_t ovl26_key_viceroy_2334[];                 /* DS:0x2334 */
extern uint8_t ovl26_key_openmenu_233c[];                /* DS:0x233C */
extern uint8_t ovl26_key_beginmenu_2345[];               /* DS:0x2345 */
extern uint8_t ovl26_key_america_234f[];                 /* DS:0x234F */
extern uint8_t ovl26_pattern_mp_2357[];                  /* DS:0x2357 */
extern uint8_t ovl26_key_mapchoose_235c[];               /* DS:0x235C */
extern uint8_t ovl26_key_mapfile_2366[];                 /* DS:0x2366 */
extern uint8_t ovl26_key_loadbg_236b[];                  /* DS:0x236B */
extern uint8_t ovl26_key_openmenu_2374[];                /* DS:0x2374 */
extern uint8_t ovl26_key_viceroy_pal_237d[];             /* DS:0x237D */
extern uint8_t ovl26_key_fontintr_2389[];                /* DS:0x2389 */
extern uint8_t ovl26_key_fonttiny_2392[];                /* DS:0x2392 */
extern uint8_t ovl26_key_cursor_239b[];                  /* DS:0x239B */
extern uint8_t ovl26_key_woodtile_23a2[];                /* DS:0x23A2 */
extern uint8_t ovl26_key_parch_23ab[];                   /* DS:0x23AB */
extern uint8_t ovl26_key_opentile_23b1[];                /* DS:0x23B1 */
extern uint8_t ovl26_key_sound_col_23ba[];               /* DS:0x23BA */

/* ========================================================================= */
/* Typed 64-bit portable extern wrappers for segment/pointer ABIs            */
/* ========================================================================= */

extern void ovl26_set_menu_group_disabled(struct Ovl10Dialog *dialog, int16_t group_id, int16_t disabled); /* 0x191F:0x045C */
extern uint8_t *ovl26_alloc_terrain_sheet(int16_t sprite_count);                                           /* 0x181F:0x027C */
extern uint8_t *ovl26_load_sprite_resource(uint8_t *key, uint16_t max_bytes);                              /* 0x1A1F:0x0372 */
extern void ovl26_draw_sprite_to_surface(int16_t sprite_id, struct Ovl26Surface *dst, int16_t x, int16_t y, uint8_t *src); /* 0x181F:0x0254 */
extern void ovl26_free_far_resource(void *ptr);                                                            /* 0x191F:0x01A8 */
extern uint8_t *ovl26_format_slot_number(int16_t slot, int16_t digits, uint8_t *buffer);                   /* 0x181F:0x0E9A */
extern void ovl26_set_dialog_font(uint8_t *font, uint16_t kind);                                           /* 0x1A1F:0x07C4 */
extern int16_t ovl26_calc_string_width(int16_t spacing, uint8_t *text, uint8_t *font);                     /* 0x181F:0x0204 */
extern int16_t ovl26_show_message_box(uint8_t *section, uint8_t *key, int16_t variant);                    /* 0x181F:0x0998 */
extern int16_t ovl26_find_first_file(uint8_t *pattern, int16_t attrs, struct Ovl26FindBlock *out);         /* 0x0D1D:0x0E63 */
extern int16_t ovl26_find_next_file(struct Ovl26FindBlock *out);                                           /* 0x0D1D:0x0E58 */
extern uint16_t ovl26_write_save_signature(uint8_t *text, struct CrtStream *stream);                       /* 0x1A1F:0x0DE4 */
extern int16_t ovl26_read_save_signature(uint8_t *buffer, struct CrtStream *stream);                       /* 0x1A1F:0x0DEE */
extern uint32_t ovl26_write_far_block(struct CrtStream *stream, void *buf, uint32_t size, uint32_t count); /* 0x1A1F:0x0C9C */
extern uint32_t ovl26_read_far_block(struct CrtStream *stream, void *buf, uint32_t size, uint32_t count);  /* 0x1A1F:0x0CB4 */
extern void ovl26_seed_game_random(uint16_t seed);                                                         /* 0x181F:0x04CA */
extern int16_t ovl26_acquire_music_lock(int16_t mode);                                                     /* 0x181F:0x04DE */
extern int16_t ovl26_request_music_track(int16_t track);                                                   /* 0x181F:0x048E */
extern int16_t ovl26_load_background_image(uint8_t *key, struct Ovl26Surface *dst, int16_t flags);         /* 0x191F:0x087A */
extern int16_t ovl26_load_image_with_palette(uint8_t *key, struct Ovl26Surface *dst, int16_t flags, uint8_t *palette); /* 0x181F:0x044E */
extern void ovl26_fill_surface_solid(struct Ovl26Surface *dst, uint8_t color);                             /* 0x181F:0x0484 */
extern void ovl26_fill_rect_solid(struct Ovl26Surface *dst, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t color); /* 0x181F:0x00BA */
extern void ovl26_blit_surface_rect(struct Ovl26Surface *dst, struct Ovl26Surface *src, int16_t x, int16_t y, int16_t w, int16_t h); /* 0x181F:0x0444 */
extern void ovl26_replace_surface_color(struct Ovl26Surface *dst, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t from_c, uint8_t to_c); /* 0x1A1F:0x0DF8 */
extern void ovl26_upload_vga_palette(uint8_t *palette);                                                    /* 0x181F:0x03F4 */
extern void ovl26_read_vga_palette(uint8_t *palette);                                                      /* 0x1A1F:0x0A78 */
extern void ovl26_apply_vga_palette(int16_t first_color, uint8_t *palette);                                /* 0x1A1F:0x0A6A */
extern int16_t ovl26_read_resource_number(void);                                                           /* 0x1A1F:0x088A */
extern uint16_t ovl26_read_resource_token_string(void);                                                    /* 0x1A1F:0x0B22 */
extern uint16_t ovl26_read_resource_line_string(void);                                                     /* 0x1A1F:0x0B16 */
extern void ovl26_init_string_pool(uint16_t capacity, uint16_t flags);                                     /* 0x181F:0x000E */
extern int16_t ovl26_atoi(uint8_t *text);                                                                  /* 0x0D1D:0x08F6 */
extern struct Ovl26KingSprite *ovl26_load_king_sprite(uint8_t *key, int16_t flags);                        /* 0x191F:0x0FD0 */
extern void ovl26_draw_sprite_scaled(struct Ovl26Surface *dst, int16_t sprite_id, int16_t y, int16_t x, int16_t scale, struct Ovl26KingSprite *sprite); /* 0x181F:0x02F8 */
extern uint8_t *ovl26_load_font(uint8_t *key);                                                             /* 0x1A1F:0x0A86 */
extern int16_t ovl26_random_in_range(int16_t min_val, int16_t max_val);                                    /* 0x181F:0x04D4 */
extern int16_t ovl26_generate_starting_map(int16_t scenario);                                              /* 0x1A1F:0x083E */
extern int16_t ovl26_create_unit_i16(int16_t type, int16_t nation, int16_t x, int16_t y);                  /* 0x181F:0x095C */
extern void ovl26_init_opening_state(void);                                                                /* 0x181F:0x053C */
extern int16_t ovl26_show_report_resource(int16_t report_id);                                              /* 0x191F:0x0F8E */
extern void ovl26_configure_video_mode(int16_t video_mode);                                                /* 0x1A1F:0x0E36 */
extern void ovl26_alloc_surface(struct Ovl26Surface *surface, int16_t width, int16_t height);              /* 0x1A1F:0x0E02 */
extern void ovl26_set_display_and_screen(void);                                                            /* 0x1A1F:0x0E1E */
extern void ovl26_start_main_loop(void);                                                                   /* 0x181F:0x0398 */

/* Forward declarations for all 28 overlay functions */
int16_t initialize_game_menu(void);
uint8_t *load_terrain_sprite_sheet(uint8_t *resource_key);
int16_t initialize_terrain_graphics(void);
void format_save_filename(uint8_t *buffer, int16_t slot);
int16_t save_game_to_slot(int16_t slot);
struct Ovl23Dialog *build_save_slot_dialog(uint8_t *dialog_key, int16_t mode);
void show_save_game_dialog(void);
int16_t show_load_game_dialog(void);
int16_t choose_file_from_directory(uint8_t *dialog_file, uint8_t *dialog_key, uint8_t *file_pattern, uint8_t *selected_filename);
void restore_game_dialog_style(void);
void set_intro_dialog_style(void);
int16_t write_save_game(uint8_t *filename);
int16_t inspect_save_header(uint8_t *filename, uint8_t *header, uint8_t *details);
int16_t read_save_game(uint8_t *filename);
int16_t choose_starting_nation(void);
void read_terrain_properties(int16_t terrain);
void set_building_link_record(int16_t record_id, int16_t parent, int16_t flags, int16_t category, int16_t successor);
void set_rule_link_record(int16_t kind, int16_t flags, int16_t extra, int16_t record_id, int16_t category, int16_t successor);
void initialize_building_and_rule_links(void);
void load_game_text_and_rules(void);
void show_royal_outcome(int16_t nation, int16_t won, uint8_t *outcome_message);
void load_viceroy_resource(void);
int16_t initialize_new_game(int16_t scenario);
void restore_game_screen(void);
void restore_intro_screen(void);
int16_t show_opening_menu(void);
void reload_vga_palette(void);
void run_game_startup(void);

/* ========================================================================= */
/* 1. initialize_game_menu (0x0000)                                          */
/* ========================================================================= */

int16_t initialize_game_menu(void) {
  int16_t status = 1;
  struct Ovl10Item *cheat_hotkey_item;

  ovl26_menu_dialog = ovl_10_thunk_22D2(4000, ovl26_menu_font);
  if (ovl26_menu_dialog == 0) {
    goto done;
  }

  /* Group 1: GAME */
  if (ovl_24_thunk_1928(ovl26_key_menu_209d, ovl26_key_game_2098) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 1, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 1);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 2);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl26_menu_sep_20a2, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 3);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 4);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl26_menu_sep_20a3, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 26);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 27);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl26_menu_sep_20a4, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 28);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl26_menu_sep_20a5, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 30);
  ovl_10_thunk_233E(ovl26_menu_dialog, 1, ovl_24_thunk_191C(), 31);

  /* Group 2: VIEW */
  if (ovl_24_thunk_1928(0, ovl26_key_view_20a6) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 2, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 32);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 33);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 34);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl26_menu_sep_20ab, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 35);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl26_menu_sep_20ac, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 36);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 37);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl26_menu_sep_20ad, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 38);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 39);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 40);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 41);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl26_menu_sep_20ae, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 42);
  ovl_10_thunk_233E(ovl26_menu_dialog, 2, ovl_24_thunk_191C(), 43);

  /* Group 3: ORDERS */
  if (ovl_24_thunk_1928(0, ovl26_key_orders_20af) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 3, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x300);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x301);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x302);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x303);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x304);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl26_menu_sep_20b6, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x310);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x311);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x312);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x313);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x314);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x315);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x316);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x317);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl26_menu_sep_20b7, 255);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x320);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x321);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x322);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x323);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl26_menu_sep_20b8, 256);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x330);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl26_menu_sep_20b9, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x331);
  ovl_10_thunk_233E(ovl26_menu_dialog, 3, ovl_24_thunk_191C(), 0x332);

  /* Group 4: REPORTS */
  if (ovl_24_thunk_1928(0, ovl26_key_reports_20ba) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 4, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 64);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl26_menu_sep_20c2, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 65);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 66);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 67);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 68);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl26_menu_sep_20c3, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 69);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 70);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 71);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 72);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl26_menu_sep_20c4, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 4, ovl_24_thunk_191C(), 73);

  /* Group 5: TRADE */
  if (ovl_24_thunk_1928(0, ovl26_key_trade_20c5) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 5, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 5, ovl_24_thunk_191C(), 80);
  ovl_10_thunk_233E(ovl26_menu_dialog, 5, ovl_24_thunk_191C(), 81);
  ovl_10_thunk_233E(ovl26_menu_dialog, 5, ovl_24_thunk_191C(), 82);

  /* Group 6: CHEAT */
  if (ovl_24_thunk_1928(0, ovl26_key_cheat_20cb) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 6, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 98);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 99);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl26_menu_sep_20cf, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 101);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 102);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl26_menu_sep_20d0, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 103);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 104);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl26_menu_sep_20d1, 0);
  cheat_hotkey_item = ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 105);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 106);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl26_menu_sep_20d2, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 107);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 108);
  ovl_10_thunk_233E(ovl26_menu_dialog, 6, ovl_24_thunk_191C(), 111);
  cheat_hotkey_item->hotkey = 19;
  if ((ovl26_cheat_options_byte & 32) == 0) {
    ovl26_set_menu_group_disabled(ovl26_menu_dialog, 6, 1);
  }

  /* Group 7: COLONIZOPEDIA (right-aligned) */
  if (ovl_24_thunk_1928(0, ovl26_key_pedia_20d3) != 0) {
    goto done;
  }
  ovl_10_thunk_231A(ovl26_menu_dialog, ovl_24_thunk_191C(), 7, 1);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 112);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 113);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 114);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl26_menu_sep_20d9, 0);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 115);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 116);
  ovl_10_thunk_233E(ovl26_menu_dialog, 7, ovl_24_thunk_191C(), 117);

  status = 0;

done:
  ovl_24_thunk_1FB8();
  return status;
}

/* ========================================================================= */
/* 2. load_terrain_sprite_sheet (0x0B0A)                                     */
/* ========================================================================= */

uint8_t *load_terrain_sprite_sheet(uint8_t *resource_key) {
  uint8_t *sheet;
  uint8_t *source;
  struct Ovl26Surface tile_surface;
  int16_t index;

  sheet = ovl26_alloc_terrain_sheet(12);
  if (sheet == 0) {
    ovl26_error_code = 801;
    return 0;
  }

  source = ovl26_load_sprite_resource(resource_key, 16384);
  if (source == 0) {
    ovl26_error_code = 802;
    return 0;
  }

  tile_surface.height = 16;
  tile_surface.stride = 16;
  for (index = 0; index < 12; ++index) {
    tile_surface.pixels = sheet + (index * 256);
    ovl26_draw_sprite_to_surface(index + 1, &tile_surface, 0, 0, source);
  }

  ovl26_free_far_resource(source);
  return sheet;
}

/* ========================================================================= */
/* 3. initialize_terrain_graphics (0x0BBE)                                   */
/* ========================================================================= */

int16_t initialize_terrain_graphics(void) {
  ovl26_terrain_sprite_sheet = load_terrain_sprite_sheet(ovl26_key_terrain_20da);
  if (ovl26_terrain_sprite_sheet == 0) {
    return 1;
  }
  return 0;
}

/* ========================================================================= */
/* 4. format_save_filename (0x0BE8)                                          */
/* ========================================================================= */

void format_save_filename(uint8_t *buffer, int16_t slot) {
  crt_strcpy(buffer, ovl26_colony_prefix_20e2);
  ovl26_format_slot_number(slot, 2, buffer);
  crt_strcat(buffer, ovl26_save_ext_20e9);
}

/* ========================================================================= */
/* 5. save_game_to_slot (0x0C14)                                             */
/* ========================================================================= */

int16_t save_game_to_slot(int16_t slot) {
  uint8_t filename[80];
  format_save_filename(filename, slot);
  return write_save_game(filename);
}

/* ========================================================================= */
/* 6. build_save_slot_dialog (0x0C32)                                        */
/* ========================================================================= */

struct Ovl23Dialog *build_save_slot_dialog(uint8_t *dialog_key, int16_t mode) {
  struct Ovl26GameHead save_head;
  struct Ovl26SavePlayer players[4];
  uint8_t description[80];
  uint8_t formatted_text[80];
  struct Ovl23Dialog *dialog = 0;
  int16_t pass = 0;
  int16_t overflowed;

  ovl26_set_dialog_font(ovl26_menu_font, ovl26_dialog_font_kind);

  do {
    int16_t slot;
    overflowed = 0;
    dialog = ovl_23_thunk_1182(ovl26_key_game_087c, 0, dialog_key);
    if (dialog == 0) {
      break;
    }
    dialog->flags |= 0x01;

    for (slot = 0; overflowed == 0 && slot < mode; ++slot) {
      format_save_filename(formatted_text, slot);
      if (inspect_save_header(formatted_text, (uint8_t *)&save_head, (uint8_t *)players) == 0) {
        int16_t owner = -1;
        int16_t nation;

        ovl26_slot_occupied[slot] = 1;
        for (nation = 0; nation < 4 && owner < 0; ++nation) {
          if (players[nation].control == 0) {
            owner = nation;
          }
        }
        if (owner < 0) {
          owner = 0;
        }

        description[0] = 0;
        append_unit_type_format(description, ovl26_difficulty_names[save_head.difficulty]);
        ovl_dispatch_50(description);

        crt_strcpy(formatted_text, players[owner].name);
        while (crt_memcpy_near(formatted_text) != 0) {
          if (ovl26_calc_string_width(0, formatted_text, ovl26_menu_font) <= 100) {
            break;
          }
          formatted_text[crt_memcpy_near(formatted_text) - 1] = 0;
        }

        crt_strcat(description, formatted_text);
        ovl_dispatch_50(description);
        append_unit_type_format(description, ovl26_save_summary_format_id);
        ovl_dispatch_50(description);
        append_unit_type_format(description, ovl26_owner_names[owner]);
        ovl_dispatch_52(description);
        crt_far_strcat(description, find_nth_string_in_buf(ovl26_season_names[save_head.autumn]));
        ovl_dispatch_50(description);
        append_int_to_buf(description, save_head.year);
      } else {
        crt_strcpy(description, ovl26_empty_slot_20ee);
        ovl26_slot_occupied[slot] = 0;
      }

      ovl_23_thunk_1176(dialog, description, slot + 1);
      if (ovl26_calc_string_width(1, description, ovl26_active_font) > 304) {
        overflowed = 1;
      }
    }

    if (overflowed != 0) {
      ovl26_free_far_resource(dialog);
      dialog = 0;
    }
    ++pass;
  } while (overflowed != 0 && pass <= 1);

  ovl26_set_dialog_font(ovl26_intro_font, ovl26_dialog_font_kind);
  return dialog;
}

/* ========================================================================= */
/* 7. show_save_game_dialog (0x0EEA)                                         */
/* ========================================================================= */

void show_save_game_dialog(void) {
  uint8_t filename[80];
  struct Ovl23Dialog *dialog;
  int16_t slot;
  int16_t result;
  uint8_t *message_key;

  dialog = build_save_slot_dialog(ovl26_key_savegame_20f6, 8);
  if (dialog == 0) {
    return;
  }

  slot = ovl_23_thunk_116A(dialog) - 1;
  if (slot < 0) {
    ovl26_free_far_resource(dialog);
    return;
  }

  ovl26_free_far_resource(dialog);
  dialog = 0;

  format_save_filename(filename, slot);
  result = write_save_game(filename);
  crt_far_strcpy(ovl26_last_save_filename, filename);

  if (result == 0) {
    int16_t owner = -1;
    int16_t nation;

    for (nation = 0; nation < 4 && owner < 0; ++nation) {
      if (ovl26_players[nation].control == 0) {
        owner = nation;
      }
    }
    if (owner < 0) {
      owner = 0;
    }

    filename[0] = 0;
    append_unit_type_format(filename, ovl26_difficulty_names[difficulty]);
    ovl_dispatch_50(filename);
    crt_far_strcat(filename, ovl26_players[owner].name);
    ovl_dispatch_50(filename);
    append_unit_type_format(filename, ovl26_save_summary_format_id);
    ovl_dispatch_50(filename);
    append_unit_type_format(filename, ovl26_owner_names[owner]);
    ovl_dispatch_50(filename);
    ovl_dispatch_5E(filename);
    crt_far_strcat(filename, find_nth_string_in_buf(ovl26_season_names[autumn]));
    ovl_dispatch_50(filename);
    append_int_to_buf(filename, (int16_t)year);
    ovl_dispatch_60(filename);
    ovl_23_thunk_0416(1, filename);
    message_key = ovl26_key_savegood_20ff;
  } else if (result == 2) {
    message_key = ovl26_key_savemem_2108;
  } else {
    message_key = ovl26_key_saveerr_2110;
  }

  ovl26_show_message_box(ovl26_key_game_087c, message_key, 0);
}

/* ========================================================================= */
/* 8. show_load_game_dialog (0x10C8)                                         */
/* ========================================================================= */

int16_t show_load_game_dialog(void) {
  uint8_t filename[80];
  struct Ovl23Dialog *dialog;
  int16_t slot;
  int16_t status = 1;
  int16_t loaded;

  dialog = build_save_slot_dialog(ovl26_key_loadgame_211a, 10);
  if (dialog == 0) {
    return status;
  }

  slot = ovl_23_thunk_116A(dialog) - 1;
  if (slot < 0 || ovl26_slot_occupied[slot] == 0) {
    ovl26_free_far_resource(dialog);
    return status;
  }

  ovl26_free_far_resource(dialog);
  dialog = 0;

  format_save_filename(filename, slot);
  loaded = read_save_game(filename);
  crt_far_strcpy(ovl26_last_save_filename, filename);

  if (loaded == 0) {
    ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loadgood_2123, 0);
    status = 0;
  } else {
    switch (loaded) {
      case 2:
        ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loadnot_212c, 0);
        break;
      case 3:
        ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loadold_2134, 0);
        break;
      case 4:
        ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loadsize_213c, 0);
        break;
      case 5:
        ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loadmem_2145, 0);
        break;
      default:
        ovl26_show_message_box(ovl26_key_game_087c, ovl26_key_loaderr_214d, 0);
        status = 2;
        break;
    }
  }

  return status;
}

/* ========================================================================= */
/* 9. choose_file_from_directory (0x11E0)                                    */
/* ========================================================================= */

int16_t choose_file_from_directory(uint8_t *dialog_file,
                                   uint8_t *dialog_key,
                                   uint8_t *file_pattern,
                                   uint8_t *selected_filename) {
  struct Ovl26FindBlock find_block;
  uint8_t page_entries[10][13];
  int16_t selection = -1;
  int16_t total_files = 0;
  int16_t page_count;
  int16_t page_index = 0;
  int16_t continue_paging;
  struct Ovl23Dialog *dialog = 0;

  if (ovl26_find_first_file(file_pattern, 0, &find_block) == 0) {
    do {
      ++total_files;
    } while (ovl26_find_next_file(&find_block) == 0);
  }

  if (total_files == 0) {
    return selection;
  }

  page_count = (total_files + 9) / 10;

  do {
    int16_t page_start = page_index * 10;
    int16_t entry_end = page_start + 9;
    int16_t entry_idx = -1;
    int16_t count_on_page = 0;

    continue_paging = 0;

    if (ovl26_find_first_file(file_pattern, 0, &find_block) == 0) {
      do {
        ++entry_idx;
        if (entry_idx >= page_start && entry_idx <= entry_end) {
          crt_strcpy(page_entries[count_on_page], find_block.filename);
          ++count_on_page;
        }
      } while (ovl26_find_next_file(&find_block) == 0 && count_on_page < 10);
    }

    if (count_on_page == 0) {
      break;
    }

    dialog = ovl_23_thunk_1182(dialog_file, 0, dialog_key);
    if (dialog == 0) {
      break;
    }

    if (page_index != 0) {
      ovl_23_thunk_1176(dialog, ovl26_label_prev_2158, 98);
    }

    for (entry_idx = 0; entry_idx < count_on_page; ++entry_idx) {
      ovl_23_thunk_1176(dialog, page_entries[entry_idx], entry_idx + 1);
    }

    if (page_index < page_count - 1) {
      ovl_23_thunk_1176(dialog, ovl26_label_next_215f, 99);
    }

    selection = ovl_23_thunk_116A(dialog) - 1;
    if (selection == 97) {
      --page_index;
      continue_paging = 1;
    } else if (selection == 98) {
      ++page_index;
      continue_paging = 1;
    }

    ovl26_free_far_resource(dialog);
    dialog = 0;
  } while (continue_paging != 0);

  if (selection >= 0 && selection < 10) {
    crt_strcpy(selected_filename, page_entries[selection]);
  }

  if (dialog != 0) {
    ovl26_free_far_resource(dialog);
  }
  return selection;
}

/* ========================================================================= */
/* 10. restore_game_dialog_style (0x13E4)                                    */
/* ========================================================================= */

void restore_game_dialog_style(void) {
  intro_text_y = (int16_t)dialog_default_y;
  intro_text_bottom = (int16_t)ovl26_dialog_default_bottom;
  intro_text_x = (int16_t)ovl26_dialog_default_left;
  intro_text_right = (int16_t)ovl26_dialog_default_right;
  intro_text_width = (int16_t)ovl26_dialog_default_width;
  intro_style_primary = (int16_t)ovl26_dialog_default_primary;
  intro_style_secondary = (int16_t)ovl26_dialog_default_primary;
  intro_style_accent = (int16_t)ovl26_dialog_default_accent;
  intro_style_border = (int16_t)ovl26_dialog_default_border;
  intro_style_background = (int16_t)ovl26_dialog_default_background;
  ovl26_dialog_bg_surface = &ovl26_wood_surface;
  intro_display_restore = 1;
}

/* ========================================================================= */
/* 11. set_intro_dialog_style (0x142C)                                       */
/* ========================================================================= */

void set_intro_dialog_style(void) {
  intro_text_x = 254;
  intro_text_right = 252;
  intro_text_width = 8;
  intro_style_accent = 46;
  intro_text_y = 253;
  intro_style_border = 253;
  intro_style_primary = 55;
  intro_style_secondary = 55;
  intro_style_background = 55;
  ovl26_dialog_bg_surface = &ovl26_open_surface;
  intro_text_bottom = 0;
  intro_display_restore = 0;
}

/* ========================================================================= */
/* 12. write_save_game (0x1468)                                              */
/* ========================================================================= */

int16_t write_save_game(uint8_t *filename) {
  struct CrtStream *stream;
  int16_t status = (save_format_selector != 0) ? 2 : 1;
  int16_t version;
  uint8_t reserved_pad[4];

  stream = fwd_04AE_with_zero(filename, ovl26_save_write_mode_2176);
  if (stream == 0) {
    return status;
  }

  ovl26_write_save_signature(ovl26_save_sig_217a, stream);
  version = save_format_version;

  if (crt_fwrite((uint8_t *)&version, 2, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_save_map_dims, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_game_head, 142, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_players_raw, 208, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_948e, 24, 1, stream) == 0) goto save_failed;

  if (colony_count != 0
      && crt_fwrite(ovl26_save_colonies_raw, (uint16_t)(colony_count * 202U), 1, stream) == 0) {
    goto save_failed;
  }
  if (unit_count != 0
      && crt_fwrite(ovl26_save_units_raw, (uint16_t)(unit_count * 28U), 1, stream) == 0) {
    goto save_failed;
  }
  if (crt_fwrite(ovl26_save_nations_raw, 1264, 1, stream) == 0) goto save_failed;
  if (tribe_count != 0
      && crt_fwrite(ovl26_save_tribes_raw, (uint16_t)(tribe_count * 18U), 1, stream) == 0) {
    goto save_failed;
  }

  if (crt_fwrite(ovl26_save_block_5ad6, 624, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(&ovl26_nation_personality[0][0], 12, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_8cfc, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(wagon_train_limit_by_nation, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9408, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_940c, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9410, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9180, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9414, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9418, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_941c, 8, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9424, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9428, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_942c, 4, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_924c, 76, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_947e, 16, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_95f2, 16, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_94a6, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_94e6, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_95b2, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9526, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_918c, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9572, 64, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_944e, 8, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_0336, 1, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9184, 8, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_9622, 8, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_962a, 8, 1, stream) == 0) goto save_failed;
  if (crt_fwrite(ovl26_save_block_91cc, 128, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_visible_rows, 2, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_visible_cols, 2, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_map_overlay_count, 2, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_map_scroll_rows, 2, 1, stream) == 0) goto save_failed;
  if (crt_fwrite((uint8_t *)&ovl26_map_scroll_cols, 2, 1, stream) == 0) goto save_failed;

  if (ovl26_write_far_block(stream, ovl26_map_terrain_layer, ovl26_map_layer_bytes, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_map_mask_layer, ovl26_map_layer_bytes, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_map_visitor_layer, ovl26_map_layer_bytes, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_map_fourth_layer, ovl26_map_layer_bytes, 1) == 0) goto save_failed;

  if (ovl26_write_far_block(stream, ovl26_save_block_86f6, 270, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_save_block_85e8, 270, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_save_block_945e, 32, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_save_block_85c8, 32, 1) == 0) goto save_failed;

  ovl26_seed_game_random(game_random_seed);
  if (ovl26_write_far_block(stream, reserved_pad, 4, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, &ovl26_bios_start_ticks, 4, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_save_block_0190, 2, 1) == 0) goto save_failed;
  if (ovl26_write_far_block(stream, ovl26_save_far_block_888, 888, 1) == 0) goto save_failed;

  status = 0;

save_failed:
  file_close_impl(stream);
  if (status != 0) {
    crt_delete_dos_path(filename);
  }
  return status;
}

/* ========================================================================= */
/* 13. inspect_save_header (0x1A20)                                          */
/* ========================================================================= */

int16_t inspect_save_header(uint8_t *filename, uint8_t *header, uint8_t *details) {
  uint8_t signature[80];
  int16_t save_version;
  struct Ovl26MapDimensions dims;
  struct CrtStream *stream;
  int16_t status = (save_format_selector != 0) ? 5 : 1;

  stream = fwd_04AE_with_zero(filename, ovl26_save_inspect_mode_2183);
  if (stream == 0) {
    return status;
  }

  if (ovl26_read_save_signature(signature, stream) == 0) {
    goto done;
  }
  if (crt_strcmp(ovl26_save_sig_217a, signature) != 0) {
    status = 2;
    goto done;
  }
  if (crt_fread((uint8_t *)&save_version, 2, 1, stream) == 0) {
    goto done;
  }
  if (save_version > save_format_version) {
    status = 2;
    goto done;
  }
  if (save_version < save_format_version) {
    status = 3;
    goto done;
  }
  if (crt_fread((uint8_t *)&dims, 4, 1, stream) == 0) {
    goto done;
  }

  {
    uint32_t area = (uint32_t)((int32_t)dims.height * (int32_t)dims.width);
    if (ovl26_map_layer_bytes != 0 && area != ovl26_map_layer_bytes) {
      status = 4;
      goto done;
    }
  }

  if (crt_fread(header, 142, 1, stream) == 0) {
    goto done;
  }
  if (details != 0 && crt_fread(details, 208, 1, stream) == 0) {
    goto done;
  }

  status = 0;

done:
  file_close_impl(stream);
  return status;
}

/* ========================================================================= */
/* 14. read_save_game (0x1B20)                                               */
/* ========================================================================= */

int16_t read_save_game(uint8_t *filename) {
  uint8_t signature[80];
  struct Ovl26MapDimensions dims;
  int16_t save_version;
  int16_t status = (save_format_selector != 0) ? 5 : 1;
  int16_t allocated_layers = 0;
  uint8_t reserved_pad[4];
  struct CrtStream *stream;

  stream = fwd_04AE_with_zero(filename, ovl26_save_read_mode_2186);
  if (stream == 0) {
    return status;
  }

  if (ovl26_read_save_signature(signature, stream) == 0) goto cleanup;
  if (crt_strcmp(ovl26_save_sig_217a, signature) != 0) {
    status = 2;
    goto cleanup;
  }
  if (crt_fread((uint8_t *)&save_version, 2, 1, stream) == 0) goto cleanup;
  if (save_version > save_format_version) {
    status = 2;
    goto cleanup;
  }
  if (save_version < save_format_version) {
    status = 3;
    goto cleanup;
  }
  if (crt_fread((uint8_t *)&dims, 4, 1, stream) == 0) goto cleanup;

  {
    uint32_t area = (uint32_t)((int32_t)dims.height * (int32_t)dims.width);
    if (ovl26_map_layer_bytes != 0) {
      if (area != ovl26_map_layer_bytes) {
        status = 4;
        goto cleanup;
      }
    } else {
      crt_memcpy((uint8_t *)&ovl26_save_map_dims, (uint8_t *)&dims, 4);
      if (ovl_25_thunk_2C72(0) != 0) {
        status = 1;
        goto cleanup;
      }
      allocated_layers = 1;
    }
  }

  crt_memcpy((uint8_t *)&ovl26_save_map_dims, (uint8_t *)&dims, 4);

  if (crt_fread(ovl26_save_game_head, 142, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_players_raw, 208, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_948e, 24, 1, stream) == 0) goto cleanup;

  if (colony_count != 0
      && crt_fread(ovl26_save_colonies_raw, (uint16_t)(colony_count * 202U), 1, stream) == 0) {
    goto cleanup;
  }
  if (unit_count != 0
      && crt_fread(ovl26_save_units_raw, (uint16_t)(unit_count * 28U), 1, stream) == 0) {
    goto cleanup;
  }
  if (crt_fread(ovl26_save_nations_raw, 1264, 1, stream) == 0) goto cleanup;
  if (tribe_count != 0
      && crt_fread(ovl26_save_tribes_raw, (uint16_t)(tribe_count * 18U), 1, stream) == 0) {
    goto cleanup;
  }

  if (crt_fread(ovl26_save_block_5ad6, 624, 1, stream) == 0) goto cleanup;
  if (crt_fread(&ovl26_nation_personality[0][0], 12, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_8cfc, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(wagon_train_limit_by_nation, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9408, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_940c, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9410, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9180, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9414, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9418, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_941c, 8, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9424, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9428, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_942c, 4, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_924c, 76, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_947e, 16, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_95f2, 16, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_94a6, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_94e6, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_95b2, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9526, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_918c, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9572, 64, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_944e, 8, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_0336, 1, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9184, 8, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_9622, 8, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_962a, 8, 1, stream) == 0) goto cleanup;
  if (crt_fread(ovl26_save_block_91cc, 128, 1, stream) == 0) goto cleanup;
  if (crt_fread((uint8_t *)&ovl26_visible_rows, 2, 1, stream) == 0) goto cleanup;
  if (crt_fread((uint8_t *)&ovl26_visible_cols, 2, 1, stream) == 0) goto cleanup;
  if (crt_fread((uint8_t *)&ovl26_map_overlay_count, 2, 1, stream) == 0) goto cleanup;
  if (crt_fread((uint8_t *)&ovl26_map_scroll_rows, 2, 1, stream) == 0) goto cleanup;
  if (crt_fread((uint8_t *)&ovl26_map_scroll_cols, 2, 1, stream) == 0) goto cleanup;

  if (ovl26_read_far_block(stream, ovl26_map_terrain_layer, ovl26_map_layer_bytes, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_map_mask_layer, ovl26_map_layer_bytes, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_map_visitor_layer, ovl26_map_layer_bytes, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_map_fourth_layer, ovl26_map_layer_bytes, 1) == 0) goto cleanup;

  if (ovl26_read_far_block(stream, ovl26_save_block_86f6, 270, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_save_block_85e8, 270, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_save_block_945e, 32, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_save_block_85c8, 32, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, reserved_pad, 4, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, &ovl26_bios_start_ticks, 4, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_save_block_0190, 2, 1) == 0) goto cleanup;
  if (ovl26_read_far_block(stream, ovl26_save_far_block_888, 888, 1) == 0) goto cleanup;

  /* Sync audio flags, random seed, active independence state, and cheat menu */
  audio_paused = (int16_t)(ovl26_sound_options_word & 2);
  ovl26_sound_opt_a0 = (uint16_t)(ovl26_sound_options_word & 4);
  ovl26_sound_opt_a4 = (uint16_t)(ovl26_sound_options_word & 8);
  if (ovl26_sound_opt_a0 == 0 || audio_paused == 0 || ovl26_sound_opt_a4 == 0) {
    ovl26_acquire_music_lock(1);
  }

  ovl26_seed_game_random(game_random_seed);
  if ((ovl26_game_options_low & 1) != 0) {
    ovl_06_thunk_20D2();
  } else {
    ovl_06_thunk_20E0();
  }

  if (ovl26_menu_dialog != 0) {
    int16_t cheat_disabled = ((ovl26_cheat_options_byte & 32) == 0) ? 1 : 0;
    ovl26_set_menu_group_disabled(ovl26_menu_dialog, 6, cheat_disabled);
  }

  status = 0;

cleanup:
  file_close_impl(stream);
  if (allocated_layers != 0 && status != 0) {
    ovl26_free_far_resource(ovl26_map_terrain_layer);
    ovl26_free_far_resource(ovl26_map_mask_layer);
    ovl26_free_far_resource(ovl26_map_visitor_layer);
    ovl26_map_layer_bytes = 0;
  }
  return status;
}

/* ========================================================================= */
/* 15. choose_starting_nation (0x228E)                                       */
/* ========================================================================= */

int16_t choose_starting_nation(void) {
  int16_t background_loaded = 0;
  int16_t nation_index;
  uint8_t nation_name[80];
  int16_t i;

  if (ovl26_autoplay_flag != 0) {
    difficulty = 2;
  } else if (ovl_25_thunk_2B66() != 0) {
    return 1;
  }

  if (difficulty == 0) {
    ovl26_game_options_low |= 128;
  }

  if (ovl26_autoplay_flag != 0) {
    display_lookup_primary_index = ovl26_random_in_range(0, 3);
  } else if (ovl_25_thunk_2B74() != 0) {
    return 1;
  }

  nation_index = display_lookup_primary_index;
  if (display_lookup_primary_index > 3) {
    display_lookup_primary_index = 0;
  }

  if (ovl26_autoplay_flag == 0) {
    background_loaded = (ovl26_load_background_image(ovl26_key_startbg_2189, &ovl26_background_surface, 0) == 0) ? 1 : 0;
    if (background_loaded != 0) {
      ovl_23_thunk_040A();
      ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
      load_and_draw_image(0, 0, 0, 200, 320, 0);
    }

    if (ovl_23_thunk_1120(ovl26_key_game_087c, ovl26_players[display_lookup_primary_index].name,
                          ovl26_key_leadername_2192, 23) != 0) {
      return 1;
    }

    crt_strcpy(nation_name, ovl26_default_nation_name);
    crt_far_strcpy(ovl26_players[display_lookup_primary_index].name, nation_name);

    crt_strcpy(nation_name, ovl26_key_nation0a_219d);
    nation_name[6] = (uint8_t)(nation_name[6] + (uint8_t)display_lookup_primary_index);

    if (background_loaded != 0) {
      ovl_23_thunk_040A();
      ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
      load_and_draw_image(0, 0, 0, 200, 320, 0);
    }
    turn_overlay_dialog(nation_name);

    ++nation_name[7];
    if (background_loaded != 0) {
      ovl_23_thunk_040A();
      ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
      load_and_draw_image(0, 0, 0, 200, 320, 0);
    }
    turn_overlay_dialog(nation_name);
  }

  /* Initialize all four European nations as AI with zero gold */
  for (i = 0; i < 4; ++i) {
    ovl26_players[i].control = 1;
    ovl26_players[i].flags_30 = 0;
    ovl26_nations[i].gold = 0;
  }

  if (nation_index == 4) {
    struct Ovl23Dialog *dialog = ovl_23_thunk_1182(ovl26_key_game_087c, 0, ovl26_key_multi_21a6);
    int16_t human_count = 0;

    if (dialog == 0) {
      return 1;
    }

    for (i = 0; i < 4; ++i) {
      ovl_23_thunk_2AFE(dialog, find_nth_string_in_buf((uint16_t)get_type_value_a((uint8_t)i)), i + 1, 1);
    }

    ovl_23_thunk_116A(dialog);
    ovl26_free_far_resource(dialog);

    for (i = 0; i < 4; ++i) {
      if ((ovl26_multi_select_mask & (uint16_t)(1U << i)) != 0) {
        ++human_count;
        display_lookup_primary_index = i;
        ovl26_players[i].control = 0;
      }
    }

    if (human_count == 0) {
      display_lookup_primary_index = 0;
      ovl26_players[0].control = 0;
    }
    if (human_count > 1) {
      ovl26_head_flags_hi |= 128;
    }
  } else {
    ovl26_players[nation_index].control = 0;
  }

  return 0;
}

/* ========================================================================= */
/* 16. read_terrain_properties (0x2560)                                      */
/* ========================================================================= */

void read_terrain_properties(int16_t terrain) {
  int16_t i;

  ovl_24_thunk_191C();
  ovl26_terrain_props[terrain].name_id = ovl26_read_resource_token_string();
  ovl26_terrain_props[terrain].movement = (uint8_t)ovl26_read_resource_number();
  ovl26_terrain_props[terrain].defense = (uint8_t)ovl26_read_resource_number();
  ovl26_terrain_props[terrain].rule_04 = (uint8_t)ovl26_read_resource_number();
  ovl26_terrain_props[terrain].rule_05 = (uint8_t)ovl26_read_resource_number();
  for (i = 0; i < 9; ++i) {
    ovl26_terrain_props[terrain].yields[i] = (uint8_t)ovl26_read_resource_number();
  }
}

/* ========================================================================= */
/* 17. set_building_link_record (0x25BC)                                     */
/* ========================================================================= */

void set_building_link_record(int16_t record_id,
                              int16_t parent,
                              int16_t flags,
                              int16_t category,
                              int16_t successor) {
  ovl26_buildings[record_id].prerequisite_flag = (int8_t)parent;
  ovl26_buildings[record_id].unclassified_code_02 = (int8_t)flags;
  ovl26_buildings[record_id].next_flag = (int8_t)successor;
  ovl26_buildings[record_id].cargo_map_index = (int8_t)category;
  ovl26_building_category_slots[category] = ovl26_buildings[record_id].slot_type;
}

/* ========================================================================= */
/* 18. set_rule_link_record (0x25F8)                                         */
/* ========================================================================= */

void set_rule_link_record(int16_t kind,
                          int16_t flags,
                          int16_t extra,
                          int16_t record_id,
                          int16_t category,
                          int16_t successor) {
  ovl26_rule_links[record_id].kind = (uint8_t)kind;
  ovl26_rule_links[record_id].flags = (uint8_t)flags;
  ovl26_rule_links[record_id].successor = (uint8_t)successor;
  ovl26_rule_links[record_id].extra = (uint16_t)extra;
  ovl26_rule_links[record_id].category = (uint8_t)category;
}

/* ========================================================================= */
/* 19. initialize_building_and_rule_links (0x262C)                           */
/* ========================================================================= */

void initialize_building_and_rule_links(void) {
  set_building_link_record(0, -1, -1, 0, 1);
  set_building_link_record(1, 0, -1, 0, 2);
  set_building_link_record(2, 1, -1, 0, -1);

  set_building_link_record(3, -1, -1, 1, 4);
  set_building_link_record(4, 3, -1, 1, 5);
  set_building_link_record(5, 4, -1, 1, -1);

  set_building_link_record(6, -1, -1, 2, 7);
  set_building_link_record(7, 6, -1, 2, 8);
  set_building_link_record(8, 7, -1, 2, -1);

  set_building_link_record(9, -1, -1, 3, -1);
  set_building_link_record(10, 9, -1, 3, 11);
  set_building_link_record(11, 10, -1, 3, -1);
  set_building_link_record(30, 11, -1, 3, 31);
  set_building_link_record(31, 30, -1, 3, -1);

  set_building_link_record(12, -1, -1, 4, 13);
  set_building_link_record(13, 12, -1, 4, 14);
  set_building_link_record(14, 13, -1, 4, -1);

  set_building_link_record(15, -1, -1, 5, 16);
  set_building_link_record(16, 15, -1, 5, -1);
  set_building_link_record(17, -1, -1, 5, -1);

  set_building_link_record(18, -1, -1, 6, -1);

  set_building_link_record(19, -1, -1, 7, 20);
  set_building_link_record(20, 19, -1, 7, -1);

  set_building_link_record(21, -1, -1, 8, 22);
  set_building_link_record(22, 21, -1, 8, 23);
  set_building_link_record(23, 22, -1, 8, -1);

  set_building_link_record(24, -1, -1, 9, 25);
  set_building_link_record(25, 24, -1, 9, 26);
  set_building_link_record(26, 25, -1, 9, -1);

  set_building_link_record(27, -1, -1, 10, 28);
  set_building_link_record(28, 27, -1, 10, 29);
  set_building_link_record(29, 28, -1, 10, -1);

  set_building_link_record(32, -1, -1, 11, 33);
  set_building_link_record(33, 32, -1, 11, 34);
  set_building_link_record(34, 33, -1, 11, -1);

  set_building_link_record(35, -1, -1, 12, 36);
  set_building_link_record(36, 35, -1, 12, -1);

  set_building_link_record(37, -1, -1, 13, 38);
  set_building_link_record(38, 37, -1, 13, -1);

  set_building_link_record(39, -1, -1, 14, 40);
  set_building_link_record(40, 39, -1, 14, 41);
  set_building_link_record(41, 40, -1, 14, -1);

  set_rule_link_record(0, 11, 500, 0, -1, 2);
  set_rule_link_record(0, 13, 1000, 1, -1, 2);
  set_rule_link_record(0, 14, 2000, 2, -1, 4);
  set_rule_link_record(0, 15, 3000, 3, -1, 6);
  set_rule_link_record(0, 16, 2000, 4, -1, 3);
  set_rule_link_record(0, 17, 5000, 5, -1, 8);
}

/* ========================================================================= */
/* 20. load_game_text_and_rules (0x2950)                                     */
/* ========================================================================= */

void load_game_text_and_rules(void) {
  int16_t index;
  int16_t nation;

  ovl26_init_string_pool(6700, 0);

  ovl_24_thunk_1928(ovl26_key_names_0882, ovl26_key_seasons_21ac);
  for (index = 0; index < 2; ++index) {
    ovl_24_thunk_191C();
    ovl26_season_names[index] = ovl26_read_resource_token_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_unforested_21b4);
  for (index = 0; index < 8; ++index) {
    read_terrain_properties(index);
  }

  ovl_24_thunk_1928(0, ovl26_key_forested_21bf);
  for (index = 0; index < 8; ++index) {
    read_terrain_properties(index + 8);
    ovl26_terrain_props[index + 16] = ovl26_terrain_props[index + 8];
  }

  ovl_24_thunk_1928(0, ovl26_key_other_21c8);
  for (index = 0; index < 5; ++index) {
    read_terrain_properties(index + 24);
  }

  ovl_24_thunk_1928(0, ovl26_key_othernames_21ce);
  for (index = 0; index < 5; ++index) {
    ovl_24_thunk_191C();
    ovl26_other_terrain_names[index] = ovl26_read_resource_token_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_resource_21da);
  for (index = 0; index < 14; ++index) {
    ovl_24_thunk_191C();
    ovl26_resource_names[index] = ovl26_read_resource_token_string();
    ovl26_resource_weights[index] = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_country_21e3);
  for (index = 0; index < 4; ++index) {
    ovl_24_thunk_191C();
    ovl26_country_names[index] = ovl26_read_resource_token_string();
    ovl26_country_flags[index] = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_nationality_21eb);
  for (index = 0; index < 4; ++index) {
    nation_display_words[index] = (int16_t)ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_nationabbrev_21f7);
  for (index = 0; index < 4; ++index) {
    ovl26_nation_abbrev_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_homeport_2204);
  for (index = 0; index < 4; ++index) {
    ovl26_home_port_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_colonyname_220d);
  for (index = 0; index < 4; ++index) {
    crt_far_strcpy(ovl26_players[index].country, ovl_24_thunk_191C());
  }

  ovl_24_thunk_1928(0, ovl26_key_leadername_2218);
  for (index = 0; index < 4; ++index) {
    ovl_24_thunk_191C();
    crt_far_strcpy(ovl26_players[index].name, ovl_24_thunk_1FC4());
    ovl26_nation_personality[index][0] = (uint8_t)ovl26_read_resource_number();
    ovl26_nation_personality[index][1] = (uint8_t)ovl26_read_resource_number();
    ovl26_nation_personality[index][2] = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_mission_2223);
  for (index = 0; index < 4; ++index) {
    ovl26_mission_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_difficulty_222b);
  for (index = 0; index < 5; ++index) {
    ovl26_difficulty_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_class_2236);
  for (index = 0; index < 8; ++index) {
    ovl_24_thunk_191C();
    ovl26_classes[index].name_id = ovl26_read_resource_token_string();
    ovl26_classes[index].value = (uint16_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_building_223c);
  for (index = 0; index < 42; ++index) {
    ovl_24_thunk_191C();
    ovl26_buildings[index].name_id = ovl26_read_resource_token_string();
    ovl26_buildings[index].hammer_cost = (uint16_t)ovl26_read_resource_number();
    ovl26_buildings[index].tool_cost_base = (uint8_t)ovl26_read_resource_number();
    ovl26_buildings[index].slot_type = (uint8_t)ovl26_read_resource_number();
    ovl26_buildings[index].minimum_population = (uint8_t)ovl26_read_resource_number();
    ovl26_buildings[index].field_09 = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_scenario_2245);
  ovl_24_thunk_191C();
  ovl_24_thunk_1FC4();
  for (nation = 0; nation < 4; ++nation) {
    ovl26_nations[nation].departure_x = (uint8_t)ovl26_read_resource_number();
    ovl26_nations[nation].departure_y = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_professions_224e);
  for (index = 0; index < 28; ++index) {
    ovl_24_thunk_191C();
    ovl26_professions[index].name_a = ovl26_read_resource_token_string();
    ovl26_professions[index].name_b = ovl26_read_resource_token_string();
    ovl26_professions[index].field_04 = (uint8_t)ovl26_read_resource_number();
    ovl26_professions[index].field_06 = (uint16_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_cargo_2252);
  for (index = 0; index < 20; ++index) {
    ovl_24_thunk_191C();
    cargo_resource_names[index] = ovl26_read_resource_token_string();
    if (index < 16) {
      int16_t k;
      for (k = 0; k < 9; ++k) {
        ovl26_cargo_meta[index].fields[k] = (uint8_t)ovl26_read_resource_number();
      }
    }
  }

  /* Precompute max weighted resource yield for each terrain type */
  for (index = 0; index < 29; ++index) {
    int16_t maximum = 0;
    int16_t rec_type;
    for (rec_type = 1; rec_type < 9; ++rec_type) {
      int16_t weight = (int16_t)(int8_t)ovl26_cargo_meta[rec_type].fields[1];
      int16_t score = (int16_t)ovl26_terrain_props[index].yields[rec_type] * weight;
      if (score > maximum) {
        maximum = score;
      }
    }
    ovl26_terrain_props[index].max_yield = (uint8_t)maximum;
  }

  ovl_24_thunk_1928(0, ovl26_key_unit_2258);
  for (index = 0; index < 23; ++index) {
    int16_t moves;
    ovl_24_thunk_191C();
    ovl26_unit_types[index].name_id = ovl26_read_resource_token_string();
    ovl26_unit_types[index].field_02 = (uint8_t)ovl26_read_resource_number();
    moves = ovl26_read_resource_number();
    ovl26_unit_types[index].move_budget = (uint8_t)(moves * 3);
    ovl26_unit_types[index].combat_attack_base = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].combat_defense_base = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].pop_score = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].field_08 = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].hammer_cost = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].tool_cost = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].field_0b = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].field_0c = (uint8_t)ovl26_read_resource_number();
    ovl26_unit_types[index].field_0d = ovl_24_thunk_2B2E();
  }

  ovl_24_thunk_1928(ovl26_key_names_0882, ovl26_key_orders_225d);
  for (index = 0; index < 13; ++index) {
    uint8_t *cursor;
    ovl_24_thunk_191C();
    ovl26_order_names[index] = ovl26_read_resource_token_string();
    cursor = ovl_24_thunk_1FC4();
    while (*cursor == ' ') {
      ++cursor;
    }
    ovl26_order_hotkeys[index] = *cursor;
  }

  ovl_24_thunk_1928(0, ovl26_key_actions_2264);
  for (index = 0; index < 10; ++index) {
    ovl26_action_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_values_226c);
  for (index = 0; index < 4; ++index) {
    ovl26_value_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_attitude_2273);
  for (index = 0; index < 5; ++index) {
    ovl26_attitude_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_attitudinal_227c);
  for (index = 0; index < 5; ++index) {
    ovl26_attitudinal_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_levels_2288);
  for (index = 0; index < 5; ++index) {
    ovl_24_thunk_191C();
    ovl26_levels[index].names[0] = ovl26_read_resource_token_string();
    ovl26_levels[index].names[1] = ovl26_read_resource_token_string();
    ovl26_levels[index].names[2] = ovl26_read_resource_token_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_tribes_228f);
  for (index = 0; index < 8; ++index) {
    ovl_24_thunk_191C();
    ovl26_tribe_names[index].names[0] = ovl26_read_resource_token_string();
    ovl26_tribe_names[index].names[1] = ovl26_read_resource_token_string();
    ovl26_tribe_names[index].names[2] = ovl26_read_resource_token_string();
    ovl26_read_resource_number();
    ovl26_tribe_colors[index] = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(0, ovl26_key_founding_2296);
  for (index = 0; index < 6; ++index) {
    ovl26_father_category_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_fathers_229f);
  for (index = 0; index < 25; ++index) {
    ovl_24_thunk_191C();
    ovl26_fathers[index].name_id = ovl26_read_resource_token_string();
    ovl26_fathers[index].attrs[0] = (uint8_t)ovl26_read_resource_number();
    ovl26_fathers[index].attrs[1] = (uint8_t)ovl26_read_resource_number();
    ovl26_fathers[index].attrs[2] = (uint8_t)ovl26_read_resource_number();
    ovl26_fathers[index].attrs[3] = (uint8_t)ovl26_read_resource_number();
  }

  if (ovl_24_thunk_1928(0, ovl26_key_colors_22a7) == 0) {
    ovl_24_thunk_191C();
    ovl26_dialog_default_left = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_right = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_width = (uint8_t)ovl26_read_resource_number();
    dialog_default_y = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_bottom = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_primary = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_accent = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_border = (uint8_t)ovl26_read_resource_number();
    ovl26_dialog_default_background = (uint8_t)ovl26_read_resource_number();
  }

  ovl_24_thunk_1928(ovl26_key_labels_0888, ovl26_key_info_22ae);
  for (index = 0; index < 4; ++index) {
    ovl26_info_resource_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_misc_22b3);
  for (index = 0; index < 221; ++index) {
    ovl26_misc_resource_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_route_22b8);
  for (index = 0; index < 9; ++index) {
    ovl26_route_resource_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_cmisc_22be);
  for (index = 0; index < 3; ++index) {
    ovl26_colony_misc_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_ctitle_22c4);
  for (index = 0; index < 10; ++index) {
    ovl26_colony_title_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_cmessage_22cb);
  for (index = 0; index < 19; ++index) {
    ovl26_colony_message_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(0, ovl26_key_eurolabel_22d4);
  for (index = 0; index < 3; ++index) {
    ovl26_europe_label_names[index] = ovl26_read_resource_line_string();
  }

  ovl_24_thunk_1928(ovl26_key_pedia_22ec, ovl26_key_miscellaneous_22de);
  ovl_24_thunk_191C();
  ovl26_pedia_misc_count = (uint16_t)ovl26_atoi(ovl26_resource_line_buf);
  for (index = 0; index < (int16_t)ovl26_pedia_misc_count; ++index) {
    ovl26_pedia_misc_names[index] = ovl26_read_resource_line_string();
  }
}

/* ========================================================================= */
/* 21. show_royal_outcome (0x32C2)                                           */
/* ========================================================================= */

void show_royal_outcome(int16_t nation, int16_t won, uint8_t *outcome_message) {
  uint8_t resource_key[20];
  uint8_t palette[768];
  uint8_t *king_font = 0;
  struct Ovl26KingSprite *sprite;
  uint16_t previous_display_mode = ovl26_colony_flag_state;

  ovl26_colony_flag_state = 0;
  intro_display_restore = 0;

  crt_strcpy(resource_key, ovl26_key_kinglss_22f2);
  append_int_to_buf(resource_key, nation);

  if (ovl26_load_image_with_palette(resource_key, &ovl26_background_surface, 0, palette) == 0) {
    int16_t saved_x, saved_y, saved_bottom;

    switch (display_lookup_primary_index) {
      case 0: crt_strcpy(resource_key, ovl26_key_englnd_22fa); break;
      case 1: crt_strcpy(resource_key, ovl26_key_france_2301); break;
      case 2: crt_strcpy(resource_key, ovl26_key_spain_2308); break;
      case 3: crt_strcpy(resource_key, ovl26_key_dutch_230e); break;
      default: break;
    }
    append_int_to_buf(resource_key, nation);

    ovl_27_thunk_1FDE();
    sprite = ovl26_load_king_sprite(resource_key, 0);
    if (sprite != 0) {
      ovl26_draw_sprite_scaled(&ovl26_background_surface, 1, sprite->anchor_y, 100, sprite->anchor_x, sprite);
    }

    if (nation == 1) {
      if (won == 1) {
        crt_strcpy(resource_key, ovl26_key_king1_2314);
        ovl26_request_music_track(62);
      } else {
        crt_strcpy(resource_key, ovl26_key_kinglose_231a);
      }
    } else {
      crt_strcpy(resource_key, ovl26_key_kingwin_2323);
    }

    ovl_27_thunk_1FDE();
    sprite = ovl26_load_king_sprite(resource_key, 0);
    if (sprite != 0) {
      ovl26_draw_sprite_scaled(&ovl26_background_surface, 1, sprite->anchor_y, 100, sprite->anchor_x, sprite);
    }

    clear_screen_and_set_viewport();
    ovl26_upload_vga_palette(palette);
    ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
    load_and_draw_image(0, 0, 0, 200, 320, 0);

    king_font = ovl26_load_font(ovl26_key_fontking_232b);
    ovl26_active_font = (king_font != 0) ? king_font : ovl26_menu_font;

    saved_x = intro_text_x;
    saved_y = intro_text_y;
    saved_bottom = intro_text_bottom;
    intro_text_x = 242;
    intro_text_y = 47;
    intro_text_bottom = 0;
    ovl26_dialog_flags_1f56 |= 24;

    turn_overlay_dialog(outcome_message);

    intro_text_x = saved_x;
    intro_text_y = saved_y;
    intro_text_bottom = saved_bottom;
    clear_screen_and_set_viewport();
    ovl26_upload_vga_palette(ovl26_vga_palette_buf);
  }

  if (king_font != 0) {
    ovl26_free_far_resource(king_font);
  }

  ovl26_active_font = ovl26_intro_font;
  intro_display_restore = 1;
  ovl26_colony_flag_state = previous_display_mode;
}

/* ========================================================================= */
/* 22. load_viceroy_resource (0x3504)                                        */
/* ========================================================================= */

void load_viceroy_resource(void) {
  uint8_t resource_key[20];

  crt_strcpy(resource_key, ovl26_key_viceroy_2334);
  if (display_lookup_primary_index == 3) {
    append_int_to_buf(resource_key, 2);
  }
  show_royal_outcome(1, 1, resource_key);
}

/* ========================================================================= */
/* 23. initialize_new_game (0x353C)                                          */
/* ========================================================================= */

int16_t initialize_new_game(int16_t scenario) {
  int16_t status = 1;
  int16_t index;
  int16_t nation;

  crt_strcpy(ovl26_map_filename_buf, ovl26_key_amer2_mp_2166);
  ovl26_head_save_slot = (uint16_t)scenario;
  game_options = 0xC600;
  ovl26_sound_options_word = 14;
  audio_paused = 1;
  audio_enabled = 1;
  ovl26_sound_opt_a4 = 1;

  ovl26_forced_view_nation = -1;
  display_lookup_secondary_index = -1;
  ovl26_last_colony_viewed = -1;
  ovl26_last_unit_viewed = -1;

  ovl26_active_nation = 0;
  ovl26_view_nation = 0;
  trade_route_count = 0;
  ovl26_show_all_nations = 0;
  ovl26_head_flags_lo = 0;
  ovl26_rebel_sentiment_pct = 0;
  ovl26_last_tribe_viewed = 0;

  for (index = 0; index < 4; ++index) {
    ovl26_nation_relations[index] = -1;
  }
  for (index = 0; index < 16; ++index) {
    ovl26_price_accumulators[index] = (uint16_t)ovl26_random_in_range(600, 1000);
  }
  for (index = 0; index < 4; ++index) {
    ovl26_ref_forces[index] = 0;
    ovl26_ref_losses[index] = 0;
  }

  crt_memset_and_labs(ovl26_extra_flags_540a, 0, 4);

  if (choose_starting_nation() != 0) {
    goto done;
  }

  /* Initialize Royal Expeditionary Force sizes from difficulty */
  ovl26_ref_forces[0] = (uint16_t)((uint16_t)difficulty * 8U + 15U);
  ovl26_ref_forces[1] = (uint16_t)(((uint16_t)difficulty + 1U) * 5U);
  ovl26_ref_forces[2] = (uint16_t)((uint16_t)difficulty * 3U + 2U);
  ovl26_ref_forces[3] = (uint16_t)((uint16_t)difficulty * 6U + 2U);

  if (ovl26_autoplay_flag == 0) {
    load_viceroy_resource();
  }

  hide_mouse_cursor();
  decode_sound_flags(57);
  process_intro_screen_events();

  status = 2;
  if (scenario == 0) {
    ovl26_ds_018c = 1;
    map_size_x = 58;
    map_size_y = 72;
    ovl26_map_cursor_offset = 4176;
    ovl26_map_cursor_layer = 0;
  }

  if (ovl_25_thunk_2C80(0) != 0) {
    goto done;
  }

  process_intro_screen_events();
  if (scenario != 0) {
    if (ovl_25_thunk_2C8E() != 0) {
      ovl26_error_code = ovl26_map_gen_error_code;
      goto done;
    }
    ovl26_fill_rect_solid(&ovl26_map_surface, 0, 0, (int16_t)map_size_x, 1, 24);
    ovl26_fill_rect_solid(&ovl26_map_surface, 0, (int16_t)map_size_y - 1, (int16_t)map_size_x, 1, 24);
  }

  process_intro_screen_events();
  ovl26_seed_game_random(game_random_seed);
  ovl26_generate_starting_map(scenario);
  process_intro_screen_events();

  ovl_21_thunk_2976();
  ovl_04_thunk_1B6C();
  ovl_20_thunk_27EA();
  ovl_20_thunk_27F8();
  process_intro_screen_events();

  crt_memset_and_labs(ovl26_father_owners, -1, 25);
  ovl26_indian_nation_count = 0;
  ovl26_european_power_count = (uint8_t)ovl26_random_in_range(1, 8);
  year = 1492;
  turn = 0;
  autumn = 0;
  ovl26_active_nation = (uint16_t)display_lookup_primary_index;
  ovl26_view_nation = (uint16_t)display_lookup_primary_index;
  if (ovl26_forced_view_nation >= 0) {
    ovl26_view_nation = (uint16_t)ovl26_forced_view_nation;
  }

  ovl26_seed_game_random(game_random_seed);

  /* Spawn starting ships and colonists for each active European power */
  for (nation = 0; nation < 4; ++nation) {
    int16_t is_human;
    int16_t unit_index;
    uint8_t dep_x;
    uint8_t dep_y;

    if (ovl26_players[nation].control == 2) {
      continue;
    }

    is_human = (ovl26_players[nation].control == 0) ? 1 : 0;

    for (index = 0; index < 12; ++index) {
      ovl26_nations[nation].relation_flags[index] = 0;
    }

    dep_x = ovl26_nations[nation].departure_x;
    dep_y = ovl26_nations[nation].departure_y;

    /* Starting ship: Caravel (13), or Merchantman (14) for the Dutch */
    unit_index = ovl26_create_unit_i16(13, nation, nation - 28, nation - 28);
    Unit[unit_index].order = 0;
    Unit[unit_index].goto_x = dep_x;
    Unit[unit_index].goto_y = dep_y;
    if (nation == 3) {
      Unit[unit_index].type = 14;
    }

    /* Starting pioneer (2), Hardy Pioneer (profession 20) for the French */
    unit_index = ovl26_create_unit_i16(2, nation, nation - 28, nation - 28);
    Unit[unit_index].order = 1;
    Unit[unit_index].goto_x = dep_x;
    Unit[unit_index].goto_y = dep_y;
    if (nation == 1) {
      Unit[unit_index].profession = 20;
    }

    /* Starting soldier (1), Veteran Soldier (21) on low difficulty or for the Spanish */
    unit_index = ovl26_create_unit_i16(1, nation, nation - 28, nation - 28);
    Unit[unit_index].order = 1;
    Unit[unit_index].goto_x = dep_x;
    Unit[unit_index].goto_y = dep_y;
    if ((is_human != 0 && difficulty <= 1) || nation == 2) {
      Unit[unit_index].profession = 21;
    }

    ovl26_map_scroll_rows = (uint16_t)dep_x;
    viewport_target_x = (int16_t)dep_x;
    ovl26_map_scroll_cols = (uint16_t)dep_y;
    viewport_target_y = (int16_t)dep_y;
    ovl26_players[nation].extra_32 = 0;
  }

  ovl_20_thunk_287C();
  while (process_intro_screen_events() == 0) {
  }

  ovl_27_thunk_1AAC();
  ovl_22_thunk_2A5C();
  ovl26_upload_vga_palette(ovl26_vga_palette_buf);
  if (ovl26_autoplay_flag == 0 && ovl26_mouse_enabled != 0) {
    show_mouse_cursor();
  }
  ovl26_request_music_track(37);
  status = 0;

done:
  if (ovl26_autoplay_flag == 0 && ovl26_mouse_enabled != 0) {
    show_mouse_cursor();
  }
  return status;
}

/* ========================================================================= */
/* 24. restore_game_screen (0x3938)                                          */
/* ========================================================================= */

void restore_game_screen(void) {
  clear_screen_and_set_viewport();
  ovl26_upload_vga_palette(ovl26_vga_palette_buf);
  restore_game_dialog_style();
}

/* ========================================================================= */
/* 25. restore_intro_screen (0x394E)                                         */
/* ========================================================================= */

void restore_intro_screen(void) {
  clear_screen_and_set_viewport();
  set_intro_dialog_style();
}

/* ========================================================================= */
/* 26. show_opening_menu (0x3958)                                            */
/* ========================================================================= */

static void ovl26_present_opening_backdrop(uint8_t *palette) {
  ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 6, 7);
  ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 9, 8);
  ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 14, 15);
  ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
  load_and_draw_image(0, 0, 0, 200, 320, 0);
  ovl26_upload_vga_palette(palette);
}

int16_t show_opening_menu(void) {
  struct Ovl26GameHead save_head;
  uint8_t filename[80];
  uint8_t palette[768];
  struct Ovl26Surface vga_surface;
  int16_t result = 1;
  int16_t redraw = 1;
  int16_t show_menu = 0;

  vga_surface.height = 200;
  vga_surface.stride = 320;
  vga_surface.pixels = ovl26_vga_framebuffer;

  ovl26_init_opening_state();

  /* Quick-resume autosave slot 10 when startup flag 0x0104 is set */
  if (ovl26_ds_0104 != 0) {
    set_word_009A(3);
    format_save_filename(filename, 10);
    if (read_save_game(filename) == 0) {
      if (ovl26_mouse_enabled != 0) {
        show_mouse_cursor();
      }
      ovl26_end_turn_flag = 1;
      result = 0;
      goto finish;
    }
  }

  /* Autoplay benchmark/demo mode */
  if (ovl26_autoplay_flag != 0) {
    format_save_filename(filename, 5);
    if (inspect_save_header(filename, (uint8_t *)&save_head, 0) == 0
        && save_head.year < 1700
        && read_save_game(filename) == 0) {
      ovl26_end_turn_flag = 1;
      result = 0;
      goto finish;
    }

    if (initialize_new_game(0) != 0) {
      goto finish;
    }
    {
      int16_t nation;
      for (nation = 0; nation < 4; ++nation) {
        ovl26_players[nation].control = 1;
      }
    }
    result = 0;
    goto finish;
  }

  /* Load opening menu artwork */
  if (ovl26_load_image_with_palette(ovl26_key_openmenu_233c, &ovl26_background_surface, 0, palette) != 0) {
    ovl26_fill_surface_solid(&ovl26_background_surface, 0);
    restore_game_screen();
    crt_far_memcpy(palette, ovl26_vga_palette_buf, 768);
    show_menu = 1;
  } else {
    if (ovl26_skip_intro_video_flag != 0) {
      ovl26_blit_surface_rect(&ovl26_background_surface, &vga_surface, 0, 0, 320, 176);
    } else {
      ovl26_upload_vga_palette(palette);
    }
    ovl26_present_opening_backdrop(palette);
    show_menu = 0;
  }

  ovl26_acquire_music_lock(51);
  ovl_01_thunk_0F3C();
  if (ovl26_autoplay_flag == 0 && ovl26_mouse_enabled != 0) {
    show_mouse_cursor();
  }

  /* Interactive opening menu loop */
  while (redraw != 0) {
    int16_t choice;
    int16_t load_result = 0;

    if (show_menu == 0) {
      set_intro_dialog_style();
    }
    ovl_01_thunk_0F3C();
    redraw = 0;
    choice = turn_overlay_dialog(ovl26_key_beginmenu_2345);

    if (choice < 1 || choice > 5) {
      goto finish;
    }

    if (choice <= 3) {
      int16_t i;
      for (i = 0; i < 5; ++i) {
        ovl26_word_table_1e7e[i] = (choice == 3) ? 1U : (uint16_t)ovl26_random_in_range(0, 3);
      }

      if (choice == 3 && ovl_25_thunk_2BE4() != 0) {
        redraw = 1;
      }

      restore_game_screen();

      if (choice == 2) {
        load_result = turn_overlay_dialog(ovl26_key_america_234f);
        if (load_result < 1) {
          redraw = 1;
        } else if (load_result > 1) {
          load_result = choose_file_from_directory(ovl26_key_mapfile_2366, ovl26_key_mapchoose_235c,
                                                   ovl26_pattern_mp_2357, filename);
          if (load_result < 0) {
            redraw = 1;
          } else if (crt_strcmp(filename, ovl26_key_amer2_mp_2166) != 0) {
            ovl26_custom_map_flag = 1;
            crt_strcpy(ovl26_key_amer2_mp_2166, filename);
          }
        }
      }

      if (redraw == 0) {
        load_result = initialize_new_game((choice == 2) ? 1 : 0);
        if (load_result == 1) {
          redraw = 1;
        } else if (load_result > 1) {
          goto finish;
        }
      }
    } else if (choice == 4) {
      /* Load saved game */
      restore_game_screen();
      if (ovl26_load_background_image(ovl26_key_loadbg_236b, &ovl26_background_surface, 0) == 0) {
        ovl_23_thunk_040A();
        ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
        load_and_draw_image(0, 0, 0, 200, 320, 0);
      }

      load_result = show_load_game_dialog();
      if (load_result == 0) {
        ovl26_end_turn_flag = 1;
        if ((ovl26_game_options_low & 1) != 0) {
          set_music_track_with_notify(3);
        } else {
          set_music_track_with_notify(1);
          set_word_0098(2);
        }
      }
      if (load_result == 1) {
        redraw = 1;
      } else if (load_result > 1) {
        goto finish;
      }
    } else if (choice == 5) {
      /* Hall of Fame / report screen */
      redraw = 1;
      restore_game_screen();
      ovl26_show_report_resource(0);
    }

    if (redraw != 0) {
      if (ovl26_load_image_with_palette(ovl26_key_openmenu_2374, &ovl26_background_surface, 0, palette) != 0) {
        ovl26_fill_surface_solid(&ovl26_background_surface, 0);
        restore_game_screen();
        crt_far_memcpy(palette, ovl26_vga_palette_buf, 768);
      } else {
        restore_intro_screen();
        ovl26_upload_vga_palette(palette);
        ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 6, 7);
        ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 9, 8);
        ovl26_replace_surface_color(&ovl26_background_surface, 0, 0, 320, 200, 14, 15);
        ovl26_blit_surface_rect(&ovl26_screen_surface, &ovl26_background_surface, 0, 0, 320, 200);
        load_and_draw_image(0, 0, 0, 200, 320, 0);
      }
    }
  }

  result = 0;

finish:
  restore_game_screen();
  return result;
}

/* ========================================================================= */
/* 27. reload_vga_palette (0x3F08)                                           */
/* ========================================================================= */

void reload_vga_palette(void) {
  uint8_t palette[768];
  ovl26_read_vga_palette(palette);
  ovl26_apply_vga_palette(0, palette);
}

/* ========================================================================= */
/* 28. run_game_startup (0x3F26)                                             */
/* ========================================================================= */

void run_game_startup(void) {
  int16_t video_mode = 19;
  uint16_t previous_video_mode;
  uint8_t *sprite;

  ovl_30_thunk_2E40();
  install_timer_isr();

  game_random_seed = (uint16_t)return_zero();
  read_key_and_dispatch();
  ovl26_seed_extra_917a = (uint16_t)return_zero();
  read_key_and_dispatch();
  ovl26_seed_extra_83a8 = (uint16_t)return_zero();
  read_key_and_dispatch();
  ovl26_bios_start_ticks = get_bios_timer_count();

  ovl26_configure_video_mode(video_mode);
  if (ovl26_skip_intro_video_flag != 0) {
    ovl26_saved_video_mode = (uint16_t)video_mode;
  } else {
    set_video_mode((uint8_t)video_mode, (video_mode == 3) ? 0 : 1);
  }

  init_mouse_driver(1, (uint8_t)video_mode);

  if (ovl_30_thunk_2E28(ovl26_key_viceroy_pal_237d, ovl26_vga_palette_buf) != 0) {
    ovl26_error_code = 19;
    goto shutdown_game;
  }

  ovl26_alloc_surface(&ovl26_scratch_surface, 32, 32);
  if (ovl26_scratch_surface.pixels == 0) {
    ovl26_error_code = 20;
    goto shutdown_game;
  }

  ovl26_alloc_surface(&ovl26_screen_surface, 320, 200);
  if (ovl26_screen_surface.pixels == 0) {
    ovl26_error_code = 20;
    goto shutdown_game;
  }

  ovl26_alloc_surface(&ovl26_background_surface, 320, 200);
  if (ovl26_background_surface.pixels == 0) {
    ovl26_error_code = 20;
    goto shutdown_game;
  }

  ovl26_set_display_and_screen();
  ovl26_fill_surface_solid(&ovl26_screen_surface, 0);

  ovl26_intro_font = ovl26_load_font(ovl26_key_fontintr_2389);
  if (ovl26_intro_font == 0) {
    ovl26_error_code = 21;
    goto shutdown_game;
  }

  ovl26_menu_font = ovl26_load_font(ovl26_key_fonttiny_2392);
  if (ovl26_menu_font == 0) {
    ovl26_error_code = 22;
    goto shutdown_game;
  }

  load_game_text_and_rules();
  initialize_building_and_rule_links();

  ovl26_ds_14a8 = (uint16_t)ovl26_dialog_default_primary;
  ovl26_ds_14a4 = (uint16_t)ovl26_dialog_default_primary;
  ovl26_ds_14b4 = (uint16_t)ovl26_dialog_default_left;
  ovl26_ds_14ae = (uint16_t)ovl26_dialog_default_left;
  ovl26_ds_14b6 = (uint16_t)ovl26_dialog_default_width;
  ovl26_ds_14b0 = (uint16_t)ovl26_dialog_default_width;
  ovl26_ds_14b8 = (uint16_t)ovl26_dialog_default_right;
  ovl26_ds_14b2 = (uint16_t)ovl26_dialog_default_right;

  ovl26_set_dialog_font(ovl26_intro_font, 4096);

  if (initialize_terrain_graphics() != 0) {
    goto shutdown_game;
  }

  ovl26_cursor_resource = ovl26_load_sprite_resource(ovl26_key_cursor_239b, 16384);
  if (ovl26_cursor_resource == 0) {
    ovl26_error_code = 23;
    goto shutdown_game;
  }

  if (ovl_27_thunk_2E10() != 0) {
    ovl26_error_code = 24;
    goto shutdown_game;
  }
  if (ovl_27_thunk_1AAC() != 0) {
    ovl26_error_code = 25;
    goto shutdown_game;
  }

  ovl26_alloc_surface(&ovl26_wood_surface, 32, 24);
  if (ovl26_wood_surface.pixels == 0) {
    ovl26_error_code = 26;
    goto shutdown_game;
  }

  ovl26_alloc_surface(&ovl26_parch_surface, 32, 24);
  if (ovl26_wood_surface.pixels == 0) {
    ovl26_error_code = 27;
    goto shutdown_game;
  }

  sprite = ovl26_load_sprite_resource(ovl26_key_woodtile_23a2, 16384);
  if (sprite == 0) {
    ovl26_error_code = 28;
    goto shutdown_game;
  }
  ovl26_draw_sprite_to_surface(1, &ovl26_wood_surface, 0, 0, sprite);
  ovl26_free_far_resource(sprite);

  sprite = ovl26_load_sprite_resource(ovl26_key_parch_23ab, 16384);
  if (sprite == 0) {
    ovl26_error_code = 29;
    goto shutdown_game;
  }
  ovl26_draw_sprite_to_surface(1, &ovl26_parch_surface, 0, 0, sprite);
  ovl26_free_far_resource(sprite);

  sprite = ovl26_load_sprite_resource(ovl26_key_opentile_23b1, 16384);
  if (sprite == 0) {
    ovl26_error_code = 30;
    goto shutdown_game;
  }
  ovl26_open_surface.stride = 32;
  ovl26_open_surface.height = 24;
  ovl26_open_surface.pixels = ovl26_scratch_surface.pixels;
  ovl26_draw_sprite_to_surface(1, &ovl26_open_surface, 0, 0, sprite);
  ovl26_free_far_resource(sprite);

  ovl26_dialog_bg_surface = &ovl26_wood_surface;
  ovl26_dialog_bg_copy_a = &ovl26_wood_surface;
  ovl26_dialog_bg_copy_b = &ovl26_wood_surface;
  ovl26_parch_bg_ptr = &ovl26_parch_surface;

  ovl_21_thunk_28DC();
  ovl_30_thunk_2E6A((int16_t)ovl26_sound_cfg_driver, ovl26_sound_cfg_param,
                    ovl26_key_sound_col_23ba,
                    ovl26_sound_cfg_words[5], ovl26_sound_cfg_words[4],
                    ovl26_sound_cfg_words[3], ovl26_sound_cfg_words[2],
                    ovl26_sound_cfg_words[1], ovl26_sound_cfg_words[0]);

  if (show_opening_menu() != 0) {
    goto shutdown_game;
  }

  ovl26_upload_vga_palette(ovl26_vga_palette_buf);
  ovl26_game_active = 1;
  ovl_30_thunk_2E5C();

  init_timer_slots(((ovl26_cheat_options_byte & 1) == 0) ? 1 : 0);
  ovl26_start_main_loop();
  advance_turn();

shutdown_game:
  ovl_30_thunk_2E4E();
  hide_mouse_cursor();
  previous_video_mode = ovl26_saved_video_mode;
  init_mouse_driver(0, 3);
  set_video_mode(3, (previous_video_mode == 3) ? 0 : 1);
  uninstall_timer_isr();
}
