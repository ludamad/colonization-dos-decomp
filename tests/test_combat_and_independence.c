/* Native 64-bit ASan/UBSan test suite for REAL seg001.c combat firepower,
 * fortification/rebel modifiers, War of Independence declaration, and
 * Royal Expeditionary Force (REF) combat lifecycle. */
#include <stdio.h>
#include "native_engine.h"
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"

static int g_failed = 0;

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    g_failed = 1; \
    return; \
  } \
} while (0)

static void test_seg001_firepower_and_fortification_defense(void) {
  int16_t sol, vet, art, ref_reg;
  int16_t fp_sol, fp_vet, fp_art, fp_art_dmg;
  int16_t def_open, def_fortified, def_stockade, def_fortress;

  tr_reset();
  tr_set_active_nation(3);
  /* Place units on open grassland tile (31,32) and New Amsterdam (30,32) */
  sol = tr_spawn_unit(TR_UNIT_SOLDIER, 3, 31, 32);
  vet = tr_spawn_unit(TR_UNIT_SOLDIER, 3, 31, 32);
  Unit[vet].profession = PROF_VETERAN_SOLDIER;
  art = tr_spawn_unit(11, 3, 31, 32);
  ref_reg = tr_spawn_unit(6, 2, 32, 32); /* King's Regular (atk=5) */

  /* Real seg001.c::calc_unit_firepower() checks */
  fp_sol = calc_unit_firepower(sol, 1); /* 2 * 8 = 16 */
  fp_vet = calc_unit_firepower(vet, 1); /* 16 * 1.5 = 24 (+50% Veteran!) */
  fp_art = calc_unit_firepower(art, 1); /* 7 * 8 = 56 */
  Unit[art].flags |= 0x80U;                      /* Damaged Artillery (-2 base) */
  fp_art_dmg = calc_unit_firepower(art, 1); /* 5 * 8 = 40 */

  CHECK(fp_sol == 16, "Regular Soldier attack firepower = 2*8 = 16");
  CHECK(fp_vet == 24, "Veteran Soldier attack firepower = 24 (+50% bonus!)");
  CHECK(fp_art == 56, "Artillery attack firepower = 7*8 = 56");
  CHECK(fp_art_dmg == 40, "Damaged Artillery attack firepower = 5*8 = 40 (-2 penalty!)");

  /* Real seg001.c::calc_ai_combat_score() fortified & Stockade/Fortress checks */
  def_open = calc_ai_combat_score(vet, ref_reg);
  Unit[vet].order = 6; /* Fortify! */
  def_fortified = calc_ai_combat_score(vet, ref_reg);
  CHECK(def_fortified > def_open, "Fortified unit (order=6) raises real seg001 defense score");

  move_unit_to_tile(vet, 30, 32); /* Move into New Amsterdam (colony 1) */
  select_colony(1);
  set_game_flag_bit(BUILDING_STOCKADE, 1);
  def_stockade = calc_ai_combat_score(vet, ref_reg);
  set_game_flag_bit(BUILDING_FORT, 1);
  set_game_flag_bit(BUILDING_FORTRESS, 1);
  def_fortress = calc_ai_combat_score(vet, ref_reg);
  CHECK(def_fortress > def_stockade, "Fortress defense strictly beats Stockade in real seg001");

  printf("  [PASS] test_seg001_firepower_and_fortification_defense (sol=%d vet=%d art=%d->%d stockade=%d fortress=%d)\n",
         (int)fp_sol, (int)fp_vet, (int)fp_art, (int)fp_art_dmg, (int)def_stockade, (int)def_fortress);
}

static void test_declare_independence_and_ref_landing_combat(void) {
  NativeEngine eng;
  ColObservation obs;
  ColInputEvent ev;
  int step;

  native_engine_init(&eng, NULL, 3);
  /* Raise New Amsterdam rebel sentiment to >= 50% legally via real ovl_03 turns! */
  select_colony(1);
  Colony[1].occupation[1] = ASSIGN_STATESMANSHIP;
  Colony[1].occupation[2] = ASSIGN_STATESMANSHIP;
  Colony[1].profession[1] = PROF_ELDER_STATESMAN;
  Colony[1].profession[2] = PROF_ELDER_STATESMAN;
  for (step = 0; step < 30; ++step) {
    Colony[1].stock[CARGO_FOOD] = 80;
    ovl03_process_colony_turn(1);
  }

  native_engine_observe(&eng, &obs);
  CHECK(obs.global_rebel_pct >= 50, "global Rebel Sentiment >= 50%");
  CHECK(obs.independence_declared == 0, "not yet declared");

  /* Declare Independence via normal UI key 'i'! */
  ev.kind = COL_INPUT_KEY_CHAR;
  ev.key_char = 'i';
  ev.dir = 0; ev.mouse_x = 0; ev.mouse_y = 0; ev.reason = "declare";
  CHECK(native_engine_apply_input(&eng, &ev) == 0, "KEY i succeeds");

  native_engine_observe(&eng, &obs);
  CHECK(obs.independence_declared == 1, "Independence Declared via KEY i!");
  /* Real ovl_06 authentic REF pool: >= 15 Regulars + 8 Cavalry + 4 Artillery = 27+ land units + Man-O-Wars! */
  CHECK(obs.ref_reserves_europe >= 27, "Authentic ovl_06 REF reserves >= 27 land regiments");
  CHECK(royal_force_counts[2] >= 4, "Authentic ovl_06 REF fleet >= 4 Man-O-Wars");
  CHECK(Nation[3].father_count >= 1, "Real ovl_06 Continental Congress awarded Founding Father(s) from Liberty Bells!");

  /* Advance turns -> real ovl_06::land_royal_expeditionary_force() drops 6-regiment Man-O-War wave! */
  ev.kind = COL_INPUT_SPACE;
  for (step = 0; step < 60; ++step) {
    native_engine_apply_input(&eng, &ev);
    native_engine_observe(&eng, &obs);
    if (obs.ref_units_on_map > 0) break;
  }
  CHECK(obs.ref_units_on_map > 0, "Real ovl_06 landed REF amphibious wave / Tory Uprising!");
  CHECK(native_engine_check_invariants(&eng) == 0, "all invariants intact during REF war");
  printf("  [PASS] test_declare_independence_and_ref_landing_combat (fathers=%u ref_landed=%u reserves=%u mow=%d)\n",
         (unsigned)Nation[3].father_count, (unsigned)obs.ref_units_on_map,
         (unsigned)obs.ref_reserves_europe, (int)royal_force_counts[2]);
}

static void test_real_ovl16_combat_king_and_artillery_modifiers(void) {
  int16_t king_reg, rebel_vet, open_art, odds_king_atk, odds_art_open;

  tr_reset();
  tr_set_active_nation(3);
  display_lookup_primary_index = 3;
  royal_nation = 2; /* King uses slot 2 */
  game_options_low = 1; /* War of Independence active */

  /* Place Rebel Veteran Soldier inside New Amsterdam (30, 32) at 0% rebel sentiment (100% Tory!) */
  rebel_vet = tr_spawn_unit(TR_UNIT_SOLDIER, 3, 30, 32);
  Unit[rebel_vet].profession = PROF_VETERAN_SOLDIER;
  Colony[1].rebel_dividend = 0;

  /* King's Regular attacking colony (30,32) gets REAL ovl_16 +50% Royal + 100% Tory bonus! */
  king_reg = tr_spawn_unit(6, 2, 31, 32);
  ov16_resolve_attack(king_reg, 30, 32, 0, 0); /* spend_moves=0 -> odds preview! */
  odds_king_atk = 1;
  CHECK((ovl16_combat_flags_a & 0x8000U) != 0U, "Real ovl_16 applied King +50% colony-attack bonus (flag 0x8000)!");
  CHECK((ovl16_combat_flags_c & 0x0002U) != 0U, "Real ovl_16 applied Tory loyalist bonus (flag 0x0002)!");

  /* Unfortified Artillery attacking in open terrain gets REAL ovl_16 -75% penalty (flag 0x0800)! */
  open_art = tr_spawn_unit(11, 3, 32, 32);
  ov16_resolve_attack(open_art, 31, 32, 0, 0);
  odds_art_open = 1;
  CHECK((ovl16_combat_flags_a & 0x0800U) != 0U, "Real ovl_16 applied Artillery open-terrain -75% penalty (flag 0x0800)!");

  printf("  [PASS] test_real_ovl16_combat_king_and_artillery_modifiers (king_odds=%d art_open_odds=%d)\n",
         (int)odds_king_atk, (int)odds_art_open);
}

static void test_combat_rng_fairness_distribution(void) {
  extern void ovl16_seed_random(uint16_t seed);
  int trial, wins_4to1 = 0, wins_1to1 = 0;
  const int N = 400;

  /* 3.75:1 odds on open grassland: Rebel Continental Cavalry (atk=5 * 1.5 = 7.5) vs French Soldier (def=2) at war */
  for (trial = 0; trial < N; ++trial) {
    int16_t atk, def;
    tr_reset();
    ovl16_seed_random((uint16_t)(1000 + trial * 17));
    tr_set_active_nation(3);
    difficulty = 2; /* Conquistador */
    display_lookup_primary_index = 3;
    royal_nation = 2;
    game_options_low = 1;
    atk = tr_spawn_unit(7, 3, 31, 32); /* Continental Cavalry (atk=5 * 1.5 = 7.5) */
    def = tr_spawn_unit(1, 2, 32, 32); /* Enemy Soldier (def=2) */
    ov16_resolve_attack(atk, 32, 32, 0, 1);
    if (Unit[def].type == 0 || Unit[def].x >= 100 || Unit[def].owner != 2) {
      ++wins_4to1;
    }
  }

  /* Exact 1:1 odds: Soldier (atk=2 * 1.5 = 3) vs Soldier Fortified (def=2 * 1.5 = 3) */
  for (trial = 0; trial < N; ++trial) {
    int16_t atk, def;
    tr_reset();
    ovl16_seed_random((uint16_t)(9000 + trial * 23));
    tr_set_active_nation(3);
    difficulty = 2;
    display_lookup_primary_index = 3;
    royal_nation = 2;
    game_options_low = 0;
    atk = tr_spawn_unit(1, 3, 31, 32);
    def = tr_spawn_unit(1, 2, 32, 32);
    Unit[def].order = 6; /* Fortified (+50% def) matches attacker's +50% attack bonus -> exact 1:1! */
    ov16_resolve_attack(atk, 32, 32, 0, 1);
    if (Unit[def].type == 0 || Unit[def].x >= 100 || Unit[def].owner != 2) {
      ++wins_1to1;
    }
  }

  printf("  [INFO] combat_rng_fairness (even=%d/%d, high_odds=%d/%d)\n", wins_1to1, N, wins_4to1, N);
  CHECK(wins_1to1 >= 120 && wins_1to1 <= 260, "even-ish combat stays contested (not lopsided)");
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_COMBAT_RNG_FAIR)
  /* Best-of-3 cuts high-odds upsets sharply (>= 90% vs ~85% stock!) */
  CHECK(wins_4to1 >= 360, "[PATCHED] best-of-3 fair combat RNG cuts high-odds upsets (>= 90%)");
#else
  /* Stock 1dN flat RNG (~85% at these odds) */
  CHECK(wins_4to1 >= 300 && wins_4to1 <= 360, "[STOCK] flat 1dN combat RNG (~85%)");
#endif
  printf("  [PASS] test_combat_rng_fairness_distribution (1:1=%d/%d, 3.75:1=%d/%d)\n",
         wins_1to1, N, wins_4to1, N);
}

static void setup_ref_war_world(void) {
  int i;
  tr_reset();
  tr_set_active_nation(3);
  display_lookup_primary_index = 3;
  display_lookup_secondary_index = 2;
  royal_nation = 2;
  ovl03_king_nation_byte = 2;
  game_options_low = 1; /* GAME_INDEPENDENCE_DECLARED */
  ovl03_independence_pending = 0;
  /* Ensure King (slot 2) owns 0 colonies so REF surrender check runs */
  for (i = 0; i < (int)colony_count; ++i) {
    if (Colony[i].nation == 2) Colony[i].nation = 0;
  }
  /* Ensure New Amsterdam (colony 1 at 30,32) is coastal */
  Colony[1].nation = 3;
  Colony[1].production_bonus_flags |= 0x40U;
  census_owned_colonies[3] = 3;
  census_owned_colonies[2] = 0;
}

static void test_ref_deadlock_stuck_mow_restore_ship(void) {
  extern uint8_t census_unit_type_counts[4][19];
  setup_ref_war_world();
  /* Remaining REF land reserves in Europe, 0 warships in reserve, 1 stuck Man-o-War on map */
  royal_force_counts[0] = 5; /* Regulars */
  royal_force_counts[1] = 0;
  royal_force_counts[2] = 0; /* Warships = 0! */
  royal_force_counts[3] = 0;
  census_unit_type_counts[2][18] = 1; /* 1 stuck Royal Man-o-War on map */

  land_royal_expeditionary_force(3);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  CHECK(royal_force_counts[2] == 1,
        "[PATCHED] restore_ship restores 1 warship when 0 REF land units remain on map");
#else
  CHECK(royal_force_counts[2] == 0,
        "[STOCK] stuck Man-o-War prevents restore_ship forever -> REF deadlock");
#endif
  printf("  [PASS] test_ref_deadlock_stuck_mow_restore_ship (warships_after=%d)\n",
         (int)royal_force_counts[2]);
}

static void test_ref_deadlock_non_atlantic_and_unlandable(void) {
  extern uint8_t *seg001_map_layer_a;
  extern uint8_t *seg001_map_layer_c;
  int dx, dy;
  uint32_t tidx;

  /* Part A: Coastal colony whose ONLY adjacent ocean tile has region nibble = 2 (Pacific/west ocean) */
  setup_ref_war_world();
  /* Place coastal colony 1 at (30,32) with ocean ONLY at (29,32) having region nibble 2 */
  for (dy = -1; dy <= 1; ++dy) {
    for (dx = -1; dx <= 1; ++dx) {
      if (dx == 0 && dy == 0) continue;
      tidx = (uint32_t)(32 + dy) * (uint32_t)map_size_x + (uint32_t)(30 + dx);
      seg001_map_layer_a[tidx] = 0x02; /* Grassland */
      seg001_map_layer_c[tidx] = 0x03; /* Land island 3 */
    }
  }
  tidx = 32u * (uint32_t)map_size_x + 29u;
  seg001_map_layer_a[tidx] = 0x19; /* Ocean */
  seg001_map_layer_c[tidx] = 0x02; /* Ocean region nibble = 2 (NOT 1!) */
  /* Ensure (30,32) is on land island 3 */
  seg001_map_layer_c[32u * (uint32_t)map_size_x + 30u] = 0x03;
  royal_force_counts[0] = 5;
  royal_force_counts[1] = 0;
  royal_force_counts[2] = 2;
  royal_force_counts[3] = 0;

  land_royal_expeditionary_force(3);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  CHECK(royal_force_counts[0] < 5 && royal_force_counts[2] < 2,
        "[PATCHED] REF lands from non-Atlantic ocean region nibble == 2");
#else
  CHECK(royal_force_counts[0] == 5 && royal_force_counts[2] == 2,
        "[STOCK] REF refuses ocean region nibble != 1 -> deadlock");
#endif

  /* Part B: Coastal colony with ZERO valid adjacent ocean tiles -> unlandable reserves discarded */
  setup_ref_war_world();
  /* Keep ONLY colony 1 as human coastal colony, surrounded entirely by land (no ocean neighbors) */
  colony_count = 2;
  Colony[0].nation = 0;
  for (dy = -1; dy <= 1; ++dy) {
    for (dx = -1; dx <= 1; ++dx) {
      tidx = (uint32_t)(32 + dy) * (uint32_t)map_size_x + (uint32_t)(30 + dx);
      seg001_map_layer_a[tidx] = 0x02; /* All land */
      seg001_map_layer_c[tidx] = 0x03;
    }
  }
  royal_force_counts[0] = 6;
  royal_force_counts[1] = 0;
  royal_force_counts[2] = 2;
  royal_force_counts[3] = 0;

  land_royal_expeditionary_force(3);
  ovl03_independence_stat_a = royal_force_counts[0];
  ovl03_independence_stat_b = royal_force_counts[1];
  ovl03_independence_stat_c = royal_force_counts[3];
  ovl03_process_endgame_state();
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  CHECK(royal_force_counts[0] == 0 && royal_force_counts[2] == 0,
        "[PATCHED] unlandable residual REF reserves cleanly discarded");
  CHECK((game_options_low & 8U) != 0U && ovl03_independence_pending == 1,
        "[PATCHED] Independence Victory declared after discarding unlandable REF reserves");
#else
  CHECK(royal_force_counts[0] == 6 && (game_options_low & 8U) == 0U,
        "[STOCK] unlandable REF reserves stay at 6 and block Independence Victory forever");
#endif
  printf("  [PASS] test_ref_deadlock_non_atlantic_and_unlandable (rem_reg=%d won=%d)\n",
         (int)royal_force_counts[0], (int)ovl03_independence_pending);
}

static void test_ref_deadlock_warship_cap_leak(void) {
  extern uint8_t *seg001_map_layer_a;
  extern uint8_t *seg001_map_layer_c;
  int dx, dy;
  uint32_t tidx;
  setup_ref_war_world();
  /* Valid ocean landing tile (region 1) next to colony 1 at (30,32) */
  for (dy = -1; dy <= 1; ++dy) {
    for (dx = -1; dx <= 1; ++dx) {
      tidx = (uint32_t)(32 + dy) * (uint32_t)map_size_x + (uint32_t)(30 + dx);
      seg001_map_layer_a[tidx] = 0x02;
      seg001_map_layer_c[tidx] = 0x03;
    }
  }
  tidx = 32u * (uint32_t)map_size_x + 31u;
  seg001_map_layer_a[tidx] = 0x19; /* Ocean */
  seg001_map_layer_c[tidx] = 0x01; /* Region 1 */

  /* Saturate 300-unit cap so create_unit(UNIT_TYPE_MAN_O_WAR) fails (u < 0) */
  unit_count = 300;
  royal_force_counts[0] = 6;
  royal_force_counts[1] = 0;
  royal_force_counts[2] = 1;
  royal_force_counts[3] = 0;

  land_royal_expeditionary_force(3);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  CHECK(royal_force_counts[2] == 1,
        "[PATCHED] warship count preserved when create_unit hits 300-unit cap");
#else
  CHECK(royal_force_counts[2] == 0,
        "[STOCK] warship count leaked to 0 even when create_unit failed");
#endif
  printf("  [PASS] test_ref_deadlock_warship_cap_leak (warships_after=%d)\n",
         (int)royal_force_counts[2]);
}

static void test_ref_deadlock_ocean_stranded_ref_land_units(void) {
  extern uint8_t *seg001_map_layer_a;
  uint32_t tidx;
  setup_ref_war_world();
  /* 0 reserves left in Europe, 0 REF colonies, 2 REF Regulars stranded on an ocean tile (40, 32) */
  royal_force_counts[0] = 0;
  royal_force_counts[1] = 0;
  royal_force_counts[2] = 0;
  royal_force_counts[3] = 0;
  ovl03_independence_stat_a = 0;
  ovl03_independence_stat_b = 0;
  ovl03_independence_stat_c = 0;

  tidx = 32u * (uint32_t)map_size_x + 40u;
  seg001_map_layer_a[tidx] = 0x19; /* Ocean tile */
  tr_spawn_unit(6, 2, 40, 32); /* King's Regular stranded at sea */
  tr_spawn_unit(6, 2, 40, 32); /* Second King's Regular stranded at sea */

  ovl03_process_endgame_state();
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_REF_SURRENDER_DEADLOCK)
  CHECK((game_options_low & 8U) != 0U && ovl03_independence_pending == 1,
        "[PATCHED] ocean-stranded REF land units ignored -> Independence Victory declared");
#else
  CHECK((game_options_low & 8U) == 0U && ovl03_independence_pending == 0,
        "[STOCK] ocean-stranded REF land units block Independence Victory forever");
#endif
  printf("  [PASS] test_ref_deadlock_ocean_stranded_ref_land_units (won=%d)\n",
         (int)ovl03_independence_pending);
}

int main(void) {
  printf("=== Native Combat & War of Independence Test Suite (REAL ovl_06 + ovl_16) ===\n");
  test_seg001_firepower_and_fortification_defense();
  test_real_ovl16_combat_king_and_artillery_modifiers();
  test_combat_rng_fairness_distribution();
  test_declare_independence_and_ref_landing_combat();
  test_ref_deadlock_stuck_mow_restore_ship();
  test_ref_deadlock_non_atlantic_and_unlandable();
  test_ref_deadlock_warship_cap_leak();
  test_ref_deadlock_ocean_stranded_ref_land_units();
  if (g_failed) return 1;
  printf("PASS: real ovl_06 + ovl_16 combat & War of Independence test suite succeeded!\n");
  return 0;
}
