/* Readable standalone C99 source for overlay 14 (AI colony turn planning,
 * construction selection, and unit dispatch).
 * Original module payload: 10,896 bytes at file offset 0x53820.
 * Keep thunk labels and module-relative offsets stable. Retained CASM hints
 * and non-structured branches reproduce Borland's original 8086 encodings. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern int16_t try_dispatch_colony_unit(void);
extern int16_t choose_colony_construction(int16_t building_code);
extern int16_t needs_production_workers(int16_t production_group);
extern uint8_t encode_colony_order(uint16_t order_code);
extern void select_colony_import(int16_t cargo_type, int16_t enabled);
extern void plan_ai_colony_turn(int16_t colony_index_arg);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"
#ifdef __CASM__
/* @casm-stub addr=0x2A6E seg=0x0000 cc=far-caller reg-args=ax */
extern int16_t choose_colony_construction_veneer(int16_t building_code);
#else
#define choose_colony_construction_veneer choose_colony_construction
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2A73 seg=0x0000 cc=far-caller */
extern int16_t needs_production_workers_veneer(int16_t production_group);
#else
#define needs_production_workers_veneer needs_production_workers
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2A78 seg=0x0000 cc=far-caller */
extern uint8_t encode_colony_order_veneer(uint16_t order_code);
#else
#define encode_colony_order_veneer encode_colony_order
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2A7D seg=0x0000 cc=far-caller */
extern int16_t try_dispatch_colony_unit_veneer(void);
#else
#define try_dispatch_colony_unit_veneer try_dispatch_colony_unit
#endif
#ifdef __CASM__
/* @casm-stub addr=0x2A82 seg=0x0000 cc=far-caller */
extern void select_colony_import_veneer(int16_t cargo_type, int16_t enabled);
#else
#define select_colony_import_veneer select_colony_import
#endif

/* This call site consumes AX; the shared overlay stub declares the same entry void. */
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0D84 cc=far-caller */
extern int16_t trade_overlay_update_tile_display_with_result(int16_t x, int16_t y, int16_t flags, int16_t colony);
#else
#define trade_overlay_update_tile_display_with_result assign_related
#endif
/* @casm-stub addr=0x181F:0x0754 cc=far-caller */
extern int16_t ov14_screen_read_b_word(int16_t x, int16_t y);

/* Shared data views; byte-stride aliases retain the original DS addressing modes. */
#ifdef __CASM__
/* @casm-mem addr=0x1DD2 */
extern uint16_t route_search_mode;
#else
#define route_search_mode ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1DD2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD4 */
extern uint16_t route_search_active;
#else
#define route_search_active ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1DD4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD6 */
extern int16_t route_search_index;
#else
#define route_search_index ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA14E */
extern int16_t route_target_x;
#else
#define route_target_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA14E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA14C */
extern int16_t route_target_y;
#else
#define route_target_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA14C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern uint8_t nation_colony_availability[];
#else
#define nation_colony_availability (((uint8_t *)(void *)(g_dos_ds + 0x94E6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x035E */
extern uint16_t ai_colony_active_flag;
#else
#define ai_colony_active_flag ((((casm_u_u16 *)(void *)(g_dos_ds + 0x035E))->v))
#endif

/* Byte-stride aliases for Colony.nation, Unit.aux_16 and BuildingRecord.prerequisite_flag. */
#ifdef __CASM__
/* @casm-mem addr=0x5D60 */
extern uint8_t colony_nation_bytes[];
#else
#define colony_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 */
extern uint8_t colony_x_bytes[];
#else
#define colony_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D47 */
extern uint8_t colony_y_bytes[];
#else
#define colony_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F78 */
extern uint8_t terrain_dispatch_cost_bytes[];
#else
#define terrain_dispatch_cost_bytes (((uint8_t *)(void *)(g_dos_ds + 0x2F78)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x524E */
extern uint8_t dispatch_unit_type;
#else
#define dispatch_unit_type ((*(uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x1E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t unit_aux_bytes[];
#else
#define unit_aux_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F85 */
extern int8_t building_prerequisite_bytes[];
#else
#define building_prerequisite_bytes (((int8_t *)(void *)(g_dos_ds + 0x8F85)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0049 */
extern uint8_t nation_overflow_batches_bytes[];
#else
#define nation_overflow_batches_bytes (((uint8_t *)(void *)(g_dos_ds + 0x0049)))
#endif

/* Production-group descriptors at DS:0864, four bytes per group. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct AiProductionGroup {
    uint8_t building_flag;
    uint8_t profession;
    uint8_t cargo;
    uint8_t reserved_03;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0864 */
extern struct AiProductionGroup ai_production_groups[6];
#else
#define ai_production_groups (((struct AiProductionGroup *)(void *)(g_dos_ds + 0x0864)))
#endif

/* Selected colony's AI-only bytes, named by observed accesses rather than guessed save fields. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct ColonyAiState {
    uint8_t reserved_00[27];
    uint8_t threat_flags;
    uint8_t reserved_1c;
    uint8_t status_flags_1d;
    uint8_t defense_extra;
    uint8_t reserved_1f[109];
    int8_t dispatch_counter;
    uint8_t import_cargo;
    uint8_t garrison_target;
    int8_t planning_counter;
    uint8_t reserved_90[58];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

/* Find a nearby colony route and dispatch a road-building unit if needed. */
/* ovl_14_thunk_25D8: resident image 0x1A7C8; target 0000:0000 */
/* @casm-func addr=0x0000 seg=0x0000 size=531 cc=far-caller save-regs=si locals="int16_t random_limit, int16_t created, int16_t searching, int16_t origin_colony, int16_t reserved_frame_word_1, int16_t reserved_frame_word_2, int16_t reserved_frame_word_3, int16_t target_x, int16_t target_y, int16_t reserved_frame_word_4, int16_t search_x, int16_t reserved_frame_word_5, int16_t reserved_frame_word_6, int16_t search_y, int16_t nation, int16_t candidate_colony, int16_t reserved_frame_word_7, int16_t reserved_frame_word_8, int16_t reserved_frame_word_9, int16_t reserved_frame_word_10" label=ovl_14_thunk_25D8 */
int16_t try_dispatch_colony_unit(void) {
    int16_t random_limit, created, searching, origin_colony;
    /* Unused original stack words preserve the 8086 frame layout. */
    int16_t reserved_frame_word_1, reserved_frame_word_2, reserved_frame_word_3, target_x, target_y, reserved_frame_word_4;
    int16_t search_x, reserved_frame_word_5, reserved_frame_word_6, search_y, nation, candidate_colony;
    int16_t reserved_frame_word_7, reserved_frame_word_8, reserved_frame_word_9, reserved_frame_word_10;
    int16_t acc;
    /* @casm loc=cx init=uninit */ uint16_t target_y_reg;

    created = 0;
    {
        struct Colony *colony = current_colony;
        uint16_t loaded_x = colony->x;
        search_x = (int16_t)loaded_x;
        /* @casm loc=cx form=sub-zero */ uint16_t loaded_y = colony->y;
        search_y = (int16_t)loaded_y;
        origin_colony = find_colony_at_tile((int16_t)loaded_x, (int16_t)loaded_y);
    }
    {
        uint16_t colony_nation = current_colony->nation;
        int16_t nation_table_offset;
        int16_t origin_offset;
        nation = (int16_t)colony_nation;
        nation_table_offset = (int16_t)colony_nation;
        nation_table_offset <<= 4;
        origin_offset = origin_colony;
        if (nation_colony_availability[origin_offset + nation_table_offset] >= (uint8_t)2) goto load_dispatch_limit;
        /* @casm branch=near */ goto return_dispatch_result;
load_dispatch_limit:
        nation_table_offset = (int16_t)colony_nation;
        nation_table_offset <<= 4;
        {
            /* @casm loc=ax form=reuse-zero */ uint16_t avail = nation_colony_availability[origin_offset + nation_table_offset];
            /* @casm form=dec */ --avail;
            /* @casm form=dec */ --avail;
            random_limit = (int16_t)avail;
        }
        candidate_colony = 0;
        /* @casm branch=short pad=nop */ goto check_candidate_colony;
    }
negate_horizontal_distance:
    acc = target_x;
    acc -= search_x;
    acc = ~acc;
    /* @casm form=inc */ ++acc;
check_horizontal_distance:
    if (/* @casm form=imm16 */ acc < 7) goto test_candidate_route;
    acc = (int16_t)target_y_reg;
    acc -= search_y;
    if (/* @casm form=or */ acc <= 0) {
        acc = (int16_t)target_y_reg;
        acc -= search_y;
        acc = ~acc;
        /* @casm form=inc */ ++acc;
    }
    if (/* @casm form=imm16 */ acc < 7) goto test_candidate_route;
next_candidate_colony:
    /* @casm form=inc */ ++candidate_colony;
check_candidate_colony:
    acc = candidate_colony;
    if ((int16_t)colony_count > acc) goto inspect_candidate_colony;
    /* @casm branch=near */ goto return_dispatch_result;
inspect_candidate_colony:
    {
        int16_t record_offset = acc * COLONY_STRIDE;
        uint8_t candidate_nation = (uint8_t)nation;
        if (/* @casm form=dir-rm */ colony_nation_bytes[record_offset] != candidate_nation) goto next_candidate_colony;
    }
    acc = candidate_colony;
    if (/* @casm form=dir-rm */ current_colony_flag_id == acc) goto next_candidate_colony;
    {
        int16_t record_offset = acc * COLONY_STRIDE;
        uint16_t tx = colony_x_bytes[record_offset];
        target_x = (int16_t)tx;
        /* @casm form=sub-zero */ target_y_reg = colony_y_bytes[record_offset];
        target_y = (int16_t)target_y_reg;
        acc = (int16_t)tx - search_x;
        if (/* @casm form=or */ acc <= 0) goto negate_horizontal_distance;
        goto check_horizontal_distance;
    }
test_candidate_route:
    acc = find_colony_at_tile(target_x, (int16_t)target_y_reg);
    if (acc != origin_colony) goto next_candidate_colony;
    acc = random_in_range(0, random_limit);
    if (/* @casm form=or */ acc != 0) goto next_candidate_colony;
    route_search_index = -1;
    acc = target_x;
    route_target_x = acc;
    acc = target_y;
    route_target_y = acc;
    acc = 1;
    route_search_active = (uint16_t)acc;
    route_search_mode = (uint16_t)acc;
    searching = acc;
    do {
        {
            int16_t sx = search_x;
            int16_t sy = search_y;
            int16_t mode = 99;
            sx = ovl_19_thunk_25F0__far_1A1F_05F0(sx, sy, mode);
            if (/* @casm form=or */ sx < 0) break;
            if (sx == DIR_NONE) break;
            int16_t direction = sx;
            sx = (int8_t)y_offsets[direction];
            search_y += sx;
            sx = (int8_t)x_offsets[direction];
            search_x += sx;
        }
        acc = target_x;
        if (search_x != acc) goto inspect_route_tile;
        acc = target_y;
        if (search_y == acc) break;
    inspect_route_tile:
        acc = get_tribe_at_tile(search_x, search_y);
        if (/* @casm form=or */ acc >= 0) continue;
        {
            uint8_t tile_flags = screen_read_b(search_x, search_y);
            if ((tile_flags & TILE_FLAG_ROAD_OR_RIVER) != 0) continue;
            searching = 0;
        }
    } while (searching != 0);
    route_search_active = 0;
    /* @casm branch=near */ if (searching != 0) goto next_candidate_colony;
    acc = check_tile_has_tribe(search_x, search_y);
    if (/* @casm form=or */ acc < 0) goto check_route_diplomacy;
    if (acc == nation) goto check_route_diplomacy;
    /* @casm branch=near */ goto next_candidate_colony;
check_route_diplomacy:
    acc = get_nation_diplomacy_target(search_x, search_y, nation);
    if (/* @casm form=or */ acc < 0) goto check_dispatch_cost;
    if (acc == nation) goto check_dispatch_cost;
    /* @casm branch=near */ goto next_candidate_colony;
check_dispatch_cost:
    {
        int16_t terrain = get_terrain_type_ex(search_x, search_y);
        int16_t record_offset = terrain;
        record_offset <<= 4;
        uint16_t cost = terrain_dispatch_cost_bytes[record_offset];
        /* @casm form=inc */ ++cost;
        /* @casm form=inc */ ++cost;
        struct ColonyAiState *selected_ai = ((struct ColonyAiState *)current_colony);
        if ((int8_t)cost > selected_ai->dispatch_counter) goto return_dispatch_result;
    }
    {
        int16_t unit_index = (/* @casm order=rtl */ ovl_07_thunk_1A20__far_191F_0A20(dispatch_unit_type, search_x, search_y, nation, 0));
#ifndef __CASM__
        if (unit_index < 0) goto return_dispatch_result;
#endif
        int16_t unit_offset = unit_index * UNIT_STRIDE;
        unit_aux_bytes[unit_offset] = 99;
        ovl_08_thunk_1216__far_191F_0216(unit_index);
        ovl_07_thunk_1A06__far_191F_0A06();
    }
    created = 1;
return_dispatch_result:
    return created;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Choose an unbuilt structure, falling back recursively to its prerequisite. */
/* ovl_14_thunk_25B4: resident image 0x1A7A4; target 0000:0214 */
/* @casm-func addr=0x0214 seg=0x0000 size=107 cc=far-caller reg-args=ax spill-args=building_code locals="int16_t rejected" label=ovl_14_thunk_25B4 */
int16_t choose_colony_construction(int16_t building_code) {
    int16_t rejected;
    int16_t result = building_code;
    uint8_t construction;
    struct Colony *colony;
    int16_t record_offset;
    int16_t prerequisite;

    rejected = 1;
    if (/* @casm form=or */ result < 0) goto check_rejection;
    result = get_colony_flag_bit_cur(result);
    if (/* @casm form=or */ result != 0) goto check_rejection;
    rejected = result;
    result = check_unit_buildable(building_code);
    if (/* @casm form=or */ result == 0) goto try_prerequisite;
    construction = (uint8_t)building_code;
    colony = current_colony;
    colony->building_in_production = construction;
    goto check_rejection;
try_prerequisite:
    record_offset = building_code;
    prerequisite = record_offset;
    record_offset <<= 1;
    record_offset += prerequisite;
    record_offset <<= 2;
    prerequisite = (int8_t)building_prerequisite_bytes[record_offset];
    prerequisite = (choose_colony_construction_veneer(prerequisite));
    if (/* @casm form=or */ prerequisite == 0) goto check_rejection;
    rejected = 1;
check_rejection:
    if (rejected == 0) {
        current_colony->production_bonus_flags &= 127;
    }
    return rejected;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Determine whether a production group warrants additional worker capacity. */
/* ovl_14_thunk_25C0: resident image 0x1A7B0; target 0000:0280 */
/* @casm-func addr=0x0280 seg=0x0000 size=115 cc=far-caller save-regs=si locals="int16_t reserved_frame_word, int16_t worker_count, int16_t cargo_type, int16_t required_workers" label=ovl_14_thunk_25C0 */
int16_t needs_production_workers(int16_t production_group) {
    int16_t reserved_frame_word; /* Original unused BP-2. */
    int16_t worker_count;
    int16_t cargo_type;
    int16_t required_workers;
    int16_t group_offset;
    uint16_t group_cargo;
    uint8_t flag;
    int16_t stock_offset;
    struct Colony *colony;
    int16_t wanted;

    required_workers = 0;
    group_offset = production_group;
    group_offset <<= 2;
    /* @casm form=sub-zero */ group_cargo = ((uint8_t *)ai_production_groups)[group_offset + 2];
    cargo_type = group_cargo;
    flag = ((uint8_t *)ai_production_groups)[group_offset];
    worker_count = count_colony_flag_chain(flag);
    if ((uint16_t)prod_delta_table[cargo_type] >= 3) {
        required_workers = 2;
    }
    if ((uint16_t)prod_delta_table[cargo_type] >= 8) {
        required_workers = 3;
    }
    stock_offset = cargo_type;
    stock_offset <<= 1;
    colony = current_colony;
    if (((struct Colony *)((uint8_t *)colony + stock_offset))->stock[0] < 100) goto compare_workers;
    required_workers = 3;
compare_workers:
    wanted = required_workers;
    if (worker_count >= wanted) goto sufficient;
    return 1;
sufficient:
    /* @casm form=sub-zero */ return 0;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Encode a unit construction order and clear the production bonus flag. */
/* ovl_14_thunk_25CC: resident image 0x1A7BC; target 0000:02F4 */
/* @casm-func addr=0x02F4 seg=0x0000 size=18 cc=far-caller label=ovl_14_thunk_25CC */
uint8_t encode_colony_order(uint16_t order_code) {

  current_colony->production_bonus_flags &= 0x7F;
  {
      uint8_t encoded = (uint8_t)order_code;
      encoded += 31;
      return encoded;
  }
}
/* Import only goods that are below the stock limit and not locally produced. */
/* ovl_14_thunk_25E4: resident image 0x1A7D4; target 0000:0306 */
/* @casm-func addr=0x0306 seg=0x0000 size=87 cc=far-caller save-regs=si label=ovl_14_thunk_25E4 */
void select_colony_import(int16_t cargo_type, int16_t enabled) {
    int16_t limit = get_difficulty_multiplier();
    int16_t stock_offset = cargo_type;
    struct Colony *colony;
    uint8_t cargo;
    struct ColonyAiState *ai;

    stock_offset <<= 1;
    colony = current_colony;
    if (((struct Colony *)((uint8_t *)colony + stock_offset))->stock[0] < limit) goto check_production;
    enabled = 0;
check_production:
    if (prod_delta_table[cargo_type] != 0) {
        enabled = 0;
    }
    if (enabled == 0) goto clear_import;
    cargo = (uint8_t)cargo_type;
    ai = ((struct ColonyAiState *)current_colony);
    ai->import_cargo = cargo;
    return;
clear_import:
    cargo = (uint8_t)cargo_type;
    ai = ((struct ColonyAiState *)current_colony);
    if (/* @casm form=dir-rm */ ai->import_cargo != cargo) goto done;
    ai->import_cargo = 255;
done:
    return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Plan a colony turn: defense, improvements, labor, construction and training. */
/* ovl_14_thunk_25A8: resident image 0x1A798; target 0000:035E */
/* Signed byte division at +0x2325 uses @casm form=div8 to preserve
 * the original CBW; IDIV CL; CBW sequence rather than word division. */
/* @casm-stub addr=0x181F:0x0CD6 cc=far-caller */
extern int16_t ovl14_calc_cargo_production_score(int16_t rank, int16_t *out_category);
#ifdef __CASM__
/* @casm-mem addr=0x0001 */
extern uint8_t ovl14_b_0001[];
#else
#define ovl14_b_0001 (((uint8_t *)(void *)(g_dos_ds + 0x0001)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x002C */
extern uint8_t ovl14_b_002C[];
#else
#define ovl14_b_002C (((uint8_t *)(void *)(g_dos_ds + 0x002C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0070 */
extern uint8_t selected_colony_tiles_bytes[];
#else
#define selected_colony_tiles_bytes (((uint8_t *)(void *)(g_dos_ds + 0x0070)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x009A */
extern uint8_t selected_colony_stock_bytes[];
#else
#define selected_colony_stock_bytes (((uint8_t *)(void *)(g_dos_ds + 0x009A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x02B6 */
extern uint8_t assignment_input_cargo_bytes[];
#else
#define assignment_input_cargo_bytes (((uint8_t *)(void *)(g_dos_ds + 0x02B6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0865 */
extern uint8_t production_group_profession_bytes[];
#else
#define production_group_profession_bytes (((uint8_t *)(void *)(g_dos_ds + 0x0865)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0866 */
extern uint8_t production_group_cargo_bytes[];
#else
#define production_group_cargo_bytes (((uint8_t *)(void *)(g_dos_ds + 0x0866)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F79 */
extern uint8_t terrain_base_score_bytes[];
#else
#define terrain_base_score_bytes (((uint8_t *)(void *)(g_dos_ds + 0x2F79)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t unit_type_bytes[];
#else
#define unit_type_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t unit_owner_bytes[];
#else
#define unit_owner_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t unit_combat_power_bytes[];
#else
#define unit_combat_power_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54F6 */
extern uint8_t tribe_credit_bytes[];
#else
#define tribe_credit_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84B4 */
extern uint8_t market_input_price_bytes[];
#else
#define market_input_price_bytes (((uint8_t *)(void *)(g_dos_ds + 0x84B4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t market_output_price_bytes[];
#else
#define market_output_price_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84C9 */
extern uint8_t trade_goods_price_bytes[];
#else
#define trade_goods_price_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes) + 0xD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84CB */
extern uint8_t muskets_price_bytes[];
#else
#define muskets_price_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes) + 0xF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DF0 */
extern uint8_t tile_bonus_cache_bytes[];
#else
#define tile_bonus_cache_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)tile_bonus_cache))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA6 */
extern uint8_t profession_teaching_category_bytes[];
#else
#define profession_teaching_category_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8EA6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA8 */
extern uint8_t profession_training_cost_bytes[];
#else
#define profession_training_cost_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8EA8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x917C */
extern uint8_t nation_rebel_metric_bytes[];
#else
#define nation_rebel_metric_bytes (((uint8_t *)(void *)(g_dos_ds + 0x917C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9184 */
extern uint8_t tribe_strength_bytes[];
#else
#define tribe_strength_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9184)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x91CC */
extern uint8_t tribe_region_presence_bytes[];
#else
#define tribe_region_presence_bytes (((uint8_t *)(void *)(g_dos_ds + 0x91CC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x924E */
extern uint8_t nation_scout_count_bytes[];
#else
#define nation_scout_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t nation_colonist_count_bytes[];
#else
#define nation_colonist_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern uint8_t nation_war_capacity_bytes[];
#else
#define nation_war_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_total_attack_words))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9424 */
extern uint8_t nation_armed_ship_count_bytes[];
#else
#define nation_armed_ship_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_armed_ship_count))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9566 */
extern uint8_t nation_ai_profile_bytes[];
#else
#define nation_ai_profile_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9566)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9568 */
extern uint8_t nation_ai_military_profile_bytes[];
#else
#define nation_ai_military_profile_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9568)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95B2 */
extern uint8_t region_military_by_nation_bytes[];
#else
#define region_military_by_nation_bytes (((uint8_t *)(void *)(g_dos_ds + 0x95B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x95F2 */
extern uint8_t region_flags_bytes[];
#else
#define region_flags_bytes (((uint8_t *)(void *)(g_dos_ds + 0x95F2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x97B2 */
extern uint8_t resource_bonus_score_bytes[];
#else
#define resource_bonus_score_bytes (((uint8_t *)(void *)(g_dos_ds + 0x97B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9870 */
extern uint8_t region_posture_bytes[];
#else
#define region_posture_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9870)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern int16_t ovl14_current_nation_offset;
#else
#define ovl14_current_nation_offset (CASM_DS_U16(0x84FC))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC2 */
extern int16_t best_assignment_profession;
#else
#define best_assignment_profession ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8DC2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA8 */
extern int16_t base_training_cost;
#else
#define base_training_cost ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8EA8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t player_control_bytes[];
#else
#define player_control_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern int8_t unit_colony_bytes[];
#else
#define unit_colony_bytes (((int8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC6 */
extern uint8_t colony_attachment_id;
#else
#define colony_attachment_id ((*(uint8_t *)(void *)(((uint8_t *)(void *)&current_colony_flag_id))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F7B */
extern uint8_t terrain_food_bytes[];
#else
#define terrain_food_bytes (((uint8_t *)(void *)(g_dos_ds + 0x2F7B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84CA */
extern uint8_t tools_price_bytes[];
#else
#define tools_price_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes) + 0xE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 */
extern uint8_t unit_transport_flag_bytes[];
#else
#define unit_transport_flag_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925B */
extern uint8_t nation_transport_count_bytes[];
#else
#define nation_transport_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0xF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925D */
extern uint8_t nation_warship_count_bytes[];
#else
#define nation_warship_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t nation_owned_colony_count_bytes[];
#else
#define nation_owned_colony_count_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_owned_colonies))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9414 */
extern uint8_t nation_ship_capacity_bytes[];
#else
#define nation_ship_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_colonist_count) + 0x4)))
#endif
/* @casm-func addr=0x035E seg=0x0000 size=9999 cc=far-caller save-regs=di,si locals="int16_t special_location, int16_t tile_owner, int16_t dispatch_site_allowed, int16_t food_worker_professions, int16_t forest_food_tiles, int16_t productive_food_tiles, int16_t pioneer_available, int16_t tile_x, int16_t food_assignment_made, int16_t stock_threshold_met, int16_t profession, int16_t water_tiles, int16_t minimum_threat, int16_t stock_shortage, int16_t candidate_count, int16_t nearby_threats, int16_t reserved_plan_word, int16_t worked_river_tiles, int16_t tile_y, int16_t colony_priority, int16_t fully_upgraded_industry, int16_t clear_forest, int16_t selected_worker, int16_t workers_reassigned, int16_t candidate_occupation, int16_t storage_limit, int16_t profession_counts[25], int16_t lumber_available, int16_t colony_index, int16_t worked_unroaded_tiles, int16_t tier_index, int16_t random_candidate, int16_t desired_field_units, int16_t garrison_shortfall, int16_t available_input_stock, int16_t work_slot, int16_t loyalist_count, int16_t needs_food, int16_t low_population, int16_t field_military_count, int16_t planning_value, int16_t road_or_river, int16_t can_use_profession, int16_t preferred_profession, int16_t lumber_request_handled, int16_t departure_occupation, int16_t pioneer_or_patrol_needed, int16_t artillery_count, int16_t school_tier, int16_t importing_muskets, int16_t threat_score, int16_t weighted_threat, int16_t regional_attack_capacity, int16_t tile_resource, int16_t needs_population, int16_t target_population, int16_t scan_dx, int16_t colony_x, int16_t tool_purchase_cost, int16_t worked_road_tiles, int16_t worker_index, int16_t colony_y, int16_t rebel_percent, int16_t nearest_colony_distance_snapshot, int16_t occupation_counts[25], int16_t assignment_pass, int16_t nearby_route, int16_t terrain_type, int16_t trained_worker_count, int16_t occupation, int16_t worker_professions[32], int16_t scan_dy, int16_t tile_score, int16_t forest_tiles, int16_t detach_worker, int16_t maximum_teaching_category, int16_t input_cargo, int16_t unit_departed, int16_t unit_index, int16_t worked_unirrigated_tiles, int16_t unavailable_land_tiles, int16_t candidate_score, int16_t production_available[19], int16_t desired_storage_tier, int16_t best_candidate_score, int16_t worker_assigned[32], int16_t colony_nation, int16_t training_delay, int16_t departure_profession, int16_t relation_value, int16_t food_occupation_count, int16_t worked_tiles, int16_t score_weight, int16_t import_tools, int16_t worker_count, int16_t construction_group" label=ovl_14_thunk_25A8 */
void plan_ai_colony_turn(int16_t colony_index_arg) {

  int16_t special_location;
  int16_t tile_owner;
  int16_t dispatch_site_allowed;
  int16_t food_worker_professions;
  int16_t forest_food_tiles;
  int16_t productive_food_tiles;
  /* @casm init=uninit */ int16_t pioneer_available;
  /* @casm init=uninit */ int16_t tile_x;
  /* @casm init=uninit */ int16_t food_assignment_made;
  /* @casm init=uninit */ int16_t stock_threshold_met;
  /* @casm init=uninit */ int16_t profession;
  /* @casm init=uninit */ int16_t water_tiles;
  int16_t minimum_threat;
  int16_t stock_shortage;
  int16_t candidate_count;
  int16_t nearby_threats;
  int16_t reserved_plan_word;
  int16_t worked_river_tiles;
  int16_t tile_y;
  int16_t colony_priority;
  int16_t fully_upgraded_industry;
  int16_t clear_forest;
  int16_t selected_worker;
  int16_t workers_reassigned;
  int16_t candidate_occupation;
  int16_t storage_limit;
  int16_t profession_counts[25];
  int16_t lumber_available;
  int16_t colony_index;
  int16_t worked_unroaded_tiles;
  /* @casm init=uninit */ int16_t tier_index;
  /* @casm init=uninit */ int16_t random_candidate;
  /* @casm init=uninit */ int16_t desired_field_units;
  /* @casm init=uninit */ int16_t garrison_shortfall;
  /* @casm init=uninit */ int16_t available_input_stock;
  /* @casm init=uninit */ int16_t work_slot;
  int16_t loyalist_count;
  int16_t needs_food;
  int16_t low_population;
  int16_t field_military_count;
  int16_t planning_value;
  int16_t road_or_river;
  int16_t can_use_profession;
  int16_t preferred_profession;
  int16_t lumber_request_handled;
  int16_t departure_occupation;
  int16_t pioneer_or_patrol_needed;
  int16_t artillery_count;
  int16_t school_tier;
  int16_t importing_muskets;
  int16_t threat_score;
  int16_t weighted_threat;
  int16_t regional_attack_capacity;
  int16_t tile_resource;
  int16_t needs_population;
  int16_t target_population;
  int16_t scan_dx;
  int16_t colony_x;
  int16_t tool_purchase_cost;
  int16_t worked_road_tiles;
  int16_t worker_index;
  int16_t colony_y;
  int16_t rebel_percent;
  int16_t nearest_colony_distance_snapshot;
  int16_t occupation_counts[25];
  int16_t assignment_pass;
  int16_t nearby_route;
  int16_t terrain_type;
  int16_t trained_worker_count;
  int16_t occupation;
  int16_t worker_professions[32];
  int16_t scan_dy;
  int16_t tile_score;
  int16_t forest_tiles;
  int16_t detach_worker;
  int16_t maximum_teaching_category;
  int16_t input_cargo;
  int16_t unit_departed;
  int16_t unit_index;
  int16_t worked_unirrigated_tiles;
  int16_t unavailable_land_tiles;
  int16_t candidate_score;
  int16_t production_available[19];
  int16_t desired_storage_tier;
  int16_t best_candidate_score;
  int16_t worker_assigned[32];
  int16_t colony_nation;
  int16_t training_delay;
  int16_t departure_profession;
  int16_t relation_value;
  int16_t food_occupation_count;
  int16_t worked_tiles;
  int16_t score_weight;
  int16_t import_tools;
  int16_t worker_count;
  int16_t construction_group;
  int16_t acc;
  int16_t acc2;
  struct Colony *cbx;

  {
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
          reserved_plan_word = zero;
          lumber_request_handled = zero;
          field_military_count = zero;
          artillery_count = zero;
      }
      {
          int16_t select_colony_result = select_colony(colony_index_arg);
      }
      struct Colony *colony = current_colony;
      if (colony->x != 46) goto ordinary_location;
      if (colony->y != 20) goto ordinary_location;
      special_location = 1;
      /* @casm branch=short pad=nop */ goto reset_ai_flags;
    ordinary_location:
      special_location = 0;
    reset_ai_flags:
#ifdef __CASM__
      (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)((uint16_t)colony + 0x8a), 0, 2));
#else
      crt_memset_and_labs((uint8_t *)&colony->aux_flags_8a, 0, 2);
#endif
  }
  {
      {
          int16_t update_colony_tile_owners_result = update_colony_tile_owners();
      }
      {
          int16_t init_colony_state_full_result = init_colony_state_full();
      }
      storage_limit = get_difficulty_multiplier();
      {
          int16_t get_max_production_tier_result = get_max_production_tier();
          int16_t record_offset = get_max_production_tier_result;
          tier_index = record_offset;
          get_max_production_tier_result = (uint8_t)colony_work_slot_count_by_tier[record_offset];
          target_population = get_max_production_tier_result;
      }
      struct ColonyAiState *colony = ((struct ColonyAiState *)current_colony);
      if (colony->dispatch_counter >= 127) goto advance_planning_counter;
      /* @casm form=inc */ ++colony->dispatch_counter;
  }
advance_planning_counter:
  {
      struct ColonyAiState *colony = ((struct ColonyAiState *)current_colony);
      if (colony->planning_counter >= 127) goto load_colony_context;
      /* @casm form=inc */ ++colony->planning_counter;
  }
load_colony_context:
  {
      int16_t isl;
      {
        struct Colony *col = current_colony;
        {
          int16_t met;
          if (col->stock[CARGO_TOOLS] < 20) goto tools_below_threshold;
          met = 1;
          /* @casm branch=short pad=nop */ goto record_tools_threshold;
        tools_below_threshold:
          /* @casm form=sub-zero */ met = 0;
        record_tools_threshold:
          stock_threshold_met = met;
        }
        {
          int16_t cx_v = (uint8_t)col->x;
          colony_x = cx_v;
          /* @casm loc=cx init=uninit */ int16_t cy_v = (uint8_t)col->y;
          colony_y = cy_v;
          /* @casm loc=dx init=uninit */ int16_t cn_v = (uint8_t)col->nation;
          colony_nation = cn_v;
          isl = find_colony_at_tile(cx_v, cy_v);
          colony_index = isl;
        }
      }
      {
        int16_t nat = colony_nation;
        nat <<= 4;
        /* @casm form=sub-zero */ colony_priority = (uint8_t)region_posture_bytes[nat + isl];
      }
  }
  {
      {
        /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
        garrison_shortfall = zero;
        weighted_threat = zero;
        nearby_threats = zero;
      }
      {
        int16_t population = calc_colony_rebel_percent();
        /* @casm loc=cx init=uninit */ int16_t loyal_percent;
        struct Colony *colony;
        rebel_percent = population;
        loyal_percent = 100;
        loyal_percent -= population;
        colony = current_colony;
        population = (int8_t)colony->population;
        {
          int32_t product = (int32_t)population * loyal_percent;
          population = (int16_t)product;
        }
        /* @casm form=imm16 */ population += 50;
        loyal_percent = 100;
        population = population / loyal_percent;
        loyalist_count = population;
      }
  }
  {
      if (((uint8_t)game_options & 1) != 0) {
          loyalist_count = 0;
      }
  }
  {
      nearby_route = trade_overlay_update_tile_display_with_result(colony_x, colony_y, -1, colony_index);
  }
  {
      {
          int16_t copied_value = nearest_colony_distance;
          nearest_colony_distance_snapshot = copied_value;
      }
      if (nearby_route < 0) goto begin_threat_survey;
      relation_value = get_2d_table_word(current_colony_id, colony_nation);
  }
/* Scan the surrounding 11-by-11 neighborhood for threats. */
begin_threat_survey:
  {
      scan_dy = -5;
      /* @casm branch=near */ goto check_threat_row;
  }
negate_threat_dx:
  acc = scan_dx;
  acc = ~acc;
  /* @casm form=inc */ ++acc;
check_threat_dx:
  if (/* @casm form=imm16 */ acc > 1) goto adjust_threat_for_village;
  {
      int16_t dy_abs;
      if (scan_dy <= 0) goto negate_threat_dy;
      dy_abs = scan_dy;
      /* @casm branch=short pad=nop */ goto check_threat_dy;
    negate_threat_dy:
      dy_abs = scan_dy;
      dy_abs = ~dy_abs;
      /* @casm form=inc */ ++dy_abs;
    check_threat_dy:
      if (dy_abs > 1) goto adjust_threat_for_village;
      /* @casm form=inc */ ++nearby_threats;
      /* @casm branch=short pad=nop */ goto adjust_threat_for_village;
  }
evaluate_native_threat:
  {
      int16_t rel = (/* @casm order=rtl */ get_2d_table_word((/* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & 15)) - 4, colony_nation));
      relation_value = rel;
      if (/* @casm form=imm16 */ rel < 25) {
          threat_score = 0;
      }
  }
  {
      int16_t field_value = (int8_t)Unit[unit_index].colony_id;
      int16_t record_offset = field_value;
#ifdef __CASM__
      record_offset <<= 3;
      record_offset += field_value;
      record_offset += colony_nation;
      record_offset <<= 1;
#else
      record_offset = (int16_t)((uint16_t)record_offset << 3);
      record_offset = (int16_t)((uint16_t)record_offset + (uint16_t)field_value + (uint16_t)colony_nation);
      record_offset = (int16_t)((uint16_t)record_offset << 1);
#endif
      if ((int16_t)*(uint16_t *)(tribe_credit_bytes + (uint16_t)(record_offset)) >= 128) goto adjust_threat_for_village;
      threat_score = 0;
  }
adjust_threat_for_village:
  {
      int16_t get_tribe_at_tile_result = get_tribe_at_tile(tile_x, tile_y);
      if (/* @casm form=or */ get_tribe_at_tile_result < 0) goto weight_threat_by_distance;
  }
  {
      threat_score >>= 1;
  }
weight_threat_by_distance:
  {
      int16_t distance_weight = weighted_distance_components(scan_dx, scan_dy);
      distance_weight -= 8;
      distance_weight = -distance_weight;
      {
        int32_t product = (int32_t)distance_weight * threat_score;
        distance_weight = (int16_t)product;
      }
      distance_weight >>= 3;
      threat_score = distance_weight;
      weighted_threat += distance_weight;
  }
next_threat_unit:
  {
      unit_index = get_unit_next_link(unit_index);
      /* @casm branch=short pad=nop */ goto check_threat_unit;
  }
next_threat_column:
  {
      /* @casm form=inc */ ++scan_dx;
  }
check_threat_column:
  {
      /* @casm branch=near */
      if (scan_dx > 5) goto next_threat_row;
  }
  {
      if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d((tile_x = (acc2 = scan_dx + colony_x)), (tile_y = (acc = scan_dy + colony_y)))) == 0) goto next_threat_column;
  }
  {
      int16_t check_result = find_or_report_unit_at_tile(tile_x, tile_y);
      unit_index = check_result;
      if (/* @casm form=or */ check_result < 0) goto next_threat_column;
      int16_t unit_offset = check_result * UNIT_STRIDE;
      {
          uint8_t owner = unit_owner_bytes[unit_offset];
          owner &= 15;
          if (owner == (uint8_t)colony_nation) goto next_threat_column;
      }
  }
check_threat_unit:
  {
      if (unit_index < 0) goto next_threat_column;
      threat_score = calc_unit_firepower(unit_index, 1);
      {
        int16_t uo = unit_index * UNIT_STRIDE;
        if (unit_type_bytes[uo] < UNIT_TYPE_SHIP_MIN) goto read_threat_owner;
        if (unit_type_bytes[uo] > UNIT_TYPE_SHIP_MAX) goto read_threat_owner;
      }
      /* @casm branch=near */ goto next_threat_unit;
  }
read_threat_owner:
  {
      uint8_t field_value = Unit[unit_index].owner;
      field_value &= NATION_INDEX_MASK;
      if (field_value < 4) goto evaluate_european_threat;
      /* @casm branch=near */ goto evaluate_native_threat;
  }
evaluate_european_threat:
  {
      if (threat_score <= 1) {
          threat_score = 0;
      }
  }
  {
      uint8_t field_value = Unit[unit_index].owner;
      field_value &= NATION_INDEX_MASK;
      if (field_value >= 4) goto check_adjacent_threat;
      {
        /* @casm loc=ax form=sub-zero init=uninit */ uint16_t nat_idx = field_value;
        int16_t rec = nat_idx * 52;
        /* @casm loc=ah init=uninit */ uint8_t hi = (uint8_t)(nat_idx >> 8);
        if (/* @casm form=dir-rm */ player_control_bytes[rec] != hi) goto check_adjacent_threat;
      }
  }
  {
      int16_t computed = threat_score;
      computed >>= 1;
      threat_score += computed;
  }
check_adjacent_threat:
  {
      /* @casm branch=near */
      if (threat_score == 0) goto adjust_threat_for_village;
  }
  {
      /* @casm branch=near */
      if (scan_dx <= 0) goto negate_threat_dx;
  }
  acc = scan_dx;
  /* @casm branch=near pad=nop */ goto check_threat_dx;
next_threat_row:
  {
      /* @casm form=inc */ ++scan_dy;
  }
check_threat_row:
  {
      if (scan_dy > 5) goto calculate_defense_need;
      scan_dx = -5;
      /* @casm branch=near */ goto check_threat_column;
  }
/* Size the garrison from distance-weighted threats and population. */
calculate_defense_need:
  {
      {
          int16_t cap_v = weighted_threat;
          if (cap_v > 16) {
              cap_v = 16;
          }
          minimum_threat = cap_v;
      }
      {
          /* @casm loc=cx init=uninit */ int16_t count = count_colony_flag_chain(BUILDING_STOCKADE);
          /* @casm form=inc */ ++count;
          int16_t w = weighted_threat / count;
          weighted_threat = w;
          if (w < minimum_threat) {
              w = minimum_threat;
          }
          weighted_threat = w;
          w >>= 3;
          count = w;
          {
              struct Colony *col = current_colony;
              ((struct ColonyAiState *)col)->defense_extra = (uint8_t)w;
              w = (int8_t)col->population;
          }
          w += census_alive_count;
          /* @casm loc=dx init=uninit */ int16_t total_pop = w;
          w >>= 1;
          int16_t max_def = w;
          w = total_pop;
          /* @casm form=dec */ --w;
          {
            int32_t wv = (int32_t)w;
            w = (int16_t)wv - (int16_t)(wv >> 16);
          }
          w >>= 1;
          if (w < count) {
              w = count;
          }
          if (w > max_def) {
              w = max_def;
          }
          garrison_shortfall = w;
          if (((uint8_t)game_options & 1) != 0) {
              /* @casm form=inc */ ++w;
              garrison_shortfall = w;
          }
      }
  }
  {
      if (nearby_threats == 0) goto store_garrison_target;
      {
          struct Colony *selected_colony = current_colony;
          int16_t loaded_population = (int8_t)selected_colony->population;
          loaded_population += census_alive_count;
          if (loaded_population <= 1) goto store_garrison_target;
      }
      {
          int16_t comparison_value = garrison_shortfall;
          if (comparison_value < 1) {
              comparison_value = 1;
          }
          garrison_shortfall = comparison_value;
      }
  }
store_garrison_target:
  {
      {
          uint8_t loaded_byte = (uint8_t)garrison_shortfall;
          struct Colony *selected_colony = current_colony;
          ((struct ColonyAiState *)selected_colony)->garrison_target = loaded_byte;
      }
  }
  acc = find_or_report_unit_at_tile(colony_x, colony_y);
  goto check_garrison_unit;
inspect_garrison_unit:
  {
      int16_t uo = acc * UNIT_STRIDE;
      if (unit_type_bytes[uo] < UNIT_TYPE_SHIP_MIN) goto associate_garrison_unit;
      if (unit_type_bytes[uo] <= UNIT_TYPE_SHIP_MAX) goto next_garrison_unit;
  }
associate_garrison_unit:
  {
      int16_t uo = acc * UNIT_STRIDE;
      if (unit_colony_bytes[uo] < 0) {
          unit_colony_bytes[uo] = (int8_t)colony_attachment_id;
      }
  }
  {
      {
          int16_t bx_value = unit_index * UNIT_STRIDE;
          /* @casm form=sub-zero */ bx_value = unit_type_bytes[bx_value];
          /* @casm form=shift-add */ bx_value *= UNIT_TYPE_PROPS_STRIDE;
          if ((uint8_t)unit_combat_power_bytes[bx_value] <= 1) goto next_garrison_unit;
      }
      if (garrison_shortfall == 0) goto next_garrison_unit;
      /* @casm form=dec */ --garrison_shortfall;
  }
next_garrison_unit:
  acc = get_unit_next_link(unit_index);
check_garrison_unit:
  unit_index = acc;
  if (/* @casm form=or */ acc >= 0) goto inspect_garrison_unit;
  unit_index = 0;
  goto check_field_unit;
/* Account for field units already attached to this colony. */
inspect_field_unit:
  {
      int16_t uo = acc * UNIT_STRIDE;
      uint8_t own = unit_owner_bytes[uo];
      own &= 15;
      if (own != (uint8_t)colony_nation) goto next_field_unit;
      own = colony_attachment_id;
      uo = unit_index * UNIT_STRIDE;
      if (/* @casm form=dir-rm */ (uint8_t)unit_colony_bytes[uo] != own) goto next_field_unit;
  }
  {
      {
        int16_t bx_value = unit_index * UNIT_STRIDE;
        if ((uint8_t)unit_type_bytes[bx_value] < UNIT_TYPE_SHIP_MIN) goto count_field_strength;
        if ((uint8_t)unit_type_bytes[bx_value] <= UNIT_TYPE_SHIP_MAX) goto next_field_unit;
      }
    count_field_strength:
      {
        int16_t bx_value = unit_index * UNIT_STRIDE;
        /* @casm form=sub-zero */ bx_value = unit_type_bytes[bx_value];
        /* @casm form=shift-add */ bx_value *= UNIT_TYPE_PROPS_STRIDE;
        if ((uint8_t)unit_combat_power_bytes[bx_value] <= 1) goto next_field_unit;
      }
      /* @casm form=inc */ ++field_military_count;
  }
next_field_unit:
  {
      /* @casm form=inc */ ++unit_index;
  }
check_field_unit:
  {
      acc = unit_index;
      if ((int16_t)unit_count > acc) goto inspect_field_unit;

      struct Colony *selected_colony = current_colony;
      int16_t loaded_garrison_target = (int8_t)((struct ColonyAiState *)selected_colony)->garrison_target;
      loaded_garrison_target -= garrison_shortfall;
      loaded_garrison_target = -loaded_garrison_target;
      field_military_count += loaded_garrison_target;
  }
  {
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
          candidate_score = zero;
          unavailable_land_tiles = zero;
          water_tiles = zero;
          worked_tiles = zero;
          worked_road_tiles = zero;
          forest_tiles = zero;
          worked_unroaded_tiles = zero;
          productive_food_tiles = zero;
          forest_food_tiles = zero;
          worked_river_tiles = zero;
          worked_unirrigated_tiles = zero;
          worker_index = zero;
      }
      /* @casm branch=near */ goto check_survey_tile;
  }
/* Survey terrain and improvements in the workable colony ring. */
inspect_workable_terrain:
  acc = get_terrain_type_ex(colony_x, colony_y);
  terrain_type = acc;
  if (acc == 25) goto count_water_tile;
  if (acc != 26) goto check_forest_range;
count_water_tile:
  /* @casm form=inc */ ++candidate_score;
  /* @casm form=inc */ ++water_tiles;
  /* @casm form=inc */ ++unavailable_land_tiles;
  /* @casm form=inc */ ++productive_food_tiles;
check_forest_range:
  if (acc < 8) goto check_upper_forest_range;
  if (acc < 16) goto count_forest_tile;
check_upper_forest_range:
  if (acc < 16) goto inspect_open_land_yield;
  if (acc >= 24) goto inspect_open_land_yield;
count_forest_tile:
  /* @casm form=inc */ ++forest_tiles;
  /* @casm form=inc */ ++candidate_score;
  {
      /* @casm loc=bl init=uninit */ uint8_t lane = (uint8_t)terrain_type;
      uint16_t t8 = (((uint16_t)lane & 7));
      t8 <<= 4;
      if (terrain_food_bytes[t8] < 3) goto inspect_tile_improvements;
  }
  /* @casm form=inc */ ++forest_food_tiles;
  goto inspect_tile_improvements;
inspect_open_land_yield:
  {
      uint16_t t8 = acc;
      t8 <<= 4;
      if (terrain_food_bytes[t8] < 3) goto check_low_food_yield;
  }
  /* @casm form=inc */ ++productive_food_tiles;
  /* @casm branch=short pad=nop */ goto inspect_tile_improvements;
check_low_food_yield:
  {
      uint16_t t8 = acc;
      t8 <<= 4;
      if (terrain_food_bytes[t8] >= 2) goto inspect_tile_improvements;
  }
  /* @casm form=inc */ ++candidate_score;
inspect_tile_improvements:
  {
      int16_t mask = ov14_screen_read_b_word(colony_x, colony_y);
      mask &= 10;
      road_or_river = mask;
      {
#ifdef __CASM__
        uint16_t colony_address = (uint16_t)current_colony;
        int16_t tile_offset = worker_index;
    #ifdef __CASM__
    if ((int8_t)selected_colony_tiles_bytes[colony_address + tile_offset] < 0) goto next_survey_tile;
#else
    if ((int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)(colony_address + tile_offset) + 0x0070u)) < 0) goto next_survey_tile;
#endif
#else
        if (current_colony->tiles[worker_index] < 0) goto next_survey_tile;
#endif
      }
      /* @casm form=inc */ ++worked_tiles;
      if (/* @casm form=or */ mask == 0) {
          /* @casm form=inc */ ++worked_unroaded_tiles;
      }
      if (/* @casm form=or */ mask != 0) {
          /* @casm form=inc */ ++worked_road_tiles;
      }
  }
  {
      if (terrain_type > 7) goto next_survey_tile;
      {
          uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
          if (((uint8_t)screen_read_b_result & 64) == 0) goto count_unirrigated_tile;
      }
      /* @casm form=inc */ ++worked_river_tiles;
      goto next_survey_tile;
  }
count_unirrigated_tile:
  {
      /* @casm form=inc */ ++worked_unirrigated_tiles;
  }
next_survey_tile:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_survey_tile:
  {
      int16_t comparison_value = target_population;
      if (worker_index >= comparison_value) goto check_land_capacity;
  }
  {
      int16_t k = worker_index;
      struct Colony *col;
      /* @casm loc=cx init=uninit */ uint16_t cxw;
      int16_t ty;
      int16_t tx;
      ty = (int8_t)colony_y_coords[k];
      col = current_colony;
      /* @casm form=sub-zero */ cxw = col->y;
      ty += cxw;
      colony_y = ty;
      tx = (int8_t)colony_x_coords[k];
      {
        /* @casm loc=cl init=uninit */ uint8_t cx_byte = col->x;
        cxw = cx_byte;
      }
      tx += cxw;
      colony_x = tx;
      if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d(tx, ty)) == 0) goto count_unavailable_tile;
  }
  /* @casm branch=near */ goto inspect_workable_terrain;
count_unavailable_tile:
  {
      /* @casm form=inc */ ++unavailable_land_tiles;
      /* @casm form=inc */ ++candidate_score;
      goto next_survey_tile;
  }
check_land_capacity:
  {
      int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_DOCKS);
      if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto reset_threat_flags;
  }
  {
      unavailable_land_tiles = 0;
  }
reset_threat_flags:
  {
      struct ColonyAiState *colony = ((struct ColonyAiState *)current_colony);
      colony->threat_flags &= 7;
      if ((((struct Colony *)colony)->production_bonus_flags & 16) == 0) goto mark_garrison_need;
      if (((struct Colony *)colony)->population >= 32) goto mark_garrison_need;
      colony->threat_flags |= 16;
      ((struct Colony *)colony)->production_bonus_flags &= 239;
  }
mark_garrison_need:
  {
      if (garrison_shortfall <= 0) goto evaluate_regional_posture;
      ((struct ColonyAiState *)current_colony)->threat_flags |= 64;
  }
/* Set regional military and development priorities. */
evaluate_regional_posture:
  {
      int16_t pop;
      /* @casm loc=cx init=uninit */ int16_t score;
      {
        struct Colony *selected_colony = current_colony;
        pop = (int8_t)selected_colony->population;
        pop += census_alive_count;
        score = pop;
        pop <<= 1;
        pop += score;
        pop >>= 1;
      }
      {
        int16_t nat_off = colony_nation;
        score = nat_off;
        nat_off <<= 1;
        nat_off += score;
        score = pop;
        pop = (int8_t)nation_ai_military_profile_bytes[nat_off];
        score -= pop;
      }
      {
        /* @casm loc=dx init=uninit */ int16_t t_val = turn;
        t_val >>= 7;
        score -= t_val;
        planning_value = score;
      }
      pop += 5;
      score_weight = pop;
      if (garrison_shortfall != 0) {
          /* @casm form=inc */ ++pop;
          score_weight = pop;
      }
  }
  {
      if (colony_priority == 4) {
          /* @casm form=dec */ --score_weight;
      }
  }
  {
      if (colony_priority == 0) {
          planning_value += 2;
      }
  }
  {
      if (colony_priority == 3) {
          /* @casm form=inc */ ++planning_value;
      }
  }
  {
      {
        int16_t q = planning_value / score_weight;
        desired_field_units = q;
      }
      {
        int16_t idx = colony_index;
        if (region_flags_bytes[idx] != 0) goto check_regional_conflict;
        if (colony_priority == 0) goto check_regional_conflict;
        desired_field_units = 0;
      check_regional_conflict:
        /* @casm branch=near */ if ((region_flags_bytes[idx] & 1) == 0) goto compare_field_unit_target;
        if ((region_flags_bytes[idx] & 6) == 0) goto check_regional_attack;
        /* @casm branch=near */ if (colony_nation != 2) goto cap_field_unit_target;
      check_regional_attack:
#ifndef __CASM__
        ; /* C99 requires a statement after a label. */
#endif
        int16_t nat_off = colony_nation;
        nat_off <<= 4;
        /* @casm branch=near */ if ((uint8_t)region_military_by_nation_bytes[idx + nat_off] < 2) goto compare_field_unit_target;
      }
  }
  {
      int16_t loaded_record_offset = colony_nation;
      loaded_record_offset <<= 1;
      int16_t table_value = *(uint16_t *)(nation_war_capacity_bytes + (uint16_t)(loaded_record_offset));
      table_value <<= 1;
      planning_value = table_value;
      if (colony_nation == 2) {
          table_value <<= 1;
          planning_value = table_value;
      }
  }
  {
      int16_t nation_offset = colony_nation;
      nation_offset <<= 4;
      int16_t index = colony_index;
      /* @casm loc=ax form=sub-zero init=uninit */ int16_t available = region_military_by_nation_bytes[index + nation_offset];
      available <<= 2;
      regional_attack_capacity = available;
      if (colony_nation == 2) {
          available <<= 1;
          regional_attack_capacity = available;
      }
  }
  {
      int16_t cid_val;
      {
        int16_t cid = current_colony_id;
        cid_val = (uint8_t)tribe_strength_bytes[cid];
        if (cid_val > planning_value) goto compare_field_unit_target;
        int16_t cid_row = cid;
        cid_row <<= 4;
        cid_val = cid;
        cid = colony_index;
        /* @casm loc=cx init=uninit */ int16_t tile_v = (uint8_t)tribe_region_presence_bytes[cid + cid_row];
        if (tile_v >= regional_attack_capacity) goto compare_field_unit_target;
      }
      cid_val = get_2d_table_word(cid_val, colony_nation);
      if (cid_val > 25) goto mark_regional_conflict;
      if (colony_nation != 2) goto compare_field_unit_target;
  }
mark_regional_conflict:
  {
      {
          int16_t colony_flag_or_set_result = colony_flag_or_set(colony_nation, current_colony_id_plus4, 2);
      }
      goto compare_field_unit_target;
  }
cap_field_unit_target:
  {
      int16_t comparison_value = desired_field_units;
      if (comparison_value > 1) {
          comparison_value = 1;
      }
      desired_field_units = comparison_value;
  }
compare_field_unit_target:
  {
      {
          int16_t comparison_value = field_military_count;
          if (desired_field_units <= comparison_value) goto evaluate_excess_field_units;
      }
      ((struct ColonyAiState *)current_colony)->threat_flags |= 8;
  }
evaluate_excess_field_units:
  {
      int16_t bonus;
      if (desired_field_units <= 1) goto no_extra_field_units;
      bonus = 1;
      /* @casm branch=short pad=nop */ goto compare_field_unit_surplus;
    no_extra_field_units:
      /* @casm form=sub-zero */ bonus = 0;
    compare_field_unit_surplus:
      bonus += desired_field_units;
      if (bonus < field_military_count) {
          ((struct ColonyAiState *)current_colony)->threat_flags |= 4;
      }
  }
  {
      {
          int16_t computed = target_population;
          /* @casm form=dec */ --computed;
          if (computed > candidate_score) goto check_food_tile_ratio;
      }
      if (forest_tiles <= 1) goto check_food_tile_ratio;
      ((struct ColonyAiState *)current_colony)->threat_flags |= 160;
  }
check_food_tile_ratio:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      loaded_population += 3;
      loaded_population >>= 2;
      if (loaded_population <= productive_food_tiles) goto check_improvement_need;
      if (forest_food_tiles == 0) goto check_improvement_need;
      if (forest_tiles <= 1) goto check_improvement_need;
      ((struct ColonyAiState *)selected_colony)->threat_flags |= 160;
  }
check_improvement_need:
  {
      if (worked_unroaded_tiles != 0) goto mark_improvement_need;
      if (worked_unirrigated_tiles == 0) goto load_scout_availability;
  }
mark_improvement_need:
  {
      ((struct ColonyAiState *)current_colony)->threat_flags |= 128;
  }
load_scout_availability:
  {
      {
        struct Colony *selected_colony = current_colony;
        uint16_t loaded_nation = (uint8_t)selected_colony->nation;
        loaded_nation = ovl_13_thunk_2494__far_1A1F_0494(loaded_nation);
        pioneer_available = loaded_nation;
      }
      if ((int8_t)current_colony->population >= 32) goto clear_worker_counts;
      {
        uint8_t step_b = (uint8_t)get_tier_step_size();
        /* @casm loc=cl init=uninit */ uint8_t tier_b = (uint8_t)tier_index;
        tier_b <<= 1;
        step_b += tier_b;
        struct Colony *col = current_colony;
        if ((int8_t)step_b <= (int8_t)col->population) goto clear_worker_counts;
        {
          int16_t pop_w = (int8_t)col->population;
          /* @casm loc=cx init=uninit */ int16_t lim = tier_index;
          lim <<= 1;
          pop_w -= lim;
          lim = target_population;
          lim -= unavailable_land_tiles;
          if (pop_w >= lim) goto clear_worker_counts;
        }
        ((struct ColonyAiState *)col)->threat_flags |= 16;
      }
  }
clear_worker_counts:
  {
      crt_memset_and_labs((uint8_t *)profession_counts, 0, 50);
      crt_memset_and_labs((uint8_t *)occupation_counts, 0, 50);
      worker_index = 0;
      /* @casm branch=short pad=nop */ goto check_profession_census;
  }
read_worker_profession:
  {
      int16_t check_result = get_player_field_40(worker_index);
      profession = check_result;
      int16_t call_result = unit_type_check_c(check_result);
      if (/* @casm form=or */ call_result == 0) {
          profession = PROF_FREE_COLONIST;
      }
  }
  {

      /* @casm form=inc */ ++profession_counts[profession];
      /* @casm form=inc */ ++worker_index;
  }
check_profession_census:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto read_worker_profession;
      {
          int16_t colony_census_result = colony_census();
      }
      /* @casm branch=near */
      if (census_alive_count == 0) goto consider_worker_departure;
  }
  {
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 16) != 0) goto begin_worker_reassignment;
      /* @casm branch=near */ goto consider_worker_departure;
  }
begin_worker_reassignment:
  {
      workers_reassigned = 0;
      worker_index = current_colony->population;
      /* @casm branch=near pad=nop */ goto check_reassignment_restart;
  }
update_reassigned_profession_count:
  {
      if (profession_counts[19] == 0) goto check_pioneer_reassignment;
      /* @casm form=dec */ --profession_counts[19];
  }
check_pioneer_reassignment:
  {
      if (occupation != ASSIGN_PIONEER) goto check_scout_reassignment;
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 128) == 0) goto check_pioneer_priority;
      if (stock_threshold_met == 0) goto reassign_pioneer;
  }
check_pioneer_priority:
  {
      if (colony_priority != 0) goto check_scout_reassignment;
  }
reassign_pioneer:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      {
          int16_t initial_value = 1;
          stock_threshold_met = initial_value;
          workers_reassigned = initial_value;
      }
  }
check_scout_reassignment:
  {
      if (occupation != ASSIGN_SCOUT) goto check_colonist_reassignment;
      if (colony_priority == 0) goto reassign_scout;
      if (current_colony->stock[CARGO_HORSES] >= 52) goto check_colonist_reassignment;
  }
reassign_scout:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      workers_reassigned = 1;
  }
check_colonist_reassignment:
  {
      if (occupation != ASSIGN_FREE_COLONIST) goto next_reassignment_worker;
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      workers_reassigned = 1;
  }
next_reassignment_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_reassignment_restart:
  {
      /* @casm branch=near */
      if (workers_reassigned != 0) goto repeat_worker_reassignment;
  }
  {
      struct Colony *c = current_colony;
      /* @casm loc=cl init=uninit */ int8_t pcl;
      int16_t pw;
      {
        int8_t pb = c->population;
        /* @casm form=wide-copy */ pcl = pb;
        pw = pb;
      }
      pw += census_alive_count;
      if (pw > worker_index) goto check_population_limit;
      /* @casm branch=near */ goto repeat_worker_reassignment;
    check_population_limit:
      if (pcl < 32) goto inspect_worker_occupation;
      /* @casm branch=near */ goto repeat_worker_reassignment;
  }
inspect_worker_occupation:
  {
      occupation = get_colony_status_at_rank(worker_index);
      {
        int16_t prof = get_player_field_40(worker_index);
        profession = prof;
        if (occupation == ASSIGN_SOLDIER) goto check_excess_garrison;
        /* @casm branch=near */
        if (occupation != ASSIGN_DRAGOON) goto check_pioneer_reassignment;
      check_excess_garrison:
        if (garrison_shortfall >= 0) goto check_specialist_reassignment;
        if ((((struct ColonyAiState *)current_colony)->threat_flags & 8) == 0) goto reassign_garrison_worker;
      check_specialist_reassignment:
        prof = unit_type_check_c(prof);
        if (/* @casm form=or */ prof == 0) goto check_threat_reassignment;
      }
      if (profession == PROF_VETERAN_SOLDIER) goto check_threat_reassignment;
      if (profession_counts[19] != 0) goto reassign_garrison_worker;
      if (profession_counts[21] != 0) goto reassign_garrison_worker;
  }
check_threat_reassignment:
  {
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 4) != 0) goto reassign_garrison_worker;
      /* @casm branch=near */ goto check_pioneer_reassignment;
  }
reassign_garrison_worker:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      /* @casm form=inc */ ++garrison_shortfall;
      workers_reassigned = 1;
      ((struct ColonyAiState *)current_colony)->threat_flags &= 251;
      /* @casm branch=near */
      if (profession_counts[21] == 0) goto update_reassigned_profession_count;
  }
  {
      /* @casm form=dec */ --profession_counts[21];
      /* @casm branch=near pad=nop */ goto check_pioneer_reassignment;
  }
repeat_worker_reassignment:
  {
      /* @casm branch=near */
      if (workers_reassigned != 0) goto begin_worker_reassignment;
  }
/* Consider dispatching a worker as a pioneer, scout or military unit. */
consider_worker_departure:
  cbx = current_colony;
  /* @casm branch=near */
  if ((int8_t)cbx->population <= 1) goto refresh_colony_census;
  departure_occupation = ASSIGN_FREE_COLONIST;
  detach_worker = 0;
  if (cbx->stock[CARGO_HORSES] < 102) goto consider_random_patrol;
  if ((int8_t)cbx->population >= 10) goto consider_scout_departure_first;
  acc = get_tier_step_size();
  cbx = current_colony;
  if ((int8_t)acc > (int8_t)cbx->population) goto consider_random_patrol;
consider_scout_departure_first:
  if ((((struct ColonyAiState *)cbx)->threat_flags & 16) != 0) goto consider_random_patrol;
  departure_occupation = ASSIGN_SCOUT;
  detach_worker = 1;
consider_random_patrol:
  if (colony_priority != 0) goto no_scout_or_patrol;
  if ((int8_t)cbx->population <= 10) goto no_scout_or_patrol;
  {
      {
        int16_t random_in_range_result = random_in_range(0, 3);
        if (/* @casm form=or */ random_in_range_result != 0) goto no_scout_or_patrol;
      }
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 16) != 0) goto no_scout_or_patrol;
      pioneer_or_patrol_needed = 1;
      /* @casm branch=short pad=nop */ goto check_pioneer_supply;
  }
no_scout_or_patrol:
  {
      pioneer_or_patrol_needed = 0;
  }
check_pioneer_supply:
  {
      if (pioneer_or_patrol_needed == 0) goto consider_military_departure;
      int16_t bx_value;
      bx_value = colony_nation * 19;
      if ((uint8_t)nation_scout_count_bytes[bx_value] != 0) goto consider_military_departure;
  }
  {
      if (pioneer_available == 0) goto consider_military_departure;
      if (current_colony->stock[CARGO_TOOLS] < 20) goto consider_military_departure;
      departure_occupation = ASSIGN_PIONEER;
      detach_worker = 1;
  }
consider_military_departure:
  {
      struct ColonyAiState *ai = ((struct ColonyAiState *)current_colony);
      if ((ai->threat_flags & 72) != 0) goto check_military_equipment;
      if (pioneer_or_patrol_needed == 0) goto check_departure_choice;
    check_military_equipment:
      if (((struct Colony *)ai)->stock[CARGO_MUSKETS] < 50) goto check_departure_choice;
      departure_occupation = ASSIGN_SOLDIER;
      if (((struct Colony *)ai)->stock[CARGO_HORSES] < 52) goto enable_worker_departure;
      departure_occupation = ASSIGN_DRAGOON;
    enable_worker_departure:
      detach_worker = 1;
  }
check_departure_choice:
  {
      /* @casm branch=near */
      if (detach_worker == 0) goto refresh_colony_census;
  }
  {
      int16_t copied_value = departure_occupation;
      departure_profession = copied_value;
      if (copied_value == 23) {
          departure_profession = PROF_VETERAN_SOLDIER;
      }
  }
  {
      int16_t check_result = -1;
      best_candidate_score = check_result;
      candidate_occupation = check_result;
      worker_index = 0;
      goto check_departure_worker;
    check_departing_specialist:
      check_result = unit_type_check_c(check_result);
      if (/* @casm form=or */ check_result != 0) goto check_soldier_preference;
      /* @casm form=inc */ ++candidate_score;
      /* @casm branch=short pad=nop */ goto score_indentured_worker;
    check_soldier_preference:
      if (departure_profession != PROF_VETERAN_SOLDIER) goto score_indentured_worker;
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 64) != 0) goto score_indentured_worker;
      candidate_score = -99;
    score_indentured_worker:
      if (profession == PROF_INDENTURED_SERVANT) {
          /* @casm form=inc */ ++candidate_score;
      }
      if (profession == PROF_PETTY_CRIMINAL) {
          candidate_score += 2;
      }
      if (profession != PROF_INDIAN_CONVERT) goto compare_departure_score;
    next_departure_worker:
      /* @casm form=inc */ ++worker_index;
    check_departure_worker:
      {
        struct Colony *selected_colony = current_colony;
        check_result = (int8_t)selected_colony->population;
        if (check_result <= worker_index) goto check_selected_departure_worker;
      }
      candidate_score = 0;
      check_result = get_player_field_40(worker_index);
      profession = check_result;
      if (check_result != departure_profession) goto check_departing_specialist;
      candidate_score = 4;
      /* @casm branch=short pad=nop */ goto score_indentured_worker;
    compare_departure_score:
      check_result = best_candidate_score;
      if (candidate_score < check_result) goto next_departure_worker;
      check_result = candidate_score;
      best_candidate_score = check_result;
      check_result = worker_index;
      candidate_occupation = check_result;
      /* @casm branch=short pad=nop */ goto next_departure_worker;
  }
check_selected_departure_worker:
  {
      if (candidate_occupation < 0) goto refresh_colony_census;
      {
          int16_t unit_type_check_c_result = unit_type_check_c(profession);
          if (/* @casm form=or */ unit_type_check_c_result == 0) goto assign_departure_occupation;
      }
  }
  {
      {
          int16_t comparison_value = profession;
          if (departure_profession == comparison_value) goto assign_departure_occupation;
      }
      {
          int16_t set_player_field_40_result = set_player_field_40(candidate_occupation, 28);
      }
  }
assign_departure_occupation:
  {
      int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(candidate_occupation, departure_occupation);
  }
refresh_colony_census:
  {
      {
        int16_t colony_census_result = colony_census();
      }
      {
        int16_t loaded_record_offset = colony_nation;
        /* @casm form=shift-add */ loaded_record_offset *= 3;
        {
          int16_t val = (int8_t)nation_ai_profile_bytes[loaded_record_offset];
          /* @casm form=inc */ ++val;
          /* @casm form=inc */ ++val;
          val *= 50;
#ifdef __CASM__
          loaded_record_offset = (int16_t)current_colony;
          if (val <= ((struct Colony *)loaded_record_offset)->stock[CARGO_MUSKETS]) goto disable_musket_import;
#else
          if (val <= current_colony->stock[CARGO_MUSKETS]) goto disable_musket_import;
#endif
        }
      }
      {
        int16_t val = 1;
        goto update_musket_import;
      disable_musket_import:
        /* @casm form=sub-zero */ val = 0;
      update_musket_import:
        select_colony_import_veneer(CARGO_MUSKETS, val);
      }
      {
        struct ColonyAiState *ai = ((struct ColonyAiState *)current_colony);
        {
          int16_t flag_v;
          if (ai->import_cargo == 15) {
            flag_v = 1;
          } else {
            /* @casm form=sub-zero */ flag_v = 0;
          }
          importing_muskets = flag_v;
        }
        if (((struct Colony *)ai)->stock[CARGO_GOODS] >= 100) goto disable_trade_goods_import;
        {
          int16_t loaded_source_offset = colony_nation;
          loaded_source_offset <<= 4;
          if (trade_goods_price_bytes[loaded_source_offset] > 3) goto disable_trade_goods_import;
        }
        if ((ai->reserved_1c & 32) == 0) goto disable_trade_goods_import;
        worker_count = 1;
        /* @casm branch=short pad=nop */ goto update_trade_goods_import;
      disable_trade_goods_import:
        worker_count = 0;
      }
    update_trade_goods_import:
      select_colony_import_veneer(CARGO_GOODS, worker_count);
      {
        int16_t arg_v;
        if (current_colony->stock[CARGO_HORSES] >= 50) goto disable_horse_import;
        arg_v = 1;
        /* @casm branch=short pad=nop */ goto update_horse_import;
      disable_horse_import:
        /* @casm form=sub-zero */ arg_v = 0;
      update_horse_import:
        select_colony_import_veneer(CARGO_HORSES, arg_v);
      }
  }
  {
      if (stock_threshold_met != 0) goto disable_tool_import;
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 128) == 0) goto disable_tool_import;
      import_tools = 1;
      goto update_tool_import;
  }
disable_tool_import:
  {
      import_tools = 0;
  }
update_tool_import:
  {
      select_colony_import_veneer(CARGO_TOOLS, import_tools);
      if (garrison_shortfall <= 0) goto check_garrison_import;
      if (current_colony->stock[CARGO_MUSKETS] < 50) goto enable_musket_import;
    check_garrison_import:
      {
        struct ColonyAiState *colony = ((struct ColonyAiState *)current_colony);
        if (colony->garrison_target != 1) goto check_patrol_import;
        if (((struct Colony *)colony)->stock[CARGO_MUSKETS] >= 50) goto check_patrol_import;
        if (colony->import_cargo != 14) goto enable_musket_import;
      check_patrol_import:
        if ((colony->threat_flags & 8) == 0) goto check_existing_musket_import;
        if (((struct Colony *)colony)->stock[CARGO_MUSKETS] >= 50) goto check_existing_musket_import;
        if (colony->import_cargo != 14) goto enable_musket_import;
      check_existing_musket_import:
        if (importing_muskets == 0) goto clear_musket_import;
        if (colony->import_cargo != 15) goto clear_musket_import;
      }
    enable_musket_import:
      construction_group = 1;
      /* @casm branch=short pad=nop */ goto select_musket_import;
    clear_musket_import:
      construction_group = 0;
  }
select_musket_import:
  {
      select_colony_import_veneer(CARGO_MUSKETS, construction_group);
      if (garrison_shortfall != 0) goto refresh_tile_bonus_cache;
      {
        struct Colony *col = current_colony;
        if (col->stock[CARGO_MUSKETS] < 200) goto refresh_tile_bonus_cache;
        {
#ifdef __CASM__
          int16_t loaded_source_offset = ovl14_current_nation_offset;
          #ifdef __CASM__
if (nation_overflow_batches_bytes[loaded_source_offset] >= 20) goto refresh_tile_bonus_cache;
          /* @casm form=inc */ ++nation_overflow_batches_bytes[loaded_source_offset];
#else
          if (*casm_ds_u8_ptr((uint16_t)((uint16_t)loaded_source_offset + 0x0049u)) >= 20u) goto refresh_tile_bonus_cache;
          ++(*casm_ds_u8_ptr((uint16_t)((uint16_t)loaded_source_offset + 0x0049u)));
#endif
#else
          uint16_t offset = (uint16_t)(ovl14_current_nation_offset + 0x49);
          uint8_t batches = dos_ds_load8(offset);
          if (batches >= 20) goto refresh_tile_bonus_cache;
          dos_ds_store8(offset, (uint8_t)(batches + 1));
#endif
        }
        col->stock[CARGO_MUSKETS] -= 50;
      }
  }
refresh_tile_bonus_cache:
  tile_bonus_cache_valid = 0;
  {
      int16_t build_tile_bonus_cache_result = build_tile_bonus_cache();
  }
  cbx = current_colony;
  if ((((struct ColonyAiState *)cbx)->threat_flags & 128) != 0) goto check_dispatch_refit;
  {
      int16_t tv = (int16_t)turn;
      /* @casm loc=cx init=uninit */ int16_t ten = 10;
      /* @casm loc=dx init=uninit */ int16_t rem = tv % ten;
      if (/* @casm form=or */ rem != 0) goto initialize_dispatch_result;
  }
check_dispatch_refit:
  if (stock_threshold_met != 0) goto initialize_dispatch_result;
  {
      uint16_t nb = cbx->nation;
      nb <<= 4;
      {
        uint8_t twenty = 20;
        uint16_t cost;
        cost = twenty * tools_price_bytes[nb];
        tool_purchase_cost = cost;
        {
          int32_t c32 = (int16_t)cost;
#ifdef __CASM__
          struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
          struct Nation *n = current_nation;
#endif
          if (c32 > (int32_t)n->gold) goto initialize_dispatch_result;
          n->gold -= c32;
        }
      }
  }
  {
      ovl_04_thunk_1C14__far_191F_0C14(14, 20);
      current_colony->stock[CARGO_TOOLS] += 20;
      stock_threshold_met = 1;
  }
initialize_dispatch_result:
  {
      unit_departed = 0;
      if (stock_threshold_met == 0) goto check_improvement_dispatch;
      {
        int16_t tv = (int16_t)turn;
        /* @casm loc=cx init=uninit */ int16_t seven = 7;
        /* @casm loc=dx init=uninit */ int16_t rem = tv % seven;
        if (/* @casm form=or */ rem != 0) goto check_improvement_dispatch;
      }
  }
  {
      if (/* @casm form=or */ try_dispatch_colony_unit_veneer() == 0) goto check_improvement_dispatch;
      {
        struct Colony *selected_colony = current_colony;
        int16_t stock = selected_colony->stock[CARGO_TOOLS];
        if (/* @casm form=imm16 */ stock > 20) {
            stock = 20;
        }
        selected_colony->stock[CARGO_TOOLS] -= stock;
        ((struct ColonyAiState *)selected_colony)->dispatch_counter = 0;
      }
      unit_departed = 1;
  }
check_improvement_dispatch:
  {
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 128) != 0) goto check_improvement_tools;
      /* @casm branch=near */ goto begin_worker_assignment;
  }
check_improvement_tools:
  {
      /* @casm branch=near */
      if (stock_threshold_met == 0) goto begin_worker_assignment;
  }
  {
      int16_t tv = (int16_t)turn;
      /* @casm loc=cx init=uninit */ int16_t seven = 7;
      /* @casm loc=dx init=uninit */ int16_t rem = tv % seven;
      if (/* @casm form=or */ rem != 0) goto initialize_improvement_search;
  }
  /* @casm branch=near */ goto begin_worker_assignment;
/* Choose a tile where a dispatched unit can improve production. */
initialize_improvement_search:
  {
      {
          int16_t initial_value = -1;
          candidate_occupation = initial_value;
          best_candidate_score = initial_value;
      }
      work_slot = 0;
      goto check_improvement_tile;
  }
evaluate_worked_tile:
  {
      /* @casm loc=si init=uninit */ int16_t k = work_slot;
#ifdef __CASM__
      #ifdef __CASM__
if ((int8_t)selected_colony_tiles_bytes[(uint16_t)cbx + k] < 0) goto check_road_improvement;
#else
if ((int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)cbx + (uint16_t)k + 0x0070u)) < 0) goto check_road_improvement;
#endif
#else
      if (cbx->tiles[k] < 0) goto check_road_improvement;
#endif
      acc = get_colony_status_at_rank((int8_t)cbx->tiles[k]);
      occupation = acc;
      if (/* @casm form=imm16 */ acc >= 4) goto check_tile_road_bonus;
  }
  {
      uint8_t r = screen_read_b(colony_x, colony_y);
      /* @casm form=share-tail */ if ((r & 64) != 0) goto check_road_improvement;
      /* @casm pad=nop */ goto double_improvement_score;
  }
check_tile_road_bonus:
  {
      uint8_t r = screen_read_b(colony_x, colony_y);
      if ((r & TILE_FLAG_ROAD_OR_RIVER) != 0) goto check_road_improvement;
  }
double_improvement_score:
  tile_score <<= 1;
check_road_improvement:
  {
      uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
      if (((uint8_t)screen_read_b_result & TILE_FLAG_ROAD_OR_RIVER) != 0) goto check_river_improvement;
      /* @casm branch=near */ goto evaluate_tile_owner;
  }
check_river_improvement:
  {
      uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
      if (((uint8_t)screen_read_b_result & 64) != 0) goto next_improvement_tile;
      /* @casm branch=near */ goto evaluate_tile_owner;
  }
next_improvement_tile:
  {
      /* @casm form=inc */ ++work_slot;
  }
check_improvement_tile:
  {
      {
          int16_t comparison_value = target_population;
          if (work_slot < comparison_value) goto inspect_improvement_tile;
      }
      /* @casm branch=near */ goto check_selected_improvement;
  }
inspect_improvement_tile:
  {
      /* @casm loc=bx init=uninit */ int16_t loaded_record_offset = work_slot;
      int16_t dy = (int8_t)colony_y_coords[loaded_record_offset];
      /* @casm loc=si init=uninit */ struct Colony *selected_colony = current_colony;
      /* @casm loc=cx form=sub-zero init=uninit */ uint16_t colony_coordinate = selected_colony->y;
      /* @casm loc=dx init=uninit */ int16_t orig_dy = dy;
      dy += (int16_t)colony_coordinate;
      colony_y = dy;
      colony_coordinate = (uint16_t)dy;
      dy = (int8_t)colony_x_coords[loaded_record_offset];
      loaded_record_offset = dy;
      /* @casm form=inc */ ++dy;
      /* @casm form=inc */ ++dy;
      tile_x = dy;
      /* @casm form=inc */ ++orig_dy;
      /* @casm form=inc */ ++orig_dy;
      tile_y = orig_dy;
      {
        uint16_t zx;
        if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d((colony_x = (loaded_record_offset += (zx = selected_colony->x))), (int16_t)colony_coordinate)) == 0) goto next_improvement_tile;
      }
  }
  {
      int16_t check_tile_is_ocean_result = check_tile_is_ocean(colony_x, colony_y);
      if (/* @casm form=or */ check_tile_is_ocean_result != 0) goto next_improvement_tile;
  }
  {
      /* @casm loc=si init=uninit */ int16_t row_offset = tile_x;
      /* @casm form=shift-add */ row_offset *= 5;
      /* @casm loc=bx init=uninit */ int16_t column_offset = tile_y;
      if (tile_bonus_cache_bytes[row_offset + column_offset] != 0) goto next_improvement_tile;
  }
  {
      terrain_type = get_terrain_type_ex(colony_x, colony_y);
      tile_resource = get_tile_resource_type(colony_x, colony_y);
      {
          /* @casm loc=bx init=uninit */ int16_t loaded_record_offset = terrain_type;
          loaded_record_offset <<= 4;
          int16_t table_value = (uint8_t)terrain_base_score_bytes[loaded_record_offset];
          tile_score = table_value;
      }
      if (tile_resource == -1) goto check_forest_improvement;
      {
        /* @casm loc=bx init=uninit */ int16_t res = tile_resource;
        uint8_t table_byte = (uint8_t)resource_bonus_score_bytes[res];
        tile_score = ((uint16_t)table_byte);
      }
  }
check_forest_improvement:
  cbx = current_colony;
  if ((((struct ColonyAiState *)cbx)->threat_flags & 32) != 0) goto check_improvable_terrain;
  /* @casm branch=near */ goto evaluate_worked_tile;
check_improvable_terrain:
  {
      /* @casm branch=near */
      if (terrain_type < 8) goto evaluate_worked_tile;
  }
  {
      /* @casm branch=near */
      if (terrain_type >= 24) goto evaluate_worked_tile;
  }
  {
      tile_score <<= 1;
  }
evaluate_tile_owner:
  {
      int16_t v;
      {
        /* @casm loc=si init=uninit */ int16_t loaded_source_offset = tile_x;
        /* @casm form=shift-add */ loaded_source_offset *= 5;
        /* @casm loc=bx init=uninit */ int16_t loaded_record_offset = tile_y;
        v = (int8_t)tile_owner_grid_a[loaded_source_offset + loaded_record_offset];
      }
      tile_owner = v;
      if (/* @casm form=or */ v < 0) goto compare_improvement_score;
      v = get_2d_table_word(v, colony_nation);
      relation_value = v;
      /* @casm form=imm16 */ v -= 4;
      v = -v;
      relation_value = v;
      if (tile_resource != -1) {
          relation_value <<= 1;
      }
  }
  {
      /* @casm loc=bx init=uninit */ int16_t loaded_record_offset = colony_index;
      if ((region_flags_bytes[loaded_record_offset] & 1) == 0) goto check_claim_affordability;
      /* @casm loc=bx init=uninit */ struct Colony *colony = current_colony;
      if ((colony->production_bonus_flags & 32) != 0) goto check_claim_affordability;
      if ((((struct ColonyAiState *)colony)->threat_flags & 32) != 0) goto increase_claim_penalty;
      /* @casm branch=near */ goto next_improvement_tile;
  }
increase_claim_penalty:
  {
      relation_value <<= 1;
  }
check_claim_affordability:
  {
#ifdef __CASM__
      /* @casm loc=bx init=uninit */ struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
      /* @casm loc=bx init=uninit */ struct Nation *n = current_nation;
#endif
      if ((int32_t)n->gold >= 2000) goto low_claim_penalty;
  }
  acc = relation_value;
  acc <<= 1;
  goto apply_claim_penalty;
low_claim_penalty:
  acc = relation_value;
  acc >>= 1;
apply_claim_penalty:
  tile_score -= acc;
compare_improvement_score:
  {
      {
          int16_t comparison_value = best_candidate_score;
          if (tile_score > comparison_value) goto select_improvement_tile;
      }
      /* @casm branch=near */ goto next_improvement_tile;
  }
select_improvement_tile:
  {
      {
          int16_t copied_value = tile_score;
          best_candidate_score = copied_value;
      }
      {
          int16_t copied_value = work_slot;
          candidate_occupation = copied_value;
      }
      /* @casm branch=near */ goto next_improvement_tile;
  }
check_selected_improvement:
  {
      /* @casm branch=near */
      if (candidate_occupation < 0) goto begin_worker_assignment;
  }
  {
      /* @casm loc=bx init=uninit */ int16_t loaded_record_offset = candidate_occupation;
      int16_t table_value = (int8_t)colony_x_coords[loaded_record_offset];
      /* @casm loc=si init=uninit */ struct Colony *selected_colony = current_colony;
      /* @casm loc=cx form=sub-zero init=uninit */ uint16_t colony_coordinate = selected_colony->x;
      table_value += colony_coordinate;
      colony_x = table_value;
      table_value = (int8_t)colony_y_coords[loaded_record_offset];
      colony_coordinate = selected_colony->y;
      table_value += colony_coordinate;
      colony_y = table_value;
  }
  {
      dispatch_site_allowed = 1;
      work_slot = 0;
  }
inspect_adjacent_owner:
  {
      /* @casm loc=bx init=uninit */ int16_t k = work_slot;
      int16_t tribe;
      tribe = (/* @casm order=rtl */ check_tile_has_tribe((tile_x = (acc2 = (int8_t)x_offsets[k] + colony_x)), (tile_y = (acc = (int8_t)y_offsets[k] + colony_y))));
      colony_nation = tribe;
      if (/* @casm form=or */ tribe < 0) goto next_adjacent_owner;
      if (/* @casm form=imm16 */ tribe >= 4) goto next_adjacent_owner;
      {
        int16_t rec = tribe * 52;
        if (player_control_bytes[rec] != 0) goto next_adjacent_owner;
      }
  }
  dispatch_site_allowed = 0;
next_adjacent_owner:
  {
      /* @casm form=inc */ ++work_slot;
      if (work_slot < 8) goto inspect_adjacent_owner;
      {
        int16_t check_tile_has_tribe_result = check_tile_has_tribe(colony_x, colony_y);
        /* @casm loc=bx init=uninit */ struct Colony *selected_colony = current_colony;
        /* @casm loc=cx init=uninit */ uint16_t loaded_nation = (uint8_t)selected_colony->nation;
        if (loaded_nation != (uint16_t)check_tile_has_tribe_result) goto check_dispatch_site;
      }
      dispatch_site_allowed = 1;
  }
check_dispatch_site:
  {
      /* @casm branch=near */
      if (dispatch_site_allowed == 0) goto begin_worker_assignment;
  }
  {
      int16_t get_terrain_type_ex_result = get_terrain_type_ex(colony_x, colony_y);
      /* @casm loc=bx init=uninit */ int16_t record_offset = get_terrain_type_ex_result;
      terrain_type = record_offset;
      record_offset <<= 4;
      get_terrain_type_ex_result = (uint8_t)terrain_dispatch_cost_bytes[record_offset];
      /* @casm form=inc */ ++get_terrain_type_ex_result;
      /* @casm form=inc */ ++get_terrain_type_ex_result;
      candidate_score = get_terrain_type_ex_result;
      if (terrain_type < 8) goto check_dispatch_forest_range;
      if (terrain_type < 16) goto check_clear_forest_flag;
  }
check_dispatch_forest_range:
  {
      if (terrain_type < 16) goto keep_forest;
      if (terrain_type >= 24) goto keep_forest;
  }
check_clear_forest_flag:
  {
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 32) == 0) goto keep_forest;
      clear_forest = 1;
      goto adjust_forest_cost;
  }
keep_forest:
  {
      clear_forest = 0;
  }
adjust_forest_cost:
  {
      if (clear_forest != 0) {
          candidate_score += 2;
      }
  }
  {
      uint8_t loaded_byte = (uint8_t)candidate_score;
      cbx = current_colony;
      if (((struct ColonyAiState *)cbx)->dispatch_counter >= (int8_t)loaded_byte) goto create_improvement_unit;
  }
  {
      /* @casm branch=near */ goto begin_worker_assignment;
  }
create_improvement_unit:
  acc = (/* @casm order=rtl */ ovl_07_thunk_1A20__far_191F_0A20(dispatch_unit_type, colony_x, colony_y, cbx->nation, 0));
  unit_index = acc;
#ifndef __CASM__
  if (acc < 0) goto begin_worker_assignment;
#endif
  {
      int16_t uo = acc * UNIT_STRIDE;
      unit_aux_bytes[uo] = 99;
  }
  if (clear_forest == 0) goto inspect_target_occupation;
  (/* @casm form=shared-call-anchor */ ovl_08_thunk_11C2__far_191F_01C2(acc));
  goto mark_unit_departed;
inspect_target_occupation:
  {
      occupation = -1;
      {
#ifdef __CASM__
        /* @casm loc=bx init=uninit */ uint16_t colony_address = (uint16_t)current_colony;
        int16_t tile_offset = candidate_occupation;
    #ifdef __CASM__
    if ((int8_t)selected_colony_tiles_bytes[colony_address + tile_offset] < 0) goto check_irrigation_assignment;
#else
    if ((int8_t)*casm_ds_u8_ptr((uint16_t)((uint16_t)(colony_address + tile_offset) + 0x0070u)) < 0) goto check_irrigation_assignment;
#endif
        occupation = get_colony_status_at_rank((int8_t)((struct Colony *)colony_address)->tiles[tile_offset]);
#else
        int16_t tile_offset = candidate_occupation;
        if (current_colony->tiles[tile_offset] < 0) goto check_irrigation_assignment;
        occupation = get_colony_status_at_rank(current_colony->tiles[tile_offset]);
#endif
      }
  }
check_irrigation_assignment:
  {
      if (occupation < 0) goto check_road_assignment;
      if (occupation >= 4) goto check_road_assignment;
      {
          uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
          if (((uint8_t)screen_read_b_result & 64) != 0) goto check_road_assignment;
      }
  }
dispatch_irrigation_unit:
  (/* @casm form=shared-call */ ovl_08_thunk_11C2__far_191F_01C2(unit_index));
  goto mark_unit_departed;
check_road_assignment:
  {
      if (occupation < 4) goto check_terrain_improvement;
      {
          uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
          if (((uint8_t)screen_read_b_result & TILE_FLAG_ROAD_OR_RIVER) == 0) goto dispatch_road_unit;
      }
  }
check_terrain_improvement:
  {
      if (terrain_type < 2) goto check_target_road;
      if (terrain_type > 7) goto check_target_road;
      {
          uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
          if (((uint8_t)screen_read_b_result & 64) != 0) goto finalize_improvement_unit;
      }
      /* @casm branch=short pad=nop */ goto dispatch_irrigation_unit;
  }
check_target_road:
  {
      uint8_t screen_read_b_result = screen_read_b(colony_x, colony_y);
      if (((uint8_t)screen_read_b_result & TILE_FLAG_ROAD_OR_RIVER) != 0) goto finalize_improvement_unit;
  }
dispatch_road_unit:
  (/* @casm form=shared-call-keep-sp */ ovl_08_thunk_1216__far_191F_0216(unit_index));
mark_unit_departed:
  unit_departed = 1;
finalize_improvement_unit:
  {
      ovl_07_thunk_1A06__far_191F_0A06();
      if (unit_departed == 0) goto begin_worker_assignment;
      {
        /* @casm loc=bx init=uninit */ struct Colony *selected_colony = current_colony;
        int16_t stock = selected_colony->stock[CARGO_TOOLS];
        if (/* @casm form=imm16 */ stock > 20) {
            stock = 20;
        }
        selected_colony->stock[CARGO_TOOLS] -= stock;
        ((struct ColonyAiState *)selected_colony)->dispatch_counter = 0;
      }
  }
/* Rebuild assignments, giving food and specialist labor priority. */
begin_worker_assignment:
  {
      worker_index = 0;
      /* @casm branch=short pad=nop */ goto check_worker_assignment;
  }
load_worker_assignment:
  {
      int16_t prof = get_player_field_40(worker_index);
      int16_t wi2 = worker_index;
      wi2 <<= 1;
      *(int16_t *)((uint8_t *)worker_professions + wi2) = prof;
      /* @casm form=sub-zero */ prof = 0;
      *(int16_t *)((uint8_t *)worker_assigned + wi2) = prof;
      set_state_nibble(worker_index, prof);
  }
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      /* @casm form=inc */ ++worker_index;
  }
check_worker_assignment:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto load_worker_assignment;
      worker_index = 0;
  }
reset_production_availability:
  {
#ifdef __CASM__
      uint16_t colony_address = (uint16_t)current_colony;
      int16_t tile_offset = worker_index;
  #ifdef __CASM__
    selected_colony_tiles_bytes[colony_address + tile_offset] = 255;
#else
    *casm_ds_u8_ptr((uint16_t)((uint16_t)(colony_address + tile_offset) + 0x0070u)) = 255u;
#endif
#else
      current_colony->tiles[worker_index] = -1;
#endif
  }
  {
      /* @casm form=inc */ ++worker_index;
      if (worker_index < 20) goto reset_production_availability;
      worker_index = 0;
  }
inspect_production_availability:
  {
      {
        int16_t r = check_can_produce(worker_index);
        production_available[worker_index] = r;
      }
      /* @casm form=inc */ ++worker_index;
      if (worker_index < 19) goto inspect_production_availability;
#ifdef __CASM__
      (/* @casm order=rtl */ crt_memset_and_labs((uint8_t *)((uint16_t)current_colony + 112), -1, 20));
#else
      crt_memset_and_labs((uint8_t *)current_colony->tiles, -1, 20);
#endif
      {
        int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
      }
      {
        struct Colony *selected_colony = current_colony;
        {
          int16_t pop = (int8_t)selected_colony->population;
          /* @casm loc=cx init=uninit */ int16_t lim = target_population;
          lim <<= 1;
          if (pop < lim) {
            pop = 1;
          } else {
            /* @casm form=sub-zero */ pop = 0;
          }
          low_population = pop;
        }
        if (selected_colony->stock[CARGO_HORSES] <= 1) goto no_horse_shortage;
        {
          int16_t lim = storage_limit;
          if (selected_colony->stock[CARGO_HORSES] >= lim) goto no_horse_shortage;
        }
        stock_shortage = 1;
        goto evaluate_food_need;
      no_horse_shortage:
        stock_shortage = 0;
      evaluate_food_need:
        if (low_population != 0) goto require_food;
        if (stock_shortage == 0) goto no_extra_food_needed;
      require_food:
        needs_food = 1;
        goto check_food_reserve;
      no_extra_food_needed:
        needs_food = 0;
      check_food_reserve:
        if (needs_food != 0) goto begin_existing_assignment_scan;
        if (selected_colony->stock[CARGO_FOOD] < 75) goto begin_existing_assignment_scan;
        /* @casm branch=near */ goto enable_ai_colony_assignment;
      }
  }
begin_existing_assignment_scan:
  {
      worker_index = 0;
      /* @casm branch=short pad=nop */ goto check_existing_assignment;
  }
keep_existing_assignment:
  {

      worker_assigned[worker_index] = 1;
      int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
  }
next_existing_assignment:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_existing_assignment:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto check_existing_food_capacity;
      /* @casm branch=near */ goto begin_food_assignment_passes;
  }
check_existing_food_capacity:
  {
      if (low_population != 0) goto inspect_existing_profession;
      {
          int16_t comparison_value = cap_table[CARGO_FOOD];
          if (prod_delta_table[CARGO_FOOD] <= comparison_value) goto inspect_existing_profession;
      }
      /* @casm branch=near */
      if (stock_shortage == 0) goto begin_food_assignment_passes;
  }
inspect_existing_profession:
  {
      int16_t o = worker_index;
      o <<= 1;
      if (*(int16_t *)((uint8_t *)worker_assigned + o) != 0) goto next_existing_assignment;
  }
  {
      int16_t o = worker_index;
      o <<= 1;
      if (*(int16_t *)((uint8_t *)worker_professions + o) == 0) goto reassign_existing_worker;
      if (*(int16_t *)((uint8_t *)worker_professions + o) != 8) goto next_existing_assignment;
  }
  {
      int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_DOCKS);
      if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto next_existing_assignment;
  }
reassign_existing_worker:
  {
      {
        int16_t call_result = (/* @casm order=rtl */ reassign_colony_tiles(worker_index, worker_professions[worker_index]));
        if (/* @casm form=or */ call_result != 0) goto next_existing_assignment;
      }
      /* @casm branch=near */
      if (worker_assignment_best_yield >= 3) goto keep_existing_assignment;
  }
clear_existing_assignment:
  {
      {
          int16_t clear_tile_for_cargo_result = clear_tile_for_cargo(worker_index);
      }
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
  }
enable_ai_colony_assignment:
  {
      ai_colony_active_flag = 1;
      if (unavailable_land_tiles == 0) goto check_population_target;
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      /* @casm loc=cx init=uninit */ int16_t loaded_count = target_population;
      loaded_count -= unavailable_land_tiles;
      if (loaded_count > loaded_population) goto check_population_target;
  }
  {
      /* @casm branch=near */ goto initialize_lumber_planning;
  }
check_population_target:
  {
      int16_t get_tier_step_size_result = get_tier_step_size();
      struct Colony *selected_colony = current_colony;
      if ((int8_t)get_tier_step_size_result > (int8_t)selected_colony->population) goto initialize_food_assignment_search;
      /* @casm branch=near */ goto initialize_lumber_planning;
  }
initialize_food_assignment_search:
  {
      {
          int16_t initial_value = -1;
          best_candidate_score = initial_value;
          candidate_occupation = initial_value;
      }
      worker_index = 0;
      /* @casm branch=near pad=nop */ goto check_best_food_worker;
  }
begin_food_assignment_passes:
  {
      assignment_pass = 0;
      /* @casm branch=near pad=nop */ goto check_food_assignment_passes;
  }
no_food_surplus:
  /* @casm form=sub-zero */ acc = 0;
record_food_surplus:
  planning_value = acc;
  {
      int16_t call_result = (/* @casm order=rtl */ unit_type_check_c(worker_professions[worker_index]));
      if (/* @casm form=or */ call_result == 0) goto evaluate_food_worker_preference;
      if (planning_value == 0) goto check_food_assignment_pass;
  }
next_food_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_food_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t v = (int8_t)selected_colony->population;
      if (v > worker_index) goto inspect_food_overflow;
      /* @casm branch=near */ goto next_food_assignment_pass;
    inspect_food_overflow:
      if (overflow_table[CARGO_FOOD] == 0) goto check_extra_food_assignment;
      v = overflow_table[CARGO_FOOD];
      v <<= 4;
      if (selected_colony->stock[CARGO_FOOD] <= v) goto inspect_unassigned_food_worker;
    check_extra_food_assignment:
      /* @casm branch=near */
      if (needs_food == 0) goto next_food_assignment_pass;
    inspect_unassigned_food_worker:
      if (worker_assigned[worker_index] != 0) goto next_food_worker;
      v = overflow_table[CARGO_FOOD];
      v <<= 4;
      if (selected_colony->stock[CARGO_FOOD] <= v) goto no_food_surplus;
      acc = 1;
      goto record_food_surplus;
  }
check_food_assignment_pass:
  {
      if (assignment_pass == 0) goto next_food_worker;
  }
evaluate_food_worker_preference:
  {
      if (planning_value == 0) goto try_food_assignment;
      if (assignment_pass != 0) goto try_food_assignment;
      {
          if (worker_professions[worker_index] != 27) goto next_food_worker;
      }
  }
try_food_assignment:
  {
      int16_t reassign_colony_tiles_result = reassign_colony_tiles(worker_index, -1);
      if (/* @casm form=or */ reassign_colony_tiles_result == 0) goto check_food_assignment_yield;
      /* @casm branch=near */ goto next_food_worker;
    check_food_assignment_yield:
      /* @casm branch=near */
      if (worker_assignment_best_yield < 3) goto clear_existing_assignment;
      if (planning_value == reassign_colony_tiles_result) goto accept_food_assignment;
      /* @casm branch=near */
      if (worker_assignment_best_yield < 5) goto clear_existing_assignment;
  }
accept_food_assignment:
  {

      worker_assigned[worker_index] = 1;
      {
          int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
      }
      /* @casm branch=near pad=nop */ goto next_food_worker;
  }
next_food_assignment_pass:
  {
      /* @casm form=inc */ ++assignment_pass;
  }
check_food_assignment_passes:
  {
      /* @casm branch=near */
      if (assignment_pass >= 2) goto enable_ai_colony_assignment;
  }
  {
      worker_index = 0;
      /* @casm branch=near pad=nop */ goto check_food_worker;
  }
inspect_best_food_worker:
  {

      if (worker_assigned[worker_index] != 0) goto next_best_food_worker;
      int16_t reassign_colony_tiles_result = reassign_colony_tiles(worker_index, -2);
      if (/* @casm form=or */ reassign_colony_tiles_result != 0) goto next_best_food_worker;
  }
  {
      worker_assignment_best_score <<= 2;
      {
          int16_t call_result = (/* @casm order=rtl */ unit_type_check_c(worker_professions[worker_index]));
          if (/* @casm form=or */ call_result != 0) goto check_food_specialist;
      }
      /* @casm form=inc */ ++worker_assignment_best_score;
  }
check_food_specialist:
  {
      int16_t loaded_value = best_assignment_profession;
      if (/* @casm form=dir-rm */ worker_professions[worker_index] == loaded_value) {
          worker_assignment_best_score += 2;
      }
  }
  {
      {
          int16_t comparison_value = best_candidate_score;
          if (worker_assignment_best_score <= comparison_value) goto next_best_food_worker;
      }
      if (worker_assignment_best_yield < 2) goto next_best_food_worker;
      {
          int16_t copied_value = worker_assignment_best_score;
          best_candidate_score = copied_value;
      }
      {
          int16_t copied_value = worker_index;
          candidate_occupation = copied_value;
      }
  }
next_best_food_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_best_food_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population <= worker_index) goto assign_best_food_worker;
      /* @casm branch=near */ goto inspect_best_food_worker;
  }
assign_best_food_worker:
  {
      if (candidate_occupation < 0) goto initialize_lumber_planning;
      {
          int16_t reassign_colony_tiles_result = reassign_colony_tiles(candidate_occupation, -1);
          if (/* @casm form=or */ reassign_colony_tiles_result != 0) goto initialize_lumber_planning;
      }
  }
  {

      worker_assigned[candidate_occupation] = 1;
      {
          int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
      }
      {
          int16_t get_colony_status_at_rank_result = get_colony_status_at_rank(candidate_occupation);
          if (get_colony_status_at_rank_result != 5) goto initialize_lumber_planning;
      }
      lumber_request_handled = 1;
  }
initialize_lumber_planning:
  food_assignment_made = 0;
  cbx = current_colony;
  if ((((struct ColonyAiState *)cbx)->status_flags_1d & 128) == 0) goto mark_food_assignment;
  /* @casm branch=near */ goto begin_terrain_specialist_assignment;
mark_food_assignment:
  food_assignment_made = 1;
  /* @casm branch=near */
  if (lumber_request_handled != 0) goto check_lumber_request;
  if (cbx->stock[CARGO_LUMBER] < 10) goto begin_lumber_assignment;
  /* @casm branch=near */
  goto check_lumber_request;
begin_lumber_assignment:
  assignment_pass = 0;
  /* @casm branch=near pad=nop */ goto check_lumber_pass;
inspect_lumber_specialist:
  if (worker_professions[worker_index] == 5) goto try_lumber_assignment;
next_lumber_worker:
  /* @casm form=inc */ ++worker_index;
check_lumber_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population <= worker_index) goto next_lumber_pass;
      if (prod_delta_table[CARGO_LUMBER] != 0) goto next_lumber_pass;
      if (worker_assigned[worker_index] != 0) goto next_lumber_worker;
      loaded_population = assignment_pass;
      if (/* @casm form=or */ loaded_population == 0) goto inspect_lumber_specialist;
      /* @casm switch=dec-chain */ switch (loaded_population) {
        case 1: goto accept_lumber_assignment;
      }
  }
try_lumber_assignment:
  {
      int16_t reassign_colony_tiles_result = reassign_colony_tiles(worker_index, 5);
      if (/* @casm form=or */ reassign_colony_tiles_result != 0) goto next_lumber_worker;
  }
  {
      int16_t loaded_value = 1;
      worker_assigned[worker_index] = loaded_value;
      lumber_request_handled = loaded_value;
      {
          int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
      }
      goto next_lumber_worker;
  }
accept_lumber_assignment:
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = (/* @casm order=rtl */ unit_type_check_c(*(int16_t *)((uint8_t *)worker_professions + o)));
      /* Reuse the conditional at 0x19EF after setting ZF with OR AX,AX. */
#ifdef __CASM__
      acc |= acc;
#endif
      /* @casm form=share-tail */ if ((uint16_t)acc == 0) goto try_lumber_assignment;
      goto next_lumber_worker;
  }
next_lumber_pass:
  {
      /* @casm form=inc */ ++assignment_pass;
  }
check_lumber_pass:
  {
      if (assignment_pass >= 3) goto check_lumber_request;
      worker_index = 0;
      /* @casm branch=near */ goto check_lumber_worker;
  }
check_lumber_request:
  if (lumber_request_handled != 0) goto calculate_available_lumber;
  cbx = current_colony;
  if (cbx->stock[CARGO_LUMBER] >= 2) goto calculate_available_lumber;
  if (((uint8_t)turn & 7) != 0) goto calculate_available_lumber;
  cbx->stock[CARGO_LUMBER] += 100;
  {
#ifdef __CASM__
      struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
      struct Nation *n = current_nation;
#endif
      if ((int32_t)n->gold < 200) goto calculate_available_lumber;
      n->gold -= 200;
  }
calculate_available_lumber:
  {
      struct Colony *selected_colony = current_colony;
      int16_t stock5 = selected_colony->stock[CARGO_LUMBER];
      stock5 += prod_delta_table[CARGO_LUMBER];
      lumber_available = stock5;
      if (/* @casm form=imm16 */ stock5 >= 2) goto begin_carpenter_assignment;
      /* @casm branch=near */ goto begin_terrain_specialist_assignment;
  }
begin_carpenter_assignment:
  {
      assignment_pass = 0;
      /* @casm branch=near */ goto check_carpenter_pass;
  }
inspect_carpenter:
  if (worker_professions[worker_index] == 13) goto check_carpenter_training;
next_carpenter_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_carpenter_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto check_hammer_production;
      /* @casm branch=near */ goto next_carpenter_pass;
  }
check_hammer_production:
  {
      if (prod_delta_table[16] == 0) goto inspect_unassigned_carpenter;
      /* @casm branch=near */ goto next_carpenter_pass;
  }
inspect_unassigned_carpenter:
  {
      if (worker_assigned[worker_index] != 0) goto next_carpenter_worker;
      int16_t computed = assignment_pass;
      if (/* @casm form=or */ computed == 0) goto inspect_carpenter;
      /* @casm form=dec */ --computed;
      /* @casm branch=near */ if (computed == 0) goto record_carpenter_assignment;
      /* @casm form=dec */ --computed;
      /* @casm branch=near */ if (computed == 0) goto clear_carpenter_assignment;
  }
check_carpenter_training:
  {
      int16_t o = worker_index;
      o <<= 1;
      if (*(int16_t *)((uint8_t *)worker_professions + o) == 26) goto reset_carpenter_profession;
      if (*(int16_t *)((uint8_t *)worker_professions + o) != 25) goto check_carpenter_specialist;
  }
reset_carpenter_profession:
  {
      int16_t set_player_field_40_result = set_player_field_40(worker_index, 28);
  }
check_carpenter_specialist:
  {

      int16_t call_result = (/* @casm order=rtl */ unit_type_check_c(worker_professions[worker_index]));
      if (/* @casm form=or */ call_result != 0) goto assign_carpenter;
      if (/* @casm form=dir-rm */ profession_counts[13] != call_result) goto assign_carpenter;
  }
  {
      if ((int8_t)current_colony->population < 6) goto assign_carpenter;
      uint16_t loaded_byte = (uint8_t)difficulty;
      /* @casm form=imm16 */ loaded_byte -= 16;
      loaded_byte = -loaded_byte;
      {
          int16_t roll = random_in_range(0, loaded_byte);
          if (/* @casm form=or */ roll != 0) goto assign_carpenter;
      }
  }
  {
      int16_t set_player_field_40_result = set_player_field_40(worker_index, 13);
  }
assign_carpenter:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_CARPENTRY);
      }
      /* @casm form=inc */ ++occupation_counts[ASSIGN_CARPENTRY];
      {
          worker_assigned[worker_index] = 1;
      }
      {
          int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
      }
      /* @casm branch=near pad=nop */ goto next_carpenter_worker;
  }
record_carpenter_assignment:
  /* Remaining byte mismatch: the first shared jump targets the second
    shared jump at 0x1BCB rather than the conditional at 0x1ADB. */
  {
      int16_t o = worker_index;
      o <<= 1;
      /* @casm form=share-tail branch=near */ if (*(int16_t *)((uint8_t *)worker_professions + o) == 28) goto check_carpenter_training;
      goto next_carpenter_worker;
  }
clear_carpenter_assignment:
  {
      int16_t o = worker_index;
      o <<= 1;
      /* @casm form=share-tail branch=near */ if (*(int16_t *)((uint8_t *)worker_professions + o) == 25) goto check_carpenter_training;
      goto next_carpenter_worker;
  }
next_carpenter_pass:
  {
      /* @casm form=inc */ ++assignment_pass;
  }
check_carpenter_pass:
  {
      if (assignment_pass >= 4) goto begin_terrain_specialist_assignment;
      worker_index = 0;
      /* @casm branch=near */ goto check_carpenter_worker;
  }
begin_terrain_specialist_assignment:
  {
      worker_index = 0;
      goto check_terrain_specialist;
  }
inspect_terrain_specialist:
  {
      int16_t o = worker_index;
      o <<= 1;
      if (*(int16_t *)((uint8_t *)worker_professions + o) == 0) goto next_terrain_specialist;
      if (*(int16_t *)((uint8_t *)worker_professions + o) != 8) goto check_lumber_specialist;
  }
next_terrain_specialist:
  /* @casm form=inc */ ++worker_index;
check_terrain_specialist:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto inspect_unassigned_specialist;
      /* @casm branch=near */ goto begin_indoor_specialist_assignment;
  }
inspect_unassigned_specialist:
  if (worker_assigned[worker_index] != 0) goto next_terrain_specialist;
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = (/* @casm order=rtl */ unit_type_check_c(*(int16_t *)((uint8_t *)worker_professions + o)));
      if (/* @casm form=or */ acc == 0) goto next_terrain_specialist;
      if (*(int16_t *)((uint8_t *)worker_professions + o) < 9) goto inspect_terrain_specialist;
  }
  /* @casm branch=short pad=nop */ goto next_terrain_specialist;
check_lumber_specialist:
  {

      if (worker_professions[worker_index] != 5) goto check_specialist_storage;
      if (food_assignment_made != 0) goto check_lumber_priority;
      food_assignment_made = 1;
      goto check_specialist_storage;
  }
check_lumber_priority:
  {
      if ((((struct ColonyAiState *)current_colony)->threat_flags & 32) != 0) goto check_specialist_storage;
      if (unit_prod_table[CARGO_LUMBER] == 0) goto next_terrain_specialist;
  }
check_specialist_storage:
  {
      int16_t limit = storage_limit;
      int16_t stock_offset = worker_professions[worker_index];
      stock_offset <<= 1;
#ifdef __CASM__
      uint16_t colony_address = (uint16_t)current_colony;
      #ifdef __CASM__
if (/* @casm form=dir-rm */ (int16_t)*(uint16_t *)(selected_colony_stock_bytes + (uint16_t)(colony_address + stock_offset)) <= limit) goto accept_terrain_specialist;
#else
if ((int16_t)((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)(colony_address + stock_offset) + 0x009Au)))->v <= limit) goto accept_terrain_specialist;
#endif
#else
      if (current_colony->stock[stock_offset / 2] <= limit) goto accept_terrain_specialist;
#endif
  }
  {
      /* @casm branch=near */ goto next_terrain_specialist;
  }
accept_terrain_specialist:
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = (/* @casm order=rtl */ reassign_colony_tiles(worker_index, *(int16_t *)((uint8_t *)worker_professions + o)));
      if (/* @casm form=or */ acc == 0) goto mark_terrain_assignment;
      /* @casm branch=near */ goto next_terrain_specialist;
    mark_terrain_assignment:
      *(int16_t *)((uint8_t *)worker_assigned + o) = 1;
  }
  {
      int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
  }
  /* @casm branch=near */ goto next_terrain_specialist;
begin_indoor_specialist_assignment:
  {
      worker_index = 0;
      goto check_indoor_specialist;
  }
inspect_indoor_specialist:
  {
      int16_t o = worker_index;
      o <<= 1;
      o = *(int16_t *)((uint8_t *)worker_professions + o);
      o <<= 1;
      if (*(int16_t *)((uint8_t *)production_available + o) != 0) goto check_indoor_specialist_availability;
  }
next_indoor_specialist:
  /* @casm form=inc */ ++worker_index;
check_indoor_specialist:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto inspect_unassigned_indoor_specialist;
      /* @casm branch=near */ goto begin_remaining_worker_assignment;
  }
inspect_unassigned_indoor_specialist:
  if (worker_assigned[worker_index] != 0) goto next_indoor_specialist;
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = (/* @casm order=rtl */ unit_type_check_c(*(int16_t *)((uint8_t *)worker_professions + o)));
      if (/* @casm form=or */ acc == 0) goto next_indoor_specialist;
      if (*(int16_t *)((uint8_t *)worker_professions + o) < 9) goto next_indoor_specialist;
      if (*(int16_t *)((uint8_t *)worker_professions + o) < 19) goto inspect_indoor_specialist;
  }
  /* @casm branch=short pad=nop */ goto next_indoor_specialist;
check_indoor_specialist_availability:
  {
      int16_t o = worker_index;
      o <<= 1;
      o = *(int16_t *)((uint8_t *)worker_professions + o);
      o <<= 1;
      if (*(int16_t *)((uint8_t *)occupation_counts + o) >= 3) goto next_indoor_specialist;
  }
  can_use_profession = 0;
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = *(int16_t *)((uint8_t *)worker_professions + o);
  }
  /* @casm branch=near */ goto choose_specialist_assignment_rule;
check_specialist_input_cargo:
  {
      int16_t bx_v = worker_professions[worker_index];
      {
        int16_t c = (int8_t)profession_cargo_map[bx_v];
        bx_v = c;
      }
      planning_value = bx_v;
      bx_v <<= 1;
      /* @casm branch=near */
      if (*(uint16_t *)(((uint8_t *)unit_prod_table) + (uint16_t)(bx_v)) != 0) goto check_specialist_assignment;
      {
        int16_t off = bx_v;
#ifdef __CASM__
        bx_v = (int16_t)current_colony;
        int16_t si_off = off;
        #ifdef __CASM__
if ((int16_t)*(uint16_t *)(selected_colony_stock_bytes + (uint16_t)(bx_v + si_off)) > 0) goto enable_specialist_assignment;
#else
if ((int16_t)((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)(bx_v + si_off) + 0x009Au)))->v > 0) goto enable_specialist_assignment;
#endif
#else
        int16_t si_off = off;
        if (current_colony->stock[si_off / 2] > 0) goto enable_specialist_assignment;
#endif
        if (*(uint16_t *)(((uint8_t *)prod_delta_table) + (uint16_t)(si_off)) != 0) goto enable_specialist_assignment;
        /* @casm branch=near */ goto check_specialist_assignment;
      }
  }
enable_specialist_assignment:
  {
      can_use_profession = 1;
      /* @casm branch=near pad=nop */ goto check_specialist_assignment;
  }
check_political_specialist:
  acc = (/* @casm form=imm16 */ ((uint16_t)(uint8_t)game_options & 1));
  {
      /* @casm loc=cx init=uninit */ int16_t f = (uint16_t)acc < 1;
      can_use_profession = f;
  }
  if (/* @casm form=or */ acc != 0) goto reset_political_specialist;
  /* @casm branch=near */ goto check_specialist_assignment;
reset_political_specialist:
  {
      int16_t reassigned_profession = 28;
      worker_professions[worker_index] = reassigned_profession;
      set_player_field_40(worker_index, reassigned_profession);
      /* @casm form=dec */ --profession_counts[16];
      /* @casm branch=near */ goto next_indoor_specialist;
  }
check_religious_specialist:
  acc = (/* @casm form=imm16 */ ((uint16_t)(uint8_t)game_options & 1));
  acc = (uint16_t)acc < 1;
  can_use_profession = acc;
  /* @casm branch=short pad=nop */ goto check_specialist_assignment;
check_carpenter_retraining:
  cbx = current_colony;
  if ((((struct ColonyAiState *)cbx)->status_flags_1d & 128) == 0) goto check_carpenter_input;
  if (profession_counts[13] <= 1) goto check_carpenter_input;
  {
      int16_t reassigned_profession = 28;
      worker_professions[worker_index] = reassigned_profession;
      set_player_field_40(worker_index, reassigned_profession);
      /* @casm form=dec */ --profession_counts[13];
      /* @casm branch=near */ goto next_indoor_specialist;
  }
check_carpenter_input:
  if (unit_prod_table[CARGO_LUMBER] != 0) goto check_specialist_assignment;
  acc = cbx->stock[CARGO_LUMBER];
  acc += prod_delta_table[CARGO_LUMBER];
  /* @casm form=share-tail */ if (acc != 0) goto enable_specialist_assignment;
  goto check_specialist_assignment;
choose_specialist_assignment_rule:
  switch (acc) {
    case 9: case 10: case 11: case 12: case 14: case 15: goto check_specialist_input_cargo;
    case 13: goto check_carpenter_retraining;
    case 16: goto check_political_specialist;
    case 17: goto check_religious_specialist;
  }
check_specialist_assignment:
  /* @casm branch=near */
  if (can_use_profession == 0) goto next_indoor_specialist;
  {
      int16_t o = worker_index;
      o <<= 1;
      acc = (/* @casm order=rtl */ assign_colonist_to_slot(worker_index, *(int16_t *)((uint8_t *)worker_professions + o)));
      {
        int16_t p = *(int16_t *)((uint8_t *)worker_professions + o);
        p <<= 1;
        /* @casm form=inc */ ++*(int16_t *)((uint8_t *)occupation_counts + p);
      }
      *(int16_t *)((uint8_t *)worker_assigned + o) = 1;
  }
  {
      int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
  }
  /* @casm branch=near */ goto next_indoor_specialist;
/* Score the remaining production jobs and assign idle workers. */
begin_remaining_worker_assignment:
  {
      worker_index = 0;
      /* @casm branch=near pad=nop */ goto check_remaining_worker;
  }
score_market_output:
  {
#ifdef __CASM__
      uint16_t idx = (uint16_t)current_colony;
      idx = (uint8_t)((struct Colony *)idx)->nation;
#else
      uint16_t idx = current_colony->nation;
#endif
      idx <<= 4;
      idx += (uint16_t)candidate_occupation;
      {
        uint16_t v = (uint8_t)market_output_price_bytes[idx];
        score_weight = (int16_t)v;
        if (candidate_occupation == 15) goto check_valuable_output;
        if (candidate_occupation == 14) goto check_valuable_output;
        {
          /* @casm loc=cx init=uninit */ uint16_t c = (uint8_t)market_input_price_bytes[idx];
          v -= c;
          score_weight = (int16_t)v;
        }
      }
  }
check_valuable_output:
  {
      if (candidate_occupation == 14) goto boost_valuable_output;
      if (candidate_occupation != 15) goto calculate_weighted_output_score;
  }
boost_valuable_output:
  {
      score_weight += 4;
      if ((int16_t)turn < 50) goto calculate_weighted_output_score;
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      uint8_t table_byte = (uint8_t)nation_rebel_metric_bytes[loaded_record_offset];
#else
      uint8_t table_byte = (loaded_record_offset >= 0 && loaded_record_offset < 4) ? (uint8_t)nation_rebel_metric_bytes[loaded_record_offset] : 0;
#endif
      loaded_record_offset = display_lookup_primary_index;
      if ((uint8_t)nation_rebel_metric_bytes[loaded_record_offset] > table_byte) goto calculate_weighted_output_score;
  }
  {
      score_weight <<= 1;
  }
calculate_weighted_output_score:
  {
      int16_t score = candidate_score;
#ifdef __CASM__
      score <<= 3;
#else
      score = (int16_t)((uint16_t)score << 3);
#endif
      score += 5;
      {
        int32_t product = (int32_t)score * score_weight;
        score = (int16_t)product;
      }
      candidate_score = score;
      if (score <= best_candidate_score) goto next_candidate_work_slot;
      best_candidate_score = score;
  }
  {
      int16_t copied_value = work_slot;
      occupation = copied_value;
  }
next_candidate_work_slot:
  {
      /* @casm form=inc */ ++work_slot;
  }
check_candidate_work_slot:
  {
      /* @casm branch=near */
      if (work_slot >= 19) goto select_best_worker_assignment;
  }
  {

      if (production_available[work_slot] == 0) goto next_candidate_work_slot;
      if (work_slot == 18) goto next_candidate_work_slot;
      {
          int16_t o = work_slot;
          o <<= 1;
          if (*(int16_t *)((uint8_t *)occupation_counts + o) >= 3) goto next_candidate_work_slot;
      }
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, work_slot);
      }
      {
          int16_t loaded_record_offset = work_slot;
          int16_t table_value = (int8_t)assignment_input_cargo_bytes[loaded_record_offset];
          input_cargo = table_value;
          if (loaded_record_offset == 15) {
              input_cargo = 14;
          }
          if (loaded_record_offset == 13) {
              input_cargo = 5;
          }
      }
  }
  {
      if (input_cargo < 0) goto calculate_production_score;
      {
        int16_t stock_offset = input_cargo;
#ifdef __CASM__
        uint16_t colony_address;
        int16_t stock_balance;
        stock_offset <<= 1;
        colony_address = (uint16_t)current_colony;
        #ifdef __CASM__
stock_balance = (int16_t)*(uint16_t *)(selected_colony_stock_bytes + (uint16_t)(colony_address + stock_offset));
#else
stock_balance = (int16_t)((casm_u_u16 *)(void *)casm_ds_u8_ptr((uint16_t)((uint16_t)(colony_address + stock_offset) + 0x009Au)))->v;
#endif
#else
        int16_t stock_balance;
        stock_offset <<= 1;
        stock_balance = current_colony->stock[stock_offset / 2];
#endif
        stock_balance -= (int16_t)*(uint16_t *)(((uint8_t *)cap_table) + (uint16_t)(stock_offset));
        stock_balance += (int16_t)*(uint16_t *)(((uint8_t *)prod_delta_table) + (uint16_t)(stock_offset));
        available_input_stock = stock_balance;
        if (/* @casm form=or */ stock_balance < 0) goto next_candidate_work_slot;
        if (/* @casm form=or */ stock_balance != 0) goto calculate_production_score;
      }
  }
  {
      /* @casm form=inc */ ++available_input_stock;
  }
calculate_production_score:
  {
      {
        int16_t check_result = ovl14_calc_cargo_production_score(worker_index, &candidate_occupation);
        candidate_score = check_result;
        if (check_result > available_input_stock) {
            check_result = available_input_stock;
        }
        candidate_score = check_result;
      }
      /* @casm branch=near */
      if (candidate_occupation < 16) goto score_market_output;
  }
  {
      score_weight = 3;
      /* @casm branch=near */
      if (work_slot != 17) goto check_hammer_weight;
  }
  {
      {
        int16_t count_colony_flag_chain_result = count_colony_flag_chain(BUILDING_PRINTING_PRESS);
        count_colony_flag_chain_result <<= 2;
        count_colony_flag_chain_result += loyalist_count;
        count_colony_flag_chain_result += 7;
        score_weight = count_colony_flag_chain_result;
      }
      {
        cbx = current_colony;
        uint16_t b = ((uint8_t *)cbx)[0x96];
        b <<= 2;
        score_weight += (int16_t)b;
      }
      if (loyalist_count >= 10) {
          score_weight <<= 1;
      }
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ get_nation_bit_flag(cbx->nation, 15)) != 0) {
      score_weight <<= 1;
  }
  {
      if ((int16_t)year < 1540) {
          score_weight = 0;
      }
  }
  {
      if ((int16_t)year > 1600) {
          score_weight <<= 1;
      }
  }
  {
      if ((int16_t)year > 1700) {
          score_weight <<= 1;
      }
  }
  {
      if (((uint8_t)game_options & 1) != 0) {
          score_weight = 0;
      }
  }
  {
      struct Colony *col = current_colony;
      if ((int8_t)col->population > 3) goto check_political_staffing;
      score_weight >>= 1;
    check_political_staffing:
      if ((int8_t)col->population >= 6) goto compare_rebel_metric_low;
      score_weight >>= 1;
  }
compare_rebel_metric_low:
  {
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      uint8_t table_byte = (uint8_t)nation_rebel_metric_bytes[loaded_record_offset];
#else
      uint8_t table_byte = (loaded_record_offset >= 0 && loaded_record_offset < 4) ? (uint8_t)nation_rebel_metric_bytes[loaded_record_offset] : 0;
#endif
      loaded_record_offset = display_lookup_primary_index;
      if ((uint8_t)nation_rebel_metric_bytes[loaded_record_offset] >= table_byte) goto compare_rebel_metric_high;
  }
  {
      score_weight >>= 1;
  }
compare_rebel_metric_high:
  {
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      uint8_t table_byte = (uint8_t)nation_rebel_metric_bytes[loaded_record_offset];
#else
      uint8_t table_byte = (loaded_record_offset >= 0 && loaded_record_offset < 4) ? (uint8_t)nation_rebel_metric_bytes[loaded_record_offset] : 0;
#endif
      loaded_record_offset = display_lookup_primary_index;
      if ((uint8_t)nation_rebel_metric_bytes[loaded_record_offset] <= table_byte) goto check_nation_tax_rate;
  }
  {
      score_weight <<= 1;
  }
check_nation_tax_rate:
  {
#ifdef __CASM__
      int16_t loaded_record_offset = ovl14_current_nation_offset;
      if ((*(uint8_t *)(uint16_t)loaded_record_offset & 4) == 0) goto clamp_production_weight;
#else
      if ((current_nation->flags & 4) == 0) goto clamp_production_weight;
#endif
      score_weight >>= 1;
  }
clamp_production_weight:
  {
      score_weight = (/* @casm order=rtl */ clamp_value(score_weight -= prod_delta_table[candidate_occupation], 1, 100));
  }
check_hammer_weight:
  if (work_slot != 13) goto check_religious_weight;
  {
      int16_t lro = candidate_occupation;
      lro <<= 1;
      acc = *(uint16_t *)(((uint8_t *)prod_delta_table) + (uint16_t)(lro));
  }
  {
      /* @casm loc=cx init=uninit */ uint16_t three = 3;
      acc = (uint16_t)acc / three;
  }
  /* @casm form=imm16 */ acc -= 5;
  acc = -acc;
  score_weight = acc;
  cbx = current_colony;
  if ((((struct ColonyAiState *)cbx)->status_flags_1d & 128) != 0) {
      acc >>= 1;
      score_weight = acc;
  }
  if (/* @casm form=imm16 */ acc < 1) {
      acc = 1;
  }
  score_weight = acc;
check_religious_weight:
  {
      /* @casm branch=near */
      if (work_slot != 16) goto calculate_weighted_output_score;
  }
  {
      {
        int16_t q = turn;
        {
          /* @casm loc=cx init=uninit */ int16_t d = 100;
          q = q / d;
        }
        {
          int16_t loaded_record_offset = candidate_occupation;
          loaded_record_offset <<= 1;
          /* @casm loc=cx init=uninit */ uint16_t v = *(uint16_t *)(((uint8_t *)prod_delta_table) + (uint16_t)(loaded_record_offset));
          v >>= 1;
          v += (uint16_t)q;
          v -= 6;
          score_weight -= (int16_t)v;
        }
      }
      {
        int16_t comparison_value = score_weight;
        if (comparison_value < 1) {
            comparison_value = 1;
        }
        score_weight = comparison_value;
      }
      /* @casm branch=near pad=nop */ goto calculate_weighted_output_score;
  }
select_best_worker_assignment:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, ASSIGN_STUDYING);
      }
      {
          int16_t comparison_value = best_candidate_score;
          if (worker_assignment_best_score < comparison_value) goto apply_indoor_assignment;
      }
      {
          int16_t reassign_colony_tiles_result = reassign_colony_tiles(worker_index, -1);
      }
      if (worker_assignment_best_yield != 0) goto update_assignment_production;
      {
          int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_CHURCH);
          if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto choose_carpenter_occupation;
      }
  }
  {
      int16_t check_resource_over_limit_result = check_resource_over_limit(5);
      if (/* @casm form=or */ check_resource_over_limit_result == 0) goto choose_carpenter_occupation;
  }
  {
      if (occupation_counts[ASSIGN_PREACHING] < 3) goto choose_preacher_occupation;
  }
choose_carpenter_occupation:
  {
      occupation = ASSIGN_CARPENTRY;
      goto apply_indoor_assignment;
  }
choose_preacher_occupation:
  {
      occupation = ASSIGN_PREACHING;
  }
apply_indoor_assignment:
  {
      {
          int16_t assign_colonist_to_slot_result = assign_colonist_to_slot(worker_index, occupation);
      }
      {
          /* @casm form=inc */ ++occupation_counts[occupation];
      }
  }
update_assignment_production:
  {
      int16_t calc_ai_colony_resource_plan_result = calc_ai_colony_resource_plan();
  }
next_remaining_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_remaining_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population <= worker_index) goto count_food_occupations;

      if (worker_assigned[worker_index] != 0) goto next_remaining_worker;
      {
          int16_t reassign_colony_tiles_result = reassign_colony_tiles(worker_index, -2);
      }
      best_candidate_score = 0;
      occupation = ASSIGN_CARPENTRY;
      work_slot = 9;
      /* @casm branch=near */ goto check_candidate_work_slot;
  }
count_food_occupations:
  {
      int16_t sum;
      acc = count_colonists_by_occupation(ASSIGN_FARMING);
      sum = acc;
      acc = (/* @casm stage=after-push */ count_colonists_by_occupation(ASSIGN_FISHING));
      sum += acc;
      food_occupation_count = sum;
      acc = count_colonists_by_profession(PROF_EXPERT_FARMER);
      sum = acc;
      acc = (/* @casm stage=after-push */ count_colonists_by_profession(PROF_EXPERT_FISHERMAN));
      sum += acc;
      food_worker_professions = sum;
  }
  {
      struct ColonyAiState *colony = ((struct ColonyAiState *)current_colony);
      colony->status_flags_1d &= 127;
      ((struct Colony *)colony)->building_in_production = 255;
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
          needs_population = zero;
          trained_worker_count = zero;
          maximum_teaching_category = zero;
          worker_index = zero;
      }
      goto check_training_candidate;
  }
inspect_training_candidate:
  acc = get_player_field_40(worker_index);
check_training_profession:
  profession = acc;
  if (/* @casm form=or */ unit_type_check_c(acc) != 0) goto count_trained_worker;
next_training_candidate:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_training_candidate:
  {
      int16_t loaded_population;
      /* @casm loc=cx init=uninit */ int16_t related_value;
      cbx = current_colony;
      loaded_population = (int8_t)cbx->population;
      related_value = loaded_population;
      loaded_population += census_alive_count;
      if (loaded_population <= worker_index) goto evaluate_population_need;
      if (related_value <= worker_index) goto inspect_training_candidate;

      acc = worker_professions[worker_index];
      goto check_training_profession;
  }
count_trained_worker:
  /* @casm form=inc */ ++trained_worker_count;
  {
      int16_t lro = profession;
#ifdef __CASM__
      lro <<= 3;
#else
      lro = (int16_t)((uint16_t)lro << 3);
#endif
      acc = *(uint16_t *)(profession_teaching_category_bytes + (uint16_t)(lro));
  }
  {
      /* @casm loc=cx init=uninit */ int16_t four = 4;
      /* @casm loc=dx init=uninit */ int16_t rem = acc % four;
      if (rem < maximum_teaching_category) {
          rem = maximum_teaching_category;
      }
      maximum_teaching_category = rem;
  }
  goto next_training_candidate;
evaluate_population_need:
  {
      int8_t half = cbx->population;
      acc = half >> 1;
  }
  if (acc >= food_occupation_count) goto check_food_production_need;
  if (food_occupation_count <= 1) goto check_food_production_need;
  needs_population = 1;
check_food_production_need:
  if (unit_prod_table[CARGO_FOOD] != 0) {
      needs_population = 1;
    /* Select the next available construction project in priority order. */
  }
  acc = (int8_t)cbx->population;
  {
      /* @casm loc=cx init=uninit */ int16_t lim = target_population;
      lim -= unavailable_land_tiles;
      if (lim <= acc) goto try_land_expansion;
  }
  if (unavailable_land_tiles == 0) goto try_basic_construction;
  if (needs_population == 0) goto try_basic_construction;
try_land_expansion:
  {
      int16_t r = choose_colony_construction_veneer(BUILDING_DOCKS);
      if (/* @casm form=or */ r != 0) goto try_basic_construction;
      needs_population = r;
      /* @casm branch=near */ goto begin_school_training;
  }
try_basic_construction:
  {
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t building = 0;
          if (/* @casm form=or */ choose_colony_construction_veneer(building) != 0) goto try_horse_construction;
      }
      /* @casm branch=near */ goto begin_school_training;
  }
try_horse_construction:
  {
      if (current_colony->stock[CARGO_HORSES] < 2) goto check_construction_population;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_STABLE) != 0) goto check_construction_population;
      /* @casm branch=near */ goto begin_school_training;
  }
check_construction_population:
  cbx = current_colony;
  /* @casm branch=near */
  if ((int8_t)cbx->population < 4) goto mark_development_complete;
  {
      int8_t p = cbx->population;
      /* @casm loc=cl init=uninit */ int8_t six = 6;
      acc = (/* @casm form=div8 */ (int16_t)p / (int16_t)six);
  }
  desired_storage_tier = acc;
  if ((uint8_t)acc <= cbx->storage_capacity_tier) goto check_storage_construction;
  if (cbx->storage_capacity_tier >= 1) goto check_storage_construction;
  if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_WAREHOUSE_EXPANSION) != 0) goto check_storage_construction;
  /* @casm branch=near */ goto begin_school_training;
check_storage_construction:
  {
      struct Colony *colony = current_colony;
      if ((int8_t)colony->population < 6) goto check_early_construction;
      if ((((struct ColonyAiState *)colony)->threat_flags & 3) != 0) goto try_storage_construction;
      {
        int16_t loaded_source_offset = display_lookup_primary_index;
        int16_t table_value = (uint8_t)nation_armed_ship_count_bytes[loaded_source_offset];
        /* @casm form=dec */ --table_value;
        /* @casm form=dec */ --table_value;
        loaded_source_offset = colony_nation;
#ifdef __CASM__
        /* @casm loc=cx init=uninit */ int16_t related_value = (uint8_t)nation_armed_ship_count_bytes[loaded_source_offset];
#else
        int16_t related_value = (loaded_source_offset >= 0 && loaded_source_offset < 4) ? (uint8_t)nation_armed_ship_count_bytes[loaded_source_offset] : 0;
#endif
        if (table_value > related_value) goto try_storage_construction;
      }
      if ((int8_t)colony->population < 12) goto check_early_construction;
  }
try_storage_construction:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_CUSTOM_HOUSE) != 0) goto check_early_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_early_construction:
  {
      if ((current_colony->production_bonus_flags & 32) != 0) goto check_basic_school;
      if ((int16_t)year >= 1600) goto check_basic_school;
      int16_t loaded_record_offset = colony_index;
      if ((region_flags_bytes[loaded_record_offset] & 1) == 0) goto check_basic_school;
      uint16_t get_2d_table_word_result = get_2d_table_word(current_colony_id, colony_nation);
      if (/* @casm form=imm16 */ (int16_t)get_2d_table_word_result >= 50) goto check_basic_school;
  }
  if (nearby_threats != 0) goto check_basic_school;
  {
      uint8_t code = (/* @casm form=shared-call-anchor order=rtl */ encode_colony_order_veneer(12));
      cbx = current_colony;
      cbx->building_in_production = code;
  }
  /* @casm branch=near */ goto begin_school_training;
check_basic_school:
  {
      if (maximum_teaching_category < 1) goto check_factory_population;
      {
          struct Colony *selected_colony = current_colony;
          int16_t loaded_population = (int8_t)selected_colony->population;
          loaded_population += trained_worker_count;
          if (loaded_population < 4) goto check_factory_population;
      }
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_SCHOOLHOUSE) != 0) goto check_factory_population;
      /* @casm branch=near */ goto begin_school_training;
  }
check_factory_population:
  {
      struct Colony *colony = current_colony;
      if ((int8_t)colony->population >= 6) goto check_nation_ship_count;
      ((struct ColonyAiState *)colony)->status_flags_1d |= 128;
  }
check_nation_ship_count:
  {
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      loaded_record_offset <<= 4;
      uint16_t a = (uint8_t)muskets_price_bytes[loaded_record_offset];
#else
      loaded_record_offset = (int16_t)((uint16_t)loaded_record_offset << 4);
      uint16_t a = (colony_nation >= 0 && colony_nation < 4) ? (uint8_t)muskets_price_bytes[loaded_record_offset] : 0;
#endif
      {
        /* @casm loc=cl init=uninit */ uint8_t d = (uint8_t)difficulty;
        /* @casm loc=cx init=uninit */ uint16_t dw;
        d >>= 1;
        /* @casm form=sub-zero */ dw = d;
        a += dw;
      }
      if (/* @casm form=imm16 */ (int16_t)a >= 4) goto check_industry_population;
      if ((int16_t)turn <= 80) goto check_musket_specialists;
  }
check_industry_population:
  {
      struct Colony *colony = current_colony;
      if ((int8_t)colony->population < 6) goto check_musket_specialists;
      if (colony->stock[CARGO_TOOLS] >= 40) goto try_musket_construction;
      if (prod_delta_table[CARGO_TOOLS] != 0) goto try_musket_construction;
  }
check_musket_specialists:
  {
      if (profession_counts[15] == 0) goto check_religious_construction;
  }
try_musket_construction:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_ARMORY) != 0) goto check_religious_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_religious_construction:
  {
      if (profession_counts[16] == 0) goto try_secondary_construction;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_CHURCH) != 0) goto try_secondary_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
try_secondary_construction:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_LUMBER_MILL) != 0) goto try_fortification;
      /* @casm branch=near */ goto begin_school_training;
  }
try_fortification:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_FORT) != 0) goto check_transport_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_transport_construction:
  {
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      loaded_record_offset <<= 4;
      if (muskets_price_bytes[loaded_record_offset] < 4) goto check_storage_upgrade;
#else
      loaded_record_offset = (int16_t)((uint16_t)loaded_record_offset << 4);
      if (colony_nation < 0 || colony_nation >= 4 || muskets_price_bytes[loaded_record_offset] < 4) goto check_storage_upgrade;
#endif
      struct Colony *colony = current_colony;
      if ((int8_t)colony->population < 4) goto check_storage_upgrade;
      if (colony->stock[CARGO_ORE] >= 40) goto try_colonial_transport_construction;
      if (prod_delta_table[CARGO_ORE] == 0) goto check_storage_upgrade;
  }
try_colonial_transport_construction:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_BLACKSMITH_SHOP) != 0) goto check_storage_upgrade;
      /* @casm branch=near */ goto begin_school_training;
  }
check_storage_upgrade:
  {
      uint8_t loaded_byte = (uint8_t)desired_storage_tier;
      struct Colony *selected_colony = current_colony;
      if (((uint8_t *)selected_colony)[0x95] >= loaded_byte) goto check_high_production_construction;
  }
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_WAREHOUSE_EXPANSION) != 0) goto check_high_production_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_high_production_construction:
  {
      if ((uint16_t)prod_delta_table[18] < (uint16_t)24) goto check_low_production_construction;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_NEWSPAPER) != 0) goto check_low_production_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_low_production_construction:
  {
      if ((uint16_t)prod_delta_table[18] < (uint16_t)4) goto check_advanced_school;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_NEWSPAPER) != 0) goto check_advanced_school;
      /* @casm branch=near */ goto begin_school_training;
  }
check_advanced_school:
  {
      if (maximum_teaching_category < 2) goto check_large_colony_construction;
      {
          struct Colony *selected_colony = current_colony;
          int16_t loaded_population = (int8_t)selected_colony->population;
          loaded_population += trained_worker_count;
          if (loaded_population < 10) goto check_large_colony_construction;
      }
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_COLLEGE) != 0) goto check_large_colony_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_large_colony_construction:
  {
      {
        cbx = current_colony;
        /* @casm branch=near */
        if ((int8_t)cbx->population < 8) goto mark_development_complete;
        if (maximum_teaching_category < 3) goto try_large_colony_construction;
        {
          int16_t pop = (int8_t)cbx->population;
          pop += trained_worker_count;
          if (/* @casm form=imm16 */ pop < 16) goto try_large_colony_construction;
        }
      }
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_UNIVERSITY) != 0) goto try_large_colony_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
try_large_colony_construction:
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_CHURCH) != 0) goto check_further_fortification;
      /* @casm branch=near */ goto begin_school_training;
  }
check_further_fortification:
  {
      if ((int8_t)current_colony->population < 10) goto check_industry_upgrade;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_FORTRESS) != 0) goto check_industry_upgrade;
      /* @casm branch=near */ goto begin_school_training;
  }
check_industry_upgrade:
  {
      fully_upgraded_industry = 0;
      worker_index = 5;
  }
inspect_production_group:
  {
      int16_t loaded_record_offset = worker_index;
      loaded_record_offset <<= 2;
      int16_t table_value = (uint8_t)((uint8_t *)ai_production_groups)[loaded_record_offset];
      table_value = count_colony_flag_chain(table_value);
      if (table_value == 3) {
          fully_upgraded_industry = 1;
      }
  }
  {
      /* @casm form=dec */ --worker_index; if (worker_index >= 0) goto inspect_production_group;
  }
  {
      if (fully_upgraded_industry == 0) goto begin_artillery_census;
      if ((current_colony->production_bonus_flags & 64) == 0) goto begin_artillery_census;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_SHIPYARD) != 0) goto check_shipyard_construction;
      /* @casm branch=near */ goto begin_school_training;
  }
check_shipyard_construction:
  {
      int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_SHIPYARD);
      if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto begin_artillery_census;
  }
  {
      int16_t nb = colony_nation;
      {
#ifdef __CASM__
        uint8_t tb = nation_colonist_count_bytes[nb];
#else
        uint8_t tb = (nb >= 0 && nb < 4) ? nation_colonist_count_bytes[nb] : 0;
#endif
        tb >>= 1;
        acc = tb;
      }
      {
        /* @casm loc=cx init=uninit */ uint16_t c;
#ifdef __CASM__
        /* @casm form=sub-zero */ c = nation_owned_colony_count_bytes[nb];
        acc += c;
        c = nation_ship_capacity_bytes[nb];
#else
        c = (nb >= 0 && nb < 4) ? nation_owned_colony_count_bytes[nb] : 0;
        acc += c;
        c = (nb >= 0 && nb < 4) ? nation_ship_capacity_bytes[nb] : 0;
#endif
        if (acc < (int16_t)c) goto check_warship_count;
      }
    order_transport_ship:
  {
      uint8_t code = (/* @casm form=shared-call order=rtl */ encode_colony_order_veneer(15));
      cbx = current_colony;
      cbx->building_in_production = code;
  }
  /* @casm branch=near */ goto begin_school_training;
    check_warship_count:
      nb = nb * 19;
#ifdef __CASM__
      if (nation_warship_count_bytes[nb] != 0) goto check_ship_metric;
      nb = colony_nation;
      if (nation_armed_ship_count_bytes[nb] != 0) goto check_required_warship_count;
    check_ship_metric:
      nb = colony_nation;
      if (nation_armed_ship_count_bytes[nb] >= 4) goto check_required_warship_count;
#else
      if (nb >= 0 && nb < 4 * 19 && nation_warship_count_bytes[nb] != 0) goto check_ship_metric;
      nb = colony_nation;
      if (nb >= 0 && nb < 4 && nation_armed_ship_count_bytes[nb] != 0) goto check_required_warship_count;
    check_ship_metric:
      nb = colony_nation;
      if (nb >= 0 && nb < 4 && nation_armed_ship_count_bytes[nb] >= 4) goto check_required_warship_count;
#endif
  {
      uint8_t code = (/* @casm form=shared-call order=rtl */ encode_colony_order_veneer(16));
      cbx = current_colony;
      cbx->building_in_production = code;
  }
  /* @casm branch=near pad=nop */ goto begin_school_training;
    check_required_warship_count:
      nb = nb * 19;
#ifdef __CASM__
      if (nation_warship_count_bytes[nb] >= 1) goto begin_artillery_census;
#else
      if (nb >= 0 && nb < 4 * 19 && nation_warship_count_bytes[nb] >= 1) goto begin_artillery_census;
#endif
    order_warship:
  {
      uint8_t code = (/* @casm form=shared-call order=rtl */ encode_colony_order_veneer(17));
      cbx = current_colony;
      cbx->building_in_production = code;
  }
  /* @casm branch=near pad=nop */ goto begin_school_training;
  }
begin_artillery_census:
  {
      artillery_count = 0;
      {
        int16_t u = find_or_report_unit_at_tile(colony_x, colony_y);
        /* @casm branch=short pad=nop */ goto check_artillery_unit;
      inspect_artillery_unit:
        {
          int16_t off = u * UNIT_STRIDE;
          if (unit_type_bytes[off] != 11) goto next_artillery_unit;
        }
        /* @casm form=inc */ ++artillery_count;
      next_artillery_unit:
        u = get_unit_next_link(u);
      check_artillery_unit:
        unit_index = u;
        if (/* @casm form=or */ u >= 0) goto inspect_artillery_unit;
      }
      if (fully_upgraded_industry == 0) goto begin_production_expansion;
      if (artillery_count == 0) goto check_artillery_tools;
      if (garrison_shortfall != 0) goto begin_production_expansion;
  }
check_artillery_tools:
  cbx = current_colony;
  if (cbx->stock[CARGO_TOOLS] == 0) goto order_artillery;
  acc = 3;
try_artillery_construction:
  if (/* @casm form=or */ choose_colony_construction_veneer(acc) != 0) goto order_artillery;
  /* @casm branch=near */ goto begin_school_training;
order_artillery:
  {
      uint8_t code = (/* @casm form=shared-call order=rtl */ encode_colony_order_veneer(11));
      cbx = current_colony;
      cbx->building_in_production = code;
  }
  /* @casm branch=near */ goto begin_school_training;
begin_production_expansion:
  {
      worker_index = 5;
  }
inspect_production_expansion:
  {
      if (/* @casm form=or */ needs_production_workers_veneer(worker_index) == 0) goto next_production_expansion;
      int16_t loaded_record_offset = worker_index;
      loaded_record_offset <<= 2;
      int16_t table_value = (uint8_t)((uint8_t *)ai_production_groups)[loaded_record_offset];
      table_value = follow_chain_12stride(table_value);
      table_value = (choose_colony_construction_veneer(table_value));
      if (/* @casm form=or */ table_value != 0) goto next_production_expansion;
  }
  {
      /* @casm branch=near */ goto begin_school_training;
  }
next_production_expansion:
  {
      /* @casm form=dec */ --worker_index; if (worker_index >= 0) goto inspect_production_expansion;
  }
  {
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_CATHEDRAL) == 0) goto begin_school_training;
      int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_SHIPYARD);
      if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto check_population_bonus;
  }
  {
      int16_t nb = colony_nation;
#ifdef __CASM__
      uint8_t t = nation_armed_ship_count_bytes[nb];
#else
      uint8_t t = (nb >= 0 && nb < 4) ? nation_armed_ship_count_bytes[nb] : 0;
#endif
      /* @casm loc=cl init=uninit */ uint8_t m = (uint8_t)-(int16_t)(t < 8);
      t -= 8;
      t &= m;
      t += 8;
      nb = nb * 19;
#ifdef __CASM__
      if (/* @casm form=dir-rm */ nation_transport_count_bytes[nb] >= t) goto check_additional_ship_need;
#else
      if (nb >= 0 && nb < 4 * 19 && nation_transport_count_bytes[nb] >= t) goto check_additional_ship_need;
#endif
  }
  /* @casm branch=near */ goto order_transport_ship;
check_additional_ship_need:
  {
      int16_t loaded_record_offset = colony_nation;
#ifdef __CASM__
      if (nation_armed_ship_count_bytes[loaded_record_offset] >= 8) goto check_population_bonus;
#else
      if (loaded_record_offset >= 0 && loaded_record_offset < 4 && nation_armed_ship_count_bytes[loaded_record_offset] >= 8) goto check_population_bonus;
#endif
      /* @casm branch=near */ goto order_warship;
  }
check_population_bonus:
  {
      struct Colony *colony = current_colony;
      if ((int8_t)colony->population >= 10) goto check_artillery_need;
      colony->production_bonus_flags |= 16;
  }
check_artillery_need:
  {
      if (artillery_count >= 3) goto cancel_construction;
      if (/* @casm form=or */ choose_colony_construction_veneer(BUILDING_ARMORY) == 0) goto begin_school_training;
      if (prod_delta_table[CARGO_MUSKETS] != 0) goto choose_artillery_prerequisite;
      /* @casm branch=near */ goto order_artillery;
  }
choose_artillery_prerequisite:
  acc = 5;
  /* @casm branch=near pad=nop */ goto try_artillery_construction;
cancel_construction:
  cbx = current_colony;
  cbx->building_in_production = 255;
mark_development_complete:
  ((struct ColonyAiState *)cbx)->status_flags_1d |= 128;
/* Finish by evaluating training and further unit dispatch. */
begin_school_training:
  {
      int16_t v = count_colony_flag_chain(BUILDING_SCHOOLHOUSE);
      school_tier = v;
      if (v != 3) goto no_highest_school_bonus;
      v = 1;
      /* @casm branch=short pad=nop */ goto calculate_training_delay;
    no_highest_school_bonus:
      /* @casm form=sub-zero */ v = 0;
    calculate_training_delay:
      v += school_tier;
      v <<= 2;
      training_delay = v;
      /* @casm branch=near */
      if (school_tier == 0) goto check_population_training;
      {
        struct Colony *col = current_colony;
        if ((int8_t)(uint8_t)v <= ((struct ColonyAiState *)col)->dispatch_counter) goto initialize_training_preference;
        /* @casm branch=near */ goto check_population_training;
      initialize_training_preference:
        preferred_profession = -1;
        if ((int8_t)col->population >= 10) goto begin_profession_demand_scan;
      }
  }
  {
      {
          int16_t comparison_value = food_occupation_count;
          if (food_worker_professions > comparison_value) goto begin_profession_demand_scan;
      }
      {
          int16_t count_colonists_by_profession_result = count_colonists_by_profession(PROF_EXPERT_FISHERMAN);
          if (count_colonists_by_profession_result >= water_tiles) goto prefer_farmer_training;
      }
      preferred_profession = PROF_EXPERT_FISHERMAN;
      goto begin_profession_demand_scan;
  }
prefer_farmer_training:
  {
      preferred_profession = PROF_EXPERT_FARMER;
  }
begin_profession_demand_scan:
  {
      worker_index = 0;
      goto check_profession_group;
  }
set_worker_requirement:
  acc = 2;
check_worker_requirement:
  if (acc <= worker_count) goto inspect_profession_demand;
next_profession_group:
  /* @casm form=inc */ ++worker_index;
check_profession_group:
  if (worker_index >= 6) goto initialize_training_candidates;
  {
      int16_t lro = worker_index;
      /* @casm loc=cx init=uninit */ int16_t gc;
      lro <<= 2;
      {
        uint8_t g = ((uint8_t *)ai_production_groups)[lro];
        /* @casm form=sub-zero */ acc = g;
      }
      /* @casm form=wide-copy */ gc = acc;
      construction_group = gc;
      acc = (/* @casm stage=after-push */ count_colony_flag_chain(acc));
      worker_count = acc;
  }
  if ((uint8_t)construction_group != 3) goto set_worker_requirement;
  acc = 1;
  goto check_worker_requirement;
inspect_profession_demand:
  {
      int16_t loaded_record_offset = worker_index;
      loaded_record_offset <<= 2;
      loaded_record_offset = (uint8_t)production_group_cargo_bytes[loaded_record_offset];
      loaded_record_offset <<= 1;
      if (*(uint16_t *)(((uint8_t *)prod_delta_table) + (uint16_t)(loaded_record_offset)) == 0) goto next_profession_group;
      loaded_record_offset = worker_index;
      loaded_record_offset <<= 2;
      int16_t table_value = (uint8_t)production_group_profession_bytes[loaded_record_offset];

      if (profession_counts[table_value] != 0) goto next_profession_group;
  }
  {
      {
          int16_t copied_value = worker_index;
          preferred_profession = copied_value;
      }
      /* @casm branch=short pad=nop */ goto next_profession_group;
  }
initialize_training_candidates:
  {
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
          candidate_count = zero;
          worker_index = zero;
      }
      /* @casm branch=short pad=nop */ goto check_worker_training;
  }
inspect_worker_training:
  {
      occupation = get_colony_status_at_rank(worker_index);
      {
          int16_t profession_value = get_player_field_40(worker_index);
          profession = profession_value;
          if (/* @casm form=or */ unit_type_check_c(profession_value) == 0) goto check_worker_training_eligibility;
      }
  }
  {
      int16_t comparison_value = occupation;
      if (profession == comparison_value) goto next_worker_training;
      if (comparison_value == 19) goto next_worker_training;
  }
check_worker_training_eligibility:
  {
      if (profession == PROF_INDIAN_CONVERT) goto next_worker_training;
      if (candidate_count >= 25) goto next_worker_training;
      {
          int16_t loaded_value = worker_index;
          profession_counts[candidate_count] = loaded_value;
      }
      /* @casm form=inc */ ++candidate_count;
  }
next_worker_training:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_worker_training:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      loaded_population += census_alive_count;
      if (loaded_population > worker_index) goto inspect_worker_training;
      if (candidate_count == 0) goto check_population_training;
      acc = candidate_count;
      /* @casm form=dec */ --acc;
      acc = random_in_range(0, acc);
      {
        int16_t r = acc;
        random_candidate = r;
        r <<= 1;
        acc = *(int16_t *)((uint8_t *)profession_counts + r);
        selected_worker = acc;
      }
  }
  if (preferred_profession >= 0) {
    acc = preferred_profession;
  } else {
    acc = get_colony_status_at_rank(acc);
  }
  occupation = acc;
  (/* @casm order=rtl */ set_player_field_40(selected_worker, acc));
  ((struct ColonyAiState *)current_colony)->dispatch_counter = 0;
check_population_training:
  {
      /* @casm branch=near */
      if (needs_population == 0) goto check_final_horse_reserve;
  }
  {
#ifdef __CASM__
      struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
      struct Nation *n = current_nation;
#endif
      if (((int8_t *)n)[1] <= 25) goto read_training_cost;
      /* @casm branch=near */ goto check_final_horse_reserve;
    read_training_cost:
      {
        int32_t need = (int16_t)base_training_cost;
#ifdef __CASM__
        /* @casm loc=dx init=uninit */ int16_t need_hi = (int16_t)(need >> 16);
        uint16_t need_lo = (uint16_t)need;
        /* Nation.gold high and low words at offsets 44 and 42. */
        if (*(int16_t *)((uint8_t *)n + 44) >= need_hi) goto compare_training_gold;
        /* @casm branch=near */ goto check_final_horse_reserve;
      compare_training_gold:
        /* @casm flags=reuse */ if (*(int16_t *)((uint8_t *)n + 44) > need_hi) goto initialize_paid_training;
        if (*(uint16_t *)((uint8_t *)n + 42) >= need_lo) goto initialize_paid_training;
        /* @casm branch=near */ goto check_final_horse_reserve;
#else
        if (n->gold >= need) goto initialize_paid_training;
        goto check_final_horse_reserve;
#endif
      }
  }
initialize_paid_training:
  {
      selected_worker = -1;
      {
          /* @casm loc=ax form=sub-zero init=uninit */ int16_t zero = 0;
          trained_worker_count = zero;
          worker_index = zero;
      }
      goto check_paid_training_worker;
  }
inspect_paid_training_worker:
  acc = get_player_field_40(worker_index);
  occupation = acc;
  if (/* @casm form=or */ acc == 0) {
      trained_worker_count |= 1;
  }
  if (/* @casm form=imm16 */ acc == 8) {
      trained_worker_count |= 2;
  }
  if (/* @casm form=or */ unit_type_check_c(acc) != 0) goto next_paid_training_worker;
  if (occupation == 27) goto next_paid_training_worker;
  {
      int16_t copied_value = worker_index;
      selected_worker = copied_value;
  }
next_paid_training_worker:
  {
      /* @casm form=inc */ ++worker_index;
  }
check_paid_training_worker:
  {
      struct Colony *selected_colony = current_colony;
      int16_t loaded_population = (int8_t)selected_colony->population;
      if (loaded_population > worker_index) goto inspect_paid_training_worker;
      occupation = 28;
      if (selected_worker < 0) goto apply_paid_training;
      if (((uint8_t)trained_worker_count & 2) != 0) goto check_farmer_training;
      int16_t get_colony_flag_bit_cur_result = get_colony_flag_bit_cur(BUILDING_DOCKS);
      if (/* @casm form=or */ get_colony_flag_bit_cur_result == 0) goto check_farmer_training;
  }
  {
      occupation = ASSIGN_FISHING;
      /* @casm branch=short pad=nop */ goto apply_paid_training;
  }
check_farmer_training:
  {
      if (((uint8_t)trained_worker_count & 1) != 0) goto apply_paid_training;
      occupation = ASSIGN_FARMING;
  }
apply_paid_training:
  {
      if (occupation == 28) goto check_final_horse_reserve;
      {
          int16_t set_player_field_40_result = set_player_field_40(selected_worker, occupation);
      }
      {
          int16_t lro = selected_worker;
          lro <<= 3;
          {
            int32_t c = (int16_t)*(uint16_t *)(profession_training_cost_bytes + (uint16_t)(lro));
#ifdef __CASM__
            struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
            struct Nation *n = current_nation;
#endif
            n->gold -= c;
          }
      }
  }
  ovl_04_thunk_1AE0__far_191F_0AE0(0x17e0, 1);
check_final_horse_reserve:
  cbx = current_colony;
  if (cbx->stock[CARGO_HORSES] >= 2) goto finish_colony_turn;
  if ((int16_t)turn < 40) goto finish_colony_turn;
  acc = find_or_report_unit_at_tile(cbx->x, cbx->y);
  unit_index = acc;
#ifndef __CASM__
  if (acc < 0) goto finish_colony_turn;
#endif
  {
      int16_t bx_value = acc * UNIT_STRIDE;
      /* @casm form=sub-zero */ bx_value = unit_type_bytes[bx_value];
      /* @casm form=shift-add */ bx_value *= UNIT_TYPE_PROPS_STRIDE;
      if (unit_transport_flag_bytes[bx_value] == 0) goto finish_colony_turn;
  }
  {
#ifdef __CASM__
      struct Nation *n = (struct Nation *)ovl14_current_nation_offset;
#else
      struct Nation *n = current_nation;
#endif
      if ((int32_t)n->gold < 10) goto finish_colony_turn;
      n->gold -= 10;
  }
  current_colony->stock[CARGO_HORSES] = 2;
finish_colony_turn:
  {
      ai_colony_active_flag = 0;
      return;
  }
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x1a1f:0x5b4 label=loc_2A6E */
/* @casm-thunk target=0x1a1f:0x5c0 label=loc_2A73 */
/* @casm-thunk target=0x1a1f:0x5cc label=loc_2A78 */
/* @casm-thunk target=0x1a1f:0x5d8 label=loc_2A7D */
/* @casm-thunk target=0x1a1f:0x5e4 label=loc_2A82 */
/* @casm-pad bytes=9 byte=0x00 */
