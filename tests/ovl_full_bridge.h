/* Full Multi-Overlay Native Runtime Bridge (ovl_06 + ovl_16 + future overlays).
 *
 * Exposes REAL decompiled 1994 Colonization gameplay entry points and unified
 * shared DS globals (single source of truth across seg001, seg002, ovl_03,
 * ovl_04, ovl_06, ovl_08, ovl_16, ovl_18, and upcoming overlays). */
#ifndef COLONIZE_OVL_FULL_BRIDGE_H
#define COLONIZE_OVL_FULL_BRIDGE_H

#include "dos_snapshot.h"

/* ============================================================================
 * Real decompiled functions from ovl_06_independence_congress.c
 * ============================================================================ */
extern void set_founding_father_flag(int16_t nation, int16_t father, int16_t enabled);
extern int16_t is_founding_father_unowned(int16_t nation, int16_t father);
extern int16_t founding_father_year_tier(void);
extern int16_t count_available_founding_fathers(int16_t nation, int16_t category);
extern int16_t count_owned_founding_fathers(int16_t nation, int16_t category);
extern void award_founding_father(int16_t nation, int16_t father, int16_t unused);
extern void select_founding_father(int16_t nation);
extern int16_t founding_father_bell_requirement(int16_t nation);
extern void accumulate_nation_liberty_bells(int16_t nation, int16_t bells);
extern int16_t nation_rebel_percent(int16_t nation);
extern int16_t independence_class_value(int16_t category, int16_t nation);
extern void process_tory_uprising(int16_t nation);
extern void land_royal_expeditionary_force(int16_t nation);
extern void land_foreign_intervention(int16_t mercenary);
extern void declare_independence(void);
extern void grow_royal_expeditionary_force(int16_t nation);
extern void mobilize_rebels(int16_t nation);
extern void process_independence_turn(int16_t nation);
extern void offer_prewar_mercenaries(void);
extern void update_independence_sentiment(int16_t nation);
extern void request_declaration_of_independence(void);

/* ============================================================================
 * Real decompiled functions from ovl_16_combat.c
 * ============================================================================ */
extern int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker);
extern int16_t ov16_choose_loot_cargo(int16_t cargo_unit, int16_t receiving_unit);
extern int16_t ov16_resolve_defeated_unit(int16_t loser, int16_t winner,
                                          int16_t show_message,
                                          int16_t tile_x, int16_t tile_y);
extern void ov16_resolve_unit_chain(int16_t chain_head, int16_t winner,
                                    int16_t show_message,
                                    int16_t tile_x, int16_t tile_y);
extern void ov16_resolve_colony_raid(int16_t colony_entity, int16_t raider,
                                     int16_t tribe_index, int16_t force_raid);
extern int16_t ov16_promoted_profession(int16_t profession);
extern void ov16_maybe_promote_unit(int16_t unit_index, int16_t promotion_adjustment,
                                    int16_t success_threshold);
extern void ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
extern void ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y,
                                int16_t redraw, int16_t spend_moves);
#define ovl16_combat_flags_a CASM_DS_U16(0x8D00)
#define ovl16_combat_flags_b CASM_DS_U16(0x8D02)
#define ovl16_combat_flags_c CASM_DS_U16(0xA156)
#define ovl16_combat_flags_d CASM_DS_U16(0xA158)

/* ============================================================================
 * Real decompiled functions from ovl_07_unit_movement.c
 * ============================================================================ */
extern void execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern void move_unit_by_offset(int16_t unit_index, uint8_t *offset_record);
extern int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first);
extern int16_t evaluate_movement_destination(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern int16_t move_active_unit_with_feedback(int16_t delta_x, int16_t delta_y);
extern void initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner);
extern int16_t create_special_unit(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner);
extern int16_t create_offmap_unit(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner);
extern void remove_last_special_unit(void);
extern uint16_t movement_status;

/* ============================================================================
 * Real decompiled functions from ovl_19_pathfinding.c
 * ============================================================================ */
extern int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y);
extern int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit);
extern int16_t ovl19_local_path_distance(int16_t target_x, int16_t target_y, int16_t origin_x,
                                         int16_t cost_limit, int16_t ocean, int16_t origin_y);
extern int16_t ovl19_find_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y);
extern int16_t ovl19_compute_unit_movement_step(int16_t unit_index);

/* ============================================================================
 * Real decompiled functions from ovl_20_world_mapgen.c
 * ============================================================================ */
extern uint16_t ovl20_label_map_regions(void);
extern void ovl20_build_region_links(void);
extern void ovl20_score_settlement_tiles(void);
extern void ovl20_generate_rivers(void);
extern void ovl20_generate_world_map(int16_t existing_map);
extern void ovl20_initialize_native_settlements(void);
#define ovl20_world_seed   (*(uint16_t *)(void *)&resource_seed)
#define ovl20_region_sizes ((uint16_t *)(void *)(g_dos_ds + 0x85C8))

/* ============================================================================
 * Real decompiled end-of-turn European processor from ovl_04_europe_market.c
 * ============================================================================ */
extern void handle_colonial_unrest(int16_t nation_index);

/* ============================================================================
 * Bridge telemetry & lifecycle
 * ============================================================================ */
typedef struct OvlBridgeStats {
  uint32_t combat_animations;
  int16_t last_atk_power;
  int16_t last_def_power;
  int16_t last_roll;
  uint32_t king_dialogs;
  uint32_t father_dialogs;
  uint32_t tory_uprisings;
  uint32_t ref_landings;
  uint32_t foreign_interventions;
  /* Controllable dialog choice overrides for tests & autoplayer */
  int16_t father_choice_override;  /* <0 = pick first offered father, >=0 = explicit index */
  int16_t king_dialog_response;    /* 1 = accept/confirm */
} OvlBridgeStats;

extern OvlBridgeStats ovl_bridge_stats;

/* Hydrates all unified DS tables (NativeNation[8], UnitTypeProps[23] full fields,
 * FoundingFatherRecord[25], royal_force_counts[4], etc.) from `snap`. */
void ovl_full_bridge_init(const DosSnapshot *snap);
void ovl_full_bridge_reset_stats(void);

#endif /* COLONIZE_OVL_FULL_BRIDGE_H */
