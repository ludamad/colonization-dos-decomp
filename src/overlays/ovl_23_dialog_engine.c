/* VROOMM overlay 23: dialog engine, layout, rendering, and text templates.
 * Payload at executable file offset 0x6BE50, 14,848 bytes.
 * Recovered C99 retains the Borland calling conventions and exact code
 * layout through CASM annotations. ES offsets and names reflect observed
 * field accesses. Verify with scripts/check-overlay.sh 23. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#define COLONIZE_OVL23_PRIVATE_TYPES
#include "overlay_stubs.h"
#undef COLONIZE_OVL23_PRIVATE_TYPES
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#ifdef NATIVE39_BUILD
void (*g_ovl23_hover_tip_cb)(int16_t choice_id) = 0;
#endif

/* Template reader advances from prose to choices (or an input) to completion. */
enum DialogTemplateMode {
  DIALOG_TEMPLATE_TEXT = 1,
  DIALOG_TEMPLATE_CHOICES = 2,
  DIALOG_TEMPLATE_DONE = 3
};

/* Flags used by the modal event loop and frame renderer. */
enum Ovl23DialogFlags {
  DIALOG_ALLOW_EMPTY_SELECTION = 0x01,
  DIALOG_UNIT_IMAGES = 0x02,
  DIALOG_MULTI_SELECT = 0x04,
  DIALOG_NO_UNDERLAY = 0x08,
  DIALOG_BORDERLESS = 0x10,
  DIALOG_DISPLAY_ONLY = 0x20,
  DIALOG_HIDE_PORTRAIT = 0x40,
  DIALOG_HIGHLIGHT_IMAGE = 0x80,
  DIALOG_MULTI_SELECT_ALLOW_EMPTY = 0x05,
  DIALOG_BORDERLESS_NO_UNDERLAY = 0x18
};

enum Ovl23InputFlags {
  DIALOG_INPUT_REPLACE_TEXT = 0x80,
  DIALOG_INPUT_KEEP_TEXT_MASK = 0x7F
};

/* Serialized DOS allocation size, not the host sizeof the pointer-bearing view. */
enum Ovl23AllocationSizes {
  DIALOG_HEADER_BYTES = 0x96,
  DIALOG_ARENA_KIND = 0x29,
  DIALOG_CHOICE_BYTES = 24,
  DIALOG_PORTRAIT_BYTES = 20
};

struct Ovl23TextSlot {
  uint8_t text[64];
};
struct Ovl23FontStyle {
  int16_t font;
  int16_t normal_color;
  int16_t highlight_color;
  int16_t secondary_color;
  uint16_t background_color;
  uint16_t mode;
  uint32_t font_data;
};
/* Recovered dialog allocation header; field names are semantic hypotheses tied to observed offsets. */
struct Ovl23Dialog {
  int16_t result;
  uint16_t choice_count;
  uint16_t text_count;
  uint16_t image_count;
  uint16_t input_count;
  uint8_t flags;
  uint8_t reserved_0b[1];
  int16_t origin_x;
  int16_t origin_y;
  int16_t x;
  int16_t y;
  int16_t width;
  int16_t height;
  uint16_t saved_x;
  uint16_t saved_y;
  uint16_t saved_width;
  uint16_t saved_height;
  int16_t choice_width;
  int16_t choice_padding;
  int16_t text_width;
  int16_t text_spacing;
  uint16_t layout_value;
  int16_t text_offset;
  int16_t choice_offset;
  int16_t input_offset;
  int16_t layout_height;
  int16_t input_padding;
  int16_t input_width;
  int16_t input_height;
  int16_t scroll_offset;
  uint8_t reserved_3a[2];
  uint16_t colors[5];
  int16_t border_width;
  int16_t text_margin;
  uint16_t layout_state;
  uint32_t selected_item;
  uint32_t selected_image;
  uint32_t first_item;
  uint32_t first_text;
  uint32_t image_list;
  uint32_t first_input;
  uint32_t image;
  struct Ovl23Portrait far *portrait;
  uint8_t far *portrait_key;
  uint32_t last_choice;
  /* Font style prefix; its last far word-pair is the surface field below. */
  int16_t geometry[6];
  uint8_t far *surface;
  uint8_t arena[18];
};
struct Ovl23Choice {
  uint8_t flags;
  uint8_t reserved_01[1];
  int16_t accelerator;
  int16_t identifier;
  int16_t value;
  uint32_t text;
  uint8_t reserved_0c[4];
  uint32_t next;
  uint32_t previous;
};
struct Ovl23TextLine {
  uint16_t flags;
  uint32_t text;
  uint32_t next;
};
struct Ovl23Input {
  uint16_t flags;
  int16_t prompt_width;
  int16_t input_width;
  uint16_t limit;
  uint32_t prompt;
  uint32_t text;
  uint32_t next;
};
struct Ovl23Image {
  int16_t y;
  int16_t bottom;
  uint16_t sprite_group;
  uint16_t flags;
  uint32_t label;
  uint32_t destination;
  uint32_t next;
};
struct Ovl23Portrait {
  int16_t y;
  uint8_t reserved_02[2];
  int16_t x;
  uint8_t reserved_06[6];
  uint32_t resource;
  uint32_t frames;
};
struct Ovl23PortraitResource {
  uint8_t reserved_00[16];
  int16_t attachment_y;
  int16_t attachment_side;
  int16_t attachment_x;
  uint8_t reserved_16[52];
  int16_t width;
  int16_t height;
};
struct Ovl23SampleSurface {
  uint16_t height;
  uint16_t width;
  uint32_t pixels;
};
/* Byte-lane view of the low color bytes the frame helpers consume. */
struct Ovl23DialogColorBytes {
  uint8_t header[60];
  uint8_t color0;
  uint8_t color0_high;
  uint8_t color1;
  uint8_t color1_high;
  uint8_t color2;
  uint8_t color2_high;
  uint8_t color3;
  uint8_t color3_high;
  uint8_t layout[50];
  uint8_t outline_color;
};
/* Low byte of Ovl23Input.flags. */
struct Ovl23InputFlagByte {
  uint8_t flags_low;
};

/* @casm-mem addr=0x087C */
extern uint8_t dialog_game_section[];
/* @casm-mem addr=0x1F54 */
extern uint16_t dialog_choice_mask;
/* @casm-mem addr=0x1F56 */
extern uint8_t dialog_display_flags;
/* @casm-mem addr=0x1F9E */
extern uint32_t dialog_source;
/* @casm-mem addr=0x1FA2 */
extern uint16_t dialog_source_kind;
/* @casm-mem addr=0x9CD2 */
extern struct Ovl23TextSlot dialog_string_slots[];
/* @casm-mem addr=0x9CB0 */
extern uint32_t dialog_number_values[];
/* @casm-mem addr=0x1F5C */
extern int16_t dialog_primary_context;
/* @casm-mem addr=0x1F5E */
extern int16_t dialog_secondary_context;
/* @casm-mem addr=0x1F60 */
extern int16_t dialog_tertiary_context;
/* DOS call interfaces. Split-word and byte-lane views are intentional where
 * merging them would change Borland register staging or memory access width. */
/* @casm-stub addr=0x201E seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern void refresh_dialog_words(int16_t mode, int16_t redraw, int16_t refresh, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x39A9 seg=0x0000 cc=far-callee */
extern int16_t run_loaded_dialog_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x39C2 seg=0x0000 cc=far-caller */
extern void set_dialog_layout_value_trampoline(struct Ovl23Dialog far *dialog, int16_t value);
/* @casm-stub addr=0x39AE seg=0x0000 cc=far-caller */
extern struct Ovl23Choice far *append_dialog_choice_words(uint16_t offset, uint16_t segment, uint16_t text_offset, uint16_t text_segment, int16_t identifier);
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t measure_font_string(uint16_t font, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);
/* @casm-mem addr=0x1F8C */
extern uint8_t dialog_markup_chars[];
/* @casm-stub addr=0x181F:0x002C cc=far-callee reg-args=ax,dx */
extern struct Ovl23Image far *allocate_dialog_words(uint16_t bytes, uint16_t high_size, uint16_t heap_offset, uint16_t heap_segment);
/* @casm-stub addr=0x399A seg=0x0000 cc=far-caller */
extern void copy_dialog_string(uint16_t index, uint8_t far *text);
/* @casm-stub addr=0x39D1 seg=0x0000 cc=far-callee reg-args=ax */
extern struct Ovl23Choice far *find_dialog_choice(int16_t identifier, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x399F seg=0x0000 cc=far-caller reg-args=ax,dx,bx */
extern int16_t run_dialog_by_key(uint8_t *text_offset, uint16_t variant, uint8_t *section);
/* @casm-stub addr=0x39B3 seg=0x0000 cc=far-caller reg-args=ax,dx,bx */
extern struct Ovl23Dialog far *load_dialog_by_key(uint8_t *text_offset, uint16_t variant, uint8_t *section);
/* @casm-stub addr=0x201E seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern void refresh_dialog(int16_t mode, int16_t redraw, int16_t refresh, struct Ovl23Dialog far *dialog);
/* @casm-mem addr=0x1F72 */
extern uint8_t king_portrait_key[];
/* @casm-mem addr=0x1F77 */
extern uint8_t native_portrait_key[];
/* @casm-mem addr=0x1F7E */
extern uint8_t mission_portrait_key[];
/* @casm-mem addr=0x1F83 */
extern uint8_t mayor_portrait_key[];
/* @casm-mem addr=0x1F6E */
extern int16_t dialog_king_animation;
/* @casm-mem addr=0xA5AE */
extern int16_t dialog_king_frame;
/* @casm-mem addr=0xA5B0 */
extern uint32_t dialog_king_deadline;
/* @casm-mem addr=0x2008 */
extern uint16_t dialog_key_override_active;
/* @casm-mem addr=0xA5B4 */
extern uint8_t *dialog_key_override_value;
/* @casm-mem addr=0xA5B6 */
extern uint16_t dialog_key_override_extra;
/* @casm-mem addr=0x9CC8 */
extern int16_t dialog_numeric_widget;
/* @casm-mem addr=0x9820 */
extern uint8_t dialog_numeric_default_text[];
/* @casm-stub addr=0x0000 seg=0x0000 cc=near-callee reg-args=bx */
extern void set_dialog_portrait_key(uint8_t *key, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x39A4 seg=0x0000 cc=far-callee reg-args=ax,bx,dx */
extern int16_t run_numeric_dialog_override(uint8_t *file, uint8_t *section, uint8_t *value, int16_t extra);
/* @casm-mem addr=0x1FA4 */
extern uint8_t dialog_placeholder_string[];
/* @casm-mem addr=0x1FAB */
extern uint8_t dialog_placeholder_number[];
/* @casm-mem addr=0x1FB2 */
extern uint8_t dialog_placeholder_hex[];
/* @casm-mem addr=0x1FB6 */
extern uint8_t dialog_hex_padding[];
/* @casm-mem addr=0x1FB8 */
extern uint8_t dialog_placeholder_country[];
/* @casm-mem addr=0x1FC0 */
extern uint8_t dialog_placeholder_year[];
/* @casm-mem addr=0x1FC5 */
extern uint8_t dialog_literal_percent[];
/* @casm-mem addr=0x1FC7 */
extern uint8_t dialog_directive_choices_a[];
/* @casm-mem addr=0x1FCF */
extern uint8_t dialog_directive_choices_b[];
/* @casm-mem addr=0x1FD6 */
extern uint8_t dialog_directive_text[];
/* @casm-mem addr=0x1FDB */
extern uint8_t dialog_directive_surface[];
/* @casm-mem addr=0x1FE5 */
extern uint8_t dialog_directive_y[];
/* @casm-mem addr=0x1FE7 */
extern uint8_t dialog_directive_x[];
/* @casm-mem addr=0x1FE9 */
extern uint8_t dialog_directive_layout[];
/* @casm-mem addr=0x1FEF */
extern uint8_t dialog_directive_limit[];
/* @casm-mem addr=0x1FF6 */
extern uint8_t dialog_directive_disable_choices[];
/* @casm-mem addr=0x1FFF */
extern uint8_t dialog_directive_default[];
/* @casm-mem addr=0x2478 */
extern uint8_t dialog_text_filename[];
/* @casm-mem addr=0x089E */
extern uint32_t dialog_surface_handle;
/* @casm-mem addr=0x1F66 */
extern uint16_t dialog_active_portrait;
/* @casm-mem addr=0x27ED */
extern uint8_t dialog_character_class[];
/* @casm-stub addr=0x0D1D:0x08F6 cc=far-caller */
extern int16_t parse_dialog_integer(uint8_t *text);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern int16_t seek_dialog_record(uint8_t *section, uint8_t *file);
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern uint8_t *read_dialog_line(void);
/* @casm-stub addr=0x39B8 seg=0x0000 cc=far-caller */
extern struct Ovl23Dialog far *create_dialog(uint16_t arena_size, uint32_t font_handle);
/* @casm-stub addr=0x39BD seg=0x0000 cc=far-caller */
extern void append_dialog_text(struct Ovl23Dialog far *dialog, uint8_t far *text);
/* @casm-stub addr=0x39AE seg=0x0000 cc=far-caller */
extern struct Ovl23Choice far *append_dialog_choice(struct Ovl23Dialog far *dialog, uint8_t far *text, int16_t identifier);
/* @casm-stub addr=0x39E5 seg=0x0000 cc=far-caller */
extern struct Ovl23Input far *append_dialog_input(struct Ovl23Dialog far *dialog, uint8_t far *prompt, uint8_t far *initial, int16_t limit);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void release_dialog(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee note="Split-word ABI of release_dialog, used by legacy frames storing offset and segment separately." */
extern void release_dialog_words(uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x39C7 seg=0x0000 cc=far-caller */
extern void expand_dialog_placeholders_trampoline(uint8_t *text, uint8_t *output);
/* @casm-stub addr=0x0486 seg=0x0000 cc=near-callee */
extern int16_t measure_dialog_text(uint8_t far *text, struct Ovl23FontStyle far *geometry);
/* @casm-stub addr=0x0642 seg=0x0000 cc=near-callee */
extern int16_t find_dialog_accelerator(uint8_t far *text);
/* @casm-mem addr=0x1F91 */
extern uint8_t dialog_choice_prefix[];
/* @casm-mem addr=0x1F95 */
extern uint8_t dialog_input_suffix[];
/* @casm-mem addr=0x1F97 */
extern uint8_t dialog_input_width_sample[];
/* @casm-mem addr=0x1F8A */
extern uint16_t dialog_special_mode;
/* @casm-mem addr=0x1F6A */
extern uint16_t dialog_restore_suppressed;
/* @casm-mem addr=0x2F34 */
extern uint16_t dialog_footer_type;
/* @casm-mem addr=0x0831 */
extern uint8_t dialog_footer_color;
/* @casm-mem addr=0x1F56 */
extern uint16_t dialog_display_flags_word;
/* @casm-mem addr=0x1F58 */
extern int16_t dialog_default_x;
/* @casm-mem addr=0x1F5A */
extern int16_t dialog_default_y;
/* @casm-mem addr=0x1F70 */
extern uint16_t dialog_buffer_mode;
/* @casm-mem addr=0x1F3C */
extern uint16_t dialog_default_colors[5];
/* @casm-mem addr=0x1F4A */
extern uint16_t dialog_default_font_geometry[5];
/* @casm-mem addr=0x83AC */
extern uint16_t dialog_background_available;
/* @casm-stub addr=0x181F:0x029A cc=far-caller reg-args=ax,dx */
extern uint8_t far *allocate_dialog_storage(uint16_t size, uint16_t high_word);
/* @casm-stub addr=0x14C6 seg=0x0000 cc=near-callee */
extern int16_t prepare_dialog_layout(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x1198 seg=0x0000 cc=near-callee reg-args=ax */
extern int16_t draw_dialog_text_lines(int16_t mode, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x1B7C seg=0x0000 cc=near-callee reg-args=ax */
extern void draw_dialog_choices(int16_t mode, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x1E14 seg=0x0000 cc=near-callee reg-args=ax */
extern void draw_dialog_inputs(int16_t mode, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x39DB seg=0x0000 cc=far-caller */
extern void draw_dialog_portrait_trampoline(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x39F9 seg=0x0000 cc=far-caller */
extern void draw_dialog_portrait_footer_trampoline(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x39CC seg=0x0000 cc=far-caller */
extern void draw_dialog_frame(struct Ovl23Dialog far *dialog, int16_t x, int16_t y,int16_t width,int16_t height);
/* @casm-stub addr=0x1A3C seg=0x0000 cc=near-callee */
extern void restore_dialog_background(struct Ovl23Dialog far *dialog);
/* @casm-mem addr=0x1F62 */
extern uint16_t dialog_render_mode;
/* @casm-mem addr=0x1F44 */
extern uint8_t dialog_frame_border_color;
/* @casm-mem addr=0x1F48 */
extern uint8_t dialog_frame_light_color;
/* @casm-mem addr=0x1F46 */
extern uint8_t dialog_frame_shadow_color;
/* @casm-mem addr=0x2DAC */
extern uint16_t dialog_surface_offset;
/* @casm-mem addr=0x2DAE */
extern uint16_t dialog_surface_segment;
/* @casm-stub addr=0x00C2 seg=0x0000 cc=near-callee */
extern void set_mission_portrait_call(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x00EC seg=0x0000 cc=near-callee */
extern void set_mayor_portrait_call(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x0116 seg=0x0000 cc=near-callee */
extern void load_dialog_portrait_resources(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x39F4 seg=0x0000 cc=far-caller */
extern int16_t redraw_dialog(struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x181F:0x047A cc=far-caller */
extern void dialog_refresh_hook(void);
/* @casm-stub addr=0x191F:0x0FB8 cc=far-caller */
extern void close_dialog_text_resource(void);
/* @casm-stub addr=0x191F:0x0AAC cc=far-caller */
extern void dialog_audio_cleanup(void);
/* @casm-mem addr=0x1F68 */
extern uint16_t dialog_help_requested;
/* @casm-mem addr=0x0826 */
extern uint16_t dialog_timed_exit;
/* @casm-mem addr=0x1F64 */
extern uint16_t dialog_palette_pending;
/* @casm-mem addr=0x0372 */
extern uint16_t dialog_palette_mode;
/* @casm-mem addr=0x839E */
extern uint16_t dialog_saved_surface[4];
/* @casm-stub addr=0x04F6 seg=0x0000 cc=near-callee reg-args=ax,dx */
extern void set_dialog_font_colors(int16_t highlighted, int16_t secondary, struct Ovl23FontStyle far *style);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=ax,dx,bx */
extern int16_t render_dialog_glyph(int16_t x, int16_t y, uint16_t *surface, uint16_t spacing, uint8_t far *character, uint32_t font_data);
/* @casm-stub addr=0x0538 seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern int16_t render_dialog_formatted_text(int16_t x, int16_t y, int16_t flags, uint8_t far *text, struct Ovl23FontStyle far *style);
/* @casm-mem addr=0x1F9B */
extern uint8_t dialog_input_cursor_suffix[];
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void render_dialog_unit(int16_t unit, int16_t flags, int16_t x, int16_t scale, int16_t size, int16_t y);
/* @casm-mem addr=0x1F99 */
extern uint8_t dialog_word_separator[];
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void report_dialog_layout_error(uint16_t error_low, uint16_t error_high, uint16_t context, int32_t y, int32_t x);
/* @casm-mem addr=0x23F2 */
extern uint16_t dialog_palette_redirect_offset;
/* @casm-mem addr=0x23F4 */
extern uint16_t dialog_palette_redirect_segment;
/* @casm-mem addr=0x1F88 */
extern uint8_t dialog_portrait_animation_suffix[];
/* @casm-mem addr=0x1F6C */
extern uint16_t *dialog_background_tile;
/* @casm-stub addr=0x1A1F:0x0372 cc=far-caller reg-args=ax,bx */
extern uint32_t load_portrait_resource(uint16_t mode, uint8_t *name);
/* @casm-stub addr=0x191F:0x0FDE cc=far-caller */
extern void enable_portrait_cache(void);
/* @casm-stub addr=0x0D1D:0x0FB2 cc=far-caller */
extern void copy_far_bytes_from_words(uint8_t far *destination, uint16_t source_offset, uint16_t source_segment, uint16_t count);
/* @casm-stub addr=0x0D1D:0x0FB2 cc=far-caller */
extern void copy_far_bytes_to_words(uint16_t destination_offset, uint16_t destination_segment, uint8_t far *source, uint16_t count);
/* @casm-mem addr=0x200A */
extern uint8_t dialog_color_resource_name[];
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void sample_theme_color(uint16_t sprite, uint16_t *surface, int16_t x, int16_t y, uint16_t resource_offset, uint16_t resource_segment);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void upload_theme_palette(uint16_t offset, uint16_t segment);
/* @casm-mem addr=0x089E */
extern uint16_t dialog_surface_handle_low;
/* @casm-mem addr=0x08A0 */
extern uint16_t dialog_surface_handle_high;
/* @casm-mem addr=0x1F3C */
extern uint8_t dialog_default_background_color_low;
/* @casm-mem addr=0x1F3E */
extern uint8_t dialog_default_background_alt_color_low;
/* @casm-mem addr=0x1F5C */
extern uint8_t dialog_primary_context_low;
/* @casm-mem addr=0xA5B2 */
extern uint16_t dialog_king_deadline_high;
/* @casm-stub addr=0x181F:0x002C cc=far-callee reg-args=ax,dx */
extern uint32_t portrait_alloc_words(uint16_t bytes, uint16_t high_size, uint16_t heap_offset, uint16_t heap_segment);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void dialog_far_strcpy_from_words(uint8_t far *destination, uint16_t source_offset, uint16_t source_segment);
/* @casm-stub addr=0x1A1F:0x0372 cc=far-caller reg-args=bx,ax */
extern uint32_t portrait_load_resource(uint8_t *name, uint16_t mode);
/* @casm-stub addr=0x191F:0x0FD0 cc=far-caller reg-args=bx,ax */
extern uint32_t portrait_load_cached_resource(uint8_t *name, uint16_t mode);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern void dlg_blit_saved_background(int16_t x, int16_t y, int16_t width, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment, uint16_t saved_0, uint16_t saved_1, uint16_t saved_2, uint16_t saved_3);
/* @casm-stub addr=0x181F:0x00C4 cc=far-caller */
extern void dlg_blit_tiled_background(uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment, uint16_t tile_0, uint16_t tile_1, uint16_t tile_2, uint16_t tile_3, int16_t x, int16_t y, int16_t width, int16_t height, int16_t reference_x, int16_t reference_y);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void dlg_fill_background_rect(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=ax,dx,bx */
extern void dialog_set_font_colors(uint16_t color0, uint16_t foreground, uint16_t background, uint16_t mode);
/* @casm-stub addr=0x04F6 seg=0x0000 cc=near-callee reg-args=ax,dx */
extern void set_dialog_font_colors_words(int16_t highlighted, int16_t secondary, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x1A1F:0x0356 cc=far-callee reg-args=ax */
extern void init_dialog_arena_words(uint16_t kind, int32_t extent, uint16_t storage_offset, uint16_t storage_segment, uint16_t arena_offset, uint16_t arena_segment);
/* @casm-stub addr=0x39EF seg=0x0000 cc=far-caller */
extern void init_dialog_style_words(uint16_t offset, uint16_t segment, uint32_t font_data, int16_t font, int16_t normal_color, int16_t highlight_color, int16_t secondary_color, uint16_t background_color, uint16_t mode);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void choice_copy_words(uint16_t offset, uint16_t segment, uint8_t far *source);
/* @casm-stub addr=0x0D1D:0x11B4 cc=far-caller */
extern void dialog_far_strcat_words(uint16_t offset, uint16_t segment, uint8_t far *source);
/* @casm-stub addr=0x0486 seg=0x0000 cc=near-callee */
extern int16_t measure_dialog_text_split(uint16_t text_offset, uint16_t text_segment, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x0D1D:0x1010 cc=far-caller */
extern uint8_t far *choice_strchr_words(uint16_t offset, uint16_t segment, int16_t ch);
/* @casm-stub addr=0x0D1D:0x113C cc=far-caller */
extern uint16_t dialog_far_strlen_words(uint16_t text_offset, uint16_t text_segment);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void dialog_text_far_strcpy(uint16_t destination_offset, uint16_t destination_segment, uint16_t source_offset, uint16_t source_segment);
/* @casm-stub addr=0x0D1D:0x10C0 cc=far-caller */
extern void input_strncpy_words(uint16_t offset, uint16_t segment, uint8_t far *source, uint16_t limit);
/* @casm-stub addr=0x0486 seg=0x0000 cc=near-callee */
extern int16_t measure_dialog_text_words(uint8_t far *text, uint16_t geometry_offset, uint16_t geometry_segment);
/* @casm-stub addr=0x0F16 seg=0x0000 cc=near-caller */
extern uint16_t dialog_effective_font_words(uint16_t geometry_offset, uint16_t geometry_segment);
/* @casm-stub addr=0x0538 seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern int16_t render_dialog_text_words(int16_t x, int16_t y, int16_t flags, uint8_t far *text, uint16_t style_offset, uint16_t style_segment);
/* @casm-stub addr=0x116C seg=0x0000 cc=near-callee reg-args=ax,dx */
extern int16_t tl_draw_text_at(int16_t x, int16_t y, uint8_t far *text, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x116C seg=0x0000 cc=near-callee reg-args=ax,dx */
extern int16_t tl_draw_text_words(int16_t x, int16_t y, uint16_t text_offset, uint16_t text_segment, struct Ovl23Dialog far *dialog);
/* @casm-stub addr=0x0D1D:0x1010 cc=far-caller */
extern uint32_t tl_strchr_words(uint16_t text_offset, uint16_t text_segment, int16_t character);
/* @casm-stub addr=0x0D1D:0x11B4 cc=far-caller */
extern void tl_far_strcat_words(uint8_t far *destination, uint16_t source_offset, uint16_t source_segment);
/* @casm-stub addr=0x0D1D:0x11B4 cc=far-caller */
extern void tl_far_strcat(uint8_t far *destination, uint8_t far *source);
/* @casm-stub addr=0x0486 seg=0x0000 cc=near-callee reg-args=ax note="AX is not read by the callee; this view keeps the caller's live style offset in AX so the buffer address is staged in CX as in the original." */
extern int16_t tl_measure_buffer_ax(uint16_t live_style_offset, uint8_t far *text, uint16_t style_offset, uint16_t style_segment);
/* @casm-stub addr=0x1198 seg=0x0000 cc=near-callee reg-args=ax */
extern int16_t pl_measure_text_lines(int16_t draw, uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,bx,dx */
extern void dialog_restore_rect(uint16_t left, uint16_t left_again, uint16_t top, uint16_t height, uint16_t width, uint16_t top_again);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void dialog_append_unit_type_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x0150 cc=far-caller */
extern void dialog_draw_right_aligned_text(uint8_t far *text, int16_t x, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,dx,bx */
extern void draw_dialog_sprite_words(uint16_t frame, int16_t x, uint16_t *surface, int16_t y, uint16_t resource_offset, uint16_t resource_segment);
/* @casm-mem addr=0x2DA8 */
extern uint16_t dialog_surface_height;
/* @casm-mem addr=0x2DAA */
extern uint16_t dialog_surface_stride;
/* @casm-stub addr=0x033C seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern void fill_dialog_background_bytes(int16_t x, int16_t y, int16_t width, uint16_t mode, uint16_t variant, uint8_t secondary_color, uint8_t color, int16_t reference_width, int16_t reference_y, int16_t reference_x, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,dx,bx */
extern void draw_dialog_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x0538 seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern int16_t refresh_render_words(int16_t x,int16_t y,int16_t flags,uint16_t text_offset,uint16_t text_segment,uint16_t style_offset,uint16_t style_segment);
/* @casm-stub addr=0x191F:0x08B2 cc=far-callee reg-args=ax,dx,bx */
extern void dialog_frame_vline(int16_t column, int16_t first_y, int16_t last_y, uint8_t color, uint16_t rows, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x08BC cc=far-callee reg-args=ax,dx,bx */
extern void dialog_frame_hline(int16_t first_x, int16_t last_x, int16_t row, uint8_t color, uint16_t rows, uint16_t stride, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x39DB seg=0x0000 cc=far-caller */
extern void draw_dialog_portrait_words(uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-mem addr=0x07F6 */
extern uint16_t dialog_mouse_enabled;
/* @casm-mem addr=0x07F0 */
extern uint16_t dialog_mouse_visible;
/* @casm-mem addr=0x07E8 */
extern int16_t dialog_mouse_x;
/* @casm-mem addr=0x07EA */
extern int16_t dialog_mouse_y;
/* @casm-mem addr=0x07F4 */
extern uint16_t dialog_mouse_clicked;
/* @casm-mem addr=0x07E4 */
extern uint16_t dialog_mouse_right_button;
/* @casm-mem addr=0x07EE */
extern uint16_t dialog_mouse_button_held;
/* @casm-mem addr=0x314C */
extern uint8_t dialog_unit_hint_pending[];
/* @casm-stub addr=0x0042 seg=0x0000 cc=near-callee */
extern void set_primary_portrait_words(uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x39EA seg=0x0000 cc=far-caller */
extern void set_dialog_choice_value_words(uint16_t dialog_offset, uint16_t dialog_segment, int16_t identifier, int16_t value);
/* @casm-stub addr=0x39E0 seg=0x0000 cc=far-caller */
extern int16_t get_dialog_choice_value_words(uint16_t dialog_offset, uint16_t dialog_segment, int16_t identifier);
/* @casm-stub addr=0x39D6 seg=0x0000 cc=far-caller */
extern void select_dialog_image_words(uint16_t dialog_offset, uint16_t dialog_segment, uint16_t image_offset, uint16_t image_segment);
/* @casm-stub addr=0x39F4 seg=0x0000 cc=far-caller */
extern int16_t redraw_dialog_words(uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern void dialog_blit_to_saved(int16_t x, int16_t y, int16_t width, int16_t height, uint16_t saved_0, uint16_t saved_1, uint16_t saved_2, uint16_t saved_3, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
/* @casm-stub addr=0x181F:0x0466 cc=far-callee reg-args=ax */
extern void dialog_poll_mouse(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-callee reg-args=ax,dx */
extern void dialog_wait_mouse_release(int16_t mode, int16_t button_state);
/* @casm-stub addr=0x1A1F:0x0364 cc=far-callee reg-args=bx,ax,dx */
extern int16_t save_dialog_underlay_bx(uint16_t *surface, int16_t operation, int16_t extra, uint16_t height, uint16_t width, uint16_t y, uint16_t x);
/* @casm-stub addr=0x39D6 seg=0x0000 cc=far-caller */
extern void select_dialog_image_split(struct Ovl23Dialog far *dialog, uint16_t image_offset, uint16_t image_segment);
/* @casm-stub addr=0x1A1F:0x038A cc=far-callee reg-args=bx,ax,dx */
extern void restore_dialog_underlay_bx(uint16_t *surface, int16_t handle, int16_t extra, uint16_t height, uint16_t width, uint16_t y, uint16_t x);
/* @casm-stub addr=0x0D1D:0x0916 cc=far-caller */
extern uint8_t *format_dialog_long(uint32_t value, uint8_t *buffer, int16_t radix);
/* @casm-mem addr=0x538A */
extern int16_t ovl23_game_year;

/* Sprite resource header values used to attach a portrait to a dialog. */
enum Ovl23PortraitResourceOffsets {
  OVL23_PORTRAIT_ATTACHMENT_Y = 0x10,
  OVL23_PORTRAIT_ATTACHMENT_SIDE = 0x12,
  OVL23_PORTRAIT_ATTACHMENT_X = 0x14,
  OVL23_PORTRAIT_RESOURCE_WIDTH = 0x4A,
  OVL23_PORTRAIT_RESOURCE_HEIGHT = 0x4C
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23ChoiceFieldOffsets {
  OVL23_CHOICE_FLAGS = 0x0,
  OVL23_CHOICE_FLAGS_WORD = 0x0,
  OVL23_CHOICE_ACCELERATOR = 0x2,
  OVL23_CHOICE_IDENTIFIER = 0x4,
  OVL23_CHOICE_VALUE = 0x6,
  OVL23_CHOICE_NEXT_LOW_WORD = 0x10,
  OVL23_CHOICE_NEXT_HIGH_WORD = 0x12,
  OVL23_CHOICE_PREVIOUS_LOW_WORD = 0x14,
  OVL23_CHOICE_PREVIOUS_HIGH_WORD = 0x16
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23DialogFieldOffsets {
  OVL23_DIALOG_RESULT = 0x0,
  OVL23_DIALOG_CHOICE_COUNT = 0x2,
  OVL23_DIALOG_TEXT_COUNT = 0x4,
  OVL23_DIALOG_IMAGE_COUNT = 0x6,
  OVL23_DIALOG_INPUT_COUNT = 0x8,
  OVL23_DIALOG_FLAGS = 0xA,
  OVL23_DIALOG_FLAGS_WORD = 0xA,
  OVL23_DIALOG_ORIGIN_X = 0xC,
  OVL23_DIALOG_ORIGIN_Y = 0xE,
  OVL23_DIALOG_X = 0x10,
  OVL23_DIALOG_Y = 0x12,
  OVL23_DIALOG_WIDTH = 0x14,
  OVL23_DIALOG_HEIGHT = 0x16,
  OVL23_DIALOG_SAVED_X = 0x18,
  OVL23_DIALOG_SAVED_Y = 0x1A,
  OVL23_DIALOG_SAVED_WIDTH = 0x1C,
  OVL23_DIALOG_SAVED_HEIGHT = 0x1E,
  OVL23_DIALOG_CHOICE_WIDTH = 0x20,
  OVL23_DIALOG_CHOICE_PADDING = 0x22,
  OVL23_DIALOG_TEXT_WIDTH = 0x24,
  OVL23_DIALOG_TEXT_SPACING = 0x26,
  OVL23_DIALOG_LAYOUT_VALUE = 0x28,
  OVL23_DIALOG_TEXT_OFFSET = 0x2A,
  OVL23_DIALOG_CHOICE_OFFSET = 0x2C,
  OVL23_DIALOG_INPUT_OFFSET = 0x2E,
  OVL23_DIALOG_LAYOUT_HEIGHT = 0x30,
  OVL23_DIALOG_INPUT_PADDING = 0x32,
  OVL23_DIALOG_INPUT_WIDTH = 0x34,
  OVL23_DIALOG_INPUT_HEIGHT = 0x36,
  OVL23_DIALOG_SCROLL_OFFSET = 0x38,
  OVL23_DIALOG_COLORS_0 = 0x3C,
  OVL23_DIALOG_COLORS_1 = 0x3E,
  OVL23_DIALOG_COLORS_2 = 0x40,
  OVL23_DIALOG_COLORS_3 = 0x42,
  OVL23_DIALOG_COLORS_4 = 0x44,
  OVL23_DIALOG_BORDER_WIDTH = 0x46,
  OVL23_DIALOG_TEXT_MARGIN = 0x48,
  OVL23_DIALOG_LAYOUT_STATE = 0x4A,
  OVL23_DIALOG_SELECTED_ITEM_LOW_WORD = 0x4C,
  OVL23_DIALOG_SELECTED_ITEM_HIGH_WORD = 0x4E,
  OVL23_DIALOG_SELECTED_IMAGE_LOW_WORD = 0x50,
  OVL23_DIALOG_SELECTED_IMAGE_HIGH_WORD = 0x52,
  OVL23_DIALOG_FIRST_ITEM_LOW_WORD = 0x54,
  OVL23_DIALOG_FIRST_ITEM_HIGH_WORD = 0x56,
  OVL23_DIALOG_FIRST_TEXT_LOW_WORD = 0x58,
  OVL23_DIALOG_FIRST_TEXT_HIGH_WORD = 0x5A,
  OVL23_DIALOG_IMAGE_LIST_LOW_WORD = 0x5C,
  OVL23_DIALOG_IMAGE_LIST_HIGH_WORD = 0x5E,
  OVL23_DIALOG_FIRST_INPUT_LOW_WORD = 0x60,
  OVL23_DIALOG_FIRST_INPUT_HIGH_WORD = 0x62,
  OVL23_DIALOG_IMAGE_LOW_WORD = 0x64,
  OVL23_DIALOG_IMAGE_HIGH_WORD = 0x66,
  OVL23_DIALOG_PORTRAIT_LOW_WORD = 0x68,
  OVL23_DIALOG_PORTRAIT_HIGH_WORD = 0x6A,
  OVL23_DIALOG_PORTRAIT_KEY_LOW_WORD = 0x6C,
  OVL23_DIALOG_PORTRAIT_KEY_HIGH_WORD = 0x6E,
  OVL23_DIALOG_LAST_CHOICE_LOW_WORD = 0x70,
  OVL23_DIALOG_LAST_CHOICE_HIGH_WORD = 0x72,
  OVL23_DIALOG_GEOMETRY_FONT = 0x74,
  OVL23_DIALOG_SURFACE_LOW_WORD = 0x80,
  OVL23_DIALOG_SURFACE_HIGH_WORD = 0x82,
  OVL23_DIALOG_ARENA = 0x84
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23FontStyleFieldOffsets {
  OVL23_FONTSTYLE_FONT = 0x0,
  OVL23_FONTSTYLE_NORMAL_COLOR = 0x2,
  OVL23_FONTSTYLE_HIGHLIGHT_COLOR = 0x4,
  OVL23_FONTSTYLE_SECONDARY_COLOR = 0x6,
  OVL23_FONTSTYLE_FONT_DATA_LOW_WORD = 0xC,
  OVL23_FONTSTYLE_FONT_DATA_HIGH_WORD = 0xE
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23ImageFieldOffsets {
  OVL23_IMAGE_Y = 0x0,
  OVL23_IMAGE_BOTTOM = 0x2,
  OVL23_IMAGE_SPRITE_GROUP = 0x4,
  OVL23_IMAGE_FLAGS = 0x6,
  OVL23_IMAGE_LABEL_LOW_WORD = 0x8,
  OVL23_IMAGE_LABEL_HIGH_WORD = 0xA,
  OVL23_IMAGE_DESTINATION_LOW_WORD = 0xC,
  OVL23_IMAGE_DESTINATION_HIGH_WORD = 0xE,
  OVL23_IMAGE_NEXT_LOW_WORD = 0x10,
  OVL23_IMAGE_NEXT_HIGH_WORD = 0x12
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23InputFieldOffsets {
  OVL23_INPUT_FLAGS = 0x0,
  OVL23_INPUT_PROMPT_WIDTH = 0x2,
  OVL23_INPUT_INPUT_WIDTH = 0x4,
  OVL23_INPUT_LIMIT = 0x6,
  OVL23_INPUT_PROMPT_LOW_WORD = 0x8,
  OVL23_INPUT_PROMPT_HIGH_WORD = 0xA,
  OVL23_INPUT_TEXT_LOW_WORD = 0xC,
  OVL23_INPUT_TEXT_HIGH_WORD = 0xE,
  OVL23_INPUT_NEXT_LOW_WORD = 0x10,
  OVL23_INPUT_NEXT_HIGH_WORD = 0x12
};

/* Field displacements for a raw ES view; derived from the matching struct above. */
enum Ovl23TextLineFieldOffsets {
  OVL23_TEXTLINE_FLAGS = 0x0,
  OVL23_TEXTLINE_TEXT_LOW_WORD = 0x2,
  OVL23_TEXTLINE_TEXT_HIGH_WORD = 0x4,
  OVL23_TEXTLINE_NEXT_LOW_WORD = 0x6,
  OVL23_TEXTLINE_NEXT_HIGH_WORD = 0x8
};

/* Portrait keys, resources, and background rendering. */
/* @casm-func addr=0x0000 seg=0x0000 size=65 cc=near-callee reg-args=bx save-regs=si */
void set_dialog_portrait_key_impl(uint8_t *key, struct Ovl23Dialog far *dialog) {
  uint8_t *saved_key;
  uint16_t arena_offset = (uint16_t)(far_uintptr_t)dialog;
  uint16_t arena_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
  /* @casm loc=dx */ uint16_t key_segment;
  arena_offset += OVL23_DIALOG_ARENA;
  {
    uint8_t far *copy = (uint8_t far *)(/* @casm order=rtl form=sub-zero */ allocate_dialog_words((/* @casm form=inc */ ((crt_near_string_length((saved_key = key))) + 1)), 0, arena_offset, arena_segment));
    dialog->portrait_key = copy;
    key_segment = (uint16_t)((far_uintptr_t)copy >> 16);
  }
  (/* @casm order=rtl */ crt_far_strcpy((uint8_t far *)(far_uintptr_t)casm_make32(key_segment, *(uint16_t far *) & dialog->portrait_key), (uint8_t far *)saved_key));
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0042 seg=0x0000 size=127 cc=near-callee locals="uint8_t portrait_key[20], int16_t tier" */
void set_primary_portrait(struct Ovl23Dialog far *dialog) {
  uint8_t portrait_key[20];
  int16_t tier;
  if (dialog_primary_context > 7) {
    crt_strcpy(portrait_key, king_portrait_key);
    {
      int16_t active = 1;
      dialog_king_animation = active;
      dialog_king_frame = active;
    }
    {
      uint32_t deadline = get_timer_count_indirect();
      deadline += 0xf0;
      dialog_king_deadline = deadline;
    }
    /* @casm pad=nop */ goto set_key;
  }
  tier = get_percent_tier(get_2d_table_word(dialog_primary_context, display_lookup_primary_index));
  crt_strcpy(portrait_key, native_portrait_key);
  {
    uint8_t index = dialog_primary_context_low;
    portrait_key[3] += index;
    index = (uint8_t)tier;
    portrait_key[5] += index;
  }
set_key:
  set_dialog_portrait_key(portrait_key, dialog);
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x00C2 seg=0x0000 size=41 cc=near-callee locals="uint8_t portrait_key[20]" */
void set_mission_portrait(struct Ovl23Dialog far *dialog) {
  uint8_t portrait_key[20];
  crt_strcpy(portrait_key, mission_portrait_key);
  {
    uint8_t index = (uint8_t)dialog_secondary_context;
    portrait_key[3] += index;
  }
  set_dialog_portrait_key(portrait_key, dialog);
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x00EC seg=0x0000 size=41 cc=near-callee locals="uint8_t portrait_key[20]" */
void set_mayor_portrait(struct Ovl23Dialog far *dialog) {
  uint8_t portrait_key[20];
  crt_strcpy(portrait_key, mayor_portrait_key);
  {
    uint8_t index = (uint8_t)dialog_tertiary_context;
    portrait_key[3] += index;
  }
  set_dialog_portrait_key(portrait_key, dialog);
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0116 seg=0x0000 size=550 cc=near-callee save-regs=di,si locals="uint8_t saved_palette[48], uint8_t portrait_key[80], uint16_t portrait_segment, uint16_t portrait_offset, int16_t animated, uint16_t frames_segment, uint16_t frames_offset, uint16_t saved_palette_mode" */
void load_dialog_portrait_resources_impl(struct Ovl23Dialog far *dialog) {
  uint8_t saved_palette[48];
  uint8_t portrait_key[80];
  uint16_t portrait_segment;
  uint16_t portrait_offset;
  int16_t animated;
  /* @casm init=uninit */ uint16_t frames_segment;
  /* @casm init=uninit */ uint16_t frames_offset;
  uint16_t saved_palette_mode;
  uint16_t record;
  uint16_t value;
  uint16_t segment;
  uint16_t arena_offset;
  /* @casm loc=di */ uint16_t arena_segment;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_PORTRAIT_KEY_HIGH_WORD);
  /* @casm branch=near */
  if ((value |= dos_es_load16(record + OVL23_DIALOG_PORTRAIT_KEY_LOW_WORD)) == 0) goto done;
  if (dialog_primary_context > 7) {
    value = 1;
  } else {
    /* @casm form=sub-zero */ value = 0;
  }
  animated = value;
  value = record;
  segment = dos_get_es();
  value += OVL23_DIALOG_ARENA;
  /* Arrange the independent saves for post-push SI, DI staging. */
  arena_segment = dos_get_es();
  arena_offset = value;
  {
    uint32_t block = (/* @casm order=rtl */ portrait_alloc_words(DIALOG_PORTRAIT_BYTES, 0, value, segment));
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD, (uint16_t)block);
    dos_es_store16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD, (uint16_t)(block >> 16));
    value = dos_es_load16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD);
    segment = (uint16_t)(block >> 16);
  }
  portrait_offset = value;
  portrait_segment = segment;
  dos_set_es(segment);
  record = value;
  /* @casm form=sub-zero */ value = 0;
  dos_es_store16(record + 0x12, value);
  dos_es_store16(record + 0x10, value);
  if (animated != value) {
    {
      uint32_t frame_block = portrait_alloc_words(DIALOG_PORTRAIT_BYTES, 0, arena_offset, arena_segment);
      frames_offset = (uint16_t)frame_block;
      frames_segment = (uint16_t)(frame_block >> 16);
      record = portrait_offset;
      dos_set_es(portrait_segment);
      dos_es_store16(record + 0x10, (uint16_t)frame_block);
      dos_es_store16(record + 0x12, (uint16_t)(frame_block >> 16));
    }
  }
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dialog_far_strcpy_from_words((uint8_t far *)portrait_key, dos_es_load16(record + OVL23_DIALOG_PORTRAIT_KEY_LOW_WORD),
      dos_es_load16(record + OVL23_DIALOG_PORTRAIT_KEY_HIGH_WORD));
  saved_palette_mode = dialog_palette_mode;
  dialog_palette_mode = 0;
  swap_video_buffers(1);
  copy_far_bytes_from_words((uint8_t far *)saved_palette, 0xfc00, 0xa000, 48);
  dialog_palette_redirect_offset = 0xfc00;
  dialog_palette_redirect_segment = 0xa000;
  {
    uint32_t resource = (/* @casm form=sub-zero */ portrait_load_resource(portrait_key, 0));
    record = portrait_offset;
    dos_set_es(portrait_segment);
    dos_es_store16(record + 0xc, (uint16_t)resource);
    dos_es_store16(record + 0xe, (uint16_t)(resource >> 16));
    value = (uint16_t)(resource >> 16);
  }
  if ((value |= dos_es_load16(record + 0xc)) == 0) {
    enable_portrait_cache();
    dialog_buffer_mode = 1;
    {
      uint32_t resource = (/* @casm form=sub-zero */ portrait_load_cached_resource(portrait_key, 0));
      record = portrait_offset;
      dos_set_es(portrait_segment);
      dos_es_store16(record + 0xc, (uint16_t)resource);
      dos_es_store16(record + 0xe, (uint16_t)(resource >> 16));
    }
  }
  copy_far_bytes_to_words(0xfc00, 0xa000, (uint8_t far *)saved_palette, 48);
  /* @casm form=sub-zero */ value = 0;
  dialog_palette_redirect_segment = value;
  dialog_palette_redirect_offset = value;
  record = portrait_offset;
  dos_set_es(portrait_segment);
  value = dos_es_load16(record + 0xe);
  if ((value |= dos_es_load16(record + 0xc)) == 0) {
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    /* @casm form=sub-zero */ value = 0;
    dos_es_store16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD, value);
    dos_es_store16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD, value);
    goto restore_mode;
  }
  if (animated == 0) goto swap_back;
  crt_strcat(portrait_key, dialog_portrait_animation_suffix);
  if (dialog_buffer_mode == 0) {
    {
      uint32_t resource = (/* @casm form=sub-zero */ portrait_load_resource(portrait_key, 0));
      record = frames_offset;
      dos_set_es(frames_segment);
      dos_es_store16(record + 0xc, (uint16_t)resource);
      dos_es_store16(record + 0xe, (uint16_t)(resource >> 16));
    }
  }
  record = frames_offset;
  dos_set_es(frames_segment);
  value = dos_es_load16(record + 0xe);
  if ((value |= dos_es_load16(record + 0xc)) != 0) goto try_cached;
  if (dialog_buffer_mode != 0) goto try_cached;
  dialog_buffer_mode = 2;
  enable_portrait_cache();
try_cached:
  if (dialog_buffer_mode == 0) goto swap_back;
  {
    uint32_t resource = (/* @casm form=sub-zero */ portrait_load_cached_resource(portrait_key, 0));
    record = frames_offset;
    dos_set_es(frames_segment);
    dos_es_store16(record + 0xc, (uint16_t)resource);
    dos_es_store16(record + 0xe, (uint16_t)(resource >> 16));
  }
swap_back:
  swap_video_buffers(0);
  if (animated == 0) goto upload;
  record = frames_offset;
  dos_set_es(frames_segment);
  value = dos_es_load16(record + 0xe);
  if ((value |= dos_es_load16(record + 0xc)) != 0) goto upload;
  if (dialog_buffer_mode != 1) {
    record = portrait_offset;
    dos_set_es(portrait_segment);
    release_dialog_words(dos_es_load16(record + 0xc), dos_es_load16(record + 0xe));
  }
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  /* @casm form=sub-zero */ value = 0;
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD, value);
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD, value);
upload:
  upload_theme_palette(0xfc00, 0xa000);
restore_mode:
  /* @casm form=sub-zero */ value = 0;
  dialog_palette_redirect_segment = value;
  dialog_palette_redirect_offset = value;
  value = saved_palette_mode;
  dialog_palette_mode = value;
done:
  return;
}

/* @casm-func addr=0x033C seg=0x0000 size=147 cc=near-callee reg-args=ax,dx,bx spill-args=x */
void fill_dialog_background_impl(int16_t x, int16_t y, int16_t width, uint16_t mode, uint16_t variant, uint16_t secondary_color, uint16_t color, int16_t reference_width, int16_t reference_y, int16_t reference_x, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment) {
  /* x is spilled on entry but stays live in AX for the first two blits. */
  int16_t entry_x = x;
  if (dialog_background_tile == 0) goto solid;
  if ((uint8_t)color != 7) goto solid;
  if (dialog_special_mode != 0) {
    (dlg_blit_saved_background(entry_x, y, width, height, surface_height, stride, buffer_offset, buffer_segment,
        dialog_saved_surface[0], dialog_saved_surface[1], dialog_saved_surface[2], dialog_saved_surface[3]));
    return;
  }
  {
    (/* @casm order=rtl form=keep-sp */ dlg_blit_tiled_background(surface_height, stride, buffer_offset, buffer_segment,
        dialog_background_tile[0], dialog_background_tile[1], dialog_background_tile[2], dialog_background_tile[3], entry_x, y, width, height, reference_x, reference_y));
  }
  /* @casm pad=nop */ return;
solid:
  (dlg_fill_background_rect(x, y, width, (uint8_t)color, height, surface_height, stride, buffer_offset, buffer_segment));
  return;
}

/* @casm-pad bytes=1 byte=0x90 */

/* Dialog text substitutions and font styling. */
/* @casm-func addr=0x03D0 seg=0x0000 size=27 cc=far-caller label=ovl_23_thunk_0416 */
void copy_dialog_string_impl(uint16_t index, uint8_t far *source) {
  (/* @casm order=rtl */ crt_copy_far_string((uint8_t far *)(uint8_t *)(uintptr_t)((index << 6) + (uintptr_t)dialog_string_slots), source));
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x03EC seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_0438 */
void copy_indexed_resource_string(uint16_t slot, uint16_t resource_index) {
  uint8_t far *text = /* @casm form=reset-sp */ find_nth_string_in_buf(resource_index);
  copy_dialog_string(slot, text);
  return;
}

/* @casm-func addr=0x0404 seg=0x0000 size=40 cc=far-caller locals="uint8_t unit_text[80]" label=ovl_23_thunk_1AC8 */
void copy_unit_type_dialog_string(uint16_t slot, uint16_t capitalize_flag, uint16_t unit_type) {
  uint8_t unit_text[80];
  unit_text[0] = 0;
  append_unit_type_string(unit_type, capitalize_flag, unit_text);
  (copy_dialog_string(slot, (uint8_t far *)unit_text));
  return;
}

/* @casm-func addr=0x042C seg=0x0000 size=25 cc=far-caller label=ovl_23_thunk_09AE */
void set_dialog_number_value(uint16_t index, uint32_t number) {
  uint32_t value = number;
  dialog_number_values[index] = value;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0446 seg=0x0000 size=63 cc=far-caller label=ovl_23_thunk_2AE6 */
void initialize_dialog_font_style(struct Ovl23FontStyle far * item, uint32_t font_data, int16_t font, int16_t normal_color, int16_t highlight_color, int16_t secondary_color, uint16_t background_color, uint16_t mode) {
  int16_t field = font;
  item->font = field;
  field = normal_color;
  item->normal_color = field;
  field = highlight_color;
  item->highlight_color = field;
  field = secondary_color;
  item->secondary_color = field;
  field = background_color;
  item->background_color = field;
  field = mode;
  item->mode = field;
  {
    uint32_t data = font_data;
    item->font_data = data;
  }
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Strip markup before measuring a line with its current font. */
/* @casm-func addr=0x0486 seg=0x0000 size=112 cc=near-callee locals="uint8_t text_buffer[80], uint8_t *cursor, int16_t measured_width" */
int16_t measure_dialog_text_impl(uint8_t far *text, struct Ovl23FontStyle far *geometry) {
  uint8_t text_buffer[80];
  uint8_t *cursor;
  int16_t measured_width;
  uint8_t *current;
  crt_copy_far_string((uint8_t far *)text_buffer, text);
  cursor = text_buffer;
  /* @casm pad=nop */ goto check;
strip:
  {
    uint16_t ch = *current;
    if (/* @casm form=or */ crt_file_error_check(dialog_markup_chars, ch) == 0) goto skip;
  }
  {
    uint8_t *next = cursor;
    /* @casm form=inc */ ++next;
    crt_strcpy(cursor, next);
  }
  goto check;
skip:
  /* @casm form=inc */ ++cursor;
check:
  current = cursor;
  if (*current != 0) goto strip;
  {
    uint16_t offset = (uint16_t)(far_uintptr_t)geometry;
    dos_set_es((uint16_t)((far_uintptr_t)geometry >> 16));
    {
      int16_t width = measure_font_string(
          dos_es_load16(offset + OVL23_FONTSTYLE_FONT),
          (uint8_t far *)text_buffer,
          dos_es_load16(offset + OVL23_FONTSTYLE_FONT_DATA_LOW_WORD),
          dos_es_load16(offset + OVL23_FONTSTYLE_FONT_DATA_HIGH_WORD));
      measured_width = width;
      return width;
    }
  }
}

/* @casm-func addr=0x04F6 seg=0x0000 size=65 cc=near-callee reg-args=ax,dx */
void set_dialog_font_colors_impl(int16_t highlighted, int16_t secondary, struct Ovl23FontStyle far *style) {
  if (/* @casm form=or */ highlighted != 0) {
    {
      uint16_t foreground = style->highlight_color;
      /* @casm loc=bx */ uint16_t background = style->background_color;
      (/* @casm form=shared-call order=rtl */ dialog_set_font_colors(0xffff, foreground, background, style->mode));
    }
    return;
  }
  if (/* @casm form=or */ secondary != 0) {
    {
      /* @casm loc=dx */ uint16_t foreground = style->secondary_color;
      /* @casm loc=bx */ uint16_t background = style->background_color;
      (/* @casm form=shared-call order=rtl */ dialog_set_font_colors(0xffff, foreground, background, style->mode));
    }
    /* @casm pad=nop */ return;
  }
  {
    uint16_t foreground = style->normal_color;
    /* @casm loc=bx */ uint16_t background = style->background_color;
    (/* @casm form=shared-call order=rtl */ dialog_set_font_colors(0xffff, foreground, background, style->mode));
  }
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Render glyphs while interpreting color toggles and end-of-text markup. */
/* @casm-func addr=0x0538 seg=0x0000 size=265 cc=near-callee reg-args=ax,dx,bx spill-args=flags,y,x locals="uint8_t glyph[2], int16_t highlighted, uint16_t cursor_segment, uint16_t cursor_offset" */
int16_t render_dialog_formatted_text_impl(int16_t x, int16_t y, int16_t flags, uint8_t far *text, struct Ovl23FontStyle far *style) {
  uint8_t glyph[2];
  int16_t highlighted;
  uint16_t cursor_segment;
  uint16_t cursor_offset;
  uint16_t record;
  glyph[1] = 0;
  {
    int16_t work = flags;
    work &= 1;
    highlighted = work;
    int16_t mode = dialog_render_mode;
    (set_dialog_font_colors(work, mode, style));
  }
  {
    uint32_t words = (uint32_t)(far_uintptr_t)text;
    cursor_offset = (uint16_t)words;
    cursor_segment = (uint16_t)(words >> 16);
  }
loop:
  record = cursor_offset;
  dos_set_es(cursor_segment);
  /* @casm branch=near */ if (dos_es_load8(record) == 0) goto done;
  {
    int16_t ch = (int8_t)dos_es_load8(record);
    ch -= 0x7b;
    /* @casm branch=near */ if (ch == 0) goto open;
    /* @casm form=dec */ --ch;
    /* @casm branch=near */ if (ch == 0) goto done;
    /* @casm form=dec */ --ch;
    /* @casm branch=near */ if (ch == 0) goto close;
    /* @casm form=dec */ --ch;
    if (ch == 0) goto toggle;
  }
  glyph[0] = dos_es_load8(record);
  {
    int16_t end = (/* @casm order=rtl stage=after-push form=lea */ render_dialog_glyph(x, y, &dialog_surface_height, style->font, (uint8_t far *)glyph, style->font_data));
    end += style->font;
    x = end;
  }
  goto advance;
toggle:
  (/* @casm order=rtl stage=after-push */ set_dialog_font_colors(highlighted, (int16_t)((uint16_t)dialog_render_mode < 1), style));
  /* @casm form=inc */ ++cursor_offset;
  record = cursor_offset;
  dos_set_es(cursor_segment);
  glyph[0] = dos_es_load8(record);
  {
    int16_t end = (/* @casm order=rtl stage=after-push form=lea */ render_dialog_glyph(x, y, &dialog_surface_height, style->font, (uint8_t far *)glyph, style->font_data));
    record = (uint16_t)(far_uintptr_t)style;
    dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
    end += dos_es_load16(record);
    x = end;
  }
  {
    int16_t h = highlighted;
    int16_t m = dialog_render_mode;
    (/* @casm order=rtl form=shared-call-anchor */ set_dialog_font_colors_words(h, m, record, dos_get_es()));
  }
advance:
  /* @casm form=inc */ ++cursor_offset;
  goto loop;
open:
  {
    int16_t mode = 1;
    (/* @casm form=shared-call pad=nop */ set_dialog_font_colors_words(highlighted, (dialog_render_mode = mode), (uint16_t)(far_uintptr_t)style, (uint16_t)((far_uintptr_t)style >> 16)));
    goto advance;
  }
close:
  {
    int16_t mode;
    /* @casm form=sub-zero */ mode = 0;
    (/* @casm form=shared-call pad=nop */ set_dialog_font_colors_words(highlighted, (dialog_render_mode = mode), (uint16_t)(far_uintptr_t)style, (uint16_t)((far_uintptr_t)style >> 16)));
    goto advance;
  }
done:
  return x;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0642 seg=0x0000 size=141 cc=near-callee locals="int16_t accelerator, uint16_t last_mark_segment, uint16_t last_mark_offset, uint16_t frame_padding[3]" */
int16_t find_dialog_accelerator_impl(uint8_t far *text) {
  int16_t accelerator = 0;
  uint16_t last_mark_segment;
  uint16_t last_mark_offset;
  uint16_t frame_padding[3]; /* Unused words in the original ENTER frame. */
  uint16_t offset;
  uint16_t value;
  {
    uint8_t far *last_mark = crt_far_strrchr(text, '~');
    last_mark_offset = (uint16_t)(far_uintptr_t)last_mark;
    last_mark_segment = (uint16_t)((far_uintptr_t)last_mark >> 16);
  }
  {
    uint8_t far *first_mark = crt_far_strchr_and_helpers(text, '~');
    if ((uint16_t)(far_uintptr_t)first_mark == last_mark_offset) {
      if ((uint16_t)((far_uintptr_t)first_mark >> 16) == last_mark_segment) goto check_letter;
    }
    dos_set_es((uint16_t)((far_uintptr_t)first_mark >> 16));
    offset = (uint16_t)(far_uintptr_t)first_mark;
  }
  if (dos_es_load8(offset + 1) != 'F') goto check_letter;
  offset = last_mark_offset;
  dos_set_es(last_mark_segment);
  {
    /* @casm loc=bl */ uint8_t ch = dos_es_load8(offset + 1);
    offset = (uint16_t)ch;
  }
  if ((dialog_character_class[offset] & 4) == 0) goto check_letter;
  /* @casm form=lea */ value = offset + 0x10a;
  goto save;
check_letter:
  value = last_mark_segment;
  if ((value |= last_mark_offset) == 0) goto done;
  offset = last_mark_offset;
  dos_set_es(last_mark_segment);
  {
    /* @casm loc=bl */ uint8_t ch = dos_es_load8(offset + 1);
    offset = (uint16_t)ch;
  }
  if ((dialog_character_class[offset] & 2) != 0) {
    value = offset;
    value -= 0x20;
    /* @casm pad=nop */ goto save;
  }
  offset = last_mark_offset;
  value = dos_es_load8(offset + 1);
save:
  accelerator = value;
done:
  return accelerator;
}

/* @casm-pad bytes=1 byte=0x90 */

/* Allocate a dialog and its private node arena; manage choices and fields. */
/* @casm-func addr=0x06D0 seg=0x0000 size=458 cc=far-caller locals="uint16_t frame_padding_02, uint16_t frame_padding_04, uint16_t dialog_segment, uint16_t dialog_offset, uint16_t frame_padding_0a, uint16_t frame_padding_0c, uint16_t allocation_segment, uint16_t allocation_offset, uint16_t result_segment, uint16_t result_offset" label=ovl_23_thunk_123C */
struct Ovl23Dialog far *create_dialog_impl(uint16_t arena_size, uint32_t font_handle) {
  uint16_t frame_padding_02, frame_padding_04;
  uint16_t dialog_segment, dialog_offset;
  uint16_t frame_padding_0a, frame_padding_0c;
  uint16_t allocation_segment, allocation_offset, result_segment, result_offset;
#ifndef __CASM__
  (void)sizeof(frame_padding_02);
  (void)sizeof(frame_padding_04);
  (void)sizeof(frame_padding_0a);
  (void)sizeof(frame_padding_0c);
#endif
  uint16_t work;
  uint16_t record;
  uint16_t aux;
  uint16_t other;
  /* @casm form=sub-zero */ work = 0;
  result_segment = work;
  result_offset = work;
  dialog_king_animation = work;
  dialog_buffer_mode = work;
  work = arena_size;
  work += DIALOG_HEADER_BYTES;
  /* @casm form=sub-zero */ other = 0;
  {
    uint32_t block = (uint32_t)(far_uintptr_t)allocate_dialog_storage(work, other);
    allocation_offset = (uint16_t)block;
    allocation_segment = (uint16_t)(block >> 16);
    other = (uint16_t)(block >> 16);
    if ((other |= (uint16_t)block) == 0) {
      /* @casm branch=near */ goto cleanup;
    }
    work = (uint16_t)block;
  }
  other = allocation_segment;
  dialog_offset = work;
  dialog_segment = other;
  work += DIALOG_HEADER_BYTES;
  aux = dialog_offset;
  record = other;
  aux += OVL23_DIALOG_ARENA;
  (/* @casm order=rtl */ init_dialog_arena_words(DIALOG_ARENA_KIND, (int32_t)(int16_t)arena_size, work, other, aux, record));
  record = dialog_offset;
  dos_set_es(dialog_segment);
  /* @casm form=sub-zero */ work = 0;
  dos_es_store16(record + OVL23_DIALOG_SELECTED_ITEM_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_SELECTED_ITEM_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_SELECTED_IMAGE_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_SELECTED_IMAGE_LOW_WORD, work);
  work = dialog_display_flags_word;
  dos_es_store16(record + OVL23_DIALOG_FLAGS_WORD, work);
  work = dialog_default_x;
  dos_es_store16(record + OVL23_DIALOG_ORIGIN_X, work);
  work = dialog_default_y;
  dos_es_store16(record + OVL23_DIALOG_ORIGIN_Y, work);
  work = 0xffff;
  dialog_default_x = work;
  dialog_default_y = work;
  dos_es_store16(record + OVL23_DIALOG_LAYOUT_VALUE, 0x50);
  work = 4;
  dos_es_store16(record + OVL23_DIALOG_CHOICE_PADDING, work);
  dos_es_store16(record + OVL23_DIALOG_INPUT_PADDING, work);
  work = dialog_default_colors[0];
  dos_es_store16(record + OVL23_DIALOG_COLORS_0, work);
  work = dialog_default_colors[1];
  dos_es_store16(record + OVL23_DIALOG_COLORS_1, work);
  work = dialog_default_colors[2];
  dos_es_store16(record + OVL23_DIALOG_COLORS_2, work);
  work = dialog_default_colors[3];
  dos_es_store16(record + OVL23_DIALOG_COLORS_3, work);
  work = dialog_default_colors[4];
  dos_es_store16(record + OVL23_DIALOG_COLORS_4, work);
  work = (((uint16_t)dos_es_load8(record + OVL23_DIALOG_FLAGS) & DIALOG_BORDERLESS));
  aux = -(int16_t)(work < 1);
  aux &= 3;
  dos_es_store16(record + OVL23_DIALOG_BORDER_WIDTH, aux);
  work = (-(int16_t)(work < 1)) & 2;
  dos_es_store16(record + OVL23_DIALOG_TEXT_MARGIN, work);
  /* @casm form=sub-zero */ work = 0;
  dos_es_store16(record + OVL23_DIALOG_FIRST_ITEM_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_FIRST_ITEM_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_FIRST_TEXT_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_FIRST_TEXT_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_IMAGE_LIST_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_IMAGE_LIST_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_FIRST_INPUT_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_FIRST_INPUT_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_LAST_CHOICE_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_LAST_CHOICE_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_IMAGE_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_IMAGE_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_KEY_HIGH_WORD, work);
  dos_es_store16(record + OVL23_DIALOG_PORTRAIT_KEY_LOW_WORD, work);
  uint16_t geometry4 = dialog_default_font_geometry[4];
  uint16_t geometry3 = dialog_default_font_geometry[3];
  uint16_t geometry2 = dialog_default_font_geometry[2];
  uint16_t geometry1 = dialog_default_font_geometry[1];
  uint16_t geometry0 = dialog_default_font_geometry[0];
  dos_es_store16(record + OVL23_DIALOG_RESULT, work);
  dos_es_store16(record + OVL23_DIALOG_CHOICE_COUNT, work);
  dos_es_store16(record + OVL23_DIALOG_TEXT_COUNT, work);
  dos_es_store16(record + OVL23_DIALOG_IMAGE_COUNT, work);
  dos_es_store16(record + OVL23_DIALOG_INPUT_COUNT, work);
  dialog_display_flags_word = work;
  dos_es_store16(record + OVL23_DIALOG_CHOICE_WIDTH, work);
  dos_es_store16(record + OVL23_DIALOG_TEXT_WIDTH, work);
  dos_es_store16(record + OVL23_DIALOG_TEXT_SPACING, work);
  dos_es_store16(record + OVL23_DIALOG_TEXT_OFFSET, work);
  dos_es_store16(record + OVL23_DIALOG_CHOICE_OFFSET, work);
  dos_es_store16(record + OVL23_DIALOG_INPUT_OFFSET, work);
  dos_es_store16(record + OVL23_DIALOG_LAYOUT_HEIGHT, work);
  dos_es_store16(record + OVL23_DIALOG_INPUT_WIDTH, work);
  dos_es_store16(record + OVL23_DIALOG_INPUT_HEIGHT, work);
  dos_es_store16(record + OVL23_DIALOG_SCROLL_OFFSET, work);
  dos_es_store16(record + OVL23_DIALOG_LAYOUT_STATE, work);
  (/* @casm order=rtl */ init_dialog_style_words(/* @casm form=lea */ (record + OVL23_DIALOG_GEOMETRY_FONT), dos_get_es(), font_handle, work, geometry0, geometry1, geometry2, geometry3, geometry4));
  if (dialog_background_available == 0) {
    ((uint8_t far *)(far_uintptr_t)casm_make32(dialog_segment, dialog_offset))[OVL23_DIALOG_FLAGS] |= DIALOG_HIGHLIGHT_IMAGE;
  }
  work = dialog_offset;
  other = dialog_segment;
  result_offset = work;
  result_segment = other;
cleanup:
  work = allocation_segment;
  if ((work |= allocation_offset) == 0) goto done;
  work = result_offset;
  other = result_segment;
  if (allocation_offset == work) {
    if (allocation_segment == other) goto done;
  }
  release_dialog_words(allocation_offset, allocation_segment);
done:
  return (struct Ovl23Dialog far *)(far_uintptr_t)casm_make32(result_segment, result_offset);
}

/* Find a choice by identifier, following the arena-linked choice list. */
/* @casm-func addr=0x089A seg=0x0000 size=96 cc=far-callee reg-args=ax spill-args=identifier locals="int16_t found, uint16_t choice_segment, uint16_t choice_offset, uint16_t result_segment, uint16_t result_offset" label=ovl_23_thunk_2A9E */
struct Ovl23Choice far *find_dialog_choice_impl(int16_t identifier, struct Ovl23Dialog far *dialog) {
  int16_t found = 0;
  uint16_t choice_segment;
  uint16_t choice_offset;
  uint16_t result_segment;
  uint16_t result_offset;
  /* @casm form=sub-zero */ uint16_t next_offset = 0;
  uint16_t offset;
  uint16_t next_segment;
  result_segment = next_offset;
  result_offset = next_offset;
  offset = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  next_offset = dos_es_load16(offset + OVL23_DIALOG_FIRST_ITEM_LOW_WORD);
  next_segment = dos_es_load16(offset + OVL23_DIALOG_FIRST_ITEM_HIGH_WORD);
  /* @casm pad=nop */ goto save_choice;
check_choice:
  next_offset = choice_segment;
  if ((next_offset |= choice_offset) == 0) goto done;
  next_offset = identifier;
  offset = choice_offset;
  dos_set_es(choice_segment);
  if (dos_es_load16(offset + OVL23_CHOICE_IDENTIFIER) == next_offset) {
    found = 1;
    result_offset = offset;
    result_segment = dos_get_es();
    /* @casm pad=nop */ goto check_found;
  }
  next_offset = dos_es_load16(offset + OVL23_CHOICE_NEXT_LOW_WORD);
  next_segment = dos_es_load16(offset + OVL23_CHOICE_NEXT_HIGH_WORD);
save_choice:
  choice_offset = next_offset;
  choice_segment = next_segment;
check_found:
  if (found == 0) goto check_choice;
done:
  return (struct Ovl23Choice far *)(far_uintptr_t)(((uint32_t)result_segment << 16) | result_offset);
}

/* @casm-func addr=0x08FA seg=0x0000 size=47 cc=far-caller locals="struct Ovl23Choice far *choice" label=ovl_23_thunk_11B6 */
void set_dialog_choice_flag_one(struct Ovl23Dialog far * dialog, int16_t identifier, int16_t enabled) {
  struct Ovl23Choice far *found = find_dialog_choice(identifier, dialog);
  struct Ovl23Choice far *choice = found;
  if (enabled != 0) {
    choice->flags |= 1;
    return;
  }
  choice->flags &= 254;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x092A seg=0x0000 size=47 cc=far-caller locals="struct Ovl23Choice far *choice" label=ovl_23_thunk_133C */
void set_dialog_choice_flag_two(struct Ovl23Dialog far * dialog, int16_t identifier, int16_t enabled) {
  struct Ovl23Choice far *found = find_dialog_choice(identifier, dialog);
  struct Ovl23Choice far *choice = found;
  if (enabled != 0) {
    choice->flags |= 2;
    return;
  }
  choice->flags &= 253;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x095A seg=0x0000 size=48 cc=far-caller locals="uint16_t choice_segment, uint16_t choice_offset" */
void clear_all_dialog_choice_flag_one(struct Ovl23Dialog far *dialog) {
  uint16_t choice_segment;
  uint16_t choice_offset;
  uint16_t offset = (uint16_t)(far_uintptr_t)dialog;
  uint16_t next_offset;
  uint16_t next_segment;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  next_offset = dos_es_load16(offset + OVL23_DIALOG_FIRST_ITEM_LOW_WORD);
  next_segment = dos_es_load16(offset + OVL23_DIALOG_FIRST_ITEM_HIGH_WORD);
again:
  choice_offset = next_offset;
  choice_segment = next_segment;
  next_offset = next_segment;
  if ((next_offset |= choice_offset) != 0) {
    offset = choice_offset;
    dos_set_es(choice_segment);
    dos_es_store8(offset, dos_es_load8(offset) & 254);
    next_offset = dos_es_load16(offset + OVL23_CHOICE_NEXT_LOW_WORD);
    next_segment = dos_es_load16(offset + OVL23_CHOICE_NEXT_HIGH_WORD);
    /* @casm pad=nop */ goto again;
  }
  return;
}

/* @casm-func addr=0x098A seg=0x0000 size=47 cc=far-caller locals="int16_t result, struct Ovl23Choice far *choice" label=ovl_23_thunk_2AC2 */
int16_t get_dialog_choice_value(struct Ovl23Dialog far * dialog, int16_t identifier) {
  int16_t result = 0;
  struct Ovl23Choice far *candidate = find_dialog_choice(identifier, dialog);
  struct Ovl23Choice far *choice = candidate;
  if (/* @casm form=or */ candidate != 0) {
    result = choice->value;
  }
  return result;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x09BA seg=0x0000 size=39 cc=far-caller locals="struct Ovl23Choice far *choice" label=ovl_23_thunk_2ADA */
void set_dialog_choice_value(struct Ovl23Dialog far * dialog, int16_t identifier, int16_t value) {
  struct Ovl23Choice far *candidate = find_dialog_choice(identifier, dialog);
  struct Ovl23Choice far *choice = candidate;
  if (/* @casm form=or */ candidate != 0) {
    {
      int16_t new_value = value;
      choice->value = new_value;
    }
  }
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x09E2 seg=0x0000 size=29 cc=far-caller label=ovl_23_thunk_18EC */
void select_dialog_choice(struct Ovl23Dialog far * dialog, int16_t identifier) {
  struct Ovl23Choice far *choice = find_dialog_choice(identifier, dialog);
  dialog->selected_item = (far_uintptr_t)choice;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Append a choice, allocate its string, and update the widest choice. */
/* @casm-func addr=0x0A00 seg=0x0000 size=488 cc=far-caller save-regs=si locals="int16_t width, uint8_t choice_prefix[20], int16_t prefix_length, uint16_t previous_segment, uint16_t previous_offset, uint16_t choice_segment, uint16_t choice_offset" label=ovl_23_thunk_1176 */
struct Ovl23Choice far *append_dialog_choice_impl(struct Ovl23Dialog far *dialog, uint8_t far *text, int16_t identifier) {
  int16_t width;
  uint8_t choice_prefix[20];
  int16_t prefix_length;
  uint16_t previous_segment, previous_offset, choice_segment, choice_offset;
  uint16_t offset;
  uint16_t segment;
  uint16_t view;
  {
    uint32_t first = dialog->first_item;
    choice_offset = (uint16_t)first;
    choice_segment = (uint16_t)(first >> 16);
    segment = (uint16_t)(first >> 16);
  }
  /* @casm form=sub-zero */ offset = 0;
  previous_segment = offset;
  previous_offset = offset;
scan:
  offset = segment;
  if ((offset |= choice_offset) != 0) {
    offset = choice_offset;
    previous_offset = offset;
    previous_segment = segment;
    dos_set_es(segment);
    view = offset;
    offset = dos_es_load16(view + 0x10);
    segment = dos_es_load16(view + 0x12);
    choice_offset = offset;
    choice_segment = segment;
    goto scan;
  }
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    uint32_t result = (uint32_t)(far_uintptr_t)allocate_dialog_words(DIALOG_CHOICE_BYTES, 0, heap_offset, heap_segment);
    choice_offset = (uint16_t)result;
    choice_segment = (uint16_t)(result >> 16);
    segment = (uint16_t)(result >> 16);
  }
  offset = previous_segment;
  if ((offset |= previous_offset) != 0) {
    view = choice_offset;
    dos_set_es(choice_segment);
    offset = dos_get_es();
    {
      uint16_t saved = previous_offset;
      dos_set_es(previous_segment);
      dos_es_store16(saved + 0x10, view);
      dos_es_store16(saved + 0x12, offset);
    }
    dos_set_es(offset);
    offset = previous_offset;
    segment = previous_segment;
    dos_es_store16(view + 0x14, offset);
    dos_es_store16(view + 0x16, segment);
  } else {
    offset = choice_offset;
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(view + 0x54, offset);
    dos_es_store16(view + 0x56, segment);
    dos_es_store16(view + 0x4c, offset);
    dos_es_store16(view + 0x4e, segment);
    dos_set_es(segment);
    view = offset;
    /* @casm form=sub-zero */ offset = 0;
    dos_es_store16(view + 0x16, offset);
    dos_es_store16(view + 0x14, offset);
  }
  offset = choice_offset;
  segment = choice_segment;
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(view + 0x70, offset);
  dos_es_store16(view + 0x72, segment);
  if ((dos_es_load8(view + 0xa) & DIALOG_MULTI_SELECT) != 0) {
    prefix_length = 3;
    crt_strcpy(choice_prefix, dialog_choice_prefix);
  } else {
    prefix_length = 0;
    choice_prefix[0] = 0;
  }
  {
    /* @casm form=sub-zero */ uint16_t zero = 0;
    ((uint16_t far *)((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset)))[9] = zero;
    ((uint16_t far *)((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset)))[8] = zero;
    ((uint16_t far *)((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset)))[0] = zero;
    ((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset))->value = zero;
  }
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    uint32_t copy = (uint32_t)(far_uintptr_t)(/* @casm order=rtl form=sub-zero */ allocate_dialog_words((/* @casm form=inc */ ((dialog_far_strlen_words((uint16_t)(far_uintptr_t)text, (uint16_t)((far_uintptr_t)text >> 16))) + prefix_length + 1)), 0, heap_offset, heap_segment));
    view = choice_offset;
    dos_set_es(choice_segment);
    dos_es_store16(view + 8, (uint16_t)copy);
    dos_es_store16(view + 0xa, (uint16_t)(copy >> 16));
  }
  (choice_copy_words(dos_es_load16(view + 8), dos_es_load16(view + 0xa), (uint8_t far *)choice_prefix));
  view = choice_offset;
  dos_set_es(choice_segment);
  (/* @casm order=rtl stage=after-push */ dialog_far_strcat_words(dos_es_load16(view + 8), dos_es_load16(view + 0xa), text));
  if (/* @casm form=cmp-zero */ text[0] == 0) {
    ((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset))->flags |= 1;
  }
  offset = identifier;
  view = choice_offset;
  dos_set_es(choice_segment);
  dos_es_store16(view + 4, offset);
  offset = find_dialog_accelerator(text);
  view = choice_offset;
  dos_set_es(choice_segment);
  dos_es_store16(view + 2, offset);
  offset = (uint16_t)(far_uintptr_t)dialog;
  segment = (uint16_t)((far_uintptr_t)dialog >> 16);
  offset += 0x74;
  width = (measure_dialog_text_split(dos_es_load16(view + 8), dos_es_load16(view + 0xa), offset, segment));
  width += (dialog->text_margin << 1) + dialog->choice_padding;
  {
    /* @casm loc=si */ uint16_t saved = choice_offset;
    dos_set_es(choice_segment);
    uint32_t hit = (uint32_t)(far_uintptr_t)(/* @casm order=rtl stage=after-push */ choice_strchr_words(dos_es_load16(saved + 8), dos_es_load16(saved + 0xa), '|'));
    segment = (uint16_t)(hit >> 16);
    if ((segment |= (uint16_t)hit) == 0) goto compare_width;
  }
  width += dialog->choice_padding;
compare_width:
  {
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    int16_t max_width = dos_es_load16(view + 0x20);
    if (max_width < width) max_width = width;
    dos_es_store16(view + 0x20, max_width);
  }
  dos_es_store16(view + 2, /* @casm form=inc */ (dos_es_load16(view + 2) + 1));
  return ((struct Ovl23Choice far *)(far_uintptr_t)casm_make32(choice_segment, choice_offset));
}

/* @casm-func addr=0x0BE8 seg=0x0000 size=58 cc=far-caller locals="struct Ovl23Choice far *choice" label=ovl_23_thunk_2AFE */
struct Ovl23Choice far *append_dialog_choice_with_value(struct Ovl23Dialog far *dialog, uint8_t far *text, int16_t identifier, int16_t value) {
  /* @casm save=none */
  struct Ovl23Choice far *choice;
  uint16_t dialog_offset = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store8(dialog_offset + OVL23_DIALOG_FLAGS, dos_es_load8(dialog_offset + OVL23_DIALOG_FLAGS) | DIALOG_MULTI_SELECT_ALLOW_EMPTY);
  {
    struct Ovl23Choice far *candidate = append_dialog_choice_words(
        dialog_offset, dos_get_es(), (uint16_t)(far_uintptr_t)text,
        (uint16_t)((far_uintptr_t)text >> 16), identifier);
    choice = candidate;
    if (/* @casm form=or */ candidate == 0) goto done;
  }
  {
    int16_t initial = value;
    choice->value = initial;
  }
done:
  return choice;
}

/* @casm-func addr=0x0C22 seg=0x0000 size=15 cc=far-caller label=ovl_23_thunk_18D2 */
void set_dialog_layout_value(struct Ovl23Dialog far *dialog, uint16_t value) {
  uint16_t layout_value = value;
  dialog->layout_value = layout_value;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0C32 seg=0x0000 size=274 cc=far-caller save-regs=si locals="uint16_t previous_segment, uint16_t previous_offset, struct Ovl23TextLine far *line" label=ovl_23_thunk_18C6 */
struct Ovl23TextLine far *append_dialog_text_impl(struct Ovl23Dialog far *dialog, uint16_t text_offset, uint16_t text_segment) {
  uint16_t previous_segment;
  uint16_t previous_offset;
  struct Ovl23TextLine far *line;
  uint16_t next_offset;
  uint16_t next_segment;
  uint16_t offset;
  {
    uint32_t first = dialog->first_text;
    line = (struct Ovl23TextLine far *)(far_uintptr_t)first;
    next_segment = (uint16_t)(first >> 16);
  }
  /* @casm form=sub-zero */ next_offset = 0;
  previous_segment = next_offset;
  previous_offset = next_offset;
again:
  next_offset = next_segment;
  if ((next_offset |= (uint16_t)(far_uintptr_t)line) != 0) {
    next_offset = (uint16_t)(far_uintptr_t)line;
    previous_offset = next_offset;
    previous_segment = next_segment;
    dos_set_es(next_segment);
    offset = next_offset;
    next_offset = dos_es_load16(offset + OVL23_TEXTLINE_NEXT_LOW_WORD);
    next_segment = dos_es_load16(offset + OVL23_TEXTLINE_NEXT_HIGH_WORD);
    line = (struct Ovl23TextLine far *)(far_uintptr_t)(((uint32_t)next_segment << 16) | next_offset);
    goto again;
  }
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    {
      uint32_t created = (far_uintptr_t)allocate_dialog_words(10, 0, heap_offset, heap_segment);
      line = (struct Ovl23TextLine far *)(far_uintptr_t)created;
      next_segment = (uint16_t)(created >> 16);
    }
  }
  next_offset = previous_segment;
  if ((next_offset |= previous_offset) != 0) {
    next_offset = (uint16_t)(far_uintptr_t)line;
    ((struct Ovl23TextLine far *)(far_uintptr_t)(((uint32_t)previous_segment << 16) | previous_offset))->next = ((uint32_t)next_segment << 16) | next_offset;
  } else {
    next_offset = (uint16_t)(far_uintptr_t)line;
    dialog->first_text = ((uint32_t)next_segment << 16) | next_offset;
  }
  {
    /* @casm form=sub-zero */ uint16_t zero = 0;
    ((uint16_t far *)line)[4] = zero;
    ((uint16_t far *)line)[3] = zero;
    ((uint16_t far *)line)[0] = zero;
  }
  {
    /* @casm loc=si */ uint16_t view = text_offset;
    dos_set_es(text_segment);
    if (dos_es_load8(view) != 0x5e) goto measure;
  }
  /* @casm form=inc */ ++text_offset;
  {
    uint16_t peek = text_offset;
    if (dos_es_load8(peek) != 0x5e) goto marked;
  }
  {
    /* @casm loc=si */ uint16_t flagged = (uint16_t)(far_uintptr_t)line;
    dos_set_es((uint16_t)((far_uintptr_t)line >> 16));
    dos_es_store16(flagged, 1);
  }
  {
    uint16_t skip_offset = text_offset;
    uint16_t skip_segment = text_segment;
    /* @casm form=inc */ ++skip_offset;
    text_offset = skip_offset;
  }
  /* @casm pad=nop */ goto measure;
marked:
  ((uint8_t far *)line)[0] |= 2;
measure:
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    {
      uint32_t copy = (far_uintptr_t)(/* @casm order=rtl form=sub-zero */ allocate_dialog_words(/* @casm form=inc */ (dialog_far_strlen_words(text_offset, text_segment) + 1), 0, heap_offset, heap_segment));
      line->text = copy;
      (/* @casm order=rtl */ dialog_text_far_strcpy(((uint16_t far *)line)[1], (uint16_t)(copy >> 16), text_offset, text_segment));
    }
  }
  /* @casm form=inc */ ++dialog->text_count;
  return line;
}

/* Allocate a prompt and editable text buffer in the dialog arena. */
/* @casm-func addr=0x0D44 seg=0x0000 size=465 cc=far-caller save-regs=di,si locals="int16_t frame_padding, uint16_t input_segment, uint16_t input_offset, uint16_t previous_segment, uint16_t previous_offset, uint16_t geometry_segment, uint16_t geometry_offset" label=ovl_23_thunk_2ACE */
struct Ovl23Input far *append_dialog_input_impl(struct Ovl23Dialog far *dialog, uint8_t far *prompt, uint8_t far *initial, uint16_t limit) {
  int16_t frame_padding;
#ifndef __CASM__
  (void)sizeof(frame_padding);
#endif
  uint16_t input_segment, input_offset, previous_segment, previous_offset, geometry_segment, geometry_offset;
  uint16_t offset;
  uint16_t segment;
  uint16_t view;
  {
    uint32_t first = dialog->first_input;
    input_offset = (uint16_t)first;
    input_segment = (uint16_t)(first >> 16);
    segment = (uint16_t)(first >> 16);
  }
  /* @casm form=sub-zero */ offset = 0;
  previous_segment = offset;
  previous_offset = offset;
scan:
  offset = segment;
  if ((offset |= input_offset) != 0) {
    offset = input_offset;
    previous_offset = offset;
    previous_segment = segment;
    dos_set_es(segment);
    view = offset;
    offset = dos_es_load16(view + 0x10);
    segment = dos_es_load16(view + 0x12);
    input_offset = offset;
    input_segment = segment;
    /* @casm pad=nop */ goto scan;
  }
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    uint32_t result = (uint32_t)(far_uintptr_t)allocate_dialog_words(20, 0, heap_offset, heap_segment);
    input_offset = (uint16_t)result;
    input_segment = (uint16_t)(result >> 16);
    segment = (uint16_t)(result >> 16);
  }
  offset = previous_segment;
  if ((offset |= previous_offset) != 0) {
    offset = input_offset;
    view = previous_offset;
    dos_set_es(previous_segment);
    dos_es_store16(view + 0x10, offset);
    dos_es_store16(view + 0x12, segment);
  } else {
    offset = input_offset;
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(view + 0x60, offset);
    dos_es_store16(view + 0x62, segment);
  }
  view = input_offset;
  dos_set_es(input_segment);
  /* @casm form=sub-zero */ offset = 0;
  dos_es_store16(view + 0x12, offset);
  dos_es_store16(view + 0x10, offset);
  dos_es_store16(view, offset);
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    /* @casm loc=si */ uint16_t saved_offset;
    /* @casm loc=di */ uint16_t saved_segment;
    heap_offset += OVL23_DIALOG_ARENA;
    saved_segment = heap_segment;
    saved_offset = heap_offset;
    {
      uint32_t block = (uint32_t)(far_uintptr_t)(/* @casm order=rtl form=sub-zero */ allocate_dialog_words((/* @casm form=inc */ ((/* @casm form=inc */ (crt_far_strlen_and_helpers(prompt) + 1)) + 1)), 0, heap_offset, heap_segment));
      view = input_offset;
      dos_set_es(input_segment);
      dos_es_store16(view + 8, (uint16_t)block);
      dos_es_store16(view + 0xa, (uint16_t)(block >> 16));
      segment = (uint16_t)(block >> 16);
    }
    (choice_copy_words(dos_es_load16(view + 8), segment, prompt));
    view = input_offset;
    dos_set_es(input_segment);
    (/* @casm order=rtl stage=after-push */ dialog_far_strcat_words(dos_es_load16(view + 8), dos_es_load16(view + 0xa), (uint8_t far *)dialog_input_suffix));
    offset = (uint16_t)(far_uintptr_t)dialog;
    segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    offset += 0x74;
    view = input_offset;
    dos_set_es(input_segment);
    geometry_offset = offset;
    geometry_segment = segment;
    offset = (/* @casm order=rtl stage=after-push */ measure_dialog_text_split(dos_es_load16(view + 8), dos_es_load16(view + 0xa), offset, segment));
    view = input_offset;
    dos_set_es(input_segment);
    dos_es_store16(view + 2, offset);
    offset = limit;
    dos_es_store16(view + 6, offset);
    /* @casm form=inc */ ++offset;
    {
      int32_t size = (int32_t)(int16_t)offset;
      uint32_t block = (uint32_t)(far_uintptr_t)(/* @casm order=rtl */ allocate_dialog_words((uint16_t)size, (uint16_t)((uint32_t)size >> 16), saved_offset, saved_segment));
      view = input_offset;
      dos_set_es(input_segment);
      dos_es_store16(view + 0xc, (uint16_t)block);
      dos_es_store16(view + 0xe, (uint16_t)(block >> 16));
    }
  }
  ((struct Ovl23Input far *)(far_uintptr_t)casm_make32(input_segment, input_offset))->input_width = (int16_t)(measure_dialog_text((uint8_t far *)dialog_input_width_sample, (struct Ovl23FontStyle far *)(far_uintptr_t)casm_make32(geometry_segment, geometry_offset)) * (int16_t)limit);
  {
    int16_t width = ((struct Ovl23Input far *)(far_uintptr_t)casm_make32(input_segment, input_offset))->prompt_width + ((struct Ovl23Input far *)(far_uintptr_t)casm_make32(input_segment, input_offset))->input_width + 10;
    /* @casm loc=si */ uint16_t record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    if (width < (int16_t)dos_es_load16(record + 0x34)) width = dos_es_load16(record + 0x34);
    dos_es_store16(record + 0x34, width);
  }
  offset = (uint16_t)((far_uintptr_t)initial >> 16);
  if ((offset |= (uint16_t)(far_uintptr_t)initial) == 0) {
    view = input_offset;
    dos_set_es(input_segment);
    {
      uint16_t high = dos_es_load16(view + 0xe);
      view = dos_es_load16(view + 0xc);
      dos_set_es(high);
    }
    dos_es_store8(view, 0);
    goto finish;
  }
  view = input_offset;
  dos_set_es(input_segment);
  (/* @casm order=rtl stage=after-push */ input_strncpy_words(dos_es_load16(view + 0xc), dos_es_load16(view + 0xe), initial, limit));
  view = input_offset;
  dos_set_es(input_segment);
  {
    uint16_t high = dos_es_load16(view + 0xe);
    view = dos_es_load16(view + 0xc);
    dos_set_es(high);
    /* @casm loc=si */ uint16_t index = limit;
    dos_es_store8(view + index, 0);
  }
  view = input_offset;
  dos_set_es(input_segment);
  if (/* @casm form=or */ (dialog_far_strlen_words(dos_es_load16(view + 0xc), dos_es_load16(view + 0xe))) == 0) goto finish;
  view = input_offset;
  dos_set_es(input_segment);
  dos_es_store8(view, dos_es_load8(view) | DIALOG_INPUT_REPLACE_TEXT);
finish:
  /* @casm form=inc */ ++dialog->input_count;
  return ((struct Ovl23Input far *)(far_uintptr_t)casm_make32(input_segment, input_offset));
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0F16 seg=0x0000 size=37 cc=near-caller locals="uint16_t font" */
uint16_t dialog_effective_font(uint8_t far * geometry) {
  uint16_t initial = (uint8_t)geometry[0];
  uint16_t font = initial;
  if (initial != 6) goto done;
  if (dialog_special_mode != 0) goto done;
  font = 5;
done:
  return font;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Append an image row and account for both the sprite and its label. */
/* @casm-func addr=0x0F3C seg=0x0000 size=494 cc=far-caller save-regs=si locals="int16_t sprite_width, struct Ovl23Image far *previous, struct Ovl23Image far *image, int16_t font_height, int16_t frame_padding_0e, int16_t frame_padding_10, int16_t text_width" label=ovl_23_thunk_1230 */
struct Ovl23Image far *append_dialog_image(struct Ovl23Dialog far *dialog, uint32_t destination, uint16_t sprite_group, uint8_t far *label, uint16_t flags) {
  int16_t sprite_width;
  struct Ovl23Image far *previous;
  struct Ovl23Image far *image;
  int16_t font_height;
  int16_t frame_padding_0e;
  int16_t frame_padding_10;
  int16_t text_width;
  int16_t fh;
  {
    uint16_t next_offset;
    uint16_t next_segment;
    uint16_t offset;
    {
      uint32_t first = dialog->image_list;
      image = (struct Ovl23Image far *)(far_uintptr_t)first;
      next_segment = (uint16_t)(first >> 16);
    }
    /* @casm form=sub-zero */ next_offset = 0;
    (/* @casm order=rtl */ previous = (struct Ovl23Image far *)(far_uintptr_t)casm_make32(next_offset, next_offset));
  scan:
    next_offset = next_segment;
    if ((next_offset |= (uint16_t)(far_uintptr_t)image) != 0) {
      next_offset = (uint16_t)(far_uintptr_t)image;
      previous = (struct Ovl23Image far *)(far_uintptr_t)casm_make32(next_segment, next_offset);
      dos_set_es(next_segment);
      offset = next_offset;
      next_offset = dos_es_load16(offset + 0x10);
      next_segment = dos_es_load16(offset + 0x12);
      image = (struct Ovl23Image far *)(far_uintptr_t)casm_make32(next_segment, next_offset);
      goto scan;
    }
  }
  {
    /* @casm loc=dx */ uint16_t image_segment;
    uint16_t arena_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t arena_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    arena_offset += OVL23_DIALOG_ARENA;
    {
      struct Ovl23Image far *created = allocate_dialog_words(0x14, 0, arena_offset, arena_segment);
      image = created;
      image_segment = (uint16_t)((far_uintptr_t)created >> 16);
    }
    {
      uint16_t link = (uint16_t)((far_uintptr_t)previous >> 16);
      uint16_t offset;
      uint16_t view;
      uint16_t seg;
      if ((link |= (uint16_t)(far_uintptr_t)previous) != 0) {
        offset = (uint16_t)(far_uintptr_t)previous;
        dos_set_es((uint16_t)((far_uintptr_t)previous >> 16));
        link = dos_es_load16(offset + 2);
        view = (uint16_t)(far_uintptr_t)image;
        dos_set_es((uint16_t)((far_uintptr_t)image >> 16));
        seg = dos_get_es();
        dos_set_es((uint16_t)((far_uintptr_t)previous >> 16));
        dos_es_store16(offset + 0x10, view);
        dos_es_store16(offset + 0x12, seg);
        dos_set_es(seg);
        dos_es_store16(view, link);
      } else {
        link = (uint16_t)(far_uintptr_t)image;
        offset = (uint16_t)(far_uintptr_t)dialog;
        dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
        dos_es_store16(offset + 0x5C, link);
        dos_es_store16(offset + 0x5E, image_segment);
        dos_es_store16(offset + 0x50, link);
        dos_es_store16(offset + 0x52, image_segment);
        seg = dos_es_load16(offset + 0x46);
        seg += dos_es_load16(offset + 0x4A);
        dos_set_es(image_segment);
        offset = link;
        dos_es_store16(offset, seg);
      }
    }
  }
  {
    uint16_t offset = (uint16_t)(far_uintptr_t)image;
    uint16_t zero;
    dos_set_es((uint16_t)((far_uintptr_t)image >> 16));
    /* @casm form=sub-zero */ zero = 0;
    dos_es_store16(offset + 0x12, zero);
    dos_es_store16(offset + 0x10, zero);
    {
      uint32_t dest = destination;
      dos_es_store16(offset + 0xC, (uint16_t)dest);
      dos_es_store16(offset + 0xE, (uint16_t)(dest >> 16));
    }
    {
      uint16_t group = sprite_group;
      dos_es_store16(offset + 4, group);
    }
    {
      uint16_t f = flags;
      dos_es_store16(offset + 6, f);
    }
  }
  {
    uint16_t t = (uint16_t)((far_uintptr_t)label >> 16);
    /* @casm branch=near */ if ((t |= (uint16_t)(far_uintptr_t)label) == 0) goto no_label;
  }
  {
    uint16_t offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t t;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    t = dos_es_load16(offset + 0x56);
    if ((t |= dos_es_load16(offset + 0x54)) == 0) {
      dos_es_store16(offset + 0x28, 0);
    }
  }
  {
    uint16_t arena_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t arena_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    /* @casm loc=dx */ uint16_t block_segment;
    uint16_t offset;
    arena_offset += OVL23_DIALOG_ARENA;
    {
      struct Ovl23Image far *block = (/* @casm order=rtl form=sub-zero */ allocate_dialog_words((/* @casm form=inc */ (crt_far_strlen_and_helpers(label) + 1)), 0, arena_offset, arena_segment));
      offset = (uint16_t)(far_uintptr_t)image;
      dos_set_es((uint16_t)((far_uintptr_t)image >> 16));
      dos_es_store16(offset + 8, (uint16_t)(far_uintptr_t)block);
      block_segment = (uint16_t)((far_uintptr_t)block >> 16);
      dos_es_store16(offset + 0xA, block_segment);
    }
    (crt_copy_far_string((uint8_t far *)(far_uintptr_t)casm_make32(block_segment, dos_es_load16(offset + 8)), label));
  }
  {
    uint16_t geometry_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t geometry_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    int16_t w;
    uint16_t offset;
    geometry_offset += 0x74;
    w = (measure_dialog_text_words(label, geometry_offset, geometry_segment));
    offset = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    w += dos_es_load16(offset + 0x46);
    w += dos_es_load16(offset + 0x32);
    text_width = w;
    fh = (dialog_effective_font_words(dos_es_load16(offset + 0x80), dos_es_load16(offset + 0x82)));
  }
  /* @casm pad=nop */ goto have_height;
no_label:
  {
    uint16_t offset = (uint16_t)(far_uintptr_t)image;
    dos_set_es((uint16_t)((far_uintptr_t)image >> 16));
    /* @casm form=sub-zero */ fh = 0;
    dos_es_store16(offset + 0xA, fh);
    dos_es_store16(offset + 0x8, fh);
    text_width = fh;
  }
have_height:
  font_height = fh;
  {
    int16_t h;
    if ((dialog->flags & DIALOG_UNIT_IMAGES) != 0) {
      h = 0x10;
      sprite_width = h;
      /* @casm pad=nop */ goto compare;
    }
    {
      uint16_t entry = sprite_group;
      h = entry;
      entry <<= 1;
      entry += h;
      entry <<= 2;
      entry += (uint16_t)destination;
      dos_set_es((uint16_t)(destination >> 16));
      h = dos_es_load16(entry + 0x3E);
      sprite_width = h;
      h = dos_es_load16(entry + 0x40);
    }
  compare:
    if (h < font_height) {
      h = font_height;
    }
    h += dialog->border_width;
    {
      /* @casm loc=si */ uint16_t view = (uint16_t)(far_uintptr_t)image;
      dos_set_es((uint16_t)((far_uintptr_t)image >> 16));
      h += dos_es_load16(view + OVL23_IMAGE_Y);
      dos_es_store16(view + 2, h);
    }
  }
  {
    uint16_t offset = (uint16_t)(far_uintptr_t)dialog;
    int16_t v;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    v = dos_es_load16(offset + 0x2E);
    if (v < sprite_width) {
      v = sprite_width;
    }
    dos_es_store16(offset + 0x2E, v);
    v = dos_es_load16(offset + 0x30);
    if (v < text_width) {
      v = text_width;
    }
    dos_es_store16(offset + 0x30, v);
    dos_es_store16(offset + 6, (/* @casm form=inc */ (dos_es_load16(offset + 6) + 1)));
  }
  return image;
}

/* @casm-func addr=0x112A seg=0x0000 size=65 cc=far-caller label=ovl_23_thunk_1224 */
struct Ovl23Image far *set_dialog_image(struct Ovl23Dialog far *dialog, uint32_t destination, uint16_t sprite_group) {
  uint16_t offset;
  {
    uint16_t heap_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t heap_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    heap_offset += OVL23_DIALOG_ARENA;
    {
      struct Ovl23Image far *image = allocate_dialog_words(20, 0, heap_offset, heap_segment);
      offset = (uint16_t)(far_uintptr_t)dialog;
      dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
      dos_es_store16(offset + OVL23_DIALOG_IMAGE_LOW_WORD, (uint16_t)(far_uintptr_t)image);
      dos_es_store16(offset + OVL23_DIALOG_IMAGE_HIGH_WORD, (uint16_t)((far_uintptr_t)image >> 16));
    }
  }
  {
    uint32_t surface = destination;
    uint16_t image_segment = dos_es_load16(offset + OVL23_DIALOG_IMAGE_HIGH_WORD);
    offset = dos_es_load16(offset + OVL23_DIALOG_IMAGE_LOW_WORD);
    dos_set_es(image_segment);
    dos_es_store16(offset + OVL23_IMAGE_DESTINATION_LOW_WORD, (uint16_t)surface);
    dos_es_store16(offset + OVL23_IMAGE_DESTINATION_HIGH_WORD, (uint16_t)(surface >> 16));
  }
  {
    uint16_t group = sprite_group;
    dos_es_store16(offset + OVL23_IMAGE_SPRITE_GROUP, group);
  }
  {
    uint16_t result_offset = offset;
    uint16_t result_segment = dos_get_es();
    return (struct Ovl23Image far *)(far_uintptr_t)(((uint32_t)result_segment << 16) | result_offset);
  }
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x116C seg=0x0000 size=43 cc=near-callee reg-args=ax,dx locals="int16_t frame_padding" */
int16_t draw_dialog_text_at_offset(int16_t x, int16_t y, uint8_t far *text, struct Ovl23Dialog far *dialog) {
  int16_t frame_padding;
  /* @casm loc=cx */ uint16_t style_offset = (uint16_t)(far_uintptr_t)dialog;
  uint16_t style_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
  style_offset += 0x74;
  return render_dialog_text_words(x + (dialog->text_margin + dialog->text_offset), y, 0, text, style_offset, style_segment);
}

/* @casm-pad bytes=1 byte=0x90 */

/* Measure and draw wrapped text; calculate dialog and portrait geometry. */
/* @casm-func addr=0x1198 seg=0x0000 size=814 cc=near-callee reg-args=ax spill-args=draw save-regs=di,si locals="uint16_t text_segment, uint16_t text_offset, int16_t line_width, uint8_t line_buffer[256], int16_t max_width, uint16_t line_segment, uint16_t line_offset, int16_t row_y, uint8_t word_buffer[80], uint16_t space_segment, uint16_t space_offset, int16_t word_width, int16_t total_height, int16_t center_x, int16_t word_length" */
int16_t draw_dialog_text_lines_impl(int16_t draw, struct Ovl23Dialog far *dialog) {
  uint16_t text_segment;
  uint16_t text_offset;
  int16_t line_width;
  uint8_t line_buffer[256];
  int16_t max_width;
  uint16_t line_segment;
  uint16_t line_offset;
  int16_t row_y;
  uint8_t word_buffer[80];
  uint16_t space_segment;
  uint16_t space_offset;
  int16_t word_width;
  int16_t total_height;
  int16_t center_x;
  int16_t word_length;
  uint16_t record;
  uint16_t value;
  uint16_t segment;
  /* @casm loc=cx */ int16_t half;
  uint16_t style_offset;
  /* @casm loc=di */ uint16_t style_segment;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_FIRST_TEXT_LOW_WORD);
  segment = dos_es_load16(record + OVL23_DIALOG_FIRST_TEXT_HIGH_WORD);
  line_offset = value;
  line_segment = segment;
  value = dos_es_load16(record + OVL23_DIALOG_TEXT_MARGIN);
  value <<= 1;
  value -= dos_es_load16(record + OVL23_DIALOG_LAYOUT_VALUE);
  value = -value;
  max_width = value;
  value = dos_es_load16(record + OVL23_DIALOG_CHOICE_OFFSET);
  row_y = value;
  line_buffer[0] = 0;
  /* @casm form=sub-zero */ value = 0;
  total_height = value;
  line_width = value;
next_line:
  value = segment;
  /* @casm branch=near */
  if ((value |= line_offset) == 0) goto finish;
  record = line_offset;
  dos_set_es(line_segment);
  value = dos_es_load16(record + OVL23_TEXTLINE_TEXT_LOW_WORD);
  segment = dos_es_load16(record + OVL23_TEXTLINE_TEXT_HIGH_WORD);
  text_offset = value;
  text_segment = segment;
  /* @casm branch=near */
  if ((dos_es_load8(record) & 3) == 0) goto line_done;
  if (line_buffer[0] != 0) {
    if (draw != 0) {
      (/* @casm form=sub-zero */ tl_draw_text_at(0, row_y, (uint8_t far *)line_buffer, dialog));
    }
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    total_height += value;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    row_y += value;
    line_buffer[0] = 0;
    line_width = 0;
  }
  if (draw == 0) goto scan_text;
  record = line_offset;
  dos_set_es(line_segment);
  if ((dos_es_load8(record) & 1) != 0) {
    value = (uint16_t)(far_uintptr_t)dialog;
    segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    value += OVL23_DIALOG_GEOMETRY_FONT;
    value = measure_dialog_text_split(text_offset, text_segment, value, segment);
    value = (uint16_t)((int16_t)value >> 1);
    half = max_width;
    half >>= 1;
    half -= value;
    center_x = half;
  } else {
    center_x = 0;
  }
  tl_draw_text_words(center_x, row_y, text_offset, text_segment, dialog);
  /* @casm pad=nop */ goto scan_text;
advance_text:
  /* @casm form=inc */ ++text_offset;
scan_text:
  record = text_offset;
  dos_set_es(text_segment);
  if (dos_es_load8(record) != 0) goto advance_text;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
  /* @casm form=inc */ ++value;
  total_height += value;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
  /* @casm form=inc */ ++value;
  row_y += value;
  /* @casm pad=nop */ goto line_done;
skip_space:
  /* @casm form=inc */ ++text_offset;
next_word:
  record = text_offset;
  dos_set_es(text_segment);
  if (dos_es_load8(record) == ASCII_SPACE) goto skip_space;
  {
    uint32_t found = (/* @casm order=rtl */ tl_strchr_words(record, dos_get_es(), ASCII_SPACE));
    space_offset = (uint16_t)found;
    space_segment = (uint16_t)(found >> 16);
    value = (uint16_t)found;
    segment = (uint16_t)(found >> 16);
  }
  if ((segment |= value) != 0) {
    record = space_offset;
    dos_set_es(space_segment);
    dos_es_store8(record, 0);
  }
  value = text_buffer_strlen_words(text_offset, text_segment);
  word_length = value;
  word_buffer[0] = 0;
  if (line_buffer[0] != 0) {
    crt_strcat(word_buffer, dialog_word_separator);
  }
  tl_far_strcat_words((uint8_t far *)word_buffer, text_offset, text_segment);
  value = (uint16_t)(far_uintptr_t)dialog;
  segment = (uint16_t)((far_uintptr_t)dialog >> 16);
  value += OVL23_DIALOG_GEOMETRY_FONT;
  style_segment = segment;
  style_offset = value;
  word_width = (/* @casm order=rtl */ tl_measure_buffer_ax(value, (uint8_t far *)word_buffer, value, segment));
  dos_set_es(style_segment);
  value = dos_es_load16(style_offset);
  value += word_width;
  value += line_width;
  if ((int16_t)value > max_width) {
    if (draw != 0) {
      (/* @casm form=sub-zero */ tl_draw_text_at(0, row_y, (uint8_t far *)line_buffer, dialog));
    }
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    total_height += value;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    row_y += value;
    /* @casm loop=bottom-test */ while (word_buffer[0] == ASCII_SPACE) {
      crt_strcpy(word_buffer, &word_buffer[1]);
    }
    line_buffer[0] = 0;
    line_width = 0;
  }
  tl_far_strcat((uint8_t far *)line_buffer, (uint8_t far *)word_buffer);
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_GEOMETRY_FONT);
  value += word_width;
  line_width += value;
  value = space_segment;
  if ((value |= space_offset) != 0) {
    record = space_offset;
    dos_set_es(space_segment);
    dos_es_store8(record, ASCII_SPACE);
  }
  value = word_length;
  text_offset += value;
line_done:
  value = text_buffer_strlen_words(text_offset, text_segment);
  /* @casm branch=near */
  if (/* @casm form=or */ value != 0) goto next_word;
  record = line_offset;
  dos_set_es(line_segment);
  value = dos_es_load16(record + OVL23_TEXTLINE_NEXT_LOW_WORD);
  segment = dos_es_load16(record + OVL23_TEXTLINE_NEXT_HIGH_WORD);
  line_offset = value;
  line_segment = segment;
  goto next_line;
finish:
  if (line_buffer[0] != 0) {
    if (draw != 0) {
      (/* @casm form=sub-zero */ tl_draw_text_at(0, row_y, (uint8_t far *)line_buffer, dialog));
    }
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    total_height += value;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    /* @casm form=inc */ ++value;
    row_y += value;
    line_buffer[0] = 0;
  }
  return total_height;
}

/* Calculate the dialog bounds, including an optional attached portrait. */
/* @casm-func addr=0x14C6 seg=0x0000 size=1398 cc=near-callee save-regs=si locals="int16_t frame_padding_02, int16_t attachment_x, int16_t image_height, int16_t result, int16_t attachment_y, int16_t attachment_side, int16_t content_height, uint16_t image_segment, uint16_t image_offset, int16_t choice_height, int16_t frame_padding_16, int16_t overlap_x, int16_t frame_padding_1a, int16_t right, int16_t input_height, int16_t portrait_width, int16_t bottom, int16_t portrait_on_left, int16_t portrait_height, int16_t combined_width, int16_t combined_height, int16_t text_height" */
int16_t prepare_dialog_layout_impl(struct Ovl23Dialog far *dialog) {
  int16_t frame_padding_02;
  int16_t attachment_x;
  int16_t image_height;
  int16_t result;
  int16_t attachment_y;
  int16_t attachment_side;
  int16_t content_height;
  uint16_t image_segment;
  uint16_t image_offset;
  int16_t choice_height;
  int16_t frame_padding_16;
  int16_t overlap_x;
  int16_t frame_padding_1a;
  int16_t right;
  int16_t input_height;
  int16_t portrait_width;
  int16_t bottom;
  int16_t portrait_on_left;
  int16_t portrait_height;
  int16_t combined_width;
  int16_t combined_height;
  int16_t text_height;
  uint16_t record;
  uint16_t value;
  /* @casm loc=cx */ uint16_t aux;
  uint16_t segment;
  /* @casm loc=si */ uint16_t image_view;
  result = 1;
  /* @casm form=sub-zero */ value = 0;
  text_height = value;
  choice_height = value;
  input_height = value;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if (dos_es_load16(record + OVL23_DIALOG_INPUT_COUNT) == value) goto set_origin;
  if (dos_es_load16(record + OVL23_DIALOG_CHOICE_COUNT) == value) goto set_origin;
  dos_es_store16(record + OVL23_DIALOG_INPUT_COUNT, value);
  dos_es_store16(record + OVL23_DIALOG_FIRST_INPUT_HIGH_WORD, value);
  dos_es_store16(record + OVL23_DIALOG_FIRST_INPUT_LOW_WORD, value);
set_origin:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_ORIGIN_X);
  dos_es_store16(record + OVL23_DIALOG_X, value);
  value = dos_es_load16(record + OVL23_DIALOG_ORIGIN_Y);
  dos_es_store16(record + OVL23_DIALOG_Y, value);
  dos_es_store16(record + OVL23_DIALOG_WIDTH, 0);
  value = dos_es_load16(record + OVL23_DIALOG_LAYOUT_STATE);
  value <<= 1;
  value += dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
  dos_es_store16(record + OVL23_DIALOG_HEIGHT, value);
  value = dos_es_load8(record + OVL23_DIALOG_FLAGS) & DIALOG_BORDERLESS;
  value = -(value < 1);
  value &= 3;
  dos_es_store16(record + OVL23_DIALOG_TEXT_OFFSET, value);
  aux = value;
  value += dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
  dos_es_store16(record + OVL23_DIALOG_CHOICE_OFFSET, value);
  dos_es_store16(record + OVL23_DIALOG_TEXT_WIDTH, aux);
  dos_es_store16(record + OVL23_DIALOG_TEXT_SPACING, value);
  value = dos_es_load16(record + OVL23_DIALOG_LAYOUT_VALUE);
  if ((int16_t)value < (int16_t)dos_es_load16(record + OVL23_DIALOG_CHOICE_WIDTH)) {
    value = dos_es_load16(record + OVL23_DIALOG_CHOICE_WIDTH);
  }
  if ((int16_t)value < (int16_t)dos_es_load16(record + OVL23_DIALOG_INPUT_WIDTH)) {
    value = dos_es_load16(record + OVL23_DIALOG_INPUT_WIDTH);
  }
  dos_es_store16(record + OVL23_DIALOG_LAYOUT_VALUE, value);
  dos_es_store16(record + OVL23_DIALOG_INPUT_WIDTH, value);
  dos_es_store16(record + OVL23_DIALOG_CHOICE_WIDTH, value);
  value = dos_es_load16(record + OVL23_DIALOG_CHOICE_COUNT);
  value += dos_es_load16(record + OVL23_DIALOG_TEXT_COUNT);
  value += dos_es_load16(record + OVL23_DIALOG_IMAGE_COUNT);
  /* @casm branch=near */
  if ((value += dos_es_load16(record + OVL23_DIALOG_INPUT_COUNT)) == 0) goto finish;
  image_height = 0;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_IMAGE_LIST_HIGH_WORD);
  if ((value |= dos_es_load16(record + OVL23_DIALOG_IMAGE_LIST_LOW_WORD)) == 0) goto measure_text;
  value = dos_es_load16(record + OVL23_DIALOG_TEXT_MARGIN);
  value += dos_es_load16(record + OVL23_DIALOG_INPUT_OFFSET);
  value += dos_es_load16(record + OVL23_DIALOG_LAYOUT_HEIGHT);
  value += dos_es_load16(record + OVL23_DIALOG_INPUT_PADDING);
  dos_es_store16(record + OVL23_DIALOG_WIDTH, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_WIDTH) + value));
  dos_es_store16(record + OVL23_DIALOG_TEXT_OFFSET, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_OFFSET) + value));
  dos_es_store16(record + OVL23_DIALOG_TEXT_WIDTH, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_WIDTH) + value));
  dos_es_store16(record + OVL23_DIALOG_INPUT_HEIGHT, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_INPUT_HEIGHT) + value));
  value = dos_es_load16(record + OVL23_DIALOG_IMAGE_LIST_LOW_WORD);
  segment = dos_es_load16(record + OVL23_DIALOG_IMAGE_LIST_HIGH_WORD);
next_image:
  image_offset = value;
  image_segment = segment;
  value = segment;
  if ((value |= image_offset) == 0) goto measure_text;
  record = image_offset;
  dos_set_es(image_segment);
  value = dos_es_load16(record + OVL23_IMAGE_BOTTOM);
  image_height = value;
  value = dos_es_load16(record + OVL23_IMAGE_NEXT_LOW_WORD);
  segment = dos_es_load16(record + OVL23_IMAGE_NEXT_HIGH_WORD);
  goto next_image;
measure_text:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_FIRST_TEXT_HIGH_WORD);
  if ((value |= dos_es_load16(record + OVL23_DIALOG_FIRST_TEXT_LOW_WORD)) != 0) {
    value = (/* @casm order=rtl form=sub-zero */ pl_measure_text_lines(0, record, dos_get_es()));
    text_height = value;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value = dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
    aux = value;
    value += text_height;
    dos_es_store16(record + OVL23_DIALOG_TEXT_SPACING, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_SPACING) + value));
    aux += text_height;
    dos_es_store16(record + OVL23_DIALOG_SCROLL_OFFSET, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_SCROLL_OFFSET) + aux));
  }
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_FIRST_ITEM_HIGH_WORD);
  if ((value |= dos_es_load16(record + OVL23_DIALOG_FIRST_ITEM_LOW_WORD)) != 0) {
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value += dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
    value = (uint16_t)((int16_t)value * (int16_t)dos_es_load16(record + OVL23_DIALOG_CHOICE_COUNT));
    choice_height = value;
  }
  value = dos_es_load16(record + OVL23_DIALOG_FIRST_INPUT_HIGH_WORD);
  if ((value |= dos_es_load16(record + OVL23_DIALOG_FIRST_INPUT_LOW_WORD)) != 0) {
    value = dialog_effective_font_words(dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD));
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    value += dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
    value += 5;
    value = (uint16_t)((int16_t)value * (int16_t)dos_es_load16(record + OVL23_DIALOG_INPUT_COUNT));
    input_height = value;
  }
  value = input_height;
  value += choice_height;
  value += text_height;
  content_height = value;
  if (/* @casm form=or */ value != 0) {
    value += dos_es_load16(record + OVL23_DIALOG_BORDER_WIDTH);
    content_height = value;
  }
  value = dos_es_load8(record + OVL23_DIALOG_FLAGS) & DIALOG_BORDERLESS;
  value = -(value < 1);
  value &= 3;
  value <<= 1;
  aux = image_height;
  if ((int16_t)aux < content_height) {
    aux = content_height;
  }
  segment = value;
  value += aux;
  dos_es_store16(record + OVL23_DIALOG_HEIGHT, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_HEIGHT) + value));
  segment += dos_es_load16(record + OVL23_DIALOG_CHOICE_WIDTH);
  dos_es_store16(record + OVL23_DIALOG_WIDTH, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_WIDTH) + segment));
  if (dialog_active_portrait == 0) goto center_x;
  value = dialog_surface_handle_low;
  segment = dialog_surface_handle_high;
  if (dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD) != value) goto small_footer;
  if (dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD) != segment) goto small_footer;
  dos_es_store16(record + OVL23_DIALOG_HEIGHT, (dos_es_load16(record + OVL23_DIALOG_HEIGHT) + 6));
  goto center_x;
small_footer:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(record + OVL23_DIALOG_HEIGHT, (dos_es_load16(record + OVL23_DIALOG_HEIGHT) + 3));
center_x:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((int16_t)dos_es_load16(record + OVL23_DIALOG_X) == -1) {
    value = dos_es_load16(record + OVL23_DIALOG_WIDTH);
    value = (uint16_t)((int16_t)value >> 1);
    value -= 0xa0;
    value = -value;
    dos_es_store16(record + OVL23_DIALOG_X, value);
  }
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((int16_t)dos_es_load16(record + OVL23_DIALOG_Y) == -1) {
    value = dos_es_load16(record + OVL23_DIALOG_HEIGHT);
    value = (uint16_t)((int16_t)value >> 1);
    value -= 0x64;
    value = -value;
    dos_es_store16(record + OVL23_DIALOG_Y, value);
  }
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_HEIGHT);
  value += dos_es_load16(record + OVL23_DIALOG_Y);
  bottom = value;
  value = dos_es_load16(record + OVL23_DIALOG_WIDTH);
  value += dos_es_load16(record + OVL23_DIALOG_X);
  right = value;
  if ((int16_t)value > 0x140) {
    value -= 0x140;
    value = -value;
    dos_es_store16(record + OVL23_DIALOG_X, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_X) + value));
  }
  if (bottom > 0xc8) {
    value = 0xc8;
    value -= bottom;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(record + OVL23_DIALOG_Y, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_Y) + value));
  }
  if (!(dialog->x < 0)) {
    if (dialog->y >= 0) goto save_rect;
  }
  (/* @casm order=rtl */ report_dialog_layout_error(0xffaf, 2, 0x29, (int32_t)/* @casm seg=reuse */ dialog->y, (int32_t) dialog->x));
save_rect:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_X);
  dos_es_store16(record + OVL23_DIALOG_SAVED_X, value);
  value = dos_es_load16(record + OVL23_DIALOG_Y);
  dos_es_store16(record + OVL23_DIALOG_SAVED_Y, value);
  value = dos_es_load16(record + OVL23_DIALOG_WIDTH);
  dos_es_store16(record + OVL23_DIALOG_SAVED_WIDTH, value);
  aux = dos_es_load16(record + OVL23_DIALOG_HEIGHT);
  dos_es_store16(record + OVL23_DIALOG_SAVED_HEIGHT, aux);
  aux = dos_es_load16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD);
  /* @casm branch=near */
  if ((aux |= dos_es_load16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD)) == 0) goto finalize;
  aux = dos_es_load16(record + OVL23_DIALOG_PORTRAIT_LOW_WORD);
  segment = dos_es_load16(record + OVL23_DIALOG_PORTRAIT_HIGH_WORD);
  image_offset = aux;
  image_segment = segment;
  /* @casm branch=near */
  if (dialog_primary_context < 0) goto attach_secondary;
  dos_set_es(segment);
  record = aux;
  {
    uint16_t next_segment = dos_es_load16(record + OVL23_IMAGE_DESTINATION_HIGH_WORD);
    record = dos_es_load16(record + OVL23_IMAGE_DESTINATION_LOW_WORD);
    dos_set_es(next_segment);
  }
  aux = dos_es_load16(record + OVL23_DIALOG_SELECTED_ITEM_LOW_WORD);
  aux += 3;
  portrait_height = aux;
  overlap_x = -3;
  aux = dos_es_load16(record + OVL23_DIALOG_LAYOUT_STATE);
  aux += 3;
  portrait_width = aux;
  value += aux;
  value += 3;
  combined_width = value;
  if ((int16_t)value > 0x140) {
    value -= 0x143;
    overlap_x = value;
    combined_width = 0x140;
  }
  if (dialog_primary_context == 0) goto portrait_left;
  if (dialog_primary_context == 3) goto portrait_left;
  if (dialog_primary_context == 5) goto portrait_left;
  if (dialog_primary_context == 7) goto portrait_left;
  if (dialog_primary_context != 8) goto portrait_right;
portrait_left:
  portrait_on_left = 1;
  /* @casm pad=nop */ goto side_chosen;
portrait_right:
  portrait_on_left = 0;
side_chosen:
  value = combined_width;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(record + OVL23_DIALOG_SAVED_WIDTH, value);
  if (portrait_on_left != 0) {
    value = (uint16_t)((int16_t)value >> 1);
    value -= 0xa0;
    value = -value;
    dos_es_store16(record + OVL23_DIALOG_SAVED_X, value);
    image_view = image_offset;
    dos_set_es(image_segment);
    dos_es_store16(image_view + OVL23_IMAGE_SPRITE_GROUP, value);
    value -= overlap_x;
    value += portrait_width;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(record + OVL23_DIALOG_X, value);
  } else {
    value = combined_width;
    value = (uint16_t)((int16_t)value >> 1);
    value -= 0xa0;
    value = -value;
    record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(record + OVL23_DIALOG_SAVED_X, value);
    dos_es_store16(record + OVL23_DIALOG_X, value);
    value += dos_es_load16(record + OVL23_DIALOG_WIDTH);
    value -= overlap_x;
    record = image_offset;
    dos_set_es(image_segment);
    dos_es_store16(record + OVL23_IMAGE_SPRITE_GROUP, value);
  }
  value = portrait_height;
  value = (uint16_t)((int16_t)value >> 1);
  value -= 0x64;
  value = -value;
  record = image_offset;
  dos_set_es(image_segment);
  dos_es_store16(record + OVL23_IMAGE_Y, value);
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  aux = value;
  if ((int16_t)value > (int16_t)dos_es_load16(record + OVL23_DIALOG_Y)) {
    value = dos_es_load16(record + OVL23_DIALOG_Y);
  }
  dos_es_store16(record + OVL23_DIALOG_SAVED_Y, value);
  aux += portrait_height;
  /* @casm form=dec */ --aux;
  if ((int16_t)aux < bottom) {
    aux = bottom;
  }
  aux -= value;
  /* @casm form=inc */ ++aux;
  dos_es_store16(record + OVL23_DIALOG_SAVED_HEIGHT, aux);
attach_secondary:
  if (dialog_secondary_context < 0) {
    /* @casm branch=near */
    if (dialog_tertiary_context < 0) goto finalize;
  }
  record = image_offset;
  dos_set_es(image_segment);
  {
    uint16_t next_segment = dos_es_load16(record + OVL23_IMAGE_DESTINATION_HIGH_WORD);
    record = dos_es_load16(record + OVL23_IMAGE_DESTINATION_LOW_WORD);
    dos_set_es(next_segment);
  }
  value = dos_es_load16(record + OVL23_PORTRAIT_RESOURCE_WIDTH);
  portrait_width = value;
  value = dos_es_load16(record + OVL23_PORTRAIT_RESOURCE_HEIGHT);
  portrait_height = value;
  aux = dos_es_load16(record + OVL23_PORTRAIT_ATTACHMENT_Y);
  attachment_y = aux;
  segment = dos_es_load16(record + OVL23_PORTRAIT_ATTACHMENT_SIDE);
  attachment_side = segment;
  segment = dos_es_load16(record + OVL23_PORTRAIT_ATTACHMENT_X);
  attachment_x = segment;
  if ((int16_t)aux > (int16_t)value) {
    aux = value;
  }
  value -= aux;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value += dos_es_load16(record + OVL23_DIALOG_HEIGHT);
  combined_height = value;
  if ((int16_t)value >= 0xc8) {
    dos_es_store8(record + OVL23_DIALOG_FLAGS, dos_es_load8(record + OVL23_DIALOG_FLAGS) | DIALOG_HIDE_PORTRAIT);
    /* @casm pad=nop */ goto finalize;
  }
  value = (uint16_t)((int16_t)value >> 1);
  value -= 0x64;
  value = -value;
  record = image_offset;
  dos_set_es(image_segment);
  dos_es_store16(record + OVL23_IMAGE_Y, value);
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(record + OVL23_DIALOG_SAVED_Y, value);
  aux = combined_height;
  if ((int16_t)aux < portrait_height) {
    aux = portrait_height;
  }
  dos_es_store16(record + OVL23_DIALOG_SAVED_HEIGHT, aux);
  value -= attachment_y;
  value += portrait_height;
  dos_es_store16(record + OVL23_DIALOG_Y, value);
  value = attachment_side;
  /* @casm pad=nop */ goto dispatch_side;
side_left:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_WIDTH);
  value -= attachment_x;
  value += portrait_width;
  combined_width = value;
  if ((int16_t)value > 0x140) {
    value -= 0x140;
    attachment_x += value;
    combined_width = 0x140;
  }
  value = combined_width;
  value = (uint16_t)((int16_t)value >> 1);
  value -= 0xa0;
  value = -value;
  record = image_offset;
  dos_set_es(image_segment);
  dos_es_store16(record + OVL23_IMAGE_SPRITE_GROUP, value);
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(record + OVL23_DIALOG_SAVED_X, value);
  aux = combined_width;
  dos_es_store16(record + OVL23_DIALOG_SAVED_WIDTH, aux);
  value -= attachment_x;
  value += portrait_width;
  dos_es_store16(record + OVL23_DIALOG_X, value);
  goto finalize;
side_center:
  value = portrait_width;
  value = (uint16_t)((int16_t)value >> 1);
  value -= 0xa0;
  value = -value;
  record = image_offset;
  dos_set_es(image_segment);
  dos_es_store16(record + OVL23_IMAGE_SPRITE_GROUP, value);
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  aux = dos_es_load16(record + OVL23_DIALOG_X);
  if ((int16_t)aux > (int16_t)value) {
    aux = value;
  }
  dos_es_store16(record + OVL23_DIALOG_SAVED_X, aux);
  value += portrait_width;
  /* @casm form=dec */ --value;
  if ((int16_t)value < right) {
    value = right;
  }
  right = value;
  value -= aux;
  /* @casm form=inc */ ++value;
  dos_es_store16(record + OVL23_DIALOG_SAVED_WIDTH, value);
  goto finalize;
side_right:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_WIDTH);
  value -= attachment_x;
  value += portrait_width;
  combined_width = value;
  if ((int16_t)value > 0x140) {
    value -= 0x140;
    attachment_x += value;
    combined_width = 0x140;
  }
  value = combined_width;
  value = (uint16_t)((int16_t)value >> 1);
  value -= 0xa0;
  value = -value;
  dos_es_store16(record + OVL23_DIALOG_X, value);
  dos_es_store16(record + OVL23_DIALOG_SAVED_X, value);
  aux = combined_width;
  dos_es_store16(record + OVL23_DIALOG_SAVED_WIDTH, aux);
  value += dos_es_load16(record + OVL23_DIALOG_WIDTH);
  value -= attachment_x;
  record = image_offset;
  dos_set_es(image_segment);
  dos_es_store16(record + OVL23_IMAGE_SPRITE_GROUP, value);
  /* @casm pad=nop */ goto finalize;
dispatch_side:
  /* @casm branch=near */
  if (/* @casm form=or */ value == 0) goto side_left;
  /* @casm form=dec */ --value;
  /* @casm branch=near */
  if (value == 0) goto side_center;
  /* @casm form=dec */ --value;
  if (value == 0) goto side_right;
finalize:
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  value = dos_es_load16(record + OVL23_DIALOG_X);
  dos_es_store16(record + OVL23_DIALOG_TEXT_WIDTH, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_WIDTH) + value));
  aux = dos_es_load16(record + OVL23_DIALOG_Y);
  dos_es_store16(record + OVL23_DIALOG_TEXT_SPACING, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_SPACING) + aux));
  dos_es_store16(record + OVL23_DIALOG_TEXT_OFFSET, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_TEXT_OFFSET) + value));
  dos_es_store16(record + OVL23_DIALOG_CHOICE_OFFSET, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_CHOICE_OFFSET) + aux));
  dos_es_store16(record + OVL23_DIALOG_INPUT_HEIGHT, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_INPUT_HEIGHT) + value));
  dos_es_store16(record + OVL23_DIALOG_SCROLL_OFFSET, /* @casm form=add */ (dos_es_load16(record + OVL23_DIALOG_SCROLL_OFFSET) + aux));
  result = 0;
finish:
  return result;
}

/* Restore the underlay and render dialog contents. */
/* @casm-func addr=0x1A3C seg=0x0000 size=59 cc=near-callee save-regs=si */
void restore_dialog_background_impl(struct Ovl23Dialog far *dialog) {
  uint16_t saved_x;
  if (!(dialog_restore_suppressed != 0 && (dialog->flags & DIALOG_DISPLAY_ONLY) != 0)) {
    { uint16_t left_again;
#ifdef __CASM__
      (/* @casm order=rtl */ dialog_restore_rect(left_again = saved_x = dialog->saved_x, left_again, (dialog)->saved_y, dialog->saved_height, dialog->saved_width, dialog->saved_y));
#else
      left_again = saved_x = dialog->saved_x;
      dialog_restore_rect(saved_x, left_again, dialog->saved_y, dialog->saved_height, dialog->saved_width, dialog->saved_y);
#endif
    }
  }
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x1A78 seg=0x0000 size=112 cc=far-caller locals="int16_t right_x, uint8_t footer_text[80], int16_t footer_y" label=ovl_23_thunk_2B0A */
void draw_dialog_portrait_footer(struct Ovl23Dialog far *dialog) {
  int16_t right_x;
  uint8_t footer_text[80];
  int16_t footer_y;
  if (dialog_active_portrait == 0) goto done;
  {
    uint16_t record = (uint16_t)(far_uintptr_t)dialog;
    int16_t v;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    v = dos_es_load16(record + OVL23_DIALOG_WIDTH);
    v += dos_es_load16(record + OVL23_DIALOG_X);
    /* @casm form=dec */ --v;
    /* @casm form=dec */ --v;
    right_x = v;
    v = dos_es_load16(record + OVL23_DIALOG_HEIGHT);
    v += dos_es_load16(record + OVL23_DIALOG_Y);
    v -= 7;
    footer_y = v;
    {
      /* @casm loc=cx */ uint16_t handle_low = dialog_surface_handle_low;
      uint16_t handle_high = dialog_surface_handle_high;
      if (dos_es_load16(record + OVL23_DIALOG_SURFACE_LOW_WORD) != handle_low) goto format;
      if (dos_es_load16(record + OVL23_DIALOG_SURFACE_HIGH_WORD) != handle_high) goto format;
    }
    /* @casm form=dec */ --v;
    /* @casm form=dec */ --v;
    footer_y = v;
  }
format:
  footer_text[0] = 0;
  dialog_append_unit_type_format(footer_text, dialog_footer_type);
  (/* @casm order=rtl */ dialog_draw_right_aligned_text((uint8_t far *)footer_text, right_x, footer_y, dialog_footer_color));
done:
  return;
}

/* @casm-func addr=0x1AE8 seg=0x0000 size=148 cc=far-caller save-regs=si locals="struct Ovl23Portrait far *portrait, int16_t king, uint16_t frame_padding[3]" label=ovl_23_thunk_2AB6 */
void draw_dialog_portrait(struct Ovl23Dialog far *dialog) {
  struct Ovl23Portrait far *portrait;
  int16_t king;
  uint16_t frame_padding[3];
#ifndef __CASM__
  (void)sizeof(frame_padding);
#endif
  int16_t v;
  uint16_t record;
  uint16_t seg;
  if (dialog_primary_context > 7) {
    v = 1;
    /* @casm pad=nop */ goto have_king;
  }
  /* @casm form=sub-zero */ v = 0;
have_king:
  king = v;
  record = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  v = dos_es_load16(record + 0x6A);
  /* @casm flags=reuse */ if ((v |= dos_es_load16(record + 0x68)) == 0) goto done;
  if ((dos_es_load8(record + 0xA) & DIALOG_HIDE_PORTRAIT) != 0) goto done;
  v = dos_es_load16(record + 0x68);
  seg = dos_es_load16(record + 0x6A);
  portrait = (struct Ovl23Portrait far *)(far_uintptr_t)casm_make32(seg, v);
  dos_set_es(seg);
  record = v;
  {
    uint16_t frame = 1;
    int16_t x = dos_es_load16(record + 4);
    (/* @casm order=rtl form=lea */ draw_dialog_sprite_words(frame, x, &dialog_surface_height, dos_es_load16(record), dos_es_load16(record + 0xC), dos_es_load16(record + 0xE)));
  }
  if (king == 0) goto done;
  if (dialog_king_animation == 0) goto done;
  if (dialog_king_frame <= 0) goto done;
  v = dialog_king_frame;
  {
    uint16_t frames;
    uint16_t fseg;
    record = (uint16_t)(far_uintptr_t)portrait;
    dos_set_es((uint16_t)((far_uintptr_t)portrait >> 16));
    frames = dos_es_load16(record + 0x10);
    fseg = dos_es_load16(record + 0x12);
    dos_set_es(fseg);
    (/* @casm order=rtl form=lea */ draw_dialog_sprite_words(v, ((struct Ovl23Portrait far *)(far_uintptr_t)casm_make32((uint16_t)((far_uintptr_t)portrait >> 16), record))->x, &dialog_surface_height, ((struct Ovl23Portrait far *)(far_uintptr_t)casm_make32((uint16_t)((far_uintptr_t)portrait >> 16), record))->y, dos_es_load16(frames + 0xC), dos_es_load16(frames + 0xE)));
  }
done:
  return;
}

/* Redraw choice rows and their current selection state. */
/* @casm-func addr=0x1B7C seg=0x0000 size=664 cc=near-callee reg-args=ax spill-args=redraw save-regs=di,si locals="int16_t right_width, uint16_t right_segment, uint16_t right_offset, int16_t text_x, int16_t row_y, int16_t separator_y, uint16_t choice_segment, uint16_t choice_offset, int16_t text_y" */
void draw_dialog_choices_impl(int16_t redraw, struct Ovl23Dialog far *dialog) {
  int16_t right_width;
  uint16_t right_segment, right_offset;
  int16_t text_x, row_y, separator_y;
  uint16_t choice_segment, choice_offset;
  int16_t text_y;
  uint16_t work;
  uint16_t other;
  uint16_t aux;
  uint16_t view;
  uint16_t saved;
  uint16_t saved_segment;
  {
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    aux = dos_es_load16(view + 0x24);
    aux += dos_es_load16(view + 0x48);
    aux += dos_es_load16(view + 0x22);
    text_x = aux;
    other = dos_es_load16(view + 0x26);
    row_y = other;
    saved = dos_es_load16(view + 0x54);
    saved_segment = dos_es_load16(view + 0x56);
    choice_offset = saved;
    choice_segment = saved_segment;
  }
  if (/* @casm form=or */ redraw == 0) goto scan;
  /* Capture the outgoing surface words before the nested font query.
   * The explicit word snapshots preserve the original argument evaluation
   * order; the final typed call consumes them in declaration order. */
  {
    dos_stack_push16(dialog_surface_segment);
    dos_stack_push16(dialog_surface_offset);
    dos_stack_push16(dialog_surface_stride);
    dos_stack_push16(dialog_surface_height);
    work = (dialog_effective_font_words(dos_es_load16(view + 0x80), dos_es_load16(view + 0x82)));
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work += dos_es_load16(view + 0x46);
    work = (uint16_t)((int16_t)work*(int16_t)dos_es_load16(view + 2));
    dos_stack_push16(work);
    dos_stack_push16(dos_es_load16(view + 0x10));
    dos_stack_push16(dos_es_load16(view + 0x12));
    dos_stack_push16(dos_es_load16(view + 0x14));
    {
      /* @casm loc=ah */ uint8_t high = (uint8_t)(work >> 8);
      uint8_t low = dos_es_load8(view + 0x3c);
      work = casm_make16(high, low);
      dos_stack_push16(work);
    }
    {
      /* @casm loc=ah */ uint8_t high = (uint8_t)(work >> 8);
      uint8_t low = dos_es_load8(view + 0x3e);
      work = casm_make16(high, low);
      dos_stack_push16(work);
    }
    dos_stack_push16(0);
    dos_stack_push16(0);
    work = dos_es_load16(view + 0x48);
    aux = dos_es_load16(view + 0x20);
    view = 1;
    view -= work;
    saved = (uint16_t)(far_uintptr_t)dialog;
    work = text_x;
    work -= dos_es_load16(saved + 0x22);
    /* @casm form=dec */ --work;
    view <<= 1;
    view += aux;
    other = row_y;
    uint16_t mode = (uint16_t)dos_stack_pop16();
    uint16_t variant = (uint16_t)dos_stack_pop16();
    uint8_t secondary = (uint8_t)dos_stack_pop16();
    uint8_t primary = (uint8_t)dos_stack_pop16();
    int16_t ref_width = (int16_t)dos_stack_pop16();
    int16_t ref_y = (int16_t)dos_stack_pop16();
    int16_t ref_x = (int16_t)dos_stack_pop16();
    int16_t height = (int16_t)dos_stack_pop16();
    uint16_t rows = (uint16_t)dos_stack_pop16();
    uint16_t stride = (uint16_t)dos_stack_pop16();
    uint16_t buffer_off = (uint16_t)dos_stack_pop16();
    uint16_t buffer_seg = (uint16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ fill_dialog_background_bytes(work, other, view, mode, variant, secondary, primary, ref_width, ref_y, ref_x, height, rows, stride, buffer_off, buffer_seg));
  }
scan:
  work = choice_segment;
  /* @casm branch=near */ if ((work |= choice_offset) == 0) goto after_choices;
  view = choice_offset;
  dos_set_es(choice_segment);
  work = ((uint16_t)dos_es_load8(view) & 2);
  dialog_render_mode = work;
  saved = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = view;
  other = choice_segment;
  if (dos_es_load16(saved + 0x4c) != work) goto text_or_separator;
  if (dos_es_load16(saved + 0x4e) != other) goto text_or_separator;
  {
    dos_stack_push16(dialog_surface_segment);
    dos_stack_push16(dialog_surface_offset);
    dos_stack_push16(dialog_surface_stride);
    dos_stack_push16(dialog_surface_height);
    work = (dialog_effective_font_words(dos_es_load16(saved + 0x80), dos_es_load16(saved + 0x82)));
    /* @casm form=inc */ ++work;
    /* @casm form=inc */ ++work;
    dos_stack_push16(work);
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_stack_push16(dos_es_load16(view + 0x10));
    dos_stack_push16(dos_es_load16(view + 0x12));
    dos_stack_push16(dos_es_load16(view + 0x14));
    {
      /* @casm loc=ah */ uint8_t high = (uint8_t)(work >> 8);
      uint8_t low = dos_es_load8(view + 0x40);
      work = casm_make16(high, low);
      dos_stack_push16(work);
    }
    {
      /* @casm loc=ah */ uint8_t high = (uint8_t)(work >> 8);
      uint8_t low = dos_es_load8(view + 0x42);
      work = casm_make16(high, low);
      dos_stack_push16(work);
    }
    dos_stack_push16(0);
    dos_stack_push16(0);
    work = dos_es_load16(view + 0x48);
    aux = dos_es_load16(view + 0x20);
    view = 1;
    view -= work;
    work = text_x;
    saved = (uint16_t)(far_uintptr_t)dialog;
    work -= dos_es_load16(saved + 0x22);
    /* @casm form=dec */ --work;
    view <<= 1;
    view += aux;
    other = row_y;
    uint16_t mode = (uint16_t)dos_stack_pop16();
    uint16_t variant = (uint16_t)dos_stack_pop16();
    uint8_t secondary = (uint8_t)dos_stack_pop16();
    uint8_t primary = (uint8_t)dos_stack_pop16();
    int16_t ref_width = (int16_t)dos_stack_pop16();
    int16_t ref_y = (int16_t)dos_stack_pop16();
    int16_t ref_x = (int16_t)dos_stack_pop16();
    int16_t height = (int16_t)dos_stack_pop16();
    uint16_t rows = (uint16_t)dos_stack_pop16();
    uint16_t stride = (uint16_t)dos_stack_pop16();
    uint16_t buffer_off = (uint16_t)dos_stack_pop16();
    uint16_t buffer_seg = (uint16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ fill_dialog_background_bytes(work, other, view, mode, variant, secondary, primary, ref_width, ref_y, ref_x, height, rows, stride, buffer_off, buffer_seg));
  }
text_or_separator:
  /* Empty choice strings draw a separator rather than a text label. */
  view = choice_offset;
  dos_set_es(choice_segment);
  {
    uint16_t high = dos_es_load16(view + 0xa);
    view = dos_es_load16(view + 8);
    dos_set_es(high);
  }
  if (dos_es_load8(view) == 0) {
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = (dialog_effective_font_words(dos_es_load16(view + 0x80), dos_es_load16(view + 0x82)));
    {
      int16_t height = (int16_t)work;
      height >>= 1;
      height += row_y;
      separator_y = height;
      work = (uint16_t)height;
    }
    {
      dos_stack_push16(dialog_surface_segment);
      dos_stack_push16(dialog_surface_offset);
      dos_stack_push16(dialog_surface_stride);
      dos_stack_push16(dialog_surface_height);
      dos_stack_push16(1);
      view = (uint16_t)(far_uintptr_t)dialog;
      dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
      {
        /* @casm loc=ah */ uint8_t high = (uint8_t)(work >> 8);
        uint8_t low = dos_es_load8(view + 0x76);
        work = casm_make16(high, low);
        dos_stack_push16(work);
      }
      work = text_x;
      work -= dos_es_load16(view + 0x22);
      aux = dos_es_load16(view + 0x48);
      view = dos_es_load16(view + 0x20);
      aux <<= 1;
      view -= aux;
      other = separator_y;
      uint8_t color = (uint8_t)dos_stack_pop16();
      int16_t height = (int16_t)dos_stack_pop16();
      uint16_t rows = (uint16_t)dos_stack_pop16();
      uint16_t stride = (uint16_t)dos_stack_pop16();
      uint16_t buffer_off = (uint16_t)dos_stack_pop16();
      uint16_t buffer_seg = (uint16_t)dos_stack_pop16();
      (/* @casm stage=after-push */ dlg_fill_background_rect(work, other, view, color, height, rows, stride, buffer_off, buffer_seg));
    }
    /* @casm pad=nop */ goto next_choice;
  }
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(view + 0xa) & DIALOG_MULTI_SELECT) != 0) {
    view = choice_offset;
    dos_set_es(choice_segment);
    {
      uint8_t marker = (uint8_t)(-(int16_t)(dos_es_load16(view + 6) < 1));
      marker &= 0xfe;
      marker += 0x5d;
      uint16_t high = dos_es_load16(view + 0xa);
      view = dos_es_load16(view + 8);
      dos_set_es(high);
      dos_es_store8(view + 1, marker);
    }
  }
  /* Share the style address between the main label and optional right label. */
  work = (uint16_t)(far_uintptr_t)dialog;
  other = (uint16_t)((far_uintptr_t)dialog >> 16);
  work += 0x74;
  {
    dos_stack_push16(other);
    dos_stack_push16(work);
    view = choice_offset;
    dos_set_es(choice_segment);
    dos_stack_push16(dos_es_load16(view + 0xa));
    dos_stack_push16(dos_es_load16(view + 8));
    aux = other;
    other = row_y;
    /* @casm form=inc */ ++other;
    view = dos_es_load16(view);
    saved = work;
    work = text_x;
    saved_segment = aux;
    text_y = other;
    uint16_t txt_off = (uint16_t)dos_stack_pop16();
    uint16_t txt_seg = (uint16_t)dos_stack_pop16();
    uint16_t style_off = (uint16_t)dos_stack_pop16();
    uint16_t style_seg = (uint16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ refresh_render_words(work, other, view, txt_off, txt_seg, style_off, style_seg));
  }
  view = choice_offset;
  dos_set_es(choice_segment);
  {
    uint32_t hit = (uint32_t)(far_uintptr_t)(/* @casm order=rtl stage=after-push */ choice_strchr_words(dos_es_load16(view + 8), dos_es_load16(view + 0xa),'|'));
    right_offset = (uint16_t)hit;
    right_segment = (uint16_t)(hit >> 16);
    other = (uint16_t)(hit >> 16);
    work = (uint16_t)hit;
    if ((other |= work) == 0) goto next_choice;
  }
  {
    dos_stack_push16(saved_segment);
    dos_stack_push16(saved);
    other = right_segment;
    /* @casm form=inc */ ++work;
    right_offset = work;
    dos_stack_push16(other);
    dos_stack_push16(work);
    uint16_t txt_off = (uint16_t)dos_stack_pop16();
    uint16_t txt_seg = (uint16_t)dos_stack_pop16();
    uint16_t style_off = (uint16_t)dos_stack_pop16();
    uint16_t style_seg = (uint16_t)dos_stack_pop16();
    (right_width = (/* @casm stage=after-push */ measure_dialog_text_split(txt_off, txt_seg, style_off, style_seg)));
  }
  {
    dos_stack_push16(saved_segment);
    dos_stack_push16(saved);
    dos_stack_push16(right_segment);
    dos_stack_push16(right_offset);
    view = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = dos_es_load16(view + 0x20);
    aux = dos_es_load16(view + 0x48);
    aux += dos_es_load16(view + 0x22);
    aux <<= 1;
    work -= aux;
    work -= right_width;
    work += text_x;
    view = choice_offset;
    dos_set_es(choice_segment);
    view = dos_es_load16(view);
    other = text_y;
    uint16_t txt_off = (uint16_t)dos_stack_pop16();
    uint16_t txt_seg = (uint16_t)dos_stack_pop16();
    uint16_t style_off = (uint16_t)dos_stack_pop16();
    uint16_t style_seg = (uint16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ refresh_render_words(work, other, view, txt_off, txt_seg, style_off, style_seg));
  }
next_choice:
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (dialog_effective_font_words(dos_es_load16(view + 0x80), dos_es_load16(view + 0x82)));
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work += dos_es_load16(view + 0x46);
  row_y += work;
  view = choice_offset;
  dos_set_es(choice_segment);
  work = dos_es_load16(view + 0x10);
  other = dos_es_load16(view + 0x12);
  choice_offset = work;
  choice_segment = other;
  goto scan;
after_choices:
  if (redraw != 0) {
    if (dialog_primary_context < 0) {
      (draw_dialog_portrait_trampoline(dialog));
    }
    (draw_dialog_portrait_footer_trampoline(dialog));
    restore_dialog_background(dialog);
  }
  return;
}

/* Paint input fields, their prompts, and the replace-text highlight. */
/* @casm-func addr=0x1E14 seg=0x0000 size=522 cc=near-callee reg-args=ax spill-args=redraw save-regs=di,si locals="int16_t inner_x, int16_t field_x, int16_t inner_y, int16_t field_y, struct Ovl23Input far *input, uint8_t input_buffer[80], int16_t inner_width, int16_t field_width, int16_t inner_height, int16_t field_height, int16_t text_x, int16_t row_y, int16_t prompt_y" */
void draw_dialog_inputs_impl(int16_t redraw, struct Ovl23Dialog far *dialog) {
  int16_t inner_x;
  int16_t field_x;
  int16_t inner_y;
  int16_t field_y;
  struct Ovl23Input far *input;
  uint8_t input_buffer[80];
  int16_t inner_width;
  int16_t field_width;
  int16_t inner_height;
  int16_t field_height;
  int16_t text_x;
  int16_t row_y;
  int16_t prompt_y;
  /* @casm loc=si */ uint16_t style_offset;
  /* @casm loc=di */ uint16_t style_segment;
  struct Ovl23Input far *next;
  dialog_render_mode = 0;
  {
    int16_t v = dialog->text_width;
    v += dialog->text_margin;
    text_x = v;
  }
  row_y = dialog->text_spacing;
  next = (struct Ovl23Input far *)(far_uintptr_t)dialog->first_input;
next_input:
  input = next;
  {
    uint16_t t = (uint16_t)((far_uintptr_t)next >> 16);
    if ((t |= (uint16_t)(far_uintptr_t)input) == 0) {
      /* @casm branch=near */ goto done;
    }
  }
  (/* @casm order=rtl */ crt_copy_far_string((uint8_t far *)input_buffer, (uint8_t far *)(far_uintptr_t)input->text));
  if ((int16_t)crt_near_string_length(input_buffer) < (int16_t)input->limit) {
    crt_strcat(input_buffer, dialog_input_cursor_suffix);
  }
  {
    uint16_t font_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t font_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    font_offset += 0x74;
    uint16_t segment_copy = font_segment;
    int16_t text_y = row_y;
    text_y += 3;
    prompt_y = text_y;
    style_offset = font_offset;
    style_segment = segment_copy;
    (/* @casm order=rtl */ render_dialog_formatted_text(text_x, text_y, 0, (uint8_t far *)(far_uintptr_t)input->prompt, (struct Ovl23FontStyle far *)(far_uintptr_t)casm_make32(font_segment, font_offset)));
  }
  {
    int16_t v = input->prompt_width;
    v += text_x;
    field_x = v;
  }
  field_y = row_y;
  {
    /* @casm loc=cx */ int16_t w = input->input_width;
    w += 6;
    field_width = w;
  }
  {
    int16_t h;
    h = (/* @casm order=rtl */ dialog_effective_font(dialog->surface));
    h += 5;
    field_height = h;
    int16_t left = field_x;
    /* @casm loc=bx */ int16_t span = field_width;
    span += left;
    {
      /* @casm form=lea */ int16_t right = span + -1;
      (/* @casm order=rtl */ draw_dialog_rect_outline(left, row_y, right, ((struct Ovl23DialogColorBytes far *)dialog)->outline_color, /* @casm form=dec */ (h + row_y - 1),
          dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
    }
  }
  {
    int16_t a = field_x;
    /* @casm form=inc */ ++a;
    /* @casm form=inc */ ++a;
    inner_x = a;
  }
  {
    /* @casm loc=cx */ int16_t c = field_width;
    c -= 4;
    inner_width = c;
    {
      int16_t d = row_y;
      /* @casm form=inc */ ++d;
      /* @casm form=inc */ ++d;
      inner_y = d;
      {
        /* @casm loc=bx */ int16_t b = field_height;
        b -= 4;
        inner_height = b;
        int16_t fill_width = c;
        (/* @casm order=rtl */ fill_dialog_background_bytes(inner_x, d, fill_width, 0, 0, ((struct Ovl23DialogColorBytes far *)dialog)->color1, ((struct Ovl23DialogColorBytes far *)dialog)->color0,
            dialog->width, dialog->y, dialog->x, b,
            dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
      }
    }
  }
  if ((((struct Ovl23InputFlagByte far *)input)->flags_low & DIALOG_INPUT_REPLACE_TEXT) != 0) {
    {
      int16_t w = (/* @casm order=rtl */ measure_dialog_text((uint8_t far *)(far_uintptr_t)input->text, (struct Ovl23FontStyle far *)(far_uintptr_t)casm_make32(style_segment, style_offset)));
      /* @casm form=inc */ ++w;
      /* @casm form=inc */ ++w;
      inner_width = w;
    }
    (/* @casm order=rtl stage=before-push */ fill_dialog_background_bytes(inner_x, inner_y, inner_width, 0, 0, ((struct Ovl23DialogColorBytes far *)dialog)->color3, ((struct Ovl23DialogColorBytes far *)dialog)->color2,
        dialog->width, dialog->y, dialog->x, inner_height,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  {
    uint16_t font_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t font_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    font_offset += 0x74;
    (/* @casm order=rtl */ render_dialog_formatted_text(field_x + 3, field_y + 3, 0, (uint8_t far *)input_buffer,
        (struct Ovl23FontStyle far *)(far_uintptr_t)casm_make32(font_segment, font_offset)));
  }
  next = (struct Ovl23Input far *)(far_uintptr_t)input->next;
  /* @casm pad=nop */ goto next_input;
done:
  if (redraw != 0) {
    draw_dialog_portrait_footer_trampoline(dialog);
    restore_dialog_background(dialog);
  }
  return;
}

/* Refresh the image list and labels without rebuilding the dialog. */
/* @casm-func addr=0x201E seg=0x0000 size=602 cc=near-callee reg-args=ax,dx,bx spill-args=highlight,erase,labels save-regs=si locals="int16_t frame_padding_02, int16_t image_y, int16_t image_x, int16_t frame_padding_08, uint16_t image_segment, uint16_t image_offset, int16_t label_x, int16_t frame_padding_10, int16_t sprite_width, int16_t frame_padding_14, int16_t bottom" */
void refresh_dialog_impl(int16_t labels, int16_t erase, int16_t highlight, struct Ovl23Dialog far *dialog) {
  int16_t frame_padding_02, image_y, image_x, frame_padding_08;
  uint16_t image_segment, image_offset;
  int16_t label_x, frame_padding_10, sprite_width, frame_padding_14, bottom;
#ifndef __CASM__
  (void)sizeof(frame_padding_02); (void)sizeof(frame_padding_08); (void)sizeof(frame_padding_10); (void)sizeof(frame_padding_14);
#endif
  uint16_t work;
  uint16_t other;
  uint16_t view;
  uint16_t aux;
  uint16_t saved;
  dialog_render_mode = 0;
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = dos_es_load16(view + 0x5e);
  /* @casm branch=near */ if ((work |= dos_es_load16(view + 0x5c)) == 0) goto done;
  work = dos_es_load16(view + 0x5c);
  other = dos_es_load16(view + 0x5e);
record_image:
  image_offset = work;
  image_segment = other;
  view = image_offset;
  dos_set_es(image_segment);
  work = dos_es_load16(view + 0x12);
  if ((work |= dos_es_load16(view + 0x10)) != 0) {
    work = dos_es_load16(view + 0x10);
    other = dos_es_load16(view + 0x12);
    /* @casm pad=nop */ goto record_image;
  }
  work = dos_es_load16(view + 2);
  bottom = work;
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = dos_es_load16(view + 0x5c);
  other = dos_es_load16(view + 0x5e);
  image_offset = work;
  image_segment = other;
  work = dos_es_load16(view + 0xa);
  aux = work;
  work &= 0x10;
  work = -(int16_t)(work < 1);
  work &= 3;
  other = work;
  work += dos_es_load16(view + 0x10);
  other += dos_es_load16(view + 0x12);
  image_y = other;
  work += dos_es_load16(view + 0x48);
  image_x = work;
  other += dos_es_load16(view + 0x46);
  {
    /* @casm loc=cl */ uint8_t low = (uint8_t)aux;
    if ((low & 2) == 0) goto resource_width;
  }
  sprite_width = 16;
  /* @casm pad=nop */ goto erase_image;
resource_width:
  view = image_offset;
  dos_set_es(image_segment);
  saved = dos_es_load16(view + 4);
  work = saved;
  saved <<= 1;
  saved += work;
  saved <<= 2;
  {
    uint16_t high = dos_es_load16(view + 0xe);
    view = dos_es_load16(view + 0xc);
    dos_set_es(high);
  }
  work = dos_es_load16(view + saved + 0x3e);
  sprite_width = work;
erase_image:
  work = bottom;
  view = image_offset;
  dos_set_es(image_segment);
  work -= dos_es_load16(view);
  /* @casm form=inc */ ++work;
  if (erase == 0) goto scan;
  /* Preserve the source image ES while evaluating the dialog geometry. */
  {
    int16_t span = work;
    (/* @casm order=rtl stage=after-push */ fill_dialog_background_bytes(/* @casm form=dec */ (image_x - 1), /* @casm form=dec */ (dos_es_load16(view) + image_y - 1), /* @casm form=inc */ ((/* @casm form=inc loc=bx */ (sprite_width + 1)) + 1), 0, 0,
        ((struct Ovl23DialogColorBytes far *)dialog)->color1, ((struct Ovl23DialogColorBytes far *)dialog)->color0,
        dialog->width, dialog->y, dialog->x, /* @casm form=inc */ ((/* @casm form=inc */ (span + 1)) + 1), dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
scan:
  work = image_segment;
  /* @casm branch=near */ if ((work |= image_offset) == 0) goto after_images;
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(view + 0xa) & DIALOG_UNIT_IMAGES) != 0) {
    (/* @casm order=rtl */ render_dialog_unit(((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset))->sprite_group, 0, image_x, 100, 16, ((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset))->y + image_y));
    /* @casm pad=nop */ goto selected;
  }
  (/* @casm order=rtl stage=after-push form=lea */ draw_dialog_sprite_words(((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset))->sprite_group, image_x, &dialog_surface_height, ((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset))->y + image_y, ((uint16_t far *)((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset)))[6], ((uint16_t far *)((struct Ovl23Image far *)(far_uintptr_t)casm_make32(image_segment, image_offset)))[7]));
selected:
  work = image_offset;
  other = image_segment;
  view = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if (dos_es_load16(view + 0x50) != work) goto label;
  if (dos_es_load16(view + 0x52) != other) goto label;
  if (highlight == 0) goto label;
  if ((dos_es_load8(view + 0xa) & DIALOG_HIGHLIGHT_IMAGE) == 0) goto label;
  aux = dos_es_load16(view + 0x66);
  if ((aux |= dos_es_load16(view + 0x64)) == 0) goto label;
  dos_set_es(other);
  view = work;
  {
    int16_t top = dos_es_load16(view);
    top += image_y;
    aux = top;
    work = image_x;
    view = work;
    view += 16;
    /* @casm form=dec */ --work;
    other = aux;
    /* @casm form=dec */ --other;
    (/* @casm order=rtl stage=after-push */ draw_dialog_rect_outline(work, other, view, 15, top + 16, dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
label:
  if (labels == 0) goto advance;
  view = image_offset;
  dos_set_es(image_segment);
  work = dos_es_load16(view + 0xa);
  if ((work |= dos_es_load16(view + 8)) == 0) goto advance;
  saved = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = dos_es_load16(saved + 0x46);
  work += dos_es_load16(saved + 0x2e);
  work += dos_es_load16(saved + 0x32);
  work += image_x;
  label_x = work;
  {
    int16_t half_font = (int16_t)(dialog_effective_font_words(dos_es_load16(saved + 0x80), dos_es_load16(saved + 0x82)));
    half_font >>= 1;
    view = image_offset;
    dos_set_es(image_segment);
    int16_t y = dos_es_load16(view + 2);
    y -= dos_es_load16(view);
    y >>= 1;
    y -= half_font;
    y += dos_es_load16(view);
    y += image_y;
    work = (uint16_t)(far_uintptr_t)dialog;
    other = (uint16_t)((far_uintptr_t)dialog >> 16);
    work += 0x74;
    (refresh_render_words(label_x, y, 0, dos_es_load16(view + 8), dos_es_load16(view + 0xa), work, other));
  }
advance:
  view = image_offset;
  dos_set_es(image_segment);
  work = dos_es_load16(view + 0x10);
  other = dos_es_load16(view + 0x12);
  image_offset = work;
  image_segment = other;
  goto scan;
after_images:
  if (erase == 0) goto done;
  (draw_dialog_portrait_footer_trampoline(dialog));
  restore_dialog_background(dialog);
done:
  /* @casm pad=nop */ return;
}

/* @casm-func addr=0x2278 seg=0x0000 size=534 cc=far-caller save-regs=di,si locals="int16_t inner_x, int16_t inner_y, int16_t inner_width, int16_t frame_padding_08, int16_t reference_x, int16_t reference_width, int16_t reference_y, int16_t has_dialog, int16_t edge_y, int16_t edge_bottom, int16_t frame_padding_16, int16_t frame_padding_18" label=ovl_23_thunk_2710 */
void draw_dialog_frame_impl(struct Ovl23Dialog far *dialog, int16_t x, int16_t y, int16_t width, int16_t height) {
  int16_t inner_x;
  int16_t inner_y;
  int16_t inner_width;
  int16_t frame_padding_08;
  int16_t reference_x;
  int16_t reference_width;
  int16_t reference_y;
  int16_t has_dialog;
  int16_t edge_y;
  int16_t edge_bottom;
  int16_t frame_padding_16;
  int16_t frame_padding_18;
  /* @casm loc=si */ int16_t right_edge;
  int16_t bottom_edge;
  has_dialog = 0;
  {
    uint16_t seg = (uint16_t)((far_uintptr_t)dialog >> 16);
    if ((seg |= (uint16_t)(far_uintptr_t)dialog) == 0) goto have_dialog_flag;
  }
  has_dialog = 1;
have_dialog_flag:
  {
    /* @casm loc=ax */ int16_t w;
    if (has_dialog != 0) {
      reference_x = dialog->x;
      reference_y = dialog->y;
      w = dialog->width;
      /* @casm pad=nop */ goto save_reference_width;
    }
    reference_x = x;
    reference_y = y;
    w = width;
  save_reference_width:
    reference_width = w;
  }
  {
    uint16_t seg = (uint16_t)((far_uintptr_t)dialog >> 16);
    if ((seg |= (uint16_t)(far_uintptr_t)dialog) == 0) goto draw_frame_outline;
  }
  if ((dialog->flags & DIALOG_BORDERLESS) != 0) {
    /* @casm branch=near */ goto fill_frame_interior;
  }
draw_frame_outline:
  {
    /* @casm loc=cx */ int16_t b;
    int16_t r;
    int16_t t;
    /* @casm loc=bx */ int16_t u;
    int16_t xa;
    int16_t ua;
    xa = x;
    u = width + xa;
    r = u;
    /* @casm form=lea */ ua = u + -1;
    right_edge = r;
    (/* @casm order=rtl */ draw_dialog_rect_outline(xa, y, ua, 0, /* @casm form=dec */ (bottom_edge = b = (t = height + y)) - 1,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  {
    int16_t ia;
    int16_t ib;
    int16_t id;
    /* @casm form=lea */ ib = right_edge + -2;
    /* @casm form=inc */ ia = x + 1;
    /* @casm form=inc */ id = y + 1;
    (draw_dialog_rect_outline(ia, id, ib, dialog_frame_border_color, /* @casm form=lea */ (bottom_edge + -2),
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  {
    int16_t ia;
    int16_t ib;
    int16_t id;
    /* @casm form=inc */ ia = x + 2;
    /* @casm form=lea */ ib = bottom_edge + -3;
    /* @casm form=inc */ id = y + 2;
    bottom_edge = ia;
    edge_y = id;
    edge_bottom = ib;
    (dialog_frame_vline(ia, id, ib, dialog_frame_light_color,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  {
    int16_t ia;
    /* @casm form=lea */ ia = right_edge + -3;
    right_edge = ia;
    (/* @casm order=rtl */ dialog_frame_vline(ia, edge_y, edge_bottom, dialog_frame_shadow_color,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  {
    int16_t id;
    int16_t ia;
    int16_t ib;
    uint8_t c;
    id = right_edge;
    ia = bottom_edge;
    ib = edge_y;
    (/* @casm order=rtl */ dialog_frame_hline(ia, id, ib, c = dialog_frame_shadow_color,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
  (dialog_frame_hline(bottom_edge, right_edge, edge_bottom, dialog_frame_light_color,
      dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
fill_frame_interior:
  {
    int16_t inset;
    if (has_dialog != 0) {
      inset = dialog->flags & DIALOG_BORDERLESS;
      inset = (-(int16_t)((uint16_t)inset < 1)) & 3;
    } else {
      inset = 3;
    }
    inset += x;
    inner_x = inset;
  }
  {
    int16_t inset;
    if (has_dialog != 0) {
      inset = dialog->flags & DIALOG_BORDERLESS;
      inset = (-(int16_t)((uint16_t)inset < 1)) & 3;
      /* @casm pad=nop */ goto save_inner_y;
    }
    inset = 3;
  save_inner_y:
    inset += y;
    inner_y = inset;
  }
  {
    int16_t inset;
    if (has_dialog != 0) {
      inset = dialog->flags & DIALOG_BORDERLESS;
      inset = (-(int16_t)((uint16_t)inset < 1)) & 3;
      /* @casm pad=nop */ goto save_inner_width;
    }
    inset = 3;
  save_inner_width:
    inset <<= 1;
    inset -= width;
    inset = -inset;
    inner_width = inset;
  }
  {
    int16_t inset;
    if (has_dialog != 0) {
      inset = dialog->flags & DIALOG_BORDERLESS;
      inset = (-(int16_t)((uint16_t)inset < 1)) & 3;
      /* @casm pad=nop */ goto fill_inner_rect;
    }
    inset = 3;
  fill_inner_rect:
    inset <<= 1;
    inset -= height;
    inset = -inset;
    (fill_dialog_background_bytes(inner_x, inner_y, inner_width, 0, 0,
        dialog_default_background_alt_color_low, dialog_default_background_color_low,
        reference_width, reference_y, reference_x, inset,
        dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
  }
}

/* Display and modal input handling. */
/* @casm-func addr=0x248E seg=0x0000 size=207 cc=far-caller locals="uint8_t reserved_02[84], int16_t result, int16_t window_x, int16_t window_y, int16_t window_width, int16_t window_height" label=ovl_23_thunk_2AF2 */
int16_t show_dialog_without_input(struct Ovl23Dialog far *dialog) {
  uint8_t reserved_02[84];
  int16_t result;
  int16_t window_x;
  int16_t window_y;
  int16_t window_width;
  int16_t window_height;
  result = 1;
  {
    int16_t failed = prepare_dialog_layout(dialog);
    /* @casm branch=near */ if (/* @casm form=or */ failed != 0) goto done;
    dialog_render_mode = failed;
  }
  {
    uint16_t record = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    window_x = dos_es_load16(record + 0x10);
    window_y = dos_es_load16(record + 0x12);
    window_width = dos_es_load16(record + 0x14);
    window_height = dos_es_load16(record + 0x16);
    if (dialog_primary_context >= 0) {
      (/* @casm order=rtl */ draw_dialog_portrait_words(record, dos_get_es()));
    }
  }
  (draw_dialog_frame(dialog, window_x, window_y, window_width, window_height));
  (refresh_dialog(1, 0, 1, dialog));
  dialog_render_mode = 0;
  draw_dialog_text_lines(1, dialog);
  (/* @casm form=sub-zero */ draw_dialog_choices(0, dialog));
  (/* @casm form=sub-zero */ draw_dialog_inputs(0, dialog));
  if (dialog_primary_context < 0) {
    (draw_dialog_portrait_trampoline(dialog));
  }
  (draw_dialog_portrait_footer_trampoline(dialog));
  restore_dialog_background(dialog);
  result = 0;
done:
  return result;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x255E seg=0x0000 size=34 cc=far-caller label=ovl_23_thunk_2AAA */
void select_dialog_image(struct Ovl23Dialog far *dialog, uint32_t selected_image) {
  uint32_t image = selected_image;
  uint16_t dialog_offset = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(dialog_offset + OVL23_DIALOG_SELECTED_IMAGE_LOW_WORD, (uint16_t)image);
  dos_es_store16(dialog_offset + OVL23_DIALOG_SELECTED_IMAGE_HIGH_WORD, (uint16_t)(image >> 16));
  (refresh_dialog_words(0, 1, 1, dialog_offset, dos_get_es()));
  return;
}

/* Run the modal dialog, polling input and updating selection and portrait animation. */
/* @casm-func addr=0x2580 seg=0x0000 size=2820 cc=far-callee save-regs=si locals="int16_t selection_changed, uint16_t input_segment, uint16_t input_offset, int16_t choice_height, int16_t running, int16_t redraw, uint16_t start_tick_high, uint16_t start_tick_low, int16_t row_y, uint16_t image_segment, uint16_t image_offset, int16_t underlay, uint8_t key_text[2], uint16_t frames_segment, uint16_t frames_offset, int16_t king, int16_t choice_index, int16_t saved_palette_mode, int16_t hit, int16_t unit_index, int16_t wraps, int16_t missed, uint16_t choice_segment, uint16_t choice_offset, uint16_t tick_high, uint16_t tick_low, int16_t key, int16_t length_or_flag" label=ovl_23_thunk_116A */
int16_t run_loaded_dialog_impl(struct Ovl23Dialog far *dialog) {
  /* Mouse/keyboard dispatch shares the original selection, repaint, and cleanup tails. */
  int16_t selection_changed;
  uint16_t input_segment;
  uint16_t input_offset;
  int16_t choice_height;
  int16_t running;
  int16_t redraw;
  uint16_t start_tick_high;
  uint16_t start_tick_low;
  int16_t row_y;
  uint16_t image_segment;
  uint16_t image_offset;
  /* @casm init=uninit */ int16_t underlay;
  uint8_t key_text[2];
  /* @casm init=uninit */ uint16_t frames_segment;
  /* @casm init=uninit */ uint16_t frames_offset;
  int16_t king;
  int16_t choice_index;
  int16_t saved_palette_mode;
  int16_t hit;
  int16_t unit_index;
  int16_t wraps;
  int16_t missed;
  uint16_t choice_segment;
  uint16_t choice_offset;
  uint16_t tick_high;
  uint16_t tick_low;
  int16_t key;
  int16_t length_or_flag;
  /* @casm loc=ax */ int16_t work;
  /* ES-relative offsets are reused as the event loop walks each node list. */
  uint16_t ptr;
  uint16_t other;
  uint16_t count;
  uint16_t sub;

  redraw = 1;
  if (dialog_primary_context > 7) {
    work = 1;
  } else {
    /* @casm form=sub-zero */ work = 0;
  }
  king = work;
  /* @casm form=sub-zero */ work = 0;
  selection_changed = work;
  dialog_help_requested = work;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_BORDERLESS) != 0) {
    dialog_special_mode = 1;
    /* @casm pad=nop */ goto special_done;
  }
  dialog_special_mode = work;
special_done:
  dialog_render_mode = work;
  close_dialog_text_resource();
  /* @casm pad=nop */ goto drain_test;
drain:
  read_key();
drain_test:
  work = keyboard_buffer_has_key();
  if (/* @casm form=or */ work != 0) goto drain;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_MULTI_SELECT) == 0) goto choices_done;
  choice_index = work;
  /* @casm pad=nop */ goto choice_test;
choice_loop:
  count = (uint16_t)work;
  { /* @casm loc=cl */ uint8_t c8 = (uint8_t)count; count = c8; }
  other = 1;
  other <<= count;
  other &= dialog_choice_mask;
  (/* @casm order=rtl */ set_dialog_choice_value_words(ptr, dos_get_es(), (/* @casm form=inc */ (work + 1)), (int16_t)other));
  /* @casm form=inc */ ++choice_index;
choice_test:
  work = choice_index;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((int16_t)dos_es_load16(ptr + OVL23_DIALOG_CHOICE_COUNT) > work) goto choice_loop;
choices_done:
  dos_es_store16(ptr + OVL23_DIALOG_RESULT, 0);
  work = (int16_t)dialog_effective_font_words(dos_es_load16(ptr + OVL23_DIALOG_SURFACE_LOW_WORD), dos_es_load16(ptr + OVL23_DIALOG_SURFACE_HIGH_WORD));
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work += (int16_t)dos_es_load16(ptr + OVL23_DIALOG_BORDER_WIDTH);
  choice_height = work;
  if (dialog_primary_context >= 0) {
    (/* @casm order=rtl */ set_primary_portrait_words(ptr, dos_get_es()));
  }
  if (dialog_secondary_context >= 0) {
    set_mission_portrait_call(dialog);
  }
  if (dialog_tertiary_context >= 0) {
    set_mayor_portrait_call(dialog);
  }
  load_dialog_portrait_resources(dialog);
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x6A);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x68)) != 0) {
    work = (int16_t)dos_es_load16(ptr + 0x68);
    other = dos_es_load16(ptr + 0x6A);
    image_offset = (uint16_t)work;
    image_segment = other;
    dos_set_es(other);
    ptr = (uint16_t)work;
    work = (int16_t)dos_es_load16(ptr + 0x10);
    other = dos_es_load16(ptr + 0x12);
    frames_offset = (uint16_t)work;
    frames_segment = other;
  }
  work = prepare_dialog_layout(dialog);
  if (/* @casm form=or */ work != 0) {
    /* @casm branch=near */
    goto finish;
  }
  if (/* @casm form=dir-rm */ dialog_king_animation != work) {
    {
      int32_t w32 = (int32_t)work;
      (/* @casm order=rtl */ dialog_blit_to_saved((uint16_t)w32, (uint16_t)(w32 >> 16), VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, dialog_saved_surface[0], dialog_saved_surface[1], dialog_saved_surface[2], dialog_saved_surface[3], dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment));
    }
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_NO_UNDERLAY) == 0) {
    work = (save_dialog_underlay_bx((/* @casm form=lea */ &dialog_surface_height), -8, -1, dos_es_load16(ptr + 0x1E), dos_es_load16(ptr + 0x1C), dos_es_load16(ptr + 0x1A), dos_es_load16(ptr + 0x18)));
    underlay = work;
  }
  running = 1;
  {
    uint32_t now = get_timer_count_indirect();
    start_tick_low = (uint16_t)now;
    start_tick_high = (uint16_t)(now >> 16);
  }
  dialog_refresh_hook();
  if (dialog_palette_pending != 0) {
    work = (int16_t)dialog_palette_mode;
    saved_palette_mode = work;
    dialog_palette_mode = 0;
    upload_theme_palette(0xFC00, 0xA000);
    work = saved_palette_mode;
    dialog_palette_mode = (uint16_t)work;
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_DISPLAY_ONLY) == 0) goto main_loop;
  (redraw_dialog_words(ptr, dos_get_es()));
  goto finish;
main_loop:
  select_music_for_state();
#ifdef NATIVE39_BUILD
  if (g_ovl23_hover_tip_cb != 0) {
    g_ovl23_hover_tip_cb((int16_t)dos_es_load16(ptr + 0x4E));
  }
#endif
  /* @casm form=sub-zero */ work = 0;
  dialog_poll_mouse(work);
  missed = 0;
#ifndef NATIVE39_BUILD
  if (dialog_mouse_enabled == 0) {
    /* @casm branch=near */
    goto key_phase;
  }
#endif
  if (dialog_mouse_visible == 0) {
    /* @casm branch=near */
    goto key_phase;
  }
  work = dialog_mouse_x;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((int16_t)dos_es_load16(ptr + 0x10) > work) goto mouse_outside;
  count = (uint16_t)dialog_mouse_y;
  if ((int16_t)dos_es_load16(ptr + 0x12) > (int16_t)count) goto mouse_outside;
  other = dos_es_load16(ptr + 0x14);
  other += dos_es_load16(ptr + 0x10);
  if ((int16_t)other <= work) goto mouse_outside;
  work = (int16_t)dos_es_load16(ptr + 0x16);
  work += (int16_t)dos_es_load16(ptr + 0x12);
  if (work > (int16_t)count) goto mouse_inside;
mouse_outside:
#ifdef NATIVE39_BUILD
  if (dialog_mouse_enabled == 0) goto key_phase;
#endif
  selection_changed = 1;
  /* @casm form=sub-zero */ work = 0;
  dos_es_store16(ptr + 0x4E, (uint16_t)work);
  dos_es_store16(ptr + 0x4C, (uint16_t)work);
  (/* @casm order=rtl */ select_dialog_image_words(ptr, dos_get_es(), (uint16_t)work, (uint16_t)work));
  goto key_phase;
mouse_inside:
  work = (int16_t)dos_es_load16(ptr + 0x56);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x54)) == 0) goto mouse_images;
  work = (int16_t)dos_es_load16(ptr + 0x54);
  other = dos_es_load16(ptr + 0x56);
  choice_offset = (uint16_t)work;
  choice_segment = other;
  work = (int16_t)dos_es_load16(ptr + 0x26);
  row_y = work;
  hit = 0;
choice_scan:
  work = (int16_t)other;
  if ((work |= (int16_t)choice_offset) == 0) {
    /* @casm branch=near */
    goto mouse_scan_done;
  }
  work = row_y;
  /* @casm form=dec */ --work;
  if (work > dialog_mouse_y) goto choice_scan_next;
  work = choice_height;
  work += row_y;
  /* @casm form=dec */ --work;
  if (work <= dialog_mouse_y) goto choice_scan_next;
  ptr = choice_offset;
  dos_set_es(choice_segment);
  if ((dos_es_load8(ptr) & 1) != 0) goto choice_scan_next;
  sub = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)ptr;
  dos_es_store16(sub + 0x4C, (uint16_t)work);
  dos_es_store16(sub + 0x4E, other);
  work = 1;
  hit = work;
  selection_changed = work;
choice_scan_next:
  work = choice_height;
  row_y += work;
  ptr = choice_offset;
  dos_set_es(choice_segment);
  work = (int16_t)dos_es_load16(ptr + 0x10);
  other = dos_es_load16(ptr + 0x12);
  choice_offset = (uint16_t)work;
  choice_segment = other;
  if (hit == 0) goto choice_scan;
  /* @casm pad=nop2 */ goto mouse_scan_done;
mouse_images:
  work = (int16_t)dos_es_load16(ptr + 0x5E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x5C)) == 0) {
    /* @casm branch=near */
    goto key_phase;
  }
  work = (int16_t)dos_es_load16(ptr + 0x5C);
  other = dos_es_load16(ptr + 0x5E);
  image_offset = (uint16_t)work;
  image_segment = other;
  hit = 0;
image_scan:
  work = (int16_t)other;
  if ((work |= (int16_t)image_offset) == 0) goto mouse_scan_done;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  {
    uint8_t flags_byte = dos_es_load8(ptr + OVL23_DIALOG_FLAGS);
    work = (int16_t)((uint16_t)flags_byte & DIALOG_BORDERLESS);
  }
  work = -((uint16_t)work < 1);
  work &= 3;
  count = (uint16_t)work;
  work += (int16_t)dos_es_load16(ptr + 0x12);
  sub = image_offset;
  dos_set_es(image_segment);
  work += (int16_t)dos_es_load16(sub);
  if (work > dialog_mouse_y) goto image_scan_next;
  count += dos_es_load16(sub + 2);
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  count += dos_es_load16(ptr + 0x12);
  if ((int16_t)count <= dialog_mouse_y) goto image_scan_next;
  hit = 1;
  (/* @casm order=rtl */ select_dialog_image_words(ptr, dos_get_es(), sub, other));
image_scan_next:
  ptr = image_offset;
  dos_set_es(image_segment);
  work = (int16_t)dos_es_load16(ptr + 0x10);
  other = dos_es_load16(ptr + 0x12);
  image_offset = (uint16_t)work;
  image_segment = other;
  if (hit == 0) goto image_scan;
mouse_scan_done:
  if (hit != 0) goto key_phase;
  missed = 1;
key_phase:
  if (running == 0) {
    /* @casm branch=near */
    goto idle;
  }
  work = keyboard_buffer_has_key();
  if (/* @casm form=or */ work == 0) {
    /* @casm branch=near */
    goto idle;
  }
  work = read_key();
  key = work;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x62);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x60)) == 0) {
    /* @casm branch=near */
    goto plain_key;
  }
  work = (int16_t)dos_es_load16(ptr + 0x60);
  other = dos_es_load16(ptr + 0x62);
  input_offset = (uint16_t)work;
  input_segment = other;
  work = key;
  if ((work -= KEY_BACKSPACE) == 0) {
    /* @casm branch=near */
    goto input_backspace;
  }
  if ((work -= 5) == 0) {
    /* @casm branch=near */
    goto accept_key;
  }
  if ((work -= 0xE) == 0) {
    /* @casm branch=near */
    goto cancel_key;
  }
  if ((work -= 0x120) != 0) {
    if ((work -= 0x18) == 0) {
      /* @casm branch=near */
      goto input_delete;
    }
    if (key >= 0x100) {
      /* @casm branch=near */
      goto idle;
    }
    ptr = (uint16_t)key;
    if ((dialog_character_class[ptr] & 0x57) == 0) {
      /* @casm branch=near */
      goto idle;
    }
    ptr = input_offset;
    dos_set_es(input_segment);
    if ((dos_es_load8(ptr) & DIALOG_INPUT_REPLACE_TEXT) != 0) {
      {
        uint16_t text_segment = dos_es_load16(ptr + 0xE);
        sub = dos_es_load16(ptr + 0xC);
        dos_set_es(text_segment);
      }
      dos_es_store8(sub, 0);
      ptr = input_offset;
      dos_set_es(input_segment);
      dos_es_store8(ptr, (uint8_t)(dos_es_load8(ptr) & DIALOG_INPUT_KEEP_TEXT_MASK));
    }
    {
      uint8_t key_byte = (uint8_t)key;
      key_text[0] = key_byte;
    }
    key_text[1] = 0;
    ptr = input_offset;
    dos_set_es(input_segment);
    work = (int16_t)dialog_far_strlen_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE));
    ptr = input_offset;
    dos_set_es(input_segment);
    if ((uint16_t)work >= dos_es_load16(ptr + 6)) goto input_redraw;
    (dialog_far_strcat_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE), (uint8_t far *)key_text));
    /* @casm pad=nop */ goto input_redraw;
  }
  if (dialog_active_portrait == 0) {
    /* @casm branch=near */
    goto idle;
  }
  running = 0;
help_requested:
  dialog_help_requested = 1;
  goto idle;
input_backspace:
  ptr = input_offset;
  dos_set_es(input_segment);
  work = (int16_t)dialog_far_strlen_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE));
  if (/* @casm form=or */ work == 0) goto input_clear_flag;
  ptr = input_offset;
  dos_set_es(input_segment);
  work = (int16_t)dialog_far_strlen_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE));
  length_or_flag = work;
  ptr = input_offset;
  dos_set_es(input_segment);
  {
    uint16_t text_segment = dos_es_load16(ptr + 0xE);
    ptr = dos_es_load16(ptr + 0xC);
    dos_set_es(text_segment);
  }
  sub = (uint16_t)work;
  dos_es_store8(ptr + sub + 0xFFFF, 0);
input_clear_flag:
  ptr = input_offset;
  dos_set_es(input_segment);
  dos_es_store8(ptr, (uint8_t)(dos_es_load8(ptr) & DIALOG_INPUT_KEEP_TEXT_MASK));
input_redraw:
  draw_dialog_inputs(1, dialog);
  /* @casm pad=nop */ goto idle;
input_delete:
  ptr = input_offset;
  dos_set_es(input_segment);
  if ((dos_es_load8(ptr) & DIALOG_INPUT_REPLACE_TEXT) == 0) {
    /* @casm branch=near */
    goto idle;
  }
  {
    uint16_t text_segment = dos_es_load16(ptr + 0xE);
    sub = dos_es_load16(ptr + 0xC);
    dos_set_es(text_segment);
  }
  dos_es_store8(sub, 0);
  goto input_clear_flag;
plain_key:
  if (key >= 0x100) goto plain_key_upper;
  ptr = (uint16_t)key;
  if ((dialog_character_class[ptr] & 2) == 0) goto plain_key_upper;
  key -= 0x20;
plain_key_upper:
  ptr = (uint16_t)(far_uintptr_t)dialog;
  work = (int16_t)dos_es_load16(ptr + 0x56);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x54)) != 0) {
    /* @casm branch=near */ goto choice_key;
  }
  work = key;
  if ((work -= KEY_ESCAPE) == 0) {
    /* @casm branch=near */
    goto cancel_key;
  }
  if ((work -= 0x12D) == 0) {
    /* @casm branch=near */
    goto image_key_up;
  }
  if ((work -= 8) != 0) {
    dos_es_store8(ptr + OVL23_DIALOG_FLAGS, (uint8_t)(dos_es_load8(ptr + OVL23_DIALOG_FLAGS) | DIALOG_HIGHLIGHT_IMAGE));
    work = (int16_t)dos_es_load16(ptr + 0x52);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x50)) == 0) {
      /* @casm branch=near */
      goto accept_key;
    }
    if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_UNIT_IMAGES) == 0) {
      /* @casm branch=near */
      goto accept_key;
    }
    {
      uint16_t image_seg = dos_es_load16(ptr + 0x52);
      sub = dos_es_load16(ptr + 0x50);
      dos_set_es(image_seg);
    }
    work = (int16_t)dos_es_load16(sub + 4);
    unit_index = work;
    ptr = (uint16_t)((work * 0x1C));
    if (dialog_unit_hint_pending[ptr] == 0) {
      /* @casm branch=near */
      goto accept_key;
    }
    dialog_unit_hint_pending[ptr] = 0;
    (/* @casm form=shared-call order=rtl */ select_dialog_image_split(dialog, sub, dos_get_es()));
    goto idle;
  }
  dos_es_store8(ptr + OVL23_DIALOG_FLAGS, (uint8_t)(dos_es_load8(ptr + OVL23_DIALOG_FLAGS) | DIALOG_HIGHLIGHT_IMAGE));
  work = (int16_t)dos_es_load16(ptr + 0x5E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x5C)) == 0) {
    /* @casm branch=near */
    goto idle;
  }
  work = (int16_t)dos_es_load16(ptr + 0x52);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x50)) != 0) {
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    {
      uint16_t image_seg = dos_es_load16(ptr + 0x52);
      sub = dos_es_load16(ptr + 0x50);
      dos_set_es(image_seg);
    }
    work = (int16_t)dos_es_load16(sub + 0x10);
    other = dos_es_load16(sub + 0x12);
    image_offset = (uint16_t)work;
    image_segment = other;
    if ((other |= (uint16_t)work) != 0) goto image_down_select;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  }
  work = (int16_t)dos_es_load16(ptr + 0x5C);
  other = dos_es_load16(ptr + 0x5E);
  image_offset = (uint16_t)work;
  image_segment = other;
image_down_select:
  (/* @casm form=shared-call-anchor */ select_dialog_image_split(dialog, (uint16_t)work, image_segment));
  goto idle;
image_key_up:
  dos_es_store8(ptr + OVL23_DIALOG_FLAGS, (uint8_t)(dos_es_load8(ptr + OVL23_DIALOG_FLAGS) | DIALOG_HIGHLIGHT_IMAGE));
  work = (int16_t)dos_es_load16(ptr + 0x5E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x5C)) == 0) {
    /* @casm branch=near */
    goto idle;
  }
  work = (int16_t)dos_es_load16(ptr + 0x52);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x50)) != 0) {
    work = (int16_t)dos_es_load16(ptr + 0x50);
    other = dos_es_load16(ptr + 0x52);
    if (dos_es_load16(ptr + 0x5C) != (uint16_t)work) goto image_up_previous;
    if (dos_es_load16(ptr + 0x5E) != other) goto image_up_previous;
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x5C);
  other = dos_es_load16(ptr + 0x5E);
image_up_last_store:
  image_offset = (uint16_t)work;
  image_segment = other;
  ptr = image_offset;
  dos_set_es(image_segment);
  work = (int16_t)dos_es_load16(ptr + 0x12);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x10)) == 0) goto image_up_select;
  work = (int16_t)dos_es_load16(ptr + 0x10);
  other = dos_es_load16(ptr + 0x12);
  goto image_up_last_store;
image_up_previous:
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x5C);
  other = dos_es_load16(ptr + 0x5E);
image_up_previous_store:
  image_offset = (uint16_t)work;
  image_segment = other;
  ptr = image_offset;
  dos_set_es(image_segment);
  work = (int16_t)dos_es_load16(ptr + 0x10);
  other = dos_es_load16(ptr + 0x12);
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if (dos_es_load16(ptr + 0x50) != (uint16_t)work) goto image_up_previous_store;
  if (dos_es_load16(ptr + 0x52) != other) goto image_up_previous_store;
image_up_select:
  (/* @casm form=shared-call */ select_dialog_image_split(dialog, image_offset, image_segment));
  goto idle;
choice_key:
  work = key;
  if (work == KEY_SPACE) {
    /* @casm branch=near */
    goto choice_toggle;
  }
  if (work > KEY_SPACE) {
    /* @casm branch=near */ goto choice_key_high;
  }
  if ((work -= KEY_ENTER) == 0) {
    /* @casm branch=near */
    goto choice_toggle;
  }
  if ((work -= 0xE) == 0) goto cancel_key;
  /* @casm branch=near */
  goto choice_hotkey;
cancel_key:
  dos_es_store16(ptr, 0xFFFF);
accept_key:
  running = 0;
idle:
  if (dialog_king_animation == 0) goto king_done;
  work = (int16_t)frames_segment;
  if ((work |= (int16_t)frames_offset) == 0) goto king_done;
  {
    /* @casm wide=dx:ax */ uint32_t now = get_timer_count_indirect();
    if ((int32_t)now < (int32_t)dialog_king_deadline) goto king_done;
  }
  work = dialog_king_frame;
  ptr = frames_offset;
  dos_set_es(frames_segment);
  {
    uint16_t resource_segment = dos_es_load16(ptr + 0xE);
    ptr = dos_es_load16(ptr + 0xC);
    dos_set_es(resource_segment);
  }
  if ((int16_t)dos_es_load16(ptr + 4) <= work) goto king_done;
  /* @casm form=inc */ ++dialog_king_frame;
  (dlg_blit_saved_background(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, dialog_surface_height, dialog_surface_stride, dialog_surface_offset, dialog_surface_segment, dialog_saved_surface[0], dialog_saved_surface[1], dialog_saved_surface[2], dialog_saved_surface[3]));
  redraw = 1;
  {
    uint32_t deadline = get_timer_count_indirect();
    deadline += 10;
    dialog_king_deadline = deadline;
  }
king_done:
  if (redraw == 0) {
    /* @casm branch=near */
    goto check_selection;
  }
  (redraw_dialog(dialog));
  goto after_redraw;
choice_down:
  wraps = 0;
  do {
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = (int16_t)dos_es_load16(ptr + 0x4E);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) != 0) {
      work = (int16_t)dos_get_es();
      {
        uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
        sub = dos_es_load16(ptr + 0x4C);
        dos_set_es(choice_seg);
      }
      count = dos_es_load16(sub + 0x10);
      other = dos_es_load16(sub + 0x12);
      dos_set_es((uint16_t)work);
      dos_es_store16(ptr + 0x4C, count);
      dos_es_store16(ptr + 0x4E, other);
    }
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = (int16_t)dos_es_load16(ptr + 0x4E);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) == 0) {
      work = (int16_t)dos_es_load16(ptr + 0x54);
      other = dos_es_load16(ptr + 0x56);
      dos_es_store16(ptr + 0x4C, (uint16_t)work);
      dos_es_store16(ptr + 0x4E, other);
      /* @casm form=inc */ ++wraps;
    }
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    {
      uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
      ptr = dos_es_load16(ptr + 0x4C);
      dos_set_es(choice_seg);
    }
    if ((dos_es_load8(ptr) & 1) == 0) {
      /* @casm branch=near */
      goto selection_moved;
    }
  } while (wraps < 2);
  /* @casm pad=nop */ goto selection_moved;
choice_up:
  wraps = 0;
  do {
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = (int16_t)dos_es_load16(ptr + 0x4E);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) != 0) {
      work = (int16_t)dos_get_es();
      {
        uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
        sub = dos_es_load16(ptr + 0x4C);
        dos_set_es(choice_seg);
      }
      count = dos_es_load16(sub + 0x14);
      other = dos_es_load16(sub + 0x16);
      dos_set_es((uint16_t)work);
      dos_es_store16(ptr + 0x4C, count);
      dos_es_store16(ptr + 0x4E, other);
    }
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work = (int16_t)dos_es_load16(ptr + 0x4E);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) == 0) {
      work = (int16_t)dos_es_load16(ptr + 0x70);
      other = dos_es_load16(ptr + 0x72);
      dos_es_store16(ptr + 0x4C, (uint16_t)work);
      dos_es_store16(ptr + 0x4E, other);
      /* @casm form=inc */ ++wraps;
    }
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    {
      uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
      ptr = dos_es_load16(ptr + 0x4C);
      dos_set_es(choice_seg);
    }
    if ((dos_es_load8(ptr) & 1) == 0) goto selection_moved;
  } while (wraps < 2);
  /* @casm pad=nop */ goto selection_moved;
choice_toggle:
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x4E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) == 0) {
    /* @casm branch=near */
    goto idle;
  }
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_MULTI_SELECT) == 0) goto choose_selected;
  if (key != 0xD) {
    {
      uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
      ptr = dos_es_load16(ptr + 0x4C);
      dos_set_es(choice_seg);
    }
    work = -(int16_t)(-((uint16_t)dos_es_load16(ptr + 6) < 1));
    dos_es_store16(ptr + 6, (uint16_t)work);
  }
  if (key != 0xD) goto selection_moved;
  running = 0;
selection_moved:
  selection_changed = 1;
  /* @casm pad=nop */ goto idle;
choose_selected:
  if (key != 0x13B) goto choose_take;
  if (dialog_active_portrait != 0) goto choose_take;
  /* @casm branch=near */
  goto idle;
choose_take:
  {
    uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
    sub = dos_es_load16(ptr + 0x4C);
    dos_set_es(choice_seg);
  }
  work = (int16_t)dos_es_load16(sub + 4);
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(ptr, (uint16_t)work);
  running = 0;
  if (key != 0x13B) {
    /* @casm branch=near */
    goto idle;
  }
  /* @casm pad=nop */ goto help_requested;
hotkey_loop:
  work = (int16_t)choice_segment;
  if ((work |= (int16_t)choice_offset) == 0) goto hotkey_done;
  work = key;
  ptr = choice_offset;
  dos_set_es(choice_segment);
  if (dos_es_load16(ptr + 2) == (uint16_t)work) {
    hit = 1;
    /* @casm pad=nop */ goto hotkey_test;
  }
  work = (int16_t)dos_es_load16(ptr + 0x10);
  other = dos_es_load16(ptr + 0x12);
hotkey_store:
  choice_offset = (uint16_t)work;
  choice_segment = other;
hotkey_test:
  if (hit == 0) goto hotkey_loop;
hotkey_done:
  if (hit == 0) {
    /* @casm branch=near */
    goto idle;
  }
  work = (int16_t)choice_offset;
  other = choice_segment;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(ptr + 0x4C, (uint16_t)work);
  dos_es_store16(ptr + 0x4E, other);
  selection_changed = 1;
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_MULTI_SELECT) == 0) {
    /* @casm branch=near */
    goto accept_key;
  }
  dos_set_es(other);
  ptr = (uint16_t)work;
  work = -(int16_t)(-((uint16_t)dos_es_load16(ptr + 6) < 1));
  dos_es_store16(ptr + 6, (uint16_t)work);
  /* @casm pad=nop */ goto idle;
choice_key_high:
  if ((work -= 0x13B) == 0) {
    /* @casm branch=near */
    goto choice_toggle;
  }
  if ((work -= 0xD) == 0) {
    /* @casm branch=near */
    goto choice_up;
  }
  if ((work -= 8) != 0) goto choice_hotkey;
  /* @casm branch=near */
  goto choice_down;
choice_hotkey:
  hit = 0;
  work = (int16_t)dos_es_load16(ptr + 0x54);
  other = dos_es_load16(ptr + 0x56);
  /* @casm pad=nop */ goto hotkey_store;
check_selection:
  if (selection_changed == 0) goto after_redraw;
  draw_dialog_choices(1, dialog);
after_redraw:
  /* @casm form=sub-zero */ work = 0;
  redraw = work;
  selection_changed = work;
  if (/* @casm form=dir-rm */ dialog_mouse_clicked == (uint16_t)work) goto click_done;
  if (missed != work) goto click_done;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x56);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x54)) == 0) goto click_images;
  work = (int16_t)dos_es_load16(ptr + 0x4E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) == 0) {
    if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_ALLOW_EMPTY_SELECTION) == 0) goto click_done;
  }
  work = (int16_t)dos_es_load16(ptr + 0x4E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) != 0) goto click_toggle_check;
click_stop:
  running = 0;
click_done:
  if (dialog_mouse_clicked == 0) goto right_done;
  if (running != 0) goto right_done;
  if (dialog_active_portrait == 0) goto right_done;
  if (dialog_mouse_right_button == 0) goto right_done;
  dialog_help_requested = 1;
right_done:
  if (running == 0) goto release_zero;
  if (dialog_mouse_button_held == 0) goto release_zero;
  length_or_flag = 1;
  /* @casm pad=nop */ goto release_wait;
click_toggle_check:
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_MULTI_SELECT) == 0) goto click_stop;
  {
    uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
    ptr = dos_es_load16(ptr + 0x4C);
    dos_set_es(choice_seg);
  }
  work = -(int16_t)(-((uint16_t)dos_es_load16(ptr + 6) < 1));
  dos_es_store16(ptr + 6, (uint16_t)work);
  selection_changed = 1;
  /* @casm pad=nop */ goto click_done;
click_images:
  work = (int16_t)dos_es_load16(ptr + 0x5E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x5C)) == 0) goto click_stop;
  work = (int16_t)dos_es_load16(ptr + 0x52);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x50)) == 0) goto click_stop;
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_UNIT_IMAGES) == 0) goto click_stop;
  {
    uint16_t image_seg = dos_es_load16(ptr + 0x52);
    sub = dos_es_load16(ptr + 0x50);
    dos_set_es(image_seg);
  }
  work = (int16_t)dos_es_load16(sub + 4);
  unit_index = work;
  ptr = (uint16_t)((work * 0x1C));
  if (dialog_unit_hint_pending[ptr] == 0) {
    /* @casm branch=near */
    goto click_stop;
  }
  dialog_unit_hint_pending[ptr] = 0;
  (/* @casm order=rtl */ select_dialog_image_split(dialog, sub, dos_get_es()));
  goto click_done;
release_zero:
  length_or_flag = 0;
release_wait:
  /* @casm form=sub-zero */ work = 0;
  other = (uint16_t)length_or_flag;
  dialog_wait_mouse_release(work, (int16_t)other);
  if (dialog_timed_exit == 0) goto timed_done;
  {
    uint32_t now = get_timer_count_indirect();
    /* @casm wide=bx:cx */ uint32_t limit;
    tick_low = (uint16_t)now;
    tick_high = (uint16_t)(now >> 16);
    limit = casm_make32(start_tick_high, start_tick_low) + 0x78;
    if ((int32_t)now < (int32_t)limit) goto timed_done;
  }
  running = 0;
timed_done:
  if (running != 0) {
    /* @casm branch=near */
    goto main_loop;
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x62);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x60)) != 0) {
    {
      uint16_t input_seg = dos_es_load16(ptr + 0x62);
      ptr = dos_es_load16(ptr + 0x60);
      dos_set_es(input_seg);
    }
    (dialog_far_strcpy_from_words((uint8_t far *)dialog_numeric_default_text, dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE)));
    goto result_done;
  }
  if (dos_es_load16(ptr) != 0) goto result_done;
  work = (int16_t)dos_es_load16(ptr + 0x4E);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x4C)) != 0) {
    {
      uint16_t choice_seg = dos_es_load16(ptr + 0x4E);
      sub = dos_es_load16(ptr + 0x4C);
      dos_set_es(choice_seg);
    }
    work = (int16_t)dos_es_load16(sub + 4);
  } else {
    work = (int16_t)dos_es_load16(ptr + 0x52);
    if ((work |= (int16_t)dos_es_load16(ptr + 0x50)) == 0) goto result_done;
    {
      uint16_t image_seg = dos_es_load16(ptr + 0x52);
      sub = dos_es_load16(ptr + 0x50);
      dos_set_es(image_seg);
    }
    work = (int16_t)dos_es_load16(sub + 6);
  }
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(ptr, (uint16_t)work);
result_done:
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_NO_UNDERLAY) == 0) {
    (restore_dialog_underlay_bx((/* @casm form=lea */ &dialog_surface_height), underlay, -1, dos_es_load16(ptr + 0x1E), dos_es_load16(ptr + 0x1C), dos_es_load16(ptr + 0x1A), dos_es_load16(ptr + 0x18)));
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 0x6A);
  if ((work |= (int16_t)dos_es_load16(ptr + 0x68)) == 0) goto portrait_done;
  if (dialog_buffer_mode != 1) {
    {
      uint16_t portrait_seg = dos_es_load16(ptr + 0x6A);
      ptr = dos_es_load16(ptr + 0x68);
      dos_set_es(portrait_seg);
    }
    release_dialog_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE));
  }
  if (king == 0) goto portrait_done;
  if (dialog_buffer_mode != 0) goto portrait_done;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  {
    uint16_t portrait_seg = dos_es_load16(ptr + 0x6A);
    ptr = dos_es_load16(ptr + 0x68);
    dos_set_es(portrait_seg);
  }
  {
    uint16_t frames_seg = dos_es_load16(ptr + 0x12);
    ptr = dos_es_load16(ptr + 0x10);
    dos_set_es(frames_seg);
  }
  image_offset = ptr;
  image_segment = dos_get_es();
  release_dialog_words(dos_es_load16(ptr + 0xC), dos_es_load16(ptr + 0xE));
portrait_done:
  restore_dialog_background(dialog);
finish:
  work = -1;
  dialog_primary_context = work;
  dialog_secondary_context = work;
  dialog_tertiary_context = work;
  /* @casm form=sub-zero */ work = 0;
  dialog_special_mode = (uint16_t)work;
  dialog_active_portrait = (uint16_t)work;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((dos_es_load8(ptr + OVL23_DIALOG_FLAGS) & DIALOG_MULTI_SELECT) == 0) goto mask_done;
  dialog_choice_mask = (uint16_t)work;
  choice_index = work;
  goto mask_test;
mask_loop:
  work = (int16_t)(/* @casm order=rtl */ get_dialog_choice_value_words(ptr, dos_get_es(), (/* @casm form=inc */ (work + 1))));
  if (/* @casm form=or */ work != 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)choice_index;
      work = 1;
      work <<= shift;
    }
    dialog_choice_mask |= (uint16_t)work;
  }
  /* @casm form=inc */ ++choice_index;
mask_test:
  work = choice_index;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  if ((int16_t)dos_es_load16(ptr + 2) > work) goto mask_loop;
mask_done:
  dialog_refresh_hook();
  if (dialog_buffer_mode != 0) {
    dialog_audio_cleanup();
  }
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr);
  return work;
}

/* @casm-func addr=0x3084 seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_27C4 */
void set_dialog_source(uint32_t source, uint16_t kind) {
  uint32_t value = source;
  dialog_source = value;
  dialog_source_kind = kind;
  return;
}

/* @casm-func addr=0x309C seg=0x0000 size=520 cc=far-caller locals="uint8_t number_buffer[40], int16_t padding_count, uint8_t *token, int16_t value_index" label=ovl_23_thunk_1910 */
void expand_dialog_placeholders(uint8_t *text, uint8_t *output) {
  /* Expand string, numeric, country, and year placeholders in template prose. */
  uint8_t number_buffer[40];
  int16_t padding_count;
  uint8_t *token;
  int16_t value_index;
#ifndef __CASM__
  (void)sizeof(value_index);
#endif
  uint8_t *cursor = output;
  cursor[0] = 0;
again:
  {
    uint8_t *mark = crt_file_error_check(text, 37);
    token = mark;
    if (/* @casm form=or */ mark != 0) {
      cursor = mark;
      cursor[0] = 0;
    }
  }
  cursor = text;
  if (cursor[0] != 0) {
    crt_strcat(output, cursor);
  }
  /* @casm branch=near */ if (token == 0) goto next;
  /* @casm form=inc */ ++token;
  {
    uint8_t *p = token;
    text = p;
    int16_t cmp = crt_strnicmp(p, dialog_placeholder_string, 6);
    if (/* @casm form=or */ cmp != 0) goto number;
    uint8_t *digits = text;
    digits += 6;
    int16_t index = parse_dialog_integer(digits);
    value_index = index;
    index <<= 6;
    index += 0x9cd2;
    crt_strcat(output, (uint8_t *)(uintptr_t)(uint16_t)index);
    p = text;
    p += 7;
    text = p;
  }
  /* @casm pad=nop */ goto next;
number:
  if (/* @casm form=or */ crt_strncmp(token, dialog_placeholder_number, 6) != 0) goto hex;
  {
    (/* @casm order=rtl */ format_dialog_long(dialog_number_values[(value_index = (/* @casm stage=after-push */ parse_dialog_integer((uint8_t *)(uintptr_t)(/* @casm loc=cx */ ((uintptr_t)token + 6)))))], number_buffer, 10));
    crt_strcat(output, number_buffer);
  }
advance7:
  text += 7;
  /* @casm pad=nop */ goto next;
hex:
  if (/* @casm form=or */ crt_strncmp(token, dialog_placeholder_hex, 3) != 0) goto country;
  {
    (/* @casm order=rtl */ format_dialog_long(dialog_number_values[(value_index = (/* @casm stage=after-push loc=bx */ parse_dialog_integer(token + 3)))], number_buffer, 16));
    padding_count = 0;
    goto check_padding;
  pad:
    crt_strcat(output, dialog_hex_padding);
    /* @casm form=inc */ ++padding_count;
  check_padding:
    {
      int16_t n = crt_near_string_length(number_buffer);
      n -= 4;
      n = -n;
      if ((uint16_t)n > (uint16_t)padding_count) goto pad;
    }
    crt_strcat(output, number_buffer);
  }
advance4:
  text += 4;
  /* @casm pad=nop */ goto next;
country:
  if (/* @casm form=or */ crt_strncmp(token, dialog_placeholder_country, 7) == 0) {
    number_buffer[0] = 0;
    append_unit_type_string(display_lookup_primary_index, 0, number_buffer);
    (crt_far_strcat((uint8_t far *)output, (uint8_t far *)number_buffer));
    goto advance7;
  }
  if (/* @casm form=or */ crt_strncmp(token, dialog_placeholder_year, 4) == 0) {
    crt_format_word_into_buffer(ovl23_game_year, number_buffer, 10);
    (crt_far_strcat((uint8_t far *)output, (uint8_t far *)number_buffer));
    /* @casm pad=nop */ goto advance4;
  }
  cursor = token;
  if (cursor[0] != 37) goto next;
  (crt_far_strcat((uint8_t far *)output, (uint8_t far *)dialog_literal_percent));
  /* @casm form=inc */ ++text;
next:
  /* @casm branch=near */ if (token != 0) goto again;
  return;
}

/* Read a dialog template, interpreting directives and expanding text. */
/* @casm-func addr=0x32A4 seg=0x0000 size=1061 cc=far-caller reg-args=ax,dx,bx spill-args=variant,file,section save-regs=di,si locals="int16_t parsed_layout_value, int16_t mode, struct Ovl23Input far *input_ptr, struct Ovl23Dialog far *dialog_ptr, uint8_t *line, int16_t disable_choices, uint8_t expanded_text[256], uint8_t initial_text[80], int16_t choice_index, struct Ovl23Choice far *choice_ptr, uint8_t *directive" label=ovl_23_thunk_1182 */
struct Ovl23Dialog far *load_dialog_by_key_impl(uint8_t *file, uint16_t variant, uint8_t *section) {
  int16_t parsed_layout_value;
  int16_t mode;
  struct Ovl23Input far *input_ptr;
  struct Ovl23Dialog far *dialog_ptr;
  uint8_t *line;
  int16_t disable_choices;
  uint8_t expanded_text[256];
  uint8_t initial_text[80];
  int16_t choice_index;
  struct Ovl23Choice far *choice_ptr;
  uint8_t *directive;
  uint8_t *saved_file;
  uint8_t *saved_section;
  {
    /* @casm loc=cx */ int16_t one = 1;
    mode = one;
    choice_index = one;
    disable_choices = 0;
    /* @casm loc=cx form=sub-zero */ uint16_t z = 0;
    (/* @casm order=rtl */ dialog_ptr = (struct Ovl23Dialog far *)(far_uintptr_t)casm_make32(z, z));
  }
  saved_file = file;
  saved_section = section;
  (/* @casm stage=after-push */ crt_strcpy(dialog_text_filename, file));
  if (/* @casm form=or */ seek_dialog_record(saved_section, saved_file) != 0) {
    /* @casm branch=near */ goto finish_loading;
  }
  {
    struct Ovl23Dialog far *dlg = create_dialog(dialog_source_kind, dialog_source);
    dialog_ptr = dlg;
    if (/* @casm form=or */ dlg == 0) {
      /* @casm branch=near */ goto finish_loading;
    }
  }
  if (dialog_key_override_active == 0) goto read_next_line;
  if (dialog_key_override_value == 0) goto read_next_line;
  crt_strcpy(initial_text, dialog_key_override_value);
read_next_line:
  {
    uint8_t *ln = read_dialog_line();
    line = ln;
    if (/* @casm form=or */ crt_memcpy_near(ln) != 0) goto classify_line;
  }
  /* @casm form=inc */ ++mode;
  /* @casm pad=nop */ goto check_template_end;
classify_line:
  {
    uint8_t *lp = line;
    if (*lp != ASCII_AT) {
      /* @casm branch=near */ goto dispatch_content_line;
    }
    crt_strupr(lp);
  }
  {
    uint8_t *t = line;
    /* @casm form=inc */ ++t;
    directive = t;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_strcmp(directive, dialog_directive_choices_a)) != 0) {
    if (/* @casm form=or */ crt_strcmp(directive, dialog_directive_choices_b) != 0) goto check_text_directive;
  }
  mode = DIALOG_TEMPLATE_CHOICES;
  /* @casm pad=nop */ goto check_template_end;
check_text_directive:
  if (/* @casm form=or */ crt_strcmp(directive, dialog_directive_text) == 0) {
    mode = DIALOG_TEMPLATE_TEXT;
    /* @casm pad=nop */ goto check_template_end;
  }
  if (/* @casm form=or */ crt_strcmp(directive, dialog_directive_surface) == 0) {
    dialog_ptr->surface = (uint8_t far *)(far_uintptr_t)dialog_surface_handle;
    goto check_template_end;
  }
  if (/* @casm form=or */ crt_strncmp(directive, dialog_directive_y, 1) != 0) goto check_x_directive;
  {
    uint8_t *p;
    /* @casm pad=nop */ goto test_y_argument;
  scan_y_argument:
    {
      int16_t ch = (int16_t)(int8_t)*p;
      if ((dialog_character_class[(uint16_t)ch] & 4) != 0) goto parse_origin_y;
    }
    /* @casm form=inc */ ++directive;
  test_y_argument:
    p = directive;
    if (*p != 0) goto scan_y_argument;
  }
parse_origin_y:
  dialog_ptr->origin_y = parse_dialog_integer(directive);
  /* @casm pad=nop */ goto check_template_end;
check_x_directive:
  if (/* @casm form=or */ crt_strncmp(directive, dialog_directive_x, 1) != 0) goto check_layout_directive;
  {
    uint8_t *p;
    /* @casm pad=nop */ goto test_x_argument;
  scan_x_argument:
    {
      int16_t ch = (int16_t)(int8_t)*p;
      if ((dialog_character_class[(uint16_t)ch] & 4) != 0) goto parse_origin_x;
    }
    /* @casm form=inc */ ++directive;
  test_x_argument:
    p = directive;
    if (*p != 0) goto scan_x_argument;
  }
parse_origin_x:
  dialog_ptr->origin_x = parse_dialog_integer(directive);
  /* @casm pad=nop */ goto check_template_end;
check_layout_directive:
  if (/* @casm form=or */ crt_strncmp(directive, dialog_directive_layout, 5) != 0) goto check_limit_directive;
  {
    uint8_t *p;
    /* @casm pad=nop */ goto test_layout_argument;
  scan_layout_argument:
    {
      int16_t ch = (int16_t)(int8_t)*p;
      if ((dialog_character_class[(uint16_t)ch] & 4) != 0) goto parse_layout_value;
    }
    /* @casm form=inc */ ++directive;
  test_layout_argument:
    p = directive;
    if (*p != 0) goto scan_layout_argument;
  }
parse_layout_value:
  {
    int16_t w = parse_dialog_integer(directive);
    parsed_layout_value = w;
    (set_dialog_layout_value_trampoline(dialog_ptr, w));
  }
  /* @casm pad=nop */ goto check_template_end;
check_limit_directive:
  if (/* @casm form=or */ crt_strnicmp(directive, dialog_directive_limit, 6) != 0) goto check_disable_choices_directive;
  {
    uint8_t *p;
    /* @casm pad=nop */ goto test_limit_argument;
  scan_limit_argument:
    {
      int16_t ch = (int16_t)(int8_t)*p;
      if ((dialog_character_class[(uint16_t)ch] & 4) != 0) goto parse_input_limit;
    }
    /* @casm form=inc */ ++directive;
  test_limit_argument:
    p = directive;
    if (*p != 0) goto scan_limit_argument;
  }
parse_input_limit:
  if (dialog_key_override_extra != 0) {
    /* @casm branch=near */ goto check_template_end;
  }
  dialog_key_override_extra = parse_dialog_integer(directive);
  /* @casm pad=nop */ goto check_template_end;
check_disable_choices_directive:
  if (/* @casm form=or */ crt_strncmp(directive, dialog_directive_disable_choices, 7) == 0) {
    disable_choices = 1;
    dialog_ptr->flags |= DIALOG_MULTI_SELECT_ALLOW_EMPTY;
    /* @casm pad=nop */ goto check_template_end;
  }
  {
    int16_t cmp_def = crt_strncmp(directive, dialog_directive_default, 7);
    if (/* @casm form=or */ cmp_def != 0) goto end_template;
    if (/* @casm form=dir-rm */ dialog_key_override_active == (uint16_t)cmp_def) goto test_default_choice;
  }
  {
    uint8_t *p;
    /* @casm pad=nop */ goto test_default_text;
  scan_default_text:
    if (*p == '=') goto check_default_override;
    /* @casm form=inc */ ++directive;
  test_default_text:
    p = directive;
    if (*p != 0) goto scan_default_text;
  check_default_override:
    if (dialog_key_override_value != 0) {
      /* @casm branch=near */ goto check_template_end;
    }
    if (*p != 0) {
      /* @casm form=inc */ ++directive;
    }
  }
  crt_strcpy(initial_text, directive);
  /* @casm pad=nop */ goto check_template_end;
  {
    uint8_t *p;
  scan_default_choice:
    {
      int16_t ch = (int16_t)(int8_t)*p;
      if ((dialog_character_class[(uint16_t)ch] & 4) != 0) goto parse_default_choice;
    }
    /* @casm form=inc */ ++directive;
  test_default_choice:
    p = directive;
    if (*p != 0) goto scan_default_choice;
  }
parse_default_choice:
  if (variant != 0) {
    /* @casm branch=near */ goto check_template_end;
  }
  variant = parse_dialog_integer(directive);
  goto check_template_end;
end_template:
  mode = DIALOG_TEMPLATE_DONE;
  goto check_template_end;
dispatch_content_line:
  {
    int16_t m = mode;
    goto dispatch_text_mode;
  append_text_line:
    (expand_dialog_placeholders_trampoline(line, expanded_text));
    (append_dialog_text(dialog_ptr, expanded_text));
    /* @casm pad=nop */ goto check_template_end;
  append_choice_or_input:
    if (dialog_key_override_active != 0) {
      if (dialog_key_override_extra == 0) {
        dialog_key_override_extra = 5;
      }
      (expand_dialog_placeholders_trampoline(line, expanded_text));
      input_ptr = (append_dialog_input(dialog_ptr, expanded_text, initial_text, dialog_key_override_extra));
      goto check_template_end;
    }
    (expand_dialog_placeholders_trampoline(line, expanded_text));
    choice_ptr = (append_dialog_choice(dialog_ptr, expanded_text, choice_index));
    if (disable_choices != 0) {
      choice_ptr->value = 0;
    }
    {
      uint16_t v = variant;
      if (choice_index == (int16_t)v) {
        uint32_t sel = (far_uintptr_t)choice_ptr;
        dialog_ptr->selected_item = sel;
      }
    }
    /* @casm form=inc */ ++choice_index;
    /* @casm pad=nop */ goto check_template_end;
  dispatch_text_mode:
    /* @casm form=dec */ --m;
    if (m == 0) {
      /* @casm branch=near */ goto append_text_line;
    }
    /* @casm form=dec */ --m;
    if (m != 0) goto check_template_end;
    /* @casm branch=near */ goto append_choice_or_input;
  }
check_template_end:
  if (mode < DIALOG_TEMPLATE_DONE) {
    /* @casm branch=near */ goto read_next_line;
  }
finish_loading:
  if (/* @casm form=or */ dialog_ptr == 0) {
    {
      int16_t neg1 = -1;
      dialog_secondary_context = neg1;
      dialog_primary_context = neg1;
      dialog_tertiary_context = neg1;
      dialog_active_portrait = 0;
    }
  }
  return dialog_ptr;
}

/* @casm-pad bytes=1 byte=0x90 */

/* Convenience entry points for scripted game dialogs. */
/* @casm-func addr=0x36CA seg=0x0000 size=50 cc=far-caller reg-args=ax,dx,bx locals="int16_t result, uint16_t dialog_segment, uint16_t dialog_offset" label=ovl_23_thunk_0998 */
int16_t run_dialog_by_key_impl(uint8_t *file, uint16_t variant, uint8_t *section) {
  int16_t result = 0;
  uint16_t dialog_segment;
  uint16_t dialog_offset;
  struct Ovl23Dialog far *candidate = load_dialog_by_key(file, variant, section);
  dialog_offset = (uint16_t)(far_uintptr_t)candidate;
  dialog_segment = (uint16_t)((far_uintptr_t)candidate >> 16);
  if (candidate != 0) {
    result = run_loaded_dialog_words((uint16_t)(far_uintptr_t)candidate, dialog_segment);
    release_dialog_words(dialog_offset, dialog_segment);
  }
  return result;
}

/* @casm-func addr=0x36FC seg=0x0000 size=7 cc=far-caller no-prologue label=ovl_23_thunk_126E */
void clear_dialog_choice_mask(void) {
  dialog_choice_mask = 0;
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x3704 seg=0x0000 size=42 cc=far-caller reg-args=ax,dx spill-args=choice label=ovl_23_thunk_1262 */
void set_dialog_choice_mask_bit(uint16_t choice, int16_t enabled) {
  /* @casm form=dec */ --choice;
  if (/* @casm form=or */ enabled != 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)choice;
      uint16_t mask = 1;
      mask <<= shift;
      dialog_choice_mask |= mask;
      /* @casm pad=nop */ return;
    }
  }
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)choice;
    uint16_t mask = 1;
    mask <<= shift;
    mask = ~mask;
    dialog_choice_mask &= mask;
    return;
  }
}

/* @casm-func addr=0x372E seg=0x0000 size=21 cc=far-caller reg-args=ax spill-args=choice label=ovl_23_thunk_1306 */
uint16_t get_dialog_choice_mask_bit(uint16_t choice) {
  uint16_t mask = 1;
  choice -= mask;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)choice;
    mask <<= shift;
    mask &= dialog_choice_mask;
    return mask;
  }
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x3744 seg=0x0000 size=13 cc=far-caller reg-args=bx no-prologue label=ovl_23_thunk_03FE */
int16_t run_game_dialog(uint8_t * text_offset) {
  uint8_t *file = text_offset;
  /* @casm form=lea */ uint8_t *section = dialog_game_section;
  /* @casm form=sub-zero */ uint16_t variant = 0;
  return run_dialog_by_key(file, variant, section);
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x3752 seg=0x0000 size=13 cc=far-caller reg-args=bx,ax no-prologue */
int16_t run_game_dialog_variant(uint8_t *file, uint16_t variant) {
  return /* @casm form=lea */ run_dialog_by_key(file, variant, dialog_game_section);
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x3760 seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_119C */
int16_t run_dialog_with_primary_context(uint8_t * text_offset, int16_t context) {
  int16_t saved_context = context;
  dialog_primary_context = saved_context;
  {
    /* @casm form=lea */ uint8_t *section = dialog_game_section;
    uint8_t *file = text_offset;
    /* @casm form=sub-zero */ uint16_t variant = 0;
    return run_dialog_by_key(file, variant, section);
  }
}

/* @casm-func addr=0x3778 seg=0x0000 size=17 cc=far-caller reg-args=bx,ax,dx no-prologue */
int16_t run_primary_dialog_variant(uint8_t * file, uint16_t variant, int16_t context) {
  dialog_primary_context = context;
  uint16_t selected_variant = variant;
  uint8_t *selected_file = file;
  /* @casm form=lea */ uint8_t *section = dialog_game_section;
  return run_dialog_by_key(selected_file, selected_variant, section);
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x378A seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_1AD4 */
int16_t run_king_dialog(uint8_t * text_offset) {
  dialog_primary_context = 8;
  {
    /* @casm form=lea */ uint8_t *section = dialog_game_section;
    uint8_t *file = text_offset;
    /* @casm form=sub-zero */ uint16_t variant = 0;
    return run_dialog_by_key(file, variant, section);
  }
}

/* @casm-func addr=0x37A2 seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_0652 */
int16_t run_dialog_with_secondary_context(uint8_t * text_offset, int16_t context) {
  int16_t saved_context = context;
  dialog_secondary_context = saved_context;
  {
    /* @casm form=lea */ uint8_t *section = dialog_game_section;
    uint8_t *file = text_offset;
    /* @casm form=sub-zero */ uint16_t variant = 0;
    return run_dialog_by_key(file, variant, section);
  }
}

/* @casm-func addr=0x37BA seg=0x0000 size=17 cc=far-caller reg-args=bx,ax,dx no-prologue */
int16_t run_secondary_dialog_variant(uint8_t * file, uint16_t variant, int16_t context) {
  dialog_secondary_context = context;
  uint16_t selected_variant = variant;
  uint8_t *selected_file = file;
  /* @casm form=lea */ uint8_t *section = dialog_game_section;
  return run_dialog_by_key(selected_file, selected_variant, section);
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x37CC seg=0x0000 size=24 cc=far-caller label=ovl_23_thunk_2688 */
int16_t run_dialog_with_tertiary_context(uint8_t * text_offset, int16_t context) {
  int16_t saved_context = context;
  dialog_tertiary_context = saved_context;
  {
    /* @casm form=lea */ uint8_t *section = dialog_game_section;
    uint8_t *file = text_offset;
    /* @casm form=sub-zero */ uint16_t variant = 0;
    return run_dialog_by_key(file, variant, section);
  }
}

/* @casm-func addr=0x37E4 seg=0x0000 size=17 cc=far-caller reg-args=bx,ax,dx no-prologue */
int16_t run_tertiary_dialog_variant(uint8_t * file, uint16_t variant, int16_t context) {
  dialog_tertiary_context = context;
  uint16_t selected_variant = variant;
  uint8_t *selected_file = file;
  /* @casm form=lea */ uint8_t *section = dialog_game_section;
  return run_dialog_by_key(selected_file, selected_variant, section);
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x37F6 seg=0x0000 size=6 cc=far-caller no-prologue label=ovl_23_thunk_040A */
void enable_dialog_display_flags(void) {
  dialog_display_flags |= DIALOG_BORDERLESS_NO_UNDERLAY;
  return;
}

/* @casm-func addr=0x37FC seg=0x0000 size=75 cc=far-callee reg-args=ax,dx,bx locals="int16_t result, uint16_t dialog_segment, uint16_t dialog_offset" label=ovl_23_thunk_1120 */
int16_t run_dialog_with_override_impl(uint8_t *file, uint8_t *value, uint8_t *section, uint16_t extra) {
  int16_t result;
  uint16_t dialog_segment;
  uint16_t dialog_offset;
  dialog_key_override_active = 1;
  {
    uint16_t override_extra = extra;
    dialog_key_override_extra = override_extra;
  }
  dialog_key_override_value = value;
  {
    /* @casm form=sub-zero */ uint16_t variant = 0;
    result = variant;
    {
      struct Ovl23Dialog far *candidate = load_dialog_by_key(file, variant, section);
      dialog_offset = (uint16_t)(far_uintptr_t)candidate;
      dialog_segment = (uint16_t)((far_uintptr_t)candidate >> 16);
      if (candidate != 0) {
        result = run_loaded_dialog_words((uint16_t)(far_uintptr_t)candidate, dialog_segment);
        release_dialog_words(dialog_offset, dialog_segment);
      }
    }
  }
  dialog_key_override_active = 0;
  return result;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x3848 seg=0x0000 size=65 cc=far-caller reg-args=ax,dx,bx spill-args=initial,file,section save-regs=di,si locals="uint8_t number_buffer[20], int16_t result" label=ovl_23_thunk_1436 */
int16_t run_numeric_dialog(uint8_t *file, int16_t initial, uint8_t *section) {
  uint8_t number_buffer[20];
  int16_t result;
  uint8_t *saved_file = file;
  uint8_t *saved_section = section;
  /* @casm loc=cx */ uint8_t *buffer = number_buffer;
  (/* @casm order=rtl */ crt_format_word_into_buffer(initial, buffer, 10));
  result = (run_numeric_dialog_override(saved_file, saved_section, number_buffer, 5));
  dialog_numeric_widget = parse_dialog_integer(dialog_numeric_default_text);
  return result;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Sample the dialog frame and palette colors from the theme resource. */
/* @casm-func addr=0x388A seg=0x0000 size=271 cc=far-caller locals="uint16_t resource_segment, uint16_t resource_offset, uint16_t sample_pixel, uint16_t pixel_segment, uint16_t pixel_offset, uint16_t surface[2]" */
void load_dialog_theme_colors(void) {
  uint16_t resource_segment;
  uint16_t resource_offset;
  uint16_t sample_pixel;
  uint16_t pixel_segment;
  uint16_t pixel_offset;
  uint16_t surface[2];
  {
    uint16_t one = 1;
    surface[1] = one;
    surface[0] = one;
  }
  {
    uint16_t pixel_addr = (uintptr_t) & sample_pixel;
    pixel_offset = pixel_addr;
  }
  pixel_segment = dos_get_ss();
  {
    /* @casm form=lea */ uint8_t *name = dialog_color_resource_name;
    uint32_t resource = (/* @casm form=sub-zero */ load_portrait_resource(0, name));
    resource_offset = (uint16_t)resource;
    resource_segment = (uint16_t)(resource >> 16);
    {
      uint16_t available = (uint16_t)(resource >> 16);
      available |= (uint16_t)resource;
      /* @casm branch=near */ if (available == 0) goto done;
    }
    (/* @casm form=lea */ sample_theme_color(1, surface, 0, 0, (uint16_t)resource, resource_segment));
  }
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_colors[0] = color;
  }
  (/* @casm form=lea */ sample_theme_color(2, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_colors[1] = color;
  }
  (/* @casm form=lea */ sample_theme_color(3, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_colors[2] = color;
  }
  (/* @casm form=lea */ sample_theme_color(4, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_colors[3] = color;
  }
  (/* @casm form=lea */ sample_theme_color(5, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_font_geometry[0] = color;
  }
  (/* @casm form=lea */ sample_theme_color(6, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_font_geometry[2] = color;
  }
  (/* @casm form=lea */ sample_theme_color(7, surface, 0, 0, resource_offset, resource_segment));
  {
    uint16_t color = (uint8_t)sample_pixel;
    dialog_default_font_geometry[1] = color;
  }
  upload_theme_palette(0xFC00, 0xA000);
  release_dialog_words(resource_offset, resource_segment);
done:
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* Module-local far tail-transfer table (20 entries, 100 bytes). */
/* These are linkage veneers, not independent C function bodies. Their original */
/* relocated segment words and exact five-byte JMP encodings are retained. */
/* @casm-thunk target=0x181f:0x416 label=thunk_copy_dialog_string */
/* @casm-thunk target=0x181f:0x998 label=thunk_run_dialog_by_key */
/* @casm-thunk target=0x191f:0x120 label=thunk_run_dialog_with_override */
/* @casm-thunk target=0x191f:0x16a label=thunk_run_loaded_dialog */
/* @casm-thunk target=0x191f:0x176 label=thunk_append_dialog_choice */
/* @casm-thunk target=0x191f:0x182 label=thunk_load_dialog_by_key */
/* @casm-thunk target=0x191f:0x23c label=thunk_create_dialog */
/* @casm-thunk target=0x191f:0x8c6 label=thunk_append_dialog_text */
/* @casm-thunk target=0x191f:0x8d2 label=thunk_set_layout_value */
/* @casm-thunk target=0x191f:0x910 label=thunk_expand_placeholders */
/* @casm-thunk target=0x1a1f:0x710 label=thunk_draw_dialog_frame */
/* @casm-thunk target=0x1a1f:0xa9e label=thunk_find_dialog_choice */
/* @casm-thunk target=0x1a1f:0xaaa label=thunk_select_dialog_image */
/* @casm-thunk target=0x1a1f:0xab6 label=thunk_draw_dialog_portrait */
/* @casm-thunk target=0x1a1f:0xac2 label=thunk_get_choice_value */
/* @casm-thunk target=0x1a1f:0xace label=thunk_append_dialog_input */
/* @casm-thunk target=0x1a1f:0xada label=thunk_set_choice_value */
/* @casm-thunk target=0x1a1f:0xae6 label=thunk_initialize_font_style */
/* @casm-thunk target=0x1a1f:0xaf2 label=thunk_redraw_dialog */
/* @casm-thunk target=0x1a1f:0xb0a label=thunk_draw_portrait_footer */
/* @casm-pad bytes=2 byte=0x00 */
