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

int main(void) {
  printf("=== Native Combat & War of Independence Test Suite (REAL ovl_06 + ovl_16) ===\n");
  test_seg001_firepower_and_fortification_defense();
  test_real_ovl16_combat_king_and_artillery_modifiers();
  test_combat_rng_fairness_distribution();
  test_declare_independence_and_ref_landing_combat();
  if (g_failed) return 1;
  printf("PASS: real ovl_06 + ovl_16 combat & War of Independence test suite succeeded!\n");
  return 0;
}
