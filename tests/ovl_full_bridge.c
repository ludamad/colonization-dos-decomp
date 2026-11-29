/* Full Multi-Overlay Native Runtime Bridge.
 *
 * Provides:
 *   1. Single-source-of-truth definitions for all unified DS globals shared across
 *      seg001, seg002, ovl_03, ovl_04, ovl_06, ovl_08, ovl_16, ovl_18 (and upcoming
 *      overlays ovl_07, ovl_11, ovl_12, ovl_13, ovl_14, ovl_15, ovl_19, ovl_20).
 *   2. Authentic 1994 Colonization data tables (25 Founding Fathers DS:0x9652,
 *      ship-tax table DS:0x978C, full 14-byte UnitTypeProps DS:0x5230).
 *   3. Exact resident seg000/seg001 helper bridges (verified by linear address).
 *   4. Cross-overlay VROOMM thunk dispatchers routing directly to real C modules.
 *   5. Non-blocking headless UI/dialog/animation/audio hooks with telemetry.
 */
#include <stdio.h>
#include "ovl_full_bridge.h"
#include "trade_route_harness.h"

OvlBridgeStats ovl_bridge_stats;

static void br_zero(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}

static uint16_t br_rd_u16(const uint8_t *b, uint32_t off) {
  return (uint16_t)((uint16_t)b[off] | ((uint16_t)b[off + 1U] << 8));
}

/* ============================================================================
 * 1. Unified Canonical DS Globals (single source of truth across ALL overlays)
 * ============================================================================ */
struct NativeNation NativeNation[8];          /* DS:0x5AD6 */
struct Nation *current_nation = &Nation[0];   /* DS:0x84FC */
struct NativeNation *current_native_nation = &NativeNation[0]; /* DS:0x8D4E */
int16_t current_native_id = 0;                /* DS:0x8D52 */
uint8_t cargo_price_bytes[4][16];             /* DS:0x84BC */

uint8_t session_flags = 0;                    /* DS:0x5381 */
/* game_options_low / game_options_high live in g_dos_ds[0x5382..0x5383] */
uint8_t hint_flags = 0;                       /* DS:0x5386 */
uint16_t debug_reveal = 0;                    /* DS:0x53A2 */
int8_t father_first_nation[25];               /* DS:0x53A9 */
int16_t nation_peace_timer[4];                /* DS:0x53C8 */
int16_t rebel_percent_global = 0;             /* DS:0x53D0 */
/* royal_nation is aliased to display_lookup_secondary_index (DS:0x53D2) */
int16_t independence_ally = -1;               /* DS:0x53D4 */
int16_t mercenary_nation = 1;                 /* DS:0x53D6 */
int16_t rebel_sentiment_decade = 0;           /* DS:0x53D8 */
int16_t royal_force_counts[4];                /* DS:0x53DA ([0]=Reg,[1]=Cav,[2]=MoW,[3]=Art) */
int16_t foreign_force_counts[4];              /* DS:0x53E2 ([0]=Reg,[1]=Cav,[2]=MoW,[3]=Art) */
int16_t mercenary_force_counts[4];            /* DS:0x9E46 ([0]=Reg,[1]=Cav,[2]=unused,[3]=Art) */
uint8_t census_royal_credit[4];               /* DS:0x9408 */
uint8_t event_flag_bytes[4];                  /* DS:0x540A */

/* DS:0x9652 — Authentic 1994 25 Founding Fathers table (category + era weights):
 *   category: 0=Trade, 1=Exploration, 2=Military, 3=Political, 4=Religious
 *   year_avail[0..2]: probability weights for <1600, 1600..1699, >=1700. */
struct FoundingFatherRecord founding_fathers[25] = {
  { 0x012A, 0, {  2,  8,  6 } }, /*  0: Adam Smith */
  { 0x012B, 0, {  0,  5,  8 } }, /*  1: Jakob Fugger (clears all boycotts!) */
  { 0x012C, 0, {  9,  1,  0 } }, /*  2: Peter Minuit */
  { 0x012D, 0, {  2,  4,  8 } }, /*  3: Peter Stuyvesant */
  { 0x012E, 0, {  2,  6, 10 } }, /*  4: Jan de Witt */
  { 0x012F, 1, {  2, 10, 10 } }, /*  5: Ferdinand Magellan (+1 ship move, fast ocean) */
  { 0x0130, 1, {  3,  5,  7 } }, /*  6: Francisco de Coronado */
  { 0x0131, 1, {  5, 10,  5 } }, /*  7: Hernando de Soto */
  { 0x0132, 1, { 10,  1,  0 } }, /*  8: Henry Hudson */
  { 0x0133, 1, {  7,  5,  3 } }, /*  9: Sieur de La Salle (free Stockade at pop 3) */
  { 0x0134, 2, {  6,  5,  1 } }, /* 10: Hernan Cortes */
  { 0x0135, 2, {  0,  4, 10 } }, /* 11: George Washington (auto-promote combat winners!) */
  { 0x0136, 2, { 10,  2,  1 } }, /* 12: Paul Revere */
  { 0x0137, 2, {  4,  8,  6 } }, /* 13: Francis Drake (+50% Privateer strength) */
  { 0x0138, 2, {  0,  6,  7 } }, /* 14: John Paul Jones */
  { 0x0139, 3, {  4,  5,  6 } }, /* 15: Thomas Jefferson (+50% Liberty Bells) */
  { 0x013A, 3, {  7,  5,  3 } }, /* 16: Pocahontas */
  { 0x013B, 3, {  1,  2,  8 } }, /* 17: Thomas Paine (+tax_rate% Liberty Bells) */
  { 0x013C, 3, {  0,  4,  6 } }, /* 18: Simon Bolivar (+20% Rebel Sentiment) */
  { 0x013D, 3, {  5,  5,  5 } }, /* 19: Benjamin Franklin */
  { 0x013E, 4, {  7,  4,  1 } }, /* 20: William Brewster */
  { 0x013F, 4, {  8,  5,  2 } }, /* 21: William Penn (+50% Crosses) */
  { 0x0140, 4, {  6,  6,  1 } }, /* 22: Father Jean de Brebeuf */
  { 0x0141, 4, {  3,  8,  3 } }, /* 23: Juan de Sepulveda */
  { 0x0142, 4, {  0,  5, 10 } }  /* 24: Bartolome de las Casas */
};

/* ============================================================================
 * 2. ovl_06 (Independence & Continental Congress) DS symbols & headless hooks
 * ============================================================================ */
struct Ovl06Surface { uint16_t height, stride, offset, segment; };
struct Ovl06SpriteHeader { uint8_t pad_00[70]; int16_t x, y, advance; };
struct Ovl06Dialog { uint8_t pad_00[34]; int16_t flags_22; };

int16_t ovl06_display_mode = 0;
int16_t ovl06_mouse_button = 0;
uint8_t ovl06_nation_colors[4] = { 1, 2, 3, 4 };
uint8_t ovl06_game_dialog_str[] = "GAME";
uint8_t ovl06_father_portrait_prefix[] = "FF";
uint8_t ovl06_father_portrait_zero[] = "FF00";
uint8_t ovl06_father_display_order[25] = {
  6, 20, 1, 23, 24, 22, 7, 3, 8, 18, 4, 21, 10, 13, 0, 17, 5, 12, 15, 11, 2, 9, 14, 19, 16
};
uint8_t ovl06_cc_bkgd_name[] = "CCBKGD";
uint8_t ovl06_freedom_dialog_key[] = "FREEDOM";
uint8_t ovl06_whichfreedom_dialog_key[] = "WHICHFREEDOM";
uint8_t ovl06_ref_hint_key_1[] = "REFHINT1";
uint8_t ovl06_ref_hint_key_2[] = "REFHINT2";
uint8_t ovl06_seizure_dialog_key[] = "SEIZURE";
uint8_t ovl06_succession_dialog_key[] = "SUCCESSION";
uint8_t ovl06_seizure_sea_dialog_key[] = "SEIZURESEA";
uint8_t ovl06_seizure_land_dialog_key[] = "SEIZURELAND";
uint8_t ovl06_tory_uprising_dialog_key[] = "TORYUPRISING";
uint8_t ovl06_invasion_dialog_key[] = "INVASION";
uint8_t ovl06_intervene_dialog_key[] = "INTERVENE";
uint8_t ovl06_mercs_dialog_key[] = "MERCS";
uint8_t ovl06_intervention_section_str[] = "INTERV";
uint8_t ovl06_intervention_announce_key[] = "INTERVANNOUNCE";
uint8_t ovl06_decoind_image_name[] = "DECOIND";
uint8_t ovl06_dec_upper_key[] = "DEC-UPP0";
uint8_t ovl06_dec_lower_key[] = "DEC-LOW0";
uint8_t ovl06_dec_sqig_key[] = "DEC-SQIG";
uint8_t ovl06_independence_dialog_key[] = "INDEPENDENCE";
uint8_t ovl06_kingbuy_dialog_key[] = "KINGBUY";
uint8_t ovl06_kingmobilize_dialog_key[] = "KINGMOBILIZE";
uint8_t ovl06_mobilize_dialog_key[] = "MOBILIZE";
uint8_t ovl06_mobilize2_dialog_key[] = "MOBILIZE2";
uint8_t ovl06_mercenaries_dialog_key[] = "MERCENARIES";
uint8_t ovl06_prewar_mercs_dialog_key[] = "PREWARMERCS";
uint8_t ovl06_rebelup50_dialog_key[] = "REBELUP50";
uint8_t ovl06_rebelup_dialog_key[] = "REBELUP";
uint8_t ovl06_rebeldown_dialog_key[] = "REBELDOWN";
uint8_t ovl06_alreadyrev_dialog_key[] = "ALREADYREVOLUTION";
uint8_t ovl06_tootory_dialog_key[] = "TOOTORY";
uint8_t ovl06_multirev_dialog_key[] = "MULTIREV";
uint8_t ovl06_declare_dialog_key[] = "DECLARE";

int16_t ovl06_father_dialog_active = 0;
int16_t ovl06_father_dialog_help = 0;
uint8_t ovl06_char_class[256];
struct Ovl06Surface ovl06_screen;
uint16_t ovl06_father_dialog_suffix_format = 0;
uint16_t ovl06_prewar_regular_format = 0;
uint16_t ovl06_regular_plural_format = 0;
uint16_t ovl06_dragoon_plural_format = 0;
uint16_t ovl06_artillery_plural_format = 0;
uint8_t ovl06_landing_capacity = 6; /* Authentic Man-O-War capacity = 6 regiments! */
uint8_t ovl06_declaration_year_century = 0;
uint8_t ovl06_declaration_year_remainder = 0;
int16_t ovl06_mouse_x = 0;
int16_t ovl06_mouse_y = 0;
uint8_t ovl06_intervention_buf[80];
uint16_t ovl06_nation_king_titles[4] = { 0, 1, 2, 3 };
struct Ovl06Surface ovl06_artwork;
uint16_t ovl06_father_category_format[5] = { 0, 1, 2, 3, 4 };
uint16_t ovl06_format_prefix = 0;

/* Headless dialog tracker for ovl_06 Founding Father & Independence dialogs */
static struct Ovl06Dialog ovl06_headless_dialog;
static int16_t ovl06_dialog_choices[16];
static int16_t ovl06_dialog_choice_count = 0;
static struct Ovl06SpriteHeader ovl06_dummy_sprite;

void ovl06_append_format(uint8_t *buffer, uint16_t format_id) { (void)buffer; (void)format_id; }
void ovl06_upload_full_vga_palette(uint8_t *palette) { (void)palette; }
void ovl06_upload_palette_words(uint16_t offset, uint16_t segment) { (void)offset; (void)segment; }
int16_t ovl06_load_image(uint8_t *name, uint16_t h, uint16_t s, uint16_t o,
                         uint16_t seg, int16_t opt, uint8_t *pal) {
  (void)name; (void)h; (void)s; (void)o; (void)seg; (void)opt; (void)pal;
  return 0;
}
uint16_t ovl06_blit_rect(int16_t x, int16_t y, int16_t w, uint16_t h,
                         uint16_t dh, uint16_t ds, uint16_t doff, uint16_t dseg,
                         uint16_t sh, uint16_t ss, uint16_t soff, uint16_t sseg) {
  (void)x; (void)y; (void)w; (void)h; (void)dh; (void)ds; (void)doff; (void)dseg;
  (void)sh; (void)ss; (void)soff; (void)sseg;
  return 0;
}
void ovl06_restore_clip(int16_t x, int16_t y, int16_t l, int16_t h, int16_t w, int16_t t) {
  (void)x; (void)y; (void)l; (void)h; (void)w; (void)t;
}
struct Ovl06SpriteHeader *ovl06_load_sprite(uint8_t *name, int16_t mode) {
  (void)name; (void)mode;
  return &ovl06_dummy_sprite;
}
void ovl06_draw_sprite_scaled(int16_t x, int16_t si, struct Ovl06Surface *s,
                              int16_t sc, int16_t y, struct Ovl06SpriteHeader *sp) {
  (void)x; (void)si; (void)s; (void)sc; (void)y; (void)sp;
}
void ovl06_draw_sprite_clipped(int16_t x, int16_t fi, struct Ovl06Surface *s,
                               int16_t y, struct Ovl06SpriteHeader *sp) {
  (void)x; (void)fi; (void)s; (void)y; (void)sp;
}
int16_t ovl06_text_menu(uint8_t *section, uint8_t *key, uint16_t variant) {
  (void)section; (void)variant;
  if (key == ovl06_tory_uprising_dialog_key) ++ovl_bridge_stats.tory_uprisings;
  else if (key == ovl06_invasion_dialog_key) ++ovl_bridge_stats.ref_landings;
  else if (key == ovl06_intervene_dialog_key) ++ovl_bridge_stats.foreign_interventions;
  /* Return 1 (confirm / accept) for interactive prompts like DECLARE / MERCS */
  return ovl_bridge_stats.king_dialog_response;
}
struct Ovl06Dialog *ovl06_open_dialog(uint8_t *section, uint8_t *key, int16_t mode) {
  (void)section; (void)key; (void)mode;
  ovl06_dialog_choice_count = 0;
  ++ovl_bridge_stats.father_dialogs;
  return &ovl06_headless_dialog;
}
void ovl06_add_dialog_option(struct Ovl06Dialog *dialog, uint8_t *text, int16_t value) {
  (void)dialog; (void)text;
  if (ovl06_dialog_choice_count < 16) {
    ovl06_dialog_choices[ovl06_dialog_choice_count++] = value;
  }
}
int16_t ovl06_run_dialog(struct Ovl06Dialog *dialog) {
  /* Authentic human-like Founding Father selection priority (UI-legal menu click):
   * Washington (11: auto-promote combat winners), Jefferson (15: +50% Bells),
   * Bolivar (18: +20% Rebel Sentiment), La Salle (9: free Stockades),
   * Paine (17: +tax% Bells), Fugger (1: clear boycotts), Smith (0), Magellan (5),
   * Minuit (2), Jones (14), Brewster (20), Penn (21). */
  static const int16_t preferred[12] = { 11, 15, 18, 9, 17, 1, 0, 5, 2, 14, 20, 21 };
  int p, i;
  (void)dialog;
  if (ovl06_dialog_choice_count == 0) return 0;
  if (ovl_bridge_stats.father_choice_override >= 0 &&
      ovl_bridge_stats.father_choice_override < ovl06_dialog_choice_count) {
    return ovl06_dialog_choices[ovl_bridge_stats.father_choice_override];
  }
  for (p = 0; p < 12; ++p) {
    for (i = 0; i < ovl06_dialog_choice_count; ++i) {
      if (ovl06_dialog_choices[i] == preferred[p]) {
        return ovl06_dialog_choices[i];
      }
    }
  }
  return ovl06_dialog_choices[0];
}
void ovl06_close_dialog(struct Ovl06Dialog *dialog) { (void)dialog; }

/* Authentic ascending insertion sort by int16_t score (seg004 191F:0ED0) */
void ovl06_sorted_insert_words(uint16_t count, int16_t *scores, uint8_t *indices) {
  uint16_t i;
  for (i = 1; i < count; ++i) {
    int16_t key = scores[i];
    uint8_t val = indices[i];
    int16_t j = (int16_t)i - 1;
    while (j >= 0 && scores[j] > key) {
      scores[j + 1] = scores[j];
      indices[j + 1] = indices[j];
      --j;
    }
    scores[j + 1] = key;
    indices[j + 1] = val;
  }
}

static uint8_t ovl06_dummy_tile_byte = 0;
uint8_t *ovl06_screen_ptr_d(int16_t x, int16_t y) {
  extern uint8_t *seg001_map_layer_d;
  if (x >= 0 && y >= 0 && (uint16_t)x < map_size_x && (uint16_t)y < map_size_y) {
    return &seg001_map_layer_d[(uint16_t)y * map_size_x + (uint16_t)x];
  }
  return &ovl06_dummy_tile_byte;
}
uint8_t *ovl06_screen_ptr_c(int16_t x, int16_t y) {
  extern uint8_t *seg001_map_layer_c;
  if (x >= 0 && y >= 0 && (uint16_t)x < map_size_x && (uint16_t)y < map_size_y) {
    return &seg001_map_layer_c[(uint16_t)y * map_size_x + (uint16_t)x];
  }
  return &ovl06_dummy_tile_byte;
}
void ovl06_play_quill_sound(void) {}
void ovl06_wait_for_mouse_release(int16_t mode, int16_t wait_flag) { (void)mode; (void)wait_flag; }

/* ============================================================================
 * 3. ovl_16 (Combat Resolution) DS symbols, tables & headless hooks
 * ============================================================================ */
struct Ovl16ShipTaxEntry { uint8_t pad_00; uint8_t unit_type; int8_t tax_drop; uint8_t pad_03[3]; };
struct Ovl16TribeName { uint16_t name_resource_index; uint8_t pad_02[4]; };
struct Ovl16Dialog { int16_t dummy; };

uint8_t ovl16_dialog_game[] = "GAME";
uint16_t ovl16_ds_1b04_word = 0;
uint16_t ovl16_ds_1b06_word = 0;
uint8_t ovl16_dialog_pick[] = "PICK";
uint8_t ovl16_key_lootcapture[] = "LOOTCAPTURE";
uint8_t ovl16_key_wagoncapture[] = "WAGONCAPTURE";
uint8_t ovl16_key_colonistcapture2[] = "COLONISTCAPTURE2";
uint8_t ovl16_key_colonistcapture[] = "COLONISTCAPTURE";
uint8_t ovl16_key_demote[] = "DEMOTE";
uint8_t ovl16_key_artillery[] = "ARTILLERY";
uint8_t ovl16_key_artillery2[] = "ARTILLERY2";
uint8_t ovl16_key_cargocapture[] = "CARGOCAPTURE";
uint8_t ovl16_key_shipdamage[] = "SHIPDAMAGE";
uint8_t ovl16_key_shipsunk[] = "SHIPSUNK";
uint8_t ovl16_key_raidwreak[] = "RAIDWREAK";
uint8_t ovl16_key_raidstores[] = "RAIDSTORES";
uint8_t ovl16_key_raidburn[] = "RAIDBURN";
uint8_t ovl16_key_raidship[] = "RAIDSHIP";
uint8_t ovl16_key_raidgold[] = "RAIDGOLD";
uint8_t ovl16_key_raidnothing[] = "RAIDNOTHING";
uint8_t ovl16_key_continental[] = "CONTINENTAL";
uint8_t ovl16_key_veteran[] = "VETERAN";
uint8_t ovl16_key_valor[] = "VALOR";
uint8_t ovl16_key_cashtreasure[] = "CASHTREASURE";
uint8_t ovl16_key_kinggalleon[] = "KINGGALLEON";
uint8_t ovl16_key_kinggalleon_suffix_a[] = "A";
uint8_t ovl16_key_kinggalleon_suffix_b[] = "B";
uint8_t ovl16_key_lootcash[] = "LOOTCASH";
uint8_t ovl16_key_half[] = "HALF";
uint8_t ovl16_key_evasive[] = "EVASIVE";
uint8_t ovl16_key_europewin[] = "EUROPEWIN";
uint8_t ovl16_key_europelose[] = "EUROPELOSE";
uint8_t ovl16_key_burned[] = "BURNED";
uint8_t ovl16_key_burned2[] = "BURNED2";
uint8_t ovl16_key_burned3[] = "BURNED3";
uint8_t ovl16_key_howtowin[] = "HOWTOWIN";
uint8_t ovl16_key_captured3[] = "CAPTURED3";
uint8_t ovl16_key_captured[] = "CAPTURED";
uint8_t ovl16_key_captured2[] = "CAPTURED2";
uint8_t ovl16_key_indianburncolony[] = "INDIANBURNCOLONY";
uint8_t ovl16_key_indianburncolony2[] = "INDIANBURNCOLONY2";
uint8_t ovl16_key_indianwincolony[] = "INDIANWINCOLONY";
uint8_t ovl16_key_indianwincolony2[] = "INDIANWINCOLONY2";
uint8_t ovl16_key_indianwin0[] = "INDIANWIN0";
uint8_t ovl16_key_indianlose[] = "INDIANLOSE";
uint8_t ovl16_key_indianslaves[] = "INDIANSLAVES";
uint8_t ovl16_key_loot[] = "LOOT";
uint8_t ovl16_key_loot2[] = "LOOT2";
uint8_t ovl16_key_indianbow[] = "INDIANBOW";
uint8_t ovl16_key_bad_defense[] = "BADDEFENSE";

uint16_t ovl16_ds_2ddc_word = 0;
uint16_t ovl16_ds_2dfa_word = 0;
uint16_t ovl16_ds_2e4c_word = 0;
uint16_t ovl16_ds_2e4e_word = 0;
uint8_t ovl16_galleon_cargo_capacity = 6;
uint16_t ovl16_nation_name_resource_ids[4] = { 0, 1, 2, 3 };
uint16_t ovl16_king_title_ids[5] = { 0, 1, 2, 3, 4 };
uint16_t ovl16_rng_seed_word = 0x1776;
/* ovl16_combat_flags_a..d live directly in g_dos_ds at 0x8D00/0x8D02/0xA156/0xA158 */
int16_t ovl16_last_cargo_amount = 0;
uint16_t ovl16_warehouse_expansion_name = 0;
uint16_t ovl16_capitol_expansion_name = 0;
struct Ovl16TribeName ovl16_tribe_settlement_names[5] = { {0,{0}}, {1,{0}}, {2,{0}}, {3,{0}}, {4,{0}} };
/* DS:0x978C — Authentic ship/artillery capture tax drop table */
struct Ovl16ShipTaxEntry ovl16_ship_tax_table[7] = {
  { 0, 11, 2, { 255, 244, 1 } },
  { 0, 13, 2, { 255, 232, 3 } },
  { 0, 14, 4, { 255, 208, 7 } },
  { 0, 15, 6, { 255, 184, 11 } },
  { 0, 16, 3, { 255, 208, 7 } },
  { 0, 17, 8, { 255, 136, 19 } },
  { 0,  0, 6, {   3,   4,  6 } }
};
uint16_t ovl16_commodity_name_resource_ids[16];
int32_t ovl16_raid_gold_amount = 0;
uint16_t ovl16_loot_all_mode = 0;
/* ovl16_combat_flags_c..d live directly in g_dos_ds at 0xA156/0xA158 */

static struct Ovl16Dialog ovl16_headless_dialog;
static int16_t ovl16_cargo_choices[16];
static int16_t ovl16_cargo_choice_count = 0;
static uint32_t ovl16_prng_state = 0x17761492U;

void ovl16_append_cargo_type_name(uint8_t *buffer, uint16_t format_id) { (void)buffer; (void)format_id; }
void ovl16_sort_cargo_holds(int16_t count, int16_t *keys, uint8_t *data) {
  if (count > 0) ovl06_sorted_insert_words((uint16_t)count, keys, data);
}
struct Ovl16Dialog *ovl16_open_cargo_dialog(uint8_t *group, uint8_t *key, int16_t flags) {
  (void)group; (void)key; (void)flags;
  ovl16_cargo_choice_count = 0;
  return &ovl16_headless_dialog;
}
void ovl16_add_cargo_item(struct Ovl16Dialog *dialog, uint8_t *text, int16_t choice) {
  (void)dialog; (void)text;
  if (ovl16_cargo_choice_count < 16) ovl16_cargo_choices[ovl16_cargo_choice_count++] = choice;
}
int16_t ovl16_run_cargo_dialog(struct Ovl16Dialog *dialog) {
  (void)dialog;
  return (ovl16_cargo_choice_count > 0) ? ovl16_cargo_choices[0] : -1;
}
void ovl16_close_cargo_dialog(struct Ovl16Dialog *dialog) { (void)dialog; }

/* Deterministic PRNG for real ovl_16 combat rolls (also respects tr_spies.force_random_roll!) */
int16_t ovl16_random_in_range(int16_t low, int16_t high) {
  uint32_t span;
  if (high <= low) return low;
  if (tr_spies.force_random_roll >= 0) {
    int16_t v = (int16_t)tr_spies.force_random_roll;
    if (v < low) v = low;
    if (v > high) v = high;
    return v;
  }
  ovl16_prng_state = ovl16_prng_state * 1664525U + 1013904223U;
  span = (uint32_t)(high - low + 1);
  return (int16_t)(low + (int16_t)((ovl16_prng_state >> 12) % span));
}
void ovl16_seed_random(uint16_t seed) {
  ovl16_prng_state = ((uint32_t)seed << 16) ^ 0x17761492U;
  CASM_DS_U16(0x83A6) = seed;
}
int16_t ovl16_get_indoor_production_code(int16_t profession) {
  /* Matches seg002 indoor production building mapping (returns cargo 0..15 or -1). */
  if (profession == PROF_MASTER_DISTILLER) return CARGO_RUM;
  if (profession == PROF_MASTER_TOBACCONIST) return CARGO_CIGARS;
  if (profession == PROF_MASTER_WEAVER) return CARGO_CLOTH;
  if (profession == PROF_MASTER_FUR_TRADER) return CARGO_COATS;
  if (profession == PROF_MASTER_BLACKSMITH) return CARGO_TOOLS;
  if (profession == PROF_MASTER_GUNSMITH) return CARGO_MUSKETS;
  return -1;
}
int16_t ovl16_show_king_dialog(uint8_t *key) {
  (void)key;
  ++ovl_bridge_stats.king_dialogs;
  return ovl_bridge_stats.king_dialog_response;
}
void ovl16_notify_bad_defense(uint8_t *key, int16_t x, int16_t y, int16_t code) {
  (void)key; (void)x; (void)y; (void)code;
}
void ovl16_show_combat_animation(int16_t attacker, int16_t defender,
                                 int16_t from_x, int16_t from_y,
                                 int16_t to_x, int16_t to_y,
                                 int16_t attacker_owner, int16_t defender_owner,
                                 uint16_t arg8, uint16_t arg9,
                                 int16_t attack_power, int16_t defense_power,
                                 int16_t roll) {
  (void)attacker; (void)defender; (void)from_x; (void)from_y;
  (void)to_x; (void)to_y; (void)attacker_owner; (void)defender_owner;
  (void)arg8; (void)arg9;
  ++ovl_bridge_stats.combat_animations;
  ovl_bridge_stats.last_atk_power = attack_power;
  ovl_bridge_stats.last_def_power = defense_power;
  ovl_bridge_stats.last_roll = roll;
}

/* ============================================================================
 * 4. Verified Resident Helpers (exact 1994 seg000 / seg001 linear addresses)
 * ============================================================================ */

/* seg000: 1.5x max + 0.5x min Chebyshev/Manhattan weighted distance */
int16_t calc_weighted_distance_a(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
  int16_t dx = (int16_t)x1 - (int16_t)x2;
  int16_t dy = (int16_t)y1 - (int16_t)y2;
  if (dx < 0) dx = (int16_t)-dx;
  if (dy < 0) dy = (int16_t)-dy;
  return (dx > dy) ? (int16_t)(dx + (dy >> 1)) : (int16_t)(dy + (dx >> 1));
}

/* seg000: clamp signed word value into [minimum, maximum] */
int16_t clamp_value(int16_t value, int16_t minimum, int16_t maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

/* seg000: DS:0x540A global event flag bit test (1-based bit_num) */
int16_t get_flag_bit_540A(uint8_t bit_num) {
  int16_t zero_based = (int16_t)((int16_t)bit_num - 1);
  if (zero_based < 0 || zero_based >= 32) return 0;
  return (int16_t)(event_flag_bytes[zero_based >> 3] & (uint8_t)(1U << (zero_based & 7)));
}

/* seg001 0x04272: Walks forward via next_unit_idx to find the chain tail */
int16_t find_unit_list_tail(int16_t start_unit) {
  return find_unit_chain_tail_a(start_unit);
}

/* seg001 0x044AA: Splices unit_idx out of its tile chain without compacting Unit[] */
int16_t unlink_unit_from_tile(int16_t unit_idx) {
  int16_t u = (int16_t)unit_idx;
  int16_t prv, nxt;
  if (u < 0 || u >= (int16_t)unit_count) return -1;
  prv = Unit[u].prev_unit_idx;
  nxt = Unit[u].next_unit_idx;
  if (prv >= 0 && prv < (int16_t)unit_count) Unit[prv].next_unit_idx = nxt;
  if (nxt >= 0 && nxt < (int16_t)unit_count) Unit[nxt].prev_unit_idx = prv;
  if (prv < 0 && nxt < 0 && check_bounds_2d(Unit[u].x, Unit[u].y) != 0) {
    extern uint8_t *seg001_map_layer_b;
    seg001_map_layer_b[(uint16_t)Unit[u].y * map_size_x + (uint16_t)Unit[u].x] &= (uint8_t)~0x01U;
  }
  Unit[u].next_unit_idx = -1;
  Unit[u].prev_unit_idx = -1;
  Unit[u].x = 0xFFU;
  Unit[u].y = 0xFFU;
  return (nxt >= 0) ? nxt : prv;
}

/* seg001 0x048CA: Returns unit movement allowance (move_budget + 3 for ships with Magellan) */
int16_t get_unit_combat_strength(int16_t unit_idx) {
  uint8_t type;
  uint8_t budget;
  if (unit_idx >= unit_count) return 3;
  type = Unit[unit_idx].type;
  budget = (type < 23U) ? UnitTypeProps[type].move_budget : 3U;
  if (get_nation_bit_flag((uint8_t)(Unit[unit_idx].owner & 0x0FU), 5) != 0 &&
      type >= 13U && type <= 18U) {
    budget = (uint8_t)(budget + 3U);
  }
  return (int16_t)budget;
}

/* Alias for ovl_06's player_array[4] (DS:0x540E = Player[4]) */
struct Player player_array[4];

/* ============================================================================
 * 5. Cross-Overlay VROOMM Thunk Dispatchers (real linked modules + UI no-ops)
 * ============================================================================ */

/* ovl_03 +0x1E64 -> REAL ovl03_remove_colony_and_reindex() */
void ovl_03_thunk_1254(int16_t colony) {
  ovl03_remove_colony_and_reindex(colony);
}

/* ovl_11 +0x0304 (181F:09F0 / 0x18BE0) -> REAL ovl_11_native_missions.c::find_tribe_at_occupied_tile()! */
extern int16_t find_tribe_at_occupied_tile(int16_t x, int16_t y);
int16_t calc_bonuses_inner_18BE0(int16_t x, int16_t y) {
  return find_tribe_at_occupied_tile(x, y);
}

/* ovl_07 +0x0C56 -> REAL ovl_07_unit_movement.c::find_transport_capacity()! */
int16_t ovl_07_thunk_21A0(int16_t unit_index, int16_t required_space, int16_t relink_first) {
  return find_transport_capacity(unit_index, required_space, relink_first);
}

/* ============================================================================
 * 5b. ovl_07 (Unit Movement) & ovl_19 (Pathfinding) DS tables, helpers & thunks
 * ============================================================================ */

/* DS:0x2F76 — Authentic 32-terrain x 16-byte movement cost table (byte 0 = move_cost).
 * 0..7 Open, 8..15 Forest, 16..23 Forest+variants, 24 Arctic, 25 Ocean, 26 High Seas,
 * 27 Mountains, 28..31 Hills/impassable variants. */
uint8_t terrain_movement_cost_table[32 * 16] = {
  /*  0 Tundra     */ 1,0,4,2,12,2,0,0,0,0,0,2,0,0,3,0,
  /*  1 Desert     */ 1,0,3,2,12,1,0,0,1,0,0,2,0,0,4,0,
  /*  2 Plains     */ 1,0,3,4,10,4,0,0,2,0,0,1,0,0,5,0,
  /*  3 Prairie    */ 1,0,3,4,15,2,0,0,3,0,0,0,0,0,6,0,
  /*  4 Grassland  */ 1,0,3,4,15,2,0,3,0,0,0,0,0,0,7,0,
  /*  5 Savannah   */ 1,0,3,4,21,3,3,0,0,0,0,0,0,0,8,0,
  /*  6 Marsh      */ 2,1,5,2,12,2,0,2,0,0,0,2,0,0,9,0,
  /*  7 Swamp      */ 2,1,7,2,14,2,2,0,0,0,0,2,0,0,10,0,
  /*  8 Boreal     */ 2,2,4,3,18,1,0,0,0,3,2,1,0,0,11,0,
  /*  9 Scrub      */ 1,2,4,1,12,1,0,0,1,2,1,1,0,0,12,0,
  /* 10 Mixed      */ 2,2,4,3,18,2,0,0,1,3,3,0,0,0,13,0,
  /* 11 Broadleaf  */ 2,2,4,3,12,1,0,0,1,2,2,0,0,0,14,0,
  /* 12 Conifer    */ 2,2,4,3,12,1,0,1,0,2,3,0,0,0,15,0,
  /* 13 Tropical   */ 2,2,6,3,12,2,1,0,0,2,2,0,0,0,16,0,
  /* 14 Wetland    */ 3,2,6,1,12,1,0,1,0,2,2,1,0,0,17,0,
  /* 15 RainForest */ 3,3,7,1, 7,1,1,0,0,1,2,1,0,0,10,0,
  /* 16..23 Forest variants */
  2,2,4,3,18,1,0,0,0,3,2,1,0,0,11,0,
  1,2,4,1,12,1,0,0,1,2,1,1,0,0,12,0,
  2,2,4,3,18,2,0,0,1,3,3,0,0,0,13,0,
  2,2,4,3,12,1,0,0,1,2,2,0,0,0,14,0,
  2,2,4,3,12,1,0,1,0,2,3,0,0,0,15,0,
  2,2,6,3,12,2,1,0,0,2,2,0,0,0,16,0,
  3,2,6,1,12,1,0,1,0,2,2,1,0,0,17,0,
  3,3,7,1, 7,1,1,0,0,1,2,1,0,0,18,0,
  /* 24 Arctic     */ 2,0,4,0, 0,0,0,0,0,0,0,0,0,0,19,0,
  /* 25 Ocean      */ 1,0,2,3, 9,0,0,0,0,0,0,0,0,3,20,0,
  /* 26 High Seas  */ 1,0,2,0, 9,0,0,0,0,0,0,0,0,3,21,0,
  /* 27 Mountains  */ 3,6,7,2,24,0,0,0,0,0,0,4,1,0,22,0,
  /* 28 Hills      */ 2,4,5,2,18,2,0,0,0,0,0,4,0,0,23,0,
  /* 29..31 Hills/Mtn variants */
  2,4,5,2,18,2,0,0,0,0,0,4,0,0,24,0,
  3,6,7,2,24,0,0,0,0,0,0,4,1,0,25,0,
  3,6,7,2,24,0,0,0,0,0,0,4,1,0,26,0
};

/* ovl_07 DS state & message keys */
uint8_t human_nation_byte = 3;
uint16_t creation_counter = 0;
uint8_t creation_kind_byte = 0;
uint8_t creation_state_76 = 0;
uint8_t creation_owner_byte = 0;
uint8_t creation_owner_copy = 0;
uint8_t creation_state_79 = 0;
uint8_t creation_enabled = 0;
uint8_t creation_state_7d = 0;
uint16_t movement_status = 0;
int16_t blocking_unit = -1;
uint16_t movement_random_seed = 0x1492;
uint8_t movement_option_87 = 0;
uint8_t game_dialog_section[] = "GAME";
uint8_t movement_message_13a0[] = "MOVE13A0";
uint8_t attack_native_dialog_key[] = "ATTACKNATIVE";
uint8_t attack_euro_dialog_key[] = "ATTACKEURO";
uint8_t sneak_attack_key[] = "SNEAKATTACK";
uint8_t war_human_dialog_key[] = "WARHUMAN";
uint8_t war_ai_dialog_key[] = "WARAI";
uint8_t move_blocked_key[] = "MOVEBLOCKED";
uint8_t disembark_dialog_key[] = "DISEMBARK";
uint8_t disembark_river_dialog_key[] = "DISEMBARKRIVER";
uint8_t movement_message_13fd[] = "MOVE13FD";
uint8_t sail_europe_dialog_key[] = "SAILEUROPE";
uint8_t colony_block_dialog_key[] = "COLONYBLOCK";
uint8_t coastal_block_dialog_key[] = "COASTALBLOCK";
uint8_t native_landing_dialog_key[] = "NATIVELANDING";
uint16_t arrival_name_2eba = 0;
uint16_t arrival_name_2dca = 0;
/* unit_field_1 and unit_field_2 are now unified byte views into Unit[] via overlay_stubs.h. */

/* ovl_19 DS pathfinding state, queues, score grids & debug labels */
uint8_t path_debug_flags = 0;
int16_t path_view_nation_word = 3;
int16_t path_unit_type = 0;
int16_t path_cost_override = 0;
int16_t path_nation_filter = -1;
int16_t show_local_scores = 0;
int16_t show_coarse_scores = 0;
int16_t path_cursor_x = 0;
int16_t path_cursor_y = 0;
int16_t path_end_score = 0;
int16_t cached_cursor_x = -1;
int16_t cached_cursor_y = -1;
uint16_t queue_write = 0;
uint16_t queue_read = 0;
int16_t coarse_ref_x = 0;
int16_t coarse_ref_y = 0;
int16_t map_zoom = 0;
int16_t debug_view_x = 0;
int16_t debug_view_y = 0;
uint8_t coarse_scores[270];
uint8_t local_scores[256];
uint8_t path_queue_x[256];
uint8_t path_queue_y[256];
uint8_t coarse_sea_edges[270];
uint8_t coarse_land_edges[270];
uint8_t local_debug_format[] = "%d";
uint8_t coarse_debug_format[] = "%d";
uint8_t path_msg_near[] = "NEAR";
uint8_t path_msg_three[] = "THREE";
uint8_t path_msg_four[] = "FOUR";
uint8_t path_msg_five[] = "FIVE";
uint8_t path_msg_step[] = "STEP";
uint8_t path_msg_seven[] = "SEVEN";
uint8_t path_debug_surface[64];
uint16_t path_debug_surface_offset = 0;
uint16_t path_debug_surface_segment = 0;

/* Real cross-overlay & resident helpers called by ovl_07 & ovl_19 */
extern void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);
extern int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y);
extern void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
extern int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index);

void dispatch_ov16_resolve_attack(int16_t attacker, int16_t tx, int16_t ty, int16_t redraw, int16_t spend) {
  (void)ov16_resolve_attack(attacker, tx, ty, redraw, spend);
}
void dispatch_ov16_cash_treasure(int16_t treasure_unit, int16_t nation) {
  ov16_cash_treasure(treasure_unit, nation);
}
void dispatch_resolve_lost_city_rumor(int16_t unit, int16_t tx, int16_t ty) {
  resolve_lost_city_rumor(unit, tx, ty);
}
int16_t dispatch_find_tribe_at_occupied_tile(int16_t x, int16_t y) {
  return calc_bonuses_inner_18BE0(x, y);
}
int16_t dispatch_ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y) {
  return ovl12_visit_native_village(unit_index, tile_x, tile_y);
}
void dispatch_process_nearby_diplomatic_contacts(int16_t u, int16_t dx, int16_t dy) {
  process_nearby_diplomatic_contacts(u, dx, dy);
}
int16_t dispatch_colony_entry(int16_t unit, int16_t colony) {
  return handle_unit_enter_colony(unit, colony);
}
void dispatch_ovl01_show_landfall_message(void) {}
void seed_movement_random(uint16_t seed) { ovl16_seed_random(seed); }
int16_t dispatch_unit_info_append_text(uint16_t text_id) { (void)text_id; return 0; }
int16_t dispatch_text_menu(uint8_t *section, uint8_t *key, uint16_t variant) {
  (void)section; (void)variant;
  /* Confirm attack/disembark/sail-Europe prompts cleanly in headless mode */
  if (key == attack_euro_dialog_key || key == attack_native_dialog_key ||
      key == disembark_dialog_key || key == disembark_river_dialog_key) {
    return 2; /* OVL07_DIALOG_CONFIRM */
  }
  if (key == sail_europe_dialog_key) return 1; /* OVL07_DIALOG_SAIL_EUROPE */
  return 0;
}
int16_t dispatch_run_dialog_with_secondary_context(uint8_t *text_offset, int16_t context) {
  (void)context;
  if (text_offset == disembark_dialog_key || text_offset == disembark_river_dialog_key ||
      text_offset == attack_euro_dialog_key || text_offset == attack_native_dialog_key) {
    return 2; /* OVL07_DIALOG_CONFIRM */
  }
  if (text_offset == sail_europe_dialog_key) return 1;
  return 0;
}
void dispatch_call_11B4_twice_far(uint8_t *text) { (void)text; }
int16_t advance_turn_inner_18B88(uint8_t *file, uint16_t variant, uint8_t *section) {
  return dispatch_text_menu(file, section, variant);
}
int16_t call_chain_02D4_035C(uint8_t a0, uint8_t a1, uint8_t a2) {
  (void)a0; (void)a1; (void)a2;
  return 0;
}
extern int16_t promote_stack_and_find_tail(int16_t unit_index);
int16_t find_unit(int16_t unit_index) {
  return promote_stack_and_find_tail(unit_index);
}
void ovl_08_thunk_1208__far_191F_0208(void) {
  depart_for_europe(); /* REAL ovl_08::depart_for_europe()! */
}
int16_t set_viewport_target(uint8_t x, uint8_t y) { (void)x; (void)y; return 0; }

/* seg000 0x02500: Octagonal weighted distance max(|dx|,|dy|) + min(|dx|,|dy|)/2 */
int16_t weighted_distance_components(uint8_t dx_raw, uint8_t dy_raw) {
  int16_t dx = (int16_t)(int8_t)dx_raw;
  int16_t dy = (int16_t)(int8_t)dy_raw;
  if (dx < 0) dx = (int16_t)-dx;
  if (dy < 0) dy = (int16_t)-dy;
  return (dx > dy) ? (int16_t)(dx + (dy >> 1)) : (int16_t)(dy + (dx >> 1));
}
int16_t crt_toupper_check(uint8_t ch) {
  if (ch >= 'a' && ch <= 'z') return (int16_t)(ch - 32U);
  return (int16_t)ch;
}
int16_t ovl19_combat_strength_word(int16_t unit_index) {
  return get_unit_combat_strength(unit_index);
}
int16_t ovl19_tile_data_word(int16_t x, int16_t y) {
  return (int16_t)(uint8_t)get_tile_data((uint8_t)x, (uint8_t)y);
}
uint16_t path_tile_flags_word(int16_t x, int16_t y) {
  return (uint16_t)(uint8_t)get_tile_flags((uint8_t)x, (uint8_t)y);
}
int16_t ovl19_format_local_debug_message(uint8_t *b, uint8_t *f, int16_t a, int16_t c,
                                         int16_t d, int16_t e, int16_t g, int16_t h) {
  (void)b; (void)f; (void)a; (void)c; (void)d; (void)e; (void)g; (void)h;
  return 0;
}
int16_t ovl19_format_coarse_debug_message(uint8_t *b, uint8_t *f, int16_t a, int16_t c,
                                          int16_t d, int16_t e, int16_t g, int16_t h,
                                          int16_t i, int16_t j, int16_t k) {
  (void)b; (void)f; (void)a; (void)c; (void)d; (void)e; (void)g; (void)h; (void)i; (void)j; (void)k;
  return 0;
}
void ovl19_render_font_string(uint8_t *s, int16_t x, int16_t y, int16_t fl,
                              uint8_t *txt, uint16_t so, uint16_t ss) {
  (void)s; (void)x; (void)y; (void)fl; (void)txt; (void)so; (void)ss;
}
void ovl19_notify_path_step(uint8_t *l, int16_t a, int16_t b, int16_t c) {
  (void)l; (void)a; (void)b; (void)c;
}
void ovl19_draw_debug_score(int16_t x, int16_t y, uint16_t sc, int16_t col) {
  (void)x; (void)y; (void)sc; (void)col;
}

/* Additional VROOMM thunks routing directly to REAL ovl_07 & ovl_19 */
void ovl_07_thunk_2150(int16_t u, uint8_t *off_rec) { move_unit_by_offset(u, off_rec); }
int16_t ovl_07_thunk_21AE(int16_t u, int16_t dx, int16_t dy) { return evaluate_movement_destination(u, dx, dy); }
void ovl_07_thunk_21BC(uint16_t k, uint16_t o) { initialize_unit_creation_state(k, o); }
int16_t ovl_07_thunk_21CA(uint16_t k, int16_t x, int16_t y, uint16_t o) { return create_offmap_unit(k, x, y, o); }
int16_t ovl_19_thunk_227E(int16_t tx, int16_t ty, int16_t ox, int16_t lim, int16_t oc, int16_t oy) {
  return ovl19_local_path_distance(tx, ty, ox, lim, oc, oy);
}
int16_t ovl_19_thunk_227E__far_1A1F_027E(int16_t tx, int16_t ty, int16_t ox, int16_t lim, int16_t oc, int16_t oy) {
  return ovl19_local_path_distance(tx, ty, ox, lim, oc, oy);
}
int16_t ovl_19_thunk_259C(int16_t dx, int16_t dy) { return ovl19_direction_from_delta(dx, dy); }
int16_t ovl_19_thunk_25F0(int16_t tx, int16_t ty, int16_t lim) { return ovl19_score_local_path(tx, ty, lim); }
int16_t ovl_19_thunk_27D0(int16_t sx, int16_t sy, int16_t dx, int16_t dy) { return ovl19_find_coarse_path(sx, sy, dx, dy); }

/* ============================================================================
 * 5c. ovl_20 (1492 World Map Generator) DS tables, surface writers & helpers
 * ============================================================================ */
struct Ovl20Surface { uint16_t height, stride, offset, segment; };
struct Ovl20TribeNameRecord { uint16_t string_index, word_02, word_04; };

int8_t ovl20_cardinal_dx[4] = { 0, 1, 0, -1 };
int8_t ovl20_cardinal_dy[4] = { -1, 0, 1, 0 };
uint16_t ovl20_plane_bytes = 58 * 72;
/* ovl20_world_seed maps to resource_seed; ovl20_region_sizes maps to g_dos_ds + 0x85C8 */
uint16_t ovl20_world_seed_aux = 1492;
uint8_t ovl20_region_overflow_msg[] = "REGIONOVERFLOW";
uint8_t ovl20_cache_write_mode[3] = "wb";
uint8_t ovl20_cache_write_filename[12] = "MAP.TMP";
uint8_t ovl20_cache_read_mode[3] = "rb";
uint8_t ovl20_cache_read_filename[12] = "MAP.TMP";
int16_t ovl20_land_amount = 1;   /* 0=Small, 1=Moderate, 2=Large */
int16_t ovl20_land_shape = 1;    /* 0=Archipelago, 1=Continents, 2=Massive */
int16_t ovl20_temperature = 1;   /* 0=Cool, 1=Temperate, 2=Warm */
int16_t ovl20_climate = 1;       /* 0=Arid, 1=Normal, 2=Wet */
int16_t ovl20_variation = 1;
uint8_t ovl20_tribes_key[7] = "TRIBES";
uint8_t ovl20_names_key[6] = "NAMES";
uint8_t ovl20_default_tribe_file[] = "TRIBE.TXT";
uint8_t ovl20_tribe_filename_suffix[] = ".TXT";
uint8_t ovl20_america_map[9] = "AMER2.MP";
int16_t ovl20_america_flag = 0;
static uint16_t ovl20_region_scratch_buf[32768];
uint16_t *ovl20_region_scratch_words = ovl20_region_scratch_buf;
int8_t ovl20_walk_right = 0;
int8_t ovl20_walk_bottom = 0;
int8_t ovl20_walk_left = 0;
int8_t ovl20_walk_top = 0;
int16_t ovl20_land_tally = 0;
/* DS:0x2F79 == offset +3 inside 16-byte terrain records (settlement food/value score) */
uint8_t ovl20_terrain_score[32 * 16];
int16_t ovl20_custom_map_flag = 0;
uint16_t ovl20_native_seed = 1492;
/* Segment tags 1..4 select plane_a..plane_d directly in surface pixel helpers! */
struct Ovl20Surface ovl20_terrain_surface = { 72, 58, 0, 1 };
struct Ovl20Surface ovl20_land_surface    = { 72, 58, 0, 2 };
struct Ovl20Surface ovl20_region_surface  = { 72, 58, 0, 3 };
struct Ovl20Surface ovl20_shape_surface   = { 72, 58, 0, 4 };
/* ovl20_region_sizes lives directly in g_dos_ds + 0x85C8 */
struct Ovl20TribeNameRecord ovl20_tribe_names[8];
int16_t ovl20_created_tribe_nation = 0;
/* ovl20_site_score is aliased directly to nearest_colony_distance (DS:0x8DB8) */
uint16_t ovl20_region_good_tiles[16];
uint8_t ovl20_profile_has_site[8];
uint8_t ovl20_resource_score[16] = { 1, 2, 2, 2, 2, 2, 3, 2, 2, 2, 2, 1, 3, 2, 1, 1 };
uint8_t ovl20_coarse_occupied[270];

static uint8_t *ovl20_plane_for_segment(uint16_t segment) {
  extern uint8_t *seg001_map_layer_a;
  extern uint8_t *seg001_map_layer_b;
  extern uint8_t *seg001_map_layer_c;
  extern uint8_t *seg001_map_layer_d;
  if (segment == 1U) return seg001_map_layer_a;
  if (segment == 2U) return seg001_map_layer_b;
  if (segment == 3U) return seg001_map_layer_c;
  if (segment == 4U) return seg001_map_layer_d;
  return seg001_map_layer_a;
}

void ovl20_initialize_seed(uint16_t seed) { ovl16_seed_random(seed); }
void ovl20_report_region_overflow(uint8_t *msg) { (void)msg; }
struct CrtStream *ovl20_open_cache(uint8_t *mode, uint8_t *filename) {
  (void)mode; (void)filename;
  return (struct CrtStream *)0; /* Skip temp disk file; compute links in-memory! */
}
int16_t ovl20_check_file_exists(uint8_t *filename) { (void)filename; return 0; }
uint8_t ovl20_read_pixel(int16_t x, int16_t y, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg) {
  uint8_t *p = ovl20_plane_for_segment(seg);
  (void)off;
  if (x < 0 || y < 0 || (uint16_t)x >= stride || (uint16_t)y >= h) return 0;
  return p[(uint16_t)y * stride + (uint16_t)x];
}
void ovl20_write_pixel(int16_t x, int16_t y, uint16_t pixel, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg) {
  uint8_t *p = ovl20_plane_for_segment(seg);
  (void)off;
  if (x < 0 || y < 0 || (uint16_t)x >= stride || (uint16_t)y >= h) return;
  p[(uint16_t)y * stride + (uint16_t)x] = (uint8_t)pixel;
}
void ovl20_fill_surface(uint8_t color, uint16_t h, uint16_t stride, uint16_t off, uint16_t seg) {
  uint8_t *p = ovl20_plane_for_segment(seg);
  uint32_t total = (uint32_t)h * (uint32_t)stride;
  uint32_t i;
  (void)off;
  for (i = 0; i < total && i < DOS_MAX_MAP_BYTES; ++i) p[i] = color;
}
void ovl20_fill_rect(int16_t x, int16_t y, int16_t w, uint8_t color, int16_t h_px,
                     uint16_t sh, uint16_t ss, uint16_t so, uint16_t seg) {
  int16_t ix, iy;
  for (iy = y; iy < y + h_px; ++iy) {
    for (ix = x; ix < x + w; ++ix) {
      ovl20_write_pixel(ix, iy, color, sh, ss, so, seg);
    }
  }
}
void ovl20_draw_rect_outline(int16_t x, int16_t y, int16_t w, uint8_t color, int16_t h_px,
                             uint16_t sh, uint16_t ss, uint16_t so, uint16_t seg) {
  int16_t i;
  for (i = 0; i < w; ++i) {
    ovl20_write_pixel((int16_t)(x + i), y, color, sh, ss, so, seg);
    ovl20_write_pixel((int16_t)(x + i), (int16_t)(y + h_px - 1), color, sh, ss, so, seg);
  }
  for (i = 0; i < h_px; ++i) {
    ovl20_write_pixel(x, (int16_t)(y + i), color, sh, ss, so, seg);
    ovl20_write_pixel((int16_t)(x + w - 1), (int16_t)(y + i), color, sh, ss, so, seg);
  }
}
uint8_t *ovl20_screen_ptr_a(int16_t x, int16_t y) {
  extern uint8_t *seg001_map_layer_a;
  if (x >= 0 && y >= 0 && (uint16_t)x < map_size_x && (uint16_t)y < map_size_y) {
    return &seg001_map_layer_a[(uint16_t)y * map_size_x + (uint16_t)x];
  }
  return &ovl06_dummy_tile_byte;
}
uint8_t *ovl20_screen_ptr_d(int16_t x, int16_t y) {
  return ovl06_screen_ptr_d(x, y);
}
uint8_t *crt_far_memcpy(uint8_t *dst, uint8_t *src, uint16_t n) {
  uint16_t i;
  for (i = 0; i < n; ++i) dst[i] = src[i];
  return dst;
}
uint8_t *crt_far_memset(uint8_t *dst, int16_t val, uint16_t n) {
  uint16_t i;
  for (i = 0; i < n; ++i) dst[i] = (uint8_t)val;
  return dst;
}
uint8_t *crt_far_strupr(uint8_t *s) {
  uint8_t *p = s;
  if (!p) return s;
  while (*p) {
    if (*p >= 'a' && *p <= 'z') *p = (uint8_t)(*p - 32U);
    ++p;
  }
  return s;
}
uint16_t crt_fread(uint8_t *buf, uint16_t sz, uint16_t cnt, struct CrtStream *fp) {
  (void)buf; (void)sz; (void)cnt; (void)fp;
  return 0;
}
uint16_t crt_fwrite(uint8_t *buf, uint16_t sz, uint16_t cnt, struct CrtStream *fp) {
  (void)buf; (void)sz; (void)cnt; (void)fp;
  return 0;
}
int16_t file_close_impl(struct CrtStream *fp) { (void)fp; return 0; }
/* REAL ovl_12_native_ai_trade.c & ovl_15_diplomacy.c VROOMM thunks! */
extern int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y);
extern void ovl12_remove_village(int16_t tribe_index);
extern int16_t calculate_ship_adjusted_strength(int16_t unit_index);

int16_t ovl_12_thunk_2440__far_1A1F_0440(int16_t nation, int16_t x, int16_t y) {
  return ovl12_create_village(nation, x, y);
}
uint16_t ovl_24_thunk_288A__far_1A1F_088A(void) {
  /* Authentic default tribe growth weight / tech level (1..3) when TRIBE.TXT absent */
  return 2U;
}
uint16_t ovl_27_thunk_1AAC__far_191F_0AAC(void) { return 0; }
int16_t process_intro_screen_events(void) { return 0; }

void ovl_12_thunk_1248(int16_t tribe_index) {
  ovl12_remove_village(tribe_index);
}

int16_t ovl_15_thunk_2626(int16_t unit_index) {
  return calculate_ship_adjusted_strength(unit_index);
}

/* Headless UI / screen / timer / animation no-ops */
void animate_unit_movement(int16_t u, int16_t mode, int16_t dir,
                           int16_t fx, int16_t fy, int16_t tx, int16_t ty) {
  (void)u; (void)mode; (void)dir; (void)fx; (void)fy; (void)tx; (void)ty;
}
void set_active_unit_inner_18BAA(int16_t x, int16_t y, int16_t w, int16_t h, int16_t p) {
  (void)x; (void)y; (void)w; (void)h; (void)p;
}
int16_t clear_screen_and_set_viewport(void) { return 0; }
uint8_t *crt_strlen_far(uint8_t *s) {
  if (!s) return s;
  while (*s != 0) ++s;
  return s;
}
static uint32_t ovl_bridge_vsync_ticks = 0;
uint32_t get_vsync_timer_count(void) {
  ovl_bridge_vsync_ticks += 10U;
  return ovl_bridge_vsync_ticks;
}
int16_t ovl_21_thunk_0E1C(int16_t present) { (void)present; return 0; }
void ovl_22_thunk_2062(int16_t father_id) { (void)father_id; }
int16_t ovl_23_thunk_119C(uint8_t *text_offset, int16_t context) {
  (void)text_offset; (void)context;
  return 0;
}
void ovl_27_thunk_1FDE(void) {}
int16_t update_viewport_position(uint8_t x, uint8_t y, uint8_t mode) { (void)x; (void)y; (void)mode; return 0; }
int16_t wait_for_input_event(void) { return 0; }

/* ============================================================================
 * 6. Bridge State Hydration (called from tr_reset() on every game init)
 * ============================================================================ */
void ovl_full_bridge_reset_stats(void) {
  br_zero(&ovl_bridge_stats, sizeof(ovl_bridge_stats));
  ovl_bridge_stats.father_choice_override = -1;
  ovl_bridge_stats.king_dialog_response = 1;
}

void ovl_full_bridge_init(const DosSnapshot *snap) {
  /* Authentic 14-byte UnitTypeProps extra fields from VICEROY.EXE DS:0x5230 */
  static const uint8_t sprite_kinds[23] = {
    101, 103, 102, 106, 105, 104, 126, 130, 127, 129, 17, 10,
      9,   6,   7,   8,  15,  16, 128, 110, 111, 112, 113
  };
  static const uint8_t transport_weights[23] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 6, 1,
    99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0
  };
  static const uint8_t ship_sink_atks[23] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 4, 4, 12, 32, 0, 0, 0, 0
  };
  static const uint8_t ship_hulls[23] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 4, 8, 20, 12, 32, 64, 0, 0, 0, 0
  };
  /* DS:0x523D — Authentic AI/transport class bitmasks (0x40=founder, 0x18/0x1C=combat, 0x80/0x02=transport) */
  static const uint8_t class_flags[23] = {
    0x40, 0x1C, 0x40, 0x20, 0x3C, 0x64, 0x1C, 0x1C, 0x1C, 0x1C, 0x00, 0x18,
    0x00, 0xA2, 0x82, 0x82, 0x01, 0x81, 0x81, 0x38, 0x38, 0x38, 0x38
  };
  const uint8_t *ds = snap ? snap->ds : (const uint8_t *)0;
  int i;

  extern void ovl_single_source_bridge_reset(void);
  ovl_single_source_bridge_reset();
  ovl16_prng_state = 0x17761492U;
  ovl_bridge_vsync_ticks = 0;
  ovl_full_bridge_reset_stats();
  br_zero(NativeNation, sizeof(NativeNation));
  br_zero(nation_peace_timer, sizeof(nation_peace_timer));
  br_zero(royal_force_counts, sizeof(royal_force_counts));
  br_zero(foreign_force_counts, sizeof(foreign_force_counts));
  br_zero(mercenary_force_counts, sizeof(mercenary_force_counts));
  br_zero(census_royal_credit, sizeof(census_royal_credit));
  br_zero(event_flag_bytes, sizeof(event_flag_bytes));
  ovl20_world_seed = 1492;
  ovl20_world_seed_aux = 1492;
  ovl20_native_seed = 1492;
  ovl20_walk_right = 0;
  ovl20_walk_bottom = 0;
  ovl20_walk_left = 0;
  ovl20_walk_top = 0;
  ovl20_land_tally = 0;
  ovl20_created_tribe_nation = 0;
  br_zero(ovl20_region_sizes, 16u * sizeof(uint16_t));
  br_zero(ovl20_region_good_tiles, sizeof(ovl20_region_good_tiles));
  br_zero(ovl20_profile_has_site, sizeof(ovl20_profile_has_site));
  br_zero(ovl20_coarse_occupied, sizeof(ovl20_coarse_occupied));
  br_zero(ovl20_region_scratch_buf, sizeof(ovl20_region_scratch_buf));

  for (i = 0; i < 25; ++i) father_first_nation[i] = -1;
  for (i = 0; i < 4; ++i) {
    ovl06_nation_colors[i] = (uint8_t)(i + 1);
    player_array[i] = Player[i];
    Nation[i].selected_father = -1;
    Nation[i].father_count = 0;
    if (Nation[i].sea_entry_x == 0 && Nation[i].sea_entry_y == 0) {
      Nation[i].sea_entry_x = 1;
      Nation[i].sea_entry_y = 32;
    }
    census_royal_credit[i] = 1;
  }

  /* Hydrate full 14-byte UnitTypeProps fields (name_id, sprite, weight, naval hull/sink) */
  for (i = 0; i < 23; ++i) {
    UnitTypeProps[i].name_resource_index = (uint16_t)(0x00C1U + (uint16_t)i);
    UnitTypeProps[i].sprite_kind         = sprite_kinds[i];
    UnitTypeProps[i].transport_weight    = transport_weights[i];
    UnitTypeProps[i].ship_sink_attack    = ship_sink_atks[i];
    UnitTypeProps[i].ship_hull_strength  = ship_hulls[i];
    UnitTypeProps[i].unit_class_flags    = class_flags[i];
  }

  /* Authentic initial 1492 Royal Expeditionary Force baseline (before REF buildup!):
   *   Regulars = 15 + 3*difficulty, Cavalry = 8 + 2*difficulty,
   *   Man-O-Wars = 4 + difficulty, Artillery = 4 + difficulty.
   *   In real Colonization, grow_royal_expeditionary_force() grows this further
   *   every 1800 royal tax/progress throughout the game! */
  if (ds && (br_rd_u16(ds, 0x53DAU) != 0 || br_rd_u16(ds, 0x53DCU) != 0)) {
    royal_force_counts[0] = (int16_t)br_rd_u16(ds, 0x53DAU);
    royal_force_counts[1] = (int16_t)br_rd_u16(ds, 0x53DCU);
    royal_force_counts[2] = (int16_t)br_rd_u16(ds, 0x53DEU);
    royal_force_counts[3] = (int16_t)br_rd_u16(ds, 0x53E0U);
  } else {
    royal_force_counts[0] = (int16_t)(15 + (int16_t)difficulty * 3);
    royal_force_counts[1] = (int16_t)(8 + (int16_t)difficulty * 2);
    royal_force_counts[2] = (int16_t)(4 + (int16_t)difficulty);
    royal_force_counts[3] = (int16_t)(4 + (int16_t)difficulty);
  }

  /* Authentic Foreign Intervention force pool (unlocked via Liberty Bells during war) */
  foreign_force_counts[0] = 6; /* Regulars */
  foreign_force_counts[1] = 3; /* Cavalry */
  foreign_force_counts[2] = 3; /* Man-O-Wars */
  foreign_force_counts[3] = 2; /* Artillery */

  session_flags = 0;
  game_options_high = 0;
  hint_flags = 0;
  debug_reveal = 0;
  rebel_percent_global = 0;
  royal_nation = -1;
  independence_ally = -1;
  mercenary_nation = -1;
  rebel_sentiment_decade = 0;
  current_nation = &Nation[active_nation & 3U];
  current_native_nation = &NativeNation[0];
  current_native_id = 0;
  ovl16_prng_state = 0x17761492U;

  /* Hydrate NativeNation[8] tech levels (Inca=3, Aztec=3, Arawak..Tupi=0..2) */
  for (i = 0; i < 8; ++i) {
    NativeNation[i].tech_level = (uint8_t)((i < 2) ? 3 : ((i < 5) ? 1 : 0));
  }

  /* Hydrate ovl_20 surface dimensions & terrain settlement scores (DS:0x2F79 = DS:0x2F76+3) */
  ovl20_plane_bytes = (uint16_t)(map_size_x * map_size_y);
  ovl20_terrain_surface.height = map_size_y; ovl20_terrain_surface.stride = map_size_x;
  ovl20_land_surface.height    = map_size_y; ovl20_land_surface.stride    = map_size_x;
  ovl20_region_surface.height  = map_size_y; ovl20_region_surface.stride  = map_size_x;
  ovl20_shape_surface.height   = map_size_y; ovl20_shape_surface.stride   = map_size_x;
  for (i = 0; i < 28 * 16 - 3; ++i) {
    ovl20_terrain_score[i] = terrain_movement_cost_table[i + 3];
  }
  /* Build real 15x18 coarse land & sea pathfinding link graphs for ovl_19! */
  ovl_bridge_vsync_ticks = 0;
  creation_counter = 0;
  creation_kind_byte = 0;
  creation_state_76 = 0;
  creation_owner_byte = 0;
  creation_owner_copy = 0;
  creation_state_79 = 0;
  creation_enabled = 0;
  creation_state_7d = 0;
  movement_status = 0;
  blocking_unit = -1;
  movement_random_seed = 0x1492;
  path_unit_type = 0;
  path_cost_override = 0;
  path_nation_filter = -1;
  path_cursor_x = 0;
  path_cursor_y = 0;
  path_end_score = 0;
  queue_write = 0;
  queue_read = 0;
  coarse_ref_x = 0;
  coarse_ref_y = 0;
  br_zero(local_scores, sizeof(local_scores));
  br_zero(coarse_scores, sizeof(coarse_scores));
  br_zero(coarse_sea_edges, sizeof(coarse_sea_edges));
  br_zero(coarse_land_edges, sizeof(coarse_land_edges));
  br_zero(path_queue_x, sizeof(path_queue_x));
  br_zero(path_queue_y, sizeof(path_queue_y));
  br_zero(ovl20_coarse_occupied, sizeof(ovl20_coarse_occupied));
  cached_cursor_x = -1;
  cached_cursor_y = -1;
  {
    extern void ovl_ai_bridge_init(void);
    extern void ovl_single_source_sync_ds(void);
    ovl_ai_bridge_init();
    ovl_single_source_sync_ds();
  }
  ovl20_build_region_links();
}
