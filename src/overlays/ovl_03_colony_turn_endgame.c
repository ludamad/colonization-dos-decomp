/* Colony turn processing and the independence endgame.
 * Shared C99 source: CASM annotations preserve Borland's 8086 code generation,
 * including register allocation, stack layout and branch encodings. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/col_patches.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern uint8_t ovl03_show_colony_notice(uint8_t *key, int16_t include_details, int16_t choice, int16_t tile_x, int16_t tile_y, int16_t selector, int16_t sound);
extern void ovl03_complete_colony_build(void);
extern void ovl03_mark_worked_resource_depletion(void);
extern void ovl03_process_colony_coastal_defense(void);
extern int16_t ovl03_can_export_cargo(int16_t cargo);
extern void ovl03_process_colony_turn(int16_t colony);
extern void ovl03_prepare_colony_rank_dialog(int16_t colony, int16_t rank);
extern void ovl03_prepare_colony_rank_assignment(int16_t colony, int16_t rank);
extern void ovl03_refresh_colony_intelligence(int16_t colony, int16_t viewer);
extern int16_t ovl03_colony_visible_to_nation(int16_t colony, int16_t viewer);
extern int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank);
extern void ovl03_remove_colony_and_reindex(int16_t colony);
extern int16_t ovl03_check_convert_survival(int16_t unit);
extern void ovl03_process_active_nation_colonies_and_refits(void);
extern void ovl03_process_endgame_state(void);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"
#include "../defs/ds_accessors.h"

/* Independence and retirement state flags. */
enum Ovl03GameFlag {
  GAME_INDEPENDENCE_DECLARED = 0x1,
  GAME_INDEPENDENCE_WON = 0x8,
  GAME_SCORE_RECORDED = 0x10,
  GAME_FORCE_KING_SURRENDER = 0x20,
  GAME_FOREIGN_INTERVENTION = 0x40,
  GAME_TUTORIAL_HINTS = 0x80
};

/* Colony production and sentiment status bits. */
enum Ovl03ColonyBonusFlag {
  COLONY_REBEL_UNANIMOUS = 0x2,
  COLONY_REBEL_MAJORITY = 0x4,
  COLONY_TORY_PENALTY = 0x8,
  COLONY_COASTAL = 0x40,
  COLONY_BUILD_REFRESH = 0x80
};

/* DOS record strides not covered by the shared RecordStride enum. */
enum Ovl03NationStride {
  NATION_TURN_STRIDE = 316,
  NATION_UNIT_CENSUS_STRIDE = 19
};

/* Turn-specific views of the DOS colony and nation records.
 * Padding preserves the original field displacements. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl03ColonyTurnFields {
  uint8_t pad_00[27];
  uint8_t condition_flags;
  uint8_t pad_1c;
  uint8_t status_1d;
  uint8_t pad_1e[108];
  uint16_t aux_flags_8a;
  uint8_t aux_8c;
  uint8_t aux_8d;
  uint8_t aux_8e;
  uint8_t aux_8f;
  uint16_t export_mask;
  uint8_t pad_92[4];
  uint8_t school_tier;
  uint8_t depletion_progress;
  uint16_t aux_98;
  uint8_t pad_9a[48];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl03NationTurnFields {
  uint8_t flags;
  int8_t tax_rate;
  uint8_t pad_02[12];
  uint16_t liberty_bells_last_turn;
  uint8_t pad_10[9];
  uint8_t strength_factor;
  uint8_t last_reported_strength;
  uint8_t pad_1b[7];
  int32_t sales_tax_total;
  int32_t sales_net_total;
  int32_t gold;
  uint8_t pad_2e[4];
  uint8_t arrival_x;
  uint8_t arrival_y;
  uint8_t pad_34[20];
  uint8_t new_ship_count;
  uint8_t overflow_batches;
  int16_t overflow_goods;
  uint8_t pad_4c[48];
  int32_t overflow_value[16];
  int32_t overflow_events[16];
  uint8_t pad_fc[64];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

/* Shared data segment and overlay-specific turn state. */
#ifdef __CASM__
/* @casm-mem addr=0x0848 */
extern uint8_t ovl03_nation_palette[];
#else
#define ovl03_nation_palette (((uint8_t *)(void *)(g_dos_ds + 0x0848)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8542 */
extern struct Ovl03ColonyTurnFields *ovl03_current_turn_colony;
#else
#define ovl03_current_turn_colony (((struct Ovl03ColonyTurnFields *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8542))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 */
extern struct Ovl03ColonyTurnFields ovl03_colony_turn_fields[];
#else
#define ovl03_colony_turn_fields (((struct Ovl03ColonyTurnFields *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct Ovl03NationTurnFields *ovl03_turn_nation;
#else
#define ovl03_turn_nation (((struct Ovl03NationTurnFields *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 */
extern struct Ovl03NationTurnFields ovl03_nation_turn_fields[];
#else
#define ovl03_nation_turn_fields (((struct Ovl03NationTurnFields *)(void *)((uint8_t *)(void *)Nation)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern struct Unit ovl03_unit_records[];
#else
#define ovl03_unit_records (((struct Unit *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA897 */
extern uint8_t ovl03_notice_enabled;
#else
#define ovl03_notice_enabled ((*(uint8_t *)(void *)(g_dos_ds + 0xA897)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA898 */
extern uint8_t ovl03_notice_seen;
#else
#define ovl03_notice_seen ((*(uint8_t *)(void *)(g_dos_ds + 0xA898)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA896 */
extern uint8_t ovl03_depletion_rolls;
#else
#define ovl03_depletion_rolls (resource_work_tally)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0890 */
extern int16_t ovl03_ui_modal;
#else
#define ovl03_ui_modal ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0890))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F5E */
extern int16_t ovl03_message_selector;
#else
#define ovl03_message_selector ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F5E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0337 */
extern uint8_t ovl03_message_choice;
#else
#define ovl03_message_choice ((*(uint8_t *)(void *)(g_dos_ds + 0x0337)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t ovl03_message_game_key[];
#else
#define ovl03_message_game_key (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DFE */
extern uint16_t ovl03_text_arg_1;
#else
#define ovl03_text_arg_1 ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DFE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E00 */
extern uint16_t ovl03_text_arg_2;
#else
#define ovl03_text_arg_2 ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E00))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0346 */
extern uint16_t ovl03_build_refresh;
#else
#define ovl03_build_refresh ((((casm_u_u16 *)(void *)(g_dos_ds + 0x0346))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x034A */
extern int16_t ovl03_last_building;
#else
#define ovl03_last_building ((((casm_u_i16 *)(void *)(g_dos_ds + 0x034A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t ovl03_nation_colony_counts[];
#else
#define ovl03_nation_colony_counts census_owned_colonies
#endif
#ifdef __CASM__
/* @casm-mem addr=0x924C */
extern uint8_t ovl03_nation_unit_counts[];
#else
#define ovl03_nation_unit_counts (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F8E */
extern int16_t ovl03_defense_value_a;
#else
#define ovl03_defense_value_a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8F8E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F9A */
extern int16_t ovl03_defense_value_b;
#else
#define ovl03_defense_value_b ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8F9A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern uint16_t ovl03_unit_type_name_index[];
#else
#define ovl03_unit_type_name_index (((uint16_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5235 */
extern uint8_t ovl03_unit_type_refit_limit[];
#else
#define ovl03_unit_type_refit_limit (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x52CC */
extern uint8_t ovl03_defense_unit_type;
#else
#define ovl03_defense_unit_type ((*(uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x9C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x537D */
extern uint8_t ovl03_defense_strength;
#else
#define ovl03_defense_strength ((*(uint8_t *)(void *)(g_dos_ds + 0x537D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5372 */
extern uint16_t ovl03_defense_display;
#else
#define ovl03_defense_display ((((casm_u_u16 *)(void *)(g_dos_ds + 0x5372))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5376 */
extern uint8_t ovl03_defense_action;
#else
#define ovl03_defense_action ((*(uint8_t *)(void *)(g_dos_ds + 0x5376)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5384 */
extern uint8_t ovl03_notice_options;
#else
#define ovl03_notice_options ((*(uint8_t *)(void *)(g_dos_ds + 0x5384)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5385 */
extern uint8_t ovl03_rebel_notice_flags;
#else
#define ovl03_rebel_notice_flags ((*(uint8_t *)(void *)(g_dos_ds + 0x5385)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5387 */
extern uint8_t ovl03_tutorial_flags;
#else
#define ovl03_tutorial_flags ((*(uint8_t *)(void *)(g_dos_ds + 0x5387)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA2 */
extern struct UnitTypeTable ovl03_profession_records[];
#else
#define ovl03_profession_records (((struct UnitTypeTable *)(void *)(g_dos_ds + 0x8EA2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9430 */
extern uint8_t ovl03_skill_training_flags[];
#else
#define ovl03_skill_training_flags (((uint8_t *)(void *)(g_dos_ds + 0x9430)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t ovl03_turn_prices[];
#else
#define ovl03_turn_prices (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern uint16_t ovl03_cargo_name_index[];
#else
#define ovl03_cargo_name_index (((uint16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E18 */
extern uint16_t ovl03_sales_text_first;
#else
#define ovl03_sales_text_first ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E18))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E1A */
extern uint16_t ovl03_sales_text_second;
#else
#define ovl03_sales_text_second ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E1A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern int32_t ovl03_report_number;
#else
#define ovl03_report_number ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9D12 */
extern uint8_t ovl03_report_cargo_name[];
#else
#define ovl03_report_cargo_name (((uint8_t *)(void *)(g_dos_ds + 0x9D12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ovl03_random_seed;
#else
#define ovl03_random_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x538C */
extern uint16_t ovl03_season_word;
#else
#define ovl03_season_word ((*(uint16_t *)(void *)&autumn))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA893 */
extern uint8_t ovl03_turn_mode;
#else
#define ovl03_turn_mode ((*(uint8_t *)(void *)&planning_best_cargo))
#endif

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl03RouteStop {
  uint16_t colony;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 */
extern uint8_t ovl03_colony_x_by_offset[];
#else
#define ovl03_colony_x_by_offset (((uint8_t *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D47 */
extern uint8_t ovl03_colony_y_by_offset[];
#else
#define ovl03_colony_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D62 */
extern uint8_t ovl03_colony_bonus_flags_by_offset[];
#else
#define ovl03_colony_bonus_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5E10 */
extern uint8_t ovl03_colony_next_x_by_offset[];
#else
#define ovl03_colony_next_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0xCA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern uint8_t ovl03_unit_home_colony_by_offset[];
#else
#define ovl03_unit_home_colony_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC6 */
extern int16_t ovl03_current_colony_index;
#else
#define ovl03_current_colony_index ((*(int16_t *)(void *)&current_colony_flag_id))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E18 */
extern uint16_t ovl03_route_selected_colony_off;
#else
#define ovl03_route_selected_colony_off ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E18))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E1A */
extern uint16_t ovl03_route_selected_colony_seg;
#else
#define ovl03_route_selected_colony_seg ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E1A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E18 address-space=far */
extern struct Ovl03RouteStop *ovl03_route_selected_colony;
#else
#define ovl03_route_selected_colony (((struct Ovl03RouteStop *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E1A), CASM_DS_U16(0x9E18))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E14 address-space=far */
extern struct uint8 *ovl03_route_record_offset;
#else
#define ovl03_route_record_offset (((struct uint8 *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E16), CASM_DS_U16(0x9E14))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E12 */
extern uint16_t ovl03_nation_selected;
#else
#define ovl03_nation_selected ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E12))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x014C */
extern int16_t ovl03_refit_notice;
#else
#define ovl03_refit_notice ((((casm_u_i16 *)(void *)(g_dos_ds + 0x014C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x014E */
extern int16_t ovl03_refit_event;
#else
#define ovl03_refit_event ((((casm_u_i16 *)(void *)(g_dos_ds + 0x014E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89B */
extern uint8_t ovl03_king_event_flag;
#else
#define ovl03_king_event_flag ((*(uint8_t *)(void *)(g_dos_ds + 0xA89B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA89A */
extern uint8_t ovl03_king_event_count;
#else
#define ovl03_king_event_count ((*(uint8_t *)(void *)(g_dos_ds + 0xA89A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x538E */
extern uint8_t ovl03_game_event_flags;
#else
#define ovl03_game_event_flags ((*(uint8_t *)(void *)(((uint8_t *)(void *)&turn))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t ovl03_nation_strength[];
#else
#define ovl03_nation_strength census_colonist_count
#endif
#ifdef __CASM__
/* @casm-mem addr=0x940C */
extern uint8_t ovl03_other_strength[];
#else
#define ovl03_other_strength census_colony_population_clamped
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0104 */
extern uint16_t ovl03_independence_pending;
#else
extern uint16_t ovl03_independence_pending;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DA */
extern uint16_t ovl03_independence_stat_a;
#else
#define ovl03_independence_stat_a ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts)))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53DC */
extern uint16_t ovl03_independence_stat_b;
#else
#define ovl03_independence_stat_b ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53E0 */
extern uint16_t ovl03_independence_stat_c;
#else
#define ovl03_independence_stat_c ((((casm_u_u16 *)(void *)(((uint8_t *)(void *)royal_force_counts) + 0x6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D4 */
extern uint16_t ovl03_independence_year;
#else
#define ovl03_independence_year ((*(uint16_t *)(void *)&independence_ally))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x833C */
extern uint8_t ovl03_independence_country_name[];
#else
#define ovl03_independence_country_name (((uint8_t *)(void *)(g_dos_ds + 0x833C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C2 */
extern uint16_t ovl03_endgame_active;
#else
extern uint16_t ovl03_endgame_active;
#endif

/* Colony and endgame message resource keys. */
#ifdef __CASM__
/* @casm-mem addr=0x0D52 */
extern uint8_t ovl03_key_nomorewarehouse[];
#else
#define ovl03_key_nomorewarehouse (((uint8_t *)(void *)(g_dos_ds + 0x0D52)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D62 */
extern uint8_t ovl03_key_nomorewagons[];
#else
#define ovl03_key_nomorewagons (((uint8_t *)(void *)(g_dos_ds + 0x0D62)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D6F */
extern uint8_t ovl03_key_built[];
#else
#define ovl03_key_built (((uint8_t *)(void *)(g_dos_ds + 0x0D6F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D75 */
extern uint8_t ovl03_key_depletion[];
#else
#define ovl03_key_depletion (((uint8_t *)(void *)(g_dos_ds + 0x0D75)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D7F */
extern uint8_t ovl03_key_fortfire[];
#else
#define ovl03_key_fortfire (((uint8_t *)(void *)(g_dos_ds + 0x0D7F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D8A */
extern uint8_t ovl03_key_rebelmajority[];
#else
#define ovl03_key_rebelmajority (((uint8_t *)(void *)(g_dos_ds + 0x0D8A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D98 */
extern uint8_t ovl03_key_rebelunanimous[];
#else
#define ovl03_key_rebelunanimous (((uint8_t *)(void *)(g_dos_ds + 0x0D98)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DA7 */
extern uint8_t ovl03_key_toryminority[];
#else
#define ovl03_key_toryminority (((uint8_t *)(void *)(g_dos_ds + 0x0DA7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DB4 */
extern uint8_t ovl03_key_torymajority[];
#else
#define ovl03_key_torymajority (((uint8_t *)(void *)(g_dos_ds + 0x0DB4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DC1 */
extern uint8_t ovl03_key_sonsup[];
#else
#define ovl03_key_sonsup (((uint8_t *)(void *)(g_dos_ds + 0x0DC1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DC8 */
extern uint8_t ovl03_key_sonsdown[];
#else
#define ovl03_key_sonsdown (((uint8_t *)(void *)(g_dos_ds + 0x0DC8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DD1 */
extern uint8_t ovl03_key_inefficient[];
#else
#define ovl03_key_inefficient (((uint8_t *)(void *)(g_dos_ds + 0x0DD1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DDD */
extern uint8_t ovl03_key_efficient[];
#else
#define ovl03_key_efficient (((uint8_t *)(void *)(g_dos_ds + 0x0DDD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DE7 */
extern uint8_t ovl03_key_trainfail[];
#else
#define ovl03_key_trainfail (((uint8_t *)(void *)(g_dos_ds + 0x0DE7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DF1 */
extern uint8_t ovl03_key_traincriminal[];
#else
#define ovl03_key_traincriminal (((uint8_t *)(void *)(g_dos_ds + 0x0DF1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0DFF */
extern uint8_t ovl03_key_trainindentured[];
#else
#define ovl03_key_trainindentured (((uint8_t *)(void *)(g_dos_ds + 0x0DFF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E0F */
extern uint8_t ovl03_key_trainprofession[];
#else
#define ovl03_key_trainprofession (((uint8_t *)(void *)(g_dos_ds + 0x0E0F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E1F */
extern uint8_t ovl03_key_trainprofession_0e1f[];
#else
#define ovl03_key_trainprofession_0e1f (((uint8_t *)(void *)(g_dos_ds + 0x0E1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E2F */
extern uint8_t ovl03_key_newcolonist[];
#else
#define ovl03_key_newcolonist (((uint8_t *)(void *)(g_dos_ds + 0x0E2F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E3B */
extern uint8_t ovl03_key_food1[];
#else
#define ovl03_key_food1 (((uint8_t *)(void *)(g_dos_ds + 0x0E3B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E41 */
extern uint8_t ovl03_key_food2[];
#else
#define ovl03_key_food2 (((uint8_t *)(void *)(g_dos_ds + 0x0E41)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E47 */
extern uint8_t ovl03_key_vanish[];
#else
#define ovl03_key_vanish (((uint8_t *)(void *)(g_dos_ds + 0x0E47)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E4E */
extern uint8_t ovl03_key_starve1[];
#else
#define ovl03_key_starve1 (((uint8_t *)(void *)(g_dos_ds + 0x0E4E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E56 */
extern uint8_t ovl03_key_starve2[];
#else
#define ovl03_key_starve2 (((uint8_t *)(void *)(g_dos_ds + 0x0E56)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E5E */
extern uint8_t ovl03_key_foodlow[];
#else
#define ovl03_key_foodlow (((uint8_t *)(void *)(g_dos_ds + 0x0E5E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E66 */
extern uint8_t ovl03_key_lumber[];
#else
#define ovl03_key_lumber (((uint8_t *)(void *)(g_dos_ds + 0x0E66)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E6D */
extern uint8_t ovl03_key_cotton[];
#else
#define ovl03_key_cotton (((uint8_t *)(void *)(g_dos_ds + 0x0E6D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E74 */
extern uint8_t ovl03_key_tobacco[];
#else
#define ovl03_key_tobacco (((uint8_t *)(void *)(g_dos_ds + 0x0E74)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E7C */
extern uint8_t ovl03_key_canesugar[];
#else
#define ovl03_key_canesugar (((uint8_t *)(void *)(g_dos_ds + 0x0E7C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E86 */
extern uint8_t ovl03_key_furs[];
#else
#define ovl03_key_furs (((uint8_t *)(void *)(g_dos_ds + 0x0E86)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E8F */
extern uint8_t ovl03_key_tools[];
#else
#define ovl03_key_tools (((uint8_t *)(void *)(g_dos_ds + 0x0E8F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E95 */
extern uint8_t ovl03_key_alreadyhave[];
#else
#define ovl03_key_alreadyhave (((uint8_t *)(void *)(g_dos_ds + 0x0E95)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EA1 */
extern uint8_t ovl03_key_needtools[];
#else
#define ovl03_key_needtools (((uint8_t *)(void *)(g_dos_ds + 0x0EA1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EAD */
extern uint8_t ovl03_key_spoil1[];
#else
#define ovl03_key_spoil1 (((uint8_t *)(void *)(g_dos_ds + 0x0EAD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EB4 */
extern uint8_t ovl03_key_spoil2[];
#else
#define ovl03_key_spoil2 (((uint8_t *)(void *)(g_dos_ds + 0x0EB4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EBB */
extern uint8_t ovl03_key_cargoready0[];
#else
#define ovl03_key_cargoready0 (((uint8_t *)(void *)(g_dos_ds + 0x0EBB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EC7 */
extern uint8_t ovl03_key_tutorial6[];
#else
#define ovl03_key_tutorial6 (((uint8_t *)(void *)(g_dos_ds + 0x0EC7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0ED1 */
extern uint8_t ovl03_key_toomanycolonies[];
#else
#define ovl03_key_toomanycolonies (((uint8_t *)(void *)(g_dos_ds + 0x0ED1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EE2 */
extern uint8_t ovl03_key_deadconverts[];
#else
#define ovl03_key_deadconverts (((uint8_t *)(void *)(g_dos_ds + 0x0EE2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EEF */
extern uint8_t ovl03_key_refit[];
#else
#define ovl03_key_refit (((uint8_t *)(void *)(g_dos_ds + 0x0EEF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EF5 */
extern uint8_t ovl03_key_kingfrigate[];
#else
#define ovl03_key_kingfrigate (((uint8_t *)(void *)(g_dos_ds + 0x0EF5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F01 */
extern uint8_t ovl03_key_kingtax[];
#else
#define ovl03_key_kingtax (((uint8_t *)(void *)(g_dos_ds + 0x0F01)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F09 */
extern uint8_t ovl03_key_losenocolonies[];
#else
#define ovl03_key_losenocolonies (((uint8_t *)(void *)(g_dos_ds + 0x0F09)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F18 */
extern uint8_t ovl03_key_winning[];
#else
#define ovl03_key_winning (((uint8_t *)(void *)(g_dos_ds + 0x0F18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F20 */
extern uint8_t ovl03_key_kinglose[];
#else
#define ovl03_key_kinglose (((uint8_t *)(void *)(g_dos_ds + 0x0F20)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F29 */
extern uint8_t ovl03_key_losing0[];
#else
#define ovl03_key_losing0 (((uint8_t *)(void *)(g_dos_ds + 0x0F29)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F31 */
extern uint8_t ovl03_key_kingwin[];
#else
#define ovl03_key_kingwin (((uint8_t *)(void *)(g_dos_ds + 0x0F31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F39 */
extern uint8_t ovl03_key_warn0[];
#else
#define ovl03_key_warn0 (((uint8_t *)(void *)(g_dos_ds + 0x0F39)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F3F */
extern uint8_t ovl03_key_independent[];
#else
#define ovl03_key_independent (((uint8_t *)(void *)(g_dos_ds + 0x0F3F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F4B */
extern uint8_t ovl03_key_names[];
#else
#define ovl03_key_names (((uint8_t *)(void *)(g_dos_ds + 0x0F4B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F51 */
extern uint8_t ovl03_key_othergranted[];
#else
#define ovl03_key_othergranted (((uint8_t *)(void *)(g_dos_ds + 0x0F51)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F5E */
extern uint8_t ovl03_key_othermight[];
#else
#define ovl03_key_othermight (((uint8_t *)(void *)(g_dos_ds + 0x0F5E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F69 */
extern uint8_t ovl03_key_otherless[];
#else
#define ovl03_key_otherless (((uint8_t *)(void *)(g_dos_ds + 0x0F69)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F73 */
extern uint8_t ovl03_key_soonretiring[];
#else
#define ovl03_key_soonretiring (((uint8_t *)(void *)(g_dos_ds + 0x0F73)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F80 */
extern uint8_t ovl03_key_retiring[];
#else
#define ovl03_key_retiring (((uint8_t *)(void *)(g_dos_ds + 0x0F80)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F89 */
extern uint8_t ovl03_key_retiring2[];
#else
#define ovl03_key_retiring2 (((uint8_t *)(void *)(g_dos_ds + 0x0F89)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F93 */
extern uint8_t ovl03_key_scored[];
#else
#define ovl03_key_scored (((uint8_t *)(void *)(g_dos_ds + 0x0F93)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0D88 */
extern uint8_t ovl03_sales_tax_text[];
#else
#define ovl03_sales_tax_text (((uint8_t *)(void *)(g_dos_ds + 0x0D88)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0E8B */
extern uint8_t ovl03_ore_notice_key[];
#else
#define ovl03_ore_notice_key (((uint8_t *)(void *)(g_dos_ds + 0x0E8B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0EAB */
extern uint8_t ovl03_need_tools_suffix[];
#else
#define ovl03_need_tools_suffix (((uint8_t *)(void *)(g_dos_ds + 0x0EAB)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern int16_t ovl03_show_all_nations;
#else
#define ovl03_show_all_nations ((*(int16_t *)(void *)&debug_reveal))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DE4 */
extern int16_t ovl03_production_words[2];
#else
#define ovl03_production_words (((int16_t *)(void *)(((uint8_t *)(void *)prod_delta_table) + 0x1C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern uint16_t ovl03_viewer_nation;
#else
#define ovl03_viewer_nation (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3149 */
extern uint8_t ovl03_unit_moves_spent_by_offset[];
#else
#define ovl03_unit_moves_spent_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D65 */
extern uint8_t ovl03_colony_population_by_offset[];
#else
#define ovl03_colony_population_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5E00 */
extern uint8_t ovl03_known_population_by_offset[];
#else
#define ovl03_known_population_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0xBA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5E04 */
extern uint8_t ovl03_known_fortification_by_offset[];
#else
#define ovl03_known_fortification_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0xBE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t ovl03_unit_convert_age_by_offset[];
#else
#define ovl03_unit_convert_age_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif

/* Dialog ABI exposes the offset and segment as adjacent stack words. */
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern struct Ovl23Choice __far *ovl03_add_notice_choice_words(uint16_t offset, uint16_t segment, uint8_t __far *text, int16_t identifier);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl03_show_notice_words(uint16_t offset, uint16_t segment);

#ifdef __CASM__
/* @casm-stub addr=0x1F8F seg=0x0000 cc=far-caller */
extern uint8_t ovl03_show_notice_veneer(uint8_t *key, int16_t include_details, int16_t choice, int16_t tile_x, int16_t tile_y, int16_t selector, int16_t sound);
#else
#define ovl03_show_notice_veneer ovl03_show_colony_notice
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9258 */
extern uint8_t ovl03_wagon_count_by_offset[];
#else
#define ovl03_wagon_count_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8850 */
extern uint8_t ovl03_special_unit_count_by_offset[];
#else
#define ovl03_special_unit_count_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x48)))
#endif
/* @casm-stub addr=0x181F:0x0D4E cc=far-caller */
extern uint8_t __far *ovl03_get_unit_name(int16_t construction_id);
#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t ovl03_active_nation;
#else
#define ovl03_active_nation (active_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3148 */
extern uint8_t ovl03_unit_flags_by_offset[];
#else
#define ovl03_unit_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D48 */
extern uint8_t ovl03_colony_name_by_offset[];
#else
#define ovl03_colony_name_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern uint16_t ovl03_nation_name_index[];
#else
#define ovl03_nation_name_index (((uint16_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8394 */
extern uint16_t ovl03_difficulty_name_index[];
#else
#define ovl03_difficulty_name_index (((uint16_t *)(void *)(g_dos_ds + 0x8394)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925D */
extern uint8_t ovl03_king_event_limit_by_offset[];
#else
#define ovl03_king_event_limit_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t ovl03_game_flags;
#else
#define ovl03_game_flags game_options_low
#endif
#ifdef __CASM__
/* @casm-mem addr=0x540E */
extern uint8_t ovl03_nation_name_by_offset[];
#else
#define ovl03_nation_name_by_offset (((uint8_t *)(void *)((uint8_t *)(void *)Player)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5426 */
extern uint8_t ovl03_nation_country_name_by_offset[];
#else
#define ovl03_nation_country_name_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D42 */
extern uint16_t ovl03_king_palette_index[];
#else
#define ovl03_king_palette_index (((uint16_t *)(void *)(g_dos_ds + 0x8D42)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D2 */
extern uint8_t ovl03_king_nation_byte;
#else
#define ovl03_king_nation_byte ((*(uint8_t *)(void *)(((uint8_t *)(void *)&royal_nation))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t ovl03_unit_order_by_offset[];
#else
#define ovl03_unit_order_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t ovl03_unit_goto_x_by_offset[];
#else
#define ovl03_unit_goto_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t ovl03_unit_goto_y_by_offset[];
#else
#define ovl03_unit_goto_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2B1A seg=0x0000 cc=far-caller */
extern int16_t ovl03_convert_survival_veneer(int16_t unit);
#else
#define ovl03_convert_survival_veneer ovl03_check_convert_survival
#endif

/* Display a colony event and optionally offer a detailed view. */
/* @casm-func addr=0x0000 seg=0x0000 size=274 label=ovl_03_thunk_19DC cc=far-caller locals="int16_t unused_02, uint16_t dialog_segment, uint16_t dialog_offset, int16_t accepted" */
uint8_t ovl03_show_colony_notice(uint8_t *key, int16_t include_details, int16_t choice, int16_t tile_x, int16_t tile_y, int16_t selector, int16_t sound) {

  int16_t unused_02;
  uint16_t dialog_segment;
  uint16_t dialog_offset;
  int16_t accepted;
  uint16_t other_value;
  accepted = 0;
  {
  /* @casm form=sub-zero */ uint16_t value = 0;
  dialog_segment = value;
  dialog_offset = value;
  /* @casm branch=near */ if (ovl03_notice_enabled == 0) goto finish_notice;
  if (/* @casm form=dir-rm */ ovl03_ui_modal != value) goto prepare_notice;
  if (tile_x == value) {
    {
      /* @casm loc=bx */ struct Colony *colony = (struct Colony *)ovl03_current_turn_colony;
      value = colony->x;
      tile_x = value;
      value = colony->y;
      tile_y = value;
    }
  }
  check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 0);
prepare_notice:
  {
    uint8_t *name = (uint8_t *)ovl03_current_turn_colony;
    /* @casm form=inc */ ++name;
    /* @casm form=inc */ ++name;
    draw_display_viewport_inner_18606(0, (uint8_t __far *)name);
  }
  value = selector;
  ovl03_message_selector = value;
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ovl03_message_game_key;
#ifdef __CASM__
    /* @casm wide=dx:ax */ uint32_t dialog = (uint32_t)(/* @casm form=sub-zero stage=before-push */ ovl_23_thunk_1182__far_191F_0182(key, 0, section));
#else
    uint32_t dialog = casm_far_address(ovl_23_thunk_1182__far_191F_0182(key, 0, section));
#endif
    dialog_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    other_value = (uint16_t)(dialog >> 16);
    other_value |= (uint16_t)dialog;
    /* @casm flags=reuse */ if (other_value == 0) goto finish_notice;
  }
  if (include_details == 0 ||
      ovl03_ui_modal != 0) goto play_notice_sound;
  (/* @casm order=rtl */ ovl03_add_notice_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl03_text_arg_1), 1));
  (/* @casm order=rtl */ ovl03_add_notice_choice_words(dialog_offset, dialog_segment, find_nth_string_in_buf(ovl03_text_arg_2), 2));
play_notice_sound:
  if (sound > 0) {
    value = sound;
    decode_sound_flags(value);
  }
  value = ovl03_show_notice_words(dialog_offset, dialog_segment);
  if (value != 2) goto finish_notice;
  accepted = 1;
  if (choice < 0) goto finish_notice;
  {
    uint8_t choice_byte = (uint8_t)choice;
    ovl03_message_choice = choice_byte;
  }
finish_notice:
  ovl03_message_selector = 0xffff;
  value = dialog_segment;
  value |= dialog_offset;
  /* @casm flags=reuse */ if (value != 0) {
    ovl_31_thunk_11A8__far_191F_01A8(dialog_offset, dialog_segment);
  }
  return (uint8_t)accepted;
  }
}
/* @casm-pad bytes=2 byte=0x90 */

/* Finish a building upgrade or create the completed unit. */
/* @casm-func addr=0x0114 seg=0x0000 size=549 label=ovl_03_thunk_197A cc=far-caller save-regs=si locals="int16_t build_kind, int16_t new_unit, int16_t unused_06, int16_t build_item, int16_t unit_type" */
void ovl03_complete_colony_build(void) {
    int16_t build_kind;
  int16_t new_unit;
  int16_t unused_06;
  int16_t build_item;
  int16_t unit_type;
  int16_t value;
  /* @casm loc=bx */ struct Colony *current;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=si */ int16_t saved_offset;
  value = (/* @casm order=rtl */ classify_unit_type((int16_t)(int8_t)((current = (struct Colony *)ovl03_current_turn_colony)->building_in_production), /* @casm form=lea */ &build_item));
  build_kind = value;
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  /* @casm branch=near */ if (value != 1) goto check_unit_build;
  value = get_colony_flag_bit_cur(build_item);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto done;
  if (build_item != 16) goto check_warehouse;
  current = (struct Colony *)ovl03_current_turn_colony;
  if (current->storage_capacity_tier < 2) goto check_warehouse;
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_nomorewarehouse, ovl03_notice_seen < 1, 2, value, value, 5, value));
    ovl03_notice_seen |= notice;
    return;
  }
check_warehouse:
  if (build_item == 15) goto upgrade_warehouse;
  if (build_item != 16) goto check_school;
upgrade_warehouse:
  current = (struct Colony *)ovl03_current_turn_colony;
  /* @casm form=inc */ ++current->storage_capacity_tier;
  if (build_item != 16) goto set_build_flag;
  current->production_bonus_flags |= COLONY_BUILD_REFRESH;
  /* @casm branch=near pad=nop */ goto complete;
check_school:
  if (build_item == 30) goto upgrade_school;
  if (build_item != 31) goto set_build_flag;
upgrade_school:
  current = (struct Colony *)ovl03_current_turn_colony;
  /* @casm form=inc */ ++((struct Ovl03ColonyTurnFields *)current)->school_tier;
  /* @casm branch=near */ if (build_item == 31) goto complete;
set_build_flag:
  set_game_flag_bit(build_item, 1);
  current = (struct Colony *)ovl03_current_turn_colony;
  current->production_bonus_flags |= COLONY_BUILD_REFRESH;
check_unit_build:
  /* @casm branch=near */ if (build_kind != CONSTRUCTION_UNIT) goto complete;
  if (build_item != UNIT_TYPE_WAGON_TRAIN) goto create_built_unit;
  current = (struct Colony *)ovl03_current_turn_colony;
  record_offset = current->nation;
  {
    uint8_t limit = ovl03_nation_colony_counts[record_offset];
    record_offset = record_offset * NATION_UNIT_CENSUS_STRIDE;
    if (/* @casm form=dir-rm */ ovl03_wagon_count_by_offset[record_offset] < limit) goto create_built_unit;
    value = (uint16_t)limit;
  }
  report_tile_coordinate(0, (int32_t)(uint16_t)value);
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_nomorewagons, ovl03_notice_seen < 1, 2, 0, 0, 5, 0));
    ovl03_notice_seen |= notice;
    current = (struct Colony *)ovl03_current_turn_colony;
    current->production_bonus_flags |= COLONY_BUILD_REFRESH;
    /* @casm pad=nop */ return;
  }
create_built_unit:
  current = (struct Colony *)ovl03_current_turn_colony;
  {
    value = build_item;
    unit_type = value;
    value = (/* @casm order=rtl */ create_unit(value, (uint16_t)current->nation, (uint16_t)current->x, (uint16_t)current->y));
  }
  new_unit = value;
  current = (struct Colony *)ovl03_current_turn_colony;
  {
    uint8_t nation = current->nation;
    /* @casm loc=cl form=wide-copy */ uint8_t nation_copy = nation;
    value = (uint16_t)nation;
    saved_offset = value * NATION_UNIT_CENSUS_STRIDE;
    record_offset = unit_type;
    /* @casm form=inc */ ++ovl03_nation_unit_counts[record_offset + saved_offset];
    if (record_offset != 11) goto complete;
    if (nation_copy >= EUROPEAN_NATION_COUNT) goto increment_special_count;
    record_offset = value * PLAYER_STRIDE;
    if (/* @casm form=dir-rm */ ds_player_control_get(record_offset) == 0) goto complete;
  }
increment_special_count:
  current = (struct Colony *)ovl03_current_turn_colony;
  value = current->nation;
  record_offset = value * NATION_TURN_STRIDE;
  /* @casm form=inc */ ++ovl03_special_unit_count_by_offset[record_offset];
complete:
  current = (struct Colony *)ovl03_current_turn_colony;
  current->hammers = 0;
  (/* @casm order=rtl */ draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)current->building_in_production)));
  if (ovl03_notice_enabled == 0) goto announce;
  if (build_kind != CONSTRUCTION_BUILDING) goto ordinary_music;
  if (build_item == 19 ||
      build_item == 20 ||
      build_item == 3) goto special_music;
  if (build_item != 4) goto ordinary_music;
special_music:
  (/* @casm order=rtl form=shared-call */ dispatch_music_track(3));
  /* @casm branch=short pad=nop */ goto announce;
ordinary_music:
  (/* @casm order=rtl form=shared-call */ dispatch_music_track(2));
announce:
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_built, ovl03_notice_seen < 1, 2, 0, 0, 5, 0));
    ovl03_notice_seen |= notice;
  }
  if (build_kind != CONSTRUCTION_BUILDING ||
      build_item == 16 ||
      build_item == 31) goto refresh;
  value = build_item;
  ovl03_last_building = value;
refresh:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_EMPIRE_ADVISOR_JUMP)
  if (build_kind == CONSTRUCTION_BUILDING && build_item == 18) {
    /* Persistent Custom House export allow-bits live in aux_flags_8a (Colony+0x8A):
     * Silver(7), Rum(9), Cigars(10), Cloth(11), Coats(12) -> 0x1E80. */
    ((struct Ovl03ColonyTurnFields *)ovl03_current_turn_colony)->aux_flags_8a |= 0x1E80U;
  }
#endif
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_BUILD)
  if (build_kind == CONSTRUCTION_BUILDING &&
      ((((uint8_t *)ovl03_current_turn_colony)[0x8F] & 0x41) == 0x41)) {
    if (((struct Colony *)ovl03_current_turn_colony)->nation < EUROPEAN_NATION_COUNT &&
        ds_player_control_get((int16_t)(((struct Colony *)ovl03_current_turn_colony)->nation * PLAYER_STRIDE)) == 0) {
      if (get_colony_flag_bit_cur(36) == 0 && (int16_t)((struct Colony *)ovl03_current_turn_colony)->population >= 3) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 36;
      } else if (((struct Colony *)ovl03_current_turn_colony)->storage_capacity_tier == 0) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 15;
      } else if (((struct Colony *)ovl03_current_turn_colony)->storage_capacity_tier == 1) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 16;
      } else if (get_colony_flag_bit_cur(19) == 0) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 19;
      } else if (get_colony_flag_bit_cur(20) == 0 && (int16_t)((struct Colony *)ovl03_current_turn_colony)->population >= 4) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 20;
      } else if (get_colony_flag_bit_cur(0) == 0 && (int16_t)((struct Colony *)ovl03_current_turn_colony)->population >= 3) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 0;
      } else if (get_colony_flag_bit_cur(3) == 0) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 3;
      } else if (get_colony_flag_bit_cur(37) == 0 && (int16_t)((struct Colony *)ovl03_current_turn_colony)->population >= 3 &&
                 (((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags & 0x40) != 0) {
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 37;
      } else if (build_item == 16) {
        /* Clear Warehouse Expansion so it never loops into "nomorewarehouse" modal spam. */
        ((struct Colony *)ovl03_current_turn_colony)->building_in_production = 255;
      }
    }
  }
#endif
  if (ovl03_build_refresh == 0) goto done;
  ovl_02_thunk_15E8__far_191F_05E8();
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Mark depleted resources on worked tiles and report the event. */
/* @casm-func addr=0x033A seg=0x0000 size=188 label=ovl_03_thunk_1988 cc=far-caller locals="int16_t tile_x, int16_t tile_y, int16_t unused_06, int16_t column, int16_t row, int16_t unused_0c, int16_t unused_0e" */
void ovl03_mark_worked_resource_depletion(void) {

  int16_t tile_x;
  int16_t tile_y;
  int16_t unused_06;
  int16_t column;
  int16_t row;
  int16_t unused_0c;
  int16_t unused_0e;
  int16_t value;
  row = 0;
  /* @casm branch=near */ goto test_row;
next_column:
  /* @casm form=inc */ ++column;
test_column:
  /* @casm branch=near */ if (column > 5) goto next_row;
  value = (int16_t)get_colony_field_70(column, row);
  if (/* @casm form=or */ value < 0) goto next_column;
  value = get_colony_status_at_rank(value);
  if (value == 7) goto check_resource;
  if (value != 6) goto next_column;
check_resource:
  {
    /* @casm loc=bx */ struct Colony *colony = (struct Colony *)ovl03_current_turn_colony;
    int16_t adjusted_x;
    int16_t adjusted_y;
    value = (/* @casm order=rtl */ get_tile_resource_type(tile_x = (adjusted_x = /* @casm form=dec */ (/* @casm form=dec */ ((int16_t)colony->x + column) - 1) - 1), tile_y = (adjusted_y = /* @casm form=dec */ (/* @casm form=dec */ ((int16_t)colony->y + row) - 1) - 1)));
  }
  if (value == 12) goto deplete;
  if (value != 6) goto next_column;
deplete:
  set_map_layer_bit(tile_x, tile_y, 4, 1);
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_depletion, (value = ovl03_notice_seen < 1), -1, tile_x, tile_y, 3, 0));
    ovl03_notice_seen |= notice;
  }
  /* @casm branch=near */ goto next_column;
next_row:
  /* @casm form=inc */ ++row;
test_row:
  if (row >= 5) goto done;
  column = 0;
  /* @casm branch=near pad=nop */ goto test_column;
done:
  return;
}

/* Resolve coastal defenses against ships in neighboring ocean tiles. */
/* @casm-func addr=0x03F6 seg=0x0000 size=575 label=ovl_03_thunk_19CE cc=far-caller save-regs=si locals="int16_t target_owner, int16_t target_x, int16_t visible, int16_t target_y, int16_t fort_scale, int16_t direction, int16_t strength, int16_t ships, int16_t colony_x, int16_t colony_y, int16_t defense_value, int16_t unit_index, int16_t nation" */
void ovl03_process_colony_coastal_defense(void) {
    int16_t target_owner;
  int16_t target_x;
  int16_t visible;
  int16_t target_y;
  int16_t fort_scale;
  int16_t direction;
  int16_t strength;
  int16_t ships;
  int16_t colony_x;
  int16_t colony_y;
  /* @casm init=uninit */ int16_t defense_value;
  int16_t unit_index;
  int16_t nation;
  int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=cx */ int16_t auxiliary;
  /* @casm loc=si */ int16_t saved_offset;
  fort_scale = 0;
  value = 1;
  ships = value;
  value = get_colony_flag_bit_cur(value);
  if (/* @casm form=or */ value != 0) {
    fort_scale = 1;
    value = ovl03_defense_value_a;
    defense_value = value;
  }
  value = get_colony_flag_bit_cur(2);
  if (/* @casm form=or */ value != 0) {
    /* @casm form=inc */ ++fort_scale;
    value = ovl03_defense_value_b;
    defense_value = value;
  }
  {
    /* @casm loc=bx */ struct Colony *current = (struct Colony *)ovl03_current_turn_colony;
    value = (uint8_t)current->y;
    colony_y = value;
    auxiliary = (uint8_t)current->nation;
    nation = auxiliary;
    {
      int16_t y = value;
      value = (uint8_t)current->x;
      colony_x = value;
      value = find_unit_at_tile(value, y);
    }
  }
  /* @casm pad=nop */ goto test_defending_ship;
count_ship:
  record_offset = value * UNIT_STRIDE;
  if (colony_owner_index[record_offset] == 11) {
    /* @casm form=inc */ ++ships;
  }
  value = get_unit_next_link(value);
test_defending_ship:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto count_ship;
  value = ships;
  value *= fort_scale;
  value <<= 2;
  strength = value;
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  direction = 0;
  /* @casm pad=nop */ goto test_direction;
check_ship_type:
  record_offset = unit_index * UNIT_STRIDE;
  if ((uint8_t)colony_owner_index[record_offset] < UNIT_TYPE_SHIP_MIN) goto next_target_ship;
  if ((uint8_t)colony_owner_index[record_offset] <= UNIT_TYPE_SHIP_MAX) goto check_ship_found;
next_target_ship:
  value = unit_index;
  value = get_unit_next_link(value);
test_target_ship:
  unit_index = value;
  if (/* @casm form=or */ value >= 0) goto check_ship_type;
check_ship_found:
  if (unit_index >= 0) goto check_target_owner;
next_direction:
  /* @casm form=inc */ ++direction;
test_direction:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto done;
  record_offset = direction;
  {
    int16_t adjusted_x;
    int16_t adjusted_y;
    value = (/* @casm order=rtl */ check_tile_is_ocean(target_x = (adjusted_x = (int8_t)x_offsets[record_offset] + colony_x), target_y = (adjusted_y = (int8_t)y_offsets[record_offset] + colony_y)));
  }
  if (/* @casm form=or */ value == 0) goto next_direction;
  value = target_x;
  {
    int16_t y = target_y;
    value = find_unit_at_tile(value, y);
  }
  /* @casm pad=nop */ goto test_target_ship;
check_target_owner:
  record_offset = unit_index * UNIT_STRIDE;
  value = (uint16_t)(unit_field_1[record_offset] & NATION_INDEX_MASK);
  target_owner = value;
  if (value == nation) goto next_direction;
  value = (/* @casm order=rtl */ colony_flag_byte_get(nation, value));
  if (((uint8_t)value & 64) == 0) goto prepare_attack;
  record_offset = unit_index * UNIT_STRIDE;
  if (colony_owner_index[record_offset] != UNIT_TYPE_PRIVATEER) goto next_direction;
prepare_attack:
  record_offset = unit_index * UNIT_STRIDE;
  value = record_offset;
  record_offset = (uint8_t)colony_owner_index[record_offset];
  auxiliary = record_offset;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  record_offset += auxiliary;
  record_offset <<= 1;
  saved_offset = value;
  (/* @casm order=rtl stage=after-push */ draw_related_18628(3, *(uint16_t *)((uint8_t *)ovl03_unit_type_name_index + record_offset)));
  value = check_units_match_direction(colony_x, colony_y, ovl03_viewer_nation);
  if (/* @casm form=or */ value != 0) goto mark_visible;
  value = (uint8_t)unit_field_1[saved_offset];
  {
    /* @casm loc=cl */ uint8_t viewer = (uint8_t)ovl03_viewer_nation;
    /* @casm loc=dx */ int16_t mask = 16;
    mask <<= viewer;
    if ((mask & value) == 0) goto mark_hidden;
  }
mark_visible:
  visible = 1;
  goto create_defense_unit;
mark_hidden:
  visible = 0;
create_defense_unit:
  value = (/* @casm order=rtl */ ovl_07_thunk_1A20__far_191F_0A20((uint8_t)ovl03_defense_unit_type, colony_x, colony_y, nation, strength));
  unit_index = value;
#ifndef __CASM__
  if (value < 0) goto done;
#endif
  ovl03_defense_strength = (uint8_t)strength;
  value = (uint8_t)defense_value;
  ovl03_defense_display = value;
  ovl03_defense_action = 8;
  record_offset = unit_index * UNIT_STRIDE;
  {
    /* @casm loc=ah */ uint8_t cleared = (uint8_t)((uint16_t)value >> 8);
    ovl03_unit_moves_spent_by_offset[record_offset] = cleared;
  }
  if (visible != 0) {
    check_viewport_scroll(colony_x, colony_y, colony_x, colony_y, 0);
    draw_related_18628(0, defense_value);
    {
      uint8_t *name = (uint8_t *)ovl03_current_turn_colony;
      /* @casm form=inc */ ++name;
      /* @casm form=inc */ ++name;
      draw_display_viewport_inner_18606(1, (uint8_t __far *)name);
    }
    value = get_type_value_b_cached(target_owner);
    draw_related_18628(2, value);
    advance_turn_inner_18842(ovl03_key_fortfire, 0);
  }
  ovl_16_thunk_1A14__far_191F_0A14(unit_index, target_x, target_y, visible, 1);
  ovl_07_thunk_1A06__far_191F_0A06();
  /* @casm branch=near */ goto next_direction;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Check whether the custom house may export this cargo. */
/* @casm-func addr=0x0636 seg=0x0000 size=81 label=ovl_03_thunk_19C0 cc=far-caller locals="int16_t allowed" */
int16_t ovl03_can_export_cargo(int16_t cargo) {

  int16_t allowed = 0;
  if (cargo == CARGO_FOOD ||
      cargo == CARGO_LUMBER ||
      cargo == CARGO_HORSES ||
      cargo == CARGO_TOOLS ||
      cargo == CARGO_MUSKETS) goto return_permission;
  if (cargo != CARGO_ORE) goto export_permitted;
  {
    int16_t production = get_colony_flag_bit_cur(3);
    if (/* @casm form=or */ production != 0) goto return_permission;
    if (/* @casm form=dir-rm */ ovl03_production_words[0] != production) goto return_permission;
    if (/* @casm form=dir-rm */ prod_delta_table[15] != production) goto return_permission;
  }
export_permitted:
  allowed = 1;
return_permission:
  return allowed;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Local stubs and DS aliases for ovl03_process_colony_turn. */
#ifdef __CASM__
/* @casm-stub addr=0x1F76 seg=0x0000 cc=far-caller */
extern void ovl03_remove_colony_veneer(int16_t colony);
#else
#define ovl03_remove_colony_veneer ovl03_remove_colony_and_reindex
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1F7B seg=0x0000 cc=far-caller */
extern void ovl03_complete_build_veneer(void);
#else
#define ovl03_complete_build_veneer ovl03_complete_colony_build
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1F80 seg=0x0000 cc=far-caller */
extern void ovl03_mark_depletion_veneer(void);
#else
#define ovl03_mark_depletion_veneer ovl03_mark_worked_resource_depletion
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1F85 seg=0x0000 cc=far-caller */
extern int16_t ovl03_can_export_veneer(int16_t cargo);
#else
#define ovl03_can_export_veneer ovl03_can_export_cargo
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1F8A seg=0x0000 cc=far-caller */
extern void ovl03_coastal_defense_veneer(void);
#else
#define ovl03_coastal_defense_veneer ovl03_process_colony_coastal_defense
#endif
/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void ovl03_append_far_text(uint8_t __far *text);
/* @casm-stub addr=0x181F:0x0ABA cc=far-caller */
extern void ovl03_update_nation_treasury32(uint16_t nation_idx, int32_t amount);
#ifdef __CASM__
/* @casm-mem addr=0x8836 */
extern uint8_t ovl03_nation_crosses_by_offset[];
#else
#define ovl03_nation_crosses_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8851 */
extern uint8_t ovl03_nation_overflow_batches_by_offset[];
#else
#define ovl03_nation_overflow_batches_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x49)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8852 */
extern uint8_t ovl03_nation_overflow_goods_by_offset[];
#else
#define ovl03_nation_overflow_goods_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x4A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA2 */
extern uint8_t ovl03_profession_base_name_by_offset[];
#else
#define ovl03_profession_base_name_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x8EA2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA6 */
extern uint8_t ovl03_profession_teach_cat_by_offset[];
#else
#define ovl03_profession_teach_cat_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x8EA6)))
#endif

/* Apply production, custom house sales, sentiment, training, food and construction for one colony. */
/* @casm-func addr=0x0688 seg=0x0000 size=5220 label=ovl_03_thunk_1950 cc=far-caller save-regs=di,si locals="int16_t sale_amount, int16_t pupil, int16_t spoiled_cargo, int16_t export_allowed, int16_t work_bonus, int16_t tools_needed, int16_t profession, uint8_t message[80], int16_t training_chance, int16_t growth_cost, int16_t sale_value, int16_t student_choice, int16_t storage_capacity, int16_t old_food, int16_t lesson_count, int16_t build_item, int16_t spoil_count, int16_t spoiled_amount, int16_t overflow_sale, int16_t removed_worker, int16_t lessons[3], int16_t training_age, int16_t loyalists, int16_t build_kind, int16_t production_delta, int16_t new_unit, int16_t loyalist_threshold, int16_t lesson_category, int16_t old_rebels, int16_t initial_stock[16], int16_t rebel_notice_enabled, int16_t early_season, int16_t required_age, int16_t cargo_or_slot, int16_t rebels, int16_t bells, int16_t overflow_amount, int16_t unused_bc, int16_t worker_profession, int16_t worker_occupation, int16_t student_count, int16_t overflow[16], int16_t students[33], int16_t sale_net, int16_t sale_tax, int16_t nation, int16_t deaths" */
void ovl03_process_colony_turn(int16_t colony) {
    /* @casm init=uninit */ int16_t sale_amount;
  /* @casm init=uninit */ int16_t pupil;
  /* @casm init=uninit */ int16_t spoiled_cargo;
  int16_t export_allowed;
  int16_t work_bonus;
  /* @casm init=uninit */ int16_t tools_needed;
  /* @casm init=uninit */ int16_t profession;
  uint8_t message[80];
  int16_t training_chance;
  int16_t growth_cost;
  /* @casm init=uninit */ int16_t sale_value;
  /* @casm init=uninit */ int16_t student_choice;
  int16_t storage_capacity;
  int16_t old_food;
  int16_t lesson_count;
  /* @casm init=uninit */ int16_t build_item;
  int16_t spoil_count;
  /* @casm init=uninit */ int16_t spoiled_amount;
  int16_t overflow_sale;
  int16_t removed_worker;
  int16_t lessons[3];
  int16_t training_age;
  int16_t loyalists;
  int16_t build_kind;
  int16_t production_delta;
  int16_t new_unit;
  int16_t loyalist_threshold;
  int16_t lesson_category;
  int16_t old_rebels;
  int16_t initial_stock[16];
  int16_t rebel_notice_enabled;
  int16_t early_season;
  int16_t required_age;
  int16_t cargo_or_slot;
  int16_t rebels;
  int16_t bells;
  int16_t overflow_amount;
  int16_t unused_bc;
  /* @casm init=uninit */ int16_t worker_profession;
  /* @casm init=uninit */ int16_t worker_occupation;
  int16_t student_count;
  int16_t overflow[16];
  int16_t students[33];
  /* @casm init=uninit */ int16_t sale_net;
  /* @casm init=uninit */ int16_t sale_tax;
  int16_t nation;
  int16_t deaths;
  /* @casm init=uninit */ int16_t export_check_result;
  /* @casm init=uninit */ int16_t training_eligibility;

  ovl03_notice_seen = 0;
  select_colony(colony);
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    int16_t nat = (uint8_t)col->nation;
    nation = nat;
    advance_turn_inner_18772(nat);
  }
  ovl03_coastal_defense_veneer();
  update_colony_tile_owners();
  init_colony_state_full();
  {
    int16_t b = get_profession_surplus(18, 0);
    bells = b;
    ovl_06_thunk_19F8__far_191F_09F8(nation, b);
  }
  storage_capacity = get_difficulty_multiplier();
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    old_food = col->stock[0];
    ((struct Ovl03ColonyTurnFields *)col)->export_mask = 0;
  }
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    student_count = zero;
    lesson_count = zero;
    cargo_or_slot = zero;
  }
  /* @casm branch=near */ goto cargo_loop_check;

/* Custom house sales and overflow accounting. */
custom_house_can_export:
  export_check_result = (/* @casm order=rtl form=shared-call */ ovl03_can_export_veneer(cargo_or_slot));
after_export_check:
  export_allowed = export_check_result;
  /* @casm branch=near */ if (/* @casm form=or */ export_check_result == 0) goto compute_overflow;
  {
    /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_CUSTOM_HOUSE_SMART_RESERVE)
    {
      tools_needed = 50;
      if (cargo_or_slot >= 1 && cargo_or_slot <= 4 &&
          ((((uint8_t *)ovl03_current_turn_colony)[0x8F] & 0x48) == 0x48)) {
        if (count_colonists_by_occupation((int16_t)(cargo_or_slot + 8)) > 0) {
          tools_needed = 100;
        }
      }
      col = (uint8_t *)ovl03_current_turn_colony;
      if (*(int16_t *)(col + soff + 0x9a) < (int16_t)(tools_needed + 50)) goto compute_overflow;
      {
        int16_t sa = (int16_t)(*(int16_t *)(col + soff + 0x9a) - tools_needed);
        sale_amount = sa;
        *(int16_t *)(col + soff + 0x9a) -= sa;
      }
    }
#else
    /* @casm branch=near */ if (*(int16_t *)(col + soff + 0x9a) < 100) goto compute_overflow;
    {
      int16_t sa = *(int16_t *)(col + soff + 0x9a) - 50;
      sale_amount = sa;
      *(int16_t *)(col + soff + 0x9a) -= sa;
    }
#endif
  }
  production_delta -= sale_amount;
  {
    int16_t price = ovl_04_thunk_19EA__far_191F_09EA(cargo_or_slot);
    int16_t sv = price * sale_amount;
    sale_value = sv;
    if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) {
      int16_t tax = (int16_t)(/* @casm order=rtl */ calc_related((int32_t)((int16_t)ovl03_turn_nation->tax_rate) * (int32_t)sale_value, 100L));
      sale_tax = tax;
      sv = -(tax - sale_value);
    } else {
      sale_tax = 0;
    }
    sale_net = sv;
    {
      /* @casm wide=dx:ax */ int32_t net32 = (int32_t)sv;
      /* @casm loc=si */ uint16_t net_lo = (uint16_t)net32;
      /* @casm loc=di */ uint16_t net_hi = (uint16_t)((uint32_t)net32 >> 16);
      (/* @casm stage=after-push */ ovl03_update_nation_treasury32(ovl03_nation_selected, net32));
      ovl_04_thunk_1A2E__far_191F_0A2E(cargo_or_slot, sale_amount);
      {
        /* @casm wide=dx:ax */ int32_t tax32 = (int32_t)sale_tax;
        /* @casm loc=bx */ struct Ovl03NationTurnFields *tn = ovl03_turn_nation;
        tn->sales_tax_total += tax32;
        {
          /* @casm wide=di:si */ int32_t saved_net = (int32_t)casm_make32(net_hi, net_lo);
          tn->sales_net_total += saved_net;
        }
      }
    }
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto compute_overflow;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    /* @casm branch=near */ if (ds_player_control_get(noff) != 0) goto compute_overflow;
  }
  display_and_wait(1);
  {
    uint8_t *nm = (uint8_t *)ovl03_current_turn_colony;
    /* @casm form=inc */ ++nm;
    /* @casm form=inc */ ++nm;
    ovl03_append_far_text((uint8_t __far *)nm);
  }
  call_chain_0062_020E(ovl03_sales_text_first);
  format_and_print_int(sale_amount);
  {
    /* @casm loc=bx */ int16_t slot = cargo_or_slot;
    (/* @casm order=rtl */ call_chain_0062_020E(ovl03_cargo_name_index[slot]));
  }
  call_chain_0062_020E(ovl03_sales_text_second);
  format_and_print_int(sale_value);
  truncate_overlay_string_tail();
  ovl03_append_far_text((uint8_t __far *)ovl03_sales_tax_text);
  if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) {
    /* @casm loc=bx */ struct Ovl03NationTurnFields *tn = ovl03_turn_nation;
    format_and_print_int((int16_t)tn->tax_rate);
    truncate_overlay_string_tail();
    ovl_02_thunk_17D4__far_191F_07D4(17);
    format_and_print_int(sale_tax);
    truncate_overlay_string_tail();
    ovl_02_thunk_17D4__far_191F_07D4(18);
    format_and_print_int(sale_net);
  }
  if (ovl03_notice_enabled != 0) {
    ovl_02_thunk_17B0__far_191F_07B0(1, 120, 0);
  }

compute_overflow:
  if (cargo_or_slot != 0) {
    /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    int16_t ov = *(int16_t *)(col + soff + 0x9a) - storage_capacity;
    *(int16_t *)((uint8_t *)overflow + soff) = ov;
    int16_t clamped = (/* @casm order=rtl */ clamp_value(ov, 0, production_delta));
    *(int16_t *)((uint8_t *)overflow + soff) = clamped;
  } else {
    /* @casm loc=si */ int16_t slot = cargo_or_slot;
    overflow[slot] = 0;
  }
  {
    /* @casm loc=bx */ int16_t soff = cargo_or_slot << 1;
    if (*(int16_t *)((uint8_t *)prod_delta_table + soff) == 0) goto cargo_loop_next;
    if (production_delta > 0) goto set_export_mask;
    if (/* @casm flags=reuse */ production_delta != 0) goto cargo_loop_next;
    {
      /* @casm loc=si */ int16_t soff2 = soff;
      if (*(int16_t *)((uint8_t *)overflow + soff2) == 0) goto cargo_loop_next;
    }
  }
set_export_mask:
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)cargo_or_slot;
    uint16_t bit = 1U << shift;
    /* @casm loc=bx */ struct Ovl03ColonyTurnFields *col = ovl03_current_turn_colony;
    col->export_mask |= bit;
  }
cargo_loop_next:
  /* @casm form=inc */ ++cargo_or_slot;
cargo_loop_check:
  /* @casm branch=near */ if (cargo_or_slot >= 16) goto rebel_sentiment;
  {
    /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    int16_t st = *(int16_t *)(col + soff + 0x9a);
    *(int16_t *)((uint8_t *)initial_stock + soff) = st;
  }
  production_delta = get_profession_surplus(cargo_or_slot, 0);
  if (nation >= EUROPEAN_NATION_COUNT) goto ai_prod_delta;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    if (ds_player_control_get(noff) == 0) goto after_ai_prod_delta;
  }
ai_prod_delta:
  {
    /* @casm loc=bx */ int16_t slot = cargo_or_slot;
    int16_t pd = prod_delta_table[slot] - cap_table[slot];
    production_delta = pd;
  }
after_ai_prod_delta:
  if (nation >= EUROPEAN_NATION_COUNT) goto ai_food_bonus;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    if (ds_player_control_get(noff) == 0) goto apply_prod_delta;
  }
ai_food_bonus:
  if (cargo_or_slot == 0) {
    uint8_t d = difficulty;
    d >>= 1;
    production_delta += (int16_t)(uint16_t)d;
  }
apply_prod_delta:
  {
    int16_t delta = production_delta;
    /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    *(int16_t *)(col + soff + 0x9a) += delta;
    {
      int16_t st = *(int16_t *)(col + soff + 0x9a);
      if (/* @casm form=or */ st < 0) /* @casm form=sub-zero */ st = 0;
      *(int16_t *)(col + soff + 0x9a) = st;
    }
  }
  /* @casm branch=near */ if (/* @casm form=or */ get_colony_flag_bit_cur(18) == 0) goto compute_overflow;
  {
    /* @casm loc=bx */ struct Ovl03ColonyTurnFields *col = ovl03_current_turn_colony;
    if ((col->condition_flags & 3) != 0 && nation < EUROPEAN_NATION_COUNT) {
      /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
      /* @casm branch=near */ if (ds_player_control_get(noff) == 0) goto compute_overflow;
    }
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto custom_house_can_export;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    /* @casm branch=near */ if (ds_player_control_get(noff) != 0) goto custom_house_can_export;
  }
  export_check_result = (/* @casm order=rtl form=shared-call */ get_player_flag_bit(cargo_or_slot));
  /* @casm branch=near */ goto after_export_check;

/* Recompute Sons of Liberty support and report sentiment thresholds. */
rebel_sentiment:
  old_rebels = calc_colony_rebel_percent();
  {
    /* @casm loc=bx init=uninit */ struct Colony *col;
    if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) != 0) {
      uint8_t king_b = ovl03_king_nation_byte;
      col = (struct Colony *)ovl03_current_turn_colony;
      if (/* @casm form=dir-rm */ col->nation == king_b) {
        int16_t b = bells >> 1;
        b = -b;
        bells = b;
        goto update_rebel_accum;
      }
    }
    col = (struct Colony *)ovl03_current_turn_colony;
    if ((int16_t)col->population > bells) {
      int16_t or_ax = old_rebels;
      /* @casm loc=cx */ int16_t neg20 = -20;
      bells += or_ax / neg20;
    }
  update_rebel_accum:
    {
      /* @casm wide=dx:ax */ int32_t dec_div = (int32_t)col->rebel_divisor;
      dec_div >>= 6;
      col->rebel_divisor -= (uint32_t)dec_div;
    }
    {
      uint16_t d_lo = *(uint16_t *)((uint8_t *)col + 0xc6);
      /* @casm loc=dx */ int16_t d_hi = *(int16_t *)((uint8_t *)col + 0xc8);
      if (/* @casm form=or */ d_hi > 0) goto store_div;
      if (/* @casm flags=reuse */ d_hi < 0) goto clamp_div;
      if (d_lo >= 1U) goto store_div;
    clamp_div:
      /* @casm form=sub-zero */ d_hi = 0;
      d_lo = 1U;
    store_div:
      *(uint16_t *)((uint8_t *)col + 0xc6) = d_lo;
      *(int16_t *)((uint8_t *)col + 0xc8) = d_hi;
    }
    {
      /* @casm wide=dx:ax */ int32_t pop2 = (int32_t)((int16_t)col->population << 1);
      col->rebel_divisor += (uint32_t)pop2;
    }
    {
      /* @casm wide=dx:ax */ int32_t delta = (int32_t)bells;
      /* @casm wide=si:cx */ int32_t dec_num = (int32_t)col->rebel_dividend;
      dec_num >>= 6;
      delta -= dec_num;
      col->rebel_dividend += (uint32_t)delta;
    }
    {
      uint16_t n_lo = *(uint16_t *)((uint8_t *)col + 0xc2);
      /* @casm loc=dx */ int16_t n_hi = *(int16_t *)((uint8_t *)col + 0xc4);
      if (/* @casm form=or */ n_hi > 0) goto store_num1;
      if (/* @casm flags=reuse */ n_hi >= 0) goto store_num1;
      /* @casm form=sub-zero */ n_hi = 0;
      /* @casm form=sub-zero */ n_lo = 0;
    store_num1:
      *(uint16_t *)((uint8_t *)col + 0xc2) = n_lo;
      *(int16_t *)((uint8_t *)col + 0xc4) = n_hi;
      if (n_hi < *(int16_t *)((uint8_t *)col + 0xc8)) goto store_num2;
      if (/* @casm flags=reuse */ n_hi > *(int16_t *)((uint8_t *)col + 0xc8)) goto clamp_num_max;
      if (n_lo <= *(uint16_t *)((uint8_t *)col + 0xc6)) goto store_num2;
    clamp_num_max:
      n_hi = *(int16_t *)((uint8_t *)col + 0xc8);
      n_lo = *(uint16_t *)((uint8_t *)col + 0xc6);
    store_num2:
      *(uint16_t *)((uint8_t *)col + 0xc2) = n_lo;
      *(int16_t *)((uint8_t *)col + 0xc4) = n_hi;
    }
  }
  {
    int16_t r = calc_colony_rebel_percent();
    rebels = r;
    advance_turn_inner_18B9E(0, (int32_t)r);
  }
  {
    int16_t rn = (int16_t)((((uint16_t)ovl03_rebel_notice_flags << 8) & 0x0200U) < 1U);
    rebel_notice_enabled = rn;
  }
  message[0] = 0;
  append_unit_type_string((uint16_t)nation, 0, message);
  draw_display_viewport_inner_18606(1, (uint8_t __far *)message);

  if (rebels >= 50) {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if ((col->production_bonus_flags & COLONY_REBEL_MAJORITY) == 0) {
      if (rebel_notice_enabled != 0) {
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_rebelmajority, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags |= COLONY_REBEL_MAJORITY;
      /* @casm branch=near */ goto check_tory_ineff;
    }
  }
  if (rebels >= 100) {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if ((col->production_bonus_flags & COLONY_REBEL_UNANIMOUS) == 0) {
      if (rebel_notice_enabled != 0) {
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_rebelunanimous, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags |= COLONY_REBEL_UNANIMOUS;
      /* @casm branch=near pad=nop */ goto check_tory_ineff;
    }
  }
  if (rebels < 95) {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if ((col->production_bonus_flags & COLONY_REBEL_UNANIMOUS) != 0) {
      if (rebel_notice_enabled != 0) {
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_toryminority, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags &= 0xfd;
      /* @casm branch=near pad=nop */ goto check_tory_ineff;
    }
  }
  if (rebels < 50) {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if ((col->production_bonus_flags & COLONY_REBEL_MAJORITY) != 0) {
      if (rebel_notice_enabled != 0) {
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_torymajority, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags &= 0xfb;
      /* @casm pad=nop2 */ goto check_tory_ineff;
    }
  }
  {
    int16_t r_ax = rebels;
    /* @casm loc=cx */ int16_t ten = 10;
    /* @casm loc=dx */ int16_t r_div = r_ax / ten;
    int16_t or_ax = old_rebels;
    /* @casm loc=bx */ int16_t r_div_bx = r_div;
    if (or_ax / ten < r_div_bx) {
      if ((ovl03_rebel_notice_flags & 1) != 0) goto check_tory_ineff;
      {
        uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_sonsup, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
        ovl03_notice_seen |= notice;
      }
      /* @casm pad=nop */ goto check_tory_ineff;
    }
    {
      /* @casm loc=dx */ int16_t o_div = old_rebels / ten;
      int16_t r4 = rebels + 4;
      /* @casm loc=bx */ int16_t o_div_bx = o_div;
      if (r4 / ten >= o_div_bx) goto check_tory_ineff;
      if ((ovl03_rebel_notice_flags & 1) != 0) goto check_tory_ineff;
      {
        uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_sonsdown, ovl03_notice_seen < 1, -1, 0, 0, 1, 0));
        ovl03_notice_seen |= notice;
      }
    }
  }

/* Apply the production penalty from loyalist population. */
check_tory_ineff:
  {
    int16_t lt = -(int16_t)((int16_t)(uint8_t)difficulty - 10);
    loyalist_threshold = lt;
  }
  {
    /* @casm loc=cx */ int16_t rem = 100 - rebels;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    int16_t prod = (int16_t)col->population * rem;
    /* @casm loc=cx */ int16_t hundred = 100;
    int16_t loy = prod / hundred;
    loyalists = loy;
    if (loy >= loyalist_threshold) {
      if ((col->production_bonus_flags & COLONY_TORY_PENALTY) == 0 && (ovl03_notice_options & 8) == 0) {
        advance_turn_inner_18B9E(0, (int32_t)loyalist_threshold);
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_inefficient, ovl03_notice_seen < 1, -1, 0, 0, 5, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags |= COLONY_TORY_PENALTY;
    } else {
      if ((col->production_bonus_flags & COLONY_TORY_PENALTY) != 0 && (ovl03_notice_options & 8) == 0) {
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_efficient, ovl03_notice_seen < 1, -1, 0, 0, 5, 0));
          ovl03_notice_seen |= notice;
        }
      }
      ((struct Colony *)ovl03_current_turn_colony)->production_bonus_flags &= 0xf7;
    }
  }

  /* 4. Clamp per-commodity overflow against current stock above capacity. */
  cargo_or_slot = 0;
  do {
    if (cargo_or_slot != 0) {
      /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
      int16_t excess = *(int16_t *)(col + soff + 0x9a) - storage_capacity;
      if (excess > *(int16_t *)((uint8_t *)overflow + soff)) excess = *(int16_t *)((uint8_t *)overflow + soff);
      *(int16_t *)((uint8_t *)overflow + soff) = excess;
      if (/* @casm form=or */ excess < 0) /* @casm form=sub-zero */ excess = 0;
      *(int16_t *)((uint8_t *)overflow + soff) = excess;
    }
    /* @casm form=inc */ ++cargo_or_slot;
  } while (cargo_or_slot < 16);

  /* 5. Schoolhouse / College / University teaching progress. */
  cargo_or_slot = 0;
  goto teach_loop_check;
teach_req_4:
  required_age = 4;
teach_check_age:
  {
    int16_t req = required_age;
    if (training_age >= req) {
      int16_t prof = profession;
      /* @casm loc=si */ int16_t lc = lesson_count;
      lessons[lc] = prof;
      /* @casm form=inc */ ++lesson_count;
      training_age = 0;
    }
  }
teach_save_age:
  set_state_nibble(cargo_or_slot, training_age);
  /* @casm form=inc */ ++cargo_or_slot;
teach_loop_check:
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    /* @casm branch=near */ if ((int16_t)col->population <= cargo_or_slot) goto lessons_loop_init;
  }
  training_age = get_state_nibble(cargo_or_slot);
  worker_occupation = get_colony_status_at_rank(cargo_or_slot);
  /* @casm form=inc */ ++training_age;
  {
    int16_t prof = get_player_field_40(cargo_or_slot);
    profession = prof;
    if (prof == PROF_PETTY_CRIMINAL || prof == PROF_INDENTURED_SERVANT || prof == PROF_FREE_COLONIST_ALT || prof == 19) {
      int16_t slot = cargo_or_slot;
      /* @casm loc=si */ int16_t sc = student_count;
      students[sc] = slot;
      /* @casm form=inc */ ++student_count;
    }
  }
  /* @casm branch=near */ if (worker_occupation != 18) goto teach_save_age;
  /* @casm branch=near */ if (lesson_count >= 3) goto teach_save_age;
  if (profession == PROF_FREE_COLONIST_ALT) profession = PROF_INDENTURED_SERVANT;
  {
    /* @casm loc=bx */ int16_t off = profession << 3;
    int16_t cat = *(int16_t *)(ovl03_profession_teach_cat_by_offset + off);
    lesson_category = cat;
    /* @casm branch=near */ if (cat >= 4) goto teach_save_age;
    /* @casm form=dec */ --cat;
    /* @casm branch=near */ if (cat == 0) goto teach_req_4;
    /* @casm form=dec */ --cat;
    if (cat == 0) goto teach_req_6;
    required_age = 8;
    /* @casm branch=near pad=nop */ goto teach_check_age;
  teach_req_6:
    required_age = 6;
    /* @casm branch=near pad=nop */ goto teach_check_age;
  }

/* Match pupils with available teachers and update professions. */
lessons_loop_init:
  cargo_or_slot = 0;
  /* @casm branch=near pad=nop */ goto lessons_loop_check;
lessons_loop_body:
  if (ovl03_notice_enabled != 0) {
    set_word_009A(2);
  }
  {
    int16_t max_sc = student_count;
    /* @casm form=dec */ --max_sc;
    {
      /* @casm loc=si */ int16_t sc = random_in_range(0, max_sc);
      student_choice = sc;
      {
        int16_t p = students[sc];
        pupil = p;
        {
          /* @casm loc=cx */ uint8_t *nm = (uint8_t *)ovl03_current_turn_colony;
          /* @casm form=inc */ ++nm;
          /* @casm form=inc */ ++nm;
          {
            /* @casm loc=si */ int16_t p_si = p;
            (/* @casm stage=after-push */ draw_display_viewport_inner_18606(0, (uint8_t __far *)nm));
            {
              int16_t prof = get_player_field_40(p_si);
              profession = prof;
              if (prof == PROF_PETTY_CRIMINAL) {
                set_player_field_40(p_si, 25);
                /* @casm branch=near */ if ((ovl03_notice_options & 0x80) != 0) goto remove_student;
                {
                  uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_traincriminal, ovl03_notice_seen < 1, -1, 0, 0, 2, (int16_t)0x8025));
                  ovl03_notice_seen |= notice;
                }
                /* @casm pad=nop */ goto remove_student;
              }
              if (prof == PROF_INDENTURED_SERVANT) {
                set_player_field_40(pupil, 28);
                if ((ovl03_notice_options & 0x80) != 0) goto remove_student;
                {
                  uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_trainindentured, ovl03_notice_seen < 1, -1, 0, 0, 2, (int16_t)0x8025));
                  ovl03_notice_seen |= notice;
                }
                /* @casm pad=nop */ goto remove_student;
              }
            }
          }
        }
      }
    }
  }
  {
    /* @casm loc=si */ int16_t soff = cargo_or_slot << 1;
    (/* @casm order=rtl */ set_player_field_40(pupil, *(int16_t *)((uint8_t *)lessons + soff)));
    {
      /* @casm loc=bx */ int16_t loff = *(int16_t *)((uint8_t *)lessons + soff);
      loff <<= 3;
      (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)(ovl03_profession_base_name_by_offset + loff)));
    }
  }
  if ((ovl03_notice_options & 0x80) != 0) goto remove_student;
  {
    uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_trainprofession, ovl03_notice_seen < 1, -1, 0, 0, 2, (int16_t)0x8025));
    ovl03_notice_seen |= notice;
  }
remove_student:
  pupil = student_choice;
  goto remove_student_check;
remove_student_loop:
  {
    /* @casm loc=si */ int16_t poff = pupil << 1;
    int16_t nxt = *(int16_t *)((uint8_t *)students + poff + 2);
    *(int16_t *)((uint8_t *)students + poff) = nxt;
  }
  /* @casm form=inc */ ++pupil;
remove_student_check:
  {
    int16_t lim = student_count;
    /* @casm form=dec */ --lim;
    if (lim > pupil) goto remove_student_loop;
  }
  /* @casm form=dec */ --student_count;
  /* @casm form=inc */ ++cargo_or_slot;
lessons_loop_check:
  {
    int16_t slot = cargo_or_slot;
    if (lesson_count <= slot) goto field_learning_init;
  }
  /* @casm branch=near */ if (student_count != 0) goto lessons_loop_body;
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_trainfail, ovl03_notice_seen < 1, -1, 0, 0, 2, (int16_t)0x8025));
    ovl03_notice_seen |= notice;
  }

/* Check workers for on-the-job profession training. */
field_learning_init:
  cargo_or_slot = 0;
  goto field_learning_check;
field_learning_test_flag:
  {
    /* @casm loc=bx */ int16_t occ = worker_occupation;
    if (ovl03_skill_training_flags[occ] == 0) goto field_learning_roll;
  }
field_learning_next:
  /* @casm form=inc */ ++cargo_or_slot;
field_learning_check:
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    /* @casm branch=near */ if ((int16_t)col->population <= cargo_or_slot) goto check_growth;
  }
  worker_occupation = get_colony_status_at_rank(cargo_or_slot);
  {
    int16_t wp = get_player_field_40(cargo_or_slot);
    worker_profession = wp;
    if (wp == 27) goto field_learning_next;
    {
      training_eligibility = unit_type_check_c(wp);
      if (/* @casm form=or */ training_eligibility != 0) goto field_learning_next;
      if (worker_occupation < 1) goto field_learning_next;
      if (worker_occupation <= 4) goto field_learning_test_flag;
      goto field_learning_next;
    }
  }
field_learning_roll:
  training_chance = 99;
  if (worker_profession == PROF_INDENTURED_SERVANT) training_chance = 199;
  if (worker_profession == PROF_PETTY_CRIMINAL) training_chance += 200;
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(training_eligibility, training_chance) != 0) goto field_learning_next;
  {
    /* @casm loc=bx */ int16_t occ = worker_occupation;
    /* @casm form=inc */ ++ovl03_skill_training_flags[occ];
    set_player_field_40(cargo_or_slot, occ);
  }
  {
    /* @casm loc=bx */ int16_t occ_off = worker_occupation << 3;
    (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)(ovl03_profession_base_name_by_offset + occ_off)));
  }
  /* @casm branch=near */ if ((ovl03_notice_options & 0x80) != 0) goto field_learning_next;
  {
    uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_trainprofession_0e1f, ovl03_notice_seen < 1, -1, 0, 0, 2, (int16_t)0x8025));
    ovl03_notice_seen |= notice;
  }
  /* @casm branch=near */ goto field_learning_next;

/* Apply food surplus, population growth and starvation. */
check_growth:
  {
    int16_t gc = get_colony_slot_limits((int16_t *)0, (int16_t *)0);
    growth_cost = gc;
    {
      /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
      if (col->stock[0] >= gc) {
        col->stock[0] -= gc;
        new_unit = (/* @casm order=rtl */ create_unit(0, nation, (uint16_t)col->x, (uint16_t)col->y));
        {
          uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_newcolonist, ovl03_notice_seen < 1, -1, 0, 0, 4, 0));
          ovl03_notice_seen |= notice;
        }
      }
    }
  }

  /* 8. Starvation and low-food warnings. */
  if (nation >= EUROPEAN_NATION_COUNT) goto ai_starve_clamp;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    if (ds_player_control_get(noff) == 0) goto check_starve;
  }
ai_starve_clamp:
  if (unit_prod_table[0] < 3) unit_prod_table[0] = 0;
check_starve:
  /* @casm branch=near */ if (unit_prod_table[0] == 0) goto check_low_food;
  call_palette_update(ovl03_random_seed);
  {
    int16_t es = (int16_t)(ovl03_season_word < 1);
    early_season = es;
  }
  deaths = 1;
  if (old_food != 0) deaths = 0;
  if (difficulty <= 1) {
    if ((int16_t)year < 1520) goto clear_deaths;
    {
      int16_t d = (uint8_t)difficulty;
      /* @casm form=dec */ --d;
      /* @casm form=dec */ --d;
      d = -d;
      if (/* @casm form=or */ random_in_range(0, d) == 0) goto after_deaths_check;
    }
  clear_deaths:
    deaths = 0;
  }
after_deaths_check:
  if (deaths == 0) {
    if (ovl03_notice_enabled != 0) dispatch_music_track(1);
    if (early_season == 0) goto starve_food2;
    {
      uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_food1, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
    /* @casm branch=near pad=nop */ goto apply_deaths;
  starve_food2:
    {
      uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_food2, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
    /* @casm pad=nop */ goto apply_deaths;
  }
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if ((int16_t)col->population != deaths) goto starve_partial;
    if (ovl03_notice_enabled != 0) set_music_track_with_notify(1);
    {
      uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_vanish, 0, -1, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
    goto apply_deaths;
  }
starve_partial:
  if (ovl03_notice_enabled != 0) set_music_track_with_notify(1);
  if (early_season == 0) goto starve_late;
  {
    uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_starve1, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
    ovl03_notice_seen |= notice;
  }
  /* @casm pad=nop */ goto apply_deaths;
starve_late:
  {
    uint8_t notice = (/* @casm order=rtl form=shared-call */ ovl03_show_notice_veneer(ovl03_key_starve2, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
    ovl03_notice_seen |= notice;
  }

apply_deaths:
  cargo_or_slot = 0;
  goto deaths_loop_check;
deaths_loop_body:
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    int16_t max_p = (int16_t)col->population;
    /* @casm form=dec */ --max_p;
    {
      int16_t rw = random_in_range(0, max_p);
      removed_worker = rw;
      copy_tile_assignments_forward(rw);
    }
  }
  /* @casm form=inc */ ++cargo_or_slot;
deaths_loop_check:
  {
    int16_t slot = cargo_or_slot;
    if (deaths > slot) goto deaths_loop_body;
  }
  if (((struct Colony *)ovl03_current_turn_colony)->population != 0) goto check_raw_shortages;
  (/* @casm order=rtl form=shared-call */ ovl03_remove_colony_veneer(ovl03_current_colony_index));
  /* @casm branch=near pad=nop */ goto finish_turn;

check_low_food:
  if (overflow_table[0] != 0) {
    int16_t f4 = overflow_table[0] << 2;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if (f4 > col->stock[0] && (ovl03_notice_options & 64) == 0) {
      if (ovl03_notice_enabled != 0) set_word_009A(1);
      advance_turn_inner_18B9E(0, (int32_t)((struct Colony *)ovl03_current_turn_colony)->stock[0]);
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_foodlow, ovl03_notice_seen < 1, -1, 0, 0, 5, 0));
        ovl03_notice_seen |= notice;
      }
    }
  }

/* Report shortages that prevented production. */
check_raw_shortages:
  /* @casm branch=near */ if ((ovl03_notice_options & 32) != 0) goto check_hammers;
  if (unit_prod_table[5] != 0) {
    int16_t s = get_profession_surplus(16, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_lumber, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[3] != 0) {
    int16_t s = get_profession_surplus(11, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_cotton, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[2] != 0) {
    int16_t s = get_profession_surplus(10, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_tobacco, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[1] != 0) {
    int16_t s = get_profession_surplus(9, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_canesugar, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[4] != 0) {
    int16_t s = get_profession_surplus(12, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_furs, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[6] != 0) {
    /* @casm loc=si */ int16_t g = get_profession_surplus(15, 0);
    int16_t t = (/* @casm stage=after-push */ get_profession_surplus(14, 0));
    if (t == g) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_ore_notice_key, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
        ovl03_notice_seen |= notice;
      }
    }
  }
  if (unit_prod_table[14] != 0) {
    int16_t s = get_profession_surplus(15, 0);
    if (/* @casm form=or */ s == 0) {
      {
        uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_tools, ovl03_notice_seen < 1, s, s, s, 5, s));
        ovl03_notice_seen |= notice;
      }
    }
  }

/* Resolve accumulated construction and tool requirements. */
check_hammers:
  {
    int16_t hd = get_profession_surplus(16, 0);
    ((struct Colony *)ovl03_current_turn_colony)->hammers += (uint16_t)hd;
  }
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    int16_t h = (int16_t)col->hammers;
    if (/* @casm form=or */ h < 0) /* @casm form=sub-zero */ h = 0;
    col->hammers = (uint16_t)h;
    {
      int16_t cost = (/* @casm order=rtl */ get_unit_cost_and_moves((int16_t)(int8_t)col->building_in_production, &tools_needed));
      /* @casm loc=bx */ struct Colony *col2 = (struct Colony *)ovl03_current_turn_colony;
      /* @casm branch=near */ if (cost > (int16_t)col2->hammers) goto refresh_storage_cap;
      /* @casm branch=near */ if ((int8_t)col2->building_in_production < 0) goto refresh_storage_cap;
      {
        int16_t bk = (/* @casm order=rtl */ classify_unit_type((int16_t)(int8_t)col2->building_in_production, &build_item));
        build_kind = bk;
        /* @casm form=dec */ --bk;
        if (bk == 0 && (/* @casm form=or */ get_colony_flag_bit_cur(build_item) != 0)) {
          /* @casm loc=bx */ struct Colony *col3 = (struct Colony *)ovl03_current_turn_colony;
          col3->production_bonus_flags |= COLONY_BUILD_REFRESH;
          /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto after_construction;
          {
            /* @casm loc=si */ int16_t noff = nation * PLAYER_STRIDE;
            /* @casm branch=near */ if (ds_player_control_get(noff) != 0) goto after_construction;
          }
          draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)col3->building_in_production));
          {
            uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(ovl03_key_alreadyhave, ovl03_notice_seen < 1, 2, 0, 0, 5, 0));
            ovl03_notice_seen |= notice;
          }
          /* @casm branch=near */ goto after_construction;
        }
      }
    }
  }
  {
    int16_t tn = tools_needed;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    /* @casm branch=near */ if (col->stock[14] >= tn) goto check_build_tools;
    /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto ai_grant_tools;
    {
      /* @casm loc=si */ int16_t noff = nation * PLAYER_STRIDE;
      /* @casm branch=near */ if (ds_player_control_get(noff) != 0) goto ai_grant_tools;
    }
    /* @casm branch=near */ if ((ovl03_notice_options & 16) != 0) goto check_build_tools;
    draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)col->building_in_production));
    advance_turn_inner_18B9E(0, (int32_t)tools_needed);
    advance_turn_inner_18B9E(1, (int32_t)((struct Colony *)ovl03_current_turn_colony)->stock[14]);
    crt_strcpy(message, ovl03_key_needtools);
    if (((struct Colony *)ovl03_current_turn_colony)->stock[14] == 0) {
      crt_strcat(message, ovl03_need_tools_suffix);
    }
    {
      uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(message, ovl03_notice_seen < 1, 2, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
    goto check_build_tools;
  ai_grant_tools:
    col->stock[14] = tn;
  }
check_build_tools:
  {
    int16_t tn = tools_needed;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if (col->stock[14] >= tn) {
      col->stock[14] -= tn;
      ovl03_complete_build_veneer();
    }
  }
refresh_storage_cap:
  storage_capacity = get_difficulty_multiplier();

after_construction:
  {
    int16_t crosses = prod_delta_table[17];
    /* @casm loc=bx */ int16_t noff = nation * NATION_TURN_STRIDE;
    *(int16_t *)(ovl03_nation_crosses_by_offset + noff) += crosses;
  }
  {
    int16_t m5;
    if (ovl03_turn_mode == 5) {
      m5 = 1;
    } else {
      /* @casm form=sub-zero */ m5 = 0;
    }
    {
      /* @casm loc=si */ int16_t base = m5;
      int16_t cnt = (/* @casm stage=after-push */ count_colonists_by_occupation(5));
      base += cnt << 1;
      {
        int16_t orig = base;
        base <<= 2;
        base += orig;
        base >>= 1;
        work_bonus = base;
      }
    }
  }
  {
    int16_t cap = storage_capacity;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    if (col->stock[5] > cap) {
      int16_t oa = -(cap - col->stock[5]);
      overflow_amount = oa;
      if (oa > overflow[5]) oa = overflow[5];
      work_bonus -= oa;
      {
        int16_t wb = work_bonus;
        if (/* @casm form=or */ wb < 0) /* @casm form=sub-zero */ wb = 0;
        work_bonus = wb;
      }
    }
  }
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    spoil_count = zero;
    cargo_or_slot = zero;
  }
  /* @casm branch=near */ goto spoil_loop_check;

ai_muskets_loop:
  overflow_sale -= 50;
  {
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    uint16_t nat = col->nation;
    /* @casm loc=bx */ int16_t noff = nat * NATION_TURN_STRIDE;
    /* @casm form=inc */ ++ovl03_nation_overflow_batches_by_offset[noff];
  }
ai_muskets_check:
  if (overflow_sale >= 50) goto ai_muskets_loop;
ai_after_muskets:
  if (cargo_or_slot == 8) {
    int16_t os = overflow_sale;
    /* @casm loc=bx */ struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
    /* @casm loc=cx */ uint16_t nat = col->nation;
    /* @casm loc=bx */ int16_t noff = nat * NATION_TURN_STRIDE;
    *(int16_t *)(ovl03_nation_overflow_goods_by_offset + noff) += os;
    overflow_sale = 0;
  }
  ovl_04_thunk_1A2E__far_191F_0A2E(cargo_or_slot, overflow_sale);
  {
    int16_t slot = cargo_or_slot;
#ifdef __CASM__
    /* @casm loc=bx */ uint16_t ptr_off = (uint16_t)(slot << 2);
#endif
    /* @casm wide=dx:ax */ int32_t slot32 = (int32_t)slot;
#ifdef __CASM__
    ptr_off += (uint16_t)ovl03_turn_nation;
    ((struct Ovl03NationTurnFields *)ptr_off)->overflow_events[0] += slot32;
#else
    ovl03_turn_nation->overflow_events[slot] += slot32;
#endif
    {
      struct Colony *col = (struct Colony *)ovl03_current_turn_colony;
      uint16_t nat = col->nation;
      uint16_t row = nat << 4;
#ifdef __CASM__
      uint16_t tmp_ptr = ptr_off;
#endif
      /* @casm loc=bx */ int16_t slot_bx = cargo_or_slot;
#ifdef __CASM__
      /* @casm loc=di */ struct Ovl03NationTurnFields *tn_slot = (struct Ovl03NationTurnFields *)tmp_ptr;
#endif
      int16_t price = (uint8_t)ovl03_turn_prices[slot_bx + row];
      int16_t sv = price * overflow_sale;
      sale_value = sv;
      {
        /* @casm wide=dx:ax */ int32_t sv32 = (int32_t)sv;
#ifdef __CASM__
        tn_slot->overflow_value[0] += sv32;
#else
        ovl03_turn_nation->overflow_value[slot] += sv32;
#endif
        ovl03_turn_nation->gold += sv32;
      }
    }
  }
/* Discard or sell goods that exceed storage capacity. */
check_spoil_cap:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_SPOILAGE_GUARD)
  if (cargo_or_slot >= 1 && cargo_or_slot <= 7 &&
      ((((uint8_t *)ovl03_current_turn_colony)[0x8F] & 0x44) == 0x44)) {
    if (count_colonists_by_occupation(17) < 3) {
      for (pupil = 0; pupil < (int16_t)((struct Colony *)ovl03_current_turn_colony)->population; ++pupil) {
        if (((struct Colony *)ovl03_current_turn_colony)->occupation[pupil] == (uint8_t)cargo_or_slot) {
          clear_tile_for_cargo(pupil);
          ((struct Colony *)ovl03_current_turn_colony)->occupation[pupil] = 17;
          break;
        }
      }
    }
  }
#endif
  {
    int16_t oa = overflow_amount;
    int16_t soff = cargo_or_slot << 1;
    if (*(int16_t *)((uint8_t *)overflow + soff) >= oa) {
      int16_t cap = storage_capacity;
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
      *(int16_t *)(col + soff + 0x9a) = cap;
      goto spoil_loop_next;
    }
  }
  {
    int16_t soff = cargo_or_slot << 1;
    int16_t ov = *(int16_t *)((uint8_t *)overflow + soff);
    overflow_amount -= ov;
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
      *(int16_t *)(col + soff + 0x9a) -= ov;
      {
        int16_t sa = *(int16_t *)(col + soff + 0x9a);
        if (sa > overflow_amount) sa = overflow_amount;
        spoiled_amount = sa;
        if (sa < 2) spoiled_amount = 0;
      }
    }
  }
  if (spoiled_amount != 0) {
    /* @casm form=inc */ ++spoil_count;
    spoiled_cargo = cargo_or_slot;
  }
  {
    int16_t sa = spoiled_amount;
    int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    *(int16_t *)(col + soff + 0x9a) -= sa;
  }
spoil_loop_next:
  /* @casm form=inc */ ++cargo_or_slot;
spoil_loop_check:
  if (cargo_or_slot >= 16) goto check_spoil_notice;
  if (cargo_or_slot == 0) goto spoil_loop_next;
  {
    int16_t soff = cargo_or_slot << 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    int16_t oa = *(int16_t *)(col + soff + 0x9a) - storage_capacity;
    overflow_amount = oa;
    if (/* @casm form=or */ oa <= 0) goto spoil_loop_next;
    if (((struct Colony *)col)->nation < EUROPEAN_NATION_COUNT) {
      uint16_t nat = ((struct Colony *)col)->nation;
      /* @casm loc=bx */ int16_t noff = nat * PLAYER_STRIDE;
      /* @casm branch=near */ if (/* @casm form=dir-rm */ ds_player_control_get(noff) == 0) goto check_spoil_cap;
    }
  }
  overflow_sale = overflow_amount;
  /* @casm branch=near */ if (cargo_or_slot != 15) goto ai_after_muskets;
  /* @casm branch=near */ goto ai_muskets_check;

check_spoil_notice:
  if (spoil_count != 0) {
    if (spoil_count == 1) {
      ovl03_report_number = (int32_t)spoiled_amount;
      {
        /* @casm loc=bx */ int16_t sc = spoiled_cargo;
        /* @casm wide=dx:ax */ uint8_t __far *cargo_str = (/* @casm order=rtl */ find_nth_string_in_buf(ovl03_cargo_name_index[sc]));
        crt_copy_far_string((uint8_t __far *)ovl03_report_cargo_name, cargo_str);
      }
      (/* @casm order=rtl form=shared-call */ crt_strcpy(message, ovl03_key_spoil1));
      /* @casm pad=nop */ goto after_spoil_key;
    }
    (/* @casm order=rtl form=shared-call */ crt_strcpy(message, ovl03_key_spoil2));
  after_spoil_key:
    if (((struct Colony *)ovl03_current_turn_colony)->storage_capacity_tier >= 2) {
      message[5] += 2;
    }
    {
      uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(message, ovl03_notice_seen < 1, 0, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
  }

  /* 12. Cargo-ready notices & tutorial 6. */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_ASSIGN)
  if (nation < EUROPEAN_NATION_COUNT && ds_player_control_get((int16_t)(nation * PLAYER_STRIDE)) == 0 &&
      ((((uint8_t *)ovl03_current_turn_colony)[0x8F] & 0x42) == 0x42)) {
    for (pupil = 0; pupil < (int16_t)((struct Colony *)ovl03_current_turn_colony)->population; ++pupil) {
      worker_occupation = ((struct Colony *)ovl03_current_turn_colony)->profession[pupil];
      if (worker_occupation >= 9 && worker_occupation <= 17 &&
          ((struct Colony *)ovl03_current_turn_colony)->occupation[pupil] != (uint8_t)worker_occupation) {
        if (count_colonists_by_occupation(worker_occupation) < 3) {
          if (((struct Colony *)ovl03_current_turn_colony)->occupation[pupil] <= 8) {
            clear_tile_for_cargo(pupil);
          }
          ((struct Colony *)ovl03_current_turn_colony)->occupation[pupil] = (uint8_t)worker_occupation;
        }
      }
    }
  }
#endif
  /* @casm branch=near */ if (ovl03_notice_enabled == 0) goto depletion_check;
  /* @casm branch=near */ if ((ovl03_notice_options & 4) != 0) goto depletion_check;
  cargo_or_slot = 0;
cargo_ready_loop:
  {
    int16_t soff = cargo_or_slot << 1;
    int16_t init_st = *(int16_t *)((uint8_t *)initial_stock + soff);
    /* @casm loc=cx */ int16_t hundred = 100;
    int16_t q1 = init_st / hundred;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    /* @casm loc=dx */ int16_t init_q = q1;
    int16_t cur_stock = *(int16_t *)(col + soff + 0x9a);
    /* @casm loc=bx */ int16_t init_q_bx = init_q;
    /* @casm branch=near */ if (cur_stock / hundred <= init_q_bx) goto cargo_ready_next;
    /* @casm branch=near */ if (cargo_or_slot == 0) goto cargo_ready_next;
    set_word_009A(2);
    (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)((uint8_t *)ovl03_cargo_name_index + soff)));
    ovl03_report_number = (int32_t)storage_capacity;
    crt_strcpy(message, ovl03_key_cargoready0);
    {
      int16_t cap = storage_capacity;
      /* @casm loc=bx */ uint8_t *col2 = (uint8_t *)ovl03_current_turn_colony;
      if (/* @casm form=dir-rm */ *(int16_t *)(col2 + soff + 0x9a) == cap) {
        message[10] = '1';
        if (((struct Colony *)col2)->storage_capacity_tier >= 2) {
          message[10] = '2';
        }
      }
    }
    {
      uint8_t notice = (/* @casm order=rtl */ ovl03_show_notice_veneer(message, ovl03_notice_seen < 1, -1, 0, 0, 5, 0));
      ovl03_notice_seen |= notice;
    }
    {
      /* @casm loc=bx */ struct Colony *col3 = (struct Colony *)ovl03_current_turn_colony;
      /* @casm branch=near */ if (col3->nation >= EUROPEAN_NATION_COUNT) goto cargo_ready_next;
      {
        uint16_t nat = col3->nation;
        /* @casm loc=si */ int16_t noff = nat * PLAYER_STRIDE;
        if (/* @casm form=dir-rm */ ds_player_control_get(noff) != 0) goto cargo_ready_next;
      }
      if ((ovl03_game_flags & GAME_TUTORIAL_HINTS) == 0) goto cargo_ready_next;
      if ((ovl03_tutorial_flags & 2) != 0) goto cargo_ready_next;
      {
        /* @casm loc=si */ int16_t coff = ovl03_current_colony_index * COLONY_STRIDE;
        if ((ovl03_colony_bonus_flags_by_offset[coff] & COLONY_COASTAL) == 0) goto cargo_ready_next;
      }
      {
        int16_t soff2 = cargo_or_slot << 1;
        advance_turn_inner_18B9E(0, (int32_t)*(int16_t *)((uint8_t *)col3 + soff2 + 0x9a));
        (/* @casm order=rtl */ draw_related_18628(0, *(uint16_t *)((uint8_t *)ovl03_cargo_name_index + soff2)));
      }
      {
        uint8_t *nm = (uint8_t *)ovl03_current_turn_colony;
        /* @casm form=inc */ ++nm;
        /* @casm form=inc */ ++nm;
        draw_display_viewport_inner_18606(1, (uint8_t __far *)nm);
      }
      {
        /* @casm loc=bl */ uint8_t nat_b = ((struct Colony *)ovl03_current_turn_colony)->nation;
        /* @casm loc=bx */ uint16_t nat2 = nat_b;
        (/* @casm order=rtl */ draw_related_18628(2, ovl03_nation_name_index[nat2]));
      }
      advance_turn_inner_18842(ovl03_key_tutorial6, 0);
      ovl03_tutorial_flags |= 2;
    }
  }
cargo_ready_next:
  /* @casm form=inc */ ++cargo_or_slot;
  /* @casm branch=near */ if (cargo_or_slot < 16) goto cargo_ready_loop;
  /* @casm pad=nop */ goto depletion_check;

depletion_loop:
  {
    int16_t d = (uint8_t)difficulty;
    /* @casm form=inc */ ++d;
    if (/* @casm form=or */ random_in_range(0, d) != 0) {
      /* @casm loc=bx */ struct Ovl03ColonyTurnFields *col = ovl03_current_turn_colony;
      /* @casm form=inc */ ++col->depletion_progress;
      if (col->depletion_progress >= 50) {
        uint8_t dp = col->depletion_progress;
        dp -= 50;
        col->depletion_progress = dp;
        ovl03_mark_depletion_veneer();
      }
    }
  }
  /* @casm form=dec */ --ovl03_depletion_rolls;
depletion_check:
  if (ovl03_depletion_rolls != 0) goto depletion_loop;
  if (ovl03_notice_seen == 0) goto finish_turn;
  (/* @casm order=rtl form=shared-call */ advance_turn_inner_187F8(ovl03_current_colony_index));
finish_turn:
  ovl03_last_building = -1;
}

/* Select the colony and worker for a rank dialog. */
/* @casm-func addr=0x1AEC seg=0x0000 size=46 label=ovl_03_thunk_11EC cc=far-caller locals="int16_t unused_02, int16_t unused_04" */
void ovl03_prepare_colony_rank_dialog(int16_t colony, int16_t rank) {

  int16_t unused_02;
  int16_t unused_04;
  select_colony(colony);
  update_colony_tile_owners();
  init_colony_state_full();
  (/* @casm order=rtl form=reset-sp */ ovl_02_thunk_154C__far_191F_054C(find_colony_by_player_rank(rank), 0));
}

/* Prepare the selected worker for reassignment. */
/* @casm-func addr=0x1B1A seg=0x0000 size=49 label=ovl_03_thunk_19A4 cc=far-caller locals="int16_t unused_02, int16_t return_slot" */
void ovl03_prepare_colony_rank_assignment(int16_t colony, int16_t rank) {

  int16_t unused_02;
#ifdef __CASM__
  /* @casm init=uninit */ int16_t return_slot;
#endif
  select_colony(colony);
  update_colony_tile_owners();
  init_colony_state_full();
  (/* @casm order=rtl */ assign_colonist_to_slot(find_colony_by_player_rank(rank), 0));
#ifdef __CASM__
  /* The void routine's original epilogue reloads an indeterminate BP-4 word. */
  {
    int16_t assignment_status = return_slot;
  }
#endif
}
/* @casm-pad bytes=1 byte=0x90 */

/* Update the viewing nation's knowledge of a colony. */
/* @casm-func addr=0x1B4C seg=0x0000 size=42 label=ovl_03_thunk_07C8 cc=far-caller */
void ovl03_refresh_colony_intelligence(int16_t colony, int16_t viewer) {
  /* @casm frame=bp-r save=si ret=leave */
  /* @casm loc=bx */ int16_t record_offset = colony * COLONY_STRIDE;
  uint8_t population = ovl03_colony_population_by_offset[record_offset];
  int16_t saved_offset;
  int16_t fortification_count;
  record_offset += viewer;
  ovl03_known_population_by_offset[record_offset] = population;
  saved_offset = record_offset;
  fortification_count = (/* @casm order=rtl */ count_chain_links(colony, 0));
  ovl03_known_fortification_by_offset[saved_offset] = (uint8_t)fortification_count;
}

/* Test whether the colony is visible to the given nation. */
/* @casm-func addr=0x1B76 seg=0x0000 size=49 label=ovl_03_thunk_1996 cc=far-caller */
int16_t ovl03_colony_visible_to_nation(int16_t colony, int16_t viewer) {
  /* @casm frame=bp-r save=si ret=leave */
  uint8_t viewer_id = (uint8_t)viewer;
  /* @casm loc=bx */ int16_t record_offset = colony * COLONY_STRIDE;
  /* @casm loc=si */ int16_t saved_offset;
  if (/* @casm form=dir-rm */ ds_colony_nation_get(record_offset) == viewer_id) goto colony_visible;
  if (ovl03_show_all_nations != 0) goto colony_visible;
  saved_offset = record_offset;
  record_offset = viewer;
  if (ovl03_known_population_by_offset[record_offset + saved_offset] == 0) goto colony_hidden;
colony_visible:
  /* @casm pad=nop */ return 1;
colony_hidden:
  {
    /* @casm form=sub-zero */ int16_t hidden = 0;
    return hidden;
  }
}
/* @casm-pad bytes=1 byte=0x90 */

/* Allocate and initialize a colony at the founder's tile. */
/* @casm-func addr=0x1BA8 seg=0x0000 size=699 label=ovl_03_thunk_19B2 cc=far-caller save-regs=si locals="int16_t unused_02, int16_t new_colony, int16_t viewer, int16_t unused_08, int16_t unused_0a" */
int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank) {
    int16_t unused_02;
  int16_t new_colony;
  int16_t viewer;
  int16_t unused_08;
  int16_t unused_0a;
  new_colony = -1;
  if ((int16_t)colony_count < 48) goto create_colony;
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto done;
  {
    /* @casm loc=bx */ int16_t nat_off = nation * PLAYER_STRIDE;
    /* @casm branch=near */ if (ds_player_control_get(nat_off) != 0) goto done;
  }
  (/* @casm form=lea */ runtime_thunk_far_call(ovl03_key_toomanycolonies));
  /* @casm pad=nop */ return new_colony;
create_colony:
  {
    /* @casm loc=bx */ int16_t nat_idx = nation;
    /* @casm form=inc */ ++ovl03_nation_colony_counts[nat_idx];
  }
  {
    int16_t col_idx = colony_count;
    /* @casm form=inc */ ++colony_count;
    new_colony = col_idx;
    select_colony(col_idx);
  }
  {
    /* @casm wide=dx:ax */ uint32_t tile_ptr = screen_ptr_b(tile_x, tile_y);
    dos_set_es((uint16_t)(tile_ptr >> 16));
    /* @casm loc=bx */ uint16_t tile_off = (uint16_t)tile_ptr;
    dos_es_store8(tile_off, (uint8_t)(dos_es_load8(tile_off) | 2));
  }
  {
    uint8_t nat_b = (uint8_t)nation;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    col[0x1a] = nat_b;
    col[0x00] = (uint8_t)tile_x;
    col[0x01] = (uint8_t)tile_y;
    {
      /* @casm form=sub-zero */ uint8_t zero_b = 0;
      col[0x1b] = zero_b;
      col[0x1c] = zero_b;
      col[0x1d] = zero_b;
      col[0x95] = zero_b;
      col[0x96] = zero_b;
      col[0x97] = zero_b;
      *(uint16_t *)(col + 0x90) = 0;
      col[0x8d] = 0xff;
      col[0x1f] = zero_b;
      col[0x8c] = zero_b;
      col[0x8e] = zero_b;
      col[0x8f] = zero_b;
    }
    *(uint16_t *)(col + 0xc6) = 0x64;
    *(uint16_t *)(col + 0xc8) = 0;
    {
      /* @casm form=sub-zero */ uint16_t zero_w = 0;
      *(uint16_t *)(col + 0xc4) = zero_w;
      *(uint16_t *)(col + 0xc2) = zero_w;
      (/* @casm order=rtl */ crt_memset_and_labs(
          (/* @casm form=lea */ (col + 0x8a)),
          (int16_t)(*(uint16_t *)(col + 0x98) = (*(uint16_t *)(col + 0x92) = zero_w)),
          2));
    }
  }
  set_player_flag_bit(1, 1);
  set_player_flag_bit(2, 1);
  set_player_flag_bit(3, 1);
  set_player_flag_bit(4, 1);
  set_player_flag_bit(6, 1);
  set_player_flag_bit(7, 1);
  set_player_flag_bit(9, 1);
  set_player_flag_bit(10, 1);
  set_player_flag_bit(11, 1);
  set_player_flag_bit(12, 1);
  (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)ovl03_current_turn_colony + 0x84, 0, 6));
  set_game_flag_bit(35, 1);
  set_game_flag_bit(9, 1);
  init_colony_state_full();
  (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)ovl03_current_turn_colony + 0x9a, 0, 32));
  (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)ovl03_current_turn_colony + 0x70, -1, 20));
  if (founder_rank < 0) goto after_founder;
  {
    int16_t found_slot = find_colony_by_player_rank(founder_rank);
    if (/* @casm form=or */ found_slot < 0) goto no_founder_slot;
    (/* @casm order=rtl form=shared-call */ assign_colonist_to_slot(found_slot, 0));
    /* @casm pad=nop */ goto after_founder;
  }
no_founder_slot:
  {
    /* @casm loc=bx */ int16_t col_off = new_colony * COLONY_STRIDE;
    ovl03_colony_population_by_offset[col_off] = 1;
  }
  assign_colonist_to_slot(0, 0);
  (/* @casm order=rtl form=shared-call */ set_player_field_40(0, 28));
after_founder:
  update_colony_tile_owners();
  init_colony_state_full();
  viewer = 0;
viewer_loop:
  {
    /* @casm loc=bx */ int16_t v_idx = viewer;
    /* @casm loc=bx */ uint8_t *vp = (uint8_t *)ovl03_current_turn_colony + v_idx;
    vp[0xba] = 1;
    vp[0xbe] = 0;
  }
  if (viewer >= 4) goto mark_visible;
  {
    uint16_t vis_bits = (uint8_t)screen_read_d(tile_x, tile_y);
    /* @casm loc=cl */ uint8_t shift_amt = (uint8_t)viewer;
    /* @casm loc=dx */ uint16_t bit_mask = 16;
    bit_mask <<= shift_amt;
    if ((bit_mask & vis_bits) == 0) goto next_viewer;
  }
mark_visible:
  {
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    /* @casm loc=si */ int16_t v = viewer;
    col[v + 0xba] = 1;
  }
next_viewer:
  /* @casm form=inc */ ++viewer;
  if (viewer < 4) goto viewer_loop;
  if (/* @casm form=or */ find_best_adjacent_terrain(tile_x, tile_y) == 0) goto set_initial_building;
  {
    uint8_t nib = screen_read_c_nibble(best_adjacent_x, best_adjacent_y);
    /* @casm form=dec */ --nib;
    if (/* @casm flags=reuse */ nib != 0) goto set_initial_building;
  }
  {
    /* @casm loc=bx */ int16_t col_off = new_colony * COLONY_STRIDE;
    ovl03_colony_bonus_flags_by_offset[col_off] |= COLONY_COASTAL;
  }
set_initial_building:
  {
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    col[0x94] = 15;
    if ((col[0x1c] & 64) != 0) {
      col[0x94] = 6;
    }
  }
  viewer = 0;
reveal_loop:
  if (/* @casm form=or */ get_nation_bit_flag(viewer, 6) != 0) {
    set_colony_visibility_area(ovl03_current_colony_index, viewer);
  }
  /* @casm form=inc */ ++viewer;
  if (viewer < 4) goto reveal_loop;
done:
  return new_colony;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Remove the colony and adjust unit and trade route references. */
/* @casm-func addr=0x1E64 seg=0x0000 size=274 label=ovl_03_thunk_1254 cc=far-caller save-regs=di,si locals="int16_t route_stop, int16_t index, int16_t removed_colony, int16_t unused_08" */
void ovl03_remove_colony_and_reindex(int16_t colony) {
    int16_t route_stop;
  int16_t index;
  int16_t removed_colony;
  int16_t unused_08;
  {
    /* @casm loc=bx */ int16_t rec = colony * COLONY_STRIDE;
    uint16_t nation_ax = (uint8_t)ds_colony_nation_get(rec);
    /* @casm loc=si */ uint16_t nation = nation_ax;
    /* @casm form=dec */ --ovl03_nation_colony_counts[nation];
    (/* @casm order=rtl */ set_map_layer_bit(
        (uint16_t)ovl03_colony_x_by_offset[rec],
        (uint16_t)ovl03_colony_y_by_offset[rec],
        2, 0));
  }
  index = colony;
  /* @casm pad=nop */ goto shift_check;
shift_loop:
  {
    /* @casm loc=bx */ int16_t rec = index * COLONY_STRIDE;
    /* @casm loc=di form=lea */ uint8_t *dst = &ovl03_colony_x_by_offset[rec];
    /* @casm loc=si form=lea */ uint8_t *src = &ovl03_colony_next_x_by_offset[rec];
    uint16_t cur_ds = dos_get_ds();
    dos_set_es(cur_ds);
    /* @casm form=no-cld seg=reuse */ casm_memcpy_words((uint16_t *)dst, (uint16_t *)src, 0x65);
  }
  /* @casm form=inc */ ++index;
shift_check:
  {
    int16_t lim = colony_count;
    /* @casm form=dec */ --lim;
    if (lim > index) goto shift_loop;
  }
  /* @casm form=dec */ --colony_count;
  index = 0;
  /* @casm loc=bx init=uninit */ uint16_t stop_off;
  /* @casm init=uninit */ int16_t cmp_colony;
  /* @casm pad=nop */ goto route_check;
adjust_stop:
  if ((int16_t)dos_es_load16(stop_off) > cmp_colony) {
    dos_es_store16(stop_off, (uint16_t)(/* @casm form=dec */ (dos_es_load16(stop_off) - 1)));
  }
next_stop:
  /* @casm form=dec */ --route_stop;
stop_check:
  if (route_stop < 0) goto next_route;
  (/* @casm order=rtl */ ovl_18_thunk_1A4A__far_191F_0A4A(route_stop));
  stop_off = ovl03_route_selected_colony_off;
  dos_set_es(ovl03_route_selected_colony_seg);
  if (dos_es_load16(stop_off) == 0x3e7) goto next_stop;
  cmp_colony = colony;
  if ((int16_t)dos_es_load16(stop_off) != cmp_colony) goto adjust_stop;
  (/* @casm order=rtl */ ovl_18_thunk_1A3C__far_191F_0A3C(route_stop));
  goto next_stop;
next_route:
  /* @casm form=inc */ ++index;
route_check:
  {
    int16_t idx = index;
    if ((int16_t)trade_route_count <= idx) goto reindex_units;
    (/* @casm order=rtl */ ovl_18_thunk_12CE__far_191F_02CE(idx));
  }
  {
    uint8_t __far *r = (uint8_t __far *)ovl03_route_record_offset;
    int16_t last_stop = (uint8_t)r[33];
    /* @casm form=dec */ --last_stop;
    route_stop = last_stop;
  }
  /* @casm pad=nop */ goto stop_check;
reindex_units:
  removed_colony = colony;
  {
    int16_t last_u = unit_count;
    /* @casm form=dec */ --last_u;
    colony = last_u;
  }
  /* @casm pad=nop */ goto unit_check;
check_decrement_home:
  {
    uint8_t rem = (uint8_t)removed_colony;
    /* @casm loc=bx */ int16_t rec = colony * UNIT_STRIDE;
    if ((int8_t)ovl03_unit_home_colony_by_offset[rec] > (int8_t)rem) {
      /* @casm form=dec */ --ovl03_unit_home_colony_by_offset[rec];
    }
  }
next_unit:
  /* @casm form=dec */ --colony;
unit_check:
  if (colony < 0) goto done;
  {
    /* @casm loc=bx */ int16_t rec = colony * UNIT_STRIDE;
    if ((uint8_t)(unit_field_1[rec] & NATION_INDEX_MASK) >= 4) goto next_unit;
    uint8_t rem = (uint8_t)removed_colony;
    if (/* @casm form=dir-rm */ ovl03_unit_home_colony_by_offset[rec] != rem) goto check_decrement_home;
    ovl03_unit_home_colony_by_offset[rec] = 0xff;
    goto next_unit;
  }
done:
  return;
}
/* @casm-thunk target=0x191f:0x254 label=remove_colony_thunk */
/* @casm-thunk target=0x191f:0x97a label=complete_build_thunk */
/* @casm-thunk target=0x191f:0x988 label=mark_depletion_thunk */
/* @casm-thunk target=0x191f:0x9c0 label=can_export_thunk */
/* @casm-thunk target=0x191f:0x9ce label=coastal_defense_thunk */
/* @casm-thunk target=0x191f:0x9dc label=show_notice_thunk */

/* Check whether a native convert remains with its nation. */
/* @casm-func addr=0x1F94 seg=0x0000 size=236 label=ovl_03_thunk_1A58 cc=far-caller save-regs=si locals="int16_t tile_x, int16_t tile_y, int16_t survives, int16_t nation" */
int16_t ovl03_check_convert_survival(int16_t unit) {
    int16_t tile_x;
  int16_t tile_y;
  int16_t survives;
  int16_t nation;
  int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=si */ int16_t saved_offset;
  /* @casm loc=cx */ int16_t y;
  survives = 1;
  record_offset = unit * UNIT_STRIDE;
  value = ds_unit_x_get(record_offset);
  tile_x = value;
  y = ds_unit_y_get(record_offset);
  tile_y = y;
  value = check_bounds_2d(value, y);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  record_offset = unit * UNIT_STRIDE;
  /* @casm branch=near */ if (colony_owner_index[record_offset] != 0) goto done;
  /* @casm branch=near */ if (unit_field_15[record_offset] != 27) goto done;
  saved_offset = record_offset;
  value = (/* @casm order=rtl stage=after-push */ get_tribe_at_tile(tile_x, tile_y));
  /* @casm branch=near */ if (/* @casm form=or */ value >= 0) goto done;
  value = get_unit_type_capability(unit, 2);
  if (value >= 2) goto done;
  /* @casm form=inc */ ++ovl03_unit_convert_age_by_offset[saved_offset];
  if (ovl03_unit_convert_age_by_offset[saved_offset] <= 8) goto done;
  {
    uint8_t owner = unit_field_1[saved_offset];
    value = owner & NATION_INDEX_MASK;
  }
  nation = value;
  if (value >= 4) goto remove_convert;
  record_offset = value * PLAYER_STRIDE;
  if (ds_player_control_get(record_offset) != 0) goto remove_convert;
  call_draw_self_rect(tile_x, tile_y);
remove_convert:
  delete_unit_from_array(unit);
  survives = 0;
  if (nation >= EUROPEAN_NATION_COUNT) goto done;
  record_offset = nation * PLAYER_STRIDE;
  if (ds_player_control_get(record_offset) != 0) goto done;
  ovl_21_thunk_09BA(tile_x, tile_y, 1, 1, 1);
  ovl_23_thunk_0652(0xee2, 4);
done:
  return survives;
}
/* @casm-pad bytes=2 byte=0x90 */

/* Run colony turns, ship refits and the royal event for the active nation. */
/* @casm-func addr=0x2082 seg=0x0000 size=847 label=ovl_03_thunk_0644 cc=far-caller save-regs=di,si locals="int16_t choice, int16_t unused_04, int16_t unit_index, int16_t nation, int16_t colony" */
void ovl03_process_active_nation_colonies_and_refits(void) {
    int16_t choice;
  int16_t unused_04;
  int16_t unit_index;
  int16_t nation;
  int16_t colony;
  int16_t value;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=si */ int16_t saved_offset;
  /* @casm loc=di */ int16_t saved_high;
  /* @casm loc=dx */ int16_t other_value;
  value = ovl03_active_nation;
  nation = value;
  record_offset = value;
  value = ovl03_nation_palette[record_offset];
  draw_fill_offscreen(value);
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    ovl03_refit_notice = zero;
  }
  ovl03_refit_event = -1;
  value = unit_count;
  /* @casm form=dec */ --value;
  unit_index = value;
  /* @casm branch=short pad=nop */ goto test_unit;
check_refit:
  record_offset = unit_index * UNIT_STRIDE;
  if ((ovl03_unit_flags_by_offset[record_offset] & 128) == 0) goto next_unit;
  if (colony_owner_index[record_offset] != 11) goto update_refit;
next_unit:
  /* @casm form=dec */ --unit_index;
test_unit:
  /* @casm branch=near */ if (unit_index < 0) goto process_nation;
  record_offset = unit_index * UNIT_STRIDE;
  {
    uint8_t owner = unit_field_1[record_offset];
    owner &= 15;
    if (owner != (uint8_t)nation) goto next_unit;
  }
  value = unit_index;
  calc_unit_explore_and_reveal(value);
  value = ovl03_convert_survival_veneer(unit_index);
  if (/* @casm form=or */ value == 0) goto next_unit;
  record_offset = unit_index * UNIT_STRIDE;
  if (colony_owner_index[record_offset] < UNIT_TYPE_SHIP_MIN) goto next_unit;
  if (colony_owner_index[record_offset] <= UNIT_TYPE_SHIP_MAX) goto check_refit;
  /* @casm branch=short pad=nop */ goto next_unit;
update_refit:
  record_offset = unit_index * UNIT_STRIDE;
  /* @casm form=inc */ ++ovl03_unit_convert_age_by_offset[record_offset];
  saved_offset = record_offset;
  value = (/* @casm order=rtl stage=after-push */ check_bounds_2d((uint16_t)ds_unit_x_get(record_offset), (uint16_t)ds_unit_y_get(record_offset)));
  if (/* @casm form=or */ value != 0) {
    /* @casm form=inc */ ++ovl03_unit_convert_age_by_offset[saved_offset];
  }
  record_offset = unit_index * UNIT_STRIDE;
  {
    uint8_t age = ovl03_unit_convert_age_by_offset[record_offset];
    /* @casm loc=cx form=lea */ uint8_t *type_ptr = colony_owner_index + record_offset;
    /* @casm loc=si */ uint8_t *saved_type = type_ptr;
    /* @casm loc=bl */ uint8_t type_byte;
    other_value = record_offset;
    type_byte = *saved_type;
    value = (/* @casm form=sub-zero */ (uint16_t)age);
    record_offset = (/* @casm form=sub-zero */ (uint16_t)type_byte);
    saved_high = record_offset;
    record_offset <<= 1;
    record_offset += saved_high;
    record_offset <<= 1;
    record_offset += saved_high;
    record_offset <<= 1;
    saved_high = value;
    {
      uint8_t limit = ovl03_unit_type_refit_limit[record_offset];
      value = (uint16_t)limit - saved_high;
    }
    /* @casm branch=near */ if (/* @casm form=or */ value > 0) goto next_unit;
    record_offset = other_value;
    ovl03_unit_flags_by_offset[record_offset] &= 127;
    /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto next_unit;
    saved_high = nation * PLAYER_STRIDE;
    /* @casm branch=near */ if (ds_player_control_get(saved_high) != 0) goto next_unit;
    record_offset = *saved_type;
    value = record_offset;
  }
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  saved_offset = other_value;
  (/* @casm order=rtl stage=after-push */ draw_related_18628(0, *(uint16_t *)((uint8_t *)ovl03_unit_type_name_index + record_offset)));
  value = (/* @casm order=rtl */ check_bounds_2d((uint16_t)ds_unit_x_get(saved_offset), (uint16_t)ds_unit_y_get(saved_offset)));
  if (/* @casm form=or */ value == 0) goto off_map;
  value = (/* @casm order=rtl */ find_colony_at_coords_validated((uint16_t)ds_unit_x_get(saved_offset), (uint16_t)ds_unit_y_get(saved_offset)));
  colony = value;
  if (/* @casm form=or */ value < 0) goto announce_refit;
  value = value * COLONY_STRIDE;
  {
    uint8_t *name = ovl03_colony_name_by_offset + value;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)name);
  }
  /* @casm branch=short pad=nop */ goto announce_refit;
off_map:
  record_offset = nation;
  record_offset <<= 1;
  (/* @casm order=rtl */ draw_related_18628(1, *(uint16_t *)((uint8_t *)ovl03_nation_name_index + record_offset)));
announce_refit:
  decode_sound_flags(84);
  advance_turn_inner_18842(ovl03_key_refit, 0);
  record_offset = unit_index * UNIT_STRIDE;
  value = (/* @casm order=rtl */ check_bounds_2d((uint16_t)ds_unit_x_get(record_offset), (uint16_t)ds_unit_y_get(record_offset)));
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_unit;
  ovl03_refit_notice = 1;
  /* @casm branch=near */ goto next_unit;
process_nation:
  ovl_08_thunk_1A9E__far_191F_0A9E(nation);
  ovl_04_thunk_1A90__far_191F_0A90(nation);
  ovl_08_thunk_1A82__far_191F_0A82();
  if (ovl03_refit_notice != 0) {
    advance_turn_inner_187EA(nation, ovl03_refit_event);
  }
  {
    /* @casm loc=bx */ struct Ovl03NationTurnFields *turn_nation = ovl03_turn_nation;
    turn_nation->liberty_bells_last_turn = 0;
  }
  value = colony_count;
  /* @casm form=dec */ --value;
  colony = value;
  /* @casm branch=short pad=nop */ goto test_colony;
check_colony:
  {
    uint8_t nation_byte = (uint8_t)nation;
    record_offset = colony * COLONY_STRIDE;
    if (/* @casm form=dir-rm */ ds_colony_nation_get(record_offset) != nation_byte) goto next_colony;
  }
  ovl_03_thunk_1950__far_191F_0950(colony);
next_colony:
  /* @casm form=dec */ --colony;
test_colony:
  if (colony >= 0) goto check_colony;
  ovl_08_thunk_1A74__far_191F_0A74(nation);
  ovl_06_thunk_1A66__far_191F_0A66(nation);
  if (ovl03_king_event_flag != 0) goto check_event;
  /* @casm branch=near */ if (ovl03_king_event_count <= 3) goto done;
check_event:
  record_offset = nation * NATION_UNIT_CENSUS_STRIDE;
  /* @casm branch=near */ if (ovl03_king_event_limit_by_offset[record_offset] != 0) goto done;
  /* @casm branch=near */ if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) != 0) goto done;
  /* @casm branch=near */ if ((ovl03_game_event_flags & 7) != 0) goto done;
  if (nation >= EUROPEAN_NATION_COUNT) goto automatic_choice;
  record_offset = nation * PLAYER_STRIDE;
  if (ds_player_control_get(record_offset) != 0) goto automatic_choice;
  value = record_offset;
  record_offset = (uint8_t)difficulty;
  record_offset <<= 1;
  saved_offset = value;
  (/* @casm order=rtl stage=after-push */ draw_related_18628(0, *(uint16_t *)((uint8_t *)ovl03_difficulty_name_index + record_offset)));
  {
    /* @casm loc=si */ uint8_t *name = ovl03_nation_name_by_offset + saved_offset;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)name);
  }
  value = get_type_value_b_cached(nation);
  draw_related_18628(2, value);
  request_music_track(62);
  value = (/* @casm form=lea */ runtime_thunk_far_call(ovl03_key_kingfrigate));
  choice = value;
  goto test_choice;
automatic_choice:
  choice = 1;
test_choice:
  if (choice != 1) goto done;
  value = nation;
  value -= 24;
  value = create_unit(17, nation, value, value);
  unit_index = value;
  if (/* @casm form=or */ value < 0) goto done;
  record_offset = value * UNIT_STRIDE;
  ovl03_unit_order_by_offset[record_offset] = 0;
  {
    /* @casm loc=si */ struct Ovl03NationTurnFields *turn_nation = ovl03_turn_nation;
    uint8_t arrival_x = turn_nation->arrival_x;
    /* @casm loc=cl */ uint8_t arrival_y;
    /* @casm loc=cx */ uint16_t arrival_y_word;
    ovl03_unit_goto_x_by_offset[record_offset] = arrival_x;
    arrival_y = turn_nation->arrival_y;
    ovl03_unit_goto_y_by_offset[record_offset] = arrival_y;
    arrival_y_word = (uint16_t)arrival_y;
    saved_offset = record_offset;
    value = (/* @casm order=rtl stage=after-push */ ovl_08_thunk_1AEE__far_191F_0AEE(unit_index, (uint16_t)arrival_x, arrival_y_word));
  }
  ovl03_unit_convert_age_by_offset[saved_offset] = (uint8_t)value;
  ovl03_unit_flags_by_offset[saved_offset] |= 64;
  if (nation >= EUROPEAN_NATION_COUNT) goto done;
  record_offset = nation * PLAYER_STRIDE;
  if (ds_player_control_get(record_offset) != 0) goto done;
  ovl_04_thunk_1AE0__far_191F_0AE0(0xf01, 10);
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Evaluate independence, defeat and retirement, and present the endgame score. */
/* @casm-func addr=0x23D2 seg=0x0000 size=1863 label=ovl_03_thunk_061E cc=far-caller save-regs=di,si locals="int16_t other_nation, int16_t strength_threshold, int16_t relative_strength, uint8_t message[80], int16_t opposing_units, int16_t dialog_result, int16_t loss, int16_t show_score, int16_t unit_type, int16_t strength, int16_t warning, int16_t independent_colonies, int16_t human_strength, int16_t largest_colony, int16_t unit_index, int16_t nation, int16_t largest_population, int16_t opposing_strength, int16_t colony_index, int16_t unused_76, int16_t unused_78" */
void ovl03_process_endgame_state(void) {
    int16_t other_nation;
  int16_t strength_threshold;
  int16_t relative_strength;
  uint8_t message[80];
  int16_t opposing_units;
  int16_t dialog_result;
  int16_t loss;
  int16_t show_score;
  int16_t unit_type;
  int16_t strength;
  int16_t warning;
  int16_t independent_colonies;
  int16_t human_strength;
  int16_t largest_colony;
  int16_t unit_index;
  int16_t nation;
  int16_t largest_population;
  int16_t opposing_strength;
  int16_t colony_index;
  int16_t unused_76;
  int16_t unused_78;
  show_score = 1;
  if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) != 0) {
    ovl_08_thunk_1A74__far_191F_0A74(display_lookup_secondary_index);
  }
  ovl_08_thunk_1A74__far_191F_0A74(display_lookup_primary_index);
  {
    /* @casm loc=bx */ int16_t p = display_lookup_primary_index;
    ovl03_nation_colony_counts[p] = 0;
  }
  colony_index = 0;
  /* @casm init=uninit */ int16_t colony_cursor;
  goto count_primary_check;
count_primary_loop:
  {
    /* @casm loc=bx */ int16_t rec = colony_cursor * COLONY_STRIDE;
    uint8_t primary_nation = (uint8_t)display_lookup_primary_index;
    if (/* @casm form=dir-rm */ ds_colony_nation_get(rec) == primary_nation) {
      /* @casm loc=bx */ int16_t p = display_lookup_primary_index;
      /* @casm form=inc */ ++ovl03_nation_colony_counts[p];
    }
  }
  /* @casm form=inc */ ++colony_index;
count_primary_check:
  colony_cursor = colony_index;
  if ((int16_t)colony_count > colony_cursor) goto count_primary_loop;
  if ((int16_t)year < 0x640) goto check_independence_war;
  {
    /* @casm loc=bx */ int16_t p = display_lookup_primary_index;
    if (ovl03_nation_colony_counts[p] != 0) goto check_independence_war;
  }
  if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) != 0) goto check_independence_war;
  {
    /* @casm loc=bl */ uint8_t diff_b = difficulty;
    /* @casm loc=bx */ uint16_t diff = diff_b;
    (/* @casm order=rtl */ draw_related_18628(0, ovl03_difficulty_name_index[diff]));
  }
  {
    int16_t nat_off = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)(ovl03_nation_name_by_offset + nat_off));
  }
  (/* @casm order=rtl */ ovl_23_thunk_1AD4__far_191F_0AD4(ovl03_key_losenocolonies));
endgame_loss_cleanup:
  if ((ovl03_game_flags & GAME_SCORE_RECORDED) == 0) {
    advance_turn_inner_18764();
  }
  {
    /* @casm form=sub-zero */ uint16_t zero = 0;
    ovl03_endgame_active = zero;
    show_score = (int16_t)zero;
  }
  /* @casm branch=near pad=nop */ goto check_score_screen;
/* Determine whether the royal expeditionary force has been defeated. */
check_independence_war:
  /* @casm branch=near */ if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) goto check_ai_independence;
  /* @casm branch=near */ if ((ovl03_game_flags & GAME_INDEPENDENCE_WON) != 0) goto check_ai_independence;
  {
    /* @casm loc=bx */ int16_t royal_nation_index = display_lookup_secondary_index;
    if (ovl03_nation_colony_counts[royal_nation_index] != 0) {
      /* @casm branch=near */ if ((ovl03_game_flags & GAME_FORCE_KING_SURRENDER) == 0) goto check_war_loss;
    }
  }
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    opposing_units = zero;
    unit_index = zero;
  }
  /* @casm pad=nop */ goto count_ref_check;
count_ref_loop:
  {
    /* @casm loc=bx */ int16_t unit_offset = unit_index * UNIT_STRIDE;
    if ((uint8_t)(unit_field_1[unit_offset] & NATION_INDEX_MASK) != ovl03_king_nation_byte) goto count_ref_next;
    /* @casm loc=bx */ int16_t unit_type_offset = unit_index * UNIT_STRIDE;
    uint16_t candidate_unit_type = colony_owner_index[unit_type_offset];
    unit_type = (int16_t)candidate_unit_type;
    if (candidate_unit_type != 6 && candidate_unit_type != 8 && candidate_unit_type != 11) goto count_ref_next;
    /* @casm form=inc */ ++opposing_units;
  }
count_ref_next:
  /* @casm form=inc */ ++unit_index;
count_ref_check:
  {
    int16_t total_units = unit_count;
    if (unit_index < total_units) goto count_ref_loop;
  }
  {
    uint16_t f = (/* @casm form=imm16 */ (uint16_t)ovl03_game_flags & GAME_FOREIGN_INTERVENTION);
    int16_t limit = (-(int16_t)(/* @casm form=imm16 */ f < 1) & (int16_t)0xfff9) + 8;
    if (limit <= opposing_units && (ovl03_game_flags & GAME_FORCE_KING_SURRENDER) == 0) goto check_war_loss;
  }
  {
    int16_t c1 = (int16_t)(ovl03_independence_stat_c >= 1);
    /* @casm loc=cx */ int16_t c2 = (int16_t)(ovl03_independence_stat_b >= 1);
    int16_t total = c1 + c2 + (int16_t)ovl03_independence_stat_a;
    if (total >= 4 && (ovl03_game_flags & GAME_FORCE_KING_SURRENDER) == 0) goto check_war_loss;
  }
  {
    int16_t nat_off = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(0, (uint8_t __far *)(ovl03_nation_name_by_offset + nat_off));
  }
  {
    int16_t nat_off = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)(ovl03_nation_country_name_by_offset + nat_off));
  }
  set_music_track_with_notify(3);
  (/* @casm form=lea */ runtime_thunk_far_call(ovl03_key_winning));
  ovl_26_thunk_1ABA__far_191F_0ABA(1, 2, ovl03_key_kinglose);
  ovl03_game_flags |= GAME_INDEPENDENCE_WON;
  ovl03_independence_pending = 1;
  /* @casm branch=near */ goto check_score_screen;
/* Assess whether the colony can continue the war. */
check_war_loss:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    independent_colonies = zero;
    colony_index = zero;
  }
  goto count_port_check;
count_port_loop:
  {
    select_colony(colony_cursor);
    uint8_t primary_nation = (uint8_t)display_lookup_primary_index;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    if ((/* @casm form=dir-rm */ (col[26] == primary_nation)) && (col[28] & COLONY_COASTAL) != 0) {
      /* @casm form=inc */ ++independent_colonies;
    }
  }
  /* @casm form=inc */ ++colony_index;
count_port_check:
  colony_cursor = colony_index;
  if ((int16_t)colony_count > colony_cursor) goto count_port_loop;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    loss = zero;
    warning = zero;
    if (independent_colonies < 3) warning = 1;
    if (independent_colonies == zero) loss = 1;
  }
  {
    /* @casm loc=bx */ int16_t royal_nation_index = display_lookup_secondary_index;
    int16_t s;
    if (ovl03_other_strength[royal_nation_index] != 0) {
      s = (uint8_t)ovl03_other_strength[royal_nation_index];
    } else {
      s = (uint8_t)ovl03_other_strength[royal_nation_index];
      s = ~s;
      /* @casm form=inc */ ++s;
    }
    /* @casm form=inc */ ++s;
    opposing_strength = s;
  }
  {
    /* @casm loc=bx */ int16_t player_nation_index = display_lookup_primary_index;
    int16_t s;
    if (ovl03_other_strength[player_nation_index] != 0) {
      s = (uint8_t)ovl03_other_strength[player_nation_index];
    } else {
      s = (uint8_t)ovl03_other_strength[player_nation_index];
      s = ~s;
      /* @casm form=inc */ ++s;
    }
    /* @casm form=inc */ ++s;
    human_strength = s;
    /* @casm loc=cx */ int16_t denom = s + opposing_strength;
    int16_t num = opposing_strength * 0x64;
    int16_t pct = num / denom;
    relative_strength = pct;
    if (pct >= 80) warning = 3;
    if (pct >= 90) loss = 3;
    if (ovl03_nation_colony_counts[player_nation_index] < 3) warning = 2;
    if (ovl03_nation_colony_counts[player_nation_index] == 0) loss = 2;
    if (loss == 0) goto check_war_warning;
    {
      int16_t nat_off = player_nation_index * PLAYER_STRIDE;
      draw_display_viewport_inner_18606(0, (uint8_t __far *)(ovl03_nation_country_name_by_offset + nat_off));
    }
  }
  {
    int16_t nat_off = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)(ovl03_nation_name_by_offset + nat_off));
  }
  ovl_23_thunk_1AC8__far_191F_0AC8(2, 0, ovl03_independence_year);
  crt_strcpy(message, ovl03_key_losing0);
  {
    uint8_t l = (uint8_t)loss;
    message[6] += l;
  }
  (/* @casm form=lea */ runtime_thunk_far_call(message));
  {
    /* @casm loc=bx */ int16_t player_nation_index = display_lookup_primary_index;
    (/* @casm order=rtl */ draw_related_18628(0, ovl03_king_palette_index[player_nation_index]));
  }
  ovl_26_thunk_1ABA__far_191F_0ABA(2, 1, ovl03_key_kingwin);
  ovl_27_thunk_1AAC__far_191F_0AAC();
  /* @casm branch=near */ goto endgame_loss_cleanup;
check_war_warning:
  if (warning == 0) goto check_ai_independence;
  crt_strcpy(message, ovl03_key_warn0);
  {
    uint8_t w = (uint8_t)warning;
    message[4] += w;
  }
  {
    int16_t nat_off = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(0, (uint8_t __far *)(ovl03_nation_country_name_by_offset + nat_off));
  }
  advance_turn_inner_18B9E(0, (int32_t)independent_colonies);
  {
    /* @casm loc=bx */ int16_t player_nation_index = display_lookup_primary_index;
    uint16_t cnt = ovl03_nation_colony_counts[player_nation_index];
    advance_turn_inner_18B9E(1, (int32_t)cnt);
  }
  advance_turn_inner_18B9E(2, (int32_t)relative_strength);
  advance_turn_inner_18842(message, 1);
/* Evaluate the other European nations' independence progress. */
check_ai_independence:
  /* @casm branch=near */ if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) != 0) goto check_retirement;
  nation = 0;
  /* @casm loc=cx init=uninit */ int16_t strength_target;
  /* @casm branch=near */ goto ai_nation_check;
ai_peace_next:
  /* @casm form=inc */ ++other_nation;
ai_peace_check:
  /* @casm branch=near */ if (other_nation >= EUROPEAN_NATION_COUNT) goto ai_nation_next;
  {
    int16_t o = other_nation;
    if (nation == o) goto ai_peace_next;
    colony_flag_or_set(nation, o, 64);
    colony_flag_and_clear(nation, other_nation, 0xbb);
  }
  /* @casm pad=nop */ goto ai_peace_next;
ai_strength_notice:
  /* @casm branch=near */ if ((int16_t)(strength_target - 20) > strength) goto ai_check_less;
  {
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    if ((int16_t)(uint8_t)tn[26] >= strength) goto ai_check_less;
  }
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, nation);
  advance_turn_inner_18B9E(0, (int32_t)strength);
  {
    /* @casm loc=bx */ int16_t n = nation;
    uint16_t ns = ovl03_nation_strength[n];
    advance_turn_inner_18B9E(1, (int32_t)ns);
  }
  advance_turn_inner_18B9E(2, (int32_t)strength_threshold);
  {
    int16_t pal = (/* @casm order=rtl */ get_type_value_b_cached(nation));
    draw_related_18628(1, pal);
  }
  advance_turn_inner_18842(ovl03_key_othermight, 2);
  {
    uint8_t st_b = (uint8_t)strength;
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    tn[26] = st_b;
  }
ai_check_less:
  {
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    if ((int16_t)((uint8_t)tn[26] - 5) <= strength) goto ai_nation_next;
  }
  ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, nation);
  advance_turn_inner_18B9E(0, (int32_t)strength);
  {
    /* @casm loc=bx */ int16_t n = nation;
    uint16_t ns = ovl03_nation_strength[n];
    advance_turn_inner_18B9E(1, (int32_t)ns);
  }
  advance_turn_inner_18B9E(2, (int32_t)strength_threshold);
  {
    int16_t pal = (/* @casm order=rtl */ get_type_value_b_cached(nation));
    draw_related_18628(1, pal);
  }
  advance_turn_inner_18842(ovl03_key_otherless, 2);
  {
    uint8_t st_b = (uint8_t)strength;
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    tn[26] = st_b;
  }
ai_nation_next:
  /* @casm form=inc */ ++nation;
ai_nation_check:
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto check_retirement;
  if (/* @casm flags=reuse */ nation >= EUROPEAN_NATION_COUNT) goto ai_nation_turn;
  {
    /* @casm loc=bx */ int16_t noff = nation * PLAYER_STRIDE;
    if (ds_player_control_get(noff) == 0) goto ai_nation_next;
  }
ai_nation_turn:
  turn_overlay_nation_turn_handler(nation);
  {
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    if ((tn[0] & 4) != 0) goto ai_nation_next;
    uint8_t sf = tn[0x19];
    /* @casm loc=bx */ int16_t n = nation;
    uint16_t prod = (uint16_t)sf * (uint16_t)ovl03_nation_strength[n];
    /* @casm loc=cx */ int16_t hundred = 0x64;
    int16_t val = (int16_t)prod / hundred;
    if (val > hundred) val = hundred;
    strength = val;
    {
      strength_target = (uint8_t)difficulty;
      strength_target -= 8;
      strength_target = -strength_target;
      {
        /* @casm loc=dx */ int16_t d = strength_target;
        strength_target <<= 2;
        strength_target += d;
        strength_target <<= 1;
        strength_threshold = strength_target;
        /* @casm branch=near */ if (val < strength_target) goto ai_strength_notice;
      }
    }
    ovl_23_thunk_1AC8__far_191F_0AC8(0, 0, n);
  }
  {
    int16_t noff = nation * PLAYER_STRIDE;
    /* @casm loc=cx */ int16_t noff_cx = noff;
    uint8_t *country = ovl03_nation_country_name_by_offset + noff;
    /* @casm loc=si */ uint8_t *saved_country = country;
    /* @casm loc=di */ int16_t saved_noff = noff_cx;
    (/* @casm order=rtl stage=after-push */ draw_display_viewport_inner_18606(1, (uint8_t __far *)country));
    {
      /* @casm loc=di */ uint8_t *nat_name = ovl03_nation_name_by_offset + saved_noff;
      draw_display_viewport_inner_18606(2, (uint8_t __far *)nat_name);
    }
    draw_display_viewport_inner_18612(ovl03_key_names, ovl03_key_independent, nation);
    crt_strcpy(saved_country, ovl03_independence_country_name);
  }
  draw_display_viewport_inner_18606(3, (uint8_t __far *)ovl03_independence_country_name);
  (/* @casm form=lea */ runtime_thunk_far_call(ovl03_key_othergranted));
  {
    /* @casm loc=bx */ uint8_t *tn = (uint8_t *)ovl03_turn_nation;
    tn[0] |= 4;
  }
  other_nation = 0;
  /* @casm branch=near pad=nop */ goto ai_peace_check;
/* Apply the historical retirement deadlines. */
check_retirement:
  /* @casm branch=near */ if ((ovl03_game_flags & GAME_SCORE_RECORDED) != 0) goto check_score_screen;
  if (ovl03_season_word != 0) goto check_final_year;
  if (year == 0x6fe && (ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) goto show_soon_retiring;
  if (year != 0x730) goto check_final_year;
show_soon_retiring:
  {
    /* @casm loc=bl */ uint8_t diff_b = difficulty;
    /* @casm loc=bx */ uint16_t diff = diff_b;
    (/* @casm order=rtl */ draw_related_18628(0, ovl03_difficulty_name_index[diff]));
  }
  {
    int16_t noff = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)(ovl03_nation_name_by_offset + noff));
  }
  crt_strcpy(message, ovl03_key_soonretiring);
  if (year == 0x6fe) {
    (/* @casm order=rtl form=shared-call */ append_int_to_buf((uint8_t __far *)message, 0));
    /* @casm pad=nop */ goto after_retire_num;
  }
  (/* @casm order=rtl form=shared-call */ append_int_to_buf((uint8_t __far *)message, 1));
after_retire_num:
  advance_turn_inner_18842(message, 1);
check_final_year:
  if (year == 0x708 && (ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) goto do_retire;
  /* @casm branch=near */ if (year != 0x73a) goto check_score_screen;
do_retire:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    largest_population = zero;
    largest_colony = zero;
    colony_index = zero;
  }
  goto largest_col_check;
largest_col_loop:
  {
    select_colony(colony_cursor);
    uint8_t primary_nation = (uint8_t)display_lookup_primary_index;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)ovl03_current_turn_colony;
    if (/* @casm form=dir-rm */ col[26] == primary_nation) {
      int8_t lp = (int8_t)largest_population;
      if ((int8_t)col[31] >= lp) {
        largest_population = (int8_t)col[31];
        largest_colony = colony_index;
      }
    }
  }
  /* @casm form=inc */ ++colony_index;
largest_col_check:
  colony_cursor = colony_index;
  if ((int16_t)colony_count > colony_cursor) goto largest_col_loop;
  {
    /* @casm loc=bl */ uint8_t diff_b = difficulty;
    /* @casm loc=bx */ uint16_t diff = diff_b;
    (/* @casm order=rtl */ draw_related_18628(0, ovl03_difficulty_name_index[diff]));
  }
  {
    int16_t noff = display_lookup_primary_index * PLAYER_STRIDE;
    draw_display_viewport_inner_18606(1, (uint8_t __far *)(ovl03_nation_name_by_offset + noff));
  }
  {
    int16_t coff = largest_colony * COLONY_STRIDE;
    draw_display_viewport_inner_18606(2, (uint8_t __far *)(ovl03_colony_name_by_offset + coff));
  }
  {
    /* @casm loc=bx */ uint8_t *retire_key;
    if ((ovl03_game_flags & GAME_INDEPENDENCE_DECLARED) == 0) {
      /* @casm form=lea */ retire_key = ovl03_key_retiring;
      /* @casm pad=nop */ goto call_retire_dialog;
    }
    /* @casm form=lea */ retire_key = ovl03_key_retiring2;
call_retire_dialog:
    runtime_thunk_far_call(retire_key);
  }
  advance_turn_inner_18764();
  ovl03_endgame_active = 0;
check_score_screen:
  if (ovl03_endgame_active != 0) goto done;
  if (show_score != 0) {
    if ((ovl03_game_flags & GAME_INDEPENDENCE_WON) != 0) {
      ovl03_show_all_nations = 1;
    }
    init_display_and_redraw();
    {
      int16_t res = (/* @casm form=lea */ runtime_thunk_far_call(ovl03_key_scored));
      dialog_result = res;
      if (res == 2) {
        ovl03_endgame_active = 1;
      }
    }
  }
  ovl03_game_flags |= GAME_SCORE_RECORDED;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x191f:0xa58 label=convert_survival_thunk */
/* @casm-pad bytes=1 byte=0x00 */
