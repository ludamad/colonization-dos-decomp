/* VROOMM module 06 — Founding Fathers, Continental Congress, Declaration of Independence,
 * Royal Expeditionary Force, Foreign Intervention, Tory Uprising, and Mercenaries (12,640 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_06.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Overlay-local data structures. */
struct Ovl06Colony {
    uint8_t x;
    uint8_t y;
    uint8_t name[24];
    uint8_t nation;
    uint8_t pad_1b;
    uint8_t flags;             /* bit 0 (0x01): tory uprising triggered; bit 6 (0x40): coastal */
    uint8_t pad_1d[2];
    int8_t population;
    uint8_t pad_20[152];
    int16_t stock_muskets;     /* Colony+0xB8 (stock[15]) */
    uint8_t pad_ba[8];
    int16_t field_c2;          /* Colony+0xC2 */
    int16_t field_c4;          /* Colony+0xC4 */
};

struct Ovl06Nation {
    uint8_t flags;             /* Nation+0x00 */
    uint8_t tax_rate;          /* Nation+0x01 */
    uint8_t docks[3];          /* Nation+0x02 */
    uint8_t pad_05[2];
    uint8_t father_flag_bytes[5]; /* Nation+0x07 */
    uint8_t pad_0c[2];
    int16_t credit_0e;         /* Nation+0x0E */
    uint16_t liberty_bells_total; /* Nation+0x10 */
    int16_t selected_father;   /* Nation+0x12 */
    uint8_t father_count;      /* Nation+0x14 */
    uint8_t pad_15;
    uint16_t liberty_bells_last_turn; /* Nation+0x16 */
    uint8_t pad_18;
    uint8_t rebel_percent;     /* Nation+0x19 */
    uint8_t pad_1a[6];
    int16_t field_20;          /* Nation+0x20 */
    int32_t ref_progress;      /* Nation+0x22 */
    uint8_t pad_26[4];
    int32_t treasury;          /* Nation+0x2A */
    uint8_t pad_2e[4];
    uint8_t home_x;            /* Nation+0x32 */
    uint8_t home_y;            /* Nation+0x33 */
};

struct Ovl06UnitTypeRecord {
    uint16_t name_format;      /* UnitType+0x00 */
    uint8_t pad_02[4];
    uint8_t attack_base;       /* UnitType+0x06 */
    uint8_t pad_07[7];
};

struct Ovl06FatherEntry {
    uint16_t name_format;      /* Father+0x00 */
    uint8_t category;          /* Father+0x02 */
    uint8_t year_avail[3];     /* Father+0x03..+0x05 */
};

struct Ovl06TribeView {
    uint8_t pad_00[5];
    int8_t owner_flags;        /* Tribe+0x05 */
    uint8_t pad_06[4];
    int16_t credit[4];         /* Tribe+0x0A */
};

struct Ovl06NativeNation {
    uint8_t pad_00[70];
    int16_t credit[4];         /* NativeNation+0x46 */
};

struct Ovl06Surface {
    uint16_t height;
    uint16_t stride;
    uint16_t offset;
    uint16_t segment;
};

struct Ovl06SpriteHeader {
    uint8_t pad_00[70];
    int16_t x;                 /* Sprite+0x46 */
    int16_t y;                 /* Sprite+0x48 */
    int16_t advance;           /* Sprite+0x4A */
};

struct Ovl06Dialog {
    uint8_t pad_00[34];
    int16_t flags_22;          /* Dialog+0x22 */
};

/* DS-resident tables and globals (original DS offsets noted in comments). */
extern int16_t ovl06_display_mode;                 /* DS:0x0372 */
extern int16_t ovl06_mouse_button;                 /* DS:0x07F4 */
extern uint8_t ovl06_nation_colors[4];             /* DS:0x0848 */
extern uint8_t ovl06_game_dialog_str[];            /* DS:0x087C "GAME" */
extern uint8_t ovl06_father_portrait_prefix[];     /* DS:0x1234 */
extern uint8_t ovl06_father_portrait_zero[];       /* DS:0x1238 */
extern uint8_t ovl06_father_display_order[25];     /* DS:0x123A */
extern uint8_t ovl06_cc_bkgd_name[];               /* DS:0x1253 */
extern uint8_t ovl06_freedom_dialog_key[];         /* DS:0x125A "FREEDOM" */
extern uint8_t ovl06_whichfreedom_dialog_key[];    /* DS:0x1262 "WHICHFREEDOM" */
extern uint8_t ovl06_ref_hint_key_1[];             /* DS:0x126F */
extern uint8_t ovl06_ref_hint_key_2[];             /* DS:0x127A */
extern uint8_t ovl06_seizure_dialog_key[];         /* DS:0x1284 */
extern uint8_t ovl06_succession_dialog_key[];      /* DS:0x128C "SUCCESSION" */
extern uint8_t ovl06_seizure_sea_dialog_key[];     /* DS:0x1297 */
extern uint8_t ovl06_seizure_land_dialog_key[];    /* DS:0x12A2 */
extern uint8_t ovl06_tory_uprising_dialog_key[];   /* DS:0x12AE "TORYUPRISING" */
extern uint8_t ovl06_invasion_dialog_key[];        /* DS:0x12BB */
extern uint8_t ovl06_intervene_dialog_key[];       /* DS:0x12C4 "INTERVENE" */
extern uint8_t ovl06_mercs_dialog_key[];           /* DS:0x12CE "MERCS" */
extern uint8_t ovl06_intervention_section_str[];   /* DS:0x12D4 */
extern uint8_t ovl06_intervention_announce_key[];  /* DS:0x12DB */
extern uint8_t ovl06_decoind_image_name[];         /* DS:0x12E8 "DECOIND" */
extern uint8_t ovl06_dec_upper_key[];              /* DS:0x12F0 "DEC-UPP0" */
extern uint8_t ovl06_dec_lower_key[];              /* DS:0x12F9 "DEC-LOW0" */
extern uint8_t ovl06_dec_sqig_key[];               /* DS:0x1302 "DEC-SQIG" */
extern uint8_t ovl06_independence_dialog_key[];    /* DS:0x130B "INDEPENDENCE" */
extern uint8_t ovl06_kingbuy_dialog_key[];         /* DS:0x1318 */
extern uint8_t ovl06_kingmobilize_dialog_key[];    /* DS:0x1320 */
extern uint8_t ovl06_mobilize_dialog_key[];        /* DS:0x132D */
extern uint8_t ovl06_mobilize2_dialog_key[];       /* DS:0x1336 */
extern uint8_t ovl06_mercenaries_dialog_key[];     /* DS:0x1340 */
extern uint8_t ovl06_prewar_mercs_dialog_key[];    /* DS:0x134C */
extern uint8_t ovl06_rebelup50_dialog_key[];       /* DS:0x1358 "REBELUP50" */
extern uint8_t ovl06_rebelup_dialog_key[];         /* DS:0x1362 "REBELUP" */
extern uint8_t ovl06_rebeldown_dialog_key[];       /* DS:0x136A "REBELDOWN" */
extern uint8_t ovl06_alreadyrev_dialog_key[];      /* DS:0x1374 "ALREADYREVOLUTION" */
extern uint8_t ovl06_tootory_dialog_key[];         /* DS:0x1386 "TOOTORY" */
extern uint8_t ovl06_multirev_dialog_key[];        /* DS:0x138E */
extern uint8_t ovl06_declare_dialog_key[];         /* DS:0x1397 */
extern int16_t ovl06_father_dialog_active;         /* DS:0x1F66 */
extern int16_t ovl06_father_dialog_help;           /* DS:0x1F68 */
extern uint8_t ovl06_char_class[256];              /* DS:0x27ED */
extern struct Ovl06Surface ovl06_screen;           /* DS:0x2DA8 */
extern uint16_t ovl06_father_dialog_suffix_format; /* DS:0x2E88 */
extern struct Ovl06UnitTypeRecord ovl06_unit_types[]; /* DS:0x5230 (stride 14) */
extern uint16_t ovl06_prewar_regular_format;       /* DS:0x5268 */
extern uint16_t ovl06_regular_plural_format;       /* DS:0x5284 */
extern uint16_t ovl06_dragoon_plural_format;       /* DS:0x52A0 */
extern uint16_t ovl06_artillery_plural_format;     /* DS:0x52CA */
extern uint8_t ovl06_landing_capacity;             /* DS:0x5333 */
extern uint8_t ovl06_session_flags;                /* DS:0x5381 */
extern uint8_t ovl06_game_options_low;             /* DS:0x5382 */
extern uint8_t ovl06_game_options_high;            /* DS:0x5383 */
extern int16_t ovl06_active_nation_word;           /* DS:0x5394 */
extern uint8_t ovl06_declaration_year_century;     /* DS:0x53A7 */
extern uint8_t ovl06_declaration_year_remainder;   /* DS:0x53A8 */
extern int8_t ovl06_father_first_nation[25];       /* DS:0x53A9 */
extern int16_t ovl06_rebel_percent;                /* DS:0x53D0 */
extern int16_t ovl06_royal_nation;                 /* DS:0x53D2 */
extern int16_t ovl06_independence_ally;            /* DS:0x53D4 */
extern int16_t ovl06_mercenary_nation;             /* DS:0x53D6 */
extern int16_t ovl06_rebel_sentiment_decade;       /* DS:0x53D8 */
extern int16_t ovl06_royal_force_counts[4];        /* DS:0x53DA ([0]=reg,[1]=drag,[2]=ship,[3]=art) */
extern int16_t ovl06_foreign_force_counts[4];      /* DS:0x53E2 ([0]=reg,[1]=drag,[2]=ship,[3]=art) */
extern int16_t ovl06_mouse_x;                      /* DS:0x8338 */
extern int16_t ovl06_mouse_y;                      /* DS:0x833A */
extern uint8_t ovl06_intervention_buf[80];         /* DS:0x833C */
extern uint16_t ovl06_nation_king_titles[4];       /* DS:0x838C */
extern struct Ovl06Surface ovl06_artwork;          /* DS:0x839E */
extern struct Ovl06Nation *ovl06_current_nation;   /* DS:0x84FC */
extern struct Ovl06Colony *ovl06_current_colony;   /* DS:0x8542 */
extern struct Ovl06Nation ovl06_nations[4];        /* DS:0x8808 (stride 316) */
extern struct Ovl06TribeView *ovl06_current_tribe; /* DS:0x8D4A */
extern struct Ovl06NativeNation *ovl06_current_native_nation; /* DS:0x8D4E */
extern int16_t ovl06_saved_colony;                 /* DS:0x8DC6 */
extern uint8_t ovl06_unit_type_counts[4][19];      /* DS:0x924C */
extern uint8_t ovl06_nation_secondary_strength[4]; /* DS:0x9298 */
extern uint8_t ovl06_nation_royal_credit[4];       /* DS:0x9408 */
extern uint8_t ovl06_nation_colony_milestone[4];   /* DS:0x9410 */
extern uint8_t ovl06_nation_strength[4];           /* DS:0x9418 */
extern int16_t ovl06_nation_total_attack[4];       /* DS:0x941C */
extern uint8_t ovl06_nation_cavalry_strength[4];   /* DS:0x942C */
extern struct Ovl06FatherEntry ovl06_fathers[25];  /* DS:0x9652 (stride 6) */
extern uint16_t ovl06_father_category_format[5];   /* DS:0x96E8 */
extern uint16_t ovl06_format_prefix;               /* DS:0x96F2 */
extern int16_t ovl06_mercenary_force_counts[4];    /* DS:0x9E46 ([0]=reg,[1]=drag,[2]=unused,[3]=art) */

/* External resident / cross-overlay helpers with typed signatures. */
extern void ovl06_append_format(uint8_t *buffer, uint16_t format_id);                                /* 181F:016E */
extern void ovl06_upload_full_vga_palette(uint8_t *palette);                                         /* 181F:03F4 */
extern void ovl06_upload_palette_words(uint16_t offset, uint16_t segment);                           /* 181F:03F4 */
extern int16_t ovl06_load_image(uint8_t *name, uint16_t height, uint16_t stride, uint16_t offset,
                                uint16_t segment, int16_t option, uint8_t *palette);                 /* 181F:044E */
extern uint16_t ovl06_blit_rect(int16_t x, int16_t y, int16_t width, uint16_t height,
                                uint16_t dst_height, uint16_t dst_stride, uint16_t dst_offset,
                                uint16_t dst_segment, uint16_t src_height, uint16_t src_stride,
                                uint16_t src_offset, uint16_t src_segment);                          /* 181F:0444 */
extern void ovl06_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height,
                               int16_t width, int16_t top);                                          /* 181F:00E2 */
extern struct Ovl06SpriteHeader *ovl06_load_sprite(uint8_t *name, int16_t mode);                     /* 191F:0FD0 */
extern void ovl06_draw_sprite_scaled(int16_t x_pos, int16_t sprite_index,
                                     struct Ovl06Surface *surface, int16_t scale_pct,
                                     int16_t y_pos, struct Ovl06SpriteHeader *sprite);               /* 181F:02F8 */
extern void ovl06_draw_sprite_clipped(int16_t x_pos, int16_t frame_index,
                                      struct Ovl06Surface *surface, int16_t y_pos,
                                      struct Ovl06SpriteHeader *sprite);                             /* 181F:0254 */
extern int16_t ovl06_text_menu(uint8_t *section, uint8_t *key, uint16_t variant);                    /* 181F:0998 */
extern struct Ovl06Dialog *ovl06_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);          /* 191F:0182 */
extern void ovl06_add_dialog_option(struct Ovl06Dialog *dialog, uint8_t *text, int16_t value);       /* 191F:0176 */
extern int16_t ovl06_run_dialog(struct Ovl06Dialog *dialog);                                         /* 191F:016A */
extern void ovl06_close_dialog(struct Ovl06Dialog *dialog);                                          /* 191F:01A8 */
extern void ovl06_sorted_insert_words(uint16_t count, int16_t *scores, uint8_t *indices);            /* 191F:0ED0 */
extern uint8_t *ovl06_screen_ptr_d(int16_t x, int16_t y);                                            /* 181F:0736 */
extern uint8_t *ovl06_screen_ptr_c(int16_t x, int16_t y);                                            /* 181F:06A0 */
extern void ovl06_play_quill_sound(void);                                                            /* 181F:047A */
extern void ovl06_wait_for_mouse_release(int16_t mode, int16_t wait_flag);                           /* 181F:045C */

/* Forward declarations for module-local functions. */
void set_founding_father_flag(int16_t nation, int16_t father, int16_t enabled);
int16_t is_founding_father_unowned(int16_t nation, int16_t father);
int16_t founding_father_year_tier(void);
int16_t count_available_founding_fathers(int16_t nation, int16_t category);
int16_t count_owned_founding_fathers(int16_t nation, int16_t category);
void format_independence_value(int16_t value, uint8_t *buffer);
int16_t choose_founding_father_category(int16_t nation);
void draw_owned_founding_fathers(int16_t nation);
void show_founding_father_portraits(int16_t nation, int16_t father);
void award_founding_father(int16_t nation, int16_t father, int16_t unused);
void select_founding_father(int16_t nation);
int16_t founding_father_bell_requirement(int16_t nation);
void accumulate_nation_liberty_bells(int16_t nation, int16_t bells);
int16_t nation_rebel_percent(int16_t nation);
int16_t independence_class_value(int16_t category, int16_t nation);
void remove_defeated_nation(int16_t nation);
void seize_offmap_units(int16_t nation);
void choose_independence_successor(void);
void seize_units_at_tile(int16_t tile_x, int16_t tile_y);
void set_independence_nation_color(void);
void reset_independence_nation_colors(void);
int16_t colony_independence_defense(void);
void process_tory_uprising(int16_t nation);
void land_royal_expeditionary_force(int16_t nation);
void land_foreign_intervention(int16_t mercenary);
void announce_foreign_intervention(void);
void display_declaration_document(void);
void declare_independence(void);
void grow_royal_expeditionary_force(int16_t nation);
void mobilize_rebels(int16_t nation);
void process_independence_turn(int16_t nation);
void offer_prewar_mercenaries(void);
void update_independence_sentiment(int16_t nation);
void request_declaration_of_independence(void);

/* 1. Set or clear a Founding Father ownership bit for a nation. */
void set_founding_father_flag(int16_t nation, int16_t father, int16_t enabled) {
    uint8_t mask = (uint8_t)(1U << (father & 7));
    int16_t byte_index = father >> 3;

    if (enabled != 0) {
        ovl06_nations[nation].father_flag_bytes[byte_index] |= mask;
    } else {
        ovl06_nations[nation].father_flag_bytes[byte_index] &= (uint8_t)(~mask);
    }
}

/* 2. Return 1 if `nation` does not yet own `father`, else 0. */
int16_t is_founding_father_unowned(int16_t nation, int16_t father) {
    if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) != 0) {
        return 0;
    }
    return 1;
}

/* 3. Compute the Founding Father availability era tier (0: <1600, 1: 1600-1699, 2: >=1700). */
int16_t founding_father_year_tier(void) {
    int16_t tier = 0;

    if ((int16_t)year >= 1600) {
        tier = 1;
    }
    if ((int16_t)year >= 1700) {
        ++tier;
    }
    return tier;
}

/* 4. Count unowned Founding Fathers in `category` available in the current era tier. */
int16_t count_available_founding_fathers(int16_t nation, int16_t category) {
    int16_t father;
    int16_t count = 0;

    for (father = 0; father < 25; ++father) {
        int16_t tier;
        if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) != 0) {
            continue;
        }
        if (ovl06_fathers[father].category != (uint8_t)category) {
            continue;
        }
        tier = founding_father_year_tier();
        if (ovl06_fathers[father].year_avail[tier] == 0) {
            continue;
        }
        ++count;
    }
    return count;
}

/* 5. Count Founding Fathers already owned by `nation` in `category`. */
int16_t count_owned_founding_fathers(int16_t nation, int16_t category) {
    int16_t father;
    int16_t count = 0;

    for (father = 0; father < 25; ++father) {
        if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) != 0) {
            if (ovl06_fathers[father].category == (uint8_t)category) {
                ++count;
            }
        }
    }
    return count;
}

/* 6. Format an independence-era placeholder value string into `buffer`. */
void format_independence_value(int16_t value, uint8_t *buffer) {
    buffer[0] = 0;
    ovl06_append_format(buffer, ovl06_format_prefix);
    ovl_dispatch_50(buffer);
    append_int_to_buf(buffer, (int16_t)(value - 24));
}

/* 7. Choose the Founding Father category with the most available candidates (or 5 if all 25 owned). */
int16_t choose_founding_father_category(int16_t nation) {
    int16_t best_category = -1;
    int16_t most_available = -1;
    int16_t category;

    if (ovl06_nations[nation].father_count >= 25) {
        return 5;
    }
    for (category = 0; category < 5; ++category) {
        int16_t available = count_available_founding_fathers(nation, category);
        if (available >= most_available) {
            most_available = available;
            best_category = category;
        }
    }
    return best_category;
}

/* 8. Draw portraits for all Founding Fathers currently owned by `nation`. */
void draw_owned_founding_fathers(int16_t nation) {
    uint8_t resource_name[80];
    int16_t display_index;

    for (display_index = 0; display_index < 25; ++display_index) {
        int16_t father = (int16_t)ovl06_father_display_order[display_index];
        struct Ovl06SpriteHeader *sprite;

        if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) == 0) {
            continue;
        }
        crt_strcpy(resource_name, ovl06_father_portrait_prefix);
        if (father < 10) {
            crt_strcat(resource_name, ovl06_father_portrait_zero);
        }
        append_int_to_buf(resource_name, father);
        ovl_27_thunk_1FDE();
        sprite = ovl06_load_sprite(resource_name, 0);
        if (sprite != NULL) {
            ovl06_draw_sprite_scaled(sprite->x, 1, &ovl06_screen, 100, sprite->y, sprite);
        }
    }
}

/* 9. Display the Continental Congress portrait screen, optionally animating a newly added father. */
void show_founding_father_portraits(int16_t nation, int16_t father) {
    uint8_t palette[768];

    ovl06_display_mode = 0;
    if (ovl06_load_image(ovl06_cc_bkgd_name,
                         ovl06_artwork.height, ovl06_artwork.stride,
                         ovl06_artwork.offset, ovl06_artwork.segment,
                         0, palette) == 0) {
        clear_screen_and_set_viewport();
        ovl06_upload_full_vga_palette(palette);
        ovl06_blit_rect(0, 0, 320, 200,
                        ovl06_screen.height, ovl06_screen.stride,
                        ovl06_screen.offset, ovl06_screen.segment,
                        ovl06_artwork.height, ovl06_artwork.stride,
                        ovl06_artwork.offset, ovl06_artwork.segment);
        if (father >= 0) {
            set_founding_father_flag(nation, father, 0);
        }
        draw_owned_founding_fathers(nation);
        ovl06_restore_clip(0, 0, 0, 200, 320, 0);
        if (father >= 0) {
            set_founding_father_flag(nation, father, 1);
            draw_owned_founding_fathers(nation);
            copy_screen_to_vga(8);
        }
        wait_for_input_event();
        clear_screen_and_set_viewport();
        ovl06_upload_palette_words(0xFC00U, 0xA000U);
    }

    ovl06_display_mode = (int16_t)((((uint16_t)ovl06_game_options_high << 8) & 0x0100U) < 1U);
    ovl_27_thunk_1AAC();
}

/* 10. Award a Founding Father to `nation`, announce it to human players, and apply immediate effects. */
void award_founding_father(int16_t nation, int16_t father, int16_t unused) {
    uint8_t description[80];
    int16_t credit;
    int16_t previous_colony;
    int16_t index;
    int16_t profession;
    int16_t unit_index;
    int16_t visibility_colony;

    (void)unused;
    previous_colony = ovl06_saved_colony;
    advance_turn_inner_18772(nation);

    if (father >= 0) {
        set_founding_father_flag(nation, father, 1);
        draw_related_18628(1, ovl06_fathers[father].name_format);
        if (ovl06_father_first_nation[father] < 0) {
            ovl06_father_first_nation[father] = (int8_t)nation;
        }
    } else {
        format_independence_value(nation, description);
        ovl_23_thunk_0416(1, description);
    }

    if (nation < 4 && Player[nation].control == 0 && father >= 0) {
        draw_related_18628(0, ovl06_fathers[father].name_format);
        report_tile_owner_value(1, get_type_value_b_cached((uint8_t)nation));
        set_music_track_with_notify(3);
        ovl06_text_menu(ovl06_game_dialog_str, ovl06_freedom_dialog_key, 0);
        show_founding_father_portraits(nation, father);
        ovl_22_thunk_2062(father);
        init_display_and_redraw();
    }

    ++ovl06_current_nation->father_count;
    ovl06_current_nation->selected_father = -1;

    /* Father 1 (Peter Minuit / tax or price reset): clear field_20. */
    if (father == 1) {
        ovl06_current_nation->field_20 = 0;
    }

    /* Father 9 (Sieur de La Salle): give free stockade to colonies with population >= 3. */
    if (father == 9) {
        for (index = 0; index < (int16_t)colony_count; ++index) {
            select_colony((uint8_t)index);
            if (ovl06_current_colony->nation == (uint8_t)nation &&
                ovl06_current_colony->population >= 3) {
                set_game_flag_bit(0, 1);
            }
        }
    }

    /* Father 14 (John Paul Jones): grant a free frigate (type 17) in Europe. */
    if (father == 14) {
        int16_t coord = (int16_t)(nation - 24);
        int16_t ship_type = (father == 14) ? 17 : 15;
        unit_index = create_unit((uint8_t)ship_type, (uint8_t)nation, (uint8_t)coord, (uint8_t)coord);
        if (unit_index >= 0) {
            Unit[unit_index].order = 0;
            Unit[unit_index].goto_x = ovl06_nations[nation].home_x;
            Unit[unit_index].goto_y = ovl06_nations[nation].home_y;
            Unit[unit_index].aux_16 = 0;
        }
    }

    /* Father 16 (Pocahontas): reset negative tension with all native nations and villages. */
    if (father == 16) {
        for (index = 0; index < 8; ++index) {
            colony_set_current((uint8_t)index);
            credit = (int16_t)(-ovl06_current_native_nation->credit[nation]);
            if (credit < 0) {
                assign_colonist_inner_18F5C(index, nation, credit, 0);
            }
        }
        for (index = 0; index < (int16_t)tribe_count; ++index) {
            set_colony_by_route((uint8_t)index);
            ovl06_current_tribe->credit[nation] = 0;
        }
    }

    /* Father 18 (Simon Bolivar): +20% rebel sentiment (clamped to 100) for human player. */
    if (father == 18 && nation < 4 && Player[nation].control == 0) {
        ovl06_rebel_percent += 20;
        if (ovl06_rebel_percent > 100) {
            ovl06_rebel_percent = 100;
        }
    }

    /* Father 22 (Juan de Sepulveda / Jean de Brebeuf): upgrade all own missions to Jesuit. */
    if (father == 22) {
        for (index = 0; index < (int16_t)tribe_count; ++index) {
            set_colony_by_route((uint8_t)index);
            if (ovl06_current_tribe->owner_flags >= 0 &&
                (ovl06_current_tribe->owner_flags & 15) == nation) {
                ovl06_current_tribe->owner_flags |= 0x10;
            }
        }
    }

    /* Father 24 (Bartolome de las Casas): convert all Indian converts (27) to free colonists (28). */
    if (father == 24) {
        for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
            if ((Unit[unit_index].owner & 15) == (uint8_t)nation &&
                Unit[unit_index].type == 0 &&
                Unit[unit_index].profession == 27) {
                Unit[unit_index].profession = 28;
            }
        }
        for (index = 0; index < (int16_t)colony_count; ++index) {
            select_colony((uint8_t)index);
            if (ovl06_current_colony->nation != (uint8_t)nation) {
                continue;
            }
            for (unit_index = 0; unit_index < (int16_t)ovl06_current_colony->population; ++unit_index) {
                profession = get_player_field_40((uint8_t)unit_index);
                if (profession == 27) {
                    set_player_field_40((uint8_t)unit_index, 28);
                }
            }
        }
    }

    /* Father 6 (Francisco Vasquez de Coronado): reveal all colonies on the map. */
    if (father == 6) {
        for (visibility_colony = 0; visibility_colony < (int16_t)colony_count; ++visibility_colony) {
            select_colony((uint8_t)visibility_colony);
            set_colony_visibility_area((uint8_t)visibility_colony, (uint8_t)nation);
        }
    }

    /* Father 20 (William Brewster): replace indentured servants (25) / petty criminals (26) on docks. */
    if (father == 20) {
        for (index = 0; index < 3; ++index) {
            uint8_t recruit = ovl06_nations[nation].docks[index];
            if (recruit == 25 || recruit == 26) {
                ovl06_nations[nation].docks[index] = 28;
            }
        }
    }

    select_colony((uint8_t)previous_colony);
    set_related_1900C(1);
}

/* 11. Roll one candidate Founding Father per category and let a human player choose one. */
void select_founding_father(int16_t nation) {
    uint8_t option_text[80];
    int16_t candidates[5];
    struct Ovl06Dialog *dialog = NULL;
    int16_t year_tier;
    int16_t category_count = 0;
    int16_t preferred_category;
    int16_t dialog_choice;
    int16_t weight;
    int16_t total_weight;
    int16_t selected_father;
    int16_t category;
    int16_t father;

    advance_turn_inner_18772(nation);
    year_tier = founding_father_year_tier();

    for (category = 0; category < 5; ++category) {
        candidates[category] = -1;
        total_weight = 0;
        if (count_available_founding_fathers(nation, category) == 0) {
            continue;
        }
        ++category_count;
        for (father = 0; father < 25; ++father) {
            if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) == 0 &&
                ovl06_fathers[father].category == (uint8_t)category) {
                total_weight += (int16_t)ovl06_fathers[father].year_avail[year_tier];
            }
        }
        weight = random_in_range(1, (uint8_t)total_weight);
        selected_father = -1;
        for (father = 0; selected_father < 0 && father < 25; ++father) {
            if (get_nation_bit_flag((uint8_t)nation, (uint8_t)father) == 0 &&
                ovl06_fathers[father].category == (uint8_t)category) {
                weight -= (int16_t)ovl06_fathers[father].year_avail[year_tier];
                if (weight <= 0) {
                    selected_father = father;
                }
            }
        }
        candidates[category] = selected_father;
    }

    preferred_category = choose_founding_father_category(nation);
    if (nation < 4 && Player[nation].control == 0) {
        if (category_count == 0) {
            goto release_dialog;
        }
        set_music_track_with_notify(3);

        for (;;) {
            dialog = ovl06_open_dialog(ovl06_game_dialog_str, ovl06_whichfreedom_dialog_key, 0);
            if (dialog == NULL) {
                goto release_dialog;
            }
            dialog->flags_22 = 8;

            if (category_count != 0) {
                for (category = 0; category < 5; ++category) {
                    if (count_available_founding_fathers(nation, category) == 0) {
                        continue;
                    }
                    option_text[0] = 0;
                    ovl06_append_format(option_text, ovl06_fathers[candidates[category]].name_format);
                    ovl_dispatch_50(option_text);
                    ovl_dispatch_5E(option_text);
                    ovl06_append_format(option_text, ovl06_father_category_format[category]);
                    ovl_dispatch_50(option_text);
                    ovl06_append_format(option_text, ovl06_father_dialog_suffix_format);
                    ovl_dispatch_60(option_text);
                    ovl06_add_dialog_option(dialog, option_text, (int16_t)(category + 1));
                }
            }

            ovl06_father_dialog_active = 1;
            dialog_choice = ovl06_run_dialog(dialog);
            ovl06_close_dialog(dialog);
            dialog = NULL;

            if (dialog_choice <= 0) {
                continue;
            }
            preferred_category = (int16_t)(dialog_choice - 1);
            if (ovl06_father_dialog_help != 0) {
                ovl_22_thunk_2062(candidates[preferred_category]);
                init_display_and_redraw();
                continue;
            }
            break;
        }
    }

    ovl06_current_nation->selected_father = candidates[preferred_category];

release_dialog:
    if (dialog != NULL) {
        ovl06_close_dialog(dialog);
    }
}

/* 12. Compute the Liberty Bells required for `nation`'s next Founding Father (or foreign intervention). */
int16_t founding_father_bell_requirement(int16_t nation) {
    int16_t base_cost;
    int16_t cost;
    uint8_t count_byte;

    if (nation < 4 && player_array[nation].control == 0) {
        cost = (int16_t)(((int16_t)difficulty + 3) << 1);
    } else {
        cost = (int16_t)(14 - (int16_t)difficulty);
    }

    base_cost = (int16_t)(cost << 3);
    if ((int16_t)year >= 1600) {
        base_cost += base_cost >> 1;
    }
    if ((int16_t)year >= 1650) {
        base_cost += base_cost >> 1;
    }
    if ((int16_t)year >= 1700) {
        base_cost += base_cost >> 1;
    }
    if ((int16_t)year >= 1750) {
        base_cost += base_cost >> 1;
    }

    count_byte = ovl06_nations[nation].father_count;
    cost = (int16_t)(((int16_t)count_byte + 1) * base_cost + 1);
    if (count_byte == 0) {
        cost >>= 1;
    }

    if ((ovl06_game_options_low & 1) != 0) {
        cost = (int16_t)((int16_t)difficulty * 1500 + 2000);
    }
    return cost;
}

/* 13. Accumulate Liberty Bells for `nation` and trigger Founding Father selection, award, or intervention. */
void accumulate_nation_liberty_bells(int16_t nation, int16_t bells) {
    int16_t requirement;

    advance_turn_inner_18772(nation);
    ovl06_current_nation->liberty_bells_total =
        (uint16_t)(ovl06_current_nation->liberty_bells_total + (uint16_t)bells);
    ovl06_current_nation->liberty_bells_last_turn =
        (uint16_t)(ovl06_current_nation->liberty_bells_last_turn + (uint16_t)bells);

    if ((ovl06_game_options_low & 1) == 0 && ovl06_current_nation->selected_father < 0) {
        select_founding_father(nation);
    }

    if ((ovl06_game_options_low & 1) != 0 && (ovl06_game_options_low & 6) == 0 &&
        (int16_t)ovl06_current_nation->liberty_bells_total > bells) {
        ovl_23_thunk_1AC8(0, 1, (uint16_t)ovl06_independence_ally);
        requirement = founding_father_bell_requirement(nation);
        report_tile_coordinate(0, (int32_t)requirement);
        advance_turn_inner_18842(ovl06_ref_hint_key_1, 1);
        advance_turn_inner_18842(ovl06_ref_hint_key_2, 1);
        ovl06_game_options_low |= 4;
    }

    requirement = founding_father_bell_requirement(nation);
    if (requirement > (int16_t)ovl06_current_nation->liberty_bells_total) {
        return;
    }

    if ((ovl06_game_options_low & 1) != 0) {
        if ((ovl06_game_options_low & 2) != 0) {
            return;
        }
        announce_foreign_intervention();
    } else if (ovl06_current_nation->selected_father >= 0) {
        award_founding_father(nation, ovl06_current_nation->selected_father, 0);
    }

    ovl06_current_nation->liberty_bells_total = 0;
}

/* 14. Compute the population-weighted rebel sentiment percentage across all colonies of `nation`. */
int16_t nation_rebel_percent(int16_t nation) {
    int32_t weighted = 0;
    int32_t population = 0;
    int16_t colony_index;

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        int32_t pop;
        int32_t pct;
        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)nation) {
            continue;
        }
        pop = (int32_t)ovl06_current_colony->population;
        population += pop;
        pct = (int32_t)calc_colony_rebel_percent();
        weighted += pop * pct;
    }

    if (population != 0) {
        weighted /= population;
    }
    return (int16_t)weighted;
}

/* 15. Map an expeditionary force category (0=infantry, 1=cavalry, 2=ship, 3=artillery) to unit type. */
int16_t independence_class_value(int16_t category, int16_t nation) {
    switch (category) {
    case 1:
        if (nation < 4 && Player[nation].control == 0) {
            return ((ovl06_game_options_low & 1) == 0) ? 4 : 7;
        }
        return 8;
    case 2:
        return 18;
    case 3:
        return 11;
    default:
        if (nation < 4 && Player[nation].control == 0) {
            return ((ovl06_game_options_low & 1) == 0) ? 4 : 9;
        }
        return 6;
    }
}

/* 16. Eliminate a non-participating European nation and clear its diplomatic flags and units. */
void remove_defeated_nation(int16_t nation) {
    int16_t unit_index;

    colony_flag_and_clear((uint8_t)nation, (uint8_t)display_lookup_primary_index, 11);
    colony_flag_and_clear((uint8_t)nation, (uint8_t)display_lookup_secondary_index, 11);
    colony_flag_or_set((uint8_t)nation, (uint8_t)display_lookup_primary_index, 96);
    colony_flag_or_set((uint8_t)nation, (uint8_t)display_lookup_secondary_index, 96);

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        if ((Unit[unit_index].owner & 15) == (uint8_t)nation) {
            delete_unit_from_array((uint8_t)unit_index);
        }
    }
    player_array[nation].control = 2;
}

/* 17. Seize off-map (Europe/high-seas) units belonging to `nation` when independence is declared. */
void seize_offmap_units(int16_t nation) {
    int16_t unit_index;

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        uint8_t unit_type;
        if ((Unit[unit_index].owner & 15) != (uint8_t)nation) {
            continue;
        }
        if (check_bounds_2d(Unit[unit_index].x, Unit[unit_index].y) != 0) {
            continue;
        }
        unit_type = Unit[unit_index].type;
        if (unit_type >= 13 && unit_type <= 18) {
            draw_related_18628(0, ovl06_unit_types[unit_type].name_format);
            advance_turn_inner_18842(ovl06_seizure_dialog_key, 0);
        }
        delete_unit_from_array((uint8_t)unit_index);
    }
}

/* 18. Trigger the War of Succession: transfer the weakest AI European power's assets to the next weakest. */
void choose_independence_successor(void) {
    uint8_t ranked_nations[4];
    int16_t scores[4];
    uint8_t *visibility_ptr;
    uint8_t *visitor_ptr;
    int16_t from_nation = -1;
    int16_t to_nation = -1;
    uint8_t from_mask;
    uint8_t to_mask;
    int16_t tile_x;
    int16_t tile_y;
    int16_t index;
    int16_t unit_index;

    if ((ovl06_session_flags & 128) != 0) {
        return;
    }

    for (index = 0; index < 4; ++index) {
        ranked_nations[index] = (uint8_t)index;
        scores[index] = (int16_t)((int16_t)ovl06_nation_strength[index] * 3 +
                                  (int16_t)ovl06_nation_secondary_strength[index] * 2 +
                                  (int16_t)ovl06_nation_colony_milestone[index]);
    }
    ovl06_sorted_insert_words(4, scores, ranked_nations);

    for (index = 0; from_nation < 0 && index < 4; ++index) {
        uint8_t cand = ranked_nations[index];
        if (cand >= 4 || Player[cand].control != 0) {
            from_nation = (int16_t)cand;
        }
    }

    for (index = 0; to_nation < 0 && index < 4; ++index) {
        uint8_t cand = ranked_nations[index];
        if (cand == (uint8_t)from_nation) {
            continue;
        }
        if (cand >= 4 || Player[cand].control != 0) {
            to_nation = (int16_t)cand;
        }
    }

    set_music_track_with_notify(3);
    ovl_23_thunk_1AC8(0, 1, (uint16_t)from_nation);
    ovl_23_thunk_0416(1, Player[from_nation].country);
    report_tile_owner_value(2, get_type_value_a_cached((uint8_t)to_nation));
    report_tile_owner_value(3, get_type_value_a_cached((uint8_t)from_nation));
    advance_turn_inner_18842(ovl06_succession_dialog_key, 2);

    visibility_ptr = ovl06_screen_ptr_d(0, 0);
    visitor_ptr = ovl06_screen_ptr_c(0, 0);
    from_mask = (uint8_t)(16U << (uint8_t)from_nation);
    to_mask = (uint8_t)(16U << (uint8_t)to_nation);

    for (tile_y = 0; tile_y < (int16_t)map_size_y; ++tile_y) {
        for (tile_x = 0; tile_x < (int16_t)map_size_x; ++tile_x) {
            if ((*visibility_ptr & from_mask) != 0) {
                *visibility_ptr |= to_mask;
            }
            if ((int16_t)(*visitor_ptr >> 4) == from_nation) {
                *visitor_ptr = (uint8_t)((*visitor_ptr & 0x0FU) | ((uint8_t)to_nation << 4));
            }
            ++visibility_ptr;
            ++visitor_ptr;
        }
    }

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        if ((Unit[unit_index].owner & 15) != (uint8_t)from_nation) {
            continue;
        }
        tile_x = (int16_t)Unit[unit_index].x;
        tile_y = (int16_t)Unit[unit_index].y;
        if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
            Unit[unit_index].owner = (uint8_t)to_nation;
            set_tile_visitor_nibble((uint8_t)tile_x, (uint8_t)tile_y, (uint8_t)to_nation);
        } else {
            delete_unit_from_array((uint8_t)unit_index);
        }
    }

    for (index = (int16_t)colony_count - 1; index >= 0; --index) {
        select_colony((uint8_t)index);
        if (ovl06_current_colony->nation == (uint8_t)from_nation) {
            ovl06_current_colony->nation = (uint8_t)to_nation;
            ovl06_current_colony->field_c4 = 0;
            ovl06_current_colony->field_c2 = 0;
            set_tile_visitor_nibble(ovl06_current_colony->x, ovl06_current_colony->y, (uint8_t)to_nation);
        }
    }

    for (index = 0; index < (int16_t)tribe_count; ++index) {
        set_colony_by_route((uint8_t)index);
        if ((ovl06_current_tribe->owner_flags & 15) == from_nation) {
            ovl06_current_tribe->owner_flags =
                (int8_t)((ovl06_current_tribe->owner_flags & 0xF0) | (to_nation & 15));
        }
    }

    ovl_08_thunk_1A74(from_nation);
    ovl_08_thunk_1A74(to_nation);
    Player[from_nation].control = 2;
    ovl06_royal_nation = from_nation;
    set_related_1900C(1);
}

/* 19. Remove non-royal units at `(tile_x, tile_y)` when the REF lands on an occupied tile. */
void seize_units_at_tile(int16_t tile_x, int16_t tile_y) {
    int16_t unit_index;

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        uint8_t owner;
        uint8_t unit_type;

        if (Unit[unit_index].x != (uint8_t)tile_x || Unit[unit_index].y != (uint8_t)tile_y) {
            continue;
        }
        owner = (uint8_t)(Unit[unit_index].owner & 15);
        if (owner == (uint8_t)ovl06_royal_nation) {
            continue;
        }
        if (owner < 4 && Player[owner].control == 0) {
            unit_type = Unit[unit_index].type;
            draw_related_18628(0, ovl06_unit_types[unit_type].name_format);
            if (check_tile_is_ocean(Unit[unit_index].x, Unit[unit_index].y) == 0) {
                advance_turn_inner_18842(ovl06_seizure_land_dialog_key, 1);
            } else if (unit_type >= 13 && unit_type <= 18) {
                advance_turn_inner_18842(ovl06_seizure_sea_dialog_key, 0);
            }
        }
        delete_unit_from_array((uint8_t)unit_index);
    }
}

/* 20. Set the Royal Expeditionary Force nation color to white (15). */
void set_independence_nation_color(void) {
    ovl06_nation_colors[ovl06_royal_nation] = 15;
}

/* 21. Restore default European nation colors. */
void reset_independence_nation_colors(void) {
    ovl06_nation_colors[0] = 12;
    ovl06_nation_colors[1] = 9;
    ovl06_nation_colors[2] = 14;
    ovl06_nation_colors[3] = 13;
}

/* 22. Estimate the defensive strength of `ovl06_current_colony` against REF landings. */
int16_t colony_independence_defense(void) {
    int16_t defense;
    int16_t unit_index;

    defense = (int16_t)((ovl06_current_colony->stock_muskets + 50) / 100 + 1);
    unit_index = find_unit_at_tile((int16_t)ovl06_current_colony->x, (int16_t)ovl06_current_colony->y);
    while (unit_index >= 0) {
        uint8_t unit_type = Unit[unit_index].type;
        if (unit_type < 13 || unit_type > 18) {
            defense += (int16_t)(calc_unit_firepower((uint8_t)unit_index, 1) >> 4);
        }
        unit_index = get_unit_next_link((uint8_t)unit_index);
    }

    if (get_colony_flag_bit_cur(2) != 0) {
        defense <<= 1;
    } else if (get_colony_flag_bit_cur(1) != 0) {
        defense = (int16_t)((defense * 3) >> 1);
    }

    if (defense < 1) {
        defense = 1;
    }
    return defense;
}

/* 23. Spawn a Tory uprising outside the most loyalist eligible colony of `nation`. */
void process_tory_uprising(int16_t nation) {
    int16_t best_colony = -1;
    int16_t best_score = 0;
    int16_t colony_index;
    int16_t score = 0;
    int16_t unrest_factor;
    int16_t unit_index;
    int16_t adjacent;
    int16_t vacant;
    int16_t tile_x;
    int16_t tile_y;
    int16_t spawned;
    int16_t pass_spawned;

    if (random_in_range(0, (uint8_t)(difficulty + 1)) == 0) {
        return;
    }

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)nation) {
            continue;
        }
        if ((ovl06_current_colony->flags & 0x01) != 0) {
            continue;
        }
        unrest_factor = (int16_t)((100 - calc_colony_rebel_percent()) << 1);
        score = (int16_t)(((int16_t)ovl06_current_colony->population * unrest_factor) / 100 +
                          (int16_t)difficulty + 1);

        unit_index = find_unit_at_tile((int16_t)ovl06_current_colony->x,
                                       (int16_t)ovl06_current_colony->y);
        while (unit_index >= 0) {
            score -= (int16_t)ovl06_unit_types[Unit[unit_index].type].attack_base;
            unit_index = get_unit_next_link((uint8_t)unit_index);
        }

        vacant = 0;
        for (adjacent = 0; adjacent < 8; ++adjacent) {
            tile_x = (int16_t)ovl06_current_colony->x + (int16_t)x_offsets[adjacent];
            tile_y = (int16_t)ovl06_current_colony->y + (int16_t)y_offsets[adjacent];
            if (check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
                continue;
            }
            if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) {
                continue;
            }
            unit_index = find_unit_at_tile(tile_x, tile_y);
            if (unit_index >= 0) {
                if ((Unit[unit_index].owner & 15) == (uint8_t)ovl06_royal_nation) {
                    score = -1;
                }
            } else {
                ++vacant;
            }
        }

        if (vacant == 0) {
            score = -1;
        }
        if (score > best_score) {
            best_score = score;
            best_colony = colony_index;
        }
    }

    if (best_colony < 0) {
        return;
    }

    select_colony((uint8_t)best_colony);
    ovl06_current_colony->flags |= 0x01;
    spawned = 0;

    while (score > 0) {
        pass_spawned = 0;
        for (adjacent = 0; score > 0 && adjacent < 8; ++adjacent) {
            int16_t owner_at_tile;
            tile_x = (int16_t)ovl06_current_colony->x + (int16_t)x_offsets[adjacent];
            tile_y = (int16_t)ovl06_current_colony->y + (int16_t)y_offsets[adjacent];
            if (check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
                continue;
            }
            if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) {
                continue;
            }
            owner_at_tile = get_colony_owner_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
            if (owner_at_tile >= 0 && owner_at_tile != (int16_t)(int8_t)ovl06_royal_nation) {
                continue;
            }

            unit_index = create_unit(1, (uint8_t)ovl06_royal_nation, (uint8_t)tile_x, (uint8_t)tile_y);
            if (unit_index >= 0) {
                spawned = 1;
                pass_spawned = 1;
                if ((score & 1) != 0 && random_in_range(0, (uint8_t)(difficulty + 1)) != 0) {
                    Unit[unit_index].profession = 21;
                }
                if ((score % 3) == 0 && random_in_range(0, (uint8_t)(difficulty + 1)) != 0) {
                    Unit[unit_index].type = 4;
                }
            }
            --score;
        }
        if (pass_spawned == 0) {
            score = 0;
        }
    }

    if (spawned == 0) {
        ovl06_current_colony->flags &= (uint8_t)(~0x01U);
        return;
    }

    call_draw_self_rect(ovl06_current_colony->x, ovl06_current_colony->y);
    ovl_23_thunk_0416(0, ovl06_current_colony->name);
    advance_turn_inner_18842(ovl06_tory_uprising_dialog_key, 1);
}

/* 24. Select a coastal target colony and land a wave of the Royal Expeditionary Force. */
void land_royal_expeditionary_force(int16_t nation) {
    uint8_t candidates[10];
    int16_t priorities[10];
    int16_t defenses[10];
    int16_t total_force;
    int16_t discard_force = 0;
    int16_t candidate_count = 0;
    int16_t colony_index;
    int16_t candidate_index;
    int16_t adjacent;
    int16_t nearby;
    int16_t score_x;
    int16_t score_y;
    int16_t unit_index;
    int16_t retry;
    int16_t attempt;
    int16_t rank = 0;
    int16_t defense = 0;
    int16_t desired = 0;
    int16_t support_limit;
    int16_t cavalry;
    int16_t artillery;
    int16_t island;
    int16_t best_access;
    int16_t access;
    int16_t landing_x = 0;
    int16_t landing_y = 0;
    int16_t tile_x;
    int16_t tile_y;
    int16_t nearby_x;
    int16_t nearby_y;
    int16_t found_enemy;
    int16_t scan_enemy;
    int16_t weakest;
    int16_t landed;
    int16_t occupied;
    int16_t category;
    int16_t unit_type;

    if (ovl06_royal_force_counts[2] == 0) {
        if (ovl06_unit_type_counts[ovl06_royal_nation][18] == 0) {
            ++ovl06_royal_force_counts[2];
        }
        goto finish_landing;
    }

    total_force = (int16_t)(ovl06_royal_force_counts[0] +
                            ovl06_royal_force_counts[1] +
                            ovl06_royal_force_counts[3] +
                            ovl06_royal_force_counts[2]);
    if (total_force <= 4 || total_force == ovl06_royal_force_counts[2]) {
        discard_force = 1;
    }
    if (ovl06_royal_force_counts[2] == total_force) {
        goto finish_landing;
    }

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        int16_t unrest;
        int16_t priority;
        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)nation) {
            continue;
        }
        if ((ovl06_current_colony->flags & 0x40) == 0 || candidate_count >= 10) {
            continue;
        }
        unrest = (int16_t)(100 - calc_colony_rebel_percent());
        priority = (int16_t)((int16_t)ovl06_current_colony->population * (unrest + 25));
        unit_index = find_unit_at_tile((int16_t)ovl06_current_colony->x,
                                       (int16_t)ovl06_current_colony->y);
        priority += (int16_t)(get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_NONSHIP_ATTACK_COUNT) * -75);
        if (priority < unrest) {
            priority = unrest;
        }
        priorities[candidate_count] = priority;
        candidates[candidate_count] = (uint8_t)colony_index;
        ++candidate_count;
    }

    if (candidate_count != 0) {
        ovl06_sorted_insert_words((uint16_t)candidate_count, priorities, candidates);
    }

    for (candidate_index = 0; candidate_index < candidate_count; ++candidate_index) {
        colony_index = (int16_t)candidates[candidate_index];
        select_colony((uint8_t)colony_index);
        defenses[candidate_index] = colony_independence_defense();
        for (adjacent = 0; adjacent < 8; ++adjacent) {
            score_x = (int16_t)ovl06_current_colony->x + (int16_t)x_offsets[adjacent];
            score_y = (int16_t)ovl06_current_colony->y + (int16_t)y_offsets[adjacent];
            if (check_tile_is_ocean((uint8_t)score_x, (uint8_t)score_y) != 0) {
                continue;
            }
            if ((Unit[unit_index].owner & 15) != (uint8_t)ovl06_royal_nation) {
                continue;
            }
            unit_index = find_or_report_unit_at_tile((uint8_t)score_x, (uint8_t)score_y);
            while (unit_index >= 0 && defenses[candidate_index] > 0) {
                if (ovl06_unit_types[Unit[unit_index].type].attack_base != 0) {
                    --defenses[candidate_index];
                }
                unit_index = get_unit_next_link((uint8_t)unit_index);
            }
        }
    }

    retry = 1;
    for (attempt = 0; retry != 0 && attempt < 3; ++attempt) {
        rank = 0;
        while (rank < candidate_count && retry != 0) {
            retry = 0;
            colony_index = (int16_t)candidates[candidate_count - 1 - rank];
            select_colony((uint8_t)colony_index);
            defense = defenses[candidate_count - 1 - rank];
            desired = (defense >= 1) ? defense : 1;
            support_limit = (desired >> 3 >= 1) ? (desired >> 3) : 1;
            if (ovl06_royal_force_counts[1] + ovl06_royal_force_counts[3] <= ovl06_royal_force_counts[0]) {
                support_limit = 1;
            }
            cavalry = (ovl06_royal_force_counts[1] <= support_limit)
                          ? ovl06_royal_force_counts[1]
                          : support_limit;
            artillery = (ovl06_royal_force_counts[3] <= support_limit)
                            ? ovl06_royal_force_counts[3]
                            : support_limit;
            if (attempt != 0 && (int16_t)ovl06_landing_capacity < desired) {
                desired = (int16_t)ovl06_landing_capacity;
            }
            if (attempt < 2 &&
                ovl06_royal_force_counts[0] + cavalry + artillery < desired) {
                ++rank;
                retry = 1;
            }
        }
    }

    if ((int16_t)ovl06_landing_capacity < desired) {
        desired = (int16_t)ovl06_landing_capacity;
    }
    if (rank >= candidate_count) {
        goto finish_landing;
    }

    island = find_colony_at_tile(ovl06_current_colony->x, ovl06_current_colony->y);
    best_access = 0;
    for (adjacent = 0; adjacent < 8; ++adjacent) {
        tile_x = (int16_t)ovl06_current_colony->x + (int16_t)x_offsets[adjacent];
        tile_y = (int16_t)ovl06_current_colony->y + (int16_t)y_offsets[adjacent];
        access = 0;
        if (check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y) == 0) {
            continue;
        }
        if (screen_read_c_nibble((uint8_t)tile_x, (uint8_t)tile_y) != 1) {
            continue;
        }
        for (nearby = 0; nearby < 8; ++nearby) {
            nearby_x = tile_x + (int16_t)x_offsets[nearby];
            nearby_y = tile_y + (int16_t)y_offsets[nearby];
            if (check_tile_is_ocean((uint8_t)nearby_x, (uint8_t)nearby_y) != 0) {
                continue;
            }
            if (find_colony_at_tile((uint8_t)nearby_x, (uint8_t)nearby_y) != island) {
                continue;
            }
            if (get_tribe_at_tile((uint8_t)nearby_x, (uint8_t)nearby_y) >= 0) {
                continue;
            }
            ++access;
        }
        if (access == 0) {
            continue;
        }
        unit_index = find_or_report_unit_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
        if (unit_index >= 0 && (Unit[unit_index].owner & 15) != (uint8_t)ovl06_royal_nation) {
            while (unit_index >= 0) {
                if (Unit[unit_index].type == 18) {
                    access = 1;
                }
                unit_index = get_unit_next_link((uint8_t)unit_index);
            }
        }
        if (access >= 0 && access > best_access) {
            best_access = access;
            landing_x = tile_x;
            landing_y = tile_y;
        }
    }

    if (best_access <= 0) {
        goto finish_landing;
    }

    seize_units_at_tile(landing_x, landing_y);
    --ovl06_royal_force_counts[2];
    unit_index = create_unit(18, (uint8_t)ovl06_royal_nation, (uint8_t)landing_x, (uint8_t)landing_y);
    if (unit_index < 0) {
        goto finish_landing;
    }

    set_unit_field1_hi((uint8_t)unit_index, (uint8_t)nation);
    update_viewport_position((uint8_t)landing_x, (uint8_t)landing_y, 0);
    set_music_track_with_notify(3);
    ovl_23_thunk_0416(0, ovl06_current_colony->name);
    advance_turn_inner_18842(ovl06_invasion_dialog_key, 1);

    discard_force = 0;
    artillery = 0;
    cavalry = 0;
    support_limit = (defense >> 3 >= 1) ? (defense >> 3) : 1;
    if (ovl06_royal_force_counts[0] >= 2 && support_limit > 2) {
        support_limit = 2;
    }
    if (ovl06_royal_force_counts[1] + ovl06_royal_force_counts[3] <= ovl06_royal_force_counts[0]) {
        support_limit = 1;
    }
    if (desired < 3) {
        desired = 3;
    }

    found_enemy = 0;
    scan_enemy = 0;
    weakest = 99;

    while (desired != 0) {
        landed = 0;
        for (adjacent = 0; adjacent < 8; ++adjacent) {
            int16_t dx;
            int16_t dy;
            int16_t abs_dx;
            int16_t abs_dy;

            tile_x = landing_x + (int16_t)x_offsets[adjacent];
            tile_y = landing_y + (int16_t)y_offsets[adjacent];
            if (check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
                continue;
            }
            if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) {
                continue;
            }
            dx = (int16_t)(tile_x - (int16_t)ovl06_current_colony->x);
            abs_dx = (dx > 0) ? dx : (int16_t)(-dx);
            if (abs_dx > 1) {
                continue;
            }
            dy = (int16_t)(tile_y - (int16_t)ovl06_current_colony->y);
            abs_dy = (dy > 0) ? dy : (int16_t)(-dy);
            if (abs_dy > 1) {
                continue;
            }
            if (find_colony_at_tile((uint8_t)tile_x, (uint8_t)tile_y) != island) {
                continue;
            }
            if (desired <= 0) {
                continue;
            }

            category = 0;
            occupied = 0;
            if ((uint8_t)read_visitor_nibble_hi((uint8_t)tile_x, (uint8_t)tile_y) != (uint8_t)ovl06_royal_nation) {
                int16_t enemy_strength;
                unit_index = find_or_report_unit_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
                enemy_strength = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_ALL);
                if (scan_enemy == 0) {
                    if (enemy_strength < weakest) {
                        found_enemy = 1;
                        weakest = enemy_strength;
                    }
                    continue;
                }
                if (enemy_strength > weakest) {
                    continue;
                }
                occupied = 1;
            } else {
                if (cavalry < support_limit && ovl06_royal_force_counts[1] != 0) {
                    ++cavalry;
                    category = 1;
                } else if (artillery < support_limit && ovl06_royal_force_counts[3] != 0) {
                    ++artillery;
                    category = 3;
                }
            }

            if (ovl06_royal_force_counts[category] <= 0) {
                continue;
            }
            unit_type = independence_class_value(category, ovl06_royal_nation);
            unit_index = create_unit((uint8_t)unit_type, (uint8_t)ovl06_royal_nation, (uint8_t)-2, (uint8_t)-2);
            if (unit_index < 0) {
                desired = 0;
                break;
            }

            update_unit_field_02((uint8_t)unit_index);
            set_unit_field1_hi((uint8_t)unit_index, (uint8_t)nation);
            animate_unit_movement(unit_index, 192, -1, landing_x, landing_y, tile_x, tile_y);
            if (occupied != 0) {
                seize_units_at_tile(tile_x, tile_y);
                unit_index = find_unit_at_tile(-2, -2);
            }
            move_and_continue_unit((uint8_t)unit_index, (uint8_t)tile_x, (uint8_t)tile_y);
            ovl_21_thunk_09BA((int16_t)ovl06_current_colony->x - 2,
                              (int16_t)ovl06_current_colony->y - 2,
                              5, 5, 1);
            --ovl06_royal_force_counts[category];
            --desired;
            landed = 1;
        }

        if (landed != 0) {
            scan_enemy = 0;
            found_enemy = 0;
            weakest = 99;
        } else if (found_enemy != 0 && scan_enemy == 0) {
            scan_enemy = 1;
        } else {
            desired = 0;
        }
    }

finish_landing:
    if (discard_force != 0) {
        for (category = 0; category < 4; ++category) {
            ovl06_royal_force_counts[category] = 0;
        }
    }
}

/* 25. Land a wave of Foreign Intervention forces or purchased Mercenaries at a rebel port. */
void land_foreign_intervention(int16_t mercenary) {
    uint8_t candidates[10];
    int16_t populations[10];
    int16_t limits[4];
    int16_t nation = display_lookup_primary_index;
    int16_t candidate_count = 0;
    int16_t total_population = 0;
    int16_t colony_index;
    int16_t weight;
    int16_t index;
    int16_t island;
    int16_t best_score = 0;
    int16_t adjacent;
    int16_t nearby;
    int16_t sea_x;
    int16_t sea_y;
    int16_t nearby_x;
    int16_t nearby_y;
    int16_t landing_x = 0;
    int16_t landing_y = 0;
    int16_t transport;
    int16_t unit_index;
    int16_t success;
    int16_t category;

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)nation) {
            continue;
        }
        if ((ovl06_current_colony->flags & 0x40) == 0 || candidate_count >= 10) {
            continue;
        }
        populations[candidate_count] = (int16_t)ovl06_current_colony->population;
        total_population += populations[candidate_count];
        candidates[candidate_count] = (uint8_t)colony_index;
        ++candidate_count;
    }

    if (candidate_count == 0) {
        return;
    }

    weight = random_in_range(1, (uint8_t)total_population);
    colony_index = -1;
    for (index = 0; colony_index < 0 && index < candidate_count; ++index) {
        weight -= populations[index];
        if (weight <= 0) {
            colony_index = (int16_t)candidates[index];
        }
    }
    if (colony_index < 0) {
        return;
    }

    select_colony((uint8_t)colony_index);
    island = find_colony_at_tile(ovl06_current_colony->x, ovl06_current_colony->y);

    for (adjacent = 0; adjacent < 8; ++adjacent) {
        int16_t score = 1;
        int16_t owner;

        sea_x = (int16_t)ovl06_current_colony->x + (int16_t)x_offsets[adjacent];
        sea_y = (int16_t)ovl06_current_colony->y + (int16_t)y_offsets[adjacent];
        if (check_tile_is_ocean((uint8_t)sea_x, (uint8_t)sea_y) == 0) {
            continue;
        }
        if (screen_read_c_nibble((uint8_t)sea_x, (uint8_t)sea_y) != 1) {
            continue;
        }
        unit_index = find_or_report_unit_at_tile((uint8_t)sea_x, (uint8_t)sea_y);
        if (unit_index >= 0 && (Unit[unit_index].owner & 15) == (uint8_t)ovl06_royal_nation) {
            while (unit_index >= 0) {
                if (Unit[unit_index].type == 18) {
                    score -= 999;
                }
                unit_index = get_unit_next_link((uint8_t)unit_index);
            }
        }
        if (score < 0) {
            continue;
        }
        owner = get_colony_owner_at_tile((uint8_t)sea_x, (uint8_t)sea_y);
        if (owner >= 0 && owner != nation) {
            continue;
        }
        for (nearby = 0; nearby < 8; ++nearby) {
            nearby_x = sea_x + (int16_t)x_offsets[nearby];
            nearby_y = sea_y + (int16_t)y_offsets[nearby];
            if (check_tile_is_ocean((uint8_t)nearby_x, (uint8_t)nearby_y) != 0) {
                continue;
            }
            if (find_colony_at_tile((uint8_t)nearby_x, (uint8_t)nearby_y) != island) {
                continue;
            }
            if (get_tribe_at_tile((uint8_t)nearby_x, (uint8_t)nearby_y) >= 0) {
                continue;
            }
            ++score;
        }
        if (score > best_score) {
            best_score = score;
            landing_x = sea_x;
            landing_y = sea_y;
        }
    }

    if (best_score <= 0) {
        return;
    }

    if (mercenary == 0) {
        --ovl06_foreign_force_counts[2];
    }
    transport = create_unit(18, (uint8_t)nation, (uint8_t)landing_x, (uint8_t)landing_y);
    if (transport < 0) {
        return;
    }

    set_unit_field1_hi((uint8_t)transport, (uint8_t)nation);
    update_viewport_position((uint8_t)landing_x, (uint8_t)landing_y, 0);
    ovl_23_thunk_0416(0, ovl06_current_colony->name);
    if (mercenary == 0) {
        set_word_009A(3);
        report_tile_owner_value(1, get_type_value_b_cached((uint8_t)ovl06_independence_ally));
        decode_sound_flags(63);
        advance_turn_inner_18842(ovl06_intervene_dialog_key, 1);
    } else {
        report_tile_owner_value(1, get_type_value_b_cached((uint8_t)ovl06_mercenary_nation));
        advance_turn_inner_18842(ovl06_mercs_dialog_key, 1);
    }

    success = 1;
    limits[0] = 6;
    limits[1] = 0;
    limits[2] = 0;
    limits[3] = 0;
    if (ovl06_foreign_force_counts[1] != 0) {
        limits[1] = (ovl06_foreign_force_counts[1] <= 2) ? ovl06_foreign_force_counts[1] : 2;
    }
    if (ovl06_foreign_force_counts[3] != 0) {
        limits[3] = (ovl06_foreign_force_counts[3] <= 2) ? ovl06_foreign_force_counts[3] : 2;
    }
    limits[0] -= (int16_t)(limits[1] + limits[3]);

    for (category = 0; success != 0 && category <= 3; ++category) {
        int16_t amount;
        int16_t unit_type;

        if (category == 2) {
            continue;
        }
        amount = limits[category];
        if (amount > ovl06_foreign_force_counts[category]) {
            amount = ovl06_foreign_force_counts[category];
        }
        unit_type = independence_class_value(category, nation);
        if (mercenary != 0) {
            amount = ovl06_mercenary_force_counts[category];
        }
        for (index = 0; index < amount; ++index) {
            unit_index = create_unit((uint8_t)unit_type, (uint8_t)nation, (uint8_t)-2, (uint8_t)-2);
            if (unit_index < 0) {
                success = 0;
                break;
            }
            Unit[unit_index].profession = 21;
            set_unit_field1_hi((uint8_t)unit_index, (uint8_t)nation);
            animate_unit_movement(unit_index, 192, -1, landing_x, landing_y,
                                  (int16_t)ovl06_current_colony->x,
                                  (int16_t)ovl06_current_colony->y);
            move_and_continue_unit((uint8_t)unit_index,
                                   ovl06_current_colony->x,
                                   ovl06_current_colony->y);
            ovl_21_thunk_09BA((int16_t)ovl06_current_colony->x - 2,
                              (int16_t)ovl06_current_colony->y - 2,
                              5, 5, 1);
            if (mercenary == 0) {
                --ovl06_foreign_force_counts[category];
            }
        }
    }

    if (mercenary != 0 && transport >= 0) {
        delete_unit_from_array((uint8_t)transport);
    }
}

/* 26. Announce that a foreign European power has entered the War of Independence. */
void announce_foreign_intervention(void) {
    int16_t largest_colony = 0;
    int16_t largest_population = -1;
    int16_t colony_index;

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)display_lookup_primary_index) {
            continue;
        }
        if ((colony_array[colony_index].production_bonus_flags & 64) == 0) {
            continue;
        }
        if ((int16_t)ovl06_current_colony->population > largest_population) {
            largest_population = (int16_t)ovl06_current_colony->population;
            largest_colony = colony_index;
        }
    }

    set_music_track_with_notify(3);
    ovl_23_thunk_1AC8(0, 1, (uint16_t)ovl06_independence_ally);
    ovl_23_thunk_1AC8(1, 0, (uint16_t)display_lookup_primary_index);
    draw_display_viewport_inner_18612(ovl06_game_dialog_str,
                                      ovl06_intervention_section_str,
                                      ovl06_independence_ally);
    ovl_23_thunk_0416(2, ovl06_intervention_buf);
    ovl_23_thunk_0416(3, Colony[largest_colony].name);
    report_tile_owner_value(4, get_type_value_b_cached((uint8_t)ovl06_independence_ally));
    advance_turn_inner_18842(ovl06_intervention_announce_key, 1);
    ovl06_game_options_low |= 2;
}

/* 27. Display the Declaration of Independence parchment and animate the player's signature. */
void display_declaration_document(void) {
    uint8_t palette[768];
    uint8_t signature[80];
    uint8_t upper_key[80];
    uint8_t lower_key[80];
    uint8_t upper_used[26];
    uint8_t lower_used[26];
    struct Ovl06SpriteHeader *upper_handles[26];
    struct Ovl06SpriteHeader *lower_handles[26];
    struct Ovl06SpriteHeader *seal_sprite;
    struct Ovl06SpriteHeader *glyph;
    int16_t glyph_index;
    int16_t glyph_x;
    int16_t glyph_y;
    int16_t advance;
    int16_t drop;
    int16_t frame_count;
    int16_t finished;
    int16_t input_ready;
    int16_t first_letter;
    uint8_t *letter_ptr;

    if (ovl06_load_image(ovl06_decoind_image_name,
                         ovl06_artwork.height, ovl06_artwork.stride,
                         ovl06_artwork.offset, ovl06_artwork.segment,
                         0, palette) != 0) {
        return;
    }

    clear_screen_and_set_viewport();
    ovl06_display_mode = 0;
    ovl06_upload_full_vga_palette(palette);
    ovl06_blit_rect(0, 0, 320, 200,
                    ovl06_screen.height, ovl06_screen.stride,
                    ovl06_screen.offset, ovl06_screen.segment,
                    ovl06_artwork.height, ovl06_artwork.stride,
                    ovl06_artwork.offset, ovl06_artwork.segment);
    ovl06_restore_clip(0, 0, 0, 200, 320, 0);
    ovl_27_thunk_1FDE();

    crt_strcpy(signature, Player[display_lookup_primary_index].name);
    crt_strlen_far(signature);
    crt_memset_and_labs(upper_used, 0, 26);
    crt_memset_and_labs(lower_used, 0, 26);

    first_letter = 1;
    for (letter_ptr = signature; *letter_ptr != 0; ++letter_ptr) {
        uint8_t ch = *letter_ptr;
        if ((ovl06_char_class[ch] & 3) == 0) {
            first_letter = 1;
        } else {
            if (first_letter != 0 && (ovl06_char_class[ch] & 2) != 0) {
                *letter_ptr = (uint8_t)(ch - 0x20);
            }
            first_letter = 0;
        }
    }

    for (letter_ptr = signature; *letter_ptr != 0; ++letter_ptr) {
        uint8_t ch = *letter_ptr;
        if ((ovl06_char_class[ch] & 3) == 0) {
            continue;
        }
        if ((ovl06_char_class[ch] & 1) != 0) {
            upper_used[(uint8_t)(ch - 'A')] = 1;
        } else {
            lower_used[(uint8_t)(ch - 'a')] = 1;
        }
    }

    crt_strcpy(upper_key, ovl06_dec_upper_key);
    crt_strcpy(lower_key, ovl06_dec_lower_key);
    for (glyph_index = 0; glyph_index < 26; ++glyph_index) {
        upper_key[7] = (uint8_t)('A' + glyph_index);
        lower_key[7] = (uint8_t)('a' + glyph_index);
        if (upper_used[glyph_index] != 0) {
            upper_handles[glyph_index] = ovl06_load_sprite(upper_key, 0);
            if (upper_handles[glyph_index] == NULL) {
                goto restore_display;
            }
        }
        if (lower_used[glyph_index] != 0) {
            lower_handles[glyph_index] = ovl06_load_sprite(lower_key, 0);
            if (lower_handles[glyph_index] == NULL) {
                goto restore_display;
            }
        }
    }

    seal_sprite = ovl06_load_sprite(ovl06_dec_sqig_key, 0);
    if (seal_sprite == NULL) {
        return;
    }

    glyph_x = 126;
    glyph_y = 148;
    finished = 0;
    drop = 0;
    frame_count = 0;

    for (letter_ptr = signature; finished == 0 && *letter_ptr != 0; ++letter_ptr) {
        uint8_t ch = *letter_ptr;
        advance = 0;
        glyph = NULL;

        if (glyph_x >= 220) {
            glyph = seal_sprite;
            frame_count = 10;
            finished = 1;
            drop = -4;
        } else if ((ovl06_char_class[ch] & 8) != 0 || (ovl06_char_class[ch] & 16) != 0) {
            advance = 3;
            drop = -1;
        } else if ((ovl06_char_class[ch] & 3) == 0) {
            glyph = seal_sprite;
            frame_count = 10;
            finished = 1;
            drop = -4;
        } else if ((ovl06_char_class[ch] & 1) != 0) {
            glyph = upper_handles[(uint8_t)(ch - 'A')];
            frame_count = 10;
            drop = -3;
        } else {
            glyph = lower_handles[(uint8_t)(ch - 'a')];
            frame_count = 7;
            drop = -2;
        }

        input_ready = 0;
        if (glyph != NULL) {
            ovl06_play_quill_sound();
            advance = glyph->advance;
            for (glyph_index = 0; glyph_index < frame_count; ++glyph_index) {
                uint32_t start_time;
                ovl06_draw_sprite_clipped(glyph_x, (int16_t)(glyph_index + 2),
                                          &ovl06_screen, glyph_y, glyph);
                ovl06_restore_clip(0, 0, 0, 200, 320, 0);
                ovl06_mouse_y = 0;
                ovl06_mouse_x = 0;
                start_time = get_vsync_timer_count();
                do {
                    uint32_t elapsed;
                    poll_mouse_input_state();
                    if (ovl06_mouse_button != 0) {
                        input_ready = 1;
                    }
                    if (keyboard_buffer_has_key() != 0) {
                        read_key();
                        input_ready = 1;
                    }
                    ovl06_wait_for_mouse_release(0, (input_ready < 1) ? 1 : 0);
                    elapsed = get_vsync_timer_count() - start_time;
                    if ((int32_t)elapsed >= 5) {
                        break;
                    }
                } while (input_ready == 0);
            }
        }

        glyph_x += advance;
        glyph_y += drop;
    }

restore_display:
    ovl_27_thunk_1AAC();
    wait_for_input_event();
    clear_screen_and_set_viewport();
    ovl06_upload_palette_words(0xFC00U, 0xA000U);
    ovl06_display_mode = (int16_t)((((uint16_t)ovl06_game_options_high << 8) & 0x0100U) < 1U);
    init_display_and_redraw();
}

/* 28. Execute the Declaration of Independence: set war state, compute intervention forces, update map. */
void declare_independence(void) {
    uint8_t ranked_nations[4];
    int16_t scores[4];
    int16_t nation = display_lookup_primary_index;
    int16_t index;
    int16_t ally_strength;
    int16_t diff_bonus;
    int16_t reg;
    int16_t drag;
    int16_t art;
    int16_t ships;
    int16_t max_support;
    int16_t max_reg;
    uint8_t *visibility_ptr;
    uint8_t rebel_mask;
    uint8_t royal_mask;
    uint8_t royal_clear_mask;
    int16_t tile_x;
    int16_t tile_y;
    int16_t unit_index;

    advance_turn_inner_18772(nation);
    ovl06_declaration_year_remainder = (uint8_t)((int16_t)year % 100);
    ovl06_declaration_year_century = (uint8_t)((int16_t)year / 100);
    ovl06_current_nation->liberty_bells_total = 0;

    if (ovl06_royal_nation < 0) {
        choose_independence_successor();
    }

    set_music_track_with_notify(3);
    display_declaration_document();

    for (index = 0; index < 4; ++index) {
        ranked_nations[index] = (uint8_t)index;
        scores[index] = (int16_t)((int16_t)ovl06_nation_strength[index] * 3 +
                                  (int16_t)ovl06_nation_secondary_strength[index] * 2 +
                                  (int16_t)ovl06_nation_colony_milestone[index]);
    }
    ovl06_sorted_insert_words(4, scores, ranked_nations);

    ovl06_mercenary_nation = -1;
    for (index = 0; ovl06_mercenary_nation < 0 && index < 4; ++index) {
        uint8_t cand = ranked_nations[index];
        if (cand == (uint8_t)display_lookup_primary_index || cand == (uint8_t)ovl06_royal_nation) {
            continue;
        }
        if (ovl06_independence_ally < 0) {
            ovl06_independence_ally = (int16_t)cand;
        } else {
            ovl06_mercenary_nation = (int16_t)cand;
        }
    }

    ally_strength = (int16_t)((int16_t)ovl06_unit_type_counts[ovl06_independence_ally][16] +
                              (int16_t)ovl06_unit_type_counts[ovl06_independence_ally][17]);
    diff_bonus = (int16_t)((4 - (int16_t)difficulty) >> 1);

    reg = (int16_t)((int16_t)(ovl06_nation_colony_milestone[ovl06_independence_ally] / 10) -
                    (int16_t)difficulty + 8);
    drag = (int16_t)(((int16_t)ovl06_nation_cavalry_strength[ovl06_independence_ally] + 1) >> 4) +
           diff_bonus + 1;
    art = (int16_t)(((uint16_t)(ovl06_nation_total_attack[ovl06_independence_ally] + 1) >> 5) +
                    diff_bonus + 3);
    ships = (int16_t)(diff_bonus + ally_strength + 3);

    reg = (int16_t)((reg + 1) / 2);
    drag = (int16_t)((drag + 1) / 2);
    art = (int16_t)((art + 1) / 2);
    ships = (int16_t)((ships + 1) / 2);

    max_support = (int16_t)(ships << 1);
    ovl06_foreign_force_counts[2] = ships;
    ovl06_foreign_force_counts[3] = (max_support <= art) ? max_support : art;
    ovl06_foreign_force_counts[1] = (max_support <= drag) ? max_support : drag;
    max_reg = (int16_t)(ships * 6 - ovl06_foreign_force_counts[3] - ovl06_foreign_force_counts[1]);
    ovl06_foreign_force_counts[0] = (max_reg <= reg) ? max_reg : reg;

    for (index = 0; index < 4; ++index) {
        if (index != display_lookup_primary_index && index != ovl06_royal_nation) {
            remove_defeated_nation(index);
        }
    }

    seize_offmap_units(display_lookup_primary_index);
    set_independence_nation_color();
    ovl06_game_options_low |= 1;

    visibility_ptr = ovl06_screen_ptr_d(0, 0);
    rebel_mask = (uint8_t)(16U << (uint8_t)display_lookup_primary_index);
    royal_mask = (uint8_t)(16U << (uint8_t)ovl06_royal_nation);
    royal_clear_mask = (uint8_t)(~ovl06_royal_nation);

    for (tile_y = 0; tile_y < (int16_t)map_size_y; ++tile_y) {
        for (tile_x = 0; tile_x < (int16_t)map_size_x; ++tile_x) {
            *visibility_ptr &= royal_clear_mask;
            if ((*visibility_ptr & rebel_mask) != 0) {
                *visibility_ptr |= royal_mask;
            }
            ++visibility_ptr;
        }
    }

    Player[ovl06_royal_nation].control = 1;
    colony_flag_or_set((uint8_t)nation, (uint8_t)ovl06_royal_nation, 34);
    colony_flag_and_clear((uint8_t)nation, (uint8_t)ovl06_royal_nation, 64);
    ovl_21_thunk_0E1C(1);
    ovl_23_thunk_0416(0, Player[nation].name);
    advance_turn_inner_18842(ovl06_independence_dialog_key, 1);

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        if ((Unit[unit_index].owner & 15) == (uint8_t)nation) {
            update_unit_field_02((uint8_t)unit_index);
        }
    }

    ovl06_nations[nation].liberty_bells_last_turn = 0;
    ovl06_nations[ovl06_royal_nation].liberty_bells_last_turn = 0;
    ovl06_nations[ovl06_royal_nation].flags &= (uint8_t)(~4U);
}

/* 29. Accumulate royal expeditionary force buildup and add a unit when threshold is reached. */
void grow_royal_expeditionary_force(int16_t nation) {
    int16_t budget;
    int16_t category;
    int16_t unit_type;

    advance_turn_inner_18772(nation);
    if ((ovl06_game_options_low & 1) != 0) {
        return;
    }

    budget = (int16_t)(((int16_t)difficulty << 3) + 10);
    if ((int16_t)year >= 1600) {
        budget <<= 1;
    }
    if ((int16_t)year >= 1700) {
        budget <<= 1;
    }
    if ((int16_t)year >= 1750) {
        budget <<= 1;
    }

    ovl06_current_nation->ref_progress += (int32_t)budget;
    if (ovl06_current_nation->ref_progress < 1800L) {
        return;
    }

    category = 0;
    if ((ovl06_royal_force_counts[0] + 2) / 3 > ovl06_royal_force_counts[1]) {
        category = 1;
    }
    if (ovl06_royal_force_counts[0] / 4 > ovl06_royal_force_counts[3]) {
        category = 3;
    }
    if ((ovl06_royal_force_counts[0] + ovl06_royal_force_counts[1] +
         ovl06_royal_force_counts[3] + 5) / 10 > ovl06_royal_force_counts[2]) {
        category = 2;
    }

    unit_type = independence_class_value(category, ovl06_royal_nation);
    ++ovl06_royal_force_counts[category];

    if ((ovl06_game_options_low & 1) == 0) {
        draw_related_18628(0, ovl06_unit_types[unit_type].name_format);
        advance_turn_inner_18842(ovl06_kingbuy_dialog_key, 1);
        ovl06_current_nation->ref_progress -= 1800L;
        ovl06_current_nation->credit_0e += (int16_t)ovl06_nation_royal_credit[nation];
        return;
    }

    set_word_009A(3);
    ovl_23_thunk_0416(0, Player[display_lookup_primary_index].country);
    draw_related_18628(1, ovl06_unit_types[unit_type].name_format);
    draw_related_18628(2, ovl06_nation_king_titles[display_lookup_primary_index]);
    advance_turn_inner_18842(ovl06_kingmobilize_dialog_key, 1);
}

/* 30. Upgrade veteran defenders in high-rebel-sentiment colonies into Continental troops. */
void mobilize_rebels(int16_t nation) {
    int16_t colony_index;

    set_music_track_with_notify(3);

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        int16_t percent;
        int16_t half_pop;
        int16_t remaining;
        int16_t mobilized = 0;
        int16_t unit_index;

        select_colony((uint8_t)colony_index);
        if (ovl06_current_colony->nation != (uint8_t)nation) {
            continue;
        }
        percent = calc_colony_rebel_percent();
        if (percent < 50) {
            continue;
        }

        half_pop = (int16_t)(ovl06_current_colony->population >> 1);
        remaining = (int16_t)(((int16_t)ovl06_current_colony->population * (percent - 50)) / 50);
        if (remaining > half_pop) {
            remaining = half_pop;
        }
        if (remaining < 1) {
            remaining = 1;
        }

        unit_index = find_unit_at_tile((int16_t)ovl06_current_colony->x,
                                       (int16_t)ovl06_current_colony->y);
        while (remaining > 0 && unit_index >= 0) {
            uint8_t ut = Unit[unit_index].type;
            if ((ut == 1 || ut == 4) && Unit[unit_index].profession == 21) {
                --remaining;
                ovl_23_thunk_0416(0, ovl06_current_colony->name);
                draw_related_18628(1, ovl06_unit_types[ut].name_format);
                Unit[unit_index].type = (ut == 1) ? 9 : 7;
                ++mobilized;
            }
            unit_index = get_unit_next_link((uint8_t)unit_index);
        }

        if (mobilized != 0) {
            call_draw_self_rect(ovl06_current_colony->x, ovl06_current_colony->y);
            if (mobilized == 1) {
                advance_turn_inner_18842(ovl06_mobilize_dialog_key, 1);
            } else {
                report_tile_coordinate(0, (int32_t)mobilized);
                advance_turn_inner_18842(ovl06_mobilize2_dialog_key, 1);
            }
        }
    }
}

/* 31. Process per-turn War of Independence actions for royal or rebel nations. */
void process_independence_turn(int16_t nation) {
    uint8_t description[80];
    int16_t dialog_choice;
    int16_t price;
    int16_t index;
    int16_t troops;
    int16_t has_artillery;
    int16_t has_dragoons;
    int16_t max_reg;
    int16_t unit_price;
    int32_t cost_val;

    advance_turn_inner_18772(nation);

    if (ovl06_royal_nation == nation) {
        if ((ovl06_nations[display_lookup_primary_index].flags & 8) != 0) {
            grow_royal_expeditionary_force(nation);
        }
        has_artillery = (ovl06_royal_force_counts[3] > 0) ? 1 : 0;
        has_dragoons = (ovl06_royal_force_counts[1] > 0) ? 1 : 0;
        troops = (int16_t)(has_dragoons + has_artillery + ovl06_royal_force_counts[0]);
        if (troops != 0) {
            land_royal_expeditionary_force(display_lookup_primary_index);
        } else {
            process_tory_uprising(display_lookup_primary_index);
        }
        return;
    }

    if ((ovl06_current_nation->flags & 8) == 0) {
        mobilize_rebels(nation);
        ovl06_current_nation->flags |= 8;
        return;
    }

    if ((ovl06_game_options_low & 2) != 0 && ovl06_foreign_force_counts[2] != 0) {
        land_foreign_intervention(0);
        return;
    }

    if (random_in_range(0, 2) != 0) {
        return;
    }

    for (index = 0; index < 4; ++index) {
        ovl06_mercenary_force_counts[index] = 0;
    }
    max_reg = (int16_t)(((4 - (int16_t)difficulty) >> 1) + 2);
    ovl06_mercenary_force_counts[0] = random_in_range(2, (uint8_t)max_reg);
    if (random_in_range(0, 1) != 0) {
        ovl06_mercenary_force_counts[1] = 1;
    } else {
        ovl06_mercenary_force_counts[3] = 1;
    }

    unit_price = (int16_t)(((((int16_t)difficulty + 3) << 1) + random_in_range(0, 6)) * 100);
    price = (int16_t)(((ovl06_mercenary_force_counts[3] + ovl06_mercenary_force_counts[1]) << 1) +
                      ovl06_mercenary_force_counts[0]) * unit_price;

    description[0] = 0;
    append_int_to_buf(description, ovl06_mercenary_force_counts[0]);
    ovl_dispatch_50(description);
    ovl06_append_format(description, ovl06_regular_plural_format);
    if (ovl06_mercenary_force_counts[1] != 0) {
        ovl_dispatch_52(description);
        ovl06_append_format(description, ovl06_dragoon_plural_format);
    }
    if (ovl06_mercenary_force_counts[3] != 0) {
        ovl_dispatch_52(description);
        ovl06_append_format(description, ovl06_artillery_plural_format);
    }

    cost_val = (int32_t)price;
    if (ovl06_current_nation->treasury < cost_val) {
        return;
    }
    ovl_23_thunk_1AC8(0, 0, (uint16_t)ovl06_mercenary_nation);
    advance_turn_inner_18B9E(0, (uint32_t)cost_val);
    ovl_23_thunk_0416(1, description);
    dialog_choice = advance_turn_inner_18842(ovl06_mercenaries_dialog_key, 1);
    if (dialog_choice != 2) {
        return;
    }
    ovl06_current_nation->treasury -= cost_val;
    land_foreign_intervention(1);
}

/* 32. Occasionally offer pre-war mercenaries from a European monarch during peacetime. */
void offer_prewar_mercenaries(void) {
    uint8_t description[80];
    int16_t dialog_choice;
    int16_t price;
    int16_t index;
    int16_t unit_price;
    int32_t cost_val;

    if ((ovl06_game_options_low & 1) != 0) {
        return;
    }
    if (random_in_range(0, 20) != 0) {
        return;
    }

    ovl06_mercenary_nation = random_in_range(0, 3);
    if (display_lookup_primary_index != ovl06_mercenary_nation &&
        (colony_flag_byte_get((uint8_t)ovl06_mercenary_nation, (uint8_t)display_lookup_primary_index) & 64) == 0) {
        return;
    }

    for (index = 0; index < 4; ++index) {
        ovl06_mercenary_force_counts[index] = 0;
    }
    ovl06_mercenary_force_counts[0] = random_in_range(1, 3);
    if (random_in_range(0, 1) != 0) {
        ++ovl06_mercenary_force_counts[0];
    } else {
        ovl06_mercenary_force_counts[3] = 1;
        if (random_in_range(0, 1) == 0) {
            ++ovl06_mercenary_force_counts[3];
        }
    }

    unit_price = (int16_t)(((((int16_t)difficulty + 4) << 1) + random_in_range(0, 6)) * 100);
    price = (int16_t)(((ovl06_mercenary_force_counts[3] + ovl06_mercenary_force_counts[1]) << 1) +
                      ovl06_mercenary_force_counts[0]) * unit_price;

    description[0] = 0;
    append_int_to_buf(description, ovl06_mercenary_force_counts[0]);
    ovl_dispatch_50(description);
    ovl06_append_format(description, ovl06_prewar_regular_format);
    if (ovl06_mercenary_force_counts[1] != 0) {
        ovl_dispatch_52(description);
        ovl06_append_format(description, ovl06_dragoon_plural_format);
    }
    if (ovl06_mercenary_force_counts[3] != 0) {
        ovl_dispatch_52(description);
        if (ovl06_mercenary_force_counts[3] > 1) {
            append_int_to_buf(description, ovl06_mercenary_force_counts[3]);
            ovl_dispatch_50(description);
        }
        ovl06_append_format(description, ovl06_artillery_plural_format);
    }

    cost_val = (int32_t)price;
    if (ovl06_current_nation->treasury < cost_val) {
        return;
    }
    ovl_23_thunk_1AC8(0, 0, (uint16_t)ovl06_mercenary_nation);
    report_tile_coordinate(0, cost_val);
    ovl_23_thunk_0416(1, description);
    dialog_choice = advance_turn_inner_18842(ovl06_prewar_mercs_dialog_key, 1);
    if (dialog_choice != 2) {
        return;
    }
    ovl06_current_nation->treasury -= cost_val;
    land_foreign_intervention(1);
}

/* 33. Update a nation's rebel sentiment, trigger REF growth / War of Succession, or run war turn. */
void update_independence_sentiment(int16_t nation) {
    int16_t is_current = 0;
    int16_t percent;

    if (nation == display_lookup_primary_index ||
        ((ovl06_game_options_low & 1) != 0 && nation == ovl06_royal_nation)) {
        is_current = 1;
    }

    if ((ovl06_game_options_low & 1) != 0) {
        if (is_current != 0) {
            process_independence_turn(nation);
        }
        return;
    }

    if (is_current != 0) {
        grow_royal_expeditionary_force(nation);
    }

    percent = nation_rebel_percent(nation);
    ovl06_nations[nation].rebel_percent = (uint8_t)percent;
    if (is_current == 0) {
        return;
    }

    ovl06_rebel_percent = percent;
    if (percent >= 50 && ovl06_royal_nation < 0) {
        choose_independence_successor();
    }

    if (ovl06_nation_colony_milestone[nation] < 4) {
        return;
    }

    if (ovl06_rebel_percent / 10 > ovl06_rebel_sentiment_decade) {
        set_music_track_with_notify(3);
        advance_turn_inner_18B9E(0, (uint32_t)(int32_t)ovl06_rebel_percent);
        ovl_23_thunk_1AC8(0, 0, (uint16_t)display_lookup_primary_index);
        if (ovl06_rebel_percent >= 50) {
            advance_turn_inner_18842(ovl06_rebelup50_dialog_key, 1);
        } else {
            advance_turn_inner_18842(ovl06_rebelup_dialog_key, 1);
        }
        ovl06_rebel_sentiment_decade = (int16_t)(ovl06_rebel_percent / 10);
    } else if ((ovl06_rebel_percent + 4) / 10 < ovl06_rebel_sentiment_decade) {
        set_music_track_with_notify(1);
        advance_turn_inner_18B9E(0, (uint32_t)(int32_t)ovl06_rebel_percent);
        ovl_23_thunk_1AC8(0, 0, (uint16_t)display_lookup_primary_index);
        advance_turn_inner_18842(ovl06_rebeldown_dialog_key, 1);
        ovl06_rebel_sentiment_decade = (int16_t)(ovl06_rebel_percent / 10);
    }
}

/* 34. Handle the player's menu request to Declare Independence. */
void request_declaration_of_independence(void) {
    if ((ovl06_game_options_low & 1) != 0) {
        advance_turn_inner_18842(ovl06_alreadyrev_dialog_key, 1);
        return;
    }

    if (ovl06_rebel_percent < 50) {
        report_tile_coordinate(0, (int32_t)ovl06_rebel_percent);
        advance_turn_inner_18842(ovl06_tootory_dialog_key, 1);
        return;
    }

    if ((ovl06_session_flags & 128) != 0) {
        if (advance_turn_inner_18842(ovl06_multirev_dialog_key, 1) != 1) {
            return;
        }
        ovl06_session_flags &= 127;
        display_lookup_primary_index = ovl06_active_nation_word;
    }

    ovl_23_thunk_1AC8(0, 0, (uint16_t)display_lookup_primary_index);
    if (advance_turn_inner_18842(ovl06_declare_dialog_key, 1) != 2) {
        return;
    }
    declare_independence();
}
