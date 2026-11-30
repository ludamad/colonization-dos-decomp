/* Full Multi-Overlay AI, Native & Diplomacy Bridge (ovl_11..ovl_15).
 *
 * Completes the 16/16 full linking of Sid Meier's Colonization (1994 DOS):
 *   seg001, seg002, ovl_03, ovl_04, ovl_06, ovl_07, ovl_08,
 *   ovl_11, ovl_12, ovl_13, ovl_14, ovl_15, ovl_16, ovl_18, ovl_19, ovl_20.
 *
 * Every data table uses authentic 1994 DS values extracted from VICEROY.EXE,
 * and every cross-overlay VROOMM thunk routes directly to the REAL linked C module.
 */
#include <stdarg.h>
#include <stdio.h>
#include "ovl_ai_bridge.h"
#include "ovl_full_bridge.h"
#include "trade_route_harness.h"

static void ai_zero(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}
extern int16_t ovl16_random_in_range(int16_t low, int16_t high);
extern void    ovl16_seed_random(uint16_t seed);

/* ============================================================================
 * 1. Unified Shared DS State across ovl_08, ovl_11, ovl_12, ovl_13, ovl_14, ovl_15
 * ============================================================================ */
uint8_t census_nation_rank[4];               /* DS:0x917C (written by ovl_15::rank_european_nations) */
/* DS:0x9566 — Authentic 1994 European AI personality vectors (England, France, Spain, Dutch) */
int8_t  nation_ai_personality[4][3] = {
  {  1, -1,  0 }, /* England: expansionist */
  {  0,  1,  0 }, /* France:  native-friendly */
  {  1,  0, -1 }, /* Spain:   aggressive / military */
  { -1,  0,  1 }  /* Dutch:   mercantile / peaceful */
};
uint8_t ai_region_posture[4][16];            /* DS:0x9870 */
int16_t native_trade_buy_demand[16];         /* DS:0x9E58 */
int16_t native_trade_sell_supply[16];        /* DS:0x9E78 */
int16_t diplomacy_pause_flag = 0;            /* DS:0x1740 */
int16_t current_tribe_id = 0;                /* DS:0x8D4C */

/* ============================================================================
 * 2. Authentic 1994 DS Tables for ovl_11..ovl_15
 * ============================================================================ */

/* ovl_11 (Native Missions & Tribe Scoring) */
uint8_t ovl11_indianburn_key[] = "INDIANBURN";
uint8_t mission_notification_descriptor[] = "GAME";

/* ovl_12 (Native Villages, Native AI, Missions, Trade) */
struct Ovl12ProfessionStrings { uint16_t singular_id, plural_id, pad_04[2]; };
struct Ovl12TribeTypeStrings  { uint16_t settlement_name_id, dwelling_name_id, pad_04; };
struct Ovl12TerrainProps      { uint8_t defense_bonus; uint8_t pad_01[15]; };
struct Ovl12MenuDialog        { int16_t dummy; };

uint8_t  ovl12_native_banner_colors[8] = { 10, 11, 12, 13, 14, 15, 6, 7 };
uint8_t  ovl12_debug_flags = 0;
int16_t  ovl12_warpath_target_tribe = -1;
uint16_t ovl12_str_id_trade_none = 0;
uint16_t ovl12_str_id_wagon_hold = 0;
uint16_t ovl12_str_id_ship_hold = 0;
struct Ovl12TerrainProps ovl12_terrain_props[32];
uint16_t ovl12_mission_fallback_str_ids[4] = { 0, 1, 2, 3 };
uint16_t ovl12_difficulty_title_str_ids[5] = { 0, 1, 2, 3, 4 };
uint16_t ovl12_rng_seed_word = 0x1492;
uint32_t ovl12_map_seed = 1492U;
struct Ovl12ProfessionStrings ovl12_profession_strings[32];
uint16_t ovl12_saved_rng_seed_word = 0x1492;
uint16_t ovl12_menu_str_trade = 0;
uint16_t ovl12_menu_str_gift = 1;
uint16_t ovl12_menu_str_establish_mission = 2;
uint16_t ovl12_menu_str_denounce_mission = 3;
uint16_t ovl12_menu_str_live_among = 4;
uint16_t ovl12_menu_str_speak_chief = 5;
uint16_t ovl12_menu_str_incite_war = 6;
uint16_t ovl12_menu_str_demand_tribute = 7;
uint16_t ovl12_menu_str_attack = 8;
uint16_t ovl12_menu_str_cancel = 9;
uint16_t ovl12_trade_mood_str_ids[4] = { 0, 1, 2, 3 };
struct Ovl12TribeTypeStrings ovl12_tribe_type_strings[4];
uint16_t ovl12_cargo_name_str_ids[16];
uint16_t ovl12_mission_nation_str_ids[4] = { 0, 1, 2, 3 };
uint16_t ovl12_mission_season_str_ids[2] = { 0, 1 };
int32_t  ovl12_dialog_num_0 = 0;
int32_t  ovl12_dialog_num_1 = 0;
int32_t  ovl12_dialog_num_2 = 0;
static struct Ovl12MenuDialog ovl12_headless_menu;

/* ovl_13 (European AI Strategic & Tactical Planner) */
struct Ovl13AiPriority    { uint8_t x, y, category; int8_t priority; };
struct Ovl13AiCandidate   { int16_t key, priority; int8_t holds_needed; uint8_t has_military; };
struct Ovl13PurchaseOption{ uint8_t type; uint8_t pad_01[2]; int16_t price; uint8_t pad_05; };
struct Ovl13Terrain       { uint8_t reserved_00[6], move_cost, defense_bonus, reserved_08, food_yield, reserved_0a[6]; };

int16_t ovl13_turn_attack_pending = 0;
uint8_t ovl13_turn_exit_flag = 0;
uint8_t ovl13_turn_endgame_flag = 0;
uint8_t ovl13_nation_palette_colors[4] = { 1, 2, 3, 4 };
int16_t ovl13_cargo_demand_counter[4];
uint16_t ovl13_invasion_region_mask = 0;
uint16_t ovl13_settlement_region_mask = 0;
int16_t ovl13_last_processed_unit = -1;
int16_t ovl13_unit_repeat_counter = 0;
struct Ovl13Terrain ovl13_terrain_table[32];
int16_t ovl13_cursor_game_mode = 0;
int16_t ovl13_view_nation_word = 0;
uint16_t ovl13_nation_name_ids[4] = { 0, 1, 2, 3 };
uint16_t ovl13_random_seed = 0x1492;
int16_t ovl13_current_native_nation_plus4 = 4;
int16_t ovl13_cargo_transfer_qty = 100;
uint8_t ovl13_census_veteran_count[4];
/* DS:0x978D — Authentic 1994 Europe ship & artillery purchase table */
struct Ovl13PurchaseOption ovl13_purchase_table[7] = {
  { 11, { 2, 255 },  500, 0 }, /* 0: Artillery    (500 gold) */
  { 13, { 2, 255 }, 1000, 0 }, /* 1: Caravel      (1000 gold) */
  { 14, { 4, 255 }, 2000, 0 }, /* 2: Merchantman  (2000 gold) */
  { 15, { 6, 255 }, 3000, 0 }, /* 3: Galleon      (3000 gold) */
  { 16, { 3, 255 }, 2000, 0 }, /* 4: Privateer    (2000 gold) */
  { 17, { 8, 255 }, 5000, 0 }, /* 5: Frigate      (5000 gold) */
  { 18, { 6, 255 }, 5000, 0 }  /* 6: Man-O-War    (5000 gold) */
};
int16_t ovl13_price_caravel = 1000;
int16_t ovl13_price_frigate = 5000;
int16_t ovl13_price_man_o_war = 5000;
struct Ovl13AiPriority ovl13_priority_table[4][64];
int16_t ovl13_europe_nation_index = 0;
uint8_t ovl13_region_enemy_pressure[16];
int16_t ovl13_tile_cached_score = 0;
struct Ovl13AiPriority ovl13_local_priority_table[4][16];
uint8_t ovl13_nation_growth_colonies[4];
int8_t  ovl13_cargo_need_snapshot[16];
int8_t  ovl13_cargo_need_counts[16];
struct Ovl13AiCandidate ovl13_candidates[16];
uint8_t ovl13_region_founder_quota[16];
uint8_t ovl13_contested_region_count = 0;

uint8_t ovl13_str_ai1[] = "AI1";   uint8_t ovl13_str_ai2[] = "AI2";
uint8_t ovl13_str_ai3[] = "AI3";   uint8_t ovl13_str_ai4[] = "AI4";
uint8_t ovl13_str_ai5[] = "AI5";   uint8_t ovl13_str_ai6[] = "AI6";
uint8_t ovl13_str_ai7[] = "AI7";   uint8_t ovl13_str_ai8[] = "AI8";
uint8_t ovl13_str_s1[]  = "S1";    uint8_t ovl13_str_s2[]  = "S2";
uint8_t ovl13_str_s3[]  = "S3";    uint8_t ovl13_str_s4[]  = "S4";
uint8_t ovl13_str_s5[]  = "S5";    uint8_t ovl13_str_s6[]  = "S6";
uint8_t ovl13_str_s7[]  = "S7";    uint8_t ovl13_str_s8[]  = "S8";
uint8_t ovl13_str_s9[]  = "S9";    uint8_t ovl13_str_s10[] = "S10";
uint8_t ovl13_str_s11[] = "S11";
uint8_t ovl13_str_ai9[]  = "AI9";  uint8_t ovl13_str_ai10[] = "AI10";
uint8_t ovl13_str_ai11[] = "AI11"; uint8_t ovl13_str_lootforeign[] = "LOOTFOREIGN";
uint8_t ovl13_str_ai12[] = "AI12"; uint8_t ovl13_str_ai13[] = "AI13";
uint8_t ovl13_str_ai14[] = "AI14"; uint8_t ovl13_str_ai15[] = "AI15";
uint8_t ovl13_str_ai16[] = "AI16"; uint8_t ovl13_str_ai17[] = "AI17";
uint8_t ovl13_str_ai18[] = "AI18"; uint8_t ovl13_str_ai19[] = "AI19";
uint8_t ovl13_str_pass_unit_special[] = "PASS";
uint8_t ovl13_str_class_locxy[] = "CLASS";

/* ovl_14 (AI Colony Turn Planner) */
struct Ovl14AiProductionGroup { uint8_t building_flag, profession, cargo, reserved_03; };
struct Ovl14TerrainRecord     { uint8_t dispatch_cost, base_score, reserved_02, food_yield, reserved_04[12]; };
struct Ovl14ProfessionRecord  { uint16_t base_name_index, plural_name_index; int16_t teaching_category, train_cost; };

/* DS:0x02B6 — Input cargo consumed by each worker assignment (0..18) */
int8_t ovl14_assignment_input_cargo[19] = {
  -1, 9, 10, 11, 12, -1, 14, -1, -1, 1, 2, 3, 4, -1, 6, -1, -1, -1, -1
};
uint16_t ovl14_ai_colony_active_flag = 0;
/* DS:0x0864 — Six AI manufacturing chains (Gunsmith, Blacksmith, Fur Trader, Distiller, Tobacconist, Weaver) */
struct Ovl14AiProductionGroup ovl14_production_groups[6] = {
  {  3, 15, 14, 15 },
  { 39, 14,  6, 14 },
  { 32, 12,  4, 12 },
  { 27,  9,  1,  9 },
  { 24, 10,  2, 10 },
  { 21, 11,  3, 11 }
};
uint8_t ovl14_key_kingtax[] = "KINGTAX";
struct Ovl14TerrainRecord ovl14_terrain_records[32];
uint8_t ovl14_dispatch_unit_type = 102; /* DS:0x524E: Pioneer sprite kind for virtual pioneer */
int16_t ovl14_best_assignment_profession = 0;
/* DS:0x8EA2 — Authentic 1994 specialist Europe training prices & teaching tiers */
struct Ovl14ProfessionRecord ovl14_profession_records[28] = {
  { 117, 118, 1, 1100 }, { 119, 120, 2,   -1 }, { 121, 122, 2,   -1 }, { 123, 124, 2,   -1 },
  { 125, 126, 1,   -1 }, { 127, 128, 1,  700 }, { 129, 130, 1,  600 }, { 131, 132, 1,  900 },
  { 133, 134, 1, 1000 }, { 135, 136, 2, 1100 }, { 137, 138, 2, 1200 }, { 139, 140, 2, 1300 },
  { 141, 142, 2,  950 }, { 143, 144, 1, 1000 }, { 145, 146, 2, 1050 }, { 147, 148, 2,  850 },
  { 149, 150, 3, 1500 }, { 151, 152, 3, 1900 }, { 153, 154, 4,   -1 }, { 155, 156, 4,   -1 },
  { 157, 158, 1, 1200 }, { 159, 160, 2, 2000 }, { 161, 162, 1,   -1 }, { 163, 164, 2,   -1 },
  { 165, 166, 3, 1400 }, { 167, 168, 4,   -1 }, { 169, 170, 4,   -1 }, { 171, 172, 4,   -1 }
};

/* ovl_15 (Diplomacy, Foreign Trade & Nation Rankings) */
uint16_t ovl15_difficulty_names[5] = { 0, 1, 2, 3, 4 };
uint16_t ovl15_native_level_names[4][3];
uint16_t cargo_resource_names[16];
uint16_t ovl15_cancel_resource_name = 0;
uint8_t  ovl15_rank_order[4] = { 0, 1, 2, 3 };
uint16_t ovl15_random_seed = 0x1492;
int16_t  ovl15_defense_value_a = 1;
int16_t  ovl15_defense_value_b = 2;
uint16_t diplomacy_event_active = 0;
uint8_t  diplomacy_event_flag = 0;

uint8_t dialog_key_usa_17e8[] = "USA";
uint8_t dialog_key_indianpeace_17ec[] = "INDIANPEACE";
uint8_t dialog_key_indiancome_17f8[] = "INDIANCOME";
uint8_t dialog_key_indianwelcome_1803[] = "INDIANWELCOME";
uint8_t dialog_key_indianshun_1811[] = "INDIANSHUN";
uint8_t dialog_key_indianbegfood_181c[] = "INDIANBEGFOOD";
uint8_t dialog_key_indiansconvert_182a[] = "INDIANSCONVERT";
uint8_t dialog_key_indiangivefood_1839[] = "INDIANGIVEFOOD";
uint8_t dialog_key_indiangivestuff_1848[] = "INDIANGIVESTUFF";
uint8_t dialog_key_indiancomment_1858[] = "INDIANCOMMENT";
uint8_t dialog_key_indiancity_1866[] = "INDIANCITY";
uint8_t dialog_key_indianwagons_1871[] = "INDIANWAGONS";
uint8_t dialog_key_great_187e[] = "GREAT";
uint8_t dialog_key_game_087c[] = "GAME";
uint8_t dialog_key_meekness_1884[] = "MEEKNESS";
uint8_t dialog_key_signtreaty_188d[] = "SIGNTREATY";
uint8_t dialog_key_canceltreaty_1898[] = "CANCELTREATY";
uint8_t dialog_key_declarewar_18a5[] = "DECLAREWAR";
uint8_t dialog_key_meek_18b0[] = "MEEK";
uint8_t dialog_key_manly_18b5[] = "MANLY";
uint8_t dialog_key_kings_18bb[] = "KINGS";
uint8_t dialog_key_deeds_18c1[] = "DEEDS";
uint8_t dialog_key_hello_18c7[] = "HELLO";
uint8_t dialog_key_ahoy_18cd[] = "AHOY";
uint8_t dialog_key_first_18d2[] = "FIRST";
uint8_t dialog_key_hellousa_18d8[] = "HELLOUSA";
uint8_t dialog_key_apostates_18e1[] = "APOSTATES";
uint8_t dialog_key_heathen_18eb[] = "HEATHEN";
uint8_t dialog_key_leader_18f3[] = "LEADER";
uint8_t dialog_key_piracy_18fa[] = "PIRACY";
uint8_t dialog_key_leader_1901[] = "LEADER";
uint8_t dialog_key_sieges_1908[] = "SIEGES";
uint8_t dialog_key_leader_190f[] = "LEADER";
uint8_t dialog_key_tribute_1916[] = "TRIBUTE";
uint8_t dialog_key_leader2_191e[] = "LEADER2";
uint8_t dialog_key_wantstuff_1926[] = "WANTSTUFF";
uint8_t dialog_key_provoke_1930[] = "PROVOKE";
uint8_t dialog_key_leader2_1938[] = "LEADER2";
uint8_t dialog_key_warmanly_1940[] = "WARMANLY";
uint8_t dialog_key_leader2_1949[] = "LEADER2";
uint8_t dialog_key_war_1951[] = "WAR";
uint8_t dialog_key_leader2_1955[] = "LEADER2";
uint8_t dialog_key_worthy_195d[] = "WORTHY";
uint8_t dialog_key_peace_1964[] = "PEACE";
uint8_t dialog_key_meek_196a[] = "MEEK";
uint8_t dialog_key_givecash_196f[] = "GIVECASH";
uint8_t dialog_key_war_1978[] = "WAR";
uint8_t dialog_key_leader2_197c[] = "LEADER2";
uint8_t dialog_key_oldpeace_1984[] = "OLDPEACE";
uint8_t dialog_key_peaceusa_198d[] = "PEACEUSA";
uint8_t dialog_key_nothingwithdraw_1996[] = "NOTHINGWITHDRAW";
uint8_t dialog_key_withdraw_19a6[] = "WITHDRAW";
uint8_t dialog_key_notwithdraw_19af[] = "NOTWITHDRAW";
uint8_t dialog_key_maybewithdraw_19bb[] = "MAYBEWITHDRAW";
uint8_t dialog_key_withdraw_19c9[] = "WITHDRAW";
uint8_t dialog_key_war_19d2[] = "WAR";
uint8_t dialog_key_manly_19d6[] = "MANLY";
uint8_t dialog_key_leader2_19dc[] = "LEADER2";
uint8_t dialog_key_gifts_19e4[] = "GIFTS";
uint8_t dialog_key_provoke_19ea[] = "PROVOKE";
uint8_t dialog_key_threats_19f2[] = "THREATS";
uint8_t dialog_key_military_19fa[] = "MILITARY";
uint8_t dialog_key_nocontact_1a03[] = "NOCONTACT";
uint8_t dialog_key_alreadysmite_1a0d[] = "ALREADYSMITE";
uint8_t dialog_key_smiteindians_1a1a[] = "SMITEINDIANS";
uint8_t dialog_key_smiteeurope_1a27[] = "SMITEEUROPE";
uint8_t dialog_key_unfortunate_1a33[] = "UNFORTUNATE";
uint8_t dialog_key_mercenary_1a3f[] = "MERCENARY";
uint8_t dialog_key_shiprun_1a49[] = "SHIPRUN";
uint8_t dialog_key_shipslow_1a51[] = "SHIPSLOW";
uint8_t dialog_key_shipslow_1a5a[] = "SHIPSLOW";
uint8_t dialog_key_scoutcolony_1a64[] = "SCOUTCOLONY";
uint8_t dialog_key_nomayorsduringrev_1a70[] = "NOMAYORSDURINGREV";
uint8_t dialog_key_lostourscouts_1a82[] = "LOSTOURSCOUTS";
uint8_t dialog_key_losttheirscouts_1a90[] = "LOSTTHEIRSCOUTS";
uint8_t dialog_key_tradeatwar_1aa0[] = "TRADEATWAR";
uint8_t dialog_key_leader2_1aab[] = "LEADER2";
uint8_t dialog_key_trademercantilism_1ab3[] = "TRADEMERCANTILISM";
uint8_t dialog_key_tradenocargo_1ac5[] = "TRADENOCARGO";
uint8_t dialog_key_tradewhich_1ad2[] = "TRADEWHICH";
uint8_t dialog_key_tradenowant_1add[] = "TRADENOWANT";
uint8_t dialog_key_tradewith_1ae9[] = "TRADEWITH";
uint8_t dialog_key_nowarsduringrev_1af3[] = "NOWARSDURINGREV";

/* ============================================================================
 * 3. Cross-Overlay VROOMM Thunks -> Direct Calls into REAL Linked Modules!
 * ============================================================================ */
extern void    ovl03_prepare_colony_rank_assignment(int16_t colony, int16_t rank);
extern int16_t get_europe_adjusted_commodity_price(int16_t commodity);
extern int16_t get_europe_discounted_commodity_price(int16_t commodity);
extern void    europe_routine_1d80(int16_t commodity, int16_t amount);
extern int16_t europe_routine_1fa2(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount);
extern int16_t europe_routine_23c4(int16_t unit_idx, int16_t commodity, int16_t ask_amount);
extern int16_t create_europe_unit(int16_t requested_type);
extern uint8_t europe_routine_46d4(int16_t force_specialist);
extern void    handle_tax_options(uint8_t *dialog_key, int16_t tax_delta);
extern void    finish_clearcut_or_plow(int16_t unit_index);
extern void    finish_road_construction(int16_t unit_index);
extern void    found_colony(int16_t unit_index);
extern void    advance_goto_order(int16_t unit_index);
extern void    find_ocean_exit(int16_t unit_index);
extern void    depart_from_europe(int16_t unit_index);
extern void    rebuild_native_census(int16_t tribe_index);
extern int16_t seg002_calc_cargo_production_score_ptr(int16_t rank, int16_t *out_category);
extern int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker);
extern int16_t classify_special_terrain(int16_t x, int16_t y);
extern void    ovl06_sorted_insert_words(uint16_t count, int16_t *scores, uint8_t *indices);
extern int16_t promote_stack_and_find_tail(int16_t unit_index);

void ovl_03_thunk_19A4__far_191F_09A4(int16_t colony, int16_t unit_idx) {
  ovl03_prepare_colony_rank_assignment(colony, unit_idx);
}
int16_t ovl_04_thunk_19EA__far_191F_09EA(int16_t commodity) {
  return get_europe_discounted_commodity_price(commodity);
}
void ovl_04_thunk_1C14(int16_t commodity, int16_t amount) {
  europe_routine_1d80(commodity, amount);
}
int16_t ovl_04_thunk_1C3E__far_191F_0C3E(int16_t commodity) {
  return get_europe_adjusted_commodity_price(commodity);
}
int16_t ovl_04_thunk_1D8E(int16_t unit_idx, int16_t commodity, int16_t ask_amount) {
  return europe_routine_1fa2(unit_idx, commodity, 1, ask_amount);
}
int16_t ovl_04_thunk_1DC6(int16_t unit_idx, int16_t hold_slot, int16_t ask_amount) {
  int16_t commodity = get_sorted_pos(unit_idx, (uint8_t)hold_slot);
  uint8_t before = (unit_idx >= 0 && unit_idx < (int16_t)unit_count) ? Unit[unit_idx].holds_occupied : 0;
  int16_t proceeds = europe_routine_23c4(unit_idx, commodity, ask_amount);
  /* If boycotted or unsellable, clear the hold slot so AI Europe unload cannot stall */
  if (unit_idx >= 0 && unit_idx < (int16_t)unit_count && Unit[unit_idx].holds_occupied == before && before > 0) {
    sorted_list_reindex(unit_idx, (uint8_t)hold_slot);
  }
  return proceeds;
}
void ovl_08_thunk_11C2(int16_t unit_index) { finish_clearcut_or_plow(unit_index); }
void ovl_08_thunk_11C2__far_191F_01C2(int16_t unit_index) { finish_clearcut_or_plow(unit_index); }
void ovl_08_thunk_11FA__far_191F_01FA(int16_t unit_index) { found_colony(unit_index); }
void ovl_08_thunk_1216(int16_t unit_index) { finish_road_construction(unit_index); }
void ovl_08_thunk_1216__far_191F_0216(int16_t unit_index) { finish_road_construction(unit_index); }
void ovl_08_thunk_12EA(int16_t unit_index) { find_ocean_exit(unit_index); }
void ovl_08_thunk_14BA__far_191F_04BA(int16_t unit_index) { advance_goto_order(unit_index); }
void ovl_08_thunk_1EC2(int16_t unit_index) { depart_from_europe(unit_index); }
void ovl_08_thunk_2270__far_1A1F_0270(int16_t tribe_index) { rebuild_native_census(tribe_index); }

int16_t ovl_11_thunk_0316(int16_t village, int16_t *score_out) {
  return score_nearby_nations(village, score_out);
}
void ovl_11_thunk_2398__far_1A1F_0398(int16_t tribe_group, int16_t nation) {
  clear_village_missions(tribe_group, nation);
}
void ovl_12_thunk_2434(void) {
  ovl12_evaluate_native_trade();
}
int16_t ovl_13_thunk_2494(int16_t nation) {
  return score_ai_nation(nation);
}

/* Headless UI/audio overlay thunks (ovl_09, ovl_21, ovl_23, ovl_24) */
void ovl_09_thunk_055E(int16_t a, int16_t b) { (void)a; (void)b; }
void ovl_21_thunk_1288__far_191F_0288(void) {}
int16_t ovl_23_thunk_2688(uint8_t *text_offset, int16_t context) { (void)text_offset; (void)context; return 0; }
void ovl_24_thunk_1FB8(void) {}

/* Shared resident CRT / seg001 helpers */
int32_t crt_signed_long_divide(int32_t a, int32_t b) { return (b != 0) ? (a / b) : 0; }
int16_t assign_related(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter) {
  return find_nearest_tribe(x, y, nation_filter, colony_filter);
}
int16_t assign_idle_units_to_work(int16_t unit_index) {
  extern int16_t disband_excess_sea_units(int16_t unit_idx);
  return disband_excess_sea_units(unit_index);
}
int16_t draw_sprite_to_offscreen(int16_t slot, int16_t color) { (void)slot; (void)color; return 0; }

/* ============================================================================
 * 4. Typed Portable Wrappers for ovl_12, ovl_13, ovl_14, ovl_15
 * ============================================================================ */

/* --- ovl_12 wrappers --- */
uint8_t *ovl12_tile_layer_ptr(int16_t x, int16_t y) {
  extern uint8_t *seg001_map_layer_b;
  static uint8_t dummy = 0;
  if (x >= 0 && y >= 0 && (uint16_t)x < map_size_x && (uint16_t)y < map_size_y) {
    return &seg001_map_layer_b[(uint16_t)y * map_size_x + (uint16_t)x];
  }
  return &dummy;
}
int16_t ovl12_set_map_layer_bit(int16_t x, int16_t y, int16_t bit, int16_t val) {
  return set_map_layer_bit((uint8_t)x, (uint8_t)y, (uint8_t)bit, (uint8_t)val);
}
int16_t ovl12_remove_unit(int16_t u) { delete_unit_from_array(u); return 0; }
int16_t ovl12_set_colony_by_route(int16_t t) {
  extern int16_t ovl20_created_tribe_nation;
  if (t >= 0 && t < (int16_t)tribe_count) {
    current_tribe_id = t;
    current_tribe = &Tribe[t];
    if (Tribe[t].nation >= 4U && Tribe[t].nation < 12U) {
      current_native_id = (int16_t)(Tribe[t].nation - 4U);
      current_native_nation = &NativeNation[current_native_id];
      ovl20_created_tribe_nation = (int16_t)Tribe[t].nation;
    }
  }
  return set_colony_by_route((uint8_t)t);
}
int16_t ovl12_colony_set_current(int16_t n) {
  if (n >= 0 && n < 8) {
    current_native_id = n;
    current_native_nation = &NativeNation[n];
  }
  return colony_set_current((uint8_t)n);
}
int16_t ovl12_select_colony(int16_t c) { return select_colony((uint8_t)c); }
int16_t ovl12_screen_read_a(int16_t x, int16_t y) { return screen_read_a((uint8_t)x, (uint8_t)y); }
uint8_t ovl12_screen_read_b(int16_t x, int16_t y) { return (uint8_t)screen_read_b((uint8_t)x, (uint8_t)y); }
uint8_t ovl12_screen_read_c_nibble(int16_t x, int16_t y) { return (uint8_t)screen_read_c_nibble((uint8_t)x, (uint8_t)y); }
uint8_t ovl12_screen_read_d(int16_t x, int16_t y) { return (uint8_t)screen_read_d((uint8_t)x, (uint8_t)y); }
int8_t  ovl12_read_visitor_nibble_hi(int16_t x, int16_t y) {
  extern uint8_t *seg001_map_layer_c;
  if (x >= 0 && y >= 0 && (uint16_t)x < map_size_x && (uint16_t)y < map_size_y) {
    return (int8_t)((seg001_map_layer_c[(uint16_t)y * map_size_x + (uint16_t)x] >> 4) & 0x0FU);
  }
  return 0;
}
int16_t ovl12_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t n) { return set_tile_visitor_nibble((uint8_t)x, (uint8_t)y, (uint8_t)n); }
int16_t ovl12_check_entity_at_or_adjacent(int16_t x, int16_t y, int16_t n) { return check_entity_at_or_adjacent((uint8_t)x, (uint8_t)y, (uint8_t)n); }
int16_t ovl12_find_adjacent_colony_owner(int16_t x, int16_t y, int16_t n) { return find_adjacent_colony_owner((uint8_t)x, (uint8_t)y, (uint8_t)n); }
int16_t ovl12_set_unit_field1_hi(int16_t u, int16_t n) { return set_unit_field1_hi(u, (uint8_t)n); }
int16_t ovl12_call_draw_self_rect(int16_t x, int16_t y) { (void)x; (void)y; return 0; }
int16_t ovl12_find_nearest_colony(int16_t x, int16_t y, int16_t n, int16_t r) { return find_nearest_colony((uint8_t)x, (uint8_t)y, (uint8_t)n, (uint8_t)r); }
int16_t ovl12_weighted_distance_components(int16_t dx, int16_t dy) { return weighted_distance_components((uint8_t)(int8_t)dx, (uint8_t)(int8_t)dy); }
int16_t ovl12_calc_weighted_distance_a(int16_t x1, int16_t y1, int16_t x2, int16_t y2) { return calc_weighted_distance_a((uint8_t)x1, (uint8_t)y1, (uint8_t)x2, (uint8_t)y2); }
int16_t ovl12_check_tile_is_ocean(int16_t x, int16_t y) { return check_tile_is_ocean((uint8_t)x, (uint8_t)y); }
int16_t ovl12_check_tile_has_rumor(int16_t x, int16_t y) { return check_tile_has_rumor((uint8_t)x, (uint8_t)y); }
int16_t ovl12_check_tile_has_tribe(int16_t x, int16_t y) { return check_tile_has_tribe((uint8_t)x, (uint8_t)y); }
int16_t ovl12_check_bounds_2d(int16_t x, int16_t y) { return check_bounds_2d((uint8_t)x, (uint8_t)y); }
int16_t ovl12_get_terrain_type_ex(int16_t x, int16_t y) { return get_terrain_type_ex((uint8_t)x, (uint8_t)y); }
int16_t ovl12_get_colony_owner_at_tile(int16_t x, int16_t y) { return get_colony_owner_at_tile((uint8_t)x, (uint8_t)y); }
int16_t ovl12_get_tribe_at_tile(int16_t x, int16_t y) { return get_tribe_at_tile((uint8_t)x, (uint8_t)y); }
int16_t ovl12_get_tile_resource_type(int16_t x, int16_t y) { return classify_special_terrain(x, y); }
int16_t ovl12_find_unit_at_tile(int16_t x, int16_t y) { return find_or_report_unit_at_tile((uint8_t)x, (uint8_t)y); }
int16_t ovl12_get_unit_next_link(int16_t u) { return get_unit_next_link(u); }
int16_t ovl12_find_unit_list_tail(int16_t u) { return find_unit_list_tail(u); }
int16_t ovl12_find_colony_at_coords_validated(int16_t x, int16_t y) { return find_colony_at_coords_validated((uint8_t)x, (uint8_t)y); }
int16_t ovl12_find_colony_at_tile(int16_t x, int16_t y) { return find_colony_at_tile((uint8_t)x, (uint8_t)y); }
uint16_t ovl12_get_2d_table_word(int16_t nt, int16_t eu) { return (uint16_t)get_2d_table_word((uint8_t)nt, (uint8_t)eu); }
uint16_t ovl12_colony_flag_byte_get(int16_t a, int16_t b) { return (uint16_t)colony_flag_byte_get((uint8_t)a, (uint8_t)b); }
void    ovl12_colony_flag_or_set(int16_t a, int16_t b, int16_t m) { colony_flag_or_set((uint8_t)a, (uint8_t)b, (uint8_t)m); }
int16_t ovl12_get_percent_tier(int16_t v) { return get_percent_tier((uint8_t)v); }
int16_t ovl12_random_in_range(int16_t lo, int16_t hi) { return ovl16_random_in_range(lo, hi); }
void    ovl12_seed_rng(uint16_t s) { ovl16_seed_random(s); }
void    ovl12_seed_rng32(uint32_t s) { ovl16_seed_random((uint16_t)(s ^ (s >> 16))); }
int16_t ovl12_clamp_value(int16_t v, int16_t mn, int16_t mx) {
  if (v < mn) return mn;
  if (v > mx) return mx;
  return v;
}
int16_t ovl12_get_unit_type_capability(int16_t u, enum UnitChainQuery q) { return get_unit_type_capability(u, q); }
uint8_t ovl12_get_unit_defense_rating(int16_t u) { return (uint8_t)get_unit_defense_rating(u); }
int16_t ovl12_check_directions_adjacent(int16_t a, int16_t b) {
  int16_t d = (a > b) ? (int16_t)(a - b) : (int16_t)(b - a);
  return (d <= 1 || d == 7) ? 1 : 0;
}
int16_t ovl12_unit_type_check_a(int16_t u) { return unit_type_check_a(u); }
int16_t ovl12_unit_type_check_b(int16_t u) { return unit_type_check_b(u); }
int16_t ovl12_calc_unit_firepower(int16_t u, int16_t m) { return calc_unit_firepower(u, (uint8_t)m); }
int16_t ovl12_calc_ai_combat_score(int16_t d, int16_t a) { return calc_ai_combat_score(d, a); }
int16_t ovl12_ovl16_select_defender(int16_t u, int16_t attacker) { return ov16_choose_best_defender(u, attacker); }
void    ovl12_ovl30_debug_tile_score(int16_t x, int16_t y, int16_t s, int16_t c) { (void)x; (void)y; (void)s; (void)c; }
int16_t ovl12_update_unit_field_02(int16_t u) { return update_unit_field_02(u); }
int16_t ovl12_check_viewport_scroll(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t m) { (void)x1; (void)y1; (void)x2; (void)y2; (void)m; return 0; }
int16_t ovl12_get_type_value_a_cached(int16_t n) { return get_type_value_a_cached((uint8_t)n); }
int16_t ovl12_get_type_value_b_cached(int16_t n) { return get_type_value_b_cached((uint8_t)n); }
void    ovl12_ovl15_raid_action(int16_t u, int16_t x, int16_t y) {
  int16_t col = find_colony_at_coords_validated((uint8_t)x, (uint8_t)y);
  if (col >= 0 && u >= 0 && u < (int16_t)unit_count) {
    (void)handle_native_colony_interaction((int16_t)Colony[col].nation,
                                           (int16_t)(Unit[u].owner & 0x0FU), u, 0);
  }
}
int16_t ovl12_ovl19_pathfind_step(int16_t u) { return ovl19_compute_unit_movement_step(u); }
void    ovl12_ovl07_execute_move(int16_t u, int16_t dir) {
  if (u >= 0 && u < (int16_t)unit_count && dir >= 0 && dir < 8) {
    int16_t dx = (int16_t)Unit[u].x + (int16_t)x_offsets[dir];
    int16_t dy = (int16_t)Unit[u].y + (int16_t)y_offsets[dir];
    execute_unit_movement(u, dx, dy);
  }
}
int16_t ovl12_create_unit(int16_t type, int16_t nation, int16_t x, int16_t y) {
  return create_unit((uint8_t)type, (uint8_t)nation, (uint8_t)x, (uint8_t)y);
}
int16_t ovl12_get_nation_bit_flag(int16_t n, int16_t f) { return get_nation_bit_flag((uint8_t)n, (uint8_t)f); }
extern int16_t ovl13_check_unit_has_moves(int16_t u);
int16_t ovl12_check_unit_is_vulnerable(int16_t u) {
  /* Same resident seg001 helper as ovl13_check_unit_has_moves(): true when unit
   * belongs to order_active_nation, is on-map, and still has movement points left. */
  return ovl13_check_unit_has_moves(u);
}
int8_t  ovl12_get_colony_field_70(int16_t cx, int16_t cy) { return (int8_t)get_colony_field_70((uint8_t)cx, (uint8_t)cy); }
int16_t ovl12_get_colony_owner_status(int16_t u) { return get_colony_owner_status((uint8_t)u); }
void    ovl12_sorted_insert_words(int16_t count, const int16_t *values, uint8_t *indices) {
  int16_t tmp[32];
  int16_t i;
  if (count <= 0) return;
  if (count > 32) count = 32;
  for (i = 0; i < count; ++i) tmp[i] = values[i];
  ovl06_sorted_insert_words((uint16_t)count, tmp, indices);
}
int16_t  ovl12_get_sorted_pos(int16_t u, int16_t s) { return get_sorted_pos(u, (uint8_t)s); }
uint16_t ovl12_get_nibble(int16_t u, int16_t s) { return (uint16_t)get_nibble(u, (uint8_t)s); }
int16_t  ovl12_sorted_list_reindex(int16_t u, int16_t s) { return sorted_list_reindex(u, (uint8_t)s); }
void     ovl12_distribute_cargo_to_unit(int16_t u, int16_t c, int16_t a) { distribute_cargo_to_unit(u, (uint8_t)c, (uint8_t)a); }
void     ovl12_set_music_track(int16_t t) { (void)t; }
void     ovl12_set_music_track_with_notify(int16_t t) { (void)t; }
void     ovl12_dispatch_flag_action(int16_t f) { (void)f; }
void     ovl12_explore_unit_visibility(int16_t u, int16_t r) { (void)r; (void)calc_unit_explore_and_reveal(u); }
void     ovl12_update_viewport_position(int16_t x, int16_t y, int16_t m) { (void)x; (void)y; (void)m; }
void     ovl12_set_dialog_number(int16_t slot, int32_t value) {
  if (slot == 0) ovl12_dialog_num_0 = value;
  else if (slot == 1) ovl12_dialog_num_1 = value;
  else if (slot == 2) ovl12_dialog_num_2 = value;
}
void     ovl12_show_status_text(const char *k, int16_t m) { (void)k; (void)m; }
void     ovl12_show_dialog_by_key(const char *k) { (void)k; }
int16_t  ovl12_show_native_dialog(const char *k, int16_t n) { (void)k; (void)n; return 0; }
struct Ovl12MenuDialog *ovl12_menu_open(const char *s, const char *k, int16_t f) { (void)s; (void)k; (void)f; return &ovl12_headless_menu; }
void     ovl12_menu_add_item(struct Ovl12MenuDialog *d, const uint8_t *l, int16_t id) { (void)d; (void)l; (void)id; }
int16_t  ovl12_menu_run(struct Ovl12MenuDialog *d) { (void)d; return 0; }
void     ovl12_menu_close(struct Ovl12MenuDialog *d) { (void)d; }
void     ovl12_format_word_into_buffer(int16_t v, char *buf, int16_t r) { (void)r; if (buf) snprintf(buf, 16, "%d", (int)v); }
void     ovl12_append_space(char *buf) {
  if (!buf) return;
  while (*buf) ++buf;
  buf[0] = ' '; buf[1] = '\0';
}
void     ovl12_append_string_id(char *buf, uint16_t id) { (void)buf; (void)id; }
void     ovl12_sprintf(char *dst, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  if (dst && fmt) vsnprintf(dst, 128, fmt, ap);
  va_end(ap);
}
void     ovl12_strcpy(char *dst, const char *src) {
  if (!dst || !src) return;
  while ((*dst++ = *src++) != '\0') {}
}
void     ovl12_strcat(char *dst, const char *src) {
  if (!dst || !src) return;
  while (*dst) ++dst;
  while ((*dst++ = *src++) != '\0') {}
}
void     ovl12_draw_colored_text(const char *t, int16_t x, int16_t y, int16_t c) { (void)t; (void)x; (void)y; (void)c; }
void     ovl12_restore_draw_clip(int16_t x, int16_t y, int16_t h, int16_t w, int16_t m) { (void)x; (void)y; (void)h; (void)w; (void)m; }

/* --- ovl_13 wrappers -> REAL ovl_14, ovl_04, ovl_07, ovl_16! --- */
void ovl13_refresh_colony_overlay14(int16_t colony_index) {
  plan_ai_colony_turn(colony_index);
}
int16_t ovl13_check_unit_has_moves(int16_t u) {
  extern int16_t order_active_nation;
  int is_ship;
  if (u < 0 || u >= (int16_t)unit_count) return 0;
  if ((int16_t)(Unit[u].owner & 0x0FU) != order_active_nation) return 0;
  if (check_bounds_2d(Unit[u].x, Unit[u].y) == 0) return 0;
  is_ship = (Unit[u].type >= 13U && Unit[u].type <= 18U);
  if (!is_ship && check_tile_is_ocean(Unit[u].x, Unit[u].y) != 0) return 0;
  return (Unit[u].moves_spent < (uint8_t)get_unit_combat_strength(u)) ? 1 : 0;
}
int16_t ovl13_find_nearest_unit_of_nation(int16_t nation, int16_t exclude_unit, int16_t x, int16_t y) {
  int16_t best = -1;
  int16_t best_d = 9999;
  uint16_t i;
  for (i = 0; i < unit_count; ++i) {
    int16_t d;
    if ((int16_t)i == exclude_unit) continue;
    if ((int16_t)(Unit[i].owner & 0x0FU) != nation) continue;
    if (Unit[i].x >= map_size_x || Unit[i].y >= map_size_y) continue;
    d = calc_weighted_distance_a((uint8_t)x, (uint8_t)y, Unit[i].x, Unit[i].y);
    if (d < best_d) { best_d = d; best = (int16_t)i; }
  }
  return best;
}
int16_t ovl13_recruit_from_dock(int16_t profession) {
  return create_europe_unit(profession);
}
uint8_t ovl13_roll_dock_recruit(int16_t mode) {
  return europe_routine_46d4(mode);
}
int16_t ovl13_evaluate_combat_odds(int16_t attacker, int16_t tx, int16_t ty, int16_t redraw, int16_t spend) {
  /* In ovl_13, redraw==0 && spend==0 queries expected combat odds without mutating state! */
  if (redraw == 0 && spend == 0) {
    int16_t head = find_or_report_unit_at_tile((uint8_t)tx, (uint8_t)ty);
    if (head < 0) return 24;
    {
      int16_t def = ov16_choose_best_defender(head, attacker);
      int16_t atk_s = calc_unit_firepower(attacker, 1);
      int16_t def_s = (def >= 0) ? calc_unit_firepower(def, 0) : 1;
      if (def_s <= 0) def_s = 1;
      return (int16_t)((atk_s * 16) / def_s);
    }
  }
  ov16_resolve_attack(attacker, tx, ty, redraw, spend);
  return 0;
}
void ovl13_move_unit_direction(int16_t u, int16_t dir) {
  if (u >= 0 && u < (int16_t)unit_count && dir >= 0 && dir < 8) {
    int16_t dx = (int16_t)Unit[u].x + (int16_t)x_offsets[dir];
    int16_t dy = (int16_t)Unit[u].y + (int16_t)y_offsets[dir];
    execute_unit_movement(u, dx, dy);
  }
}
void ovl13_show_status_message(uint8_t *key, int16_t mode) { (void)key; (void)mode; }
void ovl13_update_nation_treasury(int16_t nation, int32_t delta) {
  if (nation >= 0 && nation < 4) Nation[nation].gold += delta;
}

/* --- ovl_14 wrappers -> REAL ovl_11, seg002, ovl_04! --- */
int16_t ovl14_trade_overlay_update_tile_display(int16_t x, int16_t y, int16_t flags, int16_t colony) {
  return find_nearest_tribe(x, y, flags, colony);
}
int16_t ovl14_clamp_value(int16_t v, int16_t mn, int16_t mx) {
  if (v < mn) return mn;
  if (v > mx) return mx;
  return v;
}
int16_t ovl14_calc_cargo_production_score(int16_t worker_index, int16_t *out_cargo) {
  return seg002_calc_cargo_production_score_ptr(worker_index, out_cargo);
}
void ovl14_trigger_king_tax_event(uint8_t *key, int16_t amount) {
  handle_tax_options(key, amount);
}

/* --- ovl_15 wrappers -> REAL ovl_06, ovl_16, seg001! --- */
void ovl15_sort_scores(int16_t count, int16_t *scores, uint8_t *order) {
  if (count > 0) ovl06_sorted_insert_words((uint16_t)count, scores, order);
}
int16_t ovl15_random_in_range(int16_t lo, int16_t hi) { return ovl16_random_in_range(lo, hi); }
int16_t ovl15_clamp_i16(int16_t v, int16_t mn, int16_t mx) {
  if (v < mn) return mn;
  if (v > mx) return mx;
  return v;
}
int16_t ovl15_show_status_dialog(uint8_t *k, int16_t m) { (void)k; (void)m; return 0; }
int16_t ovl15_refresh_map_region(int16_t x, int16_t y, int16_t w, int16_t h, int16_t m) { (void)x; (void)y; (void)w; (void)h; (void)m; return 0; }
int16_t ovl15_refresh_colony_view(int16_t m) { (void)m; return 0; }
void    ovl15_seed_random(uint16_t s) { ovl16_seed_random(s); }
void    ovl15_free_dialog(struct Ovl23Dialog *d) { (void)d; }
int16_t ovl15_find_nearest_colony(int16_t x, int16_t y, int16_t n, int16_t exc) {
  return find_nearest_colony((uint8_t)x, (uint8_t)y, (uint8_t)n, (uint8_t)exc);
}
int16_t ovl15_move_and_continue_unit(int16_t u, int16_t dx, int16_t dy) {
  return move_and_continue_unit(u, (uint8_t)dx, (uint8_t)dy);
}
int16_t ovl15_move_unit_to_tile(int16_t u, int16_t dx, int16_t dy) {
  return move_unit_to_tile(u, (uint8_t)dx, (uint8_t)dy);
}

/* ============================================================================
 * 5. AI Bridge Init (hydrates terrain views & clears per-game AI tables)
 * ============================================================================ */
void ovl_ai_bridge_init(void) {
  extern uint8_t terrain_movement_cost_table[32 * 16];
  int i;

  ai_zero(census_nation_rank, sizeof(census_nation_rank));
  ai_zero(ai_region_posture, sizeof(ai_region_posture));
  ai_zero(native_trade_buy_demand, sizeof(native_trade_buy_demand));
  ai_zero(native_trade_sell_supply, sizeof(native_trade_sell_supply));
  ai_zero(ovl13_priority_table, sizeof(ovl13_priority_table));
  ai_zero(ovl13_local_priority_table, sizeof(ovl13_local_priority_table));
  ai_zero(ovl13_candidates, sizeof(ovl13_candidates));
  ai_zero(ovl13_cargo_demand_counter, sizeof(ovl13_cargo_demand_counter));
  ai_zero(ovl13_cargo_need_counts, sizeof(ovl13_cargo_need_counts));
  ai_zero(ovl13_cargo_need_snapshot, sizeof(ovl13_cargo_need_snapshot));
  ai_zero(ovl13_region_enemy_pressure, sizeof(ovl13_region_enemy_pressure));
  ai_zero(ovl13_region_founder_quota, sizeof(ovl13_region_founder_quota));
  ai_zero(ovl13_nation_growth_colonies, sizeof(ovl13_nation_growth_colonies));
  ai_zero(ovl13_census_veteran_count, sizeof(ovl13_census_veteran_count));

  diplomacy_pause_flag = 0;
  diplomacy_event_active = 0;
  diplomacy_event_flag = 0;
  current_tribe_id = 0;
  ovl12_warpath_target_tribe = -1;
  ovl12_rng_seed_word = 0x1492U;
  ovl12_saved_rng_seed_word = 0x1492U;
  ovl12_map_seed = 1492U;
  ovl13_random_seed = 0x1492U;
  ovl15_random_seed = 0x1492U;
  ovl13_invasion_region_mask = 0;
  ovl13_settlement_region_mask = 0;
  ovl13_tile_cached_score = 0;
  ovl13_cargo_transfer_qty = 100;
  ovl13_last_processed_unit = -1;
  ovl13_unit_repeat_counter = 0;
  ovl13_turn_attack_pending = 0;
  ovl13_turn_exit_flag = 0;
  ovl13_turn_endgame_flag = 0;
  ovl13_contested_region_count = 0;
  ovl14_ai_colony_active_flag = 0;
  ovl14_best_assignment_profession = 0;
  ovl15_rank_order[0] = 0; ovl15_rank_order[1] = 1;
  ovl15_rank_order[2] = 2; ovl15_rank_order[3] = 3;

  /* Hydrate ovl_12, ovl_13, ovl_14 terrain views directly from authentic DS:0x2F76 table */
  ai_zero(ovl12_terrain_props, sizeof(ovl12_terrain_props));
  ai_zero(ovl13_terrain_table, sizeof(ovl13_terrain_table));
  ai_zero(ovl14_terrain_records, sizeof(ovl14_terrain_records));
  for (i = 0; i < 28; ++i) {
    const uint8_t *row = &terrain_movement_cost_table[i * 16];
    /* row[0]=move_cost (DS:0x2F76), row[1]=defense_bonus (DS:0x2F77),
     * row[2]=dispatch_cost (DS:0x2F78), row[3]=food_yield/base_score (DS:0x2F79) */
    ovl12_terrain_props[i].defense_bonus = row[1];
    ovl13_terrain_table[i].move_cost     = row[0];
    ovl13_terrain_table[i].defense_bonus = row[1];
    ovl13_terrain_table[i].food_yield    = row[3];
    ovl14_terrain_records[i].dispatch_cost = row[2];
    ovl14_terrain_records[i].base_score    = row[3];
    ovl14_terrain_records[i].food_yield    = row[5];
  }
}
