/* VROOMM overlay 13 — European AI strategic planning, nation turn orchestration,
 * unit mission planning, Europe purchases, and priority queue management.
 * Original executable payload offset 0x4C270 (29,520 bytes).
 * Whole-function C99 with byte-exact DOS code generation through CASM annotations. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void clear_ai_priority_entry(int16_t nation, int16_t entry_index);
extern void clear_nearby_ai_local_entries(int16_t nation, int16_t category, int16_t x, int16_t y, int16_t radius);
extern void shift_ai_priority_entries(int16_t nation, int16_t insert_at);
extern void shift_ai_local_entries(int16_t nation, int16_t insert_at);
extern void shift_ai_candidates(int16_t insert_at);
extern int16_t highest_matching_ai_priority(int16_t nation, int16_t x, int16_t y, int16_t category);
extern void insert_ai_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
extern void insert_ai_local_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
extern void insert_ai_candidate(int16_t key, int16_t priority, int16_t attribute_4, int16_t attribute_5);
extern void reset_ai_candidates(void);
extern void rebuild_ai_priority_entries(int16_t nation);
extern void clear_ai_local_priority_entries(int16_t nation);
extern int16_t score_ai_nation(int16_t nation);
extern int16_t score_ai_nation_relationship(int16_t nation, int16_t other_nation);
extern int16_t score_ai_tile(int16_t nation, int16_t tile_x, int16_t tile_y);
extern int16_t score_ai_colony_tile(int16_t tile_x, int16_t tile_y);
extern int16_t select_ai_priority_entry(int16_t nation);
extern int16_t score_ai_neighbor_tiles(int16_t nation, int16_t origin_x, int16_t origin_y, int16_t score_hostility, int16_t expected_wagon_flag);
extern int16_t score_ai_table_entry(int16_t nation, int16_t other_nation, int16_t check_hostility, int16_t unit_index);
extern int16_t evaluate_ai_tile(int16_t tile_x, int16_t tile_y, int16_t nation, int16_t check_hostility);
extern void plan_ai_nation_turn(int16_t nation);
extern void assign_unit_order_destination(int16_t unit_index, int16_t sprite, int16_t target_x, int16_t target_y);
extern int16_t plan_ai_unit_turn(int16_t unit_index);
extern void dispatch_ai_unit_order(int16_t unit_index);
extern uint16_t ovl_13_constant_one(void);
extern int16_t purchase_ai_unit(int16_t candidate_index);
extern void refresh_ai_colony(int16_t colony_index);
extern void plan_ai_nation_strategy(int16_t nation);
extern void run_ai_nation_turn(int16_t nation);
#endif

#ifdef __CASM__
/* @casm-mem addr=0x173C */
extern uint16_t ai_invasion_region_mask;
#else
#define ai_invasion_region_mask ((((casm_u_u16 *)(void *)(g_dos_ds + 0x173C))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x173E */
extern uint16_t ai_settlement_region_mask;
#else
#define ai_settlement_region_mask ((((casm_u_u16 *)(void *)(g_dos_ds + 0x173E))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9870 */
extern uint8_t ai_region_posture[];
#else
#define ai_region_posture (((uint8_t *)(void *)(g_dos_ds + 0x9870)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E98 */
extern uint8_t ai_region_enemy_pressure[];
#else
#define ai_region_enemy_pressure (((uint8_t *)(void *)(g_dos_ds + 0x9E98)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x1740 */
extern int16_t ai_diplomatic_pause_flag;
#else
#define ai_diplomatic_pause_flag ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1740))->v))
#endif

#ifdef __CASM__
/* @casm-struct size=0xCA */
struct AiPlannerColony {
  /* @casm-field offset=0x1B size=1 */ uint8_t threat_flags;
  /* @casm-field offset=0x1E size=1 */ uint8_t defense_extra;
  /* @casm-field offset=0x8E size=1 */ int8_t garrison_deficit;};
#else
#pragma pack(push, 1)
struct AiPlannerColony {
  uint8_t _pad_00[27];
  uint8_t threat_flags;
  uint8_t _pad_1c[2];
  uint8_t defense_extra;
  uint8_t _pad_1f[111];
  int8_t garrison_deficit;
  uint8_t _pad_8f[59];
};
#pragma pack(pop)
#endif

/* Same-module FAR call sites must enter the original resident-thunk */
/* dispatch table (PUSH CS / CALL rel16), not bypass it with a direct call. */
#ifdef __CASM__
/* @casm-stub addr=0x72E5 seg=0x0000 cc=far-caller */
extern void dispatch_clear_ai_priority_entry(int16_t nation, int16_t entry_index);
#else
#define dispatch_clear_ai_priority_entry clear_ai_priority_entry
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72D1 seg=0x0000 cc=far-caller */
extern void dispatch_insert_ai_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
#else
#define dispatch_insert_ai_priority_entry insert_ai_priority_entry
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72F9 seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_nation_relationship(int16_t nation, int16_t other_nation);
#else
#define dispatch_score_ai_nation_relationship score_ai_nation_relationship
#endif

#ifdef __CASM__
/* @casm-stub addr=0x7303 seg=0x0000 cc=far-callee */
extern void dispatch_shift_ai_priority_entries(int16_t nation, int16_t insert_at);
#else
#define dispatch_shift_ai_priority_entries shift_ai_priority_entries
#endif

#ifdef __CASM__
/* @casm-stub addr=0x7317 seg=0x0000 cc=far-callee */
extern void dispatch_shift_ai_local_entries(int16_t nation, int16_t insert_at);
#else
#define dispatch_shift_ai_local_entries shift_ai_local_entries
#endif

#ifdef __CASM__
/* @casm-stub addr=0x732B seg=0x0000 cc=far-callee */
extern void dispatch_shift_ai_candidates(int16_t insert_at);
#else
#define dispatch_shift_ai_candidates shift_ai_candidates
#endif

#ifdef __CASM__
/* @casm-stub addr=0x7326 seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_tile(int16_t nation, int16_t unit_index, int16_t other);
#else
#define dispatch_score_ai_tile score_ai_tile
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72E0 seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_nation(int16_t nation);
#else
#define dispatch_score_ai_nation score_ai_nation
#endif

#ifdef __CASM__
/* @casm-stub addr=0x733A seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_table_entry(int16_t nation, int16_t other_nation, int16_t flags, int16_t unit_index);
#else
#define dispatch_score_ai_table_entry score_ai_table_entry
#endif

/* @casm-stub addr=0x72FE seg=0x0000 cc=far-caller */
extern int16_t dispatch_ai_constant_one(int16_t candidate_index);

#ifdef __CASM__
/* @casm-stub addr=0x7308 seg=0x0000 cc=far-caller */
extern int16_t dispatch_plan_ai_unit_turn(int16_t unit_index);
#else
#define dispatch_plan_ai_unit_turn plan_ai_unit_turn
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72D6 seg=0x0000 cc=far-caller */
extern int16_t dispatch_evaluate_ai_tile(int16_t x, int16_t y, int16_t nation, int16_t check_hostility);
#else
#define dispatch_evaluate_ai_tile evaluate_ai_tile
#endif

#ifdef __CASM__
/* @casm-stub addr=0x7335 seg=0x0000 cc=far-caller */
extern void dispatch_reset_ai_candidates(void);
#else
#define dispatch_reset_ai_candidates reset_ai_candidates
#endif

/* Word-pair views of two four-byte AI priority lists. The first word */
/* packages the tile coordinate bytes; the second packages category/priority. */
enum AiPriorityStorage {
  AI_PRIORITY_COORDINATES_DS = -26448,
  AI_PRIORITY_TAG_DS = -26446,
  AI_LOCAL_COORDINATES_DS = -24918,
  AI_LOCAL_TAG_DS = -24916,
  AI_PRIORITY_ENTRY_BYTES = 4
};

#ifdef __CASM__
/* @casm-struct size=6 base=0xA0DC */
struct AiCandidate {
  /* @casm-field offset=0x00 size=2 */ int16_t key;
  /* @casm-field offset=0x02 size=2 */ int16_t priority;
  /* @casm-field offset=0x04 size=1 */ uint8_t attribute_4;
  /* @casm-field offset=0x05 size=1 */ uint8_t attribute_5;};
#else
#pragma pack(push, 1)
struct AiCandidate {
  int16_t key;
  int16_t priority;
  uint8_t attribute_4;
  uint8_t attribute_5;
};
#pragma pack(pop)
#define AiCandidate ((struct AiCandidate *)(void *)casm_native_ds_ptr(0xA0DC))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x1A1F:0x05A8 cc=far-caller */
extern void refresh_colony_from_overlay14(int16_t colony_index);
#else
extern void plan_ai_colony_turn(int16_t colony_index_arg);
#define refresh_colony_from_overlay14 plan_ai_colony_turn
#endif

/* These byte field views are used only where the original code already */
/* holds a scaled record offset, e.g. BX = 4 * (nation * 64 + entry). */
/* Reserved frame words preserve the original stack layout. */
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern uint16_t selected_player_offset;
#else
#define selected_player_offset (CASM_DS_U16(0x84FC))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9790 */
extern uint8_t ai_purchase_price_by_offset[];
#else
#define ai_purchase_price_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9790)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x978D */
extern uint8_t ai_purchase_type_by_offset[];
#else
#define ai_purchase_type_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x978D)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t ai_purchase_nation_word;
#else
#define ai_purchase_nation_word (active_nation)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x85C8 */
extern uint8_t ai_nation_target_basis_by_offset[];
#else
#define ai_nation_target_basis_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x85C8)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x947E */
extern uint8_t ai_nation_actual_count_by_offset[];
#else
#define ai_nation_actual_count_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x947E)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern uint8_t ai_nation_relationship_count_by_offset[];
#else
#define ai_nation_relationship_count_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x94E6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B0 */
extern uint8_t ai_priority_x_by_offset[];
#else
#define ai_priority_x_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x98B0)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B1 */
extern uint8_t ai_priority_y_by_offset[];
#else
#define ai_priority_y_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x98B1)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B2 */
extern uint8_t ai_priority_category_by_offset[];
#else
#define ai_priority_category_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x98B2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B3 */
extern int8_t ai_priority_priority_by_offset[];
#else
#define ai_priority_priority_by_offset (((int8_t *)(void *)(g_dos_ds + 0x98B3)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EAA */
extern uint8_t ai_local_priority_x_by_offset[];
#else
#define ai_local_priority_x_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9EAA)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EAB */
extern uint8_t ai_local_priority_y_by_offset[];
#else
#define ai_local_priority_y_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9EAB)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EAC */
extern uint8_t ai_local_priority_category_by_offset[];
#else
#define ai_local_priority_category_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9EAC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EAD */
extern int8_t ai_local_priority_priority_by_offset[];
#else
#define ai_local_priority_priority_by_offset (((int8_t *)(void *)(g_dos_ds + 0x9EAD)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B4 */
extern uint8_t ai_priority_next_coordinates_by_offset[];
#else
#define ai_priority_next_coordinates_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x98B4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x98B6 */
extern uint8_t ai_priority_next_tag_by_offset[];
#else
#define ai_priority_next_tag_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x98B6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EAE */
extern uint8_t ai_local_priority_next_coordinates_by_offset[];
#else
#define ai_local_priority_next_coordinates_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9EAE)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EB0 */
extern uint8_t ai_local_priority_next_tag_by_offset[];
#else
#define ai_local_priority_next_tag_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9EB0)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x54F6 */
extern uint8_t ai_table_score_by_offset[];
#else
#define ai_table_score_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0xA)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0DC */
extern uint8_t ai_candidate_key_by_offset[];
#else
#define ai_candidate_key_by_offset (((uint8_t *)(void *)(g_dos_ds + 0xA0DC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0DE */
extern uint8_t ai_candidate_priority_by_offset[];
#else
#define ai_candidate_priority_by_offset (((uint8_t *)(void *)(g_dos_ds + 0xA0DE)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0E0 */
extern uint8_t ai_candidate_attribute_4_by_offset[];
#else
#define ai_candidate_attribute_4_by_offset (((uint8_t *)(void *)(g_dos_ds + 0xA0E0)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0E1 */
extern uint8_t ai_candidate_attribute_5_by_offset[];
#else
#define ai_candidate_attribute_5_by_offset (((uint8_t *)(void *)(g_dos_ds + 0xA0E1)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9EA8 */
extern int16_t ai_tile_cached_score;
#else
#define ai_tile_cached_score ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9EA8))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t ai_unit_type_props_combat_attack_base_by_offset[];
#else
#define ai_unit_type_props_combat_attack_base_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x00B4 */
extern int8_t ai_eval_neighbor_x[];
#else
#define ai_eval_neighbor_x (((int8_t *)(void *)(((uint8_t *)(void *)x_offsets))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x00BE */
extern int8_t ai_eval_neighbor_y[];
#else
#define ai_eval_neighbor_y (((int8_t *)(void *)(((uint8_t *)(void *)y_offsets))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t ai_unit_x_by_offset[];
#else
#define ai_unit_x_by_offset (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t ai_unit_y_by_offset[];
#else
#define ai_unit_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t ai_unit_type_by_offset[];
#else
#define ai_unit_type_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3148 */
extern uint8_t ai_unit_flags_by_offset[];
#else
#define ai_unit_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3149 */
extern uint8_t ai_unit_moves_spent_by_offset[];
#else
#define ai_unit_moves_spent_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x5)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern uint8_t ai_unit_colony_id_by_offset[];
#else
#define ai_unit_colony_id_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314B */
extern uint8_t ai_unit_sprite_by_offset[];
#else
#define ai_unit_sprite_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x7)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t ai_unit_order_by_offset[];
#else
#define ai_unit_order_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t ai_unit_goto_x_by_offset[];
#else
#define ai_unit_goto_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t ai_unit_goto_y_by_offset[];
#else
#define ai_unit_goto_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3150 */
extern uint8_t ai_unit_holds_occupied_by_offset[];
#else
#define ai_unit_holds_occupied_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t ai_unit_profession_by_offset[];
#else
#define ai_unit_profession_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x884E */
extern uint8_t ai_nation_founding_turn_by_offset[];
#else
#define ai_nation_founding_turn_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x46)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t ai_nation_owned_colonies[];
#else
#define ai_nation_owned_colonies (((uint8_t *)(void *)(((uint8_t *)(void *)census_owned_colonies))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t ai_nation_colonists[];
#else
#define ai_nation_colonists (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9414 */
extern uint8_t ai_nation_ship_capacity[];
#else
#define ai_nation_ship_capacity (((uint8_t *)(void *)(((uint8_t *)(void *)census_colonist_count) + 0x4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x944E */
extern uint8_t ai_nation_average_colony_population_by_offset[];
#else
#define ai_nation_average_colony_population_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x944E)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9567 */
extern int8_t ai_nation_personality_second[];
#else
#define ai_nation_personality_second (((int8_t *)(void *)(g_dos_ds + 0x9567)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0B8 */
extern uint8_t ai_nation_flagged_colonies[];
#else
#define ai_nation_flagged_colonies (((uint8_t *)(void *)(g_dos_ds + 0xA0B8)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x2F77 */
extern uint8_t ai_terrain_defense_by_offset[];
#else
#define ai_terrain_defense_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x2F77)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ai_player_control_by_offset[];
#else
#define ai_player_control_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9456 */
extern uint8_t ai_nation_transit_ship_count[];
#else
#define ai_nation_transit_ship_count (((uint8_t *)(void *)(g_dos_ds + 0x9456)))
#endif


/* --- Priority queues and candidate lists --- */

/* @casm-func addr=0x0000 seg=0x0000 size=27 cc=far-caller label=ovl_13_thunk_24A0 */
void clear_ai_priority_entry(int16_t nation, int16_t entry_index) {
  /* @casm frame=bp-r */
  /* @casm loc=bx */ int16_t record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  ai_priority_category_by_offset[(uint16_t)record_offset] = 255;
  ai_priority_priority_by_offset[(uint16_t)record_offset] = 0;
  return;
}
/* +0x001B */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x001C seg=0x0000 size=86 cc=far-caller save-regs=si locals="int16_t reserved_frame_word, int16_t entry_index" label=ovl_13_thunk_24B8 */
void clear_nearby_ai_local_entries(int16_t nation, int16_t category, int16_t x, int16_t y, int16_t radius) {
  /* @casm frame=enter save=si */
  int16_t reserved_frame_word;
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=al */ uint8_t category_byte;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=si */ int16_t table_offset;
  entry_index = 0;
  do {
    category_byte = (uint8_t)category;
    record_offset = nation;
    record_offset <<= 4;
    record_offset += entry_index;
    record_offset <<= 2;
    if (/* @casm form=dir-rm */ ai_local_priority_category_by_offset[(uint16_t)record_offset] != category_byte) goto next_entry;
    table_offset = record_offset;
    value = (/* @casm stage=after-push order=rtl */ calc_weighted_distance_a(
        x,
        y,
        (int16_t)(int8_t)ai_local_priority_x_by_offset[(uint16_t)record_offset],
        (int16_t)(int8_t)ai_local_priority_y_by_offset[(uint16_t)record_offset]));
    if (value > radius) goto next_entry;
    ai_local_priority_category_by_offset[(uint16_t)table_offset] = 255;
    ai_local_priority_priority_by_offset[(uint16_t)table_offset] = 0;
next_entry:
    /* @casm form=inc */ ++entry_index;
  } while (entry_index < 16);
  return;
}
/* @casm-func addr=0x0072 seg=0x0000 size=53 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_24E8 */
void shift_ai_priority_entries(int16_t nation, int16_t insert_at) {
  /* @casm frame=enter save=none */
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=dx */ int16_t secondary;
  entry_index = 62;
  /* @casm pad=nop */ goto check_insert_at;
copy_entry:
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  value = *(uint16_t *)&ai_priority_x_by_offset[(uint16_t)record_offset];
  secondary = *(uint16_t *)&ai_priority_category_by_offset[(uint16_t)record_offset];
  *(uint16_t *)&ai_priority_next_coordinates_by_offset[(uint16_t)record_offset] = value;
  *(uint16_t *)&ai_priority_next_tag_by_offset[(uint16_t)record_offset] = secondary;
  /* @casm form=dec */ --entry_index;
check_insert_at:
  value = insert_at;
  if (entry_index >= value) goto copy_entry;
  return;
}
/* +0x00A7 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x00A8 seg=0x0000 size=53 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_2518 */
void shift_ai_local_entries(int16_t nation, int16_t insert_at) {
  /* @casm frame=enter save=none */
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=dx */ int16_t secondary;
  entry_index = 14;
  /* @casm pad=nop */ goto check_insert_at;
copy_entry:
  record_offset = nation;
  record_offset <<= 4;
  record_offset += entry_index;
  record_offset <<= 2;
  value = *(uint16_t *)&ai_local_priority_x_by_offset[(uint16_t)record_offset];
  secondary = *(uint16_t *)&ai_local_priority_category_by_offset[(uint16_t)record_offset];
  *(uint16_t *)&ai_local_priority_next_coordinates_by_offset[(uint16_t)record_offset] = value;
  *(uint16_t *)&ai_local_priority_next_tag_by_offset[(uint16_t)record_offset] = secondary;
  /* @casm form=dec */ --entry_index;
check_insert_at:
  value = insert_at;
  if (entry_index >= value) goto copy_entry;
  return;
}
/* +0x00DD */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x00DE seg=0x0000 size=55 cc=far-caller save-regs=di,si locals="int16_t entry_index" label=ovl_13_thunk_2548 */
void shift_ai_candidates(int16_t insert_at) {
  /* @casm frame=enter save=di,si */
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  entry_index = 14;
  /* @casm pad=nop */ goto check_insert_at;
copy_candidate:
  record_offset = entry_index;
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  {
    /* @casm loc=di form=lea */ int16_t destination_offset = record_offset + (-24350);
    /* @casm loc=si form=lea */ int16_t source_offset = record_offset + (-24356);
    value = dos_get_ds();
    dos_set_es(value);
    /* @casm seg=reuse form=unroll-no-cld */ casm_memcpy_words(casm_ds_u16_ptr((uint16_t)(destination_offset)), casm_ds_u16_ptr((uint16_t)(source_offset)), 3);
  }
  /* @casm form=dec */ --entry_index;
check_insert_at:
  value = insert_at;
  if (entry_index >= value) goto copy_candidate;
  return;
}
/* +0x0115 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0116 seg=0x0000 size=84 cc=far-caller locals="int16_t highest_priority, int16_t entry_index" label=ovl_13_thunk_2584 */
int16_t highest_matching_ai_priority(int16_t nation, int16_t x, int16_t y, int16_t category) {
  /* @casm frame=enter save=none */
  int16_t highest_priority;
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=al */ uint8_t low_byte;
  /* @casm loc=al */ int8_t signed_priority;
  /* @casm form=sub-zero */ value = 0;
  highest_priority = value;
  entry_index = value;
  /* @casm loop=bottom-test */ while (entry_index < 64) {
    low_byte = (uint8_t)(x);
    record_offset = nation;
    record_offset <<= 6;
    record_offset += entry_index;
    record_offset <<= 2;
    if (/* @casm form=dir-rm */ ai_priority_x_by_offset[(uint16_t)record_offset] != low_byte) goto next_entry;
    low_byte = (uint8_t)(y);
    if (/* @casm form=dir-rm */ ai_priority_y_by_offset[(uint16_t)record_offset] != low_byte) goto next_entry;
    low_byte = (uint8_t)(category);
    if (/* @casm form=dir-rm */ ai_priority_category_by_offset[(uint16_t)record_offset] != low_byte) goto next_entry;
    signed_priority = (int8_t)highest_priority;
    if (/* @casm form=dir-rm */ ai_priority_priority_by_offset[record_offset] < signed_priority) goto next_entry;
    value = (int8_t)(ai_priority_priority_by_offset[(uint16_t)record_offset]);
    highest_priority = value;
next_entry:
    /* @casm form=inc */ ++entry_index;
  }
  value = highest_priority;
  return value;
}
/* @casm-func addr=0x016A seg=0x0000 size=169 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_2470 */
void insert_ai_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority) {
  /* @casm frame=enter save=none */
  int16_t entry_index;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=al */ uint8_t low_byte;
  /* @casm loc=al */ int8_t signed_priority;
  entry_index = 0;
  /* @casm pad=nop */ goto scan_matches;
next_match:
  /* @casm form=inc */ ++entry_index;
scan_matches:
  if (entry_index < 64) {
    low_byte = (uint8_t)(x);
    record_offset = nation;
    record_offset <<= 6;
    record_offset += entry_index;
    record_offset <<= 2;
    if (/* @casm form=dir-rm */ ai_priority_x_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    low_byte = (uint8_t)(y);
    if (/* @casm form=dir-rm */ ai_priority_y_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    low_byte = (uint8_t)(category);
    if (/* @casm form=dir-rm */ ai_priority_category_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    signed_priority = (int8_t)priority;
    if (/* @casm form=dir-rm */ ai_priority_priority_by_offset[record_offset] < signed_priority) goto next_match;
    /* @casm pad=nop */ return;
  }
  entry_index = 0;
  /* @casm pad=nop */ goto scan_slots;
next_slot:
  /* @casm form=inc */ ++entry_index;
scan_slots:
  if (entry_index >= 64) goto done;
  signed_priority = (int8_t)priority;
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  if (/* @casm form=dir-rm */ ai_priority_priority_by_offset[record_offset] < signed_priority) goto replace_slot;
  if (ai_priority_category_by_offset[(uint16_t)record_offset] != 255) goto next_slot;
replace_slot:
  (/* @casm form=far */ dispatch_shift_ai_priority_entries(nation, entry_index));
  low_byte = (uint8_t)(x);
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  ai_priority_x_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(y);
  ai_priority_y_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(category);
  ai_priority_category_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(priority);
  ai_priority_priority_by_offset[(uint16_t)record_offset] = low_byte;
done:
  return;
}
/* +0x0213 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0214 seg=0x0000 size=169 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_24C4 */
void insert_ai_local_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority) {
  /* @casm frame=enter save=none */
  int16_t entry_index;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=al */ uint8_t low_byte;
  /* @casm loc=al */ int8_t signed_priority;
  entry_index = 0;
  /* @casm pad=nop */ goto scan_matches;
next_match:
  /* @casm form=inc */ ++entry_index;
scan_matches:
  if (entry_index < 16) {
    low_byte = (uint8_t)(x);
    record_offset = nation;
    record_offset <<= 4;
    record_offset += entry_index;
    record_offset <<= 2;
    if (/* @casm form=dir-rm */ ai_local_priority_x_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    low_byte = (uint8_t)(y);
    if (/* @casm form=dir-rm */ ai_local_priority_y_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    low_byte = (uint8_t)(category);
    if (/* @casm form=dir-rm */ ai_local_priority_category_by_offset[(uint16_t)record_offset] != low_byte) goto next_match;
    signed_priority = (int8_t)priority;
    if (/* @casm form=dir-rm */ ai_local_priority_priority_by_offset[record_offset] < signed_priority) goto next_match;
    /* @casm pad=nop */ return;
  }
  entry_index = 0;
  /* @casm pad=nop */ goto scan_slots;
next_slot:
  /* @casm form=inc */ ++entry_index;
scan_slots:
  if (entry_index >= 16) goto done;
  signed_priority = (int8_t)priority;
  record_offset = nation;
  record_offset <<= 4;
  record_offset += entry_index;
  record_offset <<= 2;
  if (/* @casm form=dir-rm */ ai_local_priority_priority_by_offset[record_offset] < signed_priority) goto replace_slot;
  if (ai_local_priority_category_by_offset[(uint16_t)record_offset] != 255) goto next_slot;
replace_slot:
  (/* @casm form=far */ dispatch_shift_ai_local_entries(nation, entry_index));
  low_byte = (uint8_t)(x);
  record_offset = nation;
  record_offset <<= 4;
  record_offset += entry_index;
  record_offset <<= 2;
  ai_local_priority_x_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(y);
  ai_local_priority_y_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(category);
  ai_local_priority_category_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(priority);
  ai_local_priority_priority_by_offset[(uint16_t)record_offset] = low_byte;
done:
  return;
}
/* +0x02BD */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x02BE seg=0x0000 size=94 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_2524 */
void insert_ai_candidate(int16_t key, int16_t priority, int16_t attribute_4, int16_t attribute_5) {
  /* @casm frame=enter save=none */
  int16_t entry_index;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  /* @casm loc=al */ uint8_t low_byte;
  entry_index = 0;
  /* @casm pad=nop */ goto scan_candidates;
next_candidate:
  /* @casm form=inc */ ++entry_index;
scan_candidates:
  if (entry_index >= 16) goto done;
  value = priority;
  record_offset = entry_index;
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  if (*(int16_t *)&ai_candidate_priority_by_offset[(uint16_t)record_offset] < (int16_t)value) goto replace_candidate;
  if (*(int16_t *)&ai_candidate_key_by_offset[(uint16_t)record_offset] >= 0) goto next_candidate;
replace_candidate:
  (/* @casm form=far */ dispatch_shift_ai_candidates(auxiliary));
  value = key;
  record_offset = entry_index;
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  *(int16_t *)&ai_candidate_key_by_offset[(uint16_t)record_offset] = value;
  value = priority;
  *(int16_t *)&ai_candidate_priority_by_offset[(uint16_t)record_offset] = value;
  low_byte = (uint8_t)(attribute_4);
  ai_candidate_attribute_4_by_offset[(uint16_t)record_offset] = low_byte;
  low_byte = (uint8_t)(attribute_5);
  ai_candidate_attribute_5_by_offset[(uint16_t)record_offset] = low_byte;
done:
  return;
}
/* @casm-func addr=0x031C seg=0x0000 size=37 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_2560 */
void reset_ai_candidates(void) {
  /* @casm frame=enter */
  int16_t entry_index = 0;
  do {
      /* @casm loc=bx */ int16_t candidate_index = entry_index;
      /* @casm form=shift-add */ AiCandidate[candidate_index].key = -1;
      /* @casm form=inc */ ++entry_index;
  } while (entry_index < 16);
  return;
}
/* +0x0341 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0342 seg=0x0000 size=100 cc=far-caller locals="int16_t entry_index" label=ovl_13_thunk_2578 */
void rebuild_ai_priority_entries(int16_t nation) {
  /* @casm frame=enter */
  int16_t entry_index = 0;
  do {
      (/* @casm form=far */ dispatch_clear_ai_priority_entry(nation, entry_index));
      /* @casm form=inc */ ++entry_index;
  } while (entry_index < 64);
  entry_index = 0;
  do {
      /* @casm loc=bx */ int16_t record_offset = nation;
      record_offset <<= 4;
      record_offset += entry_index;
      record_offset <<= 2;
      if ((int8_t)ai_local_priority_category_by_offset[(uint16_t)record_offset] >= 0) {
          (/* @casm form=far */ dispatch_insert_ai_priority_entry(
              nation,
              (int8_t)ai_local_priority_x_by_offset[(uint16_t)record_offset],
              (int8_t)ai_local_priority_y_by_offset[(uint16_t)record_offset],
              (int8_t)ai_local_priority_category_by_offset[(uint16_t)record_offset],
              (int8_t)ai_local_priority_priority_by_offset[(uint16_t)record_offset]));
      }
      /* @casm form=inc */ ++entry_index;
  } while (entry_index < 16);
  return;
}
/* @casm-func addr=0x03A6 seg=0x0000 size=42 cc=far-caller locals="int16_t entry_index" */
void clear_ai_local_priority_entries(int16_t nation) {
  /* @casm frame=enter */
  int16_t entry_index = 0;
  do {
    /* @casm loc=bx */ int16_t record_offset = nation;
    record_offset <<= 4;
    record_offset += entry_index;
    record_offset <<= 2;
    ai_local_priority_category_by_offset[(uint16_t)record_offset] = 255;
    ai_local_priority_priority_by_offset[(uint16_t)record_offset] = 0;
    /* @casm form=inc */ ++entry_index;
  } while (entry_index < 16);
  return;
}
/* --- Nation, relationship and tile scoring --- */

/* @casm-func addr=0x03D0 seg=0x0000 size=194 cc=far-caller locals="int16_t reserved_word_a, int16_t reserved_word_b, int16_t reserved_word_c, int16_t owned_colonies, int16_t reserved_word_d, int16_t reserved_word_e, int16_t expansion_score, int16_t colonist_count" label=ovl_13_thunk_2494 */
int16_t score_ai_nation(int16_t nation) {
  /* @casm frame=enter save=none */
  int16_t reserved_word_a;
  int16_t reserved_word_b;
  int16_t reserved_word_c;
  int16_t owned_colonies;
  int16_t reserved_word_d;
  int16_t reserved_word_e;
  int16_t expansion_score;
  int16_t colonist_count;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  record_offset = nation;
  value = (uint8_t)ai_nation_colonists[(uint16_t)record_offset];
  colonist_count = value;
  value = (uint8_t)ai_nation_owned_colonies[(uint16_t)record_offset];
  if ((int16_t)colony_count < 48) goto check_count;
  /* @casm branch=near */ goto clamp_zero;
check_count:
  if (value >= 1) goto check_active;
return_eight:
  return 8;
check_active:
  if (ai_nation_flagged_colonies[(uint16_t)record_offset] == 0) goto return_eight;
  owned_colonies = value;
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  value = ai_nation_personality_second[(uint16_t)record_offset];
  auxiliary = 4;
  auxiliary -= value;
  value = colonist_count;
  value -= owned_colonies;
  value = value / auxiliary;
  expansion_score = value;
  record_offset = nation;
  {
    /* @casm loc=cl */ uint8_t half_count = ai_nation_ship_capacity[(uint16_t)record_offset];
    half_count >>= 1;
    auxiliary = half_count;
  }
  if (value > auxiliary) {
    value -= auxiliary;
    /* @casm form=inc */ ++value;
    value >>= 1;
    value -= expansion_score;
    value = -value;
    expansion_score = value;
    goto adjust_bias;
  }
  if (auxiliary <= value) goto adjust_bias;
  value -= auxiliary;
  value = -value;
  /* @casm form=inc */ ++value;
  value >>= 1;
  expansion_score += value;
adjust_bias:
  record_offset = nation;
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  value = ai_nation_personality_second[(uint16_t)record_offset];
  auxiliary = value;
  value <<= 1;
  value += auxiliary;
  value -= 7;
  value = -value;
  record_offset = nation;
  record_offset <<= 1;
  if (value > *(int16_t *)&ai_nation_average_colony_population_by_offset[(uint16_t)record_offset]) {
    value -= *(int16_t *)&ai_nation_average_colony_population_by_offset[(uint16_t)record_offset];
    auxiliary = value;
    value = -1;
    value -= auxiliary;
    record_offset = nation;
    auxiliary = (uint8_t)ai_nation_owned_colonies[(uint16_t)record_offset];
    value = value * auxiliary;
    expansion_score += value;
  }
  value = expansion_score;
  if (/* @casm form=or */ value >= 0) goto done;
clamp_zero:
  value -= value;
done:
  return value;
}
/* @casm-func addr=0x0492 seg=0x0000 size=153 cc=far-caller save-regs=si locals="int16_t reserved_frame_word, int16_t nation_index, int16_t actual_count, int16_t target_count, int16_t score" label=ovl_13_thunk_24D0 */
int16_t score_ai_nation_relationship(int16_t nation, int16_t other_nation) {
  /* @casm frame=enter save=si */
  int16_t reserved_frame_word;
  int16_t nation_index;
  int16_t actual_count;
  int16_t target_count;
  int16_t score;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  /* @casm loc=si */ int16_t table_offset;
  score = 0;
  /* @casm branch=near */ if (other_nation < 0) goto done;
  record_offset = other_nation;
  record_offset <<= 1;
  value = *(int16_t *)&ai_nation_target_basis_by_offset[(uint16_t)record_offset];
  auxiliary = 12;
  value = value / auxiliary;
  target_count = value;
  record_offset = other_nation;
  /* @casm form=sub-zero */ value = (uint8_t)ai_nation_actual_count_by_offset[(uint16_t)record_offset];
  actual_count = value;
  nation_index = 0;
  do {
    table_offset = nation_index;
    table_offset <<= 4;
    /* @casm form=sub-zero */ value = (uint8_t)ai_nation_relationship_count_by_offset[(uint16_t)(record_offset + table_offset)];
    actual_count += value;
    /* @casm form=inc */ ++nation_index;
  } while (nation_index < 4);
  value = target_count;
  value -= actual_count;
  if (/* @casm form=or */ value > 0) {
    value = 1;
    /* @casm pad=nop */ goto add_score;
  }
  value = target_count;
  value -= actual_count;
  if (value >= 0) {
    /* @casm form=sub-zero */ value = 0;
    goto add_score;
  }
  value = -1;
add_score:
  score += value;
  record_offset = other_nation;
  /* @casm form=sub-zero */ value = (uint8_t)ai_nation_actual_count_by_offset[(uint16_t)record_offset];
  if (value == actual_count) {
    score += 2;
  }
  table_offset = nation;
  table_offset <<= 4;
  if (ai_nation_relationship_count_by_offset[(uint16_t)(record_offset + table_offset)] >= 1) goto done;
  score += 4;
done:
  value = score;
  return value;
}
/* +0x052B */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x052C seg=0x0000 size=211 cc=far-caller locals="int16_t tile_score" label=ovl_13_thunk_253C */
int16_t score_ai_tile(int16_t nation, int16_t tile_x, int16_t tile_y) {
  /* @casm frame=enter save=none */
  int16_t tile_score;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  tile_score = 0;
  record_offset = nation;
  if (ai_nation_owned_colonies[(uint16_t)record_offset] == 0) goto read_tile_x;
  value = (/* @casm order=rtl */ find_nearest_colony(
      Unit[tile_x].x,
      (/* @casm form=cache-index */ Unit[tile_x]).y,
      record_offset,
      tile_y));
  if (/* @casm form=or */ value >= 0) {
    value = nearest_colony_distance;
    auxiliary = 5;
    value = value / auxiliary;
    /* @casm form=dec */ --value;
    tile_score = value;
    goto read_tile_x;
  }
  tile_score = 2;
read_tile_x:
  /* @casm form=imul */ record_offset = tile_x * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 2) {
    tile_score += 2;
  }
  /* @casm form=imul */ record_offset = tile_x * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 1) {
    tile_score -= 2;
  }
  /* @casm form=imul */ record_offset = tile_x * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 4) {
    tile_score -= 3;
  }
  /* @casm form=imul */ record_offset = tile_x * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto score_ai_nation;
  tile_score -= 2;
  value = (int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset];
  value = unit_type_check_c(value);
  if (/* @casm form=or */ value != 0) {
    tile_score -= 2;
  }
  /* @casm form=imul */ record_offset = tile_x * 28;
  if (ai_unit_profession_by_offset[(uint16_t)record_offset] != 27) goto score_ai_nation;
  tile_score -= 20;
score_ai_nation:
  value = (/* @casm form=far */ dispatch_score_ai_nation(nation));
  if (/* @casm form=or */ value != 0) {
    value = turn;
    /* @casm form=imul */ record_offset = nation * 316;
    value -= *(int16_t *)&ai_nation_founding_turn_by_offset[(uint16_t)record_offset];
    value >>= 4;
    tile_score += value;
  }
  value = tile_score;
  if (/* @casm form=or */ value > 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  return value;
}
/* +0x05FF */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0600 seg=0x0000 size=86 cc=far-caller save-regs=di,si locals="int16_t reserved_frame_word, int16_t tile_region" label=ovl_13_thunk_2590 */
int16_t score_ai_colony_tile(int16_t tile_x, int16_t tile_y) {
  /* @casm frame=enter save=di,si */
  int16_t reserved_frame_word;
  int16_t tile_region;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=si */ int16_t tile_score;
  /* @casm loc=di */ int16_t relationship_score;
  /* @casm form=imul */ record_offset = tile_y * 28;
  value = (/* @casm order=rtl */ find_colony_at_tile(ai_unit_x_by_offset[record_offset], ai_unit_y_by_offset[record_offset]));
  tile_region = value;
  value = (/* @casm order=rtl form=far */ dispatch_score_ai_tile(tile_x, tile_y, value));
  tile_score = value;
  value = (/* @casm order=rtl form=far */ dispatch_score_ai_nation_relationship(tile_x, tile_region));
  relationship_score = value;
  value = (/* @casm order=rtl form=far */ dispatch_score_ai_nation(tile_x));
  tile_score += relationship_score;
  value += tile_score;
  if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  return value;
}
#ifdef __CASM__
/* @casm-mem addr=0x523D */
extern uint8_t ai_unit_type_flags_by_offset[];
#else
#define ai_unit_type_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0xD)))
#endif
/* @casm-func addr=0x0656 seg=0x0000 size=87 cc=far-caller locals="int16_t selected_unit" label=ovl_13_thunk_2464 */
int16_t select_ai_priority_entry(int16_t nation) {
  /* @casm frame=enter */
  int16_t selected_unit;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  /* @casm loc=dx */ int16_t secondary;
  selected_unit = -1;
  /* @casm pad=nop */ goto check_nation;
read_nation:
  /* @casm form=imul */ record_offset = nation * 28;
  /* @casm loc=bl */ uint8_t ai_unit_type_byte = ai_unit_type_by_offset[(uint16_t)record_offset];
  /* @casm loc=al form=wide-copy */ uint8_t saved_type = ai_unit_type_byte;
  /* @casm form=sub-zero */ record_offset = ai_unit_type_byte;
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  if (((uint8_t)(ai_unit_type_flags_by_offset[(uint16_t)record_offset]) & 64) == 0) goto read_nation_2;
  if (selected_unit >= 0) {
    /* @casm form=imul */ record_offset = selected_unit * 28;
    if (/* @casm form=dir-rm */ ai_unit_type_by_offset[(uint16_t)record_offset] >= saved_type) goto read_nation_2;
  }
  value = nation;
  selected_unit = value;
read_nation_2:
  value = nation;
  value = get_unit_next_link(value);
  nation = value;
check_nation:
  if (nation >= 0) goto read_nation;
  value = selected_unit;
  return value;
}
/* +0x06AD */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x06AE seg=0x0000 size=488 cc=far-caller save-regs=si locals="int16_t eligible_tile, int16_t tile_x, int16_t tile_y, int16_t terrain_score, int16_t direction, int16_t neighbor_direction, int16_t best_direction, int16_t tile_owner, int16_t neighbor_x, int16_t tile_unit, int16_t neighbor_y, int16_t best_score" label=ovl_13_thunk_24AC */
int16_t score_ai_neighbor_tiles(int16_t nation, int16_t origin_x, int16_t origin_y, int16_t score_hostility, int16_t expected_wagon_flag) {
  /* @casm frame=enter save=si */
  int16_t eligible_tile;
  int16_t tile_x;
  int16_t tile_y;
  int16_t terrain_score;
  int16_t direction;
  int16_t neighbor_direction;
  int16_t best_direction;
  int16_t tile_owner;
  int16_t neighbor_x;
  int16_t tile_unit;
  int16_t neighbor_y;
  int16_t best_score;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=si */ int16_t table_offset;
  best_score = -1;
  best_direction = 8;
  direction = 0;
  /* @casm branch=near pad=nop */ goto check_direction_limit;
get_tribe_at_tile_2:
  value = get_tribe_at_tile(tile_x, tile_y);
  if (/* @casm form=or */ value >= 0) goto validate_tile;
  value = tile_owner;
  if (nation != value) goto validate_tile;
  value = find_or_report_unit_at_tile(tile_x, tile_y);
  tile_unit = value;
  value = (/* @casm order=rtl */ get_unit_type_capability(value, 2));
  /* @casm form=dec */ --value;
  /* @casm flags=reuse */ if (value != 0) goto validate_tile;
  /* @casm form=imul */ record_offset = tile_unit * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 11) {
    value = 1;
    goto check_wagon_match;
  }
  /* @casm form=sub-zero */ value = 0;
check_wagon_match:
  if (value == expected_wagon_flag) goto validate_tile;
mark_eligible_tile:
  eligible_tile = 1;
validate_tile:
  value = check_bounds_2d(tile_x, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto next_direction;
  value = check_tile_is_ocean(tile_x, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_direction;
  if (direction == 8) goto score_tile_terrain;
  /* @casm branch=near */ if (eligible_tile == value) goto next_direction;
score_tile_terrain:
  value = get_terrain_type_ex(tile_x, tile_y);
  /* @casm form=dir-r */ record_offset = value;
  record_offset <<= 4;
  value = ai_terrain_defense_by_offset[(uint16_t)record_offset];
  terrain_score = value;
  neighbor_direction = 0;
scan_adjacent_tiles:
  record_offset = neighbor_direction;
  value = (/* @casm order=rtl */ check_bounds_2d(
      (neighbor_x = (int16_t)ai_eval_neighbor_x[record_offset] + tile_x),
      (neighbor_y = (int16_t)ai_eval_neighbor_y[record_offset] + tile_y)));
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto next_adjacent_tile;
  value = check_tile_is_ocean(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_adjacent_tile;
  value = get_colony_owner_at_tile(neighbor_x, neighbor_y);
  tile_owner = value;
  if (/* @casm form=or */ value >= 0) goto next_adjacent_tile;
  value = read_visitor_nibble_hi(neighbor_x, neighbor_y);
  tile_owner = value;
  if (/* @casm form=or */ value < 0) goto check_hostility_scoring;
  if (value >= 4) goto check_hostility_scoring;
  /* @casm form=imul */ record_offset = value * 52;
  if (ai_player_control_by_offset[(uint16_t)record_offset] != 0) goto check_hostility_scoring;
  value = colony_flag_byte_get(nation, value);
  /* @casm form=test */ if (((uint8_t)value & 64) != 0) goto next_adjacent_tile;
check_hostility_scoring:
  if (score_hostility == 0) goto next_adjacent_tile;
  value = find_colony_at_tile(tile_x, tile_y);
  value = (/* @casm form=far */ dispatch_score_ai_nation_relationship(nation, value));
#ifdef __CASM__
  value <<= 4;
#else
  value = (int16_t)((uint16_t)value << 4);
#endif
  table_offset = value;
  {
    /* @casm loc=al */ uint8_t d = (/* @casm stage=after-push */ screen_read_d(neighbor_x, neighbor_y));
    value = (int16_t)((uint16_t)d & 15);
  }
  /* @casm form=dir-r */ table_offset += value;
  terrain_score += table_offset;
next_adjacent_tile:
  /* @casm form=inc */ ++neighbor_direction;
  /* @casm branch=near */ if (neighbor_direction < 8) goto scan_adjacent_tiles;
  value = terrain_score;
  if (best_score >= value) goto next_direction;
  best_score = value;
  value = direction;
  best_direction = value;
next_direction:
  /* @casm form=inc */ ++direction;
check_direction_limit:
  if (direction < 9) {
    record_offset = direction;
    value = (int16_t)ai_eval_neighbor_y[record_offset] + origin_y;
    tile_y = value;
    eligible_tile = 0;
    value = (/* @casm order=rtl */ check_tile_has_tribe(
        (tile_x = (int16_t)ai_eval_neighbor_x[record_offset] + origin_x),
        value));
    tile_owner = value;
    /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto get_tribe_at_tile_2;
    /* @casm branch=near pad=nop */ goto mark_eligible_tile;
  }
  value = best_direction;
  return value;
}
/* @casm-func addr=0x0896 seg=0x0000 size=111 cc=far-caller locals="int16_t hostility_match, int16_t reserved_word_a, int16_t matched_nation, int16_t reserved_word_b" label=ovl_13_thunk_256C */
int16_t score_ai_table_entry(int16_t nation, int16_t other_nation, int16_t check_hostility, int16_t unit_index) {
  /* @casm frame=enter save=none */
  int16_t hostility_match;
  int16_t matched_nation;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  matched_nation = -1;
  if (other_nation < 4) goto read_other_nation;
  if (check_hostility == 0) goto read_matched_nation;
  hostility_match = 0;
  value = (/* @casm order=rtl */ get_2d_table_word(other_nation - 4, nation));
  if (value >= 75) {
    hostility_match = 1;
  }
  if (unit_index < 0) goto check_hostility_match;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = (int8_t)(ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
  record_offset = value;
#ifdef __CASM__
  record_offset <<= 3;
  record_offset += value;
  record_offset += nation;
  record_offset <<= 1;
#else
  record_offset = (int16_t)((uint16_t)record_offset << 3);
  record_offset = (int16_t)((uint16_t)record_offset + (uint16_t)value + (uint16_t)nation);
  record_offset = (int16_t)((uint16_t)record_offset << 1);
#endif
  if (*(int16_t *)&ai_table_score_by_offset[(uint16_t)record_offset] < 128) goto check_hostility_match;
  hostility_match = 1;
check_hostility_match:
  if (hostility_match == 0) goto read_matched_nation;
read_other_nation:
  value = other_nation;
  matched_nation = value;
read_matched_nation:
  value = matched_nation;
  return value;
}
/* +0x0905 */
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0906 seg=0x0000 size=345 cc=far-caller locals="int16_t neighbor_x, int16_t neighbor_y, int16_t direction, int16_t armed_ship_present, int16_t is_ocean, int16_t neighbor_owner, int16_t neighbor_unit, int16_t matched_nation" label=ovl_13_thunk_247C */
int16_t evaluate_ai_tile(int16_t tile_x, int16_t tile_y, int16_t nation, int16_t check_hostility) {
  /* @casm frame=enter save=none */
  int16_t neighbor_x;
  int16_t neighbor_y;
  int16_t direction;
  int16_t armed_ship_present;
  int16_t is_ocean;
  int16_t neighbor_owner;
  int16_t neighbor_unit;
  int16_t matched_nation;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=dx */ int16_t secondary;
  value = check_tile_is_ocean(tile_x, tile_y);
  is_ocean = value;
  value = -1;
  matched_nation = value;
  ai_tile_cached_score = value;
  direction = 0;
  /* @casm branch=near */ goto test_neighbor;
reset_unit:
  neighbor_unit = -1;
score_neighbor:
  value = (/* @casm form=far */ dispatch_score_ai_table_entry(nation, neighbor_owner, check_hostility, neighbor_unit));
  matched_nation = value;
  if (/* @casm form=or */ value < 0) goto check_tribe;
  if (is_ocean == 0) goto check_tribe;
  armed_ship_present = 0;
  value = neighbor_x;
  secondary = neighbor_y;
  value = find_or_report_unit_at_tile(value, secondary);
  /* @casm pad=nop */ goto test_unit;
scan_unit:
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[record_offset] < 13) goto next_unit;
  if (ai_unit_type_by_offset[record_offset] > 18) goto next_unit;
  /* @casm form=sub-zero */ record_offset = ai_unit_type_by_offset[record_offset];
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  if (ai_unit_type_props_combat_attack_base_by_offset[record_offset] == 0) goto next_unit;
  armed_ship_present = 1;
next_unit:
  value = neighbor_unit;
  value = get_unit_next_link(value);
test_unit:
  neighbor_unit = value;
  if (/* @casm form=or */ value >= 0) goto scan_unit;
  if (armed_ship_present != 0) goto check_tribe;
  matched_nation = -1;
check_tribe:
  value = get_tribe_at_tile(neighbor_x, neighbor_y);
  neighbor_owner = value;
  if (/* @casm form=or */ value < 0) goto next_neighbor;
  if (value == nation) goto next_neighbor;
  value = (/* @casm form=far */ dispatch_score_ai_table_entry(nation, value, check_hostility, -1));
  matched_nation = value;
  if (value >= 4) goto next_neighbor;
  if (ai_tile_cached_score >= 0) goto next_neighbor;
  ai_tile_cached_score = value;
next_neighbor:
  /* @casm form=inc */ ++direction;
test_neighbor:
  if (matched_nation >= 0) goto done;
  if (direction >= 8) goto done;
  record_offset = direction;
  {
    /* @casm loc=ax */ int16_t y = ai_eval_neighbor_y[record_offset] + tile_y;
    neighbor_y = y;
    {
      /* @casm loc=ax */ int16_t x = ai_eval_neighbor_x[record_offset] + tile_x;
      neighbor_x = x;
      value = (/* @casm order=rtl */ check_tile_is_ocean(x, y));
    }
  }
  if (value != is_ocean) goto next_neighbor;
  value = get_colony_owner_at_tile(neighbor_x, neighbor_y);
  neighbor_owner = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto check_tribe;
  /* @casm branch=near */ if (value == nation) goto check_tribe;
  /* @casm branch=near */ if (value < 4) goto reset_unit;
  value = neighbor_x;
  secondary = neighbor_y;
  value = find_or_report_unit_at_tile(value, secondary);
  neighbor_unit = value;
  /* @casm branch=near pad=nop */ goto score_neighbor;
done:
  value = matched_nation;
  return value;
}
/* +0x0A5F */
/* @casm-pad bytes=1 byte=0x90 */
/* Byte-offset DS field views used by the nation planner. Keep the */
/* observed 16-bit addressing and signed word score table. */
#ifdef __CASM__
/* @casm-mem addr=0x8CFC */
extern uint8_t nation_census[];
#else
#define nation_census (((uint8_t *)(void *)(g_dos_ds + 0x8CFC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9FAA */
extern uint8_t coarse_occupancy[];
#else
#define coarse_occupancy (((uint8_t *)(void *)(g_dos_ds + 0x9FAA)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x731C seg=0x0000 cc=far-caller */
extern void dispatch_insert_ai_candidate(int16_t key, int16_t priority, int16_t a, int16_t b);
#else
#define dispatch_insert_ai_candidate insert_ai_candidate
#endif
#ifdef __CASM__
/* @casm-struct size=0xCA */
struct AiColonySupplyView {
  /* @casm-field offset=0x8F size=1 */ int8_t supply_priority;};
#else
#pragma pack(push, 1)
struct AiColonySupplyView {
  uint8_t _pad_00[143];
  int8_t supply_priority;
  uint8_t _pad_90[58];
};
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x925A */
extern uint8_t ai_nation_ship_type_14_count[];
#else
#define ai_nation_ship_type_14_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0xE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925B */
extern uint8_t ai_nation_transport_count[];
#else
#define ai_nation_transport_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0xF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9259 */
extern uint8_t ai_nation_ship_type_13_count[];
#else
#define ai_nation_ship_type_13_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0xD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94A6 */
extern uint8_t ai_nation_region_owned_units[];
#else
#define ai_nation_region_owned_units (((uint8_t *)(void *)(g_dos_ds + 0x94A6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9526 */
extern uint8_t ai_nation_region_colonists[];
#else
#define ai_nation_region_colonists (((uint8_t *)(void *)(g_dos_ds + 0x9526)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9516 */
extern uint8_t ai_region_presence_group_three[];
#else
#define ai_region_presence_group_three (((uint8_t *)(void *)(g_dos_ds + 0x9516)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9506 */
extern uint8_t ai_region_presence_group_two[];
#else
#define ai_region_presence_group_two (((uint8_t *)(void *)(g_dos_ds + 0x9506)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94F6 */
extern uint8_t ai_region_presence_group_one[];
#else
#define ai_region_presence_group_one (((uint8_t *)(void *)(g_dos_ds + 0x94F6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t ai_nation_cargo_prices[];
#else
#define ai_nation_cargo_prices (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x918C */
extern uint8_t ai_nation_region_land_defense[];
#else
#define ai_nation_region_land_defense (((uint8_t *)(void *)(g_dos_ds + 0x918C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x91CC */
extern uint8_t ai_tribe_region_presence[];
#else
#define ai_tribe_region_presence (((uint8_t *)(void *)(g_dos_ds + 0x91CC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x85C8 */
extern int16_t nation_region_scores[];
#else
#define nation_region_scores (((int16_t *)(void *)(g_dos_ds + 0x85C8)))
#endif
#ifdef __CASM__
/* @casm-struct size=0xCA */
struct AiColonyProductionView {
  /* @casm-field offset=0x90 size=2 */ uint16_t available_goods;};
#else
#pragma pack(push, 1)
struct AiColonyProductionView {
  uint8_t _pad_00[144];
  uint16_t available_goods;
  uint8_t _pad_92[56];
};
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9A */
extern int16_t colony_stock_word_offset[];
#else
#define colony_stock_word_offset (((int16_t *)(void *)(g_dos_ds + 0x009A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t ai_unit_owner_by_offset[];
#else
#define ai_unit_owner_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 */
extern uint8_t ai_unit_type_props_cargo_capacity_by_offset[];
#else
#define ai_unit_type_props_cargo_capacity_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D62 */
extern uint8_t ai_colony_production_bonus_flags_by_offset[];
#else
#define ai_colony_production_bonus_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern uint16_t selected_colony_offset;
#else
#define selected_colony_offset (CASM_DS_U16(0x8542))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4A */
extern uint16_t selected_tribe_offset;
#else
#define selected_tribe_offset (CASM_DS_U16(0x8D4A))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t game_options_low_byte;
#else
#define game_options_low_byte (game_options_low)
#endif

/* --- Nation turn planning: census, priorities and regional posture --- */

/* @casm-func addr=0x0A60 seg=0x0000 size=5733 cc=far-caller save-regs=si locals="int16_t cargo_chain_eligible, int16_t delta_x, int16_t previous_region_posture, int16_t delta_y, int16_t special_ship_assigned, int16_t priority_weight, int16_t region_presence_threshold, int16_t average_region_score, int16_t region_index, int16_t scan_index, int32_t export_value, int16_t unit_capability, int16_t alternate_unit_flag, int16_t foreign_region_units, int16_t hostile_presence_count, int16_t priority_x, int16_t neighbor_index, int16_t unit_capability_ten, int16_t stock_amount, int16_t priority_y, int16_t invasion_candidate, int16_t adjacent_direction, int16_t average_score, int16_t neighbor_x, int16_t tile_x, int16_t rival_presence_count, int16_t tile_y, int16_t base_priority_weight, int16_t entry_index, int16_t export_stock_count, int16_t original_unit_index, int16_t export_candidate_flag, int16_t colony_flag_readback, int16_t difficulty_multiplier, int16_t other_nation, int16_t neighbor_y, int16_t chosen_entry, int16_t region_pop[128], int16_t goods_index, int16_t region_candidate_flag, int16_t unit_index, int16_t regional_population_weight, int16_t reserved_frame_word, int16_t best_tile_score, int16_t weights[64], int16_t region_priority_flag, int16_t tribe_relationship_score, int16_t export_adjustment_flag, int16_t regional_force_weight, int16_t planning_scratch_word, int16_t region_score_offset" label=ovl_13_thunk_250C */
void plan_ai_nation_turn(int16_t nation) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t cargo_chain_eligible;
  /* @casm init=uninit */ int16_t delta_x;
  /* @casm init=uninit */ int16_t previous_region_posture;
  /* @casm init=uninit */ int16_t delta_y;
  /* @casm init=uninit */ int16_t special_ship_assigned;
  /* @casm init=uninit */ int16_t priority_weight;
  /* @casm init=uninit */ int16_t region_presence_threshold;
  /* @casm init=uninit */ int16_t average_region_score;
  /* @casm init=uninit */ int16_t region_index;
  /* @casm init=uninit */ int16_t scan_index;
  /* @casm init=uninit wide=stack */ int32_t export_value;
  /* @casm init=uninit */ int16_t unit_capability;
  /* @casm init=uninit */ int16_t alternate_unit_flag;
  /* @casm init=uninit */ int16_t foreign_region_units;
  /* @casm init=uninit */ int16_t hostile_presence_count;
  /* @casm init=uninit */ int16_t priority_x;
  /* @casm init=uninit */ int16_t neighbor_index;
  /* @casm init=uninit */ int16_t unit_capability_ten;
  /* @casm init=uninit */ int16_t stock_amount;
  /* @casm init=uninit */ int16_t priority_y;
  /* @casm init=uninit */ int16_t invasion_candidate;
  /* @casm init=uninit */ int16_t adjacent_direction;
  /* @casm init=uninit */ int16_t average_score;
  /* @casm init=uninit */ int16_t neighbor_x;
  /* @casm init=uninit */ int16_t tile_x;
  /* @casm init=uninit */ int16_t rival_presence_count;
  /* @casm init=uninit */ int16_t tile_y;
  /* @casm init=uninit */ int16_t base_priority_weight;
  /* @casm init=uninit */ int16_t entry_index;
  /* @casm init=uninit */ int16_t export_stock_count;
  /* @casm init=uninit */ int16_t original_unit_index;
  /* @casm init=uninit */ int16_t export_candidate_flag;
  /* @casm init=uninit */ int16_t colony_flag_readback;
  /* @casm init=uninit */ int16_t difficulty_multiplier;
  /* @casm init=uninit */ int16_t other_nation;
  /* @casm init=uninit */ int16_t neighbor_y;
  /* @casm init=uninit */ int16_t chosen_entry;
  /* @casm init=uninit */ int16_t region_pop[128];
  /* @casm init=uninit */ int16_t goods_index;
  /* @casm init=uninit */ int16_t region_candidate_flag;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm init=uninit */ int16_t regional_population_weight;
  /* @casm init=uninit */ int16_t reserved_frame_word;
  /* @casm init=uninit */ int16_t best_tile_score;
  /* @casm init=uninit */ int16_t weights[64];
  /* @casm init=uninit */ int16_t region_priority_flag;
  /* @casm init=uninit */ int16_t tribe_relationship_score;
  /* @casm init=uninit */ int16_t export_adjustment_flag;
  /* @casm init=uninit */ int16_t regional_force_weight;
  /* @casm init=uninit */ int16_t planning_scratch_word;
  /* @casm init=uninit */ int16_t region_score_offset;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t auxiliary;
  /* @casm loc=dx init=uninit */ int16_t secondary;
  /* @casm loc=si init=uninit */ int16_t table_offset;
  /* Reset the per-nation planning workspaces and initial priority weights. */
  turn_overlay_nation_turn_handler(nation);
  (/* @casm order=rtl */ crt_memset_and_labs(casm_ds_u8_ptr((uint16_t)(0x9FAA)), 0, 270));
  (/* @casm order=rtl */ crt_memset_and_labs(casm_ds_u8_ptr((uint16_t)(0xA13C)), 0, 16));
  (/* @casm order=rtl */ crt_memset_and_labs(casm_ds_u8_ptr((uint16_t)(0x9E98)), 0, 16));
  (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)region_pop, 0, 256));
  base_priority_weight = (/* @casm order=rtl stage=after-push */ clamp_value((uint8_t)(nation_census[nation] >> 3), 3, 99));
  entry_index = 0;
  do {
    value = base_priority_weight;
    table_offset = entry_index;
    weights[table_offset] = value;
    /* @casm form=inc */ ++entry_index;
  } while (entry_index < 64);
  /* @casm form=sub-zero */ value = 0;
  special_ship_assigned = value;
  unit_index = value;
  /* @casm branch=near */ goto check_census_unit;
/* Scan unit chains, establish cargo availability and update unit flags. */
scan_cargo_chain:
  alternate_unit_flag = 0;
check_chain_unit_capability:
  value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 3));
  unit_capability = value;
  if (alternate_unit_flag != 0) goto set_cargo_chain_eligible;
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto check_special_ship_assigned;
set_cargo_chain_eligible:
  cargo_chain_eligible = 1;
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_cargo_chain_eligible;
check_unit_type:
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_cargo_chain_eligible;
read_unit_type: ;
  /* @casm loc=al */ uint8_t occupied_0 = ai_unit_holds_occupied_by_offset[(uint16_t)record_offset];
  record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  if (/* @casm form=dir-rm */ ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] != occupied_0) {
    cargo_chain_eligible = 0;
  }
  if (cargo_chain_eligible == 0) goto check_cargo_chain_eligible;
  value = unit_index;
  original_unit_index = value;
  value = ( find_unit_chain_tail_a(value));
  /* @casm  pad=nop2 */ goto set_unit_index;
read_unit_type_2:
  /* @casm form=imul */ record_offset = value * 28;
  /* @casm loc=al */ uint8_t occupied_1 = ai_unit_holds_occupied_by_offset[(uint16_t)record_offset];
  record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  if (/* @casm form=dir-rm */ ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] != occupied_1) goto read_original_unit_index;
read_unit_index:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index:
  unit_index = value;
  if (cargo_chain_eligible == 0) goto read_original_unit_index_2;
  if (/* @casm form=or */ value < 0) goto read_original_unit_index_2;
  /* @casm form=imul */ record_offset = value * 28;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_type_2;
  /* @casm  pad=nop */ goto read_unit_index;
read_original_unit_index:
  value = original_unit_index;
  if (unit_index >= value) goto read_unit_index;
  cargo_chain_eligible = 0;
  goto read_unit_index;
read_original_unit_index_2:
  value = original_unit_index;
  unit_index = value;
check_cargo_chain_eligible:
  if (cargo_chain_eligible == 0) goto check_special_ship_assigned;
  if (alternate_unit_flag != 0) {
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_flags_by_offset[(uint16_t)record_offset] |= 12;
  }
  if (unit_capability == 0) goto check_special_ship_assigned;
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_flags_by_offset[(uint16_t)record_offset] |= 4;
check_special_ship_assigned:
  if (special_ship_assigned != 0) goto check_bounds_2d_2;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_bounds_2d_2;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_bounds_2d_2;
  if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 12) != 0) goto check_bounds_2d_2;
  /* @casm form=imul */ record_offset = nation * 19;
  /* @casm loc=al */ uint8_t ship_count = ai_nation_ship_type_14_count[record_offset];
  /* @casm loc=cl form=wide-copy */ uint8_t ship_count_copy = ship_count;
  value = ship_count;
  secondary = (uint8_t)(ai_nation_transport_count[record_offset]);
  value += secondary;
  if (value < 2) goto read_unit_index_2;
  if (/* @casm form=or */ ship_count_copy != 0) goto read_unit_index_3;
read_unit_index_2:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 13) goto check_bounds_2d_2;
  /* @casm form=imul */ table_offset = nation * 19;
  if ((uint8_t)(ai_nation_ship_type_13_count[table_offset]) <= 1) goto check_bounds_2d_2;
  /* @casm  pad=nop */ goto adjust_unit_flags;
read_unit_index_3:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 14) goto check_bounds_2d_2;
adjust_unit_flags:
  ai_unit_flags_by_offset[(uint16_t)record_offset] |= 32;
  special_ship_assigned = 1;
check_bounds_2d_2:
  value = (/* @casm order=rtl */ check_bounds_2d(tile_x, tile_y));
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto read_colony_owner_is_alive;
read_unit_index_4:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_order_by_offset[(uint16_t)record_offset] = 1;
next_census_unit:
  /* @casm form=inc */ ++unit_index;
check_census_unit:
  value = unit_count;
  /* @casm branch=near */ if (unit_index >= value) goto begin_colony_candidates;
read_unit_index_5:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm loc=al */ uint8_t owner_low = ai_unit_owner_by_offset[(uint16_t)record_offset];
  owner_low &= 15;
  /* @casm branch=near */ if (owner_low != (uint8_t)nation) goto read_unit_index_9;
read_unit_x:
  value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]);
  tile_x = value;
  value = (uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]));
  tile_y = value;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 65) {
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 71;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_flags_by_offset[(uint16_t)record_offset] &= 209;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto read_unit_index_6;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] != 6) goto get_unit_type_capability_2;
read_unit_index_6:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_flags_by_offset[(uint16_t)record_offset] |= 2;
get_unit_type_capability_2:
  value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 4));
  if (value <= 1) {
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 6));
    /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto scan_cargo_chain;
  }
  alternate_unit_flag = 1;
  /* @casm branch=near */ goto check_chain_unit_capability;
read_colony_owner_is_alive:
  value = (/* @casm order=rtl */ colony_owner_is_alive(unit_index));
  /* @casm loc=al */ uint8_t occupancy_mask = (uint8_t)-(/* @casm form=imm16 */ ((uint16_t)value < 1));
  occupancy_mask &= 252;
  occupancy_mask += 5;
  auxiliary = tile_x;
  auxiliary >>= 2;
  /* @casm form=imul */ table_offset = auxiliary * 18;
  record_offset = tile_y;
  record_offset >>= 2;
  coarse_occupancy[record_offset + table_offset] |= occupancy_mask;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 3) goto read_unit_index_7;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 2) goto read_unit_index_7;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 1) goto read_unit_index_7;
  if ((uint8_t)ai_unit_order_by_offset[(uint16_t)record_offset] < 10) goto evaluate_ai_tile;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 49) goto evaluate_ai_tile;
read_unit_index_7:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_order_by_offset[(uint16_t)record_offset] = 0;
evaluate_ai_tile:
  value = (/* @casm order=rtl */ dispatch_evaluate_ai_tile(tile_x, tile_y, nation, 1));
  if (/* @casm form=or */ value >= 0) {
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 10;
  }
  value = (/* @casm order=rtl */ check_tile_is_ocean(tile_x, tile_y));
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto next_census_unit;
read_unit_index_8:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_4;
check_unit_type_2:
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto next_census_unit;
mark_census_unit_inactive:
  /* @casm branch=near pad=nop */ goto read_unit_index_4;
read_unit_index_9:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto next_census_unit;
check_unit_type_3:
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto next_census_unit;
check_unit_type_4:
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 17) goto read_unit_index_10;
  if (((uint8_t)(game_options_low_byte) & 1) != 0) goto read_unit_index_10;
  /* @casm branch=near */ goto next_census_unit;
read_unit_index_10:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm loc=al */ uint8_t owner_bits = ai_unit_owner_by_offset[(uint16_t)record_offset];
  /* @casm loc=cl form=wide-copy */ uint8_t saved_owner_bits = owner_bits;
  value = owner_bits;
  /* @casm loc=dl form=wide-copy */ uint8_t owner_dx = saved_owner_bits;
  /* @casm loc=cl */ uint8_t shift_1 = (uint8_t)nation;
  table_offset = 16;
  table_offset <<= shift_1;
  /* @casm branch=near */ if ((table_offset & value) == 0) goto next_census_unit;
read_owner_dx:
  secondary = (uint16_t)(owner_dx & 15);
  table_offset = record_offset;
  /* @casm loc=al */ uint8_t diplomacy_mask_1 = (uint8_t)((/* @casm order=rtl stage=after-push */ colony_flag_byte_get(nation, secondary)));
  diplomacy_mask_1 &= 96;
  if (diplomacy_mask_1 == 32) goto read_unit_index_11;
  /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)table_offset] != 16) goto next_census_unit;
read_unit_index_11:
  dos_stack_push16(3);
  dos_stack_push16(0);
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = ai_unit_y_by_offset[record_offset];
  dos_stack_push16(value);
  value = ai_unit_x_by_offset[record_offset];
  dos_stack_push16(value);
  dos_stack_push16(nation);
  int16_t priority_nation = (int16_t)dos_stack_pop16();
  int16_t priority_x_2 = (int16_t)dos_stack_pop16();
  int16_t priority_y_2 = (int16_t)dos_stack_pop16();
  int16_t priority_category = (int16_t)dos_stack_pop16();
  int16_t priority_score = (int16_t)dos_stack_pop16();
  (/* @casm stage=after-push */ dispatch_insert_ai_priority_entry(priority_nation, priority_x_2, priority_y_2, priority_category, priority_score));
  /* @casm branch=near pad=nop */ goto next_census_unit;
/* Build colony priority and export candidates. */
begin_colony_candidates:
  (/* @casm order=rtl */ dispatch_reset_ai_candidates());
  /* @casm form=sub-zero */ value = 0;
  ai_invasion_region_mask = value;
  ai_settlement_region_mask = value;
  entry_index = value;
  /* @casm branch=near */ goto read_colony_count;
clear_region_candidate_flag:
  /* @casm form=sub-zero */ value = 0;
set_region_candidate_flag:
  region_candidate_flag = value;
  record_offset = nation;
  record_offset <<= 4;
  record_offset += region_index;
  value = (uint8_t)(ai_nation_relationship_count_by_offset[record_offset]);
  auxiliary = (uint8_t)(ai_nation_region_owned_units[record_offset]);
  value += auxiliary;
  if (value == 0) goto check_region_candidate_flag;
  /* @casm loc=al */ uint8_t turn_phase = (uint8_t)entry_index;
  turn_phase += (uint8_t)turn;
  if ((turn_phase & 3) == 0) goto check_region_candidate_flag;
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  secondary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
  value = find_or_report_unit_at_tile(value, secondary);
  unit_index = value;
  dos_stack_push16(2);
  dos_stack_push16(value);
  int16_t capability_unit = (int16_t)dos_stack_pop16();
  int16_t capability_kind = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ get_unit_type_capability(capability_unit, capability_kind));
  record_offset = selected_colony_offset;
  auxiliary = value;
  value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
  auxiliary += value;
  region_presence_threshold = auxiliary;
  value = turn;
  auxiliary = -50;
  value = value / auxiliary;
  value += 6;
  if (value >= region_presence_threshold) goto check_region_candidate_flag;
  value = -( (uint16_t)region_candidate_flag < 1);
  value &= 2;
  value += 3;
  (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_priority_entry(nation, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y, 4, value));
check_region_candidate_flag:
  /* @casm branch=near */ if (region_candidate_flag == 0) goto read_selected_colony_offset_2;
advance_entry_index:
  /* @casm form=inc */ ++entry_index;
read_colony_count:
  value = colony_count;
  /* @casm branch=near */ if (entry_index >= value) goto set_entry_index;
select_colony_2:
  value = (/* @casm order=rtl */ select_colony(entry_index));
  /* @casm loc=ah */ uint8_t select_result_high = (uint8_t)((uint16_t)value >> 8);
  /* @casm loc=al */ uint8_t planning_nation = (uint8_t)nation;
  record_offset = selected_colony_offset;
  if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation != planning_nation) goto read_Colony;
  /* @casm branch=near */ goto adjust_coarse_y;
read_Colony:
  auxiliary = (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y;
  dos_stack_push16(auxiliary);
  auxiliary = (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x;
  dos_stack_push16(auxiliary);
  value = casm_make16(select_result_high, planning_nation);
  planning_scratch_word = value;
  int16_t lookup_x = (int16_t)dos_stack_pop16();
  int16_t lookup_y = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x, lookup_y));
  region_index = value;
  value = (uint8_t)(difficulty);
  { /* @casm wide=dx:ax */ int32_t product = (int32_t)value * (int16_t)turn; value = (int16_t)product; secondary = (int16_t)(product >> 16); }
  if (value > 180) goto read_selected_colony_offset;
  if (nation >= 4) goto read_selected_colony_offset;
  record_offset = selected_colony_offset;
  value = (uint8_t)((/* @casm order=rtl stage=after-push */ screen_read_d((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y))));
  value = (uint8_t)value;
  /* @casm loc=cl */ uint8_t shift_2 = (uint8_t)planning_scratch_word;
  secondary = 16;
  secondary <<= shift_2;
  if ((secondary & value) != 0) goto read_selected_colony_offset;
  record_offset = selected_colony_offset;
  if ((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation) >= 4) goto read_selected_colony_offset;
  value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation));
  /* @casm form=imul */ record_offset = value * 52;
  /* @casm branch=short */ if (/* @casm form=dir-rm */ ai_player_control_by_offset[record_offset] != 0) goto read_selected_colony_offset;
  /* @casm branch=near */ goto read_difficulty;
read_selected_colony_offset:
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation);
  /* @casm loc=al */ uint8_t mask_result_1 = (uint8_t)((/* @casm order=rtl */ colony_flag_byte_get(nation, value)));
  mask_result_1 &= 72;
  /* @casm branch=near */ if (mask_result_1 != 64) goto clear_region_candidate_flag;
mark_region_candidate:
  value = 1;
  /* @casm branch=near pad=nop */ goto set_region_candidate_flag;
read_selected_colony_offset_2:
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  secondary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
  value = find_or_report_unit_at_tile(value, secondary);
  unit_index = value;
  record_offset = selected_colony_offset;
  if (((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->production_bonus_flags) & 64) != 0) goto get_unit_type_capability_3;
  /* @casm branch=near */ goto read_difficulty;
get_unit_type_capability_3:
  value += turn;
  auxiliary = 4;
  secondary = value % auxiliary;
  if (/* @casm form=or */ secondary == 0) {
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 13));
    /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto read_difficulty;
  }
  best_tile_score = 0;
  value = (/* @casm order=rtl */ get_colony_flag_bit_cur(1));
  colony_flag_readback = value;
  delta_y = -2;
  /* @casm branch=near pad=nop */ goto check_delta_y_2;
read_delta_x:
  value = delta_x;
  value = ~value;
  /* @casm form=inc */ ++value;
check_delta_y:
  if (value == 2) goto read_selected_colony_offset_3;
  if (delta_y > 0) {
    value = delta_y;
    goto check_absolute_delta;
  }
  value = delta_y;
  value = ~value;
  /* @casm form=inc */ ++value;
check_absolute_delta:
  if (value == 2) goto read_selected_colony_offset_3;
advance_delta_x:
  /* @casm form=inc */ ++delta_x;
check_delta_x:
  /* @casm branch=near */ if (delta_x > 2) goto advance_delta_y;
check_delta_x_2:
  if (delta_x != 0) goto check_delta_x_3;
  if (delta_y == 0) goto advance_delta_x;
check_delta_x_3:
  if (delta_x <= 0) goto read_delta_x;
  value = delta_x;
  goto check_delta_y;
read_selected_colony_offset_3:
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y) + delta_y;
  tile_y = value;
  dos_stack_push16(value);
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x) + delta_x;
  tile_x = value;
  dos_stack_push16(value);
  int16_t bounds_x = (int16_t)dos_stack_pop16();
  int16_t bounds_y = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x, bounds_y));
  if (/* @casm form=or */ value == 0) goto advance_delta_x;
  value = (/* @casm order=rtl */ check_tile_is_ocean(tile_x, tile_y));
  if (/* @casm form=or */ value == 0) goto advance_delta_x;
  /* @casm loc=al */ uint8_t nibble_1 = (uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(tile_x, tile_y)));
  /* @casm form=dec */ --nibble_1;
  if (nibble_1 != 0) goto advance_delta_x;
  /* @casm form=sub-zero */ value = 0;
  priority_weight = value;
  neighbor_index = value;
  /* @casm  pad=nop */ goto check_neighbor_index;
read_neighbor_x:
  value = neighbor_x;
  /* @casm form=sub-zero */ auxiliary = (uint8_t)(*casm_ds_u8_ptr((uint16_t)((uint16_t)(record_offset))));
  value -= auxiliary;
  value = ~value;
  /* @casm form=inc */ ++value;
check_adjacent_coordinate_delta:
  if (value <= 1) goto set_planning_scratch_word;
advance_neighbor_index:
  /* @casm form=inc */ ++neighbor_index;
check_neighbor_index:
  /* @casm branch=near */ if (neighbor_index >= 8) goto read_best_tile_score;
read_neighbor_index:
  record_offset = neighbor_index;
  value = (int8_t)ai_eval_neighbor_y[record_offset] + tile_y;
  neighbor_y = value;
  dos_stack_push16(value);
  value = (int8_t)ai_eval_neighbor_x[record_offset] + tile_x;
  neighbor_x = value;
  dos_stack_push16(value);
  int16_t bounds_x_2 = (int16_t)dos_stack_pop16();
  int16_t bounds_y_2 = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_2, bounds_y_2));
  if (/* @casm form=or */ value == 0) goto advance_neighbor_index;
  value = (/* @casm order=rtl */ check_tile_is_ocean(neighbor_x, neighbor_y));
  if (/* @casm form=or */ value == 0) goto advance_neighbor_index;
  /* @casm loc=al */ uint8_t nibble_2 = (uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(neighbor_x, neighbor_y)));
  /* @casm form=dec */ --nibble_2;
  if (nibble_2 != 0) goto advance_neighbor_index;
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  value -= neighbor_x;
  value = -value;
  planning_scratch_word = value;
  if (/* @casm form=or */ value <= 0) goto read_neighbor_x;
  /* @casm  pad=nop */ goto check_adjacent_coordinate_delta;
set_planning_scratch_word:
  value = (uint8_t)(*casm_ds_u8_ptr((uint16_t)(record_offset + (1))));
  value -= neighbor_y;
  value = -value;
  planning_scratch_word = value;
  if (/* @casm form=or */ value <= 0) {
    value = neighbor_y;
    /* @casm form=sub-zero */ auxiliary = (uint8_t)(*casm_ds_u8_ptr((uint16_t)((uint16_t)(record_offset + 1))));
    value -= auxiliary;
    value = ~value;
    /* @casm form=inc */ ++value;
  }
  /* @casm branch=near */ if (value > 1) goto advance_neighbor_index;
advance_priority_weight:
  /* @casm form=inc */ ++priority_weight;
  /* @casm branch=near pad=nop */ goto advance_neighbor_index;
read_best_tile_score:
  value = best_tile_score;
  /* @casm branch=near */ if (priority_weight <= value) goto advance_delta_x;
read_priority_weight:
  value = priority_weight;
  best_tile_score = value;
  value = tile_x;
  priority_x = value;
  value = tile_y;
  priority_y = value;
  /* @casm branch=near */ goto advance_delta_x;
advance_delta_y:
  /* @casm form=inc */ ++delta_y;
check_delta_y_2:
  if (delta_y <= 2) {
    delta_x = -2;
    /* @casm branch=near pad=nop */ goto check_delta_x;
  }
  if (best_tile_score <= 0) goto read_difficulty;
  record_offset = selected_colony_offset;
  value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
  value += 4;
  value >>= 3;
  if (value > 2) {
    value = 2;
  }
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  (/* @casm order=rtl */ dispatch_insert_ai_priority_entry(nation, priority_x, priority_y, 0, value));
read_difficulty:
  value = (uint8_t)(difficulty);
  { /* @casm wide=dx:ax */ int32_t product_2 = (int32_t)value * (int16_t)turn; value = (int16_t)product_2; secondary = (int16_t)(product_2 >> 16); }
  if (value > 200) goto set_invasion_candidate;
  if (nation >= 4) goto set_invasion_candidate;
  record_offset = selected_colony_offset;
  value = (uint8_t)((/* @casm order=rtl stage=after-push */ screen_read_d((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y))));
  value = (uint8_t)value;
  /* @casm loc=cl */ uint8_t shift_3 = (uint8_t)nation;
  secondary = 16;
  secondary <<= shift_3;
  /* @casm branch=near */ if ((secondary & value) == 0) goto advance_entry_index;
set_invasion_candidate:
  /* @casm form=sub-zero */ value = 0;
  invasion_candidate = value;
  region_priority_flag = value;
  table_offset = nation;
  table_offset <<= 4;
  record_offset = region_index;
  /* @casm loc=al */ uint8_t count_current = ai_nation_relationship_count_by_offset[record_offset + table_offset];
  table_offset = selected_colony_offset;
  auxiliary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(table_offset))))->nation);
  auxiliary <<= 4;
  record_offset += auxiliary;
  if (/* @casm form=dir-rm */ ai_nation_relationship_count_by_offset[record_offset] <= count_current) goto read_nation;
  if ((uint8_t)(ai_nation_region_colonists[record_offset]) < 8) goto read_nation;
  invasion_candidate = 1;
read_nation:
  table_offset = nation;
  table_offset <<= 4;
  record_offset = region_index;
  if ((uint8_t)(ai_nation_relationship_count_by_offset[record_offset + table_offset]) != 0) goto check_invasion_candidate;
  table_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(table_offset))))->nation);
  table_offset = value;
  table_offset <<= 4;
  if ((uint8_t)(ai_nation_region_colonists[record_offset + table_offset]) >= 8) goto check_invasion_candidate;
  region_priority_flag = 1;
check_invasion_candidate:
  if (invasion_candidate != 0) goto set_best_tile_score;
  /* @casm branch=near */ if (region_priority_flag == 0) goto advance_entry_index;
set_best_tile_score:
  best_tile_score = -99;
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  priority_x = value;
  value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y));
  priority_y = value;
  delta_x = -3;
  /* @casm branch=near */ goto check_delta_x_5;
set_cargo_chain_eligible_2:
  /* @casm form=sub-zero */ value = 0;
  cargo_chain_eligible = value;
  adjacent_direction = value;
  goto check_adjacent_direction;
read_adjacent_direction:
  record_offset = adjacent_direction;
  value = (int8_t)ai_eval_neighbor_y[record_offset] + tile_y;
  neighbor_y = value;
  dos_stack_push16(value);
  value = (int8_t)ai_eval_neighbor_x[record_offset] + tile_x;
  neighbor_x = value;
  dos_stack_push16(value);
  int16_t ocean_x = (int16_t)dos_stack_pop16();
  int16_t ocean_y = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_tile_is_ocean(ocean_x, ocean_y));
  if (/* @casm form=or */ value != 0) goto advance_adjacent_direction;
  value = (/* @casm order=rtl */ find_colony_at_tile(neighbor_x, neighbor_y));
  if (value != region_index) goto advance_adjacent_direction;
  /* @casm form=inc */ ++cargo_chain_eligible;
advance_adjacent_direction:
  /* @casm form=inc */ ++adjacent_direction;
check_adjacent_direction:
  if (adjacent_direction < 8) goto read_adjacent_direction;
  if (cargo_chain_eligible != 0) goto check_delta_x_4;
advance_delta_y_2:
  /* @casm form=inc */ ++delta_y;
check_delta_y_3:
  /* @casm branch=near */ if (delta_y > 3) goto advance_delta_x_2;
read_selected_colony_offset_4:
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y) + delta_y;
  tile_y = value;
  dos_stack_push16(value);
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x) + delta_x;
  tile_x = value;
  dos_stack_push16(value);
  int16_t ocean_x_2 = (int16_t)dos_stack_pop16();
  int16_t ocean_y_2 = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_tile_is_ocean(ocean_x_2, ocean_y_2));
  if (/* @casm form=or */ value == 0) goto advance_delta_y_2;
  /* @casm loc=al */ uint8_t nibble_3 = (uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(tile_x, tile_y)));
  /* @casm form=dec */ --nibble_3;
  /* @casm branch=short */ if (nibble_3 != 0) goto skip_tile_y;
  /* @casm branch=near */ goto set_cargo_chain_eligible_2;
skip_tile_y:
  /* @casm branch=short */ goto advance_delta_y_2;
check_delta_x_4:
  if (delta_x > 0) {
    value = delta_x;
    /* @casm  pad=nop */ goto set_region_score_offset;
  }
  value = delta_x;
  value = ~value;
  /* @casm form=inc */ ++value;
set_region_score_offset:
  region_score_offset = value;
  if (delta_y > 0) {
    value = delta_y;
    /* @casm  pad=nop */ goto set_priority_weight;
  }
  value = delta_y;
  value = ~value;
  /* @casm form=inc */ ++value;
set_priority_weight:
  value += cargo_chain_eligible;
  value += region_score_offset;
  value <<= 1;
  priority_weight = value;
  /* @casm branch=near */ if (value < best_tile_score) goto advance_delta_y_2;
set_best_tile_score_2:
  best_tile_score = value;
  value = tile_x;
  priority_x = value;
  value = tile_y;
  priority_y = value;
  /* @casm branch=near */ goto advance_delta_y_2;
advance_delta_x_2:
  /* @casm form=inc */ ++delta_x;
check_delta_x_5:
  if (delta_x <= 3) {
    delta_y = -3;
    /* @casm branch=near pad=nop */ goto check_delta_y_3;
  }
  /* @casm branch=near */ if (best_tile_score <= 0) goto advance_entry_index;
get_colony_owner_at_tile_2:
  value = (/* @casm order=rtl */ get_colony_owner_at_tile(priority_x, priority_y));
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto advance_entry_index;
check_invasion_candidate_2:
  if (invasion_candidate == 0) goto adjust_settlement_region_mask;
  /* @casm loc=cl */ uint8_t shift_4 = (uint8_t)region_index;
  value = 1;
  value <<= shift_4;
  ai_invasion_region_mask |= value;
  /* @casm  pad=nop */ goto set_priority_weight_2;
adjust_settlement_region_mask: ;
  /* @casm loc=cl */ uint8_t shift_5 = (uint8_t)region_index;
  value = 1;
  value <<= shift_5;
  ai_settlement_region_mask |= value;
set_priority_weight_2:
  priority_weight = 2;
  if (invasion_candidate != 0) {
    priority_weight = 3;
  }
  record_offset = selected_colony_offset;
  if ((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation) >= 4) goto read_region_index;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation);
  /* @casm form=imul */ record_offset = value * 52;
  /* @casm branch=short */ if (/* @casm form=dir-rm */ ai_player_control_by_offset[record_offset] != 0) goto read_region_index;
  /* @casm form=inc */ ++priority_weight;
  table_offset = value;
  table_offset <<= 4;
  record_offset = region_index;
  value = (uint8_t)((uint8_t)(ai_region_presence_group_three[record_offset]));
  auxiliary = (uint8_t)(ai_region_presence_group_two[record_offset]);
  value += auxiliary;
  auxiliary = (uint8_t)((uint8_t)(ai_region_presence_group_one[record_offset]));
  value += auxiliary;
  auxiliary = (uint8_t)((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]));
  value += auxiliary;
  auxiliary = (uint8_t)((uint8_t)(ai_nation_relationship_count_by_offset[record_offset + table_offset]));
  if (value != auxiliary) goto read_region_index;
  record_offset <<= 1;
  if (*(int16_t *)((uint8_t *)nation_region_scores + record_offset) >= 16) {
    /* @casm form=inc */ ++priority_weight;
  }
  record_offset = region_index;
  record_offset <<= 1;
  if (*(int16_t *)((uint8_t *)nation_region_scores + record_offset) < 64) goto read_region_index;
  /* @casm form=inc */ ++priority_weight;
read_region_index:
  record_offset = region_index;
  value = (uint8_t)(ai_region_presence_group_three[record_offset]);
  auxiliary = (uint8_t)(ai_region_presence_group_two[record_offset]);
  value += auxiliary;
  auxiliary = (uint8_t)((uint8_t)(ai_region_presence_group_one[record_offset]));
  value += auxiliary;
  auxiliary = (uint8_t)((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]));
  value += auxiliary;
  value <<= 4;
  record_offset <<= 1;
  if (value > *(int16_t *)((uint8_t *)nation_region_scores + record_offset)) {
    /* @casm form=dec */ --priority_weight;
  }
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation);
  /* @casm loc=al */ uint8_t diplomacy_mask_2 = (uint8_t)(colony_flag_byte_get(nation, value));
  diplomacy_mask_2 &= 96;
  if (diplomacy_mask_2 == 32) {
    /* @casm form=inc */ ++priority_weight;
  }
  if ((int16_t)(turn) < 150) {
    priority_weight <<= 1;
  }
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  secondary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
  value = find_or_report_unit_at_tile(value, secondary);
  unit_index = value;
  dos_stack_push16(2);
  dos_stack_push16(value);
  int16_t capability_unit_2 = (int16_t)dos_stack_pop16();
  int16_t capability_kind_2 = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ get_unit_type_capability(capability_unit_2, capability_kind_2));
  record_offset = selected_colony_offset;
  auxiliary = value;
  value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
  auxiliary += value;
  region_presence_threshold = auxiliary;
  value = turn;
  auxiliary = -50;
  value = value / auxiliary;
  value += 6;
  if (value >= region_presence_threshold) {
    /* @casm form=sub-zero */ value = 0;
    invasion_candidate = value;
    region_priority_flag = value;
  }
  if (invasion_candidate != 0) goto insert_ai_priority_entry;
  /* @casm branch=near */ if (region_priority_flag == 0) goto advance_entry_index;
insert_ai_priority_entry:
  (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_priority_entry(nation, priority_x, priority_y, ((-( (uint16_t)invasion_candidate < 1)) & 0xFFFA) + 7, priority_weight));
  /* @casm branch=near */ goto advance_entry_index;
adjust_coarse_y: ;
  /* @casm loc=al */ uint8_t coarse_y = (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y;
  coarse_y >>= 2;
  value = coarse_y;
  table_offset = value;
  /* @casm loc=al */ uint8_t coarse_x = (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x;
  coarse_x >>= 2;
  value = coarse_x;
  /* @casm form=imul */ record_offset = value * 18;
  coarse_occupancy[record_offset + table_offset] |= 2;
  /* @casm form=imul */ record_offset = entry_index * 202;
  if (((uint8_t)(ai_colony_production_bonus_flags_by_offset[(uint16_t)record_offset]) & 64) != 0) goto read_selected_colony_offset_5;
  /* @casm branch=near */ goto advance_entry_index;
read_selected_colony_offset_5:
  record_offset = selected_colony_offset;
  if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 3) != 0) {
    value = (uint8_t)((*casm_ds_u8_ptr((uint16_t)(record_offset + (27)))));
    value = (uint8_t)((uint8_t)value);
    value &= 2;
    value = -((uint8_t)value < 1);
    value &= 0xFFFD;
    value += 8;
    (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_priority_entry(nation, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y, 0, value));
  }
  /* @casm form=sub-zero */ value = 0;
  /* @casm order=hi-first */ export_value = (int32_t)casm_make32((uint16_t)value, (uint16_t)value);
  export_stock_count = value;
  export_candidate_flag = value;
  export_adjustment_flag = value;
  value = get_difficulty_multiplier();
  difficulty_multiplier = value;
  record_offset = selected_colony_offset;
  value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
  region_index = value;
  record_offset = selected_colony_offset;
  value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
  secondary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
  value = find_or_report_unit_at_tile(value, secondary);
  scan_index = value;
  /* @casm branch=near */ goto set_unit_index_2;
check_unit_type_5:
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 2) goto read_nation_2;
  record_offset = selected_colony_offset;
  if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 128) != 0) goto read_nation_2;
  /* @casm form=inc */ ++export_stock_count;
  export_adjustment_flag = 1;
  export_value += 800L;
read_nation_2:
  table_offset = nation;
  table_offset <<= 4;
  record_offset = region_index;
  if ((uint8_t)(ai_region_posture[record_offset + table_offset]) != 0) goto read_unit_index_12;
  /* @casm form=imul */ record_offset = value * 28;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_type_3;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index_12;
read_unit_type_3:
  /* @casm form=imul */ record_offset = value * 28;
  value = record_offset;
  record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  if ((uint8_t)(ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset]) <= 1) goto read_unit_index_12;
  record_offset = value;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 71) goto read_unit_index_12;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 65) goto read_unit_index_12;
  value = 1;
  export_candidate_flag = value;
  export_adjustment_flag = value;
  export_value += 1500L;
  /* @casm form=inc */ ++export_stock_count;
read_unit_index_12:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_2:
  unit_index = value;
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto check_unit_type_5;
set_goods_index:
  goods_index = 0;
  /* @casm  pad=nop */ goto check_goods_index_2;
check_goods_index:
  if (goods_index != 8) goto check_difficulty_multiplier;
  value = 25;
  value -= difficulty_multiplier;
  stock_amount += value;
  value = stock_amount;
  if (/* @casm form=or */ value >= 0) goto set_stock_amount;
  /* @casm form=sub-zero */ value = 0;
set_stock_amount:
  stock_amount = value;
check_difficulty_multiplier:
  if (value > difficulty_multiplier) {
    value = difficulty_multiplier;
  }
  value += 25;
  auxiliary = 100;
  value = value / auxiliary;
  average_score = value;
  if (goods_index != 0) goto check_goods_index_3;
advance_goods_index:
  /* @casm form=inc */ ++goods_index;
check_goods_index_2:
  /* @casm branch=near */ if (goods_index >= 16) goto check_export_adjustment_flag;
read_goods_index:
  table_offset = goods_index;
  table_offset <<= 1;
  record_offset = selected_colony_offset;
#ifdef __CASM__
  value = *(int16_t *)((uint8_t *)colony_stock_word_offset + record_offset + table_offset);
#else
  value = ((casm_u_i16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + (uint16_t)table_offset + 0x009Au)))->v;
#endif
  stock_amount = value;
  if (value < difficulty_multiplier) goto check_goods_index;
  value <<= 1;
  /* @casm  pad=nop3 */ goto set_stock_amount;
check_goods_index_3:
  if (goods_index == 5) goto advance_goods_index;
  if (goods_index == 13) goto advance_goods_index;
  if (goods_index == 14) goto check_AiColonyProductionView;
  if (goods_index != 15) goto check_stock_amount;
check_AiColonyProductionView: ;
  /* @casm loc=cl */ uint8_t shift_6 = (uint8_t)goods_index;
  value = 1;
  value <<= shift_6;
  if (((((struct AiColonyProductionView *)casm_ds_u8_ptr((uint16_t)(record_offset))))->available_goods & value) == 0) goto advance_goods_index;
  stock_amount -= 100;
check_stock_amount:
  if (stock_amount >= 75) {
    export_adjustment_flag = 1;
  }
  if (stock_amount < 0) goto advance_goods_index;
  table_offset = nation;
  table_offset <<= 4;
  record_offset = goods_index;
  value = (uint8_t)(ai_nation_cargo_prices[record_offset + table_offset]);
  export_value += (int32_t)value * (int32_t)stock_amount;
  value = average_score;
  export_stock_count += value;
  /* @casm branch=near pad=nop */ goto advance_goods_index;
check_export_adjustment_flag:
  if (export_adjustment_flag != 0) {
    /* @casm form=inc */ ++(casm_ds_u16_ptr((uint16_t)(0x1734)))[nation];
    (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_candidate(entry_index, (int16_t)(export_value = (export_value += (int32_t)(int16_t)((uint16_t)(int16_t)(((struct AiColonySupplyView *)casm_ds_u8_ptr((uint16_t)(selected_colony_offset))))->supply_priority << 3)) > 32767L ? 32767L : export_value), export_stock_count, export_candidate_flag));
  }
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit > 0) goto get_unit_type_capability_4;
  /* @casm branch=near */ goto advance_entry_index;
get_unit_type_capability_4:
  value = (/* @casm order=rtl */ get_unit_type_capability(scan_index, 10));
  unit_capability_ten = value;
  record_offset = selected_colony_offset;
  value = (((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
  if (value <= unit_capability_ten) goto read_scan_index;
  /* @casm loc=cl */ uint8_t owner_1788 = (uint8_t)nation;
  planning_scratch_word = value;
  if (!(/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation != owner_1788)) {
    value -= unit_capability_ten;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    /* @casm  pad=nop */ goto set_region_score_offset_2;
  }
  value = 2;
set_region_score_offset_2:
  region_score_offset = value;
  (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_priority_entry(nation, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x, (uint8_t)(((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y, 3, value));
read_scan_index:
  value = scan_index;
  goto set_unit_index_3;
read_selected_colony_offset_6:
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit <= 0) goto read_scan_index_2;
  /* @casm form=imul */ table_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] == 11) {
    /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
    if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
      /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 65;
  }
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_3:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto read_selected_colony_offset_6;
read_scan_index_2:
  value = scan_index;
  goto set_unit_index_4;
read_selected_colony_offset_7:
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit <= 0) goto read_scan_index_3;
  /* @casm form=imul */ table_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] != 1) goto read_unit_index_13;
  if (ai_unit_profession_by_offset[(uint16_t)table_offset] == 21) goto read_unit_index_13;
  /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
  if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
    /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 65;
read_unit_index_13:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_4:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto read_selected_colony_offset_7;
read_scan_index_3:
  value = scan_index;
  /* @casm  pad=nop */ goto set_unit_index_5;
read_selected_colony_offset_8:
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit <= 0) goto read_scan_index_4;
  /* @casm form=imul */ table_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] != 1) goto read_unit_index_14;
  if (ai_unit_profession_by_offset[(uint16_t)table_offset] != 21) goto read_unit_index_14;
  /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
  if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
    /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 65;
read_unit_index_14:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_5:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto read_selected_colony_offset_8;
read_scan_index_4:
  value = scan_index;
  /* @casm  pad=nop */ goto set_unit_index_6;
read_selected_colony_offset_9:
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit <= 0) goto read_scan_index_5;
  /* @casm form=imul */ table_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] != 4) goto read_unit_index_15;
  if (ai_unit_profession_by_offset[(uint16_t)table_offset] == 21) goto read_unit_index_15;
  /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
  if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
    /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 65;
read_unit_index_15:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_6:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto read_selected_colony_offset_9;
read_scan_index_5:
  value = scan_index;
  /* @casm  pad=nop */ goto set_unit_index_7;
read_unit_index_16:
  value = unit_index;
  value = ( get_unit_next_link(value));
set_unit_index_7:
  unit_index = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto advance_entry_index;
read_selected_colony_offset_10:
  record_offset = selected_colony_offset;
  if ((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit > 0) goto check_unit_type_6;
  /* @casm branch=near */ goto advance_entry_index;
check_unit_type_6:
  /* @casm form=imul */ table_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] != 4) goto read_unit_index_16;
  if (ai_unit_profession_by_offset[(uint16_t)table_offset] != 21) goto read_unit_index_16;
  /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->garrison_deficit;
  if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
    /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 65;
  goto read_unit_index_16;
set_entry_index:
  entry_index = 0;
  /* @casm  pad=nop */ goto read_tribe_count;
set_tribe_priority_two:
  value = 2;
insert_ai_priority_entry_2:
  (/* @casm order=rtl stage=after-push */ dispatch_insert_ai_priority_entry(nation, (uint8_t)(((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x, (uint8_t)(((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y, 4, value));
check_invasion_region_mask: ;
  /* @casm loc=cl */ uint8_t shift_7 = (uint8_t)region_index;
  value = 1;
#ifdef __CASM__
  value <<= shift_7;
#else
  value = (int16_t)((uint16_t)value << (shift_7 & 15u));
#endif
  if ((ai_invasion_region_mask & value) != 0) goto advance_entry_index_2;
  /* @casm branch=near */ goto check_settlement_region_mask;
advance_entry_index_2:
  /* @casm form=inc */ ++entry_index;
/* Account for nearby native settlements and regional posture. */
read_tribe_count:
  value = tribe_count;
  /* @casm branch=near */ if (entry_index >= value) goto set_entry_index_2;
read_set_colony_by_route:
  value = (/* @casm order=rtl */ set_colony_by_route(entry_index));
  record_offset = selected_tribe_offset;
  value = (/* @casm order=rtl */ find_colony_at_tile((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
  region_index = value;
  value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, nation));
  tribe_relationship_score = value;
  record_offset = selected_tribe_offset;
  value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
  table_offset = current_colony_id;
  table_offset <<= 4;
  table_offset += region_index;
  region_pop[table_offset] += value;
  record_offset = nation;
  record_offset <<= 4;
  record_offset += region_index;
  value = (uint8_t)((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]));
  auxiliary = (uint8_t)(ai_nation_region_owned_units[record_offset]);
  value += auxiliary;
  if (value != 0) goto check_tribe_relationship_score;
  /* @casm branch=near */ goto check_invasion_region_mask;
check_tribe_relationship_score:
  if (tribe_relationship_score < 75) {
    value = (/* @casm order=rtl */ colony_flag_byte_get(nation, current_colony_id_plus4));
    /* @casm branch=near */ if (((uint8_t)value & 2) == 0) goto check_invasion_region_mask;
  }
  record_offset = selected_tribe_offset;
  if ((int8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->mission) >= 0) goto set_tribe_priority_four;
  /* @casm branch=near */ goto set_tribe_priority_two;
set_tribe_priority_four:
  value = 4;
  /* @casm branch=near pad=nop */ goto insert_ai_priority_entry_2;
check_settlement_region_mask: ;
  /* @casm loc=cl */ uint8_t shift_8 = (uint8_t)region_index;
  value = 1;
#ifdef __CASM__
  value <<= shift_8;
#else
  value = (int16_t)((uint16_t)value << (shift_8 & 15u));
#endif
  if ((ai_settlement_region_mask & value) == 0) goto read_nation_3;
  /* @casm branch=near */ goto advance_entry_index_2;
read_nation_3:
  table_offset = nation;
  table_offset <<= 4;
  record_offset = region_index;
  if ((uint8_t)(ai_nation_relationship_count_by_offset[record_offset + table_offset]) == 0) goto set_priority_x;
  /* @casm branch=near */ goto advance_entry_index_2;
set_priority_x:
  value = -1;
  priority_x = value;
  priority_y = value;
  best_tile_score = value;
  neighbor_index = 0;
  goto check_neighbor_index_2;
read_adjacent_direction_2:
  record_offset = adjacent_direction;
  value = (int8_t)ai_eval_neighbor_y[record_offset] + tile_y;
  neighbor_y = value;
  dos_stack_push16(value);
  value = (int8_t)ai_eval_neighbor_x[record_offset] + tile_x;
  neighbor_x = value;
  dos_stack_push16(value);
  int16_t ocean_x_3 = (int16_t)dos_stack_pop16();
  int16_t ocean_y_3 = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_tile_is_ocean(ocean_x_3, ocean_y_3));
  if (/* @casm form=or */ value != 0) goto advance_adjacent_direction_2;
  value = (/* @casm order=rtl */ find_colony_at_tile(neighbor_x, neighbor_y));
  if (value != region_index) goto advance_adjacent_direction_2;
  /* @casm form=inc */ ++priority_weight;
advance_adjacent_direction_2:
  /* @casm form=inc */ ++adjacent_direction;
check_adjacent_direction_2:
  if (adjacent_direction < 8) goto read_adjacent_direction_2;
  value = best_tile_score;
  if (priority_weight <= value) goto advance_neighbor_index_2;
  value = priority_weight;
  best_tile_score = value;
  value = tile_x;
  priority_x = value;
  value = tile_y;
  priority_y = value;
advance_neighbor_index_2:
  /* @casm form=inc */ ++neighbor_index;
check_neighbor_index_2:
  if (neighbor_index >= 8) goto check_priority_x;
  record_offset = neighbor_index;
  value = (int8_t)(*casm_ds_u8_ptr((uint16_t)(record_offset + 0xBE)));
  table_offset = selected_tribe_offset;
  auxiliary = (((struct Tribe *)casm_ds_u8_ptr((uint16_t)(table_offset))))->y;
  value += auxiliary;
  tile_y = value;
  dos_stack_push16(value);
  value = (int8_t)(*casm_ds_u8_ptr((uint16_t)(record_offset + 0xB4)));
  auxiliary = (((struct Tribe *)casm_ds_u8_ptr((uint16_t)(table_offset))))->x;
  value += auxiliary;
  tile_x = value;
  dos_stack_push16(value);
  int16_t ocean_x_4 = (int16_t)dos_stack_pop16();
  int16_t ocean_y_4 = (int16_t)dos_stack_pop16();
  value = (/* @casm stage=after-push */ check_tile_is_ocean(ocean_x_4, ocean_y_4));
  if (/* @casm form=or */ value == 0) goto advance_neighbor_index_2;
  /* @casm loc=al */ uint8_t nibble_4 = (uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(tile_x, tile_y)));
  /* @casm form=dec */ --nibble_4;
  if (nibble_4 != 0) goto advance_neighbor_index_2;
  /* @casm form=sub-zero */ value = 0;
  priority_weight = value;
  adjacent_direction = value;
  /* @casm  pad=nop */ goto check_adjacent_direction_2;
check_priority_x:
  /* @casm branch=near */ if (priority_x <= 0) goto advance_entry_index_2;
insert_ai_priority_entry_3:
  (/* @casm order=rtl */ dispatch_insert_ai_priority_entry(nation, priority_x, priority_y, 1, 2));
  /* @casm loc=cl */ uint8_t shift_9 = (uint8_t)region_index;
  value = 1;
  value <<= shift_9;
  ai_settlement_region_mask |= value;
  /* @casm branch=near */ goto advance_entry_index_2;
set_entry_index_2:
  entry_index = 0;
  /* @casm branch=near */ goto check_entry_index;
advance_rival_presence_count:
  /* @casm form=inc */ ++rival_presence_count;
advance_other_nation:
  /* @casm form=inc */ ++other_nation;
check_other_nation:
  /* @casm branch=near */ if (other_nation >= 4) goto set_other_nation;
read_other_nation:
  record_offset = other_nation;
  record_offset <<= 4;
  record_offset += entry_index;
  value = (uint8_t)(ai_nation_region_colonists[record_offset]);
  regional_population_weight += value;
  value = (uint8_t)((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]));
  auxiliary = value;
  /* @casm loc=cl */ uint8_t presence_copy = (uint8_t)auxiliary;
  regional_force_weight += value;
  value = other_nation;
  if (nation == value) goto advance_other_nation;
  if (/* @casm form=or */ presence_copy != 0) goto adjust_diplomacy_mask_3;
  if (/* @casm form=dir-rm */ ai_nation_region_owned_units[record_offset] == presence_copy) goto advance_other_nation;
adjust_diplomacy_mask_3: ;
  /* @casm loc=al */ uint8_t diplomacy_mask_3 = (uint8_t)((/* @casm order=rtl */ colony_flag_byte_get(nation, value)));
  diplomacy_mask_3 &= 96;
  if (diplomacy_mask_3 == 32) goto read_other_nation_2;
  /* @casm loc=al */ uint8_t diplomacy_mask_4 = (uint8_t)((/* @casm order=rtl */ colony_flag_byte_get(nation, other_nation)));
  diplomacy_mask_4 &= 72;
  if (diplomacy_mask_4 == 64) goto advance_other_nation;
read_other_nation_2:
  table_offset = other_nation;
  table_offset <<= 4;
  record_offset = entry_index;
  /* @casm loc=al */ uint8_t comparison_918c = ai_nation_region_land_defense[record_offset + table_offset];
  auxiliary = nation;
  auxiliary <<= 4;
  record_offset += auxiliary;
  if (/* @casm form=dir-rm */ ai_nation_region_land_defense[record_offset] > comparison_918c) goto advance_hostile_presence_count;
  if ((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]) == 0) goto advance_hostile_presence_count;
  /* @casm branch=near */ goto advance_rival_presence_count;
advance_hostile_presence_count:
  /* @casm form=inc */ ++hostile_presence_count;
  /* @casm branch=near pad=nop */ goto advance_other_nation;
set_other_nation:
  other_nation = 4;
  /* @casm  pad=nop */ goto check_other_nation_2;
advance_rival_presence_count_2:
  /* @casm form=inc */ ++rival_presence_count;
advance_other_nation_2:
  /* @casm form=inc */ ++other_nation;
check_other_nation_2:
  /* @casm branch=near */ if (other_nation >= 12) goto read_nation_4;
read_other_nation_3:
  value = other_nation;
  value -= 4;
  value = colony_set_current(value);
  table_offset = current_colony_id;
  table_offset <<= 4;
  table_offset += entry_index;
  value = table_offset;
  auxiliary = region_pop[table_offset];
  secondary = auxiliary;
  auxiliary <<= 1;
  regional_population_weight += auxiliary;
  record_offset = value;
  if ((uint8_t)(ai_tribe_region_presence[record_offset]) != 0) goto get_2d_table_word_2;
  if (/* @casm form=or */ secondary == 0) goto advance_other_nation_2;
get_2d_table_word_2:
  value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, nation));
  if (value < 75) {
    value = (/* @casm order=rtl */ colony_flag_byte_get(nation, other_nation));
    if (((uint8_t)value & 2) == 0) goto advance_other_nation_2;
  }
  table_offset = current_colony_id;
  table_offset <<= 4;
  record_offset = entry_index;
  /* @casm loc=al */ uint8_t comparison_91cc = ai_tribe_region_presence[record_offset + table_offset];
  auxiliary = nation;
  auxiliary <<= 4;
  record_offset += auxiliary;
  if (/* @casm form=dir-rm */ ai_nation_region_land_defense[record_offset] > comparison_91cc) goto advance_hostile_presence_count_2;
  if ((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]) == 0) goto advance_hostile_presence_count_2;
  /* @casm branch=near */ goto advance_rival_presence_count_2;
advance_hostile_presence_count_2:
  /* @casm form=inc */ ++hostile_presence_count;
  /* @casm branch=near pad=nop */ goto advance_other_nation_2;
read_nation_4:
  record_offset = nation;
  record_offset <<= 4;
  record_offset += entry_index;
  value = (uint8_t)(ai_nation_relationship_count_by_offset[record_offset]);
  value += regional_force_weight;
  /* @casm form=imul */ value = value * 20;
  table_offset = entry_index;
  table_offset <<= 1;
  region_score_offset = record_offset;
  if (value <= *(int16_t *)((uint8_t *)nation_region_scores + table_offset)) goto set_posture;
  /* @casm loc=al init=uninit */ uint8_t posture;
  /* @casm form=sub-zero */ posture = 0;
  /* @casm  pad=nop */ goto set_region_posture;
set_posture:
  posture = 6;
set_region_posture:
  ai_region_posture[record_offset] = posture;
  if (hostile_presence_count != 0) {
    ai_region_posture[record_offset] = 4;
  }
  if (rival_presence_count != 0) {
    table_offset = nation;
    table_offset <<= 4;
    record_offset = entry_index;
    ai_region_posture[record_offset + table_offset] = 3;
  }
  record_offset = nation;
  record_offset <<= 4;
  record_offset += entry_index;
  if ((uint8_t)(ai_nation_region_owned_units[record_offset]) != 0) goto read_nation_5;
  if ((uint8_t)(ai_nation_relationship_count_by_offset[record_offset]) != 0) goto read_nation_5;
  ai_region_posture[record_offset] = 4;
read_nation_5: ;
  /* The original performs this dead low-byte load before reusing AX. */
  /* @casm loc=al */ uint8_t unused_1cc3 = (uint8_t)previous_region_posture;
  table_offset = nation;
  table_offset <<= 4;
  record_offset = entry_index;
  scan_index = 0;
  goto read_scan_index_6;
select_colony_3:
  (/* @casm order=rtl */ select_colony(value));
  /* @casm loc=al */ uint8_t owner_1cdf = (uint8_t)nation;
  record_offset = selected_colony_offset;
  if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation == owner_1cdf) goto advance_scan_index;
  value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
  if (value != entry_index) goto advance_scan_index;
  record_offset = selected_colony_offset;
  value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
  record_offset = entry_index;
  auxiliary = (uint8_t)(ai_region_enemy_pressure[record_offset]);
  if (auxiliary < value) {
    auxiliary = value;
  }
  ai_region_enemy_pressure[record_offset] = (uint8_t)auxiliary;
advance_scan_index:
  /* @casm form=inc */ ++scan_index;
read_scan_index_6:
  value = scan_index;
  if ((int16_t)(colony_count) > (int16_t)value) goto select_colony_3;
  /* @casm form=sub-zero */ value = 0;
  foreign_region_units = value;
  other_nation = value;
  goto check_other_nation_3;
read_other_nation_4:
  value = other_nation;
  if (nation != value) {
    table_offset = value;
    table_offset <<= 4;
    record_offset = entry_index;
    value = (uint8_t)(ai_nation_region_owned_units[record_offset + table_offset]);
    foreign_region_units += value;
  }
  /* @casm form=inc */ ++other_nation;
check_other_nation_3:
  if (other_nation < 4) goto read_other_nation_4;
  record_offset = entry_index;
  value = (uint8_t)(ai_region_enemy_pressure[record_offset]);
  auxiliary = foreign_region_units;
  if (auxiliary > 4) {
    auxiliary = 4;
  }
  foreign_region_units = auxiliary;
  if (value < auxiliary) {
    value = auxiliary;
  }
  ai_region_enemy_pressure[record_offset] = (uint8_t)value;
  /* @casm form=inc */ ++entry_index;
check_entry_index:
  if (entry_index < 16) {
    table_offset = nation;
    table_offset <<= 4;
    record_offset = entry_index;
    value = (uint8_t)(ai_region_posture[record_offset + table_offset]);
    previous_region_posture = value;
    /* @casm form=sub-zero */ value = 0;
    rival_presence_count = value;
    hostile_presence_count = value;
    regional_population_weight = value;
    regional_force_weight = value;
    other_nation = value;
    /* @casm branch=near */ goto check_other_nation;
  }
  unit_index = 0;
  /* @casm branch=near pad=nop */ goto read_unit_count;
read_best_tile_score_2:
  value = best_tile_score;
  if (average_region_score >= value) goto advance_entry_index_3;
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  value = (int8_t)(ai_priority_priority_by_offset[(uint16_t)record_offset]);
  auxiliary = value;
  value <<= 1;
  value += auxiliary;
  value >>= 1;
  auxiliary = value;
  value = average_region_score;
  value = value / base_priority_weight;
  if (auxiliary < value) goto advance_entry_index_3;
  value = average_region_score;
  best_tile_score = value;
  value = entry_index;
  chosen_entry = value;
advance_entry_index_3:
  /* @casm form=inc */ ++entry_index;
check_entry_index_2:
  /* @casm branch=near */ if (entry_index >= 64) goto check_chosen_entry;
read_nation_6:
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  if (ai_priority_category_by_offset[(uint16_t)record_offset] == 255) goto advance_entry_index_3;
  /* @casm loc=cl */ uint8_t shift_10 = (uint8_t)ai_priority_category_by_offset[(uint16_t)record_offset];
  value = 1;
  value <<= shift_10;
  /* @casm form=imul */ table_offset = unit_index * 28;
  auxiliary = record_offset;
  record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)table_offset]);
  secondary = record_offset;
  record_offset <<= 1;
  record_offset += secondary;
  record_offset <<= 1;
  record_offset += secondary;
  record_offset <<= 1;
  secondary = (uint8_t)(ai_unit_type_flags_by_offset[record_offset]);
  if ((value & secondary) == 0) goto advance_entry_index_3;
  record_offset = auxiliary;
  value = (int8_t)(ai_priority_y_by_offset[(uint16_t)record_offset]);
  value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((int8_t)ai_priority_x_by_offset[(uint16_t)record_offset], value));
  if (value != region_index) {
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)table_offset] < 13) goto advance_entry_index_3;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)table_offset] > 18) goto advance_entry_index_3;
  }
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  if (ai_priority_category_by_offset[(uint16_t)record_offset] == 1) {
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 4) == 0) goto advance_entry_index_3;
  }
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  if (ai_priority_category_by_offset[(uint16_t)record_offset] == 7) {
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 8) == 0) goto advance_entry_index_3;
  }
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  value = (int8_t)(ai_priority_y_by_offset[(uint16_t)record_offset]);
  table_offset = record_offset;
  value = (/* @casm order=rtl stage=after-push */ calc_weighted_distance_a(tile_x, tile_y, (int8_t)ai_priority_x_by_offset[record_offset], value));
  auxiliary = value;
  value = (int8_t)(ai_priority_priority_by_offset[(uint16_t)table_offset]);
  record_offset = value;
  /* @casm form=inc */ ++record_offset;
  table_offset = entry_index;
  /* Original IMUL; CWD; IDIV divides the signed low word, not the wide product. */
  { /* @casm wide=dx:ax */ int32_t product = (int32_t)weights[table_offset] * auxiliary; value = (int16_t)product; }
  value = value / record_offset;
  average_region_score = value;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto read_unit_index_17;
  /* @casm branch=near */ if (ai_unit_order_by_offset[(uint16_t)record_offset] != 6) goto read_best_tile_score_2;
read_unit_index_17:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto get_indian_nation_at_tile_2;
  /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_best_tile_score_2;
get_indian_nation_at_tile_2:
  value = (/* @casm order=rtl */ get_indian_nation_at_tile(tile_x, tile_y));
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto advance_entry_index_3;
read_nation_7:
  record_offset = nation;
  record_offset <<= 6;
  record_offset += entry_index;
  record_offset <<= 2;
  /* @casm branch=near */ if (ai_priority_priority_by_offset[(uint16_t)record_offset] <= 2) goto advance_entry_index_3;
read_priority_priority:
  value = (int8_t)(ai_priority_priority_by_offset[(uint16_t)record_offset]);
  { /* @casm wide=dx:ax */ int32_t product_3 = (int32_t)value * base_priority_weight; value = (int16_t)product_3; secondary = (int16_t)(product_3 >> 16); }
  /* @casm branch=near */ if (value >= average_region_score) goto read_best_tile_score_2;
read_base_priority_weight:
  value = base_priority_weight;
  table_offset = entry_index;
  /* @casm  form=dir-rm */ if (weights[table_offset] != value) goto skip_priority_entry;
  /* @casm branch=near */ goto read_best_tile_score_2;
skip_priority_entry:
  /* @casm branch=near */ goto advance_entry_index_3;
check_chosen_entry:
  if (chosen_entry < 0) { goto advance_unit_index; }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 49;
  table_offset = nation;
  table_offset <<= 6;
  table_offset += chosen_entry;
  table_offset <<= 2;
  if (ai_priority_category_by_offset[(uint16_t)table_offset] == 1) {
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 116;
    goto read_unit_index_18;
  }
  record_offset = nation;
  record_offset <<= 6;
  record_offset += chosen_entry;
  record_offset <<= 2;
  if (ai_priority_category_by_offset[(uint16_t)record_offset] != 7) goto read_unit_index_18;
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 105;
read_unit_index_18:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_order_by_offset[(uint16_t)record_offset] = 11;
  table_offset = nation;
  table_offset <<= 6;
  table_offset += chosen_entry;
  table_offset <<= 2;
  /* @casm loc=al */ uint8_t target_x = ai_priority_x_by_offset[(uint16_t)table_offset];
  ai_unit_goto_x_by_offset[(uint16_t)record_offset] = target_x;
  /* @casm loc=al */ uint8_t target_y = ai_priority_y_by_offset[(uint16_t)table_offset];
  ai_unit_goto_y_by_offset[(uint16_t)record_offset] = target_y;
  if (ai_priority_category_by_offset[(uint16_t)table_offset] == 4) goto advance_unit_index;
  table_offset = chosen_entry;
  /* @casm form=inc */ ++weights[table_offset];
advance_unit_index:
  /* @casm form=inc */ ++unit_index;
/* Assign unit destinations from the completed priority list. */
read_unit_count:
  value = unit_count;
  /* @casm branch=near */ if (unit_index >= value) goto finish_nation_plan;
read_unit_index_19:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm loc=al */ uint8_t owner_1ff4 = ai_unit_owner_by_offset[(uint16_t)record_offset];
  owner_1ff4 &= 15;
  if (owner_1ff4 != (uint8_t)nation) goto advance_unit_index;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 65) goto advance_unit_index;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if ((uint8_t)ai_unit_order_by_offset[(uint16_t)record_offset] < 10) {
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 63;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 0) goto read_unit_index_20;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto read_unit_index_20;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] != 6) goto advance_unit_index;
read_unit_index_20:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 116) goto read_unit_index_21;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] != 105) goto set_best_tile_score_3;
read_unit_index_21:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_sprite_by_offset[(uint16_t)record_offset] = 63;
set_best_tile_score_3:
  best_tile_score = 9999;
  chosen_entry = -1;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]);
  tile_x = value;
  auxiliary = (uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]);
  tile_y = auxiliary;
  table_offset = record_offset;
  value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile(value, auxiliary));
  region_index = value;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] == 1) goto read_nation_8;
  if (ai_unit_type_by_offset[(uint16_t)table_offset] != 4) goto set_entry_index_3;
read_nation_8:
  table_offset = nation;
  table_offset <<= 4;
  record_offset = value;
  value = (uint8_t)(ai_nation_region_owned_units[record_offset + table_offset]);
  foreign_region_units = value;
  if (value >= 3) goto set_entry_index_3;
  /* @casm branch=near */ if (value < 2) goto advance_unit_index;
read_nation_9:
  table_offset = nation;
  table_offset <<= 4;
  /* @casm branch=short */ if (/* @casm form=dir-rm */ ai_nation_relationship_count_by_offset[record_offset + table_offset] != 0) goto set_entry_index_3;
  /* @casm branch=near */ goto advance_unit_index;
set_entry_index_3:
  entry_index = 0;
  /* @casm branch=near */ goto check_entry_index_2;
finish_nation_plan:
  return;
}
/* +0x20C5 */
/* @casm-pad bytes=1 byte=0x90 */
/* --- Unit order assignment and mission planning --- */

/* @casm-func addr=0x20C6 seg=0x0000 size=32 cc=near-callee reg-args=ax,dx,bx save-regs=si label=loc_20C6 */
void assign_unit_order_destination(int16_t unit_index, int16_t sprite, int16_t target_x, int16_t target_y) {
  /* @casm frame=bp-r save=si */
  /* @casm loc=si form=imul */ int16_t unit_offset = unit_index * 28;
  /* @casm loc=dl */ uint8_t sprite_byte = (uint8_t)sprite;
  /* @casm loc=bl */ uint8_t destination_x = (uint8_t)target_x;
  /* @casm loc=al */ uint8_t destination_y;
  ai_unit_sprite_by_offset[(uint16_t)unit_offset] = sprite_byte;
  ai_unit_order_by_offset[(uint16_t)unit_offset] = 11;
  ai_unit_goto_x_by_offset[(uint16_t)unit_offset] = destination_x;
  destination_y = (uint8_t)target_y;
  ai_unit_goto_y_by_offset[(uint16_t)unit_offset] = destination_y;
  return;
}

/* Additional unit-planner field views from shared Unit, UnitTypeProps, */
/* Colony and Tribe layouts. Byte-offset aliases retain the original */
/* scaled register address; selected-record offsets are typed at use sites. */

#ifdef __CASM__
/* @casm-mem addr=0x3154 */
extern uint8_t ai_unit_cargo_hold_0_by_offset[];
#else
#define ai_unit_cargo_hold_0_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x10)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3155 */
extern uint8_t ai_unit_cargo_hold_1_by_offset[];
#else
#define ai_unit_cargo_hold_1_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x11)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3156 */
extern uint8_t ai_unit_cargo_hold_2_by_offset[];
#else
#define ai_unit_cargo_hold_2_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x12)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3158 */
extern uint8_t ai_unit_cargo_hold_4_by_offset[];
#else
#define ai_unit_cargo_hold_4_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x14)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x3159 */
extern uint8_t ai_unit_cargo_hold_5_by_offset[];
#else
#define ai_unit_cargo_hold_5_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x15)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t ai_unit_aux_16_by_offset[];
#else
#define ai_unit_aux_16_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5235 */
extern uint8_t ai_unit_type_props_combat_defense_base_by_offset[];
#else
#define ai_unit_type_props_combat_defense_base_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x5)))
#endif


#ifdef __CASM__
/* @casm-mem addr=0x5D60 */
extern uint8_t ai_colony_nation_by_offset[];
#else
#define ai_colony_nation_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif





#ifdef __CASM__
/* @casm-stub addr=0x7349 seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_colony_tile(int16_t nation, int16_t unit_index);
#else
#define dispatch_score_ai_colony_tile score_ai_colony_tile
#endif

#ifdef __CASM__
/* @casm-stub addr=0x7344 seg=0x0000 cc=far-caller */
extern int16_t dispatch_highest_matching_ai_priority(int16_t nation, int16_t x, int16_t y, int16_t category);
#else
#define dispatch_highest_matching_ai_priority highest_matching_ai_priority
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72EF seg=0x0000 cc=far-caller */
extern void dispatch_clear_nearby_ai_local_entries(int16_t nation, int16_t category, int16_t x, int16_t y, int16_t radius);
#else
#define dispatch_clear_nearby_ai_local_entries clear_nearby_ai_local_entries
#endif

#ifdef __CASM__
/* @casm-stub addr=0x72CC seg=0x0000 cc=far-caller */
extern int16_t dispatch_select_ai_priority_entry(int16_t index);
#else
#define dispatch_select_ai_priority_entry select_ai_priority_entry
#endif
#ifdef __CASM__
/* @casm-stub addr=0x72EA seg=0x0000 cc=far-caller */
extern int16_t dispatch_score_ai_neighbor_tiles(int16_t nation, int16_t x, int16_t y, int16_t flags, int16_t mode);
#else
#define dispatch_score_ai_neighbor_tiles score_ai_neighbor_tiles
#endif
/* @casm-stub addr=0x181F:0x08A8 cc=far-caller */
extern int16_t find_nearest_unit_for_planner(int16_t nation, int16_t unit_index, int16_t x, int16_t y);
/* This caller consumes the original AX result even though the overlay
 * dispatcher is generally declared void. Preserve that observed ABI here. */
/* @casm-stub addr=0x191F:0x0A14 cc=far-caller */
extern int16_t resolve_attack_planner_result(int16_t unit_index, int16_t x, int16_t y, int16_t a, int16_t b);
/* Unit-planner-only DS views. The address is the original instruction
 * displacement; indexed word views use byte offsets, not word indices. */
#ifdef __CASM__
/* @casm-mem addr=0x523D */
extern uint8_t ai_mission_unit_type_flags[];
#else
#define ai_mission_unit_type_flags (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0xD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314F */
extern uint8_t ai_unit_last_contact_direction[];
#else
#define ai_unit_last_contact_direction (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F79 */
extern uint8_t ai_terrain_base_score[];
#else
#define ai_terrain_base_score (((uint8_t *)(void *)(g_dos_ds + 0x2F79)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9FAA */
extern uint8_t ai_mission_coarse_occupancy[];
#else
#define ai_mission_coarse_occupancy (((uint8_t *)(void *)(g_dos_ds + 0x9FAA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5239 */
extern uint8_t ai_unit_construction_hammer_base[];
#else
#define ai_unit_construction_hammer_base (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ai_mission_player_control[];
#else
#define ai_mission_player_control (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern uint8_t ai_mission_region_owned_colonies[];
#else
#define ai_mission_region_owned_colonies (((uint8_t *)(void *)(g_dos_ds + 0x94E6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F77 */
extern uint8_t ai_mission_terrain_defense[];
#else
#define ai_mission_terrain_defense (((uint8_t *)(void *)(g_dos_ds + 0x2F77)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F76 */
extern uint8_t ai_terrain_movement_cost[];
#else
#define ai_terrain_movement_cost (((uint8_t *)(void *)(g_dos_ds + 0x2F76)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3155 */
extern uint8_t ai_mission_cargo_hold_1[];
#else
#define ai_mission_cargo_hold_1 (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x917C */
extern uint8_t ai_nation_rebel_rank[];
#else
#define ai_nation_rebel_rank (((uint8_t *)(void *)(g_dos_ds + 0x917C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5398 */
extern uint16_t ai_human_nation_word;
#else
#define ai_human_nation_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x5398))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern uint16_t ai_nation_name_ids[];
#else
#define ai_nation_name_ids (((uint16_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t ai_unit_loot_type_by_offset[];
#else
#define ai_unit_loot_type_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x538E */
extern uint8_t ai_game_event_flags;
#else
#define ai_game_event_flags ((*(uint8_t *)(void *)(((uint8_t *)(void *)&turn))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0DC */
extern uint16_t ai_candidate_key_words[];
#else
#define ai_candidate_key_words (((uint16_t *)(void *)(g_dos_ds + 0xA0DC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0DE */
extern uint16_t ai_candidate_priority_words[];
#else
#define ai_candidate_priority_words (((uint16_t *)(void *)(g_dos_ds + 0xA0DE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC4 */
extern uint16_t ai_last_cargo_amount;
#else
#define ai_last_cargo_amount ((*(uint16_t *)(void *)&nibble_table_base))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t ai_mission_cargo_prices[];
#else
#define ai_mission_cargo_prices (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x945A */
extern uint8_t ai_nation_europe_land_count[];
#else
#define ai_nation_europe_land_count (((uint8_t *)(void *)(g_dos_ds + 0x945A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9456 */
extern uint8_t ai_mission_transit_ship_count[];
#else
#define ai_mission_transit_ship_count (((uint8_t *)(void *)(g_dos_ds + 0x9456)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53E0 */
extern uint16_t ai_royal_artillery_count;
#else
#define ai_royal_artillery_count ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DC */
extern uint16_t ai_royal_warship_count;
#else
#define ai_royal_warship_count ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DA */
extern uint16_t ai_royal_force_count;
#else
#define ai_royal_force_count ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts)))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DE */
extern uint16_t ai_royal_force_state;
#else
#define ai_royal_force_state ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89C */
extern uint8_t unit_ds_uint8_t_a89c;
#else
#define unit_ds_uint8_t_a89c ((*(uint8_t *)(void *)(g_dos_ds + 0xA89C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95F2 */
extern uint8_t ai_mission_region_flags[];
#else
#define ai_mission_region_flags (((uint8_t *)(void *)(g_dos_ds + 0x95F2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9870 */
extern uint8_t ai_mission_region_posture[];
#else
#define ai_mission_region_posture (((uint8_t *)(void *)(g_dos_ds + 0x9870)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC6 */
extern uint16_t ai_current_colony_index_word;
#else
#define ai_current_colony_index_word ((*(uint16_t *)(void *)&current_colony_flag_id))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1734 */
extern uint16_t unit_ds_uint16_t_1734[];
#else
#define unit_ds_uint16_t_1734 (((uint16_t *)(void *)(g_dos_ds + 0x1734)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9650 */
extern uint16_t ai_unsettled_region_count;
#else
#define ai_unsettled_region_count ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9650))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1740 */
extern uint16_t ai_mission_diplomatic_pause_word;
#else
#define ai_mission_diplomatic_pause_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1740))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x173C */
extern uint16_t ai_mission_invasion_region_mask;
#else
#define ai_mission_invasion_region_mask ((((casm_u_u16 *)(void *)(g_dos_ds + 0x173C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94A6 */
extern uint8_t ai_mission_region_owned_units[];
#else
#define ai_mission_region_owned_units (((uint8_t *)(void *)(g_dos_ds + 0x94A6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x173E */
extern uint16_t ai_mission_settlement_region_mask;
#else
#define ai_mission_settlement_region_mask ((((casm_u_u16 *)(void *)(g_dos_ds + 0x173E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA13C */
extern uint8_t ai_region_mission_counts[];
#else
#define ai_region_mission_counts (((uint8_t *)(void *)(g_dos_ds + 0xA13C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85C8 */
extern uint16_t ai_region_size_words[];
#else
#define ai_region_size_words (((uint16_t *)(void *)(g_dos_ds + 0x85C8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5238 */
extern uint8_t ai_unit_transport_weight[];
#else
#define ai_unit_transport_weight (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9572 */
extern uint8_t ai_region_land_attack[];
#else
#define ai_region_land_attack (((uint8_t *)(void *)(g_dos_ds + 0x9572)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D4C */
extern uint16_t ai_current_tribe_index_word;
#else
#define ai_current_tribe_index_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x8D4C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x945E */
extern uint16_t ai_region_good_tile_counts[];
#else
#define ai_region_good_tile_counts (((uint16_t *)(void *)(g_dos_ds + 0x945E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E98 */
extern uint8_t ai_mission_region_enemy_pressure[];
#else
#define ai_mission_region_enemy_pressure (((uint8_t *)(void *)(g_dos_ds + 0x9E98)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925E */
extern uint8_t ai_nation_ship_flags[];
#else
#define ai_nation_ship_flags (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E52 */
extern uint16_t ai_threat_region_population;
#else
#define ai_threat_region_population ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E52))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89B */
extern uint8_t ai_threat_region_colonies;
#else
#define ai_threat_region_colonies ((*(uint8_t *)(void *)(g_dos_ds + 0xA89B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925C */
extern uint8_t ai_nation_privateer_counts[];
#else
#define ai_nation_privateer_counts (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x10)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x924C */
extern uint8_t ai_nation_unit_type_counts[];
#else
#define ai_nation_unit_type_counts (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9414 */
extern uint8_t ai_mission_ship_capacity[];
#else
#define ai_mission_ship_capacity (((uint8_t *)(void *)(((uint8_t *)(void *)census_colonist_count) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x72F4 seg=0x0000 cc=far-caller */
extern void dispatch_insert_ai_local_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
#else
#define dispatch_insert_ai_local_priority_entry insert_ai_local_priority_entry
#endif
/* The original 0xEE-byte frame has shared scratch slots across planning
 * branches. Frame names describe the observed role, not exclusive lifetimes.
 * Explicit stack
 * snapshots preserve argument evaluation and the shared call tails.
 * Register and branch hints are retained for the original encoding. */
/* @casm-func addr=0x20E6 seg=0x0000 size=14975 cc=far-caller save-regs=di,si locals="int16_t order_choice_flag, int16_t special_sprite_flag, int16_t accumulated_score, int16_t mission_eligible, int16_t terrain_nibble_copy, int16_t adjacent_x, int16_t neighbor_tribe_nation, int16_t tile_score_total, int16_t colony_tile_score, int16_t unit_capability_five, int16_t candidate_x, int16_t adjacent_entity, int16_t candidate_y, int16_t adjacent_y, int16_t adjacent_terrain_score, int16_t difficulty_multiplier, int16_t candidate_selection, int16_t mission_option_flag, int16_t candidate_score, int16_t region_posture, int16_t secondary_colony_index, int16_t own_colony_distance, int16_t neighbor_x, int16_t target_colony_distance, int16_t is_ship, int16_t goods_amount, int16_t candidate_colony_index, int16_t candidate_terrain, int16_t friendly_colony_range, int16_t region_score_word, int16_t neighbor_y, int16_t matching_priority, int16_t selected_cargo_type, int16_t unit_capability_six, int16_t capability_four, int16_t capability_three, int16_t terrain_nibble, int16_t saved_x, int16_t direction_index, int16_t friendly_colony_index, int16_t percent_tier, int16_t route_query_result, int16_t selection_weight, int16_t tile_flag_mask, int16_t tile_entity_index, int16_t saved_y, int16_t other_colony_index, int16_t own_colony_index, int16_t unit_type, int16_t other_priority, int16_t priority_selection_result, int16_t tile_eligible, int16_t base_mission_weight, int16_t adjusted_score_readback, int16_t neighbor_direction, int16_t selected_colony_index, int16_t nearest_colony_range, int16_t next_direction, int16_t mission_ready_flag, int16_t cargo_type, int16_t colony_ship_type, int16_t selection_flag, int16_t saved_cargo_balance, int16_t cargo_balance, int16_t tile_flag_40, int16_t tile_resource_type, int16_t unit_x, int16_t query_output_word, int16_t colony_scan_index, int16_t candidate_found, int16_t terrain_25_or_26, int16_t neighbor_colony, int16_t unit_y, int16_t target_unit_index, int16_t selection_enabled, int16_t previous_table_offset, uint8_t mission_flags[2], int16_t tribe_tile_colony_index, int16_t trade_query_range, int16_t distance_limit, int16_t tier_step_or_weight, int16_t unit_chain_index, int16_t capability_threshold, int16_t terrain_type, int16_t trade_query_result, int16_t mission_scoring_flag, int16_t score_percent, int16_t score_multiplier, int16_t saved_capability_three, int16_t table_index, int16_t result, uint8_t cargo_counts[16], int16_t mission_weight, int16_t cargo_candidate_flag, int16_t saved_selection_flag, int16_t tribe_trade_weight, int16_t remaining_amount, int16_t mission_score, int16_t loot_value, int16_t tribe_state_flag, int16_t target_capability_eleven, int16_t cargo_selection_flag, int16_t mission_category, int16_t target_found, int16_t selected_score, int16_t nearest_colony, int16_t nation, int16_t attack_score, int16_t prior_selection_flag, int16_t local_priority_flag, int16_t table_address, int16_t scan_offset_or_divisor" label=ovl_13_thunk_24F4 */
int16_t plan_ai_unit_turn(int16_t unit_index) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack init=uninit */ int16_t order_choice_flag;
  /* @casm loc=stack init=uninit */ int16_t special_sprite_flag;
  /* @casm loc=stack init=uninit */ int16_t accumulated_score;
  /* @casm loc=stack init=uninit */ int16_t mission_eligible;
  /* @casm loc=stack init=uninit */ int16_t terrain_nibble_copy;
  /* @casm loc=stack init=uninit */ int16_t adjacent_x;
  /* @casm loc=stack init=uninit */ int16_t neighbor_tribe_nation;
  /* @casm loc=stack init=uninit */ int16_t tile_score_total;
  /* @casm loc=stack init=uninit */ int16_t colony_tile_score;
  /* @casm loc=stack init=uninit */ int16_t unit_capability_five;
  /* @casm loc=stack init=uninit */ int16_t candidate_x;
  /* @casm loc=stack init=uninit */ int16_t adjacent_entity;
  /* @casm loc=stack init=uninit */ int16_t candidate_y;
  /* @casm loc=stack init=uninit */ int16_t adjacent_y;
  /* @casm loc=stack init=uninit */ int16_t adjacent_terrain_score;
  /* @casm loc=stack init=uninit */ int16_t difficulty_multiplier;
  /* @casm loc=stack init=uninit */ int16_t candidate_selection;
  /* @casm loc=stack init=uninit */ int16_t mission_option_flag;
  /* @casm loc=stack init=uninit */ int16_t candidate_score;
  /* @casm loc=stack init=uninit */ int16_t region_posture;
  /* @casm loc=stack init=uninit */ int16_t secondary_colony_index;
  /* @casm loc=stack init=uninit */ int16_t own_colony_distance;
  /* @casm loc=stack init=uninit */ int16_t neighbor_x;
  /* @casm loc=stack init=uninit */ int16_t target_colony_distance;
  /* @casm loc=stack init=uninit */ int16_t is_ship;
  /* @casm loc=stack init=uninit */ int16_t goods_amount;
  /* @casm loc=stack init=uninit */ int16_t candidate_colony_index;
  /* @casm loc=stack init=uninit */ int16_t candidate_terrain;
  /* @casm loc=stack init=uninit */ int16_t friendly_colony_range;
  /* @casm loc=stack init=uninit */ int16_t region_score_word;
  /* @casm loc=stack init=uninit */ int16_t neighbor_y;
  /* @casm loc=stack init=uninit */ int16_t matching_priority;
  /* @casm loc=stack init=uninit */ int16_t selected_cargo_type;
  /* @casm loc=stack init=uninit */ int16_t unit_capability_six;
  /* @casm loc=stack init=uninit */ int16_t capability_four;
  /* @casm loc=stack init=uninit */ int16_t capability_three;
  /* @casm loc=stack init=uninit */ int16_t terrain_nibble;
  /* @casm loc=stack init=uninit */ int16_t saved_x;
  /* The original early terrain-search path can read this frame slot
   * before the later direction scan initializes it. Preserve that behavior. */
#ifdef __CASM__
  /* @casm loc=stack init=uninit */ int16_t direction_index;
#else
  int16_t direction_index = 0;
#endif
  /* @casm loc=stack init=uninit */ int16_t friendly_colony_index;
  /* @casm loc=stack init=uninit */ int16_t percent_tier;
  /* @casm loc=stack init=uninit */ int16_t route_query_result;
  /* @casm loc=stack init=uninit */ int16_t selection_weight;
  /* @casm loc=stack init=uninit */ int16_t tile_flag_mask;
  /* @casm loc=stack init=uninit */ int16_t tile_entity_index;
  /* @casm loc=stack init=uninit */ int16_t saved_y;
  /* @casm loc=stack init=uninit */ int16_t other_colony_index;
  /* @casm loc=stack init=uninit */ int16_t own_colony_index;
  /* @casm loc=stack init=uninit */ int16_t unit_type;
  /* @casm loc=stack init=uninit */ int16_t other_priority;
  /* @casm loc=stack init=uninit */ int16_t priority_selection_result;
  /* @casm loc=stack init=uninit */ int16_t tile_eligible;
  /* @casm loc=stack init=uninit */ int16_t base_mission_weight;
  /* @casm loc=stack init=uninit */ int16_t adjusted_score_readback;
  /* @casm loc=stack init=uninit */ int16_t neighbor_direction;
  /* @casm loc=stack init=uninit */ int16_t selected_colony_index;
  /* @casm loc=stack init=uninit */ int16_t nearest_colony_range;
  /* @casm loc=stack init=uninit */ int16_t next_direction;
  /* @casm loc=stack init=uninit */ int16_t mission_ready_flag;
  /* @casm loc=stack init=uninit */ int16_t cargo_type;
  /* @casm loc=stack init=uninit */ int16_t colony_ship_type;
  /* @casm loc=stack init=uninit */ int16_t selection_flag;
  /* @casm loc=stack init=uninit */ int16_t saved_cargo_balance;
  /* @casm loc=stack init=uninit */ int16_t cargo_balance;
  /* @casm loc=stack init=uninit */ int16_t tile_flag_40;
  /* @casm loc=stack init=uninit */ int16_t tile_resource_type;
  /* @casm loc=stack init=uninit */ int16_t unit_x;
  /* @casm loc=stack init=uninit */ int16_t query_output_word;
  /* @casm loc=stack init=uninit */ int16_t colony_scan_index;
  /* @casm loc=stack init=uninit */ int16_t candidate_found;
  /* @casm loc=stack init=uninit */ int16_t terrain_25_or_26;
  /* @casm loc=stack init=uninit */ int16_t neighbor_colony;
  /* @casm loc=stack init=uninit */ int16_t unit_y;
  /* @casm loc=stack init=uninit */ int16_t target_unit_index;
  /* @casm loc=stack init=uninit */ int16_t selection_enabled;
  /* @casm loc=stack init=uninit */ int16_t previous_table_offset;
  /* @casm loc=stack init=uninit */ uint8_t mission_flags[2];
  /* @casm loc=stack init=uninit */ int16_t tribe_tile_colony_index;
  /* @casm loc=stack init=uninit */ int16_t trade_query_range;
  /* @casm loc=stack init=uninit */ int16_t distance_limit;
  /* @casm loc=stack init=uninit */ int16_t tier_step_or_weight;
  /* @casm loc=stack init=uninit */ int16_t unit_chain_index;
  /* @casm loc=stack init=uninit */ int16_t capability_threshold;
  /* @casm loc=stack init=uninit */ int16_t terrain_type;
  /* @casm loc=stack init=uninit */ int16_t trade_query_result;
  /* @casm loc=stack init=uninit */ int16_t mission_scoring_flag;
  /* @casm loc=stack init=uninit */ int16_t score_percent;
  /* @casm loc=stack init=uninit */ int16_t score_multiplier;
  /* @casm loc=stack init=uninit */ int16_t saved_capability_three;
  /* @casm loc=stack init=uninit */ int16_t table_index;
  /* @casm loc=stack init=uninit */ int16_t result;
  /* @casm loc=stack init=uninit */ uint8_t cargo_counts[16];
  /* @casm loc=stack init=uninit */ int16_t mission_weight;
  /* @casm loc=stack init=uninit */ int16_t cargo_candidate_flag;
  /* @casm loc=stack init=uninit */ int16_t saved_selection_flag;
  /* @casm loc=stack init=uninit */ int16_t tribe_trade_weight;
  /* @casm loc=stack init=uninit */ int16_t remaining_amount;
  /* @casm loc=stack init=uninit */ int16_t mission_score;
  /* @casm loc=stack init=uninit */ int16_t loot_value;
  /* @casm loc=stack init=uninit */ int16_t tribe_state_flag;
  /* @casm loc=stack init=uninit */ int16_t target_capability_eleven;
  /* @casm loc=stack init=uninit */ int16_t cargo_selection_flag;
  /* @casm loc=stack init=uninit */ int16_t mission_category;
  /* @casm loc=stack init=uninit */ int16_t target_found;
  /* @casm loc=stack init=uninit */ int16_t selected_score;
  /* @casm loc=stack init=uninit */ int16_t nearest_colony;
  /* @casm loc=stack init=uninit */ int16_t nation;
  /* @casm loc=stack init=uninit */ int16_t attack_score;
  /* @casm loc=stack init=uninit */ int16_t prior_selection_flag;
  /* @casm loc=stack init=uninit */ int16_t local_priority_flag;
  /* @casm loc=stack init=uninit */ int16_t table_address;
  /* @casm loc=stack init=uninit */ int16_t scan_offset_or_divisor;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t auxiliary;
  /* @casm loc=dx init=uninit */ int16_t secondary;
  /* @casm loc=si init=uninit */ int16_t table_offset;
  /* @casm loc=di init=uninit */ int16_t destination_offset;
    result = 1;
    /* @casm form=sub-zero */ value = 0;
    candidate_found = value;
    tile_score_total = value;
    mission_scoring_flag = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = /* @casm form=imm16 */ ((uint8_t)(ai_unit_owner_by_offset[(uint16_t)record_offset]) & 15);
    nation = value;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 0) goto read_unit_position;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto read_unit_position;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 6) goto read_unit_position;
    /* @casm branch=near */ if ((uint8_t)ai_unit_order_by_offset[(uint16_t)record_offset] < 10) goto finalize_order;
  read_unit_position:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]);
    unit_x = value;
    auxiliary = (uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]);
    unit_y = auxiliary;
    next_direction = 8;
    secondary = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    unit_type = secondary;
    dos_stack_push16(auxiliary);
    dos_stack_push16(value);
    table_offset = record_offset;
    int16_t bounds_x = (int16_t)dos_stack_pop16();
    int16_t bounds_y = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x, bounds_y));
    if (/* @casm form=or */ value == 0) {
      ai_unit_sprite_by_offset[(uint16_t)table_offset] = 64;
      /* @casm branch=near pad=nop */ goto finalize_order;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 116) goto set_sprite_flag;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] != 105) goto clear_sprite_flag;
  set_sprite_flag:
    special_sprite_flag = 1;
    /* @casm pad=nop */ goto query_nearby_entities;
  clear_sprite_flag:
    special_sprite_flag = 0;
  query_nearby_entities:
    value = check_entity_at_or_adjacent(unit_x, unit_y, nation);
    adjacent_entity = value;
    value = find_nearest_colony(unit_x, unit_y, -1, -1);
    nearest_colony = value;
    value = nearest_colony_distance;
    nearest_colony_range = value;
    record_offset = selected_colony_offset;
    value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    selected_colony_index = value;
    value = find_nearest_colony(unit_x, unit_y, nation, -1);
    own_colony_index = value;
    value = nearest_colony_distance;
    own_colony_distance = value;
    if (own_colony_index >= 0) {
      record_offset = selected_colony_offset;
      value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
      secondary_colony_index = value;
      /* @casm pad=nop */ goto assign_related_2;
    }
    secondary_colony_index = -2;
  assign_related_2:
    value = assign_related(unit_x, unit_y, -1, -1);
    trade_query_result = value;
    value = nearest_colony_distance;
    trade_query_range = value;
    record_offset = selected_tribe_offset;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    int16_t lookup_x = (int16_t)dos_stack_pop16();
    int16_t lookup_y = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x, lookup_y));
    tribe_tile_colony_index = value;
    value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, nation));
    value = (/* @casm order=rtl */ get_percent_tier(value));
    percent_tier = value;
    table_offset = nation;
    table_offset <<= 1;
    record_offset = selected_tribe_offset;
    value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0xA));
    region_score_word = value;
    value = (/* @casm order=rtl */ find_nearest_colony(unit_x, unit_y, nation, -2));
    friendly_colony_index = value;
    value = nearest_colony_distance;
    friendly_colony_range = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto mark_land_unit;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto mark_land_unit;
    is_ship = 1;
    /* @casm pad=nop */ goto read_terrain;
  mark_land_unit:
    is_ship = 0;
  read_terrain:
    value = (/* @casm order=rtl */ get_terrain_type_ex(unit_x, unit_y));
    terrain_type = value;
    if (value == 25) goto mark_special_terrain;
    if (value != 26) goto clear_special_terrain;
  mark_special_terrain:
    terrain_25_or_26 = 1;
    /* @casm pad=nop */ goto read_tile_flags;
  clear_special_terrain:
    terrain_25_or_26 = 0;
  read_tile_flags:
    value = (/* @casm order=rtl */ screen_read_a(unit_x, unit_y));
    value &= 64;
    tile_flag_40 = value;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_b(unit_x, unit_y)))) & 10);
    tile_flag_mask = value;
    value = (/* @casm order=rtl */ find_colony_at_tile(unit_x, unit_y));
    candidate_colony_index = value;
    if (/* @casm form=or */ value >= 0) {
      table_offset = value;
      record_offset = nation;
      record_offset <<= 4;
      value = (uint8_t)((ai_mission_region_posture[record_offset + table_offset]));
      region_posture = value;
      goto get_tile_resource_type_2;
    }
    region_posture = 5;
  get_tile_resource_type_2:
    value = (/* @casm order=rtl */ get_tile_resource_type(unit_x, unit_y));
    tile_resource_type = value;
    value = (/* @casm order=rtl */ dispatch_score_ai_colony_tile(nation, unit_index));
    colony_tile_score = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 2) goto set_tile_eligible;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto set_tile_eligible_2;
  set_tile_eligible:
    tile_eligible = 1;
    /* @casm pad=nop */ goto read_unit_index;
  set_tile_eligible_2:
    tile_eligible = 0;
  read_unit_index:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_profession_by_offset[(uint16_t)record_offset] == 27) {
      tile_eligible = 0;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 1) goto read_unit_index_2;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 4) goto read_unit_index_4;
  read_unit_index_2:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 0) {
      tile_eligible = 1;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 11) goto score_ai_nation_relationship;
    value = (uint8_t)(ai_unit_goto_y_by_offset[(uint16_t)record_offset]);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)(ai_unit_goto_x_by_offset[(uint16_t)record_offset]));
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    int16_t distance_x1 = (int16_t)dos_stack_pop16();
    int16_t distance_y1 = (int16_t)dos_stack_pop16();
    int16_t distance_x2 = (int16_t)dos_stack_pop16();
    int16_t distance_y2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1, distance_y1, distance_x2, distance_y2));
    if (value <= 12) goto score_ai_nation_relationship;
    tile_eligible = 1;
  score_ai_nation_relationship:
    value = (/* @casm order=rtl */ dispatch_score_ai_nation_relationship(nation, candidate_colony_index));
    if (value > 2) {
      tile_eligible = 1;
    }
    value = (/* @casm order=rtl */ dispatch_evaluate_ai_tile(unit_x, unit_y, nation, 0));
    if (/* @casm form=or */ value >= 0) {
      tile_eligible = 0;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_profession_by_offset[(uint16_t)record_offset] == 21) {
      tile_eligible = 0;
    }
    record_offset = nation;
    record_offset <<= 4;
    record_offset += candidate_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset])) != 0) goto read_unit_index_3;
    if ((uint8_t)((ai_region_land_attack[record_offset])) >= 8) goto read_unit_index_3;
    tile_eligible = 1;
  read_unit_index_3:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 4) goto read_unit_index_4;
    record_offset = candidate_colony_index;
    if (((uint8_t)((ai_mission_region_flags[record_offset])) & 4) == 0) goto read_unit_index_4;
    tile_eligible = 0;
  read_unit_index_4:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 5) goto check_is_ship;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 50) {
      tile_eligible = 1;
    }
    if (region_posture == 0) {
      tile_eligible = 0;
    }
    table_offset = nation;
    table_offset <<= 4;
    record_offset = candidate_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) != 0) goto check_own_colony_distance;
    value = turn;
    auxiliary = 15;
    secondary = value % auxiliary;
    if (/* @casm form=or */ secondary != 0) goto check_own_colony_distance;
    tile_eligible = 1;
  check_own_colony_distance:
    if (own_colony_distance <= 12) goto evaluate_ai_tile;
    if (nearest_colony_range <= 2) goto evaluate_ai_tile;
    tile_eligible = 1;
  evaluate_ai_tile:
    value = (/* @casm order=rtl */ dispatch_evaluate_ai_tile(unit_x, unit_y, nation, 0));
    if (/* @casm form=or */ value >= 0) goto set_tile_eligible_3;
    if ((int16_t)(year) <= 1650) goto check_is_ship;
  set_tile_eligible_3:
    tile_eligible = 0;
  check_is_ship:
    if (is_ship != 0) goto check_tile_eligible;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto check_tile_eligible;
    record_offset = value;
    if ((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset] >= 0) goto check_tile_eligible;
    if (own_colony_distance > 8) goto check_tile_eligible;
    value = candidate_colony_index;
    if (secondary_colony_index != value) goto check_tile_eligible;
    /* @casm loc=al */ uint8_t byte_355 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    ai_unit_colony_id_by_offset[(uint16_t)record_offset] = byte_355;
  check_tile_eligible:
    if (tile_eligible == 0) goto set_tile_eligible_4;
    if (colony_tile_score == 0) goto set_tile_eligible_4;
    tile_eligible = 1;
    /* @casm pad=nop2 */ goto read_unit_index_5;
  set_tile_eligible_4:
    tile_eligible = 0;
  read_unit_index_5:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto check_tile_eligible_2;
    if (own_colony_distance != 0) goto check_tile_eligible_2;
    (/* @casm order=rtl */ select_colony(own_colony_index));
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 16) == 0) goto check_tile_eligible_2;
    tile_eligible = 0;
  check_tile_eligible_2:
    if (tile_eligible == 0) goto check_game_options_low_byte;
    if (candidate_colony_index < 0) goto check_game_options_low_byte;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = -((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 1);
    value += 3;
    record_offset = candidate_colony_index;
    /* @casm form=inc */ ++(ai_region_mission_counts[record_offset]);
    auxiliary = (uint8_t)((ai_region_mission_counts[record_offset]));
    if (value >= auxiliary) goto check_game_options_low_byte;
    tile_eligible = 0;
  check_game_options_low_byte:
    if ((game_options_low_byte & 1) != 0) {
      tile_eligible = 0;
    }
    cargo_candidate_flag = 1;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 18) {
      cargo_candidate_flag = 0;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 17) goto read_unit_index_6;
    table_offset = nation;
    value = (uint8_t)((ai_mission_ship_capacity[table_offset]));
    auxiliary = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    destination_offset = auxiliary;
    /* @casm form=imul */ record_offset = table_offset * 19;
    auxiliary = (uint8_t)((uint8_t)((ai_nation_unit_type_counts[record_offset + destination_offset])));
    secondary = auxiliary;
    auxiliary <<= 1;
    auxiliary += secondary;
    value -= auxiliary;
    auxiliary = (uint8_t)((ai_nation_privateer_counts[record_offset]));
    value -= auxiliary;
    table_index = value;
    if (value >= 4) {
      cargo_candidate_flag = 0;
    }
    value = (/* @casm order=rtl */ find_adjacent_colony_owner(unit_x, unit_y, table_offset));
    if (/* @casm form=or */ value == 0) goto read_unit_index_6;
    cargo_candidate_flag = 0;
  read_unit_index_6:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 16) goto read_cargo_candidate_flag;
    if ((ai_threat_region_colonies) > 0x1) goto set_cargo_candidate_flag;
    if ((int16_t)((ai_threat_region_population)) <= (int16_t)(0x6)) goto set_cargo_candidate_flag_2;
  set_cargo_candidate_flag:
    cargo_candidate_flag = 1;
    goto read_cargo_candidate_flag;
  set_cargo_candidate_flag_2:
    cargo_candidate_flag = 0;
  read_cargo_candidate_flag:
    value = cargo_candidate_flag;
    cargo_selection_flag = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 18) goto check_mission_scoring_flag;
    if (((uint8_t)unit_index & 1) == 0) {
      /* @casm form=imul */ record_offset = nation * 19;
      if ((uint8_t)((ai_nation_ship_flags[record_offset])) != 1) goto check_mission_scoring_flag;
    }
    cargo_selection_flag = 1;
  check_mission_scoring_flag:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5954, 0, 0, 0));
    }
    /* @casm branch=near */ if (is_ship != 0) goto check_mission_scoring_flag_2;
  read_unit_index_7:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    /* @casm loc=bl */ uint8_t type_bl_441 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    /* @casm loc=cl form=wide-copy */ uint8_t type_copy_441 = type_bl_441;
    record_offset = type_bl_441;
    secondary = record_offset;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto check_mission_scoring_flag_2;
  check_type_copy_441:
    /* @casm branch=near */ if (type_copy_441 == 4) goto check_mission_scoring_flag_2;
  check_type_copy_441_2:
    /* @casm branch=near */ if (type_copy_441 == 8) goto check_mission_scoring_flag_2;
  check_own_colony_distance_2:
    /* @casm branch=near */ if (own_colony_distance != 0) goto check_mission_scoring_flag_2;
  select_colony_2:
    dos_stack_push16(own_colony_index);
    table_offset = value;
    int16_t colony_to_select = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ select_colony(colony_to_select));
    record_offset = selected_colony_offset;
    if ((int8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8E))) > 0) goto set_selection_weight;
    /* @casm branch=near */ if (ai_unit_sprite_by_offset[(uint16_t)table_offset] != 65) goto check_mission_scoring_flag_2;
  set_selection_weight:
    selection_weight = 0;
    value = unit_index;
    unit_chain_index = value;
    value = (find_unit_list_tail(value));
    goto set_unit_index;
  read_type_bl_473:
    /* @casm form=imul */ record_offset = value * 28;
    /* @casm loc=bl */ uint8_t type_bl_473 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    /* @casm loc=al form=wide-copy */ uint8_t type_copy_473 = type_bl_473;
    record_offset = type_bl_473;
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto read_unit_index_9;
    if (type_copy_473 < 13) goto read_unit_index_8;
    if (type_copy_473 <= 18) goto read_unit_index_9;
  read_unit_index_8:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 4) goto read_unit_index_9;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 8) goto read_unit_index_9;
    /* @casm form=inc */ ++selection_weight;
  read_unit_index_9:
    value = unit_index;
    value = (get_unit_next_link(value));
  set_unit_index:
    unit_index = value;
    if (/* @casm form=or */ value >= 0) goto read_type_bl_473;
    value = unit_chain_index;
    unit_index = value;
    /* @casm form=imul */ record_offset = value * 28;
    /* @casm branch=near */ if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 65) goto apply_selected_mission;
  check_selection_weight:
    /* @casm branch=near */ if (selection_weight <= 1) goto read_selected_colony_offset_10;
  set_candidate_found:
    candidate_found = 1;
    /* @casm branch=near */ goto check_mission_scoring_flag_26;
  check_mission_scoring_flag_2:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5958, 0, 0, 0));
    }
    if (region_posture != 0) goto check_mission_scoring_flag_3;
    if (special_sprite_flag != 0) goto check_mission_scoring_flag_3;
    if (is_ship != 0) goto check_mission_scoring_flag_3;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 2) {
      record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
      value = record_offset;
      record_offset <<= 1;
      record_offset += value;
      record_offset <<= 1;
      record_offset += value;
      record_offset <<= 1;
      if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto check_mission_scoring_flag_3;
    }
    value = candidate_colony_index;
    if (secondary_colony_index != value) goto check_mission_scoring_flag_3;
    if (own_colony_distance == 0) goto read_unit_index_10;
    (/* @casm order=rtl */ select_colony(own_colony_index));
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 86;
  assign_unit_order_destination_2: ;
    int16_t destination_y = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ assign_unit_order_destination(value, secondary, record_offset, destination_y));
    /* @casm branch=near pad=nop */ goto finalize_order;
  read_unit_index_10:
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 86;
    /* @casm branch=near */ goto apply_selected_mission;
  check_mission_scoring_flag_3:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5962, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 5) goto check_mission_scoring_flag_4;
    if (trade_query_range != 1) goto check_mission_scoring_flag_4;
    table_offset = selected_tribe_offset;
    if (((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(table_offset))))->state & 8) != 0) goto check_mission_scoring_flag_4;
    if (percent_tier >= 25) goto check_mission_scoring_flag_4;
    if (region_score_word != 0) goto check_mission_scoring_flag_4;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(table_offset))))->x);
    value -= unit_x;
    secondary = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(table_offset))))->y);
    secondary -= unit_y;
    table_offset = record_offset;
    value = ovl_19_thunk_259C__far_1A1F_059C(value, secondary);
    next_direction = value;
    ai_unit_sprite_by_offset[(uint16_t)table_offset] = 76;
    /* @casm branch=near pad=nop */ goto read_unit_index_54;
  check_mission_scoring_flag_4:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5966, 0, 0, 0));
    }
    value = (/* @casm order=rtl */ colony_owner_is_alive(unit_index));
    if (/* @casm form=or */ value == 0) goto highest_matching_ai_priority;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    /* @casm loc=bl */ uint8_t type_bl_569 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    /* @casm loc=cl form=wide-copy */ uint8_t type_copy_569 = type_bl_569;
    record_offset = type_bl_569;
    secondary = record_offset;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] > 1) goto highest_matching_ai_priority;
    if (type_copy_569 == 5) goto highest_matching_ai_priority;
    if (type_copy_569 == 3) goto highest_matching_ai_priority;
    record_offset = value;
    if (ai_unit_profession_by_offset[(uint16_t)record_offset] == 28) goto check_trade_query_range;
    if (ai_unit_profession_by_offset[(uint16_t)record_offset] != 25) goto highest_matching_ai_priority;
  check_trade_query_range:
    if (trade_query_range != 1) goto highest_matching_ai_priority;
    record_offset = selected_tribe_offset;
    if (((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->state & 2) != 0) goto highest_matching_ai_priority;
    if (percent_tier >= 25) goto highest_matching_ai_priority;
    if (region_score_word >= 64) goto highest_matching_ai_priority;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value -= unit_x;
    secondary = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    secondary -= unit_y;
    value = ovl_19_thunk_259C__far_1A1F_059C(value, secondary);
    next_direction = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 76;
    /* @casm branch=near pad=nop2 */ goto read_unit_index_54;
  highest_matching_ai_priority:
    value = (/* @casm order=rtl */ dispatch_highest_matching_ai_priority(nation, unit_x, unit_y, 6));
    matching_priority = value;
    if (tile_eligible == 0) goto check_mission_scoring_flag_5;
    (/* @casm order=rtl */ dispatch_clear_nearby_ai_local_entries(nation, 6, unit_x, unit_y, 0));
  check_mission_scoring_flag_5:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5970, 0, 0, 0));
    }
    if (tile_eligible == 0) goto check_tile_eligible_3;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_cargo_hold_1_by_offset[(uint16_t)record_offset] != 0) {
      /* @casm form=dec */ --ai_unit_cargo_hold_1_by_offset[(uint16_t)record_offset];
      /* @casm branch=near pad=nop */ goto check_mission_scoring_flag_6;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_cargo_hold_2_by_offset[(uint16_t)record_offset] = 255;
    if (colony_tile_score == 0) goto read_candidate_colony_index;
    if ((uint8_t)ai_unit_cargo_hold_0_by_offset[(uint16_t)record_offset] >= 127) goto read_candidate_colony_index;
    /* @casm form=inc */ ++ai_unit_cargo_hold_0_by_offset[(uint16_t)record_offset];
  read_candidate_colony_index:
    record_offset = candidate_colony_index;
    value = (uint8_t)((ai_mission_region_enemy_pressure[record_offset]));
    value <<= 3;
    /* @casm form=imul */ record_offset = unit_index * 28;
    auxiliary = (uint8_t)(ai_unit_cargo_hold_0_by_offset[(uint16_t)record_offset]);
    value += auxiliary;
    tile_score_total = value;
  check_tile_eligible_3:
    /* @casm branch=near */ if (tile_eligible == 0) goto check_mission_scoring_flag_6;
  set_next_direction:
    next_direction = 8;
    selected_score = -999;
    terrain_nibble_copy = 0;
    mission_category = 3;
    record_offset = candidate_colony_index;
#ifdef __CASM__
    record_offset <<= 1;
#else
    record_offset = (int16_t)((uint16_t)record_offset << 1);
#endif
    if ((int16_t)((*(uint16_t *)((uint8_t *)ai_region_good_tile_counts + record_offset))) <= 8) {
      mission_category = 0;
      goto set_mission_weight;
    }
    record_offset = candidate_colony_index;
#ifdef __CASM__
    record_offset <<= 1;
#else
    record_offset = (int16_t)((uint16_t)record_offset << 1);
#endif
    if ((int16_t)((*(uint16_t *)((uint8_t *)ai_region_good_tile_counts + record_offset))) <= 24) {
      mission_category = 1;
      goto set_mission_weight;
    }
    record_offset = candidate_colony_index;
#ifdef __CASM__
    record_offset <<= 1;
#else
    record_offset = (int16_t)((uint16_t)record_offset << 1);
#endif
    if ((int16_t)((*(uint16_t *)((uint8_t *)ai_region_good_tile_counts + record_offset))) > 48) goto set_mission_weight;
    mission_category = 2;
  set_mission_weight:
    mission_weight = 3;
    if (tile_score_total >= 32) {
      mission_weight = 2;
    }
    if (tile_score_total >= 64) {
      mission_weight = 1;
    }
    value = unit_y;
    value -= mission_weight;
    candidate_y = value;
    /* @casm branch=near */ goto read_unit_y;
  find_nearest_colony_2:
    value = (/* @casm order=rtl */ find_nearest_colony(candidate_x, candidate_y, -1, candidate_colony_index));
    if ((int16_t)(current_colony_flag_id) >= 0) goto check_nearest_colony_distance;
    /* @casm branch=near */ goto select_colony_3;
  check_nearest_colony_distance:
    /* @casm branch=near */ if (nearest_colony_distance > 1) goto read_selected_colony_offset;
  advance_candidate_x:
    /* @casm form=inc */ ++candidate_x;
  read_unit_x:
    value = unit_x;
    value += mission_weight;
    /* @casm branch=near */ if (value < candidate_x) goto advance_candidate_y;
  check_bounds_2d_2:
    value = (/* @casm order=rtl */ check_bounds_2d(candidate_x, candidate_y));
    if (/* @casm form=or */ value == 0) goto advance_candidate_x;
    value = (/* @casm order=rtl */ check_tile_has_tribe(candidate_x, candidate_y));
    tile_entity_index = value;
    if (/* @casm form=or */ value < 0) goto find_colony_at_tile_2;
    if (value != nation) goto advance_candidate_x;
  find_colony_at_tile_2:
    value = (/* @casm order=rtl */ find_colony_at_tile(candidate_x, candidate_y));
    if (value != candidate_colony_index) goto advance_candidate_x;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_d(candidate_x, candidate_y)))) & 15);
    terrain_nibble = value;
    value <<= 2;
    candidate_score = value;
    if (candidate_x != 0) goto get_terrain_type_ex_2;
    if (candidate_y != 0) goto get_terrain_type_ex_2;
    value += 16;
    candidate_score = value;
  get_terrain_type_ex_2:
    value = (/* @casm order=rtl */ get_terrain_type_ex(candidate_x, candidate_y));
    /* @casm branch=near */ if (value == 27) goto advance_candidate_x;
  find_best_adjacent_terrain_2:
    value = (/* @casm order=rtl */ find_best_adjacent_terrain(candidate_x, candidate_y));
    adjacent_terrain_score = value;
    if (/* @casm form=or */ value == 0) goto check_adjacent_terrain_score;
    /* @casm loc=al */ uint8_t byte_700 = (uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(best_adjacent_x, best_adjacent_y))));
    /* @casm form=dec */ --byte_700;
    /* @casm flags=reuse */ if (byte_700 == 0) goto check_adjacent_terrain_score;
    adjacent_terrain_score = 0;
  check_adjacent_terrain_score:
    /* @casm branch=near */ if (adjacent_terrain_score != 0) goto find_nearest_colony_2;
  set_terrain_nibble:
    terrain_nibble = 0;
    /* @casm branch=near */ if (direction_index != 8) goto advance_candidate_x;
  set_candidate_score:
    candidate_score = 0;
    /* @casm branch=near pad=nop */ goto advance_candidate_x;
  read_selected_colony_offset: ;
    /* @casm loc=al */ uint8_t byte_714 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    record_offset = selected_colony_offset;
    if (!(/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation == byte_714)) {
      if (nearest_colony_distance == 2) {
        candidate_score -= 20;
      }
      distance_limit = 7;
      table_offset = nation;
      table_offset <<= 4;
      record_offset = candidate_colony_index;
      if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) < 1) {
        distance_limit = 5;
      }
      value = nearest_colony_distance;
      target_colony_distance = value;
      if (value >= distance_limit) goto select_colony_3;
      auxiliary = distance_limit;
      auxiliary -= value;
      value -= distance_limit;
      /* @casm pad=nop */ goto adjust_candidate_score;
    }
    /* @casm branch=near */ if (nearest_colony_distance == 2) goto advance_candidate_x;
  set_distance_limit:
    distance_limit = 9;
    value = nearest_colony_distance;
    target_colony_distance = value;
    if (value >= 9) goto select_colony_3;
    auxiliary = value;
    auxiliary -= 9;
    value -= 9;
    value = -value;
  adjust_candidate_score:
    { /* @casm wide=dx:ax */ int32_t product = (int32_t)value * auxiliary; value = (int16_t)product; secondary = (int16_t)(product >> 16); }
    candidate_score += value;
  select_colony_3:
    (/* @casm order=rtl */ select_colony(nearest_colony));
    mission_eligible = 1;
    value = unit_index;
    unit_chain_index = value;
    neighbor_direction = 0;
    /* @casm pad=nop */ goto check_mission_eligible;
  advance_neighbor_direction:
    /* @casm form=inc */ ++neighbor_direction;
  check_mission_eligible:
    if (mission_eligible == 0) goto read_unit_chain_index;
    if (neighbor_direction >= 9) goto read_unit_chain_index;
    record_offset = neighbor_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += candidate_y;
    adjacent_y = value;
    secondary = value;
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += candidate_x;
    adjacent_x = value;
    value = find_or_report_unit_at_tile(value, secondary);
  set_unit_index_2:
    unit_index = value;
    if (/* @casm form=or */ value < 0) goto advance_neighbor_direction;
    /* @casm form=imul */ record_offset = value * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 7) goto get_unit_next_link_2;
    if (unit_chain_index == value) goto get_unit_next_link_2;
    mission_eligible = 0;
  get_unit_next_link_2:
    value = (get_unit_next_link(value));
    goto set_unit_index_2;
  read_unit_chain_index:
    value = unit_chain_index;
    unit_index = value;
    /* @casm branch=near */ if (mission_eligible == 0) goto advance_candidate_x;
  assign_related_3:
    value = (/* @casm order=rtl */ assign_related(candidate_x, candidate_y, -1, -1));
    if ((int16_t)(ai_current_tribe_index_word) >= 0) goto read_selected_tribe_offset;
    /* @casm branch=near */ goto read_set_colony_by_route;
  read_selected_tribe_offset:
    record_offset = selected_tribe_offset;
    value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    other_colony_index = value;
    value = nearest_colony_distance;
    target_colony_distance = value;
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) == 0) {
      /* @casm form=inc */ ++value;
      target_colony_distance = value;
    }
    /* @casm branch=near */ if (target_colony_distance >= 6) goto read_set_colony_by_route;
  get_2d_table_word_2:
    value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, nation));
    value = (/* @casm order=rtl */ get_percent_tier(value));
    record_offset = current_colony_row_ptr;
    /* @casm form=sub-zero */ auxiliary = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 2));
    auxiliary += value;
    auxiliary += 3;
    auxiliary <<= 1;
    base_mission_weight = auxiliary;
    value = candidate_colony_index;
    if (other_colony_index != value) {
      base_mission_weight >>= 1;
    }
    value = base_mission_weight;
    value >>= 1;
    mission_score = value;
    if (target_colony_distance <= 4) {
      value += base_mission_weight;
      mission_score = value;
    }
    if (target_colony_distance <= 3) {
      value = base_mission_weight;
      value <<= 1;
      mission_score += value;
    }
    if (target_colony_distance <= 2) {
      value = base_mission_weight;
      value <<= 2;
      mission_score += value;
    }
    if (target_colony_distance <= 1) {
      value = base_mission_weight;
      value <<= 3;
      mission_score += value;
    }
    record_offset = selected_tribe_offset;
    if (((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->state & 4) != 0) {
      mission_score <<= 1;
    }
    if (nation == 1) {
      mission_score >>= 1;
    }
    value = (/* @casm order=rtl */ get_nation_bit_flag(nation, 16));
    if (/* @casm form=or */ value != 0) {
      mission_score >>= 1;
    }
    if (nation == 2) {
      mission_score >>= 2;
    }
    if (tile_score_total > 40) {
      mission_score >>= 1;
    }
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    value = (uint8_t)((ai_region_land_attack[record_offset + table_offset]));
    mission_score -= value;
    value = mission_score;
    if (/* @casm form=or */ value < 0) {
      /* @casm form=sub-zero */ value = 0;
    }
    mission_score = value;
    candidate_score -= value;
  read_set_colony_by_route:
    value = (/* @casm order=rtl */ set_colony_by_route(trade_query_result));
    if (tile_eligible == 0) goto read_selected_score;
    if (terrain_nibble < 4) goto read_selected_score;
    table_offset = nation;
    table_offset <<= 4;
    record_offset = candidate_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) == 0) {
      value = candidate_score;
      value >>= 1;
      candidate_score += value;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 0) {
#ifdef __CASM__
      candidate_score <<= 1;
#else
      candidate_score = (int16_t)((uint16_t)candidate_score << 1);
#endif
    }
    /* @casm loc=cl */ uint8_t byte_880 = (uint8_t)((uint8_t)((uint8_t)(mission_category)));
    value = tile_score_total;
    value >>= byte_880;
    candidate_score += value;
    if (matching_priority == 0) goto read_selected_score;
    candidate_score += 16;
  read_selected_score:
    value = selected_score;
    /* @casm branch=near */ if (candidate_score < value) goto advance_candidate_x;
  read_candidate_score:
    value = candidate_score;
    selected_score = value;
    value = terrain_nibble;
    terrain_nibble_copy = value;
    value = candidate_x;
    saved_x = value;
    value = candidate_y;
    saved_y = value;
    /* @casm branch=near pad=nop */ goto advance_candidate_x;
  advance_candidate_y:
    /* @casm form=inc */ ++candidate_y;
  read_unit_y:
    value = unit_y;
    value += mission_weight;
    if (value >= candidate_y) {
      value = unit_x;
      value -= mission_weight;
      candidate_x = value;
      /* @casm branch=near */ goto read_unit_x;
    }
    if (terrain_nibble_copy <= 0) goto check_mission_scoring_flag_6;
    if (tile_eligible == 0) goto read_next_direction;
    value = unit_x;
    if (saved_x != value) goto read_unit_index_11;
    value = unit_y;
    /* @casm branch=short */ if (saved_y != value) goto read_unit_index_11;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 7;
    /* @casm branch=near */ goto finalize_order;
  read_unit_index_11:
    dos_stack_push16(saved_y);
    value = unit_index;
    secondary = 50;
  read_saved_x:
    record_offset = saved_x;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  read_next_direction:
    dos_stack_push16(2);
    dos_stack_push16(6);
    record_offset = next_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += unit_y;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += unit_x;
    dos_stack_push16(value);
    dos_stack_push16(nation);
    int16_t local_priority_nation = (int16_t)dos_stack_pop16();
    int16_t local_priority_x = (int16_t)dos_stack_pop16();
    int16_t local_priority_y = (int16_t)dos_stack_pop16();
    int16_t local_priority_category = (int16_t)dos_stack_pop16();
    int16_t local_priority_score = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ dispatch_insert_ai_local_priority_entry(local_priority_nation, local_priority_x, local_priority_y, local_priority_category, local_priority_score));
  check_mission_scoring_flag_6:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5974, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto check_mission_scoring_flag_7;
  check_tile_eligible_4:
    /* @casm branch=near */ if (tile_eligible != 0) goto check_mission_scoring_flag_7;
  set_candidate_selection:
    candidate_selection = -1;
    selected_score = 9999;
    colony_scan_index = 0;
    /* @casm branch=near pad=nop */ goto read_colony_count;
  select_colony_4:
    (/* @casm order=rtl */ select_colony(colony_scan_index));
    /* @casm loc=al */ uint8_t byte_958 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    record_offset = selected_colony_offset;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation != byte_958) goto advance_colony_scan_index;
  find_colony_at_tile_3:
    value = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 1));
    dos_stack_push16(value);
    value = (uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)))));
    dos_stack_push16(value);
    int16_t lookup_x_2 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_2, lookup_y_2));
    /* @casm branch=near */ if (value != candidate_colony_index) goto advance_colony_scan_index;
  read_selected_colony_offset_2:
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 16) == 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      /* @casm branch=near */ if (ai_unit_profession_by_offset[(uint16_t)record_offset] != 27) goto advance_colony_scan_index;
    }
    value = get_tier_step_size();
    tier_step_or_weight = value;
    if (value > 16) {
      value = 16;
    }
    tier_step_or_weight = value;
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    int16_t distance_x1_2 = (int16_t)dos_stack_pop16();
    int16_t distance_y1_2 = (int16_t)dos_stack_pop16();
    int16_t distance_x2_2 = (int16_t)dos_stack_pop16();
    int16_t distance_y2_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1_2, distance_y1_2, distance_x2_2, distance_y2_2));
    value >>= 1;
    candidate_score = value;
    record_offset = selected_colony_offset;
    value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
    value -= tier_step_or_weight;
    value = -value;
    selection_weight = value;
    if (/* @casm form=or */ value <= 0) goto adjust_candidate_score_2;
    { /* @casm wide=dx:ax */ int32_t product_2 = (int32_t)value * candidate_score; value = (int16_t)product_2; secondary = (int16_t)(product_2 >> 16); }
    candidate_score = value;
  adjust_candidate_score_2: ;
    /* @casm loc=al */ uint8_t byte_1005 = (uint8_t)((uint8_t)((uint8_t)(tier_step_or_weight)));
    if (/* @casm form=dir-rm */ (int8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1f))) >= (int8_t)(byte_1005)) {
      candidate_score <<= 1;
    }
    dos_stack_push16(2);
    value = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset))));
    /* @casm form=sub-zero */ secondary = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 1));
    value = find_or_report_unit_at_tile(value, secondary);
    dos_stack_push16(value);
    int16_t capability_unit = (int16_t)dos_stack_pop16();
    int16_t capability_kind = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_unit_type_capability(capability_unit, capability_kind));
    record_offset = selected_colony_offset;
    auxiliary = value;
    value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
    auxiliary += value;
    value = tier_step_or_weight;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    if (auxiliary >= value) goto advance_colony_scan_index;
    value = selected_score;
    if (candidate_score >= value) goto advance_colony_scan_index;
    value = candidate_score;
    selected_score = value;
    value = colony_scan_index;
    candidate_selection = value;
  advance_colony_scan_index:
    /* @casm form=inc */ ++colony_scan_index;
  read_colony_count:
    value = colony_count;
    /* @casm branch=near */ if (colony_scan_index < value) goto select_colony_4;
  check_candidate_selection:
    if (candidate_selection < 0) goto check_own_colony_distance_3;
    (/* @casm order=rtl */ select_colony(candidate_selection));
    record_offset = selected_colony_offset;
    /* @casm loc=al */ uint8_t byte_1040 = (uint8_t)((uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x)));
    /* @casm form=imul */ table_offset = unit_index * 28;
    if (/* @casm form=dir-rm */ ai_unit_x_by_offset[(uint16_t)table_offset] != byte_1040) goto read_unit_index_12;
    /* @casm loc=al */ uint8_t byte_1043 = (uint8_t)((uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    if (/* @casm form=dir-rm */ ai_unit_y_by_offset[(uint16_t)table_offset] != byte_1043) goto read_unit_index_12;
    value = update_unit_field_02(unit_index);
    ovl_03_thunk_19A4__far_191F_09A4(candidate_selection, unit_index);
    /* @casm pad=nop */ return 1;
  read_unit_index_12:
    value = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 1));
    dos_stack_push16(value);
    /* @casm form=sub-zero */ record_offset = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset))));
    value = unit_index;
    secondary = 51;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  check_own_colony_distance_3:
    if (own_colony_distance == 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      ai_unit_sprite_by_offset[(uint16_t)record_offset] = 61;
      ai_unit_type_by_offset[(uint16_t)record_offset] = 2;
      ai_unit_cargo_hold_5_by_offset[(uint16_t)record_offset] = 20;
      value = (/* @casm form=shared-call-anchor anchor=here order=rtl */ update_unit_field_02(unit_index));
      /* @casm branch=near pad=nop */ goto finalize_order;
    }
    if ((game_options_low_byte & 1) != 0) goto check_mission_scoring_flag_7;
    tile_eligible = 1;
    /* @casm branch=near pad=nop */ goto check_mission_scoring_flag_5;
  check_mission_scoring_flag_7:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5978, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm loc=bl */ uint8_t type_bl_1075 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    /* @casm loc=al form=wide-copy */ uint8_t type_copy_1075 = type_bl_1075;
    record_offset = type_bl_1075;
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    /* @casm branch=near */ if (ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] == 0) goto check_mission_scoring_flag_8;
  check_own_colony_distance_4:
    /* @casm branch=near */ if (own_colony_distance != 0) goto check_mission_scoring_flag_8;
  check_type_copy_1075:
    if (type_copy_1075 < 13) goto read_unit_index_13;
    if (type_copy_1075 <= 18) goto read_unit_index_14;
  read_unit_index_13: ;
    /* @casm loc=al */ uint8_t byte_1091 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ ai_unit_colony_id_by_offset[(uint16_t)record_offset] != byte_1091) goto check_mission_scoring_flag_8;
  read_unit_index_14:
    value = unit_index;
    unit_chain_index = value;
    value = find_unit_chain_tail_a(value);
    /* @casm pad=nop */ goto set_unit_index_3;
  check_unit_order:
    /* @casm form=imul */ record_offset = value * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 1) {
      ai_unit_order_by_offset[(uint16_t)record_offset] = 0;
    }
    value = unit_index;
    value = get_unit_next_link(value);
  set_unit_index_3:
    unit_index = value;
    if (/* @casm form=or */ value >= 0) goto check_unit_order;
    value = unit_chain_index;
    unit_index = value;
    (/* @casm order=rtl */ select_colony(own_colony_index));
    (/* @casm order=rtl */ turn_overlay_nation_turn_handler(nation));
    goto read_unit_index_15;
  read_sorted_list_reindex:
    value = (/* @casm order=rtl */ sorted_list_reindex(unit_index, 0));
    table_index = value;
    value = nibble_table_base;
    table_offset = table_index;
    table_offset <<= 1;
    record_offset = selected_colony_offset;
    (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9a)) += value;
  read_unit_index_15:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_holds_occupied_by_offset[(uint16_t)record_offset] != 0) goto read_sorted_list_reindex;
    if (is_ship != 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      ai_unit_colony_id_by_offset[(uint16_t)record_offset] = 255;
    }
    if (is_ship != 0) {
      record_offset = selected_colony_offset;
      (*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8F)) = 0;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    /* @casm loc=bl */ uint8_t type_bl_1135 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    table_offset = value;
    value = (uint8_t)(ai_unit_holds_occupied_by_offset[(uint16_t)table_offset]);
    /* @casm loc=cl form=wide-copy */ uint8_t type_copy_1135 = type_bl_1135;
    record_offset = type_bl_1135;
    secondary = record_offset;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    secondary = (uint8_t)(ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset]);
    secondary -= value;
    remaining_amount = secondary;
    if (type_copy_1135 == 12) {
      if (secondary > 1) {
        secondary = 1;
      }
      remaining_amount = secondary;
    }
    if (is_ship == 0) goto check_is_ship_2;
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 2) == 0) goto check_is_ship_2;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] >= 15) goto check_is_ship_2;
    /* @casm form=inc */ ++ai_unit_aux_16_by_offset[(uint16_t)record_offset];
    /* @casm loc=al */ uint8_t byte_1161 = (uint8_t)((uint8_t)((uint8_t)(ai_unit_aux_16_by_offset[(uint16_t)record_offset])));
    auxiliary = record_offset;
    /* @casm loc=bl */ uint8_t type_bl_1163 = ai_unit_type_by_offset[(uint16_t)record_offset];
    value = byte_1161;
    record_offset = type_bl_1163;
    secondary = record_offset;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    secondary = (uint8_t)(ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset]);
    secondary -= 10;
    secondary = -secondary;
    if (secondary <= value) goto check_is_ship_2;
    record_offset = auxiliary;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 67;
    /* @casm branch=near */ goto apply_selected_mission;
  check_is_ship_2:
    /* @casm branch=near */ if (is_ship == 0) goto check_remaining_amount;
  check_cargo_selection_flag:
    /* @casm branch=near */ if (cargo_selection_flag == 0) goto check_remaining_amount;
  read_unit_index_16:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 32) != 0) goto check_remaining_amount;
  read_unit_index_17:
    value = unit_index;
    unit_chain_index = value;
    value = (find_unit_list_tail(value));
    /* @casm branch=near */ goto set_unit_index_4;
  read_nation:
    record_offset = nation;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset))) < 25) goto check_unit_type;
    /* @casm branch=near */ goto read_unit_chain_index_2;
  check_unit_type:
    /* @casm form=imul */ record_offset = value * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_18;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index_21;
  read_unit_index_18: ;
    /* @casm loc=al */ uint8_t byte_1201 = (uint8_t)((uint8_t)((uint8_t)(remaining_amount)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if (/* @casm form=dir-rm */ (uint8_t)((ai_unit_transport_weight[record_offset])) <= byte_1201) goto set_target_found;
    /* @casm branch=near */ goto read_unit_index_21;
  set_target_found:
    target_found = 0;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_19;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index_20;
  read_unit_index_19:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto read_unit_index_20;
    record_offset = value;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 71) goto read_unit_index_20;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] == 65) goto read_unit_index_20;
    if (region_posture != 0) goto read_unit_index_20;
    target_found = 1;
  read_unit_index_20:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 2) goto check_target_found;
    if (colony_tile_score != 0) goto set_target_found_2;
    if (region_posture != 0) goto read_unit_index_21;
  set_target_found_2:
    target_found = 1;
  check_target_found:
    if (target_found == 0) goto read_unit_index_21;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 1;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    value = (uint8_t)((ai_unit_transport_weight[record_offset]));
    remaining_amount -= value;
  read_unit_index_21:
    value = unit_index;
    value = (get_unit_next_link(value));
  set_unit_index_4:
    unit_index = value;
    /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto read_nation;
  read_unit_chain_index_2:
    value = unit_chain_index;
    unit_index = value;
    record_offset = nation;
    record_offset <<= 1;
    (*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset)) = 0x0;
    /* @casm branch=near pad=nop */ goto check_remaining_amount;
  check_cargo_candidate_flag:
    /* @casm branch=near */ if (cargo_candidate_flag == 0) goto check_mission_scoring_flag_8;
  set_candidate_selection_2:
    value = -1;
    candidate_selection = value;
    selected_score = value;
    value = (/* @casm order=rtl */ get_difficulty_multiplier());
    tier_step_or_weight = value;
    table_index = 0;
    /* @casm pad=nop */ goto check_table_index_3;
  check_table_index:
    if (table_index != 8) goto check_table_index_2;
    value = 25;
    value -= tier_step_or_weight;
    goods_amount += value;
    value = goods_amount;
    /* @casm form=dec */ --value;
    /* @casm form=dec */ --value;
    if (value >= 0) goto set_goods_amount;
    /* @casm form=sub-zero */ value = 0;
  set_goods_amount:
    goods_amount = value;
  check_table_index_2:
    if (table_index != 5) goto check_table_index_4;
  advance_table_index:
    /* @casm form=inc */ ++table_index;
  check_table_index_3:
    /* @casm branch=near */ if (table_index >= 16) goto check_candidate_selection_2;
  read_table_index:
    table_offset = table_index;
    table_offset <<= 1;
    record_offset = selected_colony_offset;
    value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9A));
    goods_amount = value;
    if (value < tier_step_or_weight) goto check_table_index;
    if (table_index == 0) goto check_table_index;
    value <<= 1;
    goto set_goods_amount;
  check_table_index_4:
    if (table_index == 14) goto check_is_ship_3;
    if (table_index != 15) goto check_is_ship_4;
  check_is_ship_3:
    if (is_ship == 0) goto advance_table_index;
    /* @casm loc=cl */ uint8_t byte_1309 = (uint8_t)((uint8_t)((uint8_t)(table_index)));
    value = 1;
    value <<= byte_1309;
    if (((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x90)) & value) == 0) goto advance_table_index;
    goods_amount -= 100;
  check_is_ship_4:
    if (is_ship == 0) goto check_is_ship_5;
    if (table_index == 13) goto advance_table_index;
  check_is_ship_5:
    if (is_ship == 0) goto check_goods_amount;
    if (table_index == 0) goto advance_table_index;
  check_goods_amount:
    if (goods_amount == 0) goto advance_table_index;
    if (is_ship == 0) goto read_nation_2;
    table_offset = nation;
    table_offset <<= 4;
    record_offset = table_index;
    value = (uint8_t)((ai_mission_cargo_prices[record_offset + table_offset]));
    { /* @casm wide=dx:ax */ int32_t product_3 = (int32_t)value * goods_amount; value = (int16_t)product_3; secondary = (int16_t)(product_3 >> 16); }
    candidate_score = value;
    goto read_selected_score_2;
  read_nation_2:
    table_offset = nation;
    table_offset <<= 4;
    record_offset = table_index;
    value = (uint8_t)((ai_mission_cargo_prices[record_offset + table_offset]));
    candidate_score = value;
    goto check_candidate_score;
  random_in_range_2:
    value = (/* @casm order=rtl */ random_in_range(0, 3));
    if (/* @casm form=or */ value != 0) goto check_table_index_5;
    /* @casm form=dec */ --candidate_score;
  check_candidate_score:
    if (candidate_score >= 2) goto random_in_range_2;
  check_table_index_5:
    if (table_index == 13) {
      value = 8;
      /* @casm pad=nop */ goto set_unit_chain_index;
    }
    value = 4;
  set_unit_chain_index:
    unit_chain_index = value;
    if (value <= candidate_score) goto set_candidate_score_2;
    auxiliary = candidate_score;
    selection_weight = auxiliary;
    value -= auxiliary;
    candidate_score = value;
    value = goods_amount;
    { /* @casm wide=dx:ax */ int32_t product_4 = (int32_t)value * candidate_score; value = (int16_t)product_4; secondary = (int16_t)(product_4 >> 16); }
    candidate_score = value;
    value = 1;
    value -= auxiliary;
    auxiliary = value;
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    value += auxiliary;
    candidate_score += value;
    /* @casm pad=nop */ goto check_goods_amount_2;
  set_candidate_score_2:
    candidate_score = -1;
  check_goods_amount_2:
    if (goods_amount >= 50) goto read_selected_score_2;
    candidate_score = -1;
  read_selected_score_2:
    value = selected_score;
    /* @casm branch=near */ if (candidate_score <= value) goto advance_table_index;
  read_candidate_score_2:
    value = candidate_score;
    selected_score = value;
    value = table_index;
    candidate_selection = value;
    /* @casm branch=near pad=nop */ goto advance_table_index;
  check_candidate_selection_2:
    /* @casm branch=near */ if (candidate_selection < 0) goto set_remaining_amount;
  read_candidate_selection:
    table_offset = candidate_selection;
    table_offset <<= 1;
    record_offset = selected_colony_offset;
    value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9A));
    auxiliary = value;
    if (value > 100) {
      value = 100;
    }
    goods_amount = value;
    if (candidate_selection != 0) goto check_candidate_selection_3;
    if (value <= 10) goto check_candidate_selection_3;
    if (auxiliary >= 110) goto check_candidate_selection_3;
    value -= 10;
    goods_amount = value;
  check_candidate_selection_3:
    if (candidate_selection == 8) {
      value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0xAA));
      value -= tier_step_or_weight;
      value += 25;
      goods_amount = value;
    }
    if (candidate_selection == 14) goto read_candidate_selection_2;
    if (candidate_selection != 15) goto read_candidate_selection_3;
  read_candidate_selection_2:
    table_offset = candidate_selection;
    table_offset <<= 1;
    value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9A));
    value -= 100;
    if (value > goods_amount) {
      value = goods_amount;
    }
    goods_amount = value;
  read_candidate_selection_3:
    table_offset = candidate_selection;
    table_offset <<= 1;
    value = (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9A));
    if (value > 100) {
      value = 100;
    }
    goods_amount = value;
    (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9a)) -= value;
    value = (/* @casm order=rtl */ distribute_cargo_to_unit(unit_index, candidate_selection, goods_amount));
    /* @casm form=dec */ --remaining_amount;
    if (is_ship == 0) goto check_is_ship_6;
    /* @casm loc=al */ uint8_t byte_1427 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_colony_id_by_offset[(uint16_t)record_offset] = byte_1427;
  check_is_ship_6:
    if (is_ship != 0) goto check_remaining_amount;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_cargo_hold_4_by_offset[(uint16_t)record_offset] = 1;
    /* @casm pad=nop */ goto check_remaining_amount;
  set_remaining_amount:
    remaining_amount = 0;
  check_remaining_amount:
    /* @casm branch=near */ if (remaining_amount != 0) goto check_cargo_candidate_flag;
  check_mission_scoring_flag_8:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5982, 0, 0, 0));
    }
    /* @casm branch=near */ if (is_ship == 0) goto check_mission_scoring_flag_18;
  read_unit_index_22:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_holds_occupied_by_offset[(uint16_t)record_offset]);
    table_index = value;
    (/* @casm order=rtl stage=after-push */ crt_memset_and_labs(cargo_counts, 0, 16));
    selected_cargo_type = -1;
    colony_scan_index = 0;
    /* @casm pad=nop */ goto read_colony_scan_index;
  get_sorted_pos_2:
    value = (/* @casm order=rtl */ get_sorted_pos(unit_index, value));
    cargo_type = value;
    if (value >= 13) goto read_selected_cargo_type;
    if (value != 8) goto advance_colony_scan_index_2;
  read_selected_cargo_type:
    value = selected_cargo_type;
    if (cargo_type > value) {
      value = cargo_type;
      selected_cargo_type = value;
    }
    /* @casm loc=al */ uint8_t cargo_count = (uint8_t)(/* @casm order=rtl */ get_nibble(unit_index, colony_scan_index));
    table_offset = cargo_type;
    cargo_counts[(uint16_t)table_offset] += cargo_count;
  advance_colony_scan_index_2:
    /* @casm form=inc */ ++colony_scan_index;
  read_colony_scan_index:
    value = colony_scan_index;
    if (table_index > value) goto get_sorted_pos_2;
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5986, 0, 0, 0));
    }
    value = (/* @casm order=rtl */ assign_idle_units_to_work(unit_index));
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 2));
    /* @casm form=dec */ --value;
    capability_threshold = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 3));
    capability_three = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 4));
    capability_four = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 6));
    unit_capability_six = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 5));
    unit_capability_five = value;
    value -= capability_threshold;
    value = -value;
    value -= capability_four;
    value -= capability_three;
    cargo_balance = value;
    value = capability_three;
    saved_capability_three = value;
    if ((game_options_low_byte & 1) != 0) {
      value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 12));
      capability_four += value;
    }
    value = (/* @casm order=rtl */ move_and_continue_unit(unit_index, unit_x, unit_y));
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5988, 0, 0, 0));
    }
    value = (/* @casm order=rtl */ dispatch_highest_matching_ai_priority(nation, unit_x, unit_y, 7));
    other_priority = value;
    value = (/* @casm order=rtl */ dispatch_highest_matching_ai_priority(nation, unit_x, unit_y, 1));
    local_priority_flag = value;
    dos_stack_push16(unit_index);
    int16_t unit_chain_head = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_select_ai_priority_entry(unit_chain_head));
    priority_selection_result = value;
    if (/* @casm form=or */ value < 0) goto check_mission_scoring_flag_9;
    dos_stack_push16(-1);
    dos_stack_push16(value);
    dos_stack_push16(nation);
    int16_t score_nation = (int16_t)dos_stack_pop16();
    int16_t score_unit = (int16_t)dos_stack_pop16();
    int16_t score_region = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_score_ai_tile(score_nation, score_unit, score_region));
    dos_stack_push16(nation);
    table_offset = value;
    int16_t nation_to_score = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_score_ai_nation(nation_to_score));
    table_offset += value;
    selection_weight = table_offset;
    if (/* @casm form=or */ table_offset > 0) {
      value = cargo_balance;
      saved_cargo_balance = value;
      capability_three += value;
      cargo_balance = 0;
      goto check_mission_scoring_flag_9;
    }
    if (local_priority_flag != 0) goto check_mission_scoring_flag_9;
    value = capability_three;
    cargo_balance += value;
    capability_three = 0;
  check_mission_scoring_flag_9:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5990, capability_three, capability_four, capability_threshold));
    }
    /* @casm branch=near */ if (capability_threshold == 0) goto check_mission_scoring_flag_14;
  check_capability_three:
    (*(int16_t *)mission_flags) = 0;
    if (capability_three != 0) goto check_mission_scoring_flag_10;
    if (capability_four != 0) goto check_mission_scoring_flag_10;
    /* @casm branch=near */ if (unit_capability_five == 0) goto check_mission_scoring_flag_11;
  check_mission_scoring_flag_10:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5992, 0, 0, 0));
    }
    direction_index = 0;
    /* @casm branch=near pad=nop */ goto check_direction_index;
  read_unit_index_23:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 11) goto check_unit_capability_five;
    value = (uint8_t)(ai_unit_goto_y_by_offset[(uint16_t)record_offset]);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)(ai_unit_goto_x_by_offset[(uint16_t)record_offset]));
    dos_stack_push16(value);
    int16_t lookup_x_3 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_3 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_3, lookup_y_3));
    if (value != other_colony_index) goto check_unit_capability_five;
    (*(int16_t *)mission_flags) = -1;
  check_unit_capability_five:
    if (unit_capability_five == 0) goto check_capability_three_2;
    record_offset = nation;
    record_offset <<= 4;
    record_offset += other_colony_index;
    if ((uint8_t)((ai_mission_region_posture[record_offset])) == 0) goto check_capability_three_2;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset])) < 1) {
      record_offset = other_colony_index;
      record_offset <<= 1;
      if ((int16_t)((*(uint16_t *)((uint8_t *)ai_region_size_words + record_offset))) > 10) goto adjust_mission_flags;
    }
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    value = (uint8_t)((ai_mission_region_owned_units[record_offset + table_offset]));
    record_offset <<= 1;
    auxiliary = (*(uint16_t *)((uint8_t *)ai_region_size_words + record_offset));
    auxiliary >>= 3;
    if (value >= auxiliary) goto check_capability_three_2;
  adjust_mission_flags:
    mission_flags[0] |= 0x20;
  check_capability_three_2:
    /* @casm branch=near */ if (capability_three == 0) goto check_capability_four;
  score_ai_nation_relationship_2:
    value = (/* @casm order=rtl */ dispatch_score_ai_nation_relationship(nation, other_colony_index));
    if (/* @casm form=or */ value > 0) {
      mission_flags[0] |= 0x40;
    }
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_units[record_offset + table_offset])) == 0) {
      mission_flags[0] |= 0x40;
    }
    selection_enabled = 1;
    if (own_colony_index < 0) goto check_selection_enabled;
    value = record_offset;
    if (secondary_colony_index != value) goto check_selection_enabled;
    table_offset = nation;
    table_offset <<= 4;
    value = (uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset]));
    value -= 8;
    value = -value;
    if (value > own_colony_distance) {
      mission_flags[0] &= 0xbf;
    }
    if (own_colony_distance < 12) goto check_selection_enabled;
    selection_enabled = 0;
  check_selection_enabled:
    if (selection_enabled == 0) goto check_saved_cargo_balance;
    value = turn;
    value >>= 4;
    selection_weight = value;
    if ((int16_t)(ai_unsettled_region_count) == 0) goto check_saved_cargo_balance;
    record_offset = nation;
    record_offset <<= 4;
    record_offset += other_colony_index;
    auxiliary = (uint8_t)((ai_mission_region_owned_colonies[record_offset]));
    auxiliary <<= 2;
    secondary = (uint8_t)((ai_mission_region_owned_units[record_offset]));
    auxiliary += secondary;
    if (auxiliary <= value) goto check_saved_cargo_balance;
    record_offset = nation;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset))) >= 20) goto check_saved_cargo_balance;
    mission_flags[0] &= 0xbf;
  check_saved_cargo_balance:
    if (saved_cargo_balance == 0) goto check_other_priority;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_region_mission_counts[record_offset])) <= 1) goto check_other_priority;
    mission_flags[0] &= 0xbf;
  check_other_priority:
    if (other_priority != 0) {
      mission_flags[0] |= 0x40;
    }
    if (local_priority_flag != 0) {
      mission_flags[0] |= 0x40;
    }
    /* @casm loc=cl */ uint8_t byte_1640 = (uint8_t)((uint8_t)((uint8_t)(other_colony_index)));
    value = 1;
    value <<= byte_1640;
    if (((ai_mission_settlement_region_mask) & value) == 0) goto check_capability_four;
    mission_flags[0] |= 0x40;
  check_capability_four:
    if (capability_four == 0) goto check_capability_four_2;
    if ((game_options_low_byte & 1) == 0) goto check_capability_four_2;
    table_offset = display_lookup_primary_index;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) == 0) goto check_capability_four_2;
    mission_flags[0] |= 0x10;
  check_capability_four_2:
    /* @casm branch=near */ if (capability_four == 0) goto check_capability_four_3;
  check_game_options_low_byte_2:
    /* @casm branch=near */ if ((game_options_low_byte & 1) != 0) goto check_capability_four_3;
  read_nation_3:
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_posture[record_offset + table_offset])) == 4) {
      mission_flags[0] |= 0x10;
    }
    if (unit_capability_six != 0) goto read_nation_4;
    value = turn;
    value >>= 4;
    selection_weight = value;
    if ((int16_t)(ai_unsettled_region_count) == 0) goto read_nation_4;
    record_offset = nation;
    record_offset <<= 4;
    record_offset += other_colony_index;
    auxiliary = (uint8_t)((ai_mission_region_owned_colonies[record_offset]));
    auxiliary <<= 2;
    secondary = (uint8_t)((ai_mission_region_owned_units[record_offset]));
    auxiliary += secondary;
    if (auxiliary <= value) goto read_nation_4;
    record_offset = nation;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset))) >= 20) goto read_nation_4;
    mission_flags[0] &= 0xef;
  read_nation_4:
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) != 0) goto check_region_flags;
    if (((uint8_t)((ai_mission_region_flags[record_offset])) & 4) == 0) goto check_region_flags;
    if (nearest_colony_range >= 7) goto check_region_flags;
    mission_flags[0] |= 0x10;
  check_region_flags:
    if (((uint8_t)((ai_mission_region_flags[record_offset])) & 8) == 0) goto check_capability_four_3;
    mission_flags[0] |= 0x10;
  check_capability_four_3:
    if (capability_four == 0) goto advance_direction_index;
    value = (/* @casm order=rtl */ dispatch_highest_matching_ai_priority(nation, unit_x, unit_y, 7));
    if (/* @casm form=or */ value != 0) {
      mission_flags[0] |= 0x10;
    }
    value = (/* @casm order=rtl */ dispatch_highest_matching_ai_priority(nation, unit_x, unit_y, 1));
    if (/* @casm form=or */ value != 0) {
      mission_flags[0] |= 0x10;
    }
    /* @casm loc=cl */ uint8_t byte_1702 = (uint8_t)((uint8_t)((uint8_t)(other_colony_index)));
    value = 1;
    value <<= byte_1702;
    if (((ai_mission_invasion_region_mask) & value) == 0) goto advance_direction_index;
    mission_flags[0] |= 0x10;
  advance_direction_index:
    /* @casm form=inc */ ++direction_index;
  check_direction_index:
    /* @casm branch=near */ if (direction_index >= 8) goto check_mission_scoring_flag_11;
  read_direction_index:
    record_offset = direction_index;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += unit_y;
    candidate_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += unit_x;
    candidate_x = value;
    dos_stack_push16(value);
    int16_t bounds_x_2 = (int16_t)dos_stack_pop16();
    int16_t bounds_y_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_2, bounds_y_2));
    if (/* @casm form=or */ value == 0) goto advance_direction_index;
    value = (/* @casm order=rtl */ check_tile_is_ocean(candidate_x, candidate_y));
    if (/* @casm form=or */ value != 0) goto advance_direction_index;
    value = (/* @casm order=rtl */ check_tile_has_tribe(candidate_x, candidate_y));
    tile_entity_index = value;
    if (/* @casm form=or */ value < 0) goto find_colony_at_tile_4;
    if (value != nation) goto advance_direction_index;
  find_colony_at_tile_4:
    (*(int16_t *)mission_flags) = 0;
    value = (/* @casm order=rtl */ find_colony_at_tile(candidate_x, candidate_y));
    table_offset = value;
    other_colony_index = table_offset;
    record_offset = nation;
    record_offset <<= 4;
    if ((uint8_t)((ai_mission_region_posture[record_offset + table_offset])) != 0) goto check_candidate_y;
    /* @casm branch=near */ goto advance_direction_index;
  check_candidate_y:
    /* @casm branch=near */ if (candidate_y < 2) goto advance_direction_index;
  read_map_size_y:
    value = map_size_y;
    value -= 3;
    /* @casm branch=near */ if (value >= candidate_y) goto read_unit_index_23;
  skip_direction:
    /* @casm branch=near pad=nop */ goto advance_direction_index;
  check_mission_scoring_flag_11:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5994, (*(int16_t *)mission_flags), ai_diplomatic_pause_flag, 0));
    }
    if ((int16_t)(ai_mission_diplomatic_pause_word) != 0) {
      (*(int16_t *)mission_flags) = 0;
    }
    /* @casm branch=near */ if ((*(int16_t *)mission_flags) == 0) goto check_mission_scoring_flag_13;
  check_local_priority_flag:
    if (local_priority_flag != 0) goto set_special_sprite_flag;
    if (other_priority == 0) goto read_unit_index_24;
  set_special_sprite_flag:
    special_sprite_flag = 0;
  read_unit_index_24:
    value = unit_index;
    unit_chain_index = value;
    mission_ready_flag = 0;
  check_mission_scoring_flag_12:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5996, 0, 0, 0));
    }
    mission_option_flag = 0;
    next_direction = -1;
    value = unit_chain_index;
    value = (find_unit_list_tail(value));
    /* @casm branch=near pad=nop */ goto set_unit_index_5;
  clear_mission_argument:
    /* @casm form=sub-zero */ value = 0;
  read_mission_flags:
    dos_stack_push16(value);
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)(mission_flags[0])) & 64);
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    dos_stack_push16(nation);
    int16_t neighbor_nation = (int16_t)dos_stack_pop16();
    int16_t neighbor_origin_x = (int16_t)dos_stack_pop16();
    int16_t neighbor_origin_y = (int16_t)dos_stack_pop16();
    int16_t neighbor_flags = (int16_t)dos_stack_pop16();
    int16_t neighbor_mode = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_score_ai_neighbor_tiles(neighbor_nation, neighbor_origin_x, neighbor_origin_y, neighbor_flags, neighbor_mode));
    next_direction = value;
    record_offset = table_address;
    /* @casm form=sub-zero */ record_offset = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset))));
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    /* @casm loc=al */ uint8_t byte_1789 = (uint8_t)((uint8_t)(mission_flags[0]));
    if (((ai_mission_unit_type_flags[record_offset]) & byte_1789) == 0) goto read_unit_index_25;
    if (next_direction == 8) goto read_unit_index_25;
    mission_ready_flag = 1;
    record_offset = scan_offset_or_divisor;
    ai_unit_moves_spent_by_offset[(uint16_t)record_offset] = 0;
    dos_stack_push16(next_direction);
    dos_stack_push16(unit_index);
    int16_t arg_15_0 = (int16_t)dos_stack_pop16();
    int16_t arg_15_1 = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ ovl_07_thunk_2150__far_1A1F_0150(arg_15_0, casm_ds_u8_ptr((uint16_t)(arg_15_1))));
    dos_stack_push16(unit_index);
    int16_t unit_to_update = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ update_unit_field_02(unit_to_update));
    /* @casm loc=al */ uint8_t byte_1803 = (uint8_t)((uint8_t)((uint8_t)(unit_x)));
    record_offset = scan_offset_or_divisor;
    if (/* @casm form=dir-rm */ ai_unit_x_by_offset[(uint16_t)record_offset] != byte_1803) goto set_mission_option_flag;
    /* @casm loc=al */ uint8_t byte_1806 = (uint8_t)((uint8_t)((uint8_t)(unit_y)));
    if (/* @casm form=dir-rm */ ai_unit_y_by_offset[(uint16_t)record_offset] == byte_1806) goto read_unit_index_25;
  set_mission_option_flag:
    mission_option_flag = 1;
  read_unit_index_25:
    value = unit_index;
    value = (get_unit_next_link(value));
  set_unit_index_5:
    unit_index = value;
    if (next_direction == 8) goto check_mission_option_flag;
    if (mission_option_flag != 0) goto check_mission_option_flag;
    if (/* @casm form=or */ value < 0) goto check_mission_option_flag;
    /* @casm form=imul */ record_offset = value * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto set_table_address;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index_25;
  set_table_address:
    /* @casm form=imul */ record_offset = value * 28;
    /* @casm form=lea */ value = (int16_t)(record_offset + (COL_PATCH_UNIT_DS_BASE + 2));
    table_address = value;
    scan_offset_or_divisor = record_offset;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 11) goto clear_mission_argument;
  set_mission_argument:
    value = 1;
    /* @casm branch=near */ goto read_mission_flags;
  check_mission_option_flag:
    /* @casm branch=near */ if (mission_option_flag != 0) goto check_mission_scoring_flag_12;
  read_unit_chain_index_3:
    value = unit_chain_index;
    unit_index = value;
    if (mission_ready_flag == 0) goto check_mission_scoring_flag_13;
    value = (/* @casm order=rtl */ update_unit_field_02(value));
  check_mission_scoring_flag_13:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(5998, 0, 0, 0));
    }
    /* @casm branch=near */ if (special_sprite_flag != 0) goto check_mission_scoring_flag_14;
  check_cargo_balance:
    if (cargo_balance != 0) goto read_unit_index_26;
    value = capability_threshold;
    if (capability_three != value) goto check_mission_flags;
    record_offset = nation;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset))) >= 25) goto check_mission_flags;
    /* @casm branch=near */ goto check_mission_scoring_flag_14;
  check_mission_flags:
    /* @casm branch=near */ if ((*(int16_t *)mission_flags) != 0) goto check_mission_scoring_flag_14;
  read_unit_index_26:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]);
    saved_x = value;
    value = (uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]));
    saved_y = value;
    selected_score = -9999;
    colony_scan_index = 0;
    /* @casm branch=near */ goto read_colony_count_2;
  check_unsettled_region_count:
    if ((int16_t)(ai_unsettled_region_count) <= 1) goto read_selected_colony_offset_3;
    record_offset = nation;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)unit_ds_uint16_t_1734 + record_offset))) >= 20) goto read_selected_colony_offset_3;
    candidate_score -= 45;
    /* @casm branch=near pad=nop */ goto read_selected_colony_offset_4;
  read_selected_colony_offset_3:
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 8) != 0) {
      candidate_score += 45;
      goto read_selected_colony_offset_4;
    }
    candidate_score -= 15;
    goto read_selected_colony_offset_4;
  random_in_range_3:
    value = (/* @casm order=rtl */ random_in_range(0, 8));
    record_offset = selected_colony_offset;
    auxiliary = value;
    /* @casm loc=al */ uint8_t byte_1880 = (uint8_t)((uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population)));
    if ((int8_t)byte_1880 > 16) {
      byte_1880 = (uint8_t)((uint8_t)16);
    }
    value = (int8_t)byte_1880;
    record_offset = 17;
    record_offset -= value;
    value = record_offset;
    { /* @casm wide=dx:ax */ int32_t product_5 = (int32_t)value * record_offset; value = (int16_t)product_5; secondary = (int16_t)(product_5 >> 16); }
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    value <<= 2;
    auxiliary += value;
    candidate_score = auxiliary;
    record_offset = selected_colony_offset;
    value = (int8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->population);
    value -= tier_step_or_weight;
    value = -value;
#ifdef __CASM__
    value <<= 1;
#else
    value = (int16_t)((uint16_t)value << 1);
#endif
    candidate_score += value;
    table_offset = display_lookup_primary_index;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) != 0) {
      candidate_score += 20;
    }
    record_offset = selected_colony_offset;
    /* @casm loc=al */ uint8_t colony_state_byte = (*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 27));
    colony_state_byte &= 16;
    value = -(colony_state_byte < 1);
    value &= -50;
    value += 25;
    candidate_score += value;
  read_selected_colony_offset_4:
    record_offset = selected_colony_offset;
    value = (int8_t)((uint8_t)((uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8F)))));
    candidate_score += value;
    if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x2) != 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      if (ai_unit_type_by_offset[(uint16_t)record_offset] == 17) goto read_current_colony_index_word;
      candidate_score -= 50;
      /* @casm pad=nop */ goto read_current_colony_index_word;
    }
    if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x1) == 0) goto read_current_colony_index_word;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] >= 17) goto read_current_colony_index_word;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    value = (uint8_t)(ai_unit_type_props_combat_defense_base_by_offset[(uint16_t)record_offset]);
    value -= 10;
    value <<= 1;
    candidate_score += value;
  read_current_colony_index_word:
    /* @casm form=imul */ record_offset = (int16_t)(ai_current_colony_index_word) * 202;
    if ((ai_colony_production_bonus_flags_by_offset[(uint16_t)record_offset] & 64) != 0) goto check_current_colony_flag_id;
    dos_stack_push16(-2);
    dos_stack_push16(nation);
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    int16_t nearest_x = (int16_t)dos_stack_pop16();
    int16_t nearest_y = (int16_t)dos_stack_pop16();
    int16_t nearest_nation = (int16_t)dos_stack_pop16();
    int16_t nearest_mode = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_nearest_colony(nearest_x, nearest_y, nearest_nation, nearest_mode));
  check_current_colony_flag_id:
    if ((int16_t)(current_colony_flag_id) < 0) goto advance_colony_scan_index_3;
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    candidate_y = value;
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    candidate_x = value;
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    int16_t distance_x1_3 = (int16_t)dos_stack_pop16();
    int16_t distance_y1_3 = (int16_t)dos_stack_pop16();
    int16_t distance_x2_3 = (int16_t)dos_stack_pop16();
    int16_t distance_y2_3 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1_3, distance_y1_3, distance_x2_3, distance_y2_3));
    { /* @casm wide=dx:ax */ int32_t product_6 = (int32_t)value * score_multiplier; value = (int16_t)product_6; secondary = (int16_t)(product_6 >> 16); }
    value >>= 1;
    /* @casm form=inc */ ++value;
    candidate_score -= value;
    value = selected_score;
    if (candidate_score < value) goto advance_colony_scan_index_3;
    value = candidate_score;
    selected_score = value;
    value = candidate_x;
    saved_x = value;
    value = candidate_y;
    saved_y = value;
  advance_colony_scan_index_3:
    /* @casm form=inc */ ++colony_scan_index;
  read_colony_count_2:
    value = colony_count;
    /* @casm branch=near */ if (colony_scan_index >= value) goto read_capability_four;
  select_colony_5:
    (/* @casm order=rtl */ select_colony(colony_scan_index));
    /* @casm loc=al */ uint8_t byte_1990 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    record_offset = selected_colony_offset;
    if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation != byte_1990) goto advance_colony_scan_index_3;
    /* @casm loc=al */ uint8_t byte_1993 = (uint8_t)((uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x)));
    /* @casm form=imul */ table_offset = unit_index * 28;
    if (/* @casm form=dir-rm */ ai_unit_x_by_offset[(uint16_t)table_offset] != byte_1993) goto find_colony_at_tile_5;
    /* @casm loc=al */ uint8_t byte_1996 = (uint8_t)((uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    if (/* @casm form=dir-rm */ ai_unit_y_by_offset[(uint16_t)table_offset] == byte_1996) goto advance_colony_scan_index_3;
  find_colony_at_tile_5:
    value = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 1));
    dos_stack_push16(value);
    value = (uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)))));
    dos_stack_push16(value);
    int16_t lookup_x_4 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_4 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_4, lookup_y_4));
    other_colony_index = value;
    if (saved_capability_three != 0) {
      table_offset = nation;
      table_offset <<= 4;
      record_offset = value;
      if ((uint8_t)((ai_mission_region_posture[record_offset + table_offset])) == 0) goto advance_colony_scan_index_3;
    }
    value = (/* @casm order=rtl */ get_tier_step_size());
    tier_step_or_weight = value;
    if (value > 12) {
      tier_step_or_weight = 16;
    }
    score_multiplier = 1;
    /* @casm branch=near */ if (capability_four == 0) goto random_in_range_3;
  set_candidate_score_3:
    candidate_score = 0;
    table_offset = nation;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_posture[record_offset + table_offset])) != 0) goto read_selected_colony_offset_5;
    /* @casm branch=near */ goto advance_colony_scan_index_3;
  read_selected_colony_offset_5:
    record_offset = selected_colony_offset;
    value = (/* @casm order=rtl stage=after-push */ find_colony_at_tile((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    record_offset = value;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((uint8_t)((ai_mission_region_flags[record_offset])))) & 7);
    selection_weight = value;
    selection_weight <<= 3;
    value = selection_weight;
    candidate_score += value;
    if ((int8_t)(unit_ds_uint8_t_a89c) == 0) goto read_display_lookup_primary_index;
    if (capability_four <= 1) goto read_display_lookup_primary_index;
    value = (uint8_t)(unit_ds_uint8_t_a89c);
    { /* @casm wide=dx:ax */ int32_t product_7 = (int32_t)value * capability_four; value = (int16_t)product_7; secondary = (int16_t)(product_7 >> 16); }
    value <<= 3;
    candidate_score -= value;
  read_display_lookup_primary_index:
    table_offset = display_lookup_primary_index;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) != 0) {
      candidate_score += 50;
    }
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 64) != 0) goto adjust_candidate_score_3;
    /* @casm branch=near */ goto check_unsettled_region_count;
  adjust_candidate_score_3:
    candidate_score += 60;
    /* @casm branch=near pad=nop */ goto read_selected_colony_offset_4;
  read_capability_four:
    value = -((uint16_t)capability_four < 1);
    value &= -999;
    if (value >= selected_score) goto check_mission_scoring_flag_14;
    dos_stack_push16(saved_y);
    value = unit_index;
    secondary = 52;
    /* @casm branch=near pad=nop */ goto read_saved_x;
  check_mission_scoring_flag_14:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6000, 0, 0, 0));
    }
    if ((game_options_low_byte & 1) == 0) goto check_mission_scoring_flag_15;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 18) goto check_mission_scoring_flag_15;
    if (special_sprite_flag != 0) goto check_mission_scoring_flag_15;
    if (capability_threshold != 0) goto check_mission_scoring_flag_15;
    if ((int16_t)(ai_royal_force_state) != 0) goto check_mission_scoring_flag_15;
    record_offset = nation;
    if ((uint8_t)((ai_mission_transit_ship_count[record_offset])) != 0) goto check_mission_scoring_flag_15;
    value = (int16_t)(ai_royal_force_count);
    value += (int16_t)(ai_royal_warship_count);
    value += (int16_t)(ai_royal_artillery_count);
    /* @casm flags=reuse */ if (value == 0) goto check_mission_scoring_flag_15;
  dispatch_alternate_order:
    (/* @casm form=shared-call order=rtl */ ovl_08_thunk_12EA__far_191F_02EA(unit_index));
    /* @casm branch=near pad=nop */ goto finalize_order;
  check_mission_scoring_flag_15:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6002, 0, 0, 0));
    }
    if (capability_threshold != 0) goto check_mission_scoring_flag_16;
    if (selected_cargo_type >= 0) goto check_mission_scoring_flag_16;
    if (cargo_selection_flag == 0) goto check_mission_scoring_flag_16;
    if (special_sprite_flag != 0) goto check_mission_scoring_flag_16;
    record_offset = nation;
    /* @casm loc=al */ uint8_t byte_2094 = (uint8_t)((uint8_t)((uint8_t)((ai_mission_transit_ship_count[record_offset]))));
    if (/* @casm form=dir-rm */ (uint8_t)((ai_nation_europe_land_count[record_offset])) > byte_2094) goto dispatch_alternate_order;
  check_mission_scoring_flag_16:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6004, 0, 0, 0));
    }
    /* @casm branch=near */ if (table_index == 0) goto check_mission_scoring_flag_17;
  check_special_sprite_flag:
    /* @casm branch=near */ if (special_sprite_flag != 0) goto check_mission_scoring_flag_17;
  check_selected_cargo_type:
    /* @casm branch=near */ if (selected_cargo_type < 0) goto read_unit_index_28;
  set_candidate_selection_3:
    value = -1;
    candidate_selection = value;
    selected_score = value;
    direction_index = 0;
    /* @casm branch=near */ goto read_colony_count_3;
  read_table_index_2:
    table_offset = table_index;
    value = (int8_t)((uint8_t)(cargo_counts[(uint16_t)table_offset]));
    table_offset <<= 1;
    auxiliary = value;
    value += (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9a));
    if (value < difficulty_multiplier) goto read_selected_colony_offset_6;
    value = difficulty_multiplier;
    value -= (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9a));
    value -= auxiliary;
    table_offset = nation;
    table_offset <<= 4;
    record_offset = table_index;
    auxiliary = (uint8_t)((ai_mission_cargo_prices[record_offset + table_offset]));
    { /* @casm wide=dx:ax */ int32_t product_8 = (int32_t)value * auxiliary; value = (int16_t)product_8; secondary = (int16_t)(product_8 >> 16); }
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    candidate_score += value;
  read_selected_colony_offset_6: ;
    /* @casm loc=al */ uint8_t byte_2130 = (uint8_t)((uint8_t)((uint8_t)(table_index)));
    record_offset = selected_colony_offset;
    if (/* @casm form=dir-rm */ (uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8D))) == byte_2130) {
      value = (int8_t)((uint8_t)((uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8F)))));
      value += 8;
      value <<= 2;
      candidate_score += value;
    }
    value = difficulty_multiplier;
    table_offset = table_index;
    table_offset <<= 1;
    value -= (*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9a));
    /* @casm form=dec */ --value;
    candidate_score += value;
  advance_table_index_2:
    /* @casm form=inc */ ++table_index;
  check_table_index_6:
    if (table_index >= 16) goto check_mission_eligible_2;
    table_offset = table_index;
    if (cargo_counts[(uint16_t)table_offset] == 0) goto advance_table_index_2;
    record_offset = selected_colony_offset;
    /* @casm loc=cl */ uint8_t byte_2152 = (uint8_t)((uint8_t)((uint8_t)(table_index)));
    value = 1;
    value <<= byte_2152;
    if (((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x90)) & value) != 0) goto check_goods_stock_word;
    /* @casm branch=near */ goto read_table_index_2;
  check_goods_stock_word:
    table_offset <<= 1;
    if ((int16_t)((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + table_offset + 0x9A))) >= 100) goto set_mission_eligible;
    /* @casm branch=near */ goto read_table_index_2;
  set_mission_eligible:
    mission_eligible = 0;
  check_mission_eligible_2:
    /* @casm branch=near */ if (mission_eligible == 0) goto advance_direction_index_2;
  check_selected_cargo_type_2:
    /* @casm branch=near */ if (selected_cargo_type != 15) goto read_selected_colony_offset_7;
  read_display_lookup_primary_index_2:
    table_offset = display_lookup_primary_index;
    table_offset <<= 4;
    record_offset = other_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) != 0) {
      candidate_score += 16;
    }
    neighbor_direction = 0;
    /* @casm pad=nop2 */ goto check_neighbor_direction;
  adjust_candidate_score_4:
    candidate_score += 24;
  advance_neighbor_direction_2:
    /* @casm form=inc */ ++neighbor_direction;
  check_neighbor_direction:
    if (neighbor_direction >= 20) goto read_selected_colony_offset_7;
    record_offset = neighbor_direction;
    value = (int8_t)(colony_y_coords[(uint16_t)record_offset]);
    table_offset = selected_colony_offset;
    auxiliary = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(table_offset))))->y);
    value += auxiliary;
    adjacent_y = value;
    dos_stack_push16(value);
    value = (int8_t)(colony_x_coords[(uint16_t)record_offset]);
    auxiliary = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(table_offset))))->x));
    value += auxiliary;
    adjacent_x = value;
    dos_stack_push16(value);
    int16_t bounds_x_3 = (int16_t)dos_stack_pop16();
    int16_t bounds_y_3 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_3, bounds_y_3));
    if (/* @casm form=or */ value == 0) goto advance_neighbor_direction_2;
    value = (/* @casm order=rtl */ check_tile_has_tribe(adjacent_x, adjacent_y));
    neighbor_tribe_nation = value;
    if (value < 4) goto adjust_candidate_score_4;
    dos_stack_push16(nation);
    value -= 4;
    dos_stack_push16(value);
    int16_t relationship_row = (int16_t)dos_stack_pop16();
    int16_t relationship_column = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_2d_table_word(relationship_row, relationship_column));
    dos_stack_push16(value);
    int16_t tier_value = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_percent_tier(tier_value));
    value <<= 4;
    candidate_score += value;
    goto advance_neighbor_direction_2;
  read_selected_colony_offset_7:
    record_offset = selected_colony_offset;
    if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x2) != 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] >= 16) goto read_selected_colony_offset_8;
      record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
      value = record_offset;
      record_offset <<= 1;
      record_offset += value;
      record_offset <<= 1;
      record_offset += value;
      record_offset <<= 1;
      value = (uint8_t)(ai_unit_type_props_combat_defense_base_by_offset[(uint16_t)record_offset]);
      value -= 10;
      value <<= 3;
      /* @casm pad=nop */ goto adjust_candidate_score_5;
    }
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 1) == 0) goto read_selected_colony_offset_8;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] >= 16) goto read_selected_colony_offset_8;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    value = (uint8_t)(ai_unit_type_props_combat_defense_base_by_offset[(uint16_t)record_offset]);
    value -= 10;
    value <<= 1;
  adjust_candidate_score_5:
    candidate_score += value;
  read_selected_colony_offset_8:
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    int16_t distance_x1_4 = (int16_t)dos_stack_pop16();
    int16_t distance_y1_4 = (int16_t)dos_stack_pop16();
    int16_t distance_x2_4 = (int16_t)dos_stack_pop16();
    int16_t distance_y2_4 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1_4, distance_y1_4, distance_x2_4, distance_y2_4));
    auxiliary = value;
    auxiliary >>= 2;
    /* @casm form=inc */ ++auxiliary;
    value = candidate_score;
    value = value / auxiliary;
    candidate_score = value;
    if (value < selected_score) goto advance_direction_index_2;
    selected_score = value;
    value = direction_index;
    candidate_selection = value;
  advance_direction_index_2:
    /* @casm form=inc */ ++direction_index;
  read_colony_count_3:
    value = colony_count;
    /* @casm branch=near */ if (direction_index >= value) goto check_candidate_selection_4;
  select_colony_6:
    (/* @casm order=rtl */ select_colony(direction_index));
    /* @casm loc=al */ uint8_t byte_2275 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    record_offset = selected_colony_offset;
    if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation != byte_2275) goto advance_direction_index_2;
    value = own_colony_index;
    if (direction_index != value) goto read_direction_index_2;
    if (own_colony_distance == 0) goto advance_direction_index_2;
  read_direction_index_2:
    /* @casm form=imul */ record_offset = direction_index * 202;
    if ((ai_colony_production_bonus_flags_by_offset[(uint16_t)record_offset] & 64) == 0) goto advance_direction_index_2;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (int8_t)(ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
    if (value == direction_index) goto advance_direction_index_2;
    if (selected_cargo_type == 8) {
      value = (/* @casm order=rtl */ get_difficulty_multiplier());
      auxiliary = value;
      value = (int8_t)cargo_counts[8];
      record_offset = selected_colony_offset;
      value += (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->stock[8];
      if (value > auxiliary) goto advance_direction_index_2;
    }
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    int16_t lookup_x_5 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_5 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_5, lookup_y_5));
    other_colony_index = value;
    value = (/* @casm order=rtl */ get_difficulty_multiplier());
    difficulty_multiplier = value;
    mission_eligible = 1;
    /* @casm form=sub-zero */ value = 0;
    candidate_score = value;
    table_index = value;
    /* @casm branch=near pad=nop2 */ goto check_table_index_6;
  check_candidate_selection_4:
    if (candidate_selection < 0) goto read_unit_index_27;
    (/* @casm order=rtl */ select_colony(candidate_selection));
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 80;
    /* @casm branch=near */ goto assign_unit_order_destination_2;
  read_sorted_list_reindex_2:
    value = sorted_list_reindex(unit_index, 0);
    table_index = value;
    dos_stack_push16((ai_last_cargo_amount));
    dos_stack_push16(value);
    int16_t arg_26_0 = (int16_t)dos_stack_pop16();
    int16_t arg_26_1 = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ ovl_04_thunk_1A2E__far_191F_0A2E(arg_26_0, arg_26_1));
    table_offset = nation;
    table_offset <<= 4;
    record_offset = table_index;
    value = (uint8_t)((ai_mission_cargo_prices[record_offset + table_offset]));
    { /* @casm wide=dx:ax */ int32_t product_9 = (int32_t)value * (int16_t)(ai_last_cargo_amount); value = (int16_t)product_9; secondary = (int16_t)(product_9 >> 16); }
    /* @casm wide=dx:ax */ int32_t first_delta = (int32_t)value;
    table_offset = selected_player_offset;
#ifdef __CASM__
    (*(int32_t *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0x2a)) += first_delta;
    record_offset <<= 2;
    table_offset += record_offset;
    (*(int32_t *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0x7c)) += first_delta;
    value = nibble_table_base;
    /* @casm wide=dx:ax */ int32_t second_delta = (int32_t)value;
    (*(int32_t *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0xbc)) += second_delta;
#else
    ((casm_u_i32 *)(void *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0x2a))->v += first_delta;
    record_offset <<= 2;
    table_offset += record_offset;
    ((casm_u_i32 *)(void *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0x7c))->v += first_delta;
    value = nibble_table_base;
    int32_t second_delta = (int32_t)value;
    ((casm_u_i32 *)(void *)(casm_ds_u8_ptr((uint16_t)(table_offset)) + 0xbc))->v += second_delta;
#endif
  read_unit_index_27:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_holds_occupied_by_offset[(uint16_t)record_offset] != 0) goto read_sorted_list_reindex_2;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_holds_occupied_by_offset[(uint16_t)record_offset] = 0;
  read_unit_index_28:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm loc=al */ uint8_t byte_2350 = (uint8_t)((uint8_t)((uint8_t)(ai_unit_holds_occupied_by_offset[(uint16_t)record_offset])));
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] == byte_2350) goto dispatch_alternate_order;
  check_cargo_count:
    /* @casm branch=near */ if (byte_2350 > 1) goto dispatch_alternate_order;
  check_mission_scoring_flag_17:
    if (mission_scoring_flag == 0) goto check_mission_scoring_flag_18;
    (/* @casm order=rtl */ notify_flag_mirror(6006, 0, 0, 0));
  check_mission_scoring_flag_18:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6008, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_special_sprite_flag_3;
  check_unit_type_2:
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_special_sprite_flag_3;
  check_cargo_candidate_flag_2:
    if (cargo_candidate_flag != 0) goto check_capability_threshold;
    /* @casm branch=near */ if (cargo_selection_flag == 0) goto check_special_sprite_flag_3;
  check_capability_threshold:
    /* @casm branch=near */ if (capability_threshold != 0) goto check_special_sprite_flag_3;
  check_special_sprite_flag_2:
    /* @casm branch=near */ if (special_sprite_flag != 0) goto check_special_sprite_flag_3;
  set_candidate_selection_4:
    value = -1;
    candidate_selection = value;
    selected_score = value;
    direction_index = 0;
  read_direction_index_3:
    record_offset = direction_index;
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if ((int16_t)((*(uint16_t *)((uint8_t *)ai_candidate_key_words + record_offset))) >= 0) goto check_candidate_attribute_4;
    /* @casm branch=near */ goto advance_direction_index_3;
  check_candidate_attribute_4:
    record_offset = value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    /* @casm branch=near */ if ((int8_t)ai_candidate_attribute_4_by_offset[(uint16_t)record_offset] <= 0) goto advance_direction_index_3;
  select_colony_7:
    record_offset = value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    dos_stack_push16((*(uint16_t *)((uint8_t *)ai_candidate_key_words + record_offset)));
    table_offset = record_offset;
    int16_t colony_to_select_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ select_colony(colony_to_select_2));
    value = (*(uint16_t *)((uint8_t *)ai_candidate_priority_words + table_offset));
    candidate_score = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (int8_t)(ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
    if (value == current_colony_flag_id) goto advance_direction_index_3;
    record_offset = selected_colony_offset;
    if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 2) != 0) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 16) goto advance_direction_index_3;
    }
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]));
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]));
    dos_stack_push16(value);
    int16_t distance_x1_5 = (int16_t)dos_stack_pop16();
    int16_t distance_y1_5 = (int16_t)dos_stack_pop16();
    int16_t distance_x2_5 = (int16_t)dos_stack_pop16();
    int16_t distance_y2_5 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1_5, distance_y1_5, distance_x2_5, distance_y2_5));
    auxiliary = value;
    auxiliary >>= 2;
    /* @casm form=inc */ ++auxiliary;
    value = candidate_score;
    value = value / auxiliary;
    candidate_score = value;
    if (value < selected_score) goto advance_direction_index_3;
    if (cargo_candidate_flag == 0) {
      record_offset = direction_index;
      value = record_offset;
      record_offset <<= 1;
      record_offset += value;
      record_offset <<= 1;
      if (ai_candidate_attribute_5_by_offset[(uint16_t)record_offset] == 0) goto advance_direction_index_3;
    }
    value = candidate_score;
    selected_score = value;
    value = direction_index;
    candidate_selection = value;
  advance_direction_index_3:
    /* @casm form=inc */ ++direction_index;
    /* @casm branch=near */ if (direction_index < 16) goto read_direction_index_3;
  check_candidate_selection_5:
    /* @casm branch=near */ if (candidate_selection < 0) goto check_special_sprite_flag_3;
  read_candidate_selection_4:
    record_offset = candidate_selection;
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    value = (int8_t)(ai_candidate_attribute_4_by_offset[(uint16_t)record_offset]);
    /* @casm form=imul */ table_offset = unit_index * 28;
    auxiliary = (uint8_t)(ai_unit_holds_occupied_by_offset[(uint16_t)table_offset]);
    secondary = record_offset;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)table_offset]);
    table_offset = record_offset;
    record_offset <<= 1;
    record_offset += table_offset;
    record_offset <<= 1;
    record_offset += table_offset;
    record_offset <<= 1;
    table_offset = value;
    value = (uint8_t)(ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset]);
    record_offset = table_offset;
    table_offset -= value;
    table_offset += auxiliary;
    if (table_offset < 0) {
      /* @casm form=sub-zero */ table_offset = 0;
    }
    previous_table_offset = table_offset;
    destination_offset = secondary;
    value = table_offset;
    { /* @casm wide=dx:ax */ int32_t product_10 = (int32_t)value * (int16_t)(*(uint16_t *)((uint8_t *)ai_candidate_priority_words + destination_offset)); value = (int16_t)product_10; secondary = (int16_t)(product_10 >> 16); }
    value = value / record_offset;
    (*(uint16_t *)((uint8_t *)ai_candidate_priority_words + destination_offset)) = value;
    /* @casm loc=al */ uint8_t byte_2487 = (uint8_t)((uint8_t)((uint8_t)(previous_table_offset)));
    ai_candidate_attribute_4_by_offset[(uint16_t)destination_offset] = byte_2487;
    (/* @casm order=rtl */ select_colony((int16_t)(*(uint16_t *)((uint8_t *)ai_candidate_key_words + destination_offset))));
    if (previous_table_offset == 0) {
      (*(uint16_t *)((uint8_t *)ai_candidate_key_words + destination_offset)) = 65535;
    }
    if (mission_scoring_flag == 0) goto read_selected_colony_offset_9;
    dos_stack_push16(0);
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    /* @casm form=lea */ value = record_offset + 0x2;
    dos_stack_push16(value);
    int16_t notification_id = (int16_t)dos_stack_pop16();
    int16_t notification_arg_a = (int16_t)dos_stack_pop16();
    int16_t notification_arg_b = (int16_t)dos_stack_pop16();
    int16_t notification_arg_c = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ notify_flag_mirror(notification_id, notification_arg_a, notification_arg_b, notification_arg_c));
  read_selected_colony_offset_9:
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 53;
    /* @casm branch=near */ goto assign_unit_order_destination_2;
  check_special_sprite_flag_3:
    /* @casm branch=near */ if (special_sprite_flag != 0) goto finalize_order;
  read_unit_index_29:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_mission_scoring_flag_19;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_mission_scoring_flag_19;
    if (capability_threshold != 0) goto check_mission_scoring_flag_19;
    if (selected_cargo_type >= 0) goto check_mission_scoring_flag_19;
    if (cargo_selection_flag == 0) goto check_mission_scoring_flag_19;
    if (special_sprite_flag != 0) goto check_mission_scoring_flag_19;
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 32) != 0) goto dispatch_alternate_order;
  check_periodic_order: ;
    /* @casm loc=al */ uint8_t byte_2527 = (uint8_t)((uint8_t)((uint8_t)(unit_index)));
    byte_2527 += (uint8_t)(ai_game_event_flags);
    /* @casm branch=near */ if ((byte_2527 & 31) == 0) goto dispatch_alternate_order;
  check_mission_scoring_flag_19:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6012, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 12) goto check_mission_scoring_flag_20;
  check_unit_cargo_hold_4:
    /* @casm branch=near */ if (ai_unit_cargo_hold_4_by_offset[(uint16_t)record_offset] == 0) goto check_own_colony_distance_5;
  set_candidate_selection_5:
    candidate_selection = -1;
    selected_score = 9999;
    direction_index = 0;
    /* @casm pad=nop */ goto read_tribe_count;
  read_set_colony_by_route_2:
    value = set_colony_by_route(direction_index);
    record_offset = selected_tribe_offset;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    int16_t lookup_x_6 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_6 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_6, lookup_y_6));
    if (value != candidate_colony_index) goto advance_direction_index_4;
    record_offset = selected_tribe_offset;
    value = (/* @casm order=rtl stage=after-push */ calc_weighted_distance_a(unit_x, unit_y, (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x), (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y)));
    target_colony_distance = value;
    record_offset = selected_tribe_offset;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->state))) & 4);
    tribe_state_flag = value;
    if (/* @casm form=or */ value != 0) {
      value = target_colony_distance;
      value >>= 1;
      if (value < 1) {
        value = 1;
      }
      target_colony_distance = value;
    }
    value = target_colony_distance;
    if (selected_score <= value) goto advance_direction_index_4;
    auxiliary = direction_index;
    candidate_selection = auxiliary;
    selected_score = value;
  advance_direction_index_4:
    /* @casm form=inc */ ++direction_index;
  read_tribe_count:
    value = tribe_count;
    /* @casm branch=near */ if (direction_index < value) goto read_set_colony_by_route_2;
  check_candidate_selection_6:
    /* @casm branch=near */ if (candidate_selection < 0) goto delete_unit_from_array_2;
  read_set_colony_by_route_3:
    value = (/* @casm order=rtl */ set_colony_by_route(candidate_selection));
    record_offset = selected_tribe_offset;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 52;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  check_own_colony_distance_5:
    if (own_colony_distance != 0) goto read_unit_index_31;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset] >= 0) goto read_unit_index_30;
    /* @casm loc=al */ uint8_t byte_2594 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    ai_unit_colony_id_by_offset[(uint16_t)record_offset] = byte_2594;
  read_unit_index_30: ;
    /* @casm loc=al */ uint8_t byte_2597 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (/* @casm form=dir-rm */ ai_unit_colony_id_by_offset[(uint16_t)record_offset] != byte_2597) goto read_unit_index_31;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 85;
    /* @casm branch=near pad=nop */ goto apply_selected_mission;
  read_unit_index_31:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset] < 0) goto read_candidate_colony_index_2;
    value = (int8_t)(ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
    dos_stack_push16(value);
  select_colony_8: ;
    int16_t colony_to_select_3 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ select_colony(colony_to_select_3));
    /* @casm branch=near */ goto read_selected_colony_offset_9;
  read_candidate_colony_index_2:
    value = candidate_colony_index;
    /* @casm branch=near */ if (secondary_colony_index != value) goto delete_unit_from_array_2;
  read_unit_index_32: ;
    /* @casm loc=al */ uint8_t byte_2615 = (uint8_t)((uint8_t)((uint8_t)(own_colony_index)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_colony_id_by_offset[(uint16_t)record_offset] = byte_2615;
  select_own_colony:
    dos_stack_push16(own_colony_index);
    /* @casm pad=nop */ goto select_colony_8;
  check_mission_scoring_flag_20:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6017, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 10) goto check_mission_scoring_flag_21;
  check_own_colony_distance_6:
    if (own_colony_distance != 0) goto read_candidate_colony_index_3;
    /* @casm loc=al */ uint8_t loot_amount = 100;
    value = loot_amount * ai_unit_loot_type_by_offset[record_offset];
    loot_value = value;
    /* @casm form=sub-zero */ secondary = 0;
    record_offset = selected_player_offset;
#ifdef __CASM__
    (*(int32_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x2a)) += (int32_t)casm_make32((uint16_t)secondary, (uint16_t)value);
#else
    ((casm_u_i32 *)(void *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x2a))->v += (int32_t)casm_make32((uint16_t)secondary, (uint16_t)value);
#endif
    if ((game_options_low_byte & 1) != 0) goto delete_unit_from_array_2;
    value = get_type_value_b_cached(nation);
    draw_related_18628(0, value);
    record_offset = nation;
    record_offset <<= 1;
    (/* @casm order=rtl stage=after-push */ draw_related_18628(1, (*(uint16_t *)((uint8_t *)ai_nation_name_ids + record_offset))));
    (/* @casm order=rtl */ report_tile_coordinate(0, (int32_t)(uint16_t)loot_value));
    dos_stack_push16(2);
    dos_stack_push16(0x1786);
    int16_t arg_32_0 = (int16_t)dos_stack_pop16();
    int16_t arg_32_1 = (int16_t)dos_stack_pop16();
    (/* @casm stage=after-push */ turn_overlay_status_text(arg_32_0, arg_32_1));
  delete_unit_from_array_2:
    value = delete_unit_from_array(unit_index);
    /* @casm branch=near pad=nop */ goto return_result;
  read_candidate_colony_index_3:
    value = candidate_colony_index;
    /* @casm branch=near */ if (secondary_colony_index == value) goto select_own_colony;
  read_unit_index_33:
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    value = unit_index;
    unit_chain_index = value;
    dos_stack_push16(value);
    dos_stack_push16(nation);
    int16_t search_nation = (int16_t)dos_stack_pop16();
    int16_t search_unit = (int16_t)dos_stack_pop16();
    int16_t search_x = (int16_t)dos_stack_pop16();
    int16_t search_y = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_nearest_unit_for_planner(search_nation, search_unit, search_x, search_y));
    unit_index = value;
    if (/* @casm form=or */ value < 0) goto read_unit_chain_index_4;
    /* @casm form=imul */ record_offset = value * 28;
    value = (uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]));
    dos_stack_push16(value);
    table_offset = record_offset;
    int16_t lookup_x_7 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_7 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_7, lookup_y_7));
    if (value != candidate_colony_index) goto read_unit_chain_index_4;
    value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)table_offset]);
    adjacent_x = value;
    value = (uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)table_offset]));
    adjacent_y = value;
    value = unit_chain_index;
    unit_index = value;
    dos_stack_push16(adjacent_y);
    secondary = 33;
    record_offset = adjacent_x;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  read_unit_chain_index_4:
    value = unit_chain_index;
    unit_index = value;
    value = (/* @casm order=rtl */ dispatch_evaluate_ai_tile(unit_x, unit_y, nation, 0));
    /* @casm branch=near */ if (value == display_lookup_primary_index) goto delete_unit_from_array_2;
  check_mission_scoring_flag_21:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6034, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 3) goto check_mission_scoring_flag_22;
  set_candidate_selection_6:
    candidate_selection = -1;
    selected_score = -999;
    direction_index = 0;
    /* @casm pad=nop */ goto read_tribe_count_2;
  get_2d_table_word_3:
    value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, (int16_t)(ai_human_nation_word)));
    if (value < 75) goto read_colony_flag_byte_get;
  advance_direction_index_5:
    /* @casm form=inc */ ++direction_index;
  read_tribe_count_2:
    value = tribe_count;
    /* @casm branch=near */ if (direction_index >= value) goto check_candidate_selection_7;
  read_set_colony_by_route_4:
    value = set_colony_by_route(direction_index);
    record_offset = selected_tribe_offset;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    int16_t lookup_x_8 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_8 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_8, lookup_y_8));
    if (value != candidate_colony_index) goto advance_direction_index_5;
    record_offset = selected_tribe_offset;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->mission))) & 15);
    if (value != nation) goto read_selected_tribe_offset_2;
    record_offset = selected_player_offset;
    if ((int16_t)((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x2c))) > (int16_t)(0x0)) goto get_2d_table_word_3;
    /* @casm flags=reuse */ if ((int16_t)((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x2c))) < (int16_t)(0x0)) goto advance_direction_index_5;
    if ((*(uint16_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x2a)) >= 0x9c4) goto get_2d_table_word_3;
    /* @casm pad=nop */ goto advance_direction_index_5;
  read_colony_flag_byte_get:
    value = (/* @casm order=rtl */ colony_flag_byte_get(current_colony_id, (int16_t)(ai_human_nation_word)));
    if (((uint8_t)value & 32) == 0) goto advance_direction_index_5;
    record_offset = display_lookup_primary_index;
    /* @casm loc=al */ uint8_t byte_2735 = (uint8_t)((uint8_t)((uint8_t)((ai_nation_rebel_rank[record_offset]))));
    record_offset = nation;
    if (/* @casm form=dir-rm */ (uint8_t)((ai_nation_rebel_rank[record_offset])) >= byte_2735) goto advance_direction_index_5;
  read_selected_tribe_offset_2:
    record_offset = selected_tribe_offset;
    value = /* @casm form=imm16 */ ((uint8_t)((uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->state))) & 4);
    tribe_state_flag = value;
#ifdef __CASM__
    value = (uint16_t)(uintptr_t)&query_output_word;
    dos_stack_push16(value);
    dos_stack_push16(direction_index);
    int16_t arg_36_0 = (int16_t)dos_stack_pop16();
    int16_t arg_36_1 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ ovl_11_thunk_0316(arg_36_0, casm_ds_i16_ptr((uint16_t)(arg_36_1))));
#else
    query_output_word = 0;
    value = ovl_11_thunk_0316(direction_index, &query_output_word);
#endif
    route_query_result = value;
    if (/* @casm form=or */ value >= 0) {
      value = query_output_word;
#ifdef __CASM__
      value <<= 5;
#else
      value = (int16_t)((uint16_t)value << 5);
#endif
      tribe_trade_weight += value;
    }
    value = (/* @casm order=rtl */ get_2d_table_word(current_colony_id, nation));
    tribe_trade_weight = value;
    tribe_trade_weight <<= 3;
    record_offset = selected_tribe_offset;
    value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    value = (uint8_t)((uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x));
    dos_stack_push16(value);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    int16_t distance_x1_6 = (int16_t)dos_stack_pop16();
    int16_t distance_y1_6 = (int16_t)dos_stack_pop16();
    int16_t distance_x2_6 = (int16_t)dos_stack_pop16();
    int16_t distance_y2_6 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ calc_weighted_distance_a(distance_x1_6, distance_y1_6, distance_x2_6, distance_y2_6));
    auxiliary = value;
    /* @casm form=inc */ ++auxiliary;
    value = tribe_trade_weight;
    value = value / auxiliary;
    tribe_trade_weight = value;
    if (tribe_state_flag != 0) {
      value >>= 1;
      tribe_trade_weight += value;
    }
    value = tribe_trade_weight;
    /* @casm branch=near */ if (selected_score >= value) goto advance_direction_index_5;
  set_selected_score:
    selected_score = value;
    value = direction_index;
    candidate_selection = value;
    /* @casm branch=near pad=nop */ goto advance_direction_index_5;
  check_candidate_selection_7:
    if (candidate_selection >= 0) {
      value = (/* @casm order=rtl */ set_colony_by_route(candidate_selection));
      record_offset = selected_tribe_offset;
      value = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
      dos_stack_push16(value);
      record_offset = (uint8_t)((((struct Tribe *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
      value = unit_index;
      secondary = 74;
      /* @casm branch=near */ goto assign_unit_order_destination_2;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_type_by_offset[(uint16_t)record_offset] = 0;
  check_mission_scoring_flag_22:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6039, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 5) goto check_region_posture;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 2) goto check_mission_scoring_flag_23;
  check_region_posture:
    if (region_posture != 0) goto check_mission_scoring_flag_23;
    value = candidate_colony_index;
    if (secondary_colony_index != value) goto check_mission_scoring_flag_23;
    (/* @casm order=rtl */ select_colony(own_colony_index));
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 78;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  check_mission_scoring_flag_23:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6044, 0, 0, 0));
    }
    /* @casm branch=near */ if (tile_eligible == 0) goto check_mission_scoring_flag_24;
  read_unit_index_34:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_order_by_offset[(uint16_t)record_offset] == 11) goto finalize_order;
  read_unit_index_35:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((int8_t)ai_unit_cargo_hold_2_by_offset[(uint16_t)record_offset] >= 0) goto read_unit_index_36;
    dos_stack_push16(20);
    dos_stack_push16(1);
    table_offset = record_offset;
    int16_t random_min = (int16_t)dos_stack_pop16();
    int16_t random_max = (int16_t)dos_stack_pop16();
    /* @casm loc=al */ uint8_t random_hold = (uint8_t)(/* @casm stage=after-push */ random_in_range(random_min, random_max));
    /* @casm form=dec */ --random_hold;
    ai_unit_cargo_hold_2_by_offset[(uint16_t)table_offset] = random_hold;
  read_unit_index_36:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_cargo_hold_2_by_offset[(uint16_t)record_offset]);
    direction_index = value;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] != 56) goto read_colony_x_coords;
    if (/* @casm form=dir-rm */ (ai_mission_cargo_hold_1[record_offset]) == 0) goto read_colony_x_coords;
    /* @casm form=reuse-zero */ value = (uint8_t)((uint8_t)(ai_unit_goto_x_by_offset[(uint16_t)record_offset]));
    candidate_x = value;
    /* @casm form=reuse-zero */ value = (uint8_t)((uint8_t)(ai_unit_goto_y_by_offset[(uint16_t)record_offset]));
    /* @casm pad=nop */ goto set_candidate_y;
  read_colony_x_coords:
    record_offset = value;
    value = (int8_t)(colony_x_coords[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    value += unit_x;
    candidate_x = value;
    value = (int8_t)(colony_y_coords[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    value += unit_y;
  set_candidate_y:
    candidate_y = value;
    value = (/* @casm order=rtl */ check_bounds_2d(candidate_x, value));
    if (/* @casm form=or */ value == 0) goto check_mission_scoring_flag_24;
    value = candidate_x;
    value >>= 2;
    /* @casm form=imul */ table_offset = value * 18;
    record_offset = candidate_y;
    record_offset >>= 2;
    if (((uint8_t)((ai_mission_coarse_occupancy[record_offset + table_offset])) & 6) != 0) goto check_mission_scoring_flag_24;
    value = (/* @casm order=rtl */ find_colony_at_tile(candidate_x, candidate_y));
    if (value != candidate_colony_index) goto check_mission_scoring_flag_24;
    value = (/* @casm order=rtl */ check_tile_has_tribe(candidate_x, candidate_y));
    if (/* @casm form=or */ value >= 0) goto check_mission_scoring_flag_24;
    record_offset = direction_index;
    value = (int8_t)(colony_y_coords[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    auxiliary = value;
    value = (int8_t)(colony_x_coords[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    if (value < auxiliary) {
      value = auxiliary;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_cargo_hold_1_by_offset[(uint16_t)record_offset] = (uint8_t)value;
    if ((uint8_t)ai_unit_cargo_hold_0_by_offset[(uint16_t)record_offset] > 8) {
      ai_unit_cargo_hold_0_by_offset[(uint16_t)record_offset] -= 8;
    }
    dos_stack_push16(candidate_y);
    value = unit_index;
    secondary = 56;
  read_candidate_x:
    record_offset = candidate_x;
    /* @casm branch=near pad=nop */ goto assign_unit_order_destination_2;
  check_mission_scoring_flag_24:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6049, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_37;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto check_mission_scoring_flag_25;
  read_unit_index_37:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm form=lea */ value = (int16_t)(record_offset + (COL_PATCH_UNIT_DS_BASE + 2));
    table_offset = value;
    auxiliary = record_offset;
    /* @casm form=sub-zero */ record_offset = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(table_offset))));
    secondary = record_offset;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    record_offset += secondary;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto check_mission_scoring_flag_25;
    record_offset = auxiliary;
    if ((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset] < 0) goto check_mission_scoring_flag_25;
    value = (int8_t)(ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
    dos_stack_push16(value);
    destination_offset = table_offset;
    int16_t colony_to_select_4 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ select_colony(colony_to_select_4));
    record_offset = selected_colony_offset;
    if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x4) == 0) goto check_mission_scoring_flag_25;
    if ((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1e)) != 0x0) goto find_colony_at_tile_6;
    if ((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(destination_offset)))) == 0x4) goto check_mission_scoring_flag_25;
  find_colony_at_tile_6:
    value = (uint8_t)(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 1));
    dos_stack_push16(value);
    value = (uint8_t)((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)))));
    dos_stack_push16(value);
    int16_t lookup_x_9 = (int16_t)dos_stack_pop16();
    int16_t lookup_y_9 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ find_colony_at_tile(lookup_x_9, lookup_y_9));
    if (value != candidate_colony_index) goto check_mission_scoring_flag_25;
    record_offset = selected_colony_offset;
    (((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags &= 251;
    if (!((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra == 0)) {
      /* @casm form=dec */ --(((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->defense_extra;
    }
    record_offset = selected_colony_offset;
    value = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->y);
    dos_stack_push16(value);
    record_offset = (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->x);
    value = unit_index;
    secondary = 87;
    /* @casm branch=near pad=nop2 */ goto assign_unit_order_destination_2;
  check_mission_scoring_flag_25:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6054, 0, 0, 0));
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 2) goto read_unit_index_38;
  check_tile_eligible_5:
    if (tile_eligible != 0) goto read_unit_index_38;
    mission_eligible = 1;
    if (trade_query_result < 0) goto check_nearest_colony;
    value = (/* @casm order=rtl */ set_colony_by_route(trade_query_result));
    value = (/* @casm order=rtl */ colony_ship_type_get(current_colony_id));
    colony_ship_type = value;
    if (value < trade_query_range) goto check_nearest_colony;
    if (percent_tier >= 3) goto check_nearest_colony;
    mission_eligible = 0;
  check_nearest_colony:
    if (nearest_colony < 0) goto check_mission_eligible_3;
    (/* @casm order=rtl */ select_colony(nearest_colony));
    /* @casm loc=al */ uint8_t byte_2962 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    record_offset = selected_colony_offset;
    if (/* @casm form=dir-rm */ (((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation == byte_2962) goto check_mission_eligible_3;
    if (nearest_colony_range >= 3) goto check_mission_eligible_3;
    mission_eligible = 0;
  check_mission_eligible_3:
    if (mission_eligible == 0) goto read_unit_index_38;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 9;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 82;
    /* @casm branch=near pad=nop2 */ goto finalize_order;
  read_unit_index_38:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 0) goto check_mission_scoring_flag_26;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 10) goto check_mission_scoring_flag_26;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto check_mission_scoring_flag_26;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 6) goto check_mission_scoring_flag_26;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 11) goto find_adjacent_colony_owner_2;
    /* @casm loc=al */ uint8_t byte_2980 = (uint8_t)((uint8_t)((uint8_t)(unit_x)));
    if (/* @casm form=dir-rm */ ai_unit_goto_x_by_offset[(uint16_t)record_offset] != byte_2980) goto find_adjacent_colony_owner_2;
    /* @casm loc=al */ uint8_t byte_2982 = (uint8_t)((uint8_t)((uint8_t)(unit_y)));
    if (/* @casm form=dir-rm */ ai_unit_goto_y_by_offset[(uint16_t)record_offset] == byte_2982) goto check_mission_scoring_flag_26;
  find_adjacent_colony_owner_2:
    value = (/* @casm order=rtl */ find_adjacent_colony_owner(unit_x, unit_y, nation));
    /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto finalize_order;
  check_mission_scoring_flag_26:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6059, 0, 0, 0));
    }
    local_priority_flag = 0;
    value = (/* @casm order=rtl */ dispatch_evaluate_ai_tile(unit_x, unit_y, nation, 1));
    if (/* @casm form=or */ value < 0) goto set_local_priority_flag;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_39;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index_40;
  read_unit_index_39:
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if (ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] != 0) goto read_unit_index_40;
  set_local_priority_flag:
    local_priority_flag = 1;
  read_unit_index_40:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_41;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto read_unit_index_41;
    if ((game_options_low_byte & 1) == 0) goto read_unit_index_41;
    local_priority_flag = 0;
  read_unit_index_41:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_mission_scoring_flag_27;
  check_unit_type_3:
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_mission_scoring_flag_27;
  check_local_priority_flag_2:
    /* @casm branch=near */ if (local_priority_flag == 0) goto check_mission_scoring_flag_27;
  read_capability_four_2:
    value = capability_four;
    value += capability_three;
    /* @casm flags=reuse */ if (value != 0) goto check_mission_flags_2;
    /* @casm branch=near */ goto check_mission_scoring_flag_27;
  check_mission_flags_2:
    /* @casm branch=near */ if ((*(int16_t *)mission_flags) != 0) goto check_mission_scoring_flag_27;
  check_game_options_low_byte_3:
    /* @casm branch=near */ if ((game_options_low_byte & 1) != 0) goto check_mission_scoring_flag_27;
  check_unit_flags:
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 16) != 0) goto random_in_range_5;
  random_in_range_4:
    dos_stack_push16(16);
    dos_stack_push16(0);
    table_offset = record_offset;
    int16_t random_min_2 = (int16_t)dos_stack_pop16();
    int16_t random_max_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ random_in_range(random_min_2, random_max_2));
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto check_mission_scoring_flag_27;
  read_map_size_x:
    value = map_size_x;
    value -= 3;
    value = (/* @casm order=rtl */ random_in_range(2, value));
    candidate_x = value;
    value = map_size_y;
    value -= 3;
    value = (/* @casm order=rtl */ random_in_range(2, value));
    candidate_y = value;
    value = (/* @casm order=rtl */ check_tile_is_ocean(candidate_x, value));
    if (/* @casm form=or */ value == 0) goto check_mission_scoring_flag_27;
    /* @casm loc=al */ uint8_t byte_3052 = (uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(candidate_x, candidate_y))));
    /* @casm form=dec */ --byte_3052;
    /* @casm flags=reuse */ if (byte_3052 != 0) goto check_mission_scoring_flag_27;
    value = (/* @casm order=rtl */ calc_weighted_distance_a(unit_x, unit_y, candidate_x, candidate_y));
    if (value < 8) goto check_mission_scoring_flag_27;
    ai_unit_flags_by_offset[(uint16_t)table_offset] |= 16;
    dos_stack_push16(candidate_y);
    value = unit_index;
    secondary = 68;
    /* @casm branch=near pad=nop */ goto read_candidate_x;
  random_in_range_5:
    value = (/* @casm order=rtl */ random_in_range(0, 48));
    if (/* @casm form=or */ value != 0) goto check_mission_scoring_flag_27;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_flags_by_offset[(uint16_t)record_offset] &= 239;
  check_mission_scoring_flag_27:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6064, 0, 0, 0));
    }
    selected_score = -999;
    next_direction = 8;
    direction_index = 0;
    /* @casm branch=near */ goto check_direction_index_2;
  read_unit_index_42:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 5) goto check_tile_eligible_6;
    value = (/* @casm order=rtl */ random_in_range(1, 8));
    candidate_score = value;
    if (tile_flag_40 == 0) goto check_tile_flag_mask;
    value = (/* @casm order=rtl */ screen_read_a(candidate_x, candidate_y));
    if (((uint8_t)value & 64) == 0) goto check_tile_flag_mask;
    if (((uint8_t)direction_index & 1) != 0) goto check_tile_flag_mask;
    candidate_score += 2;
    /* @casm branch=near */ goto check_candidate_terrain;
  check_tile_flag_mask:
    if (tile_flag_mask == 0) goto read_candidate_terrain;
    /* @casm loc=al */ uint8_t byte_3089 = (uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_b(candidate_x, candidate_y))));
    /* @casm branch=near */ if ((byte_3089 & 10) != 0) goto advance_candidate_score;
  read_candidate_terrain:
    record_offset = candidate_terrain;
    record_offset <<= 4;
    value = (uint8_t)((ai_terrain_movement_cost[record_offset]));
    auxiliary = value;
    value <<= 1;
    value += auxiliary;
  adjust_candidate_score_6:
    candidate_score -= value;
    /* @casm branch=near pad=nop */ goto check_candidate_terrain;
  check_tile_eligible_6:
    if (tile_eligible == 0) goto read_unit_index_43;
    value = random_in_range(1, 4);
    dos_stack_push16(candidate_y);
    dos_stack_push16(candidate_x);
    table_offset = value;
    int16_t tile_read_x = (int16_t)dos_stack_pop16();
    int16_t tile_read_y = (int16_t)dos_stack_pop16();
    value = /* @casm form=imm16 */ ((uint8_t)((/* @casm stage=after-push */ screen_read_d(tile_read_x, tile_read_y))) & 15);
    table_offset += value;
    table_offset >>= 1;
    candidate_score = table_offset;
    /* @casm branch=near pad=nop */ goto check_candidate_terrain;
  read_unit_index_43:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_owner_by_offset[(uint16_t)record_offset]);
    /* @casm branch=near */ if ((value & -16) != 0) goto random_in_range_8;
  check_terrain_25_or_26:
    /* @casm branch=near */ if (terrain_25_or_26 != 0) goto random_in_range_8;
  read_unit_type:
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if (((uint8_t)((ai_mission_unit_type_flags[record_offset])) & 32) != 0) goto random_in_range_6;
    if (((uint8_t)((ai_mission_unit_type_flags[record_offset])) & 16) == 0) goto random_in_range_7;
  random_in_range_6:
    value = (/* @casm order=rtl */ random_in_range(1, 3));
    candidate_score = value;
    if (tile_flag_40 == 0) goto check_tile_flag_mask_2;
    value = (/* @casm order=rtl */ screen_read_a(candidate_x, candidate_y));
    if (((uint8_t)value & 64) == 0) goto check_tile_flag_mask_2;
    if (((uint8_t)direction_index & 1) == 0) goto advance_candidate_score;
  check_tile_flag_mask_2:
    if (tile_flag_mask == 0) goto read_candidate_terrain_2;
    /* @casm loc=al */ uint8_t byte_3140 = (uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_b(candidate_x, candidate_y))));
    if ((byte_3140 & 10) == 0) goto read_candidate_terrain_2;
  advance_candidate_score:
    /* @casm form=inc */ ++candidate_score;
    /* @casm pad=nop */ goto check_candidate_terrain;
  read_candidate_terrain_2:
    record_offset = candidate_terrain;
    record_offset <<= 4;
    /* @casm loc=al init=uninit */ uint8_t terrain_score_byte;
    terrain_score_byte = ai_terrain_movement_cost[record_offset];
  read_terrain_score_byte:
    value = terrain_score_byte;
    /* @casm branch=near pad=nop */ goto adjust_candidate_score_6;
  random_in_range_7:
    value = (/* @casm order=rtl */ random_in_range(1, 3));
    candidate_score = value;
    if ((game_options_low_byte & 1) != 0) {
      record_offset = candidate_terrain;
      record_offset <<= 4;
      terrain_score_byte = ai_mission_terrain_defense[record_offset];
      goto read_terrain_score_byte;
    }
    record_offset = candidate_terrain;
    record_offset <<= 4;
    value = (uint8_t)((ai_mission_terrain_defense[record_offset]));
    goto adjust_candidate_score_7;
  random_in_range_8:
    value = (/* @casm order=rtl */ random_in_range(1, 5));
    candidate_score = value;
    if (tile_entity_index >= 0) {
      value = nation;
      if (neighbor_tribe_nation == value) goto check_candidate_terrain;
    }
    record_offset = candidate_terrain;
    record_offset <<= 4;
    value = (uint8_t)((ai_mission_terrain_defense[record_offset]));
    value <<= 2;
  adjust_candidate_score_7:
    candidate_score += value;
  check_candidate_terrain:
    if (candidate_terrain == 26) {
      candidate_score -= 16;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_44;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto set_selection_flag;
  read_unit_index_44:
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto set_selection_flag;
    value = (/* @casm order=rtl */ get_indian_nation_at_tile(candidate_x, candidate_y));
    if (/* @casm form=or */ value < 0) goto set_selection_flag;
    value = nation;
    if (neighbor_tribe_nation == value) {
      (/* @casm order=rtl */ select_colony(own_colony_index));
      record_offset = selected_colony_offset;
      if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x40) != 0) {
        candidate_score += 10;
        /* @casm pad=nop */ goto set_selection_flag;
      }
      if (((*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x1b)) & 0x4) != 0) {
        candidate_score += 6;
        goto set_selection_flag;
      }
      if (((((struct AiPlannerColony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->threat_flags & 16) == 0) goto set_selection_flag;
      candidate_score += 3;
      goto set_selection_flag;
    }
    candidate_score += 16;
  set_selection_flag:
    selection_flag = 0;
    if (tile_entity_index < 0) {
      value = (/* @casm order=rtl */ check_tile_has_tribe(candidate_x, candidate_y));
      /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto read_unit_index_49;
    }
    value = nation;
    /* @casm branch=near */ if (neighbor_tribe_nation == value) goto read_unit_index_49;
  check_neighbor_tribe_nation:
    /* @casm branch=near */ if (neighbor_tribe_nation < 4) goto read_colony_flag_byte_get_2;
  read_neighbor_tribe_nation:
    dos_stack_push16(value);
    auxiliary = neighbor_tribe_nation;
    auxiliary -= 4;
    dos_stack_push16(auxiliary);
    int16_t relationship_row_2 = (int16_t)dos_stack_pop16();
    int16_t relationship_column_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_2d_table_word(relationship_row_2, relationship_column_2));
    if (value < 75) {
      value = (/* @casm order=rtl */ colony_flag_byte_get(nation, neighbor_tribe_nation));
      if (((uint8_t)value & 2) == 0) goto advance_direction_index_6;
    }
    value = (/* @casm order=rtl */ colony_flag_byte_get(nation, neighbor_tribe_nation));
    if (((uint8_t)value & 2) != 0) {
#ifdef __CASM__
      candidate_score <<= 1;
#else
      candidate_score = (int16_t)((uint16_t)candidate_score << 1);
#endif
    }
    table_offset = nation;
    table_offset <<= 4;
    record_offset = candidate_colony_index;
    if ((uint8_t)((ai_mission_region_owned_colonies[record_offset + table_offset])) == 0) goto advance_direction_index_6;
    /* @casm branch=near */ goto read_unit_index_46;
  advance_direction_index_6:
    /* @casm form=inc */ ++direction_index;
  check_direction_index_2:
    /* @casm branch=near */ if (direction_index >= 8) goto check_mission_scoring_flag_28;
  read_direction_index_4:
    record_offset = direction_index;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += unit_y;
    candidate_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += unit_x;
    candidate_x = value;
    dos_stack_push16(value);
    int16_t bounds_x_4 = (int16_t)dos_stack_pop16();
    int16_t bounds_y_4 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_4, bounds_y_4));
    if (/* @casm form=or */ value == 0) goto advance_direction_index_6;
    value = (/* @casm order=rtl */ get_terrain_type_ex(candidate_x, candidate_y));
    candidate_terrain = value;
    if (value == 25) goto check_is_ship_7;
    if (value != 26) goto read_read_visitor_nibble_hi;
  check_is_ship_7:
    if (is_ship == 0) goto advance_direction_index_6;
    /* @casm loc=al */ uint8_t byte_3259 = (uint8_t)((uint8_t)((/* @casm order=rtl */ screen_read_c_nibble(candidate_x, candidate_y))));
    /* @casm form=dec */ --byte_3259;
    /* @casm flags=reuse */ if (byte_3259 != 0) goto advance_direction_index_6;
  read_read_visitor_nibble_hi:
    value = (int8_t)(/* @casm order=rtl */ read_visitor_nibble_hi(candidate_x, candidate_y));
    neighbor_tribe_nation = value;
    value = candidate_x;
    secondary = candidate_y;
    value = find_or_report_unit_at_tile(value, secondary);
    tile_entity_index = value;
    if (terrain_25_or_26 == 0) goto check_is_ship_8;
    if (is_ship != 0) goto check_is_ship_8;
    if (/* @casm form=or */ value < 0) goto check_is_ship_8;
    value = nation;
    /* @casm branch=near */ if (neighbor_tribe_nation != value) goto advance_direction_index_6;
  check_is_ship_8:
    /* @casm branch=near */ if (is_ship == 0) goto read_unit_index_42;
  check_candidate_terrain_2:
    /* @casm branch=near */ if (candidate_terrain == 25) goto read_unit_index_42;
  check_candidate_terrain_3:
    /* @casm branch=near */ if (candidate_terrain == 26) goto read_unit_index_42;
  get_indian_nation_at_tile_2:
    value = (/* @casm order=rtl */ get_indian_nation_at_tile(candidate_x, candidate_y));
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto advance_direction_index_6;
  read_unit_index_45:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near pad=nop */ goto advance_direction_index_6;
  read_colony_flag_byte_get_2:
    value = (/* @casm order=rtl */ colony_flag_byte_get(value, neighbor_tribe_nation));
    if (((uint8_t)value & 64) == 0) goto check_game_options_low_byte_4;
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 16) goto check_game_options_low_byte_4;
    /* @casm form=imul */ record_offset = tile_entity_index * 28;
#ifdef __CASM__
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 16) goto advance_direction_index_6;
#else
    if (tile_entity_index < 0 || ai_unit_type_by_offset[(uint16_t)record_offset] != 16) goto advance_direction_index_6;
#endif
  check_game_options_low_byte_4:
    if ((game_options_low_byte & 1) == 0) goto read_unit_index_46;
    if (neighbor_tribe_nation < 4) {
      /* @casm form=imul */ record_offset = neighbor_tribe_nation * 52;
      if ((uint8_t)((ai_mission_player_control[record_offset])) == 0) goto read_unit_index_46;
    }
    /* @casm branch=near */ if (neighbor_tribe_nation < 4) goto advance_direction_index_6;
  read_unit_index_46:
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    /* @casm branch=near */ if (ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] == 0) goto advance_direction_index_6;
  set_selection_flag_2:
    value = 1;
    selection_flag = value;
    prior_selection_flag = value;
    value = (/* @casm order=rtl */ resolve_attack_planner_result(unit_index, candidate_x, candidate_y, 0, 0));
    attack_score = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(tile_entity_index, 2));
    if (value < 1) {
      value = 1;
      goto set_scan_offset_or_divisor;
    }
    value = (/* @casm order=rtl */ get_unit_type_capability(tile_entity_index, 2));
  set_scan_offset_or_divisor:
    scan_offset_or_divisor = value;
    value = (/* @casm order=rtl */ get_unit_type_capability(tile_entity_index, 0));
    /* @casm form=inc */ ++value;
    value = value / scan_offset_or_divisor;
    { /* @casm wide=dx:ax */ int32_t product_11 = (int32_t)value * attack_score; value = (int16_t)product_11; secondary = (int16_t)(product_11 >> 16); }
    attack_score = value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    /* @casm loc=cl */ uint8_t divisor = ai_unit_construction_hammer_base[record_offset];
    divisor -= 1;
    /* @casm loc=al */ uint8_t underflow_mask = (uint8_t)(-(int16_t)(divisor >= (uint8_t)255));
    underflow_mask = (uint8_t)~underflow_mask;
    divisor &= underflow_mask;
    divisor += 1;
    auxiliary = divisor;
    value = attack_score;
    value = value / auxiliary;
    attack_score = value;
    order_choice_flag = 0;
    value = (/* @casm order=rtl */ get_indian_nation_at_tile(candidate_x, candidate_y));
    if (/* @casm form=or */ value < 0) goto get_european_at_tile_2;
    value = 3;
    { /* @casm wide=dx:ax */ int32_t product_12 = (int32_t)value * attack_score; value = (int16_t)product_12; secondary = (int16_t)(product_12 >> 16); }
    attack_score = value;
    order_choice_flag = 1;
  get_european_at_tile_2:
    value = (/* @casm order=rtl */ get_european_at_tile(candidate_x, candidate_y));
    if (/* @casm form=or */ value >= 0) {
      attack_score <<= 1;
      order_choice_flag = 1;
    }
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] != 11) goto read_display_lookup_secondary_index;
    if (order_choice_flag != 0) goto read_display_lookup_secondary_index;
    attack_score = 0;
  read_display_lookup_secondary_index:
    value = display_lookup_secondary_index;
    if (nation != value) goto read_unit_index_47;
    if (order_choice_flag != 0) goto read_unit_index_47;
    if (own_colony_distance != 0) goto read_unit_index_47;
    attack_score >>= 1;
  read_unit_index_47:
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if (((uint8_t)((ai_mission_unit_type_flags[record_offset])) & 16) == 0) goto read_unit_index_48;
    if (region_posture != 4) goto read_unit_index_48;
    value = 3;
    { /* @casm wide=dx:ax */ int32_t product_13 = (int32_t)value * attack_score; value = (int16_t)product_13; secondary = (int16_t)(product_13 >> 16); }
    attack_score = value;
  read_unit_index_48:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 1) goto get_indian_nation_at_tile_3;
    /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 4) goto check_attack_score;
  get_indian_nation_at_tile_3:
    value = (/* @casm order=rtl */ get_indian_nation_at_tile(candidate_x, candidate_y));
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto check_attack_score;
  get_unit_type_capability_2:
    value = (/* @casm order=rtl */ get_unit_type_capability(tile_entity_index, 11));
    target_capability_eleven = value;
    if (/* @casm form=or */ value == 0) goto check_attack_score;
    value = unit_index;
    unit_chain_index = value;
    /* @casm form=sub-zero */ value = 0;
    accumulated_score = value;
    neighbor_direction = value;
    /* @casm pad=nop */ goto check_neighbor_direction_2;
  read_neighbor_direction:
    record_offset = neighbor_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += candidate_y;
    neighbor_y = value;
    secondary = value;
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += candidate_x;
    neighbor_x = value;
    value = find_or_report_unit_at_tile(value, secondary);
    unit_index = value;
    if (/* @casm form=or */ value < 0) goto advance_neighbor_direction_3;
    /* @casm form=imul */ record_offset = value * 28;
    /* @casm loc=cl */ uint8_t byte_3415 = (uint8_t)((uint8_t)((uint8_t)(ai_unit_owner_by_offset[(uint16_t)record_offset])));
    byte_3415 &= 15;
    if (byte_3415 != (uint8_t)nation) goto advance_neighbor_direction_3;
    value = (/* @casm order=rtl */ get_unit_type_capability(value, 11));
    accumulated_score += value;
  advance_neighbor_direction_3:
    /* @casm form=inc */ ++neighbor_direction;
  check_neighbor_direction_2:
    if (neighbor_direction < 8) goto read_neighbor_direction;
    value = unit_chain_index;
    unit_index = value;
    value = accumulated_score;
    /* @casm branch=near */ if (target_capability_eleven >= value) goto advance_direction_index_6;
  check_attack_score:
    if (attack_score >= 1000) goto set_attack_score;
    if (attack_score >= 0) goto check_attack_score_2;
  set_attack_score:
    attack_score = 1000;
  check_attack_score_2:
    if (attack_score < 12) {
      /* @casm form=imul */ record_offset = unit_index * 28;
      if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto adjust_candidate_score_8;
      if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto adjust_candidate_score_8;
    }
    value = attack_score;
    if (value < 1) {
      value = 1;
    }
    value <<= 2;
    candidate_score += value;
  read_unit_index_49:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if ((int8_t)((ai_unit_last_contact_direction[record_offset])) < 0) goto set_neighbor_direction;
    if ((int8_t)((ai_unit_last_contact_direction[record_offset])) >= 8) goto set_neighbor_direction;
    value = (int8_t)((uint8_t)((uint8_t)((ai_unit_last_contact_direction[record_offset]))));
    value -= direction_index;
    scan_offset_or_divisor = value;
    if (/* @casm form=or */ value <= 0) goto read_unit_index_50;
    /* @casm pad=nop */ goto set_adjusted_score_readback;
  adjust_candidate_score_8:
    candidate_score -= 999;
    /* @casm pad=nop */ goto read_unit_index_49;
  read_unit_index_50:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (int8_t)((uint8_t)((uint8_t)((ai_unit_last_contact_direction[record_offset]))));
    value -= direction_index;
    value = ~value;
    /* @casm form=inc */ ++value;
  set_adjusted_score_readback:
    adjusted_score_readback = value;
    if (value > 4) {
      value -= 8;
      value = -value;
      adjusted_score_readback = value;
    }
    auxiliary = value;
    { /* @casm wide=dx:ax */ int32_t product_14 = (int32_t)value * auxiliary; value = (int16_t)product_14; secondary = (int16_t)(product_14 >> 16); }
    value <<= 1;
    candidate_score -= value;
  set_neighbor_direction:
    neighbor_direction = 0;
    /* @casm branch=near */ goto check_neighbor_direction_3;
  read_target_unit_index:
    /* @casm form=imul */ record_offset = target_unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    if (ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] != 0) {
      candidate_score -= 10;
    }
    value = target_unit_index;
    value = (get_unit_next_link(value));
  set_target_unit_index:
    target_unit_index = value;
    if (/* @casm form=or */ value >= 0) goto read_target_unit_index;
  read_unit_index_51:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto advance_neighbor_direction_4;
  check_unit_type_4:
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto advance_neighbor_direction_4;
  find_colony_at_coords_validated_2:
    value = (/* @casm order=rtl */ find_colony_at_coords_validated(neighbor_x, neighbor_y));
    neighbor_colony = value;
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto advance_neighbor_direction_4;
  read_colony_nation:
    /* @casm form=imul */ record_offset = value * 202;
    auxiliary = (uint8_t)(ai_colony_nation_by_offset[(uint16_t)record_offset]);
    neighbor_tribe_nation = auxiliary;
    score_percent = 0;
    dos_stack_push16(auxiliary);
    dos_stack_push16(nation);
    int16_t flag_nation = (int16_t)dos_stack_pop16();
    int16_t flag_other_nation = (int16_t)dos_stack_pop16();
    /* @casm loc=al */ uint8_t relationship_3515 = (uint8_t)((/* @casm stage=after-push */ colony_flag_byte_get(flag_nation, flag_other_nation)));
    relationship_3515 &= 96;
    if (relationship_3515 != 32) goto advance_neighbor_direction_4;
    value = (/* @casm order=rtl */ get_colony_flag_bit(neighbor_colony, 1));
    if (/* @casm form=or */ value != 0) {
      score_percent = 20;
    }
    value = (/* @casm order=rtl */ get_colony_flag_bit(neighbor_colony, 2));
    if (/* @casm form=or */ value != 0) {
      score_percent = 40;
    }
    value = neighbor_x;
    secondary = neighbor_y;
    value = (find_or_report_unit_at_tile(value, secondary));
    /* @casm pad=nop */ goto set_selection_weight_2;
  check_unit_type_5:
    /* @casm form=imul */ record_offset = value * 28;
    if (ai_unit_type_by_offset[(uint16_t)record_offset] == 11) {
      score_percent += 30;
    }
    value = (get_unit_next_link(value));
  set_selection_weight_2:
    selection_weight = value;
    if (/* @casm form=or */ value >= 0) goto check_unit_type_5;
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = (uint8_t)(ai_unit_holds_occupied_by_offset[(uint16_t)record_offset]);
    { /* @casm wide=dx:ax */ int32_t product_15 = (int32_t)value * score_percent; value = (int16_t)product_15; secondary = (int16_t)(product_15 >> 16); }
    score_percent = value;
    candidate_score -= value;
  advance_neighbor_direction_4:
    /* @casm form=inc */ ++neighbor_direction;
  check_neighbor_direction_3:
    if (neighbor_direction >= 8) goto check_local_priority_flag_3;
    record_offset = neighbor_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += candidate_y;
    neighbor_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += candidate_x;
    neighbor_x = value;
    dos_stack_push16(value);
    int16_t coords_2_0 = (int16_t)dos_stack_pop16();
    int16_t coords_2_1 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_colony_owner_at_tile(coords_2_0, coords_2_1));
    neighbor_tribe_nation = value;
    /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto read_unit_index_51;
  check_nation:
    /* @casm branch=near */ if (value == nation) goto read_unit_index_51;
  adjust_relationship_3556: ;
    /* @casm loc=al */ uint8_t relationship_3556 = (uint8_t)((/* @casm order=rtl */ colony_flag_byte_get(nation, value)));
    relationship_3556 &= 96;
    /* @casm branch=near */ if (relationship_3556 != 32) goto read_unit_index_51;
  read_unit_index_52:
    /* @casm form=imul */ record_offset = unit_index * 28;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 1;
    /* @casm branch=near */ if (ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] != 0) goto read_unit_index_51;
  read_neighbor_x:
    value = neighbor_x;
    secondary = neighbor_y;
    value = find_or_report_unit_at_tile(value, secondary);
    /* @casm branch=near pad=nop */ goto set_target_unit_index;
  check_local_priority_flag_3:
    /* @casm branch=near */ if (local_priority_flag == 0) goto read_selected_score_3;
  read_direction_index_5:
    record_offset = direction_index;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    value += unit_y;
    candidate_y = value;
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
#ifdef __CASM__
    value <<= 2;
#else
    value = (int16_t)((uint16_t)value << 2);
#endif
    value += unit_x;
    candidate_x = value;
    value >>= 2;
    /* @casm form=imul */ table_offset = value * 18;
    record_offset = candidate_y;
    record_offset >>= 2;
    if ((uint8_t)((ai_mission_coarse_occupancy[record_offset + table_offset])) != 0) goto check_is_ship_9;
    value = check_tile_is_ocean(candidate_x, candidate_y);
    if (/* @casm form=or */ value != 0) goto check_is_ship_9;
    value = check_bounds_2d(candidate_x, candidate_y);
    if (/* @casm form=or */ value == 0) goto check_is_ship_9;
    candidate_score += 8;
  check_is_ship_9:
    if (is_ship == 0) goto set_neighbor_direction_2;
    if (direction_index < 5) goto set_neighbor_direction_2;
    if (direction_index > 7) goto set_neighbor_direction_2;
    value = map_size_x;
    value >>= 1;
    if (value >= unit_x) goto set_neighbor_direction_2;
    candidate_score += 4;
  set_neighbor_direction_2:
    neighbor_direction = 0;
  read_neighbor_direction_2:
    record_offset = neighbor_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += candidate_y;
    neighbor_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += candidate_x;
    neighbor_x = value;
    dos_stack_push16(value);
    int16_t bounds_x_5 = (int16_t)dos_stack_pop16();
    int16_t bounds_y_5 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_5, bounds_y_5));
    if (/* @casm form=or */ value == 0) goto advance_neighbor_direction_5;
    if (nation >= 4) goto get_colony_owner_at_tile_2;
    value = (uint8_t)((/* @casm order=rtl */ screen_read_d(neighbor_x, neighbor_y)));
    value = (uint8_t)value;
    /* @casm loc=cl */ uint8_t byte_3624 = (uint8_t)((uint8_t)((uint8_t)(nation)));
    secondary = 16;
    secondary <<= byte_3624;
    if ((secondary & value) != 0) goto get_colony_owner_at_tile_2;
    value = (/* @casm order=rtl */ check_tile_is_ocean(neighbor_x, neighbor_y));
    if (/* @casm form=or */ value == 0) goto adjust_candidate_score_9;
    if (is_ship == 0) goto get_colony_owner_at_tile_2;
  adjust_candidate_score_9:
    candidate_score += 2;
  get_colony_owner_at_tile_2:
    value = (/* @casm order=rtl */ get_colony_owner_at_tile(neighbor_x, neighbor_y));
    if (/* @casm form=or */ value >= 0) {
      candidate_score -= 2;
    }
    if (tile_eligible == 0) goto advance_neighbor_direction_5;
    value = (/* @casm order=rtl */ get_terrain_type_ex(neighbor_x, neighbor_y));
    record_offset = value;
    record_offset <<= 4;
    value = (uint8_t)((ai_terrain_base_score[record_offset]));
    candidate_score += value;
  advance_neighbor_direction_5:
    /* @casm form=inc */ ++neighbor_direction;
    /* @casm branch=near */ if (neighbor_direction < 8) goto read_neighbor_direction_2;
  read_selected_score_3:
    value = selected_score;
    /* @casm branch=near */ if (candidate_score <= value) goto advance_direction_index_6;
  read_candidate_score_3:
    value = candidate_score;
    selected_score = value;
    value = direction_index;
    next_direction = value;
    value = selection_flag;
    saved_selection_flag = value;
    /* @casm branch=near */ goto advance_direction_index_6;
  check_mission_scoring_flag_28:
    if (mission_scoring_flag != 0) {
      (/* @casm order=rtl */ notify_flag_mirror(6069, 0, 0, 0));
    }
    if (saved_selection_flag == 0) goto check_candidate_found;
    value = (/* @casm order=rtl */ get_unit_combat_strength(unit_index));
    value = (uint8_t)value;
    /* @casm form=imul */ record_offset = unit_index * 28;
    auxiliary = (uint8_t)(ai_unit_moves_spent_by_offset[(uint16_t)record_offset]);
    value -= auxiliary;
    if (value >= 3) goto read_unit_index_53;
    next_direction = 8;
  read_unit_index_53:
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 57;
    /* @casm pad=nop */ goto read_unit_index_54;
  check_candidate_found:
    if (candidate_found == 0) goto check_selected_direction;
    (/* @casm order=rtl */ select_colony(own_colony_index));
  read_selected_colony_offset_10:
    record_offset = selected_colony_offset;
    /* @casm form=dec */ --(*(uint8_t *)(casm_ds_u8_ptr((uint16_t)(record_offset)) + 0x8e));
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 71;
  apply_selected_mission:
    next_direction = 8;
  read_unit_index_54: ;
    /* @casm loc=al */ uint8_t byte_3685 = (uint8_t)((uint8_t)((uint8_t)(next_direction)));
    /* @casm form=imul */ record_offset = unit_index * 28;
    (ai_unit_last_contact_direction[record_offset]) = byte_3685;
    /* @casm branch=near */ if (next_direction != 8) goto read_next_direction_2;
  check_unit_order_2:
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 5) goto read_unit_index_55;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 6) goto read_unit_index_55;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 5;
  read_unit_index_55:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm branch=near */ if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 2) == 0) goto finalize_order;
  set_unit_order:
    ai_unit_order_by_offset[(uint16_t)record_offset] = 6;
    /* @casm branch=near pad=nop */ goto finalize_order;
  check_selected_direction:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if (((uint8_t)((ai_mission_unit_type_flags[record_offset])) & 1) == 0) goto read_unit_index_56;
    if (own_colony_distance == 0) goto read_unit_index_56;
    dos_stack_push16(0);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    dos_stack_push16(nation);
    table_offset = value;
    int16_t priority_nation = (int16_t)dos_stack_pop16();
    int16_t priority_x = (int16_t)dos_stack_pop16();
    int16_t priority_y = (int16_t)dos_stack_pop16();
    int16_t priority_category = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_highest_matching_ai_priority(priority_nation, priority_x, priority_y, priority_category));
    matching_priority = value;
    if (/* @casm form=or */ value == 0) goto read_unit_index_56;
    if (value > 4) goto read_unit_index_56;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 2));
    if (value >= 2) goto read_unit_index_56;
    ai_unit_sprite_by_offset[(uint16_t)table_offset] = 66;
    /* @casm branch=near */ goto apply_selected_mission;
  read_unit_index_56:
    /* @casm form=imul */ record_offset = unit_index * 28;
    value = record_offset;
    record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if (((uint8_t)((ai_mission_unit_type_flags[record_offset])) & 4) == 0) goto read_unit_index_57;
    dos_stack_push16(2);
    dos_stack_push16(unit_y);
    dos_stack_push16(unit_x);
    dos_stack_push16(nation);
    table_offset = value;
    int16_t priority_nation_2 = (int16_t)dos_stack_pop16();
    int16_t priority_x_2 = (int16_t)dos_stack_pop16();
    int16_t priority_y_2 = (int16_t)dos_stack_pop16();
    int16_t priority_category_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ dispatch_highest_matching_ai_priority(priority_nation_2, priority_x_2, priority_y_2, priority_category_2));
    if (/* @casm form=or */ value == 0) goto read_unit_index_57;
    value = (/* @casm order=rtl */ get_unit_type_capability(unit_index, 2));
    if (value >= 2) goto read_unit_index_57;
    ai_unit_sprite_by_offset[(uint16_t)table_offset] = 101;
    /* @casm branch=near */ goto apply_selected_mission;
  read_unit_index_57:
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm loc=bl */ uint8_t type_bl_3756 = (uint8_t)((uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]));
    /* @casm loc=al form=wide-copy */ uint8_t type_copy_3756 = type_bl_3756;
    record_offset = type_bl_3756;
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    /* @casm branch=near */ if ((uint8_t)ai_unit_type_props_combat_attack_base_by_offset[(uint16_t)record_offset] <= 1) goto read_unit_index_53;
  check_type_copy_3756:
    if (type_copy_3756 < 13) goto check_prior_selection_flag;
    /* @casm branch=near */ if (type_copy_3756 <= 18) goto read_unit_index_53;
  check_prior_selection_flag:
    /* @casm branch=near */ if (prior_selection_flag == 0) goto read_unit_index_53;
  find_unit_chain_tail_b_2:
    value = find_unit_chain_tail_b(unit_index);
    table_offset = value;
    value = unit_index;
    value = find_unit_chain_tail_a(value);
    /* @casm branch=near */ if (value != table_offset) goto read_unit_index_53;
  set_direction_index:
    direction_index = 0;
    /* @casm pad=nop */ goto check_direction_index_3;
  advance_direction_index_7:
    /* @casm form=inc */ ++direction_index;
  check_direction_index_3:
    /* @casm branch=near */ if (direction_index >= 8) goto read_unit_index_53;
  read_direction_index_6:
    record_offset = direction_index;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += unit_y;
    candidate_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += unit_x;
    candidate_x = value;
    dos_stack_push16(value);
    int16_t tribe_lookup_x = (int16_t)dos_stack_pop16();
    int16_t tribe_lookup_y = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_indian_nation_at_tile(tribe_lookup_x, tribe_lookup_y));
    neighbor_tribe_nation = value;
    if (/* @casm form=or */ value < 0) goto advance_direction_index_7;
    if (value == nation) goto advance_direction_index_7;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 70;
    /* @casm branch=near */ goto apply_selected_mission;
  read_next_direction_2:
    record_offset = next_direction;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    unit_y += value;
    value = unit_y;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    unit_x += value;
    value = unit_x;
    dos_stack_push16(value);
    int16_t bounds_x_6 = (int16_t)dos_stack_pop16();
    int16_t bounds_y_6 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ check_bounds_2d(bounds_x_6, bounds_y_6));
    if (/* @casm form=or */ value == 0) goto finalize_order;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 12;
    /* @casm loc=al */ uint8_t byte_3809 = (uint8_t)((uint8_t)((uint8_t)(unit_x)));
    ai_unit_goto_x_by_offset[(uint16_t)record_offset] = byte_3809;
    /* @casm loc=al */ uint8_t byte_3811 = (uint8_t)((uint8_t)((uint8_t)(unit_y)));
    ai_unit_goto_y_by_offset[(uint16_t)record_offset] = byte_3811;
  finalize_order:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] == 10) goto set_default_order;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 0) goto check_default_order;
  set_default_order:
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 48;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 5;
  check_default_order:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 5) goto check_destination_reached;
    value = (uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset]);
    unit_x = value;
    value = (uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset]));
    unit_y = value;
    direction_index = 0;
    goto scan_neighbor;
  check_neighbor_flag:
    value = (/* @casm order=rtl */ colony_flag_byte_get(nation, value));
    if (((uint8_t)value & 64) != 0) goto clear_order;
  next_neighbor:
    /* @casm form=inc */ ++direction_index;
  scan_neighbor:
    if (direction_index >= 8) goto check_destination_reached;
    record_offset = direction_index;
    value = (int8_t)(y_offsets[(uint16_t)record_offset]);
    value += unit_y;
    candidate_y = value;
    dos_stack_push16(value);
    value = (int8_t)(x_offsets[(uint16_t)record_offset]);
    value += unit_x;
    candidate_x = value;
    dos_stack_push16(value);
    int16_t tribe_lookup_x_2 = (int16_t)dos_stack_pop16();
    int16_t tribe_lookup_y_2 = (int16_t)dos_stack_pop16();
    value = (/* @casm stage=after-push */ get_indian_nation_at_tile(tribe_lookup_x_2, tribe_lookup_y_2));
    neighbor_tribe_nation = value;
    if (/* @casm form=or */ value < 0) goto next_neighbor;
    if (value != nation) goto check_neighbor_flag;
    goto next_neighbor;
  clear_order:
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_order_by_offset[(uint16_t)record_offset] = 0;
  check_destination_reached:
    /* @casm form=imul */ record_offset = unit_index * 28;
    if (ai_unit_order_by_offset[(uint16_t)record_offset] != 11) goto return_zero;
    /* @casm loc=al */ uint8_t byte_3849 = (uint8_t)((uint8_t)((uint8_t)(ai_unit_x_by_offset[(uint16_t)record_offset])));
    if (/* @casm form=dir-rm */ ai_unit_goto_x_by_offset[(uint16_t)record_offset] != byte_3849) goto return_zero;
    /* @casm loc=al */ uint8_t byte_3851 = (uint8_t)((uint8_t)((uint8_t)(ai_unit_y_by_offset[(uint16_t)record_offset])));
    if (/* @casm form=dir-rm */ ai_unit_goto_y_by_offset[(uint16_t)record_offset] != byte_3851) goto return_zero;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto refresh_move_budget;
    if ((uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto refresh_move_budget;
    if (ai_unit_sprite_by_offset[(uint16_t)record_offset] != 49) goto refresh_move_budget;
    ai_unit_sprite_by_offset[(uint16_t)record_offset] = 66;
  refresh_move_budget:
    value = update_unit_field_02(unit_index);
  return_zero:
    result = 0;
  return_result:
    return result;
}
/* +0x5B65 */
/* @casm-pad bytes=1 byte=0x90 */
/* --- Unit order dispatch --- */

/* @casm-func addr=0x5B66 seg=0x0000 size=210 cc=far-caller label=ovl_13_thunk_2488 */
void dispatch_ai_unit_order(int16_t unit_index) {
  /* @casm frame=bp-r ret=leave */
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_moves_spent_by_offset[(uint16_t)record_offset] == 0) goto try_planned_order;
  if (ai_unit_order_by_offset[(uint16_t)record_offset] != 11) goto try_planned_order;
  record_offset = (uint8_t)(ai_unit_type_by_offset[(uint16_t)record_offset]);
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  if (((uint8_t)(ai_unit_type_flags_by_offset[(uint16_t)record_offset]) & 1) == 0) goto dispatch_order_code;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = (uint8_t)(ai_unit_owner_by_offset[(uint16_t)record_offset]) & 15;
  value = (/* @casm order=rtl form=reset-sp */ find_adjacent_colony_owner(
      (int16_t)(/* @casm loc=ax form=reuse-zero */ (uint16_t)ai_unit_x_by_offset[(uint16_t)record_offset]),
      (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_y_by_offset[(uint16_t)record_offset]),
      value));
  if (/* @casm form=or */ value == 0) goto dispatch_order_code;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_sprite_by_offset[(uint16_t)record_offset] != 69) goto try_planned_order;
  {
    /* @casm loc=bl */ uint8_t owner_byte = (uint8_t)(ai_unit_owner_by_offset[(uint16_t)record_offset]);
    record_offset = owner_byte & 15;
  }
  /* @casm form=dec */ --ai_nation_transit_ship_count[(uint16_t)record_offset];
try_planned_order:
  value = /* @casm form=reset-sp */ dispatch_plan_ai_unit_turn(unit_index);
  if (/* @casm form=or */ value != 0) goto done;
dispatch_order_code:
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = (uint8_t)(ai_unit_order_by_offset[(uint16_t)record_offset]);
  goto select_order_handler;
order_8:
  (/* @casm form=shared-call-reset-sp anchor=here */ ovl_08_thunk_11C2__far_191F_01C2(unit_index));
  return;
order_9:
  (/* @casm form=shared-call-reset-sp */ ovl_08_thunk_1216__far_191F_0216(unit_index));
  return;
order_7:
  (/* @casm form=shared-call-reset-sp */ ovl_08_thunk_11FA__far_191F_01FA(unit_index));
  return;
order_11:
  (/* @casm form=shared-call-reset-sp */ ovl_08_thunk_14BA__far_191F_04BA(unit_index));
  return;
refresh_budget:
  (/* @casm form=shared-call-reset-sp */ update_unit_field_02(unit_index));
  return;
select_order_handler:
  value -= 7;
  /* @casm switch=dense form=switch-head */
  switch (value) {
    case 7 - 7: goto order_7;
    case 8 - 7: goto order_8;
    case 9 - 7: goto order_9;
    case 10 - 7: goto refresh_budget;
    case 11 - 7: goto order_11;
    case 12 - 7: goto order_11;
    default: goto refresh_budget;
  }
done:
  return;
}
/* @casm-func addr=0x5C38 seg=0x0000 size=4 cc=far-caller no-prologue label=ovl_13_thunk_24DC */
uint16_t ovl_13_constant_one(void) {
  return 1;
}
/* --- Europe unit purchases and colony refresh --- */

/* @casm-func addr=0x5C3C seg=0x0000 size=186 cc=far-caller save-regs=si locals="int16_t price, int16_t new_unit, int16_t purchased" label=ovl_13_thunk_2500 */
int16_t purchase_ai_unit(int16_t candidate_index) {
  /* @casm frame=enter save=si */
  int16_t price;
  int16_t new_unit;
  int16_t purchased;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint16_t record_offset;
  /* @casm loc=al */ uint8_t coordinate;
  /* @casm loc=si */ uint16_t table_offset;
  purchased = 0;
  value = (/* @casm form=far */ dispatch_ai_constant_one(candidate_index));
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto return_purchased;
  record_offset = candidate_index;
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  value = *(int16_t *)&ai_purchase_price_by_offset[record_offset];
  price = value;
  {
    /* @casm wide=dx:ax */ int32_t full_price = (int32_t)value;
    /* @casm loc=bx */ uint8_t *player = casm_ds_u8_ptr((uint16_t)(selected_player_offset));
#ifdef __CASM__
    if (full_price <= *(int32_t *)(player + 42)) goto create_purchased_unit;
#else
    if (full_price <= ((casm_u_i32 *)(void *)(player + 42))->v) goto create_purchased_unit;
#endif
    goto return_purchased;
  }
create_purchased_unit:
  {
    /* @casm loc=ax */ int16_t initial_coord = ai_purchase_nation_word;
    initial_coord -= 20;
    {
      /* @casm loc=bx */ int16_t offset = candidate_index;
      /* @casm loc=ax */ int16_t scratch = offset;
      offset <<= 1;
      offset += scratch;
      offset <<= 1;
      value = (/* @casm order=rtl */ create_unit(ai_purchase_type_by_offset[offset], ai_purchase_nation_word, initial_coord, initial_coord));
    }
  }
  new_unit = value;
  if (/* @casm form=or */ value < 0) goto return_purchased;
  record_offset = selected_player_offset;
  coordinate = (((struct Player *)casm_ds_u8_ptr((uint16_t)(record_offset))))->founded_colonies;
  /* @casm form=imul */ table_offset = new_unit * 28;
  ai_unit_goto_x_by_offset[table_offset] = coordinate;
  coordinate = (((struct Player *)casm_ds_u8_ptr((uint16_t)(record_offset))))->diplomacy;
  ai_unit_goto_y_by_offset[table_offset] = coordinate;
  if (ai_unit_type_by_offset[table_offset] < 13) goto set_initial_order;
  if (ai_unit_type_by_offset[table_offset] > 18) goto set_initial_order;
  ai_unit_order_by_offset[table_offset] = 0;
  /* @casm pad=nop2 */ goto deduct_price;
set_initial_order:
  /* @casm form=imul */ record_offset = new_unit * 28;
  ai_unit_order_by_offset[record_offset] = 1;
deduct_price:
  value = price;
  {
    /* @casm wide=dx:ax */ int32_t full_price = (int32_t)value;
    /* @casm loc=bx */ uint8_t *player = casm_ds_u8_ptr((uint16_t)(selected_player_offset));
#ifdef __CASM__
    *(int32_t *)(player + 42) -= full_price;
#else
    ((casm_u_i32 *)(void *)(player + 42))->v -= full_price;
#endif
  }
  purchased = 1;
return_purchased:
  value = purchased;
  return value;
}
/* @casm-func addr=0x5CF6 seg=0x0000 size=13 cc=far-caller label=ovl_13_thunk_2530 */
void refresh_ai_colony(int16_t colony_index) {
  /* @casm frame=bp-r */
  refresh_colony_from_overlay14(colony_index);
  return;
}
/* +0x5D03 */
/* @casm-pad bytes=1 byte=0x90 */
/* Selected European player record (DS:84FCh pointer): +0x02 the three */
/* Europe dock recruit slots, +0x2A gold, +0x2E/+0x30 recruit price terms, */
/* +0x48..+0x4A artillery / purchase counters. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct AiEuropeRecord {
  /* @casm-field offset=0x00 size=2 */ uint8_t reserved_00[2];
  /* @casm-field offset=0x02 size=3 */ uint8_t dock_recruits[3];
  /* @casm-field offset=0x05 size=1 */ uint8_t reserved_05;
  /* @casm-field offset=0x06 size=1 */ uint8_t price_level;
  /* @casm-field offset=0x07 size=35 */ uint8_t reserved_07[35];
  /* @casm-field offset=0x2A size=4 */ int32_t gold;
  /* @casm-field offset=0x2E size=2 */ int16_t recruit_price_numerator;
  /* @casm-field offset=0x30 size=2 */ int16_t recruit_price_divisor;
  /* @casm-field offset=0x32 size=22 */ uint8_t reserved_32[22];
  /* @casm-field offset=0x48 size=1 */ uint8_t artillery_discount;
  /* @casm-field offset=0x49 size=1 */ uint8_t purchase_steps;
  /* @casm-field offset=0x4A size=2 */ uint16_t purchase_counter;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

/* Word view of the same record, for Borland's split high/low gold compares. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct AiEuropeGoldWords {
  /* @casm-field offset=0x00 size=42 */ uint8_t reserved_00[42];
  /* @casm-field offset=0x2A size=2 */ uint16_t gold_lo;
  /* @casm-field offset=0x2C size=2 */ int16_t gold_hi;
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct AiEuropeRecord *ai_europe_record;
#else
#define ai_europe_record (((struct AiEuropeRecord *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x538E */
extern uint8_t ai_turn_low;
#else
#define ai_turn_low ((*(uint8_t *)(void *)(((uint8_t *)(void *)&turn))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern struct Colony *ai_selected_colony;
#else
#define ai_selected_colony (((struct Colony *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8542))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t ai_game_options;
#else
#define ai_game_options (game_options_low)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x53DE */
extern int16_t ai_removed_unit_count;
#else
#define ai_removed_unit_count ((((casm_u_i16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x4))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA89B */
extern uint8_t ai_war_threshold_primary;
#else
#define ai_war_threshold_primary ((*(uint8_t *)(void *)(g_dos_ds + 0xA89B)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA89A */
extern uint8_t ai_war_threshold_secondary;
#else
#define ai_war_threshold_secondary ((*(uint8_t *)(void *)(g_dos_ds + 0xA89A)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E52 */
extern int16_t ai_war_limit_primary;
#else
#define ai_war_limit_primary ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E52))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E54 */
extern int16_t ai_war_limit_secondary;
#else
#define ai_war_limit_secondary ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E54))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5398 */
extern int16_t ai_human_nation;
#else
#define ai_human_nation ((((casm_u_i16 *)(void *)(g_dos_ds + 0x5398))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9796 */
extern int16_t ai_gold_floor_default;
#else
#define ai_gold_floor_default ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9796))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x97A8 */
extern int16_t ai_gold_floor_secondary;
#else
#define ai_gold_floor_secondary ((((casm_u_i16 *)(void *)(g_dos_ds + 0x97A8))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x97AE */
extern int16_t ai_gold_floor_primary;
#else
#define ai_gold_floor_primary ((((casm_u_i16 *)(void *)(g_dos_ds + 0x97AE))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0DB */
extern int8_t ai_colonist_budget;
#else
#define ai_colonist_budget ((*(int8_t *)(void *)(g_dos_ds + 0xA0DB)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0DA */
extern int8_t ai_soldier_budget;
#else
#define ai_soldier_budget ((*(int8_t *)(void *)(g_dos_ds + 0xA0DA)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9E12 */
extern int16_t ai_treasury_nation;
#else
#define ai_treasury_nation ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E12))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8DC4 */
extern int16_t ai_cargo_price_scratch;
#else
#define ai_cargo_price_scratch ((*(int16_t *)(void *)&nibble_table_base))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x924D */
extern uint8_t ai_nation_stat_924d[];
#else
#define ai_nation_stat_924d (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x1)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x924E */
extern uint8_t ai_nation_stat_924e[];
#else
#define ai_nation_stat_924e (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x2)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x924F */
extern uint8_t ai_nation_stat_924f[];
#else
#define ai_nation_stat_924f (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x3)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9250 */
extern uint8_t ai_nation_stat_9250[];
#else
#define ai_nation_stat_9250 (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x4)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x925C */
extern uint8_t ai_nation_stat_925c[];
#else
#define ai_nation_stat_925c (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x10)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x925D */
extern uint8_t ai_nation_stat_925d[];
#else
#define ai_nation_stat_925d (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x11)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9408 */
extern uint8_t ai_nation_byte_9408[];
#else
#define ai_nation_byte_9408 (((uint8_t *)(void *)(((uint8_t *)(void *)census_royal_credit))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x940C */
extern uint8_t ai_nation_byte_940c[];
#else
#define ai_nation_byte_940c (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9418 */
extern uint8_t ai_nation_byte_9418[];
#else
#define ai_nation_byte_9418 (((uint8_t *)(void *)(((uint8_t *)(void *)census_ship_count))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9424 */
extern uint8_t ai_nation_byte_9424[];
#else
#define ai_nation_byte_9424 (((uint8_t *)(void *)(((uint8_t *)(void *)census_armed_ship_count))))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9428 */
extern uint8_t ai_nation_byte_9428[];
#else
#define ai_nation_byte_9428 (((uint8_t *)(void *)(g_dos_ds + 0x9428)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x945A */
extern uint8_t ai_nation_byte_945a[];
#else
#define ai_nation_byte_945a (((uint8_t *)(void *)(g_dos_ds + 0x945A)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0xA0CC */
extern int8_t ai_cargo_stock_target[];
#else
#define ai_cargo_stock_target (((int8_t *)(void *)(g_dos_ds + 0xA0CC)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5238 */
extern uint8_t ai_unit_type_props_cost_by_offset[];
#else
#define ai_unit_type_props_cost_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x8)))
#endif

/* @casm-stub addr=0x730D seg=0x0000 cc=far-caller */
extern int16_t dispatch_purchase_ai_unit(int16_t candidate_index, int16_t chance);

#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0B26 cc=far-caller */
extern int16_t ai_europe_hire_recruit(int16_t unit_type);
#else
extern int16_t create_europe_unit(int16_t requested_type);
#define ai_europe_hire_recruit create_europe_unit
#endif

#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0AFC cc=far-caller */
extern uint8_t ai_europe_next_recruit(int16_t reserved);
#else
extern uint8_t europe_routine_46d4(int16_t force_specialist);
#define ai_europe_next_recruit europe_routine_46d4
#endif

/* @casm-stub addr=0x181F:0x0ABA cc=far-caller */
extern void ai_update_nation_treasury(int16_t nation, int32_t amount);

/* --- Nation strategy: Europe recruitment, fleet and trade decisions --- */

/* @casm-func addr=0x5D04 seg=0x0000 size=4233 cc=far-caller save-regs=di,si locals="int16_t unit_purchase_blocked, int16_t ship_purchase_allowed, int16_t expansion_score, int16_t recruitment_done, int16_t purchase_option, int16_t ship_purchase_flag, int16_t alternate_ship_flag, int16_t bonus_basis, int16_t has_colony_flag_13, int16_t europe_unit_index, int16_t random_dock_index, int16_t recruit_cost, int16_t purchase_pass_flag, int16_t recruitment_flag, int16_t no_nation_units, int16_t available_capacity, int16_t europe_cargo_capacity, int16_t scan_pass, int16_t ship_type_mask, int16_t recruit_profession, int16_t unit_removed_flag, int16_t gold_bonus, int16_t best_ship_index, int16_t need_capacity, int16_t europe_capability, int16_t scan_index, int16_t purchase_cost, int16_t hire_pass, int16_t average_price, int16_t purchase_succeeded, int16_t trade_goods_type, int16_t capacity_deficit, int16_t unit_index, int16_t target_quantity" label=ovl_13_thunk_2554 */
void plan_ai_nation_strategy(int16_t nation) {
  /* @casm frame=enter save=di,si */
  /* @casm init=uninit */ int16_t unit_purchase_blocked;
  /* @casm init=uninit */ int16_t ship_purchase_allowed;
  /* @casm init=uninit */ int16_t expansion_score;
  /* @casm init=uninit */ int16_t recruitment_done;
  /* @casm init=uninit */ int16_t purchase_option;
  /* @casm init=uninit */ int16_t ship_purchase_flag;
  /* @casm init=uninit */ int16_t alternate_ship_flag;
  /* @casm init=uninit */ int16_t bonus_basis;
  /* @casm init=uninit */ int16_t has_colony_flag_13;
  /* @casm init=uninit */ int16_t europe_unit_index;
  /* @casm init=uninit */ int16_t random_dock_index;
  /* @casm init=uninit */ int16_t recruit_cost;
  /* @casm init=uninit */ int16_t purchase_pass_flag;
  /* @casm init=uninit */ int16_t recruitment_flag;
  /* @casm init=uninit */ int16_t no_nation_units;
  /* @casm init=uninit */ int16_t available_capacity;
  /* @casm init=uninit */ int16_t europe_cargo_capacity;
  /* @casm init=uninit */ int16_t scan_pass;
  /* @casm init=uninit */ int16_t ship_type_mask;
  /* @casm init=uninit */ int16_t recruit_profession;
  /* @casm init=uninit */ int16_t unit_removed_flag;
  /* @casm init=uninit */ int16_t gold_bonus;
  /* @casm init=uninit */ int16_t best_ship_index;
  /* @casm init=uninit */ int16_t need_capacity;
  /* @casm init=uninit */ int16_t europe_capability;
  /* @casm init=uninit */ int16_t scan_index;
  /* @casm init=uninit */ int16_t purchase_cost;
  /* @casm init=uninit */ int16_t hire_pass;
  /* @casm init=uninit */ int16_t average_price;
#ifdef __CASM__
  /* @casm init=uninit */ int16_t purchase_succeeded;
#else
  int16_t purchase_succeeded = 0;
#endif
  /* @casm init=uninit */ int16_t trade_goods_type;
  /* @casm init=uninit */ int16_t capacity_deficit;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm init=uninit */ int16_t target_quantity;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=bx */ struct AiEuropeRecord *europe;
  /* @casm loc=cx */ int16_t auxiliary;
  /* @casm loc=dx */ int16_t secondary;
  /* @casm loc=si */ int16_t table_offset;
  /* @casm loc=di */ int16_t destination_offset;
  /* @casm form=sub-zero */ value = 0;
  ship_type_mask = value;
  unit_removed_flag = value;
  recruitment_done = value;
  has_colony_flag_13 = value;
  europe_capability = value;
  need_capacity = value;
  recruitment_flag = value;
  unit_purchase_blocked = value;
  turn_overlay_nation_turn_handler(nation);
  value = year;
  value -= 1500;
  auxiliary = 50;
  value = value / auxiliary;
  record_offset = nation;
  /* @casm form=sub-zero */ auxiliary = ai_nation_owned_colonies[record_offset];
  auxiliary += value;
  bonus_basis = auxiliary;
  if ((int16_t)(turn) < 20) {
    bonus_basis = 0;
  }
  if ((int16_t)(year) >= 1700) {
    bonus_basis <<= 1;
  }
  /* @casm form=sub-zero */ value = difficulty;
  value = value * bonus_basis;
  gold_bonus = value;
  if (difficulty == 3) {
    value >>= 1;
    value += gold_bonus;
    gold_bonus = value;
  }
  if (difficulty == 4) {
    gold_bonus <<= 1;
  }
  gold_bonus <<= 2;
  value = gold_bonus;
  {
    /* @casm wide=dx:ax */ int32_t bonus = (int32_t)value;
    europe = ai_europe_record;
    europe->gold += bonus;
  }
  scan_index = 0;
  /* @casm pad=nop */ goto check_colony_scan_limit;
scan_owned_colony_flags:
  if (has_colony_flag_13 != 0) goto check_ship_removal_option;
  select_colony(scan_index);
  {
    /* @casm loc=al */ uint8_t nation_byte = (uint8_t)nation;
    record_offset = (int16_t)casm_ptr_to_ds16(ai_selected_colony);
    if (/* @casm form=dir-rm */ (uint8_t)((((struct Colony *)casm_ds_u8_ptr((uint16_t)(record_offset))))->nation) != nation_byte) goto advance_scan_index;
  }
  value = get_colony_flag_bit_cur(13);
  if (/* @casm form=or */ value == 0) goto advance_scan_index;
  has_colony_flag_13 = 1;
advance_scan_index:
  /* @casm form=inc */ ++scan_index;
check_colony_scan_limit:
  value = colony_count;
  if (scan_index < value) goto scan_owned_colony_flags;
check_ship_removal_option:
  if ((ai_game_options & 1) == 0) goto check_nation_force_counts;
  value = nation;
  value -= 20;
  secondary = value;
  value = find_or_report_unit_at_tile(value, secondary);
  /* @casm pad=nop */ goto check_europe_unit;
advance_europe_unit:
  value = unit_index;
  value = get_unit_next_link(value);
check_europe_unit:
  unit_index = value;
  if (/* @casm form=or */ value < 0) goto check_nation_force_counts;
  /* @casm form=imul */ record_offset = value * 28;
  {
    /* @casm loc=al */ uint8_t owner = ai_unit_owner_by_offset[(uint16_t)record_offset];
    owner &= 15;
    if (owner != (uint8_t)nation) goto advance_europe_unit;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 18) goto advance_europe_unit;
  delete_unit_from_array(unit_index);
  /* @casm form=inc */ ++ai_removed_unit_count;
check_nation_force_counts:
  record_offset = nation;
  if (ai_nation_byte_9418[record_offset] < 1) {
    value = 1;
    goto set_no_nation_units;
  }
  /* @casm form=sub-zero */ value = 0;
set_no_nation_units:
  no_nation_units = value;
  /* @casm form=sub-zero */ value = 0;
  average_price = value;
  scan_index = value;
  /* @casm pad=nop */ goto check_scan_index;
read_nation:
  value = nation;
  /* @casm branch=short */ if (scan_index != value) {
    /* @casm form=imul */ record_offset = scan_index * 19;
    /* @casm form=sub-zero */ value = ai_nation_stat_925c[record_offset];
    average_price += value;
    value = ai_nation_stat_925d[record_offset];
    value <<= 2;
    average_price += value;
  }
  /* @casm form=inc */ ++scan_index;
check_scan_index:
  if (scan_index < 4) goto read_nation;
  average_price >>= 2;
  if ((ai_game_options & 1) != 0) {
    average_price = 0;
  }
  if (ai_war_threshold_primary != 0) goto check_average_price;
  if (ai_war_threshold_secondary == 0) goto set_ship_purchase_flag;
check_average_price:
  if (average_price == 0) goto set_ship_purchase_flag;
  record_offset = nation;
  {
    /* @casm loc=al */ uint8_t level;
    level = ai_nation_owned_colonies[record_offset];
    level >>= 1;
    if ((uint8_t)level <= (uint8_t)ai_war_threshold_primary) goto read_nation_2;
  }
  {
    /* @casm loc=al */ uint8_t level = ai_nation_byte_940c[record_offset];
    level >>= 1;
    value = level;
  }
  if (value <= ai_war_limit_primary) goto read_nation_2;
  if ((int16_t)(turn) <= 200) goto set_ship_purchase_flag;
  europe = ai_europe_record;
  if (europe->gold < 2000) goto set_ship_purchase_flag;
read_nation_2:
  /* @casm form=imul */ record_offset = nation * 19;
  if (ai_nation_stat_925d[record_offset] != 0) goto set_ship_purchase_flag;
  /* @casm form=imul */ record_offset = ai_human_nation * 19;
  if (ai_nation_stat_925d[record_offset] == 0) goto set_ship_purchase_flag;
  ship_purchase_flag = 1;
  goto check_war_threshold_primary;
set_ship_purchase_flag:
  ship_purchase_flag = 0;
check_war_threshold_primary:
  if (ai_war_threshold_primary != 0) goto check_average_price_2;
  if (ai_war_threshold_secondary == 0) goto set_alternate_ship_flag;
check_average_price_2:
  if (average_price == 0) goto set_alternate_ship_flag;
  if (ship_purchase_flag != 0) goto set_alternate_ship_flag;
  record_offset = nation;
  {
    /* @casm loc=al */ uint8_t level;
    level = ai_nation_owned_colonies[record_offset];
    level >>= 1;
    if (level <= ai_war_threshold_secondary) goto read_nation_3;
  }
  {
    /* @casm loc=al */ uint8_t level = ai_nation_byte_940c[record_offset];
    level >>= 1;
    value = level;
  }
  if (value <= ai_war_limit_secondary) goto read_nation_3;
  if ((int16_t)(turn) <= 100) goto set_alternate_ship_flag;
  europe = ai_europe_record;
  if (europe->gold < 1000) goto set_alternate_ship_flag;
read_nation_3:
  /* @casm form=imul */ record_offset = nation * 19;
  if (ai_nation_stat_925c[record_offset] >= 2) goto set_alternate_ship_flag;
  /* @casm form=imul */ record_offset = ai_human_nation * 19;
#ifndef __CASM__
  if (record_offset < 0 || record_offset >= 76) goto set_alternate_ship_flag;
#endif
  if (ai_nation_stat_925c[record_offset] == 0) goto set_alternate_ship_flag;
  alternate_ship_flag = 1;
  goto check_no_nation_units;
set_alternate_ship_flag:
  alternate_ship_flag = 0;
check_no_nation_units:
  if (no_nation_units == 0) goto check_alternate_ship_flag;
  {
    /* @casm wide=dx:ax */ int32_t floor = (int32_t)ai_gold_floor_default;
    europe = ai_europe_record;
    if (europe->gold >= floor) goto check_alternate_ship_flag;
    europe->gold = floor;
  }
check_alternate_ship_flag:
  if (alternate_ship_flag == 0) goto check_ship_purchase_flag;
  {
    /* @casm wide=dx:ax */ int32_t floor = (int32_t)ai_gold_floor_secondary;
    europe = ai_europe_record;
    if (europe->gold >= floor) goto check_ship_purchase_flag;
    europe->gold = floor;
  }
check_ship_purchase_flag:
  if (ship_purchase_flag == 0) goto set_scan_pass;
  {
    /* @casm wide=dx:ax */ int32_t floor = (int32_t)ai_gold_floor_primary;
    europe = ai_europe_record;
    if (europe->gold >= floor) goto set_scan_pass;
    europe->gold = floor;
  }
set_scan_pass:
  /* @casm form=sub-zero */ value = 0;
  scan_pass = value;
  best_ship_index = value;
  scan_index = value;
  goto check_scan_index_2;
read_scan_index:
  record_offset = scan_index;
  /* @casm form=sub-zero */ value = ai_nation_byte_9424[record_offset];
  if (value < best_ship_index) {
    value = best_ship_index;
  }
  best_ship_index = value;
  /* @casm form=inc */ ++scan_index;
check_scan_index_2:
  if (scan_index < 4) goto read_scan_index;
  scan_index = 0;
  do {
    record_offset = scan_index;
    /* @casm form=sub-zero */ value = ai_nation_byte_9424[record_offset];
    if (value == best_ship_index) {
      /* @casm form=inc */ ++scan_pass;
    }
    /* @casm form=inc */ ++scan_index;
  } while (scan_index < 4);
  if (ship_purchase_flag != 0) goto set_ship_purchase_allowed;
  record_offset = nation;
  /* @casm form=sub-zero */ value = ai_nation_byte_9424[record_offset];
  if (value < best_ship_index) goto set_ship_purchase_allowed;
  if (scan_pass <= 1) goto set_ship_purchase_allowed_2;
set_ship_purchase_allowed:
  ship_purchase_allowed = 1;
  /* @casm pad=nop */ goto read_nation_4;
set_ship_purchase_allowed_2:
  ship_purchase_allowed = 0;
read_nation_4:
  record_offset = nation;
  {
    /* @casm loc=al */ uint8_t level = ai_nation_colonists[record_offset];
    level >>= 1;
    value = level;
  }
  /* @casm form=sub-zero */ auxiliary = ai_nation_owned_colonies[record_offset];
  auxiliary <<= 1;
  value += auxiliary;
  value >>= 1;
  if ((uint8_t)value < ai_nation_ship_capacity[record_offset]) goto check_game_options;
  if ((ai_game_options & 1) != 0) goto check_game_options;
  need_capacity = 1;
check_game_options:
  if ((ai_game_options & 1) == 0) goto adjust_level;
  /* @casm branch=near */ goto check_purchase_succeeded_6;
adjust_level:
  {
    /* @casm loc=al */ uint8_t level = ai_nation_colonists[record_offset];
    level >>= 1;
    value = level;
  }
  /* @casm form=sub-zero */ auxiliary = ai_nation_owned_colonies[record_offset];
  value += auxiliary;
  auxiliary = ai_nation_ship_capacity[record_offset];
  /* @casm branch=near */ if (value < auxiliary) goto check_purchase_succeeded_6;
  purchase_succeeded = 0;
  if (ship_purchase_flag != 0) {
    value = (/* @casm form=far */ dispatch_purchase_ai_unit(5, 100));
    purchase_succeeded = value;
  }
  if (purchase_succeeded != 0) goto check_alternate_ship_flag_2;
  /* @casm branch=near */ if (ship_purchase_flag != 0) goto done;
check_alternate_ship_flag_2:
  if (alternate_ship_flag != 0) {
    value = (/* @casm form=far */ dispatch_purchase_ai_unit(4, 100));
    purchase_succeeded = value;
  }
  if (purchase_succeeded != 0) goto check_purchase_succeeded;
  /* @casm branch=near */ if (alternate_ship_flag != 0) goto done;
check_purchase_succeeded:
  if (purchase_succeeded != 0) goto check_purchase_succeeded_2;
  record_offset = nation;
  if (ai_nation_byte_9424[record_offset] >= 8) goto check_purchase_succeeded_2;
  value = random_in_range(0, 1);
  if (/* @casm form=or */ value == 0) goto check_purchase_succeeded_2;
  if (ship_purchase_allowed == 0) goto check_purchase_succeeded_2;
  value = (/* @casm form=far */ dispatch_purchase_ai_unit(5, 35));
  purchase_succeeded = value;
check_purchase_succeeded_2:
  if (purchase_succeeded != 0) goto check_purchase_succeeded_3;
  value = random_in_range(0, 3);
  if (/* @casm form=or */ value == 0) goto check_purchase_succeeded_3;
  value = (/* @casm form=far */ dispatch_purchase_ai_unit(3, 50));
  purchase_succeeded = value;
check_purchase_succeeded_3:
  if (purchase_succeeded != 0) goto check_purchase_succeeded_4;
  value = random_in_range(0, 1);
  if (/* @casm form=or */ value != 0) goto check_purchase_succeeded_4;
  record_offset = nation;
  if (ai_nation_ship_capacity[record_offset] >= 12) goto check_purchase_succeeded_4;
  value = (/* @casm form=far */ dispatch_purchase_ai_unit(2, 20));
  purchase_succeeded = value;
check_purchase_succeeded_4:
  if (purchase_succeeded != 0) goto check_purchase_succeeded_5;
  record_offset = nation;
  if (ai_nation_ship_capacity[record_offset] > 2) goto check_purchase_succeeded_5;
  value = (/* @casm form=far */ dispatch_purchase_ai_unit(1, 20));
  purchase_succeeded = value;
check_purchase_succeeded_5:
  if (purchase_succeeded != 0) goto check_purchase_succeeded_6;
  record_offset = nation;
  if (ai_nation_byte_9424[record_offset] >= 4) goto check_purchase_succeeded_6;
  value = random_in_range(0, 3);
  if (/* @casm form=or */ value != 0) goto check_purchase_succeeded_6;
  if (ship_purchase_allowed == value) goto check_purchase_succeeded_6;
  if (need_capacity != value) goto check_purchase_succeeded_6;
  value = (/* @casm form=far */ dispatch_purchase_ai_unit(4, 30));
  purchase_succeeded = value;
check_purchase_succeeded_6:
  if (purchase_succeeded != 0) goto read_t;
  /* @casm branch=near */ if (no_nation_units != 0) goto done;
read_t:
  {
    /* @casm loc=ax */ int16_t t = nation - 20;
    table_offset = t;
    value = (/* @casm order=rtl */ get_unit_type_capability(europe_unit_index = find_or_report_unit_at_tile(t, t), 12));
  }
  europe_capability = value;
  if (/* @casm form=or */ value != 0) goto score_ai_nation;
  if ((ai_game_options & 1) != 0) goto score_ai_nation;
  if (ai_colonist_budget <= 0) goto score_ai_nation;
  value = random_in_range(value, 3);
  if (/* @casm form=or */ value != 0) goto score_ai_nation;
  if (need_capacity != value) goto score_ai_nation;
  record_offset = nation;
  if (ai_nation_ship_capacity[record_offset] <= 4) goto score_ai_nation;
  (/* @casm form=far */ dispatch_purchase_ai_unit(value, 20));
  value = (/* @casm order=rtl */ get_unit_type_capability(europe_unit_index = find_or_report_unit_at_tile(table_offset, table_offset), 12));
  europe_capability = value;
score_ai_nation:
  value = (/* @casm form=far */ dispatch_score_ai_nation(nation));
  expansion_score = value;
  value = europe_unit_index;
  /* @casm pad=nop */ goto set_unit_index;
check_unit_type:
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto set_unit_removed_flag;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] <= 18) goto read_unit_index;
set_unit_removed_flag:
  unit_removed_flag = 1;
read_unit_index:
  value = unit_index;
  value = get_unit_next_link(value);
set_unit_index:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto check_unit_type;
  value = turn;
  auxiliary = 3;
  secondary = value % auxiliary;
  if (/* @casm form=or */ secondary == 0) {
    unit_purchase_blocked = 1;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
#ifdef __CASM__
  if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 32) != 0) {
    unit_purchase_blocked = 1;
  }
#else
  if (unit_index >= 0 && (ai_unit_flags_by_offset[(uint16_t)record_offset] & 32) != 0) {
    unit_purchase_blocked = 1;
  }
#endif
  record_offset = nation;
  if (ai_nation_owned_colonies[record_offset] == 0) {
    unit_purchase_blocked = 0;
  }
  if ((ai_game_options & 1) == 0) goto check_unit_removed_flag;
  /* @casm branch=near */ goto set_hire_pass;
check_unit_removed_flag:
  /* @casm branch=near */ if (unit_removed_flag != 0) goto set_hire_pass;
  /* @casm branch=near */ if (need_capacity != 0) goto set_hire_pass;
  /* @casm branch=near */ if (unit_purchase_blocked != 0) goto set_hire_pass;
  value = (int8_t)ai_nation_flagged_colonies[record_offset];
  /* @casm form=sub-zero */ auxiliary = ai_nation_byte_9408[record_offset];
  value -= auxiliary;
  {
    /* @casm loc=cl */ uint8_t half = ai_nation_owned_colonies[record_offset];
    half >>= 1;
    auxiliary = half;
  }
  /* @casm branch=near */ if (value < auxiliary) goto set_hire_pass;
  {
    /* @casm loc=si */ struct AiEuropeRecord *rec = ai_europe_record;
    /* @casm loc=di */ int16_t factor;
    /* @casm loc=bx */ int16_t penalty;
    /* @casm wide=dx:ax */ int32_t signed_div = (int32_t)rec->recruit_price_divisor;
    /* @casm loc=cx */ uint16_t divisor_lo = 65535;
    /* @casm loc=di */ uint16_t divisor_hi = divisor_lo;
    /* @casm wide=di:cx */ uint32_t denom = casm_make32(divisor_hi, divisor_lo);
    denom -= (uint32_t)signed_div;
    value = (int16_t)(/* @casm order=rtl */ crt_signed_long_divide(
#ifdef __CASM__
        (int32_t)(factor = (auxiliary = (value = ((value = rec->price_level) - (auxiliary = difficulty) + 7) * 20))) * rec->recruit_price_numerator,
#else
        (int32_t)(factor = (rec->price_level - difficulty + 7) * 20) * rec->recruit_price_numerator,
#endif
        (int32_t)denom));
    record_offset = nation;
    auxiliary = value;
    value = (uint16_t)(uint8_t)30 * ai_nation_colonists[record_offset];
    value -= turn;
#ifdef __CASM__
    value <<= 1;
#else
    value = (int16_t)((uint16_t)value << 1);
#endif
    if (/* @casm form=or */ value < 0) {
      /* @casm form=sub-zero */ value = 0;
    }
    penalty = value;
    value = auxiliary;
    value += factor;
    purchase_cost = value;
    value += penalty;
    {
      /* @casm wide=dx:ax */ int32_t total = (int32_t)value;
      if (total > rec->gold) goto set_hire_pass;
    }
    {
      /* @casm wide=dx:ax */ int32_t cost = (int32_t)purchase_cost;
      rec->gold -= cost;
    }
  }
  value = random_in_range(0, 2);
  random_dock_index = value;
  europe = ai_europe_record;
  table_offset = value;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  value = ai_europe_hire_recruit(value);
  unit_index = value;
  if (/* @casm form=or */ value < 0) goto set_hire_pass;
  europe_unit_index = value;
  {
    /* @casm loc=al */ uint8_t next = ai_europe_next_recruit(0);
    europe = ai_europe_record;
    europe->dock_recruits[table_offset] = next;
  }
set_hire_pass:
  hire_pass = 0;
  /* @casm branch=near */ goto check_hire_pass_2;
check_hire_pass:
  if (hire_pass == 0) goto read_unit_index_2;
get_unit_next_link_2:
  value = get_unit_next_link(unit_index);
set_unit_index_2:
  unit_index = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto advance_hire_pass;
  if ((ai_game_options & 1) != 0) goto get_unit_next_link_2;
  value = get_colony_owner_status(value);
  if (/* @casm form=or */ value < 0) goto get_unit_next_link_2;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = unit_type_check_c((int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ value == 0) goto check_hire_pass;
  if (hire_pass == 0) goto get_unit_next_link_2;
read_unit_index_2:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 2) {
    value = expansion_score;
    ship_type_mask |= value;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto read_unit_index_6;
  /* @casm branch=near */ if (unit_purchase_blocked != 0) goto read_unit_index_6;
  purchase_option = 0;
  value = unit_type_check_c((int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ value != 0) {
    purchase_option = 1;
  }
  if (ai_colonist_budget > 0) {
    value = purchase_option;
    /* @casm form=inc */ ++value;
    value = random_in_range(0, value);
    if (/* @casm form=or */ value == 0) goto read_ovl_04_thunk_1C3E__far_191F_0C3E;
  }
  /* @casm branch=near */ if (expansion_score == 0) goto read_unit_index_5;
  value = purchase_option;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  value = random_in_range(0, value);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto read_unit_index_5;
  if ((int16_t)(turn) >= 100) goto read_ovl_04_thunk_1C3E__far_191F_0C3E;
  /* @casm branch=near */ goto read_unit_index_5;
read_ovl_04_thunk_1C3E__far_191F_0C3E:
  value = ovl_04_thunk_1C3E__far_191F_0C3E(15);
  /* @casm form=imul */ value = value * 50;
  recruit_cost = value;
  europe = ai_europe_record;
  if (!(europe->purchase_steps == 0)) {
    recruit_cost = 0;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)recruit_cost;
    /* @casm loc=dx */ int16_t cost_hi = (int16_t)(cost >> 16);
    /* @casm loc=ax */ uint16_t cost_lo = (uint16_t)cost;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_hi < cost_hi) goto read_unit_index_5;
    /* @casm flags=reuse */ if (((struct AiEuropeGoldWords *)europe)->gold_hi > cost_hi) goto check_need_capacity;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_lo < cost_lo) goto read_unit_index_5;
  }
check_need_capacity:
  /* @casm branch=near */ if (need_capacity != 0) goto read_unit_index_5;
  if (!(europe->purchase_steps == 0)) {
    /* @casm form=dec */ --europe->purchase_steps;
    /* @casm pad=nop */ goto set_europe;
  }
  ovl_04_thunk_1C14__far_191F_0C14(15, 50);
set_europe:
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)recruit_cost;
    europe = ai_europe_record;
    europe->gold -= cost;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 1;
  value = unit_type_check_c((int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ value == 0) goto set_expansion_score;
  recruit_profession = 28;
  scan_index = 0;
  /* @casm pad=nop */ goto check_scan_index_3;
advance_scan_index_2:
  /* @casm form=inc */ ++scan_index;
check_scan_index_3:
  if (scan_index >= 3) goto read_unit_index_3;
  europe = ai_europe_record;
  table_offset = scan_index;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  value = unit_type_check_c(value);
  if (/* @casm form=or */ value != 0) goto advance_scan_index_2;
  europe = ai_europe_record;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  recruit_profession = value;
  /* @casm form=imul */ destination_offset = unit_index * 28;
  {
    /* @casm loc=al */ uint8_t profession = ai_unit_profession_by_offset[(uint16_t)destination_offset];
    europe->dock_recruits[table_offset] = profession;
  }
read_unit_index_3:
  {
    /* @casm loc=al */ uint8_t profession = (uint8_t)recruit_profession;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_profession_by_offset[(uint16_t)record_offset] = profession;
  }
set_expansion_score:
  expansion_score = 0;
  recruitment_done = 1;
  /* @casm form=dec */ --ai_colonist_budget;
  if (has_colony_flag_13 == 0) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_2;
  /* @casm form=imul */ record_offset = nation * 19;
  /* @casm form=sub-zero */ value = ai_nation_stat_9250[record_offset];
  /* @casm form=sub-zero */ auxiliary = ai_nation_stat_924d[record_offset];
  value += auxiliary;
  value = random_in_range(0, value);
  record_offset = nation;
  /* @casm form=sub-zero */ auxiliary = ai_nation_byte_9428[record_offset];
  if (auxiliary < value) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_2;
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_profession_by_offset[(uint16_t)record_offset] = 21;
read_ovl_04_thunk_1C3E__far_191F_0C3E_2:
  value = ovl_04_thunk_1C3E__far_191F_0C3E(8);
  /* @casm form=imul */ value = value * 50;
  recruit_cost = value;
  europe = ai_europe_record;
  if (!(europe->purchase_counter < 50)) {
    recruit_cost = 0;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)recruit_cost;
    /* @casm loc=dx */ int16_t cost_hi = (int16_t)(cost >> 16);
    /* @casm loc=ax */ uint16_t cost_lo = (uint16_t)cost;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_hi < cost_hi) goto get_unit_next_link_2;
    /* @casm flags=reuse */ if (((struct AiEuropeGoldWords *)europe)->gold_hi > cost_hi) goto read_unit_index_4;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_lo < cost_lo) goto get_unit_next_link_2;
read_unit_index_4:
    europe->gold -= casm_make32((uint16_t)cost_hi, cost_lo);
  }
  /* @casm form=imul */ table_offset = unit_index * 28;
  ai_unit_type_by_offset[(uint16_t)table_offset] = 4;
  if (!(europe->purchase_counter < 50)) {
    europe->purchase_counter -= 50;
    /* @casm branch=near */ goto get_unit_next_link_2;
  }
  ovl_04_thunk_1C14__far_191F_0C14(8, 50);
  /* @casm branch=near pad=nop */ goto get_unit_next_link_2;
read_unit_index_5:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto read_unit_index_6;
  /* @casm form=imul */ record_offset = nation * 19;
  /* @casm form=sub-zero */ value = ai_nation_stat_924e[record_offset];
  value -= expansion_score;
  value = -value;
  /* @casm branch=near */ if (/* @casm form=or */ value <= 0) goto read_unit_index_6;
  table_offset = record_offset;
  value = (/* @casm stage=after-push */ random_in_range(0, 2));
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto read_unit_index_6;
  /* @casm branch=near */ if (ship_type_mask != value) goto read_unit_index_6;
  if ((int16_t)(turn) >= 100) {
    value = random_in_range(value, 2);
    /* @casm form=sub-zero */ auxiliary = ai_nation_stat_924e[table_offset];
    /* @casm branch=near */ if (auxiliary >= value) goto get_unit_next_link_2;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = unit_type_check_c((int8_t)(ai_unit_profession_by_offset[(uint16_t)record_offset]));
  if (/* @casm form=or */ value != 0) {
    value = random_in_range(0, 4);
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto get_unit_next_link_2;
  }
  value = ovl_04_thunk_1C3E__far_191F_0C3E(14);
  /* @casm form=imul */ value = value * 100;
  recruit_cost = value;
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)value;
    europe = ai_europe_record;
    if (europe->gold < cost) goto read_unit_index_6;
    europe->gold -= cost;
  }
  ovl_04_thunk_1C14__far_191F_0C14(14, 100);
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 2;
  value = expansion_score;
  ship_type_mask |= value;
  expansion_score = 0;
  recruitment_done = 1;
  /* @casm form=dec */ --ai_soldier_budget;
  /* @casm branch=near */ goto get_unit_next_link_2;
read_unit_index_6:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 0) goto get_unit_next_link_2;
  /* @casm form=imul */ record_offset = nation * 19;
  /* @casm branch=near */ if (ai_nation_stat_924f[record_offset] != 0) goto get_unit_next_link_2;
  /* @casm branch=near */ if ((int16_t)(turn) <= 50) goto get_unit_next_link_2;
  if ((int16_t)(turn) >= 200) {
    value = random_in_range(0, 3);
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto get_unit_next_link_2;
  }
  value = turn;
  auxiliary = 7;
  secondary = value % auxiliary;
  /* @casm branch=near */ if (/* @casm form=or */ secondary != 0) goto get_unit_next_link_2;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = unit_type_check_c((int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ value != 0) {
    value = random_in_range(0, 7);
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto get_unit_next_link_2;
  }
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 3;
  /* @casm form=imul */ record_offset = nation * 19;
  /* @casm form=inc */ ++ai_nation_stat_924f[record_offset];
  /* @casm branch=near */ goto get_unit_next_link_2;
advance_hire_pass:
  /* @casm form=inc */ ++hire_pass;
check_hire_pass_2:
  if (hire_pass < 2) {
    value = nation;
    value -= 20;
    secondary = value;
    value = find_or_report_unit_at_tile(value, secondary);
    europe_unit_index = value;
    /* @casm branch=near */ goto set_unit_index_2;
  }
  value = get_unit_type_capability(europe_unit_index, 4);
  available_capacity = value;
  if ((ai_game_options & 1) != 0) {
    value = get_unit_type_capability(europe_unit_index, 12);
    available_capacity += value;
  }
  /* @casm branch=near */ if (available_capacity == 0) goto read_nation_5;
  /* @casm branch=near */ if (need_capacity != 0) goto read_nation_5;
  /* @casm branch=near */ if (unit_purchase_blocked != 0) goto read_nation_5;
  if ((ai_game_options & 1) == 0) goto get_unit_type_capability_2;
  /* @casm branch=near */ goto read_nation_5;
get_unit_type_capability_2:
  value = get_unit_type_capability(europe_unit_index, 14);
  europe_cargo_capacity = value;
  value -= available_capacity;
  capacity_deficit = value;
  if ((int16_t)(turn) <= 80) goto check_europe_capability;
  /* @casm pad=nop */ goto set_europe_2;
advance_europe:
  europe->purchase_counter -= auxiliary;
  /* @casm form=inc */ ++europe->purchase_steps;
set_europe_2:
  europe = ai_europe_record;
  value = europe->purchase_counter;
  auxiliary = 50;
  value = (uint16_t)value / (uint16_t)auxiliary;
  /* @casm form=sub-zero */ secondary = europe->purchase_steps;
  /* @casm form=inc */ ++secondary;
  if ((uint16_t)secondary < (uint16_t)value) goto advance_europe;
  goto set_europe_3;
decrement_europe:
  /* @casm form=dec */ --europe->purchase_steps;
  europe->purchase_counter += auxiliary;
set_europe_3:
  europe = ai_europe_record;
  value = europe->purchase_counter;
  value = (uint16_t)value / (uint16_t)auxiliary;
  /* @casm form=inc */ ++value;
  /* @casm form=sub-zero */ secondary = europe->purchase_steps;
  if ((uint16_t)value < (uint16_t)secondary) goto decrement_europe;
check_europe_capability:
  if (europe_capability != 0) goto set_purchase_pass_flag;
  if (europe_cargo_capacity < 6) goto set_purchase_pass_flag;
  /* @casm branch=short */ if ((int16_t)(turn) >= 40) {
    /* @casm form=sub-zero */ value = difficulty;
    value -= 10;
    value = -value;
    /* @casm form=imul */ value = value * 100;
    purchase_cost = value;
  }
  europe = ai_europe_record;
  if (!(europe->artillery_discount == 0)) {
    /* @casm form=dec */ --europe->artillery_discount;
    purchase_cost = 0;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)purchase_cost;
    /* @casm loc=si */ uint16_t cost_lo;
    /* @casm loc=di */ uint16_t cost_hi;
    europe = ai_europe_record;
    if (europe->gold < cost) goto set_purchase_pass_flag;
    auxiliary = nation;
    auxiliary -= 20;
    cost_lo = (uint16_t)cost;
    cost_hi = (uint16_t)(cost >> 16);
    value = (/* @casm stage=after-push */ create_unit(11, nation, auxiliary, auxiliary));
    unit_index = value;
    if (/* @casm form=or */ value < 0) goto set_purchase_pass_flag;
    /* @casm form=dec */ --capacity_deficit;
    europe = ai_europe_record;
    europe->gold -= casm_make32(cost_hi, cost_lo);
  }
set_purchase_pass_flag:
  purchase_pass_flag = 0;
  europe = ai_europe_record;
  {
    /* @casm wide=dx:ax */ int32_t signed_div = (int32_t)europe->recruit_price_divisor;
    /* @casm loc=cx */ uint16_t divisor_lo = 65535;
    /* @casm loc=si */ uint16_t divisor_hi = divisor_lo;
    /* @casm wide=si:cx */ uint32_t denom = casm_make32(divisor_hi, divisor_lo);
    denom -= (uint32_t)signed_div;
    value = (int16_t)(/* @casm order=rtl */ crt_signed_long_divide(
#ifdef __CASM__
      (int32_t)(table_offset = (auxiliary = (value = ((((auxiliary = (value = ((value = ((europe->price_level + 7) << 1)) - (auxiliary = (/* @casm form=imm16 */ ((uint16_t)difficulty & 0xFE)))))) << 2) + auxiliary) << 1)))) * europe->recruit_price_numerator,
#else
      (int32_t)(table_offset = (((((europe->price_level + 7) << 1) - (int16_t)((uint16_t)difficulty & 0xFE)) * 5) << 1)) * europe->recruit_price_numerator,
#endif
      (int32_t)denom));
  }
  table_offset += value;
  purchase_cost = table_offset;
  europe = ai_europe_record;
  if (!(europe->purchase_steps != 0)) {
    value = ovl_04_thunk_1C3E__far_191F_0C3E(15);
    /* @casm form=imul */ value = value * 50;
    table_offset += value;
    purchase_cost = table_offset;
  }
  if ((int16_t)(turn) >= 100) {
    /* @casm form=sub-zero */ value = difficulty;
    value = value * table_offset;
    auxiliary = value;
    value <<= 2;
    value += auxiliary;
    value <<= 1;
    auxiliary = -100;
    value = value / auxiliary;
    purchase_cost += value;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)purchase_cost;
    /* @casm loc=dx */ int16_t cost_hi = (int16_t)(cost >> 16);
    /* @casm loc=ax */ uint16_t cost_lo = (uint16_t)cost;
    europe = ai_europe_record;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_hi < cost_hi) goto check_purchase_pass_flag;
    /* @casm flags=reuse */ if (((struct AiEuropeGoldWords *)europe)->gold_hi > cost_hi) goto random_in_range_2;
    /* @casm branch=near */ if (((struct AiEuropeGoldWords *)europe)->gold_lo < cost_lo) goto check_purchase_pass_flag;
  }
random_in_range_2:
  value = random_in_range(0, 2);
  random_dock_index = value;
  europe = ai_europe_record;
  table_offset = value;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  value = ai_europe_hire_recruit(value);
  unit_index = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto read_nation_5;
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 1) goto set_europe_4;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 4) goto check_unit_type_2;
set_europe_4:
  europe = ai_europe_record;
  if (!(europe->purchase_steps != 0)) {
    value = ovl_04_thunk_1C3E__far_191F_0C3E(15);
    /* @casm form=imul */ value = value * -50;
    purchase_cost += value;
    (/* @casm form=shared-call anchor=here order=rtl */ ovl_04_thunk_1A2E__far_191F_0A2E(15, 50));
    /* @casm pad=nop */ goto read_unit_index_7;
  }
  /* @casm form=inc */ ++europe->purchase_steps;
  /* @casm pad=nop */ goto read_unit_index_7;
check_unit_type_2:
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 2) {
    value = ovl_04_thunk_19EA__far_191F_09EA(14);
    /* @casm form=imul */ value = value * -100;
    purchase_cost += value;
    (/* @casm form=shared-call order=rtl */ ovl_04_thunk_1A2E__far_191F_0A2E(14, 100));
    goto read_unit_index_7;
  }
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 5) goto read_unit_index_7;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 4;
read_unit_index_7:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 4) goto set_europe_5;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 1;
  value = unit_type_check_c((int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]);
  if (/* @casm form=or */ value == 0) goto set_europe_5;
  recruit_profession = 28;
  scan_index = 0;
  /* @casm pad=nop */ goto check_scan_index_4;
advance_scan_index_3:
  /* @casm form=inc */ ++scan_index;
check_scan_index_4:
  if (scan_index >= 3) goto read_unit_index_8;
  europe = ai_europe_record;
  table_offset = scan_index;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  value = unit_type_check_c(value);
  if (/* @casm form=or */ value != 0) goto advance_scan_index_3;
  europe = ai_europe_record;
  /* @casm form=sub-zero */ value = europe->dock_recruits[table_offset];
  recruit_profession = value;
  /* @casm form=imul */ destination_offset = unit_index * 28;
  {
    /* @casm loc=al */ uint8_t profession = ai_unit_profession_by_offset[(uint16_t)destination_offset];
    europe->dock_recruits[table_offset] = profession;
  }
read_unit_index_8:
  {
    /* @casm loc=al */ uint8_t profession = (uint8_t)recruit_profession;
    /* @casm form=imul */ record_offset = unit_index * 28;
    ai_unit_profession_by_offset[(uint16_t)record_offset] = profession;
  }
set_europe_5:
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)purchase_cost;
    europe = ai_europe_record;
    europe->gold -= cost;
  }
  if (!(europe->purchase_steps != 0)) {
    ovl_04_thunk_1C14__far_191F_0C14(15, 50);
    goto check_has_colony_flag_13;
  }
  europe = ai_europe_record;
  /* @casm form=dec */ --europe->purchase_steps;
check_has_colony_flag_13:
  if (has_colony_flag_13 == 0) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_3;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_profession_by_offset[(uint16_t)record_offset] == 21) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_3;
  /* @casm form=imul */ table_offset = nation * 19;
  /* @casm form=sub-zero */ value = ai_nation_stat_9250[table_offset];
  /* @casm form=sub-zero */ auxiliary = ai_nation_stat_924d[table_offset];
  value += auxiliary;
  table_offset = record_offset;
  value = (/* @casm stage=after-push */ random_in_range(0, value));
  record_offset = nation;
  /* @casm form=sub-zero */ auxiliary = ai_nation_byte_9428[record_offset];
  if (auxiliary < value) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_3;
  ai_unit_profession_by_offset[(uint16_t)table_offset] = 21;
read_ovl_04_thunk_1C3E__far_191F_0C3E_3:
  value = ovl_04_thunk_1C3E__far_191F_0C3E(8);
  /* @casm form=imul */ value = value * 50;
  recruit_cost = value;
  if ((int16_t)(turn) >= 100) {
    /* @casm form=sub-zero */ value = difficulty;
    value = value * recruit_cost;
    auxiliary = value;
    value <<= 2;
    value += auxiliary;
    value <<= 1;
    auxiliary = -100;
    value = value / auxiliary;
    recruit_cost += value;
  }
  europe = ai_europe_record;
  if (!(europe->purchase_counter < 50)) {
    recruit_cost = 0;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)recruit_cost;
    if (europe->gold < cost) goto read_unit_index_9;
    europe->gold -= cost;
  }
read_unit_index_9:
  /* @casm form=imul */ record_offset = unit_index * 28;
  ai_unit_type_by_offset[(uint16_t)record_offset] = 4;
  europe = ai_europe_record;
  if (!(europe->purchase_counter < 50)) {
    europe->purchase_counter -= 50;
    goto europe_next_recruit;
  }
  ovl_04_thunk_1C14__far_191F_0C14(8, 50);
europe_next_recruit:
  {
    /* @casm loc=al */ uint8_t next = ai_europe_next_recruit(0);
    europe = ai_europe_record;
    table_offset = random_dock_index;
    europe->dock_recruits[table_offset] = next;
  }
  value = 1;
  recruitment_flag = value;
  purchase_pass_flag = value;
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm form=sub-zero */ record_offset = ai_unit_type_by_offset[(uint16_t)record_offset];
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  /* @casm form=sub-zero */ value = ai_unit_type_props_cost_by_offset[(uint16_t)record_offset];
  capacity_deficit -= value;
check_purchase_pass_flag:
  if (purchase_pass_flag == 0) goto read_nation_5;
  /* @casm branch=near */ if (capacity_deficit > 0) goto set_purchase_pass_flag;
read_nation_5:
  record_offset = nation;
  if (ai_nation_byte_945a[record_offset] != 0) {
    /* @casm form=sub-zero */ value = ai_nation_byte_945a[record_offset];
    /* @casm pad=nop */ goto set_target_quantity;
  }
  /* @casm form=sub-zero */ value = 0;
set_target_quantity:
  target_quantity = value;
  {
    /* @casm loc=al */ uint8_t turn_low = ai_turn_low;
    /* @casm form=imm16 */ value = (uint16_t)turn_low & 1;
  }
  value = /* @casm form=imm16 */ (uint16_t)value >= 1;
  target_quantity += value;
set_purchase_pass_flag_2:
  purchase_pass_flag = 0;
  value = nation;
  value -= 20;
  secondary = value;
  value = find_or_report_unit_at_tile(value, secondary);
  /* @casm branch=near pad=nop */ goto set_unit_index_3;
get_sorted_pos_2:
  value = get_sorted_pos(unit_index, 0);
  trade_goods_type = value;
  if (value != 15) goto read_cargo_price_scratch;
  value = get_nibble(unit_index, 0);
  ai_cargo_price_scratch = value;
  value += 49;
  auxiliary = 50;
  value = value / auxiliary;
  ai_cargo_price_scratch = value;
  europe = ai_europe_record;
  {
    /* @casm loc=al */ uint8_t steps = (uint8_t)value;
    europe->purchase_steps += steps;
  }
  sorted_list_reindex(unit_index, 0);
  /* @casm pad=nop */ goto read_unit_index_10;
read_cargo_price_scratch:
  if (value == 8) {
    sorted_list_reindex(unit_index, 0);
    value = ai_cargo_price_scratch;
    europe = ai_europe_record;
    europe->purchase_counter += value;
    goto read_unit_index_10;
  }
  value = ovl_04_thunk_1DC6__far_191F_0DC6(unit_index, 0, 100);
  (/* @casm order=rtl */ ai_update_nation_treasury(ai_treasury_nation, (int32_t)value));
read_unit_index_10:
  /* @casm form=imul */ record_offset = unit_index * 28;
  /* @casm branch=near */ if (ai_unit_holds_occupied_by_offset[(uint16_t)record_offset] != 0) goto get_sorted_pos_2;
  if (recruitment_flag == 0) goto set_trade_goods_type;
  {
    /* @casm loc=al */ uint8_t cargo = (uint8_t)europe_cargo_capacity;
    /* @casm form=imul */ record_offset = unit_index * 28;
    /* @casm form=sub-zero */ record_offset = ai_unit_type_by_offset[(uint16_t)record_offset];
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if (/* @casm form=dir-rm */ ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] != cargo) goto set_trade_goods_type;
  }
  recruitment_flag = 0;
  purchase_pass_flag = 1;
  ovl_08_thunk_1EC2__far_191F_0EC2(unit_index);
read_unit_index_11:
  value = unit_index;
  value = get_unit_next_link(value);
set_unit_index_3:
  unit_index = value;
  /* @casm branch=near */ if (purchase_pass_flag != 0) goto check_purchase_pass_flag_2;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto check_purchase_pass_flag_2;
  /* @casm form=imul */ record_offset = value * 28;
  if ((ai_unit_flags_by_offset[(uint16_t)record_offset] & 128) == 0) goto check_unit_type_3;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 11) goto read_unit_index_11;
check_unit_type_3:
  /* @casm form=imul */ record_offset = value * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto read_unit_index_11;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto read_unit_index_11;
  ai_unit_colony_id_by_offset[(uint16_t)record_offset] = 255;
  /* @casm branch=near pad=nop */ goto read_unit_index_10;
set_trade_goods_type:
  trade_goods_type = 15;
read_unit_index_12:
  {
    /* @casm loc=al */ uint8_t held;
    /* @casm form=imul */ record_offset = unit_index * 28;
    held = ai_unit_holds_occupied_by_offset[(uint16_t)record_offset];
    /* @casm form=sub-zero */ record_offset = ai_unit_type_by_offset[(uint16_t)record_offset];
    auxiliary = record_offset;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    record_offset += auxiliary;
    record_offset <<= 1;
    if (/* @casm form=dir-rm */ ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset] != held) goto check_need_capacity_2;
  }
  /* @casm branch=near */ goto set_purchase_pass_flag_3;
check_need_capacity_2:
  /* @casm branch=near */ if (need_capacity != 0) goto set_purchase_pass_flag_3;
  record_offset = nation;
  if (ai_nation_owned_colonies[record_offset] != 0) goto read_trade_goods_type;
  /* @casm branch=near */ goto set_purchase_pass_flag_3;
read_trade_goods_type:
  {
    /* @casm loc=al */ int8_t target = (int8_t)target_quantity;
    record_offset = trade_goods_type;
    if (ai_cargo_stock_target[record_offset] >= target) goto check_recruitment_done;
  }
  if (unit_purchase_blocked == 0) goto check_trade_goods_type;
check_recruitment_done:
  if (recruitment_done != 0) goto read_unit_index_13;
  if (ship_type_mask == 0) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_4;
read_unit_index_13:
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = record_offset;
  {
    /* @casm loc=bl */ uint8_t unit_type = ai_unit_type_by_offset[(uint16_t)record_offset];
    table_offset = value;
    /* @casm form=sub-zero */ value = ai_unit_holds_occupied_by_offset[(uint16_t)table_offset];
    /* @casm form=sub-zero */ record_offset = unit_type;
  }
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  /* @casm form=sub-zero */ auxiliary = ai_unit_type_props_cargo_capacity_by_offset[(uint16_t)record_offset];
  auxiliary -= value;
  if (auxiliary > 2) goto read_ovl_04_thunk_1C3E__far_191F_0C3E_4;
  if (unit_purchase_blocked == 0) goto check_trade_goods_type;
read_ovl_04_thunk_1C3E__far_191F_0C3E_4:
  value = ovl_04_thunk_1C3E__far_191F_0C3E(trade_goods_type);
  value = value * ai_cargo_price_scratch;
  recruit_cost = value;
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)value;
    europe = ai_europe_record;
    if (europe->gold < cost) goto check_trade_goods_type;
  }
  ovl_04_thunk_1D8E__far_191F_0D8E(unit_index, trade_goods_type, 100);
  record_offset = trade_goods_type;
  /* @casm form=dec */ --ai_cargo_stock_target[record_offset];
check_trade_goods_type:
  if ((/* @casm form=dec */ --trade_goods_type) < 0) goto set_purchase_pass_flag_3;
  /* @casm branch=near */ goto read_unit_index_12;
set_purchase_pass_flag_3:
  ovl_08_thunk_1EC2__far_191F_0EC2(unit_index);
  purchase_pass_flag = 1;
  /* @casm branch=near */ goto read_unit_index_11;
check_purchase_pass_flag_2:
  /* @casm branch=near */ if (purchase_pass_flag != 0) goto set_purchase_pass_flag_2;
done:
  return;
}

/* +0x6D8D */
/* @casm-pad bytes=1 byte=0x90 */
/* run_ai_nation_turn data views (DS offsets from the original +0x6D8E..+0x72CB body). */
#ifdef __CASM__
/* @casm-mem addr=0x2D12 */
extern int16_t ai_turn_last_unit;
#else
#define ai_turn_last_unit ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2D12))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D14 */
extern int16_t ai_turn_repeat_count;
#else
#define ai_turn_repeat_count ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2D14))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1740 */
extern int16_t ai_turn_word_1740;
#else
#define ai_turn_word_1740 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1740))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ai_turn_palette_seed;
#else
#define ai_turn_palette_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0848 */
extern uint8_t ai_turn_nation_color_bytes[];
#else
#define ai_turn_nation_color_bytes (((uint8_t *)(void *)(g_dos_ds + 0x0848)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0CC */
extern uint8_t ai_turn_tally_bytes[];
#else
#define ai_turn_tally_bytes (((uint8_t *)(void *)(g_dos_ds + 0xA0CC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0BC */
extern uint8_t ai_turn_tally_copy_bytes[];
#else
#define ai_turn_tally_copy_bytes (((uint8_t *)(void *)(g_dos_ds + 0xA0BC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0D4 */
extern uint8_t ai_turn_tally_8_byte;
#else
#define ai_turn_tally_8_byte ((*(uint8_t *)(void *)(g_dos_ds + 0xA0D4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0DA */
extern uint8_t ai_turn_tally_14_byte;
#else
#define ai_turn_tally_14_byte ((*(uint8_t *)(void *)(g_dos_ds + 0xA0DA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA0DB */
extern uint8_t ai_turn_tally_15_byte;
#else
#define ai_turn_tally_15_byte ((*(uint8_t *)(void *)(g_dos_ds + 0xA0DB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89C */
extern uint8_t ai_turn_flagged_count;
#else
#define ai_turn_flagged_count ((*(uint8_t *)(void *)(g_dos_ds + 0xA89C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95F2 */
extern uint8_t ai_turn_flag_bytes[];
#else
#define ai_turn_flag_bytes (((uint8_t *)(void *)(g_dos_ds + 0x95F2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0828 */
extern uint8_t ai_turn_interactive_byte;
#else
#define ai_turn_interactive_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x0828)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x082B */
extern uint8_t ai_turn_jump_requested;
#else
#define ai_turn_jump_requested ((*(uint8_t *)(void *)(g_dos_ds + 0x082B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C2 */
extern int16_t ai_turn_game_active_word;
#else
extern uint16_t ovl03_endgame_active;
#define ai_turn_game_active_word (ovl03_endgame_active)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0826 */
extern int16_t ai_turn_show_moves;
#else
#define ai_turn_show_moves ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0826))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern int16_t ai_turn_view_nation_word;
#else
#define ai_turn_view_nation_word (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern int16_t ai_turn_show_all_moves;
#else
#define ai_turn_show_all_moves ((*(int16_t *)(void *)&debug_reveal))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5390 */
extern int16_t ai_turn_word_5390;
#else
#define ai_turn_word_5390 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x5390))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8848 */
extern uint8_t ai_turn_nation_tribe_bytes[];
#else
#define ai_turn_nation_tribe_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x40)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883C */
extern uint8_t ai_turn_nation_tribe_flags[];
#else
#define ai_turn_nation_tribe_flags (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x34)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x008D */
extern int8_t ai_turn_colony_8d_by_offset[];
#else
#define ai_turn_colony_8d_by_offset (((int8_t *)(void *)(g_dos_ds + 0x008D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00AA */
extern uint8_t ai_turn_colony_aa_by_offset[];
#else
#define ai_turn_colony_aa_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x00AA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00B6 */
extern uint8_t ai_turn_colony_b6_by_offset[];
#else
#define ai_turn_colony_b6_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)x_offsets) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x00B8 */
extern uint8_t ai_turn_colony_b8_by_offset[];
#else
#define ai_turn_colony_b8_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)x_offsets) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x001B */
extern uint8_t ai_turn_colony_1b_by_offset[];
#else
#define ai_turn_colony_1b_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x001B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x001C */
extern uint8_t ai_turn_colony_1c_by_offset[];
#else
#define ai_turn_colony_1c_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x001C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x001A */
extern uint8_t ai_turn_colony_nation_by_offset[];
#else
#define ai_turn_colony_nation_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x001A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x17BA */
extern uint8_t ai_turn_trace_pass_format[];
#else
#define ai_turn_trace_pass_format (((uint8_t *)(void *)(g_dos_ds + 0x17BA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x17CE */
extern uint8_t ai_turn_trace_class_format[];
#else
#define ai_turn_trace_class_format (((uint8_t *)(void *)(g_dos_ds + 0x17CE)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x72DB seg=0x0000 cc=far-caller */
extern void dispatch_ai_unit_order_via_thunk(int16_t unit_index);
#else
#define dispatch_ai_unit_order_via_thunk dispatch_ai_unit_order
#endif
#ifdef __CASM__
/* @casm-stub addr=0x7312 seg=0x0000 cc=far-caller */
extern void dispatch_plan_ai_nation_turn(int16_t nation);
#else
#define dispatch_plan_ai_nation_turn plan_ai_nation_turn
#endif
#ifdef __CASM__
/* @casm-stub addr=0x7321 seg=0x0000 cc=far-caller */
extern void dispatch_refresh_ai_colony(int16_t colony_index);
#else
#define dispatch_refresh_ai_colony refresh_ai_colony
#endif
#ifdef __CASM__
/* @casm-stub addr=0x7330 seg=0x0000 cc=far-caller */
extern void dispatch_rebuild_ai_priority_entries(int16_t nation);
#else
#define dispatch_rebuild_ai_priority_entries plan_ai_nation_strategy
#endif
#ifdef __CASM__
/* @casm-stub addr=0x733F seg=0x0000 cc=far-caller */
extern void dispatch_plan_ai_nation_strategy(int16_t nation);
#else
#define dispatch_plan_ai_nation_strategy rebuild_ai_priority_entries
#endif
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void ai_turn_poll_mouse(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void ai_turn_wait_mouse_release(int16_t mode, int16_t button_state);
/* @casm-stub addr=0x181F:0x097A cc=far-caller reg-args=ax */
extern int16_t ai_turn_unit_is_busy(int16_t unit_index);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x077E cc=far-caller */
extern void ai_turn_trace(uint8_t *format, int16_t a, int16_t b, int16_t c);
#else
#define ai_turn_trace defense_helper_1896E
#endif
/* --- Nation turn orchestration and unit processing passes --- */

/* @casm-func addr=0x6D8E seg=0x0000 size=1341 cc=far-caller save-regs=si locals="int16_t is_carrier, int16_t message_kind, int16_t unit_count_before, int16_t stop_turn, int16_t should_process, int16_t pass_index, int16_t reserved_word_a, int16_t record_index, int32_t start_tick, int16_t trace_enabled, int16_t reserved_word_b, int16_t unit_index, int16_t key, int16_t progress_x" label=ovl_13_thunk_0638 */
void run_ai_nation_turn(int16_t nation) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t is_carrier;
  /* @casm init=uninit */ int16_t message_kind;
  /* @casm init=uninit */ int16_t unit_count_before;
  /* @casm init=uninit */ int16_t stop_turn;
  /* @casm init=uninit */ int16_t should_process;
  int16_t pass_index;
  int16_t reserved_word_a;
  int16_t record_index;
  int32_t start_tick;
  int16_t trace_enabled;
  int16_t reserved_word_b;
  int16_t unit_index;
  int16_t key;
  int16_t progress_x;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  ai_turn_last_unit = -1;
  /* @casm form=sub-zero */ value = 0;
  trace_enabled = value;
  ai_turn_word_1740 = value;
  call_palette_update(ai_turn_palette_seed);
  value = nation;
  ai_purchase_nation_word = value;
  advance_turn_inner_18772(value);
  value = ai_turn_nation_color_bytes[nation];
  draw_fill_offscreen(value);
  value = ai_turn_nation_color_bytes[nation];
  value -= 8;
  progress_x = value;
  crt_memset_and_labs(ai_turn_tally_bytes, 0, 16);
  ai_nation_flagged_colonies[nation] = 0;
  ai_turn_flagged_count = 0;
  record_index = 0;
  do {
    if ((ai_turn_flag_bytes[record_index] & 8) != 0) {
      /* @casm form=inc */ ++ai_turn_flagged_count;
    }
    /* @casm form=inc */ ++record_index;
  } while (record_index < 16);
  draw_sprite_to_offscreen(0, progress_x);
  record_index = 0;
  /* @casm pad=nop */ goto check_colony;
scan_colony:
  {
    /* @casm loc=al */ uint8_t nation_byte = (uint8_t)nation;
    if (/* @casm form=dir-rm */ ai_colony_nation_by_offset[(uint16_t)(/* @casm form=imul */ (record_index * 202))] != nation_byte) goto next_colony;
  }
  dispatch_refresh_ai_colony(record_index);
  record_offset = selected_colony_offset;
#ifdef __CASM__
  if (ai_turn_colony_8d_by_offset[(uint16_t)record_offset] < 0) goto check_colony_tier;
  {
    /* @casm loc=ax */ int16_t tier = ai_turn_colony_8d_by_offset[(uint16_t)record_offset];
    record_offset = tier;
    /* @casm form=inc */ ++ai_turn_tally_bytes[(uint16_t)record_offset];
  }
check_colony_tier:
  record_offset = selected_colony_offset;
  if ((uint8_t)ai_turn_colony_8d_by_offset[(uint16_t)record_offset] == 15) {
    /* @casm form=inc */ ++ai_turn_tally_15_byte;
  }
  if (*(uint16_t *)&ai_turn_colony_b8_by_offset[(uint16_t)record_offset] == 0) {
    /* @casm form=inc */ ++ai_turn_tally_15_byte;
  }
  if (*(uint16_t *)&ai_turn_colony_aa_by_offset[(uint16_t)record_offset] == 0) {
    /* @casm form=inc */ ++ai_turn_tally_8_byte;
  }
  if (*(uint16_t *)&ai_turn_colony_b6_by_offset[(uint16_t)record_offset] == 0) {
    /* @casm form=inc */ ++ai_turn_tally_14_byte;
  }
  if ((ai_turn_colony_1b_by_offset[(uint16_t)record_offset] & 0x10) != 0) {
    /* @casm form=inc */ ++ai_nation_flagged_colonies[nation];
  }
  record_offset = selected_colony_offset;
  ai_turn_colony_1c_by_offset[(uint16_t)record_offset] &= 0xdf;
#else
  if ((int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x008Du)) < 0) goto check_colony_tier;
  {
    int16_t tier = (int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x008Du));
    record_offset = tier;
    ++ai_turn_tally_bytes[(uint16_t)record_offset];
  }
check_colony_tier:
  record_offset = selected_colony_offset;
  if (*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x008Du)) == 15u) {
    ++ai_turn_tally_15_byte;
  }
  if (((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x00B8u)))->v == 0u) {
    ++ai_turn_tally_15_byte;
  }
  if (((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x00AAu)))->v == 0u) {
    ++ai_turn_tally_8_byte;
  }
  if (((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x00B6u)))->v == 0u) {
    ++ai_turn_tally_14_byte;
  }
  if ((*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x001Bu)) & 0x10u) != 0u) {
    ++ai_nation_flagged_colonies[nation];
  }
  record_offset = selected_colony_offset;
  *casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x001Cu)) &= 0xdfu;
#endif
next_colony:
  /* @casm form=inc */ ++record_index;
check_colony:
  value = colony_count;
  if (record_index < value) goto scan_colony;
  draw_sprite_to_offscreen(1, progress_x);
  crt_memcpy(ai_turn_tally_copy_bytes, ai_turn_tally_bytes, 16);
  /* @casm form=sub-zero */ value = 0;
  unit_index = value;
  goto check_unit;
uncount_cargo:
  record_offset = get_sorted_pos(unit_index, record_index);
  /* @casm form=dec */ --ai_turn_tally_bytes[(uint16_t)record_offset];
  /* @casm form=inc */ ++record_index;
check_cargo:
  value = (uint8_t)ai_unit_holds_occupied_by_offset[(uint16_t)(/* @casm form=imul */ (unit_index * 28))];
  if (value > record_index) goto uncount_cargo;
check_unit_type:
  if (ai_unit_type_by_offset[(uint16_t)(/* @casm form=imul */ (unit_index * 28))] != 2) goto next_unit;
  /* @casm form=dec */ --ai_turn_tally_14_byte;
next_unit:
  /* @casm form=inc */ ++unit_index;
check_unit:
  value = unit_count;
  if (unit_index >= value) goto scan_tribes;
  /* @casm form=imul */ record_offset = unit_index * 28;
  {
    /* @casm loc=al */ uint8_t owner_byte = ai_unit_owner_by_offset[(uint16_t)record_offset];
    /* @casm loc=cl */ uint8_t nation_byte;
    owner_byte &= 15;
    nation_byte = (uint8_t)nation;
    if (owner_byte != nation_byte) goto next_unit;
  }
  if (ai_unit_type_by_offset[(uint16_t)record_offset] != 12) goto check_cargo_type;
  if ((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset] < 0) goto check_cargo_type;
  select_colony((int8_t)ai_unit_colony_id_by_offset[(uint16_t)record_offset]);
  {
    /* @casm loc=al */ uint8_t nation_byte = (uint8_t)nation;
    record_offset = selected_colony_offset;
#ifdef __CASM__
    if (/* @casm form=dir-rm */ ai_turn_colony_nation_by_offset[(uint16_t)record_offset] != nation_byte) goto check_cargo_type;
#else
    if (*casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x001Au)) != nation_byte) goto check_cargo_type;
#endif
  }
#ifdef __CASM__
  ai_turn_colony_1c_by_offset[(uint16_t)record_offset] |= 0x20;
#else
  *casm_ds_u8_ptr((uint16_t)((uint16_t)record_offset + 0x001Cu)) |= 0x20u;
#endif
check_cargo_type:
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] < 13) goto check_unit_type;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] > 18) goto check_unit_type;
  record_index = 0;
  goto check_cargo;
scan_tribes:
  record_index = 0;
scan_tribe:
  if (((uint8_t)colony_flag_byte_get(nation, record_index) & 8) == 0) goto decay_tribe;
  /* @casm form=imul */ record_offset = nation * 316;
  record_offset += record_index;
  if (ai_turn_nation_tribe_bytes[(uint16_t)record_offset] != 0) goto decay_tribe;
  {
    /* @casm loc=si */ int16_t tribe_offset = record_offset;
    if (/* @casm form=or */ (/* @casm order=rtl stage=after-push */ random_in_range(0, 3)) != 0) goto decay_tribe;
    ai_turn_nation_tribe_flags[(uint16_t)tribe_offset] &= 0xb7;
    ai_turn_nation_tribe_flags[(uint16_t)tribe_offset] |= 1;
  }
decay_tribe:
  {
    /* @casm loc=si form=imul */ int16_t nation_offset = nation * 316;
    record_offset = record_index;
    if (ai_turn_nation_tribe_bytes[(uint16_t)(record_offset + nation_offset)] == 0) goto next_tribe;
    /* @casm form=dec */ --ai_turn_nation_tribe_bytes[(uint16_t)(record_offset + nation_offset)];
  }
next_tribe:
  /* @casm form=inc */ ++record_index;
  if (record_index < 4) goto scan_tribe;
  draw_sprite_to_offscreen(2, progress_x);
  select_music_for_state();
  dispatch_rebuild_ai_priority_entries(nation);
  draw_sprite_to_offscreen(3, progress_x);
  select_music_for_state();
  dispatch_plan_ai_nation_strategy(nation);
  dispatch_plan_ai_nation_turn(nation);
  draw_sprite_to_offscreen(4, progress_x);
  select_music_for_state();
  set_music_driver();
next_round:
  select_music_for_state();
  /* @casm form=sub-zero */ ai_turn_poll_mouse(0);
  if (ai_turn_interactive_byte == 0) goto start_passes;
  if (mouse_click_event != 0) goto read_command;
  if (/* @casm form=or */ keyboard_buffer_has_key() == 0) goto start_passes;
read_command:
  key = 27;
  value = (uint16_t)(dos_relocated_address(0x181F, 0x00F6) >> 16);
  /* @casm form=imm16 */ value |= 0x00F6;
  /* @casm flags=reuse */ if (value != 0) {
    key = read_key();
  }
  value = crt_toupper_check(key);
  key = value;
  if (value == 74) {
    ai_turn_jump_requested = 1;
    /* @casm pad=nop */ goto start_passes;
  }
  turn_overlay_show_turn_message_5(5);
  ai_turn_game_active_word = 0;
start_passes:
  pass_index = 0;
  /* @casm branch=near */ goto check_pass;
not_carrier:
  is_carrier = 0;
classify_unit:
  if (pass_index != 0) goto mark_process;
  if (is_carrier == 0) goto mark_skip;
mark_process:
  should_process = 1;
  /* @casm branch=near pad=nop */ goto run_unit;
mark_skip:
  should_process = 0;
  /* @casm branch=near */ goto run_unit;
unit_ready:
  /* @casm branch=near */ if (should_process == 0) goto previous_unit;
  value = ai_turn_last_unit;
  if (unit_index == value) {
    /* @casm form=inc */ ++ai_turn_repeat_count;
    if (ai_turn_repeat_count <= 20) goto show_unit;
    update_unit_field_02(unit_index);
    /* @casm pad=nop */ goto show_unit;
  }
  value = unit_index;
  ai_turn_last_unit = value;
  ai_turn_repeat_count = 0;
show_unit:
  if (ai_turn_show_moves == 0) goto trace_unit;
  value = ai_turn_view_nation_word;
  if (nation == value) goto focus_unit;
  if (ai_turn_show_all_moves == 0) goto trace_unit;
focus_unit:
  ai_turn_word_5390 = 0;
  value = unit_index;
  active_unit = value;
  /* @casm form=imul */ record_offset = value * 28;
  {
    /* @casm loc=si */ int16_t unit_offset = record_offset;
    if (/* @casm form=or */ (/* @casm order=rtl stage=after-push */ check_bounds_2d(
        (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_x_by_offset[(uint16_t)record_offset]),
        (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_y_by_offset[(uint16_t)record_offset]))) == 0) goto init_display;
    viewport_target_x = ai_unit_x_by_offset[(uint16_t)unit_offset];
    viewport_target_y = ai_unit_y_by_offset[(uint16_t)unit_offset];
  }
init_display:
  turn_overlay_init_display(1, 0);
  value = unit_count;
  unit_count_before = value;
trace_unit:
  if (trace_enabled == 0) goto run_unit_turn;
  /* @casm form=imul */ record_offset = unit_index * 28;
  {
    /* @casm loc=si */ int16_t unit_offset = record_offset;
    (/* @casm order=rtl stage=after-push */ ai_turn_trace(ai_turn_trace_pass_format, pass_index, unit_index,
        (int8_t)ai_unit_profession_by_offset[(uint16_t)record_offset]));
    (/* @casm order=rtl */ ai_turn_trace(ai_turn_trace_class_format,
        (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_type_by_offset[(uint16_t)unit_offset]),
        (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_x_by_offset[(uint16_t)unit_offset]),
        (int16_t)(/* @casm loc=ax */ (uint16_t)ai_unit_y_by_offset[(uint16_t)unit_offset])));
  }
run_unit_turn:
  dispatch_ai_unit_order_via_thunk(unit_index);
  value = unit_count;
  if (unit_count_before != value) goto check_pause;
  if (is_carrier == 0) goto check_pause;
  if (/* @casm form=or */ ai_turn_unit_is_busy(unit_index) != 0) goto check_pause;
  /* @casm form=imul */ record_offset = unit_index * 28;
  value = (uint8_t)ai_unit_type_by_offset[(uint16_t)record_offset];
  value -= 10;
  /* @casm branch=near flags=reuse */ if (value == 0) goto carrier_kind_2;
  /* @casm form=dec */ --value;
  /* @casm flags=reuse */ if (value != 0) {
    message_kind = 1;
    /* @casm pad=nop2 */ goto insert_priority;
  }
  message_kind = 3;
insert_priority:
  (/* @casm order=rtl */ dispatch_insert_ai_priority_entry(nation,
      Unit[unit_index].x,
      (/* @casm form=cache-index */ Unit[unit_index]).y,
      2, message_kind));
check_pause:
  if (ai_turn_show_moves == 0) goto end_unit;
  value = ai_turn_view_nation_word;
  if (nation == value) goto check_wait;
  if (ai_turn_show_all_moves == 0) goto end_unit;
check_wait:
  value = unit_count;
  if (unit_count_before != value) goto start_wait;
  if (/* @casm form=or */ ai_turn_unit_is_busy(unit_index) != 0) goto end_unit;
start_wait:
  start_tick = get_timer_count_indirect();
wait_tick:
  {
    /* @casm wide=dx:ax */ int32_t now = get_timer_count_indirect();
    /* @casm wide=bx:cx */ int32_t deadline = start_tick + 30;
    /* Compare the signed high words first, then the unsigned low words.
       The high-word less-than branch goes straight back to the timer poll. */
    if ((int16_t)(now >> 16) > (int16_t)(deadline >> 16)) goto end_unit;
    /* @casm flags=reuse */ if ((int16_t)(now >> 16) < (int16_t)(deadline >> 16)) goto wait_tick;
    if ((uint16_t)now >= (uint16_t)deadline) goto end_unit;
  }
  goto wait_tick;
carrier_kind_2:
  message_kind = 2;
  /* @casm pad=nop */ goto insert_priority;
end_unit:
  stop_turn = 1;
  if (ai_turn_interactive_byte == 0) goto run_unit;
  ai_turn_word_5390 = 1;
run_unit:
  /* @casm branch=near */ if (/* @casm form=or */ ai_turn_unit_is_busy(unit_index) != 0) goto unit_ready;
previous_unit:
  /* @casm form=dec */ --unit_index;
check_previous:
  if (stop_turn != 0) goto next_pass;
  if (unit_index < 0) goto next_pass;
  /* @casm form=imul */ record_offset = unit_index * 28;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 12) goto carrier;
  if (ai_unit_type_by_offset[(uint16_t)record_offset] == 10) goto carrier;
  /* @casm branch=near */ if (ai_unit_type_by_offset[(uint16_t)record_offset] != 11) goto not_carrier;
carrier:
  is_carrier = 1;
  /* @casm branch=near */ goto classify_unit;
next_pass:
  /* @casm form=inc */ ++pass_index;
check_pass:
  if (pass_index < 2) {
    stop_turn = 0;
    value = unit_count;
    /* @casm form=dec */ --value;
    unit_index = value;
    /* @casm pad=nop */ goto check_previous;
  }
  /* @casm form=sub-zero */ ai_turn_wait_mouse_release(0, stop_turn);
  /* @casm branch=near */ if (stop_turn != 0) goto next_round;
  draw_sprite_to_offscreen(5, progress_x);
  return;
}
/* +0x72CB */
/* @casm-pad bytes=1 byte=0x90 */
/* Original relocated far tail-transfer table (26 entries, 130 B). */
/* @casm-thunk target=0x1a1f:0x464 label=loc_72CC */
/* @casm-thunk target=0x1a1f:0x470 label=loc_72D1 */
/* @casm-thunk target=0x1a1f:0x47c label=loc_72D6 */
/* @casm-thunk target=0x1a1f:0x488 label=loc_72DB */
/* @casm-thunk target=0x1a1f:0x494 label=loc_72E0 */
/* @casm-thunk target=0x1a1f:0x4a0 label=loc_72E5 */
/* @casm-thunk target=0x1a1f:0x4ac label=loc_72EA */
/* @casm-thunk target=0x1a1f:0x4b8 label=loc_72EF */
/* @casm-thunk target=0x1a1f:0x4c4 label=loc_72F4 */
/* @casm-thunk target=0x1a1f:0x4d0 label=loc_72F9 */
/* @casm-thunk target=0x1a1f:0x4dc label=loc_72FE */
/* @casm-thunk target=0x1a1f:0x4e8 label=loc_7303 */
/* @casm-thunk target=0x1a1f:0x4f4 label=loc_7308 */
/* @casm-thunk target=0x1a1f:0x500 label=loc_730D */
/* @casm-thunk target=0x1a1f:0x50c label=loc_7312 */
/* @casm-thunk target=0x1a1f:0x518 label=loc_7317 */
/* @casm-thunk target=0x1a1f:0x524 label=loc_731C */
/* @casm-thunk target=0x1a1f:0x530 label=loc_7321 */
/* @casm-thunk target=0x1a1f:0x53c label=loc_7326 */
/* @casm-thunk target=0x1a1f:0x548 label=loc_732B */
/* @casm-thunk target=0x1a1f:0x554 label=loc_7330 */
/* @casm-thunk target=0x1a1f:0x560 label=loc_7335 */
/* @casm-thunk target=0x1a1f:0x56c label=loc_733A */
/* @casm-thunk target=0x1a1f:0x578 label=loc_733F */
/* @casm-thunk target=0x1a1f:0x584 label=loc_7344 */
/* @casm-thunk target=0x1a1f:0x590 label=loc_7349 */
/* +0x734E */
/* @casm-pad bytes=2 byte=0x00 */
