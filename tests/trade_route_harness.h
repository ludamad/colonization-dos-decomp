/* Reusable native C test harness for Sid Meier's Colonization trade routes,
 * cargo holds, ocean travel, and nation census.
 *
 * Links the REAL decompiled game modules:
 *   - src/overlays/ovl_08.c (advance_trade_route, advance_goto_order,
 *       unload_best_cargo, load_best_colony_cargo, find_ocean_exit,
 *       depart_for_europe, depart_from_europe, tick_ocean_transit,
 *       land_returning_ship, land_arrived_ships, process_ocean_travel,
 *       rebuild_nation_census)
 *   - src/overlays/ovl_18.c (select_trade_route_record, select_trade_route_stop,
 *       is_trade_colony_accessible, get/set_stop_cargo_count,
 *       get/set_stop_cargo_type, set_stop_colony, remove_trade_route_stop,
 *       remove_route_record_and_reindex_units)
 *   - src/resident/seg001.c (map bounds, terrain, tile owners, unit chain &
 *       field15 route/stop nibble accessors)
 */
#ifndef COLONIZE_TRADE_ROUTE_HARNESS_H
#define COLONIZE_TRADE_ROUTE_HARNESS_H

#include "dos_snapshot.h"

/* Unit type IDs (matches DS:0x5234 UnitTypeProps) */
#define TR_UNIT_FREE_COLONIST 0
#define TR_UNIT_SOLDIER       1
#define TR_UNIT_PIONEER       2
#define TR_UNIT_TREASURE     10
#define TR_UNIT_WAGON_TRAIN  12
#define TR_UNIT_CARAVEL      13
#define TR_UNIT_MERCHANTMAN  14
#define TR_UNIT_GALLEON      15
#define TR_UNIT_PRIVATEER    16
#define TR_UNIT_FRIGATE      17
#define TR_UNIT_MAN_O_WAR    18

#define TR_DEST_EUROPE       999 /* 0x3E7 */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
#define TR_MAX_ROUTES        64
#else
#define TR_MAX_ROUTES        12
#endif

/* Real decompiled functions from ovl_03.c (colony turn, founding, endgame) */
extern void ovl03_process_colony_turn(int16_t colony);
extern void ovl03_complete_colony_build(void);
extern int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank);
extern void ovl03_remove_colony_and_reindex(int16_t colony);
extern void ovl03_process_endgame_state(void);
extern int16_t init_colony_state_full(void);

/* Shared endgame / War of Independence state (DS:0x5382..DS:0x53E1, unified across ovl_03 & ovl_06) */
/* game_options_low / game_options_high / game_options live in g_dos_ds[0x5382..0x5383] via overlay_stubs.h */
extern uint16_t ovl03_endgame_active;    /* 1 while game active, 0 after defeat/retirement */
extern uint16_t ovl03_independence_pending; /* set to 1 on Independence Victory! */
extern int16_t display_lookup_primary_index;   /* human player nation (0..3) */
extern int16_t display_lookup_secondary_index; /* King / REF opponent index (DS:0x53D2, -1 pre-war) */
#define ovl03_king_nation_byte display_lookup_secondary_index
extern uint16_t ovl03_independence_year;
extern int16_t royal_force_counts[4];    /* DS:0x53DA: [0]=Regulars, [1]=Cavalry, [2]=Man-O-Wars, [3]=Artillery */
#define ovl03_independence_stat_a royal_force_counts[0]
#define ovl03_independence_stat_b royal_force_counts[1]
#define ovl03_independence_stat_c royal_force_counts[3]

/* Real decompiled functions from ovl_04.c (Europe market, pricing, boycotts, buy/sell) */
extern void select_europe_nation(int16_t nation_index);
extern int16_t get_europe_adjusted_commodity_price(int16_t commodity);
extern int16_t get_europe_discounted_commodity_price(int16_t commodity);
extern void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter);
extern uint16_t is_commodity_boycotted(int16_t commodity);
extern int16_t create_europe_unit(int16_t requested_type);
extern void calculate_europe_trade_value(int16_t commodity, int16_t amount);
extern int16_t europe_routine_1fa2(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount);
extern int16_t europe_routine_23c4(int16_t unit_idx, int16_t commodity, int16_t ask_amount);

/* Europe harbor purchase/recruitment helpers (using real ovl_04 catalog & create_europe_unit) */
extern int16_t ovl04_shim_purchase_unit(uint8_t nation, int16_t catalog_idx);
extern int16_t ovl04_shim_recruit_specialist(uint8_t nation, uint8_t profession_id);
extern int16_t ovl04_shim_get_price_pressure(uint8_t nation, int16_t cargo);
extern int32_t ovl04_shim_get_tax_collected(uint8_t nation);

/* Real decompiled functions from ovl_08.c & ovl_18.c */
extern int16_t unit_at_route_destination(int16_t unit_index, int16_t colony_index);
extern void advance_goto_order(int16_t unit_index);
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
extern void rebuild_nation_census(int16_t nation);

extern void select_trade_route_record(int16_t index);
extern void select_trade_route_stop(int16_t index);
extern int16_t is_trade_colony_accessible(int16_t colony, int16_t unit);
extern int16_t get_stop_cargo_count(int16_t load_column);
extern void set_stop_cargo_count(int16_t load_column, int16_t count);
extern int16_t get_stop_cargo_type(int16_t cargo_slot);
extern void set_stop_cargo_type(int16_t cargo_slot, int16_t cargo);
extern void set_stop_colony(int16_t colony);
extern void remove_trade_route_stop(int16_t index);
extern void remove_route_record_and_reindex_units(int16_t removed);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_TRADE_ROUTES_EXTENDED)
extern void ovl18_reset_ext_routes(void);
extern int16_t ovl18_get_stop_cargo_ext(int16_t load_column, int16_t index);
extern void ovl18_set_stop_cargo_ext(int16_t load_column, int16_t index, int16_t cargo);
extern uint16_t ovl18_get_stop_cargo_mask(int16_t load_column);
extern void ovl18_set_stop_cargo_mask(int16_t load_column, uint16_t mask);
extern int16_t ovl18_suggest_trade_route(int16_t transport_hint);
extern int16_t ovl18_suggest_into_current_route(void);
#endif

/* Cargo hold helpers (faithful seg002.c implementations) */
extern int16_t calc_colony_slot_score(int16_t unit_idx, int16_t cargo_type, int16_t *out_space);

/* Spy counters & controllable test knobs */
typedef struct TradeRouteSpies {
  int colony_unloads;
  int colony_loads;
  int europe_sells;
  int europe_buys;
  int loop_warnings;
  int warehouse_prompts;
  int goto_moves;
  int europe_departures;
  int message_boxes;
  int last_message_box_id;
  int last_status_mode;
  /* Test-controlled behavior knobs */
  int warehouse_prompt_response; /* 2 = confirm unload, 0/1 = cancel */
  int boycott_override_response; /* 1 = allow override, 0 = deny */
  int force_goto_dir;            /* -2 = automatic pathfinder, 0..8 = forced dir */
  int force_random_roll;         /* <0 = deterministic default, >=0 = forced value */
} TradeRouteSpies;

extern TradeRouteSpies tr_spies;

/* Lifecycle: resets all state from snapshot (real MEMDUMP.BIN or synthetic) */
int tr_init_from_snapshot(const char *dump_path);
void tr_reset(void);
void tr_reset_spies(void);

/* World & economy fixture builders */
void tr_set_active_nation(uint8_t nation);
void tr_set_player_control(uint8_t nation, uint8_t control);
int16_t tr_add_colony(const char *name, uint8_t nation, uint8_t x, uint8_t y,
                      uint8_t region, int coastal);
void tr_set_colony_stock(int16_t colony_idx, int16_t cargo, int16_t amount);
int16_t tr_get_colony_stock(int16_t colony_idx, int16_t cargo);
void tr_set_colony_warehouse_tier(int16_t colony_idx, uint8_t tier);
void tr_set_cargo_price(uint8_t nation, int16_t cargo, uint8_t price);
void tr_set_boycott(uint8_t nation, int16_t cargo, int boycotted);
void tr_select_europe_nation(uint8_t nation);
void tr_set_nation_treasury(uint8_t nation, int32_t gold);
int32_t tr_get_nation_treasury(uint8_t nation);
void tr_set_nation_tax_rate(uint8_t nation, uint8_t tax_pct);

/* Unit & cargo builders */
int16_t tr_spawn_unit(uint8_t type, uint8_t nation, uint8_t x, uint8_t y);
void tr_give_unit_cargo(int16_t unit_idx, int16_t cargo, int16_t amount);
int16_t tr_unit_cargo_total(int16_t unit_idx, int16_t cargo);
int16_t tr_unit_total_all_cargo(int16_t unit_idx);

/* Trade route builders (uses real ovl_18.c mutators!) */
int16_t tr_create_route(const char *name, uint8_t transport_type);
int16_t tr_add_stop(int16_t route_idx, int16_t colony_dest,
                    const int16_t *unloads, int n_unloads,
                    const int16_t *loads, int n_loads);
void tr_assign_unit_route(int16_t unit_idx, int16_t route_idx, int16_t stop_idx);
int16_t tr_get_route_count(void);
int16_t tr_get_route_stop_count(int16_t route_idx);
int16_t tr_get_route_stop_dest(int16_t route_idx, int16_t stop_idx);

/* Execution helpers */
int tr_run_unit_until_stop_changes(int16_t unit_idx, int max_steps);

/* Census inspection accessors */
uint8_t tr_census_owned_units(uint8_t nation);
uint8_t tr_census_owned_colonies(uint8_t nation);
uint8_t tr_census_ship_count(uint8_t nation);
uint8_t tr_census_ship_capacity(uint8_t nation);

#endif /* COLONIZE_TRADE_ROUTE_HARNESS_H */
