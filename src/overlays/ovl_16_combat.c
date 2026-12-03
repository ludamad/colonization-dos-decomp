/* Standalone C99 source for overlay 16 (in-game combat, colony raids,
 * cargo capture, promotion and treasure).
 * Original module payload: 14,288 bytes at file offset 0x5AF70.
 * Preserve the original instruction encodings, calling conventions and module offsets. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#include "../defs/types.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker);
extern int16_t ov16_choose_loot_cargo(int16_t cargo_unit, int16_t receiving_unit);
extern int16_t ov16_resolve_defeated_unit(int16_t loser, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y);
extern void ov16_resolve_unit_chain(int16_t chain_head, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y);
extern void ov16_resolve_colony_raid(int16_t colony_entity, int16_t raider, int16_t tribe_index, int16_t force_raid);
extern int16_t ov16_promoted_profession(int16_t profession);
extern void ov16_maybe_promote_unit(int16_t unit_index, int16_t promotion_adjustment, int16_t success_threshold);
extern void ov16_combat_hook_noop(void);
extern void ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
extern void ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
#ifndef __CASM__
int16_t ov16_last_preview_score = 0;
#endif
#endif
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

/* Unit kinds not named in the shared range constants. */
enum CombatUnitKind {
  COMBAT_UNIT_COLONIST = 0,
  COMBAT_UNIT_LAND_ARTILLERY = 11,
  COMBAT_UNIT_GALLEON = 15,
  COMBAT_UNIT_FRIGATE = 17,
  COMBAT_UNIT_MAN_O_WAR = 18,
  COMBAT_UNIT_BRAVE = 19,
  COMBAT_UNIT_ARMED_BRAVE = 20,
  COMBAT_UNIT_MOUNTED_BRAVE = 21,
  COMBAT_UNIT_ARMED_MOUNTED_BRAVE = 22
};

enum ColonyRaidOutcome {
  RAID_NOTHING = 0,
  RAID_STORES = 1,
  RAID_BUILDING = 2,
  RAID_SHIP = 3,
  RAID_GOLD = 4
};

enum CombatRecordStride {
  NATIVE_NATION_STRIDE = 78,
  NATION_STRIDE = 316
};

/* @casm-stub addr=0x181F:0x016E cc=far-caller note="Original alias of append_unit_type_format." */
extern void ov16_append_cargo_type_name(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax note="Typed far-pointer view of sorted_insert_words." */
extern void ov16_sort_cargo_holds(int16_t count, int16_t far *keys, uint8_t far *data);

/* Overlay-local resource views. Unit name IDs use the 14-byte stride at DS:5230,
 * as documented by get_unit_name_ptr; the cargo and nation word tables are
 * indexed by commodity/nation in the original combat-message calls. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov16UnitNameResource {
  uint16_t name_resource_index;
  uint8_t reserved_02[12];
};
#ifndef __CASM__
#pragma pack(pop)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern struct Ov16UnitNameResource Ov16UnitNameResource[];
#else
#define Ov16UnitNameResource (((struct Ov16UnitNameResource *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern uint16_t ov16_commodity_name_resource_ids[16];
#else
#define ov16_commodity_name_resource_ids (((uint16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern uint16_t ov16_nation_name_resource_ids[4];
#else
#define ov16_nation_name_resource_ids (((uint16_t *)(void *)(g_dos_ds + 0x838C)))
#endif

#ifdef __CASM__
/* @casm-stub addr=0x379A seg=0x0000 cc=far-caller */
extern int16_t ov16_choose_best_defender_veneer(int16_t chain_head, int16_t attacker);
#else
#define ov16_choose_best_defender_veneer ov16_choose_best_defender
#endif
#ifdef __CASM__
/* @casm-stub addr=0x379F seg=0x0000 cc=far-caller */
extern int16_t ov16_choose_loot_cargo_veneer(int16_t cargo_unit, int16_t receiving_unit);
#else
#define ov16_choose_loot_cargo_veneer ov16_choose_loot_cargo
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37A4 seg=0x0000 cc=far-caller */
extern int16_t ov16_promoted_profession_veneer(int16_t profession);
#else
#define ov16_promoted_profession_veneer ov16_promoted_profession
#endif
/* @casm-stub addr=0x37A9 seg=0x0000 cc=far-caller */
extern void ov16_resolve_colony_raid_veneer(int16_t attacker_owner, int16_t nearest_colony, int16_t attacker_colony, int16_t unit_removed, int16_t attacker_type);
#ifdef __CASM__
/* @casm-stub addr=0x37AE seg=0x0000 cc=far-caller */
extern void ov16_maybe_promote_unit_veneer(int16_t unit_index, int16_t promotion_adjustment, int16_t success_threshold);
#else
#define ov16_maybe_promote_unit_veneer ov16_maybe_promote_unit
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37B3 seg=0x0000 cc=far-caller */
extern int16_t ov16_resolve_defeated_unit_veneer(int16_t loser, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y);
#else
#define ov16_resolve_defeated_unit_veneer ov16_resolve_defeated_unit
#endif
/* @casm-stub addr=0x37B8 seg=0x0000 cc=far-caller */
extern void ov16_combat_hook_noop_veneer(int16_t nation);
#ifdef __CASM__
/* @casm-stub addr=0x37BD seg=0x0000 cc=far-caller */
extern void ov16_resolve_unit_chain_veneer(int16_t chain_head, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y);
#else
#define ov16_resolve_unit_chain_veneer ov16_resolve_unit_chain
#endif

/* Combat message keys, scratch state and byte-strided views of game records.
 * Explicit register and frame hints preserve Borland's original instruction layout.
 * Reserved BP words are retained even when unused by the recovered C code. */
#ifdef __CASM__
/* @casm-mem addr=0x1B04 */
extern uint16_t ov16_ds_1b04_word;
#else
#define ov16_ds_1b04_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1B04))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B06 */
extern uint16_t ov16_ds_1b06_word;
#else
#define ov16_ds_1b06_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1B06))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B13 */
extern uint8_t ov16_key_lootcapture[12];
#else
#define ov16_key_lootcapture (((uint8_t *)(void *)(g_dos_ds + 0x1B13)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B1F */
extern uint8_t ov16_key_wagoncapture[13];
#else
#define ov16_key_wagoncapture (((uint8_t *)(void *)(g_dos_ds + 0x1B1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B2C */
extern uint8_t ov16_key_colonistcapture2[17];
#else
#define ov16_key_colonistcapture2 (((uint8_t *)(void *)(g_dos_ds + 0x1B2C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B3D */
extern uint8_t ov16_key_colonistcapture[16];
#else
#define ov16_key_colonistcapture (((uint8_t *)(void *)(g_dos_ds + 0x1B3D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BC6 */
extern uint8_t ov16_key_continental[12];
#else
#define ov16_key_continental (((uint8_t *)(void *)(g_dos_ds + 0x1BC6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BD2 */
extern uint8_t ov16_key_veteran[8];
#else
#define ov16_key_veteran (((uint8_t *)(void *)(g_dos_ds + 0x1BD2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BDA */
extern uint8_t ov16_key_valor[6];
#else
#define ov16_key_valor (((uint8_t *)(void *)(g_dos_ds + 0x1BDA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BED */
extern uint8_t ov16_key_kinggalleon[12];
#else
#define ov16_key_kinggalleon (((uint8_t *)(void *)(g_dos_ds + 0x1BED)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C13 */
extern uint8_t ov16_key_europewin[10];
#else
#define ov16_key_europewin (((uint8_t *)(void *)(g_dos_ds + 0x1C13)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C1D */
extern uint8_t ov16_key_europelose[11];
#else
#define ov16_key_europelose (((uint8_t *)(void *)(g_dos_ds + 0x1C1D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C28 */
extern uint8_t ov16_key_burned[7];
#else
#define ov16_key_burned (((uint8_t *)(void *)(g_dos_ds + 0x1C28)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C2F */
extern uint8_t ov16_key_burned2[8];
#else
#define ov16_key_burned2 (((uint8_t *)(void *)(g_dos_ds + 0x1C2F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C37 */
extern uint8_t ov16_key_burned3[8];
#else
#define ov16_key_burned3 (((uint8_t *)(void *)(g_dos_ds + 0x1C37)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C48 */
extern uint8_t ov16_key_captured3[10];
#else
#define ov16_key_captured3 (((uint8_t *)(void *)(g_dos_ds + 0x1C48)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C52 */
extern uint8_t ov16_key_captured[9];
#else
#define ov16_key_captured (((uint8_t *)(void *)(g_dos_ds + 0x1C52)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C5B */
extern uint8_t ov16_key_captured2[10];
#else
#define ov16_key_captured2 (((uint8_t *)(void *)(g_dos_ds + 0x1C5B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C65 */
extern uint8_t ov16_key_indianburncolony[17];
#else
#define ov16_key_indianburncolony (((uint8_t *)(void *)(g_dos_ds + 0x1C65)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C76 */
extern uint8_t ov16_key_indianburncolony2[18];
#else
#define ov16_key_indianburncolony2 (((uint8_t *)(void *)(g_dos_ds + 0x1C76)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C88 */
extern uint8_t ov16_key_indianwincolony[16];
#else
#define ov16_key_indianwincolony (((uint8_t *)(void *)(g_dos_ds + 0x1C88)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C98 */
extern uint8_t ov16_key_indianwincolony2[17];
#else
#define ov16_key_indianwincolony2 (((uint8_t *)(void *)(g_dos_ds + 0x1C98)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CA9 */
extern uint8_t ov16_key_indianwin0[11];
#else
#define ov16_key_indianwin0 (((uint8_t *)(void *)(g_dos_ds + 0x1CA9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CD7 */
extern uint8_t ov16_key_indianbow[10];
#else
#define ov16_key_indianbow (((uint8_t *)(void *)(g_dos_ds + 0x1CD7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CE1 */
extern uint8_t ov16_key_bad_defense[12];
#else
#define ov16_key_bad_defense (((uint8_t *)(void *)(g_dos_ds + 0x1CE1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DFA */
extern uint16_t ov16_ds_2dfa_word;
#else
#define ov16_ds_2dfa_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DFA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E4E */
extern uint16_t ov16_ds_2e4e_word;
#else
#define ov16_ds_2e4e_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E4E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5325 */
extern uint8_t ov16_galleon_cargo_capacity;
#else
#define ov16_galleon_cargo_capacity ((*(uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0xF5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ov16_rng_seed_word;
#else
#define ov16_rng_seed_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D00 */
extern uint16_t ov16_combat_flags_a;
#else
#define ov16_combat_flags_a ((((casm_u_u16 *)(void *)(g_dos_ds + 0x8D00))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D02 */
extern uint16_t ov16_combat_flags_b;
#else
#define ov16_combat_flags_b ((((casm_u_u16 *)(void *)(g_dos_ds + 0x8D02))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D52 */
extern uint8_t ov16_current_native_id_low;
#else
#define ov16_current_native_id_low ((*(uint8_t *)(void *)(((uint8_t *)(void *)&current_colony_id))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC6 */
extern uint8_t ov16_current_colony_idx_low;
#else
#define ov16_current_colony_idx_low ((*(uint8_t *)(void *)(((uint8_t *)(void *)&current_colony_flag_id))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9042 */
extern uint16_t ov16_warehouse_expansion_name;
#else
#define ov16_warehouse_expansion_name ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9042))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x90F6 */
extern uint16_t ov16_capitol_expansion_name;
#else
#define ov16_capitol_expansion_name ((((casm_u_u16 *)(void *)(g_dos_ds + 0x90F6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern uint16_t ov16_raid_gold_low;
#else
#define ov16_raid_gold_low ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB2 */
extern uint16_t ov16_raid_gold_high;
#else
#define ov16_raid_gold_high ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9CB2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA156 */
extern uint16_t ov16_combat_flags_c;
#else
#define ov16_combat_flags_c ((((casm_u_u16 *)(void *)(g_dos_ds + 0xA156))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA158 */
extern uint16_t ov16_combat_flags_d;
#else
#define ov16_combat_flags_d ((((casm_u_u16 *)(void *)(g_dos_ds + 0xA158))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D04 */
extern uint16_t ov16_combat_bonus_word;
#else
#define ov16_combat_bonus_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x8D04))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA154 */
extern uint16_t ov16_loot_all_mode;
#else
#define ov16_loot_all_mode ((((casm_u_u16 *)(void *)(g_dos_ds + 0xA154))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern uint16_t ov16_debug_reveal;
#else
#define ov16_debug_reveal ((*(uint16_t *)(void *)&debug_reveal))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5386 */
extern uint8_t ov16_hint_flags;
#else
#define ov16_hint_flags (hint_flags)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B4D */
extern uint8_t ov16_key_demote[7];
#else
#define ov16_key_demote (((uint8_t *)(void *)(g_dos_ds + 0x1B4D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B54 */
extern uint8_t ov16_key_artillery[10];
#else
#define ov16_key_artillery (((uint8_t *)(void *)(g_dos_ds + 0x1B54)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B5E */
extern uint8_t ov16_key_artillery2[11];
#else
#define ov16_key_artillery2 (((uint8_t *)(void *)(g_dos_ds + 0x1B5E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B69 */
extern uint8_t ov16_key_cargocapture[13];
#else
#define ov16_key_cargocapture (((uint8_t *)(void *)(g_dos_ds + 0x1B69)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B76 */
extern uint8_t ov16_key_shipdamage[11];
#else
#define ov16_key_shipdamage (((uint8_t *)(void *)(g_dos_ds + 0x1B76)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B81 */
extern uint8_t ov16_key_shipsunk[9];
#else
#define ov16_key_shipsunk (((uint8_t *)(void *)(g_dos_ds + 0x1B81)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B8A */
extern uint8_t ov16_key_raidwreak[10];
#else
#define ov16_key_raidwreak (((uint8_t *)(void *)(g_dos_ds + 0x1B8A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B94 */
extern uint8_t ov16_key_raidstores[11];
#else
#define ov16_key_raidstores (((uint8_t *)(void *)(g_dos_ds + 0x1B94)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B9F */
extern uint8_t ov16_key_raidburn[9];
#else
#define ov16_key_raidburn (((uint8_t *)(void *)(g_dos_ds + 0x1B9F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BA8 */
extern uint8_t ov16_key_raidship[9];
#else
#define ov16_key_raidship (((uint8_t *)(void *)(g_dos_ds + 0x1BA8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BB1 */
extern uint8_t ov16_key_raidgold[9];
#else
#define ov16_key_raidgold (((uint8_t *)(void *)(g_dos_ds + 0x1BB1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BBA */
extern uint8_t ov16_key_raidnothing[12];
#else
#define ov16_key_raidnothing (((uint8_t *)(void *)(g_dos_ds + 0x1BBA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BE0 */
extern uint8_t ov16_key_cashtreasure[13];
#else
#define ov16_key_cashtreasure (((uint8_t *)(void *)(g_dos_ds + 0x1BE0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1BFD */
extern uint8_t ov16_key_lootcash[9];
#else
#define ov16_key_lootcash (((uint8_t *)(void *)(g_dos_ds + 0x1BFD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C06 */
extern uint8_t ov16_key_half[5];
#else
#define ov16_key_half (((uint8_t *)(void *)(g_dos_ds + 0x1C06)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C0B */
extern uint8_t ov16_key_evasive[8];
#else
#define ov16_key_evasive (((uint8_t *)(void *)(g_dos_ds + 0x1C0B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DDC */
extern uint16_t ov16_ds_2ddc_word;
#else
#define ov16_ds_2ddc_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DDC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2E4C */
extern uint16_t ov16_ds_2e4c_word;
#else
#define ov16_ds_2e4c_word ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2E4C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1C3F */
extern uint8_t ov16_key_howtowin[9];
#else
#define ov16_key_howtowin (((uint8_t *)(void *)(g_dos_ds + 0x1C3F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CB4 */
extern uint8_t ov16_key_indianlose[11];
#else
#define ov16_key_indianlose (((uint8_t *)(void *)(g_dos_ds + 0x1CB4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CBF */
extern uint8_t ov16_key_indianslaves[13];
#else
#define ov16_key_indianslaves (((uint8_t *)(void *)(g_dos_ds + 0x1CBF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CCC */
extern uint8_t ov16_key_loot[5];
#else
#define ov16_key_loot (((uint8_t *)(void *)(g_dos_ds + 0x1CCC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1CD1 */
extern uint8_t ov16_key_loot2[6];
#else
#define ov16_key_loot2 (((uint8_t *)(void *)(g_dos_ds + 0x1CD1)))
#endif

/* Byte-strided view of Unit.profession (Unit base 0x3144, field offset 0x17). */
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t ov16_unit_profession_bytes[];
#else
#define ov16_unit_profession_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t ov16_unit_x_bytes[];
#else
#define ov16_unit_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t ov16_unit_y_bytes[];
#else
#define ov16_unit_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t ov16_unit_type_bytes[];
#else
#define ov16_unit_type_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t ov16_unit_owner_bytes[];
#else
#define ov16_unit_owner_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3148 */
extern uint8_t ov16_unit_flags_bytes[];
#else
#define ov16_unit_flags_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t ov16_unit_order_bytes[];
#else
#define ov16_unit_order_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t ov16_unit_home_x_bytes[];
#else
#define ov16_unit_home_x_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t ov16_unit_home_y_bytes[];
#else
#define ov16_unit_home_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3150 */
extern uint8_t ov16_unit_holds_bytes[];
#else
#define ov16_unit_holds_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315A */
extern uint8_t ov16_unit_repair_turns_bytes[];
#else
#define ov16_unit_repair_turns_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x16)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5235 */
extern uint8_t ov16_unit_defense_bytes[];
#else
#define ov16_unit_defense_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t ov16_unit_attack_bytes[];
#else
#define ov16_unit_attack_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 */
extern uint8_t ov16_unit_cargo_capacity_bytes[];
#else
#define ov16_unit_cargo_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5238 */
extern uint8_t ov16_unit_transport_weight_bytes[];
#else
#define ov16_unit_transport_weight_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x540E */
extern uint8_t ov16_player_name_bytes[];
#else
#define ov16_player_name_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Player)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x59A5 */
extern uint8_t ov16_native_muskets_bytes[];
#else
#define ov16_native_muskets_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x4B9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x59A8 */
extern uint8_t ov16_native_horse_stock_bytes[];
#else
#define ov16_native_horse_stock_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x4BC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D46 */
extern uint8_t ov16_colony_x_bytes[];
#else
#define ov16_colony_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Colony)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D47 */
extern uint8_t ov16_colony_y_bytes[];
#else
#define ov16_colony_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D48 */
extern uint8_t ov16_colony_name_bytes[];
#else
#define ov16_colony_name_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8394 */
extern uint16_t ov16_king_title_ids[];
#else
#define ov16_king_title_ids (((uint16_t *)(void *)(g_dos_ds + 0x8394)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883A */
extern uint8_t ov16_nation_home_x_bytes[];
#else
#define ov16_nation_home_x_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x32)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883B */
extern uint8_t ov16_nation_home_y_bytes[];
#else
#define ov16_nation_home_y_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x33)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x924C */
extern uint8_t ov16_unit_type_counts[];
#else
#define ov16_unit_type_counts (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925C */
extern uint8_t ov16_ds_925c_bytes[];
#else
#define ov16_ds_925c_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x10)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925D */
extern uint8_t ov16_ds_925d_bytes[];
#else
#define ov16_ds_925d_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x11)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925E */
extern uint8_t ov16_ds_925e_bytes[];
#else
#define ov16_ds_925e_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t ov16_colonist_count[];
#else
#define ov16_colonist_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9414 */
extern uint8_t ov16_ship_capacity[];
#else
#define ov16_ship_capacity (((uint8_t *)(void *)(((uint8_t *)(void *)census_colonist_count) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9418 */
extern uint8_t ov16_ship_count[];
#else
#define ov16_ship_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_ship_count))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9424 */
extern uint8_t ov16_armed_ship_count[];
#else
#define ov16_armed_ship_count (((uint8_t *)(void *)(((uint8_t *)(void *)census_armed_ship_count))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ov16_player_control_bytes[];
#else
#define ov16_player_control_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov16NationTreasury {
  uint8_t pad_00[34];
  uint32_t king_tax_total;
  uint32_t total_gold_earned;
  uint32_t gold;
  uint8_t pad_2e[270];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 */
extern struct Ov16NationTreasury Ov16NationTreasury[];
#else
#define Ov16NationTreasury (((struct Ov16NationTreasury *)(void *)((uint8_t *)(void *)Nation)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F82 */
extern uint8_t ov16_building_name_bytes[];
#else
#define ov16_building_name_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8F82)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F85 */
extern int8_t ov16_ds_8f85_sbytes[];
#else
#define ov16_ds_8f85_sbytes (((int8_t *)(void *)(g_dos_ds + 0x8F85)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8F86 */
extern int8_t ov16_ds_8f86_sbytes[];
#else
#define ov16_ds_8f86_sbytes (((int8_t *)(void *)(g_dos_ds + 0x8F86)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54F6 */
extern int16_t ov16_tribe_credit_words[];
#else
#define ov16_tribe_credit_words (((int16_t *)(void *)(((uint8_t *)(void *)Tribe) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void ov16_seed_random(uint16_t seed);
#else
#define ov16_seed_random call_palette_update
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8DC4 */
extern uint16_t ov16_last_cargo_amount;
#else
#define ov16_last_cargo_amount ((*(uint16_t *)(void *)&nibble_table_base))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x523B */
extern uint8_t ov16_ship_sink_attack_bytes[];
#else
#define ov16_ship_sink_attack_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0xB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x523C */
extern uint8_t ov16_ship_hull_strength_bytes[];
#else
#define ov16_ship_hull_strength_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x978D */
extern uint8_t ov16_ship_tax_unit_types[];
#else
#define ov16_ship_tax_unit_types (((uint8_t *)(void *)(g_dos_ds + 0x978D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x978E */
extern int8_t ov16_ship_tax_drops[];
#else
#define ov16_ship_tax_drops (((int8_t *)(void *)(g_dos_ds + 0x978E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8809 */
extern uint8_t ov16_nation_tax_bytes[];
#else
#define ov16_nation_tax_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C8 */
extern int16_t ov16_nation_peace_timer[];
#else
#define ov16_nation_peace_timer (((int16_t *)(void *)(((uint8_t *)(void *)nation_peace_timer))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9298 */
extern uint8_t ov16_owned_colonies[];
#else
#define ov16_owned_colonies (((uint8_t *)(void *)(((uint8_t *)(void *)census_owned_colonies))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x940C */
extern uint8_t ov16_colony_pop_clamped[];
#else
#define ov16_colony_pop_clamped (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D60 */
extern uint8_t ov16_colony_nation_bytes[];
#else
#define ov16_colony_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D65 */
extern int8_t ov16_colony_pop_sbytes[];
#else
#define ov16_colony_pop_sbytes (((int8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x54EE */
extern uint8_t ov16_tribe_nation_bytes[];
#else
#define ov16_tribe_nation_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern uint8_t ov16_unit_colony_bytes[];
#else
#define ov16_unit_colony_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
/* @casm-stub addr=0x181F:0x0652 cc=far-caller note="Int16 return view of turn_overlay_status_text." */
extern int16_t ov16_status_text_prompt(uint16_t text_offset, int16_t mode);

/* @casm-stub addr=0x181F:0x09AE cc=far-caller note="Word view of report_tile_coordinate field and packed long value." */
extern void ov16_report_coordinate_words(int16_t field, uint16_t low, uint16_t high);

/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee note="Signed int32 view of callee-cleaned crt_lmul." */
extern int32_t crt_lmul_long(int32_t a, int32_t b);

/* resident image 0x1A648; target 0000:0000 */
/* Walk backwards through a tile's unit chain and rank eligible defenders. */
/* @casm-func addr=0x0000 seg=0x0000 size=364 save-regs=si locals="int16_t valid_tile, int16_t native_tile, int16_t tile_x, int16_t tile_y, int16_t tile_ocean, int16_t candidate, int16_t best_score, int16_t best_unit, uint16_t score, int16_t candidate_is_ship" note="Walk the unit chain backwards, score defenders and enforce land/ocean compatibility; later equal scores replace earlier candidates." label=ovl_16_thunk_2458 */
int16_t ov16_choose_best_defender(int16_t chain_head, int16_t attacker) {

  int16_t valid_tile;
  /* @casm init=uninit */ int16_t native_tile;
  int16_t tile_x;
  int16_t tile_y;
  /* @casm init=uninit */ int16_t tile_ocean;
  int16_t candidate;
  int16_t best_score;
  int16_t best_unit;
  uint16_t score;
  int16_t candidate_is_ship;
  /* @casm init=uninit */ int16_t cur_unit;
  best_unit = -1;
  valid_tile = 0;
  best_score = 0;
  if (chain_head < 0) goto find_tail;
  {
    int16_t head = chain_head;
    candidate = head;
    int16_t u_off = head * UNIT_STRIDE;
    /* @casm form=sub-zero */ uint16_t ux = ov16_unit_x_bytes[u_off];
    tile_x = ux;
    /* @casm loc=cx form=sub-zero */ uint16_t uy = ov16_unit_y_bytes[u_off];
    tile_y = uy;
    if (/* @casm form=or */ get_indian_nation_at_tile(ux, uy) < 0) goto not_native;
    {
      /* @casm init=uninit */ int16_t is_native;
      is_native = 1;
      goto set_native;
not_native:
      /* @casm form=sub-zero */ is_native = 0;
set_native:
      native_tile = is_native;
    }
  }
  if (/* @casm form=or */ check_bounds_2d(tile_x, tile_y) == 0) goto find_tail;
  tile_ocean = check_tile_is_ocean(tile_x, tile_y);
  valid_tile = 1;
find_tail:
  cur_unit = find_unit_chain_tail_a(chain_head);
  /* @casm branch=short pad=nop */ goto loop_head;
native_artillery:
  if ((uint8_t)(Unit[attacker].owner & NATION_INDEX_MASK) < (uint8_t)4) goto check_native_tile;
  score <<= 1;
check_native_tile:
  /* @casm branch=near */ if (native_tile == 0) goto check_ship;
  {
    int16_t u_off = candidate * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t utype_b = ov16_unit_type_bytes[u_off];
    /* @casm loc=bx form=sub-zero */ uint16_t utype = utype_b;
    if ((/* @casm form=shift-add */ UnitTypeProps[utype].combat_attack_base) != 0) goto check_ship;
  }
next_unit:
  cur_unit = get_unit_next_link(candidate);
loop_head:
  candidate = cur_unit;
  if (/* @casm form=or */ cur_unit >= 0) goto score_unit;
  /* @casm branch=near */ goto done;
score_unit:
  {
    int16_t firepower = calc_unit_firepower(cur_unit, 0);
    uint16_t ai_score = (/* @casm stage=after-push */ calc_ai_combat_score(candidate, attacker));
    ai_score = (/* @casm form=byte-shift */ (ai_score << 8));
    ai_score -= (uint16_t)firepower;
    ai_score += 255;
    score = ai_score;
  }
  {
    int16_t u_off = candidate * UNIT_STRIDE;
    if (ov16_unit_type_bytes[u_off] != COMBAT_UNIT_LAND_ARTILLERY) goto check_native_tile;
    /* @casm branch=near */ if (native_tile != 0) goto native_artillery;
    if (ov16_unit_order_bytes[u_off] == 5) goto check_native_tile;
    if (ov16_unit_order_bytes[u_off] != 6) goto halve_artillery;
    /* @casm branch=near */ goto check_native_tile;
  }
halve_artillery:
  score >>= 3;
  goto check_native_tile;
check_ship:
  if (valid_tile == 0) goto check_best;
  {
    /* @casm loc=bx */ int16_t u_off = candidate * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[u_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[u_off] > UNIT_TYPE_SHIP_MAX)) goto not_ship;
  }
  candidate_is_ship = 1;
  /* @casm branch=short pad=nop */ goto compare_domain;
not_ship:
  candidate_is_ship = 0;
compare_domain:
  {
    int16_t is_ship = candidate_is_ship;
    if (tile_ocean == is_ship) goto check_best;
  }
  /* @casm branch=near */ goto next_unit;
check_best:
  {
    int16_t cur_best = best_score;
    if (score >= (uint16_t)cur_best) goto accept_best;
  }
  /* @casm branch=near */ goto next_unit;
accept_best:
  best_score = score;
  best_unit = candidate;
  goto next_unit;
done:
  return best_unit;
}
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t ov16_dialog_game[5];
#else
#define ov16_dialog_game (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1B08 */
extern uint8_t ov16_dialog_pick[11];
#else
#define ov16_dialog_pick (((uint8_t *)(void *)(g_dos_ds + 0x1B08)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t ov16_cargo_price_bytes[];
#else
#define ov16_cargo_price_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint32_t ov16_open_cargo_dialog(uint8_t *group, uint8_t *key, int16_t flags);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ov16_add_cargo_item(uint16_t offset, uint16_t segment, uint8_t far *text, int16_t choice);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ov16_run_cargo_dialog(uint16_t offset, uint16_t segment);

/* resident image 0x1A8A0; target 0000:016C */
/* The sorted cargo read uses a constant base displacement to preserve
 * the original BP+SI-0x73 addressing. */
/* Choose a cargo hold through a human dialog or AI value ordering. */
/* @casm-func addr=0x016C seg=0x0000 size=486 save-regs=di,si locals="uint8_t cargo_text[80], int16_t cargo_values[6], int16_t dialog_segment, int16_t dialog_offset, int16_t amount, int16_t selected_hold, int16_t hold, int16_t hold_count, int16_t owner, int16_t cargo_type, uint8_t cargo_hold_indices[6]" note="Human cargo-pick dialog or sorted automated cargo valuation. The far dialog object and packed holds are distinct from stack scratch." label=ovl_16_thunk_26B0 */
int16_t ov16_choose_loot_cargo(int16_t cargo_unit, int16_t receiving_unit) {

  uint8_t cargo_text[80];
  int16_t cargo_values[6];
  int16_t dialog_segment;
  int16_t dialog_offset;
  int16_t amount;
  int16_t selected_hold;
  int16_t hold;
  int16_t hold_count;
  int16_t owner;
  int16_t cargo_type;
  uint8_t cargo_hold_indices[6];
  /* @casm init=uninit */ uint16_t owner_word;
  selected_hold = -1;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    dialog_segment = zero;
    dialog_offset = zero;
  }
  owner_word = ((uint16_t)Unit[receiving_unit].owner & NATION_INDEX_MASK);
  owner = owner_word;
  {
    /* @casm form=sub-zero */ int16_t occupied = (uint8_t)Unit[cargo_unit].holds_occupied;
    hold_count = occupied;
    ov16_loot_all_mode = 0;
    if (/* @casm form=or */ occupied != 0) goto some_cargo;
  }
  /* @casm branch=near */ goto done;
some_cargo:
  selected_hold = 0;
  {
    int16_t one = 1;
    ov16_loot_all_mode = one;
    {
      int16_t free_holds = ovl_07_thunk_21A0__far_1A1F_01A0(receiving_unit, one, one);
      if (free_holds < hold_count) goto choose_method;
    }
  }
  /* @casm branch=near */ goto done;
choose_method:
  /* @casm branch=near */ if (owner >= EUROPEAN_NATION_COUNT) goto automated;
  /* @casm branch=near */ if (Player[owner].control != PLAYER_CONTROL_HUMAN) goto automated;
  {
    /* @casm loc=bx form=lea */ uint8_t *group = ov16_dialog_game;
    /* @casm form=lea */ uint8_t *key = ov16_dialog_pick;
    /* @casm loc=dx form=sub-zero */ int16_t flags = 0;
    uint32_t dialog = ov16_open_cargo_dialog(group, key, flags);
    dialog_offset = (uint16_t)dialog;
    dialog_segment = (uint16_t)(dialog >> 16);
    if (/* @casm form=or */ dialog != 0) goto fill_dialog;
  }
  /* @casm branch=near */ goto done;
fill_dialog:
  (/* @casm order=rtl */ ov16_add_cargo_item(dialog_offset, dialog_segment, find_nth_string_in_buf(ov16_ds_2dfa_word), 99));
  hold = 0;
  /* @casm branch=short pad=nop */ goto next_dialog_hold;
dialog_hold:
  cargo_type = get_sorted_pos(cargo_unit, hold);
  cargo_text[0] = 0;
  {
    int16_t n = get_nibble(cargo_unit, hold);
    amount = n;
    (append_int_to_buf(cargo_text, n));
  }
  ovl_dispatch_50(cargo_text);
  (/* @casm order=rtl */ ov16_append_cargo_type_name(cargo_text, ov16_commodity_name_resource_ids[cargo_type]));
  (/* @casm order=rtl */ ov16_add_cargo_item(dialog_offset, dialog_segment, (uint8_t far *)cargo_text, /* @casm form=inc */ (hold + 1)));
  /* @casm form=inc */ ++hold;
next_dialog_hold:
  {
    int16_t count = hold_count;
    if (hold < count) goto dialog_hold;
  }
  selected_hold = ov16_run_cargo_dialog(dialog_offset, dialog_segment);
  ovl_31_thunk_11A8__far_191F_01A8(dialog_offset, dialog_segment);
  if (selected_hold != 99) goto accept;
  selected_hold = -1;
  /* @casm branch=near pad=nop */ goto done;
accept:
  if (selected_hold <= 0) goto first_hold;
  ov16_loot_all_mode = 0;
  /* @casm form=dec */ --selected_hold;
  /* @casm branch=short pad=nop */ goto done;
first_hold:
  selected_hold = 0;
  /* @casm branch=short pad=nop */ goto done;
automated:
  hold = 0;
  /* @casm branch=short pad=nop */ goto next_sorted_hold;
sorted_hold:
  cargo_type = get_sorted_pos(cargo_unit, hold);
  amount = get_nibble(cargo_unit, hold);
  {
    uint8_t index = (uint8_t)hold;
    int16_t offset = hold;
    cargo_hold_indices[offset] = index;
    {
      /* @casm loc=di */ int16_t nation_offset = owner;
      nation_offset <<= 4;
      {
        /* @casm loc=bx */ int16_t commodity = cargo_type;
        /* @casm form=sub-zero */ int16_t value = ov16_cargo_price_bytes[nation_offset + commodity];
        value *= amount;
        cargo_values[offset] = value;
      }
    }
  }
  /* @casm form=inc */ ++hold;
next_sorted_hold:
  {
    int16_t count = hold_count;
    if (hold < count) goto sorted_hold;
  }
  (ov16_sort_cargo_holds(hold_count, cargo_values, cargo_hold_indices));
  {
    int16_t offset = hold_count;
    selected_hold = (int8_t)*(cargo_hold_indices + offset - 1);
  }
done:
  return selected_hold;
}
/* resident image 0x1A8D0; target 0000:0352 */
/* Resolve the loser: land capture/demotion, naval loot, repairs or removal. */
/* @casm-func addr=0x0352 seg=0x0000 size=2925 save-regs=di,si locals="int16_t winner_type, int16_t repair_turn_reduction, int16_t ship_count_or_capacity, int16_t loser_owner, int16_t cargo_taken, int16_t reserved_bp_0c, int16_t tax_table_index, int16_t winner_x, int16_t winner_y, int16_t reserved_bp_14, int16_t capturable, int16_t reserved_bp_18, int16_t reserved_bp_1a, int16_t defense_power, int16_t repair_colony, int16_t reserved_bp_20, int16_t demoted_type, int16_t allow_capture, int16_t repair_x, int16_t any_ocean, int16_t repair_y, int16_t nation_name_id, int16_t scan_index, int16_t winner_owner, int16_t cargo_transfer_result, int16_t unit_removed, int16_t tax_drop, int16_t best_dist, int16_t ship_damaged" note="Resolve captured/demoted units and cargo, ship damage or sinking. Returns the compaction/removal indicator used by the chain walker." label=ovl_16_thunk_26E0 */
int16_t ov16_resolve_defeated_unit(int16_t loser, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y) {

  int16_t winner_type;
  int16_t repair_turn_reduction;
  int16_t ship_count_or_capacity;
  int16_t loser_owner;
  int16_t cargo_taken;
  int16_t reserved_bp_0c;
  int16_t tax_table_index;
  int16_t winner_x;
  int16_t winner_y;
  int16_t reserved_bp_14;
  int16_t capturable;
  int16_t reserved_bp_18;
  int16_t reserved_bp_1a;
  int16_t defense_power;
  int16_t repair_colony;
  int16_t reserved_bp_20;
  /* @casm init=uninit */ int16_t demoted_type;
  /* @casm init=uninit */ int16_t allow_capture;
  /* @casm init=uninit */ int16_t repair_x;
  /* @casm init=uninit */ int16_t any_ocean;
  /* @casm init=uninit */ int16_t repair_y;
  /* @casm init=uninit */ int16_t nation_name_id;
  /* @casm init=uninit */ int16_t scan_index;
  /* @casm init=uninit */ int16_t winner_owner;
  /* @casm init=uninit */ int16_t cargo_transfer_result;
  /* @casm init=uninit */ int16_t unit_removed;
  /* @casm init=uninit */ int16_t tax_drop;
  /* @casm init=uninit */ int16_t best_dist;
  /* @casm init=uninit */ int16_t ship_damaged;
  /* @casm loc=si init=uninit */ int16_t saved_si;
  /* @casm loc=cx init=uninit */ int16_t saved_cx;
  /* @casm init=uninit */ int16_t loot_hold;
  /* @casm init=uninit */ int16_t col_idx;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    unit_removed = zero;
    cargo_taken = zero;
    any_ocean = zero;
    allow_capture = 1;
  }
  if (loser < COL_PATCH_MAX_UNITS) goto valid_loser;
ret_zero:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    /* @casm pad=nop */ return zero;
  }
valid_loser:
  {
    uint16_t lo_w = ((uint16_t)Unit[loser].owner & NATION_INDEX_MASK);
    loser_owner = lo_w;
  }
  if (winner >= 0) goto has_winner;
  winner_type = UNIT_TYPE_PRIVATEER;
  /* @casm branch=near */ goto check_ship_damage;
has_winner:
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    {
      uint16_t wo_w = ((uint16_t)ov16_unit_owner_bytes[w_off] & NATION_INDEX_MASK);
      winner_owner = wo_w;
    }
    {
      /* @casm form=sub-zero */ uint16_t wt = ov16_unit_type_bytes[w_off];
      winner_type = wt;
    }
    {
      /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
      if (ov16_unit_type_bytes[l_off] == UNIT_TYPE_TREASURE) goto capturable_yes;
      /* @casm form=dir-rm */ if (ov16_unit_type_bytes[l_off] == COMBAT_UNIT_COLONIST) goto capturable_yes;
      if (ov16_unit_type_bytes[l_off] != UNIT_TYPE_WAGON_TRAIN) goto capturable_no;
    }
  }
capturable_yes:
  capturable = 1;
  goto check_winner_tile;
capturable_no:
  capturable = 0;
check_winner_tile:
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    /* @casm form=sub-zero */ uint16_t wx = ov16_unit_x_bytes[w_off];
    winner_x = wx;
    /* @casm loc=cx form=sub-zero */ uint16_t wy = ov16_unit_y_bytes[w_off];
    winner_y = wy;
    if (/* @casm form=or */ check_bounds_2d(wx, wy) == 0) goto check_loser_tile;
    {
      int16_t ocean = check_tile_is_ocean(winner_x, winner_y);
      any_ocean |= ocean;
    }
  }
check_loser_tile:
  if (/* @casm form=or */ check_bounds_2d(tile_x, tile_y) != 0) {
    {
      /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
      int16_t ocean = (check_tile_is_ocean(
        /* @casm form=reuse-zero */ (uint16_t)ov16_unit_x_bytes[l_off],
        (uint16_t)ov16_unit_y_bytes[l_off]));
      any_ocean |= ocean;
    }
  }
  if (loser_owner < EUROPEAN_NATION_COUNT) goto check_winner_attack;
  if ((Unit[loser].flags & 16) != 0) goto recover_arms;
  if (/* @casm form=or */ random_in_range(0, 1) == 0) goto check_winner_attack;
recover_arms:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if (ov16_unit_type_bytes[l_off] == COMBAT_UNIT_ARMED_BRAVE) goto add_muskets;
    if (ov16_unit_type_bytes[l_off] != COMBAT_UNIT_ARMED_MOUNTED_BRAVE) goto check_horses;
  }
add_muskets:
  {
    /* @casm loc=bx */ int16_t n_off = loser_owner * NATIVE_NATION_STRIDE;
    /* @casm form=inc */ ++ov16_native_muskets_bytes[n_off];
  }
check_horses:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if (ov16_unit_type_bytes[l_off] == COMBAT_UNIT_MOUNTED_BRAVE) goto add_horses;
    if (ov16_unit_type_bytes[l_off] != COMBAT_UNIT_ARMED_MOUNTED_BRAVE) goto check_winner_attack;
  }
add_horses:
  {
    /* @casm loc=bx */ int16_t n_off = loser_owner * NATIVE_NATION_STRIDE;
    *(uint16_t *)(ov16_native_horse_stock_bytes + n_off) += 25;
  }
check_winner_attack:
  if ((/* @casm form=shift-add */ UnitTypeProps[winner_type].combat_attack_base) == 0) {
    capturable = 0;
  }
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    if (ov16_unit_type_bytes[w_off] < UNIT_TYPE_SHIP_MIN) goto check_ocean_capture;
    if (ov16_unit_type_bytes[w_off] <= UNIT_TYPE_SHIP_MAX) goto disallow_cap_type;
  }
check_ocean_capture:
  if (any_ocean == 0) goto check_galleon_capture;
disallow_cap_type:
  capturable = 0;
check_galleon_capture:
  if (capturable == 0) goto try_capture;
  if (/* @casm form=or */ check_bounds_2d(winner_x, winner_y) == 0) goto try_capture;
  if (any_ocean == 0) goto try_capture;
  if (winner_type != COMBAT_UNIT_GALLEON) goto block_capture;
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    int16_t w_copy = w_off;
    /* @casm loc=bl */ uint8_t wt_b = ov16_unit_type_bytes[w_off];
    int16_t w_si = w_copy;
    /* @casm form=sub-zero */ uint16_t w_holds = ov16_unit_holds_bytes[w_si];
    /* @casm loc=bx form=sub-zero */ uint16_t wt = wt_b;
    {
      /* @casm loc=cx */ uint16_t wt_c = wt;
      wt <<= 1;
      wt += wt_c;
      wt <<= 1;
      wt += wt_c;
      wt <<= 1;
    }
    {
      /* @casm loc=cx form=sub-zero */ int16_t free_cap = ov16_unit_cargo_capacity_bytes[wt];
      free_cap -= (int16_t)w_holds;
      {
        /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
        /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
        /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
        {
          uint16_t lt_a = lt;
          lt <<= 1;
          lt += lt_a;
          lt <<= 1;
          lt += lt_a;
          lt <<= 1;
        }
        {
          /* @casm form=sub-zero */ int16_t l_weight = ov16_unit_transport_weight_bytes[lt];
          if (free_cap >= l_weight) goto try_capture;
        }
      }
    }
  }
block_capture:
  allow_capture = 0;
try_capture:
  /* @casm branch=near */ if (capturable == 0) goto check_demote;
  /* @casm branch=near */ if (winner_owner >= EUROPEAN_NATION_COUNT) goto check_demote;
  /* @casm branch=near */ if (allow_capture == 0) goto check_demote;
  unlink_unit_from_tile(loser);
  set_unit_field1_lo(loser, winner_owner);
  link_unit_at_tile(loser, winner_x, winner_y);
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    ov16_unit_order_bytes[l_off] = 0;
    if (show_message == 0) goto after_cap_msg;
    {
      int16_t u_si = l_off;
      int16_t l_name = (/* @casm stage=after-push */ get_type_value_b_cached(loser_owner));
      report_tile_owner_value(0, l_name);
      report_tile_owner_value(1, get_type_value_b_cached(winner_owner));
      report_tile_coordinate(0, (int32_t)((int16_t)(int8_t)100 * ((int8_t)ov16_unit_profession_bytes[u_si])));
      {
        /* @casm form=sub-zero */ uint16_t cap_type = ov16_unit_type_bytes[u_si];
        if (cap_type == UNIT_TYPE_WAGON_TRAIN) goto cap_wagon;
        /* @casm flags=reuse */ if (cap_type > UNIT_TYPE_WAGON_TRAIN) goto after_cap_msg;
        {
          uint8_t ct_b = (uint8_t)cap_type;
          if (/* @casm form=or */ ct_b == 0) goto cap_colonist;
          ct_b -= 10;
          if (/* @casm flags=reuse */ ct_b != 0) goto after_cap_msg;
        }
      }
      (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_lootcapture), 1));
    }
  }
after_cap_msg:
  /* @casm branch=near */ if (any_ocean == 0) goto ret_zero;
  Unit[loser].order = 1;
  /* @casm branch=near */ goto ret_zero;
cap_wagon:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_wagoncapture), 1));
  /* @casm branch=short pad=nop */ goto after_cap_msg;
cap_colonist:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if (ov16_unit_profession_bytes[l_off] != 21) goto cap_colonist_norm;
    ov16_unit_profession_bytes[l_off] = 28;
  }
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_colonistcapture2), 1));
  /* @casm branch=short pad=nop */ goto after_cap_msg;
cap_colonist_norm:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_colonistcapture), 1));
  /* @casm branch=short pad=nop */ goto after_cap_msg;

  /* Land-unit demotion and damaged artillery. */
check_demote:
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[w_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[w_off] > UNIT_TYPE_SHIP_MAX)) goto check_demote_ocean;
    /* @casm branch=near */ goto check_naval_loot;
  }
check_demote_ocean:
  /* @casm branch=near */ if (any_ocean != 0) goto check_naval_loot;
  demoted_type = -1;
  if (Unit[loser].type == UNIT_TYPE_DRAGOON) {
    demoted_type = UNIT_TYPE_SOLDIER;
  }
  if (Unit[loser].type == UNIT_TYPE_SOLDIER) {
    demoted_type = COMBAT_UNIT_COLONIST;
  }
  if (Unit[loser].type == 9) {
    demoted_type = COMBAT_UNIT_COLONIST;
  }
  if (Unit[loser].type == 7) {
    demoted_type = 9;
  }
  if (Unit[loser].type == 8) {
    demoted_type = 6;
  }
  /* @casm branch=near */ if (demoted_type < COMBAT_UNIT_COLONIST) goto check_artillery;
  /* @casm flags=reuse */ if (demoted_type != COMBAT_UNIT_COLONIST) goto do_demote_msg;
  if (Unit[loser].profession != 24) goto do_demote_msg;
  demoted_type = 3;
do_demote_msg:
  if (show_message != 0) {
    report_tile_owner_value(0, get_type_value_b_cached(loser_owner));
    {
      /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
      /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
      /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
      (/* @casm order=rtl */ report_tile_owner_value(1, /* @casm form=shift-add */ Ov16UnitNameResource[lt].name_resource_index));
    }
    (/* @casm order=rtl */ report_tile_owner_value(2, /* @casm form=shift-add */ Ov16UnitNameResource[demoted_type].name_resource_index));
    turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_demote), 1);
  }
  {
    uint8_t new_t = (uint8_t)demoted_type;
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    ov16_unit_type_bytes[l_off] = new_t;
  }
  /* @casm branch=near */ goto done;
check_artillery:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    /* @casm branch=near */ if (ov16_unit_type_bytes[l_off] != COMBAT_UNIT_LAND_ARTILLERY) goto check_naval_loot;
    if ((ov16_unit_flags_bytes[l_off] & 0x80) != 0) goto artillery_destroyed;
    if (show_message == 0) goto damage_artillery;
    {
      int16_t u_si = l_off;
      int16_t l_name = (/* @casm stage=after-push */ get_type_value_b_cached(loser_owner));
      report_tile_owner_value(0, l_name);
      {
        /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[u_si];
        /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
        (/* @casm order=rtl */ report_tile_owner_value(1, /* @casm form=shift-add */ Ov16UnitNameResource[lt].name_resource_index));
      }
      turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_artillery), 1);
    }
  }
damage_artillery:
  Unit[loser].flags |= 0x80;
  /* @casm branch=near */ goto done;
artillery_destroyed:
  if (show_message == 0) goto check_naval_loot;
  report_tile_owner_value(0, get_type_value_b_cached(loser_owner));
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
    /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
    (/* @casm order=rtl */ report_tile_owner_value(1, /* @casm form=shift-add */ Ov16UnitNameResource[lt].name_resource_index));
  }
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_artillery2), 1);

  /* Transfer surviving cargo from the defeated ship. */
check_naval_loot:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[l_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[l_off] > UNIT_TYPE_SHIP_MAX)) goto check_ship_damage;
  }
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[w_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[w_off] > UNIT_TYPE_SHIP_MAX)) goto check_ship_damage;
  }
  if (show_message == 0) goto loot_loop;
  decode_sound_flags(77);
loot_loop:
  if (/* @casm form=or */ ovl_07_thunk_21A0__far_1A1F_01A0(winner, 1, 1) == 0) goto clear_holds;
  loot_hold = ov16_choose_loot_cargo_veneer(loser, winner);
  if (/* @casm form=or */ loot_hold < 0) goto clear_holds;
  /* @casm branch=near */ goto transfer_loot;
clear_holds:
  Unit[loser].holds_occupied = 0;
check_ship_damage:
  ship_damaged = 0;
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    /* @casm branch=near */ if (ov16_unit_type_bytes[l_off] < UNIT_TYPE_SHIP_MIN) goto check_repair_dest;
    if (ov16_unit_type_bytes[l_off] <= UNIT_TYPE_SHIP_MAX) goto roll_ship_damage;
    /* @casm branch=near */ goto check_repair_dest;
roll_ship_damage:
    {
      int16_t u_si = l_off;
      int16_t l_name = (/* @casm stage=after-push */ get_type_value_b_cached(loser_owner));
      report_tile_owner_value(0, l_name);
      {
        /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[u_si];
        /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
        (/* @casm order=rtl */ report_tile_owner_value(
          (cargo_taken = ship_damaged = 1),
          /* @casm form=shift-add */ Ov16UnitNameResource[lt].name_resource_index));
      }
      {
        /* @casm loc=bx */ int16_t wt_off = winner_type;
        /* @casm form=shift-add */ wt_off *= UNIT_TYPE_PROPS_STRIDE;
        if (ov16_ship_sink_attack_bytes[wt_off] != 0) goto roll_sink;
        /* @casm branch=near */ goto check_repair_dest;
roll_sink:
        {
          /* @casm form=sub-zero */ uint16_t atk = ov16_ship_sink_attack_bytes[wt_off];
          {
            /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[u_si];
            /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
            {
              /* @casm loc=cx */ uint16_t lt_c = lt;
              lt <<= 1;
              lt += lt_c;
              lt <<= 1;
              lt += lt_c;
              lt <<= 1;
            }
            {
              /* @casm loc=cx form=sub-zero */ uint16_t def = ov16_ship_hull_strength_bytes[lt];
              defense_power = def;
              atk += def;
            }
          }
          if (random_in_range(1, atk) <= defense_power) goto check_ship_class;
          ship_damaged = 0;
        }
      }
    }
  }
check_ship_class:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
    /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
    saved_cx = lt;
    if ((/* @casm form=shift-add */ UnitTypeProps[lt].combat_attack_base) != 0) goto check_warship_sink;
    /* @casm branch=near */ goto check_merchant_sink;
  }
check_warship_sink:
  /* @casm branch=near */ if ((((uint8_t *)&game_options)[0] & 1) != 0) goto check_ref_manowar;
  {
    int16_t ut_si = saved_cx;
    /* @casm loc=bx */ int16_t n19 = loser_owner * 19;
    /* @casm form=sub-zero */ int16_t count = (ov16_unit_type_counts + n19)[ut_si];
    ship_count_or_capacity = count;
    {
      /* @casm loc=bx */ int16_t lo = loser_owner;
      /* @casm loc=cx form=sub-zero */ int16_t limit = ov16_owned_colonies[lo];
      if (count > limit) goto sink_warship;
      if (ov16_armed_ship_count[lo] <= 8) goto check_frigate_duel;
    }
  }
sink_warship:
  ship_damaged = 0;
check_frigate_duel:
  if ((Unit[loser].type != COMBAT_UNIT_FRIGATE) || (winner_type != COMBAT_UNIT_FRIGATE)) goto check_min_warships;
  {
    uint8_t cnt_b = (uint8_t)ship_count_or_capacity;
    /* @casm loc=bx */ int16_t w19 = winner_owner * 19;
    if (ov16_ds_925d_bytes[w19] >= cnt_b) goto check_min_warships;
  }
  ship_damaged = 0;
check_min_warships:
  /* @casm branch=near */ if (ship_count_or_capacity >= 2) goto check_ref_manowar;
  {
    /* @casm loc=bx */ int16_t lo = loser_owner;
    if (ov16_owned_colonies[lo] != 0) goto keep_damaged_near;
    /* @casm branch=near */ goto check_ref_manowar;
  }
keep_damaged_near:
  /* @casm branch=near pad=nop */ goto force_damaged;
transfer_loot:
  {
    int16_t res = sorted_list_reindex(loser, loot_hold);
    cargo_transfer_result = res;
    distribute_cargo_to_unit(winner, res, ov16_last_cargo_amount);
  }
  /* @casm branch=near */ if (show_message == 0) goto loot_loop;
  /* @casm branch=near */ if (ov16_loot_all_mode == 0) goto loot_loop;
  report_tile_coordinate(0, (int32_t)nibble_table_base);
  report_tile_owner_value(0, get_type_value_b_cached(loser_owner));
  (/* @casm order=rtl */ report_tile_owner_value(1, ov16_commodity_name_resource_ids[cargo_transfer_result]));
  report_tile_owner_value(2, get_type_value_b_cached(winner_owner));
  (/* @casm order=rtl */ report_tile_owner_value(3, /* @casm form=shift-add */ Ov16UnitNameResource[winner_type].name_resource_index));
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_cargocapture), 0);
  /* @casm branch=near */ goto loot_loop;
check_merchant_sink:
  {
    /* @casm loc=bx */ int16_t n19 = loser_owner * 19;
    uint16_t prod = (uint16_t)ov16_ds_925d_bytes[n19] * ov16_galleon_cargo_capacity;
    saved_si = loser_owner;
    {
      /* @casm loc=cx form=sub-zero */ int16_t cap_rem = ov16_ship_capacity[saved_si];
      int16_t l_off = loser * UNIT_STRIDE;
      int16_t n19_d = n19;
      /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
      /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
      {
        /* @casm loc=di */ uint16_t lt_d = lt;
        lt <<= 1;
        lt += lt_d;
        lt <<= 1;
        lt += lt_d;
        lt <<= 1;
      }
      {
        uint16_t prod_d = prod;
        /* @casm loc=ax form=sub-zero */ int16_t l_cap = ov16_unit_cargo_capacity_bytes[lt];
        cap_rem -= l_cap;
        cap_rem -= (int16_t)prod_d;
        {
          /* @casm loc=bx */ int16_t n19_b = n19_d;
          /* @casm form=reuse-zero */ int16_t galleons = ov16_ds_925c_bytes[n19_b];
          cap_rem -= galleons;
          ship_count_or_capacity = cap_rem;
        }
        {
          /* @casm form=reuse-zero */ int16_t total_ships = ov16_ship_count[saved_si];
          /* @casm loc=cx form=sub-zero */ int16_t warships = ov16_armed_ship_count[saved_si];
          total_ships -= warships;
          if (total_ships <= 8) goto check_caravel_turn;
        }
      }
    }
  }
  ship_damaged = 0;
check_caravel_turn:
  if ((Unit[loser].type != UNIT_TYPE_SHIP_MIN) || ((int16_t)turn < 80)) goto check_min_cap;
  ship_damaged = 0;
check_min_cap:
  {
    /* @casm loc=bx */ int16_t lo = saved_si;
    uint8_t v_b = ov16_colonist_count[lo];
    v_b >>= 2;
    if ((/* @casm order=rtl */ clamp_value((uint16_t)v_b, 3, 6)) <= ship_count_or_capacity) goto check_ref_manowar;
  }
force_damaged:
  ship_damaged = 1;
check_ref_manowar:
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto check_no_winner;
  {
    int16_t sec = display_lookup_secondary_index;
    if (loser_owner != sec) goto check_no_winner;
  }
  if (Unit[loser].type != COMBAT_UNIT_MAN_O_WAR) goto check_no_winner;
  {
    /* @casm loc=bx */ int16_t n19 = loser_owner * 19;
    if (ov16_ds_925e_bytes[n19] >= 2) goto check_no_winner;
  }
  ship_damaged = 1;
check_no_winner:
  if (winner < 0) {
    ship_damaged = 1;
  }
  if (ship_damaged != 0) goto check_repair_dest;
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
    /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
    /* @casm loc=cx */ uint16_t lt_c = lt;
    {
      uint16_t lt_a = lt;
      lt <<= 1;
      lt += lt_a;
      lt <<= 1;
      lt += lt_a;
      lt <<= 1;
    }
    {
      uint8_t cap = ov16_unit_cargo_capacity_bytes[lt];
      int16_t lo = loser_owner;
      ov16_ship_capacity[lo] -= cap;
      {
        uint16_t lt_saved = lt;
        uint16_t lt_di = lt_c;
        /* @casm loc=bx */ int16_t n19 = lo * 19;
        /* @casm form=dec */ --ov16_unit_type_counts[n19 + lt_di];
        {
          /* @casm loc=bx */ uint16_t lt_b2 = lt_saved;
          if (ov16_unit_attack_bytes[lt_b2] == 0) goto check_repair_dest;
        }
      }
      /* @casm form=dec */ --ov16_armed_ship_count[lo];
    }
  }

  /* Look for a repair colony before falling back to Europe. */
check_repair_dest:
  /* @casm branch=near */ if (ship_damaged == 0) goto check_sunk_msg;
  repair_colony = 999;
  best_dist = 9999;
  scan_index = 0;
  /* @casm branch=short pad=nop */ goto colony_loop_cond;
colony_loop_body:
  {
    /* @casm loc=bx */ int16_t c_off = col_idx * COLONY_STRIDE;
    uint8_t lo_b = (uint8_t)loser_owner;
    /* @casm form=dir-rm */ if (ov16_colony_nation_bytes[c_off] != lo_b) goto colony_loop_next;
  }
  if (/* @casm form=or */ get_colony_flag_bit(scan_index, 7) == 0) goto colony_loop_next;
  {
    /* @casm loc=bx */ int16_t c_off = scan_index * COLONY_STRIDE;
    int16_t c_si = c_off;
    int16_t dist = (/* @casm order=rtl stage=after-push */ calc_weighted_distance_a(
      tile_x, tile_y,
      /* @casm form=reuse-zero */ (uint16_t)ov16_colony_x_bytes[c_off],
      (uint16_t)ov16_colony_y_bytes[c_off]));
    if (dist > best_dist) goto colony_loop_next;
    if (/* @casm form=or */ dist == 0) goto colony_loop_next;
    best_dist = dist;
    repair_colony = scan_index;
    {
      /* @casm loc=cx form=sub-zero */ uint16_t cx_val = ov16_colony_x_bytes[c_si];
      repair_x = cx_val;
      /* @casm loc=cx form=reuse-zero */ uint16_t cy_val = ov16_colony_y_bytes[c_si];
      repair_y = cy_val;
    }
  }
colony_loop_next:
  /* @casm form=inc */ ++scan_index;
colony_loop_cond:
  col_idx = scan_index;
  if ((int16_t)colony_count > col_idx) goto colony_loop_body;
  if (repair_colony != 999) goto repair_at_colony;
  {
    int16_t europe_coord = loser_owner;
    europe_coord -= 20;
    repair_x = europe_coord;
    repair_y = europe_coord;
  }
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto set_europe_name;
  {
    int16_t pri = display_lookup_primary_index;
    if (loser_owner != pri) goto set_europe_name;
  }
  ship_damaged = 0;
  /* @casm branch=near pad=nop */ goto check_sunk_msg;
set_europe_name:
  nation_name_id = ov16_nation_name_resource_ids[loser_owner];
  {
    int16_t sec = display_lookup_secondary_index;
    if (loser_owner != sec) goto report_europe_name;
  }
  {
    /* @casm loc=bx */ int16_t pri = display_lookup_primary_index;
    nation_name_id = ov16_nation_name_resource_ids[pri];
  }
report_europe_name:
  report_tile_owner_value(2, nation_name_id);
  goto apply_ship_damage;
repair_at_colony:
  {
    int16_t c_off = repair_colony * COLONY_STRIDE;
    c_off += 0x5d48;
    ovl_23_thunk_0416(2, dos_make_far_ptr(dos_get_ds(), c_off));
  }
apply_ship_damage:
  {
    /* @casm loc=bx */ int16_t uo = loser * UNIT_STRIDE;
    ov16_unit_flags_bytes[uo] |= 0x80;
    {
      /* @casm loc=al form=sub-zero */ uint8_t zero = 0;
      ov16_unit_repair_turns_bytes[uo] = zero;
      ov16_unit_holds_bytes[uo] = zero;
      ov16_unit_order_bytes[uo] = zero;
    }
    {
      int16_t nation_off = loser_owner * NATION_STRIDE;
      uint8_t hx = ov16_nation_home_x_bytes[nation_off];
      ov16_unit_home_x_bytes[uo] = hx;
      hx = ov16_nation_home_y_bytes[nation_off];
      ov16_unit_home_y_bytes[uo] = hx;
    }
  }
  {
    /* @casm loc=bx */ int16_t wt_off = winner_type;
    /* @casm form=shift-add */ wt_off *= UNIT_TYPE_PROPS_STRIDE;
    /* @casm form=sub-zero */ uint16_t dmg = ov16_unit_defense_bytes[wt_off];
    repair_turn_reduction = dmg;
  }
  {
    /* @casm loc=bx */ int16_t w_off = winner * UNIT_STRIDE;
    if (ov16_unit_type_bytes[w_off] < UNIT_TYPE_SHIP_MIN) goto double_dmg;
    if (ov16_unit_type_bytes[w_off] <= UNIT_TYPE_SHIP_MAX) goto apply_repair_turns;
  }
double_dmg:
  repair_turn_reduction <<= 1;
apply_repair_turns:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    int16_t l_saved = l_off;
    /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
    /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
    /* @casm loc=cx */ uint16_t lt_c = lt;
    {
      lt <<= 1;
      lt += lt_c;
      lt <<= 1;
      lt += lt_c;
      lt <<= 1;
    }
    {
      /* @casm loc=ch */ uint8_t hi_c = (uint8_t)(lt_c >> 8);
      /* @casm loc=cl */ uint8_t lo_c = ov16_unit_defense_bytes[lt];
      /* @casm loc=cx */ uint16_t c_raw = casm_make16(hi_c, lo_c);
      uint16_t rem_d = c_raw;
      /* @casm loc=cx form=sub-zero */ int16_t base_w = (uint8_t)c_raw;
      if (base_w <= repair_turn_reduction) goto clamp_frigate_turns;
      {
        /* @casm loc=bx */ int16_t l_b = l_saved;
        /* @casm loc=dl */ uint8_t rem_b = (uint8_t)rem_d;
        rem_b -= (uint8_t)repair_turn_reduction;
        ov16_unit_repair_turns_bytes[l_b] = rem_b;
      }
    }
  }
clamp_frigate_turns:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if (ov16_unit_type_bytes[l_off] != COMBAT_UNIT_FRIGATE) goto clamp_manowar_turns;
    {
      uint8_t v = ov16_unit_repair_turns_bytes[l_off];
      v -= 4;
      /* @casm loc=cl */ uint8_t m = (uint8_t)(-(int16_t)(v >= (uint8_t)252));
      m = (uint8_t)(~m);
      v &= m;
      v += 4;
      ov16_unit_repair_turns_bytes[l_off] = v;
    }
  }
clamp_manowar_turns:
  {
    /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
    if (ov16_unit_type_bytes[l_off] != COMBAT_UNIT_MAN_O_WAR) goto relocate_damaged;
    {
      uint8_t v = ov16_unit_repair_turns_bytes[l_off];
      v -= 8;
      /* @casm loc=cl */ uint8_t m = (uint8_t)(-(int16_t)(v >= (uint8_t)248));
      m = (uint8_t)(~m);
      v &= m;
      v += 8;
      ov16_unit_repair_turns_bytes[l_off] = v;
    }
  }
relocate_damaged:
  unlink_unit_from_tile(loser);
  link_unit_at_tile(loser, repair_x, repair_y);
  if (show_message == 0) goto check_sunk_msg;
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_shipdamage), 0);
check_sunk_msg:
  /* @casm branch=near */ if (ship_damaged != 0) goto done;
  /* @casm branch=near */ if (cargo_taken == 0) goto check_king_tax;
  report_tile_owner_value(2, get_type_value_b_cached(winner_owner));
  (/* @casm order=rtl */ report_tile_owner_value(3, /* @casm form=shift-add */ Ov16UnitNameResource[winner_type].name_resource_index));
  if (show_message == 0) goto check_king_tax;
  decode_sound_flags(87);
  if ((loser_owner >= EUROPEAN_NATION_COUNT) || (Player[loser_owner].control != PLAYER_CONTROL_HUMAN)) goto check_winner_music;
  dispatch_music_track(1);
check_winner_music:
  if ((winner_owner >= EUROPEAN_NATION_COUNT) || (Player[winner_owner].control != PLAYER_CONTROL_HUMAN)) goto show_sunk_text;
  dispatch_music_track(4);
show_sunk_text:
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_shipsunk), 0);

  /* A royal ship sinking may reduce the nation's tax. */
check_king_tax:
  /* @casm branch=near */ if ((Unit[loser].flags & 64) == 0) goto remove_loser;
  tax_table_index = -1;
  scan_index = 0;
  goto find_tax_cond;
find_tax_body:
  if (scan_index >= 6) goto after_find_tax;
  {
    uint8_t lt = Unit[loser].type;
    /* @casm loc=bx */ int16_t idx = scan_index;
    /* @casm loc=cx */ int16_t idx_c = idx;
    idx <<= 1;
    idx += idx_c;
    idx <<= 1;
    /* @casm form=dir-rm */ if (ov16_ship_tax_unit_types[idx] != lt) goto find_tax_next;
    {
      int16_t found = idx_c;
      tax_table_index = found;
    }
  }
find_tax_next:
  /* @casm form=inc */ ++scan_index;
find_tax_cond:
  if (tax_table_index < 0) goto find_tax_body;
after_find_tax:
  /* @casm branch=near */ if (tax_table_index <= 0) goto remove_loser;
  {
    /* @casm loc=bx */ int16_t n_off = loser_owner * NATION_STRIDE;
    int8_t tax = (int8_t)ov16_nation_tax_bytes[n_off];
    {
      int16_t idx = scan_index;
      /* @casm loc=cx */ int16_t idx_c = idx;
      idx <<= 1;
      idx += idx_c;
      idx <<= 1;
      if (tax <= ov16_ship_tax_drops[idx]) goto clamp_tax_done;
      tax = ov16_ship_tax_drops[idx];
    }
clamp_tax_done:
    {
      int16_t tax_w = tax;
      tax_drop = tax_w;
      if (/* @casm form=or */ tax_w > 0) goto apply_tax_drop;
      /* @casm branch=near */ goto remove_loser;
apply_tax_drop:
      {
        uint8_t tax_b = (uint8_t)tax_w;
        ov16_nation_tax_bytes[n_off] -= tax_b;
      }
    }
    if (loser_owner >= EUROPEAN_NATION_COUNT) goto remove_loser;
    {
      int16_t p_off = loser_owner * PLAYER_STRIDE;
      if (ov16_player_control_bytes[p_off] != 0) goto remove_loser;
      {
        int16_t n_ax = n_off;
        /* @casm loc=bl */ uint8_t diff_b = difficulty;
        /* @casm loc=bx form=sub-zero */ uint16_t diff = diff_b;
        int16_t n_di = n_ax;
        (/* @casm order=rtl stage=after-push */ report_tile_owner_value(0, ov16_king_title_ids[diff]));
        p_off += 0x540e;
        ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), p_off));
        {
          /* @casm loc=bx */ int16_t l_off = loser * UNIT_STRIDE;
          /* @casm loc=bl */ uint8_t lt_b = ov16_unit_type_bytes[l_off];
          /* @casm loc=bx form=sub-zero */ uint16_t lt = lt_b;
          (/* @casm order=rtl */ report_tile_owner_value(2, /* @casm form=shift-add */ Ov16UnitNameResource[lt].name_resource_index));
        }
        report_tile_coordinate(0, (int32_t)tax_drop);
        report_tile_coordinate(1, (int32_t)(int8_t)ov16_nation_tax_bytes[n_di]);
      }
    }
  }
remove_loser:
  delete_unit_from_array(loser);
  unit_removed = 1;
done:
  return unit_removed;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Resolve a chain of defeated units, accounting for array compaction. */
/* @casm-func addr=0x0EC0 seg=0x0000 size=83 locals="int16_t next_unit" note="Walk the original chain backward; adjust queued indices when a defeated unit is removed from the contiguous unit table." label=ovl_16_thunk_26F8 */
void ov16_resolve_unit_chain(int16_t chain_head, int16_t winner, int16_t show_message, int16_t tile_x, int16_t tile_y) {

  int16_t next_unit;
  int16_t cursor = find_unit_list_tail(chain_head);
  next_unit = cursor;
  /* @casm branch=short pad=nop */ goto dispatch;

defeat_next:
  cursor = get_unit_next_link(cursor);
  next_unit = cursor;
  if (/* @casm form=or */ ov16_resolve_defeated_unit_veneer(chain_head, winner, show_message, tile_x, tile_y) == 0) goto advance;
  cursor = chain_head;
  if (/* @casm form=dir-rm */ next_unit > cursor) {
    /* @casm form=dec */ --next_unit;
  }
  if (/* @casm form=dir-rm */ winner <= cursor) goto advance;
  /* @casm form=dec */ --winner;
advance:
  cursor = next_unit;
dispatch:
  chain_head = cursor;
  if (/* @casm form=or */ cursor >= 0) goto defeat_next;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Select and apply a native raid outcome against a European colony. */
/* @casm-func addr=0x0F14 seg=0x0000 size=2006 save-regs=si locals="int16_t valid_bldg, int16_t raid_outcome, int16_t previous_building, int16_t building_id, int16_t stolen_amount, int16_t colonist_rank, int32_t raid_gold, int16_t production_category, int16_t colony_index, int16_t tries, int16_t raid_roll, int16_t raid_threshold, int16_t colony_status_index, int16_t cargo_roll, int16_t scanned_unit, int16_t colony_owner, int16_t burn_cap" note="Select and apply colonial raid outcome, including structures, supplies, population, ships and gold; preserve shared notification tails." label=ovl_16_thunk_26C8 */
void ov16_resolve_colony_raid(int16_t colony_entity, int16_t raider, int16_t tribe_index, int16_t force_raid) {

  /* @casm init=uninit */ int16_t valid_bldg;
  /* @casm init=uninit */ int16_t raid_outcome;
  /* @casm init=uninit */ int16_t previous_building;
  /* @casm init=uninit */ int16_t building_id;
  /* @casm init=uninit */ int16_t stolen_amount;
  /* @casm init=uninit */ int16_t colonist_rank;
  /* @casm init=uninit */ int32_t raid_gold;
  /* @casm init=uninit */ int16_t production_category;
  /* @casm init=uninit */ int16_t colony_index;
  /* @casm init=uninit */ int16_t tries;
  /* @casm init=uninit */ int16_t raid_roll;
  /* @casm init=uninit */ int16_t raid_threshold;
  /* @casm init=uninit */ int16_t colony_status_index;
  /* @casm init=uninit */ int16_t cargo_roll;
  /* @casm init=uninit */ int16_t scanned_unit;
  /* @casm init=uninit */ int16_t colony_owner;
  /* @casm init=uninit */ int16_t burn_cap;
  {
    int16_t computed = colony_entity;
    computed -= 4;
    colony_index = computed;
    colony_set_current(computed);
  }
  select_colony(raider);
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm form=sub-zero */ uint16_t nation = col->nation;
    colony_owner = nation;
  }
  report_tile_owner_value(0, get_type_value_a_cached(colony_entity));
  {
    int16_t loaded_value = (int16_t)casm_ptr_to_ds16(current_colony);
    /* @casm form=inc */ ++loaded_value;
    /* @casm form=inc */ ++loaded_value;
    ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), loaded_value));
  }
  {
    int16_t chain_cnt = count_colony_flag_chain(0);
    /* @casm loc=cx */ int16_t cnt_copy = chain_cnt;
    chain_cnt <<= 1;
    chain_cnt += cnt_copy;
    /* @casm form=inc */ ++chain_cnt;
    raid_threshold = chain_cnt;
  }
  ov16_seed_random(ov16_rng_seed_word);
  {
    int16_t result = random_in_range(0, 12);
    /* @casm form=dec */ --result;
    raid_roll = result;
  }
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto roll_ready;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
    /* @casm form=dec */ --difficulty_level;
    /* @casm form=dec */ --difficulty_level;
    raid_roll += difficulty_level;
  }
roll_ready:
  {
    int16_t comparison_value = raid_threshold;
    if (raid_roll >= comparison_value) goto choose_outcome;
  }
  /* @casm branch=near */
  if (force_raid == 0) goto no_raid;
choose_outcome:
  raid_outcome = random_in_range(1, 4);
  {
    /* @casm loc=ax form=sub-zero */ int16_t d = difficulty;
    /* @casm form=dec */ --d;
    /* @casm form=dec */ --d;
    d = -d;
    d = d * 40;
    if (d <= ((int16_t)turn)) goto outcome_adjusted;
  }
  if ((uint8_t)difficulty > 1) goto outcome_adjusted;
  if (raid_outcome == RAID_BUILDING) goto cancel_outcome;
  if (raid_outcome != RAID_SHIP) goto outcome_adjusted;
cancel_outcome:
  raid_outcome = RAID_NOTHING;
outcome_adjusted:
  if (raid_outcome != RAID_BUILDING) goto check_gold_raid;
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto ai_level;
  burn_cap = (uint16_t)(uint8_t)difficulty;
  /* @casm branch=short pad=nop */
  goto level_ready;
ai_level:
  burn_cap = 1;
level_ready:
  {
    int16_t roll = random_in_range(0, 8);
    /* @casm loc=cx */ int16_t limit = burn_cap;
    /* @casm form=inc */ ++limit;
    /* @casm form=inc */ ++limit;
    if (roll <= limit) goto check_flag_1;
  }
  raid_outcome = RAID_STORES;
check_flag_1:
  if (/* @casm form=or */ get_colony_flag_bit_cur(1) == 0) goto check_gold_raid;
  raid_outcome = RAID_STORES;
check_gold_raid:
  if (raid_outcome != RAID_GOLD) goto check_ship_raid;
  if (/* @casm form=or */ get_colony_flag_bit_cur(0) == 0) goto check_ship_raid;
  raid_outcome = RAID_STORES;
check_ship_raid:
  if (raid_outcome != RAID_SHIP) goto check_store_raid;
  if (/* @casm form=or */ get_colony_flag_bit_cur(2) == 0) goto check_store_raid;
  raid_outcome = RAID_NOTHING;
check_store_raid:
  if (raid_outcome != RAID_STORES) goto dispatch_outcome;
  if (/* @casm form=or */ get_colony_flag_bit_cur(0) == 0) goto dispatch_outcome;
  {
    int16_t raid_check = random_in_range(0, 8);
    /* @casm loc=cx form=sub-zero */ uint16_t difficulty_level = difficulty;
    if ((int16_t)raid_check <= (int16_t)difficulty_level) goto dispatch_outcome;
  }
  raid_outcome = RAID_NOTHING;
dispatch_outcome:
  {
    int16_t ro = raid_outcome;
    /* @casm form=dec */ --ro;
    if (/* @casm flags=reuse */ ro == 0) goto stores_pick;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto building_pick;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto ship_pick;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto gold_pick;
    /* @casm branch=near */
    goto announce;
  }

  /* Choose a stocked commodity to pillage. */
stores_pick:
  tries = 0;
stores_retry:
  /* @casm form=inc */ ++tries;
  {
    int16_t roll = random_in_range(0, 15);
    cargo_roll = roll;
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      if (row[8] != 0) goto stores_checked;
    }
    if (tries != 1) goto stores_checked;
    {
      uint16_t stock_off = (uint16_t)roll;
      stock_off <<= 1;
      {
        /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
        if (*(int16_t *)(col + stock_off + 0x9a) <= 0x34) goto stores_checked;
      }
    }
  }
  if (/* @casm form=or */ random_in_range(0, 1) != 0) goto stores_checked;
  cargo_roll = 8;
stores_checked:
  if (cargo_roll == 15) {
    {
      /* @casm loc=cx */ int16_t unused_loss = random_in_range(0, 200);
      /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
      int32_t product = (int32_t)(int16_t)difficulty_level * tries;
      unused_loss -= (int16_t)product;
    }
  }
  if ((int16_t)tries >= 100) goto stores_done;
  {
    uint16_t stock_off = (uint16_t)cargo_roll;
    stock_off <<= 1;
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
      if (*(int16_t *)(col + stock_off + 0x9a) < 10) goto stores_retry;
    }
  }
stores_done:
  /* @casm branch=near */
  if ((int16_t)tries < 100) goto announce;
  /* @casm branch=near */
  goto no_raid;

  /* Choose an eligible building, excluding protected structures. */
building_pick:
  tries = 0;
  production_category = (/* @casm order=rtl */ classify_unit_type((int8_t)current_colony->building_in_production, 0));
building_retry:
  valid_bldg = 1;
  /* @casm form=inc */ ++tries;
  {
    int16_t computed_value = random_in_range(0, 41);
    building_id = computed_value;
    if (computed_value == 0x23) {
      valid_bldg = 0;
    }
    if (follow_chain_to_end(computed_value) != 9) goto building_chain_ok;
  }
  valid_bldg = 0;
building_chain_ok:
  if (production_category != 1) goto building_exclusions;
  {
    /* @casm loc=si */ int16_t current_end = follow_chain_to_end((int8_t)current_colony->building_in_production);
    if ((/* @casm order=rtl */ follow_chain_to_end(building_id)) != current_end) goto building_exclusions;
  }
  valid_bldg = 0;
building_exclusions:
  if ((building_id == 39) || (building_id == 21) || (building_id == 24) || (building_id == 27) || (building_id == 0) || (building_id == 1) || (building_id == 2)) goto building_excluded;
  if (building_id != 32) goto building_check_owned;
building_excluded:
  valid_bldg = 0;
building_check_owned:
  if ((int16_t)tries >= 100) goto building_done;
  if (/* @casm form=or */ get_colony_flag_bit_cur(building_id) != 0) goto building_owned;
  /* @casm branch=near */
  goto building_retry;
building_owned:
  /* @casm branch=near */
  if (valid_bldg == 0) goto building_retry;
building_done:
  if ((int16_t)tries >= 100) goto no_raid;
  if (valid_bldg != 0) goto building_chain;
no_raid:
  raid_outcome = RAID_NOTHING;
announce:
  report_tile_owner_value(3, get_type_value_b_cached(colony_owner));
  if ((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) goto announce_human_check;
  if (Player[colony_owner].control == PLAYER_CONTROL_HUMAN) goto announce_music;
announce_human_check:
  if (raid_outcome == RAID_NOTHING) goto announce_music;
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidwreak), 3);
announce_music:
  /* @casm branch=near */
  if ((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) goto apply_outcome;
  /* @casm branch=near */
  if (Player[colony_owner].control != PLAYER_CONTROL_HUMAN) goto apply_outcome;
  /* @casm branch=near */
  if (raid_outcome != RAID_NOTHING) goto raid_music;
  (/* @casm form=shared-call order=rtl */ set_word_009A(2));
  /* @casm branch=near pad=nop */
  goto apply_outcome;
building_chain:
  valid_bldg = 1;
  {
    /* @casm loc=bx */ int16_t b = building_id;
    /* @casm form=shift-add */ b *= 12;
    {
      int16_t prev_b = ov16_ds_8f86_sbytes[b];
      previous_building = prev_b;
      if (/* @casm form=or */ prev_b < 0) goto building_chain_next;
      if (/* @casm form=or */ get_colony_flag_bit_cur(prev_b) == 0) goto building_chain_next;
    }
  }
  building_id = previous_building;
  valid_bldg = 0;
building_chain_next:
  if (valid_bldg == 0) goto building_chain;
  /* @casm branch=near */
  goto announce;

  /* Find a ship in the colony's unit chain. */
ship_pick:
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm loc=ax form=sub-zero */ uint16_t cx = col->x;
    /* @casm loc=dx form=sub-zero */ uint16_t cy = col->y;
    int16_t u = find_unit_at_tile(cx, cy);
    scanned_unit = u;
    if (/* @casm form=or */ chain_has_native_unit(u) != 0) goto ship_scan;
  }
  /* @casm branch=near */
  goto no_raid;
ship_scan:
  {
    /* @casm loc=bx */ int16_t scanned_off = scanned_unit * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[scanned_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[scanned_off] > 0x12)) goto ship_next;
  }
  /* @casm branch=near */
  goto announce;
ship_next:
  scanned_unit = get_unit_next_link(scanned_unit);
  /* @casm branch=short pad=nop */
  goto ship_scan;
gold_pick:
  {
    int32_t share;
    {
      /* @casm loc=bx */ int16_t owner_bx = colony_owner;
      uint32_t denom = (uint16_t)ov16_colonist_count[owner_bx];
      denom += 1U;
      share = (/* @casm order=rtl */ crt_signed_long_divide(
        (/* @casm order=rtl */ crt_lmul_long(
        (int32_t)(/* @casm form=cache-index */ Ov16NationTreasury[owner_bx]).gold,
        (int32_t)current_colony->population)),
        (int32_t)denom));
    }
    share += 10L;
    {
      int16_t cap = (int16_t)share;
      if (/* @casm form=or */ (int16_t)(share >> 16) < 0) goto gold_roll;
      if (/* @casm flags=reuse */ (int16_t)(share >> 16) > 0) goto gold_cap;
      if ((uint16_t)cap <= 32767U) goto gold_roll;
gold_cap:
      cap = 32767;
gold_roll:
      share = (int32_t)(/* @casm order=rtl */ random_in_range(50, cap));
    }
    raid_gold = share;
    /* @casm branch=near */
    if ((int32_t)(/* @casm loc=si */ Ov16NationTreasury[colony_owner]).gold < share) goto no_raid;
    /* @casm branch=near */
    if (/* @casm form=or */ (int16_t)(share >> 16) > 0) goto announce;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ (int16_t)(share >> 16) < 0) goto no_raid;
    /* @casm branch=near */
    if ((uint16_t)(int16_t)share >= 50U) goto announce;
  }
  /* @casm branch=near */
  goto no_raid;
raid_music:
  (/* @casm form=shared-call order=rtl */ request_music_track(50));
apply_outcome:
  {
    int16_t ro = raid_outcome;
    /* @casm form=dec */ --ro;
    if (/* @casm flags=reuse */ ro == 0) goto stores_apply;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto building_apply;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto ship_apply;
    /* @casm form=dec */ --ro;
    /* @casm branch=near */
    if (/* @casm flags=reuse */ ro == 0) goto gold_apply;
    /* @casm branch=near pad=nop */
    goto nothing_apply;
  }
stores_apply:
  {
    /* @casm loc=si */ uint16_t stock_off = (uint16_t)cargo_roll;
    stock_off <<= 1;
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
      if (*(int16_t *)(col + stock_off + 0x9a) != 0) goto stores_take;
    }
  }
  /* @casm branch=near */
  goto finish;
stores_take:
  {
    /* @casm loc=si */ uint16_t stock_off;
    {
      /* @casm loc=bx */ uint16_t name_off = (uint16_t)cargo_roll;
      name_off <<= 1;
      stock_off = name_off;
      (/* @casm order=rtl */ report_tile_owner_value(2, *(uint16_t *)((uint8_t *)ov16_commodity_name_resource_ids + name_off)));
    }
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
      int16_t half = *(int16_t *)(col + stock_off + 0x9a) >> 1;
      stolen_amount = (/* @casm order=rtl */ random_in_range(half <= 10 ? half : 10, half));
    }
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
      int16_t taken = *(int16_t *)(col + stock_off + 0x9a);
      if (taken > stolen_amount) {
        taken = stolen_amount;
      }
      stolen_amount = taken;
      if (taken < 1) {
        taken = 1;
      }
      stolen_amount = taken;
      *(int16_t *)(col + stock_off + 0x9a) -= taken;
    }
  }
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto stores_side_effects;
  decode_sound_flags(79);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidstores), 5);
stores_side_effects:
  if (cargo_roll == 8) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm form=inc */ ++row[8];
      *(uint16_t *)(row + 10) += 25;
    }
  }
  if (cargo_roll != 15) goto stores_credit;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=inc */ ++row[7];
    if ((int16_t)stolen_amount < 50) goto stores_credit;
    /* @casm form=inc */ ++row[7];
  }
stores_credit:
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, colony_owner) & 2) == 0) goto stores_credit_apply;
  /* @casm branch=near */
  goto finish;
stores_credit_apply:
  (/* @casm form=shared-call anchor=here order=rtl */ trade_overlay_apply_credit(colony_index, colony_owner, -4, 0));
  /* @casm branch=near pad=nop */
  goto finish;
building_apply:
  {
    /* @casm loc=bx */ int16_t loaded_record_offset = building_id;
    /* @casm form=shift-add */ loaded_record_offset *= 12;
    (/* @casm order=rtl */ report_tile_owner_value(2, *(uint16_t *)(ov16_building_name_bytes + loaded_record_offset)));
  }
  if (building_id != 15) goto building_apply_capitol;
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm form=dec */ --col->storage_capacity_tier;
    if (/* @casm flags=reuse */ col->storage_capacity_tier != 0) goto building_apply_15_report;
  }
  (/* @casm form=shared-call order=rtl */ set_game_flag_bit(15, 0));
  /* @casm branch=near pad=nop */
  goto building_apply_done;
building_apply_15_report:
  (/* @casm form=shared-call anchor=here order=rtl */ report_tile_owner_value(2, ov16_warehouse_expansion_name));
  /* @casm branch=near */
  goto building_apply_done;
building_apply_capitol:
  if (building_id != 30) goto building_apply_people;
  {
    /* Colony +0x96 is the school tier byte (not yet a named struct field). */
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    /* @casm form=dec */ --col[0x96];
    if (/* @casm flags=reuse */ col[0x96] != 0) goto report_capitol_expansion;
  }
  set_game_flag_bit(30, 0);
report_capitol_expansion:
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(2, ov16_capitol_expansion_name));
  goto building_apply_done;
building_apply_people:
  {
    /* @casm loc=bx */ int16_t b = building_id;
    int16_t b_orig = b;
    b <<= 1;
    b += b_orig;
    b <<= 2;
    if (ov16_ds_8f85_sbytes[b] >= 0) goto building_apply_flag;
    {
      int16_t st = get_byte_02CA(b_orig);
      colony_status_index = st;
      if (/* @casm form=or */ st < 0) goto building_apply_flag;
    }
    colonist_rank = 0;
    /* @casm loop=bottom-test */
    while ((int8_t)current_colony->population > colonist_rank) {
      int16_t status = get_colony_status_at_rank(colonist_rank);
      if (status == colony_status_index) {
        assign_colonist_to_slot(colonist_rank, 13);
      }
      /* @casm form=inc */ ++colonist_rank;
    }
  }
building_apply_flag:
  (/* @casm form=shared-call order=rtl */ set_game_flag_bit(building_id, 0));
building_apply_done:
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto building_credit;
  decode_sound_flags(83);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidburn), 5);
building_credit:
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, colony_owner) & 2) == 0) goto building_credit_apply;
  /* @casm branch=near */
  goto finish;
building_credit_apply:
  (/* @casm form=shared-call order=rtl */ trade_overlay_apply_credit(colony_index, colony_owner, -12, 0));
  /* @casm branch=near pad=nop */
  goto finish;
ship_apply:
  {
    /* @casm loc=bl */ uint8_t unit_type_byte = Unit[scanned_unit].type;
    /* @casm loc=bx form=sub-zero */ int16_t unit_type = unit_type_byte;
    (/* @casm order=rtl */ report_tile_owner_value(2, /* @casm form=shift-add */ Ov16UnitNameResource[unit_type].name_resource_index));
  }
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto ship_destroy;
  decode_sound_flags(75);
  decode_sound_flags(77);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidship), 5);
ship_destroy:
  ov16_resolve_defeated_unit_veneer(scanned_unit, -1, 1, (uint8_t)Unit[scanned_unit].x, (uint8_t)Unit[scanned_unit].y);
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, colony_owner) & 2) == 0) goto ship_credit_apply;
  /* @casm branch=near */
  goto finish;
ship_credit_apply:
  (/* @casm form=shared-call order=rtl */ trade_overlay_apply_credit(colony_index, colony_owner, -16, 0));
  /* @casm branch=near pad=nop */
  goto finish;

  /* Debit stolen gold and update the raid message. */
gold_apply:
  {
    int32_t taken = raid_gold;
    ov16_raid_gold_low = (uint16_t)taken;
    ov16_raid_gold_high = (uint16_t)(taken >> 16);
    Ov16NationTreasury[colony_owner].gold -= (uint32_t)taken;
  }
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto gold_credit;
  decode_sound_flags(78);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidgold), 5);
gold_credit:
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, colony_owner) & 2) != 0) goto finish;
  (/* @casm form=shared-call order=rtl */ trade_overlay_apply_credit(colony_index, colony_owner, -8, 0));
  goto finish;
nothing_apply:
  if (((int16_t)colony_owner >= EUROPEAN_NATION_COUNT) || (Player[colony_owner].control != PLAYER_CONTROL_HUMAN)) goto finish;
  decode_sound_flags(91);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_raidnothing), 5);
finish:
  {
    /* @casm loc=bx */ int16_t idx = tribe_index;
    /* @casm form=shift-add */ idx *= 9;
    idx += colony_owner;
    ov16_tribe_credit_words[idx] = 0;
  }
  return;
}
/* Map a soldier's profession to its next combat promotion. */
/* @casm-func addr=0x16EA seg=0x0000 size=65 locals="int16_t result" label=ovl_16_thunk_26BC */
int16_t ov16_promoted_profession(int16_t profession) {

  int16_t result = 21;
  if (((uint8_t)game_options & 1) != 0 && profession == 21) result = -1;
  if (profession == 26) result = 25;
  if (profession == 25) result = 28;
  if (profession == 27) result = 27;
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* resident image 0x1A8C4; target 0000:172C */
/* Apply the promotion roll and notify the human player if appropriate. */
/* @casm-func addr=0x172C seg=0x0000 size=474 save-regs=si locals="int16_t new_profession, int16_t promotion_range, int16_t old_profession" note="Check a unit's eligibility and promotion roll, then apply new profession or continental unit type and optional human-player notification." label=ovl_16_thunk_26D4 */
void ov16_maybe_promote_unit(int16_t unit_index, int16_t promotion_adjustment, int16_t success_threshold) {

  /* @casm init=uninit */ int16_t new_profession;
  /* @casm init=uninit */ int16_t promotion_range;
  /* @casm init=uninit */ int16_t old_profession;
  {
    /* @casm loc=bx */ int16_t u_off = unit_index * UNIT_STRIDE;
    if ((ov16_unit_type_bytes[u_off] == UNIT_TYPE_SOLDIER) || (ov16_unit_type_bytes[u_off] == UNIT_TYPE_DRAGOON)) goto check_prof;
  }
  /* @casm branch=near */ goto done;
check_prof:
  if (Unit[unit_index].profession != 21) goto check_non_vet;
  /* @casm branch=near */ if ((((uint8_t *)&game_options)[0] & 1) == 0) goto done;
  if ((Nation[display_lookup_primary_index].flags & 8) != 0) goto calc_range;
  /* @casm pad=nop */ return;
check_non_vet:
  if (/* @casm form=or */ unit_type_check_c((int8_t)Unit[unit_index].profession) == 0) goto calc_range;
  /* @casm branch=near */ goto done;
calc_range:
  {
    int16_t computed = success_threshold;
    computed += promotion_adjustment;
    promotion_range = computed;
    {
      /* @casm loc=cl */ uint8_t owner_value = Unit[unit_index].owner;
      owner_value &= NATION_INDEX_MASK;
      if (owner_value >= EUROPEAN_NATION_COUNT) goto sub_diff;
      {
        /* @casm loc=cx form=sub-zero */ uint16_t owner_idx = owner_value;
        /* @casm loc=bx */ uint16_t player_off = owner_idx * PLAYER_STRIDE;
        /* @casm form=dir-rm */ if (ov16_player_control_bytes[player_off] != 0) goto sub_diff;
      }
      {
        /* @casm loc=cx form=reuse-zero */ uint16_t diff = difficulty;
        computed += diff;
        promotion_range = computed;
        goto check_prof_adj;
      }
    }
  }
sub_diff:
  {
    /* @casm loc=ax form=sub-zero */ uint16_t diff = difficulty;
    promotion_range -= diff;
  }
check_prof_adj:
  {
    int16_t prof = (int8_t)Unit[unit_index].profession;
    old_profession = prof;
    if (prof == 26) {
      promotion_range -= 10;
    }
    if (prof != 25) goto check_father;
    promotion_range -= 5;
  }
check_father:
  if (/* @casm form=or */ (/* @casm order=rtl */ get_nation_bit_flag(/* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK), 11)) != 0) goto do_promote;
  {
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_COMBAT_PROMOTION_RANGE)
    if (promotion_range < 1) {
      promotion_range = 1;
    }
#endif
    int16_t roll = random_in_range(1, promotion_range);
    if (roll <= success_threshold) goto do_promote;
  }
  /* @casm branch=near */ goto done;
do_promote:
  {
    int16_t prof = ov16_promoted_profession_veneer((int8_t)Unit[unit_index].profession);
    new_profession = prof;
    if (prof != old_profession) goto changed;
    /* @casm branch=near */ goto done;
changed:
    if (/* @casm form=or */ prof >= 0) goto set_prof;
  }
  {
    uint8_t owner_value = Unit[unit_index].owner;
    owner_value &= NATION_INDEX_MASK;
    if (owner_value < EUROPEAN_NATION_COUNT) goto check_human_cont;
    /* @casm branch=near */ goto done;
check_human_cont:
    {
      /* @casm loc=ax form=sub-zero */ uint16_t owner_idx = owner_value;
      /* @casm loc=bx */ uint16_t player_off = owner_idx * PLAYER_STRIDE;
      /* @casm form=dir-rm */ if (ov16_player_control_bytes[player_off] == 0) goto make_cont;
    }
    /* @casm branch=near */ goto done;
  }
make_cont:
  {
    /* @casm loc=bx */ int16_t u_off = unit_index * UNIT_STRIDE;
    if (ov16_unit_type_bytes[u_off] != UNIT_TYPE_SOLDIER) goto make_cont_cav;
    ov16_unit_type_bytes[u_off] = 9;
    goto notify;
  }
make_cont_cav:
  Unit[unit_index].type = 7;
  /* @casm branch=short pad=nop */ goto notify;
set_prof:
  {
    uint8_t p = (uint8_t)new_profession;
    /* @casm loc=bx */ int16_t u_off = unit_index * UNIT_STRIDE;
    ov16_unit_profession_bytes[u_off] = p;
  }
notify:
  {
    /* @casm loc=bx */ int16_t u_off = unit_index * UNIT_STRIDE;
    uint8_t owner_value = ov16_unit_owner_bytes[u_off];
    owner_value &= NATION_INDEX_MASK;
    if (owner_value < EUROPEAN_NATION_COUNT) goto check_notify_human;
    /* @casm branch=near */ goto done;
check_notify_human:
    {
      /* @casm loc=ax form=sub-zero */ uint16_t owner_idx = owner_value;
      /* @casm loc=si */ uint16_t player_off = owner_idx * PLAYER_STRIDE;
      /* @casm form=dir-rm */ if (ov16_player_control_bytes[player_off] != 0) goto done;
    }
    {
      /* @casm loc=bl */ uint8_t utype_b = ov16_unit_type_bytes[u_off];
      /* @casm loc=bx */ uint16_t utype = utype_b;
      (/* @casm order=rtl */ report_tile_owner_value(0, /* @casm form=shift-add */ Ov16UnitNameResource[utype].name_resource_index));
    }
  }
  if (new_profession >= 0) goto check_vet_msg;
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_continental), 1));
  /* @casm branch=short pad=nop2 */ goto done;
check_vet_msg:
  if (new_profession != 21) goto valor_msg;
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_veteran), 1));
  /* @casm branch=short pad=nop */ goto done;
valor_msg:
  report_tile_owner_value(1, get_unit_table_b(old_profession));
  report_tile_owner_value(2, get_unit_table_b(new_profession));
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_valor), 1));
done:
  return;
}
/* Original no-op combat hook. */
/* @casm-func addr=0x1906 seg=0x0000 size=1 no-prologue label=ovl_16_thunk_26EC */
void ov16_combat_hook_noop(void) {
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Cash a treasure train, including any royal transport charge and tax. */
/* @casm-func addr=0x1908 seg=0x0000 size=518 save-regs=di,si locals="uint8_t dialog_text[80], int16_t dialog_choice, int32_t tax_amount, int16_t tax_percent, int16_t treasure_value, int16_t reported_rate_hi, int16_t reported_rate_lo" note="Compute cash value, optionally show the king-galleon dialog and tax split, update nation balances, remove the treasure unit." label=ovl_16_thunk_2186 */
void ov16_cash_treasure(int16_t treasure_unit, int16_t nation) {

  /* @casm init=uninit */ uint8_t dialog_text[80];
  /* @casm init=uninit */ int16_t dialog_choice;
  /* @casm init=uninit */ int32_t tax_amount;
  /* @casm init=uninit */ int16_t tax_percent;
  /* @casm init=uninit */ int16_t treasure_value;
  /* @casm init=uninit */ int16_t reported_rate_hi;
  /* @casm init=uninit */ int16_t reported_rate_lo;
  {
    /* @casm loc=bx */ int16_t scaled_offset = treasure_unit * UNIT_STRIDE;
    uint16_t gold = (uint16_t)(uint8_t)100 * ov16_unit_profession_bytes[scaled_offset];
    treasure_value = gold;
    if ((((uint8_t *)&game_options)[0] & 1) == 0) goto king_path;
    ov16_report_coordinate_words(0, gold, 0);
  }
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_cashtreasure), 2);
  dispatch_music_track(2);
  /* @casm branch=near pad=nop */
  goto credit_treasury;
king_path:
  {
    /* @casm loc=bx */ uint16_t difficulty_index = difficulty;
    difficulty_index <<= 1;
    (/* @casm order=rtl */ report_tile_owner_value(0, *(uint16_t *)((uint8_t *)0x8394 + difficulty_index)));
  }
  {
    /* @casm loc=ax */ int16_t scaled_offset = nation * PLAYER_STRIDE;
    /* @casm form=imm16 */ scaled_offset += 0x540e;
    ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), scaled_offset));
  }
  ovl_23_thunk_1AC8__far_191F_0AC8(2, 0, nation);
  report_tile_coordinate(0, (int32_t)(int8_t)Nation[nation].tax_rate);
  crt_strcpy(dialog_text, ov16_key_kinggalleon);
  if (/* @casm form=or */ get_nation_bit_flag(nation, 10) != 0) {
    (/* @casm form=shared-call order=rtl */ crt_strcat(dialog_text, (uint8_t *)7161));
  } else {
    (/* @casm form=shared-call-anchor order=rtl */ crt_strcat(dialog_text, (uint8_t *)7163));
  }
  request_music_track(62);
  {
    int16_t choice = turn_overlay_dialog((uint8_t *)dialog_text);
    dialog_choice = choice;
    /* @casm form=dec */ --choice;
    if (choice == 0) goto accepted;
  }
  /* @casm branch=near */ goto done;
accepted:
  tax_percent = (int8_t)Nation[nation].tax_rate;
  if (/* @casm form=or */ get_nation_bit_flag(nation, 10) == 0) {
    {
      /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
      /* @casm form=imm16 */ difficulty_level += 10;
      /* @casm loc=cx */ int16_t base_rate = difficulty_level;
      difficulty_level <<= 2;
      difficulty_level += base_rate;
      tax_percent <<= 1;
      if ((int16_t)difficulty_level < tax_percent) {
        difficulty_level = tax_percent;
      }
      tax_percent = difficulty_level;
    }
  }
  {
    /* @casm loc=si init=uninit */ uint16_t zero_si;
    /* @casm loc=di init=uninit */ uint16_t treasure_low;
    uint16_t tv_lo = (uint16_t)treasure_value;
    /* @casm loc=dx form=sub-zero */ uint16_t zero_dx = 0;
    /* @casm loc=cx */ uint16_t tv_cx = tv_lo;
    {
      /* @casm loc=ax */ int16_t rate = tax_percent;
      if (rate > 90) rate = 90;
      tax_percent = rate;
      {
        /* @casm loc=bx */ uint16_t zero_bx = zero_dx;
        int32_t rate32 = rate;
        /* @casm loc=si */ uint16_t rate_lo = (uint16_t)rate32;
        treasure_low = tv_cx;
        reported_rate_lo = rate_lo;
        reported_rate_hi = (uint16_t)(rate32 >> 16);
        zero_si = zero_bx;
        {
          int32_t ta = (/* @casm order=rtl */ crt_signed_long_divide(
            (/* @casm order=rtl stage=after-push */ crt_lmul_long(
            rate32,
            (int32_t)casm_make32(zero_dx, tv_cx))),
            100L));
          tax_amount = ta;
          {
            /* @casm loc=si */ uint16_t tax_low = (uint16_t)ta;
            (/* @casm order=rtl stage=after-push */ ov16_report_coordinate_words(zero_si, treasure_low, zero_si));
            ov16_report_coordinate_words(1, (uint16_t)reported_rate_lo, (uint16_t)reported_rate_hi);
            {
              int16_t sub_val = tax_low;
              treasure_value -= sub_val;
            }
          }
        }
      }
    }
  }
  ov16_report_coordinate_words(2, (uint16_t)treasure_value, 0);
  report_tile_owner_value(0, get_type_value_b_cached(nation));
  (/* @casm order=rtl */ report_tile_owner_value(1, ov16_nation_name_resource_ids[nation]));
  dispatch_music_track(2);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_lootcash), 2);
  {
    uint32_t tax32 = (uint32_t)tax_amount;
    Ov16NationTreasury[nation].king_tax_total += tax32;
  }
credit_treasury:
  {
    uint16_t val_lo = (uint16_t)treasure_value;
    /* @casm loc=dx form=sub-zero */ uint16_t val_hi = 0;
    uint32_t value32 = casm_make32(val_hi, val_lo);
    /* @casm loc=bx */ int16_t off = nation * NATION_STRIDE;
    *(uint32_t *)((uint8_t *)&Ov16NationTreasury[0].gold + off) += value32;
    *(uint32_t *)((uint8_t *)&Ov16NationTreasury[0].total_gold_earned + off) += value32;
  }
  delete_unit_from_array(treasure_unit);
done:
  return;
}
/* resident image 0x19C04; target 0000:1B0E */
/* The attack resolver retains separate notification tails, arithmetic
 * staging and selected register assignments to match the original binary. */
#ifdef __CASM__
/* @casm-mem addr=0x3149 */
extern uint8_t ov16_unit_moves_bytes[];
#else
#define ov16_unit_moves_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5232 */
extern uint8_t ov16_unit_sprite_kind_bytes[];
#else
#define ov16_unit_sprite_kind_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x2)))
#endif
/* @casm-stub addr=0x191F:0x0A20 cc=far-caller note="Byte-kind view of ovl_07 create-unit thunk." */
extern int16_t ov16_create_unit_kind(uint8_t creation_kind, int16_t x, int16_t y, int16_t owner, uint16_t creation_owner);
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern uint8_t ov16_unit_type_5230_bytes[];
#else
#define ov16_unit_type_5230_bytes (((uint8_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
/* DS-absolute view used with BX/SI/DI holding unit_type * UNIT_TYPE_PROPS_STRIDE; the original
 * addresses the 14-byte unit-type records at DS:5230 through that scaled offset. */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov16ScaledUnitTypeRow {
  uint8_t ds_prefix[21040];
  uint16_t name_resource_index;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x59A6 */
extern uint8_t ov16_native_horses_bytes[];
#else
#define ov16_native_horses_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Tribe) + 0x4BA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883C */
extern uint8_t ov16_nation_diplomacy_bytes[];
#else
#define ov16_nation_diplomacy_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x34)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8832 */
extern uint8_t ov16_nation_gold_bytes[];
#else
#define ov16_nation_gold_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8820 */
extern uint8_t ov16_nation_villages_burned_bytes[];
#else
#define ov16_nation_villages_burned_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x18)))
#endif
/* Six-byte tribe-type name records at DS:9634 (name resource word first). */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ov16TribeTypeName {
  uint16_t name_resource_index;
  uint8_t reserved_02[4];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9634 */
extern struct Ov16TribeTypeName Ov16TribeTypeNames[];
#else
#define Ov16TribeTypeNames (((struct Ov16TribeTypeName *)(void *)(g_dos_ds + 0x9634)))
#endif

/* Resolve an attack from defender selection through occupation and rewards. */
/* @casm-func addr=0x1B0E seg=0x0000 size=7308 save-regs=di,si locals="int16_t skip_combat_sound, int16_t raid_victory_flag, int16_t has_cortes, int16_t attacker_colony, int16_t settlement_destroyed, int16_t rebel_defense_divisor, int16_t nearest_colony, uint8_t combat_message[80], int16_t mission_info, int16_t loot_threshold, int16_t european_combat, int16_t ship_won, int16_t colony_captured, int16_t attacker_overlay_value, int16_t rect_w, int16_t no_defender, int16_t native_took_horses, int16_t defender_overlay_value, int16_t synthesized_defender, int16_t defender_owner, int16_t rect_h, int16_t converted_slaves, int16_t reserved_bp_7c, int16_t defender_chain, int16_t direction, int16_t total_defender_population, int16_t attacker_is_ship, int16_t attacker_owner, int16_t brave_type, int16_t defender_is_ship, int16_t defender_type, int16_t defense_error, int16_t attack_power, int16_t sprite_kind, int16_t scan_index, int16_t movement_cost, int16_t movement_left, int16_t attacker_type, int16_t attacker_won, int32_t plunder, int16_t colony_rebel_percent, int16_t relation_delta, int16_t defense_power, int16_t is_spanish, int16_t native_took_muskets, int16_t colonist_prof, int16_t colonist_slot, int16_t target_unit, int16_t rect_x, int16_t attacker_original_x, int16_t neighbor_x, int16_t european_colony_assault, int16_t rect_y, int16_t attacker_original_y, int16_t neighbor_y, int16_t tribe_name_index, int16_t scanned_unit, int16_t animation_flags, int16_t defender, int16_t unit_removed, int16_t reserved_bp_ca, int16_t village_is_capital, int16_t loot_roll, int16_t combat_roll, int16_t defender_colony, int16_t tribe_index, int16_t colony_index, int16_t outcome_code, int16_t reserved_bp_da, int16_t synthetic_defense, int16_t difficulty_adjustment" label=ovl_16_thunk_1A14 */
void ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves) {

  /* @casm init=uninit */ int16_t skip_combat_sound;
  /* @casm init=uninit */ int16_t raid_victory_flag;
  /* @casm init=uninit */ int16_t has_cortes;
  /* @casm init=uninit */ int16_t attacker_colony;
  /* @casm init=uninit */ int16_t settlement_destroyed;
  /* @casm init=uninit */ int16_t rebel_defense_divisor;
  /* @casm init=uninit */ int16_t nearest_colony;
  /* @casm init=uninit */ uint8_t combat_message[80];
  /* @casm init=uninit */ int16_t mission_info;
  /* @casm init=uninit */ int16_t loot_threshold;
  /* @casm init=uninit */ int16_t european_combat;
  /* @casm init=uninit */ int16_t ship_won;
  /* @casm init=uninit */ int16_t colony_captured;
  /* @casm init=uninit */ int16_t attacker_overlay_value;
  /* @casm init=uninit */ int16_t rect_w;
  /* @casm init=uninit */ int16_t no_defender;
  /* @casm init=uninit */ int16_t native_took_horses;
  /* @casm init=uninit */ int16_t defender_overlay_value;
  /* @casm init=uninit */ int16_t synthesized_defender;
  /* @casm init=uninit */ int16_t defender_owner;
  /* @casm init=uninit */ int16_t rect_h;
  /* @casm init=uninit */ int16_t converted_slaves;
  /* @casm init=uninit */ int16_t reserved_bp_7c;
  /* @casm init=uninit */ int16_t defender_chain;
  /* @casm init=uninit */ int16_t direction;
  /* @casm init=uninit */ int16_t total_defender_population;
  /* @casm init=uninit */ int16_t attacker_is_ship;
  /* @casm init=uninit */ int16_t attacker_owner;
  /* @casm init=uninit */ int16_t brave_type;
  /* @casm init=uninit */ int16_t defender_is_ship;
  /* @casm init=uninit */ int16_t defender_type;
  /* @casm init=uninit */ int16_t defense_error;
  /* @casm init=uninit */ int16_t attack_power;
  /* @casm init=uninit */ int16_t sprite_kind;
  /* @casm init=uninit */ int16_t scan_index;
  /* @casm init=uninit */ int16_t movement_cost;
  /* @casm init=uninit */ int16_t movement_left;
  /* @casm init=uninit */ int16_t attacker_type;
  /* @casm init=uninit */ int16_t attacker_won;
  /* @casm init=uninit */ int32_t plunder;
  /* @casm init=uninit */ int16_t colony_rebel_percent;
  /* @casm init=uninit */ int16_t relation_delta;
  /* @casm init=uninit */ int16_t defense_power;
  /* @casm init=uninit */ int16_t is_spanish;
  /* @casm init=uninit */ int16_t native_took_muskets;
  /* @casm init=uninit */ int16_t colonist_prof;
  /* @casm init=uninit */ int16_t colonist_slot;
  /* @casm init=uninit */ int16_t target_unit;
  /* @casm init=uninit */ int16_t rect_x;
  /* @casm init=uninit */ int16_t attacker_original_x;
  /* @casm init=uninit */ int16_t neighbor_x;
  /* @casm init=uninit */ int16_t european_colony_assault;
  /* @casm init=uninit */ int16_t rect_y;
  /* @casm init=uninit */ int16_t attacker_original_y;
  /* @casm init=uninit */ int16_t neighbor_y;
  /* @casm init=uninit */ int16_t tribe_name_index;
  /* @casm init=uninit */ int16_t scanned_unit;
  /* @casm init=uninit */ int16_t animation_flags;
  /* @casm init=uninit */ int16_t defender;
  /* @casm init=uninit */ int16_t unit_removed;
  /* @casm init=uninit */ int16_t reserved_bp_ca;
  /* @casm init=uninit */ int16_t village_is_capital;
  /* @casm init=uninit */ int16_t loot_roll;
  /* @casm init=uninit */ int16_t combat_roll;
  /* @casm init=uninit */ int16_t defender_colony;
  /* @casm init=uninit */ int16_t tribe_index;
  /* @casm init=uninit */ int16_t colony_index;
  /* @casm init=uninit */ int16_t outcome_code;
  /* @casm init=uninit */ int16_t reserved_bp_da;
  /* @casm init=uninit */ int16_t synthetic_defense;
  /* @casm init=uninit */ int16_t difficulty_adjustment;
  /* @casm loc=ax init=uninit */ int16_t accumulator;
  /* @casm loc=bx init=uninit */ int16_t record_offset_raw;
  /* @casm loc=si init=uninit */ int16_t saved_offset_raw;
  /* @casm loc=di init=uninit */ int16_t di_offset_raw;
  /* @casm loc=cx init=uninit */ int16_t divisor_raw;
  {

    int16_t absent = -1;
    colony_index = absent;
    target_unit = absent;
    mission_info = absent;
  }
  {
    /* @casm loc=ax form=sub-zero */
    int16_t zero = 0;
    outcome_code = zero;
    settlement_destroyed = zero;
    no_defender = zero;
    movement_cost = zero;
    native_took_muskets = zero;
    native_took_horses = zero;
    raid_victory_flag = zero;
    converted_slaves = zero;
    unit_removed = zero;
  }
  {
    /* @casm loc=bx */ int16_t a_off = attacker * UNIT_STRIDE;
    /* @casm loc=si */ int16_t a_row;
    /* @casm loc=ax form=sub-zero */ uint16_t a_type = ov16_unit_type_bytes[a_off];
    attacker_type = a_type;
    a_row = a_off;
    {
      uint16_t strength = (uint8_t)(/* @casm stage=after-push */ get_unit_combat_strength(attacker));
      /* @casm loc=cx form=sub-zero */ uint16_t spent = ov16_unit_moves_bytes[a_row];
      strength -= spent;
      movement_left = strength;
    }
    if (spend_moves == 0) goto read_attacker_identity;
    ov16_unit_moves_bytes[a_row] += 3;
  }
read_attacker_identity:
  {
    /* @casm loc=bx */ int16_t a_off = attacker * UNIT_STRIDE;
    {
      uint16_t owner_w = /* @casm form=imm16 */ ((uint16_t)ov16_unit_owner_bytes[a_off] & NATION_INDEX_MASK);
      attacker_owner = owner_w;
    }
    {
      int16_t colony_w = ((int8_t)ov16_unit_colony_bytes[a_off]);
      attacker_colony = colony_w;
    }
    if ((ov16_unit_type_bytes[a_off] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[a_off] > UNIT_TYPE_SHIP_MAX)) goto attacker_on_land;
  }
  attacker_is_ship = 1;
  goto select_defender;
attacker_on_land:
  attacker_is_ship = 0;
select_defender:
  defender = (/* @casm order=rtl */ ov16_choose_best_defender_veneer((defender_chain = find_or_report_unit_at_tile(target_x, target_y)), attacker_owner));
  {
    /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
    ov16_combat_flags_a = cleared;
    ov16_combat_flags_c = cleared;
    ov16_combat_flags_b = cleared;
    ov16_combat_flags_d = cleared;
  }
  if ((int16_t)movement_left >= 3) goto spend_attack_moves;
  {
    int16_t short_moves = movement_left;
    movement_cost = short_moves;
    if (spend_moves == 0) goto set_partial_movement_flags;
    /* @casm branch=near */
    if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto finish_attack;
    /* @casm branch=near */
    if (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN) goto finish_attack;
    report_tile_coordinate(0, (int32_t)short_moves);
  }
  {
    int16_t answer = ov16_status_text_prompt(7174, 1);
    /* @casm form=dec */ --answer;
    if (answer == 0) goto set_partial_movement_flags;
  }
  /* @casm branch=near */
  goto finish_attack;
set_partial_movement_flags:
  if (movement_left == 2) {
    ((uint8_t *)&ov16_combat_flags_a)[1] |= 1;
  }
  if (movement_left != 1) goto spend_attack_moves;
  ((uint8_t *)&ov16_combat_flags_c)[0] |= 8;
spend_attack_moves:
  if (spend_moves != 0) {
    update_unit_field_02(attacker);
  }
  tribe_index = get_tribe_at_tile(target_x, target_y);
  accumulator = find_colony_at_coords_validated(target_x, target_y);
  colony_index = accumulator;
  /* @casm branch=near */
  if ((int16_t)defender >= 0) goto validate_defender;
  no_defender = 1;
  if ((int16_t)tribe_index >= 0) goto find_undefended_target;
  defense_error = 1;
handle_bad_defense:
  notify_flag_mirror(7393, target_x, target_y, defense_error);
  if (/* @casm form=or */ check_bounds_2d(target_x, target_y) == 0) goto abort_attack;
  /* @casm branch=near */
  goto check_target_units_remaining;
abort_attack:
  /* @casm pad=nop */ return;
find_undefended_target:
  if (/* @casm form=or */ accumulator >= 0) goto check_colony_defender;
  {
    int16_t computed_value = calc_bonuses_inner_18BE0(target_x, target_y);
    target_unit = computed_value;
    if (/* @casm form=or */ computed_value >= 0) goto check_colony_defender;
  }
  defense_error = 2;
  goto handle_bad_defense;
check_colony_defender:
  /* @casm branch=near */
  if ((int16_t)colony_index < 0) goto choose_native_defender;
  select_colony(colony_index);
  {
    int16_t pick = (int8_t)current_colony->population;
    /* @casm form=dec */ --pick;
    pick = random_in_range(0, pick);
    colonist_slot = pick;
    colonist_prof = get_player_field_40(pick);
  }
  synthetic_defense = (uint16_t)(uint8_t)ov16_unit_defense_bytes[0];
  ((uint8_t *)&ov16_combat_flags_b)[1] |= 2;
  sprite_kind = get_sprite_display_index(colonist_prof);
  if (/* @casm form=or */ get_nation_bit_flag(tribe_index, 12) == 0) goto create_colonist_defender;
  if ((int16_t)current_colony->stock[15] < 50) goto create_colonist_defender;
  sprite_kind = 75;
  /* @casm form=inc */ ++synthetic_defense;
  ((uint8_t *)&ov16_combat_flags_b)[1] |= 4;
create_colonist_defender:
  {
    int16_t created = ovl_07_thunk_1A20__far_191F_0A20(sprite_kind, target_x, target_y, tribe_index, synthetic_defense);
    synthesized_defender = created;
#ifndef __CASM__
    if (created >= 0) {
#endif
    /* @casm loc=bx */ int16_t u_off = created * UNIT_STRIDE;
    ov16_unit_profession_bytes[u_off] = (uint8_t)colonist_prof;
#ifndef __CASM__
    }
#endif
  }
  /* @casm branch=near pad=nop */
  goto use_synthesized_defender;
choose_native_defender:
  set_colony_by_route(target_unit);
  brave_type = COMBAT_UNIT_BRAVE;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    if (row[7] != 0) {
      brave_type = COMBAT_UNIT_ARMED_BRAVE;
    }
    if (*(int16_t *)(row + 10) >= 25) {
      brave_type += 2;
    }
  }
  mission_info = (int8_t)current_tribe->mission;
  {
    /* @casm loc=bx */ int16_t record_offset = brave_type;
    /* @casm form=shift-add */ record_offset *= UNIT_TYPE_PROPS_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t unit_value = ov16_unit_defense_bytes[record_offset];
    /* @casm loc=si */ int16_t saved_record;
    synthetic_defense = unit_value;
    saved_record = record_offset;
    synthesized_defender = (/* @casm order=rtl stage=after-push */ ov16_create_unit_kind(ov16_unit_sprite_kind_bytes[record_offset], target_x, target_y, tribe_index, unit_value));
#ifndef __CASM__
    if ((int16_t)synthesized_defender >= 0) {
#endif
    {
      uint16_t name_id = *(uint16_t *)(ov16_unit_type_5230_bytes + saved_record);
      /* @casm loc=bx */ int16_t type_value = (uint8_t)Unit[synthesized_defender].type;
      /* @casm form=shift-add anchor=here */ type_value *= UNIT_TYPE_PROPS_STRIDE;
      *(uint16_t *)(ov16_unit_type_5230_bytes + type_value) = name_id;
    }
#ifndef __CASM__
    }
#endif
  }
use_synthesized_defender:
  defender = synthesized_defender;
validate_defender:
  if ((int16_t)defender >= 0) goto read_defender_identity;
  defense_error = 3;
  /* @casm branch=near */
  goto handle_bad_defense;
read_defender_identity:
  {
    /* @casm loc=bx */ int16_t d_off = defender * UNIT_STRIDE;
    /* @casm loc=si */ int16_t d_row;
    {
      uint16_t owner_w = /* @casm form=imm16 */ ((uint16_t)ov16_unit_owner_bytes[d_off] & NATION_INDEX_MASK);
      defender_owner = owner_w;
    }
    {
      /* @casm loc=ax form=sub-zero */ uint16_t type_w = ov16_unit_type_bytes[d_off];
      defender_type = type_w;
    }
    {
      int16_t colony_w = ((int8_t)ov16_unit_colony_bytes[d_off]);
      defender_colony = colony_w;
    }
    d_row = d_off;
    defense_power = (/* @casm stage=after-push */ calc_ai_combat_score(defender, attacker));
    if ((ov16_unit_type_bytes[d_row] < UNIT_TYPE_SHIP_MIN) || (ov16_unit_type_bytes[d_row] > UNIT_TYPE_SHIP_MAX)) goto defender_on_land;
  }
  defender_is_ship = 1;
  /* @casm branch=short pad=nop */
  goto compute_attack_power;
defender_on_land:
  defender_is_ship = 0;

  /* Compute attack/defense power and situational modifiers. */
compute_attack_power:
  attack_power = calc_unit_firepower(attacker, 1);
  {
    int16_t fp = ov16_combat_bonus_word;
    /* @casm form=imm16 */ fp += 4;
    fp *= attack_power;
    fp >>= 2;
    attack_power = fp;
    {
      /* @casm loc=cx */ int16_t saved = fp;
      fp <<= 1;
      fp += saved;
    }
    fp >>= 1;
    attack_power = fp;
  }
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto adjust_defender_difficulty;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
    /* @casm form=imm16 */ difficulty_level -= 4;
    difficulty_level = -difficulty_level;
    attack_power += difficulty_level;
  }
adjust_defender_difficulty:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto adjust_partial_movement;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
    /* @casm form=imm16 */ difficulty_level -= 4;
    difficulty_level = -difficulty_level;
    defense_power += difficulty_level;
  }
adjust_partial_movement:
  if (movement_cost != 0) {
    {
      int16_t scaled = attack_power;
      scaled *= movement_cost;
      {
        /* @casm loc=cx */ int16_t denom = 3;
        scaled = scaled / denom;
      }
      attack_power = scaled;
    }
  }
  if ((attacker_is_ship != 0) || (defender_is_ship != 0)) goto check_artillery_modifiers;
  if ((/* @casm form=shift-add */ UnitTypeProps[attacker_type].combat_attack_base) <= 0x1) goto check_artillery_modifiers;
  if ((/* @casm form=shift-add */ UnitTypeProps[defender_type].combat_defense_base) >= 0x2) goto check_artillery_modifiers;
  defense_power >>= 1;
check_artillery_modifiers:
  if ((int16_t)tribe_index >= 0) goto check_native_settlement_artillery;
  if (attacker_type != COMBAT_UNIT_LAND_ARTILLERY) goto check_defending_artillery;
  {
    /* @casm loc=bx */ int16_t o_off = defender * UNIT_STRIDE;
    if (ov16_unit_order_bytes[o_off] == 5) goto check_native_defender_for_artillery;
    if (ov16_unit_order_bytes[o_off] != 6) goto weaken_attacking_artillery;
  }
check_native_defender_for_artillery:
  if ((int16_t)defender_owner < EUROPEAN_NATION_COUNT) goto check_defending_artillery;
weaken_attacking_artillery:
  attack_power >>= 2;
  ((uint8_t *)&ov16_combat_flags_a)[1] |= 8;
check_defending_artillery:
  if (defender_type != COMBAT_UNIT_LAND_ARTILLERY) goto check_spanish_bonus;
  {
    /* @casm loc=bx */ int16_t o_off = defender * UNIT_STRIDE;
    if (ov16_unit_order_bytes[o_off] == 5) goto check_native_artillery_defender;
    if (ov16_unit_order_bytes[o_off] != 6) goto weaken_defending_artillery;
  }
check_native_artillery_defender:
  if ((int16_t)defender_owner < EUROPEAN_NATION_COUNT) goto check_spanish_bonus;
weaken_defending_artillery:
  ((uint8_t *)&ov16_combat_flags_b)[1] |= 8;
  defense_power >>= 2;
  goto check_spanish_bonus;
check_native_settlement_artillery:
  if ((defender_type != COMBAT_UNIT_LAND_ARTILLERY) || ((int16_t)attacker_owner < EUROPEAN_NATION_COUNT)) goto check_spanish_bonus;
  ((uint8_t *)&ov16_combat_flags_d)[0] |= 1;
  defense_power <<= 1;
check_spanish_bonus:
  if ((attacker_owner != NATION_SPANISH) || ((int16_t)defender_owner < EUROPEAN_NATION_COUNT) || ((int16_t)tribe_index < 0)) goto check_gameplay_modifiers;
  {
    int16_t computed = attack_power;
    computed >>= 1;
    attack_power += computed;
  }
  ((uint8_t *)&ov16_combat_flags_a)[1] |= 16;
check_gameplay_modifiers:
  /* @casm branch=near */
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto check_preview_attack;
  /* @casm branch=near */
  if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto check_preview_attack;
  if ((int16_t)colony_index < 0) goto check_other_defense_modifiers;
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner == comparison_value) goto set_colony_attack_flag;
  }
  if ((((uint8_t *)&game_options)[0] & 2) == 0) goto read_colony_defense;
set_colony_attack_flag:
  ((uint8_t *)&ov16_combat_flags_a)[1] |= 128;
  {
    int16_t computed = attack_power;
    computed >>= 1;
    attack_power += computed;
  }
read_colony_defense:
  select_colony(colony_index);
  colony_rebel_percent = calc_colony_rebel_percent();
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner != comparison_value) goto set_full_colony_divisor;
  }
  rebel_defense_divisor = 2;
  {
    int16_t computed = 100;
    computed -= colony_rebel_percent;
    colony_rebel_percent = computed;
  }
  goto adjust_rebel_defense;
set_full_colony_divisor:
  rebel_defense_divisor = 4;
adjust_rebel_defense:
  if (colony_rebel_percent == 0) goto check_display_owner_modifier;
  {
    int16_t computed = rebel_defense_divisor;
    ov16_combat_flags_c |= computed;
  }
  accumulator = colony_rebel_percent;
  accumulator *= attack_power;
  divisor_raw = 100;
  goto divide_adjusted_power;
check_other_defense_modifiers:
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner != comparison_value) goto check_display_owner_modifier;
  }
  if (/* @casm form=or */ check_tile_is_ocean(target_x, target_y) != 0) goto check_display_owner_modifier;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t difficulty_level = difficulty;
    accumulator = difficulty_level;
  }
  accumulator *= attack_power;
  divisor_raw = 20;
divide_adjusted_power:
  accumulator = accumulator / divisor_raw;
  attack_power += accumulator;
check_display_owner_modifier:
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner != comparison_value) goto check_preview_attack;
  }
  get_indian_nation_at_tile(target_x, target_y);
check_preview_attack:
  if (spend_moves == 0) {
    if (no_defender != 0) {
      ovl_07_thunk_1A06__far_191F_0A06();
    }
    accumulator = attack_power;
    accumulator <<= 3;
    {
      /* @casm loc=cx */ int16_t den = defense_power;
      /* @casm form=inc */ ++den;
      accumulator = accumulator / den;
    }
#ifndef __CASM__
    ov16_last_preview_score = accumulator;
#endif
    /* @casm pad=nop */ return;
  }
  /* @casm branch=near */
  if ((uint8_t)difficulty > 1) goto check_discoverer_difficulty;
  if (((((uint8_t *)&game_options)[0] & 1) == 0) || ((int16_t)colony_index < 0)) goto check_european_defender_difficulty;
  if (((int16_t)attacker_type < UNIT_TYPE_SHIP_MIN) || ((int16_t)attacker_type > UNIT_TYPE_SHIP_MAX)) goto check_discoverer_difficulty;
check_european_defender_difficulty:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN) || ((int16_t)turn >= 80) || ((int16_t)colony_index < 0)) goto check_defender_easy_penalty;
  if (difficulty != 0) {
    attack_power >>= 1;

  } else {
    {
      int16_t computed = attack_power;
      computed >>= 2;
      attack_power -= computed;
    }
  }
  if ((no_defender == 0) || (difficulty != 0)) goto check_defender_easy_penalty;
  attack_power = 0;
check_defender_easy_penalty:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_discoverer_difficulty;
  if ((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) goto halve_attack_power;
  if ((int16_t)turn >= 80) goto check_discoverer_difficulty;
halve_attack_power:
  attack_power >>= 1;
check_discoverer_difficulty:
  if ((difficulty != 0) || ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto check_colony_defense_bonus;
  attack_power <<= 1;
check_colony_defense_bonus:
  if ((int16_t)colony_index < 0) goto prepare_combat_roll;
  if (((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) || (ov16_owned_colonies[defender_owner] != 1)) goto check_colony_defender_owner;
  attack_power = 0;
check_colony_defender_owner:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto prepare_combat_roll;
  {
    int16_t pop;
    {
      /* @casm loc=bx */ int16_t c_off = colony_index * COLONY_STRIDE;
      pop = ov16_colony_pop_sbytes[c_off];
    }
    {
      /* @casm loc=bx */ int16_t n = defender_owner;
      /* @casm loc=cl */ uint8_t half_b = ov16_colony_pop_clamped[n];
      half_b >>= 1;
      {
        /* @casm loc=cx form=sub-zero */ int16_t half = half_b;
        if (half > pop) goto prepare_combat_roll;
      }
    }
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t d = (uint8_t)difficulty;
    /* @casm form=imm16 */ d -= 4;
    d = -d;
    d <<= 2;
    defense_power += d;
  }

  /* Roll combat and prepare the display and sound effects. */
prepare_combat_roll:
  {
    /* @casm loc=bx */ int16_t a_off = attacker * UNIT_STRIDE;
    {
      /* @casm loc=ax form=sub-zero */ uint16_t ox = ov16_unit_x_bytes[a_off];
      attacker_original_x = ox;
    }
    {
      /* @casm loc=ax form=reuse-zero */ uint16_t oy = ov16_unit_y_bytes[a_off];
      attacker_original_y = oy;
    }
  }
  assign_or_detach_unit(attacker);
  place_unit_at_own_coords(attacker);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_COMBAT_RNG_FAIR)
  {
    /* Best-of-3 fair combat RNG using existing stack local rebel_defense_divisor (0 extra stack bytes). */
    rebel_defense_divisor = 0;
    combat_roll = random_in_range(1, defense_power + attack_power);
    if (combat_roll <= attack_power) ++rebel_defense_divisor;
    combat_roll = random_in_range(1, defense_power + attack_power);
    if (combat_roll <= attack_power) ++rebel_defense_divisor;
    combat_roll = random_in_range(1, defense_power + attack_power);
    if (combat_roll <= attack_power) ++rebel_defense_divisor;
    if (rebel_defense_divisor < 2) goto defender_wins_roll;
  }
#else
  {
    int16_t roll = random_in_range(1, defense_power + attack_power);
    combat_roll = roll;
    if (roll > attack_power) goto defender_wins_roll;
  }
#endif
  accumulator = 1;
  /* @casm branch=short pad=nop */
  goto record_combat_winner;
defender_wins_roll:
  /* @casm form=sub-zero */ accumulator = 0;
record_combat_winner:
  attacker_won = accumulator;
  if (((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) || ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN) || (attacker_type != COMBAT_UNIT_BRAVE) || (defender_type != COMBAT_UNIT_LAND_ARTILLERY)) goto check_combat_redraw;
  attacker_won = 0;
  unit_removed = 1;
check_combat_redraw:
  /* @casm branch=near */
  if (redraw == 0) goto check_naval_evasion;
  skip_combat_sound = 0;
  if (((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) || ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_animation_options;
  {
    int16_t sound_flags = attacker_type;
    sound_flags += 0x3b;
    decode_sound_flags(sound_flags);
  }
  skip_combat_sound = get_flag_bit_540A(13);
  dispatch_flag_action(13);
check_animation_options:
  if ((((uint8_t *)&game_options)[1] & 2) == 0) goto choose_combat_sound;
  if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto check_defender_animation;
  if (Player[attacker_owner].control == PLAYER_CONTROL_HUMAN) goto draw_combat_tiles;
check_defender_animation:
  if ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) goto check_debug_animation;
  if (Player[defender_owner].control == PLAYER_CONTROL_HUMAN) goto draw_combat_tiles;
check_debug_animation:
  if (ov16_debug_reveal == 0) goto choose_combat_sound;
draw_combat_tiles:
  call_draw_self_rect(target_x, target_y);
  ovl_17_thunk_2704__far_1A1F_0704(attacker, defender, attacker_original_x, attacker_original_y, target_x, target_y, attacker_owner, defender_owner, ov16_ds_1b06_word, ov16_ds_1b04_word, attack_power, defense_power, combat_roll);
  skip_combat_sound = 0;
choose_combat_sound:
  if (skip_combat_sound != 0) goto prepare_combat_animation;
  if ((attacker_is_ship != 0) || (attacker_type == COMBAT_UNIT_LAND_ARTILLERY)) goto ship_or_artillery_sound;
  if (defender_type != COMBAT_UNIT_LAND_ARTILLERY) goto check_attacker_sound_type;
ship_or_artillery_sound:
  accumulator = 66;
  goto play_combat_sound;
check_attacker_sound_type:
  if ((attacker_type == UNIT_TYPE_DRAGOON) || (attacker_type == 5) || (attacker_type == 8)) goto dragoon_sound;
  if (attacker_type != 7) goto choose_attack_strength_sound;
dragoon_sound:
  accumulator = 76;
  /* @casm branch=short pad=nop */
  goto play_combat_sound;
choose_attack_strength_sound:
  if ((/* @casm form=shift-add */ UnitTypeProps[attacker_type].combat_attack_base) > 0x1) goto strong_attack_sound;
  if ((/* @casm form=shift-add */ UnitTypeProps[defender_type].combat_attack_base) <= 0x1) goto default_attack_sound;
strong_attack_sound:
  accumulator = 65;
  /* @casm branch=short pad=nop */
  goto play_combat_sound;
default_attack_sound:
  accumulator = 64;
play_combat_sound:
  decode_sound_flags(accumulator);
prepare_combat_animation:
  animation_flags = 192;
  if (/* @casm form=or */ get_tribe_at_tile(target_x, target_y) < 0) goto mark_attacker_win_animation;
  if (attacker_won == 0) goto check_animation_owner;
mark_attacker_win_animation:
  animation_flags |= 0x10;
check_animation_owner:
  {
    uint8_t owner_value = Unit[attacker].owner;
    owner_value &= NATION_INDEX_MASK;
    if (owner_value == view_nation) goto show_movement_animation;
    animation_flags |= 0x20;
  }
show_movement_animation:
  animate_unit_movement(attacker, animation_flags, defender, attacker_original_x, attacker_original_y, target_x, target_y);
check_naval_evasion:
  /* @casm branch=near */
  if (attacker_is_ship == 0) goto remove_synthetic_defender;
  /* @casm branch=near */
  if (defender_is_ship == 0) goto remove_synthetic_defender;
  {
    /* @casm loc=bx */ int16_t a_rec = attacker_type;
    /* @casm loc=si */ int16_t d_rec;
    int16_t a_rec_di;
    /* @casm form=shift-add */ a_rec *= UNIT_TYPE_PROPS_STRIDE;
    {
      uint8_t a_cap = ov16_unit_attack_bytes[a_rec];
      d_rec = defender_type;
      /* @casm form=shift-add anchor=here */ d_rec *= UNIT_TYPE_PROPS_STRIDE;
      if (ov16_unit_attack_bytes[d_rec] < a_cap) goto compare_ship_mobility;
    }
    /* @casm branch=near */
    goto remove_synthetic_defender;
compare_ship_mobility:
    a_rec_di = a_rec;
    attacker_overlay_value = (/* @casm stage=after-push */ ovl_15_thunk_2626__far_1A1F_0626(attacker));
    {
      int16_t def_val = ovl_15_thunk_2626__far_1A1F_0626(defender);
      defender_overlay_value = def_val;
      def_val += attacker_overlay_value;
      if (random_in_range(1, def_val) <= defender_overlay_value) goto return_evading_ship;
    }
    /* @casm branch=near */
    goto remove_synthetic_defender;
return_evading_ship:
    move_and_continue_unit(attacker, attacker_original_x, attacker_original_y);
    /* @casm branch=near */
    if (redraw == 0) goto finish_attack;
    set_active_unit_inner_18BAA(attacker_original_x, attacker_original_y, 1, 1, 1);
    report_tile_owner_value(0, get_type_value_b_cached(defender_owner));
    (/* @casm order=rtl */ report_tile_owner_value(1, (((struct Ov16ScaledUnitTypeRow *)casm_ds_u8_ptr((uint16_t)(d_rec))))->name_resource_index));
    report_tile_owner_value(2, get_type_value_b_cached(attacker_owner));
    (/* @casm order=rtl */ report_tile_owner_value(3, (((struct Ov16ScaledUnitTypeRow *)casm_ds_u8_ptr((uint16_t)(a_rec_di))))->name_resource_index));
  }
  (/* @casm form=shared-call anchor=here order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_evasive), 0));
  return;
remove_synthetic_defender:
  if (no_defender != 0) {
    ovl_07_thunk_1A06__far_191F_0A06();
  }
  /* @casm branch=near */
  if (attacker_won == 0) goto resolve_attacker_loss;
  relink_unit_to_chain_head(attacker);
  if (((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) || ((int16_t)colony_index < 0)) goto check_defender_removal;
  if ((int8_t)current_colony->population > 1) goto set_victory_notification;
  if (no_defender != 0) goto check_defender_removal;
set_victory_notification:
  raid_victory_flag = 1;
  Unit[attacker].flags |= 0x10;
check_defender_removal:
  if ((no_defender == 0) || ((int16_t)colony_index < 0) || ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT)) goto resolve_regular_defender;
  outcome_code = 1;
resolve_regular_defender:
  /* @casm branch=near */
  if (no_defender != 0) goto resolve_settlement_defeat;
  if (redraw == 0) goto choose_defeated_chain;
  if (attacker_is_ship != 0) goto native_defeat_sound;
  if (attacker_type != COMBAT_UNIT_LAND_ARTILLERY) goto check_settlement_sound;
native_defeat_sound:
  accumulator = 67;
  goto play_victory_sound_effect;
check_settlement_sound:
  if ((int16_t)tribe_index < 0) goto default_victory_sound;
  accumulator = 73;
  goto play_victory_sound_effect;
default_victory_sound:
  accumulator = 64;
play_victory_sound_effect:
  decode_sound_flags(accumulator);
choose_defeated_chain:
  {
    /* @casm loc=bx */ int16_t a_rec = attacker_type;
    int16_t a_type = a_rec;
    a_rec <<= 1;
    a_rec += a_type;
    a_rec <<= 1;
    a_rec += a_type;
    a_rec <<= 1;
    if (ov16_unit_attack_bytes[a_rec] == 0) goto resolve_defender_chain;
    if (/* @casm form=imm16 */ a_type < 13) goto check_defeated_ship;
    if (/* @casm form=imm16 */ a_type <= 18) goto resolve_defender_chain;
  }
check_defeated_ship:
  if ((int16_t)defender_type < UNIT_TYPE_SHIP_MIN) goto resolve_single_defender;
  if ((int16_t)defender_type <= UNIT_TYPE_SHIP_MAX) goto resolve_defender_chain;
resolve_single_defender:
  (/* @casm form=shared-call anchor=here */ ov16_resolve_defeated_unit_veneer(defender, attacker, redraw, target_x, target_y));
  /* @casm branch=near pad=nop */
  goto reacquire_attacker;
resolve_defender_chain:
  (/* @casm form=shared-call */ ov16_resolve_unit_chain_veneer(defender, attacker, redraw, target_x, target_y));
  /* @casm branch=near */
  goto reacquire_attacker;
resolve_settlement_defeat:
  /* @casm branch=near */
  if ((int16_t)colony_index < 0) goto resolve_native_settlement;
  if ((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) {
    accumulator = 1;

  } else {
    /* @casm form=sub-zero */ accumulator = 0;
  }
  european_colony_assault = accumulator;
  if ((int8_t)current_colony->population > 1) goto check_remaining_colonists;
  if (/* @casm form=or */ accumulator == 0) goto find_units_after_settlement_fall;
check_remaining_colonists:
  if (/* @casm form=or */ accumulator == 0) {
    copy_tile_assignments_forward(colonist_slot);
  }
  /* @casm branch=near */
  if (redraw == 0) goto reacquire_attacker;
  if (outcome_code == 0) goto default_settlement_sound;
  accumulator = 75;
  /* @casm branch=short pad=nop */
  goto play_settlement_sound;
default_settlement_sound:
  accumulator = 74;
play_settlement_sound:
  decode_sound_flags(accumulator);
  /* @casm branch=near pad=nop */
  goto reacquire_attacker;
find_units_after_settlement_fall:
  {
    int16_t computed_value = find_or_report_unit_at_tile(target_x, target_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto redraw_settlement;
    ov16_resolve_unit_chain_veneer(computed_value, attacker, redraw, target_x, target_y);
  }
redraw_settlement:
  if (redraw != 0) {
    decode_sound_flags(74);
  }
  if ((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) goto report_colony_defeat;
  accumulator = attacker_owner;
  /* @casm form=imm16 */ accumulator -= 4;
  colony_set_current(accumulator);
  if (current_colony->stock[8] != 0) {
    {
      /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
      /* @casm form=inc */ ++row[8];
    }
  }
  if (current_colony->stock[15] == 0) goto report_colony_defeat;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=inc */ ++row[7];
  }
report_colony_defeat:
  {
    int16_t loaded_value = dos_ds_load16(0x8542);
    /* @casm form=inc */ ++loaded_value;
    /* @casm form=inc */ ++loaded_value;
    ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), loaded_value));
    ovl_03_thunk_1254__far_191F_0254(colony_index);
    settlement_destroyed = 1;
    /* @casm branch=near pad=nop */
    goto reacquire_attacker;
  }
resolve_native_settlement:
  {
    /* @casm loc=bx */ struct Tribe *selected_tribe = current_tribe;
    {
      uint16_t state_bit = /* @casm form=imm16 */ ((uint16_t)selected_tribe->state & 4);
      village_is_capital = state_bit;
    }
    if (selected_tribe->population <= 1) goto check_village_attacker;
    /* @casm form=dec */ --selected_tribe->population;
  }
  if (redraw == 0) goto reacquire_attacker;
  accumulator = 72;
  /* @casm branch=near pad=nop */
  goto play_settlement_sound;
check_village_attacker:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto remove_native_settlement;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    row[3] |= 64;
  }
remove_native_settlement:
  ovl_12_thunk_1248__far_191F_0248(target_unit);
  settlement_destroyed = 1;
  if (redraw != 0) {
    decode_sound_flags(74);
  }
  accumulator = /* @casm form=imm16 */ ((uint16_t)(uint8_t)mission_info & NATION_INDEX_MASK);
  if (accumulator != attacker_owner) goto reacquire_attacker;
  accumulator = create_unit(3, accumulator, target_x, target_y);
  scanned_unit = accumulator;
  if (/* @casm form=or */ accumulator < 0) goto reacquire_attacker;
  if (((uint8_t)mission_info & 0x10) == 0) goto reacquire_attacker;
  {
    /* @casm loc=bx */ int16_t u_off = accumulator * UNIT_STRIDE;
    ov16_unit_profession_bytes[u_off] = 24;
  }
reacquire_attacker:
  /* RESIDUAL R1: original pushes defense_power/attack_power before both nested register calls. */
  {
    int16_t off_map = -2;
    (/* @casm order=rtl */ ov16_maybe_promote_unit_veneer((attacker = get_unit_list_head((attacker = find_or_report_unit_at_tile(off_map, off_map)))), attack_power, defense_power));
  }
  if (((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) || ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (no_defender != 0) || (raid_victory_flag != 0)) goto relink_victorious_attacker;
  if (defender_type == UNIT_TYPE_DRAGOON) goto check_native_mounted_type;
  if (defender_type != 5) goto check_defeated_soldier;
check_native_mounted_type:
  if (attacker_type == COMBAT_UNIT_BRAVE) goto record_horses_captured;
  if (attacker_type != COMBAT_UNIT_ARMED_BRAVE) goto check_defeated_soldier;
record_horses_captured:
  native_took_horses = 1;
  {
    /* @casm loc=bx */ int16_t a_off = attacker * UNIT_STRIDE;
    ov16_unit_type_bytes[a_off] += 2;
  }
  update_unit_field_02(attacker);
  {
    /* @casm loc=bx */ int16_t n_off = attacker_owner * NATIVE_NATION_STRIDE;
    /* @casm form=inc */ ++ov16_native_horses_bytes[n_off];
  }
  /* @casm branch=short pad=nop */
  goto relink_victorious_attacker;
check_defeated_soldier:
  if (defender_type != UNIT_TYPE_SOLDIER) goto relink_victorious_attacker;
  if (attacker_type == COMBAT_UNIT_MOUNTED_BRAVE) goto record_muskets_captured;
  if (attacker_type != COMBAT_UNIT_BRAVE) goto relink_victorious_attacker;
record_muskets_captured:
  native_took_muskets = 1;
  {
    /* @casm loc=bx */ int16_t a_off = attacker * UNIT_STRIDE;
    /* @casm form=inc */ ++ov16_unit_type_bytes[a_off];
  }
relink_victorious_attacker:
  relink_unit_to_chain_head(attacker);
resolve_attacker_loss:
  if (attacker_won == 0) goto check_loser_removal;
  /* @casm branch=near */
  if (raid_victory_flag == 0) goto retreat_attacker;
check_loser_removal:
  if (attacker_won == 0) {
    ov16_maybe_promote_unit_veneer(defender, defense_power, attack_power);
  }
  if (attacker_won == 0) {
    ov16_resolve_unit_chain_veneer(attacker, defender, redraw, attacker_original_x, attacker_original_y);

  } else {
    remove_all_units_in_chain(attacker);
  }
  {
    int16_t v = -2;
    int16_t dy = v;
    v = find_unit_at_tile(v, dy);
    scanned_unit = v;
    if (/* @casm form=or */ v < 0) goto finish_attacker_movement;
  }
  move_and_continue_unit(attacker, attacker_original_x, attacker_original_y);
finish_attacker_movement:
  if ((attacker_won == 0) || (redraw == 0)) goto prepare_result_redraw;
  if (attacker_is_ship == 0) goto retreat_sound;
  accumulator = 68;
  /* @casm branch=short pad=nop */
  goto play_retreat_sound;
retreat_sound:
  accumulator = 69;
play_retreat_sound:
  decode_sound_flags(accumulator);
  goto prepare_result_redraw;
retreat_attacker:
  move_and_continue_unit(attacker, attacker_original_x, attacker_original_y);
prepare_result_redraw:
  /* @casm branch=near */
  if (redraw == 0) goto report_combat_owners;
  accumulator = target_y;
  if (accumulator > attacker_original_y) {
    accumulator = attacker_original_y;
  }
  rect_y = accumulator;
  {
    /* @casm loc=cx */ int16_t rx = target_x;
    if (rx > attacker_original_x) {
      rx = attacker_original_x;
    }
    rect_x = rx;
    rx -= target_x;
    rx = -rx;
    /* @casm form=inc */ ++rx;
    /* @casm form=inc */ ++rx;
    rect_w = rx;
  }
  accumulator -= target_y;
  accumulator = -accumulator;
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  rect_h = accumulator;
  if ((raid_victory_flag != 0) || (attacker_won == 0)) goto check_losing_attacker_redraw;
  set_active_unit_inner_18BAA(attacker_original_x, attacker_original_y, 1, 1, 1);
check_losing_attacker_redraw:
  if (attacker_won == 0) {
    set_active_unit_inner_18BAA(target_x, target_y, 1, 1, 1);
  }
  if (settlement_destroyed != 0) {
    set_related_1900C(0);
  }
  set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
  copy_screen_to_vga(8);
report_combat_owners:
  report_tile_owner_value(0, get_type_value_a_cached(attacker_owner));
  report_tile_owner_value(1, get_type_value_b_cached(defender_owner));
  {
    int16_t computed_value = find_nearest_colony(target_x, target_y, -1, -1);
    nearest_colony = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto report_defender_title;
  }
  if (settlement_destroyed != 0) goto check_european_loss_message;
  {
    int16_t loaded_value = dos_ds_load16(0x8542);
    /* @casm form=inc */ ++loaded_value;
    /* @casm form=inc */ ++loaded_value;
    ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), loaded_value));
  }
  /* @casm branch=short pad=nop */
  goto check_european_loss_message;
report_defender_title:
  report_tile_owner_value(3, ov16_ds_2ddc_word);
check_european_loss_message:
  /* @casm branch=near */
  if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto check_european_colony_capture;
  /* @casm branch=near */
  if ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) goto check_european_colony_capture;
  /* @casm branch=near */
  if (Player[defender_owner].control != PLAYER_CONTROL_HUMAN) goto check_european_colony_capture;
  /* @casm branch=near */
  if (settlement_destroyed != 0) goto check_european_colony_capture;
  /* @casm branch=near */
  if (outcome_code != 0) goto check_european_colony_capture;
  if (no_defender == 0) goto report_defender_type;
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(2, get_unit_table_a(colonist_prof)));
  /* @casm branch=short pad=nop */
  goto announce_european_result;
report_defender_type:
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(2, (/* @casm form=shift-add */ Ov16UnitNameResource[defender_type]).name_resource_index));
announce_european_result:
  if (attacker_won == 0) goto announce_european_loss;
  report_tile_owner_value(4, ov16_ds_2e4c_word);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_europewin), 1));
  goto check_european_colony_capture;
announce_european_loss:
  if ((int16_t)defender_type >= 7) goto report_naval_loss_title;
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(4, ov16_ds_2e4c_word));
  /* @casm branch=short pad=nop */
  goto play_loss_music;
report_naval_loss_title:
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(4, ov16_ds_2e4e_word));
play_loss_music:
  set_music_track_with_notify(4);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_europelose), 1));

  /* European colony capture and naval occupation. */
check_european_colony_capture:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT)) goto clear_european_combat;
  european_combat = 1;
  /* @casm branch=short pad=nop */
  goto check_european_combat;
clear_european_combat:
  european_combat = 0;
check_european_combat:
  /* @casm branch=near */
  if (european_combat == 0) goto check_native_raid;
  if ((outcome_code == 0) || (settlement_destroyed != 0)) goto clear_colony_capture;
  colony_captured = 1;
  goto check_ship_victory;
clear_colony_capture:
  colony_captured = 0;
check_ship_victory:
  if ((attacker_is_ship == 0) || (defender_is_ship == 0) || (attacker_won == 0)) goto clear_ship_victory;
  ship_won = 1;
  /* @casm branch=short pad=nop */
  goto announce_destroyed_settlement;
clear_ship_victory:
  ship_won = 0;
announce_destroyed_settlement:
  /* @casm branch=near */
  if (settlement_destroyed == 0) goto check_advance_after_victory;
  report_tile_owner_value(0, get_type_value_a_cached(attacker_owner));
  report_tile_owner_value(1, get_type_value_a_cached(defender_owner));
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_human_attacker_burn_message;
  set_music_track_with_notify(1);
  dispatch_flag_action(11);
  (/* @casm form=shared-call pad=nop order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_burned), 1));
  goto check_advance_after_victory;
check_human_attacker_burn_message:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto announce_ai_colony_burn;
  set_music_track_with_notify(4);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_burned2), 1));
  goto check_advance_after_victory;
announce_ai_colony_burn:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_burned3), 2));
check_advance_after_victory:
  if (colony_captured != 0) goto advance_victorious_attacker;
  /* @casm branch=near */
  if (ship_won == 0) goto check_capture_notification;
advance_victorious_attacker:
  assign_or_detach_unit(attacker);
  relink_unit_to_chain_head(attacker);
  (/* @casm order=rtl */ ov16_resolve_unit_chain_veneer((scanned_unit = find_or_report_unit_at_tile(target_x, target_y)), attacker, redraw, target_x, target_y));
  {
    int16_t v = -2;
    int16_t dy = v;
    v = find_unit_at_tile(v, dy);
    attacker = v;
    attacker = get_unit_list_head(v);
  }
  if (redraw == 0) goto move_into_target;
  if ((((uint8_t *)&game_options)[0] & 1) != 0) {
    set_music_track_with_notify(3);
  }
  animation_flags = 192;
  {
    uint8_t owner_value = Unit[attacker].owner;
    owner_value &= NATION_INDEX_MASK;
    if (owner_value == view_nation) goto animate_victory_move;
  }
  animation_flags = 224;
animate_victory_move:
  animate_unit_movement(attacker, animation_flags, -1, attacker_original_x, attacker_original_y, target_x, target_y);
move_into_target:
  move_and_continue_unit(attacker, target_x, target_y);
  set_tile_visitor_nibble(target_x, target_y, attacker_owner);
  /* @casm branch=near */
  if (colony_captured == 0) goto redraw_victory_region;
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto check_defender_capture_music;
  (/* @casm form=shared-call pad=nop order=rtl */ set_music_track_with_notify(4));
  goto check_capture_hints;
check_defender_capture_music:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_capture_hints;
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(1));
check_capture_hints:
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto transfer_colony_ownership;
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner != comparison_value) goto check_capture_hint_owner;
  }
  ((uint8_t *)&game_options)[0] |= 64;
check_capture_hint_owner:
  {
    int16_t comparison_value = display_lookup_primary_index;
    if (attacker_owner != comparison_value) goto transfer_colony_ownership;
  }
  if ((ov16_hint_flags & 1) != 0) goto transfer_colony_ownership;
  ov16_hint_flags |= 1;
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_howtowin), 1);
transfer_colony_ownership:
  {
    /* @casm loc=si */ struct Colony *captured;
    {
      /* @casm loc=bx */ struct Colony *old_colony = current_colony;
      /* @casm loc=bl */ uint8_t nation_b = old_colony->nation;
      /* @casm loc=bx form=sub-zero */ uint16_t nation = nation_b;
      /* @casm form=dec */ --ov16_owned_colonies[nation];
      captured = current_colony;
      {
        uint8_t pop = (uint8_t)captured->population;
        ov16_colony_pop_clamped[nation] -= pop;
        {
          /* @casm loc=cl */ uint8_t new_nation = (uint8_t)attacker_owner;
          captured->nation = new_nation;
          {
            /* @casm loc=bx form=reuse-zero */ uint16_t new_index = new_nation;
            /* @casm form=inc */ ++ov16_owned_colonies[new_index];
            ov16_colony_pop_clamped[new_index] += pop;
          }
        }
      }
    }
    captured->rebel_dividend = (/* @casm order=rtl */ crt_signed_long_divide((int32_t)(captured->rebel_dividend << 1), 3L));
  }
  direction = 0;
update_neighbor_visitor:
  {
    /* @casm loc=bx */ int16_t dir = direction;
    if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_has_tribe(
      (neighbor_x = (int16_t)x_offsets[dir] + target_x),
      (neighbor_y = (int16_t)y_offsets[dir] + target_y))) >= 0) goto next_visitor_direction;
  }
  set_tile_visitor_nibble(neighbor_x, neighbor_y, attacker_owner);
next_visitor_direction:
  /* @casm form=inc */ ++direction;
  if ((int16_t)direction < DIR_COUNT) goto update_neighbor_visitor;
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto redraw_victory_region;
  {
    int16_t comparison_value = display_lookup_secondary_index;
    if (attacker_owner != comparison_value) goto redraw_victory_region;
  }
  direction = 0;
  goto check_assignment_direction;
next_assignment_direction:
  /* @casm form=inc */ ++direction;
check_assignment_direction:
  if ((int16_t)direction >= DIR_COUNT) goto redraw_victory_region;
  {
    /* @casm loc=dx init=uninit */ int16_t ny;
    /* @casm loc=ax init=uninit */ int16_t v;
    {
      /* @casm loc=bx */ int16_t dir = direction;
      v = (int16_t)y_offsets[dir] + target_y;
      neighbor_y = v;
      ny = v;
      v = (int16_t)x_offsets[dir] + target_x;
      neighbor_x = v;
    }
    v = find_unit_at_tile(v, ny);
    scanned_unit = v;
    if (/* @casm form=or */ v < 0) goto next_assignment_direction;
    {
      /* @casm loc=bx */ int16_t u_off = v * UNIT_STRIDE;
      if ((uint8_t)(ov16_unit_owner_bytes[u_off] & NATION_INDEX_MASK) != (uint8_t)attacker_owner) goto next_assignment_direction;
    }
  }
update_nearby_unit_chain:
  if ((int16_t)scanned_unit <= 0) goto next_assignment_direction;
  {
    uint8_t v = ov16_current_colony_idx_low;
    /* @casm loc=bx */ int16_t u_off = scanned_unit * UNIT_STRIDE;
    ov16_unit_colony_bytes[u_off] = v;
  }
  scanned_unit = get_unit_next_link(scanned_unit);
  goto update_nearby_unit_chain;
redraw_victory_region:
  if (redraw == 0) goto check_capture_notification;
  set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 1);
check_capture_notification:
  /* @casm branch=near */
  if (colony_captured == 0) goto check_native_raid;
  /* @casm branch=near */
  if (redraw == 0) goto check_native_raid;
  report_tile_owner_value(0, get_type_value_a_cached(attacker_owner));
  {
    int16_t loaded_value = dos_ds_load16(0x8542);
    /* @casm form=inc */ ++loaded_value;
    /* @casm form=inc */ ++loaded_value;
    ovl_23_thunk_0416(2, dos_make_far_ptr(dos_get_ds(), loaded_value));
  }
  total_defender_population = (int8_t)current_colony->population;
  scan_index = 0;
  goto check_population_scan;
count_defender_population:
  {
    uint8_t owner = (uint8_t)defender_owner;
    /* @casm loc=bx */ int16_t c_off = scan_index * COLONY_STRIDE;
    if (/* @casm form=dir-rm */ ov16_colony_nation_bytes[c_off] != owner) goto next_population_colony;
    owner = (uint8_t)ov16_colony_pop_sbytes[c_off];
    total_defender_population += (int8_t)owner;
  }
next_population_colony:
  /* @casm form=inc */ ++scan_index;
check_population_scan:
  {
    int16_t comparison_value = colony_count;
    if (scan_index < comparison_value) goto count_defender_population;
  }
  accumulator = total_defender_population;
  if (/* @casm form=imm16 */ accumulator < 1) {
    accumulator = 1;
  }
  total_defender_population = accumulator;
  if ((((uint8_t *)&game_options)[0] & 1) == 0) {
    {
      int32_t taken = (/* @casm order=rtl */ crt_signed_long_divide(
        (/* @casm order=rtl */ crt_lmul_long((/* @casm form=cache-index */ Nation[defender_owner]).gold, (int32_t)current_colony->population)),
        (int32_t)accumulator));
      plunder = taken;
      (/* @casm loc=si */ Nation[defender_owner]).gold -= taken;
    }
    {
      int32_t moved = plunder;
      Nation[attacker_owner].gold += moved;
      report_tile_coordinate(0, moved);
    }
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero_value = 0;
    ov16_nation_peace_timer[attacker_owner] = zero_value;
    ov16_nation_peace_timer[defender_owner] = zero_value;
  }
  {
    /* @casm loc=si */ int16_t n_off = attacker_owner * NATION_STRIDE;
    /* @casm loc=bx */ int16_t other = defender_owner;
    if ((ov16_nation_diplomacy_bytes[n_off + other] & 2) == 0) goto update_capture_diplomacy;
    ov16_nation_diplomacy_bytes[n_off + other] &= 0xfd;
    /* @casm branch=short pad=nop */
    goto check_capture_defender_message;
update_capture_diplomacy:
    n_off = other * NATION_STRIDE;
    other = attacker_owner;
    ov16_nation_diplomacy_bytes[n_off + other] |= 2;
  }
check_capture_defender_message:
  if ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) goto check_capture_attacker_message;
  if (Player[defender_owner].control == PLAYER_CONTROL_HUMAN) goto choose_capture_message;
check_capture_attacker_message:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto announce_ai_capture;
choose_capture_message:
  if ((((uint8_t *)&game_options)[0] & 1) == 0) goto announce_colony_capture;
  (/* @casm form=shared-call pad=nop order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_captured3), 1));
  goto check_expeditionary_force;
announce_colony_capture:
  (/* @casm form=shared-call pad=nop order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_captured), 1));
  goto check_expeditionary_force;
announce_ai_capture:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_captured2), 2));
check_expeditionary_force:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto check_native_raid;
  turn_overlay_expeditionary_force(colony_index);

  /* Native attack aftermath and diplomatic credit. */
check_native_raid:
  /* @casm branch=near */
  if ((int16_t)attacker_owner < EUROPEAN_NATION_COUNT) goto check_european_victory_over_natives;
  /* @casm branch=near */
  if ((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) goto check_european_victory_over_natives;
  accumulator = attacker_owner;
  /* @casm form=imm16 */ accumulator -= 4;
  colony_set_current(accumulator);
  if (((int16_t)nearest_colony < 0) || (nearest_colony_distance != 0) || (attacker_won != 0)) goto reset_native_credit;
  ov16_resolve_colony_raid_veneer(attacker_owner, nearest_colony, attacker_colony, unit_removed, attacker_type);
  /* @casm branch=near pad=nop */
  goto check_european_victory_over_natives;
reset_native_credit:
  /* @casm form=sub-zero */ accumulator = 0;
  relation_delta = accumulator;
  {
    /* @casm loc=bx */ int16_t idx = attacker_colony;
    /* @casm form=shift-add anchor=here */ idx *= 9;
    idx += defender_owner;
    ov16_tribe_credit_words[idx] = accumulator;
  }
  if (/* @casm form=dir-rm */ no_defender != accumulator) goto report_raid_colonist;
  /* @casm branch=near */
  goto check_raid_defender_type;
report_raid_colonist:
  report_tile_owner_value(2, get_unit_table_a(colonist_prof));
  if (settlement_destroyed == 0) goto check_raid_victory_message;
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_human_raid_burn;
  decode_sound_flags(83);
  request_music_track(50);
  dispatch_flag_action(11);
check_human_raid_burn:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto announce_ai_raid_burn;
  (/* @casm form=shared-call pad=nop order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianburncolony), 1));
  goto set_burn_credit;
announce_ai_raid_burn:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianburncolony2), 3));
set_burn_credit:
  relation_delta = -50;
  /* @casm branch=near */
  goto apply_raid_credit;
check_raid_victory_message:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto generic_raid_message;
  request_music_track(50);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianwincolony), 1));
  goto raid_message_done;
generic_raid_message:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianwincolony2), 3));
raid_message_done:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto clear_raid_difficulty;
  difficulty_adjustment = (uint16_t)(uint8_t)difficulty;
  /* @casm branch=short pad=nop */
  goto scale_raid_credit;
clear_raid_difficulty:
  difficulty_adjustment = 0;
scale_raid_credit:
  accumulator = difficulty_adjustment;
  /* @casm form=imm16 */ accumulator -= 10;
set_raid_credit:
  relation_delta = accumulator;
  /* @casm branch=near */
  goto apply_raid_credit;
check_raid_defender_type:
  /* @casm form=dir-rm */ if (no_defender == accumulator) goto report_raid_defender_type;
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(2, get_unit_table_a(colonist_prof)));
  goto check_native_unit_victory;
report_raid_defender_type:
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(2, (/* @casm form=shift-add */ Ov16UnitNameResource[defender_type]).name_resource_index));
check_native_unit_victory:
  /* @casm branch=near */
  if (attacker_won == 0) goto report_native_defeat;
  crt_strcpy(combat_message, ov16_key_indianwin0);
  if (native_took_muskets != 0) {
    combat_message[9] = '1';
  }
  if (native_took_horses != 0) {
    combat_message[9] = '2';
  }
  if (native_took_muskets != 0) goto report_native_winner;
  if (native_took_horses == 0) goto check_native_victory_music;
report_native_winner:
  report_tile_owner_value(4, get_type_value_b_cached(attacker_owner));
check_native_victory_music:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto check_native_credit_difficulty;
  request_music_track(50);
  advance_turn_inner_18842(combat_message, 1);
check_native_credit_difficulty:
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto clear_victory_difficulty;
  {
    uint8_t half_difficulty = difficulty;
    half_difficulty >>= 1;
    difficulty_adjustment = (uint16_t)half_difficulty;
  }
  /* @casm branch=short pad=nop */
  goto scale_victory_credit;
clear_victory_difficulty:
  difficulty_adjustment = 0;
scale_victory_credit:
  accumulator = difficulty_adjustment;
  /* @casm form=imm16 */ accumulator -= 5;
  /* @casm branch=near */
  goto set_raid_credit;
report_native_defeat:
  if ((int16_t)defender_type < 7) {
    (/* @casm form=shared-call pad=nop order=rtl */ report_tile_owner_value(4, ov16_ds_2e4c_word));
  } else {
    (/* @casm form=shared-call order=rtl */ report_tile_owner_value(4, ov16_ds_2e4e_word));
  }
  if (((int16_t)defender_owner >= EUROPEAN_NATION_COUNT) || (Player[defender_owner].control != PLAYER_CONTROL_HUMAN)) goto apply_raid_credit;
  set_music_track_with_notify(4);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianlose), 1);
apply_raid_credit:
  if ((relation_delta == 0) || (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, defender_owner) & 2) != 0)) goto check_european_victory_over_natives;
  trade_overlay_apply_credit(current_colony_id, defender_owner, relation_delta, 0);

  /* Mission converts and village treasure. */
check_european_victory_over_natives:
  /* @casm branch=near */
  if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto finish_attack;
  /* @casm branch=near */
  if ((int16_t)defender_owner < EUROPEAN_NATION_COUNT) goto finish_attack;
  /* @casm branch=near */
  if (attacker_won == 0) goto finish_attack;
  /* @casm branch=near */
  if (no_defender == 0) goto check_village_loot;
  /* @casm branch=near */
  if ((int16_t)mission_info < 0) goto check_village_loot;
  accumulator = /* @casm form=imm16 */ ((uint16_t)(uint8_t)mission_info & NATION_INDEX_MASK);
  if (accumulator == attacker_owner) goto compute_convert_chance;
  /* @casm branch=near */
  goto check_village_loot;
compute_convert_chance:
  loot_threshold = 4;
  if (((uint8_t)mission_info & 0x10) != 0) {
    loot_threshold = 8;
  }
  if (/* @casm form=imm16 */ accumulator == 2) {
    loot_threshold += 4;
  }
  if (/* @casm form=or */ get_nation_bit_flag(accumulator, 23) != 0) {
    loot_threshold += 4;
  }
  if (/* @casm form=or */ get_nation_bit_flag(attacker_owner, 24) != 0) {
    loot_threshold -= 4;
  }
  {
    int16_t roll = random_in_range(0, 12);
    if (roll >= loot_threshold) goto no_convert;
  }
  accumulator = 1;
  /* @casm branch=short pad=nop */
  goto record_convert_result;
no_convert:
  /* @casm form=sub-zero */ accumulator = 0;
record_convert_result:
  converted_slaves = accumulator;
  if (/* @casm form=or */ accumulator != 0) goto notify_convert;
  /* @casm branch=near */
  goto check_village_loot;
notify_convert:
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto create_convert;
  report_tile_owner_value(0, get_type_value_a_cached(defender_owner));
  report_tile_owner_value(1, get_type_value_b_cached(attacker_owner));
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_indianslaves), 1);
create_convert:
  {
    int16_t computed_value = create_unit(0, attacker_owner, attacker_original_x, attacker_original_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto check_village_loot;
    /* @casm loc=bx */ int16_t u_off = computed_value * UNIT_STRIDE;
    ov16_unit_profession_bytes[u_off] = 27;
  }
  if ((redraw == 0) || (settlement_destroyed != 0)) goto check_village_loot;
  set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
  copy_screen_to_vga(8);
check_village_loot:
  /* @casm branch=near */
  if (settlement_destroyed == 0) goto check_capital_defeat;
  if (((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) || (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN)) goto credit_village_burn;
  set_music_track_with_notify(4);
credit_village_burn:
  {
    /* @casm loc=bx */ int16_t n_off = attacker_owner * NATION_STRIDE;
    /* @casm form=inc */ ++ov16_nation_villages_burned_bytes[n_off];
  }
  accumulator = defender_owner;
  /* @casm form=imm16 */ accumulator -= 4;
  colony_set_current(accumulator);
  has_cortes = get_nation_bit_flag(attacker_owner, 10);
  if (attacker_owner != NATION_SPANISH) goto not_spanish;
  accumulator = 1;
  /* @casm branch=short pad=nop */
  goto record_spanish_bonus;
not_spanish:
  /* @casm form=sub-zero */ accumulator = 0;
record_spanish_bonus:
  is_spanish = accumulator;
  loot_roll = 0;
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=sub-zero */ accumulator = row[2];
  }
  if (/* @casm form=or */ accumulator == 0) goto roll_low_tech_loot;
  /* @casm form=dec */ --accumulator;
  if (accumulator == 0) goto roll_middle_tech_loot;
  /* @casm form=dec */ --accumulator;
  if (accumulator != 0) goto dispatch_native_tech_level;
  /* @casm branch=near */
  goto apply_middle_tech_capital_bonus;
dispatch_native_tech_level:
  /* @casm form=dec */ --accumulator;
  if (accumulator != 0) goto finish_low_tech_loot;
  /* @casm branch=near */
  goto roll_highest_tech_gold;
finish_low_tech_loot:
  /* @casm branch=short */
  goto check_loot_capital;
roll_low_tech_loot:
  accumulator = ((-(int16_t)((uint16_t)is_spanish < 1)) & 3) + 3;
  loot_threshold = accumulator;
  if (/* @casm form=or */ random_in_range(0, accumulator) == 0) goto low_tech_gold_roll;
  if (village_is_capital != 0) goto low_tech_gold_roll;
  if (has_cortes == 0) goto apply_low_tech_capital_bonus;
low_tech_gold_roll:
  loot_roll = (/* @casm form=shared-call anchor=here order=rtl */ random_in_range(2, 4));
apply_low_tech_capital_bonus:
  if (village_is_capital != 0) {
    loot_roll <<= 1;
  }
  if (has_cortes == 0) goto check_loot_capital;
  {
    int16_t computed = loot_roll;
    computed >>= 1;
    loot_roll += computed;
  }
check_loot_capital:
  /* @casm branch=near */
  if (village_is_capital == 0) goto read_settlement_tech;
  accumulator = 4;
  /* @casm branch=near pad=nop */
  goto record_settlement_name;
roll_middle_tech_loot:
  accumulator = (-(int16_t)((uint16_t)is_spanish < 1)) & 1;
  /* @casm form=inc */ ++accumulator;
  loot_threshold = accumulator;
  if (/* @casm form=or */ random_in_range(0, 2) == 0) goto middle_tech_gold_roll;
  if (village_is_capital != 0) goto middle_tech_gold_roll;
  if (has_cortes == 0) goto apply_low_tech_capital_bonus;
middle_tech_gold_roll:
  loot_roll = (/* @casm form=shared-call pad=nop order=rtl */ random_in_range(3, 8));
  goto apply_low_tech_capital_bonus;
apply_middle_tech_capital_bonus:
  if (village_is_capital != 0) {
    accumulator = (/* @casm form=shared-call pad=nop order=rtl */ random_in_range(4, 10));
  } else {
    accumulator = (/* @casm form=shared-call order=rtl */ random_in_range(2, 6));
  }
  {
    /* @casm loc=cx */ int16_t bonus = -(int16_t)((uint16_t)has_cortes >= 1);
    bonus &= 6;
    accumulator += bonus;
  }
  {
    /* @casm loc=cx */ int16_t bonus = -(int16_t)((uint16_t)is_spanish >= 1);
    bonus &= 3;
    accumulator += bonus;
  }
  {
    /* @casm loc=cx */ int16_t s = accumulator;
    accumulator <<= 2;
    accumulator += s;
    accumulator <<= 1;
  }
record_high_tech_gold:
  loot_roll = accumulator;
  /* @casm branch=near pad=nop */
  goto check_loot_capital;
roll_highest_tech_gold:
  accumulator = random_in_range(0, 4);
  /* @casm form=inc */ ++accumulator;
  /* @casm form=inc */ ++accumulator;
  loot_roll = accumulator;
  accumulator = ((-(int16_t)((uint16_t)village_is_capital < 1)) & -9) + 25;
  {
    /* @casm loc=cx */ int16_t bonus = -(int16_t)((uint16_t)has_cortes >= 1);
    bonus &= 10;
    accumulator += bonus;
  }
  {
    /* @casm loc=cx */ int16_t bonus = -(int16_t)((uint16_t)is_spanish >= 1);
    bonus &= 5;
    accumulator += bonus;
  }
  accumulator *= loot_roll;
  /* @casm branch=short pad=nop */
  goto record_high_tech_gold;
read_settlement_tech:
  {
    /* @casm loc=bx */ uint8_t *row = casm_ds_u8_ptr((uint16_t)(current_colony_row_ptr));
    /* @casm form=sub-zero */ accumulator = row[2];
  }
record_settlement_name:
  tribe_name_index = accumulator;
  report_tile_owner_value(0, get_type_value_b_cached(attacker_owner));
  report_tile_owner_value(1, get_type_value_b_cached(defender_owner));
  (/* @casm order=rtl */ report_tile_owner_value(2, (/* @casm form=shift-add */ Ov16TribeTypeNames[tribe_name_index]).name_resource_index));
  if (loot_roll == 0) goto announce_no_loot;
  {
    int16_t computed_value = create_unit(10, attacker_owner, target_x, target_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto no_treasure_created;
    {
      /* @casm loc=bx */ int16_t u_off = computed_value * UNIT_STRIDE;
      ov16_unit_profession_bytes[u_off] = (uint8_t)loot_roll;
    }
  }
  {
    /* @casm loc=ax */ int16_t scaled_offset_35aa = loot_roll * 100;
    report_tile_coordinate(0, (int32_t)scaled_offset_35aa);
  }
  set_music_track_with_notify(2);
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_loot), 1);
  ov16_combat_hook_noop_veneer(attacker_owner);
  goto check_loot_redraw;
no_treasure_created:
  loot_roll = 0;
  goto check_loot_redraw;
announce_no_loot:
  turn_overlay_status_text(casm_ptr_to_ds16(ov16_key_loot2), 1);
check_loot_redraw:
  if (redraw == 0) goto check_capital_defeat;
  set_active_unit_inner_18BAA(rect_x, rect_y, rect_w, rect_h, 0);
  if (loot_roll != 0) goto redraw_loot;
  if (converted_slaves == 0) goto check_capital_defeat;
redraw_loot:
  copy_screen_to_vga(8);
check_capital_defeat:
  /* @casm branch=near */
  if (settlement_destroyed == 0) goto finish_attack;
  /* @casm branch=near */
  if (village_is_capital == 0) goto finish_attack;
  {
    int16_t delta = get_2d_table_word(current_colony_id, attacker_owner);
    /* @casm form=imm16 */ delta -= 15;
    delta = -delta;
    relation_delta = delta;
    if (/* @casm form=or */ delta >= 0) goto begin_tribe_scan;
    trade_overlay_apply_credit(current_colony_id, attacker_owner, delta, 0);
  }
begin_tribe_scan:
  scan_index = 0;
  /* @casm branch=short pad=nop */
  goto check_tribe_scan;
update_tribe_relations:
  {
    uint8_t target = ov16_current_native_id_low;
    /* @casm loc=bx */ int16_t t_off = scan_index * TRIBE_STRIDE;
    if (/* @casm form=dir-rm */ ov16_tribe_nation_bytes[t_off] != target) goto next_tribe;
  }
  {
    /* @casm loc=bx */ int16_t idx = scan_index;
    /* @casm form=shift-add */ idx *= 9;
    idx += attacker_owner;
    ov16_tribe_credit_words[idx] = 0;
  }
next_tribe:
  /* @casm form=inc */ ++scan_index;
check_tribe_scan:
  {
    int16_t comparison_value = tribe_count;
    if (scan_index < comparison_value) goto update_tribe_relations;
  }
  /* @casm branch=near */
  if ((int16_t)attacker_owner >= EUROPEAN_NATION_COUNT) goto finish_attack;
  /* @casm branch=near */
  if (Player[attacker_owner].control != PLAYER_CONTROL_HUMAN) goto finish_attack;
  report_tile_owner_value(0, get_type_value_b_cached(defender_owner));
  report_tile_owner_value(1, get_type_value_b_cached(attacker_owner));
  (/* @casm form=shared-call pad=nop order=rtl */ ovl_23_thunk_119C__far_191F_019C(ov16_key_indianbow, current_colony_id));
  return;
check_target_units_remaining:
  {
    int16_t computed_value = find_or_report_unit_at_tile(target_x, target_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto check_target_colony_remaining;
    remove_all_units_in_chain(computed_value);
  }
check_target_colony_remaining:
  {
    int16_t computed_value = find_colony_at_coords_validated(target_x, target_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto check_target_village_remaining;
    ovl_03_thunk_1254__far_191F_0254(computed_value);
  }
check_target_village_remaining:
  {
    int16_t computed_value = calc_bonuses_inner_18BE0(target_x, target_y);
    scanned_unit = computed_value;
    if (/* @casm form=or */ computed_value < 0) goto clear_target_map_flag;
    ovl_12_thunk_1248__far_191F_0248(computed_value);
  }
clear_target_map_flag:
  set_map_layer_bit(target_x, target_y, 1, 0);
  set_map_layer_bit(target_x, target_y, 2, 0);
  if (redraw == 0) goto finish_attack;
  set_related_1900C(0);
  copy_screen_to_vga(8);
finish_attack:
  return;
}

/* @casm-thunk target=0x1a1f:0x458 label=choose_defender_thunk */
/* @casm-thunk target=0x1a1f:0x6b0 label=choose_loot_thunk */
/* @casm-thunk target=0x1a1f:0x6bc label=promoted_profession_thunk */
/* @casm-thunk target=0x1a1f:0x6c8 label=colony_raid_thunk */
/* @casm-thunk target=0x1a1f:0x6d4 label=promotion_thunk */
/* @casm-thunk target=0x1a1f:0x6e0 label=defeated_unit_thunk */
/* @casm-thunk target=0x1a1f:0x6ec label=combat_hook_thunk */
/* @casm-thunk target=0x1a1f:0x6f8 label=resolve_chain_thunk */
/* @casm-pad bytes=14 byte=0x00 */
