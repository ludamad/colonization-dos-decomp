/* Runtime bridge & headless UI shims to link REAL src/overlays/ovl_04.c
 * (European market pricing, dynamic supply/demand pressure, Dutch price
 * resistance, royal taxation, boycotts, cargo buy/sell, and Europe harbor
 * unit recruitment/purchases) with seg001, seg002, ovl_03, ovl_08, ovl_18. */
#include "trade_route_harness.h"

/* ============================================================================
 * 1. Exact Ovl04 DS struct layouts (mirrors src/overlays/ovl_04.c)
 * ============================================================================ */
struct Ovl04NationState {
  uint8_t flags;
  int8_t tax_rate;
  uint8_t recruit[3];
  uint8_t king_fund_count;
  uint8_t recruit_count;
  uint8_t father_flag_bytes[5];
  uint16_t liberty_bells_total;
  uint16_t liberty_bells_last_turn;
  int16_t last_tax_delta;
  int16_t current_father;
  uint8_t field_14;
  uint8_t field_15;
  int16_t field_16;
  uint8_t field_18;
  uint8_t field_19;
  uint8_t field_1a;
  uint8_t field_1b[3];
  uint16_t artillery_purchased;
  uint16_t boycott_bitmap;
  int32_t royal_tax_collected;
  int32_t net_trade_proceeds;
  int32_t gold;
  int16_t crosses;
  int16_t crosses_needed;
  uint8_t sea_entry_x;
  uint8_t sea_entry_y;
  uint8_t field_34[12];
  uint8_t field_40[4];
  uint8_t recruit_lfsr_state;
  uint8_t recruit_lfsr_offset;
  int16_t field_46;
  uint8_t field_48;
  uint8_t field_49;
  int16_t field_4a;
  int8_t market_price[16];
  int16_t price_pressure[16];
  int32_t trade_value[16];
  int32_t trade_volume_total[16];
  int32_t trade_volume_recent[16];
};

struct Ovl04CommodityMarket {
  int8_t start_price_min;
  int8_t start_price_max;
  int8_t min_price;
  int8_t max_price;
  int8_t buy_spread;
  int8_t threshold_up;
  int8_t threshold_down;
  int8_t pressure_decay;
  uint8_t volume_shift;
};

struct Ovl04ProfessionInfo {
  uint16_t title_id;
  uint16_t name_id;
  uint16_t reserved_04;
  int16_t royal_train_cost;
};

struct Ovl04PurchaseOption {
  uint8_t unit_type;
  uint8_t pad_01[2];
  int16_t base_cost;
  uint8_t pad_05;
};

struct Ovl04UnitTypeEntry {
  uint16_t name_id;
  uint8_t sprite_id;
  uint8_t pad_03[4];
  uint8_t cargo_capacity;
  uint8_t cargo_weight;
  uint8_t pad_09[5];
};

/* ============================================================================
 * 2. Authentic Colonization Europe Market Tables (DS:0x96FC, DS:0x978D, DS:0x8EA2)
 * ============================================================================ */
struct Ovl04NationState ovl04_nations[4];
struct Ovl04NationState *europe_nation_record = &ovl04_nations[0];
int16_t europe_nation_index = 0;

/* DS:0x96FC — 16 commodities (Food..Muskets): start min/max, clamp min/max,
 * buy spread, price-up/down thresholds, pressure decay, volume shift. */
struct Ovl04CommodityMarket ovl04_commodity_market[16] = {
  {  1,  3,  1,  6,  7,   3,   2,  -1,  0 }, /* 0  Food */
  {  4,  7,  3,  7,  1,   4,   6,  -8,  1 }, /* 1  Sugar */
  {  3,  5,  2,  5,  1,   4,   8, -10,  1 }, /* 2  Tobacco */
  {  2,  5,  2,  5,  1,   4,   6, -11,  1 }, /* 3  Cotton */
  {  4,  6,  2,  6,  1,   4,  20, -13,  1 }, /* 4  Furs */
  {  2,  2,  2,  2,  4,   3,   2,   0,  0 }, /* 5  Lumber */
  {  3,  6,  2,  6,  2,   2,   4,  -7,  0 }, /* 6  Ore */
  { 20, 20,  2, 20,  0,   8,   1,  -8,  2 }, /* 7  Silver */
  {  2,  3,  2, 11,  0,   3,   2,  -3,  0 }, /* 8  Horses */
  { 11, 13,  1, 20,  0,   4,   4, -12,  1 }, /* 9  Rum */
  { 11, 13,  1, 20,  0,   4,   4, -11,  1 }, /* 10 Cigars */
  { 11, 13,  1, 20,  0,   4,   4, -13,  1 }, /* 11 Cloth */
  { 11, 13,  1, 20,  0,   4,   4, -11,  1 }, /* 12 Coats */
  {  2,  3,  2, 12,  0,   2,   3,   4,  0 }, /* 13 Trade Goods */
  {  2,  2,  2,  9,  0,   2,   2,   5,  0 }, /* 14 Tools */
  {  3,  3,  2, 20,  0,   2,   2,   6,  0 }  /* 15 Muskets */
};

/* DS:0x978D — Europe ship & artillery purchase catalog */
struct Ovl04PurchaseOption ovl04_purchase_catalog[6] = {
  { 11, { 2, 255 },  500, 0 }, /* Artillery (base 500, +100 per purchase) */
  { 13, { 2, 255 }, 1000, 0 }, /* Caravel */
  { 14, { 4, 255 }, 2000, 0 }, /* Merchantman */
  { 15, { 6, 255 }, 3000, 0 }, /* Galleon */
  { 16, { 3, 255 }, 2000, 0 }, /* Privateer */
  { 17, { 8, 255 }, 5000, 0 }  /* Frigate */
};

/* DS:0x8EA2 — Royal university training costs by profession */
struct Ovl04ProfessionInfo ovl04_professions[28] = {
  { 117, 118, 1, 1100 }, { 119, 120, 2,   -1 }, { 121, 122, 2,   -1 }, { 123, 124, 2,   -1 },
  { 125, 126, 1,   -1 }, { 127, 128, 1,  700 }, { 129, 130, 1,  600 }, { 131, 132, 1,  900 },
  { 133, 134, 1, 1000 }, { 135, 136, 2, 1100 }, { 137, 138, 2, 1200 }, { 139, 140, 2, 1300 },
  { 141, 142, 2,  950 }, { 143, 144, 1, 1000 }, { 145, 146, 2, 1050 }, { 147, 148, 2,  850 },
  { 149, 150, 3, 1500 }, { 151, 152, 3, 1900 }, { 153, 154, 4,   -1 }, { 155, 156, 4,   -1 },
  { 157, 158, 1, 1200 }, { 159, 160, 2, 2000 }, { 161, 162, 1,   -1 }, { 163, 164, 2,   -1 },
  { 165, 166, 3, 1400 }, { 167, 168, 4,   -1 }, { 169, 170, 4,   -1 }, { 171, 172, 4,   -1 }
};

struct Ovl04UnitTypeEntry ovl04_unit_types[24];

/* ============================================================================
 * 3. Ovl04 DS globals & string tables
 * ============================================================================ */
int16_t europe_word_table_53ea[16];
int16_t europe_word_table_53c8[4];
int16_t europe_word_table_838c[4];
int16_t europe_difficulty_palette_ids[5];
int16_t europe_word_table_8d42[4];
int16_t ovl04_nation_adjective_ids[4];
int16_t europe_word_table_941c[4];
int16_t europe_word_table_97c0[16];
int16_t europe_word_table_9800[2];
int16_t europe_unit_type_text_ids[24];
int16_t europe_menu_string_ids[3];
int16_t ovl04_drag_hint_text_ids[32];
uint8_t ovl04_cached_sell_prices[4][16];
uint8_t ovl04_nation_tax_weight[4];
uint8_t ovl04_nation_strength[4];
uint8_t ovl04_nation_trade_matrix[4][16];

static uint8_t ovl04_font_header_buf[16] = { 8, 8, 8, 8 };
uint8_t *europe_font_metrics_89e = ovl04_font_header_buf;
uint8_t *europe_font_metrics_268a = ovl04_font_header_buf;
uint16_t ovl04_font_89e_off = 0;
uint16_t ovl04_font_89e_seg = 0;
uint16_t ovl04_sprite_atlas_off = 0;
uint16_t ovl04_sprite_atlas_seg = 0;
uint16_t ovl04_surface_desc[4];
uint8_t ovl04_text_scratch_833c[80];

int16_t europe_word_014c = 0;
int16_t ovl04_mouse_active_flag = 0;
uint8_t europe_byte_0828 = 0;
int16_t europe_word_083a = 0;
int16_t europe_word_083c = 0;
int16_t europe_word_083e = 0;
int16_t europe_word_0840 = 0;
int16_t europe_word_0892 = 0; /* 0 = headless / non-interactive Europe UI */
int16_t europe_word_0f9a = 0;
uint8_t europe_byte_0f9e = 0;
int16_t europe_word_0fa2 = 0;
int16_t europe_word_0fa4 = 0;
uint8_t europe_byte_0fa6 = 0;
uint8_t europe_byte_0fa7 = 0;
int16_t europe_word_0fc8 = 12;
int16_t europe_word_1044 = 0;
int16_t europe_word_1f5c = 0;
int16_t europe_word_1f5e = -1;
int16_t europe_word_1f66 = 0;
int16_t europe_word_1f68 = 0;
int16_t europe_word_2dac = 0;
int16_t europe_word_2dae = 0;
int16_t europe_word_2dc0 = 0;
int16_t europe_word_2dc8 = 0;
int16_t europe_word_2dcc = 0;
int16_t europe_word_2dce = 0;
int16_t europe_word_2dd0 = 0;
int16_t europe_word_2dd4 = 0;
int16_t europe_word_2dd6 = 0;
int16_t europe_word_2de8 = 0;
int16_t europe_word_2eb2 = 0;
int16_t europe_word_2eb4 = 0;
int16_t europe_word_2ec0 = 0;
int16_t europe_word_2ec8 = 0;
int16_t europe_word_2eca = 0;
int16_t europe_word_2ecc = 0;
int16_t europe_word_2ece = 0;
int16_t europe_word_2ed0 = 0;
int16_t europe_word_2ed2 = 0;
int16_t europe_word_2ed4 = 0;
int16_t europe_word_2f5e = 0;
uint8_t europe_byte_5380 = 0;
uint8_t europe_byte_5382 = 0;
uint8_t europe_byte_5383 = 0;
uint8_t europe_byte_5384 = 0;
uint8_t europe_byte_5387 = 0;
uint8_t europe_byte_538e = 0;
uint8_t europe_byte_53a6 = 0;
uint8_t europe_byte_53a7 = 0;
uint8_t europe_byte_53a8 = 0;
int16_t europe_word_53c2 = 1;
int16_t europe_word_53d0 = 0;
int16_t ovl04_word_53d2 = 4;
int16_t europe_word_839e = 0;
int16_t europe_word_83a0 = 0;
int16_t europe_word_83a2 = 0;
int16_t europe_word_83a4 = 0;
int16_t ovl04_random_seed_83a6 = 1;
int16_t europe_word_93a0 = 0;
int16_t europe_word_93aa = 0;
int16_t europe_word_93b0 = 0;
int32_t ovl04_dialog_num_0 = 0;
int16_t europe_word_9cc8 = 0;
int16_t europe_word_9e1c = 0;
int16_t europe_word_9e1e = 0;
int16_t europe_word_9e20 = 0;
int16_t europe_word_9e22 = 0;
int16_t europe_word_9e24 = 0;
int16_t europe_word_9e26 = 0;
int16_t europe_word_9e28 = 0;
int16_t europe_word_9e2a = 0;
int16_t europe_word_9e2c = 0;
int16_t europe_word_9e2e = 0;
uint32_t ovl04_blink_deadline = 0;
uint32_t ovl04_press_deadline = 0;
int16_t europe_word_9e38 = 0;
int16_t europe_word_9e3a = 0;
int16_t europe_word_9e3c = 0;
int16_t europe_cursor_visible = 0;
int16_t europe_word_9e40 = 0;
int16_t europe_word_9e42 = 0;
int16_t europe_word_9e44 = 0;

/* Input/screen/audio globals referenced by ovl_04 UI loop */
int16_t audio_paused = 0;
int16_t mouse_any_event = 0;
int16_t mouse_button_selector = 0;
int16_t mouse_click_event = 0;
int16_t mouse_new_press = 0;
int16_t mouse_previous_buttons = 0;
int16_t mouse_x = 0;
int16_t mouse_y = 0;
uint16_t screen_height = 200;
uint16_t screen_width = 320;

/* String keys */
uint8_t ovl04_str_game[8] = "GAME";
uint8_t ovl04_str_priceup[12] = "PRICEUP";
uint8_t ovl04_str_pricedown[12] = "PRICEDOWN";
uint8_t ovl04_str_0fc3[8] = " ";
uint8_t ovl04_str_0fc5[8] = " ";
uint8_t ovl04_str_0fca[8] = " ";
uint8_t ovl04_str_0fcc[8] = " ";
uint8_t ovl04_str_0fd7[8] = " ";
uint8_t ovl04_str_0fd9[8] = " ";
uint8_t ovl04_str_0fef[8] = " ";
uint8_t ovl04_str_0ff1[8] = " ";
uint8_t ovl04_str_1015[16] = "BUY";
uint8_t ovl04_str_1027[16] = "SELL";
uint8_t ovl04_str_1033[16] = "GOLD";
uint8_t ovl04_str_103a[16] = "TAX";
uint8_t ovl04_str_1046[8] = " ";
uint8_t ovl04_str_1048[16] = "ARM";
uint8_t ovl04_str_1054[16] = "DISARM";
uint8_t ovl04_str_105f[16] = "MOUNT";
uint8_t ovl04_str_106a[16] = "EQUIP";
uint8_t ovl04_str_107f[16] = "TRAIN";
uint8_t ovl04_str_10bc[16] = "SAIL";
uint8_t ovl04_str_10c9[16] = "WAIT";
uint8_t ovl04_str_10d4[16] = "RECRUIT";
uint8_t ovl04_str_10dd[16] = "PURCHASE";
uint8_t ovl04_str_10e7[16] = "EUROPE";
uint8_t ovl04_str_111a[16] = "KING";
uint8_t ovl04_str_111f[16] = "BOYCOTT";
uint8_t ovl04_str_1134[16] = "ARREARS";
uint8_t ovl04_str_113f[16] = "PARTY";
uint8_t ovl04_str_1155[16] = "WAR";
uint8_t ovl04_str_1166[16] = "PEACE";
uint8_t ovl04_str_1190[16] = "IMMIG";
uint8_t ovl04_str_1197[16] = "DOCK";
uint8_t ovl04_str_countries[16] = "COUNTRIES";
uint8_t ovl04_str_countries2[16] = "COUNTRIES2";
uint8_t ovl04_str_europearm[16] = "EUROPEARM";
uint8_t ovl04_str_europeshipclick[20] = "EUROPESHIPCLICK";
uint8_t ovl04_str_howmuch3[12] = "HOWMUCH3";
uint8_t ovl04_str_howmuch4[12] = "HOWMUCH4";
uint8_t ovl04_str_howmuch5[12] = "HOWMUCH5";
uint8_t ovl04_str_kingfund[12] = "KINGFUND";
uint8_t ovl04_str_kinglower[12] = "KINGLOWER";
uint8_t ovl04_str_kingnavact[12] = "KINGNAVACT";
uint8_t ovl04_str_kingno[12] = "KINGNO";
uint8_t ovl04_str_kingnothing[16] = "KINGNOTHING";
uint8_t ovl04_str_kingraise[12] = "KINGRAISE";
uint8_t ovl04_str_kingrecruit[16] = "KINGRECRUIT";
uint8_t ovl04_str_kingstampact[16] = "KINGSTAMPACT";
uint8_t ovl04_str_kingtax[12] = "KINGTAX";
uint8_t ovl04_str_lostcity0[12] = "LOSTCITY0";
uint8_t ovl04_str_ordinal[12] = "ORDINAL";
uint8_t ovl04_str_purchase[12] = "PURCHASE";
uint8_t ovl04_str_recruit[12] = "RECRUIT";
uint8_t ovl04_str_recruitchoose[16] = "RECRUITCHOOSE";
uint8_t ovl04_str_sailaway[12] = "SAILAWAY";
uint8_t ovl04_str_slash[4] = "/";
uint8_t ovl04_str_tutorial17[16] = "TUTORIAL17";
uint8_t ovl04_str_tutorial18[16] = "TUTORIAL18";

/* ============================================================================
 * 4. REAL cross-module bridges (seg001, seg002, ovl_03, ovl_08)
 * ============================================================================ */
extern void ovl03_update_nation_treasury(uint16_t nation, int32_t delta);
extern int32_t ovl08_get_colony_treasury(int16_t nation);
extern void sort_route_cargo(int16_t count, int16_t *scores, uint8_t *slots);

void ovl04_update_nation_treasury(int16_t nation, int32_t delta) {
  if (nation >= 0 && nation < 4) {
    ovl04_nations[nation].gold += delta;
    ovl03_update_nation_treasury((uint16_t)nation, delta);
  }
}

void europe_debit_nation(int16_t nation, int32_t cost) {
  ovl04_update_nation_treasury(nation, -cost);
}

int32_t ovl04_get_colony_treasury(int16_t nation) {
  if (nation < 0 || nation >= 4) return 0;
  return ovl04_nations[nation].gold;
}

void europe_load_cargo(int16_t unit, int16_t commodity, int16_t quantity) {
  distribute_cargo_to_unit((uint8_t)unit, (uint8_t)commodity, (uint8_t)quantity);
}

void ovl04_distribute_cargo_to_unit(int16_t unit_idx, int16_t commodity, int16_t amount) {
  distribute_cargo_to_unit((uint8_t)unit_idx, (uint8_t)commodity, (uint8_t)amount);
}

int16_t ovl04_calc_colony_slot_score(int16_t unit_idx, int16_t commodity, int16_t *out_capacity) {
  return calc_colony_slot_score((uint8_t)unit_idx, (uint8_t)commodity, out_capacity);
}

int16_t ovl04_find_scored_unit_by_id(int16_t unit_idx, int16_t commodity) {
  return find_scored_unit_by_id((uint8_t)unit_idx, (uint8_t)commodity);
}

int16_t ovl04_sorted_list_reindex(int16_t unit_idx, int16_t slot) {
  return sorted_list_reindex((uint8_t)unit_idx, (uint8_t)slot);
}

int16_t ovl04_get_sorted_pos(int16_t unit_idx, int16_t slot) {
  return get_sorted_pos((uint8_t)unit_idx, (uint8_t)slot);
}

int16_t ovl04_get_nibble(int16_t unit_idx, int16_t slot) {
  return get_nibble((uint8_t)unit_idx, (uint8_t)slot);
}

int16_t ovl04_create_unit(int16_t unit_type, int16_t nation, int16_t x, int16_t y) {
  return create_unit((uint8_t)unit_type, (uint8_t)nation, (uint8_t)x, (uint8_t)y);
}

void ovl04_move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y) {
  move_unit_to_tile((uint8_t)unit_idx, (uint8_t)x, (uint8_t)y);
}

void ovl04_move_and_continue_unit(int16_t unit_idx, int16_t x, int16_t y) {
  move_and_continue_unit((uint8_t)unit_idx, (uint8_t)x, (uint8_t)y);
}

void ovl04_disband_excess_sea_units(int16_t unit_idx) {
  disband_excess_sea_units((uint8_t)unit_idx);
}

int16_t ovl04_find_unit_list_tail(int16_t unit_idx) {
  return find_unit_chain_tail_a((uint8_t)unit_idx);
}

int16_t ovl04_get_unit_prev_idx(int16_t unit_idx) {
  return get_unit_next_link((uint8_t)unit_idx);
}

void ovl04_relink_unit_to_chain_head(int16_t unit_idx) {
  relink_unit_to_chain_head((uint8_t)unit_idx);
}

void ovl04_place_unit_at_own_coords(int16_t unit_idx) {
  if (unit_idx >= 0 && unit_idx < (int16_t)unit_count) {
    link_unit_at_tile((uint8_t)unit_idx, Unit[unit_idx].x, Unit[unit_idx].y);
  }
}

int16_t ovl04_get_unit_cargo_sprite(int16_t unit_idx) {
  return (unit_idx >= 0 && unit_idx < (int16_t)unit_count) ? (int16_t)Unit[unit_idx].sprite : 0;
}

int16_t ovl04_get_unit_type_capability(int16_t unit_idx, int16_t query) {
  return get_unit_type_capability((uint8_t)unit_idx, (enum UnitChainQuery)query);
}

int16_t ovl04_get_nation_bit_flag(int16_t nation, int16_t bit_idx) {
  return get_nation_bit_flag((uint8_t)nation, (uint8_t)bit_idx);
}

int16_t ovl04_colony_flag_byte_get(int16_t a, int16_t b) {
  return colony_flag_byte_get((uint8_t)a, (uint8_t)b);
}

void ovl04_colony_flag_or_set(int16_t a, int16_t b, int16_t m) {
  colony_flag_or_set((uint8_t)a, (uint8_t)b, (uint8_t)m);
}

void ovl04_colony_flag_and_clear(int16_t a, int16_t b, int16_t m) {
  colony_flag_and_clear((uint8_t)a, (uint8_t)b, (uint8_t)m);
}

int16_t ovl04_get_colony_owner_status(int16_t a, int16_t b) {
  (void)b;
  return get_colony_owner_status((uint8_t)a);
}

int16_t ovl04_get_type_value_b_cached(int16_t n) {
  return get_type_value_b_cached((uint8_t)n);
}

int16_t ovl04_unit_type_check_c(int16_t prof) {
  return unit_type_check_c((uint8_t)prof);
}

int16_t ovl04_clamp_value(int16_t value, int16_t min_val, int16_t max_val) {
  if (value < min_val) return min_val;
  if (value > max_val) return max_val;
  return value;
}

int16_t ovl04_validate_range(int16_t value, int16_t limit) {
  return (value >= 0 && value < limit) ? 1 : 0;
}

int16_t ovl04_random_in_range(int16_t low, int16_t high) {
  return random_in_range((uint8_t)low, (uint8_t)high);
}

void ovl04_seed_rng(int16_t seed) { (void)seed; }

void ovl04_sorted_insert_words(int16_t count, int16_t *keys, uint8_t *values) {
  sort_route_cargo(count, keys, values);
}

int16_t ovl_08_thunk_11D0__far_191F_01D0(int16_t unit_index, int16_t europe) {
  return unload_best_cargo(unit_index, europe);
}

void ovl_08_thunk_1EC2__far_191F_0EC2(int16_t unit_index) {
  depart_from_europe(unit_index);
}

/* ============================================================================
 * 5. Headless UI / Graphics / Dialog / Audio no-op stubs for ovl_04
 * ============================================================================ */
int16_t append_formatted_words_with_suffix(uint8_t *b, uint16_t lo, uint16_t hi) { (void)b; (void)lo; (void)hi; return 0; }
uint8_t *crt_format_word_into_buffer(int16_t v, uint8_t *b, int16_t r) { (void)v; (void)r; if (b) b[0] = 0; return b; }
uint16_t crt_util_0DA12(uint8_t *t) { (void)t; return 0; }
void europe_append_far_text(uint8_t *t) { (void)t; }
void europe_append_format(uint8_t *b, uint16_t id) { (void)b; (void)id; }
void europe_blit_rect(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g, int16_t h, int16_t i, int16_t j, int16_t k, int16_t l) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; (void)i; (void)j; (void)k; (void)l; }
void europe_draw_background_layer(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; }
void europe_draw_centered_text(uint8_t *t, int16_t x, int16_t w, int16_t r, int16_t c) { (void)t; (void)x; (void)w; (void)r; (void)c; }
int16_t europe_draw_text(uint8_t *t, int16_t x, int16_t y, int16_t c) { (void)t; (void)x; (void)y; (void)c; return 0; }
int16_t europe_measure_string(uint8_t *t) { (void)t; return 8; }
void europe_render_buffer_text(uint8_t *t, int16_t x, int16_t y, int16_t c, int16_t r) { (void)t; (void)x; (void)y; (void)c; (void)r; }
void europe_render_dialog(int16_t r, uint8_t *t) { (void)r; (void)t; }
void europe_restore_clip(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
int16_t europe_show_king_message(uint8_t *r, uint8_t *k, int16_t v) { (void)r; (void)k; (void)v; return 0; }
void init_timer_deadline_body(uint16_t m, uint16_t lo, uint16_t hi) { (void)m; (void)lo; (void)hi; }
uint8_t *itoa(int16_t v, uint8_t *b, int16_t r) { (void)v; (void)r; if (b) b[0] = 0; return b; }
void ovl_05_thunk_13AA__far_191F_03AA(int16_t a) { (void)a; }
void ovl_05_thunk_13B8__far_191F_03B8(int16_t a) { (void)a; }
void ovl_05_thunk_13C6__far_191F_03C6(int16_t a) { (void)a; }
void ovl_05_thunk_13D4__far_191F_03D4(int16_t a) { (void)a; }
void ovl_05_thunk_13E2__far_191F_03E2(int16_t a) { (void)a; }
void ovl_05_thunk_13F0__far_191F_03F0(int16_t a) { (void)a; }
void ovl_05_thunk_13FE__far_191F_03FE(int16_t a) { (void)a; }
void ovl_05_thunk_140C__far_191F_040C(int16_t a) { (void)a; }
void ovl_05_thunk_141A__far_191F_041A(int16_t a) { (void)a; }
int16_t ovl_21_thunk_195E__far_191F_095E(void) { return 0; }
int16_t ovl_21_thunk_196C__far_191F_096C(void) { return 0; }
void ovl_22_thunk_18DE__far_191F_08DE(int16_t a) { (void)a; }
void ovl_22_thunk_1934__far_191F_0934(int16_t a) { (void)a; }
void ovl_22_thunk_1942__far_191F_0942(int16_t a) { (void)a; }
int16_t ovl_23_thunk_03FE(uint8_t *k) { (void)k; return 0; }
void ovl_23_thunk_09AE(int16_t a, int32_t b) { (void)a; (void)b; }
int16_t ovl_23_thunk_116A(struct Ovl23Dialog *d) { (void)d; return 0; }
struct Ovl23Choice *ovl_23_thunk_1176(struct Ovl23Dialog *d, uint8_t *t, int16_t id) { (void)d; (void)t; (void)id; return 0; }
void ovl_23_thunk_11B6(struct Ovl23Dialog *d, int16_t id, int16_t dis) { (void)d; (void)id; (void)dis; }
int16_t ovl_23_thunk_1436(uint8_t *g, int16_t m, uint8_t *k) { (void)g; (void)m; (void)k; return 0; }
void ovl_23_thunk_1910(uint8_t *t, uint8_t *o) { (void)t; if (o) o[0] = 0; }
void ovl_23_thunk_1AC8__far_191F_0AC8(uint16_t a, uint16_t b, uint16_t c) { (void)a; (void)b; (void)c; }
int16_t ovl_23_thunk_1AD4__far_191F_0AD4(uint8_t *k) { (void)k; return 0; }
int16_t ovl_24_thunk_0422(uint8_t *a, uint8_t *b, int16_t c) { (void)a; (void)b; (void)c; return 0; }
int16_t ovl_26_thunk_05B6(int16_t slot) { (void)slot; return 0; }
uint16_t ovl_27_thunk_187A__far_191F_087A(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return 0; }
uint8_t *ovl_dispatch_52(uint8_t *p) { return p; }
uint8_t *ovl_dispatch_55(uint8_t *p) { return p; }
uint8_t *ovl_dispatch_5C(uint8_t *p) { return p; }
void ovl04_append_string_id(int16_t id) { (void)id; }
void ovl04_append_unit_type_format(uint8_t *b, uint16_t id) { (void)b; (void)id; }
int16_t ovl04_calc_string_pixel_width(int16_t s, uint8_t *t, uint16_t fo, uint16_t fs) { (void)s; (void)t; (void)fo; (void)fs; return 8; }
void ovl04_call_chain_63F4_01E8(int16_t a, int16_t b) { (void)a; (void)b; }
void ovl04_call_chain_63F4_01FC(int16_t a) { (void)a; }
int16_t ovl04_check_rect_contains(int16_t x, int16_t y, int16_t w, int16_t h) { (void)x; (void)y; (void)w; (void)h; return 0; }
void ovl04_dialog_add_image(struct Ovl23Dialog *d, uint16_t ao, uint16_t as, int16_t sp, int16_t a, int16_t b, int16_t c) { (void)d; (void)ao; (void)as; (void)sp; (void)a; (void)b; (void)c; }
void ovl04_dialog_free(struct Ovl23Dialog *d) { (void)d; }
void ovl04_draw_centered_dialog_text(uint8_t *t, int16_t x, int16_t w, int16_t y, int16_t c1, int16_t c2) { (void)t; (void)x; (void)w; (void)y; (void)c1; (void)c2; }
void ovl04_draw_hline_clipped(int16_t a, int16_t b, int16_t c, int16_t d, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3) { (void)a; (void)b; (void)c; (void)d; (void)s0; (void)s1; (void)s2; (void)s3; }
void ovl04_draw_rect_outline(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)s0; (void)s1; (void)s2; (void)s3; }
void ovl04_draw_sprite_clipped(uint16_t *s, int16_t sp, int16_t x, int16_t y, uint16_t ao, uint16_t as) { (void)s; (void)sp; (void)x; (void)y; (void)ao; (void)as; }
void ovl04_draw_sprite_scaled(uint16_t *s, int16_t sp, int16_t x, int16_t sc, int16_t y, uint16_t ao, uint16_t as) { (void)s; (void)sp; (void)x; (void)sc; (void)y; (void)ao; (void)as; }
void ovl04_draw_vline_clipped(int16_t a, int16_t b, int16_t c, int16_t d, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3) { (void)a; (void)b; (void)c; (void)d; (void)s0; (void)s1; (void)s2; (void)s3; }
void ovl04_fill_rect_solid(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)s0; (void)s1; (void)s2; (void)s3; }
void ovl04_format_and_print_int(int16_t v) { (void)v; }
void ovl04_render_cursor_to_buffer(int16_t a, int16_t b, int16_t c) { (void)a; (void)b; (void)c; }
void ovl04_render_font_string(uint16_t *s, int16_t x, int16_t y, int16_t sp, uint8_t *t, uint16_t fo, uint16_t fs) { (void)s; (void)x; (void)y; (void)sp; (void)t; (void)fo; (void)fs; }
void ovl04_render_sprite_with_shadow(int16_t sp, int16_t m, uint16_t ao, uint16_t as) { (void)sp; (void)m; (void)ao; (void)as; }
int16_t ovl04_sprite_atlas_width(uint16_t ao, uint16_t as, int16_t off) { (void)ao; (void)as; (void)off; return 16; }
int16_t ovl04_status_text_dialog(uint8_t *k, int16_t m) { (void)k; (void)m; return 0; }
int16_t poll_timer_deadline(void) { return 1; }
int16_t promote_unit_in_stack(int16_t u, int16_t m) { (void)u; (void)m; return 0; }
int16_t read_bios_shift_keys(void) { return 0; }
int16_t read_keyboard_shift_state(void) { return 0; }
int16_t render_text_dialog(uint8_t a, uint8_t b, uint8_t c) { (void)a; (void)b; (void)c; return 0; }
void render_unit_tile(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
void set_font_colors(uint16_t a, uint16_t b, uint16_t c, uint16_t d) { (void)a; (void)b; (void)c; (void)d; }
void set_music_driver(void) {}
void set_quad_2CCA(uint16_t a, uint16_t b, uint16_t c, uint16_t d) { (void)a; (void)b; (void)c; (void)d; }
void wait_for_mouse_release(uint16_t b) { (void)b; }

/* ============================================================================
 * 6. Helper API for trade_route_harness.c to initialize/sync ovl04 state
 * ============================================================================ */
void ovl04_shim_reset(const uint8_t *ds) {
  int n, c, i;
  uint8_t *p = (uint8_t *)ovl04_nations;
  for (i = 0; i < (int)sizeof(ovl04_nations); ++i) p[i] = 0;

  for (n = 0; n < 4; ++n) {
    ovl04_nations[n].tax_rate = 0;
    ovl04_nations[n].gold = 0;
    ovl04_nations[n].boycott_bitmap = 0;
    ovl04_nations[n].sea_entry_x = 1;
    ovl04_nations[n].sea_entry_y = 32;
    ovl04_nations[n].recruit[0] = 19; /* Free Colonist */
    ovl04_nations[n].recruit[1] = 20; /* Hardy Pioneer */
    ovl04_nations[n].recruit[2] = 21; /* Veteran Soldier */
    for (c = 0; c < 16; ++c) {
      /* In ovl_04.c: sell price = market_price - 1, so market_price = cached_bid + 1 */
      uint8_t bid = ds[0x84BCU + (uint32_t)n * 16U + (uint32_t)c];
      ovl04_nations[n].market_price[c] = (int8_t)(bid + 1U);
      ovl04_cached_sell_prices[n][c] = bid;
    }
  }
  for (i = 0; i < 24; ++i) {
    uint32_t base = 0x5230UL + (uint32_t)i * 14UL;
    ovl04_unit_types[i].name_id = (uint16_t)(ds[base] | ((uint16_t)ds[base + 1U] << 8));
    ovl04_unit_types[i].sprite_id = ds[base + 2U];
    ovl04_unit_types[i].cargo_capacity = ds[base + 7U];
    ovl04_unit_types[i].cargo_weight = ds[base + 8U];
  }
  for (c = 0; c < 16; ++c) europe_word_table_53ea[c] = 1000;
  europe_word_0892 = 0; /* headless */
  select_europe_nation((int16_t)(active_nation & 3U));
}

void ovl04_shim_set_price(uint8_t nation, int16_t cargo, uint8_t bid_price) {
  if (nation < 4 && cargo >= 0 && cargo < 16) {
    ovl04_nations[nation].market_price[cargo] = (int8_t)(bid_price + 1U);
    ovl04_cached_sell_prices[nation][cargo] = bid_price;
  }
}

void ovl04_shim_set_boycott(uint8_t nation, int16_t cargo, int boycotted) {
  if (nation < 4 && cargo >= 0 && cargo < 16) {
    uint16_t bit = (uint16_t)(1U << (uint16_t)cargo);
    if (boycotted) ovl04_nations[nation].boycott_bitmap |= bit;
    else ovl04_nations[nation].boycott_bitmap &= (uint16_t)~bit;
  }
}

void ovl04_shim_set_treasury(uint8_t nation, int32_t gold) {
  if (nation < 4) ovl04_nations[nation].gold = gold;
}

void ovl04_shim_set_tax_rate(uint8_t nation, uint8_t tax_pct) {
  if (nation < 4) ovl04_nations[nation].tax_rate = (int8_t)tax_pct;
}

int16_t ovl04_shim_get_price_pressure(uint8_t nation, int16_t cargo) {
  if (nation >= 4 || cargo < 0 || cargo >= 16) return 0;
  return ovl04_nations[nation].price_pressure[cargo];
}

int32_t ovl04_shim_get_tax_collected(uint8_t nation) {
  if (nation >= 4) return 0;
  return ovl04_nations[nation].royal_tax_collected;
}

int16_t ovl04_shim_purchase_unit(uint8_t nation, int16_t catalog_idx) {
  int16_t cost;
  uint8_t utype;
  uint8_t dock;
  int16_t u;
  if (nation >= 4 || catalog_idx < 0 || catalog_idx >= 6) return -1;
  select_europe_nation((int16_t)nation);
  utype = ovl04_purchase_catalog[catalog_idx].unit_type;
  cost = ovl04_purchase_catalog[catalog_idx].base_cost;
  if (utype == 11) { /* Artillery surcharge: +100g per previous purchase */
    cost = (int16_t)(cost + (int16_t)ovl04_nations[nation].artillery_purchased * 100);
  }
  if (ovl04_nations[nation].gold < (int32_t)cost) return -1;
  ovl04_update_nation_treasury((int16_t)nation, -(int32_t)cost);
  if (utype == 11) ++ovl04_nations[nation].artillery_purchased;
  dock = (uint8_t)(int8_t)((int16_t)nation - 20);
  u = tr_spawn_unit(utype, nation, dock, dock);
  return u;
}

int16_t ovl04_shim_recruit_specialist(uint8_t nation, uint8_t profession_id) {
  int16_t cost;
  int16_t u;
  if (nation >= 4 || profession_id >= 28) return -1;
  cost = ovl04_professions[profession_id].royal_train_cost;
  if (cost <= 0) return -1;
  select_europe_nation((int16_t)nation);
  if (ovl04_nations[nation].gold < (int32_t)cost) return -1;
  ovl04_update_nation_treasury((int16_t)nation, -(int32_t)cost);
  /* Calls REAL ovl_04.c::create_europe_unit(profession_id)! */
  u = create_europe_unit((int16_t)profession_id);
  if (u >= 0) {
    Unit[u].profession = profession_id;
    if (Unit[u].type == TR_UNIT_PIONEER) Unit[u].aux_16 = 100; /* 100 tools */
  }
  return u;
}
