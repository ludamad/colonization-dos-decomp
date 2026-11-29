#include "viceroy_diff_bridge.h"
#include "dos_snapshot.h"
#include "trade_route_harness.h"
#include <string.h>
#include <limits.h>

extern uint8_t *seg001_map_layer_a, *seg001_map_layer_b, *seg001_map_layer_c, *seg001_map_layer_d;
extern uint16_t seg001_screen_a_base_offset, seg001_screen_a_segment;
extern uint16_t seg001_screen_b_base_offset, seg001_screen_b_segment;
extern uint16_t seg001_screen_c_base_offset, seg001_screen_c_segment;
extern uint16_t seg001_screen_d_base_offset, seg001_screen_d_segment;
extern int16_t terrain_resource_table[29], resource_seed, terrain_display_mode;
extern int8_t building_type_table[19];
extern uint8_t colony_work_slot_count_by_tier[5];
extern int16_t seg001_firepower_base_by_side[2];
extern struct { uint8_t low_flags, high_flags; } seg001_firepower_side_flags[2];
extern uint8_t screen_read_c(int16_t,int16_t);
extern void xor_visitor_nibble_lo(int16_t,int16_t,uint8_t);
extern int16_t find_nth_unit_in_chain(int16_t,int16_t);
extern int16_t count_chain_links(uint8_t, uint8_t);
extern void init_cargo_tracking(int16_t,int16_t,int16_t,int16_t);
extern void update_cargo_tracking(int16_t,int16_t);
extern void adjust_cargo_for_building(int16_t,int16_t);
extern int16_t get_colony_tile_terrain_flag(int16_t,int16_t);
extern int16_t find_colony_at_coords(int16_t,int16_t);
extern int16_t get_state_nibble_tier(int16_t);
extern int16_t get_colony_slot_limits(int16_t *,int16_t *);
extern int16_t check_unit_buildable(uint8_t);
extern int16_t get_unit_cost_and_moves(uint8_t,int16_t *);
extern int16_t classify_unit_type(uint8_t,int16_t *);
extern int16_t get_colony_status_at_rank(uint8_t);
extern int16_t get_player_field_40(uint8_t);
extern int16_t set_player_field_40(uint8_t,uint8_t);
extern uint8_t seg002_wagon_train_count_by_nation[];
extern uint8_t seg002_terrain_prod_table[];
extern uint8_t seg002_terrain_penalty_table[];
extern void clear_unit_field1_hi(int16_t);

extern int16_t get_field_slot_cargo(int16_t,int16_t,int16_t *);
extern int16_t is_unit_in_prof_range(int16_t,int16_t,uint8_t,uint8_t);
extern int16_t count_units_in_prof_range(int16_t,int16_t,uint8_t,uint8_t);
extern int16_t is_tile_improvement_flag_set(int16_t,int16_t,uint8_t);
extern int16_t count_tile_improvement_flags(int16_t,int16_t,int16_t);
extern uint32_t ov06_lmul(uint32_t,uint32_t);
/* VROOMM overlay routines (ovl_03, 04, 06, 07, 08, 11, 13, 14, 15, 16, 19) */
extern int16_t ovl03_colony_visible_to_nation(int16_t,int16_t);
extern int16_t ovl03_can_export_cargo(int16_t);
extern int16_t get_europe_discounted_commodity_price(int16_t);
extern int16_t get_europe_adjusted_commodity_price(int16_t);
extern uint16_t is_commodity_boycotted(int16_t);
extern int16_t founding_father_year_tier(void);
extern void set_founding_father_flag(int16_t,int16_t,int16_t);
extern int16_t find_transport_capacity(int16_t,int16_t,int16_t);
extern int16_t unit_at_route_destination(int16_t,int16_t);
extern void consume_pioneer_tools(int16_t);
extern int16_t ship_can_enter_ocean_tile(int16_t,int16_t,int16_t);
extern void clear_village_missions(int16_t,int16_t);
extern uint16_t ovl_13_constant_one(void);
extern void clear_ai_priority_entry(int16_t,int16_t);
extern uint8_t encode_colony_order(uint16_t);
extern int16_t choose_colony_construction(int16_t);
extern int16_t needs_production_workers(int16_t);
extern int16_t calculate_ship_adjusted_strength(int16_t);
extern int16_t ov16_promoted_profession(int16_t);
extern int16_t ov16_choose_best_defender(int16_t,int16_t);
extern int16_t ovl19_direction_from_delta(int16_t,int16_t);
extern uint16_t turn, year;
extern int16_t seg001_combat_native_context;
extern int16_t seg001_combat_target_colony;
extern int16_t seg001_combat_deferred_terrain_cost;
extern uint8_t seg001_selected_colony_is_owned;
extern uint8_t view_nation;
extern struct CombatTerrainCost seg001_combat_terrain_cost[29];
extern uint8_t colony_ship_type[];
static DosSnapshot snap;
static uint32_t planes[4], loaded_base;
static int loaded;
static struct SpriteResource sprite;
static uint16_t rd(const uint8_t *p) { return (uint16_t)(p[0] | (p[1]<<8)); }
static uint32_t far_linear(const uint8_t *p) { return rd(p) + 16u*rd(p+2); }
static uint8_t *const buffers[] = {snap.plane_a,snap.plane_b,snap.plane_c,snap.plane_d};
/* These packed structures have byte-exact DOS layout (asserted in overlay_stubs.h).
 * The supported native hosts are little-endian. Copy whole records, including
 * unnamed fields, rather than the lossy historical snapshot field loader. */
#define RECORDS(X) \
 X(Unit,0x3144,300) X(Colony,0x5D46,48) X(Player,0x540E,4) \
 X(Tribe,0x54EC,84) X(NativeNation,0x5AD6,8) X(Nation,0x8808,4)
#define TABLES(X) \
 X(x_offsets,0x00B4,8) X(y_offsets,0x00BE,8) \
 X(colony_x_coords,0x00C8,20) X(colony_y_coords,0x00DE,20) \
 X(terrain_resource_table,0x0192,58) X(building_type_table,0x02F4,19) \
 X(colony_work_slot_count_by_tier,0x0329,5) \
 X(prod_delta_table,0x8DC8,40) X(cap_table,0x8E0A,40) \
 X(overflow_table,0x8E32,40) X(unit_prod_table,0x8E5A,40) \
 X(seg001_firepower_side_flags,0x8D00,4) X(seg001_firepower_base_by_side,0x8D06,4) \
 X(wagon_train_limit_by_nation,0x9298,4) X(seg002_wagon_train_count_by_nation,0x9258,76)
#define SCALARS(X) \
 X(active_nation,0x5394,1) X(view_nation,0x5396,1) X(year,0x538A,2) X(turn,0x538E,2) \
 X(seg001_combat_native_context,0x1B04,2) X(seg001_combat_target_colony,0x1B06,2) \
 X(seg001_combat_deferred_terrain_cost,0x8D04,2) X(seg001_selected_colony_is_owned,0xA897,1) \
 X(tribe_count,0x539A,2) X(unit_count,0x539C,2) \
 X(colony_count,0x539E,2) X(difficulty,0x53A6,1) \
 X(map_size_x,0x853A,2) X(map_size_y,0x853C,2) \
 X(resource_seed,0x0190,2) X(terrain_display_mode,0x018E,2) \
 X(current_colony_flag_id,0x8DC6,2) X(production_query_colonist_slot,0x8D7C,2) \
 X(resource_work_tally,0xA896,1)
int vdiff_load_ram(const uint8_t *ram, uint32_t base) {
    unsigned i; uint32_t size, ptr;
    uint16_t endian=1;
    loaded=0;
    if (!ram || base> DOS_RAM_BYTES-DOS_DS_SIZE || *(uint8_t *)&endian!=1) return -1;
    memcpy(snap.ds,ram+base,DOS_DS_SIZE);
    snap.map_w=rd(snap.ds+0x853A); snap.map_h=rd(snap.ds+0x853C);
    size=(uint32_t)snap.map_w*snap.map_h;
    if (!size || size>DOS_MAX_MAP_BYTES) return -2;
    snap.map_bytes=(uint16_t)size;
    /* Actual resident map pointers are DS:015C..016B; 852A is zero in
     * MEMDUMP.BIN. Use the addresses consumed by screen_ptr_a/b/c/d. */
    for(i=0;i<4;i++){
        planes[i]=far_linear(snap.ds+0x15C+4*i);
        if(planes[i]>DOS_RAM_BYTES-size) return -3;
        memcpy(buffers[i],ram+planes[i],size);
    }
    memcpy(g_dos_ds,snap.ds,DOS_DS_SIZE);
#define LOAD_REC(name,off,n) memcpy(name,snap.ds+off,(n)*sizeof(name[0]));
    RECORDS(LOAD_REC)
#undef LOAD_REC
#define LOAD_TABLE(name,off,n) memcpy(name,snap.ds+off,n);
    TABLES(LOAD_TABLE)
#undef LOAD_TABLE
#define LOAD_SCALAR(name,off,n) memcpy(&name,snap.ds+off,n);
    SCALARS(LOAD_SCALAR)
#undef LOAD_SCALAR
    memcpy(UnitTypeProps,snap.ds+0x5230,23*sizeof(UnitTypeProps[0]));
    for(i=0;i<42;i++){
        const uint8_t *r=snap.ds+0x8F82+12*i;
        BuildingRecord[i]=(struct BuildingRecord){rd(r),r[2],r[3],r[4],r[6],r[7],r[8],rd(r+10)};
    }
    for(i=0;i<28;i++){
        const uint8_t *r=snap.ds+0x8EA2+8*i;
        UnitTypeTable[i]=(struct UnitTypeTable){rd(r),rd(r+2),(int16_t)rd(r+4)};
    }
    memcpy(seg002_terrain_prod_table,snap.ds+0x2F7B,29*16);
    memcpy(seg002_terrain_penalty_table,snap.ds+0x2F7A,29*16);
    for(i=0;i<29;i++) seg001_combat_terrain_cost[i].cost=snap.ds[0x2F77+16*i];
    memcpy(colony_ship_type,snap.ds+0x5AD8,8*78);
    ptr=rd(snap.ds+0x8542);
    current_colony=NULL;
    if(ptr>=0x5D46 && (ptr-0x5D46)%202==0 && (ptr-0x5D46)/202<48){
        current_colony_id=(uint16_t)((ptr-0x5D46)/202);
        current_colony=&Colony[current_colony_id];
    } else return -4;
    seg001_map_layer_a=buffers[0]; seg001_map_layer_b=buffers[1];
    seg001_map_layer_c=buffers[2]; seg001_map_layer_d=buffers[3];
#define PTR(layer,i) seg001_screen_##layer##_base_offset=rd(snap.ds+0x15C+4*i); seg001_screen_##layer##_segment=rd(snap.ds+0x15E + 4*i);
    PTR(a,0) PTR(b,1) PTR(c,2) PTR(d,3)
#undef PTR
    ptr=far_linear(snap.ds+0x083E);
    if(ptr+0x156> DOS_RAM_BYTES) return -5;
    sprite.descriptor23_width=(int16_t)rd(ram+ptr+0x152);
    sprite.descriptor23_height=(int16_t)rd(ram+ptr+0x154);
    sprite_resource=&sprite;
    tr_reset_spies();
    loaded_base=base; loaded=1;
    return 0;
}
int vdiff_export_ram(uint8_t *ram,uint32_t base) {
    unsigned i;
    if(!loaded || !ram || base!=loaded_base) return -1;
    memcpy(ram+base,g_dos_ds,DOS_DS_SIZE);
#define SAVE_REC(name,off,n) memcpy(ram+base+off,name,(n)*sizeof(name[0]));
    RECORDS(SAVE_REC)
#undef SAVE_REC
#define SAVE_TABLE(name,off,n) memcpy(ram+base+off,name,n);
    TABLES(SAVE_TABLE)
#undef SAVE_TABLE
#define SAVE_SCALAR(name,off,n) memcpy(ram+base+off,&name,n);
    SCALARS(SAVE_SCALAR)
#undef SAVE_SCALAR
    for(i=0;i<4;i++) memcpy(ram+planes[i],buffers[i],snap.map_bytes);
    return 0;
}
/* name, linear entry, CS, argument count, register ABI, result width, call.
 * Pointer arguments are DOS near offsets into the scratch DS region. */
#define P(i) (a[i] ? (int16_t *)(void *)(g_dos_ds+(uint16_t)a[i]) : NULL)
#define U32(lo,hi) ((uint32_t)(uint16_t)(lo) | ((uint32_t)(uint16_t)(hi) << 16))
#define R(X) \
 X(check_bounds_2d,0x037FA,0x037F,2,0,2,check_bounds_2d(a[0],a[1])) \
 X(check_tile_adjacency,0x0382C,0x037F,3,0,2,check_tile_adjacency(a[0],a[1],a[2])) \
 X(screen_ptr_a,0x038E6,0x037F,2,0,4,screen_ptr_a(a[0],a[1])) \
 X(screen_read_a,0x038FE,0x037F,2,0,1,screen_read_a(a[0],a[1])) \
 X(screen_ptr_b,0x0391A,0x037F,2,0,4,screen_ptr_b(a[0],a[1])) \
 X(screen_read_b,0x03932,0x037F,2,0,1,screen_read_b(a[0],a[1])) \
 X(set_map_layer_bit,0x0394E,0x037F,4,0,0,set_map_layer_bit(a[0],a[1],a[2],a[3])) \
 X(screen_read_c,0x0399C,0x037F,2,0,1,screen_read_c(a[0],a[1])) \
 X(screen_read_c_nibble,0x039BA,0x037F,2,0,1,screen_read_c_nibble(a[0],a[1])) \
 X(xor_visitor_nibble_lo,0x039CC,0x037F,3,0,0,(xor_visitor_nibble_lo(a[0],a[1],a[2]),0)) \
 X(read_visitor_nibble_hi,0x039F0,0x037F,2,0,1,read_visitor_nibble_hi(a[0],a[1])) \
 X(find_colony_at_tile,0x03A90,0x037F,2,0,2,find_colony_at_tile(a[0],a[1])) \
 X(screen_read_d,0x03AE8,0x037F,2,0,1,screen_read_d(a[0],a[1])) \
 X(get_colony_owner_at_tile,0x03B04,0x037F,2,0,2,get_colony_owner_at_tile(a[0],a[1])) \
 X(get_indian_nation_at_tile,0x03B48,0x037F,2,0,2,get_indian_nation_at_tile(a[0],a[1])) \
 X(get_european_at_tile,0x03B82,0x037F,2,0,2,get_european_at_tile(a[0],a[1])) \
 X(get_tribe_at_tile,0x03BD4,0x037F,2,0,2,get_tribe_at_tile(a[0],a[1])) \
 X(get_tile_resource_type,0x03CA0,0x037F,2,0,2,get_tile_resource_type(a[0],a[1])) \
 X(check_tile_has_rumor,0x03D88,0x037F,2,0,2,check_tile_has_rumor(a[0],a[1])) \
 X(normalize_direction_angle,0x03E04,0x037F,1,0,1,normalize_direction_angle(a[0])) \
 X(decode_packed_byte,0x03E4E,0x03E4,1,0,2,decode_packed_byte(a[0])) \
 X(get_terrain_type_ex,0x03E7A,0x03E4,2,0,2,get_terrain_type_ex(a[0],a[1])) \
 X(check_tile_is_ocean,0x03EB4,0x03E4,2,0,2,check_tile_is_ocean(a[0],a[1])) \
 X(find_unit_chain_tail_a,0x04272,0x0427,1,1,2,find_unit_chain_tail_a(a[0])) \
 X(get_unit_next_link,0x042BA,0x0427,1,1,2,get_unit_next_link(a[0])) \
 X(find_nth_unit_in_chain,0x0439E,0x0427,2,1,2,find_nth_unit_in_chain(a[0],a[1])) \
 X(find_nth_cargo_unit_in_chain,0x043F0,0x0427,2,1,2,find_nth_cargo_unit_in_chain(a[0],a[1])) \
 X(get_unit_defense_rating,0x048CA,0x0427,1,0,1,get_unit_defense_rating(a[0])) \
 X(check_nation_adjacent_to_tile,0x04E6E,0x0427,3,0,2,check_nation_adjacent_to_tile(a[0],a[1],a[2])) \
 X(get_tile_visibility_flags,0x04F0A,0x0427,3,0,2,get_tile_visibility_flags(a[0],a[1],a[2])) \
 X(update_unit_field_02,0x057CE,0x0427,1,0,0,update_unit_field_02(a[0])) \
 X(calc_unit_firepower,0x0582A,0x057E,2,0,2,calc_unit_firepower(a[0],a[1])) \
 X(get_player_flag_bit,0x061B2,0x05EB,1,0,2,get_player_flag_bit(a[0])) \
 X(set_player_flag_bit,0x061D6,0x05EB,2,0,0,set_player_flag_bit(a[0],a[1])) \
 X(get_colony_flag_bit,0x0620E,0x05EB,2,0,2,get_colony_flag_bit(a[0],a[1])) \
 X(get_colony_flag_bit_cur,0x0623E,0x05EB,1,0,2,get_colony_flag_bit_cur(a[0])) \
 X(count_colony_flag_chain,0x0624E,0x05EB,1,0,2,count_colony_flag_chain(a[0])) \
 X(get_max_production_tier,0x06320,0x05EB,0,0,2,get_max_production_tier()) \
 X(find_colony_at_coords,0x06492,0x05EB,2,0,2,find_colony_at_coords(a[0],a[1])) \
 X(get_colony_tile_terrain_flag,0x064D0,0x05EB,2,0,2,get_colony_tile_terrain_flag(a[0],a[1])) \
 X(set_colony_tile_terrain,0x06518,0x05EB,3,0,0,set_colony_tile_terrain(a[0],a[1],a[2])) \
 X(get_colony_field_70,0x06556,0x05EB,2,0,1,get_colony_field_70(a[0],a[1])) \
 X(get_difficulty_multiplier,0x06900,0x05EB,0,0,2,get_difficulty_multiplier()) \
 X(get_building_type,0x0699C,0x05EB,1,0,2,get_building_type(a[0])) \
 X(init_cargo_tracking,0x06A02,0x05EB,4,0,0,(init_cargo_tracking(a[0],a[1],a[2],a[3]),0)) \
 X(update_cargo_tracking,0x06A46,0x05EB,2,0,0,(update_cargo_tracking(a[0],a[1]),0)) \
 X(adjust_cargo_for_building,0x06A84,0x05EB,2,0,0,(adjust_cargo_for_building(a[0],a[1]),0)) \
 X(check_resource_over_limit,0x06B02,0x05EB,1,0,2,check_resource_over_limit(a[0])) \
 X(get_state_nibble,0x06B2A,0x05EB,1,0,2,get_state_nibble(a[0])) \
 X(set_state_nibble,0x06B6C,0x05EB,2,0,0,set_state_nibble(a[0],a[1])) \
 X(get_colony_status_at_rank,0x06CC8,0x05EB,1,0,2,get_colony_status_at_rank(a[0])) \
 X(get_player_field_40,0x06D02,0x05EB,1,0,2,get_player_field_40(a[0])) \
 X(set_player_field_40,0x06D3C,0x05EB,2,0,0,set_player_field_40(a[0],a[1])) \
 X(get_state_nibble_tier,0x06D84,0x05EB,1,0,2,get_state_nibble_tier(a[0])) \
 X(count_colonists_by_occupation,0x07226,0x05EB,1,0,2,count_colonists_by_occupation(a[0])) \
 X(count_colonists_by_profession,0x0725C,0x05EB,1,0,2,count_colonists_by_profession(a[0])) \
 X(get_colony_slot_limits,0x074B4,0x05EB,2,0,2,get_colony_slot_limits(P(0),P(1))) \
 X(classify_unit_type,0x091A8,0x05EB,2,0,2,classify_unit_type(a[0],P(1))) \
 X(get_unit_cost_and_moves,0x0925A,0x05EB,2,0,2,get_unit_cost_and_moves(a[0],P(1))) \
 X(check_unit_buildable,0x09500,0x05EB,1,0,2,check_unit_buildable(a[0])) \
 X(fill_production_slots,0x06C3E,0x05EB,2,0,2,fill_production_slots(P(0),a[1])) \
 X(get_terrain_production_bonus,0x076AA,0x05EB,2,0,2,get_terrain_production_bonus(a[0],a[1])) \
 X(compute_field_production,0x0779C,0x05EB,4,0,2,compute_field_production(a[0],a[1],P(2),a[3])) \
 X(check_can_produce,0x09304,0x05EB,1,0,2,check_can_produce(a[0])) \
 X(clear_unit_field1_hi,0x04BC4,0x0427,1,0,0,(clear_unit_field1_hi(a[0]),0)) \
 X(clear_chain_field1_hi,0x04BD8,0x0427,1,0,0,clear_chain_field1_hi(a[0])) \
 X(set_unit_field1_hi,0x04C02,0x0427,2,0,0,set_unit_field1_hi(a[0],a[1])) \
 X(set_chain_field1_hi,0x04C1C,0x0427,2,0,0,(set_chain_field1_hi(a[0],a[1]),0)) \
 X(get_unit_field15_lo,0x051D4,0x0427,1,0,2,get_unit_field15_lo(a[0])) \
 X(set_unit_field15_lo,0x051E4,0x0427,2,0,0,set_unit_field15_lo(a[0],a[1])) \
 X(get_unit_field15_hi,0x051FE,0x0427,1,0,2,get_unit_field15_hi(a[0])) \
 X(set_unit_field15_hi,0x05210,0x0427,2,0,0,set_unit_field15_hi(a[0],a[1])) \
 X(calc_colony_rebel_percent,0x06124,0x05EB,0,0,2,calc_colony_rebel_percent()) \
 X(copy_tile_assignments_forward,0x06BB4,0x05EB,1,0,0,copy_tile_assignments_forward(a[0])) \
 X(set_game_flag_bit,0x06EE0,0x05EB,2,0,0,set_game_flag_bit(a[0],a[1])) \
 X(get_player_category,0x06E9A,0x05EB,2,0,2,get_player_category(a[0],a[1])) \
 X(get_field_slot_cargo,0x07574,0x05EB,3,0,2,get_field_slot_cargo(a[0],a[1],P(2))) \
 X(is_unit_in_prof_range,0x075AE,0x05EB,4,0,2,is_unit_in_prof_range(a[0],a[1],a[2],a[3])) \
 X(count_units_in_prof_range,0x075EE,0x05EB,4,0,2,count_units_in_prof_range(a[0],a[1],a[2],a[3])) \
 X(is_tile_improvement_flag_set,0x07632,0x05EB,3,0,2,is_tile_improvement_flag_set(a[0],a[1],a[2])) \
 X(count_tile_improvement_flags,0x0766A,0x05EB,3,0,2,count_tile_improvement_flags(a[0],a[1],a[2])) \
 X(get_nation_bit_flag,0x09810,0x0981,2,0,2,get_nation_bit_flag(a[0],a[1])) \
 X(get_colony_treasury,0x063F4,0x05EB,1,0,4,get_colony_treasury(a[0])) \
 X(crt_signed_long_divide,0x0E096,0x0D1D,4,0,4,crt_signed_long_divide_words(a[0],a[1],a[2],a[3])) \
 X(crt_lmul,0x0E130,0x0D1D,4,0,4,ov06_lmul(U32(a[0],a[1]),U32(a[2],a[3]))) \
 X(ovl03_colony_visible_to_nation,0x19B86,0x191F,2,0,2,ovl03_colony_visible_to_nation(a[0],a[1])) \
 X(ovl03_can_export_cargo,0x19BB0,0x191F,1,0,2,ovl03_can_export_cargo(a[0])) \
 X(get_europe_discounted_commodity_price,0x19BDA,0x191F,1,0,2,get_europe_discounted_commodity_price(a[0])) \
 X(get_europe_adjusted_commodity_price,0x19E2E,0x191F,1,0,2,get_europe_adjusted_commodity_price(a[0])) \
 X(is_commodity_boycotted,0x19EC8,0x191F,1,0,2,is_commodity_boycotted(a[0])) \
 X(founding_father_year_tier,0x1A236,0x1A1F,0,0,2,founding_father_year_tier()) \
 X(set_founding_father_flag,0x1A228,0x1A1F,3,0,0,(set_founding_father_flag(a[0],a[1],a[2]),0)) \
 X(find_transport_capacity,0x1A390,0x1A1F,3,0,2,find_transport_capacity(a[0],a[1],a[2])) \
 X(unit_at_route_destination,0x1A3F2,0x1A1F,2,0,2,unit_at_route_destination(a[0],a[1])) \
 X(consume_pioneer_tools,0x1A3D6,0x1A1F,1,0,0,(consume_pioneer_tools(a[0]),0)) \
 X(ship_can_enter_ocean_tile,0x1A444,0x1A1F,3,0,2,ship_can_enter_ocean_tile(a[0],a[1],a[2])) \
 X(clear_village_missions,0x1A588,0x1A1F,2,0,0,(clear_village_missions(a[0],a[1]),0)) \
 X(ovl_13_constant_one,0x1A6CC,0x1A1F,0,0,2,ovl_13_constant_one()) \
 X(clear_ai_priority_entry,0x1A690,0x1A1F,2,0,0,(clear_ai_priority_entry(a[0],a[1]),0)) \
 X(encode_colony_order,0x1A7BC,0x1A1F,1,0,1,encode_colony_order((uint16_t)a[0])) \
 X(choose_colony_construction,0x1A7A4,0x1A1F,1,1,2,choose_colony_construction(a[0])) \
 X(needs_production_workers,0x1A7B0,0x1A1F,1,0,2,needs_production_workers(a[0])) \
 X(calculate_ship_adjusted_strength,0x1A816,0x1A1F,1,0,2,calculate_ship_adjusted_strength(a[0])) \
 X(ov16_promoted_profession,0x1A8AC,0x1A1F,1,0,2,ov16_promoted_profession(a[0])) \
 X(ov16_choose_best_defender,0x1A648,0x1A1F,2,0,2,ov16_choose_best_defender(a[0],a[1])) \
 X(ovl19_direction_from_delta,0x1A78C,0x1A1F,2,1,2,ovl19_direction_from_delta(a[0],a[1]))
#define ENUM(name,ip,cs,n,cc,w,call) ID_##name,
enum {R(ENUM) N_FUNCS};
#define ROW(name,ip,cs,n,cc,w,call) {#name,ip,cs,n,cc,w},
static const struct {const char *name; uint32_t ip; uint16_t cs; int n,cc,w;} funcs[]={R(ROW)};
static int valid(int i){return i>=0 && i<N_FUNCS;}
int vdiff_func_count(void){return N_FUNCS;}
const char *vdiff_func_name(int i){return valid(i)?funcs[i].name:NULL;}
uint32_t vdiff_func_dos_ip(int i){return valid(i)?funcs[i].ip:0;}
uint16_t vdiff_func_dos_cs(int i){return valid(i)?funcs[i].cs:0;}
int vdiff_func_nargs(int i){return valid(i)?funcs[i].n:-1;}
int vdiff_func_call_conv(int i){return valid(i)?funcs[i].cc:-1;}
int vdiff_func_return_width(int i){return valid(i)?funcs[i].w:-1;}
int32_t vdiff_call(int i,const int16_t *a,int n){
    int32_t result;
    if(!loaded || !valid(i) || n!=funcs[i].n || (n && !a))return INT32_MIN;
    switch(i){
#define CALL(name,ip,cs,n,cc,w,call) case ID_##name: result=(int32_t)(call); break;
    R(CALL)
#undef CALL
    default:return INT32_MIN;
    }
    return funcs[i].w==0?0:result;
}

/* Diagnostic-only overlay log sinks are normally optimized away at -O1.
 * Keep the same behavior in the -O0 debugger executable. */
void ovl12_debug_log_1(uint16_t fmt) {(void)fmt;}
void ovl12_debug_log_2(uint16_t fmt,int16_t a) {(void)fmt;(void)a;}
void ovl12_debug_log_4(uint16_t fmt,int16_t a,int16_t b,int16_t c) {(void)fmt;(void)a;(void)b;(void)c;}
