/* VROOMM module 12; payload file offset 0x46DE0; 19568 bytes */
/* Keep thunk labels and module-relative offsets stable. */
/* Byte-verified CASM v2 lowering. Verify with tools/vroomm_overlay_casm.py assemble --module 12. */
/* Native village management, diplomacy, unit turns, missions and trade.
 * CASM directives describe the original Borland layout and instruction forms;
 * they are ignored by the portable C99 compiler. Preserve register/byte views
 * when replacing them with ordinary C would change the original payload. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#include "../defs/types.casm"
#else
#include "overlay_stubs.h"
/* Forward declarations for the native-turn function. */
extern uint8_t visit_unit_type_by_offset[];
extern uint8_t visit_unit_type_attack_by_offset[];
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern int16_t ovl12_village_population_limit(int16_t tribe_index);
extern int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y);
extern void ovl12_remove_village(int16_t tribe_index);
extern void ovl12_remove_nation_villages(int16_t native_nation_index);
extern int16_t ovl12_process_native_unit_turn(int16_t unit_index);
extern void ovl12_move_native_unit(int16_t unit_index);
extern void ovl12_spawn_village_units(int16_t tribe_index);
extern void ovl12_update_native_grudges(int16_t native_nation_index);
extern void ovl12_update_village_tile(void);
extern void ovl12_process_village_mission(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
extern void ovl12_process_mission_heresy(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
extern void ovl12_evaluate_native_trade(void);
extern void ovl12_trade_with_village(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation);
extern int16_t ovl12_handle_wagon_relations(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation);
extern int16_t ovl12_handle_native_training(int16_t unit_index, int16_t nation_index, int16_t tribe_nation, int16_t query_only);
extern int16_t ovl12_visit_native_chief(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
extern void ovl12_handle_native_extortion(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
extern void ovl12_handle_native_warpath(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
extern int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y);
#endif
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

#ifdef __CASM__
/* @casm-mem addr=0x54EE note="Tribe.nation, addressed by the original 18-byte record offset." */
extern uint8_t village_nation_bytes[];
#else
#define village_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x54EF note="Tribe.state, addressed by the original 18-byte record offset." */
extern uint8_t village_state_bytes[];
#else
#define village_state_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x3)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x0894 */
extern uint8_t ovl12_debug_flags;
#else
#define ovl12_debug_flags ((*(uint8_t *)(void *)(g_dos_ds + 0x0894)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1F5C */
extern int16_t ovl12_warpath_target_tribe;
#else
#define ovl12_warpath_target_tribe ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F5C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x2DFA */
extern int16_t ovl12_str_id_trade_none;
#else
#define ovl12_str_id_trade_none ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DFA))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x2E0C */
extern int16_t ovl12_str_id_wagon_hold;
#else
#define ovl12_str_id_wagon_hold ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2E0C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x2E0E */
extern int16_t ovl12_str_id_ship_hold;
#else
#define ovl12_str_id_ship_hold ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2E0E))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t ovl12_game_flags;
#else
#define ovl12_game_flags (game_options_low)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern int16_t ovl12_ai_debug_show_all;
#else
#define ovl12_ai_debug_show_all ((*(int16_t *)(void *)&debug_reveal))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern int16_t current_colony_offset;
#else
#define current_colony_offset (CASM_DS_U16(0x8542))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D4A */
extern int16_t current_tribe_offset;
#else
#define current_tribe_offset (CASM_DS_U16(0x8D4A))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D4C */
extern int16_t ovl12_current_tribe_index;
#else
#define ovl12_current_tribe_index ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8D4C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x932E */
extern int16_t ovl12_menu_str_establish_mission;
#else
#define ovl12_menu_str_establish_mission ((((casm_u_i16 *)(void *)(g_dos_ds + 0x932E))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9330 */
extern int16_t ovl12_menu_str_denounce_mission;
#else
#define ovl12_menu_str_denounce_mission ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9330))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9332 */
extern int16_t ovl12_menu_str_live_among;
#else
#define ovl12_menu_str_live_among ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9332))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9334 */
extern int16_t ovl12_menu_str_speak_chief;
#else
#define ovl12_menu_str_speak_chief ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9334))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x933A */
extern int16_t ovl12_menu_str_attack;
#else
#define ovl12_menu_str_attack ((((casm_u_i16 *)(void *)(g_dos_ds + 0x933A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x933C */
extern int16_t ovl12_menu_str_cancel;
#else
#define ovl12_menu_str_cancel ((((casm_u_i16 *)(void *)(g_dos_ds + 0x933C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E58 */
extern int16_t trade_food_demand;
#else
#define trade_food_demand ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E58))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E78 */
extern int16_t trade_food_supply;
#else
#define trade_food_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E78))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E80 */
extern int16_t trade_furs_supply;
#else
#define trade_furs_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E80))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E86 */
extern int16_t trade_silver_supply;
#else
#define trade_silver_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E86))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E88 */
extern int16_t trade_horses_supply;
#else
#define trade_horses_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E88))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E8A */
extern int16_t trade_rum_supply;
#else
#define trade_rum_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E8A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E92 */
extern int16_t trade_goods_supply;
#else
#define trade_goods_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E92))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E96 */
extern int16_t trade_muskets_supply;
#else
#define trade_muskets_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E96))->v))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C22 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_remove_village_via_thunk(int16_t tribe_index);
#else
#define ovl12_remove_village_via_thunk ovl_12_thunk_1248
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C2C seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_update_native_grudges_via_thunk(int16_t native_nation_index);
#else
#define ovl12_update_native_grudges_via_thunk ovl_12_thunk_23B0
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C31 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_move_native_unit_via_thunk(int16_t unit_index);
#else
#define ovl12_move_native_unit_via_thunk ovl_12_thunk_23BC
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C3B seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern int16_t ovl12_process_native_unit_turn_via_thunk(int16_t unit_index);
#else
#define ovl12_process_native_unit_turn_via_thunk ovl_12_thunk_23D4
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C54 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern int16_t ovl12_village_population_limit_via_thunk(int16_t tribe_index);
#else
#define ovl12_village_population_limit_via_thunk ovl_12_thunk_2410
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C5E seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern int16_t ovl12_handle_native_training_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation, int16_t query_only);
#else
#define ovl12_handle_native_training_via_thunk ovl_12_thunk_2428
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C63 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_evaluate_native_trade_via_thunk(void);
#else
#define ovl12_evaluate_native_trade_via_thunk ovl_12_thunk_2434
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C68 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_trade_with_village_via_thunk(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_trade_with_village_via_thunk ovl_12_thunk_244C
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C40 seg=0x0000 cc=far-caller note="Same-module call to ovl12_spawn_village_units trampoline." */
extern void ovl12_spawn_village_units_via_thunk(int16_t village_index);
#else
#define ovl12_spawn_village_units_via_thunk ovl_12_thunk_23E0
#endif

/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void ovl12_debug_log_1(uint16_t fmt);

/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void ovl12_debug_log_2(uint16_t fmt, int16_t a);

/* @casm-stub addr=0x0D1D:0x0712 cc=far-caller */
extern void ovl12_debug_log_4(uint16_t fmt, int16_t a, int16_t b, int16_t c);

#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ovl12_rng_seed_word;
#else
#define ovl12_rng_seed_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x084C */
extern uint8_t ovl12_native_banner_colors[];
#else
#define ovl12_native_banner_colors (((uint8_t *)(void *)(g_dos_ds + 0x084C)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x14F6 */
extern uint8_t ds_14f6_str[];
#else
#define ds_14f6_str (((uint8_t *)(void *)(g_dos_ds + 0x14F6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9622 */
extern uint8_t ovl12_native_population[];
#else
#define ovl12_native_population (((uint8_t *)(void *)(g_dos_ds + 0x9622)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t unit_aux_16_by_offset[];
#else
#define unit_aux_16_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t ovl12_active_native_nation_plus4;
#else
#define ovl12_active_native_nation_plus4 (active_nation)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E84 */
extern int16_t trade_ore_supply;
#else
#define trade_ore_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E84))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E8C */
extern int16_t trade_cigars_supply;
#else
#define trade_cigars_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E8C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E8E */
extern int16_t trade_cloth_supply;
#else
#define trade_cloth_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E8E))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E90 */
extern int16_t trade_coats_supply;
#else
#define trade_coats_supply ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E90))->v))
#endif

/* @casm-stub addr=0x181F:0x0740 cc=far-caller note="screen_ptr_b with its DX:AX far pointer return typed explicitly." */
extern uint8_t far *ovl12_tile_layer_ptr(int16_t tile_x, int16_t tile_y);

#ifdef __CASM__
/* @casm-mem addr=0x54EC note="Raw byte view of the 18-byte Tribe records." */
extern uint8_t village_record_bytes[];
#else
#define village_record_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Tribe)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3147 note="Unit.owner, addressed by 28-byte unit offset." */
extern uint8_t unit_owner_by_offset[];
#else
#define unit_owner_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314A note="Unit.home_village, addressed by 28-byte unit offset." */
extern uint8_t unit_home_village_by_offset[];
#else
#define unit_home_village_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x962A note="Village count by native nation index." */
extern uint8_t nation_village_count_by_offset[];
#else
#define nation_village_count_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x962A)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5AD9 note="Native nation flags, offset by the original 78-byte row stride." */
extern uint8_t native_nation_flags[];
#else
#define native_nation_flags (((uint8_t *)(void *)(((uint8_t *)(void *)NativeNation) + 0x3)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x0070 note="Relative byte field of the current colony pointer and work-tile index." */
extern int8_t colony_work_tile_flags_at_offset[];
#else
#define colony_work_tile_flags_at_offset (((int8_t *)(void *)(g_dos_ds + 0x0070)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern int32_t mission_display_year;
#else
#define mission_display_year ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif

/* Signed word displacements for DS:97F8, DS:838C, and DS:9800, respectively. */
enum Ovl12MissionPaletteDisplacement {
  MISSION_NATION_PALETTE_WORD = -13316,
  MISSION_FALLBACK_PALETTE_WORD = -15930,
  MISSION_SEASON_PALETTE_WORD = -13312
};

#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t ovl12_unit_x_bytes[];
#else
#define ovl12_unit_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t ovl12_unit_y_bytes[];
#else
#define ovl12_unit_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x95B2 */
extern uint8_t ovl12_region_attack_bytes[];
#else
#define ovl12_region_attack_bytes (((uint8_t *)(void *)(g_dos_ds + 0x95B2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern uint8_t ovl12_nation_attack_bytes[];
#else
#define ovl12_nation_attack_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_total_attack_words))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x91CC */
extern uint8_t ovl12_region_defense_bytes[];
#else
#define ovl12_region_defense_bytes (((uint8_t *)(void *)(g_dos_ds + 0x91CC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9184 */
extern uint8_t ovl12_nation_defense_bytes[];
#else
#define ovl12_nation_defense_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9184)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ovl12_player_control_bytes[];
#else
#define ovl12_player_control_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8394 */
extern uint8_t ovl12_difficulty_title_bytes[];
#else
#define ovl12_difficulty_title_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8394)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern uint8_t ovl12_cargo_name_bytes[];
#else
#define ovl12_cargo_name_bytes (((uint8_t *)(void *)(g_dos_ds + 0x97C0)))
#endif

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
#define TRIBE_STATE_FLAG_VISITED 0x80U
#ifndef __CASM__
int8_t col_patch_village_skill[72];
int8_t col_patch_village_wants[72];
uint16_t col_patch_village_xy[72];
static uint8_t col_patch_village_init = 0;

void col_patch_record_village_visit(int16_t village_idx, int16_t skill, int16_t wants) {
  int i;
  if (!col_patch_village_init) {
    for (i = 0; i < 72; ++i) {
      col_patch_village_skill[i] = -1;
      col_patch_village_wants[i] = -1;
      col_patch_village_xy[i] = 0xFFFFU;
    }
    col_patch_village_init = 1;
  }
  if (village_idx < 0 || village_idx >= 72) return;
  Tribe[village_idx].state |= TRIBE_STATE_FLAG_VISITED;
  {
    uint16_t xy = (uint16_t)(((uint16_t)Tribe[village_idx].x << 8) | (uint16_t)Tribe[village_idx].y);
    if (col_patch_village_xy[village_idx] != xy) {
      col_patch_village_xy[village_idx] = xy;
      col_patch_village_skill[village_idx] = -1;
      col_patch_village_wants[village_idx] = -1;
    }
  }
  if (skill >= 0 && skill < 32) col_patch_village_skill[village_idx] = (int8_t)skill;
  if (wants >= 0 && wants < 16) col_patch_village_wants[village_idx] = (int8_t)wants;
}
#endif
#endif

/* ovl_12_thunk_2410: ; resident image 0x1A600; target 0000:0000 */

/* Calculate the population ceiling from native technology and capital status. */
/* @casm-func addr=0x0000 seg=0x0000 size=56 cc=far-caller save-regs=si locals="int16_t population_limit, int16_t reserved_frame_word" */
int16_t ovl12_village_population_limit(int16_t tribe_index) {
  int16_t population_limit;
  int16_t reserved_frame_word;
  /* @casm loc=bx */ int16_t village_offset;
  /* @casm loc=ax */ int16_t nation_index;
  /* @casm loc=si */ int16_t row_offset;
  /* @casm loc=ax */ int16_t base_population;
  /* @casm loc=cx */ int16_t bonus;
  village_offset = tribe_index * TRIBE_STRIDE;
  nation_index = village_nation_bytes[village_offset];
  nation_index -= 4;
  row_offset = nation_index * TRIBE_GROUP_STRIDE;
  base_population = colony_ship_type[row_offset];
  bonus = base_population;
  base_population <<= 1;
  base_population += 3;
  population_limit = base_population;
  if ((village_state_bytes[village_offset] & TRIBE_STATE_FLAG_CAPITAL) == 0) goto done;
  bonus += base_population;
  /* @casm form=inc */ ++bonus;
  population_limit = bonus;
done:
  return population_limit;
}
/* ovl_12_thunk_2440: ; resident image 0x1A630; target 0000:0038 */

/* Create a village record, initialize trade history and mark the map tile. */
/* @casm-func addr=0x0038 seg=0x0000 size=167 cc=far-caller locals="int16_t tribe_index, int16_t reserved_04, int16_t reserved_06" */
int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y) {
  /* @casm frame=enter save=none ret=leave */
  int16_t tribe_index;
  int16_t reserved_04;
  int16_t reserved_06;
  /* @casm loc=ax */ int16_t value;
  tribe_index = -1;
  /* @casm branch=near */ if ((int16_t)tribe_count >= 84) goto done;
  {
    /* @casm loc=al */ uint8_t record_byte;
    /* @casm loc=bx */ struct Tribe *village;
    value = tribe_count;
    /* @casm form=inc */ ++tribe_count;
    tribe_index = value;
    set_colony_by_route(value);
    value = nation;
    value -= 4;
    colony_set_current(value);
    record_byte = (uint8_t)nation;
    village = current_tribe;
    village->nation = record_byte;
    record_byte = (uint8_t)tile_x;
    village->x = record_byte;
    record_byte = (uint8_t)tile_y;
    village->y = record_byte;
    value = (ovl12_village_population_limit_via_thunk(tribe_index));
    village = current_tribe;
    village->population = (uint8_t)value;
    village = current_tribe;
    village->mission = (int8_t)VILLAGE_MISSION_NONE;
    /* The byte after mission is still unidentified. */
    ((uint8_t *)village)[6] = 0;
  }
  {
    /* @casm wide=dx:ax */ uint8_t far *tile;
    tile = ovl12_tile_layer_ptr(tile_x, tile_y);
    *tile |= 2;
  }
  set_tile_visitor_nibble(tile_x, tile_y, nation);
  {
    /* @casm loc=bx */ int16_t village_offset;
    /* @casm loc=al */ uint8_t unset;
    village_offset = tribe_index * TRIBE_STRIDE;
    village_record_bytes[village_offset + 3] = 0;
    unset = 0xff;
    /* Reset the village trade history; byte 7 remains unidentified. */
    village_record_bytes[village_offset + 7] = unset;
    village_record_bytes[village_offset + 8] = unset;
    village_record_bytes[village_offset + 9] = unset;
  }
done:
  return tribe_index;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_1248: ; resident image 0x19438; target 0000:00E0 */

/* Remove a village and its native units; compact the remaining village records. */
/* @casm-func addr=0x00E0 seg=0x0000 size=258 cc=far-caller save-regs=di,si locals="int16_t record_index" */
void ovl12_remove_village(int16_t tribe_index) {
  int16_t record_index;
  set_colony_by_route(tribe_index);
  (set_map_layer_bit(
      Tribe[tribe_index].x,
      (/* @casm form=cache-index */ Tribe[tribe_index]).y,
      2,
      0));
  {
    /* @casm loc=ax */ int16_t snapshot_unit_count = unit_count;
    /* @casm form=dec */ --snapshot_unit_count;
    record_index = snapshot_unit_count;
    goto check_unit_index;
  }
adjust_unit_home:
  {
    /* @casm loc=al */ int8_t village_index = (int8_t)tribe_index;
    /* @casm loc=bx */ int16_t unit_record_offset = record_index * UNIT_STRIDE;
    /* @casm form=dir-rm */ if ((int8_t)unit_home_village_by_offset[(uint16_t)unit_record_offset] <= village_index) goto previous_unit;
    /* @casm form=dec */ --unit_home_village_by_offset[(uint16_t)unit_record_offset];
  }
previous_unit:
  /* @casm form=dec */ --record_index;
check_unit_index:
  if (record_index < 0) goto compact_village_records;
  {
    /* @casm loc=bx */ int16_t unit_record_offset = record_index * UNIT_STRIDE;
    /* @casm loc=al */ uint8_t field_owner = unit_owner_by_offset[(uint16_t)unit_record_offset];
    field_owner &= NATION_INDEX_MASK;
    if (field_owner < EUROPEAN_NATION_COUNT) goto previous_unit;
    field_owner = (uint8_t)tribe_index;
    /* @casm form=dir-rm */ if (unit_home_village_by_offset[(uint16_t)unit_record_offset] != field_owner) goto adjust_unit_home;
  }
  remove_unit(record_index);
  goto previous_unit;
compact_village_records:
  {
    /* @casm loc=ax */ int16_t snapshot_tribe_index = tribe_index;
    record_index = snapshot_tribe_index;
    goto check_village_compaction;
  }
shift_village_record:
  {
    /* @casm loc=bx */ int16_t village_record_offset = record_index * TRIBE_STRIDE;
    /* @casm loc=di form=lea */ uint16_t dst_off = (uint16_t)(village_record_offset + 0x54ec);
    /* @casm loc=si form=lea */ uint16_t src_off = (uint16_t)(village_record_offset + 0x54fe);
    /* @casm loc=ax */ uint16_t ds_seg = dos_get_ds();
    dos_set_es(ds_seg);
    /* @casm seg=reuse form=no-cld */ casm_memcpy_words(casm_ds_u16_ptr((uint16_t)(dst_off)), casm_ds_u16_ptr((uint16_t)(src_off)), 9);
  }
  /* @casm form=inc */ ++record_index;
check_village_compaction:
  {
    /* @casm loc=ax */ int16_t snapshot_tribe_count = tribe_count;
    /* @casm form=dec */ --snapshot_tribe_count;
    if (snapshot_tribe_count > record_index) goto shift_village_record;
  }
  /* @casm form=dec */ --tribe_count;
  {
    /* @casm loc=bx */ int16_t snapshot_current_colony_id = current_colony_id;
    /* @casm form=dec */ --nation_village_count_by_offset[(uint16_t)snapshot_current_colony_id];
    /* @casm flags=reuse */ if (nation_village_count_by_offset[(uint16_t)snapshot_current_colony_id] == 0) goto mark_nation_eliminated;
    {
      /* @casm loc=si */ uint8_t *row_ptr = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm loc=ax */ int16_t work_value = (int8_t)row_ptr[8];
      /* @casm loc=cx */ int16_t denom = -1;
      /* @casm loc=dx */ uint16_t rem = nation_village_count_by_offset[(uint16_t)snapshot_current_colony_id];
      denom -= (int16_t)rem;
      work_value = work_value / denom;
      {
        /* @casm loc=al */ uint8_t delta = (uint8_t)work_value;
        row_ptr[8] += delta;
      }
      work_value = *(int16_t *)&row_ptr[10];
      work_value = work_value / denom;
      *(int16_t *)&row_ptr[10] += work_value;
    }
    /* @casm pad=nop */ return;
  }
mark_nation_eliminated:
  {
    /* @casm loc=bx */ uint8_t *row_ptr = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    row_ptr[3] |= 0x80;
  }
  {
    /* @casm loc=ax */ int16_t call_result = get_type_value_b_cached(current_colony_id_plus4);
    draw_related_18628(0, call_result);
    turn_overlay_status_text(0x14d4, 3);
  }
  return;
}
/* ovl_12_thunk_1442: ; resident image 0x19632; target 0000:01E2 */

/* Remove every village belonging to the specified native nation. */
/* @casm-func addr=0x01E2 seg=0x0000 size=56 cc=far-caller locals="int16_t tribe_index, int16_t village_nation" */
void ovl12_remove_nation_villages(int16_t native_nation_index) {
  /* @casm frame=enter save=none ret=leave */
  int16_t tribe_index;
  int16_t village_nation;
  /* @casm loc=ax */ int16_t nation_value;
  /* @casm loc=ax */ int16_t cursor;
  nation_value = native_nation_index;
  nation_value += 4;
  village_nation = nation_value;
  cursor = tribe_count;
  /* @casm form=dec */ --cursor;
  tribe_index = cursor;
  goto check_village;
next_village:
  {
      /* @casm loc=al */ uint8_t owner = (uint8_t)village_nation;
      /* @casm form=dir-rm */ if (Tribe[tribe_index].nation != owner) goto advance;
      (ovl12_remove_village_via_thunk(tribe_index));
  }
advance:
  /* @casm form=dec */ --tribe_index;
check_village:
  if (tribe_index >= 0) goto next_village;
  return;
}
/* @casm-stub addr=0x181F:0x0754 cc=far-caller note="screen_read_b with its full AX word result." */
extern int16_t ovl12_turn_screen_read_b_word(int16_t tile_x, int16_t tile_y);
#ifdef __CASM__
/* @casm-mem addr=0x54ED note="Tribe.y, addressed by the original 18-byte record offset." */
extern uint8_t ovl12_turn_tribe_y_bytes[];
#else
#define ovl12_turn_tribe_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 note="Colony.x, addressed by the original 202-byte record offset." */
extern uint8_t ovl12_turn_colony_x_bytes[];
#else
#define ovl12_turn_colony_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D47 note="Colony.y, addressed by the original 202-byte record offset." */
extern uint8_t ovl12_turn_colony_y_bytes[];
#else
#define ovl12_turn_colony_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D60 note="Colony.nation, addressed by the original 202-byte record offset." */
extern uint8_t ovl12_turn_colony_nation_bytes[];
#else
#define ovl12_turn_colony_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D65 note="Colony.population, addressed by the original 202-byte record offset." */
extern int8_t ovl12_turn_colony_population_bytes[];
#else
#define ovl12_turn_colony_population_bytes (((int8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54F6 note="Tribe per-European-nation alarm words (Tribe+0x0A), indexed by (tribe*9+nation)*2." */
extern int16_t ovl12_tribe_alarm_words[];
#else
#define ovl12_tribe_alarm_words (((int16_t *)(void *)(((uint8_t *)(void *)Tribe) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3156 note="Unit.native_turn_stamp, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_turn_stamp_bytes[];
#else
#define ovl12_unit_turn_stamp_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315C note="Unit.next_unit_idx, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_next_bytes[];
#else
#define ovl12_unit_next_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315E note="Unit.prev_unit_idx, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_prev_bytes[];
#else
#define ovl12_unit_prev_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314F note="Unit byte +0x0B: native unit facing direction (0..7)." */
extern int8_t ovl12_unit_dir_bytes[];
#else
#define ovl12_unit_dir_bytes (((int8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C note="Unit.order, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_order_bytes[];
#else
#define ovl12_unit_order_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3148 note="Unit.flags, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_flags_bytes[];
#else
#define ovl12_unit_flags_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D note="Unit.goto_x, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_goto_x_bytes[];
#else
#define ovl12_unit_goto_x_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E note="Unit.goto_y, addressed by the original 28-byte record offset." */
extern uint8_t ovl12_unit_goto_y_bytes[];
#else
#define ovl12_unit_goto_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 note="Per-nation byte table indexed by Colony.nation; high bits scale the raid distance." */
extern uint8_t ovl12_nation_9410_bytes[];
#else
#define ovl12_nation_9410_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F77 note="Terrain attribute byte, 16-byte rows indexed by terrain type." */
extern uint8_t ovl12_terrain_defense_bytes[];
#else
#define ovl12_terrain_defense_bytes (((uint8_t *)(void *)(g_dos_ds + 0x2F77)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4E note="Near pointer to the current native nation row." */
extern int8_t *ovl12_8d4e_ptr;
#else
#define ovl12_8d4e_ptr (((int8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4E))))
#endif
/* ovl_12_thunk_23D4: ; resident image 0x1A5C4; target 0000:021A */

/* Score the native unit’s possible moves, upgrades, raids and attacks.
 * The original routine shares frame slots across several decision phases. */
/* @casm-func addr=0x021A seg=0x0000 size=4835 cc=far-caller save-regs=si locals="int16_t step_target_x, int16_t reserved_frame_04, int16_t tile_visitor, int16_t reserved_frame_08, int16_t target_x, int16_t reserved_frame_0c, int16_t adjacent_nation, int16_t step_target_y, int16_t can_upgrade_at_village, int16_t is_locally_hostile, int16_t distance_penalty, int16_t target_y, int16_t reserved_frame_1a, int16_t adj_threat_present, int16_t reserved_frame_1e, int16_t attack_allowed, int16_t reserved_frame_22, int16_t score, uint8_t cur_region, int16_t adjacent_score, int16_t cur_tile_road_flags, int16_t tile_unit_index, int16_t colony_distance, int16_t combat_units, int16_t move_flags, int16_t dir, int16_t dist_to_home, int16_t saved_unit_or_colony, int16_t attack_priority, int16_t target_unit, int16_t cur_tile_river_flag, int16_t tile_road_flags, int16_t native_nation, int16_t reserved_frame_44, int16_t colony_dist_to_home, int16_t best_dir, int16_t adjacent_dir, int16_t village_threat_nation, int16_t reserved_frame_4e, int16_t presence_or_combat_score, int16_t tile_has_resource, int16_t tile_river_flag, int16_t unit_x, int16_t adjacent_x, int16_t reserved_frame_5a, int16_t tile_tribe_owner, int16_t tile_unit_owner, int16_t nation_idx, int16_t relation_flags, int16_t unit_y, int16_t adjacent_y, int16_t adj_best_nation, int16_t saw_attack_candidate, int16_t defender_score, int16_t is_tribe_at_war, int16_t village_threat_count, int16_t saved_unit_index, int16_t foreign_owner, int16_t terrain_type, int16_t home_tribe, int16_t debug_draw, int16_t turn_metric, int16_t stack_unit_index, int16_t adjacent_tribe_owner, int16_t best_flags, int16_t unopposed_attack, int16_t any_hostile_count, int16_t local_alarm, int16_t attack_possible, int16_t tension_penalty, int16_t best_score, int16_t distance_from_home, int16_t nearest_colony, int16_t unit_nation, int16_t fallback_dir, int16_t adj_best_score, int16_t target_colony, int16_t tension_tier, int16_t tension, int16_t adj_threat_owner, int16_t saved_alarm_offset" */
int16_t ovl12_process_native_unit_turn(int16_t unit_index) {
  /* @casm loc=stack init=uninit */ int16_t step_target_x;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_04;
  /* @casm loc=stack init=uninit */ int16_t tile_visitor;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_08;
  /* @casm loc=stack init=uninit */ int16_t target_x;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_0c;
  /* @casm loc=stack init=uninit */ int16_t adjacent_nation;
  /* @casm loc=stack init=uninit */ int16_t step_target_y;
  /* @casm loc=stack init=uninit */ int16_t can_upgrade_at_village;
  /* @casm loc=stack init=uninit */ int16_t is_locally_hostile;
  /* @casm loc=stack init=uninit */ int16_t distance_penalty;
  /* @casm loc=stack init=uninit */ int16_t target_y;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_1a;
  /* @casm loc=stack init=uninit */ int16_t adj_threat_present;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_1e;
  /* @casm loc=stack init=uninit */ int16_t attack_allowed;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_22;
  /* @casm loc=stack init=uninit */ int16_t score;
  uint8_t cur_region;
  /* @casm loc=stack init=uninit */ int16_t adjacent_score;
  /* @casm loc=stack init=uninit */ int16_t cur_tile_road_flags;
  /* @casm loc=stack init=uninit */ int16_t tile_unit_index;
  /* @casm loc=stack init=uninit */ int16_t colony_distance;
  /* @casm loc=stack init=uninit */ int16_t combat_units;
  /* @casm loc=stack init=uninit */ int16_t move_flags;
  /* @casm loc=stack init=uninit */ int16_t dir;
  /* @casm loc=stack init=uninit */ int16_t dist_to_home;
  /* @casm loc=stack init=uninit */ int16_t saved_unit_or_colony;
  /* @casm loc=stack init=uninit */ int16_t attack_priority;
  /* @casm loc=stack init=uninit */ int16_t target_unit;
  /* @casm loc=stack init=uninit */ int16_t cur_tile_river_flag;
  /* @casm loc=stack init=uninit */ int16_t tile_road_flags;
  /* @casm loc=stack init=uninit */ int16_t native_nation;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_44;
  /* @casm loc=stack init=uninit */ int16_t colony_dist_to_home;
  /* @casm loc=stack init=uninit */ int16_t best_dir;
  /* @casm loc=stack init=uninit */ int16_t adjacent_dir;
  /* @casm loc=stack init=uninit */ int16_t village_threat_nation;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_4e;
  /* @casm loc=stack init=uninit */ int16_t presence_or_combat_score;
  /* @casm loc=stack init=uninit */ int16_t tile_has_resource;
  /* @casm loc=stack init=uninit */ int16_t tile_river_flag;
  /* @casm loc=stack init=uninit */ int16_t unit_x;
  /* @casm loc=stack init=uninit */ int16_t adjacent_x;
  /* @casm loc=stack init=uninit */ int16_t reserved_frame_5a;
  /* @casm loc=stack init=uninit */ int16_t tile_tribe_owner;
  /* @casm loc=stack init=uninit */ int16_t tile_unit_owner;
  /* @casm loc=stack init=uninit */ int16_t nation_idx;
  /* @casm loc=stack init=uninit */ int16_t relation_flags;
  /* @casm loc=stack init=uninit */ int16_t unit_y;
  /* @casm loc=stack init=uninit */ int16_t adjacent_y;
  /* @casm loc=stack init=uninit */ int16_t adj_best_nation;
  /* @casm loc=stack init=uninit */ int16_t saw_attack_candidate;
  /* @casm loc=stack init=uninit */ int16_t defender_score;
  /* @casm loc=stack init=uninit */ int16_t is_tribe_at_war;
  /* @casm loc=stack init=uninit */ int16_t village_threat_count;
  /* @casm loc=stack init=uninit */ int16_t saved_unit_index;
  /* @casm loc=stack init=uninit */ int16_t foreign_owner;
  /* @casm loc=stack init=uninit */ int16_t terrain_type;
  /* @casm loc=stack init=uninit */ int16_t home_tribe;
  /* @casm loc=stack init=uninit */ int16_t debug_draw;
  /* @casm loc=stack init=uninit */ int16_t turn_metric;
  /* @casm loc=stack init=uninit */ int16_t stack_unit_index;
  /* @casm loc=stack init=uninit */ int16_t adjacent_tribe_owner;
  /* @casm loc=stack init=uninit */ int16_t best_flags;
  /* @casm loc=stack init=uninit */ int16_t unopposed_attack;
  /* @casm loc=stack init=uninit */ int16_t any_hostile_count;
  /* @casm loc=stack init=uninit */ int16_t local_alarm;
  /* @casm loc=stack init=uninit */ int16_t attack_possible;
  /* @casm loc=stack init=uninit */ int16_t tension_penalty;
  /* @casm loc=stack init=uninit */ int16_t best_score;
  /* @casm loc=stack init=uninit */ int16_t distance_from_home;
  /* @casm loc=stack init=uninit */ int16_t nearest_colony;
  /* @casm loc=stack init=uninit */ int16_t unit_nation;
  /* @casm loc=stack init=uninit */ int16_t fallback_dir;
  /* @casm loc=stack init=uninit */ int16_t adj_best_score;
  /* @casm loc=stack init=uninit */ int16_t target_colony;
  /* @casm loc=stack init=uninit */ int16_t tension_tier;
  /* @casm loc=stack init=uninit */ int16_t tension;
  /* @casm loc=stack init=uninit */ int16_t adj_threat_owner;
  /* @casm loc=stack init=uninit */ int16_t saved_alarm_offset;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=cx */ int16_t other;
  /* @casm loc=bx */ int16_t off;
  /* @casm loc=si */ int16_t row;
  /* @casm loc=si */ struct Tribe *tribe_ptr;
  /* @casm loc=bx */ int8_t *nation_row;
  /* @casm form=sub-zero */ value = 0;
  best_flags = value;
  saw_attack_candidate = value;
  debug_draw = value;
  value = (int16_t)turn;
  other = -25;
  value = value / other;
  value += (int16_t)turn;
  turn_metric = value;
  off = unit_index * UNIT_STRIDE;
  value = ovl12_unit_x_bytes[off];
  unit_x = value;
  value = ovl12_unit_y_bytes[off];
  unit_y = value;
  value = unit_owner_by_offset[off];
  /* @casm form=imm16 */ value &= 15;
  unit_nation = value;
  /* @casm form=imm16 */ value -= 4;
  native_nation = value;
  colony_set_current(value);
  value = ovl12_turn_screen_read_b_word(unit_x, unit_y);
  /* @casm form=imm16 */ value &= 10;
  cur_tile_road_flags = value;
  value = screen_read_a(unit_x, unit_y);
  /* @casm form=imm16 */ value &= 64;
  cur_tile_river_flag = value;
  value = check_entity_at_or_adjacent(unit_x, unit_y, unit_nation);
  adj_threat_present = value;
  value = adjacent_owner;
  adj_threat_owner = value;
  best_dir = DIR_NONE;
  cur_region = screen_read_c_nibble(unit_x, unit_y);
  if ((ovl12_debug_flags & 2) == 0) goto redraw_debug_unit;
  if (ovl12_ai_debug_show_all != 0) goto reveal_debug_unit;
  if (display_lookup_primary_index >= EUROPEAN_NATION_COUNT) goto reveal_debug_unit;
  {
    /* @casm loc=ax */ uint16_t bits = screen_read_d(unit_x, unit_y);
    /* @casm loc=cl */ uint8_t shift = (uint8_t)display_lookup_primary_index;
    /* @casm loc=dx */ uint16_t mask = 16;
    mask <<= shift;
    if ((mask & bits) == 0) goto redraw_debug_unit;
  }
reveal_debug_unit:
  set_unit_field1_hi(unit_index, display_lookup_primary_index);
  debug_draw = 1;
redraw_debug_unit:
  if (debug_draw != 0) {
    call_draw_self_rect(unit_x, unit_y);
  }
  value = find_nearest_colony(unit_x, unit_y, -1, (uint16_t)cur_region);
  nearest_colony = value;
  value = nearest_colony_distance;
  off = unit_index * UNIT_STRIDE;
  value = (int8_t)unit_home_village_by_offset[off];
  home_tribe = value;
  /* @casm form=or */ if (value < 0) goto remove_orphaned_unit;
  if (value < (int16_t)tribe_count) goto select_home_village;
remove_orphaned_unit:
  remove_unit(unit_index);
  best_dir = -1;
  return best_dir;
select_home_village:
  set_colony_by_route(value);
  off = home_tribe * TRIBE_STRIDE;
  row = off;
  value = (/* @casm order=rtl */ weighted_distance_components(-((uint16_t)village_record_bytes[off] - unit_x), -((uint16_t)ovl12_turn_tribe_y_bytes[off] - unit_y)));
  distance_from_home = value;
  if (home_tribe < 0) goto measure_colony_distance;
  {
    /* @casm loc=al */ uint8_t terrain = screen_read_c_nibble(village_record_bytes[row], ovl12_turn_tribe_y_bytes[row]);
    if (terrain == cur_region) goto measure_colony_distance;
  }
  home_tribe = -1;
measure_colony_distance:
  colony_dist_to_home = -1;
  if (nearest_colony < 0) goto begin_village_threat_scan;
  value = (/* @casm order=rtl stage=after-push */ calc_weighted_distance_a(Colony[nearest_colony].x, (/* @casm form=cache-index */ Colony[nearest_colony]).y, current_tribe->x, current_tribe->y));
  colony_dist_to_home = value;
  {
    /* @casm loc=al */ int8_t pop = (/* @casm loc=si */ Colony[nearest_colony]).population;
    pop >>= 1;
    if (pop < (int8_t)2) {
      pop = 2;
    }
    if ((int16_t)pop >= colony_dist_to_home) goto begin_village_threat_scan;
  }
  colony_dist_to_home = -1;
/* Count European military threats in the home village’s eight neighboring tiles. */
begin_village_threat_scan:
  saved_unit_index = unit_index;
  village_threat_nation = -1;
  /* @casm form=sub-zero */ value = 0;
  village_threat_count = value;
  dir = value;
  /* @casm pad=nop */ goto scan_village_neighbor;
check_land_threat:
  if (/* @casm form=or */ check_tile_is_ocean(target_x, target_y) == 0) goto find_threatening_units;
next_village_neighbor:
  /* @casm form=inc */ ++dir;
scan_village_neighbor:
  /* @casm branch=near */ if (dir >= DIR_COUNT) goto finish_village_threat_scan;
  off = dir;
  value = y_offsets[off];
  tribe_ptr = current_tribe;
  other = tribe_ptr->y;
  value += other;
  {
    /* @casm loc=ax */ int16_t tile_x;
    /* Distinct C temporaries share AX; each is assigned only once. */
    /* @casm loc=ax */ int16_t x_offset;
    value = (/* @casm order=rtl */ read_visitor_nibble_hi(target_x = (tile_x = (x_offset = x_offsets[off]) + (other = tribe_ptr->x)), target_y = value));
  }
  tile_visitor = value;
  /* @casm form=or */ if (value < 0) goto next_village_neighbor;
  if (value < 4) goto check_land_threat;
  /* @casm pad=nop */ goto next_village_neighbor;
find_threatening_units:
  value = find_unit_at_tile(target_x, target_y);
  unit_index = value;
  /* @casm form=or */ if (value < 0) goto next_village_neighbor;
  combat_units = 0;
  /* @casm pad=nop */ goto check_threat_unit_list;
inspect_threat_unit:
  off = unit_index * UNIT_STRIDE;
  if (visit_unit_type_by_offset[off] < UNIT_TYPE_SHIP_MIN) goto check_threat_attack_strength;
  if (visit_unit_type_by_offset[off] <= UNIT_TYPE_SHIP_MAX) goto next_threat_unit;
check_threat_attack_strength:
  off = Unit[unit_index].type;
  /* @casm form=shift-add */ off *= 14;
  if (visit_unit_type_attack_by_offset[off] <= 1) goto next_threat_unit;
  /* @casm form=inc */ ++combat_units;
next_threat_unit:
  value = get_unit_next_link(unit_index);
  unit_index = value;
check_threat_unit_list:
  /* @casm form=or */ if (value >= 0) goto inspect_threat_unit;
  if (combat_units <= 0) goto accumulate_village_threat;
  value = find_colony_at_coords_validated(target_x, target_y);
  saved_unit_or_colony = value;
  /* @casm form=or */ if (value < 0) goto accumulate_village_threat;
  {
    /* @casm loc=al */ int8_t quarter = ovl12_turn_colony_population_bytes[(value * COLONY_STRIDE)];
    combat_units -= quarter >> 2;
  }
accumulate_village_threat:
  /* @casm branch=near */ if (combat_units <= 0) goto next_village_neighbor;
  village_threat_count += combat_units;
  village_threat_nation = tile_visitor;
  /* @casm branch=near pad=nop */ goto next_village_neighbor;
finish_village_threat_scan:
  unit_index = saved_unit_index;
  if (village_threat_count < 2) {
    village_threat_count = 0;
    village_threat_nation = -1;
  }
  /* @casm form=sub-zero */ value = 0;
  any_hostile_count = value;
  nation_idx = value;
  /* @casm pad=nop */ goto test_hostility_scan;
check_nation_hostility:
  if ((int16_t)get_2d_table_word(native_nation, nation_idx) >= 75) {
    /* @casm form=inc */ ++any_hostile_count;
    {
      /* @casm loc=cl */ uint8_t bit = (uint8_t)nation_idx;
      value = 1;
      value <<= bit;
    }
  }
  value = (int8_t)Unit[unit_index].colony_id;
  /* @casm form=shift-add */ off = value * 9;
  off += nation_idx;
  if (ovl12_tribe_alarm_words[off] >= 0x80) {
    /* @casm form=inc */ ++any_hostile_count;
    {
      /* @casm loc=cl */ uint8_t bit = (uint8_t)nation_idx;
      value = 1;
      value <<= bit;
    }
  }
  /* @casm form=inc */ ++nation_idx;
test_hostility_scan:
  if (nation_idx < EUROPEAN_NATION_COUNT) goto check_nation_hostility;
  best_score = -1;
  dir = 0;
  goto evaluate_candidate;
check_candidate_rumor:
  if (/* @casm form=or */ check_tile_has_rumor(target_x, target_y) == 0) goto inspect_candidate_tile;
next_candidate:
  /* @casm form=inc */ ++dir;
/* Evaluate each of the eight directions plus remaining on the current tile. */
evaluate_candidate:
  /* @casm branch=near */ if (dir >= 9) goto finish_candidate_scan;
  off = dir;
  value = y_offsets[off] + unit_y;
  target_y = value;
  score = 200;
  move_flags = 0;
  value = (/* @casm order=rtl */ get_terrain_type_ex(target_x = x_offsets[off] + unit_x, value));
  terrain_type = value;
  if (value == 0x19) goto next_candidate;
  if (value != 0x1a) goto check_candidate_rumor;
  goto next_candidate;
inspect_candidate_tile:
  if (terrain_type == 0x18) goto next_candidate;
  tile_visitor = read_visitor_nibble_hi(target_x, target_y);
  tile_unit_owner = get_colony_owner_at_tile(target_x, target_y);
  tile_tribe_owner = get_tribe_at_tile(target_x, target_y);
  value = ovl12_turn_screen_read_b_word(target_x, target_y);
  /* @casm form=imm16 */ value &= 10;
  tile_road_flags = value;
  value = screen_read_a(target_x, target_y);
  /* @casm form=imm16 */ value &= 64;
  tile_river_flag = value;
  value = get_tile_resource_type(target_x, target_y);
  /* @casm form=inc */ ++value;
  tile_has_resource = (value != 0) ? 1 : /* @casm form=sub-zero */ 0;
  if (tile_visitor < 0) goto clear_candidate_hostility;
  value = unit_nation;
  if (tile_visitor != value) goto evaluate_candidate_alarm;
clear_candidate_hostility:
  /* @casm form=sub-zero */ value = 0;
  is_tribe_at_war = value;
  is_locally_hostile = value;
  local_alarm = value;
  /* @casm pad=nop */ goto check_foreign_presence;
evaluate_candidate_alarm:
  move_flags |= 1;
  value = (int8_t)Unit[unit_index].colony_id;
  /* @casm form=shift-add */ off = value * 9;
  off += tile_visitor;
  value = ovl12_tribe_alarm_words[off];
  local_alarm = value;
  if (tile_visitor < EUROPEAN_NATION_COUNT) goto check_candidate_relations;
  is_tribe_at_war = 0;
  goto mark_war_flag;
check_candidate_relations:
  is_locally_hostile = (value >= 0x80) ? 1 : /* @casm form=sub-zero */ 0;
  value = ((int16_t)get_2d_table_word(current_colony_id, tile_visitor) >= 75) ? 1 : /* @casm form=sub-zero */ 0;
  is_tribe_at_war = value;
  /* @casm form=or */ if (value != 0) {
    is_locally_hostile = 1;
  }
  value = village_threat_nation;
  if (tile_visitor != value) goto mark_war_flag;
  is_locally_hostile = 1;
mark_war_flag:
  if (is_tribe_at_war != 0) {
    move_flags |= 4;
  }
  if (is_locally_hostile == 0) goto check_foreign_presence;
  move_flags |= 0x40;
check_foreign_presence:
  presence_or_combat_score = 0;
  if (tile_unit_owner < 0) goto consider_village_owner;
  value = tile_unit_owner;
  /* @casm pad=nop */ goto save_foreign_owner;
consider_village_owner:
  value = tile_tribe_owner;
save_foreign_owner:
  foreign_owner = value;
  if (value == unit_nation) {
    foreign_owner = -1;
  }
  if (foreign_owner >= 0) {
    move_flags |= 2;
    presence_or_combat_score = 1;
  }
  value = -1;
  adj_best_nation = value;
  adj_best_score = value;
  /* @casm branch=near */ if (presence_or_combat_score != 0) goto measure_candidate_home_distance;
  saved_unit_or_colony = unit_index;
  adjacent_dir = 0;
  goto scan_adjacent_tile;
score_adjacent_nation:
  value = get_2d_table_word(current_colony_id, adjacent_nation);
  value >>= 1;
  adjacent_score += value;
  value = adj_best_score;
  if (adjacent_score < value) goto next_adjacent_tile;
  adj_best_score = adjacent_score;
  adj_best_nation = adjacent_nation;
next_adjacent_tile:
  /* @casm form=inc */ ++adjacent_dir;
scan_adjacent_tile:
  /* @casm branch=near */ if (adjacent_dir >= DIR_COUNT) goto restore_scanning_unit;
  off = adjacent_dir;
  value = y_offsets[off] + target_y;
  adjacent_y = value;
  value = x_offsets[off] + target_x;
  adjacent_x = value;
  if (value != unit_x) goto inspect_adjacent_occupants;
  value = unit_y;
  if (adjacent_y == value) goto next_adjacent_tile;
inspect_adjacent_occupants:
  adjacent_score = 100;
  value = get_tribe_at_tile(adjacent_x, adjacent_y);
  adjacent_tribe_owner = value;
  adjacent_nation = value;
  /* @casm form=or */ if (value >= 0) goto check_adjacent_nation;
  value = find_unit_at_tile(adjacent_x, adjacent_y);
  unit_index = value;
  /* @casm form=or */ if (value < 0) goto next_adjacent_tile;
  off = value * UNIT_STRIDE;
  {
    /* @casm loc=al */ uint8_t owner = unit_owner_by_offset[off];
    owner &= NATION_INDEX_MASK;
    if (owner == (uint8_t)unit_nation) goto next_adjacent_tile;
  }
  if (Unit[unit_index].type != 12) goto next_adjacent_tile;
  value = Unit[unit_index].owner;
  /* @casm form=imm16 */ value &= 15;
  adjacent_nation = value;
  adjacent_score >>= 1;
check_adjacent_nation:
  /* @casm branch=near */ if (adjacent_nation < 0) goto next_adjacent_tile;
  /* @casm branch=near */ if (adjacent_nation < EUROPEAN_NATION_COUNT) goto score_adjacent_nation;
  /* @casm branch=near pad=nop */ goto next_adjacent_tile;
restore_scanning_unit:
  unit_index = saved_unit_or_colony;
measure_candidate_home_distance:
  dist_to_home = calc_weighted_distance_a(target_x, target_y, current_tribe->x, current_tribe->y);
  /* @casm branch=near */ if (adj_best_nation < 0) goto consider_colony_proximity;
  off = unit_index * UNIT_STRIDE;
  value = (int8_t)unit_home_village_by_offset[off];
  /* @casm form=shift-add */ row = value * 9;
  row += adj_best_nation;
  value = ovl12_tribe_alarm_words[row];
  local_alarm = value;
  saved_alarm_offset = off;
  is_locally_hostile = (value >= 0x80) ? 1 : /* @casm form=sub-zero */ 0;
  value = ((int16_t)get_2d_table_word(current_colony_id, adj_best_nation) >= 75) ? 1 : /* @casm form=sub-zero */ 0;
  is_tribe_at_war = value;
  if (is_locally_hostile != 0) goto score_adjacent_threat_age;
  /* @casm form=or */ if (value != 0) goto score_adjacent_threat_age;
  value = turn_metric;
  off = saved_alarm_offset;
  value -= *(int16_t *)&ovl12_unit_turn_stamp_bytes[off];
  other = dist_to_home;
  other <<= 1;
  other += 5;
  /* @casm branch=near */ if (value < other) goto next_candidate;
score_adjacent_threat_age:
  value = turn_metric;
  value -= Unit[unit_index].native_turn_stamp;
  value <<= 1;
  adj_best_score += value;
  score += adj_best_score;
  if (is_tribe_at_war != 0) goto consider_colony_proximity;
  move_flags |= 0x80;
consider_colony_proximity:
  if (presence_or_combat_score != 0) goto evaluate_foreign_target;
  if (adj_best_nation >= 0) goto evaluate_foreign_target;
  if (colony_dist_to_home < 0) goto evaluate_foreign_target;
  off = nearest_colony * COLONY_STRIDE;
  value = off;
  off = ovl12_turn_colony_nation_bytes[off];
  {
    /* @casm loc=cl */ uint8_t scaled = ovl12_nation_9410_bytes[off];
    scaled >>= 3;
    other = scaled;
  }
  {
    /* @casm loc=dx */ int16_t limit = colony_dist_to_home;
    limit <<= 1;
    other += limit;
    other += 5;
    limit = turn_metric;
    limit -= Unit[unit_index].native_turn_stamp;
    if (other > limit) goto evaluate_foreign_target;
  }
  off = value;
  {
    /* Separate C lvalues preserve the original CX arithmetic sequence. */
    /* @casm loc=cx */ int16_t delta_x;
    /* @casm loc=cx */ int16_t delta_y;
    /* @casm loc=cx */ int16_t difference_x;
    /* @casm loc=cx */ int16_t difference_y;
    /* @casm loc=cx */ int16_t colony_x;
    /* @casm loc=cx */ int16_t colony_y;
    value = (/* @casm order=rtl */ weighted_distance_components(delta_x = -(difference_x = (colony_x = ovl12_turn_colony_x_bytes[off]) - target_x), delta_y = -(difference_y = (colony_y = ovl12_turn_colony_y_bytes[off]) - target_y)));
  }
  colony_distance = value;
  if (value >= 12) goto evaluate_foreign_target;
  value -= 12;
  value = -value;
  other = value;
  value <<= 2;
  value += other;
  value <<= 1;
  score += value;
evaluate_foreign_target:
  /* @casm branch=near */ if (presence_or_combat_score == 0) goto check_village_upgrade;
  /* @casm branch=near */ if (tile_visitor >= EUROPEAN_NATION_COUNT) goto next_candidate;
  value = get_2d_table_word(native_nation, tile_visitor);
  tension = value;
  if (value > 100) {
    value = 100;
  }
  tension = value;
  if (tile_unit_owner >= 0) goto evaluate_target_defenders;
  /* @casm branch=near */ if (tile_tribe_owner < 0) goto penalize_nonattack_target;
evaluate_target_defenders:
  /* @casm form=sub-zero */ value = 0;
  attack_allowed = value;
  attack_priority = value;
  attack_possible = value;
  value = get_unit_type_capability(unit_index, 2);
  /* @casm form=dec */ --value;
  unopposed_attack = (value == 0) ? 1 : /* @casm form=sub-zero */ 0;
  /* @casm branch=near */ if (tile_unit_owner < 0) goto score_village_target;
  value = find_unit_at_tile(target_x, target_y);
  tile_unit_index = value;
  off = terrain_type;
  off <<= 4;
  value = ovl12_terrain_defense_bytes[off];
  value <<= 2;
  score += value;
  value = tile_unit_index;
  /* @casm pad=nop */ goto check_target_unit_chain;
case_10:
  if (unopposed_attack != 0) {
    score += 50;
    attack_allowed = 1;
  }
  attack_possible = 1;
  /* @casm branch=near pad=nop */ goto next_target_unit;
case_1:
  /* @casm branch=near */ if (dist_to_home > 1) goto next_target_unit;
  value = village_threat_count;
  /* @casm form=imm16 */ value += 5;
  value <<= 2;
  score += value;
  /* @casm branch=near */ goto next_target_unit;
case_11:
  score += 35;
  attack_priority = 1;
  /* @casm pad=nop */ goto check_unopposed_attack;
case_0:
  score += 5;
  goto check_unopposed_attack;
case_2:
  score += 10;
check_unopposed_attack:
  value = unopposed_attack;
save_attack_permission:
  attack_allowed = value;
  /* @casm branch=near */ goto next_target_unit;
case_5:
  score += 10;
  /* @casm pad=nop2 */ goto next_target_unit;
case_12:
  score += 2;
  if (Unit[stack_unit_index].holds_occupied != 0) {
    attack_priority = 1;
    move_flags |= 0x10;
    score += 8;
  }
  if (attack_priority != 0) goto check_isolated_target;
  if (random_in_range(50, 100) >= tension) goto next_target_unit;
check_isolated_target:
  off = stack_unit_index * UNIT_STRIDE;
  if (*(int16_t *)&ovl12_unit_next_bytes[off] >= 0) goto next_target_unit;
  if (*(int16_t *)&ovl12_unit_prev_bytes[off] >= 0) goto next_target_unit;
  score += 10;
  value = 1;
  attack_priority = value;
  goto save_attack_permission;
dispatch_target_type:
  /* @casm switch=dense form=switch-head pad=nop */
  switch (value) {
    case 0: goto case_0;
    case 1: goto case_1;
    case 2: goto case_2;
    case 4: goto case_1;
    case 5: goto case_5;
    case 10: goto case_10;
    case 11: goto case_11;
    case 12: goto case_12;
    default: goto next_target_unit;
  }
next_target_unit:
  value = get_unit_next_link(stack_unit_index);
check_target_unit_chain:
  stack_unit_index = value;
  /* @casm form=or */ if (value < 0) goto score_village_target;
  value = Unit[value].type;
  goto dispatch_target_type;
score_village_target:
  if (tile_tribe_owner < 0) goto check_attack_permission;
  if (tension >= TRIBE_RELATION_HOSTILE_THRESHOLD) {
    score += 20;
  }
  if (tension < 50) goto check_attack_permission;
  score += 10;
check_attack_permission:
  if (tension > 25) goto check_local_alarm_for_attack;
  if (is_locally_hostile != 0) goto check_local_alarm_for_attack;
  /* @casm branch=near */ if (attack_allowed == 0) goto next_candidate;
  /* @casm branch=near */ if (attack_possible == 0) goto next_candidate;
  if (/* @casm form=or */ random_in_range(0, 7) == 0) goto apply_tension_penalty;
  /* @casm branch=near pad=nop */ goto next_candidate;
check_local_alarm_for_attack:
  if (tile_tribe_owner >= 0) goto apply_tension_penalty;
  if (local_alarm < 32) goto apply_tension_penalty;
  is_locally_hostile = 1;
apply_tension_penalty:
  value = 50;
  value -= tension;
  tension_penalty = value;
  score -= value;
  value = get_percent_tier(tension);
  value -= 4;
  value = -value;
  tension_tier = value;
  if (tile_visitor >= EUROPEAN_NATION_COUNT) goto validate_attack_permission;
  off = tile_visitor * PLAYER_STRIDE;
  if (ovl12_player_control_bytes[off] != 0) goto validate_attack_permission;
  value = difficulty;
validate_attack_permission:
  if (attack_allowed != 0) goto mark_attack_candidate;
  /* @casm branch=near */ if (is_locally_hostile == 0) goto next_candidate;
mark_attack_candidate:
  move_flags |= 8;
  saw_attack_candidate = 1;
  /* @casm pad=nop */ goto check_village_upgrade;
penalize_nonattack_target:
  value = 50;
  value -= tension;
  tension_penalty = value;
  score -= value;
check_village_upgrade:
  can_upgrade_at_village = 0;
  value = tile_tribe_owner;
  if (unit_nation != value) goto score_candidate_occupancy;
  nation_row = ovl12_8d4e_ptr;
  if (nation_row[7] <= 0) goto check_horse_upgrade;
  off = unit_index * UNIT_STRIDE;
  if (visit_unit_type_by_offset[off] == 19) goto score_musket_upgrade;
  if (visit_unit_type_by_offset[off] != 21) goto check_horse_upgrade;
score_musket_upgrade:
  score += 20;
  can_upgrade_at_village = 1;
check_horse_upgrade:
  nation_row = ovl12_8d4e_ptr;
  if (((int16_t *)nation_row)[5] < 25) goto score_candidate_occupancy;
  if (get_unit_defense_rating(unit_index) > 3) goto score_candidate_occupancy;
  score += 20;
  can_upgrade_at_village = 1;
score_candidate_occupancy:
  if (dir == DIR_NONE) goto score_staying_put;
  if (tile_unit_owner < 0) goto score_travel_direction;
  value = tile_unit_owner;
  if (unit_nation != value) goto score_travel_direction;
  value = find_unit_at_tile(target_x, target_y);
  tile_unit_index = value;
  value = get_unit_next_link(value);
  /* @casm form=or */ if (value < 0) goto penalize_friendly_occupancy;
  /* @casm branch=near */ if (tile_tribe_owner < 0) goto next_candidate;
penalize_friendly_occupancy:
  score -= 40;
  goto score_travel_direction;
score_staying_put:
  value = get_unit_type_capability(unit_index, 2);
  /* @casm form=dec */ --value;
  value = -value;
  value = value * 40;
  score += value;
  if (saw_attack_candidate != 0) goto penalize_waiting;
  nation_row = ovl12_8d4e_ptr;
  value = (uint8_t)nation_row[2];
  /* @casm form=inc */ ++value;
  value <<= 2;
  if (/* @casm form=or */ (/* @casm order=rtl */ random_in_range(0, value)) != 0) goto score_travel_direction;
penalize_waiting:
  score -= 25;
score_travel_direction:
  /* @casm branch=near */ if (dir == DIR_NONE) goto score_stationary_candidate;
  value = (int8_t)ovl12_unit_dir_bytes[(unit_index * UNIT_STRIDE)];
  if (value != dir) goto score_adjacent_direction;
  score += 4;
  /* @casm pad=nop */ goto check_road_connection;
score_adjacent_direction:
  if (/* @casm form=or */ check_directions_adjacent(dir, (int8_t)ovl12_unit_dir_bytes[(unit_index * UNIT_STRIDE)]) == 0) goto score_reverse_direction;
  score += 3;
  /* @casm pad=nop */ goto check_road_connection;
score_reverse_direction:
  {
    /* @casm loc=al */ int8_t opposite = ovl12_unit_dir_bytes[(unit_index * UNIT_STRIDE)];
    opposite ^= 4;
    value = opposite;
  }
  if (value != dir) goto check_road_connection;
  score -= 6;
check_road_connection:
  /* @casm branch=near */ if (tile_road_flags == 0) goto check_river_connection;
  /* @casm branch=near */ if (cur_tile_road_flags == 0) goto check_river_connection;
add_road_river_bonus:
  score += 4;
score_home_distance:
  if (home_tribe < 0) goto inspect_adjacent_colony;
  off = home_tribe * TRIBE_STRIDE;
  value = (/* @casm order=rtl */ weighted_distance_components(-((uint16_t)village_record_bytes[off] - target_x), -((uint16_t)ovl12_turn_tribe_y_bytes[off] - target_y)));
  colony_distance = value;
  if (value <= 2) goto inspect_adjacent_colony;
  other = value;
  value <<= 1;
  value += other;
  distance_penalty = value;
  if (any_hostile_count != 0) {
    value >>= 1;
    distance_penalty = value;
  }
  if (/* @casm form=or */ unit_type_check_b(unit_index) != 0) {
    distance_penalty >>= 1;
  }
  if (/* @casm form=or */ unit_type_check_a(unit_index) != 0) {
    distance_penalty >>= 2;
  }
  score -= distance_penalty;
inspect_adjacent_colony:
  /* @casm branch=near */ if (/* @casm form=or */ find_adjacent_colony_owner(target_x, target_y, unit_nation) == 0) goto score_peaceful_exploration;
  /* @casm branch=near */ if (adjacent_owner >= 4) goto penalize_native_colony_neighbor;
  value = colony_flag_byte_get(unit_nation, adjacent_owner);
  relation_flags = value;
  if (((uint8_t)value & 0x20) == 0) {
    score += 50;
  }
  value = get_2d_table_word(native_nation, adjacent_owner);
  tension = value;
  /* @casm branch=near */ if (/* @casm form=or */ (int16_t)get_percent_tier(value) <= 0) goto score_peaceful_exploration;
  value = get_2d_table_word(native_nation, adjacent_owner);
  /* @casm form=imm16 */ value -= 50;
  value >>= 2;
  score += value;
  /* @casm branch=near */ goto score_peaceful_exploration;
check_river_connection:
  /* @casm branch=near */ if (((uint8_t)dir & 1) != 0) goto score_home_distance;
  /* @casm branch=near */ if (tile_river_flag == 0) goto score_home_distance;
  /* @casm branch=near */ if (cur_tile_river_flag == 0) goto score_home_distance;
  goto add_road_river_bonus;
score_stationary_candidate:
  if (any_hostile_count != 0) goto check_hostile_stationary_threat;
  if (adj_threat_present == 0) goto check_stationary_upgrade;
  /* @casm branch=near */ if (adj_threat_owner >= EUROPEAN_NATION_COUNT) goto score_home_distance;
  value = get_2d_table_word(native_nation, adj_threat_owner);
  tension = value;
  /* @casm branch=near */ if (/* @casm form=or */ (int16_t)get_percent_tier(value) <= 0) goto score_home_distance;
  value = tension;
  /* @casm form=imm16 */ value -= 50;
  value >>= 1;
  /* @casm form=imm16 */ value += 8;
apply_stationary_score:
  score += value;
  /* @casm branch=near */ goto score_home_distance;
check_stationary_upgrade:
  /* @casm branch=near */ if (can_upgrade_at_village == 0) goto next_candidate;
  /* @casm branch=near */ goto score_home_distance;
check_hostile_stationary_threat:
  /* @casm branch=near */ if (adj_threat_present == 0) goto score_home_distance;
  if (adj_threat_owner >= EUROPEAN_NATION_COUNT) goto evaluate_adjacent_threat_tension;
  if ((int16_t)get_2d_table_word(native_nation, adj_threat_owner) < 95) goto evaluate_adjacent_threat_tension;
  score += 16;
  /* @casm branch=near pad=nop */ goto score_home_distance;
evaluate_adjacent_threat_tension:
  /* @casm branch=near */ if (adj_threat_owner >= EUROPEAN_NATION_COUNT) goto score_home_distance;
  value = get_2d_table_word(native_nation, adj_threat_owner);
  tension = value;
  /* @casm branch=near */ if (/* @casm form=or */ (int16_t)get_percent_tier(value) <= 0) goto score_home_distance;
  value = tension;
  /* @casm form=imm16 */ value -= 50;
  value >>= 1;
  /* @casm form=imm16 */ value += 5;
  /* @casm pad=nop */ goto apply_stationary_score;
penalize_native_colony_neighbor:
  score -= 25;
score_peaceful_exploration:
  /* @casm branch=near */ if (any_hostile_count != 0) goto check_wartime_exploration;
  if (tile_visitor < 0) {
    score += 5;
  }
  /* @casm branch=near */ if (nearest_colony < 0) goto finalize_candidate_score;
  /* @casm branch=near */ if (screen_read_c_nibble(target_x, target_y) != cur_region) goto finalize_candidate_score;
  off = nearest_colony * COLONY_STRIDE;
  row = off;
  value = (/* @casm order=rtl stage=after-push */ weighted_distance_components(-((uint16_t)ovl12_turn_colony_x_bytes[off] - target_x), -((uint16_t)ovl12_turn_colony_y_bytes[off] - target_y)));
  colony_distance = value;
  value = get_2d_table_word(native_nation, ovl12_turn_colony_nation_bytes[row]);
  tension = value;
  /* @casm branch=near */ if (colony_distance >= 12) goto finalize_candidate_score;
  value = get_percent_tier(value);
  /* @casm form=inc */ ++value;
  /* @casm branch=near */ if (value < 1) goto apply_minimum_raid_score;
score_tension_tier:
  value = get_percent_tier(tension);
  /* @casm form=inc */ ++value;
apply_colony_distance_bonus:
  other = 12;
  other -= colony_distance;
  value = value * other;
  value >>= 2;
  score += value;
  /* @casm branch=near */ goto finalize_candidate_score;
check_wartime_exploration:
  if (is_locally_hostile != 0) goto score_hostile_resource;
  /* @casm branch=near */ if (is_tribe_at_war == 0) goto reject_friendly_village_target;
score_hostile_resource:
  score += 5;
  if (tile_has_resource != 0) {
    score += 10;
  }
  value = find_colony_at_coords_validated(target_x, target_y);
  target_colony = value;
  /* @casm form=or */ if (value < 0) goto assess_target_units;
  select_colony(value);
  score += 500;
  /* @casm branch=near */ goto assess_nearest_colony;
assess_target_units:
  /* @casm branch=near */ if (tile_unit_owner < 0) goto assess_nearest_colony;
  value = (/* @casm order=rtl */ ovl_16_thunk_2458__far_1A1F_0458(find_unit_at_tile(target_x, target_y), unit_nation));
  target_unit = value;
  value = calc_unit_firepower(unit_index, 1);
  other = value;
  value <<= 1;
  value += other;
  value >>= 1;
  presence_or_combat_score = value;
  value = calc_ai_combat_score(target_unit, unit_index);
  defender_score = value;
  if (Unit[target_unit].type == 11) {
    defender_score >>= 3;
  }
  saved_unit_index = unit_index;
  value = find_unit_list_tail(target_unit);
  goto check_defender_chain;
defender_strong:
  score += 16;
  goto next_defender;
defender_medium:
  score += 8;
  goto next_defender;
defender_colonist:
  score += 4;
  goto next_defender;
defender_scout:
  /* @casm form=dec */ --score;
  /* @casm pad=nop */ goto next_defender;
defender_pioneer:
  score -= 2;
  goto next_defender;
dispatch_defender_type:
  /* @casm switch=dense form=switch-head pad=nop */
  switch (value) {
    case 0: goto defender_colonist;
    case 1: goto defender_pioneer;
    case 2: goto defender_medium;
    case 3: goto defender_medium;
    case 4: goto defender_scout;
    case 5: goto defender_medium;
    case 10: goto defender_strong;
    case 11: goto defender_strong;
    case 12: goto defender_strong;
    default: goto next_defender;
  }
next_defender:
  value = get_unit_next_link(unit_index);
check_defender_chain:
  unit_index = value;
  /* @casm form=or */ if (value < 0) goto compare_combat_scores;
  value = Unit[value].type;
  goto dispatch_defender_type;
compare_combat_scores:
  unit_index = saved_unit_index;
  value = presence_or_combat_score;
  if (defender_score <= value) {
    value -= defender_score;
    /* @casm form=imm16 */ value += 30;
  } else {
    value -= defender_score;
    value <<= 1;
  }
  score += value;
  goto assess_nearest_colony;
reject_friendly_village_target:
  /* @casm branch=near */ if (tile_tribe_owner >= 0) goto next_candidate;
assess_nearest_colony:
  /* @casm branch=near */ if (nearest_colony < 0) goto finalize_candidate_score;
  off = nearest_colony * COLONY_STRIDE;
  row = off;
  value = (/* @casm order=rtl stage=after-push */ weighted_distance_components(-((uint16_t)ovl12_turn_colony_x_bytes[off] - target_x), -((uint16_t)ovl12_turn_colony_y_bytes[off] - target_y)));
  colony_distance = value;
  if (screen_read_c_nibble(target_x, target_y) != cur_region) goto finalize_candidate_score;

  value = colony_flag_byte_get(unit_nation, ovl12_turn_colony_nation_bytes[row]);
  relation_flags = value;
  if ((int16_t)get_2d_table_word(native_nation, ovl12_turn_colony_nation_bytes[row]) >= 75) goto check_raid_permission;
  value = get_2d_table_word(native_nation, ovl12_turn_colony_nation_bytes[row]);
  tension = value;
  if (colony_distance >= 12) goto finalize_candidate_score;
  value = get_percent_tier(value);
  /* @casm form=inc */ ++value;
  /* @casm branch=near */ if (value >= 1) goto score_tension_tier;
apply_minimum_raid_score:
  value = 1;
  /* @casm branch=near */ goto apply_colony_distance_bonus;
check_raid_permission:
  if (((uint8_t)relation_flags & 0x20) == 0) goto finalize_candidate_score;
  value = colony_distance;
  value <<= 1;
  score -= value;
finalize_candidate_score:
  score += random_in_range(1, 5);
  value = score;
  /* @casm form=or */ if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  score = value;
  if (debug_draw != 0) {
    ovl_30_thunk_112C__far_191F_012C(target_x, target_y, value, 15);
  }
  value = best_score;
  /* @casm branch=near */ if (score <= value) goto next_candidate;
  best_score = score;
  best_dir = dir;
  best_flags = move_flags;
  /* @casm branch=near pad=nop */ goto next_candidate;
finish_candidate_scan:
  if (debug_draw != 0) {
    read_key();
  }
  {
    /* @casm loc=al */ uint8_t direction = (uint8_t)best_dir;
    off = unit_index * UNIT_STRIDE;
    ovl12_unit_dir_bytes[off] = direction;
  }
  /* @casm branch=near */ if (best_dir != DIR_NONE) goto clear_unit_order;
  if (ovl12_unit_order_bytes[off] == 5) goto assign_raid_order;
  if (ovl12_unit_order_bytes[off] != 6) goto assign_attack_order;
assign_raid_order:
  Unit[unit_index].order = 6;
  goto check_current_village_upgrade;
assign_attack_order:
  Unit[unit_index].order = 5;
check_current_village_upgrade:
  value = get_tribe_at_tile(unit_x, unit_y);
  if (value != unit_nation) goto check_conflict_flags;
  nation_row = ovl12_8d4e_ptr;
  if (nation_row[7] <= 0) goto check_mount_upgrade;
  off = unit_index * UNIT_STRIDE;
  if (visit_unit_type_by_offset[off] == 19) goto equip_muskets;
  if (visit_unit_type_by_offset[off] != 21) goto check_mount_upgrade;
equip_muskets:
  /* @casm form=inc */ ++Unit[unit_index].type;
  if (/* @casm form=or */ (/* @casm order=rtl */ random_in_range(0, difficulty)) != 0) goto check_mount_upgrade;
  nation_row = ovl12_8d4e_ptr;
  /* @casm form=dec */ --nation_row[7];
check_mount_upgrade:
  nation_row = ovl12_8d4e_ptr;
  if (((int16_t *)nation_row)[5] < 25) goto check_conflict_flags;
  if (get_unit_defense_rating(unit_index) > 3) goto check_conflict_flags;
  Unit[unit_index].type += 2;
  nation_row = ovl12_8d4e_ptr;
  ((int16_t *)nation_row)[5] -= 25;
  goto check_conflict_flags;
clear_unit_order:
  Unit[unit_index].order = 0;
check_conflict_flags:
  if (((uint8_t)best_flags & 0x0a) == 0) goto check_local_hostility;
  off = best_dir;
  value = y_offsets[off] + unit_y;
  target_y = value;
  {
    /* @casm loc=ax */ int16_t tile_x;
    /* Distinct C temporaries share AX; each is assigned only once. */
    /* @casm loc=ax */ int16_t x_offset;
    value = (/* @casm order=rtl */ read_visitor_nibble_hi(target_x = (tile_x = (x_offset = x_offsets[off]) + unit_x), value));
  }
  tile_visitor = value;
  row = value;
  row <<= 1;
  nation_row = ovl12_8d4e_ptr;
  if (*(int16_t *)(nation_row + row + 0x2e) != 2) goto update_raid_status;
finish_without_moving:
  best_dir = DIR_NONE;
  update_unit_field_02(unit_index);
  /* @casm branch=near */ goto finish_native_turn;
update_raid_status:
  row = value;
  row <<= 1;
  *(int16_t *)(nation_row + row + 0x2e) = 1;
check_local_hostility:
  value = (uint8_t)best_flags;
  /* @casm form=imm16 */ value &= 0x40;
  is_locally_hostile = value;
  value = (uint8_t)best_flags;
  /* @casm form=imm16 */ value &= 0x04;
  is_tribe_at_war = value;
  value = (uint8_t)best_flags;
  /* @casm form=imm16 */ value &= 0x02;
  presence_or_combat_score = value;
  /* @casm form=or */ if (value != 0) goto check_remaining_movement;
  if (((uint8_t)best_flags & 0x08) == 0) goto announce_attack;
check_remaining_movement:
  value = get_unit_defense_rating(unit_index);
  other = Unit[unit_index].moves_spent;
  value -= other;
  if (value < 3) goto finish_without_moving;
announce_attack:
  /* @casm branch=near */ if (((uint8_t)best_flags & 0x08) == 0) goto check_raid_stamp_clear;
  /* @casm branch=near */ if (tile_visitor >= EUROPEAN_NATION_COUNT) goto check_raid_stamp_clear;
  off = tile_visitor * PLAYER_STRIDE;
  if (ovl12_player_control_bytes[off] != 0) goto check_raid_stamp_clear;
  value = find_nearest_colony(target_x, target_y, tile_visitor, -1);
  nearest_colony = value;
  /* @casm form=or */ if (value < 0) goto check_raid_stamp_clear;
  check_viewport_scroll(target_x, target_y, target_x, target_y, 0);
  draw_related_18628(0, get_type_value_a_cached(unit_nation));
  value = current_colony_offset;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  draw_display_viewport_inner_18606(1, dos_make_far_ptr(dos_get_ds(), value));
  draw_related_18628(2, get_type_value_b_cached(unit_nation));
  turn_overlay_status_text(0x14dc, 1);
check_raid_stamp_clear:
  if (((uint8_t)best_flags & 0x0a) != 0) goto clear_raid_stamp_flag;
  if (is_tribe_at_war == 0) goto check_pending_raid;
clear_raid_stamp_flag:
  Unit[unit_index].flags &= 0xf7;
  best_flags &= (int16_t)0xff7f;
check_pending_raid:
  off = unit_index * UNIT_STRIDE;
  if ((ovl12_unit_flags_bytes[off] & 8) == 0) goto store_native_turn_stamp;
  ovl12_unit_flags_bytes[off] &= 0xf7;
  (/* @casm order=rtl */ ovl_15_thunk_2192__far_1A1F_0192(unit_index, ovl12_unit_x_bytes[off], ovl12_unit_y_bytes[off]));
  /* @casm branch=near pad=nop2 */ goto finish_without_moving;
store_native_turn_stamp:
  if (((uint8_t)best_flags & 0x80) != 0) {
    value = turn;
    off = unit_index * UNIT_STRIDE;
    *(int16_t *)&ovl12_unit_turn_stamp_bytes[off] = value;
    ovl12_unit_flags_bytes[off] |= 8;
  }
  /* @casm branch=near */ if (((uint8_t)best_flags & 0x8a) != 0) goto validate_final_direction;
  /* @casm branch=near */ if (colony_dist_to_home < 0) goto validate_final_direction;
  off = nearest_colony * COLONY_STRIDE;
  value = off;
  off = ovl12_turn_colony_nation_bytes[off];
  {
    /* @casm loc=cl */ uint8_t scaled = ovl12_nation_9410_bytes[off];
    scaled >>= 3;
    other = scaled;
  }
  {
    /* @casm loc=dx */ int16_t limit = colony_dist_to_home;
    limit <<= 2;
    other += limit;
    other += 10;
    limit = turn_metric;
    off = unit_index * UNIT_STRIDE;
    limit -= *(int16_t *)&ovl12_unit_turn_stamp_bytes[off];
    if (other > limit) goto validate_final_direction;
  }
  row = value;
  {
    /* @casm loc=cl */ uint8_t coord = ovl12_turn_colony_x_bytes[row];
    ovl12_unit_goto_x_bytes[off] = coord;
    coord = ovl12_turn_colony_y_bytes[row];
    ovl12_unit_goto_y_bytes[off] = coord;
  }
  value = ovl_19_thunk_2210__far_1A1F_0210(unit_index);
  fallback_dir = value;
  /* @casm form=or */ if (value < 0) goto validate_final_direction;
  off = value;
  {
    /* @casm loc=dx */ int16_t step_x;
    value = x_offsets[off] + unit_x;
    step_target_x = value;
    step_x = value;
    value = y_offsets[off] + unit_y;
    step_target_y = value;
    value = get_tribe_at_tile(step_x, value);
  }
  tile_tribe_owner = value;
  /* @casm form=or */ if (value < 0) goto check_fallback_colony;
  if (value != unit_nation) goto validate_final_direction;
check_fallback_colony:
  value = get_colony_owner_at_tile(step_target_x, step_target_y);
  foreign_owner = value;
  /* @casm form=or */ if (value < 0) goto accept_fallback_direction;
  if (value != unit_nation) goto validate_final_direction;
accept_fallback_direction:
  best_dir = fallback_dir;
  goto finish_native_turn;
validate_final_direction:
  if (((uint8_t)best_flags & 0x1a) != 0) goto finish_native_turn;
  if (((uint8_t)best_flags & 0x01) == 0) goto finish_native_turn;
  /* @casm branch=near */ if (Unit[unit_index].moves_spent != 0) goto finish_without_moving;
finish_native_turn:
  if (best_dir == DIR_NONE) {
    update_unit_field_02(unit_index);
  }
  return best_dir;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_23BC: ; resident image 0x1A5AC; target 0000:14FE */

/* Perform one native movement decision and consume the unit’s action. */
/* @casm-func addr=0x14FE seg=0x0000 size=48 cc=far-caller locals="int16_t reserved_frame_word" */
void ovl12_move_native_unit(int16_t unit_index) {
  /* @casm frame=enter save=none ret=leave */
  int16_t reserved_frame_word;
  /* @casm loc=ax */ int16_t action;
  action = (ovl12_process_native_unit_turn_via_thunk(unit_index));
  if (action != 8) {
    (/* @casm form=keep-sp */ ovl_07_thunk_2150__far_1A1F_0150(unit_index, casm_ds_u8_ptr((uint16_t)(action))));
    /* @casm pad=nop */ return;
  }
  /* @casm form=or */ if (action >= 0) {
    (/* @casm form=reset-sp */ update_unit_field_02(unit_index));
  }
  return;
}
/* ovl_12_thunk_23E0: ; resident image 0x1A5D0; target 0000:152E */

/* Process village growth, unit creation, mission influence and colony pressure. */
/* @casm-func addr=0x152E seg=0x0000 size=743 cc=far-caller save-regs=si locals="int16_t unit_type, int16_t pressure_score, int16_t cooling_or_mission_power, int16_t capital_shift, int16_t alarm_gain, int16_t roll_idx, int16_t mission_owner, int16_t created_unit, int16_t nation_or_pressure, int16_t growth_mode, int16_t tension, int16_t tier_sq" */
void ovl12_spawn_village_units(int16_t tribe_index) {
  int16_t unit_type;
  int16_t pressure_score;
  int16_t cooling_or_mission_power;
  int16_t capital_shift;
  int16_t alarm_gain;
  int16_t roll_idx;
  int16_t mission_owner;
  int16_t created_unit;
  int16_t nation_or_pressure;
  int16_t growth_mode;
  int16_t tension;
  int16_t tier_sq;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *row;
  /* @casm loc=si */ int16_t index;
  /* @casm loc=cx */ int16_t other;
  growth_mode = 0;
  set_colony_by_route(tribe_index);
  value = (ovl12_village_population_limit_via_thunk(tribe_index));
  row = (uint8_t *)current_tribe;
  if ((uint8_t)value > row[4]) {
    growth_mode = 2;
  }
  if ((row[3] & 1) != 0) {
    growth_mode = 1;
  }
  /* @casm branch=near */ if (growth_mode == 0) goto check_independence;
  {
    /* @casm loc=al */ uint8_t population = row[4];
    row[6] += population;
  }
  /* @casm branch=near */ if ((int8_t)row[6] < 20) goto check_independence;
  row[6] = 0;
  if (growth_mode != 2) goto spawn_native_unit;
  /* @casm form=inc */ ++row[4];
  /* @casm pad=nop */ goto check_independence;
spawn_native_unit:
  unit_type = UNIT_TYPE_NATIVE_MIN;
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if ((int8_t)row[7] > 0) {
    value = difficulty;
    value = random_in_range(0, value);
    /* @casm form=or */ if (value == 0) {
      row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm form=dec */ --row[7];
    }
    /* @casm form=inc */ ++unit_type;
  }
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if (*(int16_t *)&row[10] >= 50) {
    *(int16_t *)&row[10] -= 50;
    unit_type += 2;
  }
  row = (uint8_t *)current_tribe;
  value = (/* @casm order=rtl */ create_unit(unit_type,
      (/* @casm loc=ax form=reuse-zero */ (uint16_t)row[2]),
      (/* @casm loc=ax form=reuse-zero */ (uint16_t)row[0]),
      (/* @casm loc=ax */ (uint16_t)row[1])));
  created_unit = value;
  /* @casm form=or */ if (value < 0) goto check_independence;
  {
    /* @casm loc=bx */ int16_t offset = value * UNIT_STRIDE;
    /* @casm loc=al */ uint8_t village = (uint8_t)tribe_index;
    unit_home_village_by_offset[offset] = village;
  }
  row = (uint8_t *)current_tribe;
  row[3] &= 0xfe;
check_independence:
  /* @casm branch=near */ if ((ovl12_game_flags & 1) != 0) goto evaluate_colony_pressure;
  nation_or_pressure = 0;
  /* @casm pad=nop */ goto check_cooling_nation;
roll_cooling:
  value = 12;
  value -= tier_sq;
  value = random_in_range(0, value);
  /* @casm form=or */ if (value == 0) {
    /* @casm form=inc */ ++cooling_or_mission_power;
  }
  /* @casm form=inc */ ++roll_idx;
check_cooling_roll:
  value = tier_sq;
  /* @casm form=inc */ ++value;
  if (value > roll_idx) goto roll_cooling;
  {
    /* @casm loc=al */ uint8_t cooling = (uint8_t)cooling_or_mission_power;
    row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    index = nation_or_pressure;
    *(int8_t *)(row + index + 54) += cooling;
  }
next_cooling_nation:
  /* @casm form=inc */ ++nation_or_pressure;
check_cooling_nation:
  if (nation_or_pressure >= 4) goto evaluate_colony_pressure;
  {
    /* @casm loc=al */ uint8_t flags = (uint8_t)colony_flag_byte_get(nation_or_pressure, current_colony_id_plus4);
    if ((flags & 0x20) == 0) goto next_cooling_nation;
  }
  value = get_2d_table_word(current_colony_id, nation_or_pressure);
  tension = value;
  value = get_percent_tier(value);
  tier_sq = value;
  value = value * value;
  tier_sq = value;
  /* @casm form=sub-zero */ value = 0;
  cooling_or_mission_power = value;
  roll_idx = value;
  goto check_cooling_roll;
evaluate_colony_pressure:
  nation_or_pressure = (/* @casm order=rtl */ ovl_11_thunk_0316(ovl12_current_tribe_index, (/* @casm form=lea */ &pressure_score)));
  row = (uint8_t *)current_tribe;
  value = (int8_t)row[5];
  mission_owner = value;
  /* @casm form=or */ if (value >= 0) {
    value &= 15;
    mission_owner = value;
  }
  /* @casm form=or */ if (value >= 0) goto calculate_capital_multiplier;
  /* @casm branch=near */ if (nation_or_pressure < 0) goto begin_remaining_credit_scan;
calculate_capital_multiplier:
  {
    /* @casm loc=al */ uint8_t bit = row[3];
    bit &= 4;
    value = -(int16_t)(bit < 1);
    /* @casm form=inc */ ++value;
  }
  capital_shift = value;
  if (mission_owner < 0) {
    goto apply_colony_pressure;
  }
  other = value;
  {
    /* @casm loc=al */ uint8_t bit = row[5];
    bit &= 16;
    value = (-(int16_t)(bit < 1) & -3) + 4;
    value <<= other;
  }
  cooling_or_mission_power = value;
  value = get_nation_bit_flag(mission_owner, 24);
  /* @casm form=or */ if (value != 0) {
    cooling_or_mission_power <<= 1;
  }
  value = get_nation_bit_flag(mission_owner, 23);
  /* @casm form=or */ if (value != 0) {
    cooling_or_mission_power >>= 1;
  }
  {
    /* @casm loc=al */ uint8_t power = (uint8_t)cooling_or_mission_power;
    row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    index = mission_owner;
    *(int8_t *)(row + index + 54) += power;
  }
  value = cooling_or_mission_power;
  other = value;
  value <<= 1;
  value += other;
  index <<= 1;
  row = (uint8_t *)current_tribe;
  *(int16_t *)(row + index + 10) -= value;
  value = *(int16_t *)(row + index + 10);
  /* @casm form=or */ if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  *(int16_t *)(row + index + 10) = value;
apply_colony_pressure:
  if (nation_or_pressure >= 0) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)capital_shift;
      value = pressure_score;
      value <<= shift;
    }
    alarm_gain = value;
    {
      /* @casm loc=al */ int8_t delta = (int8_t)value;
      row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      index = nation_or_pressure;
      *(int8_t *)(row + index + 54) -= delta;
    }
    if (index == mission_owner) {
      alarm_gain >>= 1;
    }
    value = get_2d_table_word(current_colony_id, nation_or_pressure);
    other = 5;
    value = value / other;
    alarm_gain += value;
    value = alarm_gain;
    index = nation_or_pressure;
    index <<= 1;
    row = (uint8_t *)current_tribe;
    *(int16_t *)(row + index + 10) += value;
  }
  if (mission_owner < 0) goto check_pressure_credit;
  goto check_mission_influence_threshold;
reduce_mission_tension:
  *(int8_t *)(row + index + 54) -= 8;
  trade_overlay_apply_credit(current_colony_id, index, -1, 3);
check_mission_influence_threshold:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  index = mission_owner;
  if ((int8_t)*(int8_t *)(row + index + 54) >= 8) goto reduce_mission_tension;
check_pressure_credit:
  if (nation_or_pressure < 0) goto begin_remaining_credit_scan;
  goto check_pressure_threshold;
increase_pressure_tension:
  *(int8_t *)(row + index + 54) += 8;
  trade_overlay_apply_credit(current_colony_id, index, 1, 5);
check_pressure_threshold:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  index = nation_or_pressure;
  if ((int8_t)*(int8_t *)(row + index + 54) <= -8) goto increase_pressure_tension;
begin_remaining_credit_scan:
  nation_or_pressure = 0;
  /* @casm pad=nop */ goto check_credit_nation;
next_credit_nation:
  /* @casm form=inc */ ++nation_or_pressure;
check_credit_nation:
  if (nation_or_pressure >= 4) goto done;
drain_remaining_credit:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  index = nation_or_pressure;
  if ((int8_t)*(int8_t *)(row + index + 54) < 8) goto next_credit_nation;
  *(int8_t *)(row + index + 54) -= 8;
  trade_overlay_apply_credit(current_colony_id, index, -1, 0);
  /* @casm pad=nop */ goto drain_remaining_credit;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_23B0: ; resident image 0x1A5A0; target 0000:1816 */

/* Run a native nation turn: grudges, village growth, stock decay and unit movement. */
/* @casm-func addr=0x1816 seg=0x0000 size=804 cc=far-caller save-regs=si locals="int16_t trade_balance, int16_t moved_any, int16_t idx, int16_t debug_trace, int16_t trigger_grudge, int16_t tension" */
void ovl12_update_native_grudges(int16_t native_nation_index) {
  int16_t trade_balance;
  int16_t moved_any;
  int16_t idx;
  int16_t debug_trace;
  int16_t trigger_grudge;
  int16_t tension;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *row;
  /* @casm loc=si */ int16_t index;
  /* @casm loc=cx */ int16_t other;
  debug_trace = 0;
  call_palette_update(ovl12_rng_seed_word);
  value = native_nation_index;
  value += 4;
  ovl12_active_native_nation_plus4 = value;
  colony_set_current(native_nation_index);
  {
    /* @casm loc=bx */ int16_t nation = native_nation_index;
    value = ovl12_native_banner_colors[nation];
    draw_fill_offscreen(value);
  }
  /* @casm branch=near form=test */ if ((ovl12_game_flags & 1) == 0) goto clamp_musket_stock;
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  /* @casm branch=near form=test */ if ((row[3] & 0x20) != 0) goto clamp_musket_stock;
  value = get_2d_table_word(native_nation_index, display_lookup_primary_index);
  tension = value;
  if (value < 25) goto clear_grudge_trigger;
  value = random_in_range(1, 400);
  if (tension < value) goto clear_grudge_trigger;
  trigger_grudge = 1;
  /* @casm pad=nop */ goto check_forced_grudge;
clear_grudge_trigger:
  trigger_grudge = 0;
check_forced_grudge:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if ((row[3] & 0x40) != 0) {
    trigger_grudge = 1;
  }
  /* @casm branch=near */ if (trigger_grudge == 0) goto clamp_musket_stock;
  value = difficulty;
  value -= 5;
  value = -value;
  value <<= 1;
  value = random_in_range(0, value);
  /* @casm branch=near form=or */ if (value != 0) goto clamp_musket_stock;
  value = get_type_value_b_cached(current_colony_id_plus4);
  draw_related_18628(0, value);
  value = get_type_value_a_cached(current_colony_id_plus4);
  draw_related_18628(1, value);
  (/* @casm form=lea */ turn_overlay_dialog(ds_14f6_str));
  trade_overlay_apply_credit(current_colony_id, display_lookup_primary_index, 100, 0);
  trade_overlay_apply_credit(current_colony_id, display_lookup_secondary_index, -100, 0);
  ovl_11_thunk_2398__far_1A1F_0398(current_colony_id, display_lookup_primary_index);
  {
    /* @casm loc=bx */ int16_t nation = current_colony_id;
    /* @casm loc=al */ int8_t count = (int8_t)nation_village_count_by_offset[nation];
    row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm loc=cl form=wide-copy */ int8_t copy = count;
    if (count > (int8_t)row[7]) {
      count = (int8_t)row[7];
    }
    row[7] = (uint8_t)count;
    row[7] <<= 2;
    count = copy;
    if (count > (int8_t)row[8]) {
      count = (int8_t)row[8];
    }
    row[8] = (uint8_t)count;
    /* @casm loc=cl */ int8_t multiplier = 25;
    /* @casm loc=ax */ int16_t product = (int16_t)count * (int16_t)multiplier;
    *(int16_t *)&row[10] = product;
    row[3] |= 0x20;
  }
clamp_musket_stock:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  {
    /* @casm loc=al */ int8_t stock = (int8_t)row[7];
    /* @casm form=or */ if (stock < 0) {
      /* @casm form=sub-zero */ stock = 0;
    }
    row[7] = (uint8_t)stock;
  }
  idx = 0;
  goto check_village_scan;
inspect_nation_village:
  {
    /* @casm loc=al */ uint8_t nation = active_nation;
    /* @casm loc=bx */ int16_t offset = idx * TRIBE_STRIDE;
    /* @casm form=dir-rm */ if (village_nation_bytes[offset] != nation) goto next_village;
  }
  if (debug_trace != 0) {
    ovl12_debug_log_2(0x1503, idx);
  }
  (ovl12_spawn_village_units_via_thunk(idx));
  select_music_for_state();
next_village:
  /* @casm form=inc */ ++idx;
check_village_scan:
  value = tribe_count;
  if (idx < value) goto inspect_nation_village;
  idx = 0;
  goto check_trade_balance_scan;
decay_negative_balance:
  /* @casm form=or */ if (value >= 0) goto next_trade_balance;
  value = row[2];
  value += trade_balance;
  /* @casm form=inc */ ++value;
  /* @casm form=or */ if (value > 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  index = idx;
  index <<= 1;
store_trade_balance:
  *(int16_t *)(row + index + 14) = value;
next_trade_balance:
  /* @casm form=inc */ ++idx;
check_trade_balance_scan:
  if (idx >= 16) goto finish_trade_decay;
  index = idx;
  index <<= 1;
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  value = *(int16_t *)(row + index + 14);
  trade_balance = value;
  /* @casm form=or */ if (value <= 0) goto decay_negative_balance;
  other = row[2];
  value -= other;
  /* @casm form=dec */ --value;
  if (value >= 0) goto store_trade_balance;
  /* @casm form=sub-zero */ value = 0;
  /* @casm pad=nop */ goto store_trade_balance;
finish_trade_decay:
  if (debug_trace != 0) {
    ovl12_debug_log_1(0x150f);
  }
  ovl_08_thunk_2270__far_1A1F_0270(native_nation_index);
  select_music_for_state();
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if (row[8] != 0) {
    value = (int8_t)row[8];
    *(int16_t *)&row[10] += value;
    value = *(int16_t *)&row[10];
    index = native_nation_index;
    other = ovl12_native_population[index];
    other += 25;
    other <<= 1;
    if (value > other) {
      value = other;
    }
    *(int16_t *)&row[10] = value;
  }
  idx = 0;
  /* @casm pad=nop */ goto check_reset_unit_scan;
inspect_unit_owner:
  {
    /* @casm loc=bx */ int16_t offset = idx * UNIT_STRIDE;
    /* @casm loc=al */ uint8_t owner = unit_owner_by_offset[offset];
    owner &= NATION_INDEX_MASK;
    if (owner != (uint8_t)ovl12_active_native_nation_plus4) goto next_reset_unit;
    unit_aux_16_by_offset[offset] = 0;
  }
next_reset_unit:
  /* @casm form=inc */ ++idx;
check_reset_unit_scan:
  value = unit_count;
  if (idx < value) goto inspect_unit_owner;
begin_move_pass:
  select_music_for_state();
  /* @casm form=sub-zero */ value = 0;
  moved_any = value;
  idx = value;
  /* @casm pad=nop */ goto check_move_pass;
log_native_move:
  if (debug_trace != 0) {
    (ovl12_debug_log_4(0x1516, idx,
        (/* @casm loc=ax form=reuse-zero */ (uint16_t)(/* @casm form=cache-index */ Unit[idx]).x),
        (uint16_t)Unit[idx].y));
  }
  (ovl12_move_native_unit_via_thunk(idx));
  moved_any = 1;
  /* @casm pad=nop */ goto check_unit_can_act;
next_move_unit:
  /* @casm form=inc */ ++idx;
check_move_pass:
  if (moved_any != 0) goto repeat_move_pass;
  value = unit_count;
  if (idx >= value) goto repeat_move_pass;
check_unit_can_act:
  {
    /* @casm loc=ax */ int16_t loaded_value = idx;
    value = check_unit_is_vulnerable();
  }
  /* @casm form=or */ if (value == 0) goto next_move_unit;
  {
    /* @casm loc=bx */ int16_t offset = idx * UNIT_STRIDE;
    /* @casm form=inc */ ++unit_aux_16_by_offset[offset];
    if (unit_aux_16_by_offset[offset] <= 20) goto log_native_move;
    index = offset;
    (/* @casm stage=after-push */ update_unit_field_02(idx));
    unit_aux_16_by_offset[index] = 0;
  }
  goto check_unit_can_act;
repeat_move_pass:
  /* @casm branch=near */ if (moved_any != 0) goto begin_move_pass;
  if (debug_trace != 0) {
    ovl12_debug_log_1(0x1528);
  }
  colony_set_current(native_nation_index);
  return;
}
/* ovl_12_thunk_0676: ; resident image 0x18866; target 0000:1B3A */

/* Update the village tile’s visitor information against nearby colony claims. */
/* @casm-func addr=0x1B3A seg=0x0000 size=287 cc=far-caller save-regs=si locals="int16_t tile_x, int16_t visitor_nation, int16_t tile_y, int16_t tile_index, int16_t colony_x, int16_t tile_count, int16_t colony_y, int16_t colony_index, int16_t nation_index" */
void ovl12_update_village_tile(void) {
  int16_t tile_x;
  int16_t visitor_nation;
  int16_t tile_y;
  int16_t tile_index;
  int16_t colony_x;
  int16_t tile_count;
  int16_t colony_y;
  int16_t colony_index;
  int16_t nation_index;
  nation_index = 0;
  goto check_nation;
next_grudge:
  /* @casm form=inc */ ++visitor_nation;
check_grudge:
  if (visitor_nation >= 4) goto next_nation;
  {
    /* @casm loc=bx */ int16_t row_offset;
    row_offset = nation_index * 39;
    row_offset += visitor_nation;
    row_offset <<= 1;
    /* DS:5B04 is the first word reset for each native nation row. */
    *casm_ds_i16_ptr((uint16_t)(row_offset + 0x5b04)) = 0;
  }
  goto next_grudge;
next_nation:
  /* @casm form=inc */ ++nation_index;
check_nation:
  if (nation_index >= 8) goto start_grudges;
  visitor_nation = 0;
  goto check_grudge;
start_grudges:
  colony_index = 0;
update_grudges:
  {
    /* @casm loc=bx */ int16_t row_offset;
    row_offset = colony_index * TRIBE_GROUP_STRIDE;
    if (native_nation_flags[row_offset] & 0x80) goto advance_grudges;
    (ovl12_update_native_grudges_via_thunk(colony_index));
  }
advance_grudges:
  /* @casm form=inc */ ++colony_index;
  if (colony_index < 8) goto update_grudges;
  colony_index = 0;
  /* @casm pad=nop2 */ goto check_colony;
next_tile:
  /* @casm form=inc */ ++tile_index;
check_tile:
  {
    /* @casm loc=ax */ int16_t value;
    /* @casm loc=bx */ int16_t offset;
    /* @casm loc=si */ int16_t cursor;
    value = tile_count;
    if (tile_index >= value) goto next_colony;
    offset = tile_index;
    /* Signed X/Y displacements in the colony work-tile tables. */
    value = *((int8_t *)casm_ds_u8_ptr((uint16_t)(offset + 200)));
    value += colony_x;
    tile_x = value;
    value = *((int8_t *)casm_ds_u8_ptr((uint16_t)(offset + 222)));
    value += colony_y;
    tile_y = value;
    offset = current_colony_offset;
    cursor = tile_index;
  #ifdef __CASM__
  if (colony_work_tile_flags_at_offset[offset + cursor] < 0) goto next_tile;
#else
  if ((int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)(offset + cursor) + 0x0070u)) < 0) goto next_tile;
#endif
    value = read_visitor_nibble_hi(tile_x, value);
    visitor_nation = value;
    if (value < 4) goto next_tile;
    value = nation_index;
    if (visitor_nation == value) goto next_tile;
    value = check_tile_has_tribe(tile_x, tile_y);
    /* @casm form=or */ if (value >= 0) goto next_tile;
    set_tile_visitor_nibble(tile_x, tile_y, nation_index);
  }
  /* @casm pad=nop */ goto next_tile;
next_colony:
  /* @casm form=inc */ ++colony_index;
check_colony:
  {
    /* @casm loc=ax */ int16_t value;
    /* @casm loc=bx */ struct Colony *colony;
    value = colony_count;
    if (colony_index >= value) goto done;
    select_colony(colony_index);
    colony = current_colony;
    value = colony->nation;
    nation_index = value;
    value = colony->x;
    colony_x = value;
    value = colony->y;
    colony_y = value;
  }
  {
    /* @casm loc=bx */ int16_t tier;
    /* @casm loc=ax */ int16_t value;
    tier = get_max_production_tier();
    value = *casm_ds_u8_ptr((uint16_t)(tier + 0x329));
    tile_count = value;
  }
  tile_index = 0;
  /* @casm branch=near pad=nop */ goto check_tile;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_23EC: ; resident image 0x1A5DC; target 0000:1C5A */

/* Establish a native mission and apply its diplomatic and conversion effects. */
/* @casm-func addr=0x1C5A seg=0x0000 size=617 cc=far-caller locals="uint8_t text[40], int16_t original_nation, int16_t mission_count, int16_t credit, int16_t village_index, int16_t nearest_colony, int16_t original_village, int16_t tier, int16_t reserved_38" */
void ovl12_process_village_mission(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  /* @casm frame=enter save=none ret=leave */
  uint8_t text[40];
  int16_t original_nation;
  int16_t mission_count;
  int16_t credit;
  int16_t village_index;
  int16_t nearest_colony;
  int16_t original_village;
  int16_t tier;
  int16_t reserved_38;
  /* @casm loc=ax */ int16_t value;
  value = current_colony_id;
  original_nation = value;
  value = ovl12_current_tribe_index;
  original_village = value;
  /* @casm form=sub-zero */ value = 0;
  mission_count = value;
  credit = value;
  village_index = value;
  /* @casm pad=nop */ goto check_village;
scan_village:
  set_colony_by_route(village_index);
  value = original_nation;
  /* @casm form=dir-rm */ if (current_colony_id != value) goto next_village;
  value = (uint16_t)current_tribe->mission & 0xf;
  if (value != nation_index) goto next_village;
  /* @casm form=inc */ ++mission_count;
next_village:
  /* @casm form=inc */ ++village_index;
check_village:
  value = tribe_count;
  if (village_index < value) goto scan_village;
  set_colony_by_route(original_village);
  value = get_nation_bit_flag(nation_index, 23);
  /* @casm form=or */ if (value != 0) {
    mission_count <<= 1;
  }
  value = get_nation_bit_flag(nation_index, 24);
  /* @casm form=or */ if (value != 0) {
    mission_count >>= 1;
  }
  value = get_nation_bit_flag(nation_index, 16);
  /* @casm form=or */ if (value == 0) goto check_nation;
  mission_count >>= 1;
check_nation:
  if (nation_index == 1) {
    mission_count >>= 1;
  }
  value = get_2d_table_word(current_colony_id, nation_index);
  value = get_percent_tier(value);
  tier = value;
  /* @casm form=or */ if (value == 0) goto tier_zero;
  if ((/* @casm form=dec */ --value) == 0) goto tier_one;
  if ((/* @casm form=dec */ --value) == 0) goto tier_two;
  value = mission_count;
  value <<= 3;
  value -= 5;
  /* @casm pad=nop */ goto store_credit;
tier_zero:
  value = mission_count;
  value <<= 3;
  value -= 25;
store_credit:
  credit = value;
  if ((current_tribe->state & 4) == 0) goto format_message;
  /* @casm form=or */ if (value <= 0) goto check_negative;
  value = 1;
  /* @casm pad=nop */ goto adjust_credit;
tier_one:
  value = mission_count;
  value <<= 3;
  value -= 15;
  /* @casm pad=nop */ goto store_credit;
tier_two:
  value = mission_count;
  value <<= 3;
  value -= 10;
  /* @casm pad=nop */ goto store_credit;
check_negative:
  /* @casm form=or */ if (value < 0) goto negative_credit;
  /* @casm form=sub-zero */ value = 0;
  goto adjust_credit;
negative_credit:
  value = -1;
adjust_credit:
  value <<= 3;
  credit += value;
format_message:
  /* DS:1532 contains the resource key "MISSION0". */
  crt_strcpy(text, casm_ds_u8_ptr((uint16_t)(0x1532)));
  if (credit >= -5) {
    value = tier;
    if (value < 1) {
      value = 1;
    }
    tier = value;
  }
  if (credit > 0) {
    value = tier;
    if (value < 2) {
      value = 2;
    }
    tier = value;
  }
  if (credit >= 10) {
    tier = 3;
  }
  {
    /* @casm loc=al */ uint8_t digit;
    digit = (uint8_t)tier;
    text[7] += digit;
  }
  value = (/* @casm order=rtl */ find_nearest_colony(current_tribe->x, current_tribe->y, nation_index, -1));
  nearest_colony = value;
  {
    /* @casm loc=bx */ int16_t palette_offset;
    palette_offset = nation_index;
    palette_offset <<= 1;
    (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, (casm_ds_u16_ptr((uint16_t)(palette_offset)))[MISSION_NATION_PALETTE_WORD]));
  }
  if (nearest_colony < 0) goto fallback;
  value = nearest_colony * COLONY_STRIDE;
  value += 0x5d48;
  ovl_23_thunk_0416(1, (uint8_t far *)dos_make_far_ptr(dos_get_ds(), (uint16_t)value));
  /* @casm pad=nop */ goto show_season;
fallback:
  {
    /* @casm loc=bx */ int16_t palette_offset;
    palette_offset = nation_index;
    palette_offset <<= 1;
    (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, (casm_ds_u16_ptr((uint16_t)(palette_offset)))[MISSION_FALLBACK_PALETTE_WORD]));
  }
show_season:
  {
    /* @casm loc=bx */ int16_t palette_offset;
    palette_offset = autumn;
    palette_offset <<= 1;
    (/* @casm order=rtl */ turn_overlay_set_nation_palette(2, (casm_ds_u16_ptr((uint16_t)(palette_offset)))[MISSION_SEASON_PALETTE_WORD]));
  }
  value = year;
  mission_display_year = (int32_t)value;
  value = get_type_value_b_cached(tribe_nation);
  draw_related_18628(3, value);
  if (nation_index >= EUROPEAN_NATION_COUNT) goto install_mission;
  if (Player[nation_index].control != 0) goto install_mission;
  decode_sound_flags(0x8024);
  turn_overlay_status_text(casm_ptr_to_ds16(text), 4);
install_mission:
  {
    /* @casm loc=al */ uint8_t owner;
    /* @casm loc=bx */ struct Tribe *village;
    owner = (uint8_t)nation_index;
    village = current_tribe;
    village->mission = owner;
  }
  if (Unit[unit_index].profession == 24) goto expert_mission;
  value = get_nation_bit_flag(nation_index, 22);
  /* @casm form=or */ if (value == 0) goto remove_missionary;
expert_mission:
  current_tribe->mission |= 16;
remove_missionary:
  remove_unit(unit_index);
  trade_overlay_apply_credit(current_colony_id, nation_index, credit, 0);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_23A4: ; resident image 0x1A594; target 0000:1EC4 */

/* Resolve competing missions using village influence, alarm and missionary skill. */
/* @casm-func addr=0x1EC4 seg=0x0000 size=656 cc=far-caller save-regs=si locals="int16_t attacker_is_jesuit, int16_t mission_owner, int16_t pressure_score, int16_t original_village, int16_t village_score, int16_t defender_credit, int16_t defender_nation, int16_t attacker_credit, int16_t attacker_nation, int16_t defender_weight, int16_t village_idx, int16_t attacker_weight, int16_t mission_is_jesuit, int16_t is_capital, int16_t pressure_nation, int16_t defender_is_jesuit" */
void ovl12_process_mission_heresy(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t attacker_is_jesuit;
  int16_t mission_owner;
  int16_t pressure_score;
  int16_t original_village;
  int16_t village_score;
  int16_t defender_credit;
  int16_t defender_nation;
  int16_t attacker_credit;
  int16_t attacker_nation;
  int16_t defender_weight;
  int16_t village_idx;
  int16_t attacker_weight;
  int16_t mission_is_jesuit;
  int16_t is_capital;
  int16_t pressure_nation;
  int16_t defender_is_jesuit;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *tribe_ptr;
  value = nation_index;
  attacker_nation = value;
  tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  value = (int16_t)((uint16_t)tribe_ptr[5] & 0xf);
  defender_nation = value;
  value = ovl12_current_tribe_index;
  original_village = value;
  /* @casm form=sub-zero */ value = 0;
  defender_weight = value;
  attacker_weight = value;
  defender_credit = value;
  attacker_credit = value;
  village_idx = value;
  /* @casm pad=nop */ goto inspect_heresy_village;
check_attacker_pressure:
  if (attacker_nation != value) goto add_other_pressure;
  value = pressure_score;
  defender_weight += value;
  /* @casm pad=nop */ goto check_village_mission;
add_other_pressure:
  value = pressure_score;
  village_score += value;
check_village_mission:
  tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  if ((int8_t)tribe_ptr[5] < 0) goto next_heresy_village;
  {
    /* @casm loc=al */ uint8_t mission_byte = tribe_ptr[5];
    /* @casm loc=cl form=wide-copy */ uint8_t mission_copy = mission_byte;
    value = (int16_t)((uint16_t)mission_byte & 0xf);
    mission_owner = value;
    value = (int16_t)((uint16_t)mission_copy & 0x10);
    mission_is_jesuit = value;
  }
  {
    /* @casm loc=cx */ uint16_t pop = tribe_ptr[4];
    village_score += (int16_t)pop;
  }
  /* @casm form=or */ if (value != 0) {
    village_score <<= 1;
  }
  /* @casm form=test */ if ((tribe_ptr[3] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    village_score <<= 1;
  }
  value = nation_index;
  if (defender_nation != value) goto check_attacker_mission_weight;
  value = village_score;
  defender_weight += value;
  /* @casm pad=nop */ goto next_heresy_village;
check_attacker_mission_weight:
  if (attacker_nation != value) goto accumulate_mission_credit;
  value = village_score;
  attacker_weight += value;
  /* @casm pad=nop */ goto next_heresy_village;
accumulate_mission_credit:
  value = village_score;
  attacker_credit += value;
  defender_credit += value;
next_heresy_village:
  /* @casm form=inc */ ++village_idx;
inspect_heresy_village:
  value = tribe_count;
  if (village_idx >= value) goto restore_original_village;
  set_colony_by_route(village_idx);
  {
    /* @casm loc=al */ uint8_t village_nation = (uint8_t)tribe_nation;
    tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    /* @casm form=dir-rm */ if (tribe_ptr[2] != village_nation) goto next_heresy_village;
  }
  village_score = 0;
  {
    /* @casm loc=ax */ int16_t *score_address = &pressure_score;
    value = ovl_11_thunk_0316(village_idx, score_address);
  }
  pressure_nation = value;
  /* @casm branch=near */ if (value != defender_nation) goto check_attacker_pressure;
  value = pressure_score;
  attacker_weight += value;
  /* @casm branch=near pad=nop */ goto check_village_mission;
restore_original_village:
  set_colony_by_route(original_village);
  if (Unit[unit_index].profession != 3) goto clear_jesuit_flag;
  value = 1;
  /* @casm pad=nop */ goto store_jesuit_flag;
clear_jesuit_flag:
  /* @casm form=sub-zero */ value = 0;
store_jesuit_flag:
  attacker_is_jesuit = value;
  tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  value = (int16_t)((uint16_t)tribe_ptr[5] & 0x10);
  defender_is_jesuit = value;
  value = (int16_t)((uint16_t)tribe_ptr[3] & TRIBE_STATE_FLAG_CAPITAL);
  is_capital = value;
  {
    /* @casm loc=si */ int16_t shift_flag = value;
    value = (/* @casm stage=after-push */ get_2d_table_word(current_colony_id, defender_nation));
    {
      /* @casm loc=cx */ int16_t sh = shift_flag;
      value <<= sh;
    }
    attacker_weight += value;
  }
  value = get_2d_table_word(current_colony_id, attacker_nation);
  {
    /* @casm loc=cl */ uint8_t sh = 1;
    sh -= (uint8_t)is_capital;
    value >>= sh;
  }
  defender_weight += value;
  value = defender_weight;
  value = get_percent_tier(value);
  /* @casm form=inc */ ++value;
  attacker_credit += value;
  value = get_percent_tier(attacker_weight);
  /* @casm form=inc */ ++value;
  defender_credit += value;
  if (is_capital != 0) {
    value = random_in_range(1, 20);
    attacker_weight += value;
    value = random_in_range(1, 20);
    value += defender_weight;
    defender_weight = value;
    defender_credit <<= 1;
    attacker_credit <<= 1;
  }
  if (attacker_is_jesuit != 0) {
    attacker_weight <<= 1;
    defender_credit <<= 1;
  }
  if (defender_is_jesuit != 0) {
    defender_weight <<= 1;
    attacker_credit <<= 1;
  }
  value = get_type_value_b_cached(attacker_nation);
  draw_related_18628(0, value);
  value = get_type_value_b_cached(defender_nation);
  draw_related_18628(1, value);
  value = get_type_value_b_cached(current_colony_id_plus4);
  draw_related_18628(2, value);
  value = defender_weight;
  value += attacker_weight;
  value = random_in_range(1, value);
  if (value > attacker_weight) goto defender_retains_mission;
  decode_sound_flags(0x8024);
  turn_overlay_status_text(0x153b, 4);
  {
    /* @casm loc=al */ uint8_t new_mission = (uint8_t)attacker_nation;
    tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    tribe_ptr[5] = new_mission;
    if (attacker_is_jesuit == 0) goto negate_attacker_credit;
    new_mission |= 0x10;
    tribe_ptr[5] = new_mission;
  }
negate_attacker_credit:
  attacker_credit = -attacker_credit;
  goto finish_mission_contest;
defender_retains_mission:
  decode_sound_flags(83);
  turn_overlay_status_text(0x1543, 4);
  defender_credit = -defender_credit;
finish_mission_contest:
  remove_unit(unit_index);
  trade_overlay_apply_credit(current_colony_id, defender_nation, defender_credit, 0);
  trade_overlay_apply_credit(current_colony_id, attacker_nation, attacker_credit, 0);
  return;
}
/* @casm-mem addr=0x9E58 note="Native trade word table A (16 cargo entries); byte-offset view for scaled indexes." */
#ifdef __CASM__
/* @casm-mem addr=0x9E58 */
extern uint8_t native_trade_buy_demand_bytes[];
#else
#define native_trade_buy_demand_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9E58)))
#endif

/* @casm-mem addr=0x9E78 note="Native trade word table B (16 cargo entries); byte-offset view for scaled indexes." */
#ifdef __CASM__
/* @casm-mem addr=0x9E78 note="Village trade stock words, indexed by cargo." */
extern uint8_t native_trade_sell_supply_bytes[];
#else
#define native_trade_sell_supply_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9E78)))
#endif

/* @casm-mem addr=0x9E58 */
#ifdef __CASM__
/* @casm-mem addr=0x9E58 note="Village trade demand words, indexed by cargo." */
extern int16_t native_trade_buy_demand[16];
#else
#define native_trade_buy_demand (((int16_t *)(void *)(g_dos_ds + 0x9E58)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E78 */
extern int16_t native_trade_sell_supply[16];
#else
#define native_trade_sell_supply (((int16_t *)(void *)(g_dos_ds + 0x9E78)))
#endif

/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller note="crt_sprintf with the trade debug line arguments." */
extern int16_t ovl12_format_trade_line(uint8_t *buf, uint16_t fmt, uint8_t far *name, int16_t b_value, int16_t a_value);

/* @casm-stub addr=0x181F:0x013C cc=far-caller note="draw_colored_text with its far text pointer first." */
extern int16_t ovl12_draw_trade_text(uint8_t far *text, int16_t x, int16_t y, int16_t color);

/* ovl_12_thunk_2434: ; resident image 0x1A624; target 0000:2154 */

/* Evaluate village cargo supply and demand from terrain, population and trade history. */
/* @casm-func addr=0x2154 seg=0x0000 size=1740 cc=far-caller save-regs=di,si locals="int16_t trade_balance, int16_t rel_x, uint8_t text[80], int16_t sugar_score, int16_t cold_factor, int16_t rel_y, int16_t boreal_forest_score, int16_t village_count_snapshot, int16_t surplus, int16_t adjusted_demand, int16_t ore_terrain_score, int16_t cotton_score, int16_t warm_factor, int16_t shortage, int16_t food_terrain_score, int16_t grid_offset, int16_t gx_or_x, int16_t temperate_forest_score, int16_t idx, int16_t gy_or_y, int16_t ocean_accum, int16_t silver_yield_snapshot, int16_t tobacco_score, int16_t terrain_type, uint8_t grid[26], int16_t ore_sites, int16_t base_terrain, int16_t silver_sites, int16_t pop_sq, int16_t pop_plus1, int16_t tech_or_cargo_offset" */
void ovl12_evaluate_native_trade(void) {
  int16_t trade_balance;
  int16_t rel_x;
  uint8_t text[80];
  int16_t sugar_score;
  int16_t cold_factor;
  int16_t rel_y;
  int16_t boreal_forest_score;
  int16_t village_count_snapshot;
  int16_t surplus;
  int16_t adjusted_demand;
  int16_t ore_terrain_score;
  int16_t cotton_score;
  int16_t warm_factor;
  int16_t shortage;
  int16_t food_terrain_score;
  int16_t grid_offset;
  int16_t gx_or_x;
  int16_t temperate_forest_score;
  int16_t idx;
  int16_t gy_or_y;
  int16_t ocean_accum;
  int16_t silver_yield_snapshot;
  int16_t tobacco_score;
  int16_t terrain_type;
  uint8_t grid[26];
  int16_t ore_sites;
  int16_t base_terrain;
  int16_t silver_sites;
  int16_t pop_sq;
  int16_t pop_plus1;
  int16_t tech_or_cargo_offset;
  /* @casm loc=ax init=uninit */ int16_t a;
  /* @casm loc=cx init=uninit */ int16_t c;
  /* @casm loc=dx init=uninit */ int16_t d;
  /* @casm loc=si init=uninit */ int16_t i;
  /* @casm loc=bx init=uninit */ int16_t b;
  /* @casm loc=bx init=uninit */ uint8_t *row;
  /* @casm form=sub-zero */ a = 0;
  base_terrain = a;
  silver_sites = a;
  ore_sites = a;
  boreal_forest_score = a;
  temperate_forest_score = a;
  cold_factor = a;
  warm_factor = a;
  food_terrain_score = a;
  sugar_score = a;
  ocean_accum = a;
  cotton_score = a;
  tobacco_score = a;
  ore_terrain_score = a;
  idx = a;
  /* @casm pad=nop */ goto check_grid_initialization;
clear_grid_entry:
  i = idx;
  grid[i] = 0;
  /* @casm form=inc */ ++idx;
check_grid_initialization:
  if (idx < 25) goto clear_grid_entry;
  idx = 0;
  /* @casm branch=near pad=nop */ goto check_colony_scan;
next_grid_column:
  /* @casm form=inc */ ++gx_or_x;
check_grid_column:
  /* @casm branch=near */ if (gx_or_x >= 5) goto next_grid_row;
  row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  a = row[1];
  {
    /* @casm loc=si */ uint8_t *colony = casm_ds_u8_ptr((uint16_t)(current_colony_offset));
    c = colony[1];
    a -= c;
    a += gy_or_y;
    rel_y = a;
    /* @casm form=dec */ --a;
    /* @casm form=dec */ --a;
    {
      /* @casm loc=ax */ int16_t t;
      a = (/* @casm order=rtl */ check_bounds_2d(/* @casm form=dec */ ((rel_x = (t = (int16_t)row[0] - (c = colony[0]) + gx_or_x)) - 2), a));
    }
  }
  /* @casm form=or */ if (a == 0) goto next_grid_column;
  if (rel_x < 0) goto next_grid_column;
  if (rel_x >= 5) goto next_grid_column;
  if (rel_y < 0) goto next_grid_column;
  if (rel_y >= 5) goto next_grid_column;
  if (gx_or_x != 2) goto check_colony_worked_tile;
  if (gy_or_y == 2) goto block_colony_tile;
check_colony_worked_tile:
  {
    /* @casm loc=al */ int8_t field = get_colony_field_70(gx_or_x, gy_or_y);
    /* @casm form=or */ if (field < 0) goto next_grid_column;
  }
block_colony_tile:
  i = gy_or_y;
  a = i;
  i <<= 2;
  i += a;
  i += gx_or_x;
  grid_offset = i;
  grid[i] = 1;
  /* @casm branch=near */ goto next_grid_column;
next_grid_row:
  /* @casm form=inc */ ++gy_or_y;
check_grid_row:
  if (gy_or_y >= 5) goto next_colony;
  gx_or_x = 0;
  /* @casm branch=near pad=nop */ goto check_grid_column;
next_colony:
  /* @casm form=inc */ ++idx;
check_colony_scan:
  a = colony_count;
  if (idx >= a) goto begin_village_terrain_scan;
  select_colony(idx);
  gy_or_y = 0;
  /* @casm pad=nop */ goto check_grid_row;
/* Score unclaimed terrain in the 5-by-5 village neighborhood. */
begin_village_terrain_scan:
  row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  a = row[1];
  /* @casm form=dec */ --a;
  /* @casm form=dec */ --a;
  gy_or_y = a;
  /* @casm branch=near pad=nop */ goto check_terrain_row;
score_boreal_forest:
  /* @casm form=inc */ ++boreal_forest_score;
score_cold_terrain:
  cold_factor += 2;
  /* @casm branch=near */ goto next_terrain_column;
check_ocean_terrain:
  if (terrain_type == TERRAIN_OCEAN) goto accumulate_ocean_score;
  if (terrain_type != TERRAIN_HIGH_SEAS) goto check_open_terrain;
accumulate_ocean_score:
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  a = row[2];
  /* @casm form=inc */ ++a;
  ocean_accum += a;
check_ocean_accumulator:
  /* @casm branch=near */ if (ocean_accum < 3) goto next_terrain_column;
  food_terrain_score += 2;
  ocean_accum -= 3;
  goto check_ocean_accumulator;
check_open_terrain:
  /* @casm branch=near */ if (terrain_type >= 8) goto next_terrain_column;
  if (terrain_type == 5) {
    sugar_score += 4;
  }
  if (terrain_type == 7) {
    sugar_score += 2;
  }
  if (terrain_type == 4) {
    tobacco_score += 4;
  }
  if (terrain_type == 6) {
    tobacco_score += 2;
  }
  if (terrain_type == 3) {
    cotton_score += 4;
  }
  if (terrain_type == 0) {
    ore_terrain_score += 2;
  }
  if (terrain_type == 2) {
    /* @casm form=inc */ ++cotton_score;
    food_terrain_score += 2;
  }
  if (terrain_type <= 1) goto check_tundra_terrain;
  food_terrain_score += 2;
  if (terrain_type >= 6) goto score_ore_terrain;
  /* @casm form=inc */ ++food_terrain_score;
  /* @casm branch=near */ if (((uint8_t)terrain_type & 4) == 0) goto score_cold_terrain;
  warm_factor += 2;
  goto next_terrain_column;
score_ore_terrain:
  /* @casm form=inc */ ++ore_terrain_score;
  /* @casm pad=nop */ goto next_terrain_column;
check_tundra_terrain:
  if (terrain_type != 1) goto check_arctic_terrain;
  warm_factor += 4;
  goto next_terrain_column;
check_arctic_terrain:
  if (terrain_type != 0) goto next_terrain_column;
  cold_factor += 3;
next_terrain_column:
  /* @casm form=inc */ ++gx_or_x;
check_terrain_column:
  row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  a = row[0];
  /* @casm form=inc */ ++a;
  /* @casm form=inc */ ++a;
  /* @casm branch=near */ if (a < gx_or_x) goto next_terrain_row;
  a = check_bounds_2d(gx_or_x, gy_or_y);
  /* @casm form=or */ if (a == 0) goto next_terrain_column;
  row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  a = row[1];
  a -= gy_or_y;
  a = -a;
  /* @casm form=inc */ ++a;
  /* @casm form=inc */ ++a;
  rel_y = a;
  c = a;
  a <<= 2;
  a += c;
  c = row[0];
  c -= gx_or_x;
  c = -c;
  /* @casm form=inc */ ++c;
  /* @casm form=inc */ ++c;
  rel_x = c;
  a += c;
  grid_offset = a;
  i = a;
  if (grid[i] != 0) goto next_terrain_column;
  a = get_terrain_type_ex(gx_or_x, gy_or_y);
  terrain_type = a;
  if (a == 27) {
    /* @casm form=inc */ ++silver_sites;
  }
  if (a == 28) {
    /* @casm form=inc */ ++ore_sites;
  }
  if (a == 24) {
    cold_factor += 4;
  }
  if (a < 8) goto check_second_forest_range;
  if (a < 16) goto score_forest_food;
check_second_forest_range:
  /* @casm branch=near */ if (a < 16) goto check_ocean_terrain;
  /* @casm branch=near */ if (a >= 24) goto check_ocean_terrain;
score_forest_food:
  /* @casm form=inc */ ++food_terrain_score;
  if (a < 8) goto decode_second_forest_range;
  if (a >= 16) goto decode_second_forest_range;
  a -= 8;
  base_terrain = a;
decode_second_forest_range:
  if (terrain_type < 16) goto check_forest_climate;
  if (terrain_type >= 24) goto check_forest_climate;
  a = terrain_type;
  a -= 16;
  base_terrain = a;
check_forest_climate:
  /* @casm branch=near */ if (base_terrain < 3) goto score_boreal_forest;
  /* @casm form=inc */ ++temperate_forest_score;
  /* @casm form=inc */ ++warm_factor;
  if (base_terrain == 5) {
    sugar_score += 2;
  }
  if (base_terrain == 4) {
    tobacco_score += 2;
  }
  /* @casm branch=near */ if (base_terrain != 3) goto next_terrain_column;
  cotton_score += 2;
  /* @casm branch=near */ goto next_terrain_column;
next_terrain_row:
  /* @casm form=inc */ ++gy_or_y;
check_terrain_row:
  a = row[1];
  /* @casm form=inc */ ++a;
  /* @casm form=inc */ ++a;
  if (a < gy_or_y) goto calculate_population_factors;
  a = row[0];
  /* @casm form=dec */ --a;
  /* @casm form=dec */ --a;
  gx_or_x = a;
  /* @casm branch=near pad=nop */ goto check_terrain_column;
calculate_population_factors:
  a = row[4];
  /* @casm form=inc */ ++a;
  pop_plus1 = a;
  c = a;
  a = a * c;
  pop_sq = a;
  idx = 0;
  do {
    /* @casm form=sub-zero */ a = 0;
    b = idx;
    b <<= 1;
    *(int16_t *)(native_trade_buy_demand_bytes + b) = a;
    *(int16_t *)(native_trade_sell_supply_bytes + b) = a;
    /* @casm form=inc */ ++idx;
  } while (idx < 16);
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  {
    /* @casm loc=ah */ uint8_t level_hi = (uint8_t)((uint16_t)a >> 8);
    /* @casm loc=al */ uint8_t level = row[2];
    c = casm_make16(level_hi, level);
    a = level;
  }
  i = 7;
  i -= a;
  a += pop_plus1;
  a = a * food_terrain_score;
  a = a / i;
  native_trade_sell_supply[CARGO_FOOD] += a;
  tech_or_cargo_offset = c;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)c;
    if (shift > 1) {
      shift = 1;
    } else {
      /* @casm form=sub-zero */ shift = 0;
    }
    a = pop_sq;
    a <<= 2;
    a >>= shift;
  }
  native_trade_buy_demand[CARGO_FOOD] = a;
  if ((uint8_t)tech_or_cargo_offset < 1) goto calculate_terrain_supply;
  if ((uint8_t)tech_or_cargo_offset >= 2) {
    a = *(int16_t *)(row + 12);
    b = current_colony_id;
    {
      /* @casm loc=cl */ uint8_t villages = nation_village_count_by_offset[b];
      /* @casm loc=dl */ uint8_t m = (uint8_t)-(int16_t)(villages < 1);
      villages -= 1;
      m = ~m;
      villages &= m;
      villages += 1;
      c = villages;
    }
    village_count_snapshot = c;
    a = a / c;
    native_trade_sell_supply[CARGO_SILVER] = a;
    a = silver_sites;
    a <<= 2;
    silver_yield_snapshot = a;
    if ((uint8_t)tech_or_cargo_offset > 2) {
      a <<= 1;
      silver_yield_snapshot = a;
    }
    native_trade_sell_supply[CARGO_SILVER] += a;
  }
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if (row[2] < 1) goto calculate_terrain_supply;
  a = ore_sites;
  a <<= 1;
  a += silver_sites;
  a += ore_terrain_score;
  native_trade_sell_supply[CARGO_ORE] += a;
calculate_terrain_supply:
  a = boreal_forest_score;
  a <<= 1;
  c = temperate_forest_score;
  c >>= 1;
  a += c;
  c = row[2];
  d = c;
  /* @casm form=inc */ ++c;
  i = d;
  a = a / c;
  native_trade_sell_supply[CARGO_FURS] += a;
  {
    /* @casm wide=dx:ax */ int32_t w;
    a = native_trade_sell_supply[CARGO_FURS];
    a += i;
    a <<= 1;
    w = a;
    d = (int16_t)(w >> 16);
    a = (int16_t)w;
    a ^= d;
    a -= d;
    a >>= 2;
    a ^= d;
    a -= d;
  }
  a <<= 1;
  native_trade_sell_supply[CARGO_COATS] = a;
  a = tobacco_score;
  native_trade_sell_supply[CARGO_TOBACCO] += a;
  a = sugar_score;
  native_trade_sell_supply[CARGO_SUGAR] += a;
  a = i;
  a += pop_plus1;
  a = a * pop_plus1;
  c = warm_factor;
  c >>= 1;
  a += c;
  a += cold_factor;
  native_trade_buy_demand[CARGO_CLOTH] = a;
  a = i;
  c = cotton_score;
  native_trade_sell_supply[CARGO_COTTON] += c;
  a += native_trade_sell_supply[CARGO_COTTON];
  {
    /* @casm wide=dx:ax */ int32_t w;
    a <<= 1;
    w = a;
    d = (int16_t)(w >> 16);
    a = (int16_t)w;
    a ^= d;
    a -= d;
    a >>= 2;
    a ^= d;
    a -= d;
  }
  a <<= 1;
  native_trade_sell_supply[CARGO_CLOTH] = a;
  a += warm_factor;
  native_trade_buy_demand[CARGO_COTTON] = a;
  a = 6;
  a -= i;
  a = a * pop_plus1;
  c = cold_factor;
  c <<= 1;
  a += c;
  a += 5;
  native_trade_buy_demand[CARGO_TOBACCO] = a;
  a = pop_plus1;
  a <<= 1;
  a -= i;
  a += 7;
  a <<= 1;
  native_trade_buy_demand[CARGO_CIGARS] = a;
  a = cold_factor;
  a <<= 3;
  a += native_trade_sell_supply[CARGO_FURS];
  native_trade_buy_demand[CARGO_COATS] = a;
  a = i;
  i <<= 1;
  i += pop_plus1;
  i <<= 1;
  i += warm_factor;
  i <<= 1;
  native_trade_buy_demand[CARGO_RUM] = i;
  c = pop_plus1;
  c += 3;
  d = a;
  /* @casm form=inc */ ++a;
  /* @casm form=inc */ ++a;
  i = d;
  a = a * c;
  a += 8;
  native_trade_buy_demand[CARGO_GOODS] = a;
  a = i;
  a = a * pop_plus1;
  {
    /* @casm loc=cl */ uint8_t shift;
    c = cold_factor;
    c >>= 1;
    shift = (uint8_t)c;
    /* @casm form=inc */ ++shift;
    a <<= shift;
  }
  native_trade_buy_demand[CARGO_TOOLS] = a;
  a = (int8_t)row[7];
  a -= 7;
  a = -a;
  a -= i;
  a <<= 2;
  native_trade_buy_demand[CARGO_MUSKETS] = a;
  a = *(int16_t *)(row + 10);
  {
    /* @casm loc=di */ int16_t nation = current_colony_id;
    /* @casm loc=cl */ uint8_t villages = nation_village_count_by_offset[nation];
    villages >>= 1;
    c = villages;
  }
  /* @casm form=inc */ ++c;
  a = a / c;
  native_trade_sell_supply[CARGO_HORSES] = a;
  a = (int8_t)row[8];
  a -= 9;
  a = -a;
  a -= i;
  a <<= 2;
  native_trade_buy_demand[CARGO_HORSES] = a;
  /* @casm form=sub-zero */ a = 0;
  native_trade_sell_supply[CARGO_MUSKETS] = a;
  idx = a;
  goto check_cargo_adjustment;
adjust_trade_by_cargo:
  b = idx;
  b <<= 1;
  i = b;
  a = (/* @casm order=rtl stage=after-push */ clamp_value(*(int16_t *)(native_trade_buy_demand_bytes + b), 0, 50));
  *(int16_t *)(native_trade_buy_demand_bytes + i) = a;
  /* @casm form=inc */ ++idx;
check_cargo_adjustment:
  if (idx < 16) goto adjust_trade_by_cargo;
  row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  if ((row[3] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    idx = 0;
    do {
      b = idx;
      b <<= 1;
      *(int16_t *)(native_trade_buy_demand_bytes + b) <<= 1;
      /* @casm form=inc */ ++idx;
    } while (idx <= 7);
    idx = 13;
    do {
      b = idx;
      b <<= 1;
      a = *(int16_t *)(native_trade_buy_demand_bytes + b);
      a >>= 1;
      *(int16_t *)(native_trade_buy_demand_bytes + b) += a;
      /* @casm form=inc */ ++idx;
    } while (idx <= 15);
    idx = 7;
    do {
      b = idx;
      b <<= 1;
      *(int16_t *)(native_trade_sell_supply_bytes + b) <<= 1;
      /* @casm form=inc */ ++idx;
    } while (idx < 16);
  }
  idx = 0;
  /* @casm branch=near pad=nop */ goto inspect_trade_balance;
adjust_negative_trade_balance:
  /* @casm form=or */ if (d >= 0) goto check_trade_debug_output;
  a = d;
  a += 50;
  c = 100;
  a = a / c;
  a <<= 1;
  b = idx;
  b <<= 1;
  *(int16_t *)(native_trade_sell_supply_bytes + b) += a;
check_trade_debug_output:
  if ((ovl12_debug_flags & 4) == 0) goto clamp_trade_tables;
  b = idx;
  b <<= 1;
  if (*(int16_t *)(native_trade_sell_supply_bytes + b) != 0) goto display_trade_debug_line;
  if (*(int16_t *)(native_trade_buy_demand_bytes + b) == 0) goto clamp_trade_tables;
display_trade_debug_line:
  b = idx;
  b <<= 1;
  (/* @casm order=rtl */ ovl12_format_trade_line(text, 0x154b,
      find_nth_string_in_buf(*(uint16_t *)(ovl12_cargo_name_bytes + b)),
      *(int16_t *)(native_trade_sell_supply_bytes + b), *(int16_t *)(native_trade_buy_demand_bytes + b)));
  (/* @casm order=rtl */ ovl12_draw_trade_text((uint8_t far *)text, 1, (/* @casm form=inc */ (idx + 1)) << 3, 15));
clamp_trade_tables:
  b = idx;
  b <<= 1;
  a = *(int16_t *)(native_trade_sell_supply_bytes + b);
  adjusted_demand = a;
  a = *(int16_t *)(native_trade_buy_demand_bytes + b);
  a >>= 1;
  *(int16_t *)(native_trade_sell_supply_bytes + b) -= a;
  tech_or_cargo_offset = b;
  if (shortage > 0) {
    a = 1;
  } else {
    /* @casm form=sub-zero */ a = 0;
  }
  if (a < *(int16_t *)(native_trade_sell_supply_bytes + b)) {
    a = *(int16_t *)(native_trade_sell_supply_bytes + b);
  }
  *(int16_t *)(native_trade_sell_supply_bytes + b) = a;
  if (surplus <= 0) goto clear_demand_floor;
  a = 1;
  /* @casm pad=nop */ goto apply_demand_floor;
clear_demand_floor:
  /* @casm form=sub-zero */ a = 0;
apply_demand_floor:
  c = adjusted_demand;
  c >>= 1;
  b = tech_or_cargo_offset;
  *(int16_t *)(native_trade_buy_demand_bytes + b) -= c;
  c = *(int16_t *)(native_trade_buy_demand_bytes + b);
  if (c < a) {
    c = a;
  }
  *(int16_t *)(native_trade_buy_demand_bytes + b) = c;
  /* @casm form=inc */ ++idx;
inspect_trade_balance:
  if (idx >= 16) goto finish_trade_evaluation;
  b = idx;
  b <<= 1;
  a = *(int16_t *)(native_trade_sell_supply_bytes + b);
  shortage = a;
  a = *(int16_t *)(native_trade_buy_demand_bytes + b);
  surplus = a;
  c = b;
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  i = c;
  d = *(int16_t *)(row + i + 14);
  trade_balance = d;
  /* @casm branch=near form=or */ if (d <= 0) goto adjust_negative_trade_balance;
  a = -50;
  a -= d;
  b = 100;
  a = a / b;
  a <<= 1;
  a += surplus;
  *(int16_t *)(native_trade_buy_demand_bytes + i) = a;
  /* @casm branch=near pad=nop */ goto check_trade_debug_output;
finish_trade_evaluation:
  if ((ovl12_debug_flags & 4) == 0) goto done;
  load_and_draw_image(0, 0, /* @casm form=sub-zero */ 0, 200, 320, 0);
  read_key();
done:
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x97C0 note="Cargo name string ids." */
extern int16_t vt_cargo_name_table[];
#else
#define vt_cargo_name_table (((int16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9340 note="Haggle tier string ids." */
extern int16_t vt_tier_name_table[];
#else
#define vt_tier_name_table (((int16_t *)(void *)(g_dos_ds + 0x9340)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC note="Per-nation cargo bytes, row stride 16." */
extern uint8_t vt_nation_cargo_bytes[];
#else
#define vt_nation_cargo_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB4 */
extern int32_t vt_display_value_b;
#else
#define vt_display_value_b ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9CB4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB8 */
extern int32_t vt_display_value_c;
#else
#define vt_display_value_c ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9CB8))->v))
#endif
/* @casm-mem addr=0x3146 */
#ifdef __CASM__
/* @casm-mem addr=0x3146 note="Unit.type, addressed by 28-byte unit offset." */
extern uint8_t visit_unit_type_by_offset[];
#else
#define visit_unit_type_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3150 */
extern uint8_t vt_unit_holds_bytes[];
#else
#define vt_unit_holds_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3158 */
extern uint8_t vt_unit_hold4_bytes[];
#else
#define vt_unit_hold4_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x14)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 note="UnitTypeProps.cargo_capacity by 14-byte offset." */
extern uint8_t vt_unittype_capacity_bytes[];
#else
#define vt_unittype_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
/* @casm-mem addr=0x087C */
/* @casm-mem addr=0x087C */
#ifdef __CASM__
/* @casm-mem addr=0x087C note="Resource file key GAME." */
extern uint8_t ovl12_game_section[];
#else
#define ovl12_game_section (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1556 */
extern uint8_t vt_str_tradewhich[];
#else
#define vt_str_tradewhich (((uint8_t *)(void *)(g_dos_ds + 0x1556)))
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=ax,dx,bx */
extern uint32_t vt_load_dialog(uint8_t *key, uint16_t variant, uint8_t *section);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern uint32_t vt_append_choice(uint32_t dialog, uint8_t far *text, int16_t identifier);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t vt_run_dialog(uint32_t dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void vt_free_dialog(uint32_t dialog);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void vt_append_cargo_name(uint8_t *buf, int16_t fmt_id);
/* @casm-mem addr=0x8832 */
/* @casm-mem addr=0x8832 */
#ifdef __CASM__
/* @casm-mem addr=0x8832 note="Nation.gold, addressed by the 316-byte nation offset." */
extern uint8_t ovl12_nation_gold_bytes[];
#else
#define ovl12_nation_gold_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2A)))
#endif
/* @casm-stub addr=0x181F:0x09AE cc=far-caller */
extern void vt_report_coordinate_words(int16_t field, uint16_t low, uint16_t high);
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax */
extern void vt_sort_words(uint16_t count, uint16_t keys_offset, uint16_t keys_segment, uint16_t data_offset, uint16_t data_segment);
#else
#define vt_sort_words sorted_insert_words
#endif
/* ovl_12_thunk_244C: ; resident image 0x1A63C; target 0000:2820 */

/* Handle village trade, including cargo selection, prices, gifts and bargaining. */
/* @casm-func addr=0x2820 seg=0x0000 size=3451 cc=far-caller save-regs=di,si locals="int16_t price_copy, int16_t offer_quantity, int16_t is_human, uint8_t dialog_text[80], int16_t cargo_index, int16_t base_price_factor, int16_t choice, int16_t offer_index, int16_t price_saved, uint32_t dialog, int16_t orig_food_supply, int16_t cargo_amount, int16_t haggle_accepted, uint8_t sorted_buy_idx[16], int16_t hold_slot, int16_t trade_penalty, int16_t price_modifier, int16_t revised_price, int16_t sorted_offer_index, int16_t haggle_count, uint8_t sorted_sell_idx[16], uint8_t purchase_dialog_key[40], int16_t cargo_slot, int16_t bargaining_room, int16_t allow_buy_phase, int16_t cargo_type, int16_t price_tier, int16_t best_offer_score, int16_t asking_price, int16_t tension_and_offer_slots[4], int16_t sale_value, int16_t purchase_value" */
void ovl12_trade_with_village(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation) {
  /* @casm loc=stack init=uninit */ int16_t price_copy;
  /* @casm loc=stack init=uninit */ int16_t offer_quantity;
  /* @casm loc=stack init=uninit */ int16_t is_human;
  /* @casm loc=stack init=uninit */ uint8_t dialog_text[80];
  /* @casm loc=stack init=uninit */ int16_t cargo_index;
  /* @casm loc=stack init=uninit */ int16_t base_price_factor;
  /* @casm loc=stack init=uninit */ int16_t choice;
  /* @casm loc=stack init=uninit */ int16_t offer_index;
  /* @casm loc=stack init=uninit */ int16_t price_saved;
  /* @casm wide=stack init=uninit */ uint32_t dialog;
  /* @casm loc=stack init=uninit */ int16_t orig_food_supply;
  /* @casm loc=stack init=uninit */ int16_t cargo_amount;
  /* @casm loc=stack init=uninit */ int16_t haggle_accepted;
  /* @casm loc=stack init=uninit */ uint8_t sorted_buy_idx[16];
  /* @casm loc=stack init=uninit */ int16_t hold_slot;
  /* @casm loc=stack init=uninit */ int16_t trade_penalty;
  /* @casm loc=stack init=uninit */ int16_t price_modifier;
  /* @casm loc=stack init=uninit */ int16_t revised_price;
  /* @casm loc=stack init=uninit */ int16_t sorted_offer_index;
  /* @casm loc=stack init=uninit */ int16_t haggle_count;
  /* @casm loc=stack init=uninit */ uint8_t sorted_sell_idx[16];
  /* @casm loc=stack init=uninit */ uint8_t purchase_dialog_key[40];
  /* @casm loc=stack init=uninit */ int16_t cargo_slot;
  /* @casm loc=stack init=uninit */ int16_t bargaining_room;
  /* @casm loc=stack init=uninit */ int16_t allow_buy_phase;
  /* @casm loc=stack init=uninit */ int16_t cargo_type;
  /* @casm loc=stack init=uninit */ int16_t price_tier;
  /* @casm loc=stack init=uninit */ int16_t best_offer_score;
  /* @casm loc=stack init=uninit */ int16_t asking_price;
  /* @casm loc=stack init=uninit */ int16_t tension_and_offer_slots[4];
  /* @casm loc=stack init=uninit */ int16_t sale_value;
  /* @casm loc=stack init=uninit */ int16_t purchase_value;
  /* @casm loc=ax init=uninit */ int16_t a;
  /* @casm loc=bx init=uninit */ int16_t b;
  /* @casm loc=cx init=uninit */ int16_t c;
  /* @casm loc=si init=uninit */ int16_t i;
  /* @casm loc=di init=uninit */ int16_t j;
  cargo_type = -1;
  allow_buy_phase = 1;
  if (nation_index < 0) goto mark_nonhuman_trader;
  if (nation_index >= EUROPEAN_NATION_COUNT) goto mark_nonhuman_trader;
  if (Player[nation_index].control != 0) goto mark_nonhuman_trader;
  is_human = 1;
  goto check_trade_music;
mark_nonhuman_trader:
  is_human = 0;
check_trade_music:
  if (is_human == 0) goto check_trader_unit_type;
  a = random_in_range(0, 3);
  if (/* @casm form=or */ a != 0) goto check_trader_unit_type;
  set_word_009A(5);
  if (current_colony_id == 0) {
    set_word_009A(7);
  }
  if (current_colony_id != 1) goto check_trader_unit_type;
  set_word_009A(6);
check_trader_unit_type:
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto reset_land_cargo_hold;
  if (visit_unit_type_by_offset[b] <= UNIT_TYPE_SHIP_MAX) goto begin_cargo_order;
reset_land_cargo_hold:
  b = (unit_index * UNIT_STRIDE);
  vt_unit_hold4_bytes[b] = 0;
begin_cargo_order:
  cargo_slot = 0;
  do {
    {
      /* @casm loc=al */ uint8_t n = (uint8_t)cargo_slot;
      i = cargo_slot;
      sorted_buy_idx[i] = n;
      sorted_sell_idx[i] = n;
    }
    /* @casm form=inc */ ++cargo_slot;
  } while (cargo_slot < 16);
  call_palette_update(ovl12_rng_seed_word);
  (ovl12_evaluate_native_trade_via_thunk());
  a = trade_food_supply;
  orig_food_supply = a;
  trade_food_supply = 0;
  a = trade_goods_supply;
  if (orig_food_supply > a) {
    trade_food_demand = 0;
  }
  {
    /* @casm loc=ax */ uint8_t *order_address = sorted_sell_idx;
    (/* @casm order=rtl */ vt_sort_words(16, (uint16_t)0x9e78, dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  cargo_slot = 1;
exclude_top_supply_from_demand:
  {
    /* @casm loc=bx form=lea */ uint8_t *p = &sorted_sell_idx[16];
    /* @casm loc=al */ int8_t v;
    p -= cargo_slot;
    v = (int8_t)*p;
    /* @casm loc=cl form=wide-copy */ int8_t cv = v;
    a = v;
    i = a;
    i <<= 1;
    *(int16_t *)(native_trade_buy_demand_bytes + i) = 0;
    if (/* @casm form=or */ cv != 0) goto next_top_supply;
    *p = 12;
  }
next_top_supply:
  /* @casm form=inc */ ++cargo_slot;
  if (cargo_slot <= 3) goto exclude_top_supply_from_demand;
  /* @casm branch=near */ if (nation_index < 0) goto return_trade;
  b = (unit_index * UNIT_STRIDE);
  /* @casm branch=near */ if (vt_unit_holds_bytes[b] == 0) goto read_trade_tension;
  hold_slot = 0;
  /* @casm branch=near */ if (vt_unit_holds_bytes[b] <= 1) goto read_selected_cargo;
  if (is_human != 0) goto build_hold_dialog;
  a = vt_unit_holds_bytes[b];
  /* @casm form=dec */ --a;
  a = random_in_range(0, a);
  /* @casm branch=near */ goto store_hold_choice;
build_hold_dialog:
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ovl12_game_section;
    /* @casm wide=dx:ax */ uint32_t dlg = (/* @casm form=sub-zero stage=before-push */ vt_load_dialog(
      /* @casm form=lea */ vt_str_tradewhich, 0, section));
    dialog = dlg;
    if (/* @casm form=or */ dlg == 0) {
      /* @casm branch=near */ goto finalize_trade_alarm;
    }
  }
  cargo_slot = 0;
  goto check_hold_choices;
add_hold_choice:
  a = get_sorted_pos(unit_index, cargo_slot);
  cargo_type = a;
  (/* @casm order=rtl */ crt_format_word_into_buffer((cargo_amount = get_nibble(unit_index, cargo_slot)), dialog_text, 10));
  ovl_dispatch_50(dialog_text);
  (/* @casm order=rtl */ vt_append_cargo_name(dialog_text, vt_cargo_name_table[cargo_type]));
  (/* @casm order=rtl */ vt_append_choice(dialog, (uint8_t far *)dialog_text, /* @casm form=inc */ cargo_slot + 1));
  /* @casm form=inc */ ++cargo_slot;
check_hold_choices:
  {
    /* @casm loc=ax */ int16_t holds = Unit[unit_index].holds_occupied;
    /* @casm branch=near */ if (holds > cargo_slot) goto add_hold_choice;
  }
  (/* @casm order=rtl */ vt_append_choice(dialog, find_nth_string_in_buf(ovl12_str_id_trade_none), 99));
  a = vt_run_dialog(dialog);
  choice = a;
  vt_free_dialog(dialog);
  /* @casm branch=near */ if (choice == 0) goto finalize_trade_alarm;
  /* @casm branch=near */ if (choice == 99) goto finalize_trade_alarm;
  a = choice;
  /* @casm form=dec */ --a;
store_hold_choice:
  hold_slot = a;
read_selected_cargo:
  a = get_sorted_pos(unit_index, hold_slot);
  cargo_type = a;
  a = get_nibble(unit_index, hold_slot);
  cargo_amount = a;
read_trade_tension:
  a = get_2d_table_word(current_colony_id, nation_index);
  tension_and_offer_slots[0] = a;
  /* @casm branch=near */ if (cargo_type < 0) goto check_remaining_cargo_capacity;
  /* @casm branch=near */ if (is_human == 0) goto calculate_sale_price;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    a = (int8_t)row[8];
    if (a == cargo_type) goto display_sale_cargo;
    a = (int8_t)row[9];
    if (a == cargo_type) goto display_sale_cargo;
  }
  b = cargo_type;
  b <<= 1;
  /* @casm branch=near */ if (*(int16_t *)(native_trade_buy_demand_bytes + b) != 0) goto check_sale_lockout;
display_sale_cargo:
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, vt_cargo_name_table[cargo_type]));
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    if ((int8_t)row[8] < 0) goto check_last_sold;
    a = (int8_t)row[8];
  }
  b = a;
  b <<= 1;
  *(int16_t *)(native_trade_buy_demand_bytes + b) = 0;
check_last_sold:
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    if ((int8_t)row[9] < 0) goto sort_village_demand;
    a = (int8_t)row[9];
  }
  b = a;
  b <<= 1;
  *(int16_t *)(native_trade_buy_demand_bytes + b) = 0;
sort_village_demand:
  {
    /* @casm loc=ax */ uint8_t *order_address = sorted_buy_idx;
    (/* @casm order=rtl */ vt_sort_words(16, (uint16_t)0x9e58, dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  a = (int8_t)sorted_buy_idx[15];
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
  current_tribe->state |= TRIBE_STATE_FLAG_VISITED;
#ifndef __CASM__
  col_patch_record_village_visit(ovl12_current_tribe_index, -1, a);
#endif
#endif
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  a = (int8_t)sorted_buy_idx[14];
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(2, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  a = (int8_t)sorted_buy_idx[13];
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(3, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1561)), current_colony_id));
trade_refused:
  /* @casm branch=near */ goto finalize_trade_alarm;
check_sale_lockout:
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    a = (int8_t)row[7];
    if (a != cargo_type) goto calculate_sale_price;
  }
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x156a)), current_colony_id));
  /* @casm pad=nop */ goto trade_refused;
calculate_sale_price:
  a = random_in_range(1, 5);
  price_modifier = a;
  base_price_factor = 6;
  if (cargo_type > CARGO_HORSES) {
    base_price_factor = 7;
  }
  if (cargo_type == CARGO_GOODS) {
    a = random_in_range(0, 7);
    base_price_factor -= a;
  }
  if (cargo_type == CARGO_MUSKETS) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      a = (int8_t)row[7];
    }
    a -= 12;
    a = -a;
    base_price_factor += a;
  }
  if (cargo_type == CARGO_HORSES) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      a = (int8_t)row[8];
    }
    a -= 10;
    a = -a;
    base_price_factor += a;
  }
  if (cargo_type == CARGO_TOOLS) {
    /* @casm form=inc */ ++base_price_factor;
  }
  a = (/* @casm order=rtl */ get_percent_tier(tension_and_offer_slots[0]));
  a <<= 1;
  trade_penalty = a;
  if (cargo_type == CARGO_MUSKETS) goto clear_arms_trade_penalty;
  if (cargo_type != CARGO_HORSES) goto apply_demand_discount;
clear_arms_trade_penalty:
  trade_penalty = 0;
apply_demand_discount:
  b = cargo_type;
  b <<= 1;
  if (*(int16_t *)(native_trade_buy_demand_bytes + b) >= 20) {
    trade_penalty >>= 1;
  }
  a = base_price_factor;
  c = difficulty;
  a -= c;
  a -= trade_penalty;
  a += price_modifier;
  a += 4;
  a <<= 1;
  sale_value = a;
  b = cargo_type;
  b <<= 1;
  a *= *(int16_t *)(native_trade_buy_demand_bytes + b);
  if (/* @casm form=or */ a < 0) {
    /* @casm form=sub-zero */ a = 0;
  }
  c = a;
  a = price_modifier;
  {
    /* @casm loc=dx */ int16_t base = a;
    a <<= 2;
    a += base;
  }
  a += c;
  {
    /* @casm wide=dx:ax */ int32_t dividend = (int32_t)a * cargo_amount;
    i = b;
    a = (int16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide(dividend, 100L));
  }
  {
    /* @casm wide=dx:ax */ int32_t extended = a;
    /* @casm loc=dx */ int16_t sign = (int16_t)(extended >> 16);
    a = (int16_t)extended;
    a -= sign;
    a >>= 1;
  }
  if (a < 1) {
    a = 1;
  }
  price_saved = a;
  a = *(int16_t *)(native_trade_buy_demand_bytes + i);
  a -= trade_penalty;
  a += 4;
  c = 10;
  b = a;
  a = a / c;
  if (a > 3) {
    a = 3;
  }
  price_tier = a;
  j = b;
  a = (/* @casm stage=after-push */ random_in_range(0, 1));
  j >>= 2;
  a += j;
  bargaining_room = a;
  a = cargo_amount;
  offer_quantity = a;
  a = *(int16_t *)(native_trade_buy_demand_bytes + i);
  /* @casm form=inc */ ++a;
  a <<= 2;
  a += price_saved;
  asking_price = a;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, vt_tier_name_table[price_tier]));
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, *(int16_t *)(ovl12_cargo_name_bytes + i)));
  haggle_count = 0;
  (/* @casm order=rtl */ crt_strcpy(purchase_dialog_key, casm_ds_u8_ptr((uint16_t)(0x1575))));
offer_sale_price:
  haggle_accepted = 0;
  a = price_saved;
  mission_display_year = (int32_t)a;
  a = asking_price;
  vt_display_value_b = (int32_t)a;
  {
    /* @casm loc=al */ uint8_t digit = (uint8_t)haggle_count;
    digit += 0x30;
    purchase_dialog_key[5] = digit;
  }
  if (is_human == 0) goto choose_ai_sale_response;
  a = ovl_23_thunk_119C__far_191F_019C(purchase_dialog_key, current_colony_id);
  choice = a;
  goto dispatch_sale_response;
choose_ai_sale_response:
  choice = 1;
  if (tension_and_offer_slots[0] < 50) goto dispatch_sale_response;
  choice = 3;
dispatch_sale_response:
  a = choice;
  if ((/* @casm form=dec */ --a) == 0) goto complete_sale;
  /* @casm branch=near */ if ((/* @casm form=dec */ --a) == 0) goto haggle_sale_price;
  /* @casm branch=near */ if ((/* @casm form=dec */ --a) == 0) goto check_gift_response;
  /* @casm branch=near */ goto disable_buy_phase;
complete_sale:
  sorted_list_reindex(unit_index, hold_slot);
  {
    /* @casm wide=dx:ax */ int32_t delta = price_saved;
    Nation[nation_index].gold += delta;
  }
  a = nibble_table_base;
  i = cargo_type;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    *(int16_t *)(row + i + 14) += a;
  }
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[7] = 0xff;
  }
  if (bargaining_room <= 0) goto update_sale_history;
  (/* @casm order=rtl */ trade_overlay_apply_credit(current_colony_id, nation_index, -(bargaining_room << 1), 0));
  a = nibble_table_base;
  i = nation_index;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    *(int16_t *)(row + i + 10) -= a;
    c = *(int16_t *)(row + i + 10);
    if (/* @casm form=or */ c < 0) {
      /* @casm form=sub-zero */ c = 0;
    }
    *(int16_t *)(row + i + 10) = c;
    if (a != 100) goto update_sale_history;
    *(int16_t *)(row + i + 10) = 0;
  }
update_sale_history:
  if (unit_index == 15) goto clear_last_bought;
  if (unit_index == 8) goto clear_last_bought;
  {
    /* @casm loc=al */ uint8_t cargo = (uint8_t)cargo_type;
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[8] = cargo;
  }
  goto check_musket_sale;
clear_last_bought:
  current_tribe->last_cargo_bought = 0xff;
check_musket_sale:
  if (cargo_type != CARGO_MUSKETS) goto check_horse_sale;
  if (cargo_amount >= 25) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm form=inc */ ++row[7];
    }
  }
  if (cargo_amount < 50) goto check_horse_sale;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=inc */ ++row[7];
  }
check_horse_sale:
  if (cargo_type != CARGO_HORSES) goto repeat_sale_offer;
  a = cargo_amount;
  a >>= 2;
  b = current_colony_row_ptr;
  *(int16_t *)(casm_ds_u8_ptr((uint16_t)(b)) + 10) += a;
  if (cargo_amount >= 25) {
    /* @casm form=inc */ ++(casm_ds_u8_ptr((uint16_t)(b)))[8];
  }
  if (cargo_amount < 50) goto repeat_sale_offer;
  b = current_colony_row_ptr;
add_horse_stock:
  /* @casm form=inc */ ++(casm_ds_u8_ptr((uint16_t)(b)))[8];
repeat_sale_offer:
  /* @casm branch=near */ if (haggle_accepted != 0) goto offer_sale_price;
check_remaining_cargo_capacity:
  {
    /* @casm loc=bl */ uint8_t utype;
    b = (unit_index * UNIT_STRIDE);
    a = b;
    utype = visit_unit_type_by_offset[b];
    i = a;
    a = vt_unit_holds_bytes[i];
    b = utype;
    c = b;
    b <<= 1;
    b += c;
    b <<= 1;
    b += c;
    b <<= 1;
    c = vt_unittype_capacity_bytes[b];
    c -= a;
    if (c >= 1) goto check_buy_phase;
  }
  allow_buy_phase = 0;
check_buy_phase:
  /* @casm branch=near */ if (allow_buy_phase == 0) goto finalize_trade_alarm;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    if ((int8_t)row[8] < 0) goto exclude_last_sold;
    a = (int8_t)row[8];
  }
  b = a;
  b <<= 1;
  *(int16_t *)(native_trade_buy_demand_bytes + b) = 0;
exclude_last_sold:
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    if ((int8_t)row[9] < 0) goto sort_remaining_demand;
    a = (int8_t)row[9];
  }
  b = a;
  b <<= 1;
  *(int16_t *)(native_trade_buy_demand_bytes + b) = 0;
sort_remaining_demand:
  {
    /* @casm loc=ax */ uint8_t *order_address = sorted_buy_idx;
    (/* @casm order=rtl */ vt_sort_words(16, (uint16_t)0x9e58, dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  a = (int8_t)sorted_buy_idx[15];
  if (a == cargo_type) goto check_human_trade_refusal;
  c = a;
  a = (int8_t)sorted_buy_idx[14];
  if (a == cargo_type) goto check_human_trade_refusal;
  b = c;
  b <<= 1;
  i = a;
  (/* @casm stage=after-push order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  i <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, *(int16_t *)(ovl12_cargo_name_bytes + i)));
  a = (int8_t)sorted_buy_idx[13];
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(2, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  if (is_human == 0) goto check_human_trade_refusal;
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1587)), current_colony_id);
check_human_trade_refusal:
  /* @casm branch=near */ if (is_human == 0) goto check_purchase_possible;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    if (row[7] == 0xfe) goto show_trade_haggle_refusal;
  }
  /* @casm branch=near */ goto check_purchase_possible;
show_trade_haggle_refusal:
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x158d)), current_colony_id));
  /* @casm pad=nop */ goto trade_refused;
haggle_sale_price:
  offer_quantity >>= 1;
  if (bargaining_room <= 0) goto refuse_sale_haggle;
  a = bargaining_room;
  a <<= 3;
  a = random_in_range(1, a);
  c = difficulty;
  if (a <= c) goto refuse_sale_haggle;
  /* @casm form=dec */ --bargaining_room;
  b = cargo_type;
  b <<= 1;
  a = *(int16_t *)(native_trade_buy_demand_bytes + b);
  c = a;
  a = (/* @casm order=rtl stage=after-push */ random_in_range((c = (/* @casm form=inc */ (c >> 1) + 1)), (a = (/* @casm form=inc */ (a << 1) + 1))));
  revised_price = a;
  a *= cargo_amount;
  c = 100;
  a = a / c;
  revised_price = a;
  if (a < 1) {
    a = 1;
  }
  revised_price = a;
  price_saved += a;
  a = asking_price;
  if (price_saved >= a) {
    a = price_saved;
    a += 10;
    asking_price = a;
  }
  a = 1;
  haggle_count = a;
  haggle_accepted = a;
  /* @casm branch=near pad=nop2 */ goto repeat_sale_offer;
refuse_sale_haggle:
  {
    /* @casm loc=al */ uint8_t cargo = (uint8_t)cargo_type;
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[7] = cargo;
  }
  (/* @casm order=rtl */ trade_overlay_apply_credit(current_colony_id, nation_index, /* @casm form=inc */ (trade_penalty >> 1) + 1, 0));
  a = colony_flag_byte_get(nation_index, tribe_nation);
  if (((uint8_t)a & 0x40) == 0) goto disable_buy_phase;
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x157c)), current_colony_id);
disable_buy_phase:
  allow_buy_phase = 0;
  /* @casm branch=near pad=nop */ goto repeat_sale_offer;
check_gift_response:
  if (haggle_count != 0) goto disable_buy_phase;
  sorted_list_reindex(unit_index, hold_slot);
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[7] = 0xff;
    if (unit_index == 15) goto reset_gift_trade_history;
    if (unit_index == 8) goto reset_gift_trade_history;
    {
      /* @casm loc=al */ uint8_t cargo = (uint8_t)cargo_type;
      row[8] = cargo;
    }
  }
  goto apply_gift_credit;
reset_gift_trade_history:
  current_tribe->last_cargo_bought = 0xff;
apply_gift_credit:
  if (bargaining_room < 0) goto check_musket_gift;
  (/* @casm order=rtl */ trade_overlay_apply_credit(current_colony_id, nation_index, -((/* @casm form=inc */ ++bargaining_room) << 2), 0));
  a = nibble_table_base;
  a <<= 1;
  i = nation_index;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    *(int16_t *)(row + i + 10) -= a;
    a = *(int16_t *)(row + i + 10);
    if (/* @casm form=or */ a < 0) {
      /* @casm form=sub-zero */ a = 0;
    }
    *(int16_t *)(row + i + 10) = a;
    if (nibble_table_base != 100) goto check_musket_gift;
    *(int16_t *)(row + i + 10) = 0;
  }
check_musket_gift:
  if (cargo_type == CARGO_MUSKETS) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm form=inc */ ++row[7];
    }
  }
  /* @casm branch=near */ if (cargo_type != CARGO_HORSES) goto repeat_sale_offer;
  a = nibble_table_base;
  a >>= 2;
  b = current_colony_row_ptr;
  *(int16_t *)(casm_ds_u8_ptr((uint16_t)(b)) + 10) += a;
  /* @casm branch=near pad=nop */ goto add_horse_stock;
check_purchase_possible:
  if (cargo_type >= 0) goto initialize_purchase_choices;
  /* @casm branch=near */ if (is_human == 0) goto finalize_trade_alarm;
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1598)), current_colony_id));
  goto trade_refused;
initialize_purchase_choices:
  /* @casm form=sub-zero */ a = 0;
  cargo_index = a;
  cargo_slot = a;
  /* @casm pad=nop */ goto check_supply_choices;
inspect_supply_choice:
  if (cargo_slot >= 16) goto choose_human_purchase;
  {
    /* @casm loc=bx form=lea */ uint8_t *p = &sorted_sell_idx[15];
    p -= cargo_slot;
    a = (int8_t)*p;
  }
  cargo_type = a;
  if (a == 15) goto next_supply_choice;
  if (/* @casm form=or */ a == 0) goto next_supply_choice;
  if (a == 14) goto next_supply_choice;
  if (a == 13) goto next_supply_choice;
  b = a;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(cargo_index, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  a = 15;
  a -= cargo_slot;
  i = cargo_index;
  i <<= 1;
  *(int16_t *)((uint8_t *)tension_and_offer_slots + i + 2) = a;
  /* @casm form=inc */ ++cargo_index;
next_supply_choice:
  /* @casm form=inc */ ++cargo_slot;
check_supply_choices:
  if (cargo_index < 3) goto inspect_supply_choice;
choose_human_purchase:
  if (is_human == 0) goto choose_ai_purchase;
  a = ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x15a0)), current_colony_id);
  choice = a;
  /* @casm pad=nop */ goto validate_purchase_choice;
choose_ai_purchase:
  choice = 1;
  best_offer_score = (int16_t)0xd8f1;
  cargo_slot = 0;
  do {
    {
      /* @casm loc=bx form=lea */ uint8_t *p = &sorted_sell_idx[16];
      p -= cargo_slot;
      a = (int8_t)*p;
    }
    i = a;
    offer_index = i;
    b = nation_index;
    b <<= 4;
    a = vt_nation_cargo_bytes[b + i];
    price_tier = a;
    if (a > best_offer_score) {
      best_offer_score = a;
      a = cargo_slot;
      /* @casm form=inc */ ++a;
      choice = a;
    }
    /* @casm form=inc */ ++cargo_slot;
  } while (cargo_slot < 3);
validate_purchase_choice:
  /* @casm branch=near */ if (choice < 1) goto finalize_trade_alarm;
  /* @casm branch=near */ if (choice > 3) goto finalize_trade_alarm;
  i = choice;
  i <<= 1;
  i = *(int16_t *)((uint8_t *)tension_and_offer_slots + i);
  sorted_offer_index = i;
  a = (int8_t)sorted_sell_idx[i];
  cargo_type = a;
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto calculate_purchase_base_price;
  if (visit_unit_type_by_offset[b] > UNIT_TYPE_SHIP_MAX) goto calculate_purchase_base_price;
  nibble_table_base >>= 2;
calculate_purchase_base_price:
  price_saved = 200;
  if (a >= 8) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      a = row[2];
    }
    a -= 8;
    a = -a;
    a = a * 50;
    price_saved = a;
  }
  if (cargo_type >= CARGO_SILVER) {
    i = nation_index;
    i <<= 4;
    b = cargo_type;
    a = vt_nation_cargo_bytes[b + i];
    c = difficulty;
    c <<= 1;
    c += 15;
    a *= c;
    price_saved += a;
  }
  a = random_in_range(0, price_saved);
  price_saved += a;
  b = sorted_offer_index;
  b <<= 1;
  a = *(int16_t *)(native_trade_sell_supply_bytes + b);
  a <<= 2;
  price_saved -= a;
  a = get_2d_table_word(current_colony_id, nation_index);
  a <<= 2;
  price_saved += a;
  price_saved = (int16_t)(/* @casm order=rtl */ crt_signed_long_divide((int32_t)(a = nibble_table_base) * price_saved, 100L));
  a = random_in_range(0, 2);
  price_modifier = a;
  a = difficulty;
  a += price_modifier;
  c = a;
  a <<= 2;
  a += c;
  a <<= 1;
  price_saved += a;
  a = price_saved;
  if (a < 50) {
    a = 50;
  }
  price_saved = a;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, vt_cargo_name_table[cargo_type]));
  a = nibble_table_base;
  vt_display_value_c = (int32_t)a;
  b = (nation_index * 316);
  (/* @casm order=rtl */ vt_report_coordinate_words(3, *(uint16_t *)(ovl12_nation_gold_bytes + b), *(uint16_t *)(ovl12_nation_gold_bytes + b + 2)));
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto use_wagon_hold_name;
  if (visit_unit_type_by_offset[b] > UNIT_TYPE_SHIP_MAX) goto use_wagon_hold_name;
  a = ovl12_str_id_ship_hold;
  /* @casm pad=nop */ goto set_purchase_hold_name;
use_wagon_hold_name:
  a = ovl12_str_id_wagon_hold;
set_purchase_hold_name:
  purchase_value = a;
  turn_overlay_set_nation_palette(1, a);
  (/* @casm order=rtl */ crt_strcpy(purchase_dialog_key, casm_ds_u8_ptr((uint16_t)(0x15a9))));
  haggle_count = 0;
offer_purchase_price:
  haggle_accepted = 0;
  a = price_saved;
  a >>= 1;
  if (a < 10) {
    a = 10;
  }
  asking_price = a;
  c = price_saved;
  c >>= 2;
  if (c < 1) {
    c = 1;
  }
  price_copy = c;
  a = price_saved;
  mission_display_year = (int32_t)a;
  a = asking_price;
  vt_display_value_b = (int32_t)a;
  {
    /* @casm loc=al */ uint8_t digit = (uint8_t)haggle_count;
    digit += 0x30;
    purchase_dialog_key[3] = digit;
  }
  choice = 1;
  if (is_human != 0) {
    a = ovl_23_thunk_119C__far_191F_019C(purchase_dialog_key, current_colony_id);
    choice = a;
  }
  a = choice;
  /* @casm branch=near pad=nop */ goto dispatch_purchase_response;
complete_purchase:
  {
    /* @casm wide=dx:ax */ int32_t price = price_saved;
    b = (nation_index * 316);
    if (*(int32_t *)(ovl12_nation_gold_bytes + b) < price) goto insufficient_gold;
    *(int32_t *)(ovl12_nation_gold_bytes + b) -= price;
  }
  {
    /* @casm loc=al */ uint8_t cargo = (uint8_t)cargo_type;
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[9] = cargo;
    if (cargo_type != CARGO_RUM) goto store_purchased_cargo;
    row[9] = 0xff;
  }
store_purchased_cargo:
  a = nibble_table_base;
  i = cargo_type;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    *(int16_t *)(row + i + 14) -= a;
  }
  distribute_cargo_to_unit(unit_index, cargo_type, a);
  a = price_saved;
  c = 25;
  a = a / c;
  /* @casm form=inc */ ++a;
  a = random_in_range(0, a);
  bargaining_room = a;
  (/* @casm form=shared-call order=rtl */ trade_overlay_apply_credit(current_colony_id, nation_index, -a, 0));
purchase_done:
  /* @casm branch=near pad=nop */ goto repeat_purchase_offer;
insufficient_gold:
  mission_display_year = (int32_t)Nation[nation_index].gold;
  if (is_human != 0) {
    ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x15ae)), current_colony_id);
  }
  (/* @casm form=shared-call order=rtl */ trade_overlay_apply_credit(current_colony_id, nation_index, 1, 0));
  /* @casm pad=nop */ goto purchase_done;
haggle_purchase_price:
  b = sorted_offer_index;
  b <<= 1;
  a = *(int16_t *)(native_trade_sell_supply_bytes + b);
  c = 25;
  a = a / c;
  a += 8;
  sale_value = a;
  a = random_in_range(0, a);
  price_modifier = a;
  if (price_saved <= 10) goto apply_purchase_haggle_penalty;
  a = difficulty;
  c = a;
  /* @casm form=inc */ ++a;
  if (a >= price_modifier) goto apply_purchase_haggle_penalty;
  a = price_copy;
  price_saved -= a;
  a = price_saved;
  if (a < 10) {
    a = 10;
  }
  price_saved = a;
  c -= 8;
  c = -c;
  a = random_in_range(1, c);
  if ((/* @casm form=dec */ --a) == 0) {
    trade_overlay_apply_credit(current_colony_id, nation_index, 1, 0);
  }
  a = colony_flag_byte_get(nation_index, tribe_nation);
  if (((uint8_t)a & 0x40) == 0) goto repeat_purchase_offer;
  a = 1;
  haggle_count = a;
  haggle_accepted = a;
  goto repeat_purchase_offer;
apply_purchase_haggle_penalty:
  trade_overlay_apply_credit(current_colony_id, nation_index, 2, 0);
  a = colony_flag_byte_get(nation_index, tribe_nation);
  if (((uint8_t)a & 0x40) == 0) goto repeat_purchase_offer;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    row[7] = 0xfe;
  }
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x15b8)), current_colony_id);
  goto repeat_purchase_offer;
dispatch_purchase_response:
  /* @casm branch=near */ if ((/* @casm form=dec */ --a) == 0) goto complete_purchase;
  /* @casm branch=near */ if ((/* @casm form=dec */ --a) == 0) goto haggle_purchase_price;
  /* @casm form=dec */ --a;
repeat_purchase_offer:
  /* @casm branch=near */ if (haggle_accepted != 0) goto offer_purchase_price;
finalize_trade_alarm:
  i = nation_index;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    a = *(int16_t *)(row + i + 10);
    if (/* @casm form=or */ a < 0) {
      /* @casm form=sub-zero */ a = 0;
    }
    *(int16_t *)(row + i + 10) = a;
  }
return_trade:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_23F8: ; resident image 0x1A5E8; target 0000:359C */

/* Resolve a wagon visit according to tension and a random hostility roll. */
/* @casm-func addr=0x359C seg=0x0000 size=170 cc=far-caller locals="int16_t hostility_roll, int16_t result, int16_t tension" */
int16_t ovl12_handle_wagon_relations(int16_t unit_index, int16_t village_index, int16_t nation_index, int16_t tribe_nation) {
  /* @casm frame=enter save=none ret=leave */
  int16_t hostility_roll;
  int16_t result;
  int16_t tension;
  /* @casm loc=ax */ int16_t threshold;
  threshold = get_2d_table_word(current_colony_id, nation_index);
  tension = threshold;
  threshold = (/* @casm order=rtl */ random_in_range((result = 0), 500));
  hostility_roll = threshold;
  threshold = get_type_value_b_cached(tribe_nation);
  draw_related_18628(0, threshold);
  threshold = tension;
  if (hostility_roll <= threshold) {
    turn_overlay_status_text(0x15c3, 3);
    (/* @casm form=keep-sp */ remove_unit(unit_index));
    result = 1;
    return result;
  }
  threshold <<= 1;
  if (threshold >= hostility_roll) {
    (/* @casm form=keep-sp */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x15ce)), current_colony_id));
    /* @casm pad=nop */ return result;
  }
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x15da)), current_colony_id);
  ovl12_trade_with_village_via_thunk(unit_index, village_index, nation_index, tribe_nation);
  return result;
}
/* ovl_12_thunk_2428: ; resident image 0x1A618; target 0000:3646 */
#ifdef __CASM__
/* @casm-mem addr=0x917A */
extern uint16_t ovl12_saved_rng_seed_word;
#else
#define ovl12_saved_rng_seed_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x917A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D80 note="32-bit seed bias added to the village tile key." */
extern uint32_t ovl12_map_seed;
#else
#define ovl12_map_seed ((((casm_u_u32 *)(void *)(g_dos_ds + 0x8D80))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E78 note="16 signed training-weight words; also addressed as trade_food_supply.." */
extern int16_t training_weight_words[];
#else
#define training_weight_words (((int16_t *)(void *)(g_dos_ds + 0x9E78)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x00DE note="Signed neighbour dy offsets (20 entries)." */
extern int8_t neighbour_dy_bytes[];
#else
#define neighbour_dy_bytes (((int8_t *)(void *)(((uint8_t *)(void *)colony_y_coords))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x00C8 note="Signed neighbour dx offsets (20 entries)." */
extern int8_t neighbour_dx_bytes[];
#else
#define neighbour_dx_bytes (((int8_t *)(void *)(((uint8_t *)(void *)colony_x_coords))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x15E7 */
extern uint8_t ds_15e7_str[];
#else
#define ds_15e7_str (((uint8_t *)(void *)(g_dos_ds + 0x15E7)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x15EB note="CRIMINAL" */
extern uint8_t training_key_criminal[];
#else
#define training_key_criminal (((uint8_t *)(void *)(g_dos_ds + 0x15EB)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x15F4 note="TEACHCONVERT" */
extern uint8_t training_key_teach_convert[];
#else
#define training_key_teach_convert (((uint8_t *)(void *)(g_dos_ds + 0x15F4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1601 note="MASTER" */
extern uint8_t training_key_master[];
#else
#define training_key_master (((uint8_t *)(void *)(g_dos_ds + 0x1601)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1608 note="ALREADY" */
extern uint8_t training_key_already[];
#else
#define training_key_already (((uint8_t *)(void *)(g_dos_ds + 0x1608)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1610 note="SLOW" */
extern uint8_t training_key_slow[];
#else
#define training_key_slow (((uint8_t *)(void *)(g_dos_ds + 0x1610)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1615 */
extern uint8_t ds_1615_str[];
#else
#define ds_1615_str (((uint8_t *)(void *)(g_dos_ds + 0x1615)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x161F note="LATER" */
extern uint8_t training_key_later[];
#else
#define training_key_later (((uint8_t *)(void *)(g_dos_ds + 0x161F)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1625 note="DONE" */
extern uint8_t training_key_done[];
#else
#define training_key_done (((uint8_t *)(void *)(g_dos_ds + 0x1625)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x162A note="LEARN" */
extern uint8_t training_key_learn[];
#else
#define training_key_learn (((uint8_t *)(void *)(g_dos_ds + 0x162A)))
#endif

/* @casm-stub addr=0x181F:0x0D90 cc=far-caller note="set_random_seed with its 32-bit key typed as one argument." */
extern void ovl12_set_random_seed32(uint32_t seed);

/* Select a village training specialty deterministically and handle the training visit. */
/* @casm-func addr=0x3646 seg=0x0000 size=931 cc=far-caller save-regs=si locals="uint8_t result_key[10], uint32_t seed_key, int16_t is_human, int16_t old_profession, int16_t pick, int16_t weight_total, int16_t ocean_count, int16_t neighbour, int16_t tile_x, int16_t tile_y, int16_t weight_index, uint8_t message_key[20], int16_t skill" */
int16_t ovl12_handle_native_training(int16_t unit_index, int16_t nation_index, int16_t tribe_nation, int16_t query_only) {
  uint8_t result_key[10];
  /* @casm wide=stack */ uint32_t seed_key;
  int16_t is_human;
  int16_t old_profession;
  int16_t pick;
  int16_t weight_total;
  int16_t ocean_count;
  int16_t neighbour;
  int16_t tile_x;
  int16_t tile_y;
  int16_t weight_index;
  uint8_t message_key[20];
  int16_t skill;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *row;
  /* @casm loc=cx */ int16_t other;
  /* @casm wide=dx:ax */ uint32_t seed;
  if (nation_index >= EUROPEAN_NATION_COUNT) goto not_human;
  if (Player[nation_index].control != 0) goto not_human;
  is_human = 1;
  /* @casm pad=nop */ goto check_music;
not_human:
  is_human = 0;
check_music:
  if (is_human == 0) goto evaluate_trade;
  value = random_in_range(0, 3);
  /* @casm form=or */ if (value != 0) goto evaluate_trade;
  set_word_009A(5);
  if (current_colony_id == 0) {
    set_word_009A(7);
  }
  if (current_colony_id != 1) goto evaluate_trade;
  set_word_009A(6);
evaluate_trade:
  (ovl12_evaluate_native_trade_via_thunk());
  call_palette_update(ovl12_saved_rng_seed_word);
  row = (uint8_t *)current_tribe;
  { /* @casm loc=ax */ uint16_t lo = (uint16_t)row[1]; /* @casm loc=dx form=sub-zero */ uint16_t hi = 0; seed = casm_make32(hi, lo) << 8; }
  seed += (uint16_t)row[0];
  seed += ovl12_map_seed;
  seed_key = seed;
  ovl12_set_random_seed32(seed);
  trade_horses_supply = 0;
  row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
  if (row[2] < 1) {
    /* @casm form=sub-zero */ value = 0;
    trade_coats_supply = value;
    trade_ore_supply = value;
    trade_food_supply >>= 1;
  }
  if (row[2] < 2) {
    /* @casm form=sub-zero */ value = 0;
    trade_cloth_supply = value;
    trade_cigars_supply = value;
    trade_silver_supply = value;
    value = trade_food_supply;
    value >>= 2;
    trade_food_supply -= value;
  }
  if (row[2] < 3) {
    trade_rum_supply = 0;
  }
  if (row[2] == 3) {
    value = trade_silver_supply;
    value >>= 1;
    trade_silver_supply += value;
  }
  /* @casm form=sub-zero */ value = 0;
  weight_total = value;
  weight_index = value;
  /* @casm pad=nop */ goto sum_weights_test;
sum_weights_body:
  value = training_weight_words[weight_index];
  weight_total += value;
  /* @casm form=inc */ ++weight_index;
sum_weights_test:
  if (weight_index < 16) goto sum_weights_body;
  value = random_in_range(1, weight_total);
  pick = value;
  skill = -1;
  do {
    /* @casm form=inc */ ++skill;
    value = training_weight_words[skill];
    pick -= value;
  } while (/* @casm form=cmp-zero */ pick > 0);
  if (skill != 4) goto check_coastal;
  row = (uint8_t *)current_tribe;
  value = (uint16_t)row[1];
  other = (uint16_t)row[0];
  value += other;
  other = 3;
  {
    /* @casm loc=dx */ int16_t rem = value % other;
    /* @casm form=or */ if (rem != 0) goto check_coastal;
  }
  skill = 22;
check_coastal:
  if (skill != 0) goto teach;
  /* @casm form=sub-zero */ value = 0;
  ocean_count = value;
  neighbour = value;
  /* @casm pad=nop */ goto neighbour_test;
neighbour_body:
  {
    /* @casm loc=bx */ int16_t n = neighbour;
    /* @casm loc=ax */ int16_t ty = (int16_t)neighbour_dy_bytes[n];
    /* @casm loc=si */ uint8_t *tr = (uint8_t *)current_tribe;
    value = (/* @casm order=rtl */ check_tile_is_ocean(
        tile_x = (int16_t)neighbour_dx_bytes[n] + (/* @casm loc=cx */ (uint16_t)tr[0]),
        tile_y = ty + (/* @casm loc=cx */ (uint16_t)tr[1])));
  }
  /* @casm form=or */ if (value != 0) {
    /* @casm form=inc */ ++ocean_count;
  }
  /* @casm form=inc */ ++neighbour;
neighbour_test:
  if (neighbour < 20) goto neighbour_body;
  value = random_in_range(1, 20);
  if (value >= ocean_count) goto teach;
  skill = 8;
teach:
  call_palette_update(ovl12_rng_seed_word);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
  if (is_human != 0) {
    current_tribe->state |= TRIBE_STATE_FLAG_VISITED;
#ifndef __CASM__
    col_patch_record_village_visit(ovl12_current_tribe_index, skill, -1);
#endif
  }
#endif
  /* @casm branch=near */ if (query_only != 0) goto done;
  old_profession = (int8_t)Unit[unit_index].profession;
  draw_related_18628(0, get_type_value_a_cached(tribe_nation));
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, UnitTypeTable[skill].base_name_resource_index));
  value = get_percent_tier(get_2d_table_word(current_colony_id, nation_index));
  if (value <= 1) goto check_criminal;
  (/* @casm order=rtl */ crt_strcpy(result_key, ds_15e7_str));
  trade_overlay_apply_credit(current_colony_id, nation_index, 3, 0);
  {
    /* @casm loc=al */ uint8_t flags = (uint8_t)colony_flag_byte_get(nation_index, tribe_nation);
    flags &= 0x60;
    /* @casm branch=near */ if (flags != 0x20) goto learn;
  }
  /* @casm pad=nop */ return skill;
check_criminal:
  if (old_profession != 26) goto check_servant;
  (/* @casm order=rtl form=shared-call */ crt_strcpy(result_key, training_key_criminal));
learn_jump:
  /* @casm branch=near */ goto learn;
check_servant:
  if (old_profession == 27) {
    (/* @casm form=lea */ turn_overlay_dialog(training_key_teach_convert));
    /* @casm pad=nop */ return skill;
  }
  if (old_profession == 28) goto check_already;
  if (old_profession == 25) goto check_already;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, UnitTypeTable[old_profession].base_name_resource_index));
  (/* @casm order=rtl form=shared-call */ crt_strcpy(result_key, training_key_master));
  /* @casm pad=nop */ goto learn_jump;
check_already:
  row = (uint8_t *)current_tribe;
  if ((row[3] & 2) == 0) goto check_slow;
  if ((row[3] & TRIBE_STATE_FLAG_CAPITAL) != 0) goto check_slow;
  (/* @casm order=rtl form=shared-call */ crt_strcpy(result_key, training_key_already));
  /* @casm pad=nop */ goto learn_jump;
check_slow:
  call_palette_update(ovl12_rng_seed_word);
  value = get_percent_tier(get_2d_table_word(current_colony_id, nation_index));
  /* @casm form=or */ if (value <= 0) goto check_later;
  value = random_in_range(1, 1000);
  other = value;
  {
    /* @casm loc=al */ uint8_t factor = 200;
    value = (uint16_t)factor * (uint16_t)difficulty;
  }
  value += 100;
  if (value <= other) goto check_later;
  (/* @casm order=rtl form=shared-call */ crt_strcpy(result_key, training_key_slow));
  goto learn_jump;
check_later:
  if (is_human == 0) goto teach_done;
  value = ovl_23_thunk_119C__far_191F_019C(ds_1615_str, current_colony_id);
  if ((/* @casm form=dec */ --value) == 0) goto teach_done;
  (/* @casm order=rtl form=shared-call */ crt_strcpy(result_key, training_key_later));
  goto learn_jump;
teach_done:
  (/* @casm order=rtl */ crt_strcpy(result_key, training_key_done));
  {
    /* @casm loc=al */ uint8_t new_profession = (uint8_t)skill;
    Unit[unit_index].profession = new_profession;
  }
  current_tribe->state |= 2;
learn:
  (/* @casm order=rtl */ crt_strcpy(message_key, training_key_learn));
  (/* @casm order=rtl */ crt_strcat(message_key, result_key));
  if (is_human == 0) goto done;
  ovl_23_thunk_119C__far_191F_019C(message_key, current_colony_id);
done:
  return skill;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x8EA4 note="Word table with 8-byte rows; row picked by the native-training result in the chief visit." */
extern uint8_t ovl12_profession_plural_name_bytes[];
#else
#define ovl12_profession_plural_name_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8EA4)))
#endif

/* @casm-mem addr=0x9634 note="Word table with 6-byte rows indexed by byte 2 of the current colony row." */
#ifdef __CASM__
/* @casm-mem addr=0x9634 note="Native nation display word, addressed by 6-byte nation offset." */
extern uint8_t ovl12_village_kind_bytes[];
#else
#define ovl12_village_kind_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9634)))
#endif

/* ovl_12_thunk_241C: ; resident image 0x1A60C; target 0000:39EA */

/* Resolve a scout’s audience with the chief, including training, rewards and danger. */
/* @casm-func addr=0x39EA seg=0x0000 size=1077 cc=far-caller save-regs=di,si locals="int16_t fortune_roll, uint8_t cargo_order[16], int16_t reward_saved, int16_t skill, int16_t execution_threshold, int16_t unit_lost, int16_t cargo_index, int32_t start_tick, int16_t tension, int16_t is_seasoned" */
int16_t ovl12_visit_native_chief(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t fortune_roll;
  uint8_t cargo_order[16];
  int16_t reward_saved;
  int16_t skill;
  int16_t execution_threshold;
  int16_t unit_lost;
  int16_t cargo_index;
  /* @casm wide=stack */ int32_t start_tick;
  int16_t tension;
  int16_t is_seasoned;
  /* @casm loc=ax init=uninit */ int16_t a;
  /* @casm loc=bx init=uninit */ int16_t b;
  /* @casm loc=si init=uninit */ int16_t i;
  /* @casm loc=di init=uninit */ int16_t j;
  unit_lost = 0;
  if (Unit[unit_index].profession != 22) goto clear_seasoned_flag;
  a = 1;
  /* @casm pad=nop */ goto store_seasoned_flag;
clear_seasoned_flag:
  /* @casm form=sub-zero */ a = 0;
store_seasoned_flag:
  is_seasoned = a;
  a = get_2d_table_word(current_colony_id, nation_index);
  tension = a;
  if (a < 75) goto roll_scout_fortune;
check_scout_protection:
  a = get_nation_bit_flag(nation_index, 6);
  /* @casm branch=near */ if (/* @casm form=or */ a == 0) goto execute_scout;
  /* @casm branch=near pad=nop */ goto show_protected_scout_dialog;
roll_scout_fortune:
  a = (is_seasoned * 40);
  a += 100;
  fortune_roll = a;
  a = random_in_range(0, a);
  execution_threshold = a;
  if (tension < 25) goto check_native_nation_risk;
  a = tension;
  a >>= 2;
  if (a >= execution_threshold) goto check_scout_protection;
check_native_nation_risk:
  if (current_colony_id != 2) goto check_chief_human_player;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)is_seasoned;
    /* @casm form=sub-zero */ a = difficulty;
    a -= 8;
    a = -a;
    a <<= shift;
  }
  fortune_roll = a;
  a = random_in_range(0, a);
  if (/* @casm form=or */ a == 0) goto check_scout_protection;
check_chief_human_player:
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto greet_chief;
  /* @casm branch=near */ if (Player[nation_index].control != 0) goto greet_chief;
  a = (ovl12_handle_native_training_via_thunk(unit_index, nation_index, tribe_nation, 1));
  skill = a;
  (ovl12_trade_with_village_via_thunk(unit_index, ovl12_current_tribe_index, -1, tribe_nation));
  cargo_index = 0;
  do {
    {
      /* @casm loc=al */ uint8_t n = (uint8_t)cargo_index;
      i = cargo_index;
      cargo_order[i] = n;
    }
    /* @casm form=inc */ ++cargo_index;
  } while (cargo_index < 16);
  {
    /* @casm loc=bx */ int8_t *tribe = ((int8_t *)casm_ds_u8_ptr((uint16_t)(current_tribe_offset)));
    if (tribe[8] < 0) goto exclude_last_sold_cargo;
    a = tribe[8];
  }
  b = a;
  b <<= 1;
  *(int16_t *)((uint8_t *)&trade_food_demand + b) = 0;
exclude_last_sold_cargo:
  {
    /* @casm loc=bx */ int8_t *tribe = ((int8_t *)casm_ds_u8_ptr((uint16_t)(current_tribe_offset)));
    if (tribe[9] < 0) goto sort_chief_trade_cargo;
    a = tribe[9];
  }
  b = a;
  b <<= 1;
  *(int16_t *)((uint8_t *)&trade_food_demand + b) = 0;
sort_chief_trade_cargo:
  {
    /* @casm loc=ax */ uint8_t *order_address = cargo_order;
    (/* @casm order=rtl */ sorted_insert_words(16, (uint16_t)0x9e58, dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  b = skill;
  b <<= 3;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_profession_plural_name_bytes + b)));
  {
    /* @casm loc=bl */ uint8_t cargo = cargo_order[15];
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
    current_tribe->state |= TRIBE_STATE_FLAG_VISITED;
#ifndef __CASM__
    col_patch_record_village_visit(ovl12_current_tribe_index, skill, (int16_t)cargo);
#endif
#endif
    b = cargo;
  }
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  {
    /* @casm loc=bl */ uint8_t cargo = cargo_order[14];
    b = cargo;
  }
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(2, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  {
    /* @casm loc=bl */ uint8_t cargo = cargo_order[13];
    b = cargo;
  }
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(3, *(int16_t *)(ovl12_cargo_name_bytes + b)));
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1630)), current_colony_id);
greet_chief:
  a = get_type_value_b_cached(tribe_nation);
  draw_related_18628(0, a);
  a = tension;
  /* @casm branch=near */ if (execution_threshold <= a) goto show_protected_scout_dialog;
  {
    /* @casm loc=bx */ uint8_t *row = (uint8_t *)current_tribe;
    /* @casm branch=near */ if ((row[3] & 8) != 0) goto show_protected_scout_dialog;
    row[3] |= 8;
  }
  a = random_in_range(1, 3);
  fortune_roll = a;
  if ((/* @casm form=dec */ --a) == 0) goto check_scout_experience;
  if ((/* @casm form=dec */ --a) == 0) goto reveal_surrounding_map;
  /* @casm branch=near */ if ((/* @casm form=dec */ --a) == 0) goto calculate_chief_reward;
  /* @casm branch=near */ goto show_protected_scout_dialog;
check_scout_experience:
  if (is_seasoned != 0) goto reveal_surrounding_map;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm loc=bl */ uint8_t nation = row[2];
    b = nation;
  }
  /* @casm form=shift-add */ b *= 6;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(1, *(int16_t *)(ovl12_village_kind_bytes + b)));
  Unit[unit_index].profession = 22;
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto return_chief_result;
  /* @casm branch=near */ if (Player[nation_index].control != 0) goto return_chief_result;
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x163b)), current_colony_id);
  set_related_1900C(1);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(0x1647, 3));
  /* @casm branch=near pad=nop */ goto return_chief_result;
reveal_surrounding_map:
  if (nation_index >= EUROPEAN_NATION_COUNT) goto reveal_scout_radius;
  if (Player[nation_index].control != 0) goto reveal_scout_radius;
  (/* @casm order=rtl */ update_viewport_position(Unit[unit_index].x, Unit[unit_index].y, 0));
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1654)), current_colony_id);
reveal_scout_radius:
  {
    /* @casm loc=dx */ int16_t radius;
    a = unit_index;
    radius = 6;
    explore_unit_visibility();
  }
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto return_chief_result;
  /* @casm branch=near */ if (Player[nation_index].control != 0) goto return_chief_result;
  set_related_1900C(0);
  ovl_21_thunk_1288__far_191F_0288();
  start_tick = (int32_t)get_timer_count_indirect();
wait_for_map_reveal:
  {
    /* @casm wide=dx:ax */ int32_t now = (int32_t)get_timer_count_indirect();
    /* @casm wide=bx:cx */ int32_t limit = start_tick;
    limit += 60;
    /* @casm branch=near */ if ((int16_t)(now >> 16) > (int16_t)(limit >> 16)) goto return_chief_result;
    /* @casm flags=reuse */ if ((int16_t)(now >> 16) < (int16_t)(limit >> 16)) goto wait_for_map_reveal;
    /* @casm branch=near */ if ((uint16_t)now >= (uint16_t)limit) goto return_chief_result;
  }
  /* @casm pad=nop */ goto wait_for_map_reveal;
calculate_chief_reward:
  a = get_type_value_b_cached(nation_index);
  draw_related_18628(1, a);
  /* @casm form=sub-zero */ a = difficulty;
  a -= 10;
  a = -a;
  fortune_roll = a;
  i = a;
  a = (/* @casm stage=after-push */ random_in_range(1, a));
  j = a;
  a = (/* @casm stage=after-push */ random_in_range(1, i));
  {
    /* @casm loc=si */ int16_t rolled = a;
    a = (/* @casm stage=after-push */ random_in_range(1, i));
    rolled += a;
    j += rolled;
  }
  reward_saved = j;
  a = random_in_range(1, 6);
  a *= reward_saved;
  a <<= 2;
  reward_saved = a;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=sub-zero */ a = row[2];
  }
  /* @casm form=inc */ ++a;
  a *= reward_saved;
  reward_saved = a;
  report_tile_coordinate(0, (int32_t)a);
  if (nation_index >= EUROPEAN_NATION_COUNT) goto grant_chief_reward;
  if (Player[nation_index].control != 0) goto grant_chief_reward;
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x165e)), current_colony_id);
grant_chief_reward:
  {
    /* @casm wide=dx:ax */ int32_t reward = (int32_t)reward_saved;
    Nation[nation_index].gold += reward;
  }
  /* @casm branch=near pad=nop */ goto return_chief_result;
execute_scout:
  unit_lost = 1;
  a = get_type_value_b_cached(tribe_nation);
  draw_related_18628(0, a);
  if (nation_index >= EUROPEAN_NATION_COUNT) goto remove_scout;
  if (Player[nation_index].control != 0) goto remove_scout;
  decode_sound_flags(85);
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1668)), current_colony_id);
remove_scout:
  remove_unit(unit_index);
  goto return_chief_result;
show_protected_scout_dialog:
  a = get_type_value_b_cached(nation_index);
  draw_related_18628(1, a);
  if (nation_index >= EUROPEAN_NATION_COUNT) goto return_chief_result;
  if (Player[nation_index].control != 0) goto return_chief_result;
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1672)), current_colony_id));
return_chief_result:
  return unit_lost;
}
/* @casm-pad bytes=1 byte=0x90 */
/* ovl_12_thunk_2404: ; resident image 0x1A5F4; target 0000:3E20 */

/* Evaluate a tribute demand using relative military power and local tension. */
/* @casm-func addr=0x3E20 seg=0x0000 size=861 cc=far-caller save-regs=si locals="int16_t tribute_limit, int16_t tribute_amount, int16_t region, uint8_t cargo_order[16], int16_t ux, int16_t euro_power, int16_t cargo_index, int16_t uy, int16_t native_power, int16_t tribute_cargo, int16_t alarm_penalty, int16_t nearest_col, int16_t intimidated, int16_t tension" */
void ovl12_handle_native_extortion(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t tribute_limit;
  int16_t tribute_amount;
  int16_t region;
  uint8_t cargo_order[16];
  int16_t ux;
  int16_t euro_power;
  int16_t cargo_index;
  int16_t uy;
  int16_t native_power;
  int16_t tribute_cargo;
  int16_t alarm_penalty;
  int16_t nearest_col;
  int16_t intimidated;
  int16_t tension;
  /* @casm loc=ax init=uninit */ int16_t a;
  /* @casm loc=bx init=uninit */ int16_t b;
  /* @casm loc=cx init=uninit */ int16_t c;
  /* @casm loc=si init=uninit */ int16_t i;
  /* @casm loc=dx init=uninit */ int16_t d;
  b = (unit_index * UNIT_STRIDE);
  a = ovl12_unit_x_bytes[b];
  ux = a;
  c = ovl12_unit_y_bytes[b];
  uy = c;
  a = find_colony_at_tile(a, c);
  region = a;
  a = get_2d_table_word(current_colony_id, nation_index);
  tension = a;
  i = nation_index;
  i <<= 4;
  b = region;
  a = ovl12_region_attack_bytes[b + i];
  b = nation_index;
  b <<= 1;
  c = *(uint16_t *)(ovl12_nation_attack_bytes + b);
  c = (uint16_t)c >> 1;
  a += c;
  euro_power = a;
  if (nation_index == 2) {
    a >>= 1;
    a += euro_power;
    euro_power = a;
  }
  a = get_nation_bit_flag(nation_index, 10);
  if (/* @casm form=or */ a != 0) {
    a = euro_power;
    a >>= 1;
    euro_power += a;
  }
  i = current_colony_id;
  i <<= 4;
  b = region;
  a = ovl12_region_defense_bytes[b + i];
  b = current_colony_id;
  c = ovl12_nation_defense_bytes[b] >> 1;
  a += c;
  a <<= 1;
  c = tension;
  c >>= 1;
  a += c;
  native_power = a;
  if (nation_index >= EUROPEAN_NATION_COUNT) goto default_alarm_penalty;
  b = (nation_index * PLAYER_STRIDE);
  if (ovl12_player_control_bytes[b] != 0) goto default_alarm_penalty;
  a = difficulty;
  /* @casm form=inc */ ++a;
  alarm_penalty = a;
  goto roll_intimidation;
default_alarm_penalty:
  alarm_penalty = 1;
roll_intimidation:
  a = random_in_range(0, euro_power);
  i = a;
  a = (/* @casm stage=after-push */ random_in_range(0, native_power));
  if (a < i) {
    a = 1;
  } else {
    /* @casm form=sub-zero */ a = 0;
  }
  intimidated = a;
  a = find_nearest_colony(ux, uy, nation_index, region);
  nearest_col = a;
  if (/* @casm form=or */ a < 0) {
    intimidated = 0;
  }
  if (intimidated != 0) goto check_extortion_tension;
  a = native_power;
  if (euro_power <= a) goto check_rejection_player;
check_extortion_tension:
  if (tension < TRIBE_RELATION_HOSTILE_THRESHOLD) goto check_extortion_warning;
check_rejection_player:
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto apply_extortion_alarm;
  /* @casm branch=near */ if (Player[nation_index].control != 0) goto apply_extortion_alarm;
  a = get_type_value_b_cached(tribe_nation);
  draw_related_18628(0, a);
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x167d)), current_colony_id));
loc_extort_dialog_done:
  /* @casm branch=near */ goto apply_extortion_alarm;
check_extortion_warning:
  if (intimidated != 0) goto check_already_extorted;
  if (tension < 50) goto check_already_extorted;
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto apply_extortion_alarm;
  b = (nation_index * PLAYER_STRIDE);
  /* @casm branch=near */ if (ovl12_player_control_bytes[b] != 0) goto apply_extortion_alarm;
  a = b;
  b = difficulty;
  b <<= 1;
  i = a;
  (/* @casm stage=after-push order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_difficulty_title_bytes + b)));
  i += 0x540e;
  ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), i));
  a = get_type_value_a_cached(tribe_nation);
  draw_related_18628(2, a);
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1689)), current_colony_id));
  goto loc_extort_dialog_done;
check_already_extorted:
  {
    /* @casm loc=bx */ uint8_t *row = (uint8_t *)current_tribe;
    if ((row[3] & 16) != 0) goto show_repeat_extortion;
    if (intimidated != 0) goto mark_village_extorted;
show_repeat_extortion:
    if (nation_index >= EUROPEAN_NATION_COUNT) goto clear_alarm_penalty;
    if (Player[nation_index].control != 0) goto clear_alarm_penalty;
    b = difficulty;
    b <<= 1;
    (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_difficulty_title_bytes + b)));
    a = get_type_value_a_cached(tribe_nation);
    draw_related_18628(1, a);
    ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1692)), current_colony_id);
clear_alarm_penalty:
    alarm_penalty = 0;
    /* @casm branch=near */ goto apply_extortion_alarm;
mark_village_extorted:
    alarm_penalty <<= 1;
    row[3] |= 16;
  }
  (ovl12_evaluate_native_trade_via_thunk());
  cargo_index = 0;
  do {
    {
      /* @casm loc=al */ uint8_t n = (uint8_t)cargo_index;
      i = cargo_index;
      cargo_order[i] = n;
    }
    /* @casm form=inc */ ++cargo_index;
  } while (cargo_index < 16);
  {
    /* @casm loc=ax */ uint8_t *order_address = cargo_order;
    (/* @casm order=rtl */ sorted_insert_words(16, (uint16_t)0x9e78, dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  select_colony(nearest_col);
  a = get_difficulty_multiplier();
  tribute_limit = a;
  a = cargo_order[15];
  tribute_cargo = a;
  i = a;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *colony = casm_ds_u8_ptr((uint16_t)(current_colony_offset));
    a = tribute_limit;
    a -= *(int16_t *)(colony + i + 0x9a);
  }
  c = trade_muskets_supply;
  d = c;
  c <<= 1;
  c += d;
  c += 10;
  if (c > 100) {
    c = 100;
  }
  if (a > c) {
    a = c;
  }
  if (a < 10) {
    a = 10;
  }
  tribute_amount = a;
  b = difficulty;
  b <<= 1;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_difficulty_title_bytes + b)));
  a = get_type_value_a_cached(tribe_nation);
  draw_related_18628(1, a);
  a = tribute_amount;
  report_tile_coordinate(0, (int32_t)a);
  (/* @casm order=rtl */ draw_related_18628(2, *(uint16_t *)(ovl12_cargo_name_bytes + i)));
  a = current_colony_offset;
  /* @casm form=inc */ ++a;
  /* @casm form=inc */ ++a;
  ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), a));
  if (nation_index >= EUROPEAN_NATION_COUNT) goto deliver_tribute;
  if (Player[nation_index].control != 0) goto deliver_tribute;
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x169d)), current_colony_id);
deliver_tribute:
  a = tribute_amount;
  i = tribute_cargo;
  i <<= 1;
  {
    /* @casm loc=bx */ uint8_t *colony = casm_ds_u8_ptr((uint16_t)(current_colony_offset));
    *(int16_t *)(colony + i + 0x9a) += a;
  }
apply_extortion_alarm:
  trade_overlay_apply_credit(current_colony_id, nation_index, alarm_penalty, 0);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x16A9 */
extern uint8_t ovl12_warpath_dialog_key[];
#else
#define ovl12_warpath_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x16A9)))
#endif
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t ovl12_warpath_lmul(int32_t lhs, int32_t rhs);
/* ovl_12_thunk_23C8: ; resident image 0x1A5B8; target 0000:417E */

/* Calculate the price of inciting a warpath and choose an eligible European target. */
/* @casm-func addr=0x417E seg=0x0000 size=937 cc=far-caller save-regs=si locals="int16_t original_village, int16_t reserved_frame_word, uint32_t dialog, int32_t cost, int16_t penalty[2], int16_t target_nation, int16_t village_idx" */
void ovl12_handle_native_warpath(int16_t unit_index, int16_t nation_index, int16_t tribe_nation) {
  int16_t original_village;
  int16_t reserved_frame_word;
  /* @casm wide=stack */ struct Ovl23Dialog far *dialog;
  /* @casm wide=stack */ int32_t cost;
  /* @casm wide=stack */ int32_t penalty;
  int16_t target_nation;
  int16_t village_idx;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *tribe_ptr;
  {
    /* @casm wide=dx:ax */ int32_t product;
    /* @casm wide=dx:ax */ int32_t tension = (int32_t)(int16_t)(get_2d_table_word(current_colony_id, nation_index) + 75);
    /* @casm loc=bx */ int16_t nation = current_colony_id;
    /* @casm loc=ax */ int16_t count = nation_village_count_by_offset[nation];
    /* @casm loc=cx */ int16_t count_copy = count;
    count <<= 3;
    /* @casm wide=dx:ax */ int32_t widened = count;
    /* @casm loc=si */ int16_t village_strength = (int16_t)widened;
    /* @casm loc=dx */ int16_t village_high = (int16_t)(widened >> 16);
    /* @casm loc=al */ uint8_t defense_byte = ovl12_nation_defense_bytes[nation];
    defense_byte >>= 2;
    /* @casm loc=ax form=imm16 */ int16_t defense = (int16_t)(defense_byte & 0xFE);
    count_copy <<= 1;
    defense -= count_copy;
    /* @casm wide=cx:si */ int32_t strength = (int32_t)casm_make32((uint16_t)village_high, (uint16_t)village_strength);
    {
      /* @casm wide=dx:ax */ int32_t term = (int32_t)defense;
      strength += term;
    }
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    {
      /* @casm loc=ax */ int16_t part = (int8_t)row[7];
      part <<= 1;
      /* @casm wide=dx:ax */ int32_t term = (int32_t)part;
      strength += term;
    }
    {
      /* @casm loc=ax */ int16_t part = (int8_t)row[8];
      part <<= 1;
      /* @casm wide=dx:ax */ int32_t term = (int32_t)part;
      strength += term;
    }
    product = (/* @casm order=rtl stage=after-push */ ovl12_warpath_lmul(strength, tension));
    cost = product;
    if (nation_index != 1) goto begin_mission_discounts;
    product = (/* @casm order=rtl */ crt_signed_long_divide(product << 1, 3));
    cost = product;
  }
begin_mission_discounts:
  value = ovl12_current_tribe_index;
  original_village = value;
  village_idx = 0;
  goto check_discount_village;
regular_mission_discount:
  ((int16_t *)&penalty)[0] = 0xfa;
check_capital_discount:
  ((int16_t *)&penalty)[1] = 0;
  /* @casm form=test */ if ((tribe_ptr[3] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    penalty <<= 1;
  }
  {
    /* @casm wide=dx:ax */ int32_t discount = penalty;
    cost -= discount;
  }
next_discount_village:
  /* @casm form=inc */ ++village_idx;
check_discount_village:
  value = tribe_count;
  if (village_idx >= value) goto restore_warpath_village;
  set_colony_by_route(village_idx);
  {
    /* @casm loc=al */ uint8_t village_nation = (uint8_t)tribe_nation;
    tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
    /* @casm form=dir-rm */ if (tribe_ptr[2] != village_nation) goto next_discount_village;
  }
  {
    /* @casm loc=al */ uint8_t mission_byte = tribe_ptr[5];
    /* @casm loc=cl form=wide-copy */ uint8_t mission_copy = mission_byte;
    value = (int16_t)((uint16_t)mission_byte & 0xf);
    if (value != nation_index) goto next_discount_village;
    /* @casm form=test */ if ((mission_copy & 0x10) == 0) goto regular_mission_discount;
  }
  ((int16_t *)&penalty)[0] = 0x3e8;
  /* @casm pad=nop */ goto check_capital_discount;
restore_warpath_village:
  set_colony_by_route(original_village);
  if (Unit[unit_index].profession == 24) {
    cost -= 1500;
  }
  tribe_ptr = casm_ds_u8_ptr((uint16_t)(current_tribe_offset));
  /* @casm form=test */ if ((tribe_ptr[3] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    cost -= 500;
  }
  {
    /* @casm loc=ax */ uint16_t lo = (uint16_t)cost;
    /* @casm loc=dx */ int16_t hi = (int16_t)(cost >> 16);
    /* @casm form=or */ if (hi > 0) goto store_warpath_cost;
    /* @casm flags=reuse */ if (hi < 0) goto set_minimum_cost;
    if (lo >= 500) goto store_warpath_cost;
set_minimum_cost:
    /* @casm form=sub-zero */ hi = 0;
    lo = 500;
store_warpath_cost:
    cost = (int32_t)(((uint32_t)(uint16_t)hi << 16) | lo);
  }
  /* @casm branch=near */ if (nation_index >= EUROPEAN_NATION_COUNT) goto choose_ai_warpath_target;
  /* @casm branch=near */ if (Player[nation_index].control != 0) goto choose_ai_warpath_target;
  /* @casm form=test */ if ((ovl12_game_flags & 1) == 0) goto prepare_warpath_dialog;
  value = display_lookup_secondary_index;
  target_nation = value;
  /* @casm branch=near pad=nop */ goto check_warpath_contact;
prepare_warpath_dialog:
  value = current_colony_id;
  ovl12_warpath_target_tribe = value;
  draw_related_18628(0, get_type_value_b_cached(tribe_nation));
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ovl12_game_section;
    /* @casm wide=dx:ax */ struct Ovl23Dialog far *opened = (/* @casm form=sub-zero stage=before-push */ ovl_23_thunk_1182__far_191F_0182(/* @casm form=lea */ ovl12_warpath_dialog_key, 0, section));
    dialog = opened;
    /* @casm branch=near */ if (/* @casm form=or */ opened == 0) goto done;
  }
  target_nation = 0;
inspect_warpath_target:
  value = nation_index;
  if (target_nation == value) goto next_warpath_target;
  value = display_lookup_secondary_index;
  if (target_nation == value) goto next_warpath_target;
  (/* @casm order=rtl */ ovl_23_thunk_1176__far_191F_0176(dialog, find_nth_string_in_buf(get_type_value_a_cached(target_nation)), /* @casm form=inc */ (target_nation + 1)));
next_warpath_target:
  /* @casm form=inc */ ++target_nation;
  if (target_nation < EUROPEAN_NATION_COUNT) goto inspect_warpath_target;
  value = ovl_23_thunk_116A__far_191F_016A(dialog);
  target_nation = value;
  if (value < 1) {
    value = 1;
  }
  target_nation = value;
  /* @casm form=dec */ --target_nation;
check_warpath_contact:
  value = colony_flag_byte_get(tribe_nation, target_nation);
  /* @casm form=test */ if (((uint8_t)value & 0x20) == 0) {
    draw_related_18628(0, get_type_value_a_cached(target_nation));
    (/* @casm form=shared-call-anchor anchor=first order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x16b7)), current_colony_id));
    /* @casm pad=nop */ return;
  }
  draw_related_18628(0, get_type_value_a_cached(target_nation));
  report_tile_coordinate(0, cost);
  value = ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x16c1)), current_colony_id);
  /* @casm branch=near */ if ((/* @casm form=dec */ --value) != 0) goto done;
  {
    /* @casm wide=dx:ax */ int32_t needed = cost;
    if ((int32_t)Nation[nation_index].gold >= needed) goto check_warpath_hostility;
  }
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x16d0)), current_colony_id));
  /* @casm pad=nop */ return;
check_warpath_hostility:
  if ((int16_t)get_2d_table_word(current_colony_id, target_nation) < 75) goto announce_warpath;
  draw_related_18628(0, get_type_value_a_cached(target_nation));
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x16dc)), current_colony_id));
  return;
choose_ai_warpath_target:
  value = display_lookup_primary_index;
  target_nation = value;
  value = colony_flag_byte_get(tribe_nation, value);
  /* @casm branch=near */ if (((uint8_t)value & 0x20) == 0) goto done;
  /* @casm branch=near */ if ((int16_t)get_2d_table_word(current_colony_id, target_nation) >= 75) goto done;
  {
    /* @casm wide=dx:ax */ int32_t needed = cost;
    /* @casm loc=ax */ uint16_t low = (uint16_t)needed;
    /* @casm loc=dx */ int16_t high = (int16_t)(needed >> 16);
    /* @casm loc=bx */ int16_t offset = nation_index * 316;
    /* @casm form=dir-rm */ if (*(int16_t *)(ovl12_nation_gold_bytes + offset + 2) > high) goto announce_warpath;
    /* @casm branch=near flags=reuse */ if (*(int16_t *)(ovl12_nation_gold_bytes + offset + 2) < high) goto done;
    /* @casm form=dir-rm branch=near */ if (*(uint16_t *)(ovl12_nation_gold_bytes + offset) < low) goto done;
  }
announce_warpath:
  draw_related_18628(0, get_type_value_b_cached(tribe_nation));
  draw_related_18628(1, get_type_value_b_cached(nation_index));
  draw_related_18628(2, get_type_value_a_cached(tribe_nation));
  draw_related_18628(3, get_type_value_b_cached(target_nation));
  turn_overlay_status_text(0x16e9, 1);
  trade_overlay_apply_credit(current_colony_id, target_nation, 100, 0);
  {
    /* @casm wide=dx:ax */ int32_t paid = cost;
    Nation[nation_index].gold -= paid;
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

#ifdef __CASM__
/* @casm-mem addr=0x315B note="Unit.profession, addressed by 28-byte unit offset." */
extern uint8_t visit_unit_profession_by_offset[];
#else
#define visit_unit_profession_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5236 note="Unit type attack strength, addressed by 14-byte unit-type offset." */
extern uint8_t visit_unit_type_attack_by_offset[];
#else
#define visit_unit_type_attack_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x917C note="Per-nation rank byte." */
extern uint8_t visit_nation_rank[];
#else
#define visit_nation_rank (((uint8_t *)(void *)(g_dos_ds + 0x917C)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x16F7 note="Dialog key DONTKNOWSHIPS." */
extern uint8_t visit_key_dontknowships[];
#else
#define visit_key_dontknowships (((uint8_t *)(void *)(g_dos_ds + 0x16F7)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x932A */
extern int16_t ovl12_menu_str_trade;
#else
#define ovl12_menu_str_trade ((((casm_u_i16 *)(void *)(g_dos_ds + 0x932A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x932C */
extern int16_t ovl12_menu_str_gift;
#else
#define ovl12_menu_str_gift ((((casm_u_i16 *)(void *)(g_dos_ds + 0x932C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9336 */
extern int16_t ovl12_menu_str_incite_war;
#else
#define ovl12_menu_str_incite_war ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9336))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9338 */
extern int16_t ovl12_menu_str_demand_tribute;
#else
#define ovl12_menu_str_demand_tribute ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9338))->v))
#endif

/* Dialog ABI exposes the offset and segment as adjacent stack words. */
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern struct Ovl23Choice __far *visit_add_choice_words(uint16_t offset, uint16_t segment, uint8_t __far *text, int16_t identifier);

/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t visit_show_dialog_words(uint16_t offset, uint16_t segment);

#ifdef __CASM__
/* @casm-stub addr=0x4C27 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_process_mission_heresy_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_process_mission_heresy_via_thunk ovl_12_thunk_23A4
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C36 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_handle_native_warpath_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_handle_native_warpath_via_thunk ovl_12_thunk_23C8
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C45 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_process_village_mission_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_process_village_mission_via_thunk ovl_12_thunk_23EC
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C4A seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern int16_t ovl12_handle_wagon_relations_via_thunk(int16_t unit_index, int16_t colony, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_handle_wagon_relations_via_thunk ovl_12_thunk_23F8
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C4F seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern void ovl12_handle_native_extortion_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_handle_native_extortion_via_thunk ovl_12_thunk_2404
#endif

#ifdef __CASM__
/* @casm-stub addr=0x4C59 seg=0x0000 cc=far-caller note="Same-module call to original far dispatch trampoline." */
extern int16_t ovl12_visit_native_chief_via_thunk(int16_t unit_index, int16_t nation_index, int16_t tribe_nation);
#else
#define ovl12_visit_native_chief_via_thunk ovl_12_thunk_241C
#endif

/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller note="crt_sprintf with one far string argument." */
extern int16_t visit_sprintf_far(uint8_t *buffer, uint8_t *format, uint8_t __far *argument);

/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint32_t ovl12_load_dialog_1182_bx_ax_dx(uint8_t *section, uint8_t *key, uint16_t variant);
/* ovl_12_thunk_216C: ; resident image 0x1A35C; target 0000:4528 */

/* Dispatch a village visit, choosing AI actions or presenting the player with a menu. */
/* @casm-func addr=0x4528 seg=0x0000 size=1785 cc=far-caller save-regs=si locals="int16_t tribe_nation, uint8_t text[80], int16_t choice, int16_t saved_unit_count, int16_t result, int16_t dialog_segment, int16_t dialog_offset, int16_t extra_offered, int16_t tribe_offset, int16_t colony, int16_t tension, int16_t tile_colony, int16_t nation_index, uint8_t message[80], int16_t alarm" */
int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y) {
  int16_t tribe_nation;
  uint8_t text[80];
  int16_t choice;
  int16_t saved_unit_count;
  int16_t result;
  int16_t dialog_segment;
  int16_t dialog_offset;
  int16_t extra_offered;
  int16_t tribe_offset;
  int16_t colony;
  int16_t tension;
  int16_t tile_colony;
  int16_t nation_index;
  uint8_t message[80];
  int16_t alarm;
  /* @casm loc=ax init=uninit */ int16_t a;
  /* @casm loc=bx init=uninit */ int16_t b;
  /* @casm loc=cx init=uninit */ int16_t c;
  /* @casm loc=si init=uninit */ int16_t i;
  result = 1;
  extra_offered = 0;
  /* @casm form=sub-zero */ a = 0;
  dialog_segment = a;
  dialog_offset = a;
  a = unit_count;
  saved_unit_count = a;
  a = calc_bonuses_inner_18BE0(tile_x, tile_y);
  colony = a;
  set_colony_by_route(a);
  b = (unit_index * UNIT_STRIDE);
  a = (uint16_t)unit_owner_by_offset[b] & 15;
  nation_index = a;
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  c = (casm_ds_u8_ptr((uint16_t)(b)))[2];
  tribe_nation = c;
  c -= 4;
  tribe_offset = c;
  a = get_2d_table_word(c, a);
  alarm = a;
  i = nation_index;
  i <<= 1;
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  a = *(int16_t *)(casm_ds_u8_ptr((uint16_t)(b)) + i + 10);
  tension = a;
  if (nation_index >= EUROPEAN_NATION_COUNT) goto check_ship_visitation;
  if (Player[nation_index].control != 0) goto check_ship_visitation;
  if (audio_paused != 0) goto check_ship_visitation;
  if (current_colony_id != 0) goto check_second_music_track;
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(7));
  /* @casm pad=nop */ goto check_ship_visitation;
check_second_music_track:
  if (current_colony_id != 1) goto select_default_music;
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(6));
  /* @casm pad=nop */ goto check_ship_visitation;
select_default_music:
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(5));
check_ship_visitation:
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto choose_visit_mode;
  if (visit_unit_type_by_offset[b] > UNIT_TYPE_SHIP_MAX) goto choose_visit_mode;
  a = colony_flag_byte_get(nation_index, tribe_nation);
  if (((uint8_t)a & 0x20) != 0) goto check_entry_alarm;
  (/* @casm form=lea */ turn_overlay_dialog(visit_key_dontknowships));
  /* @casm branch=near */ goto finish_village_visit;
check_entry_alarm:
  if (alarm >= 75) goto reject_ship_visit;
  if (tension < 64) goto choose_visit_mode;
reject_ship_visit:
  a = get_type_value_b_cached(tribe_nation);
  draw_related_18628(0, a);
  ovl_23_thunk_119C__far_191F_019C(casm_ds_u8_ptr((uint16_t)(0x1705)), current_colony_id);
  /* @casm branch=near pad=nop */ goto finish_village_visit;
choose_visit_mode:
  if (nation_index >= EUROPEAN_NATION_COUNT) goto dispatch_ai_unit_type;
  /* @casm branch=near */ if (Player[nation_index].control == 0) goto prepare_visit_dialog;
dispatch_ai_unit_type:
  b = (unit_index * UNIT_STRIDE);
  a = visit_unit_type_by_offset[b];
  /* @casm branch=near pad=nop */ goto type_dispatch;
check_ai_warpath:
  a = get_2d_table_word(current_colony_id, display_lookup_primary_index);
  if (a >= 75) goto check_ai_mission;
  a = colony_flag_byte_get(display_lookup_primary_index, tribe_nation);
  if (((uint8_t)a & 0x20) == 0) goto check_ai_mission;
  b = display_lookup_primary_index;
  {
    /* @casm loc=al */ uint8_t rank = visit_nation_rank[b];
    b = nation_index;
    if (visit_nation_rank[b] >= rank) goto check_ai_mission;
  }
  b = (b * 316);
  if (*(int32_t *)(ovl12_nation_gold_bytes + b) < 1500) goto check_ai_mission;
  a = random_in_range(0, 4);
  /* @casm form=or */ if (a != 0) goto choose_ai_warpath;
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  if ((int8_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] < 0) goto check_ai_mission;
choose_ai_warpath:
  choice = 7;
  /* @casm branch=near */ goto dispatch_visit_choice;
check_ai_mission:
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  if ((int8_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] >= 0) goto check_ai_mission_owner;
  choice = 3;
  /* @casm branch=near */ goto dispatch_visit_choice;
check_ai_mission_owner:
  a = (uint16_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] & 15;
  /* @casm branch=near */ if (a == nation_index) goto finish_village_visit;
  choice = 4;
  /* @casm branch=near */ goto dispatch_visit_choice;
choose_ai_trade:
  choice = 1;
  /* @casm branch=near */ goto dispatch_visit_choice;
check_ai_chief_visit:
  b = (unit_index * UNIT_STRIDE);
  a = (/* @casm order=rtl */ find_colony_at_tile(ovl12_unit_x_bytes[b], ovl12_unit_y_bytes[b]));
  tile_colony = a;
  choice = 9;
  /* @casm branch=near pad=nop */ goto dispatch_visit_choice;
choose_ai_chief_visit:
  choice = 6;
  /* @casm branch=near */ goto dispatch_visit_choice;
check_ai_training_status:
  a = get_colony_owner_status(unit_index);
  /* @casm branch=near form=or */ if (a < 0) goto finish_village_visit;
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_profession_by_offset[b] == 28) goto check_ai_training_alarm;
  /* @casm branch=near */ if (visit_unit_profession_by_offset[b] != 25) goto finish_village_visit;
check_ai_training_alarm:
  /* @casm branch=near */ if (alarm >= 75) goto finish_village_visit;
  choice = 5;
  /* @casm branch=near pad=nop */ goto dispatch_visit_choice;
type_dispatch:
  /* @casm form=dec */ --a;
  /* @casm switch=dense form=switch-head */
  switch (a) {
    case 0: goto check_ai_chief_visit;
    case 2: goto check_ai_warpath;
    case 3: goto check_ai_chief_visit;
    case 4: goto choose_ai_chief_visit;
    case 10: goto check_ai_chief_visit;
    case 11: goto choose_ai_trade;
    default: goto check_ai_training_status;
  }
prepare_visit_dialog:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)
  current_tribe->state |= TRIBE_STATE_FLAG_VISITED;
#ifndef __CASM__
  col_patch_record_village_visit(colony, -1, -1);
#endif
#endif
  dispatch_flag_action(7);
  b = (int16_t)current_colony_row_ptr;
  {
    /* @casm loc=bl */ uint8_t level = (casm_ds_u8_ptr((uint16_t)(b)))[2];
    /* @casm form=sub-zero */ b = level;
  }
  /* @casm form=shift-add */ b *= 6;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, *(int16_t *)(ovl12_village_kind_bytes + b)));
  a = get_type_value_a_cached(tribe_nation);
  turn_overlay_set_nation_palette(1, a);
  crt_strcpy(text, casm_ds_u8_ptr((uint16_t)(0x1710)));
  if (alarm < 75) goto append_hostile_greeting;
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, casm_ds_u8_ptr((uint16_t)(0x1718))));
  goto choose_greeting_music;
append_hostile_greeting:
  if (alarm < 50) goto append_neutral_greeting;
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, casm_ds_u8_ptr((uint16_t)(0x171c))));
  goto choose_greeting_music;
append_neutral_greeting:
  if (alarm >= 25) goto append_wary_greeting;
  i = nation_index;
  i <<= 1;
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  if (*(int16_t *)(casm_ds_u8_ptr((uint16_t)(b)) + i + 10) < 128) goto append_native_greeting;
append_wary_greeting:
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, casm_ds_u8_ptr((uint16_t)(0x1720))));
  goto choose_greeting_music;
append_native_greeting:
  if (current_colony_id != 2) goto append_default_greeting;
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, casm_ds_u8_ptr((uint16_t)(0x1727))));
  goto choose_greeting_music;
append_default_greeting:
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, casm_ds_u8_ptr((uint16_t)(0x172e))));
choose_greeting_music:
  if (alarm < 50) goto load_visit_dialog;
  if (current_colony_id != 0) goto check_second_greeting_music;
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(7));
  /* @casm pad=nop */ goto load_visit_dialog;
check_second_greeting_music:
  if (current_colony_id != 1) goto select_default_greeting_music;
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(6));
  /* @casm pad=nop */ goto load_visit_dialog;
select_default_greeting_music:
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(5));
load_visit_dialog:
  {
    /* @casm wide=dx:ax */ uint32_t dialog = (/* @casm form=lea */ ovl12_load_dialog_1182_bx_ax_dx(ovl12_game_section, text, /* @casm form=sub-zero */ 0));
    dialog_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    /* @casm form=or */ if (dialog != 0) goto check_trade_options;
  }
  /* @casm branch=near */ goto finish_village_visit;
check_trade_options:
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] == UNIT_TYPE_WAGON_TRAIN) goto add_trade_option;
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto check_chief_option;
  if (visit_unit_type_by_offset[b] > UNIT_TYPE_SHIP_MAX) goto check_chief_option;
add_trade_option:
  if (alarm >= 75) goto add_gift_option;
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, (/* @casm form=shared-call */ find_nth_string_in_buf(ovl12_menu_str_trade)), 1));
  /* @casm pad=nop */ goto check_chief_option;
add_gift_option:
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, (/* @casm form=shared-call */ find_nth_string_in_buf(ovl12_menu_str_gift)), 2));
check_chief_option:
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] == 5) {
    (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_speak_chief), 6));
  }
  b = (unit_index * UNIT_STRIDE);
  if (visit_unit_type_by_offset[b] < UNIT_TYPE_SHIP_MIN) goto check_attack_strength;
  if (visit_unit_type_by_offset[b] <= UNIT_TYPE_SHIP_MAX) goto check_native_contact;
check_attack_strength:
  b = (unit_index * UNIT_STRIDE);
  /* @casm form=sub-zero */ b = visit_unit_type_by_offset[b];
  /* @casm form=shift-add */ b *= 14;
  if (visit_unit_type_attack_by_offset[b] <= 1) goto check_native_contact;
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_attack), 9));
  extra_offered = 1;
check_native_contact:
  a = colony_flag_byte_get(nation_index, tribe_nation);
  /* @casm branch=near */ if (((uint8_t)a & 0x40) == 0) goto check_extra_visit_option;
  b = (unit_index * UNIT_STRIDE);
  /* @casm branch=near */ if (visit_unit_type_by_offset[b] != 3) goto check_training_option;
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  if ((int8_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] >= 0) goto check_mission_owner;
  (/* @casm form=shared-call order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_establish_mission), 3));
  /* @casm pad=nop */ goto add_warpath_option;
check_mission_owner:
  a = (uint16_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] & 15;
  if (a == nation_index) goto add_warpath_option;
  (/* @casm order=rtl */ crt_far_strcpy((uint8_t __far *)text, find_nth_string_in_buf(ovl12_menu_str_denounce_mission)));
  b = (int16_t)casm_ptr_to_ds16(current_tribe);
  a = (uint16_t)(casm_ds_u8_ptr((uint16_t)(b)))[5] & 15;
  a = get_type_value_a_cached(a);
  (/* @casm order=rtl */ visit_sprintf_far(message, text, find_nth_string_in_buf(a)));
  (/* @casm form=shared-call order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, (uint8_t __far *)message, 4));
add_warpath_option:
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, (/* @casm form=shared-call */ find_nth_string_in_buf(ovl12_menu_str_incite_war)), 7));
  /* @casm branch=near */ goto check_extra_visit_option;
check_training_option:
  a = get_colony_owner_status(unit_index);
  /* @casm form=or */ if (a < 0) goto check_tribute_option;
  b = (unit_index * UNIT_STRIDE);
  {
    /* @casm loc=bl */ uint8_t unit_type = visit_unit_type_by_offset[b];
    /* @casm loc=al form=wide-copy */ uint8_t kind = unit_type;
    /* @casm form=sub-zero */ b = unit_type;
    c = b;
    b <<= 1;
    b += c;
    b <<= 1;
    b += c;
    b <<= 1;
    if (visit_unit_type_attack_by_offset[b] >= 2) goto check_tribute_option;
    if (kind == 5) goto check_tribute_option;
  }
  a = get_colony_owner_status(unit_index);
  if (a == 27) goto check_tribute_option;
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_live_among), 5));
check_tribute_option:
  b = (unit_index * UNIT_STRIDE);
  {
    /* @casm loc=bl */ uint8_t unit_type = visit_unit_type_by_offset[b];
    /* @casm loc=al form=wide-copy */ uint8_t kind = unit_type;
    /* @casm form=sub-zero */ b = unit_type;
    c = b;
    b <<= 1;
    b += c;
    b <<= 1;
    b += c;
    b <<= 1;
    if (visit_unit_type_attack_by_offset[b] == 0) goto check_extra_visit_option;
    if (kind < 13) goto add_tribute_option;
    if (kind <= 18) goto check_extra_visit_option;
  }
add_tribute_option:
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, (/* @casm form=shared-call */ find_nth_string_in_buf(ovl12_menu_str_demand_tribute)), 8));
check_extra_visit_option:
  if (extra_offered != 0) goto add_cancel_option;
  b = (unit_index * UNIT_STRIDE);
  {
    /* @casm loc=bl */ uint8_t unit_type = visit_unit_type_by_offset[b];
    /* @casm loc=al form=wide-copy */ uint8_t kind = unit_type;
    /* @casm form=sub-zero */ b = unit_type;
    c = b;
    b <<= 1;
    b += c;
    b <<= 1;
    b += c;
    b <<= 1;
    if (visit_unit_type_attack_by_offset[b] == 0) goto add_cancel_option;
    if (kind < 13) goto add_attack_option;
    if (kind <= 18) goto add_cancel_option;
  }
add_attack_option:
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_attack), 9));
add_cancel_option:
  (/* @casm order=rtl */ visit_add_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl12_menu_str_cancel), 10));
  a = visit_show_dialog_words(dialog_offset, dialog_segment);
  choice = a;
  ovl_31_thunk_11A8__far_191F_01A8(dialog_offset, dialog_segment);
  /* @casm form=sub-zero */ a = 0;
  dialog_segment = a;
  dialog_offset = a;
dispatch_visit_choice:
  a = choice;
  /* @casm branch=near pad=nop */ goto choice_dispatch;
choice_trade:
  (/* @casm form=shared-call */ ovl12_trade_with_village_via_thunk(unit_index, colony, nation_index, tribe_nation));
finish_trade_choice:
  /* @casm branch=near */ goto finish_village_visit;
choice_gift:
  a = ovl12_handle_wagon_relations_via_thunk(unit_index, colony, nation_index, tribe_nation);
check_trade_result:
  /* @casm branch=near form=or */ if (a == 0) goto finish_village_visit;
  result = 2;
  /* @casm branch=near */ goto finish_village_visit;
choice_establish_mission:
  result = 2;
  (/* @casm form=shared-call */ ovl12_process_village_mission_via_thunk(unit_index, nation_index, tribe_nation));
finish_mission_choice:
  /* @casm branch=near */ goto finish_village_visit;
choice_denounce_mission:
  (/* @casm form=shared-call */ ovl12_process_mission_heresy_via_thunk(unit_index, nation_index, tribe_nation));
  /* @casm pad=nop */ goto finish_mission_choice;
choice_incite_war:
  (/* @casm form=shared-call */ ovl12_handle_native_warpath_via_thunk(unit_index, nation_index, tribe_nation));
  /* @casm pad=nop */ goto finish_mission_choice;
choice_speak_to_chief:
  a = ovl12_visit_native_chief_via_thunk(unit_index, nation_index, tribe_nation);
  goto check_trade_result;
choice_training:
  (/* @casm form=shared-call order=rtl */ ovl12_handle_native_training_via_thunk(unit_index, nation_index, tribe_nation, 0));
  goto finish_trade_choice;
choice_demand_tribute:
  (/* @casm form=shared-call */ ovl12_handle_native_extortion_via_thunk(unit_index, nation_index, tribe_nation));
  /* @casm pad=nop */ goto finish_mission_choice;
choice_flag:
  colony_flag_or_set(nation_index, tribe_nation, 4);
  result = 0;
  /* @casm pad=nop */ goto finish_village_visit;
choice_dispatch:
  /* @casm form=dec */ --a;
  /* @casm switch=dense form=switch-head */
  switch (a) {
    case 0: goto choice_trade;
    case 1: goto choice_gift;
    case 2: goto choice_establish_mission;
    case 3: goto choice_denounce_mission;
    case 4: goto choice_training;
    case 5: goto choice_speak_to_chief;
    case 6: goto choice_incite_war;
    case 7: goto choice_demand_tribute;
    case 8: goto choice_flag;
    default: goto finish_village_visit;
  }
finish_village_visit:
  set_related_1900C(1);
  a = unit_count;
  /* @casm form=dir-rm */ if (saved_unit_count != a) {
    return 2;
  }
  if (result == 1) {
    update_unit_field_02(unit_index);
  }
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0x248 label=loc_4C22 */
/* @casm-thunk target=0x1a1f:0x3a4 label=loc_4C27 */
/* @casm-thunk target=0x1a1f:0x3b0 label=loc_4C2C */
/* @casm-thunk target=0x1a1f:0x3bc label=loc_4C31 */
/* @casm-thunk target=0x1a1f:0x3c8 label=loc_4C36 */
/* @casm-thunk target=0x1a1f:0x3d4 label=loc_4C3B */
/* @casm-thunk target=0x1a1f:0x3e0 label=loc_4C40 */
/* @casm-thunk target=0x1a1f:0x3ec label=loc_4C45 */
/* @casm-thunk target=0x1a1f:0x3f8 label=loc_4C4A */
/* @casm-thunk target=0x1a1f:0x404 label=loc_4C4F */
/* @casm-thunk target=0x1a1f:0x410 label=loc_4C54 */
/* @casm-thunk target=0x1a1f:0x41c label=loc_4C59 */
/* @casm-thunk target=0x1a1f:0x428 label=loc_4C5E */
/* @casm-thunk target=0x1a1f:0x434 label=loc_4C63 */
/* @casm-thunk target=0x1a1f:0x44c label=loc_4C68 */
/* @casm-pad bytes=3 byte=0x00 */
