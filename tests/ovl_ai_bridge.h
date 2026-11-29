/* Bridge for AI, Native, and Diplomacy overlays (ovl_11..ovl_15).
 *
 * Completes full 16/16 core gameplay module linking across:
 *   seg001, seg002, ovl_03, ovl_04, ovl_06, ovl_07, ovl_08,
 *   ovl_11, ovl_12, ovl_13, ovl_14, ovl_15, ovl_16, ovl_18, ovl_19, ovl_20.
 */
#ifndef OVL_AI_BRIDGE_H
#define OVL_AI_BRIDGE_H

#include <stdint.h>
#include "overlay_stubs.h"

/* Shared DS tables unified across ovl_08, ovl_11, ovl_12, ovl_13, ovl_14, ovl_15 */
extern uint8_t census_nation_rank[4];         /* DS:0x917C */
extern int8_t  nation_ai_personality[4][3];   /* DS:0x9566 */
extern uint8_t ai_region_posture[4][16];      /* DS:0x9870 */
extern int16_t native_trade_buy_demand[16];   /* DS:0x9E58 */
extern int16_t native_trade_sell_supply[16];  /* DS:0x9E78 */
extern int16_t diplomacy_pause_flag;          /* DS:0x1740 */
extern int16_t current_tribe_id;              /* DS:0x8D4C */

/* Real entry points from linked ovl_11..ovl_15 */
extern int16_t find_tribe_at_occupied_tile(int16_t x, int16_t y);
extern int16_t find_nearest_tribe(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter);
extern int16_t score_nearby_nations(int16_t village, int16_t *score_out);
extern void    adjust_tribe_relation(int16_t tribe_group, int16_t nation, int16_t delta);
extern int16_t village_trade_score(int16_t village, int16_t nation, int16_t x, int16_t y);
extern void    clear_village_missions(int16_t tribe_group, int16_t nation);

extern int16_t ovl12_create_village(int16_t nation, int16_t tile_x, int16_t tile_y);
extern void    ovl12_remove_village(int16_t tribe_index);
extern int16_t ovl12_process_native_unit_turn(int16_t unit_index);
extern void    ovl12_move_native_unit(int16_t unit_index);
extern void    ovl12_spawn_village_units(int16_t tribe_index);
extern void    ovl12_update_native_grudges(int16_t native_nation_index);
extern void    ovl12_evaluate_native_trade(void);
extern int16_t ovl12_visit_native_village(int16_t unit_index, int16_t tile_x, int16_t tile_y);

extern void    run_ai_nation_turn(int16_t nation);
extern void    plan_ai_nation_turn(int16_t nation);
extern void    plan_ai_nation_strategy(int16_t nation);
extern int16_t score_ai_nation(int16_t nation);
extern void    plan_ai_colony_turn(int16_t colony_index_arg);

extern void    rank_european_nations(void);
extern int16_t calculate_ship_adjusted_strength(int16_t unit_index);
extern void    process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
extern int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index);
extern int16_t handle_native_colony_interaction(int16_t nation, int16_t native_nation, int16_t unit_index, int16_t direction_offset);

void ovl_ai_bridge_init(void);

#endif /* OVL_AI_BRIDGE_H */
