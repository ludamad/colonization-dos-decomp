/* Continental Congress and the War of Independence.
 *
 * Founding Father elections and effects, rebel sentiment, European succession,
 * the Declaration animation, and royal/foreign expeditionary forces.
 * CASM v2 retains the original 8086 code layout and calling conventions.
 * Register hints and explicit branches are kept only where needed for that layout.
 */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void set_founding_father_flag(int16_t nation, int16_t father, int16_t enabled);
extern int16_t is_founding_father_unowned(int16_t nation, int16_t father);
extern int16_t founding_father_year_tier(void);
extern int16_t count_available_founding_fathers(int16_t nation, int16_t category);
extern int16_t count_owned_founding_fathers(int16_t nation, int16_t category);
extern void format_independence_value(int16_t value, uint8_t *buffer);
extern int16_t choose_founding_father_category(int16_t nation);
extern void show_founding_father_portraits(int16_t nation, int16_t father);
extern void award_founding_father(int16_t nation, int16_t father, int16_t unused);
extern void select_founding_father(int16_t nation);
extern int16_t founding_father_bell_requirement(int16_t nation);
extern void accumulate_nation_liberty_bells(int16_t nation, int16_t bells);
extern int16_t nation_rebel_percent(int16_t nation);
extern int16_t independence_class_value(int16_t category, int16_t nation);
extern void remove_defeated_nation(int16_t nation);
extern void seize_offmap_units(int16_t nation);
extern void choose_independence_successor(void);
extern void seize_units_at_tile(int16_t tile_x, int16_t tile_y);
extern void set_independence_nation_color(void);
extern void reset_independence_nation_colors(void);
extern int16_t colony_independence_defense(void);
extern void process_tory_uprising(int16_t nation);
extern void land_royal_expeditionary_force(int16_t nation);
extern void land_foreign_intervention(int16_t mercenary);
extern void announce_foreign_intervention(void);
extern void declare_independence(void);
extern void grow_royal_expeditionary_force(int16_t nation);
extern void mobilize_rebels(int16_t nation);
extern void process_independence_turn(int16_t nation);
extern void offer_prewar_mercenaries(void);
extern void update_independence_sentiment(int16_t nation);
extern void request_declaration_of_independence(void);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* IDs from the Founding Father table and the independence state byte. */
enum IndependenceConst {
  FOUNDING_FATHER_COUNT = 25,
  FATHER_PETER_MINUIT = 1,
  FATHER_CORONADO = 6,
  FATHER_LA_SALLE = 9,
  FATHER_JOHN_PAUL_JONES = 14,
  FATHER_POCAHONTAS = 16,
  FATHER_SIMON_BOLIVAR = 18,
  FATHER_WILLIAM_BREWSTER = 20,
  FATHER_JESUIT_MISSION_UPGRADE = 22,
  FATHER_DE_LAS_CASAS = 24,
  NATION_RECORD_STRIDE = 316,
  NATIVE_NATION_COUNT = 8,
  INDEPENDENCE_DECLARED = 1,
  INDEPENDENCE_INTERVENTION = 2,
  INDEPENDENCE_INTERVENTION_HINT = 4,
  INDEPENDENCE_INTERVENTION_STATE = 6,
  MULTIPLAYER_SESSION = 128,
  PROFESSION_INDENTURED_SERVANT = 25,
  PROFESSION_PETTY_CRIMINAL = 26,
  PROFESSION_INDIAN_CONVERT = 27,
  PROFESSION_FREE_COLONIST = 28,
  UNIT_TYPE_MAN_O_WAR = 18,
  FORCE_REGULARS = 0,
  FORCE_DRAGOONS = 1,
  FORCE_WARSHIPS = 2,
  FORCE_ARTILLERY = 3
};

/* DS string offsets for the word-based dialog helper. */
enum IndependenceDialogOffset {
  DIALOG_REF_HINT_1 = 0x126F,
  DIALOG_REF_HINT_2 = 0x127A,
  DIALOG_TORY_UPRISING = 0x12AE,
  DIALOG_INTERVENE = 0x12C4,
  DIALOG_MERCS = 0x12CE,
  DIALOG_INTERVENTION_ANNOUNCE = 0x12DB,
  DIALOG_REBEL_UP_50 = 0x1358,
  DIALOG_REBEL_UP = 0x1362,
  DIALOG_REBEL_DOWN = 0x136A,
  DIALOG_ALREADY_REVOLUTION = 0x1374,
  DIALOG_TOO_TORY = 0x1386
};

#ifdef __CASM__
/* @casm-mem addr=0x1234 */
extern uint8_t father_portrait_resource_prefix[];
#else
#define father_portrait_resource_prefix (((uint8_t *)(void *)(g_dos_ds + 0x1234)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1238 */
extern uint8_t father_portrait_leading_zero[];
#else
#define father_portrait_leading_zero (((uint8_t *)(void *)(g_dos_ds + 0x1238)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x12F0 */
extern uint8_t declaration_upper_resource_key[];
#else
#define declaration_upper_resource_key (((uint8_t *)(void *)(g_dos_ds + 0x12F0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x12F9 */
extern uint8_t declaration_lower_resource_key[];
#else
#define declaration_lower_resource_key (((uint8_t *)(void *)(g_dos_ds + 0x12F9)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x134C */
extern uint8_t prewar_mercs_dialog_key[];
#else
#define prewar_mercs_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x134C)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1340 */
extern uint8_t mercenaries_dialog_key[];
#else
#define mercenaries_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1340)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x12BB */
extern uint8_t invasion_dialog_key[];
#else
#define invasion_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x12BB)))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x310B seg=0x0000 cc=far-caller */
extern void choose_independence_successor_veneer(void);
#else
#define choose_independence_successor_veneer choose_independence_successor
#endif

#ifdef __CASM__
/* @casm-stub addr=0x3110 seg=0x0000 cc=far-caller */
extern int16_t independence_class_value_veneer(int16_t category, int16_t nation);
#else
#define independence_class_value_veneer independence_class_value
#endif

#ifdef __CASM__
/* @casm-stub addr=0x3115 seg=0x0000 cc=far-caller */
extern void grow_royal_expeditionary_force_veneer(int16_t nation);
#else
#define grow_royal_expeditionary_force_veneer grow_royal_expeditionary_force
#endif

#ifdef __CASM__
/* @casm-stub addr=0x3124 seg=0x0000 cc=far-caller */
extern void seize_units_at_tile_veneer(int16_t tile_x, int16_t tile_y);
#else
#define seize_units_at_tile_veneer seize_units_at_tile
#endif

#ifdef __CASM__
/* @casm-stub addr=0x3138 seg=0x0000 cc=far-caller */
extern int16_t colony_independence_defense_veneer(void);
#else
#define colony_independence_defense_veneer colony_independence_defense
#endif

#ifdef __CASM__
/* @casm-stub addr=0x314C seg=0x0000 cc=far-caller */
extern void process_independence_turn_veneer(int16_t nation);
#else
#define process_independence_turn_veneer process_independence_turn
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3106 seg=0x0000 cc=far-caller */
extern void declare_independence_veneer(void);
#else
#define declare_independence_veneer declare_independence
#endif

#ifdef __CASM__
/* @casm-stub addr=0x3151 seg=0x0000 cc=far-caller */
extern int16_t nation_rebel_percent_veneer(int16_t nation);
#else
#define nation_rebel_percent_veneer nation_rebel_percent
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B15 seg=0x0000 cc=far-caller */
extern void set_founding_father_flag_veneer(int16_t nation, int16_t father, int16_t enabled);
#else
#define set_founding_father_flag_veneer set_founding_father_flag
#endif
#ifdef __CASM__
/* @casm-stub addr=0x0B10 seg=0x0000 cc=far-caller */
extern void draw_owned_founding_fathers_veneer(int16_t nation);
#else
#define draw_owned_founding_fathers_veneer draw_owned_founding_fathers
#endif
/* upload_vga_palette.casm: PAL routine consumes a far pointer and RETF 4. */
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void upload_full_vga_palette(uint8_t far *palette);

#ifdef __CASM__
/* @casm-mem addr=0x1397 */
extern uint8_t declare_dialog_key[];
#else
#define declare_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1397)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x138E */
extern uint8_t multirev_dialog_key[];
#else
#define multirev_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x138E)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1284 */
extern uint8_t seizure_dialog_key[];
#else
#define seizure_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1284)))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0AF2 seg=0x0000 cc=far-caller */
extern int16_t founding_father_bell_requirement_veneer(int16_t nation);
#else
#define founding_father_bell_requirement_veneer founding_father_bell_requirement
#endif
#ifdef __CASM__
/* @casm-stub addr=0x0AFC seg=0x0000 cc=far-caller */
extern void award_founding_father_veneer(int16_t nation, int16_t father, int16_t unused);
#else
#define award_founding_father_veneer award_founding_father
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B01 seg=0x0000 cc=far-caller */
extern void select_founding_father_veneer(int16_t nation);
#else
#define select_founding_father_veneer select_founding_father
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B1A seg=0x0000 cc=far-caller */
extern int16_t founding_father_year_tier_veneer(void);
#else
#define founding_father_year_tier_veneer founding_father_year_tier
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B1F seg=0x0000 cc=far-caller */
extern int16_t count_available_founding_fathers_veneer(int16_t nation, int16_t category);
#else
#define count_available_founding_fathers_veneer count_available_founding_fathers
#endif
#ifdef __CASM__
/* @casm-stub addr=0x0AF7 seg=0x0000 cc=far-caller */
extern void show_founding_father_portraits_veneer(int16_t nation, int16_t father);
#else
#define show_founding_father_portraits_veneer show_founding_father_portraits
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct NationFatherState {
  uint8_t pad_00[20];
  uint8_t father_count;
  uint8_t pad_15[295];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 */
extern struct NationFatherState NationFatherState[4];
#else
#define NationFatherState (((struct NationFatherState *)(void *)((uint8_t *)(void *)Nation)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x0848 */
extern uint8_t independence_nation_colors[4];
#else
#define independence_nation_colors (((uint8_t *)(void *)(g_dos_ds + 0x0848)))
#endif

/* Word-sized aliases where overlay operands establish the original width. */
#ifdef __CASM__
/* @casm-mem addr=0x53D0 */
extern int16_t rebel_percent_global;
#endif

/* Overlay-local memory projections preserve the original access width and
 * addressing mode where the shared layout would lower differently.
 * The *_at_offset views use the already scaled record offset live in BX/SI;
 * they are not separate arrays. All offsets come from module 06 operands. */
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct Nation *current_nation;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x96F2 */
extern uint16_t independence_format_prefix;
#else
#define independence_format_prefix ((((casm_u_u16 *)(void *)(g_dos_ds + 0x96F2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x123A */
extern uint8_t father_display_order[25];
#else
#define father_display_order (((uint8_t *)(void *)(g_dos_ds + 0x123A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0372 */
extern int16_t independence_display_mode;
#else
#define independence_display_mode ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0372))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC6 */
extern int16_t independence_saved_colony;
#else
#define independence_saved_colony ((*(int16_t *)(void *)&current_colony_flag_id))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A9 */
extern int8_t father_first_nation[25];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F66 */
extern int16_t father_dialog_active;
#else
#define father_dialog_active ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F66))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F68 */
extern int16_t father_dialog_help;
#else
#define father_dialog_help ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F68))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D4 */
extern int16_t independence_ally;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D6 */
extern int16_t mercenary_nation;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D8 */
extern int16_t rebel_sentiment_decade;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5381 */
extern uint8_t session_flags;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t active_nation_word;
#else
#define active_nation_word (active_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A7 */
extern uint8_t declaration_year_century;
#else
#define declaration_year_century ((*(uint8_t *)(void *)(g_dos_ds + 0x53A7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A8 */
extern uint8_t declaration_year_remainder;
#else
#define declaration_year_remainder ((*(uint8_t *)(void *)(g_dos_ds + 0x53A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9418 */
extern uint8_t census_ship_count[4];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t census_owned_colonies[8];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t census_colonist_count[8];
#else
#define census_colonist_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x942C */
extern uint8_t census_active_attack_strength[4];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9408 */
extern uint8_t census_royal_credit[4];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5333 */
extern uint8_t independence_landing_capacity;
#else
#define independence_landing_capacity ((*(uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x103)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x27ED */
extern uint8_t independence_character_class[];
#else
#define independence_character_class (((uint8_t *)(void *)(g_dos_ds + 0x27ED)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8338 */
extern int16_t independence_mouse_x;
#else
#define independence_mouse_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8338))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x833A */
extern int16_t independence_mouse_y;
#else
#define independence_mouse_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0x833A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x07F4 */
extern int16_t independence_mouse_button;
#else
#define independence_mouse_button ((((casm_u_i16 *)(void *)(g_dos_ds + 0x07F4))->v))
#endif

/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void independence_append_format(uint8_t *buffer, uint16_t format_id);

/* Additional DS globals and byte/word projections. */

#ifdef __CASM__
/* @casm-mem addr=0x0001 */
extern uint8_t near_record_y_at_offset[];
#else
#define near_record_y_at_offset (((uint8_t *)(void *)(g_dos_ds + 0x0001)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t ovl06_game_dialog_str[];
#else
#define ovl06_game_dialog_str (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x12D4 */
extern uint8_t intervention_section_str[];
#else
#define intervention_section_str (((uint8_t *)(void *)(g_dos_ds + 0x12D4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x833C */
extern uint8_t ovl06_intervention_buf[];
#else
#define ovl06_intervention_buf (((uint8_t *)(void *)(g_dos_ds + 0x833C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0014 */
extern uint8_t father_count_at_near_offset[];
#else
#define father_count_at_near_offset (((uint8_t *)(void *)(g_dos_ds + 0x0014)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x001C */
extern uint8_t colony_flags_at_near_offset[];
#else
#define colony_flags_at_near_offset (((uint8_t *)(void *)(g_dos_ds + 0x001C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t unit_y_at_offset[];
#else
#define unit_y_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t game_options_low;
#endif
/* Byte projection of the royal nation word (display_lookup_secondary_index). */
#ifdef __CASM__
/* @casm-mem addr=0x53D2 */
extern uint8_t royal_nation_low_byte;
#else
#define royal_nation_low_byte ((*(uint8_t *)(void *)(((uint8_t *)(void *)&royal_nation))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern uint16_t current_nation_offset;
#else
#define current_nation_offset (CASM_DS_U16(0x84FC))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern uint16_t current_colony_offset;
#else
#define current_colony_offset (CASM_DS_U16(0x8542))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x881C */
extern uint8_t nation_father_count_at_offset[];
#else
#define nation_father_count_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x14)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8821 */
extern uint8_t nation_rebel_percent_at_offset[];
#else
#define nation_rebel_percent_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x19)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4A */
extern uint16_t current_tribe_offset;
#else
#define current_tribe_offset (CASM_DS_U16(0x8D4A))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9654 */
extern uint8_t father_category_at_offset[];
#else
#define father_category_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)founding_fathers) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9655 */
extern uint8_t father_year_availability[];
#else
#define father_year_availability (((uint8_t *)(void *)(((uint8_t *)(void *)founding_fathers) + 0x3)))
#endif
/* Unit.type at DS:3146 + the already scaled 28-byte unit offset. */
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t independence_unit_type_at_offset[];
#else
#define independence_unit_type_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5383 */
extern uint8_t game_options_high;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x130B */
extern uint8_t independence_dialog_key[];
#else
#define independence_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x130B)))
#endif

/* Narrow views for the exact 8086 field offsets and split-word accesses. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06ColonyView {
  uint8_t x;
  uint8_t y;
  uint8_t name[24];
  uint8_t nation;
  uint8_t pad_1b;
  uint8_t flags;
  uint8_t pad_1d[2];
  int8_t population;
  uint8_t pad_20[162];
  int16_t rebel_dividend_lo;
  int16_t rebel_dividend_hi;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06NationRef {
  uint8_t pad_00[14];
  int16_t credit_0e;
  uint8_t pad_10[2];
  int16_t selected_father;
  uint8_t father_count;
  uint8_t pad_15[11];
  uint16_t boycott_bitmap;
  int32_t royal_tax_collected;
  uint8_t pad_26[4];
  int32_t gold;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06NationRefWords {
  uint8_t pad_00[34];
  uint16_t royal_tax_collected_lo;
  int16_t royal_tax_collected_hi;
  uint8_t pad_26[4];
  uint16_t gold_lo;
  int16_t gold_hi;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern struct Ov06ColonyView *ov06_current_colony;
#else
#define ov06_current_colony (((struct Ov06ColonyView *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8542))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct Ov06NationRef *ov06_current_nation_ref;
#else
#define ov06_current_nation_ref (((struct Ov06NationRef *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct Ov06NationRefWords *ov06_current_nation_words;
#else
#define ov06_current_nation_words (((struct Ov06NationRefWords *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern uint8_t unit_type_name_bytes[];
#else
#define unit_type_name_bytes (((uint8_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5268 */
extern uint16_t unit_type_prewar_regular_format;
#else
#define unit_type_prewar_regular_format ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x38))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x52A0 */
extern uint16_t unit_type_dragoon_plural_format;
#else
#define unit_type_dragoon_plural_format ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x70))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x52CA */
extern uint16_t unit_type_artillery_plural_format;
#else
#define unit_type_artillery_plural_format ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x9A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5426 */
extern uint8_t player_nation_name_at_offset[];
#else
#define player_nation_name_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t player_control_at_offset[];
#else
#define player_control_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t unit_x_at_offset[];
#else
#define unit_x_at_offset (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t unit_owner_at_offset[];
#else
#define unit_owner_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t unit_profession_at_offset[];
#else
#define unit_profession_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DA */
extern int16_t royal_force_counts[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern uint8_t nation_king_title_bytes[];
#else
#define nation_king_title_bytes (((uint8_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E46 */
extern int16_t mercenary_force_counts[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1297 */
extern uint8_t seizure_sea_dialog_key[];
#else
#define seizure_sea_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1297)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x12A2 */
extern uint8_t seizure_land_dialog_key[];
#else
#define seizure_land_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x12A2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1318 */
extern uint8_t kingbuy_dialog_key[];
#else
#define kingbuy_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1318)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1320 */
extern uint8_t kingmobilize_dialog_key[];
#else
#define kingmobilize_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1320)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x132D */
extern uint8_t mobilize_dialog_key[];
#else
#define mobilize_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x132D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1336 */
extern uint8_t mobilize2_dialog_key[];
#else
#define mobilize2_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1336)))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x312E seg=0x0000 cc=far-caller */
extern void mobilize_rebels_veneer(int16_t nation);
#else
#define mobilize_rebels_veneer mobilize_rebels
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3142 seg=0x0000 cc=far-caller */
extern void land_foreign_intervention_veneer(int16_t mercenary);
#else
#define land_foreign_intervention_veneer land_foreign_intervention
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06Surface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06SpriteHeader {
  uint8_t pad_00[70];
  int16_t x;
  int16_t y;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06Dialog {
  uint8_t pad_00[34];
  int16_t flags_22;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06NativeNation {
  uint8_t pad_00[70];
  int16_t credit[4];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov06TribeView {
  uint8_t pad_00[5];
  int8_t mission;
  uint8_t pad_06[4];
  int16_t credit[4];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D4E */
extern struct Ov06NativeNation *ov06_current_native_nation;
#else
#define ov06_current_native_nation (((struct Ov06NativeNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4E))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4A */
extern struct Ov06TribeView *ov06_current_tribe;
#else
#define ov06_current_tribe (((struct Ov06TribeView *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4A))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x2DA8 */
extern struct Ov06Surface ov06_screen;
#else
#define ov06_screen ((*(struct Ov06Surface *)(void *)(g_dos_ds + 0x2DA8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x839E */
extern struct Ov06Surface ov06_artwork;
#else
#define ov06_artwork ((*(struct Ov06Surface *)(void *)(g_dos_ds + 0x839E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1253 */
extern uint8_t cc_bkgd_name[];
#else
#define cc_bkgd_name (((uint8_t *)(void *)(g_dos_ds + 0x1253)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x125A */
extern uint8_t freedom_dialog_key[];
#else
#define freedom_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x125A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x880A */
extern uint8_t nation_docks_at_offset[];
#else
#define nation_docks_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883A */
extern uint8_t nation_home_x_at_offset[];
#else
#define nation_home_x_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x32)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883B */
extern uint8_t nation_home_y_at_offset[];
#else
#define nation_home_y_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x33)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_at_offset[];
#else
#define unit_order_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t unit_field_09_at_offset[];
#else
#define unit_field_09_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t unit_field_0a_at_offset[];
#else
#define unit_field_0a_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t unit_field_16_at_offset[];
#else
#define unit_field_16_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00B4 */
extern int8_t ov06_dir_dx[8];
#else
#define ov06_dir_dx (((int8_t *)(void *)(((uint8_t *)(void *)x_offsets))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00BE */
extern int8_t ov06_dir_dy[8];
#else
#define ov06_dir_dy (((int8_t *)(void *)(((uint8_t *)(void *)y_offsets))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t unit_type_attack_at_offset[];
#else
#define unit_type_attack_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53E2 */
extern int16_t foreign_force_counts[];
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B06 seg=0x0000 cc=far-caller */
extern void format_independence_value_veneer(int16_t nation, uint8_t *buffer);
#else
#define format_independence_value_veneer format_independence_value
#endif
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax */
extern void ov06_sorted_insert_words(uint16_t count, int16_t far *scores, uint8_t far *indices);
#ifdef __CASM__
/* @casm-mem addr=0x1262 */
extern uint8_t whichfreedom_dialog_key[];
#else
#define whichfreedom_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1262)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9652 */
extern uint16_t father_name_format_at_offset[];
#else
#define father_name_format_at_offset (((uint16_t *)(void *)(((uint8_t *)(void *)founding_fathers))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x96E8 */
extern uint16_t father_category_format[];
#else
#define father_category_format (((uint16_t *)(void *)(g_dos_ds + 0x96E8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E88 */
extern uint16_t father_dialog_suffix_format;
#else
#define father_dialog_suffix_format ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E88))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5284 */
extern uint16_t unit_type_regular_plural_format;
#else
#define unit_type_regular_plural_format ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x54))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 */
extern uint8_t nation_flags_at_offset[];
#else
#define nation_flags_at_offset (((uint8_t *)(void *)((uint8_t *)(void *)Nation)))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x0B0B seg=0x0000 cc=far-caller */
extern int16_t choose_founding_father_category_veneer(int16_t nation);
#else
#define choose_founding_father_category_veneer choose_founding_father_category
#endif
#ifdef __CASM__
/* @casm-stub addr=0x313D seg=0x0000 cc=far-caller */
extern void land_royal_expeditionary_force_veneer(int16_t nation);
#else
#define land_royal_expeditionary_force_veneer land_royal_expeditionary_force
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3147 seg=0x0000 cc=far-caller */
extern void process_tory_uprising_veneer(int16_t nation);
#else
#define process_tory_uprising_veneer process_tory_uprising
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint32_t ov06_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ov06_add_dialog_option(uint16_t dialog_off, uint16_t dialog_seg, uint8_t far *text, int16_t value);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ov06_run_dialog(uint16_t dialog_off, uint16_t dialog_seg);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ov06_close_dialog(uint16_t dialog_off, uint16_t dialog_seg);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ov06_upload_palette_words(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x191F:0x0FD0 cc=far-caller reg-args=bx,ax */
extern uint32_t ov06_load_father_sprite(uint8_t *name, int16_t mode);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=dx,ax,bx */
extern void ov06_draw_sprite_scaled(int16_t x_pos, int16_t sprite_index, struct Ov06Surface *surface, int16_t scale_pct, int16_t y_pos, uint16_t sprite_off, uint16_t sprite_seg);
/* @casm-stub addr=0x181F:0x044E cc=far-caller */
extern int16_t ov06_load_image(uint8_t *name, uint16_t height, uint16_t stride, uint16_t offset, uint16_t segment, int16_t option, uint8_t far *palette);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern uint16_t ov06_blit_rect(int16_t x, int16_t y, int16_t width, uint16_t height, uint16_t dst_height, uint16_t dst_stride, uint16_t dst_offset, uint16_t dst_segment, uint16_t src_height, uint16_t src_stride, uint16_t src_offset, uint16_t src_segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void ov06_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t ov06_lmul(int32_t a, int32_t b);
/* @casm-stub addr=0x0D1D:0x0F92 cc=far-callee */
extern void ov06_ldiv_assign(int32_t *dst, int32_t divisor);
/* @casm-stub addr=0x181F:0x06B4 cc=far-caller */
extern uint8_t ov06_screen_read_c_nibble(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x06DC cc=far-caller */
extern uint8_t ov06_read_visitor_nibble_hi(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x04AC cc=far-caller */
extern void ov06_set_music_track(int16_t track);
#ifdef __CASM__
/* @casm-stub addr=0x311A seg=0x0000 cc=far-caller */
extern void remove_defeated_nation_veneer(int16_t nation);
#else
#define remove_defeated_nation_veneer remove_defeated_nation
#endif
#ifdef __CASM__
/* @casm-stub addr=0x311F seg=0x0000 cc=far-caller */
extern void display_declaration_document_veneer(void);
#else
#define display_declaration_document_veneer ovl_06_thunk_209A
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3129 seg=0x0000 cc=far-caller */
extern void seize_offmap_units_veneer(int16_t nation);
#else
#define seize_offmap_units_veneer seize_offmap_units
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3133 seg=0x0000 cc=far-caller */
extern void reset_independence_nation_colors_veneer(void);
#else
#define reset_independence_nation_colors_veneer set_independence_nation_color
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925C */
extern uint8_t ov06_ally_navy_a_at_offset[];
#else
#define ov06_ally_navy_a_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x10)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925D */
extern uint8_t ov06_ally_navy_b_at_offset[];
#else
#define ov06_ally_navy_b_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925E */
extern uint8_t ov06_nation_ship_flag_at_offset[];
#else
#define ov06_nation_ship_flag_at_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern int16_t census_total_attack_words[];
#endif
/* @casm-stub addr=0x181F:0x0736 cc=far-caller */
extern uint32_t ov06_screen_ptr_d_u32(int16_t x, int16_t y);
#ifdef __CASM__
/* @casm-mem addr=0x881E */
extern uint8_t ov06_nation_field_16_bytes[];
#else
#define ov06_nation_field_16_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x16)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x12E8 */
extern uint8_t declaration_bkgd_name[];
#else
#define declaration_bkgd_name (((uint8_t *)(void *)(g_dos_ds + 0x12E8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1302 */
extern uint8_t declaration_seal_name[];
#else
#define declaration_seal_name (((uint8_t *)(void *)(g_dos_ds + 0x1302)))
#endif
/* @casm-stub addr=0x0D1D:0x0D46 cc=far-caller */
extern void ov06_crt_strlwr(uint8_t *text);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void ov06_draw_sprite_clipped(int16_t frame_idx, struct Ov06Surface *surface, int16_t x_pos, int16_t y_pos, uint16_t sprite_off, uint16_t sprite_seg);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x047A cc=far-caller */
extern void ov06_play_quill_sound(void);
#else
#define ov06_play_quill_sound set_music_driver
#endif
#ifdef __CASM__
/* @casm-stub addr=0x0C0C:0x0022 cc=far-caller */
extern int32_t ov06_get_vsync_timer_count(void);
#else
#define ov06_get_vsync_timer_count get_vsync_timer_count
#endif
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void ov06_poll_mouse_input_state(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void ov06_wait_for_mouse_release(int16_t mode, int16_t wait_flag);
#ifdef __CASM__
/* @casm-mem addr=0x128C */
extern uint8_t succession_dialog_key[];
#else
#define succession_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x128C)))
#endif
/* @casm-stub addr=0x181F:0x06A0 cc=far-caller */
extern uint32_t ov06_screen_ptr_c_u32(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0704 cc=far-caller */
extern void ov06_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation);
/* @casm-stub addr=0x181F:0x0A1A cc=far-caller */
extern int16_t ov06_get_nation_adjective(int16_t nation);
/* @casm-stub addr=0x181F:0x0A4C cc=far-caller */
extern void ov06_select_tribe(int16_t tribe_index);

/* DOS address casts keep their original widths for CASM, but use a
 * pointer-sized intermediate when compiled on a modern host. */
#ifdef __CASM__
static inline uint8_t *ov06_near_byte_ptr(uint16_t offset) { return (uint8_t *)offset; }
static inline uint16_t *ov06_near_word_ptr(uint16_t offset) { return (uint16_t *)offset; }
static inline int16_t *ov06_near_signed_word_ptr(uint16_t offset) { return (int16_t *)offset; }
static inline struct Ov06ColonyView *ov06_near_colony_ptr(uint16_t offset) { return (struct Ov06ColonyView *)offset; }
static inline struct Ov06SpriteHeader far *ov06_sprite_ptr(uint32_t address) { return (struct Ov06SpriteHeader far *)address; }
static inline uint16_t ov06_sprite_segment(struct Ov06SpriteHeader far *sprite) { return (uint16_t)((uint32_t)sprite >> 16); }
#else
static inline uint8_t *ov06_near_byte_ptr(uint16_t offset) { return casm_ds_u8_ptr(offset); }
static inline uint16_t *ov06_near_word_ptr(uint16_t offset) { return casm_ds_u16_ptr(offset); }
static inline int16_t *ov06_near_signed_word_ptr(uint16_t offset) { return casm_ds_i16_ptr(offset); }
static inline struct Ov06ColonyView *ov06_near_colony_ptr(uint16_t offset) { return (struct Ov06ColonyView *)(void *)casm_ds_u8_ptr(offset); }
static inline struct Ov06SpriteHeader far *ov06_sprite_ptr(uint32_t address) { return (struct Ov06SpriteHeader far *)(uintptr_t)address; }
static inline uint16_t ov06_sprite_segment(struct Ov06SpriteHeader far *sprite) { return (uint16_t)((uintptr_t)sprite >> 16); }
#endif

/* Set or clear a Founding Father ownership bit for a nation. */
/* @casm-func addr=0x0000 seg=0x0000 size=59 cc=far-caller locals="uint8_t frame_reserved_00[2], int16_t mask, uint8_t frame_reserved_04[2]" label=ovl_06_thunk_2038 pad-after=1 */
void set_founding_father_flag(int16_t nation, int16_t father, int16_t enabled) {
  uint8_t frame_reserved_00[2];
  int16_t mask;
  uint8_t frame_reserved_04[2];
  /* @casm loc=cl */ uint8_t bit_index = (uint8_t)father;
  int16_t working_value;
  /* @casm loc=cx */ int16_t offset;
  int16_t nation_offset;
  uint8_t *flag_byte;
  uint8_t inverse_mask;
  uint8_t mask_byte;
  bit_index &= 7;
  working_value = 1;
  working_value <<= bit_index;
  mask = working_value;
  offset = father;
  offset >>= 3;
  nation_offset = nation * NATION_RECORD_STRIDE;
  offset += nation_offset;
  /* Nation.father_flag_bytes starts at DS:880F (record stride 316). */
  offset += 0x880f;
  mask_byte = (uint8_t)working_value;
  if (enabled != 0) {
    flag_byte = ov06_near_byte_ptr(offset);
    *flag_byte |= mask_byte;
    /* @casm pad=nop */ return;
  }
  inverse_mask = (uint8_t)mask;
  inverse_mask = ~inverse_mask;
  flag_byte = ov06_near_byte_ptr(offset);
  *flag_byte &= inverse_mask;
  return;
}

/* Return 1 if `nation` does not yet own `father`, else 0. */
/* @casm-func addr=0x003C seg=0x0000 size=29 cc=far-caller pad-after=1 */
int16_t is_founding_father_unowned(int16_t nation, int16_t father) {
  if (/* @casm form=or */ (/* @casm form=reset-sp */ get_nation_bit_flag(nation, father)) != 0) {
      return 0;
  }
  return 1;
}

/* Compute the Founding Father availability era tier (0: <1600, 1: 1600-1699, 2: >=1700). */
/* @casm-func addr=0x005A seg=0x0000 size=38 cc=far-caller locals="int16_t tier" label=ovl_06_thunk_2046 */
int16_t founding_father_year_tier(void) {
  int16_t tier = 0;
  if ((int16_t)year >= 1600) {
      tier = 1;
  }
  if ((int16_t)year >= 1700) {
      /* @casm form=inc */ ++tier;
  }
  return tier;
}

/* Count unowned Founding Fathers in `category` available in the current era tier. */
/* @casm-func addr=0x0080 seg=0x0000 size=96 cc=far-caller save-regs=si locals="int16_t father, int16_t count" label=ovl_06_thunk_2054 */
int16_t count_available_founding_fathers(int16_t nation, int16_t category) {
  int16_t father;
  int16_t count;
  /* @casm loc=ax form=sub-zero */ int16_t working_value = 0;
  uint8_t category_byte;
  int16_t record_offset;
  /* @casm loc=cx */ int16_t base_index;
  int16_t tier;
  count = working_value;
  father = working_value;
  /* @casm branch=short pad=nop */ goto test_father;
scan_father:
  working_value = get_nation_bit_flag(nation, father);
  if (/* @casm form=or */ working_value == 0) {
    category_byte = (uint8_t)category;
    record_offset = father;
    base_index = record_offset;
    record_offset <<= 1;
    record_offset += base_index;
    record_offset <<= 1;
    if (/* @casm form=dir-rm */ father_category_at_offset[(uint16_t)record_offset] == category_byte) {
      working_value = (int16_t)founding_father_year_tier_veneer();
      tier = working_value;
      record_offset = father;
      working_value = record_offset;
      record_offset <<= 1;
      record_offset += working_value;
      record_offset <<= 1;
      if (father_year_availability[(uint16_t)(record_offset + tier)] != 0) {
        /* @casm form=inc */ ++count;
      }
    }
  }
  /* @casm form=inc */ ++father;
test_father:
  if (father < FOUNDING_FATHER_COUNT) goto scan_father;
  return count;
}

/* Count Founding Fathers already owned by `nation` in `category`. */
/* @casm-func addr=0x00E0 seg=0x0000 size=69 cc=far-caller locals="int16_t father, int16_t count" pad-after=1 */
int16_t count_owned_founding_fathers(int16_t nation, int16_t category) {
  int16_t father;
  int16_t count;
  /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
  count = cleared;
  father = cleared;
  /* @casm loop=bottom-test */
  while (father < FOUNDING_FATHER_COUNT) {
    if (/* @casm form=or */ get_nation_bit_flag(nation, father) != 0) {
      uint8_t category_byte = (uint8_t)category;
      int16_t record_offset = father;
      /* @casm loc=cx */ int16_t base_index = record_offset;
      record_offset <<= 1;
      record_offset += base_index;
      record_offset <<= 1;
      if (/* @casm form=dir-rm */ father_category_at_offset[(uint16_t)record_offset] == category_byte) {
        /* @casm form=inc */ ++count;
      }
    }
    /* @casm form=inc */ ++father;
  }
  return count;
}

/* Format an independence-era placeholder value string into `buffer`. */
/* @casm-func addr=0x0126 seg=0x0000 size=52 cc=far-caller locals="int16_t frame_reserved" label=ovl_06_thunk_200E */
void format_independence_value(int16_t value, uint8_t *buffer) {
  int16_t frame_reserved;
  uint8_t *destination = buffer;
  int16_t formatted_value;
  destination[0] = 0;
  independence_append_format(destination, independence_format_prefix);
  ovl_dispatch_50(buffer);
  formatted_value = value;
  formatted_value -= 24;
  append_int_to_buf((uint8_t __far *)buffer, formatted_value);
  return;
}

/* Choose the Founding Father category with the most available candidates (or 5 if all 25 owned). */
/* @casm-func addr=0x015A seg=0x0000 size=76 cc=far-caller locals="int16_t best_category, uint8_t frame_reserved_02[2], int16_t category, int16_t most_available" label=ovl_06_thunk_201C */
int16_t choose_founding_father_category(int16_t nation) {
  int16_t best_category;
  uint8_t frame_reserved_02[2];
  int16_t category;
  int16_t most_available;
  int16_t available = -1;
  best_category = available;
  most_available = available;
  if (NationFatherState[nation].father_count >= FOUNDING_FATHER_COUNT) {
    return 5;
  }
  category = 0;
scan_category:
  available = (int16_t)count_available_founding_fathers_veneer(nation, category);
  if (available >= most_available) {
    most_available = available;
    available = category;
    best_category = available;
  }
  /* @casm form=inc */ ++category;
  if (category < 5) goto scan_category;
  return best_category;
}

/* Draw portraits for all Founding Fathers currently owned by `nation`. */
/* @casm-func addr=0x01A6 seg=0x0000 size=163 cc=far-caller locals="struct Ov06SpriteHeader far *sprite, uint8_t resource_name[80], int16_t father, int16_t display_index" label=ovl_06_thunk_202A pad-after=1 */
void draw_owned_founding_fathers(int16_t nation) {
  struct Ov06SpriteHeader far *sprite;
  uint8_t resource_name[80];
  int16_t father;
  int16_t display_index;
  /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
  (/* @casm order=rtl */ (sprite = (struct Ov06SpriteHeader far *)dos_make_far_ptr(zero, zero)));
  display_index = zero;
draw_father:
  {
    int16_t record_offset = display_index;
    int16_t fid = (uint8_t)(father_display_order[(uint16_t)record_offset]);
    father = fid;
    fid = (int16_t)get_nation_bit_flag(nation, fid);
    if (/* @casm form=or */ fid == 0) goto next_portrait;
  }
  crt_strcpy(resource_name, father_portrait_resource_prefix);
  if (father < 10) {
    crt_strcat(resource_name, father_portrait_leading_zero);
  }
  append_int_to_buf((uint8_t __far *)resource_name, father);
  ovl_27_thunk_1FDE__far_191F_0FDE();
  {
    uint8_t *kp = resource_name;
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    /* @casm wide=dx:ax */ uint32_t h = ov06_load_father_sprite(kp, mode);
    sprite = ov06_sprite_ptr(h);
    uint16_t h_hi = (uint16_t)(h >> 16);
    uint16_t h_lo = (uint16_t)h;
    h_hi |= h_lo;
    if (h_hi == 0) goto next_portrait;
    /* @casm loc=dx */ int16_t sx = sprite->x;
    (/* @casm order=rtl */ ov06_draw_sprite_scaled(sx, 1, (/* @casm form=lea */ &ov06_screen), 100, sprite->y, h_lo, ov06_sprite_segment(sprite)));
  }
next_portrait:
  /* @casm form=inc */ ++display_index;
  /* @casm branch=near */ if (display_index < FOUNDING_FATHER_COUNT) goto draw_father;
  return;
}

/* Display the Continental Congress portrait screen, optionally animating a newly added father. */
/* @casm-func addr=0x024A seg=0x0000 size=247 cc=far-caller locals="uint8_t palette[768]" label=ovl_06_thunk_1F74 pad-after=1 */
void show_founding_father_portraits(int16_t nation, int16_t father) {
  uint8_t palette[768];
  if (/* @casm form=or */ (/* @casm order=rtl */ ov06_load_image(cc_bkgd_name, ov06_artwork.height, ov06_artwork.stride, ov06_artwork.offset, ov06_artwork.segment, (independence_display_mode = 0), (uint8_t far *)palette)) != 0) {
    /* @casm branch=near */ goto restore_display;
  }
  clear_screen_and_set_viewport();
  upload_full_vga_palette((uint8_t far *)palette);
  ov06_blit_rect(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, ov06_screen.height, ov06_screen.stride, ov06_screen.offset, ov06_screen.segment, ov06_artwork.height, ov06_artwork.stride, ov06_artwork.offset, ov06_artwork.segment);
  if (father >= 0) {
    set_founding_father_flag_veneer(nation, father, 0);
  }
  draw_owned_founding_fathers_veneer(nation);
  ov06_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  if (father >= 0) {
    set_founding_father_flag_veneer(nation, father, 1);
    draw_owned_founding_fathers_veneer(nation);
    copy_screen_to_vga(8);
  }
  wait_for_input_event();
  clear_screen_and_set_viewport();
  ov06_upload_palette_words(0xFC00U, 0xA000U);
restore_display:
  independence_display_mode = (int16_t)((((uint16_t)game_options_high << 8) & 0x0100U) < 1U);
  ovl_27_thunk_1AAC__far_191F_0AAC();
  return;
}

/* Award a Founding Father to `nation`, announce it to human players, and apply immediate effects. */
/* @casm-func addr=0x0342 seg=0x0000 size=911 cc=far-caller save-regs=si locals="uint8_t description[80], uint8_t frame_reserved_50[4], int16_t credit, int16_t previous_colony, int16_t index, int16_t profession, int16_t unit_index, int16_t visibility_colony" label=ovl_06_thunk_1FEC pad-after=1 */
void award_founding_father(int16_t nation, int16_t father, int16_t unused) {
  uint8_t description[80];
  uint8_t frame_reserved_50[4];
  int16_t credit;
  int16_t previous_colony;
  int16_t index;
  int16_t profession;
  int16_t unit_index;
  int16_t visibility_colony;
  int16_t working_value;
  int16_t table_offset;
  working_value = independence_saved_colony;
  previous_colony = working_value;
  advance_turn_inner_18772(nation);
  if (father >= 0) {
    set_founding_father_flag_veneer(nation, father, 1);
    {
      int16_t record_offset = father;
      working_value = record_offset;
      record_offset <<= 1;
      record_offset += working_value;
      record_offset <<= 1;
      (/* @casm order=rtl */ draw_related_18628(1, *ov06_near_word_ptr((uint16_t)(record_offset + (-27054)))));
    }
    {
      int16_t record_offset = father;
      if ((int8_t)(father_first_nation[(uint16_t)record_offset]) >= 0) goto announce_father;
      uint8_t nation_byte = (uint8_t)nation;
      father_first_nation[(uint16_t)record_offset] = nation_byte;
    }
    /* @casm branch=short pad=nop */ goto announce_father;
  }
  format_independence_value_veneer(nation, description);
  ovl_23_thunk_0416(1, (uint8_t far *)description);
announce_father:
  if ((nation < EUROPEAN_NATION_COUNT) && (Player[nation].control == PLAYER_CONTROL_HUMAN) && (father >= 0)) {
    {
      int16_t record_offset = father;
      working_value = record_offset;
      record_offset <<= 1;
      record_offset += working_value;
      record_offset <<= 1;
      (/* @casm order=rtl */ draw_related_18628(0, *ov06_near_word_ptr((uint16_t)(record_offset + (-27054)))));
    }
    working_value = (int16_t)get_type_value_b_cached(nation);
    turn_overlay_set_nation_palette(1, working_value);
    working_value = (int16_t)set_music_track_with_notify(3);
    {
      /* @casm loc=bx form=lea */ uint8_t *dialog_section = ovl06_game_dialog_str;
      /* @casm loc=ax form=lea */ uint8_t *dialog_key = freedom_dialog_key;
      /* @casm loc=dx form=sub-zero */ int16_t mode = 0;
      working_value = advance_turn_inner_18B88(dialog_key, mode, dialog_section);
    }
    show_founding_father_portraits_veneer(nation, father);
    ovl_22_thunk_2062__far_1A1F_0062(father);
    working_value = (int16_t)init_display_and_redraw();
  }
  {
    int16_t record_offset = current_nation_offset;
#ifdef __CASM__
    /* @casm form=inc */ ++father_count_at_near_offset[(uint16_t)record_offset];
#else
    ++(*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x0014u)));
#endif
    *ov06_near_signed_word_ptr(record_offset + (18)) = -1;
    if (father != FATHER_PETER_MINUIT) goto check_colony_bonus;
    *ov06_near_signed_word_ptr((uint16_t)(record_offset + (32))) = 0;
  }
check_colony_bonus:
  if (father != FATHER_LA_SALLE) goto check_free_ship;
  index = 0;
  /* @casm branch=short pad=nop */ goto test_colonies;
inspect_colony:
  working_value = (int16_t)select_colony(working_value);
  {
    uint8_t nation_byte = (uint8_t)nation;
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm branch=short form=dir-rm */ if (col->nation != nation_byte) goto next_bonus_colony;
    if (col->population < 3) goto next_bonus_colony;
  }
  working_value = (int16_t)set_game_flag_bit(0, 1);
next_bonus_colony:
  /* @casm form=inc */ ++index;
test_colonies:
  working_value = index;
  if ((int16_t)colony_count > working_value) goto inspect_colony;
check_free_ship:
  if (father == FATHER_JOHN_PAUL_JONES) {
    int16_t coord = nation - 24;
    working_value = (int16_t)(/* @casm order=rtl */ create_unit(/* @casm pad=nop */ (father == FATHER_JOHN_PAUL_JONES ? 17 : 15), nation, coord, coord));
    unit_index = working_value;
    if (/* @casm form=or */ working_value >= 0) {
      {
        int16_t unit_off = working_value * UNIT_STRIDE;
        *ov06_near_byte_ptr((uint16_t)(unit_off + (COL_PATCH_UNIT_DS_BASE + 0x08))) = 0;
        table_offset = nation * NATION_RECORD_STRIDE;
        uint8_t sea_entry_coord = *ov06_near_byte_ptr((uint16_t)(table_offset + (-30662)));
        *ov06_near_byte_ptr((uint16_t)(unit_off + (COL_PATCH_UNIT_DS_BASE + 0x09))) = sea_entry_coord;
        sea_entry_coord = *ov06_near_byte_ptr((uint16_t)(table_offset + (-30661)));
        *ov06_near_byte_ptr((uint16_t)(unit_off + (COL_PATCH_UNIT_DS_BASE + 0x0A))) = sea_entry_coord;
        *ov06_near_byte_ptr((uint16_t)(unit_off + (COL_PATCH_UNIT_DS_BASE + 0x16))) = 0;
      }
    }
  }
  if (father != FATHER_POCAHONTAS) goto check_rebel_bonus;
  index = 0;
  do {
    working_value = (int16_t)colony_set_current(index);
    table_offset = nation;
    table_offset <<= 1;
    {
      /* @casm loc=bx */ struct Ov06NativeNation *native = ov06_current_native_nation;
      working_value = *(int16_t *)((uint8_t *)native->credit + (uint16_t)table_offset);
    }
    working_value = -working_value;
    credit = working_value;
    if (/* @casm form=or */ working_value < 0) {
      assign_colonist_inner_18F5C(index, nation, working_value, 0);
    }
    /* @casm form=inc */ ++index;
  } while (index < NATIVE_NATION_COUNT);
  index = 0;
  /* @casm branch=short pad=nop */ goto test_tribe_credit;
clear_tribe_credit:
  working_value = (int16_t)set_colony_by_route(working_value);
  table_offset = nation;
  table_offset <<= 1;
  {
    /* @casm loc=bx */ struct Ov06TribeView *tribe = ov06_current_tribe;
    *(int16_t *)((uint8_t *)tribe->credit + (uint16_t)table_offset) = 0;
  }
  /* @casm form=inc */ ++index;
test_tribe_credit:
  working_value = index;
  if ((int16_t)tribe_count > working_value) goto clear_tribe_credit;
check_rebel_bonus:
  if ((father == FATHER_SIMON_BOLIVAR) && (nation < EUROPEAN_NATION_COUNT) && (Player[nation].control == PLAYER_CONTROL_HUMAN)) {
    rebel_percent_global += 20;
    working_value = rebel_percent_global;
    if (working_value > 100) {
      working_value = 100;
    }
    rebel_percent_global = working_value;
  }
  if (father != FATHER_JESUIT_MISSION_UPGRADE) goto check_convert_effect;
  index = 0;
  goto test_tribe_alliance;
scan_tribe_alliance:
  working_value = (int16_t)set_colony_by_route(working_value);
  {
    uint8_t *tribe = ov06_near_byte_ptr(current_tribe_offset);
    if ((int8_t)tribe[5] < 0) goto next_tribe_alliance;
    working_value = tribe[5] & 15;
    if (working_value != nation) goto next_tribe_alliance;
    tribe[5] |= 0x10;
  }
next_tribe_alliance:
  /* @casm form=inc */ ++index;
test_tribe_alliance:
  working_value = index;
  if ((int16_t)tribe_count > working_value) goto scan_tribe_alliance;
check_convert_effect:
  /* @casm branch=near */ if (father != FATHER_DE_LAS_CASAS) goto check_visibility_effect;
  unit_index = 0;
  goto test_map_converts;
scan_map_converts:
  {
    uint8_t field_value = (Unit[working_value]).owner;
    field_value &= NATION_INDEX_MASK;
    if (field_value != (uint8_t)nation) goto next_map_convert;
    int16_t u_off2 = unit_index * UNIT_STRIDE;
    if (independence_unit_type_at_offset[(uint16_t)u_off2] != 0) goto next_map_convert;
    if (unit_profession_at_offset[(uint16_t)u_off2] != PROFESSION_INDIAN_CONVERT) goto next_map_convert;
    unit_profession_at_offset[(uint16_t)u_off2] = PROFESSION_FREE_COLONIST;
  }
next_map_convert:
  /* @casm form=inc */ ++unit_index;
test_map_converts:
  working_value = unit_index;
  if ((int16_t)unit_count > working_value) goto scan_map_converts;
  index = 0;
  goto test_convert_colonies;
next_colony_convert:
  /* @casm form=inc */ ++unit_index;
test_colony_converts:
  working_value = ov06_current_colony->population;
  if (working_value <= unit_index) goto next_convert_colony;
  working_value = (int16_t)get_player_field_40(unit_index);
  profession = working_value;
  if (working_value != PROFESSION_INDIAN_CONVERT) goto next_colony_convert;
  working_value = (int16_t)set_player_field_40(unit_index, PROFESSION_FREE_COLONIST);
  goto next_colony_convert;
next_convert_colony:
  /* @casm form=inc */ ++index;
test_convert_colonies:
  working_value = index;
  if ((int16_t)colony_count <= working_value) goto check_visibility_effect;
  working_value = (int16_t)select_colony(working_value);
  {
    uint8_t nation_byte = (uint8_t)nation;
    /* @casm branch=short form=dir-rm */ if (current_colony->nation != nation_byte) goto next_convert_colony;
  }
  unit_index = 0;
  goto test_colony_converts;
check_visibility_effect:
  if (father != FATHER_CORONADO) goto check_dock_recruits;
  visibility_colony = 0;
  /* @casm branch=short pad=nop */ goto test_visibility_colonies;
reveal_colony:
  working_value = (int16_t)select_colony(working_value);
  working_value = (int16_t)set_colony_visibility_area(visibility_colony, nation);
  /* @casm form=inc */ ++visibility_colony;
test_visibility_colonies:
  working_value = visibility_colony;
  if ((int16_t)colony_count > working_value) goto reveal_colony;
check_dock_recruits:
  if (father != FATHER_WILLIAM_BREWSTER) goto restore_colony;
  index = 0;
inspect_dock_recruit:
  {
    table_offset = nation * NATION_RECORD_STRIDE;
    int16_t record_offset = index;
    if (nation_docks_at_offset[(uint16_t)(record_offset + table_offset)] != PROFESSION_INDENTURED_SERVANT) {
      if (nation_docks_at_offset[(uint16_t)(record_offset + table_offset)] != PROFESSION_PETTY_CRIMINAL) goto next_dock_recruit;
    }
    table_offset = nation * NATION_RECORD_STRIDE;
    nation_docks_at_offset[(uint16_t)(record_offset + table_offset)] = PROFESSION_FREE_COLONIST;
  next_dock_recruit:
    /* @casm form=inc */ ++index;
    if (index < 3) goto inspect_dock_recruit;
  }
restore_colony:
  working_value = (int16_t)select_colony(previous_colony);
  set_related_1900C(1);
  return;
}

/* Roll one candidate Founding Father per category and let a human player choose one. */
/* @casm-func addr=0x06D2 seg=0x0000 size=688 cc=far-caller save-regs=si locals="int16_t category_count, uint8_t option_text[80], int16_t year_tier, int16_t preferred_category, int16_t dialog_choice, uint8_t frame_reserved_58[2], int16_t dialog_segment, int16_t dialog_offset, uint8_t frame_reserved_5E[2], int16_t weight, int16_t total_weight, int16_t selected_father, int16_t category, int16_t father, int16_t candidates[5]" label=ovl_06_thunk_2000 */
void select_founding_father(int16_t nation) {
  int16_t category_count;
  uint8_t option_text[80];
  int16_t year_tier;
  int16_t preferred_category;
  int16_t dialog_choice;
  uint8_t frame_reserved_58[2];
  int16_t dialog_segment;
  int16_t dialog_offset;
  uint8_t frame_reserved_5E[2];
  int16_t weight;
  int16_t total_weight;
  int16_t selected_father;
  int16_t category;
  int16_t father;
  int16_t candidates[5];
  int16_t working_value;
  /* @casm loc=cx */ int16_t auxiliary_value;
  int16_t table_offset;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    dialog_segment = zero;
    dialog_offset = zero;
  }
  turn_overlay_nation_turn_handler(nation);
  working_value = (int16_t)(founding_father_year_tier_veneer());
  year_tier = working_value;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    category_count = zero;
    category = zero;
  }
  /* @casm branch=short pad=nop */ goto test_category;
pick_father_loop:
  if (father >= FOUNDING_FATHER_COUNT) goto store_candidate;
  working_value = (int16_t)get_nation_bit_flag(nation, father);
  if (/* @casm form=or */ working_value != 0) goto next_pick_father;
  {
    uint8_t cat_byte = (uint8_t)category;
    int16_t record_offset = father;
    auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    /* @casm branch=short form=dir-rm */ if (father_category_at_offset[(uint16_t)record_offset] != cat_byte) goto next_pick_father;
  }
  table_offset = auxiliary_value;
  working_value = auxiliary_value;
  table_offset <<= 1;
  table_offset += working_value;
  table_offset <<= 1;
  {
    int16_t tier_off = year_tier;
    working_value = (int16_t)(uint16_t)father_year_availability[(uint16_t)(tier_off + table_offset)];
  }
  weight -= working_value;
  /* @casm branch=short form=cmp-zero */ if (weight > 0) goto next_pick_father;
  working_value = auxiliary_value;
  selected_father = working_value;
next_pick_father:
  /* @casm form=inc */ ++father;
check_selected_father:
  if (selected_father < 0) goto pick_father_loop;
store_candidate:
  working_value = selected_father;
  table_offset = category;
  table_offset <<= 1;
  *(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset) = working_value;
next_category:
  /* @casm form=inc */ ++category;
test_category:
  /* @casm branch=near */ if (category >= 5) goto choose_candidate_category;
  table_offset = category;
  table_offset <<= 1;
  *(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset) = -1;
  total_weight = 0;
  working_value = (int16_t)(count_available_founding_fathers_veneer(nation, category));
  if (/* @casm form=or */ working_value == 0) goto next_category;
  /* @casm form=inc */ ++category_count;
  father = 0;
sum_weights_loop:
  working_value = (int16_t)get_nation_bit_flag(nation, father);
  if (/* @casm form=or */ working_value != 0) goto next_weight_father;
  {
    uint8_t cat_byte = (uint8_t)category;
    int16_t record_offset = father;
    auxiliary_value = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary_value;
    record_offset <<= 1;
    /* @casm branch=short form=dir-rm */ if (father_category_at_offset[(uint16_t)record_offset] != cat_byte) goto next_weight_father;
  }
  table_offset = auxiliary_value;
  working_value = auxiliary_value;
  table_offset <<= 1;
  table_offset += working_value;
  table_offset <<= 1;
  {
    int16_t tier_off = year_tier;
    working_value = (int16_t)(uint16_t)father_year_availability[(uint16_t)(tier_off + table_offset)];
  }
  total_weight += working_value;
next_weight_father:
  /* @casm form=inc */ ++father;
  if (father < FOUNDING_FATHER_COUNT) goto sum_weights_loop;
  working_value = (int16_t)random_in_range(1, total_weight);
  weight = working_value;
  selected_father = -1;
  father = 0;
  /* @casm branch=near pad=nop */ goto check_selected_father;
choose_candidate_category:
  working_value = (int16_t)(choose_founding_father_category_veneer(nation));
  preferred_category = working_value;
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto store_father_selection;
  if (Player[nation].control != PLAYER_CONTROL_HUMAN) {
    /* @casm branch=near */ goto store_father_selection;
  }
  /* @casm branch=near */ if (category_count == 0) goto release_dialog;
  set_music_track_with_notify(3);
open_father_dialog:
  {
    /* @casm loc=bx form=lea */ uint8_t *dialog_section = ovl06_game_dialog_str;
    /* @casm loc=ax form=lea */ uint8_t *dialog_key = whichfreedom_dialog_key;
    /* @casm loc=dx form=sub-zero */ int16_t mode = 0;
    uint32_t dlg = ov06_open_dialog(dialog_section, dialog_key, mode);
    /* @casm loc=ax */ uint16_t dlg_off = (uint16_t)dlg;
    uint16_t dlg_seg = (uint16_t)(dlg >> 16);
    dialog_offset = (int16_t)dlg_off;
    dialog_segment = (int16_t)dlg_seg;
    dlg_seg |= dlg_off;
    /* @casm flags=reuse branch=near */ if (dlg_seg == 0) goto release_dialog;
  }
  {
    uint16_t dlg_off = (uint16_t)dialog_offset;
    dos_set_es((uint16_t)dialog_segment);
    dos_es_store16((uint16_t)(dlg_off + 34), 8);
  }
  /* @casm branch=near */ if (category_count == 0) goto run_father_dialog;
  category = 0;
build_option_loop:
  working_value = (int16_t)(count_available_founding_fathers_veneer(nation, category));
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) {
    option_text[0] = 0;
    table_offset = category;
    table_offset <<= 1;
    {
      int16_t record_offset = *(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset);
      working_value = record_offset;
      record_offset <<= 1;
      record_offset += working_value;
      record_offset <<= 1;
      (/* @casm order=rtl */ independence_append_format(option_text, *(uint16_t *)((uint8_t *)father_name_format_at_offset + (uint16_t)record_offset)));
    }
    ovl_dispatch_50(option_text);
    ovl_dispatch_5E(option_text);
    (/* @casm order=rtl */ independence_append_format(option_text, *(uint16_t *)((uint8_t *)father_category_format + (uint16_t)table_offset)));
    ovl_dispatch_50(option_text);
    independence_append_format(option_text, father_dialog_suffix_format);
    ovl_dispatch_60(option_text);
    working_value = category;
    /* @casm form=inc */ ++working_value;
    ov06_add_dialog_option((uint16_t)dialog_offset, (uint16_t)dialog_segment, (uint8_t far *)option_text, working_value);
  }
  /* @casm form=inc */ ++category;
  /* @casm branch=near */ if (category < 5) goto build_option_loop;
run_father_dialog:
  father_dialog_active = 1;
  working_value = ov06_run_dialog((uint16_t)dialog_offset, (uint16_t)dialog_segment);
  dialog_choice = working_value;
  ov06_close_dialog((uint16_t)dialog_offset, (uint16_t)dialog_segment);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    dialog_segment = zero;
    dialog_offset = zero;
    /* @casm branch=near */ if (dialog_choice <= zero) goto open_father_dialog;
  }
  working_value = dialog_choice;
  /* @casm form=dec */ --working_value;
  preferred_category = working_value;
  if (father_dialog_help == 0) goto store_father_selection;
  table_offset = working_value;
  table_offset <<= 1;
  (/* @casm order=rtl */ ovl_22_thunk_2062__far_1A1F_0062(*(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset)));
  init_display_and_redraw();
  goto open_father_dialog;
store_father_selection:
  table_offset = working_value;
  table_offset <<= 1;
#ifdef __CASM__
  working_value = *(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset);
#else
  working_value = (working_value >= 0 && working_value < 5)
      ? *(int16_t *)((uint8_t *)candidates + (uint16_t)table_offset) : -1;
#endif
  ov06_current_nation_ref->selected_father = working_value;
release_dialog:
  working_value = dialog_segment;
  working_value |= dialog_offset;
  if (working_value != 0) {
    ov06_close_dialog((uint16_t)dialog_offset, (uint16_t)dialog_segment);
  }
  return;
}

/* Compute the Liberty Bells required for `nation`'s next Founding Father (or foreign intervention). */
/* @casm-func addr=0x0982 seg=0x0000 size=160 cc=far-caller locals="int16_t frame_reserved_02, int16_t base_cost" label=ovl_06_thunk_1F66 */
int16_t founding_father_bell_requirement(int16_t nation) {
  int16_t frame_reserved_02;
  int16_t base_cost;
  int16_t cost;
  if ((nation < EUROPEAN_NATION_COUNT) && (player_array[nation].control == PLAYER_CONTROL_HUMAN)) {
    cost = (uint8_t)difficulty;
    cost += 3;
    cost <<= 1;
    /* @casm branch=short pad=nop */ goto store_cost;
  }
  cost = (uint8_t)difficulty;
  cost -= 14;
  cost = -cost;
store_cost:
  base_cost = cost;
  base_cost <<= 3;
  if ((int16_t)year >= 1600) base_cost += base_cost >> 1;
  if ((int16_t)year >= 1650) base_cost += base_cost >> 1;
  if ((int16_t)year >= 1700) base_cost += base_cost >> 1;
  if ((int16_t)year >= 1750) base_cost += base_cost >> 1;
  {
    int16_t scaled_record_offset = nation * NATION_RECORD_STRIDE;
    uint8_t count_byte = nation_father_count_at_offset[(uint16_t)scaled_record_offset];
    /* @casm loc=cl form=wide-copy */ uint8_t saved_count = count_byte;
    cost = (uint16_t)count_byte;
    /* @casm form=inc */ ++cost;
    cost = cost * base_cost;
    /* @casm form=inc */ ++cost;
    if (/* @casm form=or */ saved_count) goto normal_cost_ready;
    cost >>= 1;
  }
normal_cost_ready:
  if ((game_options_low & INDEPENDENCE_DECLARED) != 0) {
    cost = (uint8_t)difficulty;
    cost = cost * 1500;
    cost += 2000;
  }
  return cost;
}

/* Accumulate Liberty Bells for `nation` and trigger Founding Father selection, award, or intervention. */
/* @casm-func addr=0x0A22 seg=0x0000 size=207 cc=far-caller label=ovl_06_thunk_19F8 pad-after=1 */
void accumulate_nation_liberty_bells(int16_t nation, int16_t bells) {
  int16_t working_value;
  struct Nation *record;
  /* @casm form=reset-sp */ turn_overlay_nation_turn_handler(nation);
  working_value = bells;
  record = current_nation;
  record->liberty_bells_total += working_value;
  record->liberty_bells_last_turn += working_value;
  if ((game_options_low & INDEPENDENCE_DECLARED) == 0) {
    /* The chosen father index is the signed word at Nation+0x12. */
    if (*(int16_t *)((uint8_t *)record + 18) < 0) {
      /* @casm form=reset-sp */ select_founding_father_veneer(nation);
    }
  }
  if ((game_options_low & INDEPENDENCE_DECLARED) != 0) {
    if ((game_options_low & INDEPENDENCE_INTERVENTION_STATE) == 0) {
      working_value = bells;
      record = current_nation;
      if (!((int16_t)record->liberty_bells_total <= working_value)) {
        /* @casm form=reset-sp */ ovl_23_thunk_1AC8__far_191F_0AC8(0, 1, independence_ally);
        working_value = (/* @casm form=reset-sp */ founding_father_bell_requirement_veneer(nation));
        /* @casm form=reset-sp */ report_tile_coordinate(0, (int32_t)working_value);
        /* @casm form=reset-sp */ turn_overlay_status_text(DIALOG_REF_HINT_1, 1);
        /* @casm form=reset-sp */ turn_overlay_status_text(DIALOG_REF_HINT_2, 1);
        game_options_low |= INDEPENDENCE_INTERVENTION_HINT;
      }
    }
  }
  working_value = (/* @casm form=reset-sp */ founding_father_bell_requirement_veneer(nation));
  record = current_nation;
  if (working_value > (int16_t)record->liberty_bells_total) goto finish_bells;
  if ((game_options_low & INDEPENDENCE_DECLARED) != 0) {
    if ((game_options_low & INDEPENDENCE_INTERVENTION) != 0) goto finish_bells;
    ovl_06_thunk_1348__far_191F_0348();
    goto reset_bells;
  }
  if (*(int16_t *)((uint8_t *)record + 18) < 0) goto reset_bells;
  (/* @casm order=rtl */ award_founding_father_veneer(nation, *(int16_t *)((uint8_t *)record + 18), 0));
reset_bells:
  current_nation->liberty_bells_total = 0;
finish_bells:
  return;
}

/* @casm-thunk target=0x191f:0xf66 label=father_bell_requirement_thunk */
/* @casm-thunk target=0x191f:0xf74 label=father_portraits_thunk */
/* @casm-thunk target=0x191f:0xfec label=award_father_thunk */
/* @casm-thunk target=0x1a1f:0x0 label=select_father_thunk */
/* @casm-thunk target=0x1a1f:0xe label=format_independence_value_thunk */
/* @casm-thunk target=0x1a1f:0x1c label=choose_father_category_thunk */
/* @casm-thunk target=0x1a1f:0x2a label=draw_owned_fathers_thunk */
/* @casm-thunk target=0x1a1f:0x38 label=set_father_flag_thunk */
/* @casm-thunk target=0x1a1f:0x46 label=father_year_tier_thunk */
/* @casm-thunk target=0x1a1f:0x54 label=available_fathers_thunk */

/* Compute the population-weighted rebel sentiment percentage across all colonies of `nation`. */
/* @casm-func addr=0x0B24 seg=0x0000 size=126 cc=far-caller save-regs=di,si locals="int32_t weighted, int16_t colony_index, int32_t population" label=ovl_06_thunk_2134 */
int16_t nation_rebel_percent(int16_t nation) {
  int32_t weighted;
  int16_t colony_index;
  int32_t population;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (population = (int32_t)(((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero)));
    (/* @casm order=rtl */ (weighted = (int32_t)(((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero)));
    colony_index = zero;
  }
  /* @casm branch=short pad=nop */ goto test_colony;
inspect_colony:
  select_colony(colony_index);
  {
    uint8_t target = (uint8_t)nation;
    /* @casm branch=short form=dir-rm */ if (current_colony->nation != target) goto next_colony;
  }
  {
    /* @casm wide=dx:ax */ int32_t pop = (int32_t)current_colony->population;
    population += pop;
    int32_t saved_pop = pop;
    int32_t pct = (int32_t)calc_colony_rebel_percent();
    int32_t prod = ov06_lmul(saved_pop, pct);
    weighted += prod;
  }
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colony:
  {
    int16_t total = (int16_t)colony_count;
    if (colony_index < total) goto inspect_colony;
  }
  if (/* @casm form=or order=rtl */ population != 0) {
    (/* @casm order=rtl */ ov06_ldiv_assign(&weighted, population));
  }
  return (int16_t)weighted;
}

/* Map an expeditionary force category (0=infantry, 1=cavalry, 2=ship, 3=artillery) to unit type. */
/* @casm-func addr=0x0BA2 seg=0x0000 size=134 cc=far-caller locals="int16_t unit_type" label=ovl_06_thunk_2070 */
int16_t independence_class_value(int16_t category, int16_t nation) {
  int16_t unit_type;
  int16_t working_value = category;
  /* @casm switch=dec-chain */ switch (working_value) {
    case 1: goto cavalry_type;
    case 2: goto ship_type;
    case 3: goto artillery_type;
  }
  if (nation >= EUROPEAN_NATION_COUNT) goto foreign_regular;
  if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto foreign_regular;
  working_value = (uint16_t)game_options_low & INDEPENDENCE_DECLARED;
  /* The borrow mask selects regular type 4 before independence, 9 after. */
  working_value = ((-(int16_t)((uint16_t)working_value < 1)) & -5) + 9;
store_unit_type:
  unit_type = working_value;
  /* @casm pad=nop */ return unit_type;
ship_type:
  unit_type = 18;
  return unit_type;
artillery_type:
  unit_type = 11;
  return unit_type;
cavalry_type:
  if ((nation < EUROPEAN_NATION_COUNT) && (Player[nation].control == PLAYER_CONTROL_HUMAN)) {
    working_value = (uint16_t)game_options_low & INDEPENDENCE_DECLARED;
    working_value = ((-(int16_t)((uint16_t)working_value < 1)) & -3) + 7;
    /* @casm branch=short pad=nop */ goto store_unit_type;
  }
  unit_type = 8;
  return unit_type;
foreign_regular:
  unit_type = 6;
  return unit_type;
}

/* Eliminate a non-participating European nation and clear its diplomatic flags and units. */
/* @casm-func addr=0x0C28 seg=0x0000 size=128 cc=far-caller locals="int16_t unit_index" label=ovl_06_thunk_208C */
void remove_defeated_nation(int16_t nation) {
  int16_t unit_index;

  colony_flag_and_clear(nation, display_lookup_primary_index, 11);
  colony_flag_and_clear(nation, display_lookup_secondary_index, 11);

  colony_flag_or_set(nation, display_lookup_primary_index, 96);
  colony_flag_or_set(nation, display_lookup_secondary_index, 96);
  int16_t last_unit = (int16_t)unit_count;
  /* @casm form=dec */ --last_unit;
  unit_index = last_unit;
  /* @casm branch=short pad=nop */ goto scan_test;
scan_unit:
  ; /* C99 requires a statement before a declaration after a label. */
  uint8_t owner = Unit[unit_index].owner;
  owner &= NATION_INDEX_MASK;
  if (owner == (uint8_t)nation) {
    delete_unit_from_array(unit_index);
  }
  /* @casm form=dec */ --unit_index;
scan_test:
  if (unit_index >= 0) goto scan_unit;
  player_array[nation].control = 2;
  return;
}

/* Seize off-map (Europe/high-seas) units belonging to `nation` when independence is declared. */
/* @casm-func addr=0x0CA8 seg=0x0000 size=143 cc=far-caller save-regs=si locals="int16_t unit_index" label=ovl_06_thunk_20B6 pad-after=1 */
void seize_offmap_units(int16_t nation) {
  int16_t unit_index;
  int16_t working_value = unit_count;
  uint8_t owner;
  int16_t table_offset;
  int16_t record_offset;
  uint16_t *type_names;
  /* @casm form=dec */ --working_value;
  unit_index = working_value;
  /* @casm branch=short pad=nop2 */ goto test_unit;
scan_unit:
  owner = Unit[unit_index].owner;
  owner &= NATION_INDEX_MASK;
  if (owner != (uint8_t)nation) goto next_unit;
  record_offset = unit_index * UNIT_STRIDE;
  working_value = /* @casm order=rtl */ check_bounds_2d((ov06_near_byte_ptr((uint16_t)((table_offset = record_offset) + COL_PATCH_UNIT_DS_BASE)))[0], unit_y_at_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ working_value != 0) goto next_unit;
  if (independence_unit_type_at_offset[(uint16_t)table_offset] < 13) goto seize_unit;
  if (independence_unit_type_at_offset[(uint16_t)table_offset] > 18) goto seize_unit;
  record_offset = (uint8_t)independence_unit_type_at_offset[(uint16_t)table_offset];
  working_value = record_offset;
  record_offset <<= 1;
  record_offset += working_value;
  record_offset <<= 1;
  record_offset += working_value;
  record_offset <<= 1;
  type_names = ov06_near_word_ptr(record_offset);
report_seizure:
  /* Keep the table-address computation separate from the RTL call slice.
     The type descriptor word is at DS:5230 + the scaled type offset. */
  (/* @casm order=rtl */ draw_related_18628(0, type_names[10520]));
  working_value = advance_turn_inner_18842(seizure_dialog_key, 0);
seize_unit:
  working_value = delete_unit_from_array(unit_index);
next_unit:
  /* @casm form=dec */ --unit_index;
test_unit:
  if (unit_index >= 0) goto scan_unit;
  return;
}

/* Trigger the War of Succession: transfer the weakest AI European power's assets to the next weakest. */
/* @casm-func addr=0x0D38 seg=0x0000 size=762 cc=far-caller save-regs=si locals="uint16_t visitor_segment, uint16_t visitor_offset, int16_t from_mask, int16_t to_nation, int16_t from_nation, int16_t tile_x, int16_t tile_y, int16_t index, uint8_t ranked_nations[4], int16_t scores[4], int16_t unit_index, uint16_t visibility_segment, uint16_t visibility_offset, int16_t to_mask" label=ovl_06_thunk_1364 */
void choose_independence_successor(void) {
  uint16_t visitor_segment;
  uint16_t visitor_offset;
  int16_t from_mask;
  int16_t to_nation;
  int16_t from_nation;
  int16_t tile_x;
  int16_t tile_y;
  int16_t index;
  uint8_t ranked_nations[4];
  int16_t scores[4];
  int16_t unit_index;
  uint16_t visibility_segment;
  uint16_t visibility_offset;
  int16_t to_mask;

  /* @casm branch=near */ if ((session_flags & MULTIPLAYER_SESSION) != 0) goto finish_successor;
  index = 0;
  do {
    {
      uint8_t idx_b = (uint8_t)index;
      int16_t si_i = index;
      ranked_nations[(uint16_t)si_i] = idx_b;
      int16_t score = (int16_t)(uint16_t)census_ship_count[(uint16_t)si_i];
      /* @casm loc=cx */ int16_t aux = score;
      score <<= 1;
      score += aux;
      aux = (int16_t)(uint16_t)census_owned_colonies[(uint16_t)si_i];
      aux <<= 1;
      score += aux;
      aux = (int16_t)(uint16_t)census_colonist_count[(uint16_t)si_i];
      score += aux;
      scores[(uint16_t)si_i] = score;
    }
    /* @casm form=inc */ ++index;
  } while (index < 4);
  ov06_sorted_insert_words(4, (int16_t far *)scores, (uint8_t far *)ranked_nations);
  {
    int16_t neg1 = -1;
    to_nation = neg1;
    from_nation = neg1;
  }
  index = 0;
  /* @casm branch=short pad=nop */ goto test_departing_nation;
inspect_departing_nation:
  if (index >= 4) goto start_successor_search;
  {
    int16_t si_i = index;
    if (ranked_nations[(uint16_t)si_i] >= EUROPEAN_NATION_COUNT) goto choose_departing_nation;
    int16_t n = (int16_t)(uint16_t)ranked_nations[(uint16_t)si_i];
    int16_t rec = n * PLAYER_STRIDE;
    /* @casm branch=short form=dir-rm */ if (player_control_at_offset[(uint16_t)rec] == 0) goto next_departing_nation;
  choose_departing_nation:
    from_nation = (int16_t)(uint16_t)ranked_nations[(uint16_t)si_i];
  }
next_departing_nation:
  /* @casm form=inc */ ++index;
test_departing_nation:
  if (from_nation < 0) goto inspect_departing_nation;
start_successor_search:
  index = 0;
  /* @casm branch=short pad=nop */ goto test_successor_nation;
inspect_successor_nation:
  if (index >= 4) goto announce_succession;
  {
    uint8_t from_b = (uint8_t)from_nation;
    int16_t si_i = index;
    /* @casm branch=short form=dir-rm */ if (ranked_nations[(uint16_t)si_i] == from_b) goto next_successor_nation;
    if (ranked_nations[(uint16_t)si_i] >= EUROPEAN_NATION_COUNT) goto choose_successor_nation;
    int16_t n = (int16_t)(uint16_t)ranked_nations[(uint16_t)si_i];
    int16_t rec = n * PLAYER_STRIDE;
    /* @casm branch=short form=dir-rm */ if (player_control_at_offset[(uint16_t)rec] == 0) goto next_successor_nation;
  choose_successor_nation:
    to_nation = (int16_t)(uint16_t)ranked_nations[(uint16_t)si_i];
  }
next_successor_nation:
  /* @casm form=inc */ ++index;
test_successor_nation:
  if (to_nation < 0) goto inspect_successor_nation;
announce_succession:
  ov06_set_music_track(3);
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 1, (uint16_t)from_nation);
  {
    int16_t rec = from_nation * PLAYER_STRIDE;
    rec += 0x5426;
    ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), (uint16_t)rec));
  }
  draw_related_18628(2, ov06_get_nation_adjective(to_nation));
  draw_related_18628(3, ov06_get_nation_adjective(from_nation));
  advance_turn_inner_18842(succession_dialog_key, 2);
  {
    uint32_t vis_ptr = ov06_screen_ptr_d_u32(0, 0);
    visibility_offset = (uint16_t)vis_ptr;
    visibility_segment = (uint16_t)(vis_ptr >> 16);
  }
  {
    uint32_t own_ptr = ov06_screen_ptr_c_u32(0, 0);
    visitor_offset = (uint16_t)own_ptr;
    visitor_segment = (uint16_t)(own_ptr >> 16);
  }
  {
    /* @casm loc=cl */ uint8_t sh = (uint8_t)from_nation;
    int16_t m = 16;
    m <<= sh;
    from_mask = m;
    /* @casm loc=cl */ uint8_t sh2 = (uint8_t)to_nation;
    m = 16;
    m <<= sh2;
    to_mask = m;
  }
  tile_y = 0;
  goto test_map_row;
next_map_column:
  /* @casm form=inc */ ++tile_x;
test_map_column:
  {
    int16_t mx = (int16_t)map_size_x;
    if (tile_x >= mx) goto next_map_row;
  }
  {
    uint16_t v_off = visibility_offset;
    dos_set_es(visibility_segment);
    int16_t vis_w = (int16_t)(uint16_t)dos_es_load8(v_off);
    if ((from_mask & vis_w) == 0) goto transfer_tile_visitor;
    uint8_t tm_b = (uint8_t)to_mask;
    dos_es_store8(v_off, dos_es_load8(v_off) | tm_b);
  }
transfer_tile_visitor:
  {
    uint16_t o_off = visitor_offset;
    dos_set_es(visitor_segment);
    uint8_t ob = dos_es_load8(o_off);
    ob >>= 4;
    int16_t ow = (int16_t)(/* @casm form=sub-zero */ (uint16_t)ob);
    if (ow != from_nation) goto advance_map_pointers;
    dos_es_store8(o_off, dos_es_load8(o_off) & 15);
    uint8_t tn_b = (uint8_t)to_nation;
    tn_b <<= 4;
    dos_es_store8(o_off, dos_es_load8(o_off) | tn_b);
  }
advance_map_pointers:
  /* @casm form=inc */ ++visibility_offset;
  /* @casm form=inc */ ++visitor_offset;
  /* @casm branch=short pad=nop */ goto next_map_column;
next_map_row:
  /* @casm form=inc */ ++tile_y;
test_map_row:
  {
    int16_t my = (int16_t)map_size_y;
    if (tile_y >= my) goto start_unit_transfer;
    tile_x = 0;
    goto test_map_column;
  }
start_unit_transfer:
  {
    int16_t u = unit_count;
    /* @casm form=dec */ --u;
    unit_index = u;
    /* @casm branch=short pad=nop */ goto test_transfer_units;
  }
transfer_unit:
  {
    uint8_t tn_b = (uint8_t)to_nation;
    int16_t u_off = unit_index * UNIT_STRIDE;
    unit_owner_at_offset[(uint16_t)u_off] = tn_b;
    ov06_set_tile_visitor_nibble(tile_x, tile_y, to_nation);
  }
previous_transfer_unit:
  /* @casm form=dec */ --unit_index;
test_transfer_units:
  if (unit_index >= 0) {
    {
      int16_t u_off = unit_index * UNIT_STRIDE;
      uint8_t owner_b = unit_owner_at_offset[(uint16_t)u_off];
      owner_b &= NATION_INDEX_MASK;
      if (owner_b != (uint8_t)from_nation) goto previous_transfer_unit;
    }
    {
      int16_t u_off = unit_index * UNIT_STRIDE;
      int16_t ux = (int16_t)(uint16_t)unit_x_at_offset[(uint16_t)u_off];
      tile_x = ux;
      /* @casm loc=cx */ int16_t uy = (int16_t)(uint16_t)unit_y_at_offset[(uint16_t)u_off];
      tile_y = uy;
      if (/* @casm form=or */ check_bounds_2d(ux, uy) != 0) goto transfer_unit;
      delete_unit_from_array(unit_index);
      /* @casm branch=short pad=nop */ goto previous_transfer_unit;
    }
  }
  {
    int16_t c = (int16_t)colony_count;
    /* @casm form=dec */ --c;
    index = c;
    /* @casm branch=short pad=nop */ goto test_transfer_colonies;
  }
transfer_colony:
  select_colony(index);
  {
    uint8_t fn_b = (uint8_t)from_nation;
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm branch=short form=dir-rm */ if (col->nation != fn_b) goto previous_transfer_colony;
    col->nation = (uint8_t)to_nation;
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    col->rebel_dividend_hi = zero;
    col->rebel_dividend_lo = zero;
    ov06_set_tile_visitor_nibble((int16_t)((uint16_t)col->x), (int16_t)((uint16_t)col->y), to_nation);
  }
previous_transfer_colony:
  /* @casm form=dec */ --index;
test_transfer_colonies:
  if (index >= 0) goto transfer_colony;
  index = 0;
  /* @casm branch=short pad=nop */ goto test_transfer_tribes;
  {
    int16_t ti;
  transfer_tribe:
    ov06_select_tribe(ti);
    {
      struct Ov06TribeView *tribe = ov06_current_tribe;
      int16_t own = (int16_t)(((uint16_t)(uint8_t)tribe->mission & 15U));
      if (own != from_nation) goto next_transfer_tribe;
      tribe->mission &= (int8_t)OWNER_VISIBILITY_MASK;
      uint8_t tn_b = (uint8_t)to_nation;
      tribe->mission |= (int8_t)tn_b;
    }
  next_transfer_tribe:
    /* @casm form=inc */ ++index;
  test_transfer_tribes:
    ti = index;
    if ((int16_t)tribe_count > ti) goto transfer_tribe;
  }
  ovl_08_thunk_1A74__far_191F_0A74(from_nation);
  ovl_08_thunk_1A74__far_191F_0A74(to_nation);
  Player[from_nation].control = 2;
  display_lookup_secondary_index = from_nation;
  ovl_21_thunk_0E1C(1);
finish_successor:
  return;
}

/* Remove non-royal units at `(tile_x, tile_y)` when the REF lands on an occupied tile. */
/* @casm-func addr=0x1032 seg=0x0000 size=216 cc=far-caller save-regs=di,si locals="int16_t unit_index" label=ovl_06_thunk_20A8 */
void seize_units_at_tile(int16_t tile_x, int16_t tile_y) {
  int16_t unit_index;
  {
    int16_t last_unit = unit_count;
    /* @casm form=dec */ --last_unit;
    unit_index = last_unit;
  }
  /* @casm branch=short pad=nop */ goto test_unit;
report_land_seizure:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(seizure_land_dialog_key, 1));
remove_seized_unit:
  delete_unit_from_array(unit_index);
next_unit:
  /* @casm form=dec */ --unit_index;
test_unit:
  /* @casm branch=near */ if (unit_index >= 0) {
    {
      uint8_t tx = (uint8_t)tile_x;
      /* @casm form=dir-rm */ if (Unit[unit_index].x != tx) goto next_unit;
      uint8_t ty = (uint8_t)tile_y;
      /* @casm form=dir-rm */ if (Unit[unit_index].y != ty) goto next_unit;
    }
    {
      int16_t unit_off = unit_index * UNIT_STRIDE;
      uint8_t owner = unit_owner_at_offset[(uint16_t)unit_off];
      owner &= NATION_INDEX_MASK;
      if (owner == royal_nation_low_byte) goto next_unit;
      unit_off = unit_index * UNIT_STRIDE;
      owner = unit_owner_at_offset[(uint16_t)unit_off];
      owner &= NATION_INDEX_MASK;
      if (owner >= EUROPEAN_NATION_COUNT) goto remove_seized_unit;
      {
        uint16_t owner_word = (uint16_t)owner;
        int16_t player_off = (int16_t)owner_word * PLAYER_STRIDE;
        /* @casm form=dir-rm */ if (player_control_at_offset[(uint16_t)player_off] != 0) goto remove_seized_unit;
      }
      {
        /* @casm loc=ax form=lea */ uint8_t *type_ptr_ax = &independence_unit_type_at_offset[(uint16_t)unit_off];
        uint8_t *type_ptr = type_ptr_ax;
        /* @casm loc=cx */ int16_t saved_unit_off_tmp = unit_off;
        int16_t type_off = (uint8_t)type_ptr[0];
        /* @casm loc=dx */ int16_t type_base = type_off;
        type_off <<= 1;
        type_off += type_base;
        type_off <<= 1;
        type_off += type_base;
        type_off <<= 1;
        {
          /* @casm loc=di */ uint8_t *saved_type_ptr = type_ptr;
          int16_t saved_unit_off = saved_unit_off_tmp;
          (/* @casm order=rtl */ draw_related_18628(0, *(uint16_t *)&unit_type_name_bytes[(uint16_t)type_off]));
          /* @casm branch=near */ if (/* @casm form=or */ (check_tile_is_ocean((uint16_t)unit_x_at_offset[(uint16_t)saved_unit_off], (uint16_t)unit_y_at_offset[(uint16_t)saved_unit_off])) == 0) goto report_land_seizure;
          /* @casm branch=near */ if (saved_type_ptr[0] < 13) goto remove_seized_unit;
          /* @casm branch=near */ if (saved_type_ptr[0] > 18) goto remove_seized_unit;
          (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(seizure_sea_dialog_key, 0));
          goto remove_seized_unit;
        }
      }
    }
  }
  return;
}

/* Set the Royal Expeditionary Force nation color to white (15). */
/* @casm-func addr=0x110A seg=0x0000 size=10 cc=far-caller no-prologue label=ovl_06_thunk_20D2 */
void set_independence_nation_color(void) {
  independence_nation_colors[display_lookup_secondary_index] = 15;
  return;
}

/* Restore default European nation colors. */
/* @casm-func addr=0x1114 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_06_thunk_20E0 pad-after=1 */
void reset_independence_nation_colors(void) {
  independence_nation_colors[0] = 12;
  independence_nation_colors[1] = 9;
  independence_nation_colors[2] = 14;
  independence_nation_colors[3] = 13;
  return;
}

/* Estimate the defensive strength of `ovl06_current_colony` against REF landings. */
/* @casm-func addr=0x112A seg=0x0000 size=155 cc=far-caller locals="int16_t unit_index, int16_t defense" label=ovl_06_thunk_20EE pad-after=1 */
int16_t colony_independence_defense(void) {
  int16_t unit_index;
  int16_t defense;
  int16_t working_value;
  uint8_t *colony = ov06_near_byte_ptr(current_colony_offset);
  /* @casm loc=cx */ int16_t divisor;
  uint16_t x;
  uint16_t y;
  /* @casm loc=cx */ int16_t auxiliary_value;
  int16_t unit_offset;
  working_value = *(int16_t *)(colony + 184);
  working_value += 50;
  divisor = 100;
  working_value = working_value / divisor;
  /* @casm form=inc */ ++working_value;
  defense = working_value;
  x = colony[0];
  y = colony[1];
  working_value = find_unit_at_tile(x, y);
  /* @casm branch=short pad=nop */ goto test_defender;
inspect_defender:
  unit_offset = unit_index * UNIT_STRIDE;
  if (independence_unit_type_at_offset[(uint16_t)unit_offset] >= 13) {
    if (independence_unit_type_at_offset[(uint16_t)unit_offset] <= 18) goto next_defender;
  }
  working_value = calc_unit_firepower(unit_index, 1);
  working_value >>= 4;
  defense += working_value;
next_defender:
  working_value = unit_index;
  working_value = get_unit_next_link(working_value);
test_defender:
  unit_index = working_value;
  if (/* @casm form=or */ working_value >= 0) goto inspect_defender;
  working_value = get_colony_flag_bit_cur(2);
  if (/* @casm form=or */ working_value != 0) {
    defense <<= 1;
    /* @casm branch=short pad=nop */ goto clamp_defense;
  }
  working_value = get_colony_flag_bit_cur(1);
  if (/* @casm form=or */ working_value == 0) goto clamp_defense;
  working_value = defense;
  auxiliary_value = working_value;
  working_value <<= 1;
  working_value += auxiliary_value;
  working_value >>= 1;
  defense = working_value;
clamp_defense:
  working_value = defense;
  if (working_value < 1) {
    working_value = 1;
  }
  return working_value;
}

/* Spawn a Tory uprising outside the most loyalist eligible colony of `nation`. */
/* @casm-func addr=0x11C6 seg=0x0000 size=732 cc=far-caller save-regs=si locals="int16_t vacant, int16_t best_colony, int16_t unrest_factor, int16_t spawned, int16_t adjacent, int16_t pass_spawned, int16_t tile_x, int16_t tile_y, int16_t unit_index, int16_t best_score, int16_t score, int16_t colony_index" label=ovl_06_thunk_2118 */
void process_tory_uprising(int16_t nation) {
  int16_t vacant;
  int16_t best_colony;
  int16_t unrest_factor;
  int16_t spawned;
  int16_t adjacent;
  int16_t pass_spawned;
  int16_t tile_x;
  int16_t tile_y;
  int16_t unit_index;
  int16_t best_score;
  /* @casm init=uninit */ int16_t score;
  int16_t colony_index;
  int16_t working_value;
  /* @casm loc=cx */ int16_t auxiliary_value;
  int16_t secondary_value;
  /* @casm loc=si */ int16_t table_offset;
  best_colony = -1;
  {
    int16_t max_roll = (int16_t)(uint16_t)difficulty;
    /* @casm form=inc */ ++max_roll;
    working_value = (int16_t)(/* @casm order=rtl */ random_in_range((best_score = 0), max_roll));
  }
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto finish_uprising;
  colony_index = 0;
  goto test_colonies;
scan_garrison:
  {
    uint16_t utype = (uint16_t)(Unit[unit_index]).type;
    working_value = (int16_t)utype;
    utype <<= 1;
    utype += (uint16_t)working_value;
    utype <<= 1;
    utype += (uint16_t)working_value;
    utype <<= 1;
    working_value = (int16_t)(uint16_t)unit_type_attack_at_offset[utype];
  }
  score -= working_value;
  working_value = (int16_t)get_unit_next_link(unit_index);
check_garrison_unit:
  unit_index = working_value;
  if (/* @casm form=or */ working_value >= 0) goto scan_garrison;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    vacant = zero;
    adjacent = zero;
  }
  goto test_adjacent;
check_adjacent_unit:
  {
    uint8_t owner = (Unit[working_value]).owner;
    owner &= NATION_INDEX_MASK;
    if (owner != royal_nation_low_byte) goto next_adjacent;
  }
  score = -1;
next_adjacent:
  /* @casm form=inc */ ++adjacent;
test_adjacent:
  if (adjacent < DIR_COUNT) {
    {
      int16_t dir = adjacent;
      int16_t dy = (int16_t)ov06_dir_dy[(uint16_t)dir];
      table_offset = (int16_t)current_colony_offset;
      {
        /* @casm loc=cl */ uint8_t col_x_byte;
        /* @casm loc=cl */ uint8_t col_y_byte;
        working_value = (int16_t)(/* @casm order=rtl */ check_tile_is_ocean(
          (tile_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + (int16_t)(/* @casm loc=cx form=reuse-zero */ (uint16_t)(col_x_byte = (ov06_near_colony_ptr(table_offset))->x))),
          (tile_y = dy + (int16_t)(/* @casm loc=cx */ (uint16_t)(col_y_byte = (ov06_near_colony_ptr(table_offset))->y)))
        ));
      }
    }
    if (/* @casm form=or */ working_value != 0) goto next_adjacent;
    working_value = (int16_t)get_tribe_at_tile(tile_x, tile_y);
    if (/* @casm form=or */ working_value >= 0) goto next_adjacent;
    working_value = (int16_t)find_or_report_unit_at_tile(tile_x, tile_y);
    unit_index = working_value;
    if (/* @casm form=or */ working_value >= 0) goto check_adjacent_unit;
    /* @casm form=inc */ ++vacant;
    goto next_adjacent;
  }
  if (vacant == 0) {
    score = -1;
  }
  working_value = score;
  if (best_score >= working_value) goto next_colony;
  best_score = working_value;
  working_value = colony_index;
  best_colony = working_value;
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colonies:
  working_value = (int16_t)colony_count;
  if (colony_index < working_value) {
    select_colony(colony_index);
    {
      uint8_t nation_byte = (uint8_t)nation;
      struct Ov06ColonyView *col = ov06_current_colony;
      /* @casm branch=short form=dir-rm */ if (col->nation != nation_byte) goto next_colony;
      if ((col->flags & 1) != 0) goto next_colony;
    }
    working_value = (int16_t)calc_colony_rebel_percent();
    working_value -= 100;
    working_value = -working_value;
    working_value <<= 1;
    unrest_factor = working_value;
    {
      struct Ov06ColonyView *col = ov06_current_colony;
      working_value = (int16_t)col->population;
      working_value = working_value * unrest_factor;
      auxiliary_value = 100;
      working_value = working_value / auxiliary_value;
      auxiliary_value = (int16_t)(uint16_t)difficulty;
      working_value += auxiliary_value;
      /* @casm form=inc */ ++working_value;
      score = working_value;
      working_value = (int16_t)find_or_report_unit_at_tile((uint16_t)col->x, (uint16_t)col->y);
    }
    /* @casm branch=near pad=nop */ goto check_garrison_unit;
  }
  /* @casm branch=near */ if (best_colony < 0) goto finish_uprising;
  select_colony(best_colony);
  ov06_current_colony->flags |= 1;
  spawned = 0;
  goto check_more_uprising;
start_uprising_pass:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    pass_spawned = zero;
    adjacent = zero;
  }
  /* @casm branch=near pad=nop */ goto test_uprising_score;
check_uprising_adjacent:
  /* @casm branch=near */ if (adjacent >= DIR_COUNT) goto check_pass_spawned;
  {
    int16_t dir = adjacent;
    int16_t dy = (int16_t)ov06_dir_dy[(uint16_t)dir];
    table_offset = (int16_t)current_colony_offset;
    {
      /* @casm loc=cl */ uint8_t col_x_byte;
      /* @casm loc=cl */ uint8_t col_y_byte;
      working_value = (int16_t)(/* @casm order=rtl */ check_tile_is_ocean(
        (tile_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + (int16_t)(/* @casm loc=cx form=reuse-zero */ (uint16_t)(col_x_byte = (ov06_near_colony_ptr(table_offset))->x))),
        (tile_y = dy + (int16_t)(/* @casm loc=cx */ (uint16_t)(col_y_byte = (ov06_near_colony_ptr(table_offset))->y)))
      ));
    }
  }
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto next_uprising_adjacent;
  working_value = (int16_t)get_tribe_at_tile(tile_x, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ working_value >= 0) goto next_uprising_adjacent;
  working_value = (int16_t)get_colony_owner_at_tile(tile_x, tile_y);
  unit_index = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    working_value = (int16_t)(int8_t)royal_nation_low_byte;
    if (unit_index != working_value) goto next_uprising_adjacent;
  }
  working_value = (int16_t)create_unit(1, display_lookup_secondary_index, tile_x, tile_y);
  unit_index = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    auxiliary_value = 1;
    spawned = auxiliary_value;
    pass_spawned = auxiliary_value;
    if (((uint8_t)score & 1) != 0) {
      auxiliary_value = (int16_t)(uint16_t)difficulty;
      /* @casm form=inc */ ++auxiliary_value;
      working_value = (int16_t)random_in_range(0, auxiliary_value);
      if (/* @casm form=or */ working_value != 0) {
        Unit[unit_index].profession = 21;
      }
    }
    working_value = score;
    auxiliary_value = 3;
    secondary_value = working_value % auxiliary_value;
    if (/* @casm form=or */ secondary_value == 0) {
      working_value = (int16_t)(uint16_t)difficulty;
      /* @casm form=inc */ ++working_value;
      working_value = (int16_t)random_in_range(secondary_value, working_value);
      if (/* @casm form=or */ working_value != 0) {
        Unit[unit_index].type = 4;
      }
    }
  }
  /* @casm form=dec */ --score;
next_uprising_adjacent:
  /* @casm form=inc */ ++adjacent;
test_uprising_score:
  /* @casm branch=near */ if (score > 0) goto check_uprising_adjacent;
check_pass_spawned:
  if (pass_spawned != 0) goto check_more_uprising;
  score = 0;
check_more_uprising:
  /* @casm branch=near */ if (score > 0) goto start_uprising_pass;
  if (spawned == 0) {
    ov06_current_colony->flags &= 254;
    /* @casm pad=nop2 */ return;
  }
  {
    struct Ov06ColonyView *col = ov06_current_colony;
    call_draw_self_rect((int16_t)((uint16_t)col->x), (int16_t)((uint16_t)col->y));
  }
  working_value = (int16_t)current_colony_offset;
  /* @casm form=inc */ ++working_value;
  /* @casm form=inc */ ++working_value;
  ovl_23_thunk_0416(0, (uint8_t far *)dos_make_far_ptr(dos_get_ds(), (uint16_t)working_value));
  turn_overlay_status_text(DIALOG_TORY_UPRISING, 1);
finish_uprising:
  return;
}

/* Select a coastal target colony and land a wave of the Royal Expeditionary Force. */
/* @casm-func addr=0x14A2 seg=0x0000 size=1902 cc=far-caller save-regs=si locals="int16_t total_force, int16_t nearby_x, int16_t discard_force, int16_t unit_type, int16_t cavalry, int16_t landing_x, int16_t nearby_y, int16_t tile_x, int16_t scan_enemy, int16_t access, int16_t landing_y, int16_t tile_y, int16_t retry, int16_t island, int16_t found_enemy, int16_t adjacent, int16_t weakest, int16_t neighbor_island, int16_t nearby, int16_t candidate_count, int16_t landed, int16_t artillery, int16_t defense, int16_t score_x, int16_t priority, int16_t score_y, int16_t candidate_index, uint8_t candidates[10], int16_t attempt, int16_t unrest, int16_t rank, int16_t occupied, int16_t unit_index, int16_t priorities[10], int16_t enemy_strength, int16_t category, int16_t support_limit, int16_t best_access, int16_t colony_index, int16_t defenses[10], int16_t desired, int16_t distance_y, int16_t distance_x" label=ovl_06_thunk_20FC */
void land_royal_expeditionary_force(int16_t nation) {
  int16_t total_force;
  int16_t nearby_x;
  int16_t discard_force;
  int16_t unit_type;
  int16_t cavalry;
  /* @casm init=uninit */ int16_t landing_x;
  int16_t nearby_y;
  int16_t tile_x;
  int16_t scan_enemy;
  int16_t access;
  /* @casm init=uninit */ int16_t landing_y;
  int16_t tile_y;
  int16_t retry;
  int16_t island;
  int16_t found_enemy;
  int16_t adjacent;
  int16_t weakest;
  int16_t neighbor_island;
  int16_t nearby;
  int16_t candidate_count;
  int16_t landed;
  int16_t artillery;
  /* @casm init=uninit */ int16_t defense;
  int16_t score_x;
  int16_t priority;
  int16_t score_y;
  int16_t candidate_index;
  uint8_t candidates[10];
  int16_t attempt;
  int16_t unrest;
  /* @casm init=uninit */ int16_t rank;
  int16_t occupied;
  /* @casm init=uninit */ int16_t unit_index;
  int16_t priorities[10];
  int16_t enemy_strength;
  int16_t category;
  int16_t support_limit;
  int16_t best_access;
  int16_t colony_index;
  int16_t defenses[10];
  /* @casm init=uninit */ int16_t desired;
  int16_t distance_y;
  int16_t distance_x;

  discard_force = 0;
  if (royal_force_counts[FORCE_WARSHIPS] == 0) goto restore_ship;
  {
    int16_t total = (int16_t)royal_force_counts[FORCE_REGULARS];
    total += (int16_t)royal_force_counts[FORCE_DRAGOONS];
    total += (int16_t)royal_force_counts[FORCE_ARTILLERY];
    total += (int16_t)royal_force_counts[FORCE_WARSHIPS];
    total_force = total;
    if (total > 4) {
      if (total != (int16_t)royal_force_counts[FORCE_WARSHIPS]) goto check_only_warships;
    }
    discard_force = 1;
  check_only_warships:
    /* @casm branch=near form=dir-rm */ if ((int16_t)royal_force_counts[FORCE_WARSHIPS] == total) goto check_discard_force;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    candidate_count = zero;
    colony_index = zero;
    goto test_target_colonies;
  }
restore_ship:
  {
    int16_t rec = display_lookup_secondary_index * 19;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
    if (ov06_nation_ship_flag_at_offset[(uint16_t)rec] != 0) {
      int16_t rem_land = (int16_t)royal_force_counts[FORCE_REGULARS]
                       + (int16_t)royal_force_counts[FORCE_DRAGOONS]
                       + (int16_t)royal_force_counts[FORCE_ARTILLERY];
      int16_t ref_land_on_map = 0;
      int16_t ui;
      if (rem_land <= 0) goto check_discard_force;
      for (ui = 0; ui < (int16_t)unit_count; ++ui) {
        int16_t uo = ui * UNIT_STRIDE;
        uint8_t ut;
        if ((uint8_t)(unit_owner_at_offset[(uint16_t)uo] & NATION_INDEX_MASK) != royal_nation_low_byte) continue;
        ut = independence_unit_type_at_offset[(uint16_t)uo];
        if (ut != 6 && ut != 8 && ut != 11) continue;
        if (check_tile_is_ocean((uint16_t)unit_x_at_offset[(uint16_t)uo],
                                (uint16_t)unit_y_at_offset[(uint16_t)uo]) != 0) continue;
        ref_land_on_map = 1;
        break;
      }
      if (ref_land_on_map != 0) goto check_discard_force;
    }
    ++royal_force_counts[FORCE_WARSHIPS];
    goto check_discard_force;
#else
    /* @casm branch=near */ if (ov06_nation_ship_flag_at_offset[(uint16_t)rec] != 0) goto check_discard_force;
    /* @casm form=inc */ ++royal_force_counts[FORCE_WARSHIPS];
    goto check_discard_force;
#endif
  }
next_target_colony:
  /* @casm form=inc */ ++colony_index;
test_target_colonies:
  {
    int16_t col_i = colony_index;
    /* @casm branch=near */ if ((int16_t)colony_count <= col_i) goto sort_target_colonies;
    select_colony(col_i);
  }
  {
    uint8_t nat_b = (uint8_t)nation;
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm branch=short form=dir-rm */ if (col->nation != nat_b) goto next_target_colony;
    if ((col->flags & 0x40) == 0) goto next_target_colony;
    if (candidate_count >= 10) goto next_target_colony;
  }
  {
    int16_t rebel = (int16_t)calc_colony_rebel_percent();
    rebel -= 100;
    rebel = -rebel;
    unrest = rebel;
    struct Ov06ColonyView *col = ov06_current_colony;
    int16_t pop = (int16_t)col->population;
    /* @casm loc=cx */ int16_t factor = unrest;
    factor += 25;
    pop *= factor;
    priority = pop;
    int16_t found_u = find_or_report_unit_at_tile((uint16_t)col->x, (uint16_t)col->y);
    unit_index = found_u;
    int16_t cap = (int16_t)(/* @casm order=rtl */ get_unit_type_capability(found_u, 10));
    cap = cap * -75;
    priority += cap;
  }
  {
    int16_t prio = priority;
    if (prio < unrest) {
      prio = unrest;
    }
    priority = prio;
    /* @casm loc=si */ int16_t cnt = candidate_count;
    priorities[(uint16_t)cnt] = prio;
  }
  {
    uint8_t col_b = (uint8_t)colony_index;
    int16_t cnt = candidate_count;
    candidates[(uint16_t)cnt] = col_b;
    /* @casm form=inc */ ++candidate_count;
    /* @casm branch=near pad=nop */ goto next_target_colony;
  }
sort_target_colonies:
  if (candidate_count != 0) {
    ov06_sorted_insert_words((uint16_t)candidate_count, (int16_t far *)priorities, (uint8_t far *)candidates);
  }
  candidate_index = 0;
  goto test_defense_candidates;
next_defense_neighbor:
  /* @casm form=inc */ ++adjacent;
test_defense_neighbors:
  /* @casm branch=near */ if (adjacent >= DIR_COUNT) goto next_defense_candidate;
  {
    int16_t dir = adjacent;
    int16_t dy = (int16_t)ov06_dir_dy[(uint16_t)dir];
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm loc=cl */ uint8_t col_y_b;
    /* @casm loc=cl */ uint8_t col_x_b;
    if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_is_ocean((score_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + (int16_t)(/* @casm loc=cx form=reuse-zero */ (uint16_t)(col_x_b = col->x))), (score_y = dy + (int16_t)(/* @casm loc=cx */ (uint16_t)(col_y_b = col->y))))) != 0) goto next_defense_neighbor;
  }
  {
    int16_t u_off = unit_index * UNIT_STRIDE;
    uint8_t owner_b = unit_owner_at_offset[(uint16_t)u_off];
    owner_b &= NATION_INDEX_MASK;
    if (owner_b != royal_nation_low_byte) goto next_defense_neighbor;
  }
  {
    int16_t u = (int16_t)find_or_report_unit_at_tile(score_x, score_y);
  inspect_neighbor_unit:
    unit_index = u;
    if (/* @casm form=or */ u < 0) goto next_defense_neighbor;
    /* @casm loc=si */ int16_t ci = candidate_index;
    if (defenses[(uint16_t)ci] <= 0) goto next_defense_neighbor;
    int16_t u_off = u * UNIT_STRIDE;
    int16_t ut = (int16_t)(uint16_t)independence_unit_type_at_offset[(uint16_t)u_off];
    int16_t ut_copy = ut;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    if (unit_type_attack_at_offset[(uint16_t)ut] != 0) {
      /* @casm form=dec */ --defenses[(uint16_t)ci];
    }
    u = (int16_t)get_unit_next_link(unit_index);
    goto inspect_neighbor_unit;
  }
next_defense_candidate:
  /* @casm form=inc */ ++candidate_index;
test_defense_candidates:
  {
    int16_t ci = candidate_index;
    if (candidate_count <= ci) goto start_target_selection;
    int16_t si_ci = ci;
    /* @casm loc=cl */ uint8_t col_b = candidates[(uint16_t)si_ci];
    /* @casm loc=cx */ int16_t col_i = (int16_t)(uint16_t)col_b;
    colony_index = col_i;
    select_colony(col_i);
    int16_t def_val = colony_independence_defense_veneer();
    defenses[(uint16_t)si_ci] = def_val;
    adjacent = 0;
    /* @casm branch=near pad=nop */ goto test_defense_neighbors;
  }
start_target_selection:
  retry = 1;
  attempt = 0;
  goto test_target_attempts;
next_target_attempt:
  /* @casm form=inc */ ++attempt;
test_target_attempts:
  /* @casm branch=near */ if (retry == 0) goto finalize_target_force;
  /* @casm branch=near */ if (attempt >= 3) goto finalize_target_force;
  rank = 0;
select_ranked_target:
  {
    int16_t cnt = candidate_count;
    if (rank >= cnt) goto next_target_attempt;
    if (retry == 0) goto next_target_attempt;
    retry = 0;
    int16_t idx = cnt;
    idx -= rank;
#ifdef __CASM__
    int16_t col_i = (int16_t)(uint16_t)(candidates - 1)[(uint16_t)idx];
    colony_index = col_i;
    select_colony(col_i);
    int16_t def_v = (defenses - 1)[(uint16_t)idx];
#else
    int16_t col_i = (int16_t)(uint16_t)candidates[(uint16_t)(idx - 1)];
    colony_index = col_i;
    select_colony(col_i);
    int16_t def_v = defenses[(uint16_t)(idx - 1)];
#endif
    defense = def_v;
    if (def_v < 1) {
      def_v = 1;
    }
    desired = def_v;
    def_v >>= 3;
    if (def_v < 1) {
      def_v = 1;
    }
    support_limit = def_v;
  }
  {
    int16_t support = (int16_t)royal_force_counts[FORCE_DRAGOONS];
    support += (int16_t)royal_force_counts[FORCE_ARTILLERY];
    if (support > (int16_t)royal_force_counts[FORCE_REGULARS]) goto limit_support_units;
    support_limit = 1;
  }
limit_support_units:
  {
    int16_t v = (int16_t)royal_force_counts[FORCE_DRAGOONS];
    if (v > support_limit) {
      v = support_limit;
    }
    cavalry = v;
    v = (int16_t)royal_force_counts[FORCE_ARTILLERY];
    if (v > support_limit) {
      v = support_limit;
    }
    artillery = v;
  }
  if (attempt != 0) {
    {
      int16_t cap = (int16_t)(uint16_t)independence_landing_capacity;
      if (cap > desired) {
        cap = desired;
      }
      desired = cap;
    }
  }
  /* @casm branch=near */ if (attempt >= 2) goto select_ranked_target;
  {
    int16_t avail = (int16_t)royal_force_counts[FORCE_REGULARS];
    avail += cavalry;
    avail += artillery;
    /* @casm branch=near */ if (avail >= desired) goto select_ranked_target;
    /* @casm form=inc */ ++rank;
    retry = 1;
    /* @casm branch=near pad=nop */ goto select_ranked_target;
  }
finalize_target_force:
  {
    int16_t cap = (int16_t)(uint16_t)independence_landing_capacity;
    if (cap > desired) {
      cap = desired;
    }
    desired = cap;
  }
  {
    int16_t cnt = candidate_count;
    /* @casm branch=near */ if (rank >= cnt) goto check_discard_force;
  }
  island = (int16_t)(find_colony_at_tile((int16_t)((uint16_t)ov06_current_colony->x), (int16_t)((uint16_t)ov06_current_colony->y)));
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    best_access = zero;
    adjacent = zero;
    goto test_landing_neighbors;
  }
inspect_landing_neighbor:
  {
    int16_t dir = adjacent;
    int16_t dy_val = (int16_t)ov06_dir_dy[(uint16_t)dir];
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm loc=cl */ uint8_t col_y_b = col->y;
    dy_val += (int16_t)(/* @casm loc=cx */ (uint16_t)col_y_b);
    tile_y = dy_val;
    access = 0;
    /* @casm loc=cl */ uint8_t col_x_b;
    /* @casm branch=near */ if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_is_ocean((tile_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + (int16_t)(/* @casm loc=cx form=reuse-zero */ (uint16_t)(col_x_b = col->x))), dy_val)) == 0) goto next_landing_neighbor;
  }
#if !defined(COL_PATCH_ALL) && !defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  {
    uint8_t nib = ov06_screen_read_c_nibble(tile_x, tile_y);
    /* @casm form=dec */ --nib;
    /* @casm branch=near */ if (nib != 0) goto next_landing_neighbor;
  }
#endif
  nearby = 0;
inspect_coastal_access:
  {
    int16_t ndir = nearby;
    if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_is_ocean((nearby_x = (int16_t)ov06_dir_dx[(uint16_t)ndir] + tile_x), (nearby_y = (int16_t)ov06_dir_dy[(uint16_t)ndir] + tile_y))) != 0) goto next_coastal_access;
    if ((int16_t)find_colony_at_tile(nearby_x, nearby_y) != island) goto next_coastal_access;
    if (/* @casm form=or */ (int16_t)get_tribe_at_tile(nearby_x, nearby_y) >= 0) goto next_coastal_access;
    /* @casm form=inc */ ++access;
  }
next_coastal_access:
  /* @casm form=inc */ ++nearby;
  if (nearby < DIR_COUNT) goto inspect_coastal_access;
  if (access == 0) goto next_landing_neighbor;
  {
    int16_t u = (int16_t)find_or_report_unit_at_tile(tile_x, tile_y);
    unit_index = u;
    if (/* @casm form=or */ u < 0) goto evaluate_landing_access;
    int16_t u_off = u * UNIT_STRIDE;
    uint8_t owner_b = unit_owner_at_offset[(uint16_t)u_off];
    owner_b &= NATION_INDEX_MASK;
    if (owner_b == royal_nation_low_byte) goto evaluate_landing_access;
  inspect_ship_stack:
    {
      int16_t u_off2 = unit_index * UNIT_STRIDE;
      if (independence_unit_type_at_offset[(uint16_t)u_off2] != UNIT_TYPE_MAN_O_WAR) goto next_ship_in_stack;
      access = 1;
    }
  next_ship_in_stack:
    u = (int16_t)get_unit_next_link(unit_index);
    unit_index = u;
    if (/* @casm form=or */ u >= 0) goto inspect_ship_stack;
  }
evaluate_landing_access:
  if (access < 0) goto next_landing_neighbor;
  {
    int16_t acc = access;
    if (best_access >= acc) goto next_landing_neighbor;
    best_access = acc;
    landing_x = tile_x;
    landing_y = tile_y;
  }
next_landing_neighbor:
  /* @casm form=inc */ ++adjacent;
test_landing_neighbors:
  /* @casm branch=near */ if (adjacent < DIR_COUNT) goto inspect_landing_neighbor;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  if (best_access <= 0) {
    if (++rank < candidate_count) {
      select_colony((int16_t)(uint16_t)candidates[rank]);
      island = (int16_t)(find_colony_at_tile((int16_t)((uint16_t)ov06_current_colony->x),
                                             (int16_t)((uint16_t)ov06_current_colony->y)));
      best_access = 0;
      adjacent = 0;
      goto test_landing_neighbors;
    }
    discard_force = 1;
    goto check_discard_force;
  }
  seize_units_at_tile_veneer(landing_x, landing_y);
  {
    int16_t u = (int16_t)create_unit(UNIT_TYPE_MAN_O_WAR, display_lookup_secondary_index, landing_x, landing_y);
    unit_index = u;
    if (u < 0) goto check_discard_force;
    --royal_force_counts[FORCE_WARSHIPS];
    set_unit_field1_hi(u, nation);
  }
#else
  /* @casm branch=near */ if (best_access <= 0) goto check_discard_force;
  seize_units_at_tile_veneer(landing_x, landing_y);
  /* @casm form=dec */ --royal_force_counts[FORCE_WARSHIPS];
  {
    int16_t u = (int16_t)create_unit(UNIT_TYPE_MAN_O_WAR, display_lookup_secondary_index, landing_x, landing_y);
    unit_index = u;
    /* @casm branch=near */ if (/* @casm form=or */ u < 0) goto check_discard_force;
    set_unit_field1_hi(u, nation);
  }
#endif
  update_viewport_position(landing_x, landing_y, 0);
  ov06_set_music_track(3);
  {
    uint16_t name_off = current_colony_offset;
    /* @casm form=inc */ ++name_off;
    /* @casm form=inc */ ++name_off;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), name_off));
  }
  advance_turn_inner_18842(invasion_dialog_key, 1);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    discard_force = zero;
    artillery = zero;
    cavalry = zero;
  }
  {
    int16_t sup = defense;
    sup >>= 3;
    if (sup < 1) {
      sup = 1;
    }
    support_limit = sup;
    if ((int16_t)royal_force_counts[FORCE_REGULARS] < 2) goto check_support_balance;
    if (sup > 2) {
      sup = 2;
    }
    support_limit = sup;
  }
check_support_balance:
  {
    int16_t sup = (int16_t)royal_force_counts[FORCE_DRAGOONS];
    sup += (int16_t)royal_force_counts[FORCE_ARTILLERY];
    if (sup > (int16_t)royal_force_counts[FORCE_REGULARS]) goto check_minimum_landing;
    support_limit = 1;
  }
check_minimum_landing:
  {
    int16_t des = desired;
    if (des < 3) {
      des = 3;
    }
    desired = des;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    found_enemy = zero;
    scan_enemy = zero;
    goto reset_weakest_strength;
  }
start_landing_pass:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    landed = zero;
    adjacent = zero;
    goto test_landing_tiles;
  }
  {
    struct Ov06ColonyView *col_dist;
    int16_t dx_v;
  compute_reverse_x_distance:
    {
      dx_v = tile_x;
      /* @casm loc=cx */ int16_t cx_col = (int16_t)(uint16_t)col_dist->x;
      dx_v -= cx_col;
      /* @casm form=not-inc */ dx_v = -dx_v;
    }
  check_x_distance:
    if (dx_v <= 1) goto compute_y_distance;
  next_landing_tile:
    /* @casm form=inc */ ++adjacent;
  test_landing_tiles:
    /* @casm branch=near */ if (adjacent >= DIR_COUNT) goto finish_landing_pass;
    {
      int16_t dir = adjacent;
      if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_is_ocean((tile_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + landing_x), (tile_y = (int16_t)ov06_dir_dy[(uint16_t)dir] + landing_y))) != 0) goto next_landing_tile;
      if (/* @casm form=or */ (int16_t)get_tribe_at_tile(tile_x, tile_y) >= 0) goto next_landing_tile;
    }
    col_dist = ov06_current_colony;
    {
      dx_v = (int16_t)(uint16_t)col_dist->x;
      dx_v -= tile_x;
      dx_v = -dx_v;
      distance_x = dx_v;
      if (/* @casm form=or */ dx_v <= 0) goto compute_reverse_x_distance;
      /* @casm branch=short pad=nop */ goto check_x_distance;
    }
  compute_y_distance:
    {
      int16_t dy_v = (int16_t)(uint16_t)col_dist->y;
      dy_v -= tile_y;
      dy_v = -dy_v;
      distance_y = dy_v;
      if (/* @casm form=or */ dy_v <= 0) {
        dy_v = tile_y;
        /* @casm loc=cx */ int16_t cy_col = (int16_t)(uint16_t)col_dist->y;
        dy_v -= cy_col;
        /* @casm form=not-inc */ dy_v = -dy_v;
      }
      /* @casm branch=near */ if (dy_v > 1) goto next_landing_tile;
    }
  }
  {
    int16_t isl = (int16_t)find_colony_at_tile(tile_x, tile_y);
    neighbor_island = isl;
    /* @casm branch=near */ if (isl != island) goto next_landing_tile;
    /* @casm branch=near */ if (desired <= 0) goto next_landing_tile;
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    category = zero;
    occupied = zero;
  }
  if (ov06_read_visitor_nibble_hi(tile_x, tile_y) != royal_nation_low_byte) {
    {
      int16_t found_u = find_or_report_unit_at_tile(tile_x, tile_y);
      unit_index = found_u;
      enemy_strength = (int16_t)(/* @casm order=rtl */ get_unit_type_capability(found_u, 2));
    }
    if (scan_enemy == 0) {
      {
        int16_t wk = weakest;
        /* @casm branch=near */ if (enemy_strength >= wk) goto next_landing_tile;
        found_enemy = 1;
        weakest = enemy_strength;
        /* @casm branch=near pad=nop */ goto next_landing_tile;
      }
    }
    {
      int16_t wk = weakest;
      /* @casm branch=near */ if (enemy_strength > wk) goto next_landing_tile;
      occupied = 1;
      goto check_unit_availability;
    }
  }
  {
    int16_t cav = cavalry;
    if (support_limit <= cav) goto consider_artillery;
    if (royal_force_counts[FORCE_DRAGOONS] == 0) goto consider_artillery;
    /* @casm form=inc */ ++cavalry;
    category = 1;
    /* @casm branch=short pad=nop */ goto check_unit_availability;
  }
consider_artillery:
  {
    int16_t art = artillery;
    if (support_limit <= art) goto check_unit_availability;
    if (royal_force_counts[FORCE_ARTILLERY] == 0) goto check_unit_availability;
    /* @casm form=inc */ ++artillery;
    category = 3;
  }
check_unit_availability:
  {
    /* @casm loc=bx */ int16_t cat = category;
    /* @casm branch=near */ if (royal_force_counts[(uint16_t)cat] <= 0) goto next_landing_tile;
  }
  {
    int16_t ut = independence_class_value_veneer(category, display_lookup_secondary_index);
    unit_type = ut;
    int16_t u = (int16_t)create_unit(ut, display_lookup_secondary_index, -2, -2);
    unit_index = u;
    if (/* @casm form=or */ u >= 0) goto prepare_landed_unit;
    desired = 0;
  finish_landing_pass:
    /* @casm branch=near */ if (landed != 0) goto reset_enemy_search;
    if (found_enemy != 0) {
      /* @casm branch=near */ if (scan_enemy == 0) goto target_weakest_enemy;
    }
    desired = 0;
    goto test_remaining_force;
  prepare_landed_unit:
    update_unit_field_02(u);
  }
  set_unit_field1_hi(unit_index, nation);
  animate_unit_movement(unit_index, 192, -1, landing_x, landing_y, tile_x, tile_y);
  if (occupied != 0) {
    seize_units_at_tile_veneer(tile_x, tile_y);
    {
      int16_t off_x = -2;
      int16_t off_y = off_x;
      unit_index = (int16_t)find_or_report_unit_at_tile(off_x, off_y);
    }
  }
  move_and_continue_unit(unit_index, tile_x, tile_y);
  (/* @casm order=rtl */ set_active_unit_inner_18BAA(/* @casm form=dec */ (/* @casm form=dec */ (int16_t)(uint16_t)ov06_current_colony->x - 1) - 1, /* @casm form=dec */ (/* @casm form=dec */ (int16_t)(uint16_t)ov06_current_colony->y - 1) - 1, 5, 5, 1));
  {
    /* @casm loc=bx */ int16_t cat = category;
    /* @casm form=dec */ --royal_force_counts[(uint16_t)cat];
  }
  /* @casm form=dec */ --desired;
  landed = 1;
  /* @casm branch=near pad=nop */ goto next_landing_tile;
target_weakest_enemy:
  scan_enemy = 1;
  /* @casm branch=short pad=nop */ goto test_remaining_force;
reset_enemy_search:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    scan_enemy = zero;
    found_enemy = zero;
  }
reset_weakest_strength:
  weakest = 99;
test_remaining_force:
  /* @casm branch=near */ if (desired != 0) goto start_landing_pass;
check_discard_force:
  if (discard_force != 0) {
    category = 0;
    do {
      {
        /* @casm loc=bx */ int16_t cat = category;
        royal_force_counts[(uint16_t)cat] = 0;
      }
      /* @casm form=inc */ ++category;
    } while (category < 4);
  }
  return;
}

/* Land a wave of Foreign Intervention forces or purchased Mercenaries at a rebel port. */
/* @casm-func addr=0x1C10 seg=0x0000 size=1080 cc=far-caller save-regs=si locals="int16_t owner, int16_t nearby_x, int16_t amount, int16_t unit_type, int16_t landing_x, int16_t nearby_y, int16_t sea_x, int16_t score, int16_t landing_y, int16_t sea_y, int16_t total_population, int16_t success, int16_t transport, int16_t island, int16_t adjacent, int16_t nearby, int16_t candidate_count, int16_t index, uint8_t candidates[10], int16_t weight, int16_t unit_index, int16_t populations[10], int16_t limits[4], int16_t category, int16_t best_score, int16_t colony_index, int16_t nation" label=ovl_06_thunk_210A */
void land_foreign_intervention(int16_t mercenary) {
  int16_t owner;
  int16_t nearby_x;
  int16_t amount;
  int16_t unit_type;
  /* @casm init=uninit */ int16_t landing_x;
  int16_t nearby_y;
  int16_t sea_x;
  int16_t score;
  /* @casm init=uninit */ int16_t landing_y;
  int16_t sea_y;
  int16_t total_population;
  int16_t success;
  int16_t transport;
  int16_t island;
  int16_t adjacent;
  int16_t nearby;
  int16_t candidate_count;
  int16_t index;
  uint8_t candidates[10];
  int16_t weight;
  int16_t unit_index;
  int16_t populations[10];
  int16_t limits[4];
  int16_t category;
  int16_t best_score;
  int16_t colony_index;
  int16_t nation;
  int16_t working_value;
  int16_t table_offset;
  working_value = display_lookup_primary_index;
  nation = working_value;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    candidate_count = zero;
    total_population = zero;
    colony_index = zero;
  }
  goto test_colonies;
scan_colony:
  select_colony(working_value);
  {
    uint8_t nation_byte = (uint8_t)nation;
    struct Ov06ColonyView *col = ov06_current_colony;
    /* @casm branch=short form=dir-rm */ if (col->nation != nation_byte) goto next_colony;
    if ((col->flags & 64) == 0) goto next_colony;
    if (candidate_count >= 10) goto next_colony;
    working_value = (int16_t)col->population;
  }
  table_offset = candidate_count;
  table_offset <<= 1;
  *(int16_t *)((uint8_t *)populations + (uint16_t)table_offset) = working_value;
  total_population += working_value;
  {
    uint8_t col_byte = (uint8_t)colony_index;
    table_offset = candidate_count;
    candidates[(uint16_t)table_offset] = col_byte;
  }
  /* @casm form=inc */ ++candidate_count;
next_colony:
  /* @casm form=inc */ ++colony_index;
test_colonies:
  working_value = colony_index;
  if ((int16_t)colony_count > working_value) goto scan_colony;
  /* @casm branch=near */ if (candidate_count == 0) goto return_intervention;
  working_value = (int16_t)random_in_range(1, total_population);
  weight = working_value;
  colony_index = -1;
  index = 0;
  /* @casm branch=short pad=nop */ goto test_selected_colony;
pick_colony_loop:
  working_value = candidate_count;
  if (index >= working_value) goto check_selected_colony;
  table_offset = index;
  table_offset <<= 1;
  working_value = *(int16_t *)((uint8_t *)populations + (uint16_t)table_offset);
  weight -= working_value;
  /* @casm branch=short form=cmp-zero */ if (weight <= 0) {
    table_offset = index;
    working_value = (int16_t)(uint16_t)candidates[(uint16_t)table_offset];
    colony_index = working_value;
  }
  /* @casm form=inc */ ++index;
test_selected_colony:
  if (colony_index < 0) goto pick_colony_loop;
check_selected_colony:
  /* @casm branch=near */ if (colony_index < 0) goto return_intervention;
  select_colony(colony_index);
  {
    struct Ov06ColonyView *col = ov06_current_colony;
    working_value = (int16_t)(find_colony_at_tile((int16_t)((uint16_t)col->x), (int16_t)((uint16_t)col->y)));
  }
  island = working_value;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    best_score = zero;
    adjacent = zero;
  }
  goto test_adjacent;
scan_adjacent:
  {
    int16_t dir = adjacent;
    int16_t sy = (int16_t)ov06_dir_dy[(uint16_t)dir];
    table_offset = (int16_t)current_colony_offset;
    {
      /* @casm loc=cx */ uint16_t col_y = (uint16_t)(ov06_near_colony_ptr(table_offset))->y;
      sy += (int16_t)col_y;
      sea_y = sy;
      score = 1;
      {
        /* @casm loc=cl */ uint8_t col_x_byte;
        working_value = (int16_t)(/* @casm order=rtl */ check_tile_is_ocean(
          (sea_x = (int16_t)ov06_dir_dx[(uint16_t)dir] + (int16_t)(/* @casm loc=cx form=reuse-zero */ (uint16_t)(col_x_byte = (ov06_near_colony_ptr(table_offset))->x))),
          sy
        ));
      }
    }
  }
  /* @casm branch=near */ if (/* @casm form=or */ working_value == 0) goto next_adjacent;
  {
    uint8_t nib = ov06_screen_read_c_nibble(sea_x, sea_y);
    /* @casm form=dec */ --nib;
    /* @casm branch=near */ if (nib != 0) goto next_adjacent;
  }
  working_value = (int16_t)find_or_report_unit_at_tile(sea_x, sea_y);
  unit_index = working_value;
  if (/* @casm form=or */ working_value < 0) goto check_sea_score;
  {
    uint8_t unit_owner = (Unit[working_value]).owner;
    unit_owner &= NATION_INDEX_MASK;
    if (unit_owner != royal_nation_low_byte) goto check_sea_score;
  }
  do {
    if (Unit[unit_index].type == 18) {
      score -= 999;
    }
    working_value = (int16_t)get_unit_next_link(unit_index);
    unit_index = working_value;
  } while (/* @casm form=or */ working_value >= 0);
check_sea_score:
  /* @casm branch=near */ if (score < 0) goto next_adjacent;
  working_value = (int16_t)get_colony_owner_at_tile(sea_x, sea_y);
  owner = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    if (working_value != nation) goto next_adjacent;
  }
  nearby = 0;
scan_nearby:
  {
    int16_t ndir = nearby;
    working_value = (int16_t)(/* @casm order=rtl */ check_tile_is_ocean(
      (nearby_x = (int16_t)ov06_dir_dx[(uint16_t)ndir] + sea_x),
      (nearby_y = (int16_t)ov06_dir_dy[(uint16_t)ndir] + sea_y)
    ));
  }
  if (/* @casm form=or */ working_value == 0) {
    working_value = (int16_t)find_colony_at_tile(nearby_x, nearby_y);
    if (working_value == island) {
      working_value = (int16_t)get_tribe_at_tile(nearby_x, nearby_y);
      if (/* @casm form=or */ working_value < 0) {
        /* @casm form=inc */ ++score;
      }
    }
  }
  /* @casm form=inc */ ++nearby;
  if (nearby < DIR_COUNT) goto scan_nearby;
  working_value = score;
  if (best_score >= working_value) goto next_adjacent;
  best_score = working_value;
  working_value = sea_x;
  landing_x = working_value;
  working_value = sea_y;
  landing_y = working_value;
next_adjacent:
  /* @casm form=inc */ ++adjacent;
test_adjacent:
  /* @casm branch=near */ if (adjacent < DIR_COUNT) goto scan_adjacent;
  /* @casm branch=near */ if (best_score <= 0) goto return_intervention;
  if (mercenary == 0) {
    /* @casm form=dec */ --foreign_force_counts[FORCE_WARSHIPS];
  }
  working_value = (int16_t)create_unit(18, nation, landing_x, landing_y);
  unit_index = working_value;
  transport = working_value;
  /* @casm branch=near */ if (/* @casm form=or */ working_value < 0) goto return_intervention;
  set_unit_field1_hi(working_value, nation);
  update_viewport_position(landing_x, landing_y, 0);
  working_value = (int16_t)current_colony_offset;
  /* @casm form=inc */ ++working_value;
  /* @casm form=inc */ ++working_value;
  ovl_23_thunk_0416(0, (uint8_t far *)dos_make_far_ptr(dos_get_ds(), (uint16_t)working_value));
  if (mercenary == 0) {
    set_word_009A(3);
    working_value = (int16_t)get_type_value_b_cached(independence_ally);
    turn_overlay_set_nation_palette(1, working_value);
    decode_sound_flags(63);
    (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_INTERVENE, 1));
    /* @casm branch=short pad=nop2 */ goto setup_limits;
  }
  working_value = (int16_t)get_type_value_b_cached(mercenary_nation);
  turn_overlay_set_nation_palette(1, working_value);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_MERCS, 1));
setup_limits:
  success = 1;
  limits[0] = 6;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    limits[1] = zero;
    limits[3] = zero;
    /* @casm branch=short form=dir-rm */ if ((int16_t)foreign_force_counts[FORCE_DRAGOONS] == zero) goto check_foreign_artillery;
  }
  working_value = (int16_t)foreign_force_counts[FORCE_DRAGOONS];
  if (working_value > 2) {
    working_value = 2;
  }
  limits[1] = working_value;
check_foreign_artillery:
  if (foreign_force_counts[FORCE_ARTILLERY] != 0) {
    working_value = (int16_t)foreign_force_counts[FORCE_ARTILLERY];
    if (working_value > 2) {
      working_value = 2;
    }
    limits[3] = working_value;
  }
  working_value = limits[1];
  working_value += limits[3];
  limits[0] -= working_value;
  category = 0;
  goto test_category;
deploy_unit:
  Unit[working_value].profession = 21;
  set_unit_field1_hi(unit_index, nation);
  {
    struct Ov06ColonyView *col = ov06_current_colony;
    animate_unit_movement(unit_index, 192, -1, landing_x, landing_y, (int16_t)((uint16_t)col->x), (int16_t)((uint16_t)col->y));
  }
  {
    struct Ov06ColonyView *col = ov06_current_colony;
    move_and_continue_unit(unit_index, (int16_t)((uint16_t)col->x), (int16_t)((uint16_t)col->y));
  }
  (/* @casm order=rtl */ set_active_unit_inner_18BAA(
    (/* @casm form=dec */ (/* @casm form=dec */ (int16_t)(uint16_t)ov06_current_colony->x - 1) - 1),
    (/* @casm form=dec */ (/* @casm form=dec */ (int16_t)(uint16_t)ov06_current_colony->y - 1) - 1),
    5, 5, 1
  ));
  if (mercenary == 0) {
    {
      int16_t cat_off = category;
      cat_off <<= 1;
      /* @casm form=dec */ --(*(int16_t *)((uint8_t *)foreign_force_counts + (uint16_t)cat_off));
    }
  }
  /* @casm form=inc */ ++index;
test_unit_in_category:
  working_value = amount;
  if (index >= working_value) goto next_category;
  working_value = (int16_t)create_unit(unit_type, nation, -2, -2);
  unit_index = working_value;
  /* @casm branch=near */ if (/* @casm form=or */ working_value >= 0) goto deploy_unit;
  success = 0;
next_category:
  /* @casm form=inc */ ++category;
test_category:
  if ((success != 0) && (category <= 3)) {
    if (category == 2) goto next_category;
    table_offset = category;
    table_offset <<= 1;
    working_value = *(int16_t *)((uint8_t *)limits + (uint16_t)table_offset);
    if (working_value > *(int16_t *)((uint8_t *)foreign_force_counts + (uint16_t)table_offset)) {
      working_value = *(int16_t *)((uint8_t *)foreign_force_counts + (uint16_t)table_offset);
    }
    amount = working_value;
    working_value = (int16_t)(independence_class_value_veneer(category, nation));
    unit_type = working_value;
    if (mercenary != 0) {
      working_value = *(int16_t *)((uint8_t *)mercenary_force_counts + (uint16_t)table_offset);
      amount = working_value;
    }
    index = 0;
    /* @casm branch=short pad=nop */ goto test_unit_in_category;
  }
  if (mercenary == 0) goto return_intervention;
  if (transport < 0) goto return_intervention;
  delete_unit_from_array(transport);
return_intervention:
  return;
}

/* Announce that a foreign European power has entered the War of Independence. */
/* @casm-func addr=0x2048 seg=0x0000 size=225 cc=far-caller locals="int16_t largest_colony, int16_t largest_population, int16_t colony_index" label=ovl_06_thunk_1348 pad-after=1 */
void announce_foreign_intervention(void) {
  int16_t largest_colony;
  int16_t largest_population;
  int16_t colony_index;
  largest_population = -1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    largest_colony = zero;
    colony_index = zero;
  }
  /* @casm branch=short pad=nop */ goto test_colony;

scan_colony:
  select_colony(colony_index);
  {
    uint8_t target_nation = (uint8_t)display_lookup_primary_index;
    /* @casm branch=short form=dir-rm */ if (current_colony->nation != target_nation) goto next_colony;
  }
  if (((colony_array[colony_index]).production_bonus_flags & 64) == 0) goto next_colony;
  {
    int8_t best_pop = (int8_t)largest_population;
    if (current_colony->population <= best_pop) goto next_colony;
  }
  largest_population = current_colony->population;
  largest_colony = colony_index;

next_colony:
  /* @casm form=inc */ ++colony_index;

test_colony:
  {
    int16_t total = (int16_t)colony_count;
    if (colony_index < total) goto scan_colony;
  }
  set_music_track_with_notify(3);
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 1, independence_ally);
  ovl_23_thunk_1AC8__far_191F_0AC8(1, 0, display_lookup_primary_index);
  draw_display_viewport_inner_18612(ovl06_game_dialog_str, intervention_section_str, independence_ally);
  ovl_23_thunk_0416(2, (uint8_t far *)ovl06_intervention_buf);
  {
    int16_t name_off = largest_colony * COLONY_STRIDE;
    name_off += 23880;
    ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), (uint16_t)name_off));
  }
  turn_overlay_set_nation_palette(4, (int16_t)get_type_value_b_cached(independence_ally));
  turn_overlay_status_text(DIALOG_INTERVENTION_ANNOUNCE, 1);
  game_options_low |= INDEPENDENCE_INTERVENTION;
  return;
}

/* Display the Declaration of Independence parchment and animate the player's signature. */
/* @casm-func addr=0x212A seg=0x0000 size=1051 cc=far-caller save-regs=si locals="uint8_t glyph_table_index, int16_t advance, uint8_t signature[80], int16_t finished, int16_t drop, uint16_t glyph_segment, uint16_t glyph_offset, uint8_t upper_key[80], uint8_t frame_reserved_AC[4], uint8_t lower_handles[104], int16_t glyph_index, uint8_t lower_used[26], uint8_t *letter_ptr, int32_t start_time, uint32_t seal_handle, uint8_t upper_handles[104], uint8_t lower_key[80], int32_t cur_time, int16_t glyph_x, uint8_t palette[768], int16_t glyph_y, uint8_t upper_used[26], int16_t input_ready, int16_t first_letter, int16_t frame_count" label=ovl_06_thunk_209A pad-after=1 */
void display_declaration_document(void) {
  uint8_t glyph_table_index;
  int16_t advance;
  uint8_t signature[80];
  int16_t finished;
  int16_t drop;
  uint16_t glyph_segment;
  uint16_t glyph_offset;
  uint8_t upper_key[80];
  uint8_t frame_reserved_AC[4];
  uint8_t lower_handles[104];
  int16_t glyph_index;
  uint8_t lower_used[26];
  uint8_t *letter_ptr;
  int32_t start_time;
  uint32_t seal_handle;
  uint8_t upper_handles[104];
  uint8_t lower_key[80];
  int32_t cur_time;
  int16_t glyph_x;
  uint8_t palette[768];
  int16_t glyph_y;
  uint8_t upper_used[26];
  int16_t input_ready;
  int16_t first_letter;
  /* @casm init=uninit */ int16_t frame_count;

  /* @casm branch=near */ if (/* @casm form=or */ ov06_load_image(declaration_bkgd_name, ov06_artwork.height, ov06_artwork.stride, ov06_artwork.offset, ov06_artwork.segment, 0, (uint8_t far *)palette) != 0) goto finish_document;
  clear_screen_and_set_viewport();
  independence_display_mode = 0;
  upload_full_vga_palette((uint8_t far *)palette);
  ov06_blit_rect(0, 0, VGA_SCREEN_WIDTH, VGA_SCREEN_HEIGHT, ov06_screen.height, ov06_screen.stride, ov06_screen.offset, ov06_screen.segment, ov06_artwork.height, ov06_artwork.stride, ov06_artwork.offset, ov06_artwork.segment);
  ov06_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  ovl_27_thunk_1FDE__far_191F_0FDE();
  {
    int16_t name_off = (int16_t)display_lookup_primary_index * PLAYER_STRIDE;
    name_off += 0x540e;
    crt_strcpy(signature, ov06_near_byte_ptr(name_off));
  }
  ov06_crt_strlwr(signature);
  crt_memset_and_labs(upper_used, 0, 26);
  crt_memset_and_labs(lower_used, 0, 26);
  first_letter = 1;
  letter_ptr = signature;
  goto test_signature_letter;
reset_first_letter:
  first_letter = 1;
next_signature_letter:
  /* @casm form=inc */ ++letter_ptr;
test_signature_letter:
  {
    uint8_t *p = letter_ptr;
    if (*p == 0) goto start_glyph_scan;
    int16_t ch = (int16_t)(int8_t)*p;
    if ((independence_character_class[(uint16_t)ch] & 3) == 0) goto reset_first_letter;
    if ((first_letter != 0) && ((independence_character_class[(uint16_t)ch] & 2) != 0)) {
      *p -= 32;
    }
    first_letter = 0;
    goto next_signature_letter;
  }
start_glyph_scan:
  letter_ptr = signature;
  /* @casm branch=short pad=nop */ goto test_glyph_letter;
mark_lowercase_glyph:
  {
    uint8_t *p = letter_ptr;
    uint8_t c = *p;
    c -= 97;
    glyph_table_index = c;
    int16_t idx = (int16_t)(int8_t)c;
    lower_used[(uint16_t)idx] = 1;
  }
next_glyph_letter:
  /* @casm form=inc */ ++letter_ptr;
test_glyph_letter:
  {
    uint8_t *p = letter_ptr;
    if (*p == 0) goto prepare_glyph_resources;
    uint8_t c = *p;
    /* @casm loc=cl form=wide-copy */ uint8_t c_copy = c;
    int16_t ch_idx = (int16_t)(int8_t)c;
    if ((independence_character_class[(uint16_t)ch_idx] & 3) == 0) goto next_glyph_letter;
    if ((independence_character_class[(uint16_t)ch_idx] & 1) == 0) goto mark_lowercase_glyph;
    uint8_t uc = c_copy;
    uc -= 65;
    glyph_table_index = uc;
    int16_t idx = (int16_t)(int8_t)uc;
    upper_used[(uint16_t)idx] = 1;
    goto next_glyph_letter;
  }
prepare_glyph_resources:
  crt_strcpy(upper_key, declaration_upper_resource_key);
  crt_strcpy(lower_key, declaration_lower_resource_key);
  glyph_index = 0;
load_letter_glyphs:
  {
    uint8_t gi_b = (uint8_t)glyph_index;
    /* @casm loc=cl form=wide-copy */ uint8_t gi_c = gi_b;
    gi_b += 65;
    upper_key[7] = gi_b;
    gi_c += 97;
    lower_key[7] = gi_c;
  }
  {
    int16_t gi = glyph_index;
    if (upper_used[(uint16_t)gi] == 0) goto load_lowercase_glyph;
    uint8_t *kp = upper_key;
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    /* @casm wide=dx:ax */ uint32_t h = ov06_load_father_sprite(kp, mode);
    gi <<= 2;
    *(uint16_t *)&upper_handles[(uint16_t)gi] = (uint16_t)h;
    *(uint16_t *)&(upper_handles + 2)[(uint16_t)gi] = (uint16_t)(h >> 16);
    uint16_t h_hi = (uint16_t)(h >> 16);
    uint16_t h_lo = (uint16_t)h;
    h_hi |= h_lo;
    /* @casm branch=near */ if (h_hi == 0) goto restore_display;
  }
load_lowercase_glyph:
  {
    int16_t gi = glyph_index;
    if (lower_used[(uint16_t)gi] == 0) goto next_letter_glyph;
    uint8_t *kp = lower_key;
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    /* @casm wide=dx:ax */ uint32_t h = ov06_load_father_sprite(kp, mode);
    gi <<= 2;
    *(uint16_t *)&lower_handles[(uint16_t)gi] = (uint16_t)h;
    *(uint16_t *)&(lower_handles + 2)[(uint16_t)gi] = (uint16_t)(h >> 16);
    uint16_t h_hi = (uint16_t)(h >> 16);
    uint16_t h_lo = (uint16_t)h;
    h_hi |= h_lo;
    /* @casm branch=near */ if (h_hi == 0) goto restore_display;
  }
next_letter_glyph:
  /* @casm form=inc */ ++glyph_index;
  if (glyph_index < 26) goto load_letter_glyphs;
  {
    /* @casm loc=bx form=lea */ uint8_t *sp = declaration_seal_name;
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    /* @casm wide=dx:ax */ uint32_t h = ov06_load_father_sprite(sp, mode);
    seal_handle = h;
    uint16_t h_hi = (uint16_t)(h >> 16);
    uint16_t h_lo = (uint16_t)h;
    h_hi |= h_lo;
    /* @casm branch=near */ if (h_hi == 0) goto finish_document;
  }
  glyph_x = 126;
  glyph_y = 148;
  finished = 0;
  letter_ptr = signature;
  /* @casm branch=near pad=nop */ goto test_signature_finished;
  {
    uint8_t *cur_p;
  classify_signature_character:
    {
      int16_t ch_idx = (int16_t)(int8_t)*cur_p;
      if ((independence_character_class[(uint16_t)ch_idx] & 8) != 0) goto space_between_glyphs;
      if ((independence_character_class[(uint16_t)ch_idx] & 16) == 0) goto check_alphabetic_character;
    }
  space_between_glyphs:
    advance = 3;
    drop = -1;
    goto animate_selected_glyph;
  check_alphabetic_character:
    {
      int16_t ch_idx = (int16_t)(int8_t)*letter_ptr;
      if ((independence_character_class[(uint16_t)ch_idx] & 3) != 0) goto select_letter_glyph;
    }
  select_seal_glyph:
    {
      uint32_t s = seal_handle;
      glyph_offset = (uint16_t)s;
      glyph_segment = (uint16_t)(s >> 16);
      frame_count = 10;
      finished = 1;
      drop = -4;
      goto animate_selected_glyph;
    }
  select_letter_glyph:
    {
      int16_t ch_val = (int16_t)(int8_t)*letter_ptr;
      int16_t ch_idx = ch_val;
      if ((independence_character_class[(uint16_t)ch_idx] & 1) == 0) goto select_lowercase_glyph;
      int16_t si_ch = ch_val;
      uint32_t h = ((uint32_t *)upper_handles - 65)[(uint16_t)si_ch];
      glyph_offset = (uint16_t)h;
      glyph_segment = (uint16_t)(h >> 16);
      frame_count = 10;
      drop = -3;
      goto animate_selected_glyph;
    }
  select_lowercase_glyph:
    {
      int16_t si_ch = (int16_t)(int8_t)*letter_ptr;
      uint32_t h = ((uint32_t *)lower_handles - 97)[(uint16_t)si_ch];
      glyph_offset = (uint16_t)h;
      glyph_segment = (uint16_t)(h >> 16);
      frame_count = 7;
      drop = -2;
    }
  animate_selected_glyph:
    input_ready = 0;
    {
      uint16_t any = glyph_segment;
      any |= glyph_offset;
      /* @casm branch=near */ if (any == 0) goto advance_signature_position;
    }
    ov06_play_quill_sound();
    {
      uint16_t g_off = glyph_offset;
      dos_set_es(glyph_segment);
      int16_t adv = (int16_t)dos_es_load16((uint16_t)(g_off + 0x4a));
      advance = adv;
    }
    {
      int16_t cur_gi;
      glyph_index = 0;
      goto test_glyph_frames;
    draw_glyph_frame:
      ov06_draw_sprite_clipped(/* @casm form=inc */ (/* @casm form=inc */ cur_gi + 1) + 1, (/* @casm form=lea */ &ov06_screen), glyph_x, glyph_y, glyph_offset, glyph_segment);
      ov06_restore_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
      {
        /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
        independence_mouse_y = zero;
        independence_mouse_x = zero;
      }
      start_time = ov06_get_vsync_timer_count();
    poll_animation_input:
      {
        /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
        ov06_poll_mouse_input_state(mode);
      }
      if (independence_mouse_button != 0) {
        input_ready = 1;
      }
      if (/* @casm form=or */ keyboard_buffer_has_key() != 0) {
        read_key();
        input_ready = 1;
      }
      {
        int16_t wait_flag = (int16_t)((uint16_t)input_ready < 1U);
        /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
        ov06_wait_for_mouse_release(mode, wait_flag);
      }
      {
        int32_t now = ov06_get_vsync_timer_count();
        cur_time = now;
        now -= start_time;
        /* @casm branch=short form=or */ if (now >= 5L) goto next_glyph_frame;
        if (input_ready == 0) goto poll_animation_input;
      }
    next_glyph_frame:
      /* @casm form=inc */ ++glyph_index;
    test_glyph_frames:
      cur_gi = glyph_index;
      /* @casm branch=near */ if (frame_count > cur_gi) goto draw_glyph_frame;
    }
  advance_signature_position:
    glyph_x += advance;
    glyph_y += drop;
    /* @casm form=inc */ ++letter_ptr;
  test_signature_finished:
    if (finished != 0) goto restore_display;
    cur_p = letter_ptr;
    if (*cur_p == 0) goto restore_display;
    advance = 0;
    {
      /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
      glyph_segment = zero;
      glyph_offset = zero;
    }
    /* @casm branch=near */ if (glyph_x < 220) goto classify_signature_character;
    goto select_seal_glyph;
  }
restore_display:
  ovl_27_thunk_1AAC__far_191F_0AAC();
  wait_for_input_event();
  clear_screen_and_set_viewport();
  ov06_upload_palette_words(0xfc00, 0xa000);
  independence_display_mode = (int16_t)((((uint16_t)game_options_high << 8) & 0x0100U) < 1U);
  init_display_and_redraw();
finish_document:
  return;
}

/* Execute the Declaration of Independence: set war state, compute intervention forces, update map. */
/* @casm-func addr=0x2546 seg=0x0000 size=795 cc=far-caller save-regs=di,si locals="int16_t ally_strength, int16_t royal_clear_mask, int16_t royal_mask, int16_t unused_zero, int16_t tile_x, int16_t tile_y, int16_t index, uint8_t ranked_nations[4], int16_t scores[4], uint8_t frame_reserved_1A[768], int16_t unit_index, int16_t rebel_mask, uint16_t visibility_segment, uint16_t visibility_offset, int16_t nation" label=ovl_06_thunk_1356 pad-after=1 */
void declare_independence(void) {
  int16_t ally_strength;
  int16_t royal_clear_mask;
  int16_t royal_mask;
  int16_t unused_zero;
  int16_t tile_x;
  int16_t tile_y;
  int16_t index;
  uint8_t ranked_nations[4];
  int16_t scores[4];
  uint8_t frame_reserved_1A[768];
  int16_t unit_index;
  int16_t rebel_mask;
  uint16_t visibility_segment;
  uint16_t visibility_offset;
  int16_t nation;
  {
    int16_t cur_nation = (int16_t)display_lookup_primary_index;
    nation = cur_nation;
    advance_turn_inner_18772(cur_nation);
  }
  {
    /* @casm loc=ax */ int16_t yr = (int16_t)year;
    int16_t hundred = 100;
    /* @casm loc=dx */ int16_t rem = yr % hundred;
    /* @casm loc=dl */ uint8_t rem_b = (uint8_t)rem;
    declaration_year_remainder = rem_b;
    int16_t yr2 = (int16_t)year;
    int16_t cent = yr2 / hundred;
    declaration_year_century = (uint8_t)cent;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    unused_zero = zero;
    current_nation->liberty_bells_total = zero;
    if (display_lookup_secondary_index >= zero) goto show_declaration;
    choose_independence_successor_veneer();
  }
show_declaration:
  ov06_set_music_track(3);
  display_declaration_document_veneer();
  index = 0;
  do {
    {
      uint8_t idx_byte = (uint8_t)index;
      int16_t table_offset = index;
      ranked_nations[(uint16_t)table_offset] = idx_byte;
      int16_t score = (int16_t)(uint16_t)census_ship_count[(uint16_t)table_offset];
      /* @casm loc=cx */ int16_t aux = score;
      score <<= 1;
      score += aux;
      aux = (int16_t)(uint16_t)census_owned_colonies[(uint16_t)table_offset];
      aux <<= 1;
      score += aux;
      aux = (int16_t)(uint16_t)census_colonist_count[(uint16_t)table_offset];
      score += aux;
      scores[(uint16_t)table_offset] = score;
    }
    /* @casm form=inc */ ++index;
  } while (index < 4);
  ov06_sorted_insert_words(4, (int16_t far *)scores, (uint8_t far *)ranked_nations);
  {
    int16_t table_offset;
    mercenary_nation = -1;
    index = 0;
    /* @casm branch=short pad=nop */ goto test_intervention_nations;
  choose_mercenary_nation:
    {
      int16_t picked = (int16_t)(uint16_t)ranked_nations[(uint16_t)table_offset];
      mercenary_nation = picked;
    }
  next_intervention_nation:
    /* @casm form=inc */ ++index;
  test_intervention_nations:
    if (mercenary_nation >= 0) goto calculate_foreign_forces;
    if (index >= 4) goto calculate_foreign_forces;
    {
      uint8_t primary_byte = (uint8_t)display_lookup_primary_index;
      table_offset = index;
      /* @casm branch=short form=dir-rm */ if (ranked_nations[(uint16_t)table_offset] == primary_byte) goto next_intervention_nation;
      uint8_t color_byte = royal_nation_low_byte;
      /* @casm branch=short form=dir-rm */ if (ranked_nations[(uint16_t)table_offset] == color_byte) goto next_intervention_nation;
      if (independence_ally >= 0) goto choose_mercenary_nation;
      int16_t ally = (int16_t)(uint16_t)ranked_nations[(uint16_t)table_offset];
      independence_ally = ally;
      goto next_intervention_nation;
    }
  }
calculate_foreign_forces:
  {
    int16_t ally_rec = independence_ally * 19;
    int16_t working_value = (int16_t)(uint16_t)ov06_ally_navy_a_at_offset[(uint16_t)ally_rec];
    int16_t auxiliary_value = (int16_t)(uint16_t)ov06_ally_navy_b_at_offset[(uint16_t)ally_rec];
    working_value += auxiliary_value;
    ally_strength = working_value;
    auxiliary_value = (int16_t)((uint16_t)difficulty);
    /* @casm loc=bl */ uint8_t ten = 10;
    int16_t table_offset = independence_ally;
    int16_t secondary_value = working_value;
    working_value = (int16_t)((uint16_t)census_colonist_count[(uint16_t)table_offset] / (uint16_t)ten);
    working_value -= auxiliary_value;
    working_value += 8;
    foreign_force_counts[FORCE_REGULARS] = (uint16_t)working_value;
    auxiliary_value -= 4;
    auxiliary_value = -auxiliary_value;
    auxiliary_value >>= 1;
    int16_t record_offset = (int16_t)(uint16_t)census_active_attack_strength[(uint16_t)table_offset];
    /* @casm form=inc */ ++record_offset;
    record_offset >>= 4;
    record_offset += auxiliary_value;
    /* @casm form=inc */ ++record_offset;
    foreign_force_counts[FORCE_DRAGOONS] = (uint16_t)record_offset;
    int16_t saved_offset = census_total_attack_words[(uint16_t)table_offset];
    /* @casm form=inc */ ++saved_offset;
    saved_offset = (int16_t)((uint16_t)saved_offset >> 5);
    table_offset = auxiliary_value;
    auxiliary_value += saved_offset;
    auxiliary_value += 3;
    foreign_force_counts[FORCE_ARTILLERY] = (uint16_t)auxiliary_value;
    table_offset += secondary_value;
    table_offset += 3;
    foreign_force_counts[FORCE_WARSHIPS] = (uint16_t)table_offset;
    /* @casm form=inc */ ++working_value;
    {
      int32_t s = (int32_t)working_value;
      working_value = (int16_t)s;
      secondary_value = (int16_t)(s >> 16);
      working_value -= secondary_value;
      working_value >>= 1;
    }
    foreign_force_counts[FORCE_REGULARS] = (uint16_t)working_value;
    secondary_value = working_value;
    /* @casm form=lea */ working_value = record_offset + 1;
    record_offset = secondary_value;
    {
      int32_t s = (int32_t)working_value;
      working_value = (int16_t)s;
      secondary_value = (int16_t)(s >> 16);
      working_value -= secondary_value;
      working_value >>= 1;
    }
    foreign_force_counts[FORCE_DRAGOONS] = (uint16_t)working_value;
    secondary_value = working_value;
    working_value = auxiliary_value;
    /* @casm form=inc */ ++working_value;
    auxiliary_value = secondary_value;
    {
      int32_t s = (int32_t)working_value;
      working_value = (int16_t)s;
      secondary_value = (int16_t)(s >> 16);
      working_value -= secondary_value;
      working_value >>= 1;
    }
    foreign_force_counts[FORCE_ARTILLERY] = (uint16_t)working_value;
    secondary_value = working_value;
    /* @casm form=lea */ working_value = table_offset + 1;
    table_offset = secondary_value;
    {
      int32_t s = (int32_t)working_value;
      working_value = (int16_t)s;
      secondary_value = (int16_t)(s >> 16);
      working_value -= secondary_value;
      working_value >>= 1;
    }
    foreign_force_counts[FORCE_WARSHIPS] = (uint16_t)working_value;
    secondary_value = working_value;
    working_value <<= 1;
    saved_offset = working_value;
    if (working_value > table_offset) {
      working_value = table_offset;
    }
    foreign_force_counts[FORCE_ARTILLERY] = (uint16_t)working_value;
    if (saved_offset > auxiliary_value) {
      saved_offset = auxiliary_value;
    }
    foreign_force_counts[FORCE_DRAGOONS] = (uint16_t)saved_offset;
    working_value = secondary_value;
    secondary_value <<= 1;
    secondary_value += working_value;
    secondary_value <<= 1;
    secondary_value -= (int16_t)foreign_force_counts[FORCE_ARTILLERY];
    secondary_value -= saved_offset;
    if (secondary_value > record_offset) {
      secondary_value = record_offset;
    }
    foreign_force_counts[FORCE_REGULARS] = (uint16_t)secondary_value;
  }
  index = 0;
remove_other_nations:
  {
    int16_t n = index;
    /* @casm branch=short form=dir-rm */ if ((int16_t)display_lookup_primary_index == n) goto next_removed_nation;
    /* @casm branch=short form=dir-rm */ if (display_lookup_secondary_index == n) goto next_removed_nation;
    remove_defeated_nation_veneer(n);
  }
next_removed_nation:
  /* @casm form=inc */ ++index;
  if (index < 4) goto remove_other_nations;
  seize_offmap_units_veneer((int16_t)display_lookup_primary_index);
  reset_independence_nation_colors_veneer();
  game_options_low |= INDEPENDENCE_DECLARED;
  {
    uint32_t vis_ptr = ov06_screen_ptr_d_u32(0, 0);
    visibility_offset = (uint16_t)vis_ptr;
    visibility_segment = (uint16_t)(vis_ptr >> 16);
  }
  {
    /* @casm loc=cl */ uint8_t sh = (uint8_t)display_lookup_primary_index;
    int16_t m = 16;
    m <<= sh;
    rebel_mask = m;
    /* @casm loc=cl */ uint8_t sh2 = royal_nation_low_byte;
    m = 16;
    m <<= sh2;
    royal_mask = m;
    m = display_lookup_secondary_index;
    m = ~m;
    royal_clear_mask = m;
  }
  tile_y = 0;
  goto test_visibility_row;
next_visibility_column:
  /* @casm form=inc */ ++tile_x;
test_visibility_column:
  {
    int16_t x = tile_x;
    if ((int16_t)map_size_x <= x) goto next_visibility_row;
    uint8_t clear_b = (uint8_t)royal_clear_mask;
    uint16_t vis_off = visibility_offset;
    dos_set_es(visibility_segment);
    dos_es_store8(vis_off, dos_es_load8(vis_off) & clear_b);
    uint8_t cur_b = dos_es_load8(vis_off);
    /* @casm loc=cl form=wide-copy */ uint8_t saved_cl = cur_b;
    int16_t cur_w = (int16_t)(uint16_t)cur_b;
    if ((rebel_mask & cur_w) != 0) {
      saved_cl |= (uint8_t)royal_mask;
      dos_es_store8(vis_off, saved_cl);
    }
    /* @casm form=inc */ ++visibility_offset;
    /* @casm branch=short pad=nop */ goto next_visibility_column;
  }
next_visibility_row:
  /* @casm form=inc */ ++tile_y;
test_visibility_row:
  {
    int16_t y = tile_y;
    if ((int16_t)map_size_y <= y) goto set_revolution_flags;
    tile_x = 0;
    /* @casm branch=short pad=nop */ goto test_visibility_column;
  }
set_revolution_flags:
  Player[display_lookup_secondary_index].control = 1;
  colony_flag_or_set(nation, display_lookup_secondary_index, 34);
  colony_flag_and_clear(nation, display_lookup_secondary_index, 64);
  ovl_21_thunk_0E1C(1);
  {
    int16_t player_off = nation * PLAYER_STRIDE;
    player_off += 0x540e;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), (uint16_t)player_off));
  }
  advance_turn_inner_18842(independence_dialog_key, 1);
  {
    int16_t u = unit_count;
    /* @casm form=dec */ --u;
    unit_index = u;
    /* @casm branch=short pad=nop */ goto test_rebel_unit;
  }
scan_rebel_unit:
  {
    int16_t u_off = unit_index * UNIT_STRIDE;
    uint8_t owner_b = unit_owner_at_offset[(uint16_t)u_off];
    owner_b &= NATION_INDEX_MASK;
    if (owner_b != (uint8_t)nation) goto previous_rebel_unit;
    update_unit_field_02(unit_index);
  }
previous_rebel_unit:
  /* @casm form=dec */ --unit_index;
test_rebel_unit:
  if (unit_index >= 0) goto scan_rebel_unit;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    int16_t nat_off = nation * NATION_RECORD_STRIDE;
    *(int16_t *)&ov06_nation_field_16_bytes[(uint16_t)nat_off] = zero;
    int16_t ind_off = display_lookup_secondary_index * NATION_RECORD_STRIDE;
    *(int16_t *)&ov06_nation_field_16_bytes[(uint16_t)ind_off] = zero;
    nation_flags_at_offset[(uint16_t)ind_off] &= 0xfb;
  }
}

/* Accumulate royal expeditionary force buildup and add a unit when threshold is reached. */
/* @casm-func addr=0x2862 seg=0x0000 size=391 cc=far-caller save-regs=si locals="int16_t unit_type, int16_t budget, uint8_t frame_reserved_04[2], int16_t category" label=ovl_06_thunk_207E pad-after=1 */
void grow_royal_expeditionary_force(int16_t nation) {
  int16_t unit_type;
  int16_t budget;
  uint8_t frame_reserved_04[2];
  int16_t category;
  int16_t working_value;
  int16_t divisor;
  turn_overlay_nation_turn_handler(nation);
  /* @casm branch=near */ if ((game_options_low & INDEPENDENCE_DECLARED) != 0) goto finish_ref_growth;
  working_value = (uint8_t)difficulty;
  working_value <<= 3;
  working_value += 10;
  budget = working_value;
  if ((int16_t)year >= 1600) {
    working_value <<= 1;
    budget = working_value;
  }
  if ((int16_t)year >= 1700) {
    budget <<= 1;
  }
  if ((int16_t)year >= 1750) {
    budget <<= 1;
  }
  {
    int32_t delta = (int32_t)budget;
    struct Ov06NationRef *nat = ov06_current_nation_ref;
    nat->royal_tax_collected += delta;
    if (((struct Ov06NationRefWords *)nat)->royal_tax_collected_hi > 0) goto choose_force_category;
    /* @casm flags=reuse branch=near */ if (((struct Ov06NationRefWords *)nat)->royal_tax_collected_hi < 0) goto finish_ref_growth;
    /* @casm branch=near */ if (((struct Ov06NationRefWords *)nat)->royal_tax_collected_lo < 1800U) goto finish_ref_growth;
  }
choose_force_category:
  category = 0;
  working_value = (int16_t)royal_force_counts[FORCE_REGULARS];
  /* @casm form=inc */ ++working_value;
  /* @casm form=inc */ ++working_value;
  divisor = 3;
  working_value = working_value / divisor;
  if (working_value > (int16_t)royal_force_counts[FORCE_DRAGOONS]) {
    category = 1;
  }
  {
    int32_t signed_reg = (int32_t)(int16_t)royal_force_counts[FORCE_REGULARS];
    int16_t q = (int16_t)signed_reg;
    int16_t sign = (int16_t)(signed_reg >> 16);
    q ^= sign;
    q -= sign;
    q >>= 2;
    q ^= sign;
    q -= sign;
    if (q <= (int16_t)royal_force_counts[FORCE_ARTILLERY]) goto check_ship_ratio;
    category = divisor;
  }
check_ship_ratio:
  working_value = (int16_t)royal_force_counts[FORCE_REGULARS];
  working_value += (int16_t)royal_force_counts[FORCE_DRAGOONS];
  working_value += (int16_t)royal_force_counts[FORCE_ARTILLERY];
  working_value += 5;
  divisor = 10;
  working_value = working_value / divisor;
  if (working_value > (int16_t)royal_force_counts[FORCE_WARSHIPS]) {
    category = 2;
  }
  working_value = independence_class_value_veneer(category, display_lookup_secondary_index);
  unit_type = working_value;
  {
    /* @casm loc=bx */ int16_t cat_idx = category;
    /* @casm form=inc */ ++royal_force_counts[(uint16_t)cat_idx];
  }
  if ((game_options_low & INDEPENDENCE_DECLARED) == 0) {
    {
      int16_t type_off = unit_type;
      working_value = type_off;
      type_off <<= 1;
      type_off += working_value;
      type_off <<= 1;
      type_off += working_value;
      type_off <<= 1;
      (/* @casm order=rtl */ draw_related_18628(0, *(uint16_t *)&unit_type_name_bytes[(uint16_t)type_off]));
    }
    advance_turn_inner_18842(kingbuy_dialog_key, 1);
    {
      struct Ov06NationRef *nat = ov06_current_nation_ref;
      nat->royal_tax_collected -= 1800L;
      int16_t nat_idx = nation;
      working_value = (uint8_t)census_royal_credit[(uint16_t)nat_idx];
      nat->credit_0e += working_value;
    }
    /* @casm pad=nop */ return;
  }
  set_word_009A(3);
  {
    int16_t player_off = (int16_t)display_lookup_primary_index * PLAYER_STRIDE;
    ovl_23_thunk_0416(0, (uint8_t far *)&player_nation_name_at_offset[(uint16_t)player_off]);
  }
  {
    int16_t type_off = unit_type;
    working_value = type_off;
    type_off <<= 1;
    type_off += working_value;
    type_off <<= 1;
    type_off += working_value;
    type_off <<= 1;
    (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)&unit_type_name_bytes[(uint16_t)type_off]));
  }
  {
    int16_t pri_off = display_lookup_primary_index;
    pri_off <<= 1;
    (/* @casm order=rtl */ draw_related_18628(2, *(uint16_t *)&nation_king_title_bytes[(uint16_t)pri_off]));
  }
  advance_turn_inner_18842(kingmobilize_dialog_key, 1);
finish_ref_growth:
  return;
}

/* Upgrade veteran defenders in high-rebel-sentiment colonies into Continental troops. */
/* @casm-func addr=0x29EA seg=0x0000 size=343 cc=far-caller save-regs=si locals="int16_t remaining, uint8_t frame_reserved_02[2], int16_t percent, int16_t mobilized, int16_t unit_index, int16_t colony_index" label=ovl_06_thunk_20C4 pad-after=1 */
void mobilize_rebels(int16_t nation) {
  int16_t remaining;
  uint8_t frame_reserved_02[2];
  int16_t percent;
  int16_t mobilized;
  int16_t unit_index;
  int16_t colony_index;
  int16_t working_value;
  set_music_track_with_notify(3);
  colony_index = 0;
  /* @casm branch=near pad=nop */ goto test_colonies;
promote_dragoon:
  Unit[unit_index].type = 7;
count_mobilized_unit:
  /* @casm form=inc */ ++mobilized;
next_defending_unit:
  working_value = unit_index;
  working_value = get_unit_next_link(working_value);
test_defending_units:
  unit_index = working_value;
  if ((remaining > 0) && (/* @casm form=or */ working_value >= 0)) {
    {
      int16_t unit_off = working_value * UNIT_STRIDE;
      if (independence_unit_type_at_offset[(uint16_t)unit_off] != 1) {
        if (independence_unit_type_at_offset[(uint16_t)unit_off] != 4) goto next_defending_unit;
      }
      unit_off = working_value * UNIT_STRIDE;
      if (unit_profession_at_offset[(uint16_t)unit_off] != 21) goto next_defending_unit;
      /* @casm form=dec */ --remaining;
      {
        uint8_t *col_name = (uint8_t *)ov06_current_colony;
        /* @casm form=inc */ ++col_name;
        /* @casm form=inc */ ++col_name;
        int16_t saved_unit_off = unit_off;
        (/* @casm order=rtl */ ovl_23_thunk_0416(0, (uint8_t far *)col_name));
        {
          /* @casm loc=bl */ uint8_t ut = independence_unit_type_at_offset[(uint16_t)saved_unit_off];
          /* @casm loc=bx */ int16_t type_off = (uint16_t)ut;
          working_value = type_off;
          type_off <<= 1;
          type_off += working_value;
          type_off <<= 1;
          type_off += working_value;
          type_off <<= 1;
          (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)&unit_type_name_bytes[(uint16_t)type_off]));
        }
        if (independence_unit_type_at_offset[(uint16_t)saved_unit_off] != 1) goto promote_dragoon;
        independence_unit_type_at_offset[(uint16_t)saved_unit_off] = 9;
        goto count_mobilized_unit;
      }
    }
  }
  if (mobilized == 0) goto next_mobilized_colony;
  {
    struct Colony *col = current_colony;
    call_draw_self_rect((uint16_t)col->x, (uint16_t)col->y);
  }
  if (mobilized == 1) {
    (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(mobilize_dialog_key, 1));
  } else {
    report_tile_coordinate(0, (int32_t)mobilized);
    (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(mobilize2_dialog_key, 1));
  }
next_mobilized_colony:
  /* @casm form=inc */ ++colony_index;
test_colonies:
  working_value = colony_count;
  if (colony_index < working_value) {
    select_colony(colony_index);
    {
      uint8_t nation_byte = (uint8_t)nation;
      /* @casm form=dir-rm */ if (current_colony->nation != nation_byte) goto next_mobilized_colony;
    }
    working_value = calc_colony_rebel_percent();
    percent = working_value;
    if (working_value < 50) goto next_mobilized_colony;
    {
      struct Colony *col = current_colony;
      int8_t pop_byte = col->population;
      /* @casm loc=cl form=wide-copy */ int8_t pop_saved = pop_byte;
      working_value = pop_byte >> 1;
      /* @casm loc=si */ int16_t excess = percent;
      excess -= 50;
      int16_t half_pop_tmp = working_value;
      working_value = pop_saved;
      /* @casm loc=cx */ int16_t half_pop = half_pop_tmp;
      working_value = working_value * excess;
      excess = 50;
      working_value = working_value / excess;
      if (working_value > half_pop) working_value = half_pop;
      if (working_value < 1) working_value = 1;
      remaining = working_value;
      /* @casm form=sub-zero */ working_value = 0;
      mobilized = working_value;
      working_value = find_unit_at_tile((uint16_t)col->x, (uint16_t)col->y);
      goto test_defending_units;
    }
  }
  return;
}

/* Process per-turn War of Independence actions for royal or rebel nations. */
/* @casm-func addr=0x2B42 seg=0x0000 size=546 cc=far-caller save-regs=di,si locals="uint8_t description[80], int16_t dialog_choice, int16_t price, int16_t index, int16_t troops, int16_t has_artillery" label=ovl_06_thunk_2126 */
void process_independence_turn(int16_t nation) {
  uint8_t description[80];
  int16_t dialog_choice;
  int16_t price;
  int16_t index;
  int16_t troops;
  int16_t has_artillery;
  turn_overlay_nation_turn_handler(nation);
  {
    int16_t nat = nation;
    /* @casm branch=short form=dir-rm */ if (display_lookup_secondary_index != nat) goto check_rebel_turn;
    int16_t off = (int16_t)display_lookup_primary_index * NATION_RECORD_STRIDE;
    if ((nation_flags_at_offset[(uint16_t)off] & 8) != 0) {
      grow_royal_expeditionary_force_veneer(nat);
    }
    {
      int16_t art;
      if ((int16_t)royal_force_counts[FORCE_ARTILLERY] > 0) {
        art = 1;
        /* @casm branch=short pad=nop */ goto store_art;
      }
      /* @casm form=sub-zero */ art = 0;
store_art:
      has_artillery = art;
      int16_t drag;
      if ((int16_t)royal_force_counts[FORCE_DRAGOONS] > 0) {
        drag = 1;
        /* @casm branch=short pad=nop */ goto sum_troops;
      }
      /* @casm form=sub-zero */ drag = 0;
sum_troops:
      drag += has_artillery;
      drag += (int16_t)royal_force_counts[FORCE_REGULARS];
      troops = drag;
      if (/* @casm form=or */ drag == 0) goto run_uprising;
    }
    (/* @casm form=shared-call order=rtl */ land_royal_expeditionary_force_veneer((int16_t)display_lookup_primary_index));
    /* @casm branch=near pad=nop */ goto finish_turn;
run_uprising:
    (/* @casm form=shared-call order=rtl */ process_tory_uprising_veneer((int16_t)display_lookup_primary_index));
    /* @casm branch=near pad=nop */ goto finish_turn;
check_rebel_turn:
    if ((current_nation->flags & 8) != 0) goto check_intervention;
    mobilize_rebels_veneer(nat);
  }
  current_nation->flags |= 8;
  return;
check_intervention:
  if (((game_options_low & INDEPENDENCE_INTERVENTION) != 0) && (foreign_force_counts[FORCE_WARSHIPS] != 0)) {
    (/* @casm form=shared-call order=rtl */ land_foreign_intervention_veneer(0));
    /* @casm branch=near pad=nop */ goto finish_turn;
  }
  {
    int16_t roll = (int16_t)random_in_range(0, 2);
    /* @casm branch=near */ if (/* @casm form=or */ roll != 0) goto finish_turn;
    index = roll;
  }
clear_merc_loop:
  mercenary_force_counts[index] = 0;
  /* @casm form=inc */ ++index;
  if (index < 4) goto clear_merc_loop;
  {
    int16_t max_reg = (uint8_t)difficulty;
    max_reg -= 4;
    max_reg = -max_reg;
    max_reg >>= 1;
    /* @casm form=inc */ ++max_reg;
    /* @casm form=inc */ ++max_reg;
    mercenary_force_counts[FORCE_REGULARS] = (uint16_t)random_in_range(2, max_reg);
  }
  if (/* @casm form=or */ (int16_t)random_in_range(0, 1) != 0) {
    mercenary_force_counts[FORCE_DRAGOONS] = 1;
    goto calc_price;
  }
  mercenary_force_counts[FORCE_ARTILLERY] = 1;
calc_price:
  {
    int16_t rand_bonus = (int16_t)random_in_range(0, 6);
    /* @casm loc=cx */ int16_t base = (uint8_t)difficulty;
    base += 3;
    base <<= 1;
    base += rand_bonus;
    int16_t unit_price = base * 100;
    price = unit_price;
    int16_t weight_units = (int16_t)mercenary_force_counts[FORCE_ARTILLERY];
    weight_units += (int16_t)mercenary_force_counts[FORCE_DRAGOONS];
    weight_units <<= 1;
    weight_units += (int16_t)mercenary_force_counts[FORCE_REGULARS];
    weight_units *= price;
    price = weight_units;
  }
  description[0] = 0;
  append_int_to_buf((uint8_t far *)description, (int16_t)mercenary_force_counts[FORCE_REGULARS]);
  ovl_dispatch_50(description);
  independence_append_format(description, unit_type_regular_plural_format);
  if (mercenary_force_counts[FORCE_DRAGOONS] != 0) {
    ovl_dispatch_52(description);
    independence_append_format(description, unit_type_dragoon_plural_format);
  }
  if (mercenary_force_counts[FORCE_ARTILLERY] != 0) {
    ovl_dispatch_52(description);
    independence_append_format(description, unit_type_artillery_plural_format);
  }
  {
    int32_t cost_val = (int32_t)price;
    if (ov06_current_nation_ref->gold < cost_val) goto finish_turn;
    int32_t cost_saved = cost_val;
    (/* @casm order=rtl */ ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, mercenary_nation));
    advance_turn_inner_18B9E(0, cost_saved);
    ovl_23_thunk_0416(1, (uint8_t far *)description);
    int16_t choice = advance_turn_inner_18842(mercenaries_dialog_key, 1);
    dialog_choice = choice;
    if (choice != 2) goto finish_turn;
    ov06_current_nation_ref->gold -= cost_saved;
  }
  (/* @casm form=shared-call order=rtl */ land_foreign_intervention_veneer(1));
finish_turn:
  return;
}

/* Occasionally offer pre-war mercenaries from a European monarch during peacetime. */
/* @casm-func addr=0x2D64 seg=0x0000 size=479 cc=far-caller save-regs=di,si locals="uint8_t description[80], int16_t dialog_choice, int16_t price, int16_t index" label=ovl_06_thunk_0668 pad-after=1 */
void offer_prewar_mercenaries(void) {
  uint8_t description[80];
  int16_t dialog_choice;
  int16_t price;
  int16_t index;
  int16_t working_value;
  /* @casm branch=near */ if ((game_options_low & INDEPENDENCE_DECLARED) != 0) goto finish_offer;
  working_value = random_in_range(0, 20);
  /* @casm branch=near */ if (/* @casm form=or */ working_value != 0) goto finish_offer;
  working_value = random_in_range(working_value, 3);
  mercenary_nation = working_value;
  /* @casm form=dir-rm */ if (display_lookup_primary_index != working_value) {
    working_value = colony_flag_byte_get(working_value, (int16_t)display_lookup_primary_index);
    /* @casm branch=near */ if (((uint8_t)working_value & 64) == 0) goto finish_offer;
  }
  index = 0;
  do {
    {
      /* @casm loc=bx */ int16_t idx = index;
      mercenary_force_counts[(uint16_t)idx] = 0;
    }
    /* @casm form=inc */ ++index;
  } while (index < 4);
  working_value = random_in_range(1, 3);
  mercenary_force_counts[FORCE_REGULARS] = (uint16_t)working_value;
  working_value = random_in_range(0, 1);
  if (/* @casm form=or */ working_value != 0) {
    /* @casm form=inc */ ++mercenary_force_counts[FORCE_REGULARS];
    /* @casm branch=short pad=nop */ goto calculate_offer_price;
  }
  working_value = 1;
  mercenary_force_counts[FORCE_ARTILLERY] = (uint16_t)working_value;
  working_value = random_in_range(0, working_value);
  if (/* @casm form=or */ working_value != 0) goto calculate_offer_price;
  /* @casm form=inc */ ++mercenary_force_counts[FORCE_ARTILLERY];
calculate_offer_price:
  working_value = random_in_range(0, 6);
  {
    /* @casm loc=cx */ int16_t unit_price = (uint8_t)difficulty;
    unit_price += 4;
    unit_price <<= 1;
    unit_price += working_value;
    working_value = unit_price * 100;
  }
  price = working_value;
  working_value = (int16_t)mercenary_force_counts[FORCE_ARTILLERY];
  working_value += (int16_t)mercenary_force_counts[FORCE_DRAGOONS];
  working_value <<= 1;
  working_value += (int16_t)mercenary_force_counts[FORCE_REGULARS];
  working_value = working_value * price;
  price = working_value;
  description[0] = 0;
  append_int_to_buf((uint8_t far *)description, (int16_t)mercenary_force_counts[FORCE_REGULARS]);
  ovl_dispatch_50(description);
  independence_append_format(description, unit_type_prewar_regular_format);
  if (mercenary_force_counts[FORCE_DRAGOONS] != 0) {
    ovl_dispatch_52(description);
    independence_append_format(description, unit_type_dragoon_plural_format);
  }
  if (mercenary_force_counts[FORCE_ARTILLERY] != 0) {
    ovl_dispatch_52(description);
    if ((int16_t)mercenary_force_counts[FORCE_ARTILLERY] > 1) {
      append_int_to_buf((uint8_t far *)description, (int16_t)mercenary_force_counts[FORCE_ARTILLERY]);
      ovl_dispatch_50(description);
    }
    independence_append_format(description, unit_type_artillery_plural_format);
  }
  {
    int32_t cost32 = (int32_t)price;
    struct Ov06NationRefWords *nat_w = ov06_current_nation_words;
    if (nat_w->gold_hi < (int16_t)(cost32 >> 16)) goto finish_offer;
    /* @casm flags=reuse */ if (!(nat_w->gold_hi > (int16_t)(cost32 >> 16))) {
      if (nat_w->gold_lo < (uint16_t)cost32) goto finish_offer;
    }
    {
      int32_t saved_cost = cost32;
      (/* @casm order=rtl */ ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, (uint16_t)mercenary_nation));
      report_tile_coordinate(0, saved_cost);
      ovl_23_thunk_0416(1, (uint8_t far *)description);
      working_value = advance_turn_inner_18842(prewar_mercs_dialog_key, 1);
      dialog_choice = working_value;
      if (working_value != 2) goto finish_offer;
      ov06_current_nation_ref->gold -= saved_cost;
      land_foreign_intervention_veneer(1);
    }
  }
finish_offer:
  return;
}

/* Update a nation's rebel sentiment, trigger REF growth / War of Succession, or run war turn. */
/* @casm-func addr=0x2F44 seg=0x0000 size=319 cc=far-caller locals="int16_t is_current, uint8_t frame_reserved_02[10], int16_t percent, uint8_t frame_reserved_0E[4]" label=ovl_06_thunk_1A66 pad-after=1 */
void update_independence_sentiment(int16_t nation) {
  int16_t is_current;
  uint8_t frame_reserved_02[10];
  int16_t percent;
  uint8_t frame_reserved_0E[4];
  int16_t working_value = display_lookup_primary_index;
  /* @casm loc=cx */ int16_t divisor;
  if (nation != working_value) {
    if ((game_options_low & INDEPENDENCE_DECLARED) == 0) goto mark_not_current;
    working_value = display_lookup_secondary_index;
    if (nation != working_value) goto mark_not_current;
  }
  is_current = 1;
  goto check_war_state;
mark_not_current:
  is_current = 0;
check_war_state:
  if ((game_options_low & INDEPENDENCE_DECLARED) != 0) {
    /* @casm branch=near */ if (is_current == 0) goto finish_sentiment;
    (/* @casm form=keep-sp */ process_independence_turn_veneer(nation));
    /* @casm pad=nop */ return;
  }
  if (is_current != 0) {
    grow_royal_expeditionary_force_veneer(nation);
  }
  working_value = (int16_t)(nation_rebel_percent_veneer(nation));
  percent = working_value;
  {
    int16_t scaled_record_offset = nation * NATION_RECORD_STRIDE;
    nation_rebel_percent_at_offset[(uint16_t)scaled_record_offset] = (uint8_t)working_value;
  }
  /* @casm branch=near */ if (is_current == 0) goto finish_sentiment;
  working_value = percent;
  rebel_percent_global = working_value;
  if ((working_value >= 50) && (display_lookup_secondary_index < 0)) {
    choose_independence_successor_veneer();
  }
  {
    int16_t record_offset = nation;
    /* @casm branch=near */ if (census_colonist_count[(uint16_t)record_offset] < 4) goto finish_sentiment;
  }
  working_value = rebel_percent_global;
  divisor = 10;
  if (working_value / divisor > rebel_sentiment_decade) {
    set_music_track_with_notify(3);
    working_value = rebel_percent_global;
    advance_turn_inner_18B9E(0, (int32_t)working_value);
    ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, display_lookup_primary_index);
    if (rebel_percent_global >= 50) {
      (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_REBEL_UP_50, 1));
      /* @casm branch=short pad=nop */ goto store_sentiment_decade;
    }
    (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_REBEL_UP, 1));
    /* @casm branch=short pad=nop */ goto store_sentiment_decade;
  }
  working_value = rebel_percent_global;
  working_value += 4;
  if (working_value / divisor >= rebel_sentiment_decade) goto finish_sentiment;
  set_music_track_with_notify(1);
  working_value = rebel_percent_global;
  advance_turn_inner_18B9E(0, (int32_t)working_value);
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, display_lookup_primary_index);
  turn_overlay_status_text(DIALOG_REBEL_DOWN, 1);
store_sentiment_decade:
  working_value = rebel_percent_global;
  divisor = 10;
  rebel_sentiment_decade = working_value / divisor;
finish_sentiment:
  return;
}

/* Handle the player's menu request to Declare Independence. */
/* @casm-func addr=0x3084 seg=0x0000 size=130 cc=far-caller locals="uint8_t frame_reserved_00[2]" label=ovl_06_thunk_1312 */
void request_declaration_of_independence(void) {
  uint8_t frame_reserved_00[2];
  int16_t working_value;
  if ((game_options_low & INDEPENDENCE_DECLARED) == 0) goto check_rebel_support;
  /* DS:1374 = ALREADYREVOLUTION. Keep the shared call at this site. */
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_ALREADY_REVOLUTION, 1));
show_dialog_return:
  return;
check_rebel_support:
  if (rebel_percent_global < 50) {
    working_value = rebel_percent_global;
    report_tile_coordinate(0, (int32_t)working_value);
    /* DS:1386 = TOOTORY. */
    (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(DIALOG_TOO_TORY, 1));
    goto show_dialog_return;
  }
  if ((session_flags & MULTIPLAYER_SESSION) != 0) {
    working_value = advance_turn_inner_18842(multirev_dialog_key, 1);
    /* @casm form=dec */ --working_value;
    if (working_value != 0) goto finish_declaration;
    session_flags &= 127;
    working_value = active_nation_word;
    display_lookup_primary_index = working_value;
  }
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, display_lookup_primary_index);
  working_value = advance_turn_inner_18842(declare_dialog_key, 1);
  if (working_value != 2) goto finish_declaration;
  declare_independence_veneer();
finish_declaration:
  return;
}

/* @casm-thunk target=0x191f:0x356 label=declare_independence_thunk */
/* @casm-thunk target=0x191f:0x364 label=choose_independence_successor_thunk */
/* @casm-thunk target=0x1a1f:0x70 label=independence_class_value_thunk */
/* @casm-thunk target=0x1a1f:0x7e label=grow_royal_force_thunk */
/* @casm-thunk target=0x1a1f:0x8c label=remove_defeated_nation_thunk */
/* @casm-thunk target=0x1a1f:0x9a label=display_declaration_document_thunk */
/* @casm-thunk target=0x1a1f:0xa8 label=seize_units_at_tile_thunk */
/* @casm-thunk target=0x1a1f:0xb6 label=seize_offmap_units_thunk */
/* @casm-thunk target=0x1a1f:0xc4 label=mobilize_rebels_thunk */
/* @casm-thunk target=0x1a1f:0xd2 label=reset_independence_nation_colors_thunk */
/* @casm-thunk target=0x1a1f:0xee label=colony_independence_defense_thunk */
/* @casm-thunk target=0x1a1f:0xfc label=land_royal_force_thunk */
/* @casm-thunk target=0x1a1f:0x10a label=land_foreign_intervention_thunk */
/* @casm-thunk target=0x1a1f:0x118 label=process_tory_uprising_thunk */
/* @casm-thunk target=0x1a1f:0x126 label=process_independence_turn_thunk */
/* @casm-thunk target=0x1a1f:0x134 label=nation_rebel_percent_thunk */
/* @casm-pad bytes=10 byte=0x00 */
