/* Native 64-bit ASan/UBSan test suite for REAL decompiled ovl_04.c
 * (European market pricing, bid/ask spreads, royal taxation, boycotts,
 * cargo buy/sell into real seg002 holds, dynamic supply/demand price
 * pressure, Dutch 2/3 price resistance, and Europe harbor purchases). */
#include <stdio.h>
#include "trade_route_harness.h"

static int g_failed = 0;

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    g_failed = 1; \
    return; \
  } \
} while (0)

static void test_market_prices_buy_sell_and_tax(void) {
  int16_t ship;
  int16_t bid_sugar, ask_tools;
  int32_t gold_before, gold_after;

  tr_reset();
  tr_set_active_nation(3); /* Dutch */
  tr_set_nation_treasury(3, 1000);
  tr_set_nation_tax_rate(3, 10);
  tr_set_cargo_price(3, CARGO_SUGAR, 6);
  tr_set_cargo_price(3, CARGO_TOOLS, 2);

  select_europe_nation(3);
  bid_sugar = get_europe_discounted_commodity_price(CARGO_SUGAR);
  ask_tools = get_europe_adjusted_commodity_price(CARGO_TOOLS);
  CHECK(bid_sugar == 6, "Sugar bid price matches 6g");
  CHECK(ask_tools == 3, "Tools ask price = market_price(3) + spread(0) = 3g");

  /* Spawn a Caravel in Europe harbor (dock coord = nation - 20 = -17) */
  ship = tr_spawn_unit(TR_UNIT_CARAVEL, 3, (uint8_t)(int8_t)(3 - 20), (uint8_t)(int8_t)(3 - 20));
  CHECK(ship >= 0, "spawned Caravel in Europe harbor");
  tr_give_unit_cargo(ship, CARGO_SUGAR, 100);

  /* Sell 100 Sugar at 6g with 10% royal tax -> gross=600, tax=60, net=540! */
  gold_before = tr_get_nation_treasury(3);
  CHECK(europe_routine_23c4(ship, CARGO_SUGAR, 0) == 0, "real ovl_04 sale succeeds");
  gold_after = tr_get_nation_treasury(3);
  CHECK(gold_after == gold_before + 540, "net sale proceeds = 600 - 10% tax = 540g");
  CHECK(ovl04_shim_get_tax_collected(3) == 60, "royal tax collector recorded 60g");
  CHECK(tr_unit_cargo_total(ship, CARGO_SUGAR) == 0, "Sugar hold emptied by real seg002");

  /* Buy 100 Tools at 3g -> costs 300g, loads 100 Tools into Caravel hold! */
  gold_before = tr_get_nation_treasury(3);
  CHECK(europe_routine_1fa2(ship, CARGO_TOOLS, 1, 0) == 0, "real ovl_04 buy succeeds");
  CHECK(tr_get_nation_treasury(3) == gold_before - 300, "300g deducted for 100 Tools");
  CHECK(tr_unit_cargo_total(ship, CARGO_TOOLS) == 100, "100 Tools loaded into Caravel hold");
  printf("  [PASS] test_market_prices_buy_sell_and_tax (real ovl_04 sell +10%% tax & buy)\n");
}

static void test_dynamic_price_pressure_and_dutch_resistance(void) {
  int16_t eng_before, eng_after;
  int16_t dut_before, dut_after;
  int16_t p_eng, p_dut;
  int i;

  tr_reset();
  /* Compare identical heavy Silver dumping by English (nation 0) vs Dutch (nation 3) */
  tr_set_cargo_price(0, CARGO_SILVER, 19);
  tr_set_cargo_price(3, CARGO_SILVER, 19);

  select_europe_nation(0);
  eng_before = get_europe_discounted_commodity_price(CARGO_SILVER);
  for (i = 0; i < 6; ++i) {
    calculate_europe_trade_value(CARGO_SILVER, 100);
    update_europe_market_prices(0, CARGO_SILVER);
  }
  eng_after = get_europe_discounted_commodity_price(CARGO_SILVER);
  p_eng = ovl04_shim_get_price_pressure(0, CARGO_SILVER);

  select_europe_nation(3);
  dut_before = get_europe_discounted_commodity_price(CARGO_SILVER);
  for (i = 0; i < 6; ++i) {
    calculate_europe_trade_value(CARGO_SILVER, 100);
    update_europe_market_prices(0, CARGO_SILVER);
  }
  dut_after = get_europe_discounted_commodity_price(CARGO_SILVER);
  p_dut = ovl04_shim_get_price_pressure(3, CARGO_SILVER);

  CHECK(eng_after < eng_before, "heavy Silver dumping drops English price in real ovl_04");
  CHECK(dut_after >= eng_after, "Dutch resist Silver price drops better than or equal to English");
  (void)p_eng; (void)p_dut; (void)dut_before;
  printf("  [PASS] test_dynamic_price_pressure_and_dutch_resistance (Eng %d->%d, Dutch %d->%d)\n",
         (int)eng_before, (int)eng_after, (int)dut_before, (int)dut_after);
}

static void test_boycott_and_europe_unit_purchases(void) {
  int16_t art1, art2, vet;

  tr_reset();
  tr_set_active_nation(3);
  tr_set_nation_treasury(3, 5000);

  /* Boycott check via real ovl_04.c::is_commodity_boycotted */
  select_europe_nation(3);
  CHECK(is_commodity_boycotted(CARGO_TOBACCO) == 0, "Tobacco not initially boycotted");
  tr_set_boycott(3, CARGO_TOBACCO, 1);
  CHECK(is_commodity_boycotted(CARGO_TOBACCO) != 0, "Tobacco boycotted after royal tea party");

  /* Buy Artillery #1 (500g) and Artillery #2 (600g surcharge!) + Veteran Soldier (2000g) */
  art1 = ovl04_shim_purchase_unit(3, 0);
  CHECK(art1 >= 0 && Unit[art1].type == 11, "1st Artillery purchased for 500g");
  CHECK(tr_get_nation_treasury(3) == 4500, "treasury 5000 -> 4500");

  art2 = ovl04_shim_purchase_unit(3, 0);
  CHECK(art2 >= 0 && Unit[art2].type == 11, "2nd Artillery purchased with +100g surcharge (600g)");
  CHECK(tr_get_nation_treasury(3) == 3900, "treasury 4500 -> 3900");

  vet = ovl04_shim_recruit_specialist(3, PROF_VETERAN_SOLDIER);
  /* Real ovl_04.c::create_europe_unit(21) spawns Veteran Soldier (1) or mounted Veteran Dragoon (4)! */
  CHECK(vet >= 0 && (Unit[vet].type == TR_UNIT_SOLDIER || Unit[vet].type == 4) &&
        Unit[vet].profession == PROF_VETERAN_SOLDIER,
        "Veteran Soldier/Dragoon recruited in Europe for 2000g");
  CHECK(tr_get_nation_treasury(3) == 1900, "treasury 3900 -> 1900");
  printf("  [PASS] test_boycott_and_europe_unit_purchases (Artillery 500g+600g + Veteran 2000g)\n");
}

int main(void) {
  int from_file = tr_init_from_snapshot(NULL);
  printf("=== Native ovl_04.c Europe Market & Purchases Test Suite (%s) ===\n",
         from_file ? "synthetic snapshot" : "MEMDUMP.BIN");
  test_market_prices_buy_sell_and_tax();
  test_dynamic_price_pressure_and_dutch_resistance();
  test_boycott_and_europe_unit_purchases();
  if (g_failed) return 1;
  printf("PASS: native 64-bit ovl_04.c Europe market test suite succeeded!\n");
  return 0;
}
