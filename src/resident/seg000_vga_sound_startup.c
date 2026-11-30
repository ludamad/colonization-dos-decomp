/* Resident segment 0 (seg000, CS 0x0000, image offsets 0x00000..0x0351D)
 * of VICEROY.EXE (Sid Meier's Colonization, 1994, MicroProse).
 *
 * True single-source C99: compiled directly by CASM v2 into byte-identical
 * VICEROY.EXE AND by 64-bit Clang (-std=c99) for native/test targets. */

#ifndef __CASM__
#include "../overlays/portable_casm.h"
#include "../overlays/overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#ifndef __CASM__
#include "../defs/ds_accessors.h"
#endif

#ifdef __CASM__

/* @casm-mem addr=0x2D52 */
extern uint16_t text_buffer_entry_count;
/* @casm-stub addr=0x0D1D:0x113C cc=far-caller */
extern uint16_t text_buffer_strlen_words(uint16_t source_offset, uint16_t source_segment);
/* @casm-stub addr=0x181F:0x002C cc=far-callee reg-args=ax,dx */
extern uint32_t text_buffer_alloc_002c(uint16_t bytes_lo, uint16_t bytes_hi, uint16_t heap_offset, uint16_t heap_segment);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void text_buffer_strcpy_117e(uint16_t dst_offset, uint16_t dst_segment, uint16_t src_offset, uint16_t src_segment);
/* @casm-mem addr=0x2D42 address-space=far */
extern uint8_t *text_buffer_data_ptr;
/* @casm-mem addr=0x2DA4 */
extern uint16_t timed_input_deadline_low;
/* @casm-mem addr=0x2DA6 */
extern uint16_t timed_input_deadline_high;
/* @casm-mem addr=0x14BA */
extern int16_t dialog_wait_pattern;
/* @casm-mem addr=0x004B */
extern uint8_t dialog_input_flag;
/* @casm-mem addr=0x2D54 */
extern uint8_t dialog_text_first_byte;
/* @casm-mem addr=0x2D54 type=uint8[] */
extern uint8_t call_11b4_dst_buf[];
/* @casm-mem addr=0x004D type=uint8[] */
extern uint8_t call_11b4_suffix_str[];
/* @casm-stub addr=0x0020E cc=far-caller */
extern void append_string_twice(uint8_t far *source);
/* @casm-stub addr=0x0020E cc=far-caller */
extern int16_t append_display_text_from_buffer(uint8_t far *text);
/* @casm-stub addr=0x004B:0x01E8 cc=far-caller */
extern int16_t append_formatted_words_with_suffix(uint8_t far *buffer, uint16_t low_word, uint16_t high_word);
/* @casm-mem addr=0x14BA */
extern int16_t dialog_render_pattern;
/* @casm-stub addr=0x0BCA:0x0002 cc=far-callee reg-args=ax,dx,bx */
extern void draw_rect_outline_0bca(int16_t left, int16_t top, int16_t right, int16_t color, int16_t bottom, uint16_t r0, uint16_t r1, uint16_t r2, uint16_t r3);
/* @casm-stub addr=0x004B:0x0318 cc=far-caller */
extern void draw_centered_colored_text_far(uint8_t far *text, uint16_t x, uint16_t width, int16_t y, int16_t color);
/* @casm-mem addr=0x0050 type=uint8[] */
extern uint8_t dispatch_suffix_50[];
/* @casm-mem addr=0x0052 type=uint8[] */
extern uint8_t dispatch_suffix_52[];
/* @casm-mem addr=0x0055 type=uint8[] */
extern uint8_t dispatch_suffix_55[];
/* @casm-mem addr=0x0058 type=uint8[] */
extern uint8_t dispatch_suffix_58[];
/* @casm-mem addr=0x005C type=uint8[] */
extern uint8_t dispatch_suffix_5c[];
/* @casm-mem addr=0x005E type=uint8[] */
extern uint8_t dispatch_suffix_5e[];
/* @casm-mem addr=0x0060 type=uint8[] */
extern uint8_t dispatch_suffix_60[];
/* @casm-mem addr=0x0062 type=uint8[] */
extern uint8_t dispatch_suffix_62[];
/* @casm-mem addr=0x0064 type=uint8[] */
extern uint8_t dispatch_suffix_64[];
/* @casm-mem addr=0x0066 type=uint8[] */
extern uint8_t dispatch_suffix_66[];
/* @casm-mem addr=0x0068 type=uint8[] */
extern uint8_t dispatch_suffix_68[];
/* @casm-mem addr=0x006A type=uint8[] */
extern uint8_t dispatch_suffix_6a[];
/* @casm-stub addr=0x0D1D:0x08FA cc=far-caller */
extern int16_t crt_format_word_into_buffer(int16_t value, uint8_t *buffer, int16_t radix);
/* @casm-stub addr=0x0D1D:0x0916 cc=far-caller */
extern int16_t crt_format_long_words_into_buffer(uint16_t low_word, uint16_t high_word, uint8_t *buffer, int16_t radix);
/* @casm-mem addr=0x006C type=uint8[] */
extern uint8_t zero_pad_char_str[];
/* @casm-stub addr=0x0D1D:0x0842 cc=far-caller */
extern uint16_t crt_near_buffer_length(uint8_t *text);
/* @casm-stub addr=0x0D1D:0x11B4 cc=far-caller */
extern void crt_far_strcat_words(uint16_t dest_off, uint16_t dest_seg, uint8_t far *source);
/* @casm-mem addr=0x006E type=uint8[] */
extern uint8_t format_render_text_suffix[];
/* @casm-stub addr=0x0D1D:0x11B4 */
extern void format_render_append_words(uint16_t destination_offset, uint16_t destination_segment, uint8_t far *source);
/* @casm-stub addr=0x066E cc=far-caller */
extern void append_long_to_buf_words(uint16_t dest_off, uint16_t dest_seg, uint16_t value_low, uint16_t value_high);
/* @casm-mem addr=0x268A */
extern uint16_t dialog_font_offset;
/* @casm-mem addr=0x268C */
extern uint16_t dialog_font_segment;
/* @casm-mem addr=0x089E */
extern uint16_t normal_font_offset;
/* @casm-mem addr=0x08A0 */
extern uint16_t normal_font_segment;
/* @casm-mem addr=0x0830 */
extern uint8_t default_text_foreground;
/* @casm-mem addr=0x0833 */
extern uint8_t default_text_background;
/* @casm-stub addr=0x0C28:0x000A cc=far-callee reg-args=ax,dx,bx */
extern void text_color_overlay(int16_t selector, int16_t foreground, int16_t background, int16_t mode);
/* @casm-stub addr=0x0C28:0x000A cc=far-callee reg-args=dx,bx,ax */
extern void text_color_overlay_fg_bg(int16_t foreground, int16_t background, int16_t selector, int16_t mode);
/* @casm-stub addr=0x0C11:0x000C cc=far-callee reg-args=bx,ax,dx */
extern int16_t font_render_surface(uint16_t *surface, int16_t text_seg, int16_t text_off, int16_t spacing, int16_t x, int16_t y, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x0C28:0x000A cc=far-callee reg-args=dx,ax,bx */
extern void text_color_overlay_fg_selector(int16_t foreground, int16_t selector, int16_t background, int16_t mode);
/* @casm-stub addr=0x0C11:0x000C cc=far-callee reg-args=ax,bx,dx */
extern int16_t font_render_surface_ax_bx_dx(int16_t text_seg, uint16_t *surface, int16_t text_off, int16_t spacing, int16_t x, int16_t y, uint16_t font_offset, uint16_t font_segment);
/* @casm-struct size=16 */
struct FontResourceEntry {
  /* @casm-field offset=0x0000 */
  uint16_t resource_id;
};
/* @casm-mem addr=0x2DB0 */
extern uint16_t font_secondary_resource;
/* @casm-mem addr=0x2E0A */
extern uint16_t default_font_resource;
/* @casm-mem addr=0x2F74 */
extern struct FontResourceEntry font_resource_table[];
/* @casm-stub addr=0x0C2A:0x0006 cc=far-callee reg-args=ax */
extern int16_t calc_string_pixel_width_far(int16_t mode, uint8_t far *str, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x0C11:0x000C cc=far-callee reg-args=ax,dx,bx */
extern int16_t font_render_surface_far(int16_t draw_x, int16_t draw_y, uint16_t *surface, int16_t spacing, uint8_t far *str, uint16_t font_offset, uint16_t font_segment);
/* @casm-mem addr=0x0070 */
extern int16_t scrollbar_number_indicators;
/* @casm-stub addr=0x0C36:0x000A cc=far-callee reg-args=ax,bx,dx */
extern void draw_sprite_clipped_ax_bx_dx(uint16_t sprite_index, uint16_t *surface, uint16_t x_pos, uint16_t y_pos, uint16_t res_off, uint16_t res_seg);
/* @casm-stub addr=0x012B:0x015C cc=far-callee reg-args=ax,dx,bx */
extern void render_unit_tile_parts_012b(int16_t sprite_index, int16_t x_pos, int16_t y_pos, int16_t flags);
/* @casm-stub addr=0x0ACB:0x0006 cc=far-callee reg-args=ax,dx,bx */
extern int16_t mouse_in_rect_0acb(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
/* @casm-stub addr=0x181F:0x029A cc=far-callee reg-args=ax,dx */
extern void fixed_point_call_029a(uint16_t lo, uint16_t hi);
/* @casm-stub addr=0x0A4E:0x0008 reg-args=bx,ax,dx */
extern uint8_t far *tile_address_for_descriptor(uint16_t descriptor, uint16_t x, uint16_t y);
/* @casm-stub addr=0x0427:0x004A reg-args=ax */
extern int16_t ship_previous_link(int16_t unit_index);
/* @casm-stub addr=0x0427:0x0002 reg-args=ax */
extern int16_t find_ship_chain_tail_entry(int16_t unit_index);
/* @casm-mem addr=0x5396 */
extern int16_t unit_render_view_nation;
/* @casm-mem addr=0x53A2 */
extern int16_t unit_render_show_all;
/* @casm-mem addr=0x5383 */
extern uint8_t unit_render_game_options_high;
/* @casm-mem addr=0x0894 */
extern uint8_t unit_render_display_flags;
/* @casm-mem addr=0x54DE type=uint8[] */
extern uint8_t unit_badge_order_chars[];
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t unit_render_player_control[];
/* @casm-stub addr=0x037F:0x000A cc=far-caller */
extern int16_t check_bounds_2d_u8(uint8_t x, uint8_t y);
/* @casm-stub addr=0x0C83:0x0002 cc=far-callee reg-args=ax,dx,bx */
extern void scale_sprite_entry_call(int16_t sprite_index, int16_t origin_x, int16_t origin_y, uint8_t far *dst, int16_t scale_pct, uint16_t src_off, uint16_t src_seg);
/* @casm-stub addr=0x0C56:0x0004 cc=far-callee reg-args=ax,dx,bx */
extern void draw_sprite_scaled_ptr(int16_t sprite_id, int16_t x_center, uint16_t *surface, int16_t scale_pct, int16_t y_bottom, uint16_t res_off, uint16_t res_seg);
/* @casm-stub addr=0x0C11:0x000C cc=far-callee reg-args=ax,dx,bx */
extern void render_font_string_ptr(int16_t x_pos, int16_t y_pos, uint16_t *surface, int16_t mode, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-mem addr=0x5AD4 */
extern int16_t tribe_render_tile_width;
/* @casm-mem addr=0x5396 */
extern int16_t tribe_render_view_nation;
/* @casm-mem addr=0x084C type=uint8[] */
extern uint8_t tribe_render_colors[];
/* @casm-mem addr=0x089E address-space=far */
extern uint8_t *tribe_render_normal_font_ptr;
/* @casm-stub addr=0x181F:0x0316 cc=far-caller */
extern int16_t tribe_query_mission_0316(int16_t tribe_index, int16_t *out_flag);
/* @casm-mem addr=0x0848 type=uint8[] */
extern uint8_t colony_render_nation_colors[];
/* @casm-stub addr=0x0C11:0x000C cc=far-callee reg-args=ax,dx,bx */
extern void render_font_string_far(int16_t render_x, int16_t render_y, uint16_t descriptor, int16_t spacing, uint8_t far *text, uint16_t font_off, uint16_t font_seg);
/* @casm-stub addr=0x0B9E:0x000A cc=far-callee reg-args=ax,dx,bx */
extern void fill_rect_solid_u8color(int16_t x, int16_t y, int16_t fill_width, uint8_t color, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-mem addr=0x5AD4 */
extern int16_t animation_tile_width;
/* @casm-mem addr=0x8326 */
extern int16_t animation_tile_height;
/* @casm-mem addr=0x0186 */
extern int16_t animation_render_scale;
/* @casm-mem addr=0x8330 */
extern uint16_t anim_back_rect_0;
/* @casm-mem addr=0x8332 */
extern uint16_t anim_back_rect_1;
/* @casm-mem addr=0x8334 */
extern uint16_t anim_back_rect_2;
/* @casm-mem addr=0x8336 */
extern uint16_t anim_back_rect_3;
/* @casm-stub addr=0x181F:0x032C */
extern void animation_prepare_tiles(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x181F:0x0344 */
extern void animation_refresh_tiles(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x0146A cc=far-callee reg-args=ax,dx,bx */
extern void animation_render_unit(int16_t unit, int16_t flags, int16_t x, int16_t scale, int16_t width, int16_t y);
/* @casm-stub addr=0x0B70:0x003A cc=far-callee reg-args=ax,dx,bx */
extern void anim_present_rect_ax_dx_bx(uint16_t source_x, uint16_t source_row, uint16_t destination_x, uint16_t height, uint16_t width, uint16_t destination_y);
/* @casm-stub addr=0x0AE7:0x0002 */
extern int16_t keyboard_queue_ready(void);
/* @casm-mem addr=0x1F56 */
extern uint8_t intro_style_flags;
/* @casm-mem addr=0x1F6A */
extern int16_t intro_display_enabled;
/* @casm-mem addr=0x1F64 */
extern int16_t intro_display_restore;
/* @casm-mem addr=0x1F4A */
extern int16_t intro_text_x;
/* @casm-mem addr=0x1F50 */
extern int16_t intro_text_y;
/* @casm-mem addr=0x8394 type=int16[4] */
extern int16_t intro_difficulty_text_ids[4];
/* @casm-mem addr=0x839E */
extern uint16_t intro_back_surface_0;
/* @casm-mem addr=0x83A0 */
extern uint16_t intro_back_surface_1;
/* @casm-mem addr=0x83A2 */
extern uint16_t intro_back_surface_2;
/* @casm-mem addr=0x83A4 */
extern uint16_t intro_back_surface_3;
/* @casm-mem addr=0x833C type=uint8[] */
extern uint8_t intro_caption_833c[];
/* @casm-stub addr=0x181F:0x044E cc=far-caller */
extern int16_t intro_load_image_044e(uint16_t filename, uint16_t r0, uint16_t r1, uint16_t r2, uint16_t r3, int16_t mode, uint8_t far *palette_buf);
/* @casm-stub addr=0x181F:0x0416 cc=far-caller */
extern void intro_set_caption_0416(int16_t slot, uint8_t far *text);
/* @casm-stub addr=0x181F:0x0422 cc=far-caller */
extern void intro_format_nation_0422(uint16_t dst_off, uint16_t fmt_off, int16_t nation);
/* @casm-stub addr=0x181F:0x040A cc=far-caller */
extern void intro_prepare_text_040a(void);
/* @casm-stub addr=0x05B3:0x0144 cc=far-caller */
extern void intro_append_unit_type_0144(int16_t nation, int16_t flags, uint16_t dst);
/* @casm-stub addr=0x0ADE:0x0004 cc=far-callee */
extern void intro_upload_palette_0004(uint8_t far *palette_buf);
/* @casm-stub addr=0x02D6:0x0000 cc=far-caller */
extern void intro_copy_screen_to_vga_0000(int16_t step);
/* @casm-stub addr=0x004B:0x012E cc=far-caller */
extern void intro_append_number(uint8_t far *destination, int16_t value);
/* @casm-mem addr=0x008A */
extern int16_t intro_done;
/* @casm-mem addr=0x008C */
extern int16_t intro_slide_count;
/* @casm-mem addr=0x0090 */
extern uint16_t intro_last_tick_low;
/* @casm-mem addr=0x0092 */
extern int16_t intro_last_tick_high;
/* @casm-mem addr=0x0090 */
extern int32_t intro_last_tick;
/* @casm-stub addr=0x181F:0x03D4 */
extern void intro_cleanup_sound_03d4(void);
/* @casm-mem addr=0x0094 */
extern int16_t music_requested_track;
/* @casm-mem addr=0x009C */
extern uint16_t music_saved_era;
/* @casm-mem addr=0x83A8 */
extern uint16_t music_phase_seed;
/* @casm-mem addr=0x83A6 */
extern uint16_t music_tempo_seed;
/* @casm-stub addr=0x1059:0x000A */
extern int16_t music_acquire_lock(int16_t lock_id);
/* @casm-stub addr=0x09EF:0x002C */
extern int16_t music_seed(int16_t seed);
/* @casm-stub addr=0x09EF:0x0032 */
extern int16_t music_random_in_range(int16_t minimum, int16_t maximum);
/* @casm-mem addr=0x2DAC */
extern uint16_t back_buffer_offset;
/* @casm-mem addr=0x2DAE */
extern uint16_t back_buffer_segment;
/* @casm-mem addr=0x83AC */
extern uint16_t mouse_present_display;
/* @casm-mem addr=0x00A4 */
extern uint16_t midi_enabled;
/* @casm-mem addr=0x082E */
extern uint16_t *tile_overlay_a;
/* @casm-mem addr=0x082C */
extern uint16_t *tile_overlay_b;
/* @casm-stub addr=0x0A4E:0x0008 reg-args=bx,ax,dx */
extern uint8_t far *tone_calc_surface_addr(uint16_t *descriptor, uint16_t x, uint16_t y);
/* @casm-stub addr=0x181F:0x052E */
extern int16_t ovl_dispatch_flag_action_052E(int16_t action_id);
/* @casm-stub addr=0x1047:0x011F */
extern uint16_t wrapped_text_input_mode(void);
/* @casm-stub addr=0x181F:0x05EC */
extern void wrapped_text_prepare_overlay_05ec(void);
/* @casm-stub addr=0x1059:0x005F */
extern void wrapped_text_release_sound_005f(void);
/* @casm-stub addr=0x175D:0x06B3 */
extern void wrapped_text_reset_video_06b3(void);
/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void crt_puts_0712(uint16_t str_offset);

#else /* Host 64-bit C99 */


/* ── Module-local data structures ─────────────────────────────────────────── */

struct Seg000SurfaceDesc {
    uint16_t height;
    uint16_t stride;
    uint16_t offset;
    uint16_t segment;
};

struct Seg000SpriteMetric {
    uint8_t reserved[62];
    int16_t width;   /* +0x3E */
    int16_t height;  /* +0x40 */
};

struct Seg000SpriteTableEntry {
    uint8_t header[54];
    /* 12-byte descriptors start at +0x36; width at +0x3E, height at +0x40 */
};

struct Seg000SpriteEntry {
    int16_t x;
    int16_t y;
    int16_t field_04;
    int16_t field_06;
    int16_t width;   /* +0x08 */
    int16_t height;  /* +0x0A */
};

struct Seg000ScaledSpriteOut {
    int16_t field_00;
    int16_t field_02;
    int16_t field_04;
    int16_t field_06;
    int16_t width;   /* bp-0x36 relative to bp-0x3E */
    int16_t height;  /* bp-0x34 relative to bp-0x3E */
};

struct Seg000UnitTypeInfo {
    uint8_t base_sprite;  /* +0x00 (DS:0x5232) */
    uint8_t reserved_01;
    uint8_t reserved_02;
    uint8_t max_hp;       /* +0x03 (DS:0x5235) */
    uint8_t reserved_04[10];
};

struct Seg000TribeRecord {
    uint8_t x;            /* +0x00 (DS:0x54EC) */
    uint8_t y;            /* +0x01 (DS:0x54ED) */
    uint8_t nation;       /* +0x02 (DS:0x54EE) */
    uint8_t state;        /* +0x03 (DS:0x54EF) */
    uint8_t population;   /* +0x04 (DS:0x54F0) */
    int8_t mission;       /* +0x05 (DS:0x54F1) */
    uint8_t reserved[4];
    int16_t attitude[4];  /* +0x0A (DS:0x54F6), 18-byte stride */
};

struct Seg000TribeNationInfo {
    uint8_t settlement_style; /* +0x00 (DS:0x5AD8) */
    uint8_t reserved[77];     /* 78-byte stride */
};

struct Seg000ColonyRecord {
    uint8_t x;                       /* +0x00 (DS:0x5D46) */
    uint8_t y;                       /* +0x01 (DS:0x5D47) */
    uint8_t name[24];                /* +0x02 (DS:0x5D48) */
    uint8_t nation;                  /* +0x1A (DS:0x5D60) */
    uint8_t reserved_1b;             /* +0x1B (DS:0x5D61) */
    uint8_t status_flags;            /* +0x1C (DS:0x5D62) */
    uint8_t reserved_1d[2];          /* +0x1D..0x1E */
    int8_t population;               /* +0x1F (DS:0x5D65) */
    uint8_t body[154];               /* +0x20..0xB9 */
    uint8_t known_population[4];     /* +0xBA (DS:0x5E00) */
    uint8_t known_fortification[4];  /* +0xBE (DS:0x5E04) */
    uint8_t tail[8];                 /* +0xC2..0xC9 (202 bytes total) */
};

struct Seg000FontTableEntry {
    uint16_t resource_id; /* +0x00 (DS:0x2F74) */
    uint8_t reserved[14]; /* 16-byte stride */
};

/* ── Module-local data symbols (original DS offsets noted in comments) ────── */

extern uint8_t seg000_dialog_input_flag;                  /* DS:0x004B */
extern uint8_t seg000_dialog_append_suffix[];             /* DS:0x004D */
extern uint8_t seg000_dispatch_suffix_50[];               /* DS:0x0050 */
extern uint8_t seg000_dispatch_suffix_52[];               /* DS:0x0052 */
extern uint8_t seg000_dispatch_suffix_55[];               /* DS:0x0055 */
extern uint8_t seg000_dispatch_suffix_58[];               /* DS:0x0058 */
extern uint8_t seg000_dispatch_suffix_5c[];               /* DS:0x005C */
extern uint8_t seg000_dispatch_suffix_5e[];               /* DS:0x005E */
extern uint8_t seg000_dispatch_suffix_60[];               /* DS:0x0060 */
extern uint8_t seg000_dispatch_suffix_62[];               /* DS:0x0062 */
extern uint8_t seg000_dispatch_suffix_64[];               /* DS:0x0064 */
extern uint8_t seg000_dispatch_suffix_66[];               /* DS:0x0066 */
extern uint8_t seg000_dispatch_suffix_68[];               /* DS:0x0068 */
extern uint8_t seg000_dispatch_suffix_6a[];               /* DS:0x006A */
extern uint8_t seg000_zero_pad_char[];                    /* DS:0x006C */
extern uint8_t seg000_format_render_text_suffix[];        /* DS:0x006E */
extern int16_t seg000_scrollbar_number_indicators;        /* DS:0x0070 */
extern uint8_t seg000_intro_filename_prefix[];            /* DS:0x0072 */
extern uint8_t seg000_intro_zero_digit[];                 /* DS:0x0079 */
extern uint8_t seg000_intro_record_name[];                /* DS:0x007B */
extern uint8_t seg000_intro_dialog_prefix[];              /* DS:0x0084 */
extern int16_t seg000_intro_done;                         /* DS:0x008A */
extern int16_t seg000_intro_slide_count;                  /* DS:0x008C */
extern uint16_t seg000_intro_last_tick_low;               /* DS:0x0090 */
extern int16_t seg000_intro_last_tick_high;               /* DS:0x0092 */
extern int16_t seg000_music_requested_track;              /* DS:0x0094 */
extern uint16_t seg000_music_saved_era;                   /* DS:0x009C */
extern uint16_t seg000_midi_enabled;                      /* DS:0x00A4 */
extern uint8_t seg000_wrapped_text_prompt[];              /* DS:0x00F4 */
extern uint8_t seg000_zoom_shift;                         /* DS:0x0184 */
extern int16_t seg000_animation_render_scale;             /* DS:0x0186 */
extern int16_t seg000_timer_animation_enabled;            /* DS:0x0372 */
extern uint8_t seg000_timer_previous_buttons_low;         /* DS:0x07EE */
extern uint16_t seg000_turn_attack_pending;               /* DS:0x0826 */
extern uint8_t seg000_turn_exit_flag;                     /* DS:0x0828 */
extern uint16_t *seg000_tile_overlay_b;                   /* DS:0x082C */
extern uint16_t *seg000_tile_overlay_a;                   /* DS:0x082E */
extern uint8_t seg000_default_text_foreground;            /* DS:0x0830 */
extern uint8_t seg000_default_text_background;            /* DS:0x0833 */
extern uint16_t seg000_sprite_table_offset;               /* DS:0x083E */
extern uint16_t seg000_sprite_table_segment;              /* DS:0x0840 */
extern struct Seg000SpriteEntry *seg000_sprite_entries;   /* DS:0x083E (+0x36 header) */
extern uint8_t seg000_nation_colors[16];                  /* DS:0x0848 */
extern uint8_t seg000_tribe_colors[12];                   /* DS:0x084C */
extern uint8_t seg000_intro_text_filename[];              /* DS:0x087C */
extern uint8_t seg000_unit_render_display_flags;          /* DS:0x0894 */
extern uint16_t seg000_normal_font_offset;                /* DS:0x089E */
extern uint16_t seg000_normal_font_segment;               /* DS:0x08A0 */
extern uint8_t *seg000_normal_font_data;                  /* DS:0x089E far font header */
extern uint16_t *seg000_dialog_pattern_surface;           /* DS:0x14BA */
extern int16_t seg000_intro_text_x;                       /* DS:0x1F4A */
extern int16_t seg000_intro_text_y;                       /* DS:0x1F50 */
extern uint8_t seg000_intro_style_flags;                  /* DS:0x1F56 */
extern int16_t seg000_intro_display_restore;              /* DS:0x1F64 */
extern int16_t seg000_intro_display_enabled;              /* DS:0x1F6A */
extern uint16_t seg000_dialog_font_offset;                /* DS:0x268A */
extern uint16_t seg000_dialog_font_segment;               /* DS:0x268C */
extern int16_t seg000_display_list_counts[10];            /* DS:0x2CCE */
extern int16_t seg000_scrollbar_list_count;               /* DS:0x2CE0 */
extern int16_t seg000_display_list_secondary[9];          /* DS:0x2CE2 */
extern uint16_t seg000_display_list_entries[10];          /* DS:0x2CF4 */
extern uint16_t seg000_text_buffer_descriptor;            /* DS:0x2D40 */
extern uint8_t *seg000_text_buffer_base;                  /* DS:0x2D42 (far ptr) */
extern uint16_t seg000_text_buffer_entry_count;           /* DS:0x2D52 */
extern uint8_t seg000_dialog_text_buffer[80];             /* DS:0x2D54 */
extern uint16_t seg000_timed_input_deadline_low;          /* DS:0x2DA4 */
extern uint16_t seg000_timed_input_deadline_high;         /* DS:0x2DA6 */
extern uint16_t seg000_back_buffer_offset;                /* DS:0x2DAC */
extern uint16_t seg000_back_buffer_segment;               /* DS:0x2DAE */
extern struct Seg000SurfaceDesc seg000_back_surface;      /* DS:0x2DA8 */
extern uint16_t seg000_font_secondary_resource;           /* DS:0x2DB0 */
extern uint16_t seg000_default_font_resource;             /* DS:0x2E0A */
extern struct Seg000FontTableEntry seg000_font_table[32]; /* DS:0x2F74 */
extern struct Seg000UnitTypeInfo seg000_unit_type_info[]; /* DS:0x5232 */
extern uint8_t seg000_game_options_low;                   /* DS:0x5382 */
extern uint8_t seg000_game_options_high;                  /* DS:0x5383 */
extern int16_t seg000_view_nation_word;                   /* DS:0x5396 */
extern int16_t seg000_unit_render_show_all;               /* DS:0x53A2 */
extern uint8_t seg000_event_flag_bytes[32];               /* DS:0x540A */
extern uint8_t seg000_unit_order_badge_chars[16];         /* DS:0x54DE */
extern struct Seg000TribeRecord seg000_tribes[];          /* DS:0x54EC */
extern int16_t seg000_tile_width;                         /* DS:0x5AD4 */
extern struct Seg000TribeNationInfo seg000_tribe_nations[]; /* DS:0x5AD8 */
extern struct Seg000ColonyRecord seg000_colonies[];       /* DS:0x5D46 */
extern int16_t seg000_tile_height;                        /* DS:0x8326 */
extern int16_t seg000_cursor_grid_offset_x;               /* DS:0x832A */
extern int16_t seg000_cursor_grid_offset_y;               /* DS:0x832C */
extern struct Seg000SurfaceDesc seg000_anim_save_surface; /* DS:0x8330 */
extern uint8_t seg000_intro_caption_buffer[];             /* DS:0x833C */
extern uint16_t seg000_intro_nation_resources[4];         /* DS:0x838C */
extern uint16_t seg000_intro_difficulty_resources[5];     /* DS:0x8394 */
extern struct Seg000SurfaceDesc seg000_intro_surface;     /* DS:0x839E */
extern uint16_t seg000_music_tempo_seed;                  /* DS:0x83A6 */
extern uint16_t seg000_music_phase_seed;                  /* DS:0x83A8 */
extern uint16_t seg000_mouse_present_display;             /* DS:0x83AC */
extern uint8_t seg000_bios_keyboard_shift_flags;          /* BDA 0040:0017 */

/* ── External resident / overlay helper prototypes (typed views) ──────────── */

extern void seg000_blit_tiled_region_ext(
    uint16_t dst_height, uint16_t dst_stride, uint16_t dst_off, uint16_t dst_seg,
    uint16_t pat_height, uint16_t pat_stride, uint16_t pat_off, uint16_t pat_seg,
    int16_t x, int16_t y, int16_t width, int16_t height, int16_t ox, int16_t oy); /* 0x0BF5:0x0000 */
extern void seg000_fill_rect_solid_ext(
    int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height,
    uint16_t surf_height, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg); /* 0x0B9E:0x000A */
extern void seg000_clear_surface_ext(
    uint8_t color, uint16_t surf_height, uint16_t surf_stride,
    uint16_t surf_off, uint16_t surf_seg); /* 0x0B8D:0x0004 */
extern void seg000_draw_dialog_frame_ext(
    int16_t left, int16_t top, int16_t right, int16_t color, int16_t bottom,
    uint16_t surf_height, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg); /* 0x0BCA:0x0002 */
extern int16_t seg000_measure_string_width_ext(
    int16_t spacing, const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x0C2A:0x0006 */
extern int16_t seg000_render_font_string_ext(
    uint16_t *surface, int16_t x, int16_t y, int16_t spacing,
    const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x0C11:0x000C */
extern void seg000_draw_sprite_clipped_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, int16_t y,
    uint16_t table_off, uint16_t table_seg); /* 0x0C11:draw_sprite_clipped */
extern void seg000_draw_sprite_scaled_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, int16_t scale_pct,
    int16_t y, uint16_t table_off, uint16_t table_seg); /* draw_sprite_scaled */
extern void seg000_blit_sprite_solid_color_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, uint8_t color,
    int16_t y, uint16_t table_off, uint16_t table_seg); /* blit_sprite_solid_color */
extern void seg000_scale_sprite_entry_ext(
    int16_t sprite_index, int16_t x, int16_t y,
    struct Seg000ScaledSpriteOut *out_rect, int16_t scale_pct,
    uint16_t table_off, uint16_t table_seg); /* scale_sprite_entry */
extern int16_t seg000_hit_test_rect_ext(
    int16_t left, int16_t top, int16_t right, int16_t bottom); /* 0x0ACB:0x0006 */
extern void seg000_cursor_timer_setup_ext(void); /* 0x0ACB:0x0030 */
extern void seg000_cursor_timer_update_ext(int16_t mode); /* 0x0ACB:0x0056 */
extern void seg000_cursor_timer_tick_ext(int16_t mode, int16_t active); /* 0x0ACB:0x011A */
extern void seg000_set_palette_ext(const uint8_t *palette); /* 0x0ADE:0x0004 */
extern void seg000_set_mouse_callback_far(uint16_t offset, uint16_t segment); /* 0x0A29:0x021B */
extern int16_t seg000_find_unit_chain_tail_ext(int16_t unit_index); /* 0x0427:0x0002 */
extern int16_t seg000_unit_chain_prev_ext(int16_t unit_index); /* 0x0427:0x004A */
extern int16_t seg000_check_bounds_2d_ext(int16_t x, int16_t y); /* check_bounds_2d */
extern int16_t seg000_get_colony_flag_bit_ext(int16_t colony_index, int16_t bit_index); /* get_colony_flag_bit */
extern int16_t seg000_get_2d_table_word_ext(int16_t tribe_nation, int16_t european_nation); /* get_2d_table_word */
extern void seg000_check_viewport_scroll_ext(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t flags); /* check_viewport_scroll */
extern void seg000_format_nation_name_ext(int16_t nation, int16_t mode, uint8_t *buffer); /* 0x05B3:0x0144 */
extern int16_t seg000_load_intro_image_ext(
    uint8_t *filename, uint16_t surf_h, uint16_t surf_w, uint16_t surf_off,
    uint16_t surf_seg, int16_t flags, uint8_t *palette_out); /* 0x181F:0x044E */
extern int16_t seg000_music_acquire_lock_ext(int16_t lock_id); /* 0x1059:0x000A */
extern void seg000_music_release_driver_ext(void); /* 0x1059:0x005F */
extern int16_t seg000_music_seed_ext(uint16_t seed); /* 0x09EF:0x002C */
extern int16_t seg000_music_random_in_range_ext(int16_t minimum, int16_t maximum); /* 0x09EF:0x0032 */
extern void seg000_copy_vga_blit_ext(uint16_t src_off, uint16_t src_seg, uint16_t dst_off, uint16_t dst_seg, uint16_t mode); /* 0x0D1D:0x0132 */
extern uint8_t *seg000_strchr_ext(uint8_t *str, int16_t ch); /* 0x0D1D:0x0C56 */
extern uint16_t seg000_get_keyboard_mode_ext(void); /* 0x1047:0x011F */
extern void seg000_init_mouse_driver_ext(int16_t mode, int16_t flags); /* init_mouse_driver */
extern void seg000_cleanup_display_ext(void); /* 0x175D:0x06B3 */
extern void seg000_exec_wrapped_lines_ext(uint8_t *first_line, uint8_t **lines); /* crt_putenv / spawn */
extern void seg000_print_prompt_ext(const uint8_t *prompt); /* 0x0D1D:0x0712 */
extern void seg000_show_turn_message_ext(int16_t msg_id); /* 0x181F:0x05B6 */
extern uint8_t *seg000_surface_pixel_ptr_ext(const struct Seg000SurfaceDesc *surface, int16_t x, int16_t y); /* 0x0A4E:0x0008 */

/* ── Forward declarations for intra-module calls ──────────────────────────── */

int16_t poll_timed_input(void);
void format_and_print_long(uint16_t low_word, uint16_t high_word);
void truncate_string_at_2D54(void);
int16_t buf_find_268A(const uint8_t *text);
int16_t draw_dialog_text(const uint8_t *text, int16_t x, int16_t y);
void draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box);
void reset_scrollbar_list_count(void);
int16_t cargo_type_jump_dispatch(int16_t profession);
int16_t find_ship_unit_sprite(int16_t default_unit, int16_t search_flag, int16_t *out_unit);
int16_t poll_and_get_event(void);
void far_call_overlay_stub(void);
void display_intro_screen(int16_t screen_number);
void set_flag_bit_540A(int16_t bit_num, int16_t value);
void display_wrapped_text(uint8_t *text_ptr);
void check_game_time(void);

static void seg000_append_dialog_text(const uint8_t *source);
static int16_t seg000_render_text_dialog_impl(int16_t repaint, const uint8_t *title);
static void seg000_append_nth_string(uint8_t *destination, uint16_t index);
static int16_t seg000_measure_normal_text(const uint8_t *text);
static int16_t seg000_draw_colored_text_impl(const uint8_t *text, int16_t x, int16_t y, int16_t color);
static int16_t seg000_draw_centered_colored_text_impl(const uint8_t *text, int16_t x_offset, int16_t width, int16_t y, int16_t color);
static int16_t seg000_draw_dialog_text_colored_impl(const uint8_t *text, int16_t x, int16_t y, int16_t fg_color, int16_t bg_color);
static int16_t seg000_calc_text_layout_spacing_impl(
    int16_t font_index, int16_t count, int16_t *buffer_present, int16_t flags,
    int16_t *stride_out, int16_t *spacing_out, int16_t min_width, int16_t max_width,
    int16_t width_out, int16_t *center_out);
static int16_t seg000_get_unit_cargo_sprite_impl(int16_t unit_index);
static int16_t seg000_translate_key_code_impl(int16_t key);
static void seg000_set_word_009A_impl(uint16_t value);
static void seg000_set_word_0098_impl(uint16_t value);
static void seg000_set_music_track_with_notify_impl(uint16_t track_id);
static void seg000_dispatch_music_track_impl(uint16_t track_id);
static uint8_t seg000_adjust_tone_impl(uint8_t tone, uint8_t base, uint16_t row_pos, uint16_t col_pos);

/* ============================================================================
 * Section 1: Text Buffer, Timed Input & Dialog Formatting (0x00000..0x004AF)
 * ============================================================================ */

#define call_11b4_dst_buf seg000_dialog_text_buffer
#define call_11b4_suffix_str seg000_dialog_append_suffix
#define dispatch_suffix_50 seg000_dispatch_suffix_50
#define dispatch_suffix_52 seg000_dispatch_suffix_52
#define dispatch_suffix_55 seg000_dispatch_suffix_55
#define dispatch_suffix_58 seg000_dispatch_suffix_58
#define dispatch_suffix_5c seg000_dispatch_suffix_5c
#define dispatch_suffix_5e seg000_dispatch_suffix_5e
#define dispatch_suffix_60 seg000_dispatch_suffix_60
#define dispatch_suffix_62 seg000_dispatch_suffix_62
#define dispatch_suffix_64 seg000_dispatch_suffix_64
#define dispatch_suffix_66 seg000_dispatch_suffix_66
#define dispatch_suffix_68 seg000_dispatch_suffix_68
#define dispatch_suffix_6a seg000_dispatch_suffix_6a
#define zero_pad_char_str seg000_zero_pad_char
#define format_render_text_suffix seg000_format_render_text_suffix
#define music_requested_track seg000_music_requested_track

void get_display_dimensions(uint16_t mode, uint16_t *width_offset, uint16_t *height_offset);
void set_quad_2CCA(uint16_t a, uint16_t b, uint16_t c, uint16_t d);
int16_t call_chain_02D4_035C(int16_t a, int16_t b, int16_t c);
uint8_t *ovl_dispatch_50(uint8_t *param);
int16_t ovl_repeat_50(uint8_t *param, int16_t count);
uint8_t *ovl_dispatch_52(uint8_t *param);
uint8_t *ovl_dispatch_55(uint8_t *param);
uint8_t *ovl_dispatch_58(uint8_t *param);
uint8_t *ovl_dispatch_5C(uint8_t *param);
uint8_t *ovl_dispatch_5E(uint8_t *param);
uint8_t *ovl_dispatch_60(uint8_t *param);
uint8_t *ovl_dispatch_62(uint8_t *param);
uint8_t *ovl_dispatch_64(uint8_t *param);
uint8_t *ovl_dispatch_66(uint8_t *param);
uint8_t *ovl_dispatch_68(uint8_t *param);
uint8_t *ovl_dispatch_6A(uint8_t *param);
int16_t adjust_tile_index(int16_t tile_idx);
void swap_word_ptrs(int16_t *ptr_a, int16_t *ptr_b);
void drain_AE7_queue(void);
void request_music_track(int16_t track_id);

/* 0x00000: Initialize text buffer storage and reset entry count. */
void init_text_buffer(uint16_t arg0, uint16_t arg1) {
    text_buffer_init_overlay(
        9, 0x42, dos_get_ds(), arg0, arg1,
        &seg000_text_buffer_descriptor, dos_get_ds());
    seg000_text_buffer_entry_count = 0;
}

/* 0x00022: Release the allocated text buffer overlay block. */
void release_text_buffer(void) {
    text_buffer_release_overlay(&seg000_text_buffer_descriptor, dos_get_ds());
}

/* 0x0002C: Append a far string to the text buffer pool and return its index. */
int16_t add_text_buffer_entry(uint16_t text_offset, uint16_t text_segment) {
    uint16_t len = (uint16_t)(text_buffer_strlen_words(text_offset, text_segment) + 1);
    uint32_t dst_addr = ovl_31_thunk_002C(0, (int16_t)len, 0x2D40, (int16_t)dos_get_ds());
    uint8_t *dst = dos_far_ptr_from_u32(dst_addr);
    uint8_t *src = dos_make_far_ptr(text_segment, text_offset);
    int16_t entry_index;

    crt_far_strcpy(dst, src);
    entry_index = (int16_t)seg000_text_buffer_entry_count;
    ++seg000_text_buffer_entry_count;
    return entry_index;
}

/* 0x00062: Skip `count` NUL-terminated strings in the text buffer and return
 * a pointer to the (count + 1)th string. */
uint8_t *find_nth_string_in_buf(uint16_t count) {
    uint8_t *cursor = seg000_text_buffer_base;
    uint16_t remaining = count;

    while (remaining != 0) {
        uint16_t scan = 0xFFFFu;
        int found = 0;
        while (scan != 0) {
            uint8_t ch = *cursor++;
            --scan;
            if (ch == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            break;
        }
        --remaining;
    }
    return cursor;
}

/* 0x00094: Map dialog mode selector (1..3 or default) to text style width and
 * background color/height code (34). */

/* 0x000C6: Poll keyboard/mouse events until input arrives or the deadline
 * (capped at current tick + 30) expires, then drain the keyboard queue. */
int16_t poll_timed_input(void) {
    if (sound_playing != 0 && mouse_previous_buttons == 0) {
        int32_t now = (int32_t)get_timer_count_indirect();
        int32_t limit = now + 30;
        int32_t deadline = (int32_t)casm_make32(
            seg000_timed_input_deadline_high, seg000_timed_input_deadline_low);
        int32_t end_tick = (limit <= deadline) ? limit : deadline;

        for (;;) {
            int16_t cursor_x = 0;
            int16_t cursor_y = 0;
            if (keyboard_queue_ready() != 0) {
                break;
            }
            if (get_cursor_position(&cursor_x, &cursor_y) != 0) {
                break;
            }
            if ((int32_t)get_timer_count_indirect() >= end_tick) {
                break;
            }
        }
    }
    drain_AE7_queue();
    return 0;
}

/* 0x00144: Poll input, optionally repaint the dialog clip region and wait one
 * timer tick, then clear active dialog/input state flags. */
int16_t display_and_wait(int16_t flag) {
    poll_timed_input();

    if (sound_playing != 0 && flag != 0) {
        if (seg000_dialog_pattern_surface == NULL) {
            fill_rect_register_entry(
                (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
                (int16_t)gfx_clip_right, 34, (int16_t)gfx_clip_bottom,
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
        } else {
            uint16_t *pat = seg000_dialog_pattern_surface;
            seg000_blit_tiled_region_ext(
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment,
                pat[0], pat[1], pat[2], pat[3],
                (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
                (int16_t)gfx_clip_right, (int16_t)gfx_clip_bottom, 0, 0);
        }
        restore_draw_clip(
            (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
            (int16_t)gfx_clip_left, (int16_t)gfx_clip_bottom,
            (int16_t)gfx_clip_right, (int16_t)gfx_clip_top);

        {
            uint32_t start_tick = get_timer_count_indirect();
            while (get_timer_count_indirect() == start_tick) {
            }
        }
    }

    sound_playing = 0;
    seg000_dialog_input_flag = 0;
    sound_mode = 0;
    seg000_dialog_text_buffer[0] = 0;
    return 0;
}

/* 0x0020E: Append `source` followed by the fixed separator at DS:0x004D onto
 * the dialog text buffer at DS:0x2D54. */
static void seg000_append_dialog_text(const uint8_t *source) {
    crt_far_strcat(seg000_dialog_text_buffer, (uint8_t *)source);
    crt_far_strcat(seg000_dialog_text_buffer, seg000_dialog_append_suffix);
}

void call_11B4_twice(int16_t text_off, int16_t text_seg) {
    seg000_append_dialog_text(dos_make_far_ptr(text_seg, text_off));
}

/* 0x00232: Look up string `index` in the text buffer and append it to the
 * dialog text buffer. */
int16_t call_chain_0062_020E(int16_t index) {
    uint8_t *source = find_nth_string_in_buf((uint16_t)index);
    seg000_append_dialog_text(source);
    return 0;
}

/* 0x00248: Format signed 16-bit integer in base 10 and append to dialog buffer. */
void format_and_print_int(int16_t value) {
    uint8_t buffer[20];
    crt_format_word_into_buffer(value, buffer, 10);
    seg000_append_dialog_text(buffer);
}

/* 0x00268: Format 32-bit value (low_word, high_word) in base 10 and append. */
void format_and_print_long(uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
    seg000_append_dialog_text(buffer);
}

/* 0x0028C: Format 32-bit word pair with fixed suffix and append to dialog buffer. */
void format_and_print_str(uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    buffer[0] = 0;
    append_formatted_words_with_suffix(buffer, low_word, high_word);
    seg000_append_dialog_text(buffer);
}

/* 0x002B2 (inline data): If dialog text buffer at DS:0x2D54 is non-empty,
 * trim its final character by writing NUL at index (strlen - 1). */
void truncate_string_at_2D54(void) {
    uint16_t len = crt_near_buffer_length(seg000_dialog_text_buffer);
    if (len != 0) {
        uint16_t actual_len = crt_near_buffer_length(seg000_dialog_text_buffer);
        if (actual_len != 0) {
            seg000_dialog_text_buffer[actual_len - 1] = 0;
        }
    }
}

/* 0x002D4: Poll prior input, activate timed dialog display mode, and arm the
 * 32-bit timer deadline. */
void init_timer_deadline_body(uint16_t mode, uint16_t delay_low, uint16_t delay_high) {
    uint32_t tick;

    poll_timed_input();
    sound_playing = 1;
    seg000_dialog_input_flag = seg000_timer_previous_buttons_low;
    sound_mode = (uint8_t)mode;

    tick = get_timer_count_indirect();
    tick += casm_make32(delay_high, delay_low);
    seg000_timed_input_deadline_low = (uint16_t)tick;
    seg000_timed_input_deadline_high = (uint16_t)(tick >> 16);
}

/* 0x00300: Poll whether the timed dialog deadline has expired; if so, dismiss
 * it via display_and_wait(0) and return 1. */
int16_t poll_timer_deadline(void) {
    if (sound_playing == 0) {
        return 0;
    }
    if (seg000_dialog_input_flag != 0 && mouse_any_event != 0) {
        return 0;
    }
    seg000_dialog_input_flag = 0;

    {
        int32_t now = (int32_t)get_timer_count_indirect();
        int32_t deadline = (int32_t)casm_make32(
            seg000_timed_input_deadline_high, seg000_timed_input_deadline_low);
        if (now < deadline) {
            return 0;
        }
    }

    display_and_wait(0);
    return 1;
}

/* 0x0033E: Set the active graphics clip rectangle globals. */

/* 0x0035C: Render a framed text dialog box in the active clip rectangle. */
static int16_t seg000_render_text_dialog_impl(int16_t repaint, const uint8_t *title) {
    uint16_t color_word = 0;
    uint16_t text_style = 0;
    uint8_t title_buffer[80];
    int16_t left = (int16_t)gfx_clip_left;
    int16_t top = (int16_t)gfx_clip_top;
    int16_t right = (int16_t)gfx_clip_right;
    int16_t bottom = (int16_t)gfx_clip_bottom;

    if (sound_playing == 0 && title == NULL) {
        return 0;
    }

    seg000_draw_dialog_frame_ext(
        (int16_t)(left - 1), (int16_t)(top - 1),
        (int16_t)(left + right), 0, (int16_t)(top + bottom),
        screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);

    get_display_dimensions((uint16_t)sound_mode, &text_style, &color_word);

    if (color_word == 34 && seg000_dialog_pattern_surface != NULL) {
        uint16_t *pat = seg000_dialog_pattern_surface;
        seg000_blit_tiled_region_ext(
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            pat[0], pat[1], pat[2], pat[3],
            left, top, right, bottom, 0, 0);
    } else {
        seg000_fill_rect_solid_ext(
            left, top, right, (uint8_t)color_word, bottom,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
    }

    if (sound_playing != 0) {
        crt_strcpy(title_buffer, seg000_dialog_text_buffer);
    } else {
        crt_far_strcpy(title_buffer, (uint8_t *)title);
    }

    seg000_draw_centered_colored_text_impl(
        title_buffer, left, right, (int16_t)(top + 1), (int16_t)text_style);

    if (repaint != 0) {
        restore_draw_clip(left, top, left, bottom, right, top);
    }
    return 0;
}

int16_t render_text_dialog(int16_t repaint, int16_t title_lo, int16_t title_hi) {
    const uint8_t *title = (title_lo == 0 && title_hi == 0)
        ? NULL
        : dos_make_far_ptr(title_hi, title_lo);
    return seg000_render_text_dialog_impl((int16_t)repaint, title);
}

/* 0x00492: Arm timed dialog deadline then render it immediately. */

/* ============================================================================
 * Section 2: String Append Wrappers & Formatting Helpers (0x004B0..0x006FD)
 * ============================================================================ */

/* 0x004B0: Append near string at DS:0x0050. */

/* 0x004C0: Append DS:0x0050 string `count` times if count > 0. */

/* 0x004E2..0x00582: Append near punctuation/format suffixes at DS:0x0052..0x006A. */

/* 0x00592: Append the Nth string from the text buffer onto `destination`. */
static void seg000_append_nth_string(uint8_t *destination, uint16_t index) {
    uint8_t *source = find_nth_string_in_buf(index);
    crt_far_strcat(destination, source);
}

int16_t call_chain_0062_11B4(int16_t dst_off, int16_t index) {
    seg000_append_nth_string(dos_make_far_ptr(dos_get_ds(), dst_off), (uint16_t)index);
    return 0;
}

/* 0x005AC: Wrap the Nth string in DS:0x0062 and DS:0x0064 delimiters. */
void format_print_and_restore(uint8_t *buffer, uint16_t format_index) {
    uint8_t *source;
    ovl_dispatch_62(buffer);
    source = find_nth_string_in_buf(format_index);
    crt_far_strcat(buffer, source);
    ovl_dispatch_64(buffer);
}

/* 0x005DE: Format signed 16-bit integer in base 10 and append to `destination`. */
void append_int_to_buf(uint8_t *destination, int16_t value) {
    uint8_t buffer[20];
    crt_format_word_into_buffer(value, buffer, 10);
    crt_far_strcat(destination, buffer);
}

/* 0x00606: Format 16-bit integer in base 2, left-padded with '0' to width 8,
 * and append to `destination`. */
void append_padded_int_to_buf(uint8_t *destination, int16_t value) {
    uint8_t buffer[20];
    int16_t length;
    int16_t pad;

    crt_format_word_into_buffer(value, buffer, 2);
    length = (int16_t)crt_near_buffer_length(buffer);
    for (pad = (int16_t)(8 - length); pad > 0; --pad) {
        crt_far_strcat(destination, seg000_zero_pad_char);
    }
    crt_far_strcat(destination, buffer);
}

/* 0x0066E: Format 32-bit value in base 10 and append to `destination`. */
void append_long_to_buf(uint8_t *destination, uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
    crt_far_strcat(destination, buffer);
}

/* 0x00698: Append formatted 32-bit integer followed by DS:0x006E suffix. */
void format_and_render_text(
    uint16_t buffer_offset, uint16_t buffer_segment,
    uint16_t value_low, uint16_t value_high
) {
    uint8_t *destination = dos_make_far_ptr(buffer_segment, buffer_offset);
    append_long_to_buf(destination, value_low, value_high);
    crt_far_strcat(destination, seg000_format_render_text_suffix);
}

/* 0x006C6: Measure pixel width of `text` in normal font minus 1. */
static int16_t seg000_measure_normal_text(const uint8_t *text) {
    return (int16_t)(seg000_measure_string_width_ext(
        0, text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);
}

int16_t buf_find_089E(int16_t text_off, int16_t text_seg) {
    return seg000_measure_normal_text(dos_make_far_ptr(text_seg, text_off));
}

/* 0x006E2: Measure pixel width of `text` in dialog font minus 1. */
int16_t buf_find_268A(const uint8_t *text) {
    return (int16_t)(seg000_measure_string_width_ext(
        0, text, seg000_dialog_font_offset, seg000_dialog_font_segment) - 1);
}

/* ============================================================================
 * Section 3: Text Measurement, Font Rendering & Scrollbars (0x006FE..0x0101D)
 * ============================================================================ */

/* 0x006FE: Set default text foreground color and draw text in normal font. */
static int16_t seg000_set_color_and_draw_text_impl(const uint8_t *text, int16_t x, int16_t y) {
    text_color_overlay_fg_selector((int16_t)seg000_default_text_foreground, -1, 0, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

int16_t set_color_and_draw_text(int16_t text_off, int16_t text_seg, int16_t x, int16_t y) {
    return seg000_set_color_and_draw_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)x, (int16_t)y);
}

/* 0x00738: Draw text in normal font with solid color `color`. */
static int16_t seg000_draw_colored_text_impl(const uint8_t *text, int16_t x, int16_t y, int16_t color) {
    text_color_overlay_fg_bg(color, color, -1, color);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

int16_t draw_colored_text(int16_t text_off, int16_t text_seg, int16_t x, int16_t y, int16_t color) {
    return seg000_draw_colored_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)x, (int16_t)y, (int16_t)color);
}

/* 0x00772: Draw text right-aligned ending at `right_x` in normal font. */
static int16_t seg000_draw_right_aligned_text_impl(const uint8_t *text, int16_t right_x, int16_t y, int16_t color) {
    int16_t width;
    int16_t draw_x;

    text_color_overlay_fg_bg(color, color, -1, color);
    width = seg000_measure_string_width_ext(
        0, text, seg000_normal_font_offset, seg000_normal_font_segment);
    draw_x = (int16_t)(right_x - width);
    seg000_render_font_string_ext(
        &screen_height, draw_x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
    return draw_x;
}

int16_t draw_right_aligned_text(int16_t text_off, int16_t text_seg, int16_t right_x, int16_t y, int16_t color) {
    return seg000_draw_right_aligned_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)right_x, (int16_t)y, (int16_t)color);
}

/* 0x007C8: Center text horizontally within [x_offset, x_offset + width) and
 * draw with normal font. */
static int16_t seg000_draw_centered_colored_text_impl(
    const uint8_t *text, int16_t x_offset, int16_t width, int16_t y, int16_t color
) {
    int16_t text_width = seg000_measure_normal_text(text);
    int16_t draw_x = (int16_t)((width >> 1) - (text_width >> 1) + x_offset);
    if (draw_x < 0) {
        draw_x = 0;
    }
    return seg000_draw_colored_text_impl(text, draw_x, y, color);
}

int16_t draw_centered_colored_text(
    int16_t text_off, int16_t text_seg, int16_t x_offset,
    int16_t width, int16_t y, int16_t color, int16_t unused_color
) {
    (void)unused_color;
    return seg000_draw_centered_colored_text_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x_offset, (int16_t)width, (int16_t)y, (int16_t)color);
}

/* 0x0080C: Draw text using default foreground/background colors and dialog font. */
int16_t draw_dialog_text(const uint8_t *text, int16_t x, int16_t y) {
    text_color_overlay_fg_bg(
        (int16_t)seg000_default_text_foreground,
        (int16_t)seg000_default_text_background, -1, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
}

/* 0x0084A: Draw text using explicit foreground/background colors and dialog font. */
static int16_t seg000_draw_dialog_text_colored_impl(
    const uint8_t *text, int16_t x, int16_t y, int16_t fg_color, int16_t bg_color
) {
    text_color_overlay(-1, fg_color, bg_color, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
}

int16_t draw_dialog_text_colored(
    int16_t text_off, int16_t text_seg, int16_t x, int16_t y,
    int16_t fg_color, int16_t bg_color
) {
    return seg000_draw_dialog_text_colored_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x, (int16_t)y, (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x00882: Draw right-aligned text in dialog font with fg/bg colors. */
static int16_t seg000_render_text_at_pos_impl(
    const uint8_t *text, int16_t right_x, int16_t y, int16_t fg_color, int16_t bg_color
) {
    int16_t width;
    int16_t draw_x;

    text_color_overlay(-1, fg_color, bg_color, 0);
    width = seg000_measure_string_width_ext(
        0, text, seg000_dialog_font_offset, seg000_dialog_font_segment);
    draw_x = (int16_t)(right_x - width);
    seg000_render_font_string_ext(
        &screen_height, draw_x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
    return draw_x;
}

int16_t render_text_at_pos(
    int16_t text_off, int16_t text_seg, int16_t right_x,
    int16_t y, int16_t fg_color, int16_t bg_color
) {
    return seg000_render_text_at_pos_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)right_x, (int16_t)y, (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x008E0: Center text within [x_offset, x_offset + width) and draw in dialog font. */
static int16_t seg000_draw_centered_dialog_text_impl(
    const uint8_t *text, int16_t x_offset, int16_t width,
    int16_t y, int16_t fg_color, int16_t bg_color
) {
    int16_t text_width = buf_find_268A(text);
    int16_t draw_x = (int16_t)((width >> 1) - (text_width >> 1) + x_offset);
    if (draw_x < 0) {
        draw_x = 0;
    }
    return seg000_draw_dialog_text_colored_impl(text, draw_x, y, fg_color, bg_color);
}

int16_t draw_centered_dialog_text(
    int16_t text_off, int16_t text_seg, int16_t x_offset,
    int16_t width, int16_t y, int16_t fg_color, int16_t bg_color
) {
    return seg000_draw_centered_dialog_text_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x_offset, (int16_t)width, (int16_t)y,
        (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x00928: Append the resource name for `font_idx` (or default if < 0) to
 * `buffer`, plus a space and secondary label for indices 8..23. */
static void seg000_load_and_set_font_impl(uint8_t *buffer, int16_t font_idx) {
    uint16_t resource_id = (font_idx >= 0)
        ? seg000_font_table[font_idx].resource_id
        : seg000_default_font_resource;
    seg000_append_nth_string(buffer, resource_id);

    if (font_idx >= 8 && font_idx < 24) {
        ovl_dispatch_50(buffer);
        seg000_append_nth_string(buffer, seg000_font_secondary_resource);
    }
}

int16_t load_and_set_font(int16_t buf_off, int16_t font_idx) {
    seg000_load_and_set_font_impl(
        dos_make_far_ptr(dos_get_ds(), buf_off), (int16_t)(int8_t)font_idx);
    return 0;
}

/* 0x00974: Calculate sprite-strip layout spacing, shift compression, remainder,
 * and optional horizontal centering offset. */
static int16_t seg000_calc_text_layout_spacing_impl(
    int16_t font_index, int16_t count, int16_t *buffer_present, int16_t flags,
    int16_t *stride_out, int16_t *spacing_out, int16_t min_width, int16_t max_width,
    int16_t width_out, int16_t *center_out
) {
    int16_t character_spacing = 0;
    int16_t glyph_width;
    int16_t available_width;
    int16_t unscaled_width;
    int16_t column_width;
    int16_t remaining_width;
    (void)width_out;

    if (count == 0 || buffer_present == NULL) {
        return 0;
    }

    *stride_out = 0;
    glyph_width = seg000_sprite_entries[font_index].width;
    if ((flags & 2) != 0) {
        glyph_width += 2;
    }

    available_width = (int16_t)(max_width - glyph_width);
    if (count <= 1) {
        character_spacing = 1;
    } else {
        int16_t step = (int16_t)(available_width / (count - 1));
        int16_t limit = (int16_t)(glyph_width + 1);
        if (step > limit) {
            step = limit;
        }
        if (step < 1) {
            step = 1;
        }
        character_spacing = step;
    }

    unscaled_width = (int16_t)((count - 1) * character_spacing);
    column_width = (int16_t)(unscaled_width + glyph_width);

    while ((unscaled_width >> (uint8_t)(*stride_out)) > available_width) {
        ++(*stride_out);
        column_width = (int16_t)((unscaled_width >> (uint8_t)(*stride_out)) + glyph_width);
    }

    remaining_width = (int16_t)(((min_width - 1) > column_width ? min_width : max_width) - column_width);
    if (spacing_out != NULL) {
        *spacing_out = remaining_width;
    }
    if (min_width != 0 && center_out != NULL) {
        *center_out += (int16_t)(remaining_width >> 1);
    }
    return character_spacing;
}

int16_t calc_text_layout_spacing(
    int16_t font_index, int16_t count, int16_t has_buffer, int16_t flags,
    int16_t stride_arg, int16_t spacing_arg, int16_t min_width,
    int16_t max_width, int16_t width_out, int16_t center_arg
) {
    int16_t stride_val = (int16_t)stride_arg;
    int16_t spacing_val = (int16_t)spacing_arg;
    int16_t center_val = (int16_t)center_arg;
    int16_t present_sentinel = 1;
    return seg000_calc_text_layout_spacing_impl(
        (int16_t)font_index, (int16_t)count,
        has_buffer != 0 ? &present_sentinel : NULL,
        (int16_t)flags, &stride_val, &spacing_val,
        (int16_t)min_width, (int16_t)max_width, (int16_t)width_out, &center_val);
}

/* 0x00A4E: Draw a positive decimal number with optional dark background box. */
void draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box) {
    uint8_t number_text[20];
    int16_t pixel_width;

    if (value <= 0) {
        return;
    }

    y += 2;
    crt_format_word_into_buffer(value, number_text, 10);
    pixel_width = (int16_t)(seg000_measure_string_width_ext(
        0, number_text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);

    if (box != 0) {
        seg000_fill_rect_solid_ext(
            x, y, (int16_t)(pixel_width + 2), 0, 7,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
    }

    text_color_overlay_fg_bg(color, color, -1, color);
    seg000_render_font_string_ext(
        &screen_height, (int16_t)(x + 1), (int16_t)(y + 1), 0, number_text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

/* 0x00AE4: Draw a horizontal strip of sprites with selected-portion markers
 * (sprite 56) and optional numeric count badges. */
static int16_t seg000_draw_scrollbar_impl(
    int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags,
    int16_t start_position, int16_t min_width, int16_t max_width,
    int16_t row, int16_t cursor_position
) {
    int16_t spacing_shift = 0;
    int16_t spacing_remainder = 0;
    int16_t cursor_step;
    int16_t original_start;
    int16_t remaining_count;
    int16_t scaled_remaining;
    int16_t scaled_track;
    int16_t scaled_count;
    int16_t initial_cursor_x;
    int16_t selected_cursor_x = 0;
    int16_t spacing_accumulator = 0;
    int16_t item_index;
    int16_t draw_labels;

    cursor_step = seg000_calc_text_layout_spacing_impl(
        sprite_index, track_size, &total_count, flags,
        &spacing_shift, &spacing_remainder, min_width, max_width,
        row, &cursor_position);
    if (cursor_step == 0) {
        return 0;
    }

    original_start = start_position;
    remaining_count = (int16_t)(total_count - start_position);
    scaled_remaining = remaining_count;

    start_position >>= (uint8_t)spacing_shift;
    scaled_remaining >>= (uint8_t)spacing_shift;
    scaled_track = (int16_t)(track_size >> (uint8_t)spacing_shift);
    scaled_count = (int16_t)(total_count >> (uint8_t)spacing_shift);

    if (spacing_shift != 0 && ((original_start & remaining_count & 1) != 0)) {
        ++remaining_count;
    }

    initial_cursor_x = cursor_position;
    for (item_index = 0; item_index < scaled_count; ++item_index) {
        if ((flags & 2) != 0) {
            render_unit_tile_parts(
                (uint16_t)cursor_position, (uint16_t)(row + 1),
                (uint16_t)sprite_index, 3);
        } else {
            seg000_draw_sprite_clipped_ext(
                &screen_height, sprite_index, cursor_position, (int16_t)(row + 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }

        if (scaled_remaining == item_index) {
            selected_cursor_x = cursor_position;
        }
        if (scaled_remaining <= item_index) {
            seg000_draw_sprite_clipped_ext(
                &screen_height, 56, cursor_position, (int16_t)(row + 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }

        cursor_position += cursor_step;
        if ((flags & 1) != 0) {
            spacing_accumulator += spacing_remainder;
            while (spacing_accumulator >= scaled_track) {
                spacing_accumulator -= scaled_track;
                ++cursor_position;
            }
        }
    }

    draw_labels = seg000_scrollbar_number_indicators;
    if (cursor_step == 1 && total_count > 1) {
        draw_labels = 1;
    }
    if (draw_labels != 0) {
        draw_number_indicator(remaining_count, (int16_t)(initial_cursor_x + 2), row, 15, 1);
        draw_number_indicator(original_start, (int16_t)(selected_cursor_x + 2), row, 12, 1);
    }
    return draw_labels;
}

int16_t draw_scrollbar(
    int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags,
    int16_t start_position, int16_t min_width, int16_t max_width,
    int16_t row, int16_t cursor_position
) {
    return seg000_draw_scrollbar_impl(
        (int16_t)sprite_index, (int16_t)track_size, (int16_t)total_count,
        (int16_t)flags, (int16_t)start_position, (int16_t)min_width,
        (int16_t)max_width, (int16_t)row, (int16_t)cursor_position);
}

/* 0x00C4A: Hit-test the current mouse click against a horizontal strip of
 * scrollbar items, scanning right-to-left; returns clicked index or -1. */
static int16_t seg000_scrollbar_hit_test_impl(
    int16_t sprite_index, int16_t track_size, int16_t item_count, int16_t flags,
    int16_t min_width, int16_t max_width, int16_t row, int16_t item_position
) {
    int16_t hit_index = -1;
    int16_t spacing_shift = 0;
    int16_t item_step;
    int16_t sprite_width;
    int16_t sprite_height;
    int16_t item_index;

    item_step = seg000_calc_text_layout_spacing_impl(
        sprite_index, track_size, &item_count, flags,
        &spacing_shift, NULL, min_width, max_width, row, &item_position);
    if (item_step == 0) {
        return -1;
    }

    sprite_width = seg000_sprite_entries[sprite_index].width;
    if ((flags & 2) != 0) {
        sprite_width += 2;
    }
    sprite_height = seg000_sprite_entries[sprite_index].height;

    item_position += (int16_t)((item_count - 1) * item_step);
    for (item_index = (int16_t)(item_count - 1); item_index >= 0 && hit_index < 0; --item_index) {
        if (seg000_hit_test_rect_ext(
                item_position, (int16_t)(row + 1),
                (int16_t)(item_position + sprite_width - 1),
                (int16_t)(row + sprite_height)) != 0) {
            hit_index = item_index;
        }
        item_position -= item_step;
    }
    return hit_index;
}

int16_t scrollbar_hit_test(
    int16_t sprite_index, int16_t track_size, int16_t item_count, int16_t flags,
    int16_t min_width, int16_t max_width, int16_t row, int16_t item_position
) {
    return seg000_scrollbar_hit_test_impl(
        (int16_t)sprite_index, (int16_t)track_size, (int16_t)item_count,
        (int16_t)flags, (int16_t)min_width, (int16_t)max_width,
        (int16_t)row, (int16_t)item_position);
}

/* 0x00D04: Render the queued multi-group display list (DS:0x2CCE/0x2CE2/0x2CF4)
 * with adaptive spacing, marker overlays (sprites 56/58), and numeric badges. */
static int16_t seg000_render_scrollbar_list_impl(
    int16_t current_x, int16_t row_y, int16_t extent, int16_t item_spacing
) {
    int16_t total_entries = 0;
    int16_t multi_item_count = 0;
    int16_t extra_marker_count = 0;
    int16_t total_sprite_width = 0;
    int16_t spacing_adjustment = 0;
    int16_t available_extent = 0;
    int16_t marker_step = 0;
    int16_t spacing_shift = 0;
    int16_t item_index;

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        int16_t count = seg000_display_list_counts[item_index];
        total_entries += count;
        if (count > 1) {
            ++multi_item_count;
            extra_marker_count += (int16_t)(count - 1);
        }
    }

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        uint16_t sprite_id = seg000_display_list_entries[item_index] & 0x0FFFu;
        total_sprite_width += seg000_sprite_entries[sprite_id].width;
    }

    for (;;) {
        int16_t item_extent = (int16_t)(total_sprite_width - seg000_scrollbar_list_count * spacing_adjustment);
        if (item_extent < 0) {
            item_extent = 0;
        }
        available_extent = (int16_t)(extent - item_extent + (1 - seg000_scrollbar_list_count) * item_spacing);
        if (available_extent >= multi_item_count) {
            break;
        }
        if (item_spacing > 0) {
            --item_spacing;
        } else if (item_extent > 0) {
            ++spacing_adjustment;
        } else {
            available_extent = multi_item_count;
            break;
        }
    }

    if (extra_marker_count != 0) {
        marker_step = (int16_t)(available_extent / extra_marker_count);
        if (marker_step == 0) {
            do {
                ++spacing_shift;
            } while ((extra_marker_count >> (uint8_t)spacing_shift) > available_extent);
        }
    }

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        uint16_t entry_word = seg000_display_list_entries[item_index];
        uint16_t sprite_id = entry_word & 0x0FFFu;
        int16_t sprite_width = seg000_sprite_entries[sprite_id].width;
        int16_t count = seg000_display_list_counts[item_index];
        int16_t secondary = seg000_display_list_secondary[item_index];
        int16_t draw_step = 1;
        int16_t primary_count = (int16_t)(count - secondary);
        int16_t selected_index = (int16_t)(primary_count >> (uint8_t)spacing_shift);
        int16_t marker_limit = (int16_t)(count >> (uint8_t)spacing_shift);
        int16_t label_start_x = current_x;
        int16_t selected_x = -1;
        int16_t marker_index;
        int16_t draw_labels;

        if (marker_step != 0) {
            draw_step = (int16_t)(sprite_width + 1);
            if (draw_step > marker_step) {
                draw_step = marker_step;
            }
        }

        for (marker_index = 0; marker_index < marker_limit; ++marker_index) {
            if (marker_index == selected_index) {
                selected_x = current_x;
            }
            if ((entry_word & 0x4000u) != 0 && marker_index < selected_index) {
                seg000_draw_sprite_clipped_ext(
                    &screen_height, 58, current_x, row_y,
                    seg000_sprite_table_offset, seg000_sprite_table_segment);
            } else {
                seg000_draw_sprite_clipped_ext(
                    &screen_height, (int16_t)sprite_id, current_x, row_y,
                    seg000_sprite_table_offset, seg000_sprite_table_segment);
                if ((entry_word & 0x8000u) != 0 ||
                    (marker_index >= selected_index && (entry_word & 0x4000u) == 0)) {
                    seg000_draw_sprite_clipped_ext(
                        &screen_height, 56, current_x, row_y,
                        seg000_sprite_table_offset, seg000_sprite_table_segment);
                }
            }
            if (marker_index < marker_limit - 1) {
                current_x += draw_step;
            }
        }

        draw_labels = seg000_scrollbar_number_indicators;
        if (draw_step == 1 && count > 1) {
            draw_labels = 1;
        }
        if (draw_labels != 0) {
            int16_t secondary_label = secondary;
            int16_t primary_color = (entry_word & 0x8000u) ? 12 : 15;
            int16_t secondary_color = (entry_word & 0x4000u) ? 15 : 12;

            if ((entry_word & 0x4000u) != 0) {
                primary_count += secondary_label;
                secondary_label = 0;
            }
            draw_number_indicator(primary_count, (int16_t)(label_start_x + 2), row_y, primary_color, 1);
            draw_number_indicator(secondary_label, (int16_t)(selected_x + 2), row_y, secondary_color, 1);
        }

        current_x += (int16_t)(sprite_width - spacing_adjustment + item_spacing);
    }

    return seg000_scrollbar_list_count;
}

int16_t render_scrollbar_list(
    int16_t current_x, int16_t row_y, int16_t extent, int16_t item_spacing
) {
    return seg000_render_scrollbar_list_impl(
        current_x, row_y, extent, item_spacing);
}

/* 0x00FEA: Reset the queued scrollbar display list count to zero. */
void reset_scrollbar_list_count(void) {
    seg000_scrollbar_list_count = 0;
}

/* 0x00FF2: Append an entry to the display list arrays if count or secondary is nonzero. */
void append_display_entry(uint16_t entry_value, uint16_t incoming_bx, uint16_t incoming_dx) {
    int16_t index;
    if (incoming_dx == 0 && incoming_bx == 0) {
        return;
    }
    index = seg000_scrollbar_list_count;
    seg000_display_list_entries[index] = entry_value;
    seg000_display_list_counts[index] = (int16_t)incoming_dx;
    seg000_display_list_secondary[index] = (int16_t)incoming_bx;
    ++seg000_scrollbar_list_count;
}

/* ============================================================================
 * Section 4: Tile Blitting, Cargo Sprite Lookup & Map Entity Rendering
 *            (0x0101E..0x024CB)
 * ============================================================================ */

/* 0x0101E: Scale signed 16-bit value by 256 (fixed-point << 8) and invoke
 * overlay 31 thunk 0x029A. */
int16_t shift_and_call_181F(int16_t value) {
    int32_t scaled = ((int32_t)(int8_t)value) << 8;
    uint32_t res = ovl_31_thunk_029A(
        (uint16_t)((uint32_t)scaled >> 16), (uint16_t)(uint32_t)scaled);
    return (int16_t)res;
}

/* 0x01036: Remap tile indices into the display tile bank (9 and 17 -> 8;
 * indices >= 8 subtract 15). */

/* 0x01060: Copy an opaque 16x16 tile from `src_tiles` to `surface` at (gfx_x, gfx_y). */
static void seg000_copy_tile_16x16_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t *dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    uint16_t stride = surface->stride;
    const uint8_t *src = src_tiles + ((uint16_t)(uint8_t)adjusted << 8);
    int16_t row;

    for (row = 0; row < 16; ++row) {
        casm_memcpy_bytes(dst, src, 16);
        src += 16;
        dst += stride;
    }
}

int16_t copy_tile_16x16(
    int16_t src_off, int16_t src_seg, int16_t tile_index,
    int16_t gfx_struct, int16_t gfx_x, int16_t gfx_y
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_16x16_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y);
    return 0;
}

/* 0x010C4: Copy a 16x16 tile skipping destination pixels that are already nonzero. */
static void seg000_copy_tile_16x16_masked_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t *dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    uint16_t stride = surface->stride;
    const uint8_t *src = src_tiles + ((uint16_t)(uint8_t)adjusted << 8);
    int16_t row;
    int16_t col;

    for (row = 0; row < 16; ++row) {
        for (col = 0; col < 16; ++col) {
            if (dst[col] == 0) {
                dst[col] = src[col];
            }
        }
        src += 16;
        dst += stride;
    }
}

int16_t copy_tile_16x16_masked(
    int16_t src_off, int16_t src_seg, int16_t tile_index,
    int16_t gfx_struct, int16_t gfx_x, int16_t gfx_y
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_16x16_masked_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y);
    return 0;
}

/* 0x01136: Copy a 16x16 tile downscaled by 2^scale centered at (gfx_x, gfx_y). */
static void seg000_copy_tile_scaled_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t shift = (uint8_t)scale;
    int16_t dim = (int16_t)(16 >> shift);
    int16_t sample_step = (int16_t)(1 << shift);
    int16_t source_row_stride = (int16_t)(16 << shift);
    int16_t horiz_inset = (int16_t)(sample_step >> 1);
    int16_t vert_inset = (int16_t)(horiz_inset << 4);
    uint8_t *dst;
    uint16_t stride;
    const uint8_t *src_row;
    int16_t row;
    int16_t col;

    gfx_y -= (int16_t)(dim - 1);
    gfx_x -= (int16_t)(dim >> 1);

    dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    stride = surface->stride;
    src_row = src_tiles + ((uint16_t)(uint8_t)adjusted << 8) + horiz_inset + vert_inset;

    for (row = 0; row < dim; ++row) {
        const uint8_t *src_col = src_row;
        for (col = 0; col < dim; ++col) {
            dst[col] = *src_col;
            src_col += sample_step;
        }
        src_row += source_row_stride;
        dst += stride;
    }
}

int16_t copy_tile_scaled(
    int16_t src_off, int16_t src_seg, int16_t tile_index,
    int16_t gfx_struct, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_scaled_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y, (int16_t)scale);
    return 0;
}

/* 0x011EC: Copy a downscaled 16x16 tile skipping nonzero destination pixels. */
static void seg000_copy_tile_scaled_masked_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t shift = (uint8_t)scale;
    int16_t dim = (int16_t)(16 >> shift);
    int16_t sample_step = (int16_t)(1 << shift);
    int16_t source_row_stride = (int16_t)(16 << shift);
    int16_t horiz_inset = (int16_t)(sample_step >> 1);
    int16_t vert_inset = (int16_t)(horiz_inset << 4);
    uint8_t *dst;
    uint16_t stride;
    const uint8_t *src_row;
    int16_t row;
    int16_t col;

    gfx_y -= (int16_t)(dim - 1);
    gfx_x -= (int16_t)(dim >> 1);

    dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    stride = surface->stride;
    src_row = src_tiles + ((uint16_t)(uint8_t)adjusted << 8) + horiz_inset + vert_inset;

    for (row = 0; row < dim; ++row) {
        const uint8_t *src_col = src_row;
        for (col = 0; col < dim; ++col) {
            if (dst[col] == 0) {
                dst[col] = *src_col;
            }
            src_col += sample_step;
        }
        src_row += source_row_stride;
        dst += stride;
    }
}

int16_t copy_tile_scaled_masked(
    int16_t src_off, int16_t src_seg, int16_t tile_index,
    int16_t gfx_struct, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_scaled_masked_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y, (int16_t)scale);
    return 0;
}

/* 0x012B2 (inline data): Map colonist profession codes 0x13..0x1C to display
 * sprite indices; all other professions map to (profession + 82). */
int16_t cargo_type_jump_dispatch(int16_t profession) {
    switch (profession) {
        case PROF_FREE_COLONIST:      /* 0x13 */
        case PROF_FREE_COLONIST_ALT:  /* 0x1C */
            return 0x0065;
        case PROF_HARDY_PIONEER:      /* 0x14 */
            return 0x003B;
        case PROF_VETERAN_SOLDIER:    /* 0x15 */
            return 0x003C;
        case PROF_SEASONED_SCOUT:     /* 0x16 */
            return 0x003D;
        case PROF_JESUIT_MISSIONARY:  /* 0x18 */
            return 0x003E;
        case PROF_INDENTURED_SERVANT: /* 0x19 */
            return 0x006B;
        case PROF_PETTY_CRIMINAL:     /* 0x1A */
            return 0x006C;
        case PROF_INDIAN_CONVERT:     /* 0x1B */
            return 0x0043;
        default:
            return (int16_t)(profession + 82);
    }
}

/* 0x01310: Determine the display sprite index for unit `unit_index`, taking
 * unit type, profession overrides, and damaged artillery into account. */
static int16_t seg000_get_unit_cargo_sprite_impl(int16_t unit_index) {
    int16_t unit_type = (int16_t)Unit[unit_index].type;
    int16_t profession = (int16_t)(int8_t)Unit[unit_index].profession;
    int16_t sprite_index = (int16_t)seg000_unit_type_info[unit_type].base_sprite;

    if (unit_type == 0) {
        sprite_index = cargo_type_jump_dispatch(profession);
    }

    if (unit_type == 2 && profession != PROF_HARDY_PIONEER) {
        sprite_index = 0x4A;
    }
    if (unit_type == 1 && profession != PROF_VETERAN_SOLDIER) {
        sprite_index = 0x4B;
    }
    if (unit_type == 4 && profession != PROF_VETERAN_SOLDIER) {
        sprite_index = 0x4D;
    }
    if (unit_type == 5 && profession != PROF_SEASONED_SCOUT) {
        sprite_index = 0x4C;
    }
    if (unit_type == 3 && profession != PROF_JESUIT_MISSIONARY) {
        sprite_index = 0x4E;
    }
    if (unit_type == 11 && (Unit[unit_index].flags & 0x80u) != 0) {
        sprite_index = 0x42;
    }

    return sprite_index;
}

int16_t get_unit_cargo_sprite(int16_t unit_index) {
    return seg000_get_unit_cargo_sprite_impl((int16_t)unit_index);
}

/* 0x013BE: Optionally search the tile's unit stack for a ship (types 13..18),
 * store the chosen unit index in `*out_unit`, and return its display sprite. */
int16_t find_ship_unit_sprite(int16_t default_unit, int16_t search_flag, int16_t *out_unit) {
    int16_t selected = -1;

    if (search_flag != 0) {
        int16_t unit = seg000_find_unit_chain_tail_ext(default_unit);
        while (unit >= 0 && selected < 0) {
            uint8_t unit_type = Unit[unit].type;
            if (unit_type >= 13 && unit_type <= 18) {
                selected = unit;
            }
            unit = seg000_unit_chain_prev_ext(unit);
        }
    }

    if (selected < 0) {
        selected = default_unit;
    }
    *out_unit = selected;
    return seg000_get_unit_cargo_sprite_impl(selected);
}

/* 0x0140C: Render a unit sprite silhouette (bit 0) and/or inset sprite (bit 1);
 * bit 2 selects silhouette color 0x5F instead of black (0x00). */
void render_unit_tile_parts(
    uint16_t y_offset, uint16_t tile_sprite, uint16_t sprite_index, uint16_t flags
) {
    if ((flags & 1u) != 0) {
        uint8_t color = (flags & 4u) ? 0x5Fu : 0u;
        seg000_blit_sprite_solid_color_ext(
            &screen_height, (int16_t)sprite_index, (int16_t)y_offset,
            color, (int16_t)tile_sprite,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }
    if ((flags & 2u) != 0) {
        seg000_draw_sprite_clipped_ext(
            &screen_height, (int16_t)sprite_index, (int16_t)(y_offset + 2),
            (int16_t)tile_sprite,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }
}

/* 0x0146A: Render a complete unit tile including scaled/full sprite, stacked-unit
 * shadow badge, nationality badge, move/cargo/HP indicator, and damage overlay. */
void render_unit_tile(
    int16_t sprite_x, int16_t render_flags, int16_t unit_ref,
    int16_t scale_pct, int16_t surface_width, int16_t y_pos
) {
    int16_t drawn_unit = unit_ref;
    int16_t sprite_entry_idx;
    int16_t has_stack_behind = 0;
    int16_t render_mode = 0;
    int16_t unit_type;
    int16_t nation_index;
    int16_t order_code;
    int16_t is_hidden_privateer = 0;
    int16_t is_damaged = 0;
    uint8_t badge_char;
    uint8_t badge_color;
    uint8_t fill_color;
    uint8_t badge_text[2];
    int16_t badge_width;
    int16_t badge_height;
    int16_t sprite_width;
    int16_t total_width;
    int16_t sprite_height;
    int16_t draw_x;

    render_flags &= ~0x20;
    sprite_entry_idx = find_ship_unit_sprite(unit_ref, (int16_t)(render_flags & 64), &drawn_unit);

    if ((render_flags & 0x80) != 0) {
        int16_t tail = seg000_find_unit_chain_tail_ext(unit_ref);
        int16_t prev = seg000_unit_chain_prev_ext(tail);
        has_stack_behind = (prev >= 0) ? 1 : 0;
    }

    unit_type = (int16_t)Unit[drawn_unit].type;
    if (unit_type >= 13 && unit_type <= 18) {
        if (unit_type >= 15 && unit_type <= 18) {
            render_mode = 1;
        } else {
            render_mode = 3;
        }
    } else if (unit_type == 4 || unit_type == 5 || unit_type == 7 ||
               unit_type == 8 || unit_type == 21 || unit_type == 22) {
        render_mode = 3;
    } else if (unit_type == 10 || unit_type == 11 || unit_type == 12) {
        render_mode = 2;
        if (unit_type == 11 && (Unit[drawn_unit].flags & 0x80u) != 0) {
            render_mode = 4;
        }
    }

    nation_index = (int16_t)(Unit[drawn_unit].owner & 0x0Fu);
    order_code = (nation_index < 4) ? (int16_t)Unit[drawn_unit].order : 0;
    badge_char = seg000_unit_order_badge_chars[order_code];

    if (unit_type >= 13 && unit_type <= 18 && seg000_view_nation_word != nation_index) {
        badge_char = (uint8_t)(Unit[drawn_unit].cargo_01 + '0');
        if (unit_type == 16 && seg000_unit_render_show_all == 0) {
            is_hidden_privateer = 1;
            badge_char = 'X';
        }
    }

    if (nation_index < 4 && player_array[nation_index].founded_colonies != 0 &&
        (seg000_game_options_high & 0x20u) != 0 &&
        (seg000_unit_render_display_flags & 0x08u) != 0) {
        uint8_t cargo_letter = Unit[drawn_unit].sprite;
        badge_char = (cargo_letter < 128) ? cargo_letter : (uint8_t)'E';
    }

    badge_color = seg000_nation_colors[nation_index];
    fill_color = is_hidden_privateer ? 0 : badge_color;

    if ((Unit[drawn_unit].flags & 0x80u) != 0 && unit_type != 11) {
        int16_t current_hp;
        is_damaged = 1;
        current_hp = (int16_t)seg000_unit_type_info[unit_type].max_hp -
                     (int16_t)Unit[drawn_unit].aux_16;
        if (seg000_check_bounds_2d_ext(
                (int16_t)Unit[drawn_unit].x, (int16_t)Unit[drawn_unit].y) != 0) {
            current_hp = (int16_t)((current_hp + 1) >> 1);
        }
        badge_char = (current_hp < 10) ? (uint8_t)(current_hp + '0') : (uint8_t)'+';
    }

    badge_text[0] = badge_char;
    badge_text[1] = 0;

    badge_width = (int16_t)(seg000_measure_string_width_ext(
        0, badge_text, seg000_normal_font_offset, seg000_normal_font_segment) + 3);
    badge_height = (int16_t)(seg000_normal_font_data[0] + 3);
    sprite_width = seg000_sprite_entries[sprite_entry_idx].width;

    if (scale_pct == 100) {
        total_width = (int16_t)(badge_width + sprite_width);
        sprite_height = seg000_sprite_entries[sprite_entry_idx].height;
    } else {
        struct Seg000ScaledSpriteOut scaled_out;
        scaled_out.width = 0;
        scaled_out.height = 0;
        seg000_scale_sprite_entry_ext(
            sprite_entry_idx, sprite_x, y_pos, &scaled_out, scale_pct,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
        total_width = scaled_out.width;
        sprite_height = scaled_out.height;
    }

    draw_x = sprite_x;
    if (surface_width > total_width) {
        draw_x += (int16_t)((surface_width - total_width) >> 1);
    }

    if (scale_pct != 100) {
        int16_t dot_x;
        int16_t dot_y;

        if (scale_pct == 25) {
            dot_x = (int16_t)(sprite_x + 1);
            dot_y = (int16_t)(y_pos + 1);
        } else if (scale_pct == 50) {
            dot_x = (int16_t)(sprite_x + 5);
            dot_y = (int16_t)(y_pos + 5);
            seg000_draw_sprite_scaled_ext(
                &screen_height, sprite_entry_idx,
                (int16_t)(draw_x + (total_width >> 1)), scale_pct,
                (int16_t)(y_pos + sprite_height - 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        } else {
            dot_x = sprite_x;
            dot_y = y_pos;
        }

        seg000_fill_rect_solid_ext(
            dot_x, dot_y, 2, fill_color, 2,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
        return;
    }

    /* Full scale (100%) rendering path. */
    {
        int16_t badge_x;
        int16_t badge_y;
        int16_t shadow_x;
        int16_t shadow_y;
        int16_t unit_sprite_x = draw_x;
        int16_t combined_extent;
        int16_t draw_silhouette_before;

        if ((render_flags & 0x20) != 0) {
            badge_width = 4;
            badge_height = 4;
        }

        badge_x = (int16_t)(draw_x + sprite_width);
        combined_extent = (int16_t)(badge_width + sprite_width);
        if (combined_extent > 16) {
            badge_x -= (int16_t)(combined_extent - 16);
        }

        switch (render_mode) {
            case 1:
                shadow_x = (int16_t)(badge_x - 2);
                badge_y = y_pos;
                shadow_y = (int16_t)(y_pos + 2);
                draw_silhouette_before = 0;
                break;
            case 2:
            case 4:
                badge_x = (int16_t)(draw_x - (badge_width >> 1) + 9);
                badge_y = (render_mode == 4) ? (int16_t)(y_pos + 2) : y_pos;
                shadow_x = (int16_t)(badge_x - 2);
                shadow_y = (int16_t)(badge_y + 2);
                draw_silhouette_before = 1;
                break;
            case 3:
                badge_x = draw_x;
                badge_y = y_pos;
                shadow_x = (int16_t)(draw_x + 2);
                shadow_y = (int16_t)(y_pos + 2);
                draw_silhouette_before = 1;
                unit_sprite_x = (int16_t)(draw_x + badge_width);
                if (combined_extent + 2 > 16) {
                    unit_sprite_x -= (int16_t)(combined_extent - 14);
                }
                break;
            default:
                shadow_x = (int16_t)(badge_x - 2);
                badge_y = (int16_t)(y_pos - badge_height + sprite_height);
                shadow_y = (int16_t)(badge_y - 2);
                draw_silhouette_before = 0;
                break;
        }

        if (draw_silhouette_before != 0) {
            render_unit_tile_parts(
                (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 1);
        }

        if (has_stack_behind != 0) {
            seg000_fill_rect_solid_ext(
                shadow_x, shadow_y, badge_width, 0, badge_height,
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
            seg000_fill_rect_solid_ext(
                (int16_t)(shadow_x + 1), (int16_t)(shadow_y + 1),
                (int16_t)(badge_width - 2), fill_color, (int16_t)(badge_height - 2),
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
        }

        seg000_fill_rect_solid_ext(
            badge_x, badge_y, badge_width, 0, badge_height,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
        seg000_fill_rect_solid_ext(
            (int16_t)(badge_x + 1), (int16_t)(badge_y + 1),
            (int16_t)(badge_width - 2), fill_color, (int16_t)(badge_height - 2),
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);

        if (draw_silhouette_before == 0) {
            render_unit_tile_parts(
                (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 1);
        }
        render_unit_tile_parts(
            (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 2);

        if ((render_flags & 0x20) == 0) {
            if (order_code == 1 || order_code == 6) {
                badge_color = (nation_index < 4) ? (uint8_t)(badge_color - 8) : 8;
            } else {
                badge_color = 0;
            }
            if (is_hidden_privateer != 0) {
                badge_color = 15;
            }
            if (is_damaged != 0) {
                badge_color = (nation_index == 2) ? 12 : 15;
            }

            text_color_overlay_fg_bg(
                (int16_t)badge_color, (int16_t)badge_color, -1, (int16_t)badge_color);
            seg000_render_font_string_ext(
                &screen_height, (int16_t)(badge_x + 2), (int16_t)(badge_y + 2),
                0, badge_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }

        if (is_damaged != 0 && scale_pct == 100) {
            seg000_draw_sprite_clipped_ext(
                &screen_height, 56, (int16_t)(unit_sprite_x + 4), (int16_t)(y_pos + 4),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }
    }
}

/* 0x01A40: Render an Indian village/tribe settlement with style-specific
 * color pips, capital overlay (sprite 18), threat/attitude pips, missionary
 * cross, optional debug attitude value, and zoomed-out swatch. */
void render_tribe_tile(
    int16_t tile_y, int16_t tile_x, int16_t tribe_index, int16_t scale_pct,
    int16_t surface_height, int16_t surface_stride,
    int16_t surface_offset, int16_t surface_segment
) {
    struct Seg000SurfaceDesc surf;
    struct Seg000TribeRecord *tribe = &seg000_tribes[tribe_index];
    int16_t tribe_nation = (int16_t)tribe->nation - 4;
    int16_t style = (int16_t)seg000_tribe_nations[tribe_nation].settlement_style;
    int16_t tile_extent;
    int16_t base_sprite;
    int16_t center_x;
    int16_t bottom_y;
    uint8_t tribe_color;

    surf.height = (uint16_t)surface_height;
    surf.stride = (uint16_t)surface_stride;
    surf.offset = (uint16_t)surface_offset;
    surf.segment = (uint16_t)surface_segment;

    if (scale_pct < 100) {
        tile_x -= (int16_t)(2 >> seg000_zoom_shift);
        tile_extent = seg000_tile_width;
    } else {
        tile_extent = 16;
    }

    bottom_y = (int16_t)(tile_y + tile_extent - 1);
    center_x = (int16_t)(tile_x + (tile_extent >> 1));
    base_sprite = (int16_t)((style > 3 ? 3 : style) + 11);

    seg000_draw_sprite_scaled_ext(
        &surf.height, base_sprite, center_x, scale_pct, bottom_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    tribe_color = seg000_tribe_colors[tribe_nation];

    if (scale_pct == 100) {
        if (style == 0) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 3), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 12), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 9), (int16_t)(tile_y + 6), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        } else if (style == 1) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 4), (int16_t)(tile_y + 9), 2, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 9), (int16_t)(tile_y + 11), 3, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }
    } else if (scale_pct == 50) {
        if (style == 0) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 2), (int16_t)(tile_y + 2), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 6), (int16_t)(tile_y + 2), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 5), (int16_t)(tile_y + 3), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        } else if (style == 1) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 2), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 5), (int16_t)(tile_y + 5), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }
    }

    if ((tribe->state & 4u) != 0) {
        seg000_draw_sprite_scaled_ext(
            &surf.height, 18, center_x, scale_pct, bottom_y,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }

    if (scale_pct == 100) {
        int16_t pip_x = (int16_t)(tile_x + 6);
        int16_t score_out = 0;
        int16_t relation_nation = ovl_11_thunk_0316(tribe_index, &score_out);

        if (relation_nation >= 0) {
            int16_t remaining = score_out;
            uint8_t pip_color;
            uint8_t border_color;

            if (seg000_view_nation_word == relation_nation) {
                int16_t att = tribe->attitude[relation_nation];
                int16_t tier;
                if (att < 0) {
                    att = 0;
                }
                tribe->attitude[relation_nation] = att;
                tier = (int16_t)(att >> 5);
                if (tier > 3) {
                    tier = 3;
                }
                if (seg000_get_2d_table_word_ext(tribe_nation, relation_nation) >= 75) {
                    tier = 3;
                }
                switch (tier) {
                    case 0: pip_color = 10; break;
                    case 1: pip_color = 11; break;
                    case 2: pip_color = 14; break;
                    default: pip_color = 12; break;
                }
                border_color = 0;
            } else {
                remaining = 1;
                pip_color = seg000_nation_colors[relation_nation];
                border_color = pip_color;
            }

            if (remaining >= 0) {
                int16_t pip_y = (int16_t)(tile_y + 4);
                do {
                    if (remaining <= 2) {
                        pip_color = (uint8_t)(pip_color - 8);
                    }
                    seg000_fill_rect_solid_ext(pip_x, pip_y, 3, border_color, 7,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    seg000_fill_rect_solid_ext((int16_t)(pip_x + 1), (int16_t)(pip_y + 1),
                        1, pip_color, 5,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    seg000_fill_rect_solid_ext((int16_t)(pip_x + 1), (int16_t)(pip_y + 4),
                        1, border_color, 1,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    pip_x += 2;
                    remaining -= 4;
                } while (remaining >= 0);
            }
            pip_x += 2;
        }

        if (tribe->mission >= 0) {
            int16_t mission_raw = (int16_t)tribe->mission;
            uint8_t cross_color = seg000_nation_colors[mission_raw & 0x0F];
            int16_t cross_x = (int16_t)(pip_x + 1);
            int16_t cross_y = (int16_t)(tile_y + 6);

            if ((mission_raw & 0x10) == 0) {
                cross_color = (uint8_t)(cross_color - 8);
            }

            seg000_fill_rect_solid_ext(pip_x, (int16_t)(cross_y - 1), 5, 0, 6,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(cross_x + 1), cross_y, 1, cross_color, 4,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext(cross_x, (int16_t)(cross_y + 1), 3, cross_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }

        if ((seg000_unit_render_display_flags & 1u) != 0) {
            uint8_t debug_text[80];
            int16_t text_w;
            int16_t box_x = (int16_t)(tile_x + 2);
            int16_t box_y = (int16_t)(tile_y + 9);

            crt_format_word_into_buffer(
                tribe->attitude[seg000_view_nation_word], debug_text, 10);
            text_w = (int16_t)(seg000_measure_string_width_ext(
                0, debug_text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);

            seg000_fill_rect_solid_ext(
                box_x, box_y, (int16_t)(text_w + 2), 0,
                (int16_t)(seg000_normal_font_data[0] + 1),
                surf.height, surf.stride, surf.offset, surf.segment);
            text_color_overlay_fg_bg(15, 15, -1, 15);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(box_x + 1), (int16_t)(box_y + 1), 0, debug_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }
    }

    if (scale_pct <= 25) {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, tile_extent, seg000_tribe_colors[tribe_nation], tile_extent,
            surf.height, surf.stride, surf.offset, surf.segment);
    }
}

/* 0x01F14: Render a European colony tile with fortification sprite, national
 * flag, population count, colony name label, and zoomed-out swatch. */
void render_colony_tile(
    int16_t tile_y, int16_t tile_x, int16_t colony_index,
    int16_t name_flag, int16_t population_flag, int16_t scale_pct,
    uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment
) {
    struct Seg000SurfaceDesc surf;
    struct Seg000ColonyRecord *col = &seg000_colonies[colony_index];
    int16_t owner_nation = (int16_t)col->nation;
    int16_t displayed_pop = (int16_t)col->population;
    int16_t fort_level = 0;
    int16_t visible_fort;
    int16_t layout_width;
    int16_t center_x;
    int16_t bottom_y;
    int16_t flag_x;
    int16_t flag_y;
    int16_t flag_nation;
    int16_t flag_sprite;

    surf.height = surface_height;
    surf.stride = surface_stride;
    surf.offset = surface_offset;
    surf.segment = surface_segment;

    if (seg000_get_colony_flag_bit_ext(colony_index, 0) != 0) {
        fort_level = 1;
    }
    if (seg000_get_colony_flag_bit_ext(colony_index, 1) != 0) {
        ++fort_level;
    }
    if (seg000_get_colony_flag_bit_ext(colony_index, 2) != 0) {
        ++fort_level;
    }

    if (owner_nation == seg000_view_nation_word || seg000_unit_render_show_all != 0) {
        visible_fort = fort_level;
    } else {
        visible_fort = (int16_t)col->known_fortification[seg000_view_nation_word];
        displayed_pop = (int16_t)col->known_population[seg000_view_nation_word];
        if (displayed_pop == 0) {
            displayed_pop = 1;
            col->known_population[seg000_view_nation_word] = 1;
        }
    }

    visible_fort = (int16_t)((visible_fort - 1) & 3);

    if (scale_pct < 100) {
        tile_x -= (int16_t)(2 >> seg000_zoom_shift);
        layout_width = seg000_tile_width;
    } else {
        layout_width = 16;
    }

    center_x = (int16_t)(tile_x + (layout_width >> 1));
    bottom_y = (int16_t)(tile_y + layout_width - 1);

    if (scale_pct == 100) {
        flag_x = (int16_t)(tile_x + 6);
        flag_y = (int16_t)(tile_y + 4);
    } else {
        flag_x = (int16_t)(tile_x + 3);
        flag_y = (int16_t)(tile_y + 2);
    }

    seg000_draw_sprite_scaled_ext(
        &surf.height, (int16_t)(visible_fort + 1), center_x, scale_pct, bottom_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    flag_nation = owner_nation;
    if ((seg000_game_options_low & 1u) != 0 && owner_nation == display_lookup_secondary_index) {
        flag_nation = display_lookup_primary_index;
    }
    flag_sprite = (int16_t)(flag_nation + 119);
    if ((seg000_game_options_low & 1u) != 0 && owner_nation == display_lookup_primary_index) {
        flag_sprite = 131;
    }

    seg000_draw_sprite_scaled_ext(
        &surf.height, flag_sprite, flag_x, scale_pct, flag_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    if (scale_pct == 100) {
        uint8_t pop_color = 15;
        if ((col->status_flags & 4u) != 0) {
            pop_color = ((col->status_flags & 2u) != 0) ? 11 : 10;
        }
        text_color_overlay_fg_bg((int16_t)pop_color, (int16_t)pop_color, -1, (int16_t)pop_color);

        if (population_flag != 0) {
            uint8_t pop_text[20];
            crt_format_word_into_buffer(displayed_pop, pop_text, 10);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(tile_x + 7), (int16_t)(tile_y + 7), 0, pop_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }

        if (name_flag != 0) {
            text_color_overlay(-1, 15, 0, 0);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(tile_x + 2), (int16_t)(tile_y + 16), 0, col->name,
                seg000_dialog_font_offset, seg000_dialog_font_segment);
        }
    }

    if (scale_pct <= 25) {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, seg000_tile_width,
            seg000_nation_colors[col->nation], seg000_tile_height,
            surf.height, surf.stride, surf.offset, surf.segment);
    }
}

/* 0x02166: Smoothly animate a unit moving from (from_x, from_y) to (to_x, to_y)
 * with background save/restore, optional other_unit redraw, and vsync pacing. */
void animate_unit_movement(
    int16_t moving_unit, int16_t render_flags, int16_t other_unit,
    int16_t from_x, int16_t from_y, int16_t to_x, int16_t to_y
) {
    int16_t other_x = 0;
    int16_t other_y = 0;
    int16_t min_x = (to_x < from_x) ? to_x : from_x;
    int16_t min_y = (to_y < from_y) ? to_y : from_y;
    int16_t region_w = seg000_tile_width;
    int16_t region_h = seg000_tile_height;
    int16_t tiles_w = 1;
    int16_t tiles_h = 1;
    int16_t steps = (int16_t)(16 >> seg000_zoom_shift);
    int16_t region_px_x;
    int16_t region_px_y;
    int16_t step_dx;
    int16_t step_dy;
    int16_t cur_x;
    int16_t cur_y;
    int32_t frame_delay;
    int32_t last_tick;
    int16_t frame;

    seg000_check_viewport_scroll_ext(from_x, from_y, from_x, from_y, 1);

    if (to_x != from_x) {
        region_w <<= 1;
        tiles_w = 2;
    }
    if (to_y != from_y) {
        region_h <<= 1;
        tiles_h = 2;
    }

    animation_prepare_tiles(min_x, min_y, tiles_w, tiles_h);
    animation_refresh_tiles(min_x, min_y, tiles_w, tiles_h);

    if (other_unit >= 0) {
        other_x = (int16_t)Unit[other_unit].x;
        other_y = (int16_t)Unit[other_unit].y;
        animation_prepare_tiles(other_x, other_y, 1, 1);
        render_unit_tile(
            (int16_t)((other_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
            0, other_unit, seg000_animation_render_scale, seg000_tile_width,
            (int16_t)((other_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));
    }

    region_px_x = (int16_t)((min_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width);
    region_px_y = (int16_t)((min_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8);

    copy_huge_memory_block(
        0, (uint16_t)region_px_y, (uint16_t)region_px_x,
        (uint16_t)region_h, (uint16_t)region_w, 0,
        (uint8_t)seg000_anim_save_surface.height, seg000_anim_save_surface.stride,
        seg000_anim_save_surface.offset, seg000_anim_save_surface.segment,
        (uint8_t)screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);

    step_dx = (to_x > from_x) ? 1 : ((to_x < from_x) ? -1 : 0);
    step_dy = (to_y > from_y) ? 1 : ((to_y < from_y) ? -1 : 0);

    cur_x = (int16_t)(region_px_x + (step_dx < 0 ? seg000_tile_width : 0));
    cur_y = (int16_t)(region_px_y + (step_dy < 0 ? seg000_tile_height : 0));

    raw_timer_tick_hi = 0;
    raw_timer_tick_lo = 0;
    last_tick = (int32_t)get_vsync_timer_count();
    frame_delay = (int32_t)(((seg000_game_options_high & 0x10u) ? 8 : 10) << seg000_zoom_shift);

    for (frame = 0; frame < steps; ++frame) {
        int32_t now_tick;

        copy_huge_memory_block(
            (uint16_t)region_px_x, 0, 0,
            (uint16_t)region_h, (uint16_t)region_w, (uint16_t)region_px_y,
            (uint8_t)screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            (uint8_t)seg000_anim_save_surface.height, seg000_anim_save_surface.stride,
            seg000_anim_save_surface.offset, seg000_anim_save_surface.segment);

        render_unit_tile(
            cur_x, render_flags, moving_unit,
            seg000_animation_render_scale, seg000_tile_width, cur_y);

        restore_draw_clip(
            region_px_x, region_px_y, region_px_x,
            region_h, region_w, region_px_y);

        cur_x += step_dx;
        cur_y += step_dy;

        if (frame < steps - 1) {
            do {
                now_tick = (int32_t)get_vsync_timer_count();
            } while ((now_tick - last_tick) < frame_delay);
            last_tick = now_tick;
        }
    }

    if (other_unit >= 0) {
        animation_prepare_tiles(other_x, other_y, 1, 1);
        if ((render_flags & 16) != 0) {
            render_unit_tile(
                (int16_t)((other_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
                0, other_unit, seg000_animation_render_scale, seg000_tile_width,
                (int16_t)((other_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));
        }

        animation_prepare_tiles(from_x, from_y, 1, 1);
        render_unit_tile(
            (int16_t)((from_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
            render_flags, moving_unit, seg000_animation_render_scale, seg000_tile_width,
            (int16_t)((from_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));

        restore_draw_clip(
            region_px_x, region_px_y, region_px_x,
            region_h, region_w, region_px_y);
    }
}

/* ============================================================================
 * Section 5: Math, Distance, Input Queue & Geometry Utilities
 *            (0x024CC..0x02771)
 * ============================================================================ */

/* 0x024CC: Clamp `value` to the inclusive range [minimum, maximum]. */
static int16_t seg000_clamp_value_impl(int16_t minimum, int16_t value, int16_t maximum) {
    if (value < minimum) {
        value = minimum;
    }
    if (value > maximum) {
        value = maximum;
    }
    return value;
}

int16_t clamp_value(int16_t minimum, int16_t value, int16_t maximum) {
    return seg000_clamp_value_impl(minimum, value, maximum);
}

/* 0x024EA: Swap two 16-bit signed integers through their pointers. */

/* 0x02500: Octagonal weighted distance max(|dx|, |dy|) + min(|dx|, |dy|) / 2. */
static int16_t seg000_weighted_distance_components_impl(int16_t dx_value, int16_t dy_value) {
    int16_t horizontal = (dx_value <= 0) ? (int16_t)(-dx_value) : dx_value;
    int16_t vertical = (dy_value <= 0) ? (int16_t)(-dy_value) : dy_value;

    if (vertical < horizontal) {
        return (int16_t)((vertical >> 1) + horizontal);
    }
    return (int16_t)((horizontal >> 1) + vertical);
}

int16_t weighted_distance_components(int16_t dx_value, int16_t dy_value) {
    return seg000_weighted_distance_components_impl(
        (int16_t)(int8_t)dx_value, (int16_t)(int8_t)dy_value);
}

/* 0x0253C: Weighted octagonal distance between (x1, y1) and (x2, y2). */
static int16_t seg000_calc_weighted_distance_a_impl(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    int16_t dx = (int16_t)(x1 - x2);
    int16_t dy = (int16_t)(y1 - y2);
    int16_t abs_x = (dx <= 0) ? (int16_t)(-dx) : dx;
    int16_t abs_y = (dy <= 0) ? (int16_t)(-dy) : dy;
    return seg000_weighted_distance_components_impl(abs_x, abs_y);
}

int16_t calc_weighted_distance_a(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    return seg000_calc_weighted_distance_a_impl(
        (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2);
}

/* 0x02584: Chebyshev distance max(|dx|, |dy|). */
static int16_t seg000_maximum_absolute_component_impl(int16_t dx_value, int16_t dy_value) {
    int16_t horizontal = (dx_value <= 0) ? (int16_t)(-dx_value) : dx_value;
    int16_t vertical = (dy_value <= 0) ? (int16_t)(-dy_value) : dy_value;
    return (vertical < horizontal) ? horizontal : vertical;
}

int16_t maximum_absolute_component(int16_t dx_value, int16_t dy_value) {
    return seg000_maximum_absolute_component_impl(
        (int16_t)(int8_t)dx_value, (int16_t)(int8_t)dy_value);
}

/* 0x025B4: Chebyshev distance between (x1, y1) and (x2, y2). */
static int16_t seg000_calc_weighted_distance_b_impl(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    int16_t dx = (int16_t)(x1 - x2);
    int16_t dy = (int16_t)(y1 - y2);
    int16_t abs_x = (dx <= 0) ? (int16_t)(-dx) : dx;
    int16_t abs_y = (dy <= 0) ? (int16_t)(-dy) : dy;
    return seg000_maximum_absolute_component_impl(abs_x, abs_y);
}

int16_t calc_weighted_distance_b(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    return seg000_calc_weighted_distance_b_impl(
        (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2);
}

/* 0x025FC: Return 1 if 8-way directions `dir_a` and `dir_b` differ by +-1 mod 8. */
int16_t check_directions_adjacent(uint16_t dir_a, uint16_t dir_b) {
    if ((((uint8_t)(dir_b + 1u)) & 7u) == dir_a) {
        return 1;
    }
    if ((((uint8_t)(dir_b - 1u)) & 7u) == dir_a) {
        return 1;
    }
    return 0;
}

/* 0x02622: Read BIOS keyboard shift state (BDA 0040:0017) low 2 bits. */
int16_t read_keyboard_shift_state(void) {
    return (int16_t)(seg000_bios_keyboard_shift_flags & 0x03u);
}

/* 0x02632: Clear back buffer to black and flush full 320x200 viewport. */
int16_t clear_screen_and_set_viewport(void) {
    seg000_clear_surface_ext(
        0, screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);
    restore_draw_clip(0, 0, 0, 200, 320, 0);
    return 0;
}

/* 0x0265C: Pump music state and block until a nonzero key event is read. */
int16_t poll_and_get_event(void) {
    int16_t event = 0;
    while (event == 0) {
        select_music_for_state();
        if (keyboard_queue_ready() != 0) {
            event = read_key();
        }
    }
    return event;
}

/* 0x02680: Wait for keyboard event, mouse click, or optional 120-tick timeout
 * when `turn_attack_pending` (DS:0x0826) is set. Returns key code or 0. */
int16_t wait_for_input_event(void) {
    int16_t continuing = 1;
    int16_t event_code = 0;
    int32_t start_tick = (int32_t)get_timer_count_indirect();

    seg000_cursor_timer_setup_ext();

    while (continuing != 0) {
        select_music_for_state();
        seg000_cursor_timer_update_ext(0);

        if (keyboard_queue_ready() != 0) {
            event_code = read_key();
            continuing = 0;
        }
        if (mouse_click_event != 0) {
            continuing = 0;
        }

        seg000_cursor_timer_tick_ext(0, continuing);

        if (seg000_turn_attack_pending != 0) {
            int32_t now_tick = (int32_t)get_timer_count_indirect();
            if (now_tick >= start_tick + 120) {
                continuing = 0;
            }
        }
    }

    return event_code;
}

/* 0x026FA: Drain all pending key events from the 0x0AE7 input queue. */

/* 0x02716: Return 1 if current mouse coordinates (mouse_x, mouse_y) lie inside
 * [x, x + w - 1] x [y, y + h - 1], else 0. */
static int16_t seg000_check_rect_contains_07E8_impl(int16_t x, int16_t y, int16_t w, int16_t h) {
    if (x <= mouse_x && mouse_x <= (int16_t)(x + w - 1) &&
        y <= mouse_y && mouse_y <= (int16_t)(y + h - 1)) {
        return 1;
    }
    return 0;
}

int16_t check_rect_contains_07E8(int16_t x, int16_t y, int16_t w, int16_t h) {
    return seg000_check_rect_contains_07E8_impl(x, y, w, h);
}

/* 0x02748: Wrap `value` into [0, limit - 1] (negative -> limit - 1, >= limit -> 0). */
static int16_t seg000_validate_range_impl(int16_t value, int16_t limit) {
    if (value < 0) {
        value = (int16_t)(limit - 1);
    }
    if (value >= limit) {
        value = 0;
    }
    return value;
}

int16_t validate_range(int16_t value, int16_t limit) {
    return seg000_validate_range_impl((int16_t)(int8_t)value, (int16_t)limit);
}

/* 0x02762 (inline data): Register overlay callback 0x0A0A:0x007A via 0x0A29:0x021B. */
void far_call_overlay_stub(void) {
    seg000_set_mouse_callback_far(0x007A, 0x0A0A);
}

/* ============================================================================
 * Section 6: Intro Screens, Music State Machine, VGA Blit & Audio Flags
 *            (0x02772..0x02DD1)
 * ============================================================================ */

/* 0x02772: Load and render intro/endgame slide `screen_number` with dynamic
 * caption substitutions, palette upload (on slide 1), and VGA presentation. */
void display_intro_screen(int16_t screen_number) {
    uint8_t filename[80];
    uint8_t palette[768];
    int16_t saved_x;
    int16_t saved_y;

    crt_strcpy(filename, seg000_intro_filename_prefix);
    if (screen_number < 10) {
        crt_strcat(filename, seg000_intro_zero_digit);
    }
    append_int_to_buf(filename, screen_number);

    if (screen_number == 1) {
        clear_screen_and_set_viewport();
    }

    if (seg000_load_intro_image_ext(
            filename, screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            0, palette) == 0) {
        blit_rect_between_buffers(
            320, 0, 0, 200,
            (uint8_t)seg000_intro_surface.height, seg000_intro_surface.stride,
            seg000_intro_surface.offset, seg000_intro_surface.segment,
            (uint8_t)screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);

        switch (screen_number) {
            case 2:
                ovl_23_thunk_0438(0, seg000_intro_difficulty_resources[difficulty]);
                ovl_23_thunk_0416(1, player_array[display_lookup_primary_index].name);
                break;
            case 3:
                ovl_23_thunk_0438(0, seg000_intro_nation_resources[display_lookup_primary_index]);
                break;
            case 4:
                filename[0] = 0;
                seg000_format_nation_name_ext(display_lookup_primary_index, 0, filename);
                ovl_23_thunk_0416(0, filename);
                ovl_24_thunk_0422(
                    seg000_intro_text_filename, seg000_intro_record_name,
                    display_lookup_primary_index);
                ovl_23_thunk_0416(1, seg000_intro_caption_buffer);
                break;
            default:
                break;
        }

        ovl_23_thunk_040A();
        seg000_intro_style_flags |= 32u;
        seg000_intro_display_enabled = 1;
        seg000_intro_display_restore = 0;

        crt_strcpy(filename, seg000_intro_dialog_prefix);
        append_int_to_buf(filename, screen_number);

        saved_x = seg000_intro_text_x;
        saved_y = seg000_intro_text_y;
        seg000_intro_text_x = 14;
        seg000_intro_text_y = 54;
        ovl_23_thunk_03FE(filename);
        seg000_intro_text_x = saved_x;
        seg000_intro_text_y = saved_y;

        if (screen_number == 1) {
            seg000_set_palette_ext(palette);
        }
        copy_screen_to_vga(8);
    }

    seg000_intro_display_enabled = 0;
    seg000_intro_display_restore = 1;
}

/* 0x0291E: Drive the intro slideshow timing (570 ticks per slide, 10 slides)
 * and abort/exit on keyboard or mouse activity. Returns `seg000_intro_done`. */
int16_t process_intro_screen_events(void) {
    int32_t now_tick = (int32_t)get_timer_count_indirect();
    int32_t last_tick = (int32_t)casm_make32(
        (uint16_t)seg000_intro_last_tick_high, seg000_intro_last_tick_low);
    int16_t mouse_pos_x = 0;
    int16_t mouse_pos_y = 0;

    if (seg000_intro_last_tick_high < 0 || (now_tick - last_tick) >= 570) {
        seg000_intro_last_tick_low = (uint16_t)now_tick;
        seg000_intro_last_tick_high = (int16_t)((uint32_t)now_tick >> 16);
        if (seg000_intro_slide_count >= 10) {
            seg000_intro_done = 1;
        } else {
            ++seg000_intro_slide_count;
            display_intro_screen(seg000_intro_slide_count);
        }
    }

    if (keyboard_queue_ready() != 0) {
        int16_t key = read_key();
        drain_AE7_queue();
        seg000_intro_done = 1;
        if (key == 0x12D || key == 0x110) {
            seg000_turn_exit_flag = 1;
        }
        if (seg000_turn_exit_flag != 0) {
            ovl_29_thunk_03D4();
            crt_exit_normal(3);
        }
    }

    if (get_cursor_position(&mouse_pos_x, &mouse_pos_y) != 0) {
        seg000_intro_done = 1;
        if (seg000_turn_exit_flag != 0) {
            ovl_29_thunk_03D4();
            crt_exit_normal(3);
        }
    }

    return seg000_intro_done;
}

/* 0x029F8: Translate 1-based music pool key (1..26) to internal track ID. */
static int16_t seg000_translate_key_code_impl(int16_t key) {
    switch (key) {
        case 1:  return 32;
        case 2:  return 33;
        case 3:  return 34;
        case 4:  return 35;
        case 5:  return 58;
        case 6:  return 59;
        case 7:  return 56;
        case 8:  return 36;
        case 9:  return 37;
        case 10: return 38;
        case 11: return 39;
        case 12: return 57;
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            return (int16_t)(key + 27);
        case 23: return 51;
        case 24: return 50;
        case 25: return 53;
        case 26: return 54;
        default: return 37;
    }
}

int16_t translate_key_code(int16_t key) {
    return seg000_translate_key_code_impl((int16_t)key);
}

/* 0x02AE6: Music selection state machine: picks the next background track from
 * pending requests or era-based pools without repeating the current track. */
int16_t select_music_for_state(void) {
    int16_t pool_first;
    int16_t pool_count;
    int16_t selected_key = 0;
    int16_t selected_track;

    if (audio_paused == 0 && music_change_pending == 0) {
        return 0;
    }
    if (seg000_music_acquire_lock_ext(8) != 0) {
        return 0;
    }

    music_change_pending = 0;

    if (seg000_music_requested_track >= 0) {
        selected_track = seg000_music_requested_track;
        seg000_music_requested_track = -1;
    } else {
        seg000_music_seed_ext(seg000_music_phase_seed);

        if ((seg000_game_options_low & 0x01u) == 0) {
            pool_first = 1;
            pool_count = 12;
            if (seg000_music_random_in_range_ext(0, 8) == 0) {
                pool_first = 13;
                pool_count = 11;
            }
        } else {
            pool_first = 13;
            pool_count = 6;
            if (seg000_music_random_in_range_ext(0, 4) == 0) {
                pool_first = 1;
                pool_count = 12;
            }
        }

        if (seg000_turn_exit_flag != 0) {
            pool_first = 1;
            pool_count = 24;
        }

        switch ((int16_t)music_tempo) {
            case 1:
                pool_first = 1;
                pool_count = 7;
                break;
            case 2:
                pool_first = 8;
                pool_count = 5;
                break;
            case 3:
                pool_first = 13;
                pool_count = 6;
                break;
            case 4:
                pool_first = 19;
                pool_count = 4;
                break;
            case 5:
                if (music_track != 51) {
                    pool_first = 23;
                    pool_count = 1;
                }
                break;
            case 6:
                if (music_track != 53) {
                    pool_first = 25;
                    pool_count = 1;
                }
                break;
            case 7:
                if (music_track != 54) {
                    pool_first = 26;
                    pool_count = 1;
                }
                break;
            default:
                break;
        }

        do {
            selected_key = (int16_t)(seg000_music_random_in_range_ext(0, (int16_t)(pool_count - 1)) + pool_first);
            selected_track = seg000_translate_key_code_impl(selected_key);
        } while (music_track == (uint16_t)selected_track);

        seg000_music_seed_ext(seg000_music_tempo_seed);
        if (music_tempo == 0) {
            if (selected_key <= 6) {
                music_tempo = 1;
            } else if (selected_key <= 12) {
                music_tempo = 2;
            } else if (selected_key <= 18) {
                music_tempo = 3;
            } else if (selected_key <= 22) {
                music_tempo = 4;
            } else if (selected_key <= 24) {
                music_tempo = 5;
            } else if (selected_key <= 25) {
                music_tempo = 6;
            } else {
                music_tempo = 7;
            }
        }

        seg000_music_saved_era = music_tempo;
        music_tempo = music_next_era;
        music_next_era = 0;
    }

    music_track = (uint16_t)selected_track;
    decode_sound_flags((uint16_t)selected_track);
    return selected_track;
}

/* 0x02CBC: Request an explicit music track and notify the audio driver. */

/* 0x02CF0: Set active music era (DS:0x009A). */
static void seg000_set_word_009A_impl(uint16_t value) {
    music_tempo = value;
}

int16_t set_word_009A(int16_t value) {
    seg000_set_word_009A_impl((uint16_t)value);
    return 0;
}

/* 0x02CFC: Set queued next music era (DS:0x0098). */
static void seg000_set_word_0098_impl(uint16_t value) {
    music_next_era = value;
}

int16_t set_word_0098(int16_t value) {
    seg000_set_word_0098_impl((uint16_t)value);
    return 0;
}

/* 0x02D08: Update the music era and notify the sound driver if it changed. */
static void seg000_set_music_track_with_notify_impl(uint16_t track_id) {
    seg000_set_word_009A_impl(track_id);
    if (seg000_music_saved_era == track_id) {
        return;
    }
    if (audio_enabled != 0 && audio_paused == 0) {
        music_change_pending = 1;
    }
    decode_sound_flags(1);
}

int16_t set_music_track_with_notify(int16_t track_id) {
    seg000_set_music_track_with_notify_impl((uint16_t)track_id);
    return 0;
}

/* 0x02D3C: Dispatch a music era update with driver notification when active. */
static void seg000_dispatch_music_track_impl(uint16_t track_id) {
    if (audio_enabled != 0 && audio_paused == 0) {
        seg000_set_music_track_with_notify_impl(track_id);
        return;
    }
    seg000_set_word_009A_impl(track_id);
}

int16_t dispatch_music_track(int16_t track_id) {
    seg000_dispatch_music_track_impl((uint16_t)track_id);
    return 0;
}

/* 0x02D60: Copy back buffer to VGA framebuffer (0xA000:0000), bracketed by
 * mouse cursor hide/show. */
void copy_screen_to_vga(int16_t mode) {
    hide_mouse_cursor();
    seg000_copy_vga_blit_ext(
        seg000_back_buffer_offset, seg000_back_buffer_segment,
        0, 0xA000, (uint16_t)mode);
    if (seg000_mouse_present_display != 0) {
        show_mouse_cursor();
    }
}

/* 0x02D8E: Decode audio command/capability flags and forward to sound driver
 * (0x1059:0x000A) if the corresponding audio channel is enabled. */
int16_t decode_sound_flags(uint16_t probe_flags) {
    int16_t basic_audio = ((int16_t)probe_flags < 16) ? 1 : 0;
    int16_t midi_support = ((probe_flags & 0x40u) != 0) ? 1 : 0;
    int16_t digital_audio = ((probe_flags & 0x20u) != 0) ? 1 : 0;

    if (basic_audio != 0 ||
        (digital_audio != 0 && audio_enabled != 0) ||
        (midi_support != 0 && seg000_midi_enabled != 0)) {
        return seg000_music_acquire_lock_ext((int16_t)probe_flags);
    }
    return 0;
}

/* ============================================================================
 * Section 7: Tile Overlays, Tone-Adjusted Copy, Event Flags & Turn Banner
 *            (0x02DD2..0x0326B)
 * ============================================================================ */

/* Shared helper for blit_tile_with_overlay_a (0x02DD2) and _b (0x02E34). */
static void seg000_blit_tile_with_overlay_impl(
    const uint16_t *overlay,
    uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment,
    int16_t tile_x, int16_t tile_y, int16_t tile_width,
    int16_t tile_height, uint8_t fill_color
) {
    if (overlay != NULL) {
        seg000_blit_tiled_region_ext(
            surface_height, surface_stride, surface_offset, surface_segment,
            overlay[0], overlay[1], overlay[2], overlay[3],
            tile_x, tile_y, tile_width, tile_height, 0, 0);
    } else {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, tile_width, fill_color, tile_height,
            surface_height, surface_stride, surface_offset, surface_segment);
    }
}

/* 0x02DD2: Blit tile using overlay A (DS:0x082E) if set, else solid fill. */
int16_t blit_tile_with_overlay_a(
    int16_t surface_height, int16_t surface_stride, int16_t surface_offset,
    int16_t surface_segment, int16_t tile_x, int16_t tile_y,
    int16_t tile_width, int16_t tile_height, int16_t fill_color
) {
    seg000_blit_tile_with_overlay_impl(
        seg000_tile_overlay_a,
        (uint16_t)surface_height, (uint16_t)surface_stride,
        (uint16_t)surface_offset, (uint16_t)surface_segment,
        (int16_t)tile_x, (int16_t)tile_y, (int16_t)tile_width,
        (int16_t)tile_height, fill_color);
    return 0;
}

/* 0x02E34: Blit tile using overlay B (DS:0x082C) if set, else solid fill. */
int16_t blit_tile_with_overlay_b(
    int16_t surface_height, int16_t surface_stride, int16_t surface_offset,
    int16_t surface_segment, int16_t tile_x, int16_t tile_y,
    int16_t tile_width, int16_t tile_height, int16_t fill_color
) {
    seg000_blit_tile_with_overlay_impl(
        seg000_tile_overlay_b,
        (uint16_t)surface_height, (uint16_t)surface_stride,
        (uint16_t)surface_offset, (uint16_t)surface_segment,
        (int16_t)tile_x, (int16_t)tile_y, (int16_t)tile_width,
        (int16_t)tile_height, fill_color);
    return 0;
}

/* 0x02E96: Dither/adjust a palette tone index (0x10..0x87) based on 4x4
 * spatial hash (row_pos, col_pos) and phase `base`, clamped within its ramp. */
static uint8_t seg000_adjust_tone_impl(
    uint8_t tone, uint8_t base, uint16_t row_pos, uint16_t col_pos
) {
    uint8_t shift_count = 2;
    uint8_t range_mask = 0x07u;
    uint8_t hash = (uint8_t)((row_pos & 3u) + ((col_pos & 3u) << 2));
    uint8_t phase;
    int8_t delta;
    uint8_t ramp_pos;

    if (tone < 0x10u || tone >= 0x88u) {
        return tone;
    }
    if (tone <= 0x30u) {
        shift_count = 0;
        range_mask = 0x1Fu;
    } else if (tone <= 0x40u) {
        shift_count = 2;
        range_mask = 0x0Fu;
    }

    phase = (uint8_t)((base + hash) & 0x0Fu);
    if (phase == 0 || phase == 8) {
        return tone;
    }

    if (phase < 8) {
        delta = (int8_t)(-((int8_t)((uint8_t)(phase + 1u) >> shift_count)));
    } else {
        delta = (int8_t)((uint8_t)(phase - 7u) >> shift_count);
    }

    ramp_pos = (uint8_t)((uint8_t)(tone - 0x10u) & range_mask);
    if ((uint8_t)(ramp_pos + (uint8_t)delta) >= (uint8_t)(range_mask + 1u)) {
        delta = (int8_t)(-delta);
    }
    return (uint8_t)(tone + (uint8_t)delta);
}

int16_t adjust_tone_value(void) {
    return (int16_t)seg000_adjust_tone_impl(0, 0, 0, 0);
}

/* 0x02F1C: Copy rectangular pixel buffer with 1.5x interlaced stretch and
 * per-pixel dithered tone adjustment via seg000_adjust_tone_impl. */
static void seg000_copy_buffer_with_tone_adjust_impl(
    uint16_t source_width, uint16_t source_stride,
    uint16_t source_base_offset, uint16_t source_base_segment,
    uint16_t dest_width, uint16_t dest_stride,
    uint16_t dest_base_offset, uint16_t dest_base_segment,
    int16_t source_x, int16_t source_y, int16_t dest_x, int16_t dest_y,
    uint16_t samples_per_row, uint16_t rows_remaining
) {
    struct Seg000SurfaceDesc src_surf;
    struct Seg000SurfaceDesc dst_surf;
    uint8_t *src_ptr;
    uint8_t *dst_ptr;
    uint16_t dst_off;
    uint8_t write_twice = 0;
    uint8_t repeat_toggle = 0;
    uint8_t pass_toggle = 0;
    uint16_t double_write_bias = 0;

    src_surf.height = source_width;
    src_surf.stride = source_stride;
    src_surf.offset = source_base_offset;
    src_surf.segment = source_base_segment;
    dst_surf.height = dest_width;
    dst_surf.stride = dest_stride;
    dst_surf.offset = dest_base_offset;
    dst_surf.segment = dest_base_segment;

    src_ptr = seg000_surface_pixel_ptr_ext(&src_surf, source_x, source_y);
    dst_ptr = seg000_surface_pixel_ptr_ext(&dst_surf, dest_x, dest_y);
    dst_off = (uint16_t)(dest_base_offset + (uint16_t)(dest_y * (int16_t)dest_stride + dest_x));

    while (rows_remaining != 0) {
        uint16_t alignment = 0;
        for (;;) {
            uint16_t written_samples = 0;
            uint16_t col;

            if ((rows_remaining & 3u) == 0) {
                alignment = (uint16_t)(alignment + 13u);
                double_write_bias = 0;
            }

            for (col = 0; col < samples_per_row; ++col) {
                uint8_t sample = *src_ptr++;

                if ((dst_off & 3u) == 0) {
                    alignment = (uint16_t)(alignment + 17u);
                }
                *dst_ptr++ = seg000_adjust_tone_impl(
                    sample, (uint8_t)alignment, rows_remaining, dst_off);
                ++dst_off;
                ++written_samples;

                write_twice = (uint8_t)(~write_twice);
                if (write_twice != 0) {
                    if ((dst_off & 3u) == 0) {
                        alignment = (uint16_t)(alignment + 17u);
                        double_write_bias = (uint16_t)(double_write_bias + 17u);
                    }
                    *dst_ptr++ = seg000_adjust_tone_impl(
                        sample, (uint8_t)alignment, rows_remaining, dst_off);
                    ++dst_off;
                    ++written_samples;
                }
            }

            alignment = (uint16_t)(alignment - double_write_bias);
            src_ptr -= samples_per_row;
            dst_ptr = dst_ptr - written_samples + dest_stride;
            dst_off = (uint16_t)(dst_off - written_samples + dest_stride);

            if (pass_toggle != 0) {
                repeat_toggle = (uint8_t)(~repeat_toggle);
                if (repeat_toggle != 0) {
                    continue;
                }
            }
            break;
        }

        pass_toggle = (uint8_t)(~pass_toggle);
        src_ptr += source_stride;
        --rows_remaining;
    }
}

int16_t copy_buffer_with_tone_adjust(
    int16_t source_width, int16_t source_stride, int16_t source_base_offset,
    int16_t source_base_segment, int16_t dest_width, int16_t dest_stride,
    int16_t dest_base_offset, int16_t dest_base_segment,
    int16_t source_x, int16_t source_y, int16_t dest_x, int16_t dest_y,
    int16_t samples_per_row, int16_t rows_remaining
) {
    seg000_copy_buffer_with_tone_adjust_impl(
        (uint16_t)source_width, (uint16_t)source_stride,
        (uint16_t)source_base_offset, (uint16_t)source_base_segment,
        (uint16_t)dest_width, (uint16_t)dest_stride,
        (uint16_t)dest_base_offset, (uint16_t)dest_base_segment,
        (int16_t)source_x, (int16_t)source_y, (int16_t)dest_x, (int16_t)dest_y,
        (uint16_t)samples_per_row, (uint16_t)rows_remaining);
    return 0;
}

/* 0x02FDE: Set or clear 1-based bit `bit_num` in the event bitfield at DS:0x540A. */
void set_flag_bit_540A(int16_t bit_num, int16_t value) {
    int16_t zero_based = (int16_t)(bit_num - 1);
    int16_t byte_index = (int16_t)(zero_based >> 3);
    uint8_t bit_mask = (uint8_t)(1u << (uint8_t)(zero_based & 7));

    if (value != 0) {
        seg000_event_flag_bytes[byte_index] |= bit_mask;
    } else {
        seg000_event_flag_bytes[byte_index] &= (uint8_t)(~bit_mask);
    }
}

/* 0x03018: Return nonzero if 1-based bit `bit_num` is set in DS:0x540A. */
int16_t get_flag_bit_540A(int16_t bit_num) {
    int16_t zero_based = (int16_t)((int16_t)bit_num - 1);
    int16_t byte_index = (int16_t)(zero_based >> 3);
    uint8_t bit_mask = (uint8_t)(1u << (uint8_t)(zero_based & 7));
    return (int16_t)(seg000_event_flag_bytes[byte_index] & bit_mask);
}

/* 0x0303C: Deduplicate positive event IDs via DS:0x540A, trigger the matching
 * music transition/request, and invoke overlay 22 handler 0x181F:0x052E. */
int16_t dispatch_flag_action(int16_t action_id_arg) {
    int16_t action_id = (int16_t)(int8_t)action_id_arg;

    if (action_id > 0) {
        if (get_flag_bit_540A((uint8_t)action_id) != 0) {
            return 1;
        }
        set_flag_bit_540A(action_id, 1);
    }

    switch (action_id) {
        case 0:
        case 1:
            if (audio_enabled != 0 && audio_paused == 0) {
                seg000_set_music_track_with_notify_impl(2);
            }
            break;
        case 2:
            seg000_dispatch_music_track_impl(2);
            break;
        case 3:
            request_music_track(51);
            break;
        case 4:
            request_music_track(53);
            break;
        case 5:
            request_music_track(54);
            break;
        case 6:
            request_music_track(57);
            break;
        case 9:
            seg000_set_music_track_with_notify_impl(2);
            break;
        default:
            break;
    }

    return ovl_22_thunk_052E(action_id);
}

/* 0x030DA: Tokenize `text_ptr` on spaces into up to 10 lines (80 chars each),
 * shut down audio/timers/graphics, hand the token vector to the DOS launcher,
 * print the prompt, and exit with status 3. */
void display_wrapped_text(uint8_t *text_ptr) {
    uint8_t lines[10][80];
    uint8_t *line_pointers[11];
    int16_t line_count = 0;
    int16_t wait_counter = 0;
    uint8_t *cursor = text_ptr;

    while (*cursor != 0) {
        uint8_t *space_ptr = seg000_strchr_ext(cursor, ' ');
        if (space_ptr != NULL) {
            *space_ptr = 0;
        }
        if (line_count < 10) {
            crt_strcpy(lines[line_count], cursor);
            line_pointers[line_count] = lines[line_count];
            ++line_count;
        }
        if (space_ptr != NULL) {
            *space_ptr = ' ';
        }
        while (*cursor != 0 && *cursor != ' ') {
            ++cursor;
        }
        while (*cursor == ' ') {
            ++cursor;
        }
    }

    line_pointers[line_count] = NULL;
    if (line_count <= 0) {
        return;
    }

    if (seg000_get_keyboard_mode_ext() != 0) {
        audio_paused = 0;
        seg000_music_acquire_lock_ext(1);
    }

    seg000_timer_animation_enabled = 0;
    ovl_26_thunk_05EC();

    seg000_clear_surface_ext(
        0, screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);
    restore_draw_clip(0, 0, 0, 200, 320, 0);

    if (seg000_get_keyboard_mode_ext() != 0) {
        while (seg000_music_acquire_lock_ext(8) != 0) {
            if (wait_counter >= 30000) {
                break;
            }
            ++wait_counter;
        }
        seg000_music_release_driver_ext();
    }

    uninstall_timer_isr();
    seg000_init_mouse_driver_ext(0, 19);
    seg000_cleanup_display_ext();
    seg000_exec_wrapped_lines_ext(line_pointers[0], line_pointers);
    seg000_print_prompt_ext(seg000_wrapped_text_prompt);
    crt_exit_normal(3);
}

/* 0x03242: Show decade milestone message (8) on spring of every 10th year
 * after turn 2, otherwise show ordinary turn message (9). */
void check_game_time(void) {
    int16_t msg_id = 9;
    if (((int16_t)year % 10) == 0 && autumn == 0 && (int16_t)turn > 2) {
        msg_id = 8;
    }
    seg000_show_turn_message_ext(msg_id);
}


#endif /* __CASM__ */

#ifdef __CASM__
; VICEROY.EXE — Sid Meier's Colonization (1994, MicroProse)
;
; Encoding notes:
;   mnem.r dst, src  = d=1 form (reg field is dst, rm field is src)
;   mnem   dst, src  = d=0 form (rm field is dst, reg field is src)
;   push byte N      = 6A (imm8)
;   push word N      = 68 (imm16)
;   sal              = shl with reg-field=6 in ModRM
;   jcc near 0xXXXX  = 0F 8x near conditional
;
<include>../routines/init_text_buffer.casm</include>
#endif

/* ── add_text_buffer_entry.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0002C seg=0x0000 size=54 save-regs=si */
uint16_t add_text_buffer_entry(uint16_t text_offset, uint16_t text_segment) {
  /* @casm loc=si */ uint16_t source = text_offset;
  /* @casm loc=ax */ uint16_t seg = text_segment;
  dos_stack_push16(seg);
  dos_stack_push16(source);
  dos_stack_push16(dos_get_ds());
  dos_stack_push16((uint16_t)(uintptr_t)&text_buffer_descriptor);
  {
    /* @casm loc=ax */ int16_t len = (/* @casm form=inc */ (int16_t)(/* @casm order=rtl */ text_buffer_strlen_words(source, seg)) + 1);
    int32_t wide_len = (int32_t)len;
    uint16_t lo = (uint16_t)wide_len;
    uint16_t hi = (uint16_t)(wide_len >> 16);
    uint16_t desc_off = dos_stack_pop16();
    uint16_t desc_seg = dos_stack_pop16();
    uint32_t dst = (/* @casm stage=after-push */ text_buffer_alloc_002c(lo, hi, desc_off, desc_seg));
    dos_stack_push16((uint16_t)(dst >> 16));
    dos_stack_push16((uint16_t)dst);
    {
      uint16_t d_off = dos_stack_pop16();
      uint16_t d_seg = dos_stack_pop16();
      uint16_t src_off = dos_stack_pop16();
      uint16_t src_seg = dos_stack_pop16();
      (/* @casm stage=after-push */ text_buffer_strcpy_117e(d_off, d_seg, src_off, src_seg));
    }
  }
  {
    /* @casm loc=ax */ uint16_t idx = text_buffer_entry_count;
    /* @casm form=inc */ ++text_buffer_entry_count;
    /* @casm pad=nop */ return idx;
  }
}
#endif

/* ── find_nth_string_in_buf.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00062 seg=0x0000 size=50 save-regs=di,si locals="uint8_t far *cursor" note="Scans far string buffer at [0x2D42], skipping count NUL terminators." */
uint8_t far *find_nth_string_in_buf(uint16_t count) {
  /* @casm wide=stack */ uint8_t far *cursor;
  /* @casm loc=di */ uint16_t cur;
  /* @casm loc=dx */ uint16_t remaining;
  cursor = text_buffer_data_ptr;
  cur = dos_load_es_offset(cursor);
  remaining = count;
  if (/* @casm form=or */ remaining == 0) goto done;
  {
    /* @casm loc=al form=xor-zero */ uint8_t nul = 0;
scan_next:
    {
      uint32_t scanned = (/* @casm form=no-cld */ casm_repne_scasb(cur, 0xFFFF, nul));
      cur = (uint16_t)scanned;
    }
    if (dos_es_load8((uint16_t)(cur - 1)) != nul) goto done;
    /* @casm form=dec */ --remaining;
    if (remaining != 0) goto scan_next;
  }
done:
  /* @casm pad=nop */ return (uint8_t far *)dos_make_far_ptr(dos_get_es(), cur);
}
#endif

/* ── get_display_dimensions.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00094 size=50 */
void get_display_dimensions(uint16_t mode, uint16_t *width_offset, uint16_t *height_offset) {
  /* @casm frame=bp */
  /* @casm loc=ax */ uint16_t selector = mode;
  /* @casm loc=bx */ uint16_t *address;
  /* @casm form=dec */ --selector;
  if (selector == 0) goto large_width;
  /* @casm form=dec */ --selector;
  if (selector == 0) goto large_width;
  /* @casm form=dec */ --selector;
  if (selector == 0) goto small_width;
  address = width_offset;
  *address = 68;
  goto height;
large_width:
  address = width_offset;
  *address = 149;
  /* @casm pad=nop */ goto height;
small_width:
  address = width_offset;
  *address = 12;
height:
  address = height_offset;
  *address = 34;
  return;
}

/* ── poll_timed_input.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x000C6 size=126 locals="uint16_t end_high, uint16_t end_low, int16_t cursor_y, int16_t cursor_x" note="Polls timer and input until deadline or event." */
void poll_timed_input(void)
#else
int16_t poll_timed_input(void)
#endif
{
  /* @casm loc=stack */ uint16_t end_high;
  /* @casm loc=stack */ uint16_t end_low;
  /* @casm loc=stack */ int16_t cursor_y;
  /* @casm loc=stack */ int16_t cursor_x;
  if (sound_playing == 0) goto drain_queue;
  if (mouse_previous_buttons != 0) goto drain_queue;
  {
    /* @casm wide=dx:ax */ int32_t now = (int32_t)get_timer_count_indirect();
    end_low = (uint16_t)now;
    end_high = (uint16_t)(now >> 16);
    now += 30;
    {
      /* @casm loc=dx */ int16_t hi = (int16_t)(now >> 16);
      /* @casm loc=ax */ uint16_t lo = (uint16_t)now;
      if (hi < (int16_t)timed_input_deadline_high) goto save_deadline;
      if (/* @casm flags=reuse */ hi > (int16_t)timed_input_deadline_high) goto clamp_deadline;
      if (lo <= timed_input_deadline_low) goto save_deadline;
clamp_deadline:
      hi = (int16_t)timed_input_deadline_high;
      lo = timed_input_deadline_low;
save_deadline:
      end_low = lo;
      end_high = (uint16_t)hi;
    }
  }
poll_queue:
  {
    /* @casm loc=dx */ int16_t waiting;
    if (/* @casm form=or */ keyboard_queue_ready() != 0) goto stop_waiting;
    if (/* @casm form=or */ (/* @casm order=rtl */ get_cursor_position(&cursor_x, &cursor_y)) != 0) goto stop_waiting;
    waiting = 1;
    /* @casm branch=short */ goto check_waiting;
stop_waiting:
    /* @casm form=sub-zero */ waiting = 0;
check_waiting:
    if (/* @casm form=or */ waiting == 0) goto drain_queue;
  }
  {
    /* @casm wide=dx:ax */ int32_t cur = (int32_t)get_timer_count_indirect();
    /* @casm loc=dx */ int16_t hi = (int16_t)(cur >> 16);
    /* @casm loc=ax */ uint16_t lo = (uint16_t)cur;
    if (hi < (int16_t)end_high) goto poll_queue;
    if (/* @casm flags=reuse */ hi > (int16_t)end_high) goto drain_queue;
    if (lo < end_low) goto poll_queue;
  }
drain_queue:
  drain_AE7_queue();
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── display_and_wait.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00144 seg=0x0009 size=202 locals="uint16_t timer_high, uint16_t timer_low" note="Renders display, waits for timer tick, clears input flags." */
void display_and_wait(int16_t flag)
#else
int16_t display_and_wait(int16_t flag)
#endif
{
  /* @casm loc=stack */ uint16_t timer_high;
  /* @casm loc=stack */ uint16_t timer_low;
  poll_timed_input();
  /* @casm branch=near */
  if (sound_playing == 0) goto clear_flags;
  /* @casm branch=near */
  if (flag == 0) goto clear_flags;
  if (dialog_wait_pattern != 0) goto draw_tiled;
  fill_rect_register_entry(gfx_clip_left, gfx_clip_top, gfx_clip_right, 34, gfx_clip_bottom, screen_height, screen_width, back_buffer_offset, back_buffer_segment);
  goto restore_clip;
draw_tiled:
  (/* @casm order=rtl */ blit_tiled_region(
    turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3,
    ((uint16_t *)dialog_wait_pattern)[0], ((uint16_t *)dialog_wait_pattern)[1],
    ((uint16_t *)dialog_wait_pattern)[2], ((uint16_t *)dialog_wait_pattern)[3],
    gfx_clip_left, gfx_clip_top, gfx_clip_right, gfx_clip_bottom, 0, 0
  ));
restore_clip:
  {
    /* @casm loc=ax */ int16_t left = (int16_t)gfx_clip_left;
    turn_present_display_rect(left, (int16_t)gfx_clip_top, left, (int16_t)gfx_clip_bottom, (int16_t)gfx_clip_right, (int16_t)gfx_clip_top);
  }
  {
    /* @casm wide=dx:ax */ uint32_t sampled_tick = get_timer_count_indirect();
    timer_low = (uint16_t)sampled_tick;
    timer_high = (uint16_t)(sampled_tick >> 16);
  }
wait_tick:
  {
    /* @casm wide=dx:ax */ uint32_t tick = get_timer_count_indirect();
    /* @casm loc=dx */ uint16_t tick_hi = (uint16_t)(tick >> 16);
    if ((uint16_t)tick != timer_low) goto clear_flags;
    if (tick_hi == timer_high) goto wait_tick;
  }
clear_flags:
  {
    /* @casm loc=al form=sub-zero */ uint8_t zero = 0;
    sound_playing = zero;
    dialog_input_flag = zero;
    sound_mode = zero;
    dialog_text_first_byte = zero;
  }
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

/* ── call_11B4_twice.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0020E size=36 */
void call_11B4_twice(uint8_t far *source) {
  (/* @casm form=reset-sp */ crt_far_strcat(call_11b4_dst_buf, source));
  (/* @casm form=reset-sp */ crt_far_strcat(call_11b4_dst_buf, (/* @casm form=imm16 */ call_11b4_suffix_str)));
  /* @casm pad=nop */ return;
}
#endif

/* ── call_chain_0062_020E.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00232 seg=0x0009 size=22 */
void call_chain_0062_020E(int16_t a)
#else
int16_t call_chain_0062_020E(int16_t a)
#endif
{
  /* @casm wide=dx:ax */
  uint8_t far *source = (/* @casm form=reset-sp */ find_nth_string_in_buf((uint16_t)a));
  append_string_twice(source);
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── format_and_print_int.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00248 size=32 locals="uint8_t buffer[20]" note="Formats integer to string and prints." */
void format_and_print_int(int16_t value) {
  uint8_t buffer[20];
  crt_format_word_into_buffer(value, buffer, 10);
  append_display_text_from_buffer(buffer);
  return;
}
#endif

/* ── format_and_print_long.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00268 size=36 locals="uint8_t buffer[20]" note="Formats 32-bit long to string and prints." */
void format_and_print_long(uint16_t low_word, uint16_t high_word) {
  uint8_t buffer[20];
  crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
  append_display_text_from_buffer(buffer);
  /* @casm pad=nop */
  return;
}
#endif

/* ── format_and_print_str.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0028C seg=0x0009 size=38 locals="uint8_t buffer[20]" note="Formats two words into a temporary buffer and appends the text." */
void format_and_print_str(uint16_t low_word, uint16_t high_word) {
  uint8_t buffer[20];
  buffer[0] = 0;
  append_formatted_words_with_suffix(buffer, low_word, high_word);
  append_display_text_from_buffer(buffer);
  return;
}
#endif

#ifdef __CASM__
<data>
  <name>truncate_string_at_2D54</name>
  <addr>0x002B2</addr>
  <size>34</size>
  <note>Calls strlen on DS:0x2D54, null-terminates at end</note>
    push word 0x2D54                                     ; 0x002B2
    call word 0x0D1D:word 0x0842                         ; 0x002B5  [RELOC @+3: seg=0x0D1D]
    add sp, byte 2                                       ; 0x002BA
    or.r ax, ax                                          ; 0x002BD
    jz 0x02D3                                            ; 0x002BF
    push word 0x2D54                                     ; 0x002C1
    call word 0x0D1D:word 0x0842                         ; 0x002C4  [RELOC @+3: seg=0x0D1D]
    add sp, byte 2                                       ; 0x002C9
    mov.r bx, ax                                         ; 0x002CC
    mov byte [bx+word 0x2D53], 0x00                      ; 0x002CE
    retf                                                 ; 0x002D3
</data>
<include>../routines/init_and_poll_timer.casm</include>
#endif

/* ── set_quad_2CCA.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0033E seg=0x0009 size=29 note="Sets four globals: [0x2CCA]=a, [0x2CCC]=b, [0x2CC6]=c, [0x2CC8]=d." pad-after=1 */
void set_quad_2CCA(uint16_t a, uint16_t b, uint16_t c, uint16_t d) {
  gfx_clip_left = a;
  gfx_clip_top = b;
  gfx_clip_right = c;
  gfx_clip_bottom = d;
  return;
}

/* ── render_text_dialog.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x0035C seg=0x0009 size=310 locals="int16_t color_word, int16_t text_style, uint8_t title_buffer[80]" note="Renders text dialog, handling input and overlay dispatch." */
void render_text_dialog(int16_t repaint, int16_t title_lo, int16_t title_hi)
#else
int16_t render_text_dialog(int16_t repaint, int16_t title_lo, int16_t title_hi)
#endif
{
  /* @casm loc=stack */ int16_t color_word;
  /* @casm loc=stack */ int16_t text_style;
  uint8_t title_buffer[80];
  if (sound_playing == 0) {
    /* @casm branch=near */
    if ((title_hi | title_lo) == 0) goto dialog_done;
  }
  {
    /* @casm loc=ax */ int16_t left = (int16_t)gfx_clip_left;
    /* @casm loc=bx */ int16_t right = (int16_t)gfx_clip_right;
    right += left;
    /* @casm form=dec */ --left;
    {
      /* @casm loc=dx */ int16_t top = (int16_t)gfx_clip_top;
      /* @casm form=dec */ --top;
      (/* @casm order=rtl */ draw_rect_outline_0bca(
        left, top, right, 0,
        (int16_t)gfx_clip_bottom + (int16_t)gfx_clip_top,
        turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3
      ));
    }
  }
  {
    /* @casm loc=cx */ uint16_t *ts;
    (/* @casm order=rtl */ get_display_dimensions((/* @casm loc=cx */ (uint16_t)sound_mode), (ts = (uint16_t *)&text_style), (uint16_t *)&color_word));
  }
  if (color_word == 34 && dialog_render_pattern != 0) {
    (/* @casm order=rtl */ blit_tiled_region(
      turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3,
      ((uint16_t *)dialog_render_pattern)[0], ((uint16_t *)dialog_render_pattern)[1],
      ((uint16_t *)dialog_render_pattern)[2], ((uint16_t *)dialog_render_pattern)[3],
      gfx_clip_left, gfx_clip_top, gfx_clip_right, gfx_clip_bottom, 0, 0
    ));
  } else {
    fill_rect_register_entry(
      (int16_t)gfx_clip_left, (int16_t)gfx_clip_top, (int16_t)gfx_clip_right,
      (uint8_t)color_word, (int16_t)gfx_clip_bottom,
      turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3
    );
  }
  if (sound_playing != 0) {
    (/* @casm order=rtl */ extension_copy_path_string((uint16_t)title_buffer, 0x2D54));
  } else {
    (/* @casm order=rtl */ crt_copy_far_string(title_buffer, (uint8_t far *)(((uint32_t)(uint16_t)title_hi << 16) | (uint16_t)title_lo)));
  }
  (/* @casm order=rtl */ draw_centered_colored_text_far(
    title_buffer, gfx_clip_left, gfx_clip_right,
    (/* @casm form=inc */ (int16_t)gfx_clip_top + 1), text_style
  ));
  if (repaint != 0) {
    /* @casm loc=ax */ int16_t left = (int16_t)gfx_clip_left;
    turn_present_display_rect(
      left, (int16_t)gfx_clip_top, left,
      (int16_t)gfx_clip_bottom, (int16_t)gfx_clip_right, (int16_t)gfx_clip_top
    );
  }
dialog_done:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── call_chain_02D4_035C.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00492 size=30 */
void call_chain_02D4_035C(int16_t a, int16_t b, int16_t c)
#else
int16_t call_chain_02D4_035C(int16_t a, int16_t b, int16_t c)
#endif
{
  (/* @casm form=reset-sp */ start_sound_playback(a, b, c));
  check_sound_mode(1, 0, 0);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── ovl_dispatch_50.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x004B0 seg=0x004B size=16 note="Appends the near string at DS:0x0050 and returns the destination." */
uint8_t *ovl_dispatch_50(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_50);
}

/* ── ovl_repeat_50.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x004C0 seg=0x004B size=34 save-regs=di,si locals=2 note="Loops count times calling ovl_dispatch_50(param)." */
void ovl_repeat_50(uint8_t *param, int16_t count)
#else
int16_t ovl_repeat_50(uint8_t *param, int16_t count)
#endif
{
  /* @casm loc=dx */ int16_t requested = count;
  if (/* @casm form=or */ requested <= 0) goto finished;
  {
    /* @casm loc=si */ int16_t remaining = requested;
    /* @casm loc=di */ uint8_t *destination = param;
    do {
      ovl_dispatch_50(destination);
    } while ((/* @casm form=dec */ --remaining) != 0);
  }
finished:
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}

/* ── ovl_dispatch_52.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x004E2 size=16 note="Appends the near string at DS:0x0052 and returns the destination." */
uint8_t *ovl_dispatch_52(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_52);
}

/* ── ovl_dispatch_55.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x004F2 size=16 note="Appends the near string at DS:0x0055 and returns the destination." */
uint8_t *ovl_dispatch_55(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_55);
}

/* ── ovl_dispatch_58.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00502 size=16 note="Appends the near string at DS:0x0058 and returns the destination." */
uint8_t *ovl_dispatch_58(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_58);
}

/* ── ovl_dispatch_5C.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00512 size=16 note="Appends the near string at DS:0x005C and returns the destination." */
uint8_t *ovl_dispatch_5C(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_5c);
}

/* ── ovl_dispatch_5E.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00522 size=16 note="Appends the near string at DS:0x005E and returns the destination." */
uint8_t *ovl_dispatch_5E(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_5e);
}

/* ── ovl_dispatch_60.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00532 size=16 note="Appends the near string at DS:0x0060 and returns the destination." */
uint8_t *ovl_dispatch_60(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_60);
}

/* ── ovl_dispatch_62.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00542 size=16 note="Appends the near string at DS:0x0062 and returns the destination." */
uint8_t *ovl_dispatch_62(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_62);
}

/* ── ovl_dispatch_64.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00552 size=16 note="Appends the near string at DS:0x0064 and returns the destination." */
uint8_t *ovl_dispatch_64(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_64);
}

/* ── ovl_dispatch_66.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00562 size=16 note="Appends the near string at DS:0x0066 and returns the destination." */
uint8_t *ovl_dispatch_66(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_66);
}

/* ── ovl_dispatch_68.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00572 size=16 note="Appends the near string at DS:0x0068 and returns the destination." */
uint8_t *ovl_dispatch_68(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_68);
}

/* ── ovl_dispatch_6A.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x00582 size=16 note="Appends the near string at DS:0x006A and returns the destination." */
uint8_t *ovl_dispatch_6A(uint8_t *param) {
  return /* @casm form=imm16 */ crt_strcat(param, dispatch_suffix_6a);
}

/* ── call_chain_0062_11B4.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00592 seg=0x004B size=26 */
void call_chain_0062_11B4(int16_t a, int16_t b)
#else
int16_t call_chain_0062_11B4(int16_t a, int16_t b)
#endif
{
  /* @casm wide=dx:ax */
  uint8_t far *source = (/* @casm form=reset-sp */ find_nth_string_in_buf((uint16_t)b));
  crt_far_strcat((uint8_t *)a, source);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── format_print_and_restore.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x005AC seg=0x004B size=50 save-regs=si */
void format_print_and_restore(uint8_t *buffer, uint16_t format_index) {
  /* @casm wide=dx:ax */
  uint8_t far *source;
  /* @casm loc=si */
  uint8_t *cursor = buffer;
  ovl_dispatch_62(cursor);
  source = find_nth_string_in_buf(format_index);
  crt_far_strcat(cursor, source);
  ovl_dispatch_64(cursor);
  /* @casm pad=nop */
  return;
}
#endif

/* ── append_int_to_buf.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x005DE seg=0x004B size=40 locals="uint8_t buffer[20]" note="Formats integer to string and appends to far buffer." */
void append_int_to_buf(uint8_t far *destination, int16_t value) {
  uint8_t buffer[20];
  crt_format_word_into_buffer(value, buffer, 10);
  crt_far_strcat(destination, buffer);
  /* @casm pad=nop */
  return;
}
#endif

/* ── append_padded_int_to_buf.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00606 size=104 save-regs=di,si locals="int16_t saved_length, int16_t unused, uint8_t buffer[20]" note="Appends radix-2 text, left-padded with zeros to a minimum width of eight." */
void append_padded_int_to_buf(uint16_t dest_off, uint16_t dest_seg, int16_t value) {
  /* @casm loc=stack */ int16_t saved_length;
  /* @casm loc=stack */ int16_t unused;
  uint8_t buffer[20];
  crt_format_word_into_buffer(value, buffer, 2);
  unused = 0;
  {
    /* @casm loc=di */ int16_t measured = (int16_t)crt_near_buffer_length(buffer);
    /* @casm loc=ax */ int16_t difference = 8 - measured;
    if (/* @casm form=or */ difference > 0) {
      /* @casm loc=si */ int16_t pad_count = 8;
      pad_count -= measured;
      saved_length = measured;
      {
        /* @casm loc=di */ uint16_t d_off = dest_off;
        do {
          crt_far_strcat_words(d_off, dest_seg, (/* @casm form=imm16 */ zero_pad_char_str));
        } while ((/* @casm form=dec */ --pad_count) != 0);
      }
    }
  }
  crt_far_strcat_words(dest_off, dest_seg, buffer);
  return;
}
#endif

/* ── append_long_to_buf.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0066E size=42 locals="uint8_t buffer[20]" note="Formats 32-bit long to string and appends to far buffer." */
void append_long_to_buf(uint8_t far *destination, uint16_t low_word, uint16_t high_word) {
  uint8_t buffer[20];
  crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
  crt_far_strcat(destination, buffer);
  return;
}
#endif

/* ── format_and_render_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00698 seg=0x004B size=46 save-regs=di,si */
void format_and_render_text(uint16_t buffer_offset, uint16_t buffer_segment, uint16_t value_low, uint16_t value_high) {
  /* @casm loc=si */ uint16_t buffer_cursor = buffer_offset;
  /* @casm loc=ax */ uint16_t seg_ax = buffer_segment;
  /* @casm loc=di */ uint16_t saved_index = seg_ax;
  (/* @casm stage=after-push */ append_long_to_buf_words(
    buffer_cursor,
    seg_ax,
    value_low,
    value_high
  ));
  format_render_append_words(buffer_cursor, saved_index, (/* @casm form=imm16 */ format_render_text_suffix));
  return;
}
#endif

/* ── buf_find_089E.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x006C6 seg=0x004B size=28 */
int16_t buf_find_089E(int16_t a, int16_t b) {
  /* @casm loc=ax */ int16_t result;
  result = (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width(0, a, b, normal_font_offset, normal_font_segment));
  /* @casm form=dec */ --result;
  /* @casm pad=nop */ return result;
}
#endif

/* ── buf_find_268A.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x006E2 seg=0x004B size=28 */
int16_t buf_find_268A(int16_t a, int16_t b) {
  /* @casm loc=ax */ int16_t result;
  result = (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width(0, a, b, dialog_font_offset, dialog_font_segment));
  /* @casm form=dec */ --result;
  /* @casm pad=nop */ return result;
}
#endif

/* ── set_color_and_draw_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x006FE size=58 save-regs=si */
int16_t set_color_and_draw_text(int16_t x, int16_t y, int16_t text_seg, int16_t text_off) {
  /* @casm loc=si */
  int16_t position = text_seg;
  (/* @casm form=sub-zero */ text_color_overlay_fg_selector(default_text_foreground, -1, 0, 0));
  return /* @casm form=lea */ font_render_surface(&screen_height, position, text_off, 0, x, y, normal_font_offset, normal_font_segment);
}
#endif

/* ── draw_colored_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00738 seg=0x004B size=58 save-regs=di,si */
int16_t draw_colored_text(int16_t x, int16_t y, int16_t text_seg, int16_t text_off, int16_t color) {
  /* @casm loc=di */
  int16_t position = text_seg;
  /* @casm loc=si */
  int16_t ink = color;
  text_color_overlay_fg_bg(ink, ink, -1, ink);
  return /* @casm form=lea */ font_render_surface(&screen_height, position, text_off, 0, x, y, normal_font_offset, normal_font_segment);
}
#endif

/* ── draw_right_aligned_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00772 size=86 save-regs=di,si */
int16_t draw_right_aligned_text(int16_t x, int16_t y, int16_t text_seg, int16_t text_off, int16_t color) {
  /* @casm loc=di */ int16_t ink = color;
  /* @casm loc=si */ int16_t position = text_seg;
  text_color_overlay_fg_bg(ink, ink, -1, ink);
  /* @casm form=sub */ position -= (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width(0, x, y, normal_font_offset, normal_font_segment));
  {
    /* @casm loc=ax */ int16_t draw_x = position;
    (/* @casm form=lea stage=after-push */ font_render_surface(&screen_height, position = draw_x, text_off, 0, x, y, normal_font_offset, normal_font_segment));
  }
  /* @casm pad=nop */ return position;
}
#endif

/* ── draw_centered_colored_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x007C8 seg=0x004B size=68 save-regs=di,si */
void draw_centered_colored_text(int16_t buf_ptr, int16_t str_idx, int16_t x_offset, int16_t width, int16_t col, int16_t row) {
  /* @casm loc=di */ int16_t buffer = buf_ptr;
  /* @casm loc=si */ int16_t position;
  dos_stack_push16((uint16_t)row);
  dos_stack_push16((uint16_t)col);
  {
    /* @casm loc=ax */ int16_t value = str_idx;
    /* @casm loc=dx */ int16_t index;
    dos_stack_push16((uint16_t)value);
    dos_stack_push16((uint16_t)buffer);
    position = value;
    {
      int16_t a0 = (int16_t)dos_stack_pop16();
      int16_t a1 = (int16_t)dos_stack_pop16();
      value = (/* @casm stage=after-push */ buf_find_089E(a0, a1));
    }
    value >>= 1;
    {
      /* @casm loc=cx */ int16_t half_width = width;
      half_width >>= 1;
      index = position;
      position = half_width;
    }
    position -= value;
    position += x_offset;
    value = position;
    if (/* @casm form=or */ value < 0) {
      /* @casm form=sub-zero */ value = 0;
    }
    position = value;
    dos_stack_push16((uint16_t)position);
    dos_stack_push16((uint16_t)index);
    dos_stack_push16((uint16_t)buffer);
    {
      int16_t s_buf = (int16_t)dos_stack_pop16();
      int16_t s_idx = (int16_t)dos_stack_pop16();
      int16_t s_pos = (int16_t)dos_stack_pop16();
      int16_t s_col = (int16_t)dos_stack_pop16();
      int16_t s_row = (int16_t)dos_stack_pop16();
      (/* @casm stage=after-push */ draw_colored_text(s_buf, s_idx, s_pos, s_col, s_row));
    }
  }
  return;
}
#endif

/* ── draw_dialog_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0080C size=62 save-regs=si */
int16_t draw_dialog_text(int16_t x, int16_t y, int16_t text_seg, int16_t text_off) {
  /* @casm loc=si */
  int16_t position = text_seg;
  text_color_overlay_fg_bg(default_text_foreground, default_text_background, -1, 0);
  return /* @casm form=lea */ font_render_surface(&screen_height, position, text_off, 0, x, y, dialog_font_offset, dialog_font_segment);
}
#endif

/* ── draw_dialog_text_colored.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0084A seg=0x004B size=56 save-regs=si */
int16_t draw_dialog_text_colored(int16_t x, int16_t y, int16_t text_seg, int16_t text_off, int16_t fg_color, int16_t bg_color) {
  /* @casm loc=si */
  int16_t position = text_seg;
  text_color_overlay(-1, fg_color, bg_color, 0);
  return /* @casm form=lea */ font_render_surface(&screen_height, position, text_off, 0, x, y, dialog_font_offset, dialog_font_segment);
}
#endif

/* ── render_text_at_pos.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00882 size=94 save-regs=di,si locals="text_y, text_x" note="Renders text at position, adjusting width via font metrics." */
int16_t render_text_at_pos(int16_t x, int16_t y, int16_t width, int16_t height, int16_t col, int16_t row) {
  /* @casm loc=stack */ int16_t text_y;
  /* @casm loc=stack */ int16_t text_x;
  /* @casm loc=di */ int16_t position = x;
  /* @casm loc=si */ int16_t remaining = width;
  text_color_overlay(-1, col, row, 0);
  {
    /* @casm loc=ax */ int16_t y_val = y;
    text_x = position;
    text_y = y_val;
    {
      /* @casm loc=ax */ int16_t w = (/* @casm form=sub-zero stage=after-push */ calc_string_pixel_width(
        0,
        position,
        y_val,
        dialog_font_offset,
        dialog_font_segment
      ));
      /* @casm form=sub */ remaining -= w;
    }
  }
  {
    /* @casm loc=ax */ int16_t rem_ax = remaining;
    remaining = rem_ax;
    (/* @casm form=lea stage=after-push */ font_render_surface_ax_bx_dx(
      rem_ax,
      &screen_height,
      height,
      0,
      text_x,
      text_y,
      dialog_font_offset,
      dialog_font_segment
    ));
  }
  return remaining;
}
#endif

/* ── draw_centered_dialog_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x008E0 seg=0x004B size=72 save-regs=di,si */
void draw_centered_dialog_text(int16_t buf_ptr, int16_t str_idx, int16_t x_offset, int16_t width, int16_t col, int16_t fg, int16_t bg) {
  /* @casm loc=di */ int16_t buffer = buf_ptr;
  /* @casm loc=si */ int16_t position;
  dos_stack_push16((uint16_t)bg);
  dos_stack_push16((uint16_t)fg);
  dos_stack_push16((uint16_t)col);
  {
    /* @casm loc=ax */ int16_t value = str_idx;
    /* @casm loc=dx */ int16_t index;
    dos_stack_push16((uint16_t)value);
    dos_stack_push16((uint16_t)buffer);
    position = value;
    {
      int16_t a0 = (int16_t)dos_stack_pop16();
      int16_t a1 = (int16_t)dos_stack_pop16();
      value = (/* @casm stage=after-push */ buf_find_268A(a0, a1));
    }
    value >>= 1;
    {
      /* @casm loc=cx */ int16_t half_width = width;
      half_width >>= 1;
      index = position;
      position = half_width;
    }
    position -= value;
    position += x_offset;
    value = position;
    if (/* @casm form=or */ value < 0) {
      /* @casm form=sub-zero */ value = 0;
    }
    position = value;
    dos_stack_push16((uint16_t)position);
    dos_stack_push16((uint16_t)index);
    dos_stack_push16((uint16_t)buffer);
    {
      int16_t s_buf = (int16_t)dos_stack_pop16();
      int16_t s_idx = (int16_t)dos_stack_pop16();
      int16_t s_pos = (int16_t)dos_stack_pop16();
      int16_t s_col = (int16_t)dos_stack_pop16();
      int16_t s_fg = (int16_t)dos_stack_pop16();
      int16_t s_bg = (int16_t)dos_stack_pop16();
      (/* @casm stage=after-push */ draw_dialog_text_colored(s_buf, s_idx, s_pos, s_col, s_fg, s_bg));
    }
  }
  /* @casm pad=nop */ return;
}
#endif

/* ── load_and_set_font.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00928 size=76 save-regs="di, si" */
void load_and_set_font(int16_t buf_ptr, int16_t font_idx)
#else
int16_t load_and_set_font(int16_t buf_ptr, int16_t font_idx)
#endif
{
  /* @casm frame=bp */
  /* @casm loc=si */ int16_t font = font_idx;
  /* @casm loc=di */ uint16_t buffer;
  if (/* @casm form=or */ font < 0) goto default_res;
  buffer = (uint16_t)buf_ptr;
  {
    /* @casm loc=bx */ uint16_t off = (uint16_t)font << 4;
    (/* @casm form=shared-call-keep-sp */ call_chain_0062_11B4((int16_t)buffer, ((struct FontResourceEntry *)((uint8_t *)font_resource_table + off))->resource_id));
  }
  goto check_modifier;
default_res:
  buffer = (uint16_t)buf_ptr;
  (/* @casm form=shared-call-keep-sp */ call_chain_0062_11B4((int16_t)buffer, default_font_resource));
check_modifier:
  if (font >= 8 && font < 24) {
    ovl_dispatch_50((uint8_t *)buffer);
    (/* @casm form=keep-sp */ call_chain_0062_11B4((int16_t)buffer, font_secondary_resource));
  }
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

/* ── calc_text_layout_spacing.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00974 size=218 cc=far-callee reg-args=ax,dx,bx spill-args=count,font_index save-regs=si locals="glyph_width, unscaled_width, column_width, remaining_width, character_spacing, available_width" note="Calculates text layout spacing for column rendering." */
int16_t calc_text_layout_spacing(int16_t font_index, int16_t count, int16_t *buffer_present, int16_t flags, int16_t *stride_out, int16_t *spacing_out, int16_t min_width, int16_t max_width, int16_t width_out, int16_t *center_out) {
  /* @casm loc=stack */ int16_t glyph_width;
  /* @casm loc=stack */ int16_t unscaled_width;
  /* @casm loc=stack */ int16_t column_width;
  /* @casm loc=stack */ int16_t remaining_width;
  /* @casm loc=stack */ int16_t character_spacing;
  /* @casm loc=stack */ int16_t available_width;
  character_spacing = 0;
  /* @casm branch=near */
  if (/* @casm form=or */ count == 0) goto done;
  /* @casm branch=near */
  if (/* @casm form=or */ buffer_present == 0) goto done;
  {
    /* @casm loc=bx */ int16_t *stride_ptr = stride_out;
    *stride_ptr = 0;
    {
      /* @casm loc=si */ int16_t metric_offset = font_index;
      /* @casm loc=ax */ int16_t val = metric_offset;
      metric_offset <<= 1;
      metric_offset += val;
      metric_offset <<= 2;
      val = ((struct SpriteResource far *)((uint8_t far *)sprite_resource + metric_offset))->descriptor0_width;
      glyph_width = val;
      if (((uint8_t)flags & 2) != 0) {
        /* @casm form=inc */ ++val;
        /* @casm form=inc */ ++val;
        glyph_width = val;
      }
      val = max_width;
      val -= glyph_width;
      available_width = val;
      if (count <= 1) goto single_item;
      {
        /* @casm loc=cx */ int16_t limit = count;
        /* @casm form=dec */ --limit;
        val = val / limit;
        limit = glyph_width;
        /* @casm form=inc */ ++limit;
        if (val > limit) {
          val = limit;
        }
        if (val < 1) {
          val = 1;
        }
        character_spacing = val;
        /* @casm branch=short */ goto compute_total_width;
      }
single_item:
      character_spacing = 1;
compute_total_width:
      val = count;
      /* @casm form=dec */ --val;
      val = (int16_t)((int32_t)val * (int32_t)character_spacing);
      unscaled_width = val;
      /* @casm branch=short pad=nop */ goto measure_column_width;
increase_stride:
      /* @casm form=inc */ ++(*stride_ptr);
      {
        /* @casm loc=cl */ uint8_t shift = *(uint8_t *)stride_ptr;
        val = unscaled_width;
        val >>= shift;
      }
measure_column_width:
      val += glyph_width;
      column_width = val;
      stride_ptr = stride_out;
      {
        /* @casm loc=cl */ uint8_t shift = *(uint8_t *)stride_ptr;
        val = unscaled_width;
        val >>= shift;
        if (val > available_width) goto increase_stride;
      }
      val = min_width;
      /* @casm form=dec */ --val;
      if (val <= column_width) goto use_max_width;
      val = min_width;
      /* @casm branch=short */ goto compute_remainder;
use_max_width:
      val = max_width;
compute_remainder:
      val -= column_width;
      remaining_width = val;
      if (spacing_out != 0) {
        *spacing_out = val;
      }
      if (min_width != 0) {
        val = remaining_width;
        val >>= 1;
        *center_out += val;
      }
    }
  }
done:
  return character_spacing;
}
#endif

/* ── draw_number_indicator.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00A4E size=150 locals="int16_t pixel_width, uint8_t number_text[20]" note="Draws a number with optional outline box and highlight color." */
void draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box)
#else
int16_t draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box)
#endif
{
  /* @casm loc=stack */ int16_t pixel_width;
  uint8_t number_text[20];
  /* @casm branch=near */
  if (value <= 0) goto done;
  y += 2;
  crt_format_word_into_buffer(value, number_text, 10);
  {
    /* @casm loc=ax */ int16_t w = (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width_far(0, number_text, normal_font_offset, normal_font_segment));
    /* @casm form=dec */ --w;
    pixel_width = w;
    if (box != 0) {
      /* @casm loc=bx */ int16_t rw = w;
      /* @casm form=inc */ ++rw;
      /* @casm form=inc */ ++rw;
      fill_rect_register_entry(
        x, y, rw, 0, 7,
        turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3
      );
    }
  }
  text_color_overlay(-1, color, color, color);
  (/* @casm form=lea order=rtl */ font_render_surface_far(
    (/* @casm form=inc */ x + 1), (/* @casm form=inc */ y + 1), &screen_height, 0, number_text, normal_font_offset, normal_font_segment
  ));
done:
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

/* ── draw_scrollbar.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x00AE4 size=358 cc=far-callee reg-args=ax,dx,bx spill-args=total_count,track_size,sprite_index locals="draw_labels, spacing_remainder, remaining_count, spacing_accumulator, original_start, scaled_track, initial_cursor_x, item_index, selected_cursor_x, spacing_shift, cursor_step, scaled_remaining, scaled_count" note="Draws a vertical scrollbar with position markers and scroll indicators." */
void draw_scrollbar(int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags, int16_t start_position, int16_t min_width, int16_t max_width, int16_t row, int16_t cursor_position)
#else
int16_t draw_scrollbar(int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags, int16_t start_position, int16_t min_width, int16_t max_width, int16_t row, int16_t cursor_position)
#endif
{
  /* @casm loc=stack */ int16_t draw_labels;
  /* @casm loc=stack */ int16_t spacing_remainder;
  /* @casm loc=stack */ int16_t remaining_count;
  /* @casm loc=stack */ int16_t spacing_accumulator;
  /* @casm loc=stack */ int16_t original_start;
  /* @casm loc=stack */ int16_t scaled_track;
  /* @casm loc=stack */ int16_t initial_cursor_x;
  /* @casm loc=stack */ int16_t item_index;
  /* @casm loc=stack */ int16_t selected_cursor_x;
  /* @casm loc=stack */ int16_t spacing_shift;
  /* @casm loc=stack */ int16_t cursor_step;
  /* @casm loc=stack */ int16_t scaled_remaining;
  /* @casm loc=stack */ int16_t scaled_count;
  /* @casm loc=ax */ int16_t live_sprite = sprite_index;
  /* @casm loc=dx */ int16_t live_track = track_size;
  /* @casm loc=bx */ int16_t live_total = total_count;
  selected_cursor_x = 0;
  {
    /* @casm loc=ax */ int16_t step = (/* @casm order=rtl */ calc_text_layout_spacing(
      live_sprite, live_track, (int16_t *)live_total,
      flags, &spacing_shift, &spacing_remainder,
      min_width, max_width, row, &cursor_position
    ));
    cursor_step = step;
    /* @casm branch=near */
    if (/* @casm form=or */ step == 0) goto scrollbar_done;
  }
  spacing_accumulator = 0;
  {
    /* @casm loc=ax */ int16_t v = start_position;
    original_start = v;
    v = -(v - total_count);
    scaled_remaining = v;
    remaining_count = v;
  }
  {
    /* @casm loc=cl */ uint8_t sh = (uint8_t)spacing_shift;
    start_position >>= sh;
    scaled_remaining >>= sh;
    {
      /* @casm loc=ax */ int16_t t = track_size;
      t >>= sh;
      scaled_track = t;
    }
    {
      /* @casm loc=ax */ int16_t c = total_count;
      c >>= sh;
      scaled_count = c;
    }
  }
  if (spacing_shift != 0) {
    /* @casm loc=al */ uint8_t odd = (uint8_t)original_start;
    odd &= (uint8_t)remaining_count;
    if ((odd & 1) != 0) {
      /* @casm form=inc */ ++remaining_count;
    }
  }
  initial_cursor_x = cursor_position;
  item_index = 0;
  /* @casm branch=short pad=nop */ goto loop_cond;
draw_item:
  (/* @casm form=lea order=rtl */ draw_sprite_clipped_ax_bx_dx(
    (uint16_t)sprite_index, &screen_height, (uint16_t)cursor_position,
    (uint16_t)(/* @casm form=inc */ row + 1), tile_parts_resource_offset, tile_parts_resource_segment
  ));
after_draw:
  {
    /* @casm loc=ax */ int16_t idx = item_index;
    if (scaled_remaining == idx) {
      selected_cursor_x = cursor_position;
    }
  }
  {
    /* @casm loc=ax */ int16_t idx = item_index;
    if (scaled_remaining <= idx) {
      (/* @casm form=lea order=rtl */ draw_sprite_clipped_ax_bx_dx(
        56, &screen_height, (uint16_t)cursor_position,
        (uint16_t)(/* @casm form=inc */ row + 1), tile_parts_resource_offset, tile_parts_resource_segment
      ));
    }
  }
  cursor_position += cursor_step;
  if (((uint8_t)flags & 1) != 0) {
    spacing_accumulator += spacing_remainder;
    {
      /* @casm loc=ax */ int16_t st;
      /* @casm branch=short */ goto check_gap;
reduce_gap:
      spacing_accumulator -= st;
      /* @casm form=inc */ ++cursor_position;
check_gap:
      st = scaled_track;
      if (spacing_accumulator >= st) goto reduce_gap;
    }
  }
  /* @casm form=inc */ ++item_index;
loop_cond:
  {
    /* @casm loc=ax */ int16_t sc = scaled_count;
    if (item_index >= sc) goto scrollbar_labels;
  }
  /* @casm branch=near */
  if (((uint8_t)flags & 2) == 0) goto draw_item;
  (/* @casm order=rtl */ render_unit_tile_parts_012b(
    sprite_index, cursor_position, (/* @casm form=inc */ row + 1), 3
  ));
  /* @casm branch=short pad=nop */ goto after_draw;
scrollbar_labels:
  draw_labels = scrollbar_number_indicators;
  if (cursor_step == 1 && total_count > 1) {
    draw_labels = 1;
  }
  if (draw_labels != 0) {
    (/* @casm order=rtl */ draw_number_indicator(
      remaining_count, (/* @casm form=inc */ (/* @casm form=inc */ initial_cursor_x + 1) + 1), row, 15, 1
    ));
    (/* @casm order=rtl */ draw_number_indicator(
      original_start, (/* @casm form=inc */ (/* @casm form=inc */ selected_cursor_x + 1) + 1), row, 12, 1
    ));
  }
scrollbar_done:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── scrollbar_hit_test.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x00C4A size=186 cc=far-callee reg-args=ax,dx,bx spill-args=item_count,unused_dx,sprite_index save-regs=si locals="item_index, sprite_width, slot_06, sprite_height, item_step, hit_index" note="Hit-tests a click position against scrollbar items, returns clicked item index." */
int16_t scrollbar_hit_test(int16_t sprite_index, int16_t unused_dx, int16_t item_count, int16_t flags, int16_t item_width, int16_t item_height, int16_t row, int16_t item_position) {
  /* @casm loc=stack */ int16_t item_index;
  /* @casm loc=stack */ int16_t sprite_width;
  /* @casm loc=stack */ int16_t slot_06;
  /* @casm loc=stack */ int16_t sprite_height;
  /* @casm loc=stack */ int16_t item_step;
  /* @casm loc=stack */ int16_t hit_index;
  hit_index = -1;
  {
    /* @casm loc=cx */ int16_t *p_pos = &item_position;
    /* @casm loc=cx */ int16_t *p_slot = &slot_06;
    /* @casm loc=ax */ int16_t step = (/* @casm order=rtl */ calc_text_layout_spacing(
      sprite_index,
      unused_dx,
      (int16_t *)item_count,
      flags,
      p_slot,
      0,
      item_width,
      item_height,
      row,
      p_pos
    ));
    item_step = step;
    /* @casm branch=near */ if (/* @casm form=or */ step == 0) goto done;
  }
  {
    /* @casm loc=si */ int16_t desc = sprite_index;
    /* @casm loc=ax */ int16_t tmp = desc;
    desc <<= 1;
    desc += tmp;
    desc <<= 2;
    tmp = ((struct SpriteResource far *)((uint8_t far *)sprite_resource + desc))->descriptor0_width;
    sprite_width = tmp;
    if (/* @casm form=test */ ((uint8_t)flags & 2) != 0) {
      /* @casm form=inc */ ++tmp;
      /* @casm form=inc */ ++tmp;
      sprite_width = tmp;
    }
    desc = sprite_index;
    tmp = desc;
    desc <<= 1;
    desc += tmp;
    desc <<= 2;
    tmp = (/* @casm seg=reuse */ ((struct SpriteResource far *)((uint8_t far *)sprite_resource + desc))->descriptor0_height);
    sprite_height = tmp;
    tmp = item_count;
    /* @casm form=dec */ --tmp;
    {
      /* @casm loc=cx */ int16_t idx = tmp;
      tmp = (int16_t)((int32_t)tmp * (int32_t)item_step);
      item_position += tmp;
      item_index = idx;
    }
    /* @casm branch=short pad=nop */ goto check_loop;
  }
loop_body:
  if (item_index < 0) goto done;
  {
    /* @casm loc=ax */ int16_t y2 = row + sprite_height;
    /* @casm loc=dx */ int16_t y1 = row;
    /* @casm form=inc */ ++y1;
    /* @casm loc=bx */ int16_t x1 = item_position;
    /* @casm loc=ax */ int16_t ax_x1 = x1;
    x1 += sprite_width;
    /* @casm loc=bx form=lea */ int16_t x2 = x1 + (-1);
    if (/* @casm form=or */ mouse_in_rect_0acb(ax_x1, y1, x2, y2) != 0) {
      hit_index = item_index;
    }
  }
  item_position -= item_step;
  /* @casm form=dec */ --item_index;
check_loop:
  if (hit_index < 0) goto loop_body;
done:
  return hit_index;
}
#endif

#ifdef __CASM__
<include>../routines/render_scrollbar_list.casm</include>
<include>../routines/append_display_entry.casm</include>
#endif

/* ── shift_and_call_181F.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0101E size=24 locals="unused0, unused1, unused2, unused3" */
void shift_and_call_181F(int16_t value) {
  /* @casm wide=dx:ax */ int32_t fixed = (int32_t)value << 8;
  fixed_point_call_029a((uint16_t)fixed, (uint16_t)(fixed >> 16));
  /* @casm pad=nop */ return;
}
#endif

/* ── adjust_tile_index.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x01036 size=42 */
int16_t adjust_tile_index(int16_t tile_idx) {
  if (tile_idx == 17 || tile_idx == 9) {
    tile_idx = 8;
    /* @casm pad=nop */
    return tile_idx;
  }
  if (tile_idx >= 8) {
    tile_idx -= 15;
  }
  /* @casm pad=nop */
  return tile_idx;
}

/* ── copy_tile_16x16.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x01060 size=100 save-regs=di,si locals="uint8_t far *dest_ptr, int16_t row_gap, uint16_t surface_width, uint8_t far *src_ptr" note="Copies 16x16 tile from source to destination surface." */
void copy_tile_16x16(uint16_t src_seg, uint16_t src_off, int16_t tile_index, uint16_t gfx_struct, uint16_t gfx_x, uint16_t gfx_y) {
  /* @casm wide=stack */ uint8_t far *dest_ptr;
  /* @casm loc=stack */ int16_t row_gap;
  /* @casm loc=stack */ uint16_t surface_width;
  /* @casm wide=stack */ uint8_t far *src_ptr;
  tile_index = adjust_tile_index(tile_index);
  dest_ptr = tile_address_for_descriptor(gfx_struct, gfx_x, gfx_y);
  {
    /* @casm loc=bx */ uint16_t desc = gfx_struct;
    /* @casm loc=ax */ uint16_t stride = dos_ds_load16((uint16_t)(desc + 2));
    surface_width = stride;
    stride -= 16;
    row_gap = (int16_t)stride;
  }
  {
    /* @casm loc=ah */ uint8_t hi = (uint8_t)tile_index;
    /* @casm loc=al form=sub-zero */ uint8_t lo = 0;
    /* @casm loc=ax */ uint16_t off = casm_make16(hi, lo);
    off += src_seg;
    {
      /* @casm loc=dx */ uint16_t sseg = src_off;
      src_ptr = (uint8_t far *)dos_make_far_ptr(sseg, off);
    }
  }
  dos_push_ds();
  {
    /* @casm loc=di */ uint16_t dst_cur = dos_load_es_offset(dest_ptr);
    /* @casm loc=si */ uint16_t src_cur = dos_lds_ptr(src_ptr);
    /* @casm loc=bx */ uint16_t rows = 16;
    /* @casm loc=dx */ int16_t skip = row_gap;
row_loop:
    {
      uint32_t next = (/* @casm form=no-cld */ casm_rep_movsb(dst_cur, src_cur, 16));
      dst_cur = (uint16_t)next;
      src_cur = (uint16_t)(next >> 16);
    }
    dst_cur += (uint16_t)skip;
    /* @casm form=dec */ --rows;
    if (rows != 0) goto row_loop;
  }
  dos_pop_ds();
  /* @casm pad=nop */ return;
}
#endif

/* ── copy_tile_16x16_masked.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x010C4 size=114 save-regs=di,si locals="uint8_t far *dest_ptr, int16_t row_gap, uint16_t surface_width, uint8_t far *src_ptr" note="Copies 16x16 tile with transparency masking (skips nonzero dest pixels)." */
void copy_tile_16x16_masked(uint16_t src_seg, uint16_t src_off, int16_t tile_index, uint16_t gfx_struct, uint16_t gfx_x, uint16_t gfx_y) {
  /* @casm wide=stack */ uint8_t far *dest_ptr;
  /* @casm loc=stack */ int16_t row_gap;
  /* @casm loc=stack */ uint16_t surface_width;
  /* @casm wide=stack */ uint8_t far *src_ptr;
  tile_index = adjust_tile_index(tile_index);
  dest_ptr = tile_address_for_descriptor(gfx_struct, gfx_x, gfx_y);
  {
    /* @casm loc=bx */ uint16_t desc = gfx_struct;
    /* @casm loc=ax */ uint16_t stride = dos_ds_load16((uint16_t)(desc + 2));
    surface_width = stride;
    stride -= 16;
    row_gap = (int16_t)stride;
  }
  {
    /* @casm loc=ah */ uint8_t hi = (uint8_t)tile_index;
    /* @casm loc=al form=sub-zero */ uint8_t lo = 0;
    /* @casm loc=ax */ uint16_t off = casm_make16(hi, lo);
    off += src_seg;
    {
      /* @casm loc=dx */ uint16_t sseg = src_off;
      src_ptr = (uint8_t far *)dos_make_far_ptr(sseg, off);
    }
  }
  dos_push_ds();
  {
    /* @casm loc=di */ uint16_t dst_cur = dos_load_es_offset(dest_ptr);
    /* @casm loc=si */ uint16_t src_cur = dos_lds_ptr(src_ptr);
    /* @casm loc=bx */ uint16_t rows = 16;
    /* @casm loc=dx */ int16_t skip = row_gap;
row_loop:
    {
      /* @casm loc=cx */ uint16_t cols = 16;
col_loop:
      {
        /* @casm loc=al */ uint8_t dst_px = dos_es_load8(dst_cur);
        if (/* @casm form=or */ dst_px != 0) goto skip_pixel;
      }
      {
        uint32_t next = (/* @casm form=no-cld */ casm_movsb(dst_cur, src_cur));
        dst_cur = (uint16_t)next;
        src_cur = (uint16_t)(next >> 16);
      }
      /* @casm form=dec */ --cols;
      /* @casm loop=bottom-test */
      if (cols != 0) goto col_loop;
      /* @casm branch=short pad=nop */ goto advance_row;
skip_pixel:
      /* @casm form=inc */ ++dst_cur;
      /* @casm form=inc */ ++src_cur;
      /* @casm form=dec */ --cols;
      /* @casm loop=bottom-test */
      if (cols != 0) goto col_loop;
    }
advance_row:
    dst_cur += (uint16_t)skip;
    /* @casm form=dec */ --rows;
    if (rows != 0) goto row_loop;
  }
  dos_pop_ds();
  return;
}
#endif

/* ── copy_tile_scaled.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x01136 size=182 save-regs=di,si locals="int16_t source_row_stride, uint8_t far *dest_ptr, int16_t horizontal_inset, int16_t sample_step, int16_t destination_row_gap, uint16_t surface_width, uint16_t row_source_start, uint16_t column_count, uint16_t row_count, int16_t vertical_inset, uint8_t far *src_ptr" note="Scaled tile copy: renders 16x16 tile at reduced resolution." */
void copy_tile_scaled(uint16_t src_seg, uint16_t src_off, int16_t tile_index, uint16_t gfx_struct, int16_t gfx_x, int16_t gfx_y, int16_t scale) {
  /* @casm loc=stack */ int16_t source_row_stride;
  /* @casm wide=stack */ uint8_t far *dest_ptr;
  /* @casm loc=stack */ int16_t horizontal_inset;
  /* @casm loc=stack */ int16_t sample_step;
  /* @casm loc=stack */ int16_t destination_row_gap;
  /* @casm loc=stack */ uint16_t surface_width;
  /* @casm loc=stack */ uint16_t row_source_start;
  /* @casm loc=stack */ uint16_t column_count;
  /* @casm loc=stack */ uint16_t row_count;
  /* @casm loc=stack */ int16_t vertical_inset;
  /* @casm wide=stack */ uint8_t far *src_ptr;
  /* @casm loc=si */ int16_t si_val;
  /* @casm loc=di */ int16_t di_val;
  tile_index = adjust_tile_index(tile_index);
  {
    /* @casm loc=cl */ uint8_t shift_count = (uint8_t)scale;
    /* @casm loc=ax */ int16_t sz = 16;
    sz >>= shift_count;
    column_count = (uint16_t)sz;
    row_count = (uint16_t)sz;
    {
      /* @casm loc=dx */ int16_t step = 1;
      /* @casm loc=bx */ int16_t bx_sz;
      step <<= shift_count;
      sample_step = step;
      bx_sz = sz;
      /* @casm form=dec */ --sz;
      sz = -sz;
      gfx_y += sz;
      sz = step;
      step = bx_sz;
      bx_sz >>= 1;
      gfx_x -= bx_sz;
      si_val = sz;
      {
        /* @casm loc=bx */ uint16_t desc_bx = gfx_struct;
        /* @casm loc=ax */ uint16_t gx_ax = (uint16_t)gfx_x;
        di_val = step;
        dest_ptr = tile_address_for_descriptor(desc_bx, gx_ax, (uint16_t)gfx_y);
      }
    }
  }
  {
    /* @casm loc=bx */ uint16_t desc = gfx_struct;
    /* @casm loc=ax */ int16_t sw = (int16_t)dos_ds_load16((uint16_t)(desc + 2));
    surface_width = (uint16_t)sw;
    sw -= di_val;
    destination_row_gap = sw;
  }
  {
    /* @casm loc=cl */ uint8_t shift_count = (uint8_t)scale;
    /* @casm loc=ax */ int16_t rs = 16;
    rs <<= shift_count;
    source_row_stride = rs;
    si_val >>= 1;
    horizontal_inset = si_val;
    si_val <<= 4;
    vertical_inset = si_val;
  }
  {
    /* @casm loc=ah */ uint8_t hi = (uint8_t)tile_index;
    /* @casm loc=al form=sub-zero */ uint8_t lo = 0;
    /* @casm loc=ax */ uint16_t off = casm_make16(hi, lo);
    off += src_seg;
    {
      /* @casm loc=dx */ uint16_t sseg = src_off;
      src_ptr = (uint8_t far *)dos_make_far_ptr(sseg, off);
    }
  }
  dos_push_ds();
  {
    di_val = (int16_t)dos_load_es_offset(dest_ptr);
    si_val = (int16_t)dos_lds_ptr(src_ptr);
    si_val += horizontal_inset;
    si_val += vertical_inset;
    {
      /* @casm loc=bx */ uint16_t rows = row_count;
row_loop:
      row_source_start = (uint16_t)si_val;
      {
        /* @casm loc=cx */ uint16_t cols = column_count;
col_loop:
        {
          /* @casm loc=al */ uint8_t px = dos_ds_load8((uint16_t)si_val);
          di_val = (int16_t)(/* @casm form=no-cld */ casm_stosb((uint16_t)di_val, px));
        }
        si_val += sample_step;
        /* @casm form=dec */ --cols;
        /* @casm loop=bottom-test */
        if (cols != 0) goto col_loop;
      }
      si_val = (int16_t)row_source_start;
      si_val += source_row_stride;
      di_val += destination_row_gap;
      /* @casm form=dec */ --rows;
      if (rows != 0) goto row_loop;
    }
  }
  dos_pop_ds();
  return;
}
#endif

/* ── copy_tile_scaled_masked.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x011EC size=198 save-regs=di,si locals="int16_t source_row_stride, uint8_t far *dest_ptr, int16_t horizontal_inset, int16_t sample_step, int16_t destination_row_gap, uint16_t surface_width, uint16_t row_source_start, uint16_t column_count, uint16_t row_count, int16_t vertical_inset, uint8_t far *src_ptr" note="Scaled tile copy with transparency masking." */
void copy_tile_scaled_masked(uint16_t src_seg, uint16_t src_off, int16_t tile_index, uint16_t gfx_struct, int16_t gfx_x, int16_t gfx_y, int16_t scale) {
  /* @casm loc=stack */ int16_t source_row_stride;
  /* @casm wide=stack */ uint8_t far *dest_ptr;
  /* @casm loc=stack */ int16_t horizontal_inset;
  /* @casm loc=stack */ int16_t sample_step;
  /* @casm loc=stack */ int16_t destination_row_gap;
  /* @casm loc=stack */ uint16_t surface_width;
  /* @casm loc=stack */ uint16_t row_source_start;
  /* @casm loc=stack */ uint16_t column_count;
  /* @casm loc=stack */ uint16_t row_count;
  /* @casm loc=stack */ int16_t vertical_inset;
  /* @casm wide=stack */ uint8_t far *src_ptr;
  /* @casm loc=si */ int16_t si_val;
  /* @casm loc=di */ int16_t di_val;
  tile_index = adjust_tile_index(tile_index);
  {
    /* @casm loc=cl */ uint8_t shift_count = (uint8_t)scale;
    /* @casm loc=ax */ int16_t sz = 16;
    sz >>= shift_count;
    column_count = (uint16_t)sz;
    row_count = (uint16_t)sz;
    {
      /* @casm loc=dx */ int16_t step = 1;
      /* @casm loc=bx */ int16_t bx_sz;
      step <<= shift_count;
      sample_step = step;
      bx_sz = sz;
      /* @casm form=dec */ --sz;
      sz = -sz;
      gfx_y += sz;
      sz = step;
      step = bx_sz;
      bx_sz >>= 1;
      gfx_x -= bx_sz;
      si_val = sz;
      {
        /* @casm loc=bx */ uint16_t desc_bx = gfx_struct;
        /* @casm loc=ax */ uint16_t gx_ax = (uint16_t)gfx_x;
        di_val = step;
        dest_ptr = tile_address_for_descriptor(desc_bx, gx_ax, (uint16_t)gfx_y);
      }
    }
  }
  {
    /* @casm loc=bx */ uint16_t desc = gfx_struct;
    /* @casm loc=ax */ int16_t sw = (int16_t)dos_ds_load16((uint16_t)(desc + 2));
    surface_width = (uint16_t)sw;
    sw -= di_val;
    destination_row_gap = sw;
  }
  {
    /* @casm loc=cl */ uint8_t shift_count = (uint8_t)scale;
    /* @casm loc=ax */ int16_t rs = 16;
    rs <<= shift_count;
    source_row_stride = rs;
    si_val >>= 1;
    horizontal_inset = si_val;
    si_val <<= 4;
    vertical_inset = si_val;
  }
  {
    /* @casm loc=ah */ uint8_t hi = (uint8_t)tile_index;
    /* @casm loc=al form=sub-zero */ uint8_t lo = 0;
    /* @casm loc=ax */ uint16_t off = casm_make16(hi, lo);
    off += src_seg;
    {
      /* @casm loc=dx */ uint16_t sseg = src_off;
      src_ptr = (uint8_t far *)dos_make_far_ptr(sseg, off);
    }
  }
  dos_push_ds();
  {
    di_val = (int16_t)dos_load_es_offset(dest_ptr);
    si_val = (int16_t)dos_lds_ptr(src_ptr);
    si_val += horizontal_inset;
    si_val += vertical_inset;
    {
      /* @casm loc=bx */ uint16_t rows = row_count;
row_loop:
      row_source_start = (uint16_t)si_val;
      {
        /* @casm loc=cx */ uint16_t cols = column_count;
col_loop:
        {
          /* @casm loc=al */ uint8_t dst_px = dos_es_load8((uint16_t)di_val);
          if (/* @casm form=or */ dst_px != 0) goto skip_pixel;
        }
        {
          /* @casm loc=al */ uint8_t px = dos_ds_load8((uint16_t)si_val);
          di_val = (int16_t)(/* @casm form=no-cld */ casm_stosb((uint16_t)di_val, px));
        }
        si_val += sample_step;
        /* @casm form=dec */ --cols;
        /* @casm loop=bottom-test */
        if (cols != 0) goto col_loop;
        /* @casm branch=short */ goto next_row;
skip_pixel:
        /* @casm form=inc */ ++si_val;
        si_val += sample_step;
        /* @casm form=dec */ --cols;
        /* @casm loop=bottom-test */
        if (cols != 0) goto col_loop;
      }
next_row:
      si_val = (int16_t)row_source_start;
      si_val += source_row_stride;
      di_val += destination_row_gap;
      /* @casm form=dec */ --rows;
      if (rows != 0) goto row_loop;
    }
  }
  dos_pop_ds();
  /* @casm pad=nop */ return;
}
#endif

#ifdef __CASM__
<data>
  <name>cargo_type_jump_dispatch</name>
  <addr>0x012B2</addr>
  <size>94</size>
  <note>Jump table dispatch: maps cargo types 0x13-0x1C to dx values, returns in ax</note>
    mov.r cx, ax                                         ; 0x012B2
    sub ax, 0x0013                                       ; 0x012B4
    cmp ax, 0x0009                                       ; 0x012B7
    ja 0x12D8                                            ; 0x012BA
    shl ax, 1                                            ; 0x012BC
    xchg ax, bx                                          ; 0x012BE
    jmp word [cs:bx+word 0x0014]                         ; 0x012BF
    xor byte [bx+si], al                                 ; 0x012C4
    add byte [ss:si], bh                                 ; 0x012C6
    add byte [bp+si+byte 0x00], al                       ; 0x012C9
    sub byte [bx+si], al                                 ; 0x012CC
    dec ax                                               ; 0x012CE
    add byte [bp+byte 0x00], cl                          ; 0x012CF
    push sp                                              ; 0x012D2
    add byte [bp+si+byte 0x00], bl                       ; 0x012D3
    xor byte [bx+si], al                                 ; 0x012D6
    mov.r dx, cx                                         ; 0x012D8
    add dx, byte 82                                      ; 0x012DA
    jmp short 0x130D                                     ; 0x012DD
    nop                                                  ; 0x012DF
    mov dx, 0x0065                                       ; 0x012E0
    jmp short 0x130D                                     ; 0x012E3
    nop                                                  ; 0x012E5
    mov dx, 0x003B                                       ; 0x012E6
    jmp short 0x130D                                     ; 0x012E9
    nop                                                  ; 0x012EB
    mov dx, 0x003C                                       ; 0x012EC
    mov.r ax, dx                                         ; 0x012EF
    retf                                                 ; 0x012F1
    mov dx, 0x003D                                       ; 0x012F2
    mov.r ax, dx                                         ; 0x012F5
    retf                                                 ; 0x012F7
    mov dx, 0x003E                                       ; 0x012F8
    mov.r ax, dx                                         ; 0x012FB
    retf                                                 ; 0x012FD
    mov dx, 0x006B                                       ; 0x012FE
    mov.r ax, dx                                         ; 0x01301
    retf                                                 ; 0x01303
    mov dx, 0x006C                                       ; 0x01304
    mov.r ax, dx                                         ; 0x01307
    retf                                                 ; 0x01309
    mov dx, 0x0043                                       ; 0x0130A
    mov.r ax, dx                                         ; 0x0130D
    retf                                                 ; 0x0130F
</data>
<include>../routines/get_unit_cargo_sprite.casm</include>
#endif

/* ── find_ship_unit_sprite.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x013BE seg=0x0000 size=78 reg-args="ax, dx, bx" spill-args="out_unit, default_unit" save-regs="di, si" locals=2 note="Finds ship unit (type 0x0D..0x12) at tile and returns its cargo sprite. Register calling convention." */
int16_t find_ship_unit_sprite(int16_t default_unit, int16_t search_flag, int16_t *out_unit) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=ax */ int16_t first_unit = default_unit;
  /* @casm loc=si */ int16_t unit;
  /* @casm loc=di */ int16_t selected;
  /* @casm loc=al */ uint8_t unit_type;
  /* @casm loc=ax */ int16_t sprite_unit;
  if (/* @casm form=or */ search_flag == 0) goto use_default;
  selected = -1;
  unit = find_ship_chain_tail_entry(first_unit);
scan:
  if (/* @casm form=or */ unit < 0) goto search_done;
  unit_type = Unit[unit].type;
  if (unit_type < 13) goto next_unit;
  if (unit_type > 18) goto next_unit;
  selected = unit;
next_unit:
  unit = ship_previous_link(unit);
  if (/* @casm form=or */ selected < 0) goto scan;
search_done:
  if (/* @casm form=or */ selected >= 0) goto found;
use_default:
  selected = default_unit;
found:
  sprite_unit = selected;
  *out_unit = sprite_unit;
  return get_unit_cargo_sprite(sprite_unit);
}
#endif

#ifdef __CASM__
<include>../routines/render_unit_tile_parts.casm</include>
#endif

/* ── render_unit_tile.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0146A seg=0x0000 size=1494 cc=far-callee reg-args=bx,dx,ax spill-args=sprite_x,render_flags,unit_ref save-regs=di,si locals="uint8_t badge_slot[2], int16_t slot_04, int16_t slot_06, int16_t slot_08, int16_t slot_0a, int16_t slot_0c, int16_t slot_0e, uint8_t fill_color @bp-0x0F, uint8_t fill_padding @bp-0x10, int16_t slot_12, int16_t slot_14, int16_t slot_16, int16_t slot_18, int16_t slot_1a, int16_t slot_1c, int16_t slot_1e, uint8_t badge_color @bp-0x1F, uint8_t badge_padding @bp-0x20, int16_t slot_22, int16_t slot_24, int16_t slot_26, int16_t slot_28, int16_t slot_2a, int16_t slot_2c, int16_t slot_2e, int16_t slot_30, uint8_t badge_text[2], int16_t scaled_rect[6], int16_t slot_40, uint16_t slot_42, uint16_t slot_44, int16_t slot_46" note="Renders unit tile: sprite + health bar + nation badge + cargo icon." */
void render_unit_tile(int16_t sprite_x, int16_t render_flags, int16_t unit_ref, int16_t scale_pct, int16_t surface_width, int16_t y_pos) {
  uint8_t badge_slot[2];
  /* @casm loc=stack */ int16_t slot_04;
  /* @casm loc=stack */ int16_t slot_06;
  /* @casm loc=stack */ int16_t slot_08;
  /* @casm loc=stack */ int16_t slot_0a;
  /* @casm loc=stack */ int16_t slot_0c;
  /* @casm loc=stack */ int16_t slot_0e;
  /* @casm loc=stack */ uint8_t fill_color;
  /* @casm loc=stack */ int16_t slot_12;
  /* @casm loc=stack */ int16_t slot_14;
  /* @casm loc=stack */ int16_t slot_16;
  /* @casm loc=stack */ int16_t slot_18;
  /* @casm loc=stack */ int16_t slot_1a;
  /* @casm loc=stack */ int16_t slot_1c;
  /* @casm loc=stack */ int16_t slot_1e;
  /* @casm loc=stack */ uint8_t badge_color;
  /* @casm loc=stack */ int16_t slot_22;
  /* @casm loc=stack */ int16_t slot_24;
  /* @casm loc=stack */ int16_t slot_26;
  /* @casm loc=stack */ int16_t slot_28;
  /* @casm loc=stack */ int16_t slot_2a;
  uint8_t badge_text[2];
  int16_t scaled_rect[6];
  /* @casm loc=stack */ int16_t slot_40;
  /* @casm loc=stack */ uint16_t slot_42;
  /* @casm loc=stack */ uint16_t slot_44;
  /* @casm loc=stack */ int16_t slot_46;
  /* @casm loc=ax */ int16_t live_unit = unit_ref;
  /* @casm loc=si */ int16_t si_val = live_unit;
  /* @casm loc=di */ int16_t di_val;
  slot_1e = 0;
  render_flags &= (int16_t)0xFFDF;
  slot_0c = (/* @casm order=rtl */ find_ship_unit_sprite(
    live_unit,
    render_flags & 64,
    &slot_2a
  ));
  if (((uint8_t)render_flags & 0x80) == 0) goto stack_zero;
  if (/* @casm form=or */ ship_previous_link(find_ship_chain_tail_entry(si_val)) < 0) goto stack_zero;
  slot_1c = 1;
  /* @casm branch=short pad=nop */ goto stack_done;
stack_zero:
  slot_1c = 0;
stack_done:
  slot_12 = 0;
  {
    /* @casm loc=bx form=imul */ int16_t uoff = slot_2a * 28;
    slot_40 = uoff;
    {
      /* @casm loc=al */ uint8_t ut8 = ((uint8_t *)Unit + uoff)[2];
      /* @casm loc=cl form=wide-copy */ uint8_t ut_cl = ut8;
      /* @casm loc=ax */ uint16_t ut_ax = ut8;
      si_val = (int16_t)ut_ax;
      /* @casm branch=near */
      if (ut_cl < 13) goto unit_non_ship;
      /* @casm branch=near */
      if ((uint8_t)ut_ax > 18) goto unit_non_ship;
    }
    /* @casm branch=near */
    if (si_val == 15) goto unit_simple_badge;
    /* @casm branch=near */
    if (si_val == 16) goto unit_simple_badge;
    /* @casm branch=near */
    if (si_val == 17) goto unit_simple_badge;
    /* @casm branch=near */
    if (si_val == 18) goto unit_simple_badge;
unit_full_badge:
    slot_12 = 3;
unit_owner_badge:
    {
      /* @casm loc=bx */ int16_t uoff2 = slot_40;
      /* @casm loc=ax */ uint16_t nat_ax = (uint16_t)(((uint8_t *)Unit + uoff2)[3]) & 0x000F;
      di_val = (int16_t)nat_ax;
      {
        /* @casm loc=cx */ uint16_t orders = ((uint8_t *)Unit + uoff2)[8];
        slot_0a = (int16_t)orders;
      }
      if ((int16_t)nat_ax >= 4) {
        slot_0a = 0;
      }
    }
    {
      /* @casm loc=bx */ int16_t ord = slot_0a;
      badge_slot[1] = unit_badge_order_chars[ord];
      ord = slot_40;
      if (((uint8_t *)Unit + ord)[2] < 13) goto loc_1559;
      if (((uint8_t *)Unit + ord)[2] > 18) goto loc_1559;
      if (/* @casm form=dir-rm */ unit_render_view_nation == di_val) goto loc_1559;
      badge_slot[1] = (uint8_t)(((uint8_t *)Unit + ord)[12] + 48);
      if (si_val != 16) goto loc_1559;
      if (unit_render_show_all != 0) goto loc_1559;
      slot_1e = 1;
      badge_slot[1] = 'X';
    }
loc_1559:
    if (di_val >= 4) goto loc_158a;
    if (di_val >= 4) goto loc_156a;
    {
      /* @casm loc=bx form=imul */ int16_t poff = di_val * 52;
      if (unit_render_player_control[poff] == 0) goto loc_158a;
    }
loc_156a:
    if ((unit_render_game_options_high & 32) == 0) goto loc_158a;
    if ((unit_render_display_flags & 8) == 0) goto loc_158a;
    {
      /* @casm loc=bx */ int16_t uoff3 = slot_40;
      uint8_t cargo_letter = ((uint8_t *)Unit + uoff3)[7];
      badge_slot[1] = cargo_letter;
      if (cargo_letter < 128) goto loc_158a;
      badge_slot[1] = 'E';
    }
loc_158a:
    {
      /* @casm loc=al */ uint8_t col;
      if (di_val >= 4) goto loc_1600;
      col = colony_render_nation_colors[di_val];
      /* @casm branch=short pad=nop */ goto wave2_1604;
unit_simple_badge:
      slot_12 = 1;
      /* @casm branch=near */ goto unit_owner_badge;
unit_non_ship:
      /* @casm branch=near */
      if (si_val == 21) goto unit_full_badge;
      /* @casm branch=near */
      if (si_val == 22) goto unit_full_badge;
      /* @casm branch=near */
      if (si_val == 5) goto unit_full_badge;
      /* @casm branch=near */
      if (si_val == 4) goto unit_full_badge;
      /* @casm branch=near */
      if (si_val == 7) goto unit_full_badge;
      /* @casm branch=near */
      if (si_val == 8) goto unit_full_badge;
      if (si_val == 12) goto unit_wagon_badge;
      if (si_val == 10) goto unit_wagon_badge;
      if (si_val == 11) goto unit_wagon_badge;
      /* @casm branch=near */ goto unit_owner_badge;
unit_wagon_badge:
      slot_12 = 2;
      /* @casm branch=near */
      if (si_val != 11) goto unit_owner_badge;
      /* @casm branch=near */
      if ((((uint8_t *)Unit + uoff)[4] & 128) == 0) goto unit_owner_badge;
      slot_12 = 4;
      /* @casm branch=near pad=nop */ goto unit_owner_badge;
loc_1600:
      col = colony_render_nation_colors[di_val];
wave2_1604:
      badge_color = col;
      slot_28 = di_val;
      fill_color = col;
    }
  }
  if (slot_1e != 0) {
    fill_color = 0;
  }
  {
    /* @casm loc=bx */ int16_t uoff = slot_40;
    if ((((uint8_t *)Unit + uoff)[4] & 128) == 0) goto loc_1630;
    if (((uint8_t *)Unit + uoff)[2] == 11) goto loc_1630;
    slot_18 = 1;
    /* @casm branch=short pad=nop */ goto after_dmg_flag;
loc_1630:
    slot_18 = 0;
after_dmg_flag:
    if (slot_18 == 0) goto loc_168c;
    {
      /* @casm loc=bx */ uint16_t ut = ((uint8_t *)Unit + uoff)[2];
      /* @casm loc=ax */ uint16_t kind = ut;
      ut <<= 1;
      ut += kind;
      ut <<= 1;
      ut += kind;
      ut <<= 1;
      {
        /* @casm loc=ax */ uint16_t def_val = fp_type_defense[ut];
        si_val = (int16_t)def_val;
      }
      uoff = slot_40;
      {
        /* @casm loc=al */ uint8_t dmg = ((uint8_t *)Unit + uoff)[22];
        si_val -= (int16_t)(uint16_t)dmg;
      }
      if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d_u8(
        ((uint8_t *)Unit + uoff)[0],
        ((uint8_t *)Unit + uoff)[1]
      )) != 0) {
        /* @casm loc=ax form=lea */ int16_t half = si_val + 1;
        half >>= 1;
        si_val = half;
      }
      if (si_val >= 10) goto loc_1688;
      {
        /* @casm loc=ax form=lea */ int16_t health_digit = si_val + 48;
        badge_slot[1] = (uint8_t)health_digit;
        /* @casm branch=short */ goto loc_168c;
      }
loc_1688:
      badge_slot[1] = '+';
    }
  }
loc_168c:
  si_val = scale_pct;
  badge_text[0] = badge_slot[1];
  badge_text[1] = 0;
  {
    /* @casm loc=ax */ int16_t w = (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width_far(
      0, badge_text, normal_font_offset, normal_font_segment
    ));
    w += 3;
    slot_22 = w;
  }
  {
    /* @casm loc=ax */ int16_t fh = (int16_t)(/* @casm seg=es */ *tribe_render_normal_font_ptr);
    fh += 3;
    slot_24 = fh;
  }
  {
    /* @casm loc=bx */ uint16_t sidx = (uint16_t)slot_0c;
    /* @casm loc=ax */ uint16_t sbase = sidx;
    sidx <<= 1;
    sidx += sbase;
    sidx <<= 2;
    sidx += tile_parts_resource_offset;
    dos_set_es(tile_parts_resource_segment);
    slot_44 = sidx;
    slot_42 = dos_get_es();
    slot_26 = (int16_t)dos_es_load16((uint16_t)(sidx + 62));
    {
      /* @casm loc=ax */ int16_t h;
      if (si_val != 100) goto do_scale;
      {
        /* @casm loc=ax */ int16_t wsum = slot_22 + slot_26;
        slot_08 = wsum;
      }
      h = (int16_t)dos_es_load16((uint16_t)(sidx + 64));
      /* @casm branch=short pad=nop */ goto store_h;
do_scale:
      (/* @casm order=rtl */ scale_sprite_entry_call(
        slot_0c, sprite_x, y_pos,
        (uint8_t far *)scaled_rect, si_val,
        tile_parts_resource_offset, dos_get_es()
      ));
      slot_08 = scaled_rect[4];
      h = scaled_rect[5];
store_h:
      slot_1a = h;
    }
  }
  {
    /* @casm loc=dx */ int16_t draw_x = sprite_x;
    {
      /* @casm loc=ax */ int16_t bw = slot_08;
      if (surface_width > bw) {
        /* @casm loc=ax */ int16_t gap = surface_width - slot_08;
        gap >>= 1;
        draw_x += gap;
      }
    }
    /* @casm branch=near */
    if (si_val == 100) goto unit_full_scale;
    {
      /* @casm loc=ax */ int16_t sp = si_val;
      sp -= 25;
      if (sp == 0) goto scale_25;
      sp -= 25;
      if (sp == 0) goto scale_50;
      *(int16_t *)badge_slot = sprite_x;
      {
        /* @casm loc=ax */ int16_t by = y_pos;
set_small_badge:
        slot_06 = by;
        {
          /* @casm loc=ax */ int16_t bsz = 2;
          slot_22 = bsz;
          slot_24 = bsz;
        }
        /* @casm branch=short pad=nop */ goto draw_small_badge;
scale_25:
        *(int16_t *)badge_slot = (/* @casm form=inc */ sprite_x + 1);
        by = (/* @casm form=inc */ y_pos + 1);
        /* @casm branch=short pad=nop */ goto set_small_badge;
      }
scale_50:
      slot_0e = draw_x;
      *(int16_t *)badge_slot = sprite_x + 5;
      {
        /* @casm loc=ax */ int16_t by5 = y_pos + 5;
        slot_06 = by5;
      }
      {
        /* @casm loc=ax */ int16_t bsz = 2;
        slot_22 = bsz;
        slot_24 = bsz;
      }
      di_val = draw_x;
      {
        /* @casm loc=dx */ int16_t sx_dx;
        (/* @casm form=lea order=rtl */ draw_sprite_scaled_ptr(
          slot_0c,
          ((sx_dx = slot_08), (sx_dx >>= 1), (sx_dx += di_val), sx_dx),
          &screen_height,
          si_val,
          (/* @casm form=dec */ (y_pos + slot_1a) - 1),
          tile_parts_resource_offset,
          tile_parts_resource_segment
        ));
      }
draw_small_badge:
      (/* @casm order=rtl */ fill_rect_solid_u8color(
        *(int16_t *)badge_slot, slot_06, 2, fill_color, 2,
        screen_height, screen_width, back_buffer_offset, back_buffer_segment
      ));
      return;
    }
unit_full_scale:
    slot_0e = draw_x;
    di_val = draw_x;
    {
      /* @casm loc=al */ uint8_t rf = (uint8_t)render_flags;
      rf &= 0x20;
      if (rf != 0) {
        /* @casm loc=ax */ int16_t bsz = 4;
        slot_22 = bsz;
        slot_24 = bsz;
      }
    }
    {
      /* @casm loc=cx */ int16_t sw = slot_26;
      slot_04 = di_val;
      draw_x += sw;
      {
        /* @casm loc=ax */ int16_t extent = slot_22 + sw;
        slot_46 = extent;
        if (extent > 16) {
          extent -= 16;
          draw_x -= extent;
        }
      }
    }
    {
      /* @casm loc=ax */ int16_t mode = slot_12;
      /* @casm form=dec */ --mode;
      if (mode == 0) goto mode_1;
      /* @casm form=dec */ --mode;
      if (mode == 0) goto mode_24;
      /* @casm form=dec */ --mode;
      if (mode == 0) goto mode_3;
      /* @casm form=dec */ --mode;
      if (mode == 0) goto mode_24;
      {
        /* @casm loc=ax */ int16_t bx0 = draw_x;
        /* @casm form=dec */ --bx0;
        /* @casm form=dec */ --bx0;
        slot_14 = bx0;
        {
          /* @casm loc=ax */ int16_t by0 = y_pos - slot_24 + slot_1a;
          slot_06 = by0;
          /* @casm form=dec */ --by0;
          /* @casm form=dec */ --by0;
set_mode01_y:
          slot_16 = by0;
          slot_12 = 0;
set_badge_x:
          *(int16_t *)badge_slot = draw_x;
          /* @casm branch=short */ goto unit_draw_overlay;
mode_1:
          bx0 = draw_x;
          /* @casm form=dec */ --bx0;
          /* @casm form=dec */ --bx0;
          slot_14 = bx0;
          by0 = y_pos;
          slot_06 = by0;
          /* @casm form=inc */ ++by0;
          /* @casm form=inc */ ++by0;
          /* @casm branch=short pad=nop */ goto set_mode01_y;
        }
      }
mode_24:
      draw_x = slot_0e;
      {
        /* @casm loc=ax */ int16_t half_b = slot_22;
        half_b >>= 1;
        draw_x -= half_b;
        draw_x += 9;
      }
      {
        /* @casm loc=bx */ int16_t by_bx = y_pos;
        if (slot_12 == 4) {
          /* @casm form=inc */ ++by_bx;
          /* @casm form=inc */ ++by_bx;
        }
        {
          /* @casm loc=ax */ int16_t bx0 = draw_x;
          /* @casm form=dec */ --bx0;
          /* @casm form=dec */ --bx0;
          slot_14 = bx0;
        }
        {
          /* @casm loc=ax form=lea */ int16_t right_edge = by_bx + 2;
          slot_16 = right_edge;
        }
        slot_12 = 1;
        slot_06 = by_bx;
        /* @casm branch=short pad=nop */ goto set_badge_x;
      }
mode_3:
      draw_x = slot_0e;
      *(int16_t *)badge_slot = draw_x;
      {
        /* @casm loc=ax */ int16_t by0 = y_pos;
        slot_06 = by0;
        {
          /* @casm loc=bx */ int16_t rx = draw_x;
          /* @casm form=inc */ ++draw_x;
          /* @casm form=inc */ ++draw_x;
          slot_14 = draw_x;
          /* @casm form=inc */ ++by0;
          /* @casm form=inc */ ++by0;
          slot_16 = by0;
          slot_12 = 1;
          rx += slot_22;
          slot_04 = rx;
        }
        {
          /* @casm loc=ax */ int16_t ext = slot_46;
          /* @casm form=inc */ ++ext;
          /* @casm form=inc */ ++ext;
          if (ext > 16) {
            slot_04 -= slot_46 - 14;
          }
        }
      }
    }
  }
unit_draw_overlay:
  if (slot_12 != 0) {
    /* @casm loc=ax */ uint16_t sp_ax = (uint16_t)slot_0c;
    (/* @casm order=rtl */ render_unit_tile_parts(
      (uint16_t)slot_04, (uint16_t)y_pos, sp_ax, 1
    ));
  }
  if (slot_1c != 0) {
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      slot_14, slot_16, slot_22, 0, slot_24,
      screen_height, screen_width, back_buffer_offset, back_buffer_segment
    ));
    {
      /* @casm loc=ax */ int16_t bx_x = (/* @casm form=inc */ slot_14 + 1);
      /* @casm loc=bx */ int16_t bw_bx = slot_22;
      /* @casm form=dec */ --bw_bx;
      /* @casm form=dec */ --bw_bx;
      (/* @casm order=rtl stage=after-push */ fill_rect_solid_u8color(
        bx_x,
        (/* @casm form=inc */ slot_16 + 1),
        bw_bx, fill_color,
        (/* @casm form=dec */ (/* @casm form=dec */ slot_24 - 1) - 1),
        screen_height, screen_width, back_buffer_offset, back_buffer_segment
      ));
    }
  }
  (/* @casm order=rtl */ fill_rect_solid_u8color(
    *(int16_t *)badge_slot, slot_06, slot_22, 0, slot_24,
    screen_height, screen_width, back_buffer_offset, back_buffer_segment
  ));
  {
    /* @casm loc=ax */ int16_t bx_x = (/* @casm form=inc */ *(int16_t *)badge_slot + 1);
    /* @casm loc=bx */ int16_t bw_bx = slot_22;
    /* @casm form=dec */ --bw_bx;
    /* @casm form=dec */ --bw_bx;
    (/* @casm order=rtl stage=after-push */ fill_rect_solid_u8color(
      bx_x,
      (/* @casm form=inc */ slot_06 + 1),
      bw_bx, fill_color,
      (/* @casm form=dec */ (/* @casm form=dec */ slot_24 - 1) - 1),
      screen_height, screen_width, back_buffer_offset, back_buffer_segment
    ));
  }
  if (slot_12 == 0) {
    /* @casm loc=ax */ uint16_t sp_ax = (uint16_t)slot_0c;
    (/* @casm order=rtl */ render_unit_tile_parts(
      (uint16_t)slot_04, (uint16_t)y_pos, sp_ax, 1
    ));
  }
  {
    /* @casm loc=ax */ uint16_t sp_ax = (uint16_t)slot_0c;
    (/* @casm order=rtl */ render_unit_tile_parts(
      (uint16_t)slot_04, (uint16_t)y_pos, sp_ax, 2
    ));
  }
  {
    /* @casm loc=al */ uint8_t rf = (uint8_t)render_flags;
    rf &= 0x20;
    if (rf == 0) {
      if (slot_0a == 1) goto loc_19aa;
      if (slot_0a == 6) goto loc_19aa;
      badge_color = 0;
      /* @casm branch=short pad=nop2 */ goto wave2_19ba;
loc_19aa:
      if (slot_28 < 4) {
        badge_color -= 8;
      } else {
        badge_color = 8;
      }
wave2_19ba:
      if (slot_1e != 0) {
        badge_color = 15;
      }
      if (slot_18 != 0) {
        /* @casm loc=al */ uint8_t dc;
        if (slot_28 == 2) {
          dc = 12;
        } else {
          dc = 15;
        }
        badge_color = dc;
      }
      {
        /* @casm loc=ax */ uint16_t bc16 = (uint16_t)badge_color;
        /* @casm loc=dx */ uint16_t bc_dx = bc16;
        /* @casm loc=bx */ uint16_t bc_bx = bc_dx;
        (/* @casm stage=after-push */ set_font_colors(
          (uint16_t)0xFFFF, bc_dx, bc_bx, bc16
        ));
      }
      (/* @casm form=lea order=rtl */ render_font_string_ptr(
        (/* @casm form=inc */ (/* @casm form=inc */ *(int16_t *)badge_slot + 1) + 1),
        (/* @casm form=inc */ (/* @casm form=inc */ slot_06 + 1) + 1),
        &screen_height,
        0, badge_text, normal_font_offset, normal_font_segment
      ));
    }
  }
  if (slot_18 != 0 && scale_pct == 100) {
    (/* @casm form=lea order=rtl */ draw_sprite_clipped_call(
      (uint16_t)(slot_04 + 4),
      56,
      &screen_height,
      (uint16_t)(y_pos + 4),
      tile_parts_resource_offset,
      tile_parts_resource_segment
    ));
  }
  return;
}
#endif

/* ── render_tribe_tile.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x01A40 seg=0x0000 size=1236 cc=far-callee reg-args=bx,dx,ax spill-args=tile_y,tile_x,tribe_index save-regs=di,si locals="int16_t slot_02, int16_t slot_04, int16_t slot_06, uint8_t badge_color @bp-0x08, uint8_t inner_color @bp-0x07, int16_t tile_span, int16_t tribe_nation, int16_t mission_flag, uint8_t text_buf[80], int16_t tribe_off" note="Renders a tribe settlement on a map tile with building sprites and population display." */
void render_tribe_tile(int16_t tile_y, int16_t tile_x, int16_t tribe_index, int16_t scale_pct, int16_t surface_height, int16_t surface_stride, int16_t surface_offset, int16_t surface_segment) {
  /* @casm loc=stack */ int16_t slot_02;
  /* @casm loc=stack */ int16_t slot_04;
  /* @casm loc=stack */ int16_t slot_06;
  /* @casm loc=stack */ uint8_t badge_color;
  /* @casm loc=stack */ uint8_t inner_color;
  /* @casm loc=stack */ int16_t tile_span;
  /* @casm loc=stack */ int16_t tribe_nation;
  /* @casm loc=stack */ int16_t mission_flag;
  uint8_t text_buf[80];
  /* @casm loc=stack */ int16_t tribe_off;
  /* @casm loc=ax */ int16_t live_tribe = tribe_index;
  /* @casm loc=si */ int16_t tech_or_coord;
  /* @casm loc=di */ int16_t level_or_coord;
  {
    /* @casm loc=bx form=imul */ int16_t toff = live_tribe * 18;
    tribe_off = toff;
    {
      /* @casm loc=ax */ int16_t nation = (int16_t)((uint8_t *)tribe_array + toff)[2] - 4;
      tribe_nation = nation;
      {
        /* @casm loc=bx form=imul */ int16_t tboff = nation * 78;
        /* @casm loc=ax */ uint16_t tech = colony_ship_type[tboff];
        tech_or_coord = (int16_t)tech;
      }
    }
  }
  if (scale_pct < 100) {
    /* @casm loc=cl */ uint8_t zshift = (uint8_t)viewport_cursor_zoom;
    /* @casm loc=ax */ int16_t adj = 2;
    adj >>= zshift;
    tile_x -= adj;
    tile_span = tribe_render_tile_width;
  } else {
    tile_span = 16;
  }
  {
    /* @casm loc=ax */ int16_t sy = tile_y + tile_span;
    /* @casm form=dec */ --sy;
    slot_02 = sy;
    {
      /* @casm loc=dx */ int16_t sx;
      (/* @casm order=rtl */ draw_sprite_scaled(
        (tech_or_coord <= 3 ? tech_or_coord : 3) + 11,
        ((sx = (tile_span >> 1) + tile_x), (slot_04 = sx), sx),
        (uint16_t)&surface_height,
        scale_pct, sy,
        tile_parts_resource_offset, tile_parts_resource_segment
      ));
    }
  }
  {
    /* @casm loc=bx */ int16_t tn = tribe_nation;
    /* @casm loc=al */ uint8_t bc = tribe_render_colors[tn];
    badge_color = bc;
    /* @casm branch=near */
    if (scale_pct != 100) goto half_scale;
    if (/* @casm form=or */ tech_or_coord == 0) {
      {
        /* @casm loc=dx */ int16_t y1;
        (/* @casm order=rtl */ fill_rect_solid_u8color(
          tile_x + 3,
          (tech_or_coord = (y1 = tile_y + 4)),
          1, bc, 1,
          surface_height, surface_stride, surface_offset, surface_segment
        ));
      }
      (/* @casm order=rtl */ fill_rect_solid_u8color(
        tile_x + 12, tech_or_coord, 1, badge_color, 1,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
      (/* @casm form=shared-call order=rtl */ fill_rect_solid_u8color(
        tile_x + 9, tile_y + 6, 1, badge_color, 1,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
      /* @casm branch=near */ goto sprite_overlay;
    }
    /* @casm form=dec */ --tech_or_coord;
    if (tech_or_coord != 0) {
      /* @casm branch=near */ goto sprite_overlay;
    }
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      tile_x + 4, tile_y + 9, 2, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
    (/* @casm form=shared-call order=rtl */ fill_rect_solid_u8color(
      tile_x + 9, tile_y + 11, 3, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
    /* @casm branch=near */ goto sprite_overlay;
  }
half_scale:
  /* @casm branch=near */
  if (scale_pct != 50) goto sprite_overlay;
  if (/* @casm form=or */ tech_or_coord == 0) {
    {
      /* @casm loc=dx */ int16_t y1;
      (/* @casm order=rtl */ fill_rect_solid_u8color(
        (/* @casm form=inc */ (/* @casm form=inc */ tile_x + 1) + 1),
        (tech_or_coord = (y1 = (/* @casm form=inc */ (/* @casm form=inc */ tile_y + 1) + 1))),
        1, badge_color, 1,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
    }
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      tile_x + 6, tech_or_coord, 1, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
    (/* @casm form=shared-call pad=nop order=rtl */ fill_rect_solid_u8color(
      tile_x + 5, tile_y + 3, 1, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
    goto sprite_overlay;
  }
  /* @casm form=dec */ --tech_or_coord;
  if (tech_or_coord == 0) {
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      (/* @casm form=inc */ (/* @casm form=inc */ tile_x + 1) + 1),
      tile_y + 4, 1, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
    (/* @casm form=shared-call-anchor order=rtl */ fill_rect_solid_u8color(
      tile_x + 5, tile_y + 5, 1, badge_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
sprite_overlay:
  {
    /* @casm loc=bx */ int16_t toff = tribe_off;
    if ((((uint8_t *)tribe_array + toff)[3] & 4) != 0) {
      /* @casm loc=ax */ int16_t sp18;
      (/* @casm stage=after-push */ draw_sprite_scaled(
        ((sp18 = 18), sp18), slot_04, (uint16_t)&surface_height,
        scale_pct, slot_02,
        tile_parts_resource_offset, tile_parts_resource_segment
      ));
    }
  }
  /* @casm branch=near */
  if (scale_pct != 100) goto small_scale;
  {
    /* @casm loc=ax */ int16_t x0 = tile_x + 6;
    slot_02 = x0;
  }
  tech_or_coord = (/* @casm order=rtl */ tribe_query_mission_0316(tribe_index, &mission_flag));
  slot_06 = mission_flag;
  /* @casm branch=near */
  if (/* @casm form=or */ tech_or_coord < 0) goto tribe_status;
  if (/* @casm form=dir-rm */ tribe_render_view_nation != tech_or_coord) goto other_nation;
  {
    {
      /* @casm loc=bx */ uint16_t row = (uint16_t)tribe_index;
      /* @casm loc=ax */ uint16_t row_base = row;
      row <<= 3;
      row += row_base;
      row += (uint16_t)tech_or_coord;
      row <<= 1;
      level_or_coord = *(int16_t *)((uint8_t *)tribe_array + row + 10);
      if (/* @casm form=or */ level_or_coord < 0) {
        /* @casm form=sub-zero */ level_or_coord = 0;
      }
      *(int16_t *)((uint8_t *)tribe_array + row + 10) = level_or_coord;
    }
    level_or_coord >>= 5;
    if (level_or_coord > 3) level_or_coord = 3;
    if ((int16_t)(/* @casm order=rtl */ get_2d_table_word(tribe_nation, tech_or_coord)) >= 75) {
      level_or_coord = 3;
    }
    {
      /* @casm loc=ax */ int16_t lv = level_or_coord;
      if (/* @casm form=or */ lv == 0) goto b_10;
      /* @casm form=dec */ --lv;
      if (lv == 0) goto b_11;
      /* @casm form=dec */ --lv;
      if (lv == 0) goto b_14;
      badge_color = 12;
      /* @casm branch=short pad=nop */ goto have_badge;
b_10:
      badge_color = 10;
      /* @casm branch=short */ goto have_badge;
b_11:
      badge_color = 11;
      /* @casm branch=short */ goto have_badge;
b_14:
      badge_color = 14;
    }
have_badge:
    inner_color = 0;
    /* @casm branch=short */ goto have_mission_colors;
  }
other_nation:
  slot_06 = 1;
  {
    uint8_t nc = colony_render_nation_colors[tech_or_coord];
    badge_color = nc;
    inner_color = nc;
  }
have_mission_colors:
  /* @casm branch=near */
  if (slot_06 < 0) goto status_next;
  {
    /* @casm loc=ax */ int16_t y0 = tile_y + 4;
    slot_04 = y0;
  }
badge_loop:
  if (slot_06 <= 2) {
    badge_color -= 8;
  }
  (/* @casm order=rtl */ fill_rect_solid_u8color(
    slot_02, slot_04, 3, inner_color, 7,
    surface_height, surface_stride, surface_offset, surface_segment
  ));
  {
    /* @casm loc=ax */ int16_t bx_x;
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      (tech_or_coord = (bx_x = (/* @casm form=inc */ slot_02 + 1))),
      (/* @casm form=inc */ slot_04 + 1),
      1, badge_color, 5,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
  {
    /* @casm loc=ax */ int16_t x_ax;
    (/* @casm stage=after-push */ fill_rect_solid_u8color(
      ((x_ax = tech_or_coord), x_ax), slot_04 + 4, 1, inner_color, 1,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
  /* @casm form=imm8 */ slot_02 += 2;
  /* @casm branch=short */
  if ((/* @casm form=imm8 */ slot_06 -= 4) >= 0) goto badge_loop;
status_next:
  /* @casm form=imm8 */ slot_02 += 2;
tribe_status:
  {
    /* @casm loc=bx */ int16_t toff = tribe_off;
    /* @casm branch=near */
    if ((int8_t)((uint8_t *)tribe_array + toff)[5] < 0) goto display_flags;
    {
      /* @casm loc=ax */ int16_t m = (int8_t)((uint8_t *)tribe_array + toff)[5];
      /* @casm loc=bx */ uint16_t mb = (uint16_t)m;
      /* @casm loc=cx */ uint16_t mc = (uint16_t)m;
      mb &= 15;
      mc &= 16;
      /* @casm loc=al */ uint8_t c_val = (uint8_t)(int16_t)(-(int16_t)(mc < 1));
      c_val &= 0xF8;
      c_val += colony_render_nation_colors[mb];
      badge_color = c_val;
    }
    {
      /* @casm loc=ax */ int16_t x_ax = slot_02;
      /* @casm loc=cx */ int16_t x_cx;
      /* @casm loc=dx */ int16_t y_dx;
      /* @casm loc=bx */ int16_t y_bx;
      /* @casm form=inc */ ++x_ax;
      x_cx = x_ax;
      /* @casm form=dec */ --x_ax;
      y_dx = tile_y + 6;
      y_bx = y_dx;
      /* @casm form=dec */ --y_dx;
      tech_or_coord = y_bx;
      level_or_coord = x_cx;
      (/* @casm stage=after-push */ fill_rect_solid_u8color(
        x_ax, y_dx, 5, 0, 6,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
    }
    {
      /* @casm loc=dx */ int16_t y_dx = tech_or_coord;
      (/* @casm stage=after-push */ fill_rect_solid_u8color(
        (int16_t)(/* @casm form=lea */ level_or_coord + 1), y_dx, 1, badge_color, 4,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
    }
    {
      /* @casm loc=ax */ int16_t x_ax;
      (/* @casm stage=after-push */ fill_rect_solid_u8color(
        ((x_ax = level_or_coord), x_ax), (int16_t)(/* @casm form=lea */ tech_or_coord + 1), 3, badge_color, 1,
        surface_height, surface_stride, surface_offset, surface_segment
      ));
    }
  }
display_flags:
  /* @casm branch=near */
  if ((unit_render_display_flags & 1) == 0) goto small_scale;
  {
    /* @casm loc=bx */ uint16_t rb;
    /* @casm loc=cx */ uint16_t rc;
    (/* @casm order=rtl */ crt_format_word_into_buffer(
      ((rb = (uint16_t)tribe_index), (rc = rb), (rb <<= 3), (rb += rc), (rb += (uint16_t)tribe_render_view_nation), (rb <<= 1), *(int16_t *)((uint8_t *)tribe_array + rb + 10)),
      text_buf, 10
    ));
  }
  {
    /* @casm loc=ax */ int16_t w = (/* @casm form=sub-zero order=rtl */ calc_string_pixel_width_far(
      0, text_buf, normal_font_offset, normal_font_segment
    ));
    /* @casm form=dec */ --w;
    slot_02 = w;
  }
  {
    /* @casm loc=ax */ int16_t bx_x = (/* @casm form=inc */ (/* @casm form=inc */ tile_x + 1) + 1);
    /* @casm loc=bx */ int16_t bx_w = slot_02;
    /* @casm loc=dx */ int16_t bx_y;
    /* @casm form=inc */ ++bx_w;
    /* @casm form=inc */ ++bx_w;
    bx_y = tile_y + 9;
    level_or_coord = bx_y;
    tech_or_coord = bx_x;
    (/* @casm order=rtl stage=after-push */ fill_rect_solid_u8color(
      bx_x, bx_y, bx_w,
      0, (/* @casm form=inc */ (int16_t)(/* @casm seg=es */ *tribe_render_normal_font_ptr) + 1),
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
  {
    /* @casm loc=ax */ uint16_t cm1 = 0xFFFF;
    /* @casm loc=dx */ uint16_t c15 = 15;
    (/* @casm stage=after-push */ set_font_colors(
      cm1, c15, c15, 15
    ));
  }
  (/* @casm order=rtl */ render_font_string_far(
    (int16_t)(/* @casm form=lea */ tech_or_coord + 1),
    (int16_t)(/* @casm form=lea */ level_or_coord + 1),
    (uint16_t)&surface_height,
    0, text_buf, normal_font_offset, normal_font_segment
  ));
small_scale:
  if (scale_pct <= 25) {
    (/* @casm order=rtl */ fill_rect_solid_u8color(
      tile_x, tile_y, tile_span,
      tribe_render_colors[tribe_nation],
      tile_span,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
  return;
}
#endif

/* ── render_colony_tile.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x01F14 seg=0x0000 size=594 cc=far-callee reg-args=bx,dx,ax spill-args=tile_y,tile_x,colony_index save-regs=di,si locals="uint8_t pop_slot[2], int16_t owner_nation, int16_t pop_count, int16_t flag_nation, int16_t flag_x, int16_t flag_y, int16_t sprite_x, int16_t sprite_y, uint8_t pop_buf[20], int16_t colony_off" note="Renders a colony on a map tile with flag, name, fortification, and population count." */
void render_colony_tile(int16_t tile_y, int16_t tile_x, int16_t colony_index, int16_t name_flag, int16_t population_flag, int16_t scale_pct, uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset, uint16_t surface_segment) {
  uint8_t pop_slot[2];
  /* @casm loc=stack */ int16_t owner_nation;
  /* @casm loc=stack */ int16_t pop_count;
  /* @casm loc=stack */ int16_t flag_nation;
  /* @casm loc=stack */ int16_t flag_x;
  /* @casm loc=stack */ int16_t flag_y;
  /* @casm loc=stack */ int16_t sprite_x;
  /* @casm loc=stack */ int16_t sprite_y;
  uint8_t pop_buf[20];
  /* @casm loc=stack */ int16_t colony_off;
  /* @casm loc=ax */ int16_t live_colony = colony_index;
  /* @casm loc=si */ int16_t fort_or_scale;
  /* @casm loc=di */ int16_t fort_tier;
  {
    /* @casm loc=bx form=imul */ int16_t coff = live_colony * 202;
    colony_off = coff;
    {
      /* @casm loc=ax */ uint16_t ow = ((uint8_t *)Colony + coff)[0x1A];
      owner_nation = (int16_t)ow;
    }
    pop_count = (int8_t)((uint8_t *)Colony + coff)[0x1F];
    /* @casm form=sub-zero */ fort_or_scale = 0;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_colony_flag_bit(colony_index, fort_or_scale)) != 0) {
    fort_or_scale = 1;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_colony_flag_bit(colony_index, 1)) != 0) {
    /* @casm form=inc */ ++fort_or_scale;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_colony_flag_bit(colony_index, 2)) != 0) {
    /* @casm form=inc */ ++fort_or_scale;
  }
  *(int16_t *)pop_slot = fort_or_scale;
  {
    /* @casm loc=ax */ int16_t vn = unit_render_view_nation;
    if (owner_nation == vn || unit_render_show_all != 0) goto colony_ours;
    {
      /* @casm loc=bx */ uint16_t seen_off = (uint16_t)colony_off + (uint16_t)vn;
      /* @casm loc=ax */ uint16_t seen_fort = ((uint8_t *)Colony + seen_off)[0xBE];
      fort_tier = (int16_t)seen_fort;
      /* @casm loc=ax */ uint16_t seen_pop = ((uint8_t *)Colony + seen_off)[0xBA];
      fort_or_scale = (int16_t)seen_pop;
      pop_count = fort_or_scale;
      if (/* @casm form=or */ fort_or_scale == 0) {
        pop_count = 1;
        {
          /* @casm loc=si */ uint16_t coff = (uint16_t)colony_off;
          /* @casm loc=bx */ uint16_t vn2 = (uint16_t)unit_render_view_nation;
          ((uint8_t *)Colony + vn2 + coff)[0xBA] = 1;
        }
      }
    }
  }
join_scale:
  fort_or_scale = scale_pct;
  {
    /* @casm loc=ax */ uint16_t ft = (uint16_t)fort_tier;
    /* @casm loc=al */ uint8_t ft8 = (uint8_t)ft;
    /* @casm form=dec */ --ft8;
    {
      /* @casm loc=ax */ uint16_t z = (uint16_t)ft8 & 3;
      fort_tier = (int16_t)z;
    }
  }
  {
    /* @casm loc=dx */ int16_t layout_w;
    if (fort_or_scale >= 100) goto full_scale_w;
    {
      /* @casm loc=cl */ uint8_t zshift = (uint8_t)viewport_cursor_zoom;
      /* @casm loc=ax */ int16_t adj = 2;
      adj >>= zshift;
      tile_x -= adj;
      layout_w = tribe_render_tile_width;
      /* @casm branch=short */ goto have_layout_w;
    }
colony_ours:
    fort_tier = fort_or_scale;
    /* @casm branch=short */ goto join_scale;
full_scale_w:
    layout_w = 16;
have_layout_w:
    {
      /* @casm loc=ax */ int16_t w = layout_w;
      layout_w >>= 1;
      layout_w += tile_x;
      sprite_x = layout_w;
      w += tile_y;
      /* @casm form=dec */ --w;
      sprite_y = w;
    }
  }
  {
    /* @casm loc=ax */ int16_t t = tile_x + 6;
    flag_nation = t;
    t = tile_y;
    /* @casm form=inc */ ++t;
    flag_x = t;
    if (fort_or_scale == 100) {
      t = tile_x + 6;
      flag_x = t;
      t = tile_y + 4;
    } else {
      t = tile_x + 3;
      flag_x = t;
      t = tile_y;
      /* @casm form=inc */ ++t;
      /* @casm form=inc */ ++t;
    }
    flag_y = t;
  }
  (/* @casm order=rtl */ draw_sprite_scaled(
    (uint16_t)(/* @casm form=lea */ fort_tier + 1), sprite_x, (uint16_t)&surface_height,
    fort_or_scale, sprite_y,
    tile_parts_resource_offset, tile_parts_resource_segment
  ));
  flag_nation = owner_nation;
  {
    /* @casm loc=al */ uint8_t opt = turn_game_options_low;
    opt &= 1;
    if (opt != 0) {
      /* @casm loc=ax */ int16_t sec = display_lookup_secondary_index;
      if (owner_nation == sec) {
        flag_nation = display_lookup_primary_index;
      }
    }
  }
  {
    /* @casm loc=cx */ int16_t flag_sprite = flag_nation + 119;
    {
      /* @casm loc=al */ uint8_t opt = turn_game_options_low;
      opt &= 1;
      if (opt != 0) {
        /* @casm loc=ax */ int16_t pri = display_lookup_primary_index;
        if (owner_nation == pri) {
          flag_sprite = 131;
        }
      }
    }
    {
      /* @casm loc=ax */ int16_t sp_ax;
      (/* @casm stage=after-push */ draw_sprite_scaled(
        ((sp_ax = flag_sprite), sp_ax), flag_x, (uint16_t)&surface_height,
        fort_or_scale, flag_y,
        tile_parts_resource_offset, tile_parts_resource_segment
      ));
    }
  }
  /* @casm branch=near */
  if (fort_or_scale != 100) goto small_scale;
  pop_slot[1] = 15;
  {
    /* @casm loc=bx */ int16_t coff = colony_off;
    if ((((uint8_t *)Colony + coff)[0x1C] & 4) != 0) {
      pop_slot[1] = 10;
      if ((((uint8_t *)Colony + coff)[0x1C] & 2) != 0) {
        pop_slot[1] = 11;
      }
    }
  }
  {
    /* @casm loc=ax */ uint16_t col = pop_slot[1];
    /* @casm loc=dx */ uint16_t col_dx = col;
    /* @casm loc=bx */ uint16_t col_bx = col_dx;
    (/* @casm stage=after-push */ set_font_colors(
      0xFFFF, col_dx, col_bx, col
    ));
  }
  if (population_flag != 0) {
    (/* @casm order=rtl */ crt_format_word_into_buffer(pop_count, pop_buf, 10));
    (/* @casm order=rtl */ render_font_string_far(
      tile_x + 7, tile_y + 7, (uint16_t)&surface_height,
      0, pop_buf,
      normal_font_offset, normal_font_segment
    ));
  }
  if (name_flag != 0) {
    (/* @casm order=rtl */ set_font_colors(0xFFFF, 15, (/* @casm form=sub-zero */ 0), 0));
    (/* @casm order=rtl */ render_font_string_far(
      (/* @casm form=inc */ (/* @casm form=inc */ tile_x + 1) + 1),
      tile_y + 16, (uint16_t)&surface_height,
      0, (uint8_t *)Colony + colony_off + 2,
      dialog_font_offset, dialog_font_segment
    ));
  }
small_scale:
  if (fort_or_scale <= 25) {
    /* @casm loc=bx */ uint16_t coff_bx;
    /* @casm loc=bx */ uint16_t n_idx;
    (/* @casm order=rtl stage=after-push */ fill_rect_solid_u8color(
      tile_x, tile_y, tribe_render_tile_width,
      colony_render_nation_colors[n_idx = ((uint8_t *)Colony + (coff_bx = (uint16_t)colony_off))[0x1A]],
      animation_tile_height,
      surface_height, surface_stride, surface_offset, surface_segment
    ));
  }
  return;
}
#endif

/* ── animate_unit_movement.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02166 seg=0x0000 size=870 cc=far-caller save-regs=di,si locals="int16_t min_xy[2], int32_t frame_now, int32_t frame_delay, int16_t frame_index, int16_t step_count, int16_t origin_y, int16_t origin_x, int16_t copy_width, int16_t copy_height, int16_t draw_x, int16_t draw_y, int16_t other_x, int16_t other_y, int16_t step_dx, int16_t step_dy" note="Animates a unit moving between two map tiles with scrolling and timed frame updates." */
void animate_unit_movement(int16_t moving_unit, int16_t render_flags, int16_t other_unit, int16_t from_x, int16_t from_y, int16_t to_x, int16_t to_y) {
  int16_t min_xy[2];
  /* @casm wide=stack */ int32_t frame_now;
  /* @casm wide=stack */ int32_t frame_delay;
  /* @casm loc=stack */ int16_t frame_index;
  /* @casm loc=stack */ int16_t step_count;
  /* @casm loc=stack */ int16_t origin_y;
  /* @casm loc=stack */ int16_t origin_x;
  /* @casm loc=stack */ int16_t copy_width;
  /* @casm loc=stack */ int16_t copy_height;
  /* @casm loc=stack */ int16_t draw_x;
  /* @casm loc=stack */ int16_t draw_y;
  /* @casm loc=stack */ int16_t other_x;
  /* @casm loc=stack */ int16_t other_y;
  /* @casm loc=stack */ int16_t step_dx;
  /* @casm loc=stack */ int16_t step_dy;
  /* @casm loc=si */ int16_t span_w_or_dy;
  /* @casm loc=di */ int16_t span_h_or_dx;
  {
    /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
    other_x = cleared;
    other_y = cleared;
  }
  check_viewport_scroll(from_x, from_y, from_x, from_y, 1);
  {
    /* @casm loc=ax */ int16_t min_x = to_x;
    if (min_x > from_x) min_x = from_x;
    min_xy[0] = min_x;
  }
  {
    /* @casm loc=ax */ int16_t min_y = to_y;
    if (min_y > from_y) min_y = from_y;
    min_xy[1] = min_y;
    copy_width = animation_tile_width;
    span_w_or_dy = 1;
  }
  {
    /* @casm loc=ax */ int16_t sx = from_x;
    if (to_x != sx) {
      copy_width <<= 1;
      span_w_or_dy = 2;
    }
  }
  copy_height = animation_tile_height;
  span_h_or_dx = 1;
  {
    /* @casm loc=ax */ int16_t sy = from_y;
    if (to_y != sy) {
      copy_height <<= 1;
      span_h_or_dx = 2;
    }
  }
  {
    /* @casm loc=cl */ uint8_t zshift = (uint8_t)viewport_cursor_zoom;
    /* @casm loc=ax */ int16_t sc = 16;
    sc >>= zshift;
    step_count = sc;
  }
  (/* @casm order=rtl */ animation_prepare_tiles(min_xy[0], min_xy[1], span_w_or_dy, span_h_or_dx));
  (/* @casm order=rtl */ animation_refresh_tiles(min_xy[0], min_xy[1], span_w_or_dy, span_h_or_dx));
  if (other_unit >= 0) {
    {
      /* @casm loc=bx form=imul */ uint16_t off = (uint16_t)(other_unit * 28);
      /* @casm loc=ax */ int16_t tx = desu_unit_x[off];
      other_x = tx;
      /* @casm loc=cx */ int16_t ty = desu_unit_x[off + 1];
      other_y = ty;
      animation_prepare_tiles(tx, ty, 1, 1);
    }
    (/* @casm order=rtl */ animation_render_unit(
      other_unit, (/* @casm form=sub-zero */ 0),
      (other_x - viewport_left + cursor_grid_offset_x) * animation_tile_width,
      animation_render_scale, animation_tile_width,
      (other_y - viewport_top + cursor_grid_offset_y) * animation_tile_height + 8
    ));
  }
  {
    /* @casm loc=ax */ int16_t oy = (min_xy[1] - viewport_top + cursor_grid_offset_y) * animation_tile_height + 8;
    /* @casm stage=before-push */ origin_y = oy;
    {
      /* @casm loc=dx */ int16_t oy_dx = oy;
      /* @casm loc=ax */ int16_t ox_sum = cursor_grid_offset_x - viewport_left + min_xy[0];
      /* @casm loc=cx */ int16_t oy_cx = oy_dx;
      /* @casm loc=ax */ int16_t ox_ax = ox_sum * animation_tile_width;
      origin_x = ox_ax;
      oy_dx = oy_cx;
      (/* @casm order=rtl stage=after-push */ copy_huge_memory_block(
        (/* @casm form=sub-zero */ 0), (uint16_t)oy_dx, (uint16_t)ox_ax,
        (uint16_t)copy_height, (uint16_t)copy_width, 0,
        anim_back_rect_0, anim_back_rect_1, anim_back_rect_2, anim_back_rect_3,
        turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3
      ));
    }
  }
  {
    /* @casm loc=ax */ int16_t dx_val = to_x - from_x;
    if (/* @casm form=or */ dx_val > 0) {
      span_h_or_dx = 1;
      /* @casm branch=short pad=nop */ goto have_dx;
    }
    dx_val = to_x;
    if ((dx_val -= from_x) < 0) goto x_neg;
    /* @casm form=sub-zero */ span_h_or_dx = 0;
    /* @casm branch=short */ goto have_dx;
x_neg:
    span_h_or_dx = -1;
  have_dx:;
  }
  {
    /* @casm loc=ax */ int16_t dy_val = to_y - from_y;
    if (/* @casm form=or */ dy_val > 0) {
      span_w_or_dy = 1;
      /* @casm branch=short */ goto have_dy;
    }
    dy_val = to_y;
    if ((dy_val -= from_y) < 0) goto y_neg;
    /* @casm form=sub-zero */ span_w_or_dy = 0;
    /* @casm branch=short */ goto have_dy;
y_neg:
    span_w_or_dy = -1;
  have_dy:;
  }
  {
    /* @casm loc=ax */ int16_t ox;
    if (/* @casm form=or */ span_h_or_dx < 0) goto neg_x;
    /* @casm form=sub-zero */ ox = 0;
    /* @casm branch=short pad=nop */ goto add_ox;
neg_x:
    ox = animation_tile_width;
add_ox:
    ox += origin_x;
    draw_x = ox;
  }
  {
    /* @casm loc=ax */ int16_t oy;
    if (/* @casm form=or */ span_w_or_dy < 0) goto neg_y;
    /* @casm form=sub-zero */ oy = 0;
    /* @casm branch=short pad=nop */ goto add_oy;
neg_y:
    oy = animation_tile_height;
add_oy:
    oy += origin_y;
    draw_y = oy;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
    raw_timer_tick_hi = cleared;
    raw_timer_tick_lo = cleared;
  }
  {
    /* @casm wide=dx:ax */ int32_t t0 = (int32_t)get_vsync_timer_count();
    frame_now = t0;
    *(int32_t *)min_xy = t0;
  }
  {
    /* @casm loc=ax */ int16_t base = ((int16_t)(-(int16_t)(((uint16_t)turn_game_options_high << 8 & 0x1000) < 1)) & 2) + 8;
    /* @casm loc=cl */ uint8_t zshift = (uint8_t)viewport_cursor_zoom;
    base <<= zshift;
    frame_delay = (int32_t)base;
  }
  frame_index = 0;
  /* @casm branch=near */
  if (step_count <= 0) goto restore_tiles;
  step_dx = span_h_or_dx;
  step_dy = span_w_or_dy;
frame_loop:
  (/* @casm order=rtl */ copy_huge_memory_block(
    (uint16_t)origin_x, 0, 0,
    (uint16_t)copy_height, (uint16_t)copy_width, (uint16_t)origin_y,
    turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3,
    anim_back_rect_0, anim_back_rect_1, anim_back_rect_2, anim_back_rect_3
  ));
  animation_render_unit(
    moving_unit, render_flags, draw_x,
    animation_render_scale, animation_tile_width, draw_y
  );
  (/* @casm order=rtl */ anim_present_rect_ax_dx_bx(
    (uint16_t)origin_x, (uint16_t)origin_y, (uint16_t)origin_x,
    (uint16_t)copy_height, (uint16_t)copy_width, (uint16_t)origin_y
  ));
  draw_x += step_dx;
  draw_y += step_dy;
  {
    /* @casm loc=ax */ int16_t lim = step_count;
    /* @casm form=dec */ --lim;
    if (lim > frame_index) {
      /* @casm wide=dx:ax */ int32_t now;
      do {
        now = (int32_t)get_vsync_timer_count();
        frame_now = now;
        now -= *(int32_t *)min_xy;
      } while (now < frame_delay);
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t cur = frame_now;
    *(int32_t *)min_xy = cur;
  }
  {
    /* @casm loc=ax */ int16_t steps = step_count;
    /* @casm form=inc */ ++frame_index;
    /* @casm branch=near */
    if (frame_index < steps) goto frame_loop;
  }
restore_tiles:
  /* @casm branch=near */
  if (other_unit < 0) goto done;
  animation_prepare_tiles(other_x, other_y, 1, 1);
  if (((uint8_t)render_flags & 16) != 0) {
    (/* @casm order=rtl */ animation_render_unit(
      other_unit, (/* @casm form=sub-zero */ 0),
      (other_x - viewport_left + cursor_grid_offset_x) * animation_tile_width,
      animation_render_scale, animation_tile_width,
      (other_y - viewport_top + cursor_grid_offset_y) * animation_tile_height + 8
    ));
  }
  animation_prepare_tiles(from_x, from_y, 1, 1);
  (/* @casm order=rtl */ animation_render_unit(
    moving_unit, render_flags,
    (cursor_grid_offset_x - viewport_left + from_x) * animation_tile_width,
    animation_render_scale, animation_tile_width,
    (from_y - viewport_top + cursor_grid_offset_y) * animation_tile_height + 8
  ));
  (/* @casm order=rtl */ anim_present_rect_ax_dx_bx(
    (uint16_t)origin_x, (uint16_t)origin_y, (uint16_t)origin_x,
    (uint16_t)copy_height, (uint16_t)copy_width, (uint16_t)origin_y
  ));
done:
  return;
}
#endif

/* ── clamp_value.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x024CC size=29 pad-after=1 */
int16_t clamp_value(int16_t minimum, int16_t value, int16_t maximum) {
  /* @casm loc=dx */
  int16_t result = minimum;
  /* @casm loc=ax */
  int16_t clamped = value;
  if (clamped < result) {
    clamped = result;
  }
  // Preserve the original DX mirror as well as the AX return.
  result = clamped;
  if (clamped > maximum) {
    clamped = maximum;
  }
  result = clamped;
  return clamped;
}
#endif

/* ── swap_word_ptrs.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x024EA seg=0x024C size=21 save-regs=di pad-after=1 */
void swap_word_ptrs(int16_t *ptr_a, int16_t *ptr_b) {
  /* @casm loc=di */
  int16_t *left = ptr_a;
  /* @casm loc=bx */
  int16_t *right = ptr_b;
  /* @casm loc=dx */
  int16_t old_left = left[0];
  /* @casm loc=ax */
  int16_t old_right = right[0];
  left[0] = old_right;
  right[0] = old_left;
  return;
}

#ifdef __CASM__
<include>../routines/calc_weighted_distance_a.casm</include>
<include>../routines/calc_weighted_distance_b.casm</include>
<include>../routines/check_directions_adjacent.casm</include>
<include>../routines/wait_for_input_event.casm</include>
#endif

/* ── drain_AE7_queue.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x026FA seg=0x0262 size=28 */
void drain_AE7_queue(void) {
    /* @casm form=or */
    if (keyboard_queue_ready() == 0) goto finished;
    do {
      read_key();
    } while (/* @casm form=or */ keyboard_queue_ready() != 0);
  finished:;
    return;
}

/* ── check_rect_contains_07E8.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02716 size=50 note="Tests whether current mouse coordinates lie in the supplied inclusive rectangle." */
int16_t check_rect_contains_07E8(int16_t x, int16_t y, int16_t w, int16_t h) {
  /* @casm loc=bx */
  int16_t edge = x;
  /* @casm loc=dx */
  int16_t mouse = mouse_x;
  if (edge <= mouse) {
    edge += w;
    /* @casm form=dec */
    --edge;
    if (edge >= mouse) {
      mouse = mouse_y;
      edge = y;
      if (edge <= mouse) {
        edge += h;
        /* @casm form=dec */
        --edge;
        if (edge >= mouse) {
          return 1;
        }
      }
    }
  }
  /* @casm form=sub-zero */
  return 0;
}
#endif

/* ── validate_range.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02748 size=25 pad-after=1 */
int16_t validate_range(int16_t value, int16_t limit) {
  /* @casm loc=dx */
  int16_t result = value;
  /* @casm form=or */
  if (result < 0) {
    result = limit;
    /* @casm form=dec */
    --result;
  }
  if (limit <= result) {
    /* @casm form=sub-zero */
    result = 0;
  }
  return result;
}
#endif

#ifdef __CASM__
<data>
  <name>far_call_overlay_stub</name>
  <addr>0x02762</addr>
  <size>16</size>
  <note>Far call stub to overlay seg 0x0A0A:0x007A via 0x0A29:0x021B</note>
    push word 0x0A0A                                     ; 0x02762  [RELOC @+1: seg=0x0A0A]
    push word 0x007A                                     ; 0x02765
    call word 0x0A29:word 0x021B                         ; 0x02768  [RELOC @+3: seg=0x0A29]
    add sp, byte 4                                       ; 0x0276D
    retf                                                 ; 0x02770
    nop                                                  ; 0x02771
</data>
#endif

/* ── display_intro_screen.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02772 size=428 save-regs=di,si locals="uint8_t filename[80], uint8_t screen_buffer[768]" note="Loads and displays game intro screen with background graphics and text overlays." */
void display_intro_screen(int16_t screen_number)
#else
int16_t display_intro_screen(int16_t screen_number)
#endif
{
  uint8_t filename[80];
  uint8_t screen_buffer[768];
  (/* @casm order=rtl */ extension_copy_path_string((uint16_t)filename, (/* @casm form=imm16 */ 0x0072)));
  if (screen_number < 10) {
    (/* @casm order=rtl */ crt_strcat(filename, (/* @casm form=imm16 */ (uint8_t *)0x0079)));
  }
  (/* @casm order=rtl */ append_int_to_buf(filename, screen_number));
  if (screen_number == 1) {
    clear_screen_and_set_viewport();
  }
  {
    /* @casm loc=ax */ int16_t status = (/* @casm order=rtl */ intro_load_image_044e(
      (uint16_t)filename,
      turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3,
      0, screen_buffer
    ));
    /* @casm branch=near */
    if (/* @casm form=or */ status != 0) goto restore_display;
    {
      /* @casm wide=dx:ax */ int32_t zero_origin = (int32_t)status;
      (/* @casm order=rtl */ blit_rect_between_buffers(
        320, (uint16_t)(zero_origin >> 16), (uint16_t)zero_origin, 200,
        intro_back_surface_0, intro_back_surface_1, intro_back_surface_2, intro_back_surface_3,
        turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3
      ));
    }
  }
  {
    /* @casm loc=ax */ int16_t s = screen_number;
    /* @casm form=dec */ --s;
    /* @casm form=dec */ --s;
    if (s == 0) goto case_2;
    /* @casm form=dec */ --s;
    if (s == 0) goto case_3;
    /* @casm form=dec */ --s;
    if (s == 0) goto case_4;
    /* @casm branch=short */ goto prepare_text;
  }
case_2:
  {
    /* @casm loc=bx */ uint16_t d = difficulty;
    turn_overlay_set_nation_palette(0, intro_difficulty_text_ids[d]);
  }
  (/* @casm form=shared-call-keep-sp order=rtl */ intro_set_caption_0416(1, (uint8_t far *)(&Player[display_lookup_primary_index])));
  /* @casm branch=short */ goto prepare_text;
case_3:
  {
    /* @casm loc=bx */ int16_t p = display_lookup_primary_index;
    turn_overlay_set_nation_palette(0, unit_info_nation_text_ids[p]);
  }
  /* @casm branch=short */ goto prepare_text;
case_4:
  filename[0] = 0;
  intro_append_unit_type_0144(display_lookup_primary_index, 0, (uint16_t)filename);
  (/* @casm order=rtl */ intro_set_caption_0416(0, filename));
  intro_format_nation_0422(0x087C, (/* @casm form=imm16 */ 0x007B), display_lookup_primary_index);
  (/* @casm form=shared-call-keep-sp order=rtl */ intro_set_caption_0416(1, intro_caption_833c));
prepare_text:
  intro_prepare_text_040a();
  intro_style_flags |= 32;
  intro_display_enabled = 1;
  intro_display_restore = 0;
  (/* @casm order=rtl */ extension_copy_path_string((uint16_t)filename, 0x0084));
  intro_append_number((uint8_t far *)filename, screen_number);
  {
    /* @casm loc=si */ int16_t saved_x = intro_text_x;
    /* @casm loc=di */ int16_t saved_y = intro_text_y;
    intro_text_x = 14;
    intro_text_y = 54;
    turn_overlay_dialog(filename);
    intro_text_x = saved_x;
    intro_text_y = saved_y;
  }
  if (screen_number == 1) {
    (/* @casm order=rtl */ intro_upload_palette_0004(screen_buffer));
  }
  intro_copy_screen_to_vga_0000(8);
restore_display:
  intro_display_enabled = 0;
  intro_display_restore = 1;
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

/* ── process_intro_screen_events.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0291E size=218 save-regs=si locals="tick_high, uint16_t tick_low, mouse_y, mouse_x" note="Intro screen event loop: slide timing, input, and mouse handling." */
int16_t process_intro_screen_events(void) {
  /* @casm loc=stack */ int16_t tick_high;
  /* @casm loc=stack */ uint16_t tick_low;
  /* @casm loc=stack */ int16_t mouse_y;
  /* @casm loc=stack */ int16_t mouse_x;
  {
    /* @casm wide=dx:ax */ int32_t now = (int32_t)(/* @casm form=far */ get_timer_count_indirect());
    tick_low = (uint16_t)now;
    tick_high = (int16_t)(now >> 16);
    if (intro_last_tick_high >= 0) {
      now -= intro_last_tick;
      {
        /* @casm loc=dx */ int16_t hi = (int16_t)(now >> 16);
        /* @casm loc=ax */ uint16_t lo = (uint16_t)now;
        if (/* @casm form=or */ hi < 0) goto check_keyboard;
        if (/* @casm flags=reuse */ hi > 0) goto check_slide;
        if (lo < 570) goto check_keyboard;
      }
    }
  }
check_slide:
  if (intro_slide_count < 10) goto advance_slide;
  intro_done = 1;
  {
    /* @casm loc=ax */ uint16_t tl = tick_low;
    /* @casm loc=dx */ int16_t th = tick_high;
    intro_last_tick_low = tl;
    intro_last_tick_high = th;
  }
  /* @casm branch=short */ goto check_keyboard;
advance_slide:
  {
    /* @casm loc=ax */ uint16_t tl = tick_low;
    /* @casm loc=dx */ int16_t th = tick_high;
    intro_last_tick_low = tl;
    intro_last_tick_high = th;
  }
  /* @casm form=inc */ ++intro_slide_count;
  display_intro_screen(intro_slide_count);
check_keyboard:
  if (/* @casm form=or */ keyboard_queue_ready() != 0) {
    /* @casm loc=si */ int16_t key = (/* @casm form=far */ read_key());
    drain_AE7_queue();
    intro_done = 1;
    if (key == 0x12D || key == 0x110) {
      turn_exit_flag = 1;
    }
    if (turn_exit_flag != 0) {
      intro_cleanup_sound_03d4();
      crt_exit_normal(3);
    }
  }
  if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_cursor_position(&mouse_x, &mouse_y)) != 0) {
    intro_done = 1;
    if (turn_exit_flag != 0) {
      intro_cleanup_sound_03d4();
      crt_exit_normal(3);
    }
  }
  /* @casm pad=nop */ return intro_done;
}
#endif

/* ── translate_key_code.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x029F8 seg=0x029F size=238 locals=command_code note="Maps raw music selection key to internal track/command code." */
int16_t translate_key_code(int16_t key) {
  /* @casm loc=stack */ int16_t command_code;
    command_code = 37;
    /* @casm switch=dense branch=near pad=nop */
    switch (key) {
      case 1:
        command_code = 32;
        /* @casm branch=near */
        goto done;
      case 2:
        command_code = 33;
        /* @casm branch=near */
        goto done;
      case 3:
        command_code = 34;
        /* @casm branch=near */
        goto done;
      case 4:
        command_code = 35;
        /* @casm branch=near */
        goto done;
      case 5:
        command_code = 58;
        /* @casm branch=near */
        goto done;
      case 6:
        command_code = 59;
        /* @casm branch=near */
        goto done;
      case 7:
        command_code = 56;
        /* @casm branch=near */
        goto done;
      case 8:
        command_code = 36;
        /* @casm branch=near */
        goto done;
      case 9:
        command_code = 37;
        /* @casm branch=near */
        goto done;
      case 10:
        command_code = 38;
        /* @casm branch=near */
        goto done;
      case 11:
        command_code = 39;
        /* @casm branch=near */
        goto done;
      case 12:
        command_code = 57;
        /* @casm pad=nop */
        goto done;
      case 13:
      case 14:
      case 15:
      case 16:
      case 17:
      case 18:
      case 19:
      case 20:
      case 21:
      case 22: {
        /* @casm loc=ax */
        int16_t adjusted = key + 27;
        command_code = adjusted;
        return command_code;
      }
      case 23:
        command_code = 51;
        return command_code;
      case 24:
        command_code = 50;
        return command_code;
      case 25:
        command_code = 53;
        return command_code;
      case 26:
        command_code = 54;
        return command_code;
      default:;
    }
  done:;
    /* @casm pad=nop */
    return command_code;
}
#endif

/* ── select_music_for_state.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02AE6 seg=0x029F size=470 locals="pool_first, pool_count, selected_key, selected_track" note="Music selection state machine: picks track based on game state and era." */
void select_music_for_state(void)
#else
int16_t select_music_for_state(void)
#endif
{
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t pool_first;
  /* @casm loc=stack */ int16_t pool_count;
  /* @casm loc=stack */ int16_t selected_key;
  /* @casm loc=stack */ int16_t selected_track;
  /* @casm loc=ax */ int16_t value;

  if (audio_paused != 0) goto acquire_lock;
  if (music_change_pending != 0) goto acquire_lock;
  /* @casm branch=near */
  goto done;
  /* Acquire music lock */
acquire_lock:
  value = music_acquire_lock(8);
  /* @casm branch=near */
  if (/* @casm form=or */ value != 0) goto done;
  /* Clear pending flag */
  music_change_pending = (uint16_t)value;
  /* Check for pending track request */
  if (music_requested_track < value) goto choose_pool;
  value = music_requested_track;
  selected_track = value;
  music_requested_track = -1;
  /* @casm branch=near */
  goto apply_track;
  /* ── Compute music category from game state ───────── */
choose_pool:
  value = music_seed(music_phase_seed);
  /* Branch based on player flag at DS:0x5382 */
  if ((turn_game_options_low & 0x01) != 0) goto european_pool;
  /* ── Branch A: native/default ─────────────────────── */
  pool_first = 1;
  pool_count = 12;
  value = music_random_in_range(0, 8);
  if (/* @casm form=or */ value != 0) goto special_pool;
  pool_first = 13;
  pool_count = 11;
  /* @casm pad=nop */
  goto special_pool;
  /* ── Branch B: european ───────────────────────────── */
european_pool:
  pool_first = 13;
  pool_count = 6;
  value = music_random_in_range(0, 4);
  if (/* @casm form=or */ value == 0) {
    pool_first = 1;
    pool_count = 12;
  }
  /* Check special mode flag */
special_pool:
  if (turn_exit_flag != 0) {
    pool_first = 1;
    pool_count = 24;
  }

  /* Dispatch on music era. */
  value = (int16_t)music_tempo;
  goto dispatch_era;

era_intro:
  pool_first = 1;
  pool_count = 7;
  /* @casm pad=nop2 */
  goto choose_track;

era_exploration:
  pool_first = 8;
  pool_count = 5;
  goto choose_track;

era_colonization:
  pool_first = 13;
  pool_count = 6;
  goto choose_track;

era_expansion:
  pool_first = 19;
  pool_count = 4;
  goto choose_track;

era_revolution:
  if (music_track == 51) goto choose_track;
  pool_first = 23;

single_track:
  pool_count = 1;
  /* @casm pad=nop */
  goto choose_track;

era_war:
  if (music_track == 53) goto choose_track;
  pool_first = 25;
  goto single_track;

era_endgame:
  if (music_track == 54) goto choose_track;
  pool_first = 26;
  goto single_track;

dispatch_era:
  /* @casm switch=dense */
  switch (value) {
    case 1: goto era_intro;
    case 2: goto era_exploration;
    case 3: goto era_colonization;
    case 4: goto era_expansion;
    case 5: goto era_revolution;
    case 6: goto era_war;
    case 7: goto era_endgame;
    default: goto choose_track;
  }

choose_track:
  /* Choose a random track, retrying if it matches the current one. */
  do {
    value = pool_count;
    /* @casm form=dec */ --value;
    value = music_random_in_range(0, value);
    value += pool_first;
    selected_key = value;
    value = translate_key_code(value);
    selected_track = value;
  } while (/* @casm form=dir-rm */ music_track == (uint16_t)value);
  /* ── Update tempo tier based on key code ──────────── */
  value = music_seed(music_tempo_seed);
  if (music_tempo == 0) {
    /* Determine era from key code thresholds */
    music_tempo = 7;
    if (selected_key <= 25) {
      music_tempo = 6;
    }
    if (selected_key <= 24) {
      music_tempo = 5;
    }
    if (selected_key <= 22) {
      music_tempo = 4;
    }
    if (selected_key <= 18) {
      music_tempo = 3;
    }
    if (selected_key <= 12) {
      music_tempo = 2;
    }
    if (selected_key <= 6) {
      music_tempo = 1;
    }
  }

  /* Save era and rotate music queue. */
  value = music_tempo;
  music_saved_era = value;
  value = music_next_era;
  music_tempo = value;
  music_next_era = 0;

apply_track:
  value = selected_track;
  music_track = value;
  (/* @casm form=far */ decode_sound_flags(value));

done:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── request_music_track.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x02CBC seg=0x029F size=52 */
void request_music_track(int16_t track_id) {
  /* @casm frame=enter */
  /* @casm loc=ax */
  int16_t value = (int16_t)music_track;
  if (/* @casm form=dir-rm */ track_id != value) {
    value = track_id;
    music_requested_track = value;
    if (/* @casm form=imm8 */ audio_enabled != 0) {
      if (/* @casm form=imm8 */ audio_paused == 0) {
        music_change_pending = 1;
      }
    }
    if (/* @casm form=or */ value >= 0) {
      decode_sound_flags(1);
    }
  }
  /* @casm pad=nop */
  return;
}

/* ── set_word_009A.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02CF0 seg=0x029F size=11 note="Sets [0x009A] = value." pad-after=1 */
void set_word_009A(int16_t value)
#else
int16_t set_word_009A(int16_t value)
#endif
{
  music_tempo = value;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── set_word_0098.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02CFC size=11 note="Sets [0x0098] = value." pad-after=1 */
void set_word_0098(int16_t value)
#else
int16_t set_word_0098(int16_t value)
#endif
{
  music_next_era = value;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── set_music_track_with_notify.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02D08 seg=0x029F size=52 note="Sets music track with change notification if audio active." */
void set_music_track_with_notify(int16_t track_id)
#else
int16_t set_music_track_with_notify(int16_t track_id)
#endif
{
  /* @casm frame=bp */
  /* @casm loc=ax */ uint16_t value;
  (/* @casm form=reset-sp */ set_word_009A(track_id));
  value = track_id;
  if (/* @casm form=dir-rm */ music_saved_era == value) goto done;
  if (audio_enabled != 0 && audio_paused == 0) {
    music_change_pending = 1;
  }
  decode_sound_flags(1);
done:
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── dispatch_music_track.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02D3C seg=0x029F size=36 note="Dispatches music track: full notify if audio active, else just queue." */
void dispatch_music_track(int16_t track_id)
#else
int16_t dispatch_music_track(int16_t track_id)
#endif
{
  if (audio_enabled != 0 && audio_paused == 0) {
    set_music_track_with_notify(track_id);
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
  set_word_009A(track_id);
  /* @casm pad=nop */
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#endif

/* ── copy_screen_to_vga.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02D60 size=46 note="Copies back buffer to VGA, with optional finalize if double-buffered." */
void copy_screen_to_vga(int16_t mode) {
  hide_mouse_cursor();
  (/* @casm form=reset-sp */ crt_startup(back_buffer_offset, back_buffer_segment, 0, 0xA000, mode));
  if (mouse_present_display != 0) {
    show_mouse_cursor();
  }
  /* @casm pad=nop */
  return;
}
#endif

/* ── decode_sound_flags.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02D8E seg=0x02D8 size=68 reg-args=ax save-regs=di no-prologue */
void decode_sound_flags(uint16_t probe_flags) {
  /* @casm loc=cx */ uint16_t flags_copy = probe_flags;
  /* @casm loc=di form=sub-zero */ uint16_t midi_support = 0;
  /* @casm loc=bx */ uint16_t basic_audio = midi_support;
  /* @casm loc=dx */ uint16_t digital_audio = midi_support;
  if ((int16_t)flags_copy < 16) {
    basic_audio = 1;
  }
  if (/* @casm form=test */ ((uint8_t)flags_copy & 0x40) != 0) {
    midi_support = 1;
  }
  if (/* @casm form=test */ ((uint8_t)flags_copy & 0x20) != 0) {
    digital_audio = 1;
  }
  if (/* @casm form=or */ basic_audio != 0) goto dispatch_driver;
  if (/* @casm form=or */ digital_audio == 0) goto check_midi;
  if (/* @casm form=dir-rm */ audio_enabled != basic_audio) goto dispatch_driver;
check_midi:
  if (/* @casm form=or */ midi_support == 0) goto done;
  if (/* @casm form=dir-rm */ midi_enabled == basic_audio) goto done;
dispatch_driver:
  music_acquire_lock((int16_t)flags_copy);
done:
  return;
}
#endif

/* ── blit_tile_with_overlay_a.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02DD2 size=98 note="Blits tile with optional overlay A (DS:0x082E) compositing." */
void blit_tile_with_overlay_a(int16_t surface_height, int16_t surface_stride, int16_t surface_offset, int16_t surface_segment, int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t tile_height, int16_t fill_color)
#else
int16_t blit_tile_with_overlay_a(int16_t surface_height, int16_t surface_stride, int16_t surface_offset, int16_t surface_segment, int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t tile_height, int16_t fill_color)
#endif
{
  if (tile_overlay_a != 0) {
    (/* @casm form=keep-reset-sp order=rtl */ blit_tiled_region(
      surface_height, surface_stride, surface_offset, surface_segment,
      tile_overlay_a[0], tile_overlay_a[1], tile_overlay_a[2], tile_overlay_a[3],
      tile_x, tile_y, tile_width, tile_height, 0, 0
    ));
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
  fill_rect_register_entry(
    tile_x, tile_y, tile_width, (uint8_t)fill_color, tile_height,
    surface_height, surface_stride, surface_offset, surface_segment
  );
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

/* ── blit_tile_with_overlay_b.casm ───────────────────────────────────────────── */
#ifdef __CASM__
#ifdef __CASM__
/* @casm-func addr=0x02E34 size=98 note="Blits tile with optional overlay B (DS:0x082C) compositing." */
void blit_tile_with_overlay_b(int16_t surface_height, int16_t surface_stride, int16_t surface_offset, int16_t surface_segment, int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t tile_height, int16_t fill_color)
#else
int16_t blit_tile_with_overlay_b(int16_t surface_height, int16_t surface_stride, int16_t surface_offset, int16_t surface_segment, int16_t tile_x, int16_t tile_y, int16_t tile_width, int16_t tile_height, int16_t fill_color)
#endif
{
  if (tile_overlay_b != 0) {
    (/* @casm form=keep-reset-sp order=rtl */ blit_tiled_region(
      surface_height, surface_stride, surface_offset, surface_segment,
      tile_overlay_b[0], tile_overlay_b[1], tile_overlay_b[2], tile_overlay_b[3],
      tile_x, tile_y, tile_width, tile_height, 0, 0
    ));
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
  fill_rect_register_entry(
    tile_x, tile_y, tile_width, (uint8_t)fill_color, tile_height,
    surface_height, surface_stride, surface_offset, surface_segment
  );
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}
#endif

#ifdef __CASM__
<include>../routines/adjust_tone_value.casm</include>
#endif

/* ── copy_buffer_with_tone_adjust.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x02F1C size=194 save-regs=di,si locals="uint16_t double_write_bias, uint16_t written_samples, uint16_t source_row_stride, uint8_t far *source_ptr, uint16_t destination_row_stride, uint8_t far *destination_ptr" note="Copies samples between buffers with tone adjustment, interlaced double-write pattern." */
void copy_buffer_with_tone_adjust(uint16_t source_width, uint16_t source_stride, uint16_t source_base_offset, uint16_t source_base_segment, uint16_t dest_width, uint16_t dest_stride, uint16_t dest_base_offset, uint16_t dest_base_segment, uint16_t source_x, uint16_t source_y, uint16_t dest_x, uint16_t dest_y, uint16_t samples_per_row, uint16_t rows_remaining) {
  /* @casm loc=stack */ uint16_t written_samples;
  /* @casm loc=stack */ uint16_t source_row_stride;
  /* @casm wide=stack */ uint8_t far *source_ptr;
  /* @casm loc=stack */ uint16_t destination_row_stride;
  /* @casm wide=stack */ uint8_t far *destination_ptr;
  /* @casm init=uninit */ uint16_t double_write_bias;
  source_row_stride = source_stride;
  source_ptr = tone_calc_surface_addr(&source_width, source_x, source_y);
  destination_row_stride = dest_stride;
  destination_ptr = tone_calc_surface_addr(&dest_width, dest_x, dest_y);
  dos_push_ds();
  {
    /* @casm loc=si */ uint16_t src_cur = dos_lds_ptr(source_ptr);
    /* @casm loc=di */ uint16_t dst_cur = dos_load_es_offset(destination_ptr);
    /* @casm loc=dl form=xor-zero */ uint8_t dl_toggle = 0;
    /* @casm loc=dh form=xor-zero */ uint8_t dh_toggle = 0;
    /* @casm loc=ah form=xor-zero */ uint8_t ah_toggle = 0;
    /* @casm loc=bx form=mov-zero */ uint16_t alignment = 0;
repeat_row:
    {
      /* @casm loc=cx */ uint16_t cols = samples_per_row;
      written_samples = 0;
      {
        /* @casm loc=al */ uint8_t row_low = (uint8_t)rows_remaining;
        if (/* @casm form=test */ (row_low & 3) == 0) {
          /* @casm form=imm8 */ alignment += 13;
          double_write_bias = 0;
        }
      }
read_sample:
      {
        /* @casm loc=al */ uint8_t px;
        {
          uint32_t pair = (/* @casm form=no-cld */ casm_lodsb8(src_cur));
          px = (uint8_t)pair;
          src_cur = (uint16_t)(pair >> 16);
        }
        if (/* @casm form=test */ (dst_cur & 3) == 0) {
          /* @casm form=imm8 */ alignment += 17;
        }
        dos_stack_push16(src_cur);
        px = (/* @casm form=far */ adjust_tone_value(casm_make16(ah_toggle, px), alignment, rows_remaining, dst_cur));
        src_cur = dos_stack_pop16();
        dst_cur = (/* @casm form=no-cld */ casm_stosb(dst_cur, px));
        /* @casm form=inc */ ++written_samples;
        dl_toggle = (uint8_t)~dl_toggle;
        if (/* @casm form=or */ dl_toggle == 0) goto next_sample;
        if (/* @casm form=test */ (dst_cur & 3) == 0) {
          /* @casm form=imm8 */ alignment += 17;
          /* @casm form=imm8 */ double_write_bias += 17;
        }
        dos_stack_push16(src_cur);
        px = (/* @casm form=far */ adjust_tone_value(casm_make16(ah_toggle, px), alignment, rows_remaining, dst_cur));
        src_cur = dos_stack_pop16();
        dst_cur = (/* @casm form=no-cld */ casm_stosb(dst_cur, px));
        /* @casm form=inc */ ++written_samples;
      }
next_sample:
      /* @casm form=dec */ --cols;
      /* @casm loop=bottom-test */
      if (cols != 0) goto read_sample;
    }
    alignment -= double_write_bias;
    src_cur -= samples_per_row;
    dst_cur -= written_samples;
    dst_cur += destination_row_stride;
    if (/* @casm form=or */ ah_toggle == 0) goto advance_src;
    dh_toggle = (uint8_t)~dh_toggle;
    if (/* @casm form=or */ dh_toggle == 0) goto advance_src;
    /* @casm branch=short */ goto repeat_row;
advance_src:
    ah_toggle = (uint8_t)~ah_toggle;
    src_cur += source_row_stride;
    /* @casm form=dec */ --rows_remaining;
    if (rows_remaining != 0) goto repeat_row;
  }
  dos_pop_ds();
  /* @casm pad=nop */ return;
}
#endif

#ifdef __CASM__
<include>../routines/set_flag_bit_540A.casm</include>
#endif

/* ── get_flag_bit_540A.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x03018 size=36 locals="slot_02, slot_04" note="Returns nonzero if bit is set in BSS bitfield at DS:0x540A. bit_num is 1-based." */
int16_t get_flag_bit_540A(int16_t bit_num) {
  /* @casm form=dec */ --bit_num;
  /* @casm loc=ax */ int16_t byte_index = bit_num;
  byte_index >>= 3;
  /* @casm loc=cl */ uint8_t shift = (uint8_t)bit_num;
  shift &= 7;
  /* @casm loc=dx */ uint16_t bit_mask = 1 << shift;
  /* @casm loc=bx */ int16_t byte_offset = byte_index;
  /* @casm loc=ax */ uint16_t mask = bit_mask;
  /* @casm loc=al */ uint8_t low = (uint8_t)mask;
  low &= event_flag_bytes[byte_offset];
  return (uint16_t)low;
}
#endif

/* ── dispatch_flag_action.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0303C seg=0x02FD size=158 locals=result note="Deduplicates positive event IDs, triggers optional music request, then dispatches common overlay handler." */
int16_t dispatch_flag_action(int16_t action_id) {
  /* @casm loc=stack */ int16_t result;
  result = 1;
  if (action_id > 0) {
    if (/* @casm form=or */ get_flag_bit_540A(action_id) != 0) goto done;
    set_flag_bit_540A(action_id, 1);
  }
  /* @casm switch=dense form=switch-table-pad pad=nop2 */
  switch (action_id) {
    case 0:
    case 1:
      if (audio_enabled == 0 || audio_paused != 0) break;
    case 9:
      (/* @casm form=shared-call-anchor order=rtl */ set_music_track_with_notify(2));
      break;
    case 2:
      (/* @casm form=shared-call pad=nop order=rtl */ dispatch_music_track(2));
      break;
    case 3:
      (/* @casm form=shared-call-anchor pad=nop order=rtl */ request_music_track(51));
      break;
    case 4:
      (/* @casm form=shared-call order=rtl */ request_music_track(53));
      break;
    case 5:
      (/* @casm form=shared-call order=rtl */ request_music_track(54));
      break;
    case 6:
      (/* @casm form=shared-call order=rtl */ request_music_track(57));
      break;
    case 7:
    case 8:
    case 10:
default:
      break;
  }
  result = ovl_dispatch_flag_action_052E(action_id);
done:
  return result;
}
#endif

/* ── display_wrapped_text.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x030DA size=360 save-regs=di,si locals="line_count, uint8_t lines[800], wait_counter, uint16_t line_pointers[11], uint8_t *cursor, uint8_t *space_ptr, int16_t reserved_word" note="Word-wraps text into lines and displays in a dialog box." */
void display_wrapped_text(int16_t text_ptr) {
  /* @casm loc=stack */ int16_t line_count;
  uint8_t lines[800];
  /* @casm loc=stack */ int16_t wait_counter;
  uint16_t line_pointers[11];
  /* @casm loc=stack */ uint8_t *cursor;
  /* @casm loc=stack */ uint8_t *space_ptr;
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    line_count = z;
    wait_counter = z;
  }
  cursor = (uint8_t *)text_ptr;
  {
    /* @casm loc=bx */ uint8_t *cur;
    /* @casm branch=short pad=nop2 */ goto wrap_test;
find_space:
    {
      /* @casm loc=ax */ uint8_t *sp = (uint8_t *)extension_find_path_character((uint16_t)cur, 32);
      space_ptr = sp;
      if (/* @casm form=or */ sp != 0) {
        /* @casm loc=bx */ uint8_t *p = sp;
        *p = 0;
      }
    }
    if (line_count < 10) {
      /* @casm loc=si */ int16_t off = line_count * 80;
      /* @casm loc=ax */ uint16_t p = (uint16_t)(lines + off);
      /* @casm loc=si */ uint16_t dst;
      (/* @casm order=rtl */ extension_copy_path_string(dst = p, (uint16_t)cursor));
      line_pointers[line_count] = dst;
      /* @casm form=inc */ ++line_count;
    }
    if (space_ptr == 0) goto word_test;
    *space_ptr = 32;
    /* @casm branch=short pad=nop */ goto word_test;
skip_word:
    if (*cur == 32) goto skip_spaces;
    /* @casm form=inc */ ++cursor;
word_test:
    cur = cursor;
    if (*cur != 0) goto skip_word;
skip_spaces:
    cur = cursor;
    if (*cur == 0) goto wrap_test;
    if (*cur != 32) goto wrap_test;
    /* @casm form=inc */ ++cursor;
    /* @casm branch=short */ goto skip_spaces;
wrap_test:
    cur = cursor;
    if (*cur != 0) {
      /* @casm branch=near */ goto find_space;
    }
  }
  line_pointers[line_count] = 0;
  if (line_count <= 0) {
    /* @casm branch=near */ goto wrap_exit;
  }
  if (/* @casm form=or */ wrapped_text_input_mode() != 0) {
    audio_paused = 0;
    music_acquire_lock(1);
  }
  timer_animation_enabled = 0;
  wrapped_text_prepare_overlay_05ec();
  turn_fill_display_surface((/* @casm form=sub-zero */ (uint8_t)0), turn_display_rect_0, turn_display_rect_1, turn_display_rect_2, turn_display_rect_3);
  turn_present_display_rect(0, 0, 0, 200, 320, 0);
  if (/* @casm form=or */ wrapped_text_input_mode() != 0) {
    while (/* @casm form=or */ music_acquire_lock(8) != 0) {
      /* @casm loc=ax */ int16_t w = wait_counter;
      /* @casm form=inc */ ++wait_counter;
      if (w >= 30000) break;
    }
    wrapped_text_release_sound_005f();
  }
  uninstall_timer_isr();
  init_mouse_driver(0, 19);
  wrapped_text_reset_video_06b3();
  (/* @casm order=rtl */ crt_putenv(line_pointers[0], (int16_t)(uint16_t)line_pointers));
  crt_puts_0712(0x00F4);
  (/* @casm form=keep-sp */ crt_exit_normal(3));
wrap_exit:
  return;
}
#endif

/* ── check_game_time.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x03242 size=42 note="Show turn message: decade milestone (8) or normal (9)." no-prologue */
void check_game_time(void) {
  /* @casm loc=dx */ int16_t rem = (int16_t)year % 10;
  if (/* @casm form=or */ rem != 0) goto ordinary;
  if (/* @casm form=dir-rm */ (int16_t)autumn != rem) goto ordinary;
  if ((int16_t)turn <= 2) goto ordinary;
  (/* @casm form=shared-call-keep-sp order=rtl */ turn_overlay_show_turn_message_10(8));
  goto done;
ordinary:
  (/* @casm form=shared-call-keep-sp order=rtl */ turn_overlay_show_turn_message_10(9));
done:
  /* @casm pad=nop */ return;
}
#endif
