/* VROOMM module 08 — unit orders, pioneering, colony founding, automated
 * trade routes, ocean crossings and nation census.
 * Original payload: VICEROY.EXE offset 0x404B0 (9,248 bytes).
 * The register bindings and veneers preserve Borland's 8086 code layout. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "portable_casm.h"
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/col_patches.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void choose_next_colony_name(int16_t nation, uint8_t *name);
extern int16_t buy_tile_rights(int16_t seller, int16_t nation, int16_t x, int16_t y);
extern void consume_pioneer_tools(int16_t unit_index);
extern void advance_goto_order(int16_t unit_index);
extern int16_t classify_special_terrain(int16_t x, int16_t y);
extern void set_unit_goto_order(int16_t unit_index);
extern int16_t unit_at_route_destination(int16_t unit_index, int16_t colony_index);
extern void advance_trade_route(int16_t unit_index, int16_t force_destination);
extern int16_t unload_best_cargo(int16_t unit_index, int16_t europe);
extern int16_t load_best_colony_cargo(int16_t unit_index);
extern int16_t choose_ocean_travel_duration(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern void depart_for_europe(void);
extern void find_ocean_exit(int16_t unit_index);
extern void depart_from_europe(int16_t unit_index);
extern void tick_ocean_transit(int16_t source_offset, int16_t target_offset);
extern int16_t ship_can_enter_ocean_tile(int16_t unit_index, int16_t x, int16_t y);
extern void land_returning_ship(int16_t unit_index);
extern void land_arrived_ships(void);
extern void process_ocean_travel(void);
extern void census_saturating_add(int16_t amount, uint8_t *counter);
extern void rebuild_nation_census(int16_t nation);
extern void count_nation_professions(int16_t nation);
extern void rebuild_native_census(int16_t tribe_index);
#endif
#include "../defs/viceroy_enums.h"

#ifndef __CASM__
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER) || defined(COL_PATCH_AUTO_SCOUT)
/* Per-unit opt-in automation mode: 0 = manual (default), 1 = Auto-Scout, 2 = Auto-Pioneer. */
uint8_t col_patch_unit_auto[COL_PATCH_MAX_UNITS];
#endif
#endif

enum OrderLayout {
  NATION_RECORD_STRIDE = 316,
  PIONEER_TOOLS_PER_JOB = 20,
  PIONEER_EXPERT_PROFESSION = 20,
  ROUTE_EUROPE_DESTINATION = 999,
  CENSUS_COUNTER_MAX = 255,
  CENSUS_REGION_COUNT = 16,
  CENSUS_PROFESSION_COUNT = 29
};

#ifdef __CASM__
/* @casm-mem addr=0x8CFC */
extern uint8_t census_owned_units[];
#else
#define census_owned_units (((uint8_t *)(void *)(g_dos_ds + 0x8CFC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t census_owned_colonies[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9408 */
extern uint8_t census_unarmed_units[];
#else
#define census_unarmed_units (((uint8_t *)(void *)(((uint8_t *)(void *)census_royal_credit))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x940C */
extern uint8_t census_colony_population_clamped[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t census_colonist_count[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9180 */
extern uint8_t census_land_defense[];
#else
#define census_land_defense (((uint8_t *)(void *)(g_dos_ds + 0x9180)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9414 */
extern uint8_t census_ship_capacity[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9418 */
extern uint8_t census_ship_count[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9424 */
extern uint8_t census_armed_ship_count[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x942C */
extern uint8_t census_active_attack_strength[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9456 */
extern uint8_t census_transit_ship_count[];
#else
#define census_transit_ship_count (((uint8_t *)(void *)(g_dos_ds + 0x9456)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x945A */
extern uint8_t census_europe_land_count[];
#else
#define census_europe_land_count (((uint8_t *)(void *)(g_dos_ds + 0x945A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95F2 */
extern uint8_t census_region_flags[];
#else
#define census_region_flags (((uint8_t *)(void *)(g_dos_ds + 0x95F2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314d */
extern uint8_t ovl08_goto_x_by_offset[];
#else
#define ovl08_goto_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314e */
extern uint8_t ovl08_goto_y_by_offset[];
#else
#define ovl08_goto_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1434 */
extern uint8_t colony_name_initial;
#else
#define colony_name_initial ((*(uint8_t *)(void *)(g_dos_ds + 0x1434)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1466 */
extern uint8_t clearcut_status_key;
#else
#define clearcut_status_key ((*(uint8_t *)(void *)(g_dos_ds + 0x1466)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1476 */
extern uint8_t route_loop_status_key;
#else
#define route_loop_status_key ((*(uint8_t *)(void *)(g_dos_ds + 0x1476)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x148E */
extern uint8_t cash_loot_status_key;
#else
#define cash_loot_status_key ((*(uint8_t *)(void *)(g_dos_ds + 0x148E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern int16_t order_word_83a6;
#else
#define order_word_83a6 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
/* @casm-stub addr=0x1372 seg=0x0000 cc=far-caller */
extern int16_t consume_pioneer_tools_veneer(int16_t unit_index);
#ifdef __CASM__
/* @casm-stub addr=0x136D seg=0x0000 cc=far-caller */
extern int16_t buy_tile_rights_veneer(int16_t seller, int16_t nation, int16_t x, int16_t y);
#else
#define buy_tile_rights_veneer buy_tile_rights
#endif
#ifdef __CASM__
/* @casm-stub addr=0x137C seg=0x0000 cc=far-caller */
extern int16_t unit_at_route_destination_veneer(int16_t unit_index, int16_t colony_index);
#else
#define unit_at_route_destination_veneer unit_at_route_destination
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1C5C seg=0x0000 cc=far-caller */
extern int16_t choose_ocean_travel_duration_veneer(int16_t unit_index, int16_t destination_x, int16_t destination_y);
#else
#define choose_ocean_travel_duration_veneer choose_ocean_travel_duration
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1C6B seg=0x0000 cc=far-caller */
extern int16_t ship_can_enter_ocean_tile_veneer(int16_t unit_index, int16_t x, int16_t y);
#else
#define ship_can_enter_ocean_tile_veneer ship_can_enter_ocean_tile
#endif
/* @casm-stub addr=0x1C70 seg=0x0000 cc=far-caller */
extern int16_t land_returning_ship_veneer(int16_t unit_index);
/* @casm-stub addr=0x1C66 seg=0x0000 cc=far-caller */
extern int16_t tick_ocean_transit_veneer(int16_t source_offset, int16_t target_offset);

/* Shared DS state. Word- and byte-sized views are distinct when required by
 * the original instructions. Function metadata includes unused frame words;
 * value is the original AX temporary where a register is reused. */
#ifdef __CASM__
/* @casm-mem addr=0x1480 */
extern uint8_t warehouse_full_key[];
#else
#define warehouse_full_key (((uint8_t *)(void *)(g_dos_ds + 0x1480)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t order_active_nation;
#else
#define order_active_nation (active_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern int16_t order_view_nation;
#else
#define order_view_nation (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern uint16_t order_debug_reveal;
#else
#define order_debug_reveal ((*(uint16_t *)(void *)&debug_reveal))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x539E */
extern int16_t order_count_colonies;
#else
#define order_count_colonies ((*(int16_t *)(void *)&colony_count))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD6 */
extern int16_t order_context_owner;
#else
#define order_context_owner ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F5E */
extern int16_t colony_dialog_mode;
#else
#define colony_dialog_mode ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F5E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0337 */
extern uint8_t order_dialog_byte;
#else
#define order_dialog_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x0337)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x034E */
extern uint16_t order_dialog_word;
#else
#define order_dialog_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x034E))->v))
#endif
/* Royal nation slot (independent word view used when resolving destination orders). */
#ifdef __CASM__
/* @casm-mem addr=0x53D2 */
extern int16_t order_special_nation;
#else
#define order_special_nation ((*(int16_t *)(void *)&royal_nation))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D52 */
extern int16_t order_current_native;
#else
#define order_current_native ((*(int16_t *)(void *)&current_colony_id))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x853A */
extern int16_t order_map_width;
#else
#define order_map_width ((((casm_u_i16 *)(void *)(g_dos_ds + 0x853A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x853C */
extern int16_t order_map_height;
#else
#define order_map_height ((((casm_u_i16 *)(void *)(g_dos_ds + 0x853C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x014C */
extern uint16_t travel_focus_pending;
#else
#define travel_focus_pending ((((casm_u_u16 *)(void *)(g_dos_ds + 0x014C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x014E */
extern int16_t travel_focus_unit;
#else
#define travel_focus_unit ((((casm_u_i16 *)(void *)(g_dos_ds + 0x014E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9650 */
extern uint16_t census_no_colony_regions;
#else
#define census_no_colony_regions ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9650))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89A */
extern uint8_t census_threat1_colonies;
#else
#define census_threat1_colonies ((*(uint8_t *)(void *)(g_dos_ds + 0xA89A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89B */
extern uint8_t census_threat2_colonies;
#else
#define census_threat2_colonies ((*(uint8_t *)(void *)(g_dos_ds + 0xA89B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E54 */
extern int16_t census_threat1_population;
#else
#define census_threat1_population ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E54))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E52 */
extern int16_t census_threat2_population;
#else
#define census_threat2_population ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E52))->v))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct OrderPlayer {
  uint8_t reserved_00[49];
  uint8_t control;
  /* Name cursor overlaps two older byte aliases. */
  uint16_t name_cursor;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x540E */
extern struct OrderPlayer OrderPlayer[];
#else
#define OrderPlayer (((struct OrderPlayer *)(void *)((uint8_t *)(void *)Player)))
#endif

/* Low-byte view: some original tests read only the first options byte. */
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t game_options_low;
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1A1F:0x022A cc=far-caller */
extern int16_t order_route_cargo_count(int16_t load_mode);
#else
extern int16_t get_stop_cargo_count(int16_t load_column);
#define order_route_cargo_count get_stop_cargo_count
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1A1F:0x021C cc=far-caller */
extern int16_t order_route_cargo_at(int16_t cargo_index);
#else
extern int16_t get_stop_cargo_type(int16_t cargo_slot);
#define order_route_cargo_at get_stop_cargo_type
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0CD8 cc=far-caller */
extern int16_t order_cargo_trade_restricted(int16_t cargo);
#else
extern uint16_t is_commodity_boycotted(int16_t commodity);
#define order_cargo_trade_restricted is_commodity_boycotted
#endif
/* @casm-stub addr=0x191F:0x0C06 cc=far-caller */
extern int16_t order_cargo_trade_override(int16_t cargo);
/* @casm-stub addr=0x181F:0x09AE cc=far-caller */
extern int16_t order_report_number_words(int16_t slot, int16_t low_word, int16_t high_word);

#ifdef __CASM__
/* @casm-mem addr=0x1453 */
extern uint8_t colony_name_resource[];
#else
#define colony_name_resource (((uint8_t *)(void *)(g_dos_ds + 0x1453)))
#endif

/* ovl_08_thunk_21F4: resident image 0x1A3E4; target 0000:0000 */
#ifdef __CASM__
/* @casm-mem addr=0x1436 */
extern uint8_t english_section_name[];
#else
#define english_section_name (((uint8_t *)(void *)(g_dos_ds + 0x1436)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x143E */
extern uint8_t french_section_name[];
#else
#define french_section_name (((uint8_t *)(void *)(g_dos_ds + 0x143E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1445 */
extern uint8_t spanish_section_name[];
#else
#define spanish_section_name (((uint8_t *)(void *)(g_dos_ds + 0x1445)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x144D */
extern uint8_t dutch_section_name[];
#else
#define dutch_section_name (((uint8_t *)(void *)(g_dos_ds + 0x144D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5440 */
extern int16_t name_cursor_by_offset[];
#else
#define name_cursor_by_offset (((int16_t *)(void *)(((uint8_t *)(void *)Player) + 0x32)))
#endif
/* Read the next name from the nation's resource section, retaining its cursor. */
/* @casm-func addr=0x0000 seg=0x0000 size=201 cc=far-caller locals="uint8_t candidate[80], uint8_t section[20], int16_t name_index" label=ovl_08_thunk_21F4 */
void choose_next_colony_name(int16_t nation, uint8_t *name) {
  uint8_t candidate[80];
  /* The original invalid-nation path reaches the resource lookup without a section. */
  uint8_t section[20];
  int16_t name_index;
  int16_t value;
  int16_t player_offset;
  crt_strcpy(name, &colony_name_initial);
  value = nation;
  if (/* @casm form=or */ value != 0) {
    if ((/* @casm form=dec */ --value) == 0) goto french_section;
    if ((/* @casm form=dec */ --value) == 0) goto spanish_section;
    if ((/* @casm form=dec */ --value) == 0) goto dutch_section;
  } else {
    (/* @casm order=rtl form=shared-call */ crt_strcpy(section, english_section_name));
    goto open_colony_names;
  }
open_colony_names:
  value = ovl_24_thunk_1928__far_191F_0928(colony_name_resource, section);
  if (/* @casm form=or */ value == 0) goto start_name_list;
  /* @casm pad=nop2 */ goto close_name_resource;
french_section:
  (/* @casm order=rtl form=shared-call */ crt_strcpy(section, french_section_name));
  /* @casm pad=nop */ goto open_colony_names;
spanish_section:
  (/* @casm order=rtl form=shared-call */ crt_strcpy(section, spanish_section_name));
  /* @casm pad=nop */ goto open_colony_names;
dutch_section:
  (/* @casm order=rtl form=shared-call */ crt_strcpy(section, dutch_section_name));
  /* @casm pad=nop */ goto open_colony_names;
start_name_list:
  name_index = 0;
  /* @casm pad=nop */ goto check_name_index;
read_name_candidate:
  ovl_24_thunk_191C__far_191F_091C();
  crt_strcpy(candidate, (uint8_t *)ovl_24_thunk_1FC4__far_191F_0FC4());
  if (candidate[0] == ASCII_AT) goto close_name_resource;
  if (name_index != 0) {
    value = name_index;
    player_offset = nation * PLAYER_STRIDE;
    if (/* @casm form=dir-rm */ *(int16_t *)((uint8_t *)name_cursor_by_offset + player_offset) != value) goto advance_name_index;
  }
  crt_strcpy(name, candidate);
advance_name_index:
  /* @casm form=inc */ ++name_index;
check_name_index:
  value = name_index;
  player_offset = nation * PLAYER_STRIDE;
  if (*(int16_t *)((uint8_t *)name_cursor_by_offset + player_offset) >= value) goto read_name_candidate;
  uint8_t *name_ptr = name;
  name_ptr[23] = 0;
  /* @casm form=inc */ ++OrderPlayer[nation].name_cursor;
close_name_resource:
  ovl_24_thunk_1FB8__far_191F_0FB8();
  return;
}

/* Alignment at 0x00C9. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_21D8: resident image 0x1A3C8; target 0000:00CA */
#ifdef __CASM__
/* @casm-mem addr=0x8D4E */
extern uint8_t *buy_tile_colony_row;
#else
#define buy_tile_colony_row (((uint8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4E))))
#endif
/* Buy native land only when the treasury can also cover half the price afterward. */
/* @casm-func addr=0x00CA seg=0x0000 size=141 cc=far-caller save-regs=di,si locals="int16_t result, int16_t price" label=ovl_08_thunk_21D8 */
int16_t buy_tile_rights(int16_t seller, int16_t nation, int16_t x, int16_t y) {
  int16_t result;
  int16_t price;
  result = 0;
  if (nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[nation].control == PLAYER_CONTROL_HUMAN) goto return_purchase_result;
  }
  price = trade_overlay_compute_amount(seller, nation, x, y);
  {
    int32_t treasury = (int32_t)get_colony_treasury(nation);
    int16_t rem_lo = (int16_t)treasury;
    int16_t cost_lo = price;
    int16_t rem_hi = (int16_t)((uint32_t)treasury >> 16);
    /* @casm wide=dx:ax */ int32_t cost32 = (int32_t)cost_lo;
    int32_t remainder = casm_make32(rem_hi, rem_lo);
    remainder -= cost32;
    int16_t debit_lo = (int16_t)cost32;
    int16_t half_lo = (int16_t)cost32 >> 1;
    int16_t debit_hi = (int16_t)((uint32_t)cost32 >> 16);
    int32_t half32 = (int32_t)half_lo;
    if (remainder < half32) goto return_purchase_result;
    colony_field_set_negated(nation, debit_lo, debit_hi);
  }
  {
    uint8_t *row = buy_tile_colony_row;
    /* @casm form=inc */ ++row[5];
  }
  set_map_layer_bit(x, y, 16, 1);
  result = 1;
return_purchase_result:
  return result;
}

/* Alignment at 0x0157. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_21E6: resident image 0x1A3D6; target 0000:0158 */
/* Byte-offset views of unit records and player control, for shared BX indexing. */
#ifdef __CASM__
/* @casm-mem addr=0x3159 */
extern uint8_t ovl08_tools_by_offset[];
#else
#define ovl08_tools_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x15)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t ovl08_type_by_offset[];
#else
#define ovl08_type_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t ovl08_owner_by_offset[];
#else
#define ovl08_owner_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315b */
extern uint8_t ovl08_profession_by_offset[];
#else
#define ovl08_profession_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543f */
extern uint8_t ovl08_control_by_offset[];
#else
#define ovl08_control_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
/* Byte-offset coordinate views for the shared route comparison. */
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t unit_x_by_offset[];
#else
#define unit_x_by_offset (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t unit_y_by_offset[];
#else
#define unit_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif
/* Spend one job's tools; convert an exhausted pioneer back to a colonist. */
/* @casm-func addr=0x0158 seg=0x0000 size=78 cc=far-caller label=ovl_08_thunk_21E6 */
void consume_pioneer_tools(int16_t unit_index) {
  int16_t record_offset;
  uint8_t zero;
  uint8_t owner_flags;
  uint16_t nation;
  record_offset = unit_index * UNIT_STRIDE;
  ovl08_tools_by_offset[record_offset] -= PIONEER_TOOLS_PER_JOB;
  if (ovl08_tools_by_offset[record_offset] < (uint8_t)PIONEER_TOOLS_PER_JOB) {
    /* @casm form=sub-zero */ zero = 0;
    ovl08_tools_by_offset[record_offset] = zero;
    ovl08_type_by_offset[record_offset] = zero;
    if (ovl08_profession_by_offset[record_offset] == (uint8_t)24) {
      ovl08_type_by_offset[record_offset] = 3;
    }
    owner_flags = Unit[unit_index].owner;
    owner_flags &= NATION_INDEX_MASK;
    if (owner_flags < (uint8_t)EUROPEAN_NATION_COUNT) {
      nation = (uint16_t)owner_flags;
      record_offset = nation * PLAYER_STRIDE;
      if (/* @casm form=dir-rm */ ovl08_control_by_offset[record_offset] != (uint8_t)0) goto done;
      turn_overlay_status_text(0x145a, 3);
    }
  }
done:
  return;
}

/* ovl_08_thunk_11C2: resident image 0x193B2; target 0000:01A6 */
/* Shared unit byte: progress of a land order or remaining transit turns. */
#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t unit_progress_by_offset[];
#else
#define unit_progress_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_by_offset[];
#else
#define unit_order_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F78 */
extern uint8_t pioneer_work_table[];
#else
#define pioneer_work_table (((uint8_t *)(void *)(g_dos_ds + 0x2F78)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F80 */
extern uint8_t pioneer_yield_table[];
#else
#define pioneer_yield_table (((uint8_t *)(void *)(g_dos_ds + 0x2F80)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint16_t pioneer_options;
#else
#define pioneer_options (CASM_DS_U16(0x5382))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct PioneerColony {
  uint8_t x;
  uint8_t y;
  uint8_t name[24];
  uint8_t reserved_1a[138];
  int16_t lumber;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern struct PioneerColony *pioneer_colony;
#else
#define pioneer_colony (((struct PioneerColony *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8542))))
#endif
/* @casm-stub addr=0x181F:0x070E cc=far-caller */
extern uint8_t far *pioneer_terrain_at(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0740 cc=far-caller */
extern uint8_t far *pioneer_flags_at(int16_t x, int16_t y);
/* Advance terrain work, deliver cleared lumber, and account for native land use. */
/* @casm-func addr=0x01A6 seg=0x0000 size=896 cc=far-caller save-regs=si locals="int16_t tile_owner, uint8_t far *flags_ptr, int16_t unused_frame_08, int16_t region, int16_t plow, int16_t terrain, int16_t lumber, int16_t yield, int16_t expert, int16_t unused_frame_16, int16_t tile_x, int16_t tile_y, int16_t credit, int16_t credit_base, int16_t nation, uint8_t far *terrain_ptr, int16_t unused_frame_26, int16_t work_turns, int16_t unused_frame_2a" label=ovl_08_thunk_11C2 */
void finish_clearcut_or_plow(int16_t unit_index) {
  int16_t tile_owner, region, plow, terrain, lumber, yield, expert, tile_x, tile_y, credit, credit_base, nation, work_turns;
  uint8_t far *flags_ptr;
  uint8_t far *terrain_ptr;
  int16_t value;
  int16_t cached_unit;
  int16_t unit_offset;
  unit_offset = unit_index * UNIT_STRIDE;
  {
    uint16_t x_word = unit_x_by_offset[unit_offset];
    tile_x = x_word;
    /* @casm loc=cx */ uint16_t y_word = unit_y_by_offset[unit_offset];
    tile_y = y_word;
    cached_unit = unit_offset;
    region = (/* @casm stage=after-push */ find_colony_at_tile(x_word, y_word));
  }
  terrain_ptr = pioneer_terrain_at(tile_x, tile_y);
  flags_ptr = pioneer_flags_at(tile_x, tile_y);
  terrain = get_terrain_type_ex(tile_x, tile_y);
  {
    uint8_t owner = ovl08_owner_by_offset[cached_unit];
    value = ((uint16_t)owner & NATION_INDEX_MASK);
    nation = value;
  }
  if (terrain >= 8) {
    if (terrain < 16) goto forest_work;
  }
  if (terrain < 16) goto check_plow_terrain;
  if (terrain >= 24) goto check_plow_terrain;
forest_work:
  plow = 0;
  goto advance_pioneer_work;
check_plow_terrain:
  /* @casm branch=near */ if ((screen_read_b(tile_x, tile_y) & 64) != 0) goto cancel_pioneer_order;
  /* @casm branch=near */ if (terrain == TERRAIN_OCEAN) goto cancel_pioneer_order;
  /* @casm branch=near */ if (terrain == TERRAIN_HIGH_SEAS) goto cancel_pioneer_order;
  plow = 1;
advance_pioneer_work:
  update_unit_field_02(unit_index);
  unit_offset = unit_index * UNIT_STRIDE;
  /* @casm form=inc */ ++unit_progress_by_offset[unit_offset];
  {
    int16_t terrain_offset = terrain;
    terrain_offset <<= TERRAIN_TABLE_SHIFT;
    uint16_t turns = pioneer_work_table[terrain_offset];
    /* @casm form=inc */ ++turns;
    /* @casm form=inc */ ++turns;
    work_turns = turns;
  }
  if (ovl08_profession_by_offset[unit_offset] == PIONEER_EXPERT_PROFESSION) {
    value = 1;
  } else {
    /* @casm form=sub-zero */ value = 0;
  }
  expert = value;
  if (/* @casm form=or */ value != 0) {
    value = work_turns;
    value >>= 1;
    work_turns = value;
  }
  {
    uint8_t threshold = (uint8_t)work_turns;
    unit_offset = unit_index * UNIT_STRIDE;
    /* @casm branch=near */ if (unit_progress_by_offset[unit_offset] < threshold) goto return_pioneer_work;
    /* @casm form=sub-zero */ uint8_t zero = 0;
    unit_progress_by_offset[unit_offset] = zero;
    unit_order_by_offset[unit_offset] = zero;
  }
  /* @casm branch=near */ if (order_count_colonies == 0) goto check_clearcut_view;
  /* @casm branch=near */ if (plow != 0) goto check_clearcut_view;
  value = (/* @casm order=rtl */ find_nearest_colony(tile_x, tile_y, (/* @casm form=imm16 */ ((uint16_t)ovl08_owner_by_offset[unit_offset] & NATION_INDEX_MASK)), -1));
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto check_clearcut_view;
  /* @casm branch=near */ if (nearest_colony_distance > 3) goto check_clearcut_view;
  {
    int16_t terrain_offset = terrain;
    terrain_offset <<= TERRAIN_TABLE_SHIFT;
    uint16_t amount = pioneer_yield_table[terrain_offset];
    yield = amount;
  }
  {
    struct PioneerColony *colony = pioneer_colony;
    if ((screen_read_b((uint16_t)colony->x, (uint16_t)colony->y) & 10) == 0) goto check_lumber_bonus;
  }
  /* @casm form=inc */ ++yield;
check_lumber_bonus:
  if (/* @casm form=or */ get_colony_flag_bit_cur(36) == 0) {
    yield = 1;
  }
  value = get_difficulty_multiplier();
  {
    struct PioneerColony *colony = pioneer_colony;
    value -= colony->lumber;
    uint8_t shift = (uint8_t)expert;
    int16_t max_lumber = yield * 20;
    max_lumber <<= shift;
    if (value <= max_lumber) goto nonnegative_lumber;
    value = max_lumber;
  }
nonnegative_lumber:
  if (/* @casm form=or */ value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  lumber = value;
  if (/* @casm form=or */ value != 0) {
    if (nation >= EUROPEAN_NATION_COUNT) goto store_lumber;
    if (OrderPlayer[nation].control != PLAYER_CONTROL_HUMAN) goto store_lumber;
    report_tile_coordinate(0, (int32_t)value);
    {
      uint8_t *name = (uint8_t *)pioneer_colony;
      /* @casm form=inc */ ++name;
      /* @casm form=inc */ ++name;
      ovl_23_thunk_0416(0, name);
    }
    advance_turn_inner_18842(&clearcut_status_key, 5);
  }
store_lumber:
  value = lumber;
  {
    struct PioneerColony *colony = pioneer_colony;
    colony->lumber += value;
  }
check_clearcut_view:
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto scroll_clearcut_tile;
  if (order_debug_reveal == 0) goto update_terrain;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
    /* @casm pad=nop */ goto clearcut_view_mask;
  }
  value = 0x4000;
clearcut_view_mask:
  if ((pioneer_options & value) == 0) goto update_terrain;
scroll_clearcut_tile:
  check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
update_terrain:
  if (plow == 0) {
    *terrain_ptr -= 8;
  } else {
    *flags_ptr |= 64;
  }
  consume_pioneer_tools_veneer(unit_index);
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto redraw_clearcut_tile;
  if (order_debug_reveal == 0) goto check_clearcut_credit;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
    /* @casm pad=nop */ goto redraw_view_mask;
  }
  value = 0x4000;
redraw_view_mask:
  if ((pioneer_options & value) == 0) goto check_clearcut_credit;
redraw_clearcut_tile:
  (/* @casm order=rtl */ ovl_21_thunk_09BA((/* @casm form=dec */ tile_x - 1), (/* @casm form=dec */ tile_y - 1), 3, 3, 1));
check_clearcut_credit:
  /* @casm branch=near */ if (plow != 0) goto return_pioneer_work;
  value = update_trade_tile_display(tile_x, tile_y, -1, region);
  tile_owner = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto return_pioneer_work;
  /* @casm branch=near */ if ((screen_read_b(tile_x, tile_y) & 16) != 0) goto return_pioneer_work;
  value = get_indian_nation_at_tile(tile_x, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto return_pioneer_work;
  value = colony_ship_type_get(order_current_native);
  /* @casm branch=near */ if (nearest_colony_distance > value) goto return_pioneer_work;
  value = get_nation_bit_flag(nation, 2);
  if (/* @casm form=or */ value != 0) goto return_pioneer_work;
  value = (buy_tile_rights_veneer(tile_owner, nation, tile_x, tile_y));
  if (/* @casm form=or */ value != 0) goto return_pioneer_work;
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control != PLAYER_CONTROL_HUMAN) goto calculate_clearcut_credit;
    value = (uint16_t)difficulty;
  }
calculate_clearcut_credit:
  value += 5;
  credit_base = value;
  credit = value;
  if (nearest_colony_distance <= 2) {
    value <<= 1;
    credit = value;
  }
  if (nearest_colony_distance <= 1) {
    value = credit_base;
    credit += value;
  }
  assign_colonist_inner_18F5C(order_current_native, nation, credit, 2);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER)
  goto return_pioneer_work;
#else
  /* @casm pad=nop */ return;
#endif
cancel_pioneer_order:
  Unit[unit_index].order = 0;
return_pioneer_work:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER)
  if (Unit[unit_index].type == 2 && Unit[unit_index].order == 0 &&
      unit_index >= 0 && unit_index < COL_PATCH_MAX_UNITS && col_patch_unit_auto[unit_index] == 2) {
    if ((*flags_ptr & 10) == 0 && (screen_read_b(tile_x, tile_y) & 64) == 0) {
      Unit[unit_index].order = 9;
    }
  }
#endif
  return;
}

/* ovl_08_thunk_1216: resident image 0x19406; target 0000:0526 */
/* Advance road work, update the map, and account for native land use. */
/* @casm-func addr=0x0526 seg=0x0000 size=584 cc=far-caller save-regs=si locals="int16_t tile_owner, int16_t unused_frame_04, int16_t region, int16_t terrain, int16_t native_reach, int16_t tile_x, int16_t tile_y, uint8_t far *flags_ptr, int16_t credit, int16_t credit_base, int16_t nation, int16_t work_turns, int16_t unused_frame_1c" label=ovl_08_thunk_1216 */
void finish_road_construction(int16_t unit_index) {
  int16_t tile_owner, region, terrain, native_reach, tile_x, tile_y, credit, credit_base, nation, work_turns;
  uint8_t far *flags_ptr;
  int16_t value;
  int16_t cached_unit;
  int16_t unit_offset;
  unit_offset = unit_index * UNIT_STRIDE;
  {
    uint16_t x_word = unit_x_by_offset[unit_offset];
    tile_x = x_word;
    /* @casm loc=cx */ uint16_t y_word = unit_y_by_offset[unit_offset];
    tile_y = y_word;
    cached_unit = unit_offset;
    region = (/* @casm stage=after-push */ find_colony_at_tile(x_word, y_word));
  }
  flags_ptr = pioneer_flags_at(tile_x, tile_y);
  terrain = get_terrain_type_ex(tile_x, tile_y);
  {
    uint8_t owner = ovl08_owner_by_offset[cached_unit];
    value = ((uint16_t)owner & NATION_INDEX_MASK);
    nation = value;
  }
  if ((*flags_ptr & 10) != 0) {
    /* @casm branch=near */ goto cancel_road_order;
  }
  update_unit_field_02(unit_index);
  /* @casm form=inc */ ++unit_progress_by_offset[cached_unit];
  {
    int16_t terrain_offset = terrain;
    terrain_offset <<= TERRAIN_TABLE_SHIFT;
    uint16_t turns = pioneer_work_table[terrain_offset];
    work_turns = turns;
    if (ovl08_profession_by_offset[cached_unit] != PIONEER_EXPERT_PROFESSION) goto check_road_progress;
    turns = (int16_t)turns >> 1;
    work_turns = turns;
  }
check_road_progress:
  {
    uint8_t threshold = (uint8_t)work_turns;
    unit_offset = unit_index * UNIT_STRIDE;
    /* @casm branch=near */ if (unit_progress_by_offset[unit_offset] < threshold) goto return_road_work;
    /* @casm form=sub-zero */ uint8_t zero = 0;
    unit_progress_by_offset[unit_offset] = zero;
    unit_order_by_offset[unit_offset] = zero;
  }
  if (order_count_colonies != 0) {
    cached_unit = unit_offset;
    (/* @casm order=rtl */ find_nearest_colony(tile_x, tile_y, -1, -1));
    {
      uint8_t owner = ovl08_owner_by_offset[cached_unit];
      owner &= NATION_INDEX_MASK;
      uint8_t *colony = (uint8_t *)pioneer_colony;
      if (owner != colony[26]) goto check_road_view;
      *(uint16_t *)(colony + 152) += 10;
    }
  }
check_road_view:
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto scroll_road_tile;
  if (order_debug_reveal == 0) goto set_road_flag;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
  } else {
    value = 0x4000;
  }
  if ((pioneer_options & value) == 0) goto set_road_flag;
scroll_road_tile:
  check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
set_road_flag:
  *flags_ptr |= 8;
  consume_pioneer_tools_veneer(unit_index);
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto redraw_road_tile;
  if (order_debug_reveal == 0) goto refresh_road_tile;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
  } else {
    value = 0x4000;
  }
  if ((pioneer_options & value) == 0) goto refresh_road_tile;
redraw_road_tile:
  (/* @casm order=rtl */ ovl_21_thunk_09BA((/* @casm form=dec */ tile_x - 1), (/* @casm form=dec */ tile_y - 1), 3, 3, 1));
refresh_road_tile:
  value = update_trade_tile_display(tile_x, tile_y, -1, region);
  tile_owner = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto return_road_work;
  /* @casm branch=near */ if ((screen_read_b(tile_x, tile_y) & 16) != 0) goto return_road_work;
  value = get_indian_nation_at_tile(tile_x, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto return_road_work;
  value = colony_ship_type_get(order_current_native);
  native_reach = value;
  value = nearest_colony_distance;
  /* @casm branch=near */ if (native_reach < value) goto return_road_work;
  value = (buy_tile_rights_veneer(tile_owner, nation, tile_x, tile_y));
  if (/* @casm form=or */ value != 0) goto return_road_work;
  value = get_nation_bit_flag(nation, 2);
  if (/* @casm form=or */ value != 0) goto return_road_work;
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control != PLAYER_CONTROL_HUMAN) goto calculate_road_credit;
    value = (uint16_t)difficulty;
  }
calculate_road_credit:
  value += 3;
  credit_base = value;
  credit = value;
  if (nearest_colony_distance <= 2) {
    value <<= 1;
    credit = value;
  }
  if (nearest_colony_distance <= 1) {
    value = credit_base;
    credit += value;
  }
  assign_colonist_inner_18F5C(order_current_native, nation, credit, 1);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER)
  goto return_road_work;
#else
  /* @casm pad=nop */ return;
#endif
cancel_road_order:
  Unit[unit_index].order = 0;
return_road_work:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER)
  if (Unit[unit_index].type == 2 && Unit[unit_index].order == 0 &&
      unit_index >= 0 && unit_index < COL_PATCH_MAX_UNITS && col_patch_unit_auto[unit_index] == 2) {
    for (credit = 0; credit < 8; ++credit) {
      credit_base = (int16_t)(tile_x + (int8_t)x_offsets[credit]);
      work_turns = (int16_t)(tile_y + (int8_t)y_offsets[credit]);
      if (check_bounds_2d(credit_base, work_turns) != 0 && get_terrain_type_ex(credit_base, work_turns) < 25) {
        if ((screen_read_b(credit_base, work_turns) & 0x5A) == 0 && find_unit_at_tile(credit_base, work_turns) < 0) {
          Unit[unit_index].goto_x = (uint8_t)credit_base;
          Unit[unit_index].goto_y = (uint8_t)work_turns;
          Unit[unit_index].order = 3;
          break;
        }
      }
    }
  }
#endif
  return;
}

/* ovl_08_thunk_11FA: resident image 0x193EA; target 0000:076E */
#ifdef __CASM__
/* @casm-stub addr=0x1377 seg=0x0000 cc=far-caller */
extern void choose_next_colony_name_veneer(int16_t nation, uint8_t *name);
#else
#define choose_next_colony_name_veneer choose_next_colony_name
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t founding_game_section[];
#else
#define founding_game_section (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x146F */
extern uint8_t founding_colony_key[];
#else
#define founding_colony_key (((uint8_t *)(void *)(g_dos_ds + 0x146F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9820 */
extern uint8_t founding_dialog_name[];
#else
#define founding_dialog_name (((uint8_t *)(void *)(g_dos_ds + 0x9820)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x884E */
extern int16_t founding_turn_by_offset[];
#else
#define founding_turn_by_offset (((int16_t *)(void *)(((uint8_t *)(void *)Nation) + 0x46)))
#endif
/* @casm-stub addr=0x191F:0x0120 cc=far-callee reg-args=bx,ax,dx */
extern int16_t founding_name_dialog(uint8_t *section, uint8_t *key, uint8_t *name, int16_t limit);
/* Validate the founding tile, name the settlement, and consume its founder. */
/* @casm-func addr=0x076E seg=0x0000 size=515 cc=far-caller save-regs=si locals="int16_t colony, uint8_t name[80], int16_t terrain, int16_t founding_flag, int16_t dialog_flags, int16_t unused_frame_5a, int16_t tile_x, int16_t tile_y, int16_t founding_status, int16_t placement_flag, uint8_t far *terrain_ptr" label=ovl_08_thunk_11FA */
void found_colony(int16_t unit_index) {
  int16_t colony;
  uint8_t name[80];
  int16_t terrain, founding_flag, dialog_flags, tile_x, tile_y, founding_status, placement_flag;
  uint8_t far *terrain_ptr;
  int16_t value;
  int16_t cached_unit;
  int16_t unit_offset;
  /* @casm form=sub-zero */ value = 0;
  founding_status = value;
  dialog_flags = value;
  founding_flag = value;
  unit_offset = unit_index * UNIT_STRIDE;
  {
    uint16_t x_word = unit_x_by_offset[unit_offset];
    tile_x = x_word;
    /* @casm loc=cx */ uint16_t y_word = unit_y_by_offset[unit_offset];
    tile_y = y_word;
    cached_unit = unit_offset;
    terrain_ptr = (/* @casm stage=after-push */ pioneer_terrain_at(x_word, y_word));
  }
  terrain = get_terrain_type_ex(tile_x, tile_y);
  placement_flag = 1;
  {
    /* @casm form=sub-zero */ uint8_t zero = 0;
    unit_progress_by_offset[cached_unit] = zero;
    unit_order_by_offset[cached_unit] = zero;
  }
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto scroll_founding_tile;
  if (order_debug_reveal == 0) goto generate_colony_name;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
  } else {
    value = 0x4000;
  }
  if ((pioneer_options & value) == 0) goto generate_colony_name;
scroll_founding_tile:
  check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
generate_colony_name:
  choose_next_colony_name_veneer(order_active_nation, name);
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control != PLAYER_CONTROL_HUMAN) goto create_colony;
    colony_dialog_mode = 5;
    value = (/* @casm form=lea */ founding_name_dialog(founding_game_section, founding_colony_key, name, 23));
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto return_founding;
    colony_dialog_mode = -1;
  }
create_colony:
  update_unit_field_02(unit_index);
  value = turn;
  {
    int16_t player_offset = order_active_nation * 0x13c;
    *(int16_t *)((uint8_t *)founding_turn_by_offset + player_offset) = value;
  }
  value = ovl_03_thunk_19B2__far_191F_09B2(order_active_nation, tile_x, tile_y, unit_index);
  colony = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto return_founding;
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control == PLAYER_CONTROL_HUMAN) goto set_founding_flags;
  }
  (/* @casm order=rtl */ crt_strcpy((/* @casm form=inc */ (uint8_t *)pioneer_colony + 2), name));
set_founding_flags:
  set_game_flag_bit(32, 1);
  set_game_flag_bit(24, 1);
  set_game_flag_bit(21, 1);
  set_game_flag_bit(27, 1);
  set_game_flag_bit(39, 1);
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control != PLAYER_CONTROL_HUMAN) goto check_founding_redraw;
    (/* @casm order=rtl */ crt_strcpy((/* @casm form=inc */ (uint8_t *)pioneer_colony + 2), founding_dialog_name));
  }
check_founding_redraw:
  value = order_view_nation;
  if (/* @casm form=dir-rm */ order_active_nation == value) goto redraw_founding_viewport;
  if (order_debug_reveal == 0) goto check_founding_ui;
  if (order_active_nation >= EUROPEAN_NATION_COUNT) {
    value = -0x8000;
  } else {
    value = 0x4000;
  }
  if ((pioneer_options & value) == 0) goto check_founding_ui;
redraw_founding_viewport:
  set_related_1900C(1);
check_founding_ui:
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control != PLAYER_CONTROL_HUMAN) goto return_founding;
    decode_sound_flags(84);
    dispatch_flag_action(2);
    order_dialog_byte = 0;
    order_dialog_word = 0;
    advance_turn_inner_187F8(colony);
  }
return_founding:
  return;
}

/* Alignment at 0x0971. */
/* @casm-pad bytes=1 byte=0x90 */
/* Unit-field views preserve the cached record index and original byte lanes. */

/* ovl_08_thunk_14BA: resident image 0x196AA; target 0000:0972 */
#ifdef __CASM__
/* @casm-mem addr=0x3155 */
extern uint8_t ovl08_ship_field_3155[];
#else
#define ovl08_ship_field_3155 (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3156 */
extern uint8_t ovl08_ship_field_3156[];
#else
#define ovl08_ship_field_3156 (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x12)))
#endif
/* Advance a unit toward its saved destination and resolve arrival orders. */
/* @casm-func addr=0x0972 seg=0x0000 size=436 cc=far-caller save-regs=si locals="int16_t old_count, int16_t unused_frame_04" label=ovl_08_thunk_14BA */
void advance_goto_order(int16_t unit_index) {
  int16_t old_count;
  int16_t value;
  int16_t unit_offset;
  /* @casm loc=si */ int16_t cached_si;
  /* @casm loc=si */ int16_t direction;
  uint8_t unit_x;
  /* @casm loc=cl */ uint8_t unit_y;
  unit_offset = unit_index * UNIT_STRIDE;
  if (unit_order_by_offset[unit_offset] == 12) {
    order_context_owner = -1;
  } else {
    unit_offset = unit_index * UNIT_STRIDE;
    value = (uint16_t)ovl08_owner_by_offset[unit_offset] & NATION_INDEX_MASK;
    order_context_owner = value;
  }
  value = unit_index;
  value = ovl_19_thunk_2210__far_1A1F_0210(value);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto check_no_direction;
  /* @casm branch=near */ if (value >= 8) goto check_no_direction;
  {
    /* @casm loc=cx */ uint16_t owner;
    owner = unit_count;
    old_count = owner;
    unit_offset = unit_index * UNIT_STRIDE;
    {
      /* @casm loc=cl */ uint8_t owner_byte = ovl08_owner_by_offset[unit_offset];
      owner_byte &= NATION_INDEX_MASK;
      if (owner_byte >= 4) goto move_ai_goto_unit;
      owner = owner_byte;
    }
    cached_si = owner * PLAYER_STRIDE;
    if (/* @casm form=dir-rm */ ovl08_control_by_offset[cached_si] != 0) goto move_ai_goto_unit;
  }
  /* F44a: SI holds the direction for both delta pushes, then the unit offset. */
  direction = value;
  cached_si = unit_offset;
  value = (/* @casm stage=after-push */ ovl_07_thunk_144E__far_191F_044E(
      (int8_t)x_offsets[direction], (int8_t)y_offsets[direction]));
  if (/* @casm form=or */ value == 0) goto check_goto_completion;
  unit_order_by_offset[cached_si] = 0;
  goto check_goto_completion;
move_ai_goto_unit:
  unit_offset = value;
  value = (int8_t)y_offsets[unit_offset];
  cached_si = unit_index * UNIT_STRIDE;
  {
    /* @casm loc=cx */ uint16_t lane = unit_y_by_offset[cached_si];
    /* The X sum lands in CX (add cx,ax; push cx); the Y sum stays in AX. */
    /* @casm loc=cx */ int16_t x_lane;
    (/* @casm order=rtl */ ovl_07_thunk_2142__far_1A1F_0142(unit_index,
      (x_lane = (int16_t)(int8_t)x_offsets[unit_offset] + (/* @casm loc=cx */ (uint16_t)unit_x_by_offset[cached_si])),
      value + lane));
  }
check_goto_completion:
  value = unit_count;
  /* @casm branch=near */ if (old_count != value) goto finish_goto;
  unit_offset = unit_index * UNIT_STRIDE;
  unit_x = unit_x_by_offset[unit_offset];
  /* @casm branch=near */ if (/* @casm form=dir-rm */ ovl08_goto_x_by_offset[unit_offset] != unit_x) goto finish_goto;
  unit_y = unit_y_by_offset[unit_offset];
  /* @casm branch=near */ if (/* @casm form=dir-rm */ ovl08_goto_y_by_offset[unit_offset] != unit_y) goto finish_goto;
  cached_si = unit_offset;
  value = (/* @casm stage=after-push */ get_terrain_type_ex(
    ((uint16_t)unit_x),
    (/* @casm loc=cx */ (uint16_t)unit_y)));
  if (value != 26) goto finish_goto_arrival;
  if (unit_order_by_offset[cached_si] == 12) goto finish_goto_arrival;
  if (order_active_nation < EUROPEAN_NATION_COUNT) {
    if (OrderPlayer[order_active_nation].control == PLAYER_CONTROL_HUMAN) goto check_special_nation;
  }
  if (Unit[unit_index].sprite != 69) goto finish_goto_arrival;
check_special_nation:
  if ((game_options_low & 1) != 0) {
    value = order_special_nation;
    if (/* @casm form=dir-rm */ order_active_nation != value) goto finish_goto_arrival;
    if (Unit[unit_index].type != UNIT_TYPE_ARTILLERY) goto finish_goto_arrival;
  }
  value = unit_index;
  active_unit = value;
  ovl_08_thunk_1208__far_191F_0208();
  {
    uint8_t owner_nibble = ovl08_owner_by_offset[(unit_index * UNIT_STRIDE)];
    owner_nibble &= NATION_INDEX_MASK;
    if (owner_nibble != (uint8_t)view_nation) goto finish_goto_arrival;
  }
  show_unit_info_a(active_unit);
finish_goto_arrival:
  unit_offset = unit_index * UNIT_STRIDE;
  if (ovl08_type_by_offset[unit_offset] == 2) {
    ovl08_ship_field_3155[unit_offset] = 0;
    ovl08_ship_field_3156[unit_offset] = 255;
  }
  if (Unit[unit_index].order == 11) {
    update_unit_field_02(unit_index);
  }
  unit_offset = unit_index * UNIT_STRIDE;
  if (unit_order_by_offset[unit_offset] == 2) goto finish_goto;
  if (unit_order_by_offset[unit_offset] == 12) goto finish_goto;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER)
  if (Unit[unit_index].type == 2 && Unit[unit_index].order == 3 &&
      unit_index >= 0 && unit_index < COL_PATCH_MAX_UNITS && col_patch_unit_auto[unit_index] == 2) {
    int16_t px = (uint16_t)Unit[unit_index].x;
    int16_t py = (uint16_t)Unit[unit_index].y;
    int16_t pterr = get_terrain_type_ex(px, py);
    int16_t preserve_forest = (pterr >= 8 && pterr < 24 && get_tile_resource_type(px, py) > 0);
    old_count = screen_read_b(px, py);
    if ((old_count & 64) == 0 && pterr < 25) {
      if (!preserve_forest && (old_count & 16) == 0) {
        Unit[unit_index].order = 8;
        goto finish_goto;
      }
      if ((old_count & 10) == 0) {
        Unit[unit_index].order = 9;
        goto finish_goto;
      }
    }
  }
#endif
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_SCOUT)
  if (Unit[unit_index].type == 5 && Unit[unit_index].order == 3 &&
      unit_index >= 0 && unit_index < COL_PATCH_MAX_UNITS && col_patch_unit_auto[unit_index] == 1) {
    for (cached_si = 0; cached_si < 8; ++cached_si) {
      if (check_bounds_2d((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]),
                          (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si])) != 0) {
        old_count = find_unit_at_tile((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]),
                                      (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si]));
        if (old_count >= 0 && (Unit[old_count].owner & NATION_INDEX_MASK) != (Unit[unit_index].owner & NATION_INDEX_MASK)) {
          Unit[unit_index].order = 0;
          col_patch_unit_auto[unit_index] = 0;
          goto finish_goto;
        }
      }
    }
    /* Seek nearest revealed, unoccupied Lost City Rumor within radius 3 (Scouts get rumor bonuses). */
    {
      int16_t sx = (int16_t)Unit[unit_index].x;
      int16_t sy = (int16_t)Unit[unit_index].y;
      uint8_t vis_mask = (uint8_t)(0x10 << (Unit[unit_index].owner & NATION_INDEX_MASK));
      int16_t best_rx = -1, best_ry = -1, best_dist = 99;
      int16_t rdx, rdy;
      for (rdy = -3; rdy <= 3; ++rdy) {
        for (rdx = -3; rdx <= 3; ++rdx) {
          int16_t rx = sx + rdx;
          int16_t ry = sy + rdy;
          int16_t dist = (rdx < 0 ? -rdx : rdx) + (rdy < 0 ? -rdy : rdy);
          if (dist == 0 || dist >= best_dist) continue;
          if (check_bounds_2d(rx, ry) == 0) continue;
          if (get_terrain_type_ex(rx, ry) >= 25) continue;
          if ((screen_read_d(rx, ry) & vis_mask) == 0) continue;
          if (check_tile_has_rumor(rx, ry) == 0) continue;
          if (find_unit_at_tile(rx, ry) >= 0) continue;
          best_dist = dist;
          best_rx = rx;
          best_ry = ry;
        }
      }
      if (best_rx >= 0) {
        Unit[unit_index].goto_x = (uint8_t)best_rx;
        Unit[unit_index].goto_y = (uint8_t)best_ry;
        Unit[unit_index].order = 3;
        goto finish_goto;
      }
    }
    for (cached_si = 0; cached_si < 8; ++cached_si) {
      if (check_bounds_2d((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]),
                          (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si])) != 0 &&
          get_terrain_type_ex((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]),
                              (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si])) < 25) {
        if ((screen_read_d((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]),
                           (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si])) &
             (uint8_t)(0x10 << (Unit[unit_index].owner & NATION_INDEX_MASK))) == 0) {
          Unit[unit_index].goto_x = (uint8_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si]);
          Unit[unit_index].goto_y = (uint8_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si]);
          Unit[unit_index].order = 3;
          goto finish_goto;
        }
      }
    }
    for (cached_si = 0; cached_si < 8; ++cached_si) {
      if (check_bounds_2d((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si] * 3),
                          (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si] * 3)) != 0 &&
          get_terrain_type_ex((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si] * 3),
                              (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si] * 3)) < 25) {
        if ((screen_read_d((int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si] * 3),
                           (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si] * 3)) &
             (uint8_t)(0x10 << (Unit[unit_index].owner & NATION_INDEX_MASK))) == 0) {
          Unit[unit_index].goto_x = (uint8_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[cached_si] * 3);
          Unit[unit_index].goto_y = (uint8_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[cached_si] * 3);
          Unit[unit_index].order = 3;
          goto finish_goto;
        }
      }
    }
  }
#endif
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_REPAIR_AND_PATROL)
  if (Unit[unit_index].type >= 13 && Unit[unit_index].type <= 18 &&
      (Unit[unit_index].flags & 0x80) != 0) {
    /* If already docked at any friendly Drydock/Shipyard, stop to repair (avoid ping-pong). */
    for (cached_si = 0; cached_si < order_count_colonies; ++cached_si) {
      select_colony(cached_si);
      if (((uint8_t *)pioneer_colony)[26] == (Unit[unit_index].owner & NATION_INDEX_MASK) &&
          ((((uint8_t *)pioneer_colony)[0x84] & 0x80) != 0 || (((uint8_t *)pioneer_colony)[0x85] & 0x01) != 0) &&
          ((uint8_t *)pioneer_colony)[0] == Unit[unit_index].x && ((uint8_t *)pioneer_colony)[1] == Unit[unit_index].y) {
        Unit[unit_index].order = 0;
        goto finish_goto;
      }
    }
    for (cached_si = 0; cached_si < order_count_colonies; ++cached_si) {
      select_colony(cached_si);
      if (((uint8_t *)pioneer_colony)[26] == (Unit[unit_index].owner & NATION_INDEX_MASK) &&
          ((((uint8_t *)pioneer_colony)[0x84] & 0x80) != 0 || (((uint8_t *)pioneer_colony)[0x85] & 0x01) != 0)) {
        Unit[unit_index].goto_x = ((uint8_t *)pioneer_colony)[0];
        Unit[unit_index].goto_y = ((uint8_t *)pioneer_colony)[1];
        Unit[unit_index].order = 3;
        goto finish_goto;
      }
    }
  }
#endif
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER) || defined(COL_PATCH_AUTO_SCOUT) || defined(COL_PATCH_AUTO_REPAIR_AND_PATROL)
  unit_offset = unit_index * UNIT_STRIDE;
#endif
  /* @casm pad=nop */ goto clear_goto_order;
check_no_direction:
  if (value == 8) {
    unit_offset = unit_index * UNIT_STRIDE;
    if (unit_order_by_offset[unit_offset] == 2) goto finish_goto;
  }
  unit_offset = unit_index * UNIT_STRIDE;
clear_goto_order:
  unit_order_by_offset[unit_offset] = 0;
finish_goto:
  order_context_owner = -1;
  return;
}

/* Classify terrain for colony founding and travel orders. */
/* @casm-func addr=0x0B26 seg=0x0000 size=70 cc=far-caller locals="int16_t classification, int16_t unused_frame_04" */
int16_t classify_special_terrain(int16_t x, int16_t y) {
  int16_t classification = 0;
  int16_t terrain = get_terrain_type_ex(x, y);
  if (terrain != TERRAIN_OCEAN) {
    if (terrain != TERRAIN_HIGH_SEAS) goto return_classification;
  }
  /* @casm form=inc */ ++classification;
  if (terrain != TERRAIN_HIGH_SEAS) {
    /* @casm form=inc */ ++classification;
    terrain = get_tile_resource_type(x, y);
    /* @casm form=inc */ ++terrain;
    if (terrain == 0) goto return_classification;
    classification += 3;
  }
return_classification:
  return classification;
}

/* ovl_08_thunk_14AC: resident image 0x1969C; target 0000:0B6C */
/* Set the destination order and refresh the unit state. */
/* @casm-func addr=0x0B6C seg=0x0000 size=23 cc=far-caller locals="uint8_t reserved[18]" label=ovl_08_thunk_14AC */
void set_unit_goto_order(int16_t unit_index) {
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_REPAIR_AND_PATROL)
  {
    int16_t d;
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)((int16_t)Unit[unit_index].x + (int8_t)x_offsets[d]);
      int16_t ny = (int16_t)((int16_t)Unit[unit_index].y + (int8_t)y_offsets[d]);
      if (check_bounds_2d(nx, ny) != 0) {
        int16_t other = find_unit_at_tile(nx, ny);
        if (other >= 0 && (Unit[other].owner & NATION_INDEX_MASK) != (Unit[unit_index].owner & NATION_INDEX_MASK)) {
          Unit[unit_index].order = 0;
          return;
        }
      }
    }
  }
#endif
  Unit[unit_index].order = 6;
  update_unit_field_02(unit_index);
}

/* Alignment at 0x0B83. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_2202: resident image 0x1A3F2; target 0000:0B84 */
/* Compare the unit position with a colony or the Europe route stop. */
/* @casm-func addr=0x0B84 seg=0x0000 size=76 cc=far-caller save-regs=si locals="int16_t result" label=ovl_08_thunk_2202 */
int16_t unit_at_route_destination(int16_t unit_index, int16_t colony_index) {
  int16_t result;
  int16_t colony_offset;
  int16_t unit_offset;
  uint8_t coordinate;
  result = 0;
  if (colony_index == ROUTE_EUROPE_DESTINATION) {
    colony_offset = unit_index * UNIT_STRIDE;
    coordinate = unit_field_1[(uint16_t)colony_offset];
    coordinate &= NATION_INDEX_MASK;
    coordinate -= unit_x_by_offset[colony_offset];
    /* @casm form=share-tail */ if (coordinate != 20) goto return_destination_match;
    /* @casm pad=nop */ goto destination_match;
  }
  colony_offset = colony_index * COLONY_STRIDE;
  coordinate = unit_x_coords[(uint16_t)colony_offset];
  unit_offset = unit_index * UNIT_STRIDE;
  if (/* @casm form=dir-rm */ unit_x_by_offset[unit_offset] != coordinate) goto return_destination_match;
  coordinate = unit_y_coords[colony_offset];
  if (/* @casm form=dir-rm */ unit_y_by_offset[unit_offset] != coordinate) goto return_destination_match;
destination_match:
  result = 1;
return_destination_match:
  return result;
}

/* ovl_08_thunk_12B2: resident image 0x194A2; target 0000:0BD0 */
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax */
extern void sort_route_cargo(int16_t count, int16_t far *scores, uint8_t far *slots);
#ifdef __CASM__
/* @casm-mem addr=0x5237 */
extern uint8_t route_hold_capacity[];
#else
#define route_hold_capacity (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t route_cargo_weights[];
#else
#define route_cargo_weights (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
/* Byte view of the colony selected by the resident colony routines. */
#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern uint8_t *selected_colony_bytes;
#else
#define selected_colony_bytes (((uint8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8542))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E14 */
extern uint16_t route_record_offset;
#else
#define route_record_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E14))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E16 */
extern uint16_t route_record_segment;
#else
#define route_record_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E16))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E18 */
extern uint16_t route_stop_offset;
#else
#define route_stop_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E18))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E1A */
extern uint16_t route_stop_segment;
#else
#define route_stop_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E1A))->v))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0A4A cc=far-caller */
extern void route_select_stop(int16_t stop_index);
#else
extern void select_trade_route_stop(int16_t index);
#define route_select_stop select_trade_route_stop
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1368 seg=0x0000 cc=far-caller */
extern void route_advance_goto_veneer(int16_t unit_index);
#else
#define route_advance_goto_veneer advance_goto_order
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0B42 cc=far-caller */
extern int16_t route_load_europe_cargo(int16_t unit_index, int16_t cargo, int16_t flag1, int16_t flag2);
#else
extern int16_t europe_routine_1fa2(int16_t unit, int16_t good, int16_t enabled, int16_t buying);
#define route_load_europe_cargo europe_routine_1fa2
#endif
/* @casm-stub addr=0x181F:0x0416 cc=far-caller */
extern void route_report_far_text_words(int16_t slot, uint16_t offset, uint16_t segment);
/* Resolve the active stop, exchange cargo, and advance the ship's route. */
/* @casm-func addr=0x0BD0 seg=0x0000 size=912 cc=far-caller save-regs=si locals="int16_t differs, int16_t stop, uint8_t cargo_order[16], int16_t redirect, int16_t destination, int16_t slot, int16_t load_more, int16_t cargo_index, int16_t cargo, int16_t scores[16], int16_t count" label=ovl_08_thunk_12B2 */
void advance_trade_route(int16_t unit_index, int16_t force_destination) {
  int16_t differs;
  int16_t stop;
  uint8_t cargo_order[16];
  int16_t redirect;
  int16_t destination;
  int16_t slot;
  int16_t load_more;
  int16_t cargo_index;
  int16_t cargo;
  int16_t scores[16];
  int16_t count;
  int16_t value;
  int16_t unit_offset;
  int16_t cached_si;
  uint16_t route_off;
  uint8_t *colony_bytes;
  unit_offset = unit_index * UNIT_STRIDE;
  if (unit_order_by_offset[unit_offset] != 2) {
    unit_order_by_offset[unit_offset] = 0;
    return;
  }
  ovl_18_thunk_12CE__far_191F_02CE(get_unit_field15_lo(unit_index));
  value = get_unit_field15_hi(unit_index);
  stop = value;
  route_select_stop(value);
  route_off = route_stop_offset;
  dos_set_es(route_stop_segment);
  value = (int16_t)dos_es_load16(route_off);
  destination = value;
  value = unit_at_route_destination_veneer(unit_index, value);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto unload_at_destination;
  value = force_destination;
  redirect = value;
  {
    unit_offset = unit_index * UNIT_STRIDE;
    cached_si = unit_offset;
    /* @casm loc=cl */ uint8_t uxb = unit_x_by_offset[unit_offset];
    /* @casm loc=cx */ uint16_t ux = uxb;
    /* @casm loc=cl */ uint8_t uyb = unit_y_by_offset[unit_offset];
    /* @casm loc=cx */ uint16_t uy = uyb;
    value = (/* @casm order=rtl */ check_bounds_2d(ux, uy));
  }
  if (/* @casm form=or */ value == 0) goto check_europe_route_position;
  value = (get_tribe_at_tile(
    (uint16_t)unit_x_by_offset[cached_si],
    ((uint16_t)unit_y_by_offset[cached_si])));
  if (/* @casm form=or */ value >= 0) {
    value = 1;
  } else {
    /* @casm form=sub-zero */ value = 0;
  }
  value |= redirect;
  redirect = value;
  goto redirect_route;
check_europe_route_position:
  value = unit_at_route_destination_veneer(unit_index, ROUTE_EUROPE_DESTINATION);
  redirect |= value;
redirect_route:
  if (redirect != 0) {
    if (destination == ROUTE_EUROPE_DESTINATION) {
      ovl_08_thunk_12EA__far_191F_02EA(unit_index);
      goto check_route_europe;
    }
    select_colony(destination);
    colony_bytes = selected_colony_bytes;
    {
      uint8_t coord = colony_bytes[0];
      cached_si = unit_index * UNIT_STRIDE;
      ovl08_goto_x_by_offset[cached_si] = coord;
      coord = colony_bytes[1];
      ovl08_goto_y_by_offset[cached_si] = coord;
    }
  }
check_route_europe:
  value = unit_at_route_destination_veneer(unit_index, ROUTE_EUROPE_DESTINATION);
  if (/* @casm form=or */ value != 0) {
    (/* @casm form=shared-call */ ovl_08_thunk_1EC2__far_191F_0EC2(unit_index));
    goto return_route;
  }
  (/* @casm form=shared-call */ route_advance_goto_veneer(unit_index));
  goto return_route;
unload_at_destination:
  if (destination == ROUTE_EUROPE_DESTINATION) {
    {
      unit_offset = unit_index * UNIT_STRIDE;
      uint8_t owner = ovl08_owner_by_offset[unit_offset];
      value = ((uint16_t)owner & NATION_INDEX_MASK);
      advance_turn_inner_18772(value);
    }
    (/* @casm form=shared-call */ update_unit_field_02(unit_index));
    /* @casm pad=nop */ goto prepare_unloading;
  }
  (/* @casm form=shared-call */ select_colony(destination));
prepare_unloading:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
  differs = 0;
#endif
  value = order_route_cargo_count(0);
  count = value;
  cargo_index = 0;
  /* @casm pad=nop */ goto scan_unload_cargo;
unload_colony_cargo:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_WAREHOUSE_GUARD)
  if (cargo != 0) {
    value = get_difficulty_multiplier();
    if ((((uint8_t *)selected_colony_bytes)[0x86] & 0x04) == 0 &&
        *(int16_t *)(selected_colony_bytes + (cargo << 1) + 154) >= value) {
      goto next_unload_cargo;
    }
  }
#endif
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
  if ((/* @casm order=rtl */ ovl_02_thunk_1594__far_191F_0594(unit_index, cargo, 0)) == 0) {
    differs = 1;
  }
#else
  (/* @casm order=rtl form=shared-call */ ovl_02_thunk_1594__far_191F_0594(unit_index, cargo, 0));
#endif
repeat_unload_cargo:
  if (slot >= 0) goto find_route_cargo;
next_unload_cargo:
  /* @casm form=inc */ ++cargo_index;
scan_unload_cargo:
  value = count;
  if (cargo_index >= value) goto prepare_loading;
  value = order_route_cargo_at(cargo_index);
  cargo = value;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT)
  if (destination == ROUTE_EUROPE_DESTINATION) {
    value = order_cargo_trade_restricted(value);
    if (/* @casm form=or */ value != 0) goto next_unload_cargo;
  }
#else
  value = order_cargo_trade_restricted(value);
  if (/* @casm form=or */ value != 0) goto next_unload_cargo;
#endif
find_route_cargo:
  value = find_scored_unit_by_id(unit_index, cargo);
  slot = value;
  if (/* @casm form=or */ value < 0) goto repeat_unload_cargo;
  if (destination != ROUTE_EUROPE_DESTINATION) goto unload_colony_cargo;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
  (/* @casm order=rtl */ ovl_04_thunk_1D02__far_191F_0D02(unit_index, cargo, 0));
  differs = 1;
#else
  (/* @casm order=rtl form=shared-call */ ovl_04_thunk_1D02__far_191F_0D02(unit_index, cargo, 0));
#endif
  /* @casm pad=nop */ goto repeat_unload_cargo;
prepare_loading:
  if (destination != ROUTE_EUROPE_DESTINATION) goto prepare_colony_loading;
  value = order_route_cargo_count(1);
  count = value;
  cargo_index = 0;
  /* @casm pad=nop */ goto scan_europe_cargo;
next_europe_cargo:
  /* @casm form=inc */ ++cargo_index;
scan_europe_cargo:
  value = count;
  /* @casm branch=near */ if (cargo_index >= value) goto advance_route_stop;
  cargo = order_route_cargo_at((cargo_index + 6));
  (/* @casm order=rtl */ route_load_europe_cargo(unit_index, cargo, 1, 0));
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
  differs = 1;
#endif
  goto next_europe_cargo;
prepare_colony_loading:
  load_more = 1;
  goto check_free_holds;
check_load_more:
  /* @casm branch=near */ if (load_more == 0) goto advance_route_stop;
  crt_memset_and_labs((uint8_t *)scores, 0, 32);
  cargo_index = 0;
initialize_cargo_indices:
  {
    uint8_t idx_byte = (uint8_t)cargo_index;
    cached_si = cargo_index;
    cargo_order[cached_si] = idx_byte;
  }
  /* @casm form=inc */ ++cargo_index;
  if (cargo_index < 16) goto initialize_cargo_indices;
  value = order_route_cargo_count(1);
  count = value;
  cargo_index = 0;
  goto check_score_loop;
score_route_cargo:
  value = cargo_index;
  value += 6;
  value = order_route_cargo_at(value);
  cargo = value;
  {
    unit_offset = unit_index * UNIT_STRIDE;
    uint8_t owner = ovl08_owner_by_offset[unit_offset];
    value = ((uint16_t)owner & NATION_INDEX_MASK);
  }
  cached_si = value;
  cached_si <<= 4;
  unit_offset = cargo;
  value = ((uint16_t)route_cargo_weights[unit_offset + cached_si]);
  cached_si = unit_offset;
  cached_si <<= 1;
  colony_bytes = selected_colony_bytes;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW)
  {
    int16_t stock = *(int16_t *)(colony_bytes + cached_si + 154);
    if (stock <= 0 || value <= 0) {
      value = 0;
    } else if (stock >= (int16_t)(32767 / value)) {
      value = 32767;
    } else {
      value = (int16_t)(value * stock);
    }
  }
#else
  value = (int16_t)(value * *(int16_t *)(colony_bytes + cached_si + 154));
#endif
  *(int16_t *)((uint8_t *)scores + cached_si) = value;
  /* @casm form=inc */ ++cargo_index;
check_score_loop:
  value = count;
  if (cargo_index < value) goto score_route_cargo;
  sort_route_cargo(16, scores, cargo_order);
  load_more = 0;
  if (scores[15] != 0) {
    value = (/* @casm order=rtl */ ovl_02_thunk_17F8__far_191F_07F8(unit_index, (cargo = ((uint16_t)cargo_order[15])), 1, 0));
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
    if (value == 0) {
      differs = 1;
    }
#endif
    value = ((uint16_t)value < 1);
    load_more = value;
  }
check_free_holds:
  {
    unit_offset = unit_index * UNIT_STRIDE;
    uint8_t occupied = sorted_list_count[unit_offset];
    uint16_t type_offset = ovl08_type_by_offset[unit_offset];
    /* @casm loc=cx */ uint16_t type_i = type_offset;
    type_offset <<= 1;
    type_offset += type_i;
    type_offset <<= 1;
    type_offset += type_i;
    type_offset <<= 1;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL)
    goto check_load_more;
#else
    /* @casm branch=near */ if (/* @casm form=dir-rm */ route_hold_capacity[type_offset] != occupied) goto check_load_more;
#endif
  }
advance_route_stop:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_TRADE_ROUTE_SMART_WAIT)
  if (differs == 0 && destination != ROUTE_EUROPE_DESTINATION &&
      sorted_list_count[unit_index * UNIT_STRIDE] == 0) {
    update_unit_field_02(unit_index);
    goto return_route;
  }
#endif
  {
    int16_t next_stop = stop;
    /* @casm form=inc */ ++next_stop;
    route_off = route_record_offset;
    dos_set_es(route_record_segment);
    /* @casm loc=cl */ uint8_t stop_count_b = dos_es_load8((uint16_t)(route_off + 33));
    /* @casm loc=cx */ int16_t stop_count = stop_count_b;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD)
    if (stop_count <= 0) {
      unit_order_by_offset[unit_index * UNIT_STRIDE] = 0;
      goto return_route;
    }
#endif
    /* @casm loc=dx */ int16_t wrapped = next_stop % stop_count;
    stop = wrapped;
    set_unit_field15_hi(unit_index, wrapped);
  }
  differs = 0;
  cargo_index = 1;
  /* @casm pad=nop */ goto check_route_stop_count;
compare_route_stop:
  value = (int16_t)dos_es_load16((uint16_t)(route_off + 34));
  {
    cached_si = cargo_index;
    /* @casm loc=cx */ int16_t idx_copy = cached_si;
    cached_si <<= 2;
    cached_si += idx_copy;
    cached_si <<= 1;
    if ((int16_t)dos_es_load16((uint16_t)(route_off + cached_si + 34)) == value) goto next_route_stop;
  }
  differs = 1;
next_route_stop:
  /* @casm form=inc */ ++cargo_index;
check_route_stop_count:
  route_off = route_record_offset;
  dos_set_es(route_record_segment);
  value = ((uint16_t)dos_es_load8((uint16_t)(route_off + 33)));
  if (value > cargo_index) goto compare_route_stop;
  if (differs == 0) {
    (/* @casm order=rtl */ route_report_far_text_words(0, route_off, dos_get_es()));
    advance_turn_inner_18842(&route_loop_status_key, 0);
    (/* @casm form=shared-call */ update_unit_field_02(unit_index));
  }
return_route:
  return;
}

/* ovl_08_thunk_11D0: resident image 0x193C0; target 0000:0F60 */
#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern uint8_t route_cargo_names[];
#else
#define route_cargo_names (((uint8_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern uint8_t route_ship_names[];
#else
#define route_ship_names (((uint8_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void append_route_colony_name(uint8_t far *name);
/* Score cargo holds and unload the most useful cargo at the selected stop. */
/* @casm-func addr=0x0F60 seg=0x0000 size=579 cc=far-caller save-regs=si locals="uint8_t slots[6], int16_t capacity, int16_t result, int16_t amount, int16_t count, int16_t weight, int16_t cargo_index, int16_t best, int16_t cargo, int16_t scores[6]" label=ovl_08_thunk_11D0 */
int16_t unload_best_cargo(int16_t unit_index, int16_t europe) {
  uint8_t slots[6];
  int16_t capacity;
  int16_t result;
  int16_t amount;
  int16_t count;
  int16_t weight;
  int16_t cargo_index;
  int16_t best;
  int16_t cargo;
  int16_t scores[6];
  int16_t value;
  int16_t index_offset;
  int16_t cargo_offset;
  uint8_t *colony_bytes;
  result = 1;
  best = -1;
  value = (uint16_t)Unit[unit_index].holds_occupied;
  count = value;
  if (value >= 1) goto prepare_unload_scores;
  (/* @casm order=rtl form=shared-call */ show_message_box(22, 3));
unload_error_return:
  /* @casm pad=nop */ return result;
prepare_unload_scores:
  cargo_index = 0;
  /* @casm pad=nop */ goto scan_unload_slots;
score_unload_cargo:
  index_offset = value;
  {
    uint8_t slot_id = (uint8_t)value;
    slots[index_offset] = slot_id;
  }
  value = get_sorted_pos(unit_index, index_offset);
  cargo = value;
  value = get_nibble(unit_index, index_offset);
  amount = value;
  value = (uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK;
  index_offset = value;
  index_offset <<= 4;
  cargo_offset = cargo;
  value = (uint16_t)route_cargo_weights[cargo_offset + index_offset];
  value <<= 4;
  weight = value;
  if (cargo_offset == 15) {
    weight = 0;
  }
  if (cargo_offset == 14) {
    weight = 0;
  }
  if (cargo_offset == 8) {
    weight = 1;
  }
  value = weight;
  value = (int16_t)((int32_t)value * amount);
  index_offset = cargo_index;
  index_offset <<= 1;
  *(int16_t *)((uint8_t *)scores + index_offset) = value;
  /* @casm form=inc */ ++cargo_index;
scan_unload_slots:
  value = cargo_index;
  if (count > value) goto score_unload_cargo;
  {
    /* Preserve the stack segment when the score array decays to a pointer. */
    /* @casm loc=cx */ int16_t *score_ptr = scores;
#ifdef __CASM__
    (/* @casm order=rtl */ sort_route_cargo(count, dos_make_far_ptr(dos_get_ss(), (uint16_t)score_ptr), slots));
#else
    sort_route_cargo(count, score_ptr, slots);
#endif
  }
  value = (uint16_t)slots[0];
  best = value;
  if (/* @casm form=or */ value < 0) {
    (/* @casm order=rtl form=shared-call */ show_message_box(20, 3));
    goto unload_error_return;
  }
  value = get_sorted_pos(unit_index, value);
  cargo = value;
  value = get_nibble(unit_index, best);
  amount = value;
  /* @casm branch=near */ if (europe == 0) {
    value = get_difficulty_multiplier();
    capacity = value;
    index_offset = cargo;
    index_offset <<= 1;
    colony_bytes = selected_colony_bytes;
    value = *(int16_t *)(colony_bytes + index_offset + 154);
    value += amount;
    if (value <= capacity) goto unload_selected_cargo;
    if (cargo == 0) goto unload_selected_cargo;
    {
      /* @casm form=lea */ uint8_t *name = colony_bytes + 2;
      ovl_23_thunk_0416(0, name);
    }
    (/* @casm order=rtl */ ovl_23_thunk_0438(1, *(uint16_t *)(route_cargo_names + index_offset)));
    colony_bytes = selected_colony_bytes;
    value = *(int16_t *)(colony_bytes + index_offset + 154);
    advance_turn_inner_18B9E(0, (int32_t)value);
    value = capacity;
    report_tile_coordinate(1, (int32_t)value);
    value = amount;
    report_tile_coordinate(2, (int32_t)value);
    value = advance_turn_inner_18842(warehouse_full_key, 5);
    /* @casm branch=near */ if (value != 2) goto return_unload;
  }
unload_selected_cargo:
  if (europe != 0) {
    value = order_cargo_trade_restricted(cargo);
    if (/* @casm form=or */ value != 0) {
      value = order_cargo_trade_override(cargo);
      /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto return_unload;
    }
    (/* @casm order=rtl form=shared-call */ ovl_04_thunk_1D02__far_191F_0D02(unit_index, cargo, 0));
    /* @casm pad=nop */ goto finish_unload;
  }
  value = sorted_list_reindex(unit_index, best);
  cargo = value;
  value = nibble_table_base;
  index_offset = cargo;
  index_offset <<= 1;
  colony_bytes = selected_colony_bytes;
  *(int16_t *)(colony_bytes + index_offset + 154) += value;
  display_and_wait(1);
  dispatch_table_2DBA(24);
  format_and_print_int(nibble_table_base);
  (/* @casm order=rtl */ call_chain_0062_020E(*(uint16_t *)(route_cargo_names + index_offset)));
  dispatch_table_2DBA(26);
  {
    uint8_t *name = selected_colony_bytes;
    /* @casm form=inc */ ++name;
    /* @casm form=inc */ ++name;
    append_route_colony_name(name);
  }
  (/* @casm order=rtl form=shared-call */ draw_text_and_wait(1, 120, 0));
finish_unload:
  result = 0;
return_unload:
  return result;
}

/* Alignment at 0x11A3. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_11DE: resident image 0x193CE; target 0000:11A4 */
/* Score available commodities against free holds and load the best cargo. */
/* @casm-func addr=0x11A4 seg=0x0000 size=452 cc=far-caller save-regs=si locals="uint8_t slots[16], int16_t result, int16_t amount, int16_t weight, int16_t cargo_index, int16_t best, int16_t cargo, int16_t scores[16], int16_t free_holds" label=ovl_08_thunk_11DE */
int16_t load_best_colony_cargo(int16_t unit_index) {
  uint8_t slots[16];
  int16_t result;
  int16_t amount;
  int16_t weight;
  int16_t cargo_index;
  int16_t best;
  int16_t cargo;
  int16_t scores[16];
  int16_t free_holds;
  int16_t value;
  int16_t record_offset;
  int16_t index_offset;
  uint8_t *colony_bytes;
  result = 1;
  best = -1;
  {
    /* @casm loc=bl */ uint8_t ship_type;
    uint8_t occupied_byte;
    uint16_t occupied;
    uint16_t type_offset;
    /* @casm loc=cx */ uint16_t capacity;
    /* @casm loc=cx */ int16_t available;
    record_offset = unit_index * UNIT_STRIDE;
    value = record_offset;
    ship_type = ovl08_type_by_offset[record_offset];
    index_offset = value;
    occupied_byte = sorted_list_count[index_offset];
    occupied = (uint16_t)occupied_byte;
    type_offset = (uint16_t)ship_type;
    {
      /* Scale the ship-type index by the 14-byte table stride. */
      /* @casm loc=cx */ uint16_t type_index = type_offset;
      type_offset <<= 1;
      type_offset += type_index;
      type_offset <<= 1;
      type_offset += type_index;
      type_offset <<= 1;
    }
    capacity = route_hold_capacity[type_offset];
    available = (int16_t)(capacity - occupied);
    free_holds = available;
    if (available >= 1) goto prepare_load_scores;
  }
  (/* @casm order=rtl form=shared-call */ show_message_box(21, 3));
load_error_return:
  /* @casm pad=nop */ return result;
prepare_load_scores:
  cargo_index = 0;
score_colony_stock:
  {
    uint8_t slot_id = (uint8_t)cargo_index;
    /* @casm loc=bl */ uint8_t owner_flags;
    uint16_t owner_offset;
    index_offset = cargo_index;
    slots[index_offset] = slot_id;
    record_offset = unit_index * UNIT_STRIDE;
    owner_flags = ovl08_owner_by_offset[record_offset];
    owner_offset = owner_flags & NATION_INDEX_MASK;
    owner_offset <<= 4;
    value = (uint16_t)route_cargo_weights[owner_offset + index_offset];
    value <<= 4;
    weight = value;
  }
  if (index_offset == 15) {
    weight = 1;
  }
  if (cargo_index == 14) {
    weight = 1;
  }
  if (cargo_index == 8) {
    index_offset = cargo_index;
    index_offset <<= 1;
    colony_bytes = selected_colony_bytes;
    if (*(int16_t *)(colony_bytes + index_offset + 154) >= 102) goto cap_stock_amount;
    weight = 0;
  }
cap_stock_amount:
  index_offset = cargo_index;
  index_offset <<= 1;
  colony_bytes = selected_colony_bytes;
  value = *(int16_t *)(colony_bytes + index_offset + 154);
  if (value > 100) {
    value = 100;
  }
  value = (int16_t)((int32_t)value * weight);
  *(int16_t *)((uint8_t *)scores + index_offset) = value;
  /* @casm form=inc */ ++cargo_index;
  if (cargo_index < 16) goto score_colony_stock;
  sort_route_cargo(16, scores, slots);
  cargo_index = 15;
  /* @casm pad=nop */ goto scan_ranked_stock;
select_best_stock:
  if (cargo_index < 0) goto check_stock_found;
  index_offset = cargo_index;
  value = (uint16_t)slots[index_offset];
  index_offset = value;
  cargo = index_offset;
  index_offset <<= 1;
  colony_bytes = selected_colony_bytes;
  if (*(int16_t *)(colony_bytes + index_offset + 154) > 0) {
    value = cargo;
    best = value;
  }
  /* @casm form=dec */ --cargo_index;
scan_ranked_stock:
  if (best < 0) goto select_best_stock;
check_stock_found:
  if (best < 0) {
    (/* @casm order=rtl form=shared-call */ show_message_box(20, 3));
    goto load_error_return;
  }
  index_offset = best;
  cargo = index_offset;
  index_offset <<= 1;
  colony_bytes = selected_colony_bytes;
  value = *(int16_t *)(colony_bytes + index_offset + 154);
  if (value > 100) {
    value = 100;
  }
  amount = value;
  *(int16_t *)(colony_bytes + index_offset + 154) -= value;
  distribute_cargo_to_unit(unit_index, cargo, amount);
  display_and_wait(1);
  dispatch_table_2DBA(23);
  format_and_print_int(amount);
  (/* @casm order=rtl */ call_chain_0062_020E(*(uint16_t *)(route_cargo_names + index_offset)));
  dispatch_table_2DBA(25);
  {
    /* @casm loc=bl */ uint8_t ship_type = Unit[unit_index].type;
    int16_t ship_offset = ship_type;
    /* @casm form=shift-add */ ship_offset *= 14;
    (/* @casm order=rtl */ call_chain_0062_020E(*(uint16_t *)(route_ship_names + ship_offset)));
  }
  draw_text_and_wait(1, 120, 0);
  result = 0;
  return result;
}

/* @casm-thunk target=0x191f:0x4ba label=veneer_advance_goto_order */
/* @casm-thunk target=0x1a1f:0x1d8 label=veneer_buy_tile_rights */
/* @casm-thunk target=0x1a1f:0x1e6 label=veneer_consume_pioneer_tools */
/* @casm-thunk target=0x1a1f:0x1f4 label=veneer_choose_next_colony_name */
/* @casm-thunk target=0x1a1f:0x202 label=veneer_unit_at_route_destination */
/* Alignment at 0x1381. */
/* @casm-pad bytes=1 byte=0x00 */
/* ovl_08_thunk_1AEE: resident image 0x19CDE; target 0138:0002 */
/* Choose voyage duration using the nation's fleet and founding-father bonus. */
/* @casm-func addr=0x1382 seg=0x0000 size=120 cc=far-caller locals="int16_t roll, int16_t duration, int16_t nation, int16_t unused_frame_08" label=ovl_08_thunk_1AEE */
int16_t choose_ocean_travel_duration(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
  int16_t roll;
  int16_t duration;
  int16_t nation;
  int16_t value;
  uint8_t owner_flags;
  int16_t nation_index;
  call_palette_update(order_word_83a6);
  value = random_in_range(1, 100);
  roll = value;
  owner_flags = Unit[unit_index].owner;
  value = (uint16_t)owner_flags & NATION_INDEX_MASK;
  nation = value;
  if (roll >= 90) {
    nation_index = value;
    if (census_ship_count[nation_index] < (uint8_t)3) goto one_turn_travel;
    value = get_nation_bit_flag(value, 5);
    if (/* @casm form=or */ value == 0) goto two_turn_travel;
  }
one_turn_travel:
  duration = 1;
  goto check_travel_destination;
two_turn_travel:
  duration = 2;
check_travel_destination:
  if (destination_x <= 2) {
    value = random_in_range(0, 1);
    get_nation_bit_flag(nation, 5);
  }
  return duration;
}

/* ovl_08_thunk_1208: resident image 0x193F8; target 0138:007A */
#ifdef __CASM__
/* @casm-mem addr=0x883a */
extern uint8_t ovl08_departure_x_by_offset[];
#else
#define ovl08_departure_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x32)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883b */
extern uint8_t ovl08_departure_y_by_offset[];
#else
#define ovl08_departure_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x33)))
#endif
/* Save the departure tile and move the travelling unit chain off-map. */
/* @casm-func addr=0x13FA seg=0x0000 size=227 cc=far-caller locals="int16_t tile_x, int16_t duration, int16_t tile_y, int16_t cursor" label=ovl_08_thunk_1208 */
void depart_for_europe(void) {
  int16_t tile_x;
  int16_t duration;
  int16_t tile_y;
  int16_t cursor;
  int16_t value;
  int16_t record_offset;
  uint8_t x_byte;
  uint16_t x_word;
  /* @casm loc=cl */ uint8_t y_byte;
  uint16_t y_word;
  uint8_t owner_flags;
  /* @casm loc=dx */ uint16_t nation;
  record_offset = active_unit * UNIT_STRIDE;
  x_byte = unit_x_by_offset[record_offset];
  x_word = (uint16_t)x_byte;
  tile_x = x_word;
  y_byte = unit_y_by_offset[record_offset];
  y_word = (uint16_t)y_byte;
  tile_y = y_word;
  owner_flags = ovl08_owner_by_offset[record_offset];
  nation = (uint16_t)owner_flags & NATION_INDEX_MASK;
  record_offset = nation * NATION_RECORD_STRIDE;
  ovl08_departure_x_by_offset[record_offset] = (uint8_t)x_word;
  y_byte = (uint8_t)y_word;
  ovl08_departure_y_by_offset[record_offset] = y_byte;
  assign_or_detach_unit(active_unit);
  duration = choose_ocean_travel_duration_veneer(active_unit, tile_x, tile_y);
  value = find_unit_chain_tail_a(active_unit);
  goto scan_departing_chain;
set_chain_movement_order:
  record_offset = cursor * UNIT_STRIDE;
  unit_order_by_offset[record_offset] = 1;
set_chain_destination:
  x_byte = (uint8_t)tile_x;
  record_offset = cursor * UNIT_STRIDE;
  ovl08_goto_x_by_offset[record_offset] = x_byte;
  x_byte = (uint8_t)tile_y;
  ovl08_goto_y_by_offset[record_offset] = x_byte;
  x_byte = (uint8_t)duration;
  unit_progress_by_offset[record_offset] = x_byte;
  value = get_unit_next_link(cursor);
scan_departing_chain:
  cursor = value;
  if (/* @casm form=or */ value >= 0) {
    value = active_unit;
    if (cursor != value) goto set_chain_movement_order;
    record_offset = cursor * UNIT_STRIDE;
    if (unit_order_by_offset[record_offset] == (uint8_t)2) goto set_chain_destination;
    unit_order_by_offset[record_offset] = 0;
    /* @casm pad=nop */ goto set_chain_destination;
  }
  clear_chain_field1_hi(active_unit);
  value = order_active_nation;
  value -= 12;
  move_and_continue_unit(active_unit, value, value);
  mark_unit_chain_for_directions(active_unit);
  ovl_21_thunk_09BA(tile_x, tile_y, 1, 1, 1);
  return;
}

/* Alignment at 0x14DD. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_12EA: resident image 0x194DA; target 0138:015E */
#ifdef __CASM__
/* @casm-mem addr=0x314B */
extern uint8_t ovl08_unit_ai_role_by_offset[];
#else
#define ovl08_unit_ai_role_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x7)))
#endif
/* Search outward from the unit for a suitable ocean crossing destination. */
/* @casm-func addr=0x14DE seg=0x0000 size=487 cc=far-caller save-regs=si locals="int16_t radius, int16_t center_x, int16_t center_y, int16_t destination_x, int16_t destination_y, int16_t unused_frame_0c, int16_t tile_x, int16_t tile_y, int16_t found, int16_t nation" label=ovl_08_thunk_12EA */
void find_ocean_exit(int16_t unit_index) {
  int16_t radius;
  int16_t center_x;
  int16_t center_y;
  /* @casm init=uninit */ int16_t destination_x;
  /* @casm init=uninit */ int16_t destination_y;
  int16_t tile_x;
  int16_t tile_y;
  int16_t found;
  int16_t nation;
  int16_t value;
  uint16_t coordinate_word;
  uint8_t byte_value;
  uint16_t record_offset;
  int16_t unit_offset;
  /* @casm loc=bl */ uint8_t owner;
  /* @casm loc=cl */ uint8_t saved_owner;
  found = 0;
  record_offset = unit_index * UNIT_STRIDE;
  byte_value = unit_x_by_offset[record_offset];
  coordinate_word = (uint16_t)byte_value;
  center_x = coordinate_word;
  byte_value = unit_y_by_offset[record_offset];
  coordinate_word = (uint16_t)byte_value;
  center_y = coordinate_word;
  byte_value = ovl08_owner_by_offset[record_offset];
  value = (uint16_t)byte_value & NATION_INDEX_MASK;
  nation = value;
  radius = 1;
  goto check_exit_radius;
next_horizontal_edge_tile:
  value = radius;
  value <<= 1;
  tile_y += value;
check_horizontal_edge:
  if (found == 0) {
    value = radius;
    value += center_y;
    if (value < tile_y) goto next_edge_column;
    value = get_terrain_type_ex(tile_x, tile_y);
    if (value != 26) goto next_horizontal_edge_tile;
    value = get_colony_owner_at_tile(tile_x, tile_y);
    if (/* @casm form=or */ value >= 0) {
      if (value != nation) goto next_horizontal_edge_tile;
    }
    found = 1;
    value = tile_x;
    destination_x = value;
    value = tile_y;
    destination_y = value;
    goto next_horizontal_edge_tile;
  }
next_edge_column:
  /* @casm form=inc */ ++tile_x;
scan_edge_columns:
  if (found == 0) {
    value = radius;
    value += center_x;
    if (value <= tile_x) goto start_right_edge;
    value = center_y;
    value -= radius;
    tile_y = value;
    /* @casm pad=nop */ goto check_horizontal_edge;
  }
start_right_edge:
  value = radius;
  value += center_x;
  tile_x = value;
  value = center_y;
  value -= radius;
  tile_y = value;
  /* @casm loop=bottom-test */ while (found == 0) {
    value = radius;
    value += center_y;
    if (value < tile_y) goto start_left_edge;
    value = get_terrain_type_ex(tile_x, tile_y);
    if (value == 26) {
      value = get_colony_owner_at_tile(tile_x, tile_y);
      if (/* @casm form=or */ value >= 0) {
        if (value != nation) goto next_right_edge_tile;
      }
      found = 1;
      value = tile_x;
      destination_x = value;
      value = tile_y;
      destination_y = value;
    }
  next_right_edge_tile:
    /* @casm form=inc */ ++tile_y;
  }
start_left_edge:
  value = center_x;
  value -= radius;
  tile_x = value;
  value = center_y;
  value -= radius;
  tile_y = value;
  /* @casm pad=nop */ goto scan_left_edge;
check_left_edge:
  value = radius;
  value += center_y;
  if (value < tile_y) goto expand_exit_radius;
  value = get_terrain_type_ex(tile_x, tile_y);
  if (value == 26) {
    value = get_colony_owner_at_tile(tile_x, tile_y);
    if (/* @casm form=or */ value >= 0) {
      if (value != nation) goto next_left_edge_tile;
    }
    found = 1;
    value = tile_x;
    destination_x = value;
    value = tile_y;
    destination_y = value;
  }
next_left_edge_tile:
  /* @casm form=inc */ ++tile_y;
scan_left_edge:
  if (found == 0) goto check_left_edge;
expand_exit_radius:
  /* @casm form=inc */ ++radius;
check_exit_radius:
  if (found == 0) {
    value = radius;
    if (order_map_width <= value) goto finish_exit_search;
    value -= center_x;
    value = -value;
    tile_x = value;
    goto scan_edge_columns;
  }
finish_exit_search:
  if (found == 0) goto return_exit_search;
  record_offset = unit_index * UNIT_STRIDE;
  value = record_offset;
  owner = ovl08_owner_by_offset[record_offset];
  owner &= NATION_INDEX_MASK;
  /* @casm form=wide-copy */ saved_owner = owner;
  record_offset = (uint16_t)owner;
  /* @casm form=inc */ ++census_transit_ship_count[record_offset];
  unit_offset = value;
  if (unit_order_by_offset[unit_offset] == (uint8_t)2) goto set_exit_destination;
  if (saved_owner < (uint8_t)4) {
    record_offset *= 52;
    if (ovl08_control_by_offset[record_offset] != (uint8_t)0) goto set_ai_exit_order;
    unit_order_by_offset[unit_offset] = 3;
    goto set_exit_destination;
  }
set_ai_exit_order:
  record_offset = unit_index * UNIT_STRIDE;
  unit_order_by_offset[record_offset] = 11;
set_exit_destination:
  byte_value = (uint8_t)destination_x;
  record_offset = unit_index * UNIT_STRIDE;
  ovl08_goto_x_by_offset[record_offset] = byte_value;
  byte_value = (uint8_t)destination_y;
  ovl08_goto_y_by_offset[record_offset] = byte_value;
  ovl08_unit_ai_role_by_offset[record_offset] = 69;
return_exit_search:
  return;
}

/* Alignment at 0x16C5. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_1EC2: resident image 0x1A0B2; target 0138:0346 */
/* Start the homeward voyage for the ship and its attached cargo units. */
/* @casm-func addr=0x16C6 seg=0x0000 size=137 cc=far-caller locals="int16_t cursor, int16_t duration" label=ovl_08_thunk_1EC2 */
void depart_from_europe(int16_t unit_index) {
  int16_t cursor;
  int16_t duration;
  int16_t value;
  int16_t record_offset;
  /* @casm loc=bl */ uint8_t owner_low;
  uint16_t nation_index;
  uint8_t duration_byte;
  uint8_t owner_flags;
  disband_excess_sea_units(unit_index);
  record_offset = unit_index * UNIT_STRIDE;
  duration = choose_ocean_travel_duration_veneer(
      unit_index, (uint16_t)ovl08_goto_x_by_offset[record_offset],
      (uint16_t)ovl08_goto_y_by_offset[record_offset]);
  value = find_unit_chain_tail_a(unit_index);
  /* @casm loop=bottom-test */ while (/* @casm form=or */ (cursor = value) >= 0) {
    record_offset = value * UNIT_STRIDE;
    if (ovl08_type_by_offset[record_offset] >= (uint8_t)UNIT_TYPE_SHIP_MIN) {
      if (ovl08_type_by_offset[record_offset] <= (uint8_t)UNIT_TYPE_SHIP_MAX) goto set_return_duration;
    }
    record_offset = value * UNIT_STRIDE;
    owner_low = ovl08_owner_by_offset[record_offset];
    nation_index = (uint16_t)owner_low & NATION_INDEX_MASK;
    /* @casm form=dec */ --census_europe_land_count[nation_index];
  set_return_duration:
    duration_byte = (uint8_t)duration;
    record_offset = cursor * UNIT_STRIDE;
    unit_progress_by_offset[record_offset] = duration_byte;
    value = get_unit_next_link(cursor);
  }
  owner_flags = Unit[unit_index].owner;
  value = (uint16_t)owner_flags & NATION_INDEX_MASK;
  value -= 24;
  move_and_continue_unit(unit_index, value, value);
  return;
}

/* Alignment at 0x174F. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_2246: resident image 0x1A436; target 0138:03D0 */
/* Advance an off-map transit chain; move arrived units to its destination. */
/* @casm-func addr=0x1750 seg=0x0000 size=100 cc=far-caller locals="int16_t next_unit, int16_t cursor" label=ovl_08_thunk_2246 */
void tick_ocean_transit(int16_t source_offset, int16_t target_offset) {
  int16_t next_unit;
  int16_t cursor;
  int16_t value;
  int16_t coordinate_y;
  int16_t record_offset;
  value = source_offset;
  value += order_active_nation;
  coordinate_y = value;
  value = find_unit_at_tile(value, coordinate_y);
  /* @casm loop=bottom-test */ while (/* @casm form=or */ (cursor = value) >= 0) {
    value = get_unit_next_link(cursor);
    next_unit = value;
    record_offset = cursor * UNIT_STRIDE;
    if (unit_progress_by_offset[record_offset] != (uint8_t)0) {
      /* @casm form=dec */ --unit_progress_by_offset[record_offset];
    }
    record_offset = cursor * UNIT_STRIDE;
    if (unit_progress_by_offset[record_offset] == (uint8_t)0) {
      value = target_offset;
      value += order_active_nation;
      move_unit_to_tile(cursor, value, value);
      value = relink_unit_to_chain_head(cursor);
    }
    value = next_unit;
  }
  return;
}

/* ovl_08_thunk_2254: resident image 0x1A444; target 0138:0434 */
/* Check whether a ship may enter the candidate landing tile. */
/* @casm-func addr=0x17B4 seg=0x0000 size=89 cc=far-caller locals="int16_t unused_frame_02, int16_t result" label=ovl_08_thunk_2254 */
int16_t ship_can_enter_ocean_tile(int16_t unit_index, int16_t x, int16_t y) {
  int16_t result;
  int16_t owner;
  /* @casm loc=cx */ uint16_t nation;
  /* @casm loc=cl */ uint8_t owner_flags;
  result = 0;
  owner = check_bounds_2d(x, y);
  if (/* @casm form=or */ owner != 0) {
    owner = get_terrain_type_ex(x, y);
    if (owner == 26) {
      owner = get_colony_owner_at_tile(x, y);
      if (/* @casm form=or */ owner >= 0) {
        owner_flags = Unit[unit_index].owner;
        nation = (uint16_t)owner_flags & NATION_INDEX_MASK;
        if (nation != (uint16_t)owner) goto done;
      }
      result = 1;
    }
  }
done:
  return result;
}

/* Alignment at 0x180D. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_2262: resident image 0x1A452; target 0138:048E */
/* Search around the saved destination for a legal landing tile. */
/* @casm-func addr=0x180E seg=0x0000 size=448 cc=far-caller locals="int16_t tile_x, int16_t tile_y, int16_t x_side, int16_t center_x, int16_t center_y, int16_t radius, int16_t unused_frame_0e, int16_t y_side, int16_t unused_frame_12, int16_t found, int16_t destination_x, int16_t destination_y, int16_t unused_frame_1a" label=ovl_08_thunk_2262 */
void land_returning_ship(int16_t unit_index) {
  int16_t tile_x;
  int16_t tile_y;
  int16_t x_side;
  int16_t center_x;
  int16_t center_y;
  int16_t radius;
  int16_t y_side;
  int16_t found;
  int16_t destination_x;
  int16_t destination_y;
  int16_t value;
  uint16_t coord_word;
  uint8_t coord_byte;
  int16_t record_offset;
  uint8_t owner_flags;
  /* @casm form=sub-zero */ value = 0;
  found = value;
  radius = value;
  record_offset = unit_index * UNIT_STRIDE;
  coord_byte = ovl08_goto_x_by_offset[record_offset];
  coord_word = (uint16_t)coord_byte;
  center_x = coord_word;
  destination_x = coord_word;
  coord_byte = ovl08_goto_y_by_offset[record_offset];
  coord_word = (uint16_t)coord_byte;
  center_y = coord_word;
  destination_y = coord_word;
start_landing_horizontal_edge:
  value = center_x;
  value -= radius;
  tile_x = value;
  /* @casm pad=nop */ goto scan_landing_columns;
landing_top_offset:
  value = radius;
  value = /* @casm form=not-inc */ -value;
  goto check_landing_horizontal_tile;
landing_center_offset:
  /* @casm form=sub-zero */ value = 0;
check_landing_horizontal_tile:
  value += center_y;
  tile_y = value;
  value = ship_can_enter_ocean_tile_veneer(unit_index, tile_x, value);
  if (/* @casm form=or */ value != 0) {
    found = 1;
    value = tile_x;
    destination_x = value;
    value = tile_y;
    destination_y = value;
  }
  y_side += 2;
choose_landing_y_side:
  if (y_side <= 1) {
    if (y_side == 0) goto landing_center_offset;
    if (y_side < 0) goto landing_top_offset;
    value = radius;
    goto check_landing_horizontal_tile;
  }
  /* @casm form=inc */ ++tile_x;
scan_landing_columns:
  if (found == 0) {
    value = radius;
    value += center_x;
    if (value < tile_x) goto start_landing_vertical_edge;
    y_side = -1;
    /* @casm pad=nop */ goto choose_landing_y_side;
  }
start_landing_vertical_edge:
  value = center_y;
  value -= radius;
  tile_y = value;
  /* @casm pad=nop */ goto scan_landing_rows;
landing_left_offset:
  value = radius;
  value = /* @casm form=not-inc */ -value;
  goto check_landing_vertical_tile;
landing_middle_offset:
  /* @casm form=sub-zero */ value = 0;
check_landing_vertical_tile:
  value += center_x;
  tile_x = value;
  value = ship_can_enter_ocean_tile_veneer(unit_index, value, tile_y);
  if (/* @casm form=or */ value != 0) {
    found = 1;
    value = tile_x;
    destination_x = value;
    value = tile_y;
    destination_y = value;
  }
  x_side += 2;
choose_landing_x_side:
  if (x_side <= 1) {
    if (x_side == 0) goto landing_middle_offset;
    if (x_side < 0) goto landing_left_offset;
    value = radius;
    goto check_landing_vertical_tile;
  }
  /* @casm form=inc */ ++tile_y;
scan_landing_rows:
  if (found == 0) {
    value = radius;
    value += center_y;
    if (value < tile_y) goto expand_landing_radius;
    x_side = -1;
    /* @casm pad=nop */ goto choose_landing_x_side;
  }
expand_landing_radius:
  /* @casm form=inc */ ++radius;
  if (found == 0) {
    value = order_map_height;
    if (value < order_map_width) {
      value = order_map_width;
    }
    /* @casm branch=near */ if (value > radius) goto start_landing_horizontal_edge;
  }
  if (found == 0) {
    value = find_or_report_unit_at_tile(destination_x, destination_y);
    remove_all_units_in_chain(value);
  }
  clear_chain_field1_hi(unit_index);
  move_and_continue_unit(unit_index, destination_x, destination_y);
  mark_unit_chain_for_directions(unit_index);
  calc_unit_explore_and_reveal(unit_index);
  owner_flags = Unit[unit_index].owner;
  owner_flags &= NATION_INDEX_MASK;
  if (owner_flags == (uint8_t)view_nation) {
    value = check_viewport_scroll(destination_x, destination_y, destination_x, destination_y, 0);
    if (/* @casm form=or */ value == 0) {
      (/* @casm order=rtl */ ovl_21_thunk_09BA(destination_x - 3, destination_y - 3, 7, 7, 1));
    }
    show_unit_info_c(unit_index);
  }
  return;
}

/* ovl_08_thunk_2238: resident image 0x1A428; target 0138:064E */
/* Land ships from the arrival chain, restarting the scan when it changes. */
/* @casm-func addr=0x19CE seg=0x0000 size=108 cc=far-caller locals="int16_t restart, int16_t cursor" label=ovl_08_thunk_2238 */
void land_arrived_ships(void) {
  int16_t restart;
  /* restart is initially 1, so the first scan defines cursor before its use. */
  /* @casm init=uninit */ int16_t cursor;
  int16_t value;
  restart = 1;
  do {
    if (restart != 0) {
      value = order_active_nation;
      value -= 32;
      {
        int16_t coordinate_y = value;
        value = find_unit_at_tile(value, coordinate_y);
      }
      cursor = value;
    }
    if (cursor < 0) continue;
    int16_t record_offset = cursor * UNIT_STRIDE;
    if (ovl08_type_by_offset[record_offset] >= (uint8_t)UNIT_TYPE_SHIP_MIN) {
      if (ovl08_type_by_offset[record_offset] > (uint8_t)UNIT_TYPE_SHIP_MAX) goto next_arrived_unit;
      value = disband_excess_sea_units(cursor);
      value = land_returning_ship_veneer(cursor);
      restart = 1;
      /* @casm pad=nop */ continue;
    }
  next_arrived_unit:
    value = get_unit_next_link(cursor);
    cursor = value;
    restart = 0;
  } while (cursor >= 0);
  return;
}

/* ovl_08_thunk_1A82: resident image 0x19C72; target 0138:06BA */
#ifdef __CASM__
/* @casm-stub addr=0x1C61 seg=0x0000 cc=far-caller */
extern void land_arrived_ships_veneer(void);
#else
#define land_arrived_ships_veneer land_arrived_ships
#endif
/* AX is overwritten by the reporting call; its returned word is discarded. */
/* @casm-stub addr=0x181F:0x0438 cc=far-caller */
extern int16_t order_report_owner_word(int16_t slot, int16_t owner_value);
/* Byte-offset views of the nation finance records (316-byte stride). */
#ifdef __CASM__
/* @casm-mem addr=0x8809 */
extern uint8_t ovl08_nation_tax_rate_by_offset[];
#else
#define ovl08_nation_tax_rate_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8832 */
extern uint8_t ovl08_nation_treasury_total_by_offset[];
#else
#define ovl08_nation_treasury_total_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x882E */
extern uint8_t ovl08_nation_revenue_total_by_offset[];
#else
#define ovl08_nation_revenue_total_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x26)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x882A */
extern uint8_t ovl08_nation_tax_total_by_offset[];
#else
#define ovl08_nation_tax_total_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x22)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern int16_t ovl08_nation_name_ids[];
#else
#define ovl08_nation_name_ids (((int16_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3150 */
extern uint8_t ovl08_holds_by_offset[];
#else
#define ovl08_holds_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
/* @casm-stub addr=0x181F:0x0DFE cc=far-caller */
extern void ovl08_show_unit_info_b(int16_t unit_index);
/* crt_lmul, typed as one long multiply for the nested long divide. */
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t ovl08_lmul(int32_t a, int32_t b);
/* Advance travel chains, process treasure and tax, and focus arrived ships. */
/* @casm-func addr=0x1A3A seg=0x0000 size=545 cc=far-caller save-regs=di,si locals="int16_t focus, int32_t tax, int16_t focus_has_cargo, int16_t unused_frame_0a, int16_t cursor, int16_t cash, int16_t next_unit, int32_t tax_rate, int32_t net" label=ovl_08_thunk_1A82 */
void process_ocean_travel(void) {
  int16_t focus;
  /* @casm wide=stack */ int32_t tax;
  int16_t focus_has_cargo;
  int16_t cursor;
  int16_t cash;
  int16_t next_unit;
  /* @casm wide=stack */ int32_t tax_rate;
  int32_t net;
  int16_t value;
  int16_t unit_offset;
  int16_t cached_si;
  focus = -1;
  focus_has_cargo = 0;
  value = tick_ocean_transit_veneer(-28, -32);
  value = tick_ocean_transit_veneer(-24, -28);
  value = order_active_nation;
  value -= 16;
  {
    int16_t coordinate_y = value;
    value = find_unit_at_tile(value, coordinate_y);
  }
  /* @casm pad=nop */ goto scan_europe_ships;
check_europe_ship:
  unit_offset = value * UNIT_STRIDE;
  if (ovl08_type_by_offset[unit_offset] >= (uint8_t)UNIT_TYPE_SHIP_MIN) {
    if (ovl08_type_by_offset[unit_offset] > (uint8_t)UNIT_TYPE_SHIP_MAX) goto next_europe_ship;
    if (focus >= 0) goto next_europe_ship;
    value = order_view_nation;
    if (/* @casm form=dir-rm */ order_active_nation != value) goto next_europe_ship;
    cached_si = unit_offset;
    (/* @casm stage=after-push */ ovl08_show_unit_info_b(cursor));
    if (unit_order_by_offset[cached_si] == 2) goto next_europe_ship;
    value = cursor;
    focus = value;
    if (ovl08_holds_by_offset[cached_si] == 0) goto next_europe_ship;
    focus_has_cargo = 1;
  }
next_europe_ship:
  value = get_unit_next_link(cursor);
scan_europe_ships:
  cursor = value;
  if (/* @casm form=or */ value >= 0) goto check_europe_ship;
  value = tick_ocean_transit_veneer(-16, -20);
  value = tick_ocean_transit_veneer(-12, -16);
  value = order_active_nation;
  value -= 20;
  {
    int16_t coordinate_y = value;
    value = find_unit_at_tile(value, coordinate_y);
  }
  /* @casm pad=nop */ goto scan_cash_chain;
check_cash_unit:
  value = get_unit_next_link(value);
  next_unit = value;
  unit_offset = cursor * UNIT_STRIDE;
  /* @casm branch=near */ if (ovl08_type_by_offset[unit_offset] == UNIT_TYPE_TREASURE) {
    value = (uint16_t)(uint8_t)100 * ovl08_profession_by_offset[unit_offset];
    cash = value;
    cached_si = unit_offset;
    (/* @casm stage=after-push */ report_tile_coordinate(0, (int32_t)(uint16_t)value));
    {
      /* @casm loc=al */ int8_t rate = (int8_t)ovl08_nation_tax_rate_by_offset[(order_active_nation * NATION_RECORD_STRIDE)];
      if (rate > 50) rate = 50;
      /* @casm wide=dx:ax */ int32_t w = (int32_t)rate;
      uint16_t hi = (uint16_t)((uint32_t)w >> 16);
      /* @casm loc=di */ uint16_t lo = (uint16_t)w;
      tax_rate = (int32_t)casm_make32(hi, lo);
      tax = (/* @casm order=rtl stage=after-push */ crt_signed_long_divide(
          ovl08_lmul(w, (int32_t)(uint16_t)cash), 100L));
    }
    value = order_report_number_words(1, (int16_t)tax_rate, (int16_t)(tax_rate >> 16));
    value = (int16_t)tax;
    cash -= value;
    value = cash;
    {
      /* @casm form=sub-zero */ int16_t net_hi = 0;
      /* @casm loc=di */ int16_t net_lo = value;
      net = (int32_t)casm_make32(net_hi, net_lo);
      (/* @casm stage=after-push */ report_tile_coordinate(2, (int32_t)casm_make32(net_hi, value)));
    }
    value = (uint16_t)ovl08_owner_by_offset[cached_si] & NATION_INDEX_MASK;
    value = get_type_value_b_cached(value);
    value = order_report_owner_word(0, value);
    {
      uint16_t owner_index;
      owner_index = (uint16_t)ovl08_owner_by_offset[cached_si];
      owner_index = /* @casm form=imm8 */ owner_index & NATION_INDEX_MASK;
      owner_index <<= 1;
      value = (/* @casm order=rtl */ order_report_owner_word(1, *(int16_t *)((uint8_t *)ovl08_nation_name_ids + owner_index)));
    }
    {
      int32_t delta = net;
      uint16_t nation_off = (uint16_t)(order_active_nation * NATION_RECORD_STRIDE);
#ifdef __CASM__
      *(int32_t *)(ovl08_nation_treasury_total_by_offset + nation_off) += delta;
      *(int32_t *)(ovl08_nation_revenue_total_by_offset + nation_off) += delta;
      delta = tax;
      *(int32_t *)(ovl08_nation_tax_total_by_offset + nation_off) += delta;
#else
      ((casm_u_i32 *)(void *)(ovl08_nation_treasury_total_by_offset + nation_off))->v += delta;
      ((casm_u_i32 *)(void *)(ovl08_nation_revenue_total_by_offset + nation_off))->v += delta;
      delta = tax;
      ((casm_u_i32 *)(void *)(ovl08_nation_tax_total_by_offset + nation_off))->v += delta;
#endif
    }
    request_music_track(36);
    value = advance_turn_inner_18842(&cash_loot_status_key, 2);
    value = delete_unit_from_array(cursor);
    value = cursor;
    if (next_unit > value) {
      /* @casm form=dec */ --next_unit;
    }
    if (focus > value) {
      /* @casm form=dec */ --focus;
    }
  }
  value = next_unit;
scan_cash_chain:
  cursor = value;
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto check_cash_unit;
  if (focus >= 0) {
    if (order_active_nation < EUROPEAN_NATION_COUNT) {
      if (OrderPlayer[order_active_nation].control == PLAYER_CONTROL_HUMAN) {
        if (focus_has_cargo != 0) {
          value = dispatch_flag_action(9);
        }
        travel_focus_pending = 1;
        value = focus;
        travel_focus_unit = value;
      }
    }
  }
  land_arrived_ships_veneer();
  return;
}

/* Alignment at 0x1C5B. */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0xaee label=veneer_choose_ocean_travel_duration */
/* @casm-thunk target=0x1a1f:0x238 label=veneer_land_arrived_ships */
/* @casm-thunk target=0x1a1f:0x246 label=veneer_tick_ocean_transit */
/* @casm-thunk target=0x1a1f:0x254 label=veneer_ship_can_enter_ocean_tile */
/* @casm-thunk target=0x1a1f:0x262 label=veneer_land_returning_ship */
/* Alignment at 0x1C75. */
/* @casm-pad bytes=1 byte=0x00 */
/* Accumulate a census byte without exceeding its representable maximum. */
/* @casm-func addr=0x1C76 seg=0x0000 size=17 cc=near-caller reg-args=ax,bx no-prologue label=census_add_counter_entry */
void census_saturating_add(int16_t amount, uint8_t *counter) {
  /* @casm loc=cx */ uint16_t previous = *counter;
  amount += previous;
  if (amount > CENSUS_COUNTER_MAX) {
    amount = CENSUS_COUNTER_MAX;
  }
  *counter = (uint8_t)amount;
  return;
}

/* Alignment at 0x1C87. */
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_08_thunk_1A74: resident image 0x19C64; target 01C7:0018 */
#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern int16_t census_total_attack_words[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x924C */
extern uint8_t ovl08_census_unit_type_counts[];
#else
/* Flatten the shared [nation][unit type] table for byte-offset indexing. */
#define ovl08_census_unit_type_counts ((uint8_t *)census_unit_type_counts)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x944E */
extern int16_t census_avg_colony_population[];
#else
#define census_avg_colony_population (((int16_t *)(void *)(g_dos_ds + 0x944E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94A6 */
extern uint8_t census_region_owned_units[];
#else
#define census_region_owned_units (((uint8_t *)(void *)(g_dos_ds + 0x94A6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern uint8_t census_region_owned_colonies[];
#else
#define census_region_owned_colonies (((uint8_t *)(void *)(g_dos_ds + 0x94E6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9526 */
extern uint8_t census_region_colonists[];
#else
#define census_region_colonists (((uint8_t *)(void *)(g_dos_ds + 0x9526)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x918C */
extern uint8_t census_region_land_defense[];
#else
#define census_region_land_defense (((uint8_t *)(void *)(g_dos_ds + 0x918C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9572 */
extern uint8_t census_region_land_attack[];
#else
#define census_region_land_attack (((uint8_t *)(void *)(g_dos_ds + 0x9572)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95B2 */
extern uint8_t census_region_active_attack[];
#else
#define census_region_active_attack (((uint8_t *)(void *)(g_dos_ds + 0x95B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x945E */
extern int16_t census_region_tile_counts[];
#else
#define census_region_tile_counts (((int16_t *)(void *)(g_dos_ds + 0x945E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5235 */
extern uint8_t unit_type_movement_by_offset[];
#else
#define unit_type_movement_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t unit_type_attack_by_offset[];
#else
#define unit_type_attack_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern int8_t unit_home_colony_by_offset[];
#else
#define unit_home_colony_by_offset (((int8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4A */
extern uint8_t *ovl08_current_tribe_bytes;
#else
#define ovl08_current_tribe_bytes (((uint8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4A))))
#endif
/* Rebuild unit, colony, regional defense and nearby naval threat statistics. */
/* @casm-func addr=0x1C88 seg=0x0000 size=1518 cc=far-caller save-regs=si locals="int16_t delta_x, int16_t delta_y, int16_t region, int16_t unused_frame_08, int16_t score, int16_t unused_frame_0c, int16_t tile_x, int16_t tile_y, int16_t scan_index, int16_t unused_frame_14, int16_t owner, int16_t unit_index" label=ovl_08_thunk_1A74 */
void rebuild_nation_census(int16_t nation) {
  int16_t delta_x;
  int16_t delta_y;
  int16_t region;
  int16_t score;
  int16_t tile_x;
  int16_t tile_y;
  int16_t scan_index;
  int16_t owner;
  int16_t unit_index;
  int16_t value;
  int16_t idx;
  int16_t cached_si;
  idx = nation;
  idx <<= 1;
  *(int16_t *)((uint8_t *)census_total_attack_words + idx) = 0;
  {
    /* @casm form=sub-zero */ uint8_t zero = 0;
    idx = nation;
    census_owned_units[idx] = zero;
    census_owned_colonies[idx] = zero;
    census_unarmed_units[idx] = zero;
    census_colony_population_clamped[idx] = zero;
    census_colonist_count[idx] = zero;
    census_land_defense[idx] = zero;
    census_ship_capacity[idx] = zero;
    census_ship_count[idx] = zero;
    census_armed_ship_count[idx] = zero;
    census_active_attack_strength[idx] = zero;
  }
  scan_index = 0;
  do {
    cached_si = nation * 19;
    idx = scan_index;
    ovl08_census_unit_type_counts[idx + cached_si] = 0;
    /* @casm form=inc */ ++scan_index;
  } while (scan_index < 19);
  {
    /* @casm form=sub-zero */ uint8_t zero = 0;
    idx = nation;
    census_transit_ship_count[idx] = zero;
    census_europe_land_count[idx] = zero;
  }
  /* @casm form=sub-zero */ value = 0;
  idx <<= 1;
  *(int16_t *)((uint8_t *)census_avg_colony_population + idx) = value;
  scan_index = value;
  /* @casm pad=nop */ goto check_region_clear_loop;
clear_region_census:
  {
    /* @casm form=sub-zero */ uint8_t zero = 0;
    idx = scan_index;
    census_region_flags[idx] = zero;
    /* @casm loc=cx */ int16_t row = nation;
    row <<= 4;
    idx += row;
    census_region_owned_units[idx] = zero;
    census_region_owned_colonies[idx] = zero;
    census_region_colonists[idx] = zero;
    census_region_land_defense[idx] = zero;
    census_region_land_attack[idx] = zero;
    census_region_active_attack[idx] = zero;
  }
  /* @casm form=inc */ ++scan_index;
check_region_clear_loop:
  if (scan_index < CENSUS_REGION_COUNT) goto clear_region_census;
  unit_index = 0;
  goto scan_census_units;
check_land_unit:
  {
    idx = unit_index * UNIT_STRIDE;
    uint8_t ux = unit_x_by_offset[idx];
    ux -= (uint8_t)nation;
    if (ux != 0xEC) goto check_land_defense;
    idx = nation;
    /* @casm form=inc */ ++census_europe_land_count[idx];
  }
check_land_defense:
  {
    idx = unit_index * UNIT_STRIDE;
    value = idx;
    /* @casm loc=bl */ uint8_t utype = ovl08_type_by_offset[idx];
    uint16_t type_off = utype;
    /* @casm loc=cx */ uint16_t type_i = type_off;
    type_off <<= 1;
    type_off += type_i;
    type_off <<= 1;
    type_off += type_i;
    type_off <<= 1;
    if (unit_type_movement_by_offset[type_off] <= 1) goto check_unit_home_colony;
    idx = value;
    if (unit_order_by_offset[idx] == 5) goto mark_unclaimed_land;
    if (unit_order_by_offset[idx] != 6) goto check_unit_home_colony;
  }
mark_unclaimed_land:
  idx = unit_index * UNIT_STRIDE;
  value = (get_indian_nation_at_tile(
    (uint16_t)unit_x_by_offset[idx],
    ((uint16_t)unit_y_by_offset[idx])));
  if (/* @casm form=or */ value < 0) {
    if (region < 0) goto check_unit_home_colony;
    idx = region;
    census_region_flags[idx] |= 8;
  }
check_unit_home_colony:
  idx = unit_index * UNIT_STRIDE;
  if (unit_home_colony_by_offset[idx] < 0) {
    cached_si = idx;
    value = (/* @casm stage=after-push */ find_colony_at_coords_validated(
      (uint16_t)unit_x_by_offset[idx],
      ((uint16_t)unit_y_by_offset[idx])));
    unit_home_colony_by_offset[cached_si] = (int8_t)value;
  }
  idx = nation;
  /* @casm form=inc */ ++census_owned_units[idx];
  if (region >= 0) {
    cached_si = idx;
    cached_si <<= 4;
    idx = region;
    /* @casm form=inc */ ++census_region_owned_units[idx + cached_si];
  }
  if (Unit[unit_index].type == 0) {
    idx = nation;
    /* @casm form=inc */ ++census_unarmed_units[idx];
  }
  value = get_colony_owner_status(unit_index);
  if (/* @casm form=or */ value >= 0) {
    {
      idx = nation;
      uint8_t *dst = &census_colonist_count[idx];
      census_saturating_add(1, dst);
    }
    if (region < 0) goto check_ship_or_land;
    {
      idx = nation;
      idx <<= 4;
      idx += region;
      uint8_t *dst = &census_region_colonists[idx];
      census_saturating_add(1, dst);
    }
  }
check_ship_or_land:
  idx = unit_index * UNIT_STRIDE;
  if (ovl08_type_by_offset[idx] >= UNIT_TYPE_SHIP_MIN) {
    if (ovl08_type_by_offset[idx] > UNIT_TYPE_SHIP_MAX) goto compute_land_defense;
    /* @casm branch=near */ goto next_census_unit;
  }
compute_land_defense:
  value = calc_unit_firepower(unit_index, 0);
  score = value;
  {
    idx = nation;
    uint8_t *dst = &census_land_defense[idx];
    census_saturating_add(value, dst);
  }
  if (region >= 0) {
    {
      idx = nation;
      idx <<= 4;
      idx += region;
      uint8_t *dst = &census_region_land_defense[idx];
      census_saturating_add(score, dst);
    }
  }
  value = calc_unit_firepower(unit_index, 1);
  score = value;
  idx = nation;
  idx <<= 1;
  *(int16_t *)((uint8_t *)census_total_attack_words + idx) += value;
  if (region >= 0) {
    {
      idx = nation;
      idx <<= 4;
      idx += region;
      uint8_t *dst = &census_region_land_attack[idx];
      census_saturating_add(value, dst);
    }
  }
  idx = unit_index * UNIT_STRIDE;
  value = (get_tribe_at_tile(
    (uint16_t)unit_x_by_offset[idx],
    ((uint16_t)unit_y_by_offset[idx])));
  if (/* @casm form=or */ value >= 0) {
    if (nation < EUROPEAN_NATION_COUNT) {
      if (OrderPlayer[nation].control == PLAYER_CONTROL_HUMAN) goto next_census_unit;
    }
    idx = unit_index * UNIT_STRIDE;
    if (ovl08_unit_ai_role_by_offset[idx] == 65) goto next_census_unit;
    if (ovl08_unit_ai_role_by_offset[idx] == 71) goto next_census_unit;
  }
  {
    idx = nation;
    uint8_t *dst = &census_active_attack_strength[idx];
    census_saturating_add(score, dst);
  }
  if (region < 0) goto next_census_unit;
  {
    idx = nation;
    idx <<= 4;
    idx += region;
    uint8_t *dst = &census_region_active_attack[idx];
    census_saturating_add(score, dst);
  }
  goto next_census_unit;
mark_foreign_region:
  if (region >= 0) {
    {
      idx = unit_index * UNIT_STRIDE;
      uint8_t owner_nibble = ovl08_owner_by_offset[idx];
      owner_nibble &= NATION_INDEX_MASK;
      if (owner_nibble >= EUROPEAN_NATION_COUNT) goto next_census_unit;
    }
    idx = region;
    census_region_flags[idx] |= 2;
  }
next_census_unit:
  /* @casm form=inc */ ++unit_index;
scan_census_units:
  value = unit_index;
  /* @casm branch=near */ if ((int16_t)unit_count <= value) goto prepare_colony_census;
  idx = value * UNIT_STRIDE;
  {
    /* @casm loc=cl */ uint8_t owner_byte = ovl08_owner_by_offset[idx];
    /* @casm loc=cx */ int16_t owner_val = owner_byte & NATION_INDEX_MASK;
    owner = owner_val;
  }
  cached_si = idx;
  region = (/* @casm stage=after-push */ get_unit_terrain_region(value));
  value = nation;
  if (owner != value) goto mark_foreign_region;
  if (ovl08_type_by_offset[cached_si] < UNIT_TYPE_NATIVE_MIN) {
    {
      value = value * 19;
      /* @casm loc=bx */ uint16_t type_idx = ovl08_type_by_offset[cached_si];
      type_idx += value;
      uint8_t *dst = &ovl08_census_unit_type_counts[type_idx];
      census_saturating_add(1, dst);
    }
  }
  idx = unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (ovl08_type_by_offset[idx] < UNIT_TYPE_SHIP_MIN) goto check_land_unit;
  /* @casm branch=near */ if (ovl08_type_by_offset[idx] > UNIT_TYPE_SHIP_MAX) goto check_land_unit;
  {
    uint8_t ux = unit_x_by_offset[idx];
    ux -= (uint8_t)nation;
    if (ux != 0xF4) goto check_second_transit_position;
    idx = nation;
    /* @casm form=inc */ ++census_transit_ship_count[idx];
  }
check_second_transit_position:
  {
    idx = unit_index * UNIT_STRIDE;
    uint8_t ux = unit_x_by_offset[idx];
    ux -= (uint8_t)nation;
    if (ux != 0xF0) goto count_ship_capacity;
    idx = nation;
    /* @casm form=inc */ ++census_transit_ship_count[idx];
  }
count_ship_capacity:
  {
    idx = unit_index * UNIT_STRIDE;
    /* @casm form=lea */ uint8_t *type_ptr = &ovl08_type_by_offset[idx];
    uint8_t *p = type_ptr;
    uint16_t type_off = *p;
    /* @casm loc=cx */ uint16_t type_i = type_off;
    type_off <<= 1;
    type_off += type_i;
    type_off <<= 1;
    type_off += type_i;
    type_off <<= 1;
    /* @casm loc=cx */ uint8_t *saved_ptr = type_ptr;
    uint16_t cap = route_hold_capacity[type_off];
    idx = nation;
    uint8_t *cap_dst = &census_ship_capacity[idx];
    uint8_t *si_ptr = saved_ptr;
    census_saturating_add(cap, cap_dst);
    {
      idx = nation;
      uint8_t *cnt_dst = &census_ship_count[idx];
      census_saturating_add(1, cnt_dst);
    }
    uint16_t atk_off = *si_ptr;
    uint16_t atk_i = atk_off;
    atk_off <<= 1;
    atk_off += atk_i;
    atk_off <<= 1;
    atk_off += atk_i;
    atk_off <<= 1;
    /* @casm branch=near */ if (unit_type_attack_by_offset[atk_off] == 0) goto check_unit_home_colony;
  }
  idx = nation;
  /* @casm form=inc */ ++census_armed_ship_count[idx];
  /* @casm pad=nop */ goto check_unit_home_colony;
prepare_colony_census:
  {
    /* @casm form=sub-zero */ uint8_t zero = 0;
    census_threat1_colonies = zero;
    census_threat2_colonies = zero;
  }
  /* @casm form=sub-zero */ value = 0;
  census_threat1_population = value;
  census_threat2_population = value;
  scan_index = value;
  goto scan_census_colonies;
check_ship_attack:
  {
    uint16_t atk_off = Unit[unit_index].type;
    value = atk_off;
    atk_off <<= 1;
    atk_off += value;
    atk_off <<= 1;
    atk_off += value;
    atk_off <<= 1;
    if (unit_type_attack_by_offset[atk_off] != 0) goto measure_ship_distance;
  }
next_threat_unit:
  unit_index = get_unit_next_link(unit_index);
scan_threat_chain:
  if (unit_index < 0) goto next_threat_column;
  idx = unit_index * UNIT_STRIDE;
  if (ovl08_type_by_offset[idx] < UNIT_TYPE_SHIP_MIN) goto next_threat_unit;
  if (ovl08_type_by_offset[idx] <= UNIT_TYPE_SHIP_MAX) goto check_ship_attack;
  goto next_threat_unit;
measure_ship_distance:
  {
    uint8_t *colony = selected_colony_bytes;
    value = (ovl_19_thunk_227E__far_1A1F_027E(
      tile_x, tile_y,
      ((uint16_t)colony[0]),
      8, 1,
      ((uint16_t)colony[1])));
  }
  if (/* @casm form=or */ value < 0) goto next_threat_unit;
  if (value > 5) goto next_threat_unit;
  if (Unit[unit_index].type != 17) goto ordinary_ship_threat;
  {
    uint8_t threat = 2;
    /* @casm pad=nop */ goto record_ship_threat;
ordinary_ship_threat:
    threat = 1;
record_ship_threat:
#ifndef __CASM__
    ;
#endif
    uint8_t *colony = selected_colony_bytes;
    colony[27] |= threat;
  }
  /* @casm pad=nop */ goto next_threat_unit;
next_threat_column:
  /* @casm form=inc */ ++delta_x;
scan_threat_columns:
  if (delta_x <= 5) {
    {
      uint8_t *colony = selected_colony_bytes;
      value = (/* @casm order=rtl */ check_bounds_2d(
        (tile_x = (int16_t)((uint16_t)colony[0]) + delta_x),
        (tile_y = (int16_t)((uint16_t)colony[1]) + delta_y)));
    }
    if (/* @casm form=or */ value == 0) goto next_threat_column;
    value = find_or_report_unit_at_tile(tile_x, tile_y);
    unit_index = value;
    if (/* @casm form=or */ value < 0) goto next_threat_column;
    {
      idx = value * UNIT_STRIDE;
      uint8_t owner_nibble = ovl08_owner_by_offset[idx];
      owner_nibble &= NATION_INDEX_MASK;
      /* @casm branch=near */ if (owner_nibble != (uint8_t)nation) goto scan_threat_chain;
    }
    /* @casm pad=nop */ goto next_threat_column;
  }
  /* @casm form=inc */ ++delta_y;
scan_threat_rows:
  if (delta_y <= 5) {
    delta_x = -5;
    goto scan_threat_columns;
  }
  {
    uint8_t *colony = selected_colony_bytes;
    if ((colony[27] & 2) != 0) {
      /* @casm form=inc */ ++census_threat2_colonies;
      value = (int16_t)(int8_t)colony[31];
      census_threat2_population += value;
    }
    if ((colony[27] & 1) == 0) goto next_census_colony;
    /* @casm form=inc */ ++census_threat1_colonies;
    value = (int16_t)(int8_t)colony[31];
    census_threat1_population += value;
  }
  goto next_census_colony;
mark_foreign_colony_region:
  if (region >= 0) {
    idx = region;
    census_region_flags[idx] |= 4;
  }
next_census_colony:
  /* @casm form=inc */ ++scan_index;
scan_census_colonies:
  value = scan_index;
  /* @casm branch=near */ if (order_count_colonies > value) {
    select_colony(value);
    {
      uint8_t *colony = selected_colony_bytes;
      uint16_t col_owner = colony[26];
      owner = col_owner;
      region = (find_colony_at_tile(
        ((uint16_t)colony[0]),
        ((uint16_t)colony[1])));
    }
    value = nation;
    if (owner != value) goto mark_foreign_colony_region;
    idx = value;
    /* @casm form=inc */ ++census_owned_colonies[idx];
    {
      uint8_t *colony = selected_colony_bytes;
      value = (int16_t)(int8_t)colony[31];
    }
    idx <<= 1;
    *(int16_t *)((uint8_t *)census_avg_colony_population + idx) += value;
    {
      idx = nation;
      uint8_t *dst = &census_colonist_count[idx];
      census_saturating_add(value, dst);
    }
    {
      uint8_t *colony = selected_colony_bytes;
      value = (int16_t)(int8_t)colony[31];
      idx = nation;
      uint8_t *dst = &census_colony_population_clamped[idx];
      census_saturating_add(value, dst);
    }
    if (region >= 0) {
      idx = nation;
      idx <<= 4;
      idx += region;
      /* @casm form=inc */ ++census_region_owned_colonies[idx];
      {
        uint8_t *colony = selected_colony_bytes;
        value = (int16_t)(int8_t)colony[31];
        uint8_t *dst = &census_region_colonists[idx];
        census_saturating_add(value, dst);
      }
    }
    {
      uint8_t *colony = selected_colony_bytes;
      colony[27] &= 252;
    }
    delta_y = -5;
    goto scan_threat_rows;
  }
  scan_index = 0;
  /* @casm pad=nop */ goto scan_native_regions;
mark_native_region:
  set_colony_by_route(value);
  {
    uint8_t *tribe = ovl08_current_tribe_bytes;
    value = (find_colony_at_tile(
      (uint16_t)tribe[0],
      ((uint16_t)tribe[1])));
  }
  region = value;
  if (/* @casm form=or */ value >= 0) {
    idx = value;
    census_region_flags[idx] |= 1;
  }
  /* @casm form=inc */ ++scan_index;
scan_native_regions:
  value = scan_index;
  if ((int16_t)tribe_count > value) goto mark_native_region;
  scan_index = 0;
  do {
    idx = scan_index;
    idx <<= 1;
    if (*(int16_t *)((uint8_t *)census_region_tile_counts + idx) >= 8) {
      cached_si = nation;
      cached_si <<= 4;
      idx = scan_index;
      if (census_region_owned_colonies[idx + cached_si] != 0) goto next_empty_region;
      /* @casm form=inc */ ++census_no_colony_regions;
    }
  next_empty_region:
    /* @casm form=inc */ ++scan_index;
  } while (scan_index < CENSUS_REGION_COUNT);
  idx = nation;
  if (census_owned_colonies[idx] != 0) {
    {
      /* @casm loc=cx */ int16_t col_count = census_owned_colonies[idx];
      idx <<= 1;
      value = *(int16_t *)((uint8_t *)census_avg_colony_population + idx);
      value = value / col_count;
      *(int16_t *)((uint8_t *)census_avg_colony_population + idx) = value;
    }
  }
  return;
}

#ifdef __CASM__
/* @casm-mem addr=0x9430 */
extern uint8_t ovl08_profession_counts[];
#else
#define ovl08_profession_counts (((uint8_t *)(void *)(g_dos_ds + 0x9430)))
#endif
/* ovl_08_thunk_1A9E: resident image 0x19C8E; target 01C7:0606 */
/* Count the professions of a nation's mobile units and colony workers. */
/* @casm-func addr=0x2276 seg=0x0000 size=176 cc=far-caller locals="int16_t worker, int16_t profession, int16_t unused_frame_06, int16_t unit_index, int16_t colony" label=ovl_08_thunk_1A9E */
void count_nation_professions(int16_t nation) {
  int16_t worker;
  int16_t profession;
  int16_t unit_index;
  int16_t colony;
  int16_t value;
  uint8_t owner_flags;
  uint8_t nation_byte;
  int16_t record_offset;
  int16_t profession_offset;
  uint8_t *colony_bytes;
  profession = 0;
  do {
    profession_offset = profession;
    ovl08_profession_counts[profession_offset] = 0;
    /* @casm form=inc */ ++profession;
  } while (profession < CENSUS_PROFESSION_COUNT);
  unit_index = 0;
  /* @casm pad=nop */ goto scan_profession_units;
count_unit_profession:
  record_offset = value * UNIT_STRIDE;
  owner_flags = ovl08_owner_by_offset[record_offset];
  owner_flags &= NATION_INDEX_MASK;
  if (owner_flags == (uint8_t)nation) {
    value = get_colony_owner_status(unit_index);
    if (/* @casm form=or */ value < 0) goto next_profession_unit;
    value = (int8_t)Unit[unit_index].profession;
    profession_offset = value;
    /* @casm form=inc */ ++ovl08_profession_counts[profession_offset];
  }
next_profession_unit:
  /* @casm form=inc */ ++unit_index;
scan_profession_units:
  value = unit_index;
  if ((int16_t)unit_count > value) goto count_unit_profession;
  colony = 0;
  /* @casm pad=nop */ goto scan_profession_colonies;
next_colony_worker:
  /* @casm form=inc */ ++worker;
scan_colony_workers:
  colony_bytes = selected_colony_bytes;
  value = (int8_t)colony_bytes[31];
  if (value > worker) {
    value = get_player_field_40(worker);
    profession_offset = value;
    /* @casm form=inc */ ++ovl08_profession_counts[profession_offset];
    /* @casm pad=nop */ goto next_colony_worker;
  }
next_profession_colony:
  /* @casm form=inc */ ++colony;
scan_profession_colonies:
  value = colony;
  if (order_count_colonies > value) {
    value = select_colony(value);
    nation_byte = (uint8_t)nation;
    colony_bytes = selected_colony_bytes;
    if (/* @casm form=dir-rm */ colony_bytes[26] != nation_byte) goto next_profession_colony;
    worker = 0;
    goto scan_colony_workers;
  }
  return;
}

/* ovl_08_thunk_2270: resident image 0x1A460; target 01C7:06B6 */
#ifdef __CASM__
/* @casm-mem addr=0x9184 */
extern uint8_t ovl08_native_defense[];
#else
#define ovl08_native_defense (((uint8_t *)(void *)(g_dos_ds + 0x9184)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9622 */
extern uint8_t ovl08_native_population[];
#else
#define ovl08_native_population (((uint8_t *)(void *)(g_dos_ds + 0x9622)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x962A */
extern uint8_t ovl08_native_village_count[];
#else
#define ovl08_native_village_count (((uint8_t *)(void *)(g_dos_ds + 0x962A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x91CC */
extern uint8_t ovl08_native_region_defense[];
#else
#define ovl08_native_region_defense (((uint8_t *)(void *)(g_dos_ds + 0x91CC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x947E */
extern uint8_t ovl08_native_region_villages[];
#else
#define ovl08_native_region_villages (((uint8_t *)(void *)(g_dos_ds + 0x947E)))
#endif
/* Rebuild native population, village counts, and regional defense. */
/* @casm-func addr=0x2326 seg=0x0000 size=239 cc=far-caller save-regs=si locals="int16_t unused_frame_02, int16_t score, int16_t scan_index, int16_t nation" label=ovl_08_thunk_2270 */
void rebuild_native_census(int16_t tribe_index) {
  int16_t score;
  int16_t scan_index;
  int16_t nation;
  int16_t value;
  uint8_t zero;
  uint8_t nation_byte;
  uint8_t population;
  /* @casm loc=cl */ uint8_t owner_flags;
  int16_t index;
  int16_t tribe_offset;
  uint8_t *village;
  uint8_t *counter;
  value = tribe_index;
  value += EUROPEAN_NATION_COUNT;
  nation = value;
  /* @casm form=sub-zero */ zero = 0;
  index = tribe_index;
  ovl08_native_defense[index] = zero;
  ovl08_native_population[index] = zero;
  ovl08_native_village_count[index] = zero;
  scan_index = 0;
  do {
    /* @casm form=sub-zero */ zero = 0;
    tribe_offset = tribe_index;
    tribe_offset <<= 4;
    index = scan_index;
    ovl08_native_region_defense[index + tribe_offset] = zero;
    ovl08_native_region_villages[index] = zero;
    /* @casm form=inc */ ++scan_index;
  } while (scan_index < CENSUS_REGION_COUNT);
  scan_index = 0;
  /* @casm pad=nop */ goto scan_native_villages;
count_native_village:
  value = set_colony_by_route(value);
  nation_byte = (uint8_t)nation;
  village = ovl08_current_tribe_bytes;
  if (/* @casm form=dir-rm */ village[2] == nation_byte) {
    tribe_offset = tribe_index;
    /* @casm form=inc */ ++ovl08_native_village_count[tribe_offset];
    population = village[4];
    ovl08_native_population[tribe_offset] += population;
    value = find_colony_at_tile((uint16_t)village[0], (uint16_t)village[1]);
    index = value;
    /* @casm form=inc */ ++ovl08_native_region_villages[index];
  }
  /* @casm form=inc */ ++scan_index;
scan_native_villages:
  value = scan_index;
  if ((int16_t)tribe_count > value) goto count_native_village;
  scan_index = 0;
  /* @casm pad=nop */ goto scan_native_units;
count_native_unit:
  index = value * UNIT_STRIDE;
  owner_flags = ovl08_owner_by_offset[index];
  owner_flags &= NATION_INDEX_MASK;
  if (owner_flags == (uint8_t)nation) {
    value = calc_unit_firepower(value, 1);
    score = value;
    index = tribe_index;
    counter = ovl08_native_defense + index;
    census_saturating_add(value, counter);
    value = get_unit_terrain_region(scan_index);
    if (/* @casm form=or */ value < 0) goto next_native_unit;
    index = value;
    value = tribe_index;
    value <<= 4;
    index += value;
    counter = ovl08_native_region_defense + index;
    value = score;
    census_saturating_add(value, counter);
  }
next_native_unit:
  /* @casm form=inc */ ++scan_index;
scan_native_units:
  value = scan_index;
  if ((int16_t)unit_count > value) goto count_native_unit;
  return;
}

#ifndef __CASM__
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_AUTOMATION) || defined(COL_PATCH_AUTO_PIONEER) || defined(COL_PATCH_AUTO_SCOUT)
/* Opt-in toggle for per-unit Auto-Scout (mode=1, Ctrl+E) and Auto-Pioneer (mode=2, Ctrl+P). */
void col_patch_toggle_unit_auto(int16_t unit_index, int16_t mode) {
  int16_t ux, uy, d, terr, flags;
  if (unit_index < 0 || unit_index >= (int16_t)unit_count || unit_index >= COL_PATCH_MAX_UNITS) return;
  ux = (int16_t)Unit[unit_index].x;
  uy = (int16_t)Unit[unit_index].y;
  if (mode == 2 && Unit[unit_index].type == 2) {
    if (col_patch_unit_auto[unit_index] == 2) {
      col_patch_unit_auto[unit_index] = 0;
      Unit[unit_index].order = 0;
      return;
    }
    col_patch_unit_auto[unit_index] = 2;
    terr = get_terrain_type_ex(ux, uy);
    flags = screen_read_b(ux, uy);
    if ((flags & 64) == 0 && terr < 25) {
      int16_t preserve_forest = (terr >= 8 && terr < 24 && get_tile_resource_type(ux, uy) > 0);
      if (!preserve_forest && (flags & 16) == 0) {
        Unit[unit_index].order = 8;
        return;
      }
      if ((flags & 10) == 0) {
        Unit[unit_index].order = 9;
        return;
      }
    }
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)(ux + (int8_t)x_offsets[d]);
      int16_t ny = (int16_t)(uy + (int8_t)y_offsets[d]);
      if (check_bounds_2d(nx, ny) != 0 && get_terrain_type_ex(nx, ny) < 25 &&
          (screen_read_b(nx, ny) & 0x5A) == 0 && find_unit_at_tile(nx, ny) < 0) {
        Unit[unit_index].goto_x = (uint8_t)nx;
        Unit[unit_index].goto_y = (uint8_t)ny;
        Unit[unit_index].order = 3;
        return;
      }
    }
  } else if (mode == 1 && Unit[unit_index].type == 5) {
    uint8_t vis_mask;
    int16_t best_rx = -1, best_ry = -1, best_dist = 99, rdx, rdy;
    if (col_patch_unit_auto[unit_index] == 1) {
      col_patch_unit_auto[unit_index] = 0;
      Unit[unit_index].order = 0;
      return;
    }
    col_patch_unit_auto[unit_index] = 1;
    vis_mask = (uint8_t)(0x10 << (Unit[unit_index].owner & NATION_INDEX_MASK));
    for (rdy = -3; rdy <= 3; ++rdy) {
      for (rdx = -3; rdx <= 3; ++rdx) {
        int16_t rx = ux + rdx, ry = uy + rdy;
        int16_t dist = (rdx < 0 ? -rdx : rdx) + (rdy < 0 ? -rdy : rdy);
        if (dist == 0 || dist >= best_dist) continue;
        if (check_bounds_2d(rx, ry) == 0 || get_terrain_type_ex(rx, ry) >= 25) continue;
        if ((screen_read_d(rx, ry) & vis_mask) == 0) continue;
        if (check_tile_has_rumor(rx, ry) == 0 || find_unit_at_tile(rx, ry) >= 0) continue;
        best_dist = dist;
        best_rx = rx;
        best_ry = ry;
      }
    }
    if (best_rx >= 0) {
      Unit[unit_index].goto_x = (uint8_t)best_rx;
      Unit[unit_index].goto_y = (uint8_t)best_ry;
      Unit[unit_index].order = 3;
      return;
    }
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)(ux + (int8_t)x_offsets[d]);
      int16_t ny = (int16_t)(uy + (int8_t)y_offsets[d]);
      if (check_bounds_2d(nx, ny) != 0 && get_terrain_type_ex(nx, ny) < 25 &&
          (screen_read_d(nx, ny) & vis_mask) == 0) {
        Unit[unit_index].goto_x = (uint8_t)nx;
        Unit[unit_index].goto_y = (uint8_t)ny;
        Unit[unit_index].order = 3;
        return;
      }
    }
    for (d = 0; d < 8; ++d) {
      int16_t nx = (int16_t)(ux + (int8_t)x_offsets[d] * 3);
      int16_t ny = (int16_t)(uy + (int8_t)y_offsets[d] * 3);
      if (check_bounds_2d(nx, ny) != 0 && get_terrain_type_ex(nx, ny) < 25 &&
          (screen_read_d(nx, ny) & vis_mask) == 0) {
        Unit[unit_index].goto_x = (uint8_t)nx;
        Unit[unit_index].goto_y = (uint8_t)ny;
        Unit[unit_index].order = 3;
        return;
      }
    }
  }
}
#endif
#endif

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-pad bytes=10 byte=0x00 */
