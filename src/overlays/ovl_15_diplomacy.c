/* Standalone C99 source for overlay 15 (native and European diplomacy,
 * trade visits, and nearby contact).
 * Original module payload: 16,192 bytes at file offset 0x56A10.
 * CASM directives preserve the original 8086 calling conventions, frame
 * layout and instruction encodings; the C99 declarations also support Clang.
 * Register-bound temporaries and byte-offset table views are retained where
 * expressing the accesses differently changes the original instructions. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern int16_t measure_nearby_unit_capabilities(int16_t *owner_out, int16_t *center_strength_out, int16_t *total_strength_out, int16_t target_nation);
extern void rank_european_nations(void);
extern int16_t set_peace_relationship(int16_t nation, int16_t other_nation);
extern int16_t handle_native_colony_interaction(int16_t nation, int16_t native_nation, int16_t unit_index, int16_t direction_offset);
extern int16_t evaluate_nation_relationship(int16_t nation, int16_t other_nation);
extern void clear_orders_near_native_nation(int16_t native_nation, int16_t unit_owner);
extern void update_diplomatic_relationship(int16_t nation, int16_t other_nation);
extern int16_t calculate_ship_adjusted_strength(int16_t unit_index);
extern void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
extern int16_t handle_scout_colony_visit(int16_t unit_index);
extern int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* Diplomacy state and record layout constants not in the shared enums. */
enum Ovl15DiplomacyConst {
  DIPLOMACY_NATION_STRIDE = 316,
  DIPLOMACY_CONTACT_FLAG = 0x20,
  DIPLOMACY_PEACE_FLAG = 0x40,
  DIPLOMACY_TREATY_STATUS_MASK = 0x60,
  DIPLOMACY_RELATION_WAR_GRUDGE = 0x02,
  DIPLOMACY_RELATION_REFUSED = 0x08,
  DIPLOMACY_RELATION_PIRACY = 0x80,
  DIPLOMACY_NATION_INDEPENDENT = 0x04
};

/* Local far-return veneers and external routine ABI declarations. */
#ifdef __CASM__
/* @casm-stub addr=0x37C6 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37C6." */
extern void dispatch_rank_european_nations(void);
#else
#define dispatch_rank_european_nations rank_european_nations
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37CB seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37CB." */
extern int16_t dispatch_handle_diplomatic_encounter(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode);
#else
#define dispatch_handle_diplomatic_encounter handle_diplomatic_encounter
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37D0 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37D0." */
extern void dispatch_clear_orders_near_native_nation(int16_t native_nation, int16_t unit_owner);
#else
#define dispatch_clear_orders_near_native_nation clear_orders_near_native_nation
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37D5 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37D5." */
extern void dispatch_append_great_message(int16_t field, uint8_t *suffix, int16_t line_index);
#else
#define dispatch_append_great_message append_great_message
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37DA seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37DA." */
extern int16_t dispatch_calculate_ship_adjusted_strength(int16_t unit_index);
#else
#define dispatch_calculate_ship_adjusted_strength calculate_ship_adjusted_strength
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37E4 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37E4." */
extern void dispatch_append_meekness_message(int16_t field, int16_t variant);
#else
#define dispatch_append_meekness_message append_meekness_message
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37E9 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37E9." */
extern int16_t dispatch_set_peace_relationship(int16_t nation, int16_t other_nation);
#else
#define dispatch_set_peace_relationship set_peace_relationship
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37EE seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37EE." */
extern void dispatch_update_diplomatic_relationship(int16_t nation, int16_t other_nation);
#else
#define dispatch_update_diplomatic_relationship update_diplomatic_relationship
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37F3 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37F3." */
extern int16_t dispatch_handle_native_colony_interaction(int16_t nation, int16_t native_nation, int16_t unit_index, int16_t direction_offset);
#else
#define dispatch_handle_native_colony_interaction handle_native_colony_interaction
#endif
#ifdef __CASM__
/* @casm-stub addr=0x37F8 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37F8." */
extern int16_t dispatch_evaluate_nation_relationship(int16_t nation, int16_t other_nation);
#else
#define dispatch_evaluate_nation_relationship evaluate_nation_relationship
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3F28 seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x3F28." */
extern int16_t dispatch_handle_colony_trade_visit(int16_t unit_index);
#else
#define dispatch_handle_colony_trade_visit handle_colony_trade_visit
#endif
#ifdef __CASM__
/* @casm-stub addr=0x3F2D seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x3F2D." */
extern int16_t dispatch_handle_scout_colony_visit(int16_t unit_index);
#else
#define dispatch_handle_scout_colony_visit handle_scout_colony_visit
#endif

/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax */
extern void sort_nation_scores(int16_t count, int16_t far *scores, uint8_t far *order);

/* @casm-stub addr=0x181F:0x0652 cc=far-caller */
extern int16_t scout_dialog_result(uint16_t text_offset, int16_t mode);

/* Overlay-local call ABI views: argument word counts follow the original caller cleanup. */
/* Names reflect observed use, and the literal far pairs retain relocation identity. */
/* @casm-stub addr=0x181F:0x0416 cc=far-caller */
extern int16_t append_far_dialog_text(int16_t field, uint16_t text_offset, uint16_t text_segment);
/* @casm-stub addr=0x1A1F:0x0688 cc=far-caller */
extern int16_t show_diplomatic_message(uint16_t text_offset, int16_t nation);
/* @casm-stub addr=0x191F:0x019C cc=far-caller */
extern int16_t show_native_message(uint16_t text_offset, int16_t native_index);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern int16_t lookup_dialog_message(uint16_t section_offset, uint16_t key_offset);
#ifdef __CASM__
/* @casm-stub addr=0x1A1F:0x05FC cc=far-caller */
extern int16_t dispatch_diplomatic_encounter(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode);
#else
#define dispatch_diplomatic_encounter ovl_15_thunk_25FC
#endif
/* @casm-stub addr=0x1A1F:0x0618 cc=far-caller */
extern int16_t dispatch_great_message(int16_t field, uint16_t suffix_offset, int16_t line_index);
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern uint8_t __far *trade_menu_open(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void trade_menu_add_item(uint8_t __far *menu, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t trade_menu_run(uint8_t __far *menu);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void trade_menu_close(uint8_t __far *menu);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0022 cc=far-caller */
extern uint8_t __far *trade_find_nth_string(uint16_t idx);
#else
#define trade_find_nth_string find_nth_string_in_buf
#endif
/* @casm-stub addr=0x0D1D:0x08FA cc=far-caller */
extern void trade_itoa(int16_t val, uint8_t *buf, int16_t radix);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void trade_append_format(uint8_t *buf, uint16_t fmt_id);
/* Dialog resource keys in the original data segment. */
#ifdef __CASM__
/* @casm-mem addr=0x17EC */
extern uint8_t dialog_key_indianpeace_17ec[];
#else
#define dialog_key_indianpeace_17ec (((uint8_t *)(void *)(g_dos_ds + 0x17EC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x17F8 */
extern uint8_t dialog_key_indiancome_17f8[];
#else
#define dialog_key_indiancome_17f8 (((uint8_t *)(void *)(g_dos_ds + 0x17F8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1803 */
extern uint8_t dialog_key_indianwelcome_1803[];
#else
#define dialog_key_indianwelcome_1803 (((uint8_t *)(void *)(g_dos_ds + 0x1803)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1811 */
extern uint8_t dialog_key_indianshun_1811[];
#else
#define dialog_key_indianshun_1811 (((uint8_t *)(void *)(g_dos_ds + 0x1811)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x181C */
extern uint8_t dialog_key_indianbegfood_181c[];
#else
#define dialog_key_indianbegfood_181c (((uint8_t *)(void *)(g_dos_ds + 0x181C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x182A */
extern uint8_t dialog_key_indiansconvert_182a[];
#else
#define dialog_key_indiansconvert_182a (((uint8_t *)(void *)(g_dos_ds + 0x182A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1839 */
extern uint8_t dialog_key_indiangivefood_1839[];
#else
#define dialog_key_indiangivefood_1839 (((uint8_t *)(void *)(g_dos_ds + 0x1839)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1848 */
extern uint8_t dialog_key_indiangivestuff_1848[];
#else
#define dialog_key_indiangivestuff_1848 (((uint8_t *)(void *)(g_dos_ds + 0x1848)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1866 */
extern uint8_t dialog_key_indiancity_1866[];
#else
#define dialog_key_indiancity_1866 (((uint8_t *)(void *)(g_dos_ds + 0x1866)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1858 */
extern uint8_t dialog_key_indiancomment_1858[];
#else
#define dialog_key_indiancomment_1858 (((uint8_t *)(void *)(g_dos_ds + 0x1858)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1871 */
extern uint8_t dialog_key_indianwagons_1871[];
#else
#define dialog_key_indianwagons_1871 (((uint8_t *)(void *)(g_dos_ds + 0x1871)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x187E */
extern uint8_t dialog_key_great_187e[];
#else
#define dialog_key_great_187e (((uint8_t *)(void *)(g_dos_ds + 0x187E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t dialog_key_game_087c[];
#else
#define dialog_key_game_087c (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1884 */
extern uint8_t dialog_key_meekness_1884[];
#else
#define dialog_key_meekness_1884 (((uint8_t *)(void *)(g_dos_ds + 0x1884)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x188D */
extern uint8_t dialog_key_signtreaty_188d[];
#else
#define dialog_key_signtreaty_188d (((uint8_t *)(void *)(g_dos_ds + 0x188D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1898 */
extern uint8_t dialog_key_canceltreaty_1898[];
#else
#define dialog_key_canceltreaty_1898 (((uint8_t *)(void *)(g_dos_ds + 0x1898)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18A5 */
extern uint8_t dialog_key_declarewar_18a5[];
#else
#define dialog_key_declarewar_18a5 (((uint8_t *)(void *)(g_dos_ds + 0x18A5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18B0 */
extern uint8_t dialog_key_meek_18b0[];
#else
#define dialog_key_meek_18b0 (((uint8_t *)(void *)(g_dos_ds + 0x18B0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18B5 */
extern uint8_t dialog_key_manly_18b5[];
#else
#define dialog_key_manly_18b5 (((uint8_t *)(void *)(g_dos_ds + 0x18B5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18BB */
extern uint8_t dialog_key_kings_18bb[];
#else
#define dialog_key_kings_18bb (((uint8_t *)(void *)(g_dos_ds + 0x18BB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18C1 */
extern uint8_t dialog_key_deeds_18c1[];
#else
#define dialog_key_deeds_18c1 (((uint8_t *)(void *)(g_dos_ds + 0x18C1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18C7 */
extern uint8_t dialog_key_hello_18c7[];
#else
#define dialog_key_hello_18c7 (((uint8_t *)(void *)(g_dos_ds + 0x18C7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18CD */
extern uint8_t dialog_key_ahoy_18cd[];
#else
#define dialog_key_ahoy_18cd (((uint8_t *)(void *)(g_dos_ds + 0x18CD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18D2 */
extern uint8_t dialog_key_first_18d2[];
#else
#define dialog_key_first_18d2 (((uint8_t *)(void *)(g_dos_ds + 0x18D2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18D8 */
extern uint8_t dialog_key_hellousa_18d8[];
#else
#define dialog_key_hellousa_18d8 (((uint8_t *)(void *)(g_dos_ds + 0x18D8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18E1 */
extern uint8_t dialog_key_apostates_18e1[];
#else
#define dialog_key_apostates_18e1 (((uint8_t *)(void *)(g_dos_ds + 0x18E1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18EB */
extern uint8_t dialog_key_heathen_18eb[];
#else
#define dialog_key_heathen_18eb (((uint8_t *)(void *)(g_dos_ds + 0x18EB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18F3 */
extern uint8_t dialog_key_leader_18f3[];
#else
#define dialog_key_leader_18f3 (((uint8_t *)(void *)(g_dos_ds + 0x18F3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x18FA */
extern uint8_t dialog_key_piracy_18fa[];
#else
#define dialog_key_piracy_18fa (((uint8_t *)(void *)(g_dos_ds + 0x18FA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1901 */
extern uint8_t dialog_key_leader_1901[];
#else
#define dialog_key_leader_1901 (((uint8_t *)(void *)(g_dos_ds + 0x1901)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1908 */
extern uint8_t dialog_key_sieges_1908[];
#else
#define dialog_key_sieges_1908 (((uint8_t *)(void *)(g_dos_ds + 0x1908)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x190F */
extern uint8_t dialog_key_leader_190f[];
#else
#define dialog_key_leader_190f (((uint8_t *)(void *)(g_dos_ds + 0x190F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1916 */
extern uint8_t dialog_key_tribute_1916[];
#else
#define dialog_key_tribute_1916 (((uint8_t *)(void *)(g_dos_ds + 0x1916)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x191E */
extern uint8_t dialog_key_leader2_191e[];
#else
#define dialog_key_leader2_191e (((uint8_t *)(void *)(g_dos_ds + 0x191E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1926 */
extern uint8_t dialog_key_wantstuff_1926[];
#else
#define dialog_key_wantstuff_1926 (((uint8_t *)(void *)(g_dos_ds + 0x1926)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1930 */
extern uint8_t dialog_key_provoke_1930[];
#else
#define dialog_key_provoke_1930 (((uint8_t *)(void *)(g_dos_ds + 0x1930)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1938 */
extern uint8_t dialog_key_leader2_1938[];
#else
#define dialog_key_leader2_1938 (((uint8_t *)(void *)(g_dos_ds + 0x1938)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1940 */
extern uint8_t dialog_key_warmanly_1940[];
#else
#define dialog_key_warmanly_1940 (((uint8_t *)(void *)(g_dos_ds + 0x1940)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1949 */
extern uint8_t dialog_key_leader2_1949[];
#else
#define dialog_key_leader2_1949 (((uint8_t *)(void *)(g_dos_ds + 0x1949)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1955 */
extern uint8_t dialog_key_leader2_1955[];
#else
#define dialog_key_leader2_1955 (((uint8_t *)(void *)(g_dos_ds + 0x1955)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x195D */
extern uint8_t dialog_key_worthy_195d[];
#else
#define dialog_key_worthy_195d (((uint8_t *)(void *)(g_dos_ds + 0x195D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1964 */
extern uint8_t dialog_key_peace_1964[];
#else
#define dialog_key_peace_1964 (((uint8_t *)(void *)(g_dos_ds + 0x1964)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x196A */
extern uint8_t dialog_key_meek_196a[];
#else
#define dialog_key_meek_196a (((uint8_t *)(void *)(g_dos_ds + 0x196A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x196F */
extern uint8_t dialog_key_givecash_196f[];
#else
#define dialog_key_givecash_196f (((uint8_t *)(void *)(g_dos_ds + 0x196F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x197C */
extern uint8_t dialog_key_leader2_197c[];
#else
#define dialog_key_leader2_197c (((uint8_t *)(void *)(g_dos_ds + 0x197C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1984 */
extern uint8_t dialog_key_oldpeace_1984[];
#else
#define dialog_key_oldpeace_1984 (((uint8_t *)(void *)(g_dos_ds + 0x1984)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x198D */
extern uint8_t dialog_key_peaceusa_198d[];
#else
#define dialog_key_peaceusa_198d (((uint8_t *)(void *)(g_dos_ds + 0x198D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1996 */
extern uint8_t dialog_key_nothingwithdraw_1996[];
#else
#define dialog_key_nothingwithdraw_1996 (((uint8_t *)(void *)(g_dos_ds + 0x1996)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19A6 */
extern uint8_t dialog_key_withdraw_19a6[];
#else
#define dialog_key_withdraw_19a6 (((uint8_t *)(void *)(g_dos_ds + 0x19A6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19AF */
extern uint8_t dialog_key_notwithdraw_19af[];
#else
#define dialog_key_notwithdraw_19af (((uint8_t *)(void *)(g_dos_ds + 0x19AF)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19BB */
extern uint8_t dialog_key_maybewithdraw_19bb[];
#else
#define dialog_key_maybewithdraw_19bb (((uint8_t *)(void *)(g_dos_ds + 0x19BB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19C9 */
extern uint8_t dialog_key_withdraw_19c9[];
#else
#define dialog_key_withdraw_19c9 (((uint8_t *)(void *)(g_dos_ds + 0x19C9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19D6 */
extern uint8_t dialog_key_manly_19d6[];
#else
#define dialog_key_manly_19d6 (((uint8_t *)(void *)(g_dos_ds + 0x19D6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19DC */
extern uint8_t dialog_key_leader2_19dc[];
#else
#define dialog_key_leader2_19dc (((uint8_t *)(void *)(g_dos_ds + 0x19DC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19E4 */
extern uint8_t dialog_key_gifts_19e4[];
#else
#define dialog_key_gifts_19e4 (((uint8_t *)(void *)(g_dos_ds + 0x19E4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19EA */
extern uint8_t dialog_key_provoke_19ea[];
#else
#define dialog_key_provoke_19ea (((uint8_t *)(void *)(g_dos_ds + 0x19EA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19F2 */
extern uint8_t dialog_key_threats_19f2[];
#else
#define dialog_key_threats_19f2 (((uint8_t *)(void *)(g_dos_ds + 0x19F2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19FA */
extern uint8_t dialog_key_military_19fa[];
#else
#define dialog_key_military_19fa (((uint8_t *)(void *)(g_dos_ds + 0x19FA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A03 */
extern uint8_t dialog_key_nocontact_1a03[];
#else
#define dialog_key_nocontact_1a03 (((uint8_t *)(void *)(g_dos_ds + 0x1A03)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A0D */
extern uint8_t dialog_key_alreadysmite_1a0d[];
#else
#define dialog_key_alreadysmite_1a0d (((uint8_t *)(void *)(g_dos_ds + 0x1A0D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A1A */
extern uint8_t dialog_key_smiteindians_1a1a[];
#else
#define dialog_key_smiteindians_1a1a (((uint8_t *)(void *)(g_dos_ds + 0x1A1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A27 */
extern uint8_t dialog_key_smiteeurope_1a27[];
#else
#define dialog_key_smiteeurope_1a27 (((uint8_t *)(void *)(g_dos_ds + 0x1A27)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A33 */
extern uint8_t dialog_key_unfortunate_1a33[];
#else
#define dialog_key_unfortunate_1a33 (((uint8_t *)(void *)(g_dos_ds + 0x1A33)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A3F */
extern uint8_t dialog_key_mercenary_1a3f[];
#else
#define dialog_key_mercenary_1a3f (((uint8_t *)(void *)(g_dos_ds + 0x1A3F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A49 */
extern uint8_t dialog_key_shiprun_1a49[];
#else
#define dialog_key_shiprun_1a49 (((uint8_t *)(void *)(g_dos_ds + 0x1A49)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A51 */
extern uint8_t dialog_key_shipslow_1a51[];
#else
#define dialog_key_shipslow_1a51 (((uint8_t *)(void *)(g_dos_ds + 0x1A51)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A5A */
extern uint8_t dialog_key_shipslow_1a5a[];
#else
#define dialog_key_shipslow_1a5a (((uint8_t *)(void *)(g_dos_ds + 0x1A5A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A64 */
extern uint8_t dialog_key_scoutcolony_1a64[];
#else
#define dialog_key_scoutcolony_1a64 (((uint8_t *)(void *)(g_dos_ds + 0x1A64)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A70 */
extern uint8_t dialog_key_nomayorsduringrev_1a70[];
#else
#define dialog_key_nomayorsduringrev_1a70 (((uint8_t *)(void *)(g_dos_ds + 0x1A70)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A82 */
extern uint8_t dialog_key_lostourscouts_1a82[];
#else
#define dialog_key_lostourscouts_1a82 (((uint8_t *)(void *)(g_dos_ds + 0x1A82)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1A90 */
extern uint8_t dialog_key_losttheirscouts_1a90[];
#else
#define dialog_key_losttheirscouts_1a90 (((uint8_t *)(void *)(g_dos_ds + 0x1A90)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AA0 */
extern uint8_t dialog_key_tradeatwar_1aa0[];
#else
#define dialog_key_tradeatwar_1aa0 (((uint8_t *)(void *)(g_dos_ds + 0x1AA0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AAB */
extern uint8_t dialog_key_leader2_1aab[];
#else
#define dialog_key_leader2_1aab (((uint8_t *)(void *)(g_dos_ds + 0x1AAB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AB3 */
extern uint8_t dialog_key_trademercantilism_1ab3[];
#else
#define dialog_key_trademercantilism_1ab3 (((uint8_t *)(void *)(g_dos_ds + 0x1AB3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AC5 */
extern uint8_t dialog_key_tradenocargo_1ac5[];
#else
#define dialog_key_tradenocargo_1ac5 (((uint8_t *)(void *)(g_dos_ds + 0x1AC5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AD2 */
extern uint8_t dialog_key_tradewhich_1ad2[];
#else
#define dialog_key_tradewhich_1ad2 (((uint8_t *)(void *)(g_dos_ds + 0x1AD2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1ADD */
extern uint8_t dialog_key_tradenowant_1add[];
#else
#define dialog_key_tradenowant_1add (((uint8_t *)(void *)(g_dos_ds + 0x1ADD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AE9 */
extern uint8_t dialog_key_tradewith_1ae9[];
#else
#define dialog_key_tradewith_1ae9 (((uint8_t *)(void *)(g_dos_ds + 0x1AE9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1AF3 */
extern uint8_t dialog_key_nowarsduringrev_1af3[];
#else
#define dialog_key_nowarsduringrev_1af3 (((uint8_t *)(void *)(g_dos_ds + 0x1AF3)))
#endif

/* Diplomacy state and native trade tables. */
#ifdef __CASM__
/* @casm-mem addr=0xA153 */
extern uint8_t last_ranked_nation;
#else
#define last_ranked_nation ((*(uint8_t *)(void *)(g_dos_ds + 0xA153)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E58 */
extern uint16_t native_food_demand;
#else
#define native_food_demand ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E58))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0B98 */
extern uint16_t diplomacy_event_active;
#else
#define diplomacy_event_active ((((casm_u_u16 *)(void *)(g_dos_ds + 0x0B98))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0337 */
extern uint8_t diplomacy_event_flag;
#else
#define diplomacy_event_flag ((*(uint8_t *)(void *)(g_dos_ds + 0x0337)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x97C0 note="Cargo name resource indices; same table recovered in overlays 18 and 26." */
extern uint16_t cargo_resource_names[];
#else
#define cargo_resource_names (((uint16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif

/* Byte-offset views of recovered tables. The original routines stage the */
/* scaled offset separately to retain its register across successive accesses. */
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t ovl15_unit_x_by_offset[];
#else
#define ovl15_unit_x_by_offset (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3145 */
extern uint8_t ovl15_unit_y_by_offset[];
#else
#define ovl15_unit_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 */
extern uint8_t ovl15_unit_type_by_offset[];
#else
#define ovl15_unit_type_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t ovl15_unit_owner_by_offset[];
#else
#define ovl15_unit_owner_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t ovl15_unit_order_by_offset[];
#else
#define ovl15_unit_order_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3149 */
extern uint8_t ovl15_unit_moves_spent_by_offset[];
#else
#define ovl15_unit_moves_spent_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314F */
extern uint8_t ovl15_unit_last_contact_dir_by_offset[];
#else
#define ovl15_unit_last_contact_dir_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3150 */
extern uint8_t ovl15_unit_holds_by_offset[];
#else
#define ovl15_unit_holds_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl15UnitTypeEntry {
  uint16_t name_id;
  uint8_t pad[12];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern struct Ovl15UnitTypeEntry ovl15_unit_type_name_entries[];
#else
#define ovl15_unit_type_name_entries (((struct Ovl15UnitTypeEntry *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5ADE */
extern int8_t ovl15_native_horses_by_offset[];
#else
#define ovl15_native_horses_by_offset (((int8_t *)(void *)(((uint8_t *)(void *)NativeNation) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DFA */
extern uint16_t ovl15_cancel_resource_name;
#else
#define ovl15_cancel_resource_name ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DFA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t ovl15_trade_price_by_offset[];
#else
#define ovl15_trade_price_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8809 */
extern int8_t ovl15_nation_tax_by_offset[];
#else
#define ovl15_nation_tax_by_offset (((int8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5236 */
extern uint8_t ovl15_attack_base_by_offset[];
#else
#define ovl15_attack_base_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t ovl15_player_control_by_offset[];
#else
#define ovl15_player_control_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA150 */
extern uint8_t ovl15_rank_order[4];
#else
#define ovl15_rank_order (((uint8_t *)(void *)(g_dos_ds + 0xA150)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x917C */
extern uint8_t ovl15_rank_by_nation[4];
#else
#define ovl15_rank_by_nation (((uint8_t *)(void *)(g_dos_ds + 0x917C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8832 */
extern uint8_t ovl15_nation_treasury_low_by_offset[];
#else
#define ovl15_nation_treasury_low_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8834 */
extern uint8_t ovl15_nation_treasury_high_by_offset[];
#else
#define ovl15_nation_treasury_high_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x2C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t ovl15_nation_colonists[4];
#else
#define ovl15_nation_colonists (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x941C note="Per-nation score word." */
extern uint16_t ovl15_nation_attack_total[];
#else
#define ovl15_nation_attack_total (((uint16_t *)(void *)(((uint8_t *)(void *)census_total_attack_words))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8848 */
extern uint8_t ovl15_relationship_timer_by_offset[];
#else
#define ovl15_relationship_timer_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x40)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t ovl15_active_nation;
#else
#define ovl15_active_nation (active_nation)
#endif

#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t ovl15_random_seed;
#else
#define ovl15_random_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x53D4 note="Independence ally; checked against the colony nation during trade." */
extern int16_t ovl15_independence_ally;
#else
#define ovl15_independence_ally ((*(int16_t *)(void *)&independence_ally))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D52 note="Signed comparison view of current_colony_id." */
extern int16_t ovl15_current_native_id;
#else
#define ovl15_current_native_id ((*(int16_t *)(void *)&current_colony_id))
#endif


#ifdef __CASM__
/* @casm-mem addr=0x1740 */
extern uint16_t diplomacy_pause_flag;
#else
#define diplomacy_pause_flag ((((casm_u_u16 *)(void *)(g_dos_ds + 0x1740))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8D4E */
extern uint8_t *ovl15_native_nation_bytes;
#else
#define ovl15_native_nation_bytes (((uint8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x8D4E))))
#endif


#ifdef __CASM__
/* @casm-mem addr=0x8F9A */
extern int16_t ovl15_defense_value_b;
#else
#define ovl15_defense_value_b ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8F9A))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x8F8E */
extern int16_t ovl15_defense_value_a;
#else
#define ovl15_defense_value_a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x8F8E))->v))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x940C */
extern uint8_t ovl15_colony_population_by_offset[];
#else
#define ovl15_colony_population_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9566 note="Nation x 3 signed byte table." */
extern int8_t ovl15_nation_personality[];
#else
#define ovl15_nation_personality (((int8_t *)(void *)(g_dos_ds + 0x9566)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern uint8_t ovl15_region_colonies_by_offset[];
#else
#define ovl15_region_colonies_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x94E6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x94A6 */
extern uint8_t ovl15_region_units_by_offset[];
#else
#define ovl15_region_units_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x94A6)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x9572 */
extern uint8_t ovl15_region_land_attack_by_offset[];
#else
#define ovl15_region_land_attack_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9572)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct Ovl15TribeStrings {
  uint16_t title;
  uint16_t singular;
  uint16_t plural;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9632 */
extern struct Ovl15TribeStrings ovl15_tribe_strings[];
#else
#define ovl15_tribe_strings (((struct Ovl15TribeStrings *)(void *)(g_dos_ds + 0x9632)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x962A */
extern uint8_t ovl15_native_settlement_counts[];
#else
#define ovl15_native_settlement_counts (((uint8_t *)(void *)(g_dos_ds + 0x962A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3148 */
extern uint8_t ovl15_unit_flags_by_offset[];
#else
#define ovl15_unit_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314A */
extern int8_t ovl15_unit_colony_by_offset[];
#else
#define ovl15_unit_colony_by_offset (((int8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern uint8_t ovl15_unit_field_17_by_offset[];
#else
#define ovl15_unit_field_17_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E78 */
extern uint8_t native_trade_sell_supply_bytes[];
#else
#define native_trade_sell_supply_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9E78)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E98 */
extern uint8_t native_trade_sell_supply_end[];
#else
#define native_trade_sell_supply_end (((uint8_t *)(void *)(g_dos_ds + 0x9E98)))
#endif


/* Measure the strength and support of units around the current colony. */
/* @casm-func addr=0x0000 seg=0x0000 size=247 cc=far-caller save-regs=si locals="int16_t center_strength, int16_t nearby_strength, int16_t direction_index, int16_t total_support, int16_t unused_frame_word_a, int16_t unused_frame_word_b, int16_t matched_owner, int16_t unit_index, int16_t unit_owner, int16_t total_strength, int16_t best_strength" label=ovl_15_thunk_2634 pad-after=1 */
int16_t measure_nearby_unit_capabilities(int16_t *owner_out, int16_t *center_strength_out, int16_t *total_strength_out, int16_t target_nation) {
  int16_t center_strength;
  int16_t nearby_strength;
  int16_t direction_index;
  int16_t total_support;
  int16_t unused_frame_word_a; /* Reserved original frame word. */
  int16_t unused_frame_word_b; /* Reserved original frame word. */
  int16_t matched_owner;
  int16_t unit_index;
  int16_t unit_owner;
  int16_t total_strength;
  int16_t best_strength;
  int16_t x;
  int16_t y;
  int16_t found_unit;
  int16_t value;
  int16_t direction_offset;
  uint8_t *center;
  /* @casm loc=cx */ uint16_t coordinate;
  int16_t offset;
  /* @casm loc=cx */ uint16_t owner;
  {
    uint8_t *record = (uint8_t *)current_colony;
    x = (uint8_t)record[0];
    y = (uint8_t)record[1];
    found_unit = find_unit_at_tile(x, y);
  }
  unit_index = found_unit;
  if (/* @casm form=or */ found_unit >= 0) {
    center_strength = get_unit_type_capability(found_unit, CHAIN_QUERY_NONSHIP_ATTACK_COUNT);
  } else {
    center_strength = 0;
  }
  matched_owner = -1;
  /* @casm form=sub-zero */ value = 0;
  total_strength = value;
  total_support = value;
  best_strength = value;
  direction_index = value;
  /* @casm branch=short pad=nop2 */ goto test_direction;
next_direction:
  direction_offset = direction_index;
  x = (int16_t)y_offsets[direction_offset];
  center = (uint8_t *)current_colony;
  coordinate = (uint8_t)center[1];
  x += coordinate;
  y = x;
  x = (int16_t)x_offsets[direction_offset];
  coordinate = (uint8_t)center[0];
  x += coordinate;
  found_unit = find_unit_at_tile(x, y);
  unit_index = found_unit;
  if (/* @casm form=or */ found_unit < 0) goto increment_direction;
  offset = found_unit * UNIT_STRIDE;
  {
    /* @casm loc=cl */ uint8_t owner_byte = ovl15_unit_owner_by_offset[offset];
    owner = (uint8_t)(owner_byte & NATION_INDEX_MASK);
  }
  unit_owner = owner;
  nearby_strength = get_unit_type_capability(found_unit, CHAIN_QUERY_NONSHIP_ATTACK_COUNT);
  value = unit_owner;
  if ((uint16_t)target_nation != (uint16_t)value) goto increment_direction;
  value = get_unit_type_capability(unit_index, CHAIN_QUERY_TERRAIN_MATCHED_FIREPOWER);
  value >>= 3;
  total_support += value;
  value = nearby_strength;
  total_strength += value;
  if (best_strength > value) goto increment_direction;
  best_strength = value;
  value = unit_owner;
  matched_owner = value;
increment_direction:
  /* @casm form=inc */ ++direction_index;
test_direction:
  if (direction_index < DIR_COUNT) goto next_direction;
  if (owner_out != 0) {
    value = matched_owner;
    *owner_out = value;
  }
  if (center_strength_out != 0) {
    value = center_strength;
    *center_strength_out = value;
  }
  if (total_strength_out != 0) {
    value = total_strength;
    *total_strength_out = value;
  }
  return total_support;
}

/* Rank the four European nations by treasury and census strength. */
/* @casm-func addr=0x00F8 seg=0x0000 size=138 cc=far-caller save-regs=si locals="int16_t nation_scores[4], int16_t score_value, int16_t nation_index, int16_t rank_index" label=ovl_15_thunk_0550 */
void rank_european_nations(void) {
  int16_t nation_scores[4];
  int16_t score_value;
  int16_t nation_index;
  int16_t rank_index;
  uint8_t index_byte;
  uint16_t index;
  uint16_t offset;
  int16_t score;
  /* @casm loc=cx */ uint16_t bonus;
  rank_index = 0;
  do {
    index_byte = (uint8_t)rank_index;
    index = rank_index;
    ovl15_rank_order[index] = index_byte;
    score = (int16_t)(/* @casm order=rtl */ crt_signed_long_divide_words(*(uint16_t *)&ovl15_nation_treasury_low_by_offset[(/* @casm loc=si form=imul */ index * DIPLOMACY_NATION_STRIDE)], *(uint16_t *)&ovl15_nation_treasury_high_by_offset[(index * DIPLOMACY_NATION_STRIDE)], 100, 0));
    index = rank_index;
    bonus = (uint8_t)wagon_train_limit_by_nation[index];
    bonus <<= 1;
    score += bonus;
    bonus = (uint8_t)ovl15_nation_colonists[index];
    score += bonus;
    index <<= 1;
    score += *(int16_t *)&((uint8_t *)ovl15_nation_attack_total)[index];
    score_value = score;
#ifndef __CASM__
    (void)score_value;
#endif
    offset = index;
    *(int16_t *)&((uint8_t *)nation_scores)[offset] = score;
    /* @casm form=inc */ ++rank_index;
  } while (rank_index < EUROPEAN_NATION_COUNT);
  (sort_nation_scores(4, (int16_t far *)nation_scores, (uint8_t far *)ovl15_rank_order));
  rank_index = 0;
  do {
    index_byte = (uint8_t)rank_index;
    index = rank_index;
    index = (uint8_t)ovl15_rank_order[index];
    nation_index = index;
#ifndef __CASM__
    (void)nation_index;
#endif
    ovl15_rank_by_nation[index] = index_byte;
    /* @casm form=inc */ ++rank_index;
  } while (rank_index < EUROPEAN_NATION_COUNT);
  return;
}

/* Record peace and notify the human player when appropriate. */
/* @casm-func addr=0x0182 seg=0x0000 size=171 cc=far-caller save-regs=si locals="int16_t previous_flags" label=ovl_15_thunk_2650 pad-after=1 */
int16_t set_peace_relationship(int16_t nation, int16_t other_nation) {
  int16_t previous_flags;
  int16_t type_value;
  int16_t native_index;
  int16_t saved_native_index;
  uint16_t relation;
  previous_flags = colony_flag_or_set(nation, other_nation, DIPLOMACY_PEACE_FLAG);
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto finish;
  if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto finish;
  type_value = get_type_value_a_cached(other_nation);
  report_tile_owner_value(0, type_value);
  type_value = get_type_value_a_cached(nation);
  report_tile_owner_value(1, type_value);
  native_index = other_nation;
  native_index -= TRIBE_ID_BASE;
  saved_native_index = native_index;
  (/* @casm order=rtl */ ovl_23_thunk_119C__far_191F_019C(dialog_key_indianpeace_17ec, native_index));
  relation = /* @casm order=rtl */ get_2d_table_word((nation - 4), other_nation);
  if ((int16_t)relation >= 25) goto finish;
  type_value = get_type_value_b_cached(other_nation);
  report_tile_owner_value(0, type_value);
  ovl_23_thunk_119C__far_191F_019C(dialog_key_indiancome_17f8, saved_native_index);
finish:
  return previous_flags;
}

/* Handle first contact, village visits, gifts and native trade. */
/* @casm-func addr=0x022E seg=0x0000 size=3580 cc=far-caller save-regs=si locals="int16_t candidate_accepted, int16_t friendly_roll, int16_t credit_delta, int16_t target_x, int16_t dialog_result, int16_t random_choice, int16_t village_angry, int16_t target_y, int16_t candidate_score, int16_t weighted_score, int16_t score_factor, int16_t handled, int16_t music_track, uint8_t cargo_order[16], int16_t origin_x, int16_t interaction_result, int16_t cargo_index, int16_t origin_y, int16_t relationship_flags, int16_t gave_food, int16_t nation_hostile, int16_t food_amount, int16_t acting_unit, int16_t selected_cargo, int16_t wagon_unit, int16_t friendly_roll_succeeded, int16_t best_score, int16_t unit_owner, int16_t cargo_value, int16_t colony_index, int16_t storage_limit, int16_t choice, int16_t friendly_visit, int16_t relationship_value, int16_t saved_nation_offset" label=ovl_15_thunk_266C */
int16_t handle_native_colony_interaction(int16_t nation, int16_t native_nation, int16_t unit_index, int16_t direction_offset) {
  int16_t candidate_accepted;
  int16_t friendly_roll;
  int16_t credit_delta;
  int16_t target_x;
  int16_t dialog_result;
  int16_t random_choice;
  int16_t village_angry;
  int16_t target_y;
  int16_t candidate_score;
  int16_t weighted_score;
  int16_t score_factor;
  int16_t handled;
  int16_t music_track;
  uint8_t cargo_order[16];
  int16_t origin_x;
  int16_t interaction_result;
  int16_t cargo_index;
  int16_t origin_y;
  int16_t relationship_flags;
  int16_t gave_food;
  int16_t nation_hostile;
  int16_t food_amount;
  int16_t acting_unit;
  int16_t selected_cargo;
  int16_t wagon_unit;
  int16_t friendly_roll_succeeded;
  int16_t best_score;
  int16_t unit_owner;
  int16_t cargo_value;
  int16_t colony_index;
  int16_t storage_limit;
  /* @casm init=uninit */ int16_t choice;
  int16_t friendly_visit;
  int16_t relationship_value;
  int16_t saved_nation_offset;
  int16_t ax_val;
  int16_t bx_val;
  /* @casm loc=cx init=uninit */ int16_t cx_val;
  /* @casm loc=dx init=uninit */ int16_t dx_val;
  int16_t si_val;
  /* @casm loc=cl init=uninit */ uint8_t mission_flags;

  ax_val = -1;
  wagon_unit = ax_val;
  colony_index = ax_val;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    handled = zero;
    friendly_visit = zero;
    gave_food = zero;
  }
  acting_unit = unit_index;
  colony_set_current(native_nation - TRIBE_ID_BASE);
  relationship_value = get_2d_table_word(current_colony_id, nation);
  ax_val = colony_flag_byte_get(nation, native_nation);
  relationship_flags = ax_val;
#ifndef __CASM__
  (void)relationship_flags;
#endif
  /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) != 0) goto existing_contact;

  relationship_flags = colony_flag_or_set(nation, native_nation, DIPLOMACY_CONTACT_FLAG);
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    int16_t v = *(int16_t *)(row + noff + 0x46);
    if (v > 0x14) {
      v = 0x14;
    }
    *(int16_t *)(row + noff + 0x46) = v;
  }
  relationship_value = get_2d_table_word(current_colony_id, nation);
  report_tile_owner_value(0, get_type_value_b_cached(native_nation));
  {
    uint8_t *row = ovl15_native_nation_bytes;
    /* @casm loc=bl */ uint8_t st = row[2];
    /* @casm loc=bx form=sub-zero */ uint16_t stw = st;
    (/* @casm order=rtl */ report_tile_owner_value(1, /* @casm form=shift-add */ ovl15_tribe_strings[stw].plural));
  }
  {
    int16_t cid = current_colony_id;
    uint16_t bv = ovl15_native_settlement_counts[cid];
    report_tile_coordinate(0, (uint32_t)bv);
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto automatic_welcome;
  /* @casm branch=near */ if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto automatic_welcome;
  music_track = 5;
  if (current_colony_id == 0) {
    music_track = 7;
  }
  if (current_colony_id == 1) {
    music_track = 6;
  }
  if ((int16_t)turn < 20) {
    if (audio_paused != 0) {
      if (ovl15_current_native_id >= 2) goto defer_contact_music;
    }
  }
  (/* @casm form=shared-call order=rtl */ set_music_track_with_notify(music_track));
  /* @casm branch=short pad=nop */ goto redraw_contact_tile;
defer_contact_music:
  (/* @casm form=shared-call order=rtl */ set_word_009A(music_track));
redraw_contact_tile:
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint16_t uy = ovl15_unit_y_by_offset[uoff];
    (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
  }
  ax_val = current_colony_id;
  if (/* @casm form=or */ ax_val == 0) goto first_native_event;
  /* @casm form=dec */ --ax_val;
  if (ax_val == 0) goto second_native_event;
  (/* @casm form=shared-call order=rtl */ dispatch_flag_action(3));
  /* @casm branch=short pad=nop */ goto show_welcome;
first_native_event:
  (/* @casm form=shared-call order=rtl */ dispatch_flag_action(5));
show_welcome:
  dialog_result = show_native_message(6147, current_colony_id);
  goto evaluate_welcome;
second_native_event:
  (/* @casm form=shared-call order=rtl */ dispatch_flag_action(4));
  goto show_welcome;
automatic_welcome:
  dialog_result = 1;
evaluate_welcome:
  if (dialog_result == 2) goto hostile_first_contact;
  relationship_flags = (dispatch_set_peace_relationship(nation, native_nation));
  /* @casm branch=short pad=nop */ goto finish_first_contact;
hostile_first_contact:
  trade_overlay_apply_credit(current_colony_id, nation, 100, 0);
  report_tile_owner_value(0, get_type_value_a_cached(native_nation));
  show_native_message(6161, current_colony_id);
finish_first_contact:
  handled = 1;
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    *(int16_t *)(row + noff + 0x2e) = 2;
  }
  goto finish_visit;


/* Repeat contact: determine the visiting unit and village. */
existing_contact:
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint16_t tx = ovl15_unit_x_by_offset[uoff];
    origin_x = tx;
    /* @casm loc=cx form=sub-zero */ uint16_t ty = ovl15_unit_y_by_offset[uoff];
    origin_y = ty;
    si_val = direction_offset;
    dx_val = tx;
    int16_t ddx = x_offsets[si_val];
    dx_val += ddx;
    target_x = dx_val;
    int16_t ddy = y_offsets[si_val];
    ty += ddy;
    target_y = ty;
    if ((ovl15_unit_flags_by_offset[uoff] & 8) == 0) goto check_origin_tile;
  }
  /* @casm branch=near */ goto finish_visit;
check_origin_tile:
  /* @casm branch=near */ if (/* @casm form=or */ get_european_at_tile(origin_x, origin_y) >= 0) goto finish_visit;
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint8_t own = ovl15_unit_owner_by_offset[uoff];
    int16_t own_w = (int16_t)own & NATION_INDEX_MASK;
    unit_owner = own_w;
  }
  ax_val = find_or_report_unit_at_tile(target_x, target_y);
  unit_index = ax_val;
  if (unit_owner >= EUROPEAN_NATION_COUNT) goto native_wagon;
  {
    int16_t uoff = ax_val * UNIT_STRIDE;
#ifdef __CASM__
    if (ovl15_unit_type_by_offset[uoff] == UNIT_TYPE_WAGON_TRAIN) goto european_wagon;
#else
    if (ax_val >= 0 && ovl15_unit_type_by_offset[uoff] == UNIT_TYPE_WAGON_TRAIN) goto european_wagon;
#endif
  }
  /* @casm branch=near */ goto finish_visit;
european_wagon:
  wagon_unit = acting_unit;
  direction_offset ^= DIR_OPPOSITE_XOR;
  if (unit_index >= 0) goto resolve_visit_coordinates;
  goto finish_visit;
native_wagon:
  if (/* @casm form=or */ ax_val < 0) goto find_target_colony;
  {
    int16_t uoff = ax_val * UNIT_STRIDE;
    if (ovl15_unit_type_by_offset[uoff] != UNIT_TYPE_WAGON_TRAIN) goto find_target_colony;
  }
  wagon_unit = ax_val;
find_target_colony:
  colony_index = find_colony_at_coords_validated(target_x, target_y);
  unit_index = acting_unit;
resolve_visit_coordinates:
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint16_t tx = ovl15_unit_x_by_offset[uoff];
    origin_x = tx;
    /* @casm loc=cx form=sub-zero */ uint16_t ty = ovl15_unit_y_by_offset[uoff];
    origin_y = ty;
    si_val = direction_offset;
    dx_val = tx;
    int16_t ddx = x_offsets[si_val];
    dx_val += ddx;
    target_x = dx_val;
    int16_t ddy = y_offsets[si_val];
    ty += ddy;
    target_y = ty;
    if (ovl15_unit_colony_by_offset[uoff] >= 0) goto read_village_alarm;
  }
  /* @casm branch=near */ goto finish_visit;
read_village_alarm:
  set_colony_by_route((int8_t)Unit[unit_index].colony_id);
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ((uint8_t *)current_tribe);
    ax_val = *(int16_t *)(row + noff + 0xa);
    cargo_value = ax_val;
    saved_nation_offset = noff;
#ifndef __CASM__
    (void)saved_nation_offset;
#endif
    if (ax_val < 0x80) goto clear_village_alarm;
    ax_val = 1;
    /* @casm branch=short pad=nop */ goto store_village_alarm;
clear_village_alarm:
    /* @casm form=sub-zero */ ax_val = 0;
store_village_alarm:
    village_angry = ax_val;
    if (relationship_value >= TRIBE_RELATION_HOSTILE_THRESHOLD) {
      ax_val = 1;
    } else {
      /* @casm form=sub-zero */ ax_val = 0;
    }
    nation_hostile = ax_val;
    uint8_t *crow = ovl15_native_nation_bytes;
    if (*(int16_t *)(crow + noff + 0x2e) == 1) {
      village_angry = 1;
    }
    if (/* @casm form=or */ ax_val == 0) goto compare_alarm;
    /* @casm branch=near */ goto finish_visit;
compare_alarm:
    if (village_angry == ax_val) goto roll_visit_response;
  }
  ax_val = random_in_range(1, 128);
  random_choice = ax_val;
  cx_val = cargo_value;
  cx_val -= 0x80;
  if (ax_val >= cx_val) goto roll_visit_response;
  /* @casm branch=near */ goto finish_visit;
roll_visit_response:
  ax_val = random_in_range(1, 328);
  random_choice = ax_val;
  cx_val = relationship_value;
  cx_val -= 25;
  if (cx_val < 0) {
    /* @casm form=sub-zero */ cx_val = 0;
  }
  cx_val <<= 2;
  cx_val += cargo_value;
  if (cx_val > ax_val) goto clear_friendly_roll;
  ax_val = 1;
  /* @casm branch=short pad=nop */ goto store_friendly_roll;
clear_friendly_roll:
  /* @casm form=sub-zero */ ax_val = 0;
store_friendly_roll:
  friendly_roll_succeeded = ax_val;
  friendly_visit = ax_val;
  if (village_angry != 0) goto reject_friendly_visit;
  if (nation_hostile == 0) goto check_friendly_limit;
reject_friendly_visit:
  friendly_visit = 0;
check_friendly_limit:
  if (friendly_visit != 0) {
    if (relationship_value >= 50) {
      friendly_visit = 0;
      {
        int16_t noff = nation;
        noff <<= 1;
        uint8_t *row = ovl15_native_nation_bytes;
        *(int16_t *)(row + noff + 0x2e) = 2;
      }
    }
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto compute_native_trade_demand;
  if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto compute_native_trade_demand;
  if (colony_index < 0) goto compute_native_trade_demand;
  update_viewport_position(target_x, target_y, 0);
  animate_unit_movement(acting_unit, 192, -1, origin_x, origin_y, target_x, target_y);
  set_active_unit_inner_18BAA(target_x, target_y, 2, 2, 1);
  ax_val = random_in_range(0, 8);
  if (/* @casm form=or */ ax_val != 0) goto compute_native_trade_demand;
  music_track = 5;
  if (/* @casm form=dir-rm */ current_colony_id == (uint16_t)ax_val) {
    music_track = 7;
  }
  if (current_colony_id == 1) {
    music_track = 6;
  }
  set_word_009A(music_track);
compute_native_trade_demand:
  ovl_12_thunk_2434__far_1A1F_0434();
  ax_val = native_food_demand;
  ax_val -= (*(uint16_t *)native_trade_sell_supply_bytes);
  interaction_result = ax_val;
  if (/* @casm form=or */ ax_val > 0) goto check_food_request;
  /* @casm branch=near */ goto handle_friendly_visit;
check_food_request:
  /* @casm branch=near */ if (nation_hostile != 0) goto handle_friendly_visit;
  /* @casm branch=near */ if (colony_index < 0) goto handle_friendly_visit;
  select_colony(colony_index);
  {
    struct Colony *col = current_colony;
    /* @casm branch=near */ if (col->stock[0] < 75) goto handle_friendly_visit;
    ax_val = col->stock[0];
    ax_val >>= 1;
    food_amount = ax_val;
  }
  /* @casm branch=near */ if (random_in_range(1, 100) > interaction_result) goto handle_friendly_visit;
  report_tile_owner_value(0, get_type_value_b_cached(native_nation));
  {
    ax_val = 1;
    (/* @casm order=rtl */ ovl_23_thunk_0416((handled = ax_val), dos_make_far_ptr(dos_get_ds(), (uint16_t)(/* @casm form=inc */ (casm_ptr_to_ds16(current_colony) + 2)))));
  }
  report_tile_coordinate(0, (int32_t)food_amount);
  {
    struct Colony *col = current_colony;
    report_tile_coordinate(1, (int32_t)col->stock[0]);
  }
  if (nation < EUROPEAN_NATION_COUNT) {
    if (Player[nation].control == PLAYER_CONTROL_HUMAN) {
      {
        int16_t uoff = unit_index * UNIT_STRIDE;
        uint16_t uy = ovl15_unit_y_by_offset[uoff];
        (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
      }
      ax_val = show_native_message(6172, current_colony_id);
      /* @casm branch=short pad=nop2 */ goto store_food_response;
    }
  }
  if (nation != 2) goto default_food_response;
  ax_val = 1;
  /* @casm branch=short pad=nop */ goto store_food_response;
default_food_response:
  ax_val = 2;
store_food_response:
  dialog_result = ax_val;
  if (ax_val == 2) goto grant_food;
  /* @casm branch=near */ goto update_visit_attitude;
grant_food:
  {
    int16_t fa = food_amount;
    struct Colony *col = current_colony;
    col->stock[0] -= fa;
  }
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *trow = ((uint8_t *)current_tribe);
    *(int16_t *)(trow + noff + 0xa) = 0;
    credit_delta = -5;
    if ((trow[3] & 4) == 0) goto test_food_credit;
  }
  credit_delta = -10;
  /* @casm branch=short pad=nop */ goto test_food_credit;
reduce_food_credit:
  credit_delta -= 5;
test_food_credit:
  ax_val = get_2d_table_word(current_colony_id, nation);
  ax_val += credit_delta;
  if (ax_val > 70) goto reduce_food_credit;
  trade_overlay_apply_credit(current_colony_id, nation, credit_delta, 0);
  gave_food = 1;
  if (friendly_visit != 0) goto accept_friendly_visit;
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, (uint8_t)difficulty) != 0) goto finish_visit;
accept_friendly_visit:
  friendly_visit = 1;
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    *(int16_t *)(row + noff + 0x2e) = 2;
  }
  goto handle_friendly_visit;
update_visit_attitude:
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *trow = ((uint8_t *)current_tribe);
    ax_val = *(int16_t *)(trow + noff + 0xa);
    ax_val >>= 1;
    *(int16_t *)(trow + noff + 0xa) += ax_val;
    uint16_t diff = difficulty;
    /* @casm form=inc */ ++diff;
    diff = (int16_t)diff >> 1;
    /* @casm form=inc */ ++diff;
    credit_delta = diff;
    if ((trow[3] & 4) == 0) goto halve_credit_if_friendly;
    diff <<= 1;
    credit_delta = diff;
  }
halve_credit_if_friendly:
  if (friendly_roll_succeeded != 0) {
    credit_delta >>= 1;
  }
  trade_overlay_apply_credit(current_colony_id, native_nation, credit_delta, 0);
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    if (*(int16_t *)(row + noff + 0x2e) != 2) goto check_trade_after_food;
    *(int16_t *)(row + noff + 0x2e) = 0;
  }
check_trade_after_food:
  /* @casm branch=near */ if (friendly_visit != 0) goto finish_visit;

/* Friendly villages may offer converts, food, or other cargo. */
handle_friendly_visit:
  /* @casm branch=near */ if (friendly_visit == 0) goto update_unfriendly_attitude;
  /* @casm branch=near */ if (colony_index < 0) goto finish_visit;
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    *(int16_t *)(row + noff + 0x2e) = 2;
    select_colony(colony_index);
    storage_limit = get_difficulty_multiplier();
    uint8_t *trow = ((uint8_t *)current_tribe);
    *(int16_t *)(trow + noff + 0xa) = 0;
  }
  report_tile_owner_value(0, get_type_value_b_cached(native_nation));
  {
    uint8_t *trow = ((uint8_t *)current_tribe);
    uint8_t m = trow[5];
    /* @casm form=wide-copy */ mission_flags = m;
    int16_t mn = (int16_t)m & NATION_INDEX_MASK;
    if (mn == nation) goto read_conversion_threshold;
  }
  /* @casm branch=near */ goto check_gift_supply;
read_conversion_threshold:
  {
    uint8_t *row = ovl15_native_nation_bytes;
    uint16_t st = row[2];
    /* @casm form=inc */ ++st;
    /* @casm form=inc */ ++st;
    friendly_roll = st;
    if ((mission_flags & 0x10) == 0) goto roll_conversion;
    st <<= 1;
    friendly_roll = st;
  }
roll_conversion:
  if (random_in_range(0, 15) >= friendly_roll) goto check_gift_supply;
  if (nation < EUROPEAN_NATION_COUNT) {
    if (Player[nation].control == PLAYER_CONTROL_HUMAN) {
      {
        uint16_t cname = casm_ptr_to_ds16(current_colony);
        /* @casm form=inc */ ++cname;
        /* @casm form=inc */ ++cname;
        ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), cname));
      }
      show_native_message(6186, current_colony_id);
    }
  }
  {
    uint8_t *col = (uint8_t *)current_colony;
    uint16_t cy = col[1];
    ax_val = (create_unit(0, col[0x1a], col[0], cy));
    unit_index = ax_val;
    if (/* @casm form=or */ ax_val >= 0) goto initialize_convert;
  }
  /* @casm branch=near */ goto finish_visit;
initialize_convert:
  {
    int16_t uoff = ax_val * UNIT_STRIDE;
    ovl15_unit_field_17_by_offset[uoff] = 0x1b;
  }
  goto mark_handled;
check_gift_supply:
  ax_val = native_food_demand;
  if ((int16_t)(*(uint16_t *)native_trade_sell_supply_bytes) <= ax_val) goto reset_gift_scores;
  if (gave_food != 0) goto reset_gift_scores;
  {
    struct Colony *col = current_colony;
    if (col->stock[0] > 25) goto reset_gift_scores;
    ax_val = 75;
    ax_val -= col->stock[0];
    food_amount = ax_val;
    report_tile_coordinate(0, (int32_t)ax_val);
  }
  {
    int16_t fa = food_amount;
    struct Colony *col = current_colony;
    col->stock[0] += fa;
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto mark_handled;
  /* @casm branch=near */ if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto mark_handled;
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint16_t uy = ovl15_unit_y_by_offset[uoff];
    (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
  }
  (/* @casm form=shared-call order=rtl */ show_native_message(0x1839, current_colony_id));
  /* @casm branch=near pad=nop */ goto mark_handled;
reset_gift_scores:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (*(uint16_t *)native_trade_sell_supply_bytes) = zero;
    cargo_index = zero;
  }
  /* @casm loop=bottom-test */ while (cargo_index < 16) {
    {
      uint8_t ci_b = (uint8_t)cargo_index;
      si_val = cargo_index;
      cargo_order[si_val] = ci_b;
      ax_val = storage_limit;
      ax_val -= 10;
      si_val <<= 1;
      uint8_t *col = (uint8_t *)current_colony;
      if (*(int16_t *)(col + si_val + 0x9a) <= ax_val) goto next_gift_cargo;
      *(int16_t *)(native_trade_sell_supply_bytes + si_val) = 1;
    }
next_gift_cargo:
    /* @casm form=inc */ ++cargo_index;
  }
  {
    uint8_t *order_address = cargo_order;
    (/* @casm order=rtl */ sorted_insert_words(16, casm_ptr_to_ds16(native_trade_sell_supply_bytes), dos_get_ds(), casm_ptr_to_ds16(order_address), dos_get_ss()));
  }
  random_choice = random_in_range(1, 3);
  do {
    candidate_accepted = 1;
    {
#ifdef __CASM__
      uint8_t *endp = (uint8_t *)&music_track;
      endp -= random_choice;
      ax_val = (int8_t)*endp;
#else
      ax_val = (random_choice >= 1 && random_choice <= 16) ? (int8_t)cargo_order[16 - random_choice] : 0;
#endif
      selected_cargo = ax_val;
      if (ax_val != 7) goto reject_unavailable_gift;
      uint8_t *row = ovl15_native_nation_bytes;
      if (row[2] >= 2) goto reject_unavailable_gift;
      candidate_accepted = 0;
reject_unavailable_gift:
      if (/* @casm form=or */ ax_val != 0) goto next_gift_candidate;
      candidate_accepted = ax_val;
    }
next_gift_candidate:
    if (candidate_accepted == 0) {
      /* @casm form=inc */ ++random_choice;
    }
  } while (candidate_accepted == 0);
  ax_val = 100;
  {
    uint8_t *col = (uint8_t *)current_colony;
    /* @casm loc=cx form=sub-zero */ uint16_t cown = col[0x1a];
    si_val = cown;
    si_val <<= 4;
    bx_val = selected_cargo;
    /* @casm loc=cx */ int16_t denom = (int16_t)((uint16_t)ovl15_trade_price_by_offset[bx_val + si_val]);
    /* @casm form=inc */ ++denom;
    ax_val = ax_val / denom;
    uint8_t *sp = native_trade_sell_supply_end;
    cx_val = random_choice;
    cx_val <<= 1;
    sp -= cx_val;
    cx_val = *(int16_t *)sp;
    cx_val += 5;
    if (ax_val > cx_val) {
      ax_val = cx_val;
    }
    if (ax_val > 100) {
      ax_val = 100;
    }
    if (ax_val < 5) {
      ax_val = 5;
    }
    cx_val = storage_limit;
    si_val = bx_val;
    si_val <<= 1;
    uint8_t *col2 = (uint8_t *)current_colony;
    cx_val -= *(int16_t *)(col2 + si_val + 0x9a);
    if (ax_val > cx_val) {
      ax_val = cx_val;
    }
    if (ax_val < 2) {
      ax_val = 2;
    }
    choice = ax_val;
    {
      /* @casm loc=ax form=lea */ uint8_t *cn = col2 + 2;
      ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), casm_ptr_to_ds16(cn)));
    }
    report_tile_coordinate(0, (int32_t)choice);
    (/* @casm order=rtl */ report_tile_owner_value(2, *(uint16_t *)(((uint8_t *)cargo_resource_names) + si_val)));
    ax_val = choice;
    uint8_t *col3 = (uint8_t *)current_colony;
    *(int16_t *)(col3 + si_val + 0x9a) += ax_val;
  }
  /* @casm branch=near */ if (nation >= EUROPEAN_NATION_COUNT) goto mark_handled;
  /* @casm branch=near */ if (Player[nation].control != PLAYER_CONTROL_HUMAN) goto mark_handled;
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    uint16_t uy = ovl15_unit_y_by_offset[uoff];
    (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
  }
  (/* @casm form=shared-call order=rtl */ show_native_message(0x1848, current_colony_id));
  /* @casm branch=near pad=nop */ goto mark_handled;


/* Choose the most valuable trade good offered by the colony. */
consider_cargo_trade:
  /* @casm branch=near */ if (colony_index < 0) goto check_wagon_visit;
  select_colony(colony_index);
  selected_cargo = -1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    best_score = zero;
    cargo_index = zero;
  }
  goto test_trade_cargo;
score_trade_cargo:
  {
    si_val = cargo_index;
    si_val <<= 1;
    uint8_t *col = (uint8_t *)current_colony;
    ax_val = *(int16_t *)(col + si_val + 0x9a);
    if (ax_val > 100) {
      ax_val = 100;
    }
    score_factor = ax_val;
    si_val = nation;
    si_val <<= 4;
    bx_val = cargo_index;
    uint16_t pr = ovl15_trade_price_by_offset[bx_val + si_val];
    candidate_score = pr;
    if (bx_val != 8) goto check_special_cargo;
    uint8_t *row = ovl15_native_nation_bytes;
    ax_val = (int8_t)row[8];
    ax_val -= candidate_score;
    ax_val = -ax_val;
    ax_val += 10;
    candidate_score = ax_val;
  }
check_special_cargo:
  if (cargo_index == CARGO_MUSKETS) {
    ax_val = random_in_range(1, 4);
    {
      uint8_t *row = ovl15_native_nation_bytes;
      /* @casm loc=cx form=sub-zero */ uint16_t st = row[2];
      ax_val -= st;
      /* @casm loc=cx */ uint16_t diff_word = ((uint16_t)difficulty);
      ax_val += diff_word;
      ax_val += 4;
      candidate_score += ax_val;
    }
  }
  ax_val = candidate_score;
  ax_val *= score_factor;
  weighted_score = ax_val;
#ifndef __CASM__
  (void)weighted_score;
#endif
  if (ax_val > best_score) {
    best_score = ax_val;
    selected_cargo = cargo_index;
    choice = score_factor;
  }
  /* @casm form=inc */ ++cargo_index;
test_trade_cargo:
  /* @casm branch=near */ if (cargo_index < 16) goto score_trade_cargo;
  /* @casm branch=near */ if (selected_cargo < 0) goto skip_colony_trade;
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    *(int16_t *)(row + noff + 0x2e) = 1;
  }
  {
    uint16_t diff = difficulty;
    /* @casm form=inc */ ++diff;
    ax_val = random_in_range(0, diff);
    if (/* @casm form=or */ ax_val != 0) goto show_trade_request;
  }
  choice >>= 1;
show_trade_request:
  report_tile_owner_value(0, get_type_value_b_cached(nation));
  report_tile_owner_value(1, get_type_value_b_cached(native_nation));
  (/* @casm order=rtl */ report_tile_owner_value(2, cargo_resource_names[selected_cargo]));
  {
    uint16_t cname = casm_ptr_to_ds16(current_colony);
    /* @casm form=inc */ ++cname;
    /* @casm form=inc */ ++cname;
    ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), cname));
  }
  report_tile_coordinate(0, (int32_t)choice);
  if (nation < EUROPEAN_NATION_COUNT) {
    if (Player[nation].control == PLAYER_CONTROL_HUMAN) {
      music_track = 5;
      if (current_colony_id == 0) {
        music_track = 7;
      }
      if (current_colony_id == 1) {
        music_track = 6;
      }
      set_music_track_with_notify(music_track);
      {
        int16_t uoff = unit_index * UNIT_STRIDE;
        uint16_t uy = ovl15_unit_y_by_offset[uoff];
        (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
      }
      dialog_result = show_native_message(6246, current_colony_id);
      goto evaluate_trade_response;
    }
  }
  dialog_result = 2;
  if (selected_cargo == CARGO_MUSKETS) {
    dialog_result = 1;
  }
  ax_val = (/* @casm order=rtl */ get_unit_type_capability(find_or_report_unit_at_tile(target_x, target_y), CHAIN_QUERY_NONSHIP_ATTACK_COUNT));
  if (/* @casm form=or */ ax_val == 0) goto evaluate_trade_response;
  dialog_result = 1;
evaluate_trade_response:
  /* @casm branch=near */ if (dialog_result != 2) goto update_native_attitude;
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *trow = ((uint8_t *)current_tribe);
    *(int16_t *)(trow + noff + 0xa) = 0;
  }
  ax_val = best_score;
  ax_val <<= 2;
  ax_val = ax_val / -100;
  credit_delta = ax_val;
  /* @casm branch=short pad=nop */ goto test_trade_credit;
reduce_trade_credit:
  credit_delta -= 5;
test_trade_credit:
  ax_val = get_2d_table_word(current_colony_id, nation);
  ax_val += credit_delta;
  if (ax_val > 70) goto reduce_trade_credit;
  trade_overlay_apply_credit(current_colony_id, nation, credit_delta, 0);
  {
    ax_val = choice;
    si_val = selected_cargo;
    si_val <<= 1;
    uint8_t *col = (uint8_t *)current_colony;
    *(int16_t *)(col + si_val + 0x9a) -= ax_val;
  }
  if (selected_cargo != CARGO_MUSKETS) goto check_horse_trade;
  if (/* @casm form=or */ unit_type_check_b(unit_index) != 0) goto add_native_muskets;
  {
    int16_t uoff = unit_index * UNIT_STRIDE;
    /* @casm form=inc */ ++ovl15_unit_type_by_offset[uoff];
  }
  goto check_horse_trade;
add_native_muskets:
  {
    uint8_t *row = ovl15_native_nation_bytes;
    /* @casm form=inc */ ++row[7];
  }
check_horse_trade:
  /* @casm branch=near */ if (selected_cargo != CARGO_HORSES) goto mark_handled;
  if (/* @casm form=or */ unit_type_check_a(unit_index) == 0) {
    Unit[unit_index].type += 2;
  } else {
    {
      uint8_t *row = ovl15_native_nation_bytes;
      *(int16_t *)(row + 0xa) += 50;
    }
  }
  {
    uint8_t *row = ovl15_native_nation_bytes;
    /* @casm form=inc */ ++row[8];
  }
  goto mark_handled;
skip_colony_trade:
  colony_index = -1;
update_unfriendly_attitude:
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *row = ovl15_native_nation_bytes;
    if (*(int16_t *)(row + noff + 0x2e) == 2) goto show_unfriendly_message;
    /* @casm branch=near */ if (colony_index >= 0) goto consider_cargo_trade;
    /* @casm branch=near */ if (wagon_unit >= 0) goto consider_cargo_trade;
show_unfriendly_message:
    if (nation < EUROPEAN_NATION_COUNT) {
      if (Player[nation].control == PLAYER_CONTROL_HUMAN) {
        report_tile_owner_value(0, get_type_value_b_cached(native_nation));
        report_tile_owner_value(1, get_type_value_a_cached(nation));
        show_native_message(6232, current_colony_id);
      }
    }
    {
      int16_t noff2 = nation;
      noff2 <<= 1;
      uint8_t *trow = ((uint8_t *)current_tribe);
      *(int16_t *)(trow + noff2 + 0xa) = 0;
    }
    /* @casm branch=near pad=nop */ goto finish_visit;

/* Handle the wagon train interaction if one is present. */
check_wagon_visit:
    /* @casm branch=near */ if (wagon_unit < 0) goto finish_visit;
    {
      int16_t noff3 = nation;
      noff3 <<= 1;
      *(int16_t *)(row + noff3 + 0x2e) = 1;
    }
  }
  selected_cargo = get_sorted_pos(wagon_unit, 0);
  choice = get_nibble(wagon_unit, 0);
  report_tile_owner_value(0, get_type_value_b_cached(nation));
  report_tile_owner_value(1, get_type_value_b_cached(native_nation));
  (/* @casm order=rtl */ report_tile_owner_value(2, cargo_resource_names[selected_cargo]));
  report_tile_coordinate(0, (int32_t)choice);
  /* @casm branch=near */ if (nation < EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ if (Player[nation].control == PLAYER_CONTROL_HUMAN) {
      music_track = 5;
      if (current_colony_id == 0) {
        music_track = 7;
      }
      if (current_colony_id == 1) {
        music_track = 6;
      }
      set_music_track_with_notify(music_track);
      update_viewport_position(target_x, target_y, 0);
      animate_unit_movement(acting_unit, 192, -1, origin_x, origin_y, target_x, target_y);
      set_active_unit_inner_18BAA(target_x, target_y, 2, 2, 1);
      {
        int16_t uoff = unit_index * UNIT_STRIDE;
        uint16_t uy = ovl15_unit_y_by_offset[uoff];
        (/* @casm order=rtl */ call_draw_self_rect(ovl15_unit_x_by_offset[uoff], uy));
      }
      dialog_result = show_native_message(6257, current_colony_id);
      /* @casm branch=short pad=nop */ goto evaluate_wagon_response;
    }
  }
  dialog_result = 1;
evaluate_wagon_response:
  if (dialog_result != 1) goto update_native_attitude;
  {
    si_val = nation;
    si_val <<= 4;
    bx_val = selected_cargo;
    uint16_t pr = ovl15_trade_price_by_offset[bx_val + si_val];
    ax_val = (int16_t)pr * choice;
    ax_val <<= 2;
    ax_val = ax_val / -100;
    credit_delta = ax_val;
    /* @casm loc=cx form=sub-zero */ int16_t zero_c = 0;
    si_val = nation;
    si_val <<= 1;
    uint8_t *trow = ((uint8_t *)current_tribe);
    *(int16_t *)(trow + si_val + 0xa) = zero_c;
    (trade_overlay_apply_credit(current_colony_id, nation, ax_val, zero_c));
    (/* @casm form=shared-call order=rtl */ sorted_list_reindex(wagon_unit, 0));
    /* @casm branch=near pad=nop */ goto mark_handled;
  }
update_native_attitude:
  {
    int16_t noff = nation;
    noff <<= 1;
    uint8_t *trow = ((uint8_t *)current_tribe);
    *(int16_t *)(trow + noff + 0xa) += 0x80;
  }
mark_handled:
  handled = 1;
finish_visit:
  if (handled == 0) goto return_handled;
  {
    uint8_t owner = Unit[acting_unit].owner;
    owner &= NATION_INDEX_MASK;
    if (owner < (uint8_t)4) goto return_handled;
  }
  update_unit_field_02(acting_unit);
return_handled:
  return handled;
}

/* Build a localized diplomatic message with a great-power suffix. */
/* @casm-func addr=0x102A seg=0x0000 size=103 cc=far-caller locals="uint8_t message_buffer[80], int16_t line_cursor, uint8_t *message_text" label=ovl_15_thunk_2618 pad-after=1 */
void append_great_message(int16_t field, uint8_t *suffix, int16_t line_index) {
  uint8_t message_buffer[80];
  int16_t line_cursor;
  uint8_t *message_text;
  uint8_t *frame_address;
  int16_t lookup_result;
  int16_t threshold;
  frame_address = message_buffer;
  message_text = frame_address;
  (/* @casm order=rtl */ crt_strcpy(frame_address, dialog_key_great_187e));
  crt_strcat(message_buffer, suffix);
  lookup_result = lookup_dialog_message(casm_ptr_to_ds16(dialog_key_game_087c), casm_ptr_to_ds16(message_buffer));
  if (/* @casm form=or */ lookup_result != 0) goto append_text;
  line_cursor = lookup_result;
  /* @casm branch=short pad=nop */ goto test_line;
next_line:
  message_text = (uint8_t *)ovl_24_thunk_191C__far_191F_091C();
  /* @casm form=inc */ ++line_cursor;
test_line:
  threshold = line_index;
  if (line_cursor <= threshold) goto next_line;
append_text:
  (/* @casm order=rtl */ append_far_dialog_text(field, casm_ptr_to_ds16(message_text), dos_get_ds()));
  ovl_24_thunk_1FB8__far_191F_0FB8();
  return;
}

/* Append the appropriate meekness text to a diplomatic message. */
/* @casm-func addr=0x1092 seg=0x0000 size=89 cc=far-caller locals="uint8_t message_buffer[80], int16_t line_count, int16_t line_cursor, uint8_t *message_text" label=ovl_15_thunk_2642 pad-after=1 */
void append_meekness_message(int16_t field, int16_t variant) {
  uint8_t message_buffer[80];
  int16_t line_count;
  int16_t line_cursor;
  uint8_t *message_text;
  uint8_t *frame_address;
  int16_t lookup_result;
  int16_t count;
  int16_t threshold;
  frame_address = message_buffer;
  message_text = frame_address;
  lookup_result = lookup_dialog_message(casm_ptr_to_ds16(dialog_key_game_087c), casm_ptr_to_ds16(dialog_key_meekness_1884));
  if (/* @casm form=or */ lookup_result != 0) goto append_text;
  count = (-(int16_t)((uint16_t)variant < 1)) & 1;
  /* @casm form=inc */ ++count;
  line_count = count;
  line_cursor = 0;
  goto test_line;
next_line:
  message_text = (uint8_t *)ovl_24_thunk_191C__far_191F_091C();
  /* @casm form=inc */ ++line_cursor;
test_line:
  threshold = line_cursor;
  if (line_count > threshold) goto next_line;
append_text:
  (/* @casm order=rtl */ append_far_dialog_text(field, casm_ptr_to_ds16(message_text), dos_get_ds()));
  ovl_24_thunk_1FB8__far_191F_0FB8();
  return;
}

/* Assess whether a nation has the strength and incentive to confront another. */
/* @casm-func addr=0x10EC seg=0x0000 size=484 cc=far-caller save-regs=si locals="int16_t contested_regions, int16_t their_strength_sum, int16_t our_strength_sum, int16_t scan_index, int16_t relation_score, int16_t viewed_nation" label=ovl_15_thunk_267A */
int16_t evaluate_nation_relationship(int16_t nation, int16_t other_nation) {
  int16_t contested_regions;
  int16_t their_strength_sum;
  int16_t our_strength_sum;
  int16_t scan_index;
  int16_t relation_score;
  int16_t viewed_nation;
  {
    uint8_t primary_nation = (uint8_t)display_lookup_primary_index;
    if (/* @casm form=dir-rm */ last_ranked_nation != primary_nation) goto check_turn_and_population;
  }
reject_relationship:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    /* @casm pad=nop */ return zero;
  }
check_turn_and_population:
  {
    if ((int16_t)turn < 40) goto reject_relationship;
    int16_t nation_offset = nation;
    if (ovl15_colony_population_by_offset[nation_offset] >= 8) goto check_viewed_nation;
    nation_offset = other_nation;
    if (ovl15_colony_population_by_offset[nation_offset] < 8) goto reject_relationship;
  }
check_viewed_nation:
  {
    int16_t copied_value = display_lookup_primary_index;
    viewed_nation = copied_value;
    if ((Nation[nation].flags & DIPLOMACY_NATION_INDEPENDENT) != 0) goto reject_relationship;
    if ((Nation[other_nation].flags & DIPLOMACY_NATION_INDEPENDENT) != 0) goto reject_relationship;
    copied_value = colony_flag_byte_get(nation, copied_value);
    uint8_t flags = (uint8_t)copied_value;
    flags &= DIPLOMACY_TREATY_STATUS_MASK;
    if (flags != DIPLOMACY_CONTACT_FLAG) goto check_other_nation_strength;
  }
  {
    int16_t offset = nation;
    offset <<= 1;
    uint16_t threshold = (*(uint16_t *)(((uint8_t *)ovl15_nation_attack_total) + offset));
    offset = viewed_nation;
    offset <<= 1;
    if ((*(uint16_t *)(((uint8_t *)ovl15_nation_attack_total) + offset)) > threshold) goto reject_relationship;
  }
  {
    int16_t offset = nation;
    uint8_t threshold = ovl15_nation_colonists[offset];
    offset = viewed_nation;
    if (ovl15_nation_colonists[offset] > threshold) goto reject_relationship;
  }
check_other_nation_strength:
  {
    uint8_t flags = (uint8_t)colony_flag_byte_get(other_nation, viewed_nation);
    flags &= DIPLOMACY_TREATY_STATUS_MASK;
    if (flags != DIPLOMACY_CONTACT_FLAG) goto count_existing_wars;
  }
  {
    int16_t offset = other_nation;
    offset <<= 1;
    uint16_t threshold = (*(uint16_t *)(((uint8_t *)ovl15_nation_attack_total) + offset));
    offset = viewed_nation;
    offset <<= 1;
    /* @casm branch=near */ if ((*(uint16_t *)(((uint8_t *)ovl15_nation_attack_total) + offset)) > threshold) goto reject_relationship;
  }
  {
    int16_t offset = nation;
    uint8_t threshold = ovl15_nation_colonists[offset];
    offset = viewed_nation;
    /* @casm branch=near */ if (ovl15_nation_colonists[offset] > threshold) goto reject_relationship;
  }
count_existing_wars:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    relation_score = zero;
    scan_index = zero;
    /* @casm branch=short pad=nop */ goto test_relationship_scan;
  }
scan_war_relationship:
  {
    uint16_t threshold = nation;
    if ((uint16_t)scan_index == threshold) goto next_relationship;
    threshold = other_nation;
    if ((uint16_t)scan_index == threshold) goto next_relationship;
    uint8_t flags = (uint8_t)colony_flag_byte_get(nation, scan_index);
    flags &= DIPLOMACY_TREATY_STATUS_MASK;
    if (flags != DIPLOMACY_CONTACT_FLAG) goto next_relationship;
  }
  {
    /* @casm form=inc */ ++relation_score;
  }
next_relationship:
  {
    /* @casm form=inc */ ++scan_index;
  }
test_relationship_scan:
  {
    if (scan_index < EUROPEAN_NATION_COUNT) goto scan_war_relationship;
    uint8_t flags = (uint8_t)colony_flag_byte_get(nation, other_nation);
    flags &= DIPLOMACY_TREATY_STATUS_MASK;
    if (flags == DIPLOMACY_CONTACT_FLAG) goto initialize_region_balance;
  }
  {
    /* @casm form=inc */ ++relation_score;
  }
initialize_region_balance:
  {
    int16_t record_offset = nation;
    int16_t copied_offset = record_offset;
    record_offset <<= 1;
    record_offset += copied_offset;
    int16_t modifier = (int16_t)(int8_t)((uint8_t *)ovl15_nation_personality)[record_offset];
    relation_score -= modifier;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    contested_regions = zero;
    our_strength_sum = zero;
    int16_t initial_value = 1;
    their_strength_sum = initial_value;
    scan_index = initial_value;
    goto test_region_scan;
  }
scan_contested_region:
  {
    int16_t index = nation;
    index <<= 4;
    index += scan_index;
    if (ovl15_region_colonies_by_offset[index] == 0) goto compare_region_strength;
    uint8_t combat_strength = ovl15_region_units_by_offset[index];
    int16_t total_strength = (uint8_t)(combat_strength >> 1);
    /* @casm loc=cx */ int16_t support_word = ovl15_region_land_attack_by_offset[index] >> 1;
    total_strength += support_word;
    int16_t other_index = other_nation;
    other_index <<= 4;
    int16_t offset_index = scan_index;
    /* @casm loc=cx */ int16_t other_strength = (int16_t)((uint16_t)ovl15_region_land_attack_by_offset[offset_index + other_index]);
    if (total_strength >= other_strength) goto compare_region_strength;
  }
  {
    /* @casm branch=near */ goto reject_relationship;
  }
compare_region_strength:
  {
    int16_t offset = nation;
    offset <<= 4;
    int16_t index = scan_index;
    if (ovl15_region_land_attack_by_offset[index + offset] == 0) goto next_region;
    int16_t other_offset = other_nation;
    other_offset <<= 4;
    index += other_offset;
    if (ovl15_region_units_by_offset[index] == 0) goto next_region;
    other_offset = index;
    index = scan_index;
    uint16_t strength = (uint8_t)ovl15_region_land_attack_by_offset[index + offset];
    our_strength_sum += strength;
    index = other_offset;
    strength = (uint8_t)ovl15_region_land_attack_by_offset[index];
    /* @casm loc=dx */ int16_t amount = (uint8_t)ovl15_region_units_by_offset[index];
    amount += strength;
    amount >>= 1;
    their_strength_sum += amount;
    offset += 0x94e6;
    contested_regions += offset;
  }
next_region:
  {
    /* @casm form=inc */ ++scan_index;
  }
test_region_scan:
  {
    /* @casm branch=near */
    if (scan_index < 15) goto scan_contested_region;
  }
evaluate_strength_ratio:
  {
    int16_t ratio = our_strength_sum;
    ratio <<= 2;
    ratio = ratio / their_strength_sum;
    /* @casm loc=cx */ int16_t threshold = relation_score;
    threshold += 4;
    if (ratio >= threshold) goto accept_relationship;
  }
  {
    /* @casm branch=near */
    if (contested_regions != 0) goto reject_relationship;
  }
accept_relationship:
  {
    return 1;
  }
}

/* Clear orders of units near settlements belonging to the native nation. */
/* @casm-func addr=0x12D0 seg=0x0000 size=224 cc=far-caller locals="int16_t unused_frame_word_a, int16_t unused_frame_word_b, int16_t adjacent_native, int16_t direction_index, int16_t unit_x, int16_t unit_y, int16_t unit_index" label=ovl_15_thunk_260A */
void clear_orders_near_native_nation(int16_t native_nation, int16_t unit_owner) {
  int16_t unused_frame_word_a; /* Reserved original frame word. */
  int16_t unused_frame_word_b; /* Reserved original frame word. */
  int16_t adjacent_native;
  int16_t direction_index;
  int16_t unit_x;
  int16_t unit_y;
  int16_t unit_index;
  int16_t record_offset;
  uint16_t type_copy;
  uint16_t unit_offset;
  int16_t nation_at_tile;
  int16_t threshold;
  uint8_t owner;
  uint16_t unit_type;
  int16_t coordinate_offset;
  uint16_t tile_x;
  /* @casm loc=cx */ uint16_t tile_y;
  unit_index = 0;
  /* @casm branch=short pad=nop */ goto test_unit;
next_direction:
  if (direction_index >= DIR_COUNT) goto test_adjacent;
  record_offset = direction_index;
  nation_at_tile = (/* @casm order=rtl */ get_indian_nation_at_tile((int16_t)x_offsets[record_offset] + unit_x, (int16_t)y_offsets[record_offset] + unit_y));
  if (nation_at_tile == native_nation) {
    adjacent_native = 1;
  }
  /* @casm form=inc */ ++direction_index;
test_direction:
  if (adjacent_native == 0) goto next_direction;
test_adjacent:
  if (adjacent_native == 0) goto increment_unit;
  unit_offset = unit_index * UNIT_STRIDE;
  if (ovl15_unit_order_by_offset[unit_offset] == 5) goto clear_order;
  if (ovl15_unit_order_by_offset[unit_offset] != 6) goto increment_unit;
clear_order:
  Unit[unit_index].order = 0;
increment_unit:
  /* @casm form=inc */ ++unit_index;
test_unit:
  threshold = unit_count;
  if (unit_index >= threshold) goto finish;
  owner = Unit[unit_index].owner;
  owner &= NATION_INDEX_MASK;
  if (owner != (uint8_t)unit_owner) goto increment_unit;
  unit_offset = unit_index * UNIT_STRIDE;
  if (ovl15_unit_type_by_offset[unit_offset] < UNIT_TYPE_SHIP_MIN) goto check_attack;
  if (ovl15_unit_type_by_offset[unit_offset] <= 18) goto increment_unit;
check_attack:
  unit_type = (uint8_t)Unit[unit_index].type;
  type_copy = unit_type;
  unit_type <<= 1;
  unit_type += type_copy;
  unit_type <<= 1;
  unit_type += type_copy;
  unit_type <<= 1;
  if (ovl15_attack_base_by_offset[unit_type] <= 1) goto increment_unit;
  coordinate_offset = unit_index * UNIT_STRIDE;
  tile_x = ovl15_unit_x_by_offset[coordinate_offset];
  unit_x = tile_x;
  tile_y = ovl15_unit_y_by_offset[coordinate_offset];
  unit_y = tile_y;
  adjacent_native = 0;
  if (/* @casm form=or */ (check_bounds_2d(tile_x, tile_y)) == 0) goto increment_unit;
  direction_index = 0;
  /* @casm branch=near pad=nop */ goto test_direction;
finish:
  return;
}

/* Update the diplomatic relationship between two nations. */
/* @casm-func addr=0x13B0 seg=0x0000 size=397 cc=far-caller save-regs=si label=ovl_15_thunk_265E pad-after=1 */
void update_diplomatic_relationship(int16_t nation, int16_t other_nation) {
  int16_t sum;
  /* @casm loc=dx */ int16_t remainder;
  uint16_t flags;
  int16_t type_value;
  uint8_t timer_value;
  int16_t table_offset;
  int16_t index;
  /* @casm branch=near */ if (((uint8_t)game_options & 1) != 0) goto finish;
  sum = nation;
  sum += turn;
  sum += other_nation;
  remainder = sum % 3;
  if (/* @casm form=or */ remainder == 0) goto test_flags;
  flags = colony_flag_byte_get(nation, other_nation);
  /* @casm branch=near */ if (((uint8_t)flags & DIPLOMACY_CONTACT_FLAG) != 0) goto finish;
test_flags:
  flags = colony_flag_byte_get(nation, other_nation);
  /* @casm branch=near */ if (((uint8_t)flags & 2) != 0) goto finish;
  flags = colony_flag_byte_get(other_nation, nation);
  /* @casm branch=near */ if (((uint8_t)flags & 2) != 0) goto finish;
  type_value = get_type_value_b_cached(nation);
  report_tile_owner_value(0, type_value);
  type_value = get_type_value_b_cached(other_nation);
  report_tile_owner_value(1, type_value);
  if (/* @casm form=or */ (dispatch_evaluate_nation_relationship(nation, other_nation)) == 0) {
    if (/* @casm form=or */ (dispatch_evaluate_nation_relationship(other_nation, nation)) == 0) {
      flags = colony_flag_byte_get(nation, other_nation);
      /* @casm branch=near */ if (((uint8_t)flags & DIPLOMACY_PEACE_FLAG) != 0) goto finish;
      turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_signtreaty_188d), 2);
      colony_flag_or_set(nation, other_nation, DIPLOMACY_PEACE_FLAG);
      (dispatch_clear_orders_near_native_nation(nation, other_nation));
      (dispatch_clear_orders_near_native_nation(other_nation, nation));
      timer_value = 1;
      table_offset = nation * DIPLOMACY_NATION_STRIDE;
      index = other_nation;
      ovl15_relationship_timer_by_offset[index + table_offset] = timer_value;
      table_offset = index * DIPLOMACY_NATION_STRIDE;
      index = nation;
      ovl15_relationship_timer_by_offset[index + table_offset] = timer_value;
      /* @casm pad=nop */ return;
    }
  }
  flags = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)flags & DIPLOMACY_PEACE_FLAG) != 0) goto test_treaty;
  flags = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)flags & DIPLOMACY_CONTACT_FLAG) != 0) goto finish;
test_treaty:
  flags = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)flags & DIPLOMACY_PEACE_FLAG) == 0) goto declare_war;
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_canceltreaty_1898), 2));
  /* @casm branch=short pad=nop */ goto clear_timer;
declare_war:
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_declarewar_18a5), 2));
clear_timer:
  /* @casm form=sub-zero */ timer_value = 0;
  table_offset = nation * DIPLOMACY_NATION_STRIDE;
  index = other_nation;
  ovl15_relationship_timer_by_offset[index + table_offset] = timer_value;
  table_offset = index * DIPLOMACY_NATION_STRIDE;
  index = nation;
  ovl15_relationship_timer_by_offset[index + table_offset] = timer_value;
  colony_flag_and_clear(index, other_nation, DIPLOMACY_PEACE_FLAG);
finish:
  return;
}
#ifdef __CASM__
/* @casm-stub addr=0x37DF seg=0x0000 cc=far-caller note="Original local far-return veneer at module +0x37DF." */
extern int16_t dispatch_measure_nearby_unit_capabilities(int16_t *owner_out, int16_t *center_strength_out, int16_t *total_strength_out, int16_t target_nation);
#else
#define dispatch_measure_nearby_unit_capabilities measure_nearby_unit_capabilities
#endif
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t crt_lmul_long(int32_t a, int32_t b);
#ifdef __CASM__
/* @casm-mem addr=0x95B2 note="Nation x 16 relation byte table (nation<<4 + slot)." */
extern uint8_t ovl15_region_active_attack_by_offset[];
#else
#define ovl15_region_active_attack_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x95B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9526 note="Nation x 16 relation byte table (nation<<4 + slot)." */
extern uint8_t ovl15_region_colonists_by_offset[];
#else
#define ovl15_region_colonists_by_offset (((uint8_t *)(void *)(g_dos_ds + 0x9526)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x942C note="Per-nation strength byte." */
extern uint8_t ovl15_nation_active_attack[];
#else
#define ovl15_nation_active_attack (((uint8_t *)(void *)(((uint8_t *)(void *)census_active_attack_strength))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9184 note="Per-tribe strength byte." */
extern uint8_t ovl15_native_defense[];
#else
#define ovl15_native_defense (((uint8_t *)(void *)(g_dos_ds + 0x9184)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x925C note="Nation x 19 byte table." */
extern uint8_t ovl15_privateer_count_by_offset[];
#else
#define ovl15_privateer_count_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)census_unit_type_counts) + 0x10)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8394 note="Difficulty-indexed format word table." */
extern uint16_t ovl15_difficulty_names[];
#else
#define ovl15_difficulty_names (((uint16_t *)(void *)(g_dos_ds + 0x8394)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5DE0 note="Colony stock words (colony*101 + cargo)." */
extern int16_t ovl15_colony_stock_words[];
#else
#define ovl15_colony_stock_words (((int16_t *)(void *)(((uint8_t *)(void *)Colony) + 0x9A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Current player Nation record pointer." */
extern struct Nation *ovl15_current_nation;
#else
#define ovl15_current_nation (((struct Nation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883C note="Nation relation flag bytes (nation*316 + other)." */
extern uint8_t ovl15_relation_flags_by_offset[];
#else
#define ovl15_relation_flags_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x34)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883A note="Nation byte at +0x32 (nation*316)." */
extern uint8_t ovl15_departure_x_by_offset[];
#else
#define ovl15_departure_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x32)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x883B note="Nation byte at +0x33 (nation*316)." */
extern uint8_t ovl15_departure_y_by_offset[];
#else
#define ovl15_departure_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x33)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x17E8 note="Dialog key suffix used for the USA variants." */
extern uint8_t dialog_key_usa_17e8[];
#else
#define dialog_key_usa_17e8 (((uint8_t *)(void *)(g_dos_ds + 0x17E8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t ovl15_unit_goto_x_by_offset[];
#else
#define ovl15_unit_goto_x_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t ovl15_unit_goto_y_by_offset[];
#else
#define ovl15_unit_goto_y_by_offset (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1951 */
extern uint8_t dialog_key_war_1951[];
#else
#define dialog_key_war_1951 (((uint8_t *)(void *)(g_dos_ds + 0x1951)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1978 */
extern uint8_t dialog_key_war_1978[];
#else
#define dialog_key_war_1978 (((uint8_t *)(void *)(g_dos_ds + 0x1978)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x19D2 */
extern uint8_t dialog_key_meek_19d2[];
#else
#define dialog_key_meek_19d2 (((uint8_t *)(void *)(g_dos_ds + 0x19D2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C8 note="Per-nation last contact turn words." */
extern int16_t ovl15_last_contact_turn[];
#else
#define ovl15_last_contact_turn (((int16_t *)(void *)(((uint8_t *)(void *)nation_peace_timer))))
#endif
/* Resolve European diplomatic encounters, including demands and treaty choices. */
/* @casm-func addr=0x153E seg=0x0000 size=7151 cc=far-caller save-regs=di,si locals="int16_t target_x, int16_t center_strength, int16_t other_siege_strength, int16_t dialog_result, int16_t jealousy_flag, uint8_t message_buffer[80], int16_t combined_strength, int16_t target_y, int16_t player_siege_present, int16_t nearby_colony, int16_t candidate_cargo_value, int16_t tribute_amount, uint8_t __far *menu, uint8_t descriptor_buffer[20], int16_t unused_frame_word, int16_t adjacent_target_found, int16_t colony_index, int16_t storage_limit, int16_t demand_cargo_qty, int16_t last_contact_turn, int16_t handled, int16_t direction_index, int16_t matched_owner, int16_t initial_wants_war, int16_t relation_delta, int16_t piracy_count, int16_t origin_x, int16_t is_usa, int16_t relationship_flags, int16_t peace_payment, int16_t origin_y, int16_t candidate_index, int16_t adjacent_x, int16_t wants_war, int16_t acting_unit, int16_t adjacent_y, int16_t grudge_flag, int16_t refuse_peace, int16_t player_siege_strength, int16_t selected_index, int16_t candidate_cargo_quantity, int16_t nearby_support, int16_t disposition_score, int16_t encounter_mode, int16_t withdrew_siege, int16_t minimum_cargo_value, int16_t best_cargo_value, int16_t total_strength, int16_t other_colony, int16_t withdrawal_response, int16_t other_nation_index, int16_t region, int16_t player_leverage, int16_t old_peace, int16_t storage_limit_alt, int16_t manly, int16_t saved_high, int16_t saved_low" label=ovl_15_thunk_25FC pad-after=1 */
int16_t handle_diplomatic_encounter(int16_t nation, int16_t other_nation, int16_t unit_index, int16_t direction_offset, int16_t mode) {
  int16_t target_x;
  int16_t center_strength;
  int16_t other_siege_strength;
  int16_t dialog_result;
  int16_t jealousy_flag;
  uint8_t message_buffer[80];
  int16_t combined_strength;
  int16_t target_y;
  int16_t player_siege_present;
  /* @casm init=uninit */ int16_t nearby_colony;
  int16_t candidate_cargo_value;
  int16_t tribute_amount;
  uint8_t __far *menu;
  uint8_t descriptor_buffer[20];
  int16_t unused_frame_word;
  int16_t adjacent_target_found;
  int16_t colony_index;
  /* @casm init=uninit */ int16_t storage_limit;
  /* @casm init=uninit */ int16_t demand_cargo_qty;
  int16_t last_contact_turn;
  int16_t handled;
  int16_t direction_index;
  int16_t matched_owner;
  int16_t initial_wants_war;
  int16_t relation_delta;
  int16_t piracy_count;
  int16_t origin_x;
  int16_t is_usa;
  int16_t relationship_flags;
  int16_t peace_payment;
  int16_t origin_y;
  int16_t candidate_index;
  int16_t adjacent_x;
  int16_t wants_war;
  int16_t acting_unit;
  int16_t adjacent_y;
  int16_t grudge_flag;
  int16_t refuse_peace;
  int16_t player_siege_strength;
  int16_t selected_index;
  int16_t candidate_cargo_quantity;
  int16_t nearby_support;
  int16_t disposition_score;
  int16_t encounter_mode;
  int16_t withdrew_siege;
  int16_t minimum_cargo_value;
  int16_t best_cargo_value;
  int16_t total_strength;
  int16_t other_colony;
  int16_t withdrawal_response;
  int16_t other_nation_index;
  int16_t region;
  int16_t player_leverage;
  int16_t old_peace;
  int16_t storage_limit_alt;
  int16_t manly;
  int16_t saved_high;
  int16_t saved_low;
  int16_t ax_val;
  /* @casm loc=bx init=uninit */ int16_t bx_val;
  /* @casm loc=cx init=uninit */ int16_t cx_val;
  /* @casm loc=dx init=uninit */ int16_t dx_val;
  int16_t si_val;
  int16_t di_val;
  uint8_t al_val;
  /* @casm loc=cl init=uninit */ uint8_t cl_val;
  int32_t tribute;

  selected_index = -1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    handled = zero;
    player_leverage = zero;
    tribute_amount = zero;
    wants_war = zero;
    jealousy_flag = zero;
    manly = zero;
    encounter_mode = zero;
    refuse_peace = zero;
    withdrew_siege = zero;
    is_usa = zero;
    (/* @casm order=rtl */ (menu = (uint8_t __far *)dos_make_far_ptr((uint16_t)zero, (uint16_t)zero)));
  }
  (dispatch_rank_european_nations());
  if (nation >= EUROPEAN_NATION_COUNT) goto handle_ai_encounter;
  if (Player[nation].control == PLAYER_CONTROL_HUMAN) goto check_human_encounter;
handle_ai_encounter:
  (dispatch_update_diplomatic_relationship(nation, other_nation));
  handled = 1;
  /* @casm branch=near pad=nop */ goto finalize_timer;

/* Human encounters are subject to the contact cooldown. */
check_human_encounter:
  /* @casm branch=near */ if (((uint8_t)game_options & 1) != 0) goto finalize_timer;
  ax_val = mode;
  encounter_mode = ax_val;
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) == 0) {
    encounter_mode = 1;
    dispatch_flag_action(10);
  }
  ax_val = ovl15_last_contact_turn[other_nation];
  ax_val += 16;
  if (ax_val <= (int16_t)turn) {
    encounter_mode = 1;
    colony_flag_and_clear(nation, other_nation, 16);
  }
  ax_val = colony_flag_byte_get(nation, other_nation);
  ax_val &= 16;
  relationship_flags = ax_val;
  /* @casm branch=near */ if (encounter_mode == 0) goto finalize_timer;
  ax_val = other_nation;
  if (/* @casm form=or */ ax_val == 0) goto english_contact_music;
  /* @casm form=dec */ --ax_val;
  if (ax_val == 0) goto french_contact_music;
  /* @casm form=dec */ --ax_val;
  if (ax_val == 0) goto spanish_contact_music;
  /* @casm form=dec */ --ax_val;
  if (ax_val == 0) goto dutch_contact_music;
  goto check_independence;
english_contact_music:
  ax_val = 0x8020;
play_contact_sound:
  decode_sound_flags(ax_val);
check_independence:
  if ((Nation[other_nation].flags & DIPLOMACY_NATION_INDEPENDENT) != 0) {
    is_usa = 1;
  }
  turn_overlay_nation_turn_handler(nation);
  last_contact_turn = ovl15_last_contact_turn[other_nation];
  ovl15_last_contact_turn[other_nation] = turn;
  ax_val = 1;
  handled = ax_val;
  region = ax_val;
  /* @casm branch=near pad=nop */ goto test_region_scan;
french_contact_music:
  ax_val = 0x8021;
  /* @casm branch=short pad=nop */ goto play_contact_sound;
spanish_contact_music:
  ax_val = 0x8022;
  /* @casm branch=short pad=nop */ goto play_contact_sound;
dutch_contact_music:
  ax_val = 0x8023;
  /* @casm branch=short pad=nop */ goto play_contact_sound;
zero_colony_threshold:
  /* @casm form=sub-zero */ al_val = 0;
compare_region_balance:
  bx_val <<= 4;
  bx_val += region;
  if (ovl15_region_colonies_by_offset[bx_val] <= al_val) goto check_mutual_attack;
  si_val = nation;
  si_val <<= 4;
  ax_val = bx_val;
  bx_val = region;
  di_val = ax_val;
  al_val = ovl15_region_active_attack_by_offset[bx_val + si_val];
  if (ovl15_region_units_by_offset[di_val] >= al_val) goto check_mutual_attack;
  ax_val = al_val;
  cx_val = ovl15_region_units_by_offset[di_val];
  /* @casm form=inc */ ++cx_val;
  ax_val = ax_val / cx_val;
  cl_val = (uint8_t)-(difficulty < 1);
  cl_val &= 1;
  cl_val += 1;
  ax_val <<= cl_val;
  player_leverage += ax_val;
  /* @casm branch=near pad=nop */ goto next_region;
check_mutual_attack:
  si_val = nation;
  si_val <<= 4;
  bx_val = region;
  if (ovl15_region_active_attack_by_offset[bx_val + si_val] == 0) goto check_threat_to_colonists;
  si_val = other_nation;
  si_val <<= 4;
  if (ovl15_region_active_attack_by_offset[bx_val + si_val] == 0) goto check_threat_to_colonists;
  wants_war = 1;
check_threat_to_colonists:
  si_val = other_nation;
  si_val <<= 4;
  if (ovl15_region_active_attack_by_offset[bx_val + si_val] == 0) goto compute_regional_tribute;
  si_val = nation;
  si_val <<= 4;
  if (ovl15_region_colonists_by_offset[bx_val + si_val] <= 4) goto compute_regional_tribute;
  wants_war = 1;
compute_regional_tribute:
  bx_val = nation;
  bx_val <<= 4;
  bx_val += region;
  if (ovl15_region_colonies_by_offset[bx_val] == 0) goto region_without_player_colony;
  si_val = other_nation;
  si_val <<= 4;
  si_val += region;
  if (ovl15_region_colonies_by_offset[si_val] <= 1) goto region_with_fewer_colonies;
  ax_val = ovl15_region_active_attack_by_offset[si_val];
  cx_val = ovl15_region_active_attack_by_offset[bx_val];
  ax_val -= cx_val;
  goto add_regional_tribute;
region_with_fewer_colonies:
  si_val = other_nation;
  si_val <<= 4;
  bx_val = region;
  ax_val = ovl15_region_active_attack_by_offset[bx_val + si_val];
  goto add_regional_tribute;
region_without_player_colony:
  bx_val = other_nation;
  bx_val <<= 4;
  bx_val += region;
  ax_val = ovl15_region_active_attack_by_offset[bx_val];
  si_val = nation;
  si_val <<= 4;
  cx_val = bx_val;
  bx_val = region;
  dx_val = ovl15_region_active_attack_by_offset[bx_val + si_val];
  ax_val -= dx_val;
  relation_delta = ax_val;
  si_val = cx_val;
  cl_val = (uint8_t)-(ovl15_region_colonies_by_offset[si_val] < 1);
  cl_val &= 1;
  cl_val += 1;
  ax_val >>= cl_val;
add_regional_tribute:
  tribute_amount += ax_val;
next_region:
  /* @casm form=inc */ ++region;
test_region_scan:
  if (region >= 15) goto initialize_siege_scan;
  bx_val = other_nation;
  if (wagon_train_limit_by_nation[bx_val] > 1) goto one_colony_threshold;
  /* @casm branch=near */ goto zero_colony_threshold;
one_colony_threshold:
  al_val = 1;
  /* @casm branch=near pad=nop */ goto compare_region_balance;

/* Measure local military support at the two nations’ colonies. */
initialize_siege_scan:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    other_siege_strength = zero;
    player_siege_strength = zero;
    player_siege_present = zero;
    other_colony = zero;
  }
  /* @casm branch=near pad=nop */ goto test_colony_scan;
scan_colony:
  select_colony(other_colony);
  al_val = (uint8_t)nation;
  bx_val = (int16_t)casm_ptr_to_ds16(current_colony);
  if (/* @casm form=dir-rm */ *(casm_ds_u8_ptr((uint16_t)(bx_val)) + 0x1a) == al_val) goto assess_nearby_support;
  al_val = (uint8_t)other_nation;
  if (/* @casm form=dir-rm */ *(casm_ds_u8_ptr((uint16_t)(bx_val)) + 0x1a) == al_val) goto assess_nearby_support;
  /* @casm branch=near */ goto next_colony;
assess_nearby_support:
#ifdef __CASM__
  nearby_support = (/* @casm form=far order=rtl */ dispatch_measure_nearby_unit_capabilities(casm_ds_i16_ptr((uint16_t)(dx_val = (int16_t)(uintptr_t)&matched_owner)), casm_ds_i16_ptr((uint16_t)(cx_val = (int16_t)(uintptr_t)&center_strength)), &total_strength, other_nation));
#else
  matched_owner = -1;
  center_strength = 0;
  total_strength = 0;
  nearby_support = dispatch_measure_nearby_unit_capabilities(&matched_owner, &center_strength, &total_strength, other_nation);
#endif
  ax_val = other_nation;
  if (matched_owner != ax_val) goto check_other_siege;
  ax_val = nearby_support;
#ifdef __CASM__
  ax_val <<= 1;
#else
  ax_val = (int16_t)((uint16_t)ax_val << 1);
#endif
  tribute_amount += ax_val;
  if (center_strength == 0) goto adjust_leverage;
  if (total_strength <= 1) goto locate_sieged_colony;
adjust_leverage:
  if (player_leverage != 0) {
    /* @casm form=dec */ --player_leverage;
  }
  wants_war = 1;
locate_sieged_colony:
  si_val = find_colony_at_tile(current_colony->x, current_colony->y);
  colony_index = si_val;
#ifndef __CASM__
  (void)colony_index;
#endif
  bx_val = other_nation;
  bx_val <<= 4;
  if (ovl15_region_colonies_by_offset[bx_val + si_val] == 0) {
#ifdef __CASM__
    nearby_support <<= 1;
#else
    nearby_support = (int16_t)((uint16_t)nearby_support << 1);
#endif
  }
  ax_val = nearby_support;
  player_siege_strength += ax_val;
  player_siege_present = 1;
check_other_siege:
  ax_val = nation;
  if (matched_owner != ax_val) goto next_colony;
  ax_val = nearby_support;
  other_siege_strength += ax_val;
  ax_val = total_strength;
  ax_val <<= 1;
  tribute_amount -= ax_val;
next_colony:
  /* @casm form=inc */ ++other_colony;
test_colony_scan:
  ax_val = colony_count;
  if (other_colony >= ax_val) goto check_jealousy;
  /* @casm branch=near */ goto scan_colony;
check_jealousy:
  al_val = (uint8_t)nation;
  if (/* @casm form=dir-rm */ last_ranked_nation != al_val) goto read_grudge;
  if ((int16_t)turn < 80) goto read_grudge;
  bx_val = nation;
  if (wagon_train_limit_by_nation[bx_val] <= 3) goto read_grudge;
  bx_val = other_nation;
  if (wagon_train_limit_by_nation[bx_val] <= 1) goto read_grudge;
  jealousy_flag = 1;
read_grudge:
  si_val = other_nation * DIPLOMACY_NATION_STRIDE;
  bx_val = nation;
  ax_val = ovl15_relation_flags_by_offset[bx_val + si_val] & DIPLOMACY_RELATION_WAR_GRUDGE;
  grudge_flag = ax_val;
  if (jealousy_flag != 0) goto force_war;
  if (/* @casm form=or */ ax_val == 0) goto check_encounter_flags;
  si_val = other_nation;
  al_val = ovl15_nation_active_attack[si_val];
  /* @casm form=shift-add */ al_val *= 3;
  if (al_val <= ovl15_nation_active_attack[bx_val]) goto check_encounter_flags;
force_war:
  wants_war = 1;
  player_leverage = 0;
  tribute_amount = (/* @casm order=rtl */ clamp_value(tribute_amount, ((uint16_t)(uint8_t)200 * (uint8_t)difficulty + 100), 9900));
check_encounter_flags:
  if (relationship_flags != 0) {
    wants_war = 1;
  }
  if (player_leverage != 0) {
    {
      /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
      wants_war = zero;
      manly = zero;
    }
  }
  if (/* @casm form=or */ get_nation_bit_flag(nation, 19) == 0) goto check_recent_grudge;
  /* @casm form=sub-zero */ ax_val = 0;
  jealousy_flag = ax_val;
  wants_war = ax_val;
  if (last_contact_turn >= ax_val) goto check_recent_grudge;
  last_contact_turn = ax_val;
check_recent_grudge:
  if (grudge_flag != 0) goto scale_tribute;
  ax_val = difficulty;
  ax_val -= 10;
  ax_val = -ax_val;
  cx_val = ax_val;
  ax_val <<= 2;
  ax_val += cx_val;
  ax_val <<= 1;
  if (ax_val <= (int16_t)turn) goto scale_tribute;
  /* @casm form=sub-zero */ ax_val = 0;
  jealousy_flag = ax_val;
  wants_war = ax_val;
  if (last_contact_turn >= ax_val) goto scale_tribute;
  last_contact_turn = ax_val;
scale_tribute:
  ax_val = difficulty;
  ax_val += 8;
  ax_val *= tribute_amount;
  cx_val = ax_val;
#ifdef __CASM__
  ax_val <<= 2;
  ax_val += cx_val;
  ax_val <<= 1;
#else
  ax_val = (int16_t)((uint16_t)ax_val << 2);
  ax_val = (int16_t)((uint16_t)ax_val + (uint16_t)cx_val);
  ax_val = (int16_t)((uint16_t)ax_val << 1);
#endif
  cx_val = 100;
  ax_val = ax_val / cx_val;
  tribute_amount = ax_val;
  if (grudge_flag == 0) goto scale_first_contact_tribute;
#ifdef __CASM__
  tribute_amount <<= 1;
#else
  tribute_amount = (int16_t)((uint16_t)tribute_amount << 1);
#endif
  /* @casm branch=short pad=nop */ goto cap_tribute;
scale_first_contact_tribute:
  if (last_contact_turn >= 0) goto check_early_turn_tribute;
  tribute_amount >>= 2;
  /* @casm branch=short pad=nop */ goto cap_tribute;
check_early_turn_tribute:
  if ((int16_t)turn >= 50) goto check_midgame_tribute;
  tribute_amount >>= 1;
  goto check_small_nation_tribute;
check_midgame_tribute:
  if ((int16_t)turn >= cx_val) goto check_small_nation_tribute;
  ax_val >>= 2;
  tribute_amount -= ax_val;
check_small_nation_tribute:
  bx_val = nation;
  if (wagon_train_limit_by_nation[bx_val] > 2) goto cap_tribute;
  if (ovl15_nation_colonists[bx_val] >= 8) goto cap_tribute;
  tribute_amount >>= 1;
cap_tribute:
  ax_val = (/* @casm order=rtl */ clamp_value((/* @casm form=inc */ ((int16_t)(uint8_t)difficulty + 1)) * tribute_amount >> 3, 0, 400));
  ax_val = ax_val * 50;
  tribute_amount = ax_val;
  if (relationship_flags != 0) {
    ax_val = difficulty;
    /* @casm form=inc */ ++ax_val;
    ax_val = ax_val * 500;
    tribute_amount += ax_val;
  }
  {
    int32_t wanted = tribute_amount;
    /* @casm wide=si:cx */ uint32_t doubled;
    struct Nation *current = ovl15_current_nation;
    if ((int32_t)current->gold >= wanted) goto halve_tribute_for_father;
    doubled = current->gold;
    saved_low = (int16_t)doubled;
    saved_high = (int16_t)(doubled >> 16);
    doubled <<= 1;
    if ((int32_t)doubled <= wanted) goto halve_tribute_for_father;
  }
  if (saved_high < 0) goto halve_tribute_for_father;
  if (saved_high > 0) goto round_tribute;
  if ((uint16_t)saved_low < 300) goto halve_tribute_for_father;
round_tribute:
  ax_val = (int16_t)crt_signed_long_divide_words(saved_low, saved_high, 50, 0);
  ax_val = ax_val * 50;
  tribute_amount = ax_val;
halve_tribute_for_father:
  ax_val = get_nation_bit_flag(nation, 19);
  if (/* @casm form=or */ ax_val != 0) {
    tribute_amount >>= 1;
  }
  if (tribute_amount == 0) goto clear_war_intent;
  bx_val = other_nation;
  al_val = ovl15_nation_active_attack[bx_val];
  /* @casm form=shift-add */ al_val *= 3;
  bx_val = nation;
  if (al_val >= ovl15_nation_active_attack[bx_val]) goto check_manly_response;
clear_war_intent:
  wants_war = 0;
check_manly_response:
  if (wants_war != 0) {
    manly = 1;
  }
  ax_val = wants_war;
  initial_wants_war = ax_val;
  bx_val = unit_index * UNIT_STRIDE;
  al_val = ovl15_unit_owner_by_offset[bx_val];
  al_val &= NATION_INDEX_MASK;
  if (al_val == (uint8_t)other_nation) goto locate_player_colony;
  /* @casm branch=near */ goto initialize_disposition;
locate_player_colony:
  si_val = bx_val;
  nearby_colony = (/* @casm order=rtl stage=after-push */ find_nearest_colony(ovl15_unit_x_by_offset[bx_val], ovl15_unit_y_by_offset[bx_val], other_nation, -1));
  bx_val = direction_offset;
  ax_val = x_offsets[bx_val];
  cx_val = ovl15_unit_x_by_offset[si_val];
  cx_val += ax_val;
  adjacent_x = cx_val;
#ifndef __CASM__
  (void)adjacent_x;
#endif
  ax_val = y_offsets[bx_val];
  dx_val = ovl15_unit_y_by_offset[si_val];
  dx_val += ax_val;
  adjacent_y = dx_val;
#ifndef __CASM__
  (void)adjacent_y;
#endif
  ax_val = find_colony_at_coords_validated(cx_val, dx_val);
  other_colony = ax_val;
  if (/* @casm form=or */ ax_val >= 0) goto evaluate_nearby_colony;
  /* @casm branch=near */ goto initialize_disposition;
evaluate_nearby_colony:
  /* @casm branch=near */ if (nearby_colony < 0) goto initialize_disposition;
  select_colony(nearby_colony);
  storage_limit_alt = get_difficulty_multiplier();
  ax_val = other_colony;
  storage_limit = ax_val;
  select_colony(ax_val);
  ax_val = tribute_amount;
  cx_val = 10;
  ax_val = ax_val / cx_val;
  relation_delta = ax_val;
  cx_val = difficulty;
  /* @casm form=dec */ --cx_val;
  /* @casm form=dec */ --cx_val;
  ax_val *= cx_val;
  cx_val = tribute_amount;
  cx_val >>= 1;
  ax_val += cx_val;
  minimum_cargo_value = ax_val;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    best_cargo_value = zero;
    candidate_index = zero;
  }
  /* @casm branch=short pad=nop */ goto test_demand_cargo;
scan_demand_cargo:
  ax_val = storage_limit_alt;
  bx_val = nearby_colony * 101;
  bx_val += candidate_index;
  bx_val <<= 1;
  ax_val -= *(int16_t *)((uint8_t *)ovl15_colony_stock_words + bx_val);
  si_val = candidate_index;
  si_val <<= 1;
  bx_val = (int16_t)casm_ptr_to_ds16(current_colony);
  if (ax_val > *(int16_t *)(casm_ds_u8_ptr((uint16_t)(bx_val)) + si_val + 0x9a)) {
    ax_val = *(int16_t *)(casm_ds_u8_ptr((uint16_t)(bx_val)) + si_val + 0x9a);
  }
  candidate_cargo_quantity = ax_val;
  si_val = other_nation;
  si_val <<= 4;
  bx_val = candidate_index;
  cx_val = ovl15_trade_price_by_offset[bx_val + si_val];
  ax_val *= cx_val;
  candidate_cargo_value = ax_val;
  if (ax_val < minimum_cargo_value) goto next_demand_cargo;
  ax_val = best_cargo_value;
  if (candidate_cargo_value < ax_val) goto next_demand_cargo;
  ax_val = candidate_cargo_value;
  best_cargo_value = ax_val;
  ax_val = bx_val;
  selected_index = ax_val;
  ax_val = candidate_cargo_quantity;
  demand_cargo_qty = ax_val;
next_demand_cargo:
  /* @casm form=inc */ ++candidate_index;
test_demand_cargo:
  if (candidate_index < 16) goto scan_demand_cargo;
initialize_disposition:
  disposition_score = 0;
  if (grudge_flag != 0) {
    disposition_score = -2;
  }
  other_nation_index = -1;
  candidate_index = 0;
scan_native_rival:
  colony_set_current(candidate_index);
  if ((ovl15_native_nation_bytes[3] & 0x80) != 0) goto next_native_rival;
  ax_val = get_2d_table_word(candidate_index, other_nation);
  if (ax_val >= 75) goto compare_native_strength;
  ax_val = colony_flag_byte_get(nation, (candidate_index + 4));
  if (((uint8_t)ax_val & 2) == 0) goto next_native_rival;
compare_native_strength:
  bx_val = candidate_index;
  ax_val = ovl15_native_defense[bx_val];
  if ((int16_t)ovl15_nation_attack_total[other_nation] < ax_val) {
    /* @casm form=inc */ ++disposition_score;
  }
  /* @casm form=inc */ ++disposition_score;
  ax_val = get_2d_table_word(candidate_index, nation);
  if (ax_val >= 75) goto next_native_rival;
  ax_val = candidate_index;
  ax_val += 4;
  si_val = ax_val;
  ax_val = (/* @casm order=rtl */ colony_flag_byte_get(nation, ax_val));
  if (((uint8_t)ax_val & 2) != 0) goto next_native_rival;
  other_nation_index = si_val;
next_native_rival:
  /* @casm form=inc */ ++candidate_index;
  /* @casm branch=near */ if (candidate_index < 8) goto scan_native_rival;
  candidate_index = 0;
scan_european_rival:
  ax_val = nation;
  if (candidate_index == ax_val) goto next_european_rival;
  ax_val = other_nation;
  if (candidate_index == ax_val) goto next_european_rival;
  ax_val = display_lookup_secondary_index;
  if (candidate_index == ax_val) goto next_european_rival;
  ax_val = colony_flag_byte_get(other_nation, candidate_index);
  al_val = (uint8_t)ax_val;
  al_val &= DIPLOMACY_TREATY_STATUS_MASK;
  if (al_val != DIPLOMACY_CONTACT_FLAG) goto next_european_rival;
  ax_val = ovl15_nation_attack_total[candidate_index];
  ax_val <<= 2;
  if (ax_val > (int16_t)ovl15_nation_attack_total[other_nation]) {
    /* @casm form=inc */ ++disposition_score;
  }
  ax_val = ovl15_nation_attack_total[other_nation];
  if (ovl15_nation_attack_total[candidate_index] > (uint16_t)ax_val) {
    /* @casm form=inc */ ++disposition_score;
  }
  ax_val = colony_flag_byte_get(nation, candidate_index);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) == 0) goto next_european_rival;
  ax_val = candidate_index;
  other_nation_index = ax_val;
next_european_rival:
  /* @casm form=inc */ ++candidate_index;
  /* @casm branch=near */ if (candidate_index < EUROPEAN_NATION_COUNT) goto scan_european_rival;
  bx_val = other_nation;
  ax_val = bx_val;
  bx_val <<= 1;
  bx_val += ax_val;
  ax_val = ovl15_nation_personality[bx_val];
  disposition_score -= ax_val;
  ax_val = ovl15_nation_attack_total[nation];
  if (ovl15_nation_attack_total[other_nation] > (uint16_t)ax_val) {
    /* @casm form=dec */ --disposition_score;
  }
  if (jealousy_flag != 0) goto check_encounter_mode;
  ax_val = colony_flag_byte_get(nation, other_nation);
  ax_val &= 0x40;
  ax_val = (uint16_t)ax_val < 1;
  if (ax_val >= disposition_score) goto check_encounter_mode;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    wants_war = zero;
    ax_val = (/* @casm order=rtl */ random_in_range(zero, 1));
  }
  if (/* @casm form=or */ ax_val == 0) goto check_encounter_mode;
  tribute_amount = 0;
check_encounter_mode:
  if (mode == 0) {
    if (wants_war == 0) {
      if (player_leverage != 0) {
        ax_val = colony_flag_byte_get(nation, other_nation);
        /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) goto finalize_timer;
      }
    }
  }
  if (wants_war == 0) goto choose_meek_descriptor;
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) == 0) goto choose_meek_descriptor;
  if (grudge_flag != 0) goto refuse_peace_offer;
  ax_val = ovl15_nation_attack_total[nation];
  if (ovl15_nation_attack_total[other_nation] >= (uint16_t)ax_val) goto choose_meek_descriptor;
refuse_peace_offer:
  refuse_peace = 1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    wants_war = zero;
    manly = zero;
  }
choose_meek_descriptor:
  if (manly != 0) goto choose_manly_descriptor;
  (/* @casm form=shared-call order=rtl */ crt_strcpy(descriptor_buffer, dialog_key_meek_18b0));
  /* @casm branch=short pad=nop */ goto build_greeting;
choose_manly_descriptor:
  (/* @casm form=shared-call order=rtl */ crt_strcpy(descriptor_buffer, dialog_key_manly_18b5));
build_greeting:
  message_buffer[0] = 0;
  {
    uint16_t difficulty_value = (uint8_t)difficulty;
    difficulty_value <<= 1;
    (/* @casm order=rtl */ trade_append_format(message_buffer, *(uint16_t *)((uint8_t *)ovl15_difficulty_names + difficulty_value)));
  }
  ovl_dispatch_50(message_buffer);
  ax_val = nation * PLAYER_STRIDE;
  ax_val += 0x540e;
  crt_strcat(message_buffer, casm_ds_u8_ptr((uint16_t)(ax_val)));
  ovl_23_thunk_0416(0, (void __far *)message_buffer);
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), ax_val));
  (dispatch_append_great_message(2, dialog_key_kings_18bb, other_nation));
  (dispatch_append_great_message(3, dialog_key_deeds_18c1, other_nation));
  crt_strcpy(message_buffer, dialog_key_hello_18c7);
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) != 0) goto append_disposition;
  bx_val = unit_index * UNIT_STRIDE;
  if (ovl15_unit_type_by_offset[bx_val] >= UNIT_TYPE_SHIP_MIN) {
    if (ovl15_unit_type_by_offset[bx_val] <= 18) {
      (/* @casm form=shared-call order=rtl */ crt_strcat(message_buffer, dialog_key_ahoy_18cd));
      /* @casm branch=short pad=nop */ goto check_usa_greeting;
    }
  }
  (/* @casm form=shared-call order=rtl */ crt_strcat(message_buffer, dialog_key_first_18d2));
  /* @casm branch=short pad=nop */ goto check_usa_greeting;
append_disposition:
  (/* @casm form=shared-call order=rtl */ crt_strcat(message_buffer, descriptor_buffer));
check_usa_greeting:
  if (is_usa != 0) {
    crt_strcpy(message_buffer, dialog_key_hellousa_18d8);
  }
  show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  /* @casm branch=near */ if (other_nation_index < 0) goto check_piracy;
  /* @casm branch=near */ if (relationship_flags != 0) goto check_piracy;
  ax_val = colony_flag_byte_get(nation, other_nation_index);
  /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) == 0) goto check_piracy;
  report_tile_owner_value(0, get_type_value_b_cached(other_nation_index));
  if (other_nation_index >= 4) goto describe_native_rival;
  crt_strcpy(message_buffer, dialog_key_apostates_18e1);
  (dispatch_append_meekness_message(1, (uint16_t)manly < 1));
  if (is_usa == 0) goto ask_to_break_alliance;
  (/* @casm form=shared-call order=rtl */ crt_strcat(message_buffer, dialog_key_usa_17e8));
  goto ask_to_break_alliance;
describe_native_rival:
  crt_strcpy(message_buffer, dialog_key_heathen_18eb);
  report_tile_owner_value(1, get_type_value_b_cached(other_nation_index));
  if (is_usa == 0) goto describe_european_rival;
  crt_strcat(message_buffer, dialog_key_usa_17e8);
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), ax_val));
  /* @casm branch=short pad=nop */ goto ask_to_break_alliance;
describe_european_rival:
  (/* @casm form=shared-call order=rtl */ report_tile_owner_value(0, get_type_value_a_cached(other_nation_index)));
ask_to_break_alliance:
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val != 2) goto check_piracy;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    wants_war = zero;
    ax_val = (/* @casm order=rtl */ random_in_range(zero, 1));
  }
  if (/* @casm form=or */ ax_val != 0) {
    tribute_amount = 0;
  }
  if (other_nation_index >= 4) goto break_native_alliance;
  colony_flag_and_clear(nation, other_nation_index, DIPLOMACY_PEACE_FLAG);
  si_val = other_nation_index * DIPLOMACY_NATION_STRIDE;
  bx_val = nation;
  ovl15_relation_flags_by_offset[bx_val + si_val] |= DIPLOMACY_RELATION_WAR_GRUDGE;
  goto check_piracy;
break_native_alliance:
  (/* @casm order=rtl */ trade_overlay_apply_credit((other_nation_index - TRIBE_ID_BASE), nation, 100, 0));

/* Privateering and nearby military units can provoke demands. */
check_piracy:
  ax_val = colony_flag_byte_get(other_nation, nation);
  /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_RELATION_PIRACY) == 0) goto check_siege_complaint;
  /* @casm branch=near */ if (relationship_flags != 0) goto check_siege_complaint;
  bx_val = nation * 19;
  if (ovl15_privateer_count_by_offset[bx_val] != 0) goto show_piracy_complaint;
  /* @casm branch=near */ goto check_siege_complaint;
show_piracy_complaint:
  (dispatch_append_great_message(0, dialog_key_leader_18f3, other_nation));
  report_tile_owner_value(1, get_type_value_b_cached(nation));
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  si_val = ax_val;
  (/* @casm order=rtl */ ovl_23_thunk_0416(2, dos_make_far_ptr(dos_get_ds(), ax_val)));
  (dispatch_append_meekness_message(3, manly));
  crt_strcpy(message_buffer, dialog_key_piracy_18fa);
  if (is_usa != 0) {
    crt_strcat(message_buffer, dialog_key_usa_17e8);
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), si_val));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val == 2) goto scan_privateer_owner;
  /* @casm branch=near */ goto check_siege_complaint;
scan_privateer_owner:
  ax_val = unit_index;
  acting_unit = ax_val;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    piracy_count = zero;
    unit_index = zero;
  }
  goto test_privateer_scan;
scan_privateer:
  bx_val = unit_index * UNIT_STRIDE;
  al_val = ovl15_unit_owner_by_offset[bx_val];
  al_val &= NATION_INDEX_MASK;
  if (al_val == (uint8_t)nation) {
    if (Unit[unit_index].type == UNIT_TYPE_PRIVATEER) {
      bx_val = unit_index * UNIT_STRIDE;
      al_val = ovl15_unit_x_by_offset[bx_val];
      al_val -= (uint8_t)nation;
      if (al_val != 0xec) {
        /* @casm form=inc */ ++piracy_count;
      }
      disband_excess_sea_units(unit_index);
      ax_val = nation;
      ax_val -= 20;
      move_and_continue_unit(unit_index, ax_val, ax_val);
      bx_val = nation * DIPLOMACY_NATION_STRIDE;
      al_val = ovl15_departure_x_by_offset[bx_val];
      si_val = unit_index * UNIT_STRIDE;
      ovl15_unit_goto_x_by_offset[si_val] = al_val;
      al_val = ovl15_departure_y_by_offset[bx_val];
      ovl15_unit_goto_y_by_offset[si_val] = al_val;
    }
  }
  /* @casm form=inc */ ++unit_index;
test_privateer_scan:
  ax_val = unit_count;
  if (unit_index < ax_val) goto scan_privateer;
  si_val = other_nation * DIPLOMACY_NATION_STRIDE;
  bx_val = nation;
  ovl15_relation_flags_by_offset[bx_val + si_val] &= 0x7f;
  if (piracy_count != 0) {
    if (/* @casm form=or */ random_in_range(0, piracy_count) != 0) {
      wants_war = 0;
    }
  }
  cx_val = piracy_count;
  /* @casm form=inc */ ++cx_val;
  ax_val = tribute_amount;
  ax_val = ax_val / cx_val;
  tribute_amount = ax_val;
  ax_val = acting_unit;
  unit_index = ax_val;
check_siege_complaint:
  /* @casm branch=near */ if (relationship_flags != 0) goto consider_tribute_demand;
  bx_val = other_nation;
  al_val = ovl15_colony_population_by_offset[bx_val];
  al_val >>= 2;
  ax_val = al_val;
  if (ax_val <= other_siege_strength) goto show_siege_complaint;
  /* @casm branch=near */ if (other_siege_strength <= 12) goto consider_tribute_demand;
  /* @casm branch=near */ if (/* @casm form=or */ random_in_range(0, 4) != 0) goto consider_tribute_demand;
show_siege_complaint:
  (dispatch_append_great_message(0, dialog_key_leader_1901, other_nation));
  report_tile_owner_value(1, get_type_value_b_cached(nation));
  report_tile_owner_value(2, get_type_value_b_cached(other_nation));
  (dispatch_append_meekness_message(3, manly));
  crt_strcpy(message_buffer, dialog_key_sieges_1908);
  if (is_usa != 0) {
    crt_strcat(message_buffer, dialog_key_usa_17e8);
    ax_val = other_nation * PLAYER_STRIDE;
    ax_val += 0x5426;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), ax_val));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val == 2) goto reduce_tribute_for_withdrawal;
  /* @casm branch=near */ goto consider_tribute_demand;
reduce_tribute_for_withdrawal:
  ax_val = other_siege_strength * -100;
  tribute_amount += ax_val;
  ax_val = tribute_amount;
  if (/* @casm form=or */ ax_val < 0) {
    /* @casm form=sub-zero */ ax_val = 0;
  }
  tribute_amount = ax_val;
  withdrew_siege = 1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    wants_war = zero;
    unit_index = zero;
  }
  /* @casm pad=nop */ goto test_siege_unit;
scan_adjacent_native_tile:
  if (direction_index >= DIR_COUNT) goto withdraw_player_unit;
  bx_val = direction_index;
  ax_val = (/* @casm order=rtl */ get_indian_nation_at_tile((target_x = x_offsets[bx_val] + origin_x), (target_y = y_offsets[bx_val] + origin_y)));
  if (ax_val == other_nation) {
    adjacent_target_found = 1;
  }
  /* @casm form=inc */ ++direction_index;
test_siege_direction:
  if (adjacent_target_found == 0) goto scan_adjacent_native_tile;
withdraw_player_unit:
  if (adjacent_target_found == 0) goto next_siege_unit;
  ax_val = nation;
  ax_val -= 20;
  move_unit_to_tile(unit_index, ax_val, ax_val);
  bx_val = nation * DIPLOMACY_NATION_STRIDE;
  al_val = ovl15_departure_x_by_offset[bx_val];
  si_val = unit_index * UNIT_STRIDE;
  ovl15_unit_goto_x_by_offset[si_val] = al_val;
  al_val = ovl15_departure_y_by_offset[bx_val];
  ovl15_unit_goto_y_by_offset[si_val] = al_val;
next_siege_unit:
  /* @casm form=inc */ ++unit_index;
test_siege_unit:
  ax_val = unit_count;
  if (unit_index >= ax_val) goto consider_tribute_demand;
  bx_val = unit_index * UNIT_STRIDE;
  al_val = ovl15_unit_owner_by_offset[bx_val];
  al_val &= NATION_INDEX_MASK;
  if (al_val != (uint8_t)nation) goto next_siege_unit;
  bx_val = unit_index * UNIT_STRIDE;
  if (ovl15_unit_type_by_offset[bx_val] < UNIT_TYPE_SHIP_MIN) goto check_siege_unit_type;
  if (ovl15_unit_type_by_offset[bx_val] <= 18) goto next_siege_unit;
check_siege_unit_type:
  bx_val = unit_index * UNIT_STRIDE;
  bx_val = ovl15_unit_type_by_offset[bx_val];
  ax_val = bx_val;
  bx_val <<= 1;
  bx_val += ax_val;
  bx_val <<= 1;
  bx_val += ax_val;
  bx_val <<= 1;
  if (ovl15_attack_base_by_offset[bx_val] <= 1) goto next_siege_unit;
  bx_val = unit_index * UNIT_STRIDE;
  ax_val = ovl15_unit_x_by_offset[bx_val];
  origin_x = ax_val;
  cx_val = ovl15_unit_y_by_offset[bx_val];
  origin_y = cx_val;
  adjacent_target_found = 0;
  if (/* @casm form=or */ check_bounds_2d(ax_val, cx_val) == 0) goto next_siege_unit;
  direction_index = 0;
  goto test_siege_direction;

/* Resolve tribute and cargo demands before treaty talks. */
consider_tribute_demand:
  /* @casm branch=near */ if (tribute_amount == 0) goto consider_cargo_demand;
  /* @casm branch=near */ if (manly != 1) goto consider_cargo_demand;
  {
    int32_t wanted = tribute_amount;
    struct Nation *current = ovl15_current_nation;
    /* @casm branch=near */ if ((int32_t)current->gold <= wanted) goto consider_cargo_demand;
    tribute = wanted;
  }
  (/* @casm form=far order=rtl */ dispatch_append_great_message(0, dialog_key_leader_190f, other_nation));
  report_tile_owner_value(1, get_type_value_b_cached(nation));
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  saved_low = ax_val;
  (/* @casm order=rtl stage=after-push */ ovl_23_thunk_0416(2, dos_make_far_ptr(dos_get_ds(), ax_val)));
  report_tile_coordinate(0, tribute);
  crt_strcpy(message_buffer, dialog_key_tribute_1916);
  if (is_usa != 0) {
    crt_strcat(message_buffer, dialog_key_usa_17e8);
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), saved_low));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val == 2) {
    {
      int32_t paid = tribute_amount;
      ovl15_current_nation->gold -= paid;
      Nation[other_nation].gold += paid;
    }
    wants_war = 0;
  }
  tribute_amount = 999;
consider_cargo_demand:
  /* @casm branch=near */ if (manly == 0) goto check_treaty_cancellation;
  /* @casm branch=near */ if (tribute_amount == 999) goto check_treaty_cancellation;
  /* @casm branch=near */ if (selected_index < 0) goto check_treaty_cancellation;
  (dispatch_append_great_message(0, dialog_key_leader2_191e, other_nation));
  report_tile_coordinate(0, (int32_t)demand_cargo_qty);
  (/* @casm order=rtl */ report_tile_owner_value(1, cargo_resource_names[selected_index]));
  report_tile_owner_value(2, get_type_value_b_cached(other_nation));
  crt_strcpy(message_buffer, dialog_key_wantstuff_1926);
  if (is_usa != 0) {
    crt_strcat(message_buffer, dialog_key_usa_17e8);
    ax_val = other_nation * PLAYER_STRIDE;
    ax_val += 0x5426;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), ax_val));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val != 2) goto check_treaty_cancellation;
  ax_val = demand_cargo_qty;
  bx_val = storage_limit * 101;
  bx_val += candidate_index;
  bx_val <<= 1;
  *(int16_t *)((uint8_t *)ovl15_colony_stock_words + bx_val) -= ax_val;
  bx_val = nearby_colony * 101;
  bx_val += candidate_index;
  bx_val <<= 1;
  *(int16_t *)((uint8_t *)ovl15_colony_stock_words + bx_val) += ax_val;
  wants_war = 0;
check_treaty_cancellation:
  if (wants_war == 0) goto check_refused_tribute;
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) == 0) goto check_refused_tribute;
  if (tribute_amount <= 100) goto check_refused_tribute;
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_provoke_1930), other_nation));
cancel_treaty:
  colony_flag_and_clear(nation, other_nation, DIPLOMACY_PEACE_FLAG);
  goto initialize_peace_offer;
check_refused_tribute:
  if (wants_war != 0) {
    if (tribute_amount == 999) {
      (dispatch_append_great_message(0, dialog_key_leader2_1938, other_nation));
      ax_val = other_nation * PLAYER_STRIDE;
      ax_val += 0x5426;
      ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), ax_val));
      set_music_track_with_notify(4);
      (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_warmanly_1940), other_nation));
      goto cancel_treaty;
    }
  }
  if (wants_war == 0) goto initialize_peace_offer;
  (dispatch_append_great_message(0, dialog_key_leader2_1949, other_nation));
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), ax_val));
  crt_strcpy(message_buffer, dialog_key_war_1951);
  if (is_usa != 0) {
    crt_strcat(message_buffer, dialog_key_usa_17e8);
  }
  show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);

/* Evaluate the treaty offer and possible concessions. */
initialize_peace_offer:
  old_peace = 0;
  /* @casm branch=near */ if (wants_war != 0) goto prepare_old_peace;
  ax_val = colony_flag_byte_get(nation, other_nation);
  /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) goto prepare_old_peace;
  (dispatch_append_great_message(0, dialog_key_leader2_1955, other_nation));
  report_tile_owner_value(1, get_type_value_b_cached(nation));
  report_tile_owner_value(2, get_type_value_b_cached(other_nation));
  if (is_usa == 0) goto ask_new_peace;
  dialog_result = 1;
  /* @casm branch=short pad=nop */ goto evaluate_peace_response;
ask_new_peace:
  dialog_result = show_diplomatic_message(6493, other_nation);
evaluate_peace_response:
  if (dialog_result != 1) goto check_peace_leverage;
  colony_flag_or_set(nation, other_nation, DIPLOMACY_PEACE_FLAG);
  ax_val = turn;
  ax_val += 16;
  ovl15_last_contact_turn[other_nation] = ax_val;
  (/* @casm form=shared-call-anchor order=rtl */ crt_strcpy(message_buffer, dialog_key_peace_1964));
  goto check_treaty_status;
check_peace_leverage:
  /* @casm branch=near */ if (grudge_flag != 0) goto check_current_treaty;
#ifdef __CASM__
  ax_val = (/* @casm order=rtl */ clamp_value(((/* @casm form=dec */ (player_leverage - 2)) << 1), 0, (int16_t)(/* @casm order=rtl */ crt_signed_long_divide(*(int32_t *)((uint8_t *)&Nation[0].gold + (si_val = (bx_val = ((other_nation * DIPLOMACY_NATION_STRIDE))))), 100))));
#else
  si_val = (bx_val = (int16_t)(other_nation * DIPLOMACY_NATION_STRIDE));
  ax_val = clamp_value((int16_t)((uint16_t)(int16_t)(player_leverage - 2) << 1), 0, (int16_t)crt_signed_long_divide(((casm_u_i32 *)(void *)((uint8_t *)&Nation[0].gold + si_val))->v, 100));
#endif
  ax_val = ax_val * 100;
  relation_delta = ax_val;
  if (/* @casm form=or */ ax_val == 0) goto check_current_treaty;
  (/* @casm order=rtl */ crt_strcpy(casm_ds_u8_ptr((uint16_t)(cx_val = (int16_t)casm_ptr_to_ds16(descriptor_buffer))), dialog_key_meek_196a));
  ax_val = relation_delta;
  {
    int32_t gift = ax_val;
    di_val = (int16_t)gift;
    saved_low = di_val;
    saved_high = (int16_t)(gift >> 16);
    (/* @casm order=rtl stage=after-push */ report_tile_coordinate((manly = ((cx_val = 0))), gift));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(dialog_key_givecash_196f), other_nation);
  dialog_result = ax_val;
  /* @casm form=dec */ --ax_val;
  if (ax_val != 0) goto check_current_treaty;
  colony_flag_or_set(nation, other_nation, DIPLOMACY_PEACE_FLAG);
  {
    int32_t paid = (int32_t)(((uint32_t)(uint16_t)saved_high << 16) | (uint16_t)saved_low);
    *(int32_t *)((uint8_t *)&Nation[0].gold + si_val) -= paid;
    ovl15_current_nation->gold += paid;
  }
check_current_treaty:
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) goto check_treaty_status;
  crt_strcpy(message_buffer, dialog_key_war_1978);
  crt_strcat(message_buffer, descriptor_buffer);
  (dispatch_append_great_message(0, dialog_key_leader2_197c, other_nation));
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), ax_val));
  set_music_track_with_notify(4);
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation));
  goto check_treaty_status;
prepare_old_peace:
  if (wants_war != 0) goto check_treaty_status;
  crt_strcpy(message_buffer, dialog_key_oldpeace_1984);
  old_peace = 1;
check_treaty_status:
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) {
    (dispatch_clear_orders_near_native_nation(nation, other_nation));
    (dispatch_clear_orders_near_native_nation(other_nation, nation));
  }
  /* @casm branch=near */ if (wants_war != 0) goto record_peace_refusal;
  ax_val = colony_flag_byte_get(nation, other_nation);
  /* @casm branch=near */ if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) == 0) goto record_peace_refusal;
  report_tile_owner_value(0, get_type_value_b_cached(nation));
  report_tile_owner_value(1, get_type_value_b_cached(other_nation));
  crt_strcat(message_buffer, descriptor_buffer);
  if (old_peace != 0) {
    {
      uint16_t difficulty_value = (uint8_t)difficulty;
      difficulty_value <<= 1;
      (/* @casm order=rtl */ report_tile_owner_value(2, *(uint16_t *)((uint8_t *)ovl15_difficulty_names + difficulty_value)));
    }
    ax_val = nation * PLAYER_STRIDE;
    ax_val += 0x540e;
    ovl_23_thunk_0416(3, dos_make_far_ptr(dos_get_ds(), ax_val));
  }
  if (is_usa != 0) {
    crt_strcpy(message_buffer, dialog_key_peaceusa_198d);
    ax_val = other_nation * PLAYER_STRIDE;
    ax_val += 0x5426;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), ax_val));
    report_tile_owner_value(1, get_type_value_a_cached(nation));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  dialog_result = ax_val;
  if (ax_val == 2) goto initialize_withdrawal;
  /* @casm branch=near */ goto check_gift_request;
initialize_withdrawal:
  adjacent_target_found = 0;
  if (player_siege_present != 0) goto check_leverage_for_withdrawal;
  (/* @casm form=shared-call-anchor order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_nothingwithdraw_1996), other_nation));
  /* @casm branch=near pad=nop */ goto check_withdrawal_order;
check_leverage_for_withdrawal:
  if (player_leverage == 0) goto calculate_peace_payment;
  if (refuse_peace != 0) goto calculate_peace_payment;
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_withdraw_19a6), other_nation));
mark_withdrawal:
  adjacent_target_found = 1;
  /* @casm branch=near pad=nop */ goto check_withdrawal_order;
calculate_peace_payment:
  ax_val = difficulty;
  /* @casm form=inc */ ++ax_val;
  /* @casm form=inc */ ++ax_val;
  ax_val *= player_siege_strength;
  ax_val = ax_val * 25;
  peace_payment = ax_val;
  if (grudge_flag != 0) {
    ax_val <<= 1;
    peace_payment = ax_val;
  }
  if (initial_wants_war != 0) {
    ax_val >>= 1;
    peace_payment += ax_val;
  }
  if (withdrew_siege != 0) {
    ax_val = other_siege_strength * -50;
    peace_payment += ax_val;
  }
  if (/* @casm form=or */ get_nation_bit_flag(nation, 19) != 0) {
    peace_payment >>= 1;
  }
  report_tile_owner_value(0, get_type_value_b_cached(other_nation));
  ax_val = peace_payment;
  if (ax_val < 100) {
    ax_val = 100;
  }
  peace_payment = ax_val;
  {
    int32_t demand = ax_val;
    struct Nation *current = ovl15_current_nation;
    if (demand > (int32_t)current->gold) goto refuse_withdrawal;
    if (refuse_peace == 0) goto offer_withdrawal_payment;
refuse_withdrawal:
    (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_notwithdraw_19af), other_nation));
    /* @casm branch=near pad=nop */ goto check_withdrawal_order;
offer_withdrawal_payment:
    demand = (int32_t)(int16_t)demand;
    tribute = demand;
    (/* @casm stage=after-push */ report_tile_coordinate(0, demand));
  }
  ax_val = show_diplomatic_message(casm_ptr_to_ds16(dialog_key_maybewithdraw_19bb), other_nation);
  withdrawal_response = ax_val;
  /* @casm form=dec */ --ax_val;
  if (ax_val == 0) {
    ovl15_current_nation->gold -= tribute;
    Nation[other_nation].gold += tribute;
    adjacent_target_found = 1;
  }
  /* @casm branch=near */ if (withdrawal_response != 2) goto check_withdrawal_order;
  bx_val = other_nation;
  ax_val = ovl15_nation_active_attack[bx_val];
  bx_val = nation;
  cx_val = ovl15_nation_active_attack[bx_val];
  ax_val += cx_val;
  combined_strength = ax_val;
#ifndef __CASM__
  (void)combined_strength;
#endif
  if (grudge_flag != 0) {
    ax_val <<= 1;
    combined_strength = ax_val;
  }
  ax_val = random_in_range(0, ax_val);
  bx_val = nation;
  cx_val = ovl15_nation_active_attack[bx_val];
  if (cx_val < ax_val) goto prepare_war_descriptor;
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_withdraw_19c9), other_nation));
  /* @casm branch=near pad=nop */ goto mark_withdrawal;
prepare_war_descriptor:
  crt_strcpy(message_buffer, dialog_key_meek_19d2);
  if (is_usa != 0) {
    crt_strcpy(descriptor_buffer, dialog_key_manly_19d6);
  }
  crt_strcat(message_buffer, descriptor_buffer);
  (dispatch_append_great_message(0, dialog_key_leader2_19dc, other_nation));
  ax_val = other_nation * PLAYER_STRIDE;
  ax_val += 0x5426;
  ovl_23_thunk_0416(1, dos_make_far_ptr(dos_get_ds(), ax_val));
  set_music_track_with_notify(4);
  show_diplomatic_message(casm_ptr_to_ds16(message_buffer), other_nation);
  colony_flag_and_clear(nation, other_nation, DIPLOMACY_PEACE_FLAG);
check_withdrawal_order:
  /* @casm branch=near */ if (adjacent_target_found == 0) goto check_gift_request;
  diplomacy_pause_flag = 1;
  unit_index = 0;
  /* @casm branch=short pad=nop */ goto test_withdrawal_unit;
scan_withdrawal_direction:
  if (direction_index >= DIR_COUNT) goto withdraw_other_unit;
  bx_val = direction_index;
  ax_val = (/* @casm order=rtl */ get_indian_nation_at_tile((target_x = x_offsets[bx_val] + origin_x), (target_y = y_offsets[bx_val] + origin_y)));
  if (ax_val == nation) {
    adjacent_target_found = 1;
  }
  /* @casm form=inc */ ++direction_index;
test_withdrawal_direction:
  if (adjacent_target_found == 0) goto scan_withdrawal_direction;
withdraw_other_unit:
  if (adjacent_target_found == 0) goto next_withdrawal_unit;
  ax_val = other_nation;
  ax_val -= 20;
  move_unit_to_tile(unit_index, ax_val, ax_val);
  bx_val = other_nation * DIPLOMACY_NATION_STRIDE;
  al_val = ovl15_departure_x_by_offset[bx_val];
  si_val = unit_index * UNIT_STRIDE;
  ovl15_unit_goto_x_by_offset[si_val] = al_val;
  al_val = ovl15_departure_y_by_offset[bx_val];
  ovl15_unit_goto_y_by_offset[si_val] = al_val;
next_withdrawal_unit:
  /* @casm form=inc */ ++unit_index;
test_withdrawal_unit:
  ax_val = unit_count;
  if (unit_index >= ax_val) goto check_gift_request;
  bx_val = unit_index * UNIT_STRIDE;
  al_val = ovl15_unit_owner_by_offset[bx_val];
  al_val &= NATION_INDEX_MASK;
  if (al_val != (uint8_t)other_nation) goto next_withdrawal_unit;
  bx_val = unit_index * UNIT_STRIDE;
  if (ovl15_unit_type_by_offset[bx_val] < UNIT_TYPE_SHIP_MIN) goto locate_withdrawal_unit;
  if (ovl15_unit_type_by_offset[bx_val] <= 18) goto next_withdrawal_unit;
locate_withdrawal_unit:
  bx_val = unit_index * UNIT_STRIDE;
  ax_val = ovl15_unit_x_by_offset[bx_val];
  origin_x = ax_val;
  cx_val = ovl15_unit_y_by_offset[bx_val];
  origin_y = cx_val;
  adjacent_target_found = 0;
  if (/* @casm form=or */ check_bounds_2d(ax_val, cx_val) == 0) goto next_withdrawal_unit;
  direction_index = 0;
  /* @casm branch=near pad=nop */ goto test_withdrawal_direction;
check_gift_request:
  /* @casm branch=near */ if (dialog_result != 3) goto check_military_request;
  if (/* @casm form=or */ get_nation_bit_flag(nation, 19) != 0) {
    if (/* @casm form=or */ random_in_range(0, 2) == 0) {
      /* @casm form=inc */ ++player_leverage;
    }
  }
  ax_val = (clamp_value(player_leverage, 0, (int16_t)(/* @casm order=rtl */ crt_signed_long_divide(*(int32_t *)((uint8_t *)&Nation[0].gold + (si_val = (bx_val = ((other_nation * DIPLOMACY_NATION_STRIDE))))), 100))));
  ax_val = ax_val * 100;
  relation_delta = ax_val;
  if (/* @casm form=or */ ax_val <= 0) goto check_threat_of_war;
  {
    int32_t gift = ax_val;
    di_val = (int16_t)gift;
    saved_low = di_val;
    saved_high = (int16_t)(gift >> 16);
    (/* @casm stage=after-push */ report_tile_coordinate(0, gift));
  }
  show_diplomatic_message(casm_ptr_to_ds16(dialog_key_gifts_19e4), other_nation);
  {
    int32_t paid = (int32_t)(((uint32_t)(uint16_t)saved_high << 16) | (uint16_t)saved_low);
    *(int32_t *)((uint8_t *)&Nation[0].gold + si_val) -= paid;
    ovl15_current_nation->gold += paid;
  }
  /* @casm branch=short pad=nop */ goto check_military_request;
check_threat_of_war:
  if (initial_wants_war == 0) goto show_threats;
  set_music_track_with_notify(4);
  colony_flag_and_clear(nation, other_nation, DIPLOMACY_PEACE_FLAG);
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_provoke_19ea), other_nation));
  /* @casm branch=short pad=nop */ goto check_military_request;
show_threats:
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_threats_19f2), other_nation));

/* The player can ask a foreign nation to attack a rival. */
check_military_request:
  /* @casm branch=near */ if (dialog_result != 4) goto record_peace_refusal;
  {
    uint8_t __far *opened = (/* @casm form=lea */ trade_menu_open(dialog_key_game_087c, dialog_key_military_19fa, /* @casm form=sub-zero */ 0));
    menu = opened;
    if (/* @casm form=or */ opened != 0) goto initialize_target_menu;
  }
  /* @casm branch=near */ goto finalize_timer;
initialize_target_menu:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    relation_delta = zero;
    candidate_index = zero;
  }
  /* @casm branch=short pad=nop */ goto test_menu_candidate;
check_own_nation:
  ax_val = nation;
  if (candidate_index != ax_val) goto check_other_nation;
next_menu_candidate:
  /* @casm form=inc */ ++candidate_index;
test_menu_candidate:
  /* @casm branch=near */ if (candidate_index >= 12) goto check_empty_target_menu;
  if (candidate_index < EUROPEAN_NATION_COUNT) goto check_own_nation;
  colony_set_current(candidate_index);
  if ((ovl15_native_nation_bytes[3] & 0x80) != 0) goto next_menu_candidate;
  ax_val = colony_flag_byte_get(nation, candidate_index);
  if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) != 0) goto add_target_menu_item;
  /* @casm branch=short pad=nop */
  goto next_menu_candidate;
check_other_nation:
  ax_val = other_nation;
  if (candidate_index == ax_val) goto next_menu_candidate;
  ax_val = colony_flag_byte_get(nation, candidate_index);
  if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) == 0) goto next_menu_candidate;
add_target_menu_item:
  (/* @casm order=rtl */ trade_menu_add_item(menu, trade_find_nth_string(get_type_value_a_cached(candidate_index)), (/* @casm form=inc */ (candidate_index + 1))));
  relation_delta = 1;
  goto next_menu_candidate;
check_empty_target_menu:
  if (relation_delta != 0) goto choose_military_target;
  trade_menu_close(menu);
  /* @casm branch=near pad=nop */ goto finalize_timer;
choose_military_target:
  dialog_result = trade_menu_run(menu);
  trade_menu_close(menu);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (menu = (uint8_t __far *)dos_make_far_ptr((uint16_t)zero, (uint16_t)zero)));
    if (dialog_result > zero) goto store_military_target;
  }
  /* @casm branch=near */ goto record_peace_refusal;
store_military_target:
  ax_val = dialog_result;
  /* @casm form=dec */ --ax_val;
  other_nation_index = ax_val;
  report_tile_owner_value(0, get_type_value_a_cached(ax_val));
  ax_val = colony_flag_byte_get(other_nation, other_nation_index);
  if (((uint8_t)ax_val & DIPLOMACY_CONTACT_FLAG) != 0) goto check_target_treaty;
  (/* @casm form=shared-call-anchor order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_nocontact_1a03), other_nation));
  /* @casm branch=near pad=nop */ goto record_peace_refusal;
check_target_treaty:
  ax_val = colony_flag_byte_get(other_nation, other_nation_index);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) goto calculate_native_attack_price;
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_alreadysmite_1a0d), other_nation));
  /* @casm branch=short pad=nop */ goto record_peace_refusal;
calculate_native_attack_price:
  /* @casm branch=near */ if (other_nation_index < 4) goto calculate_european_attack_price;
  colony_set_current(other_nation_index);
  ax_val = (/* @casm order=rtl */ clamp_value((int16_t)(/* @casm order=rtl */ crt_signed_long_divide((/* @casm form=shift-add */ ((/* @casm order=rtl */ crt_lmul_long((/* @casm order=rtl */ crt_signed_long_divide(*(int32_t *)((uint8_t *)&Nation[0].gold + ((nation * DIPLOMACY_NATION_STRIDE))), 50)), (int32_t)(uint16_t)ovl15_native_defense[current_colony_id])) * 3)), 50)), 10, 200));
  ax_val = ax_val * 50;
  relation_delta = ax_val;
  if (/* @casm form=or */ get_nation_bit_flag(nation, 19) != 0) {
    relation_delta >>= 1;
  }
  report_tile_owner_value(0, get_type_value_b_cached(other_nation_index));
  report_tile_coordinate(0, (int32_t)relation_delta);
  ax_val = (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_smiteindians_1a1a), other_nation));
  /* @casm branch=near pad=nop2 */ goto evaluate_attack_response;
calculate_european_attack_price:
  ax_val = (/* @casm order=rtl */ clamp_value((int16_t)(/* @casm order=rtl */ crt_signed_long_divide((/* @casm order=rtl */ crt_lmul_long((int32_t)(uint16_t)((uint16_t)ovl15_nation_active_attack[other_nation_index] + ovl15_nation_attack_total[other_nation_index]), (/* @casm order=rtl */ crt_signed_long_divide(*(int32_t *)((uint8_t *)&Nation[0].gold + ((nation * DIPLOMACY_NATION_STRIDE))), 50)))), 50)), 10, 200));
  ax_val = ax_val * 50;
  relation_delta = ax_val;
  if (/* @casm form=or */ get_nation_bit_flag(nation, 19) != 0) {
    relation_delta >>= 1;
  }
  report_tile_owner_value(0, get_type_value_b_cached(other_nation_index));
  report_tile_coordinate(0, (int32_t)relation_delta);
  ax_val = (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_smiteeurope_1a27), other_nation));
evaluate_attack_response:
  dialog_result = ax_val;
  if (ax_val == 1) goto pay_for_attack;
  /* @casm branch=near */ goto record_peace_refusal;
pay_for_attack:
  {
    /* @casm wide=dx:ax */ int32_t cost = relation_delta;
    struct Nation *current = ovl15_current_nation;
    if ((int32_t)current->gold >= cost) goto cancel_target_treaty;
  }
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_unfortunate_1a33), other_nation));
  goto record_peace_refusal;
cancel_target_treaty:
  colony_flag_and_clear(other_nation, other_nation_index, DIPLOMACY_PEACE_FLAG);
  if (other_nation_index < 4) {
    si_val = other_nation_index * DIPLOMACY_NATION_STRIDE;
    bx_val = other_nation;
    ovl15_relation_flags_by_offset[bx_val + si_val] |= DIPLOMACY_RELATION_WAR_GRUDGE;
  } else {
    colony_flag_or_set(other_nation, other_nation_index, 2);
  }
  report_tile_owner_value(0, get_type_value_a_cached(other_nation));
  report_tile_owner_value(1, get_type_value_a_cached(other_nation_index));
  set_music_track_with_notify(4);
  show_diplomatic_message(casm_ptr_to_ds16(dialog_key_mercenary_1a3f), other_nation);
  {
    int32_t cost = relation_delta;
    ovl15_current_nation->gold -= cost;
    Nation[other_nation].gold += cost;
  }
record_peace_refusal:
  if (refuse_peace == 0) goto finalize_timer;
  si_val = other_nation * DIPLOMACY_NATION_STRIDE;
  bx_val = nation;
  ovl15_relation_flags_by_offset[bx_val + si_val] |= DIPLOMACY_RELATION_REFUSED;
finalize_timer:
  ax_val = colony_flag_byte_get(nation, other_nation);
  if (((uint8_t)ax_val & DIPLOMACY_PEACE_FLAG) != 0) {
    ax_val = difficulty;
    ax_val -= 6;
    ax_val = -ax_val;
    ax_val <<= 1;
    relation_delta = ax_val;
    if (/* @casm form=or */ get_nation_bit_flag(nation, 19) != 0) {
      relation_delta >>= 1;
    }
    al_val = (uint8_t)relation_delta;
    si_val = other_nation * DIPLOMACY_NATION_STRIDE;
    bx_val = nation;
    ovl15_relationship_timer_by_offset[bx_val + si_val] = al_val;
  }
  return handled;
}

/* Adjust the unit strength used for diplomatic contact at sea. */
/* @casm-func addr=0x312E seg=0x0000 size=81 cc=far-caller locals="int16_t strength" label=ovl_15_thunk_2626 pad-after=1 */
int16_t calculate_ship_adjusted_strength(int16_t unit_index) {

  int16_t strength;
  int16_t base_strength = get_unit_combat_strength(unit_index);
  base_strength = (uint8_t)base_strength;
  base_strength += 3;
  strength = base_strength;
  if (Unit[unit_index].type == UNIT_TYPE_PRIVATEER) {
    strength <<= 1;
  }
  if (Unit[unit_index].type == 15) {
    strength += 3;
  }
  strength -= (uint8_t)Unit[unit_index].holds_occupied << 2;
  int16_t adjusted_strength = strength;
  if (adjusted_strength < 1) adjusted_strength = 1;
  return adjusted_strength;
}

/* Scan adjacent tiles for diplomatic contacts after a unit moves. */
/* @casm-func addr=0x3180 seg=0x0000 size=1605 cc=far-caller save-regs=si locals="int16_t contact_nation, int16_t adjusted_strength, int16_t acting_nation, int16_t contact_handled[12], int8_t shared_horse_count, int16_t saved_unit_owner, int16_t random_roll, int16_t saved_neighbor_strength, int16_t saved_contact_strength, int16_t relation_delta, int16_t saved_chain_unit, int16_t direction_index, int16_t saved_contact_nation, int16_t native_present, int16_t destination_ocean, int16_t scan_index, int16_t handled, int16_t colony_index, int16_t unit_strength, int16_t adjacent_x, int16_t native_nation, int16_t chain_unit, int16_t other_nation, int16_t adjacent_y, int16_t saved_native_contact_flag, int16_t unit_owner" label=ovl_15_thunk_2192 pad-after=1 */
void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y) {
  int16_t contact_nation;
  int16_t adjusted_strength;
  int16_t acting_nation;
  int16_t contact_handled[12];
  int8_t shared_horse_count;
  int16_t saved_unit_owner;
  int16_t random_roll;
  int16_t saved_neighbor_strength;
  int16_t saved_contact_strength;
  int16_t relation_delta;
  int16_t saved_chain_unit;
  int16_t direction_index;
  int16_t saved_contact_nation;
  int16_t native_present;
  int16_t destination_ocean;
  int16_t scan_index;
  int16_t handled;
  int16_t colony_index;
  int16_t unit_strength;
  int16_t adjacent_x;
  int16_t native_nation;
  int16_t chain_unit;
  int16_t other_nation;
  int16_t adjacent_y;
  int16_t saved_native_contact_flag;
  int16_t unit_owner;
  int16_t ax_val;
  int16_t bx_off;
  int16_t si_off;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    handled = zero;
#ifndef __CASM__
    (void)handled;
#endif
    scan_index = zero;
    /* @casm branch=short pad=nop */ goto test_contact_entry;
  }
clear_contact_entry:
  contact_handled[scan_index] = 0;
  /* @casm form=inc */ ++scan_index;
test_contact_entry:
  if (scan_index < 12) goto clear_contact_entry;
  {
    int16_t copied_value = unit_index_arg;
    chain_unit = copied_value;
    int16_t u_off = copied_value * UNIT_STRIDE;
    /* @casm loc=cl */ uint8_t raw_owner = ovl15_unit_owner_by_offset[u_off];
    /* @casm loc=cx */ uint16_t owner = (uint16_t)raw_owner & NATION_INDEX_MASK;
    unit_owner = owner;
    {
      uint16_t s = (uint8_t)get_unit_combat_strength(copied_value);
      unit_strength = s;
    }
  }
  destination_ocean = check_tile_is_ocean(destination_x, destination_y);
  if (/* @casm form=or */ get_indian_nation_at_tile(destination_x, destination_y) >= 0) {
    ax_val = 1;
  } else {
    /* @casm form=sub-zero */ ax_val = 0;
  }
  native_present = ax_val;
  direction_index = 0;
  /* @casm branch=near pad=nop */ goto test_direction;
use_native_nation:
  ax_val = native_nation;
store_contact_nation:
  contact_nation = ax_val;
  {
    int16_t a_nat = unit_owner;
    acting_nation = a_nat;
    /* @casm loc=cx */ int16_t o_nat = contact_nation;
    other_nation = o_nat;
    if (/* @casm form=or */ o_nat >= 0) goto check_nation_difference;
    /* @casm branch=near */ goto check_land_destination;
check_nation_difference:
    if (a_nat != o_nat) goto check_ship_contact;
    /* @casm branch=near */ goto check_land_destination;
  }
check_ship_contact:
  bx_off = unit_index_arg * UNIT_STRIDE;
  /* @casm branch=near */ if (ovl15_unit_type_by_offset[bx_off] < UNIT_TYPE_SHIP_MIN) goto check_native_presence;
  if (ovl15_unit_type_by_offset[bx_off] <= 18) goto check_ocean_contact;
  /* @casm branch=near */ goto check_native_presence;
check_ocean_contact:
  /* @casm branch=near */ if (destination_ocean == 0) goto check_native_presence;
  si_off = bx_off;
  if (/* @casm form=or */ (/* @casm stage=after-push */ check_tile_is_ocean(adjacent_x, adjacent_y)) != 0) goto check_ship_chain;
  /* @casm branch=near */ goto check_native_presence;
check_ship_chain:
  /* @casm branch=near */ if (chain_unit < 0) goto check_native_presence;
  if (((uint8_t)colony_flag_byte_get(acting_nation, other_nation) & DIPLOMACY_PEACE_FLAG) != 0) {
    if (ovl15_unit_type_by_offset[si_off] != 16) {
      /* @casm branch=near */ goto check_native_presence;
    }
  }
  ax_val = chain_unit;
  saved_chain_unit = ax_val;
  goto test_ship_chain;
initialize_naval_relation:
  relation_delta = 0;
  if (Unit[chain_unit].type == UNIT_TYPE_PRIVATEER) {
    relation_delta = 4;
  }
  if (Unit[chain_unit].type == 17) {
    relation_delta = 6;
  }
  if (Unit[chain_unit].type == 18) {
    relation_delta = 8;
  }
  /* @casm branch=near */ if (relation_delta == 0) goto apply_naval_relation;
  adjusted_strength = dispatch_calculate_ship_adjusted_strength(unit_index_arg);
  {
    int16_t s = dispatch_calculate_ship_adjusted_strength(chain_unit);
    /* @casm form=inc */ s += 2;
    saved_contact_strength = s;
#ifndef __CASM__
    (void)saved_contact_strength;
#endif
    s += adjusted_strength;
    saved_neighbor_strength = s;
#ifndef __CASM__
    (void)saved_neighbor_strength;
#endif
    {
      int16_t roll = random_in_range(1, s);
      random_roll = roll;
      if (roll >= adjusted_strength) goto check_equal_strength;
    }
  }
  relation_delta = 0;
  goto check_naval_complaint;
check_equal_strength:
  {
    uint16_t threshold = adjusted_strength;
    if ((uint16_t)random_roll != threshold) goto check_naval_complaint;
    relation_delta >>= 1;
  }
check_naval_complaint:
  /* @casm branch=near */ if (relation_delta != 0) goto apply_naval_relation;
  if (acting_nation >= EUROPEAN_NATION_COUNT) goto check_other_human;
  if (Player[acting_nation].control == PLAYER_CONTROL_HUMAN) goto show_naval_complaint;
check_other_human:
  /* @casm branch=near */ if (other_nation >= EUROPEAN_NATION_COUNT) goto apply_naval_relation;
  /* @casm branch=near */ if (Player[other_nation].control != PLAYER_CONTROL_HUMAN) goto apply_naval_relation;
show_naval_complaint:
  {
    int16_t rec = unit_index_arg * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = ovl15_unit_type_by_offset[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ report_tile_owner_value(0, /* @casm form=shift-add */ ovl15_unit_type_name_entries[utw].name_id));
  }
  {
    int16_t v = get_type_value_b_cached(other_nation);
    report_tile_owner_value(1, v);
  }
  {
    int16_t v = get_type_value_b_cached(acting_nation);
    report_tile_owner_value(2, v);
  }
  {
    int16_t rec = chain_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = ovl15_unit_type_by_offset[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ report_tile_owner_value(3, /* @casm form=shift-add */ ovl15_unit_type_name_entries[utw].name_id));
  }
  turn_overlay_status_text(6729, 0);
apply_naval_relation:
  /* @casm branch=near */ if (relation_delta == 0) goto next_ship_in_chain;
  {
    uint8_t d = (uint8_t)relation_delta;
    int16_t rec = unit_index_arg * UNIT_STRIDE;
    ovl15_unit_moves_spent_by_offset[rec] += d;
    /* @casm loc=bl */ uint8_t ut = ovl15_unit_type_by_offset[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ report_tile_owner_value(0, /* @casm form=shift-add */ ovl15_unit_type_name_entries[utw].name_id));
  }
  {
    int16_t v = get_type_value_b_cached(contact_nation);
    report_tile_owner_value(1, v);
  }
  {
    int16_t rec = chain_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = ovl15_unit_type_by_offset[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ report_tile_owner_value(2, /* @casm form=shift-add */ ovl15_unit_type_name_entries[utw].name_id));
  }
  if (acting_nation >= EUROPEAN_NATION_COUNT) goto next_ship_in_chain;
  if (Player[acting_nation].control != PLAYER_CONTROL_HUMAN) goto next_ship_in_chain;
  turn_overlay_status_text(6737, 0);
next_ship_in_chain:
  ax_val = get_unit_next_link(chain_unit);
  chain_unit = ax_val;
test_ship_chain:
  if (/* @casm form=or */ ax_val < 0) goto restore_ship_contact;
  {
    uint8_t str = (uint8_t)unit_strength;
    int16_t rec = unit_index_arg * UNIT_STRIDE;
    if (ovl15_unit_moves_spent_by_offset[rec] >= str) goto restore_ship_contact;
  }
  {
    int16_t rec = chain_unit * UNIT_STRIDE;
    if (ovl15_unit_type_by_offset[rec] < UNIT_TYPE_SHIP_MIN) goto next_ship_in_chain;
    if (ovl15_unit_type_by_offset[rec] > 18) goto skip_ship_contact;
    /* @casm branch=near */ goto initialize_naval_relation;
  }
skip_ship_contact:
  /* @casm branch=short pad=nop2 */ goto next_ship_in_chain;
restore_ship_contact:
  {
    int16_t copied_value = saved_chain_unit;
    chain_unit = copied_value;
  }
check_native_presence:
  if (native_nation < 0) goto no_native_contact;
  ax_val = 1;
  /* @casm branch=short pad=nop */ goto store_native_contact;
no_native_contact:
  /* @casm form=sub-zero */ ax_val = 0;
store_native_contact:
  native_nation = ax_val;
  bx_off = unit_index_arg * UNIT_STRIDE;
  /* @casm branch=near */ if (ovl15_unit_type_by_offset[bx_off] < UNIT_TYPE_SHIP_MIN) goto check_land_contact;
  if (ovl15_unit_type_by_offset[bx_off] <= 18) goto check_ship_moves;
  /* @casm branch=near */ goto check_land_contact;
check_ship_moves:
  if (/* @casm form=or */ ax_val != 0) goto check_ship_strength;
  /* @casm branch=near */ goto check_land_contact;
check_ship_strength:
  {
    uint8_t str = (uint8_t)unit_strength;
    if (ovl15_unit_moves_spent_by_offset[bx_off] < str) goto check_naval_treaty;
    /* @casm branch=near */ goto check_land_contact;
  }
check_naval_treaty:
  si_off = bx_off;
  if (((uint8_t)(/* @casm stage=after-push */ colony_flag_byte_get(acting_nation, other_nation)) & DIPLOMACY_PEACE_FLAG) != 0) {
    if (ovl15_unit_type_by_offset[si_off] != 16) {
      /* @casm branch=near */ goto check_land_contact;
    }
  }
  {
    int16_t call_result = find_colony_at_coords_validated(adjacent_x, adjacent_y);
    colony_index = call_result;
#ifndef __CASM__
    (void)colony_index;
#endif
    /* @casm branch=near */ if (/* @casm form=or */ call_result < 0) goto check_land_contact;
    select_colony(call_result);
  }
  relation_delta = -1;
  if (/* @casm form=or */ get_colony_flag_bit_cur(2) == 0) goto check_colony_defense;
  Unit[unit_index_arg].moves_spent += 50;
  ax_val = ovl15_defense_value_b;
  goto store_defense_relation;
check_colony_defense:
  if (/* @casm form=or */ get_colony_flag_bit_cur(1) == 0) goto apply_defense_relation;
  Unit[unit_index_arg].moves_spent += 2;
  ax_val = ovl15_defense_value_a;
store_defense_relation:
  relation_delta = ax_val;
apply_defense_relation:
  if (relation_delta < 0) goto check_land_contact;
  {
    int16_t rec = unit_index_arg * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = ovl15_unit_type_by_offset[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ report_tile_owner_value(0, /* @casm form=shift-add */ ovl15_unit_type_name_entries[utw].name_id));
  }
  {
    int16_t v = get_type_value_b_cached(contact_nation);
    report_tile_owner_value(1, v);
  }
  report_tile_owner_value(2, relation_delta);
  if (acting_nation >= EUROPEAN_NATION_COUNT) goto check_land_contact;
  if (Player[acting_nation].control != PLAYER_CONTROL_HUMAN) goto check_land_contact;
  turn_overlay_status_text(6746, 0);
check_land_contact:
  if (native_present == 0) {
    if (native_nation == 0) {
      if (check_tile_is_ocean(adjacent_x, adjacent_y) != destination_ocean) goto check_land_destination;
    }
  }
  if (chain_unit < 0) goto check_land_destination;
  ax_val = chain_unit;
  saved_chain_unit = ax_val;
  /* @casm branch=short pad=nop */ goto test_ordered_unit_chain;
scan_unit_orders:
  {
    int16_t rec = chain_unit * UNIT_STRIDE;
    if (ovl15_unit_order_by_offset[rec] != 1) goto next_ordered_unit;
    if (ovl15_unit_type_by_offset[rec] < UNIT_TYPE_SHIP_MIN) goto check_unit_ocean;
    if (ovl15_unit_type_by_offset[rec] <= 18) goto clear_unit_order;
  }
check_unit_ocean:
  {
    int16_t rec = chain_unit * UNIT_STRIDE;
    if (/* @casm form=or */ (check_tile_is_ocean((uint8_t)ovl15_unit_x_by_offset[rec], (uint8_t)ovl15_unit_y_by_offset[rec])) != 0) goto next_ordered_unit;
  }
clear_unit_order:
  Unit[chain_unit].order = 0;
next_ordered_unit:
  ax_val = get_unit_next_link(chain_unit);
  chain_unit = ax_val;
test_ordered_unit_chain:
  if (/* @casm form=or */ ax_val >= 0) goto scan_unit_orders;
  {
    int16_t copied_value = saved_chain_unit;
    chain_unit = copied_value;
  }

/* Land contacts are separate from ship encounters. */
check_land_destination:
  if (destination_ocean == 0) goto check_adjacent_land;
next_direction:
  /* @casm form=inc */ ++direction_index;
test_direction:
  /* @casm branch=near */ if (direction_index >= DIR_COUNT) goto finish_contacts;
  {
    int16_t dir = direction_index;
    native_nation = (/* @casm order=rtl */ get_tribe_at_tile((adjacent_x = (int16_t)x_offsets[dir] + destination_x), (adjacent_y = (int16_t)y_offsets[dir] + destination_y)));
  }
  ax_val = find_or_report_unit_at_tile(adjacent_x, adjacent_y);
  chain_unit = ax_val;
  if (/* @casm form=or */ ax_val >= 0) goto use_unit_owner;
  /* @casm branch=near */ goto use_native_nation;
use_unit_owner:
  {
    int16_t rec = ax_val * UNIT_STRIDE;
    ax_val = (uint16_t)ovl15_unit_owner_by_offset[rec] & NATION_INDEX_MASK;
    /* @casm branch=near pad=nop */ goto store_contact_nation;
  }
check_adjacent_land:
  {
    int16_t is_ocean = check_tile_is_ocean(adjacent_x, adjacent_y);
    if (/* @casm form=or */ is_ocean != 0) goto next_direction;
    if (contact_nation < is_ocean) goto next_direction;
  }
  {
    int16_t cn = contact_nation;
    if (unit_owner == cn) goto next_direction;
    if (contact_handled[cn] != 0) goto next_direction;
  }
  if (chain_unit >= 0) {
    {
      uint8_t d = (uint8_t)direction_index;
      int16_t rec = chain_unit * UNIT_STRIDE;
      ovl15_unit_last_contact_dir_by_offset[rec] = d;
    }
  }
  if (unit_owner < EUROPEAN_NATION_COUNT) goto check_acting_human;
  if (contact_nation < EUROPEAN_NATION_COUNT) goto check_acting_human;
  {
    int16_t cn = contact_nation;
    cn -= 4;
    saved_contact_nation = cn;
#ifndef __CASM__
    (void)saved_contact_nation;
#endif
    int16_t b_off = cn * TRIBE_GROUP_STRIDE;
    int16_t uo = unit_owner;
    uo -= 4;
    saved_unit_owner = uo;
#ifndef __CASM__
    (void)saved_unit_owner;
#endif
    int16_t s_off = uo * TRIBE_GROUP_STRIDE;
    int8_t best = ovl15_native_horses_by_offset[s_off];
    if (best < ovl15_native_horses_by_offset[b_off]) {
      best = ovl15_native_horses_by_offset[b_off];
    }
    shared_horse_count = best;
    ovl15_native_horses_by_offset[s_off] = best;
    best = shared_horse_count;
    ovl15_native_horses_by_offset[b_off] = best;
  }
  contact_handled[contact_nation] = 1;
  /* @casm branch=near pad=nop */ goto next_direction;
check_acting_human:
  if (unit_owner < EUROPEAN_NATION_COUNT) {
    if (Player[unit_owner].control == PLAYER_CONTROL_HUMAN) {
      handled = 1;
      goto check_other_native;
    }
  }
  if (contact_nation < EUROPEAN_NATION_COUNT) {
    if (Player[contact_nation].control == PLAYER_CONTROL_HUMAN) {
      handled = 1;
      goto swap_contact_nations;
    }
  }
  if (unit_owner < EUROPEAN_NATION_COUNT) goto check_other_native;
  if (contact_nation >= EUROPEAN_NATION_COUNT) goto check_other_native;
swap_contact_nations:
  (/* @casm order=rtl */ swap_word_ptrs(&acting_nation, &other_nation));
check_other_native:
  if (other_nation < EUROPEAN_NATION_COUNT) goto other_is_european;
  ax_val = 1;
  /* @casm branch=short pad=nop */ goto store_native_status;
other_is_european:
  /* @casm form=sub-zero */ ax_val = 0;
store_native_status:
  saved_native_contact_flag = ax_val;
#ifndef __CASM__
  (void)saved_native_contact_flag;
#endif
  if (/* @casm form=or */ ax_val == 0) goto consider_european_contact;
  ax_val = dispatch_handle_native_colony_interaction(acting_nation, other_nation, unit_index_arg, direction_index);
  goto store_contact_result;
consider_european_contact:
  if (((uint8_t)game_options & 1) != 0) goto mark_contact;
  ax_val = dispatch_handle_diplomatic_encounter(acting_nation, other_nation, unit_index_arg, direction_index, 0);
store_contact_result:
  contact_handled[contact_nation] = ax_val;
mark_contact:
  /* @casm branch=near */ if (contact_handled[contact_nation] == 0) goto next_direction;
  colony_flag_or_set(unit_owner, contact_nation, DIPLOMACY_CONTACT_FLAG);
  /* @casm branch=near pad=nop */ goto next_direction;
finish_contacts:
  return;
}
/* @casm-thunk target=0x181f:0x550 label=veneer_rank_nations */
/* @casm-thunk target=0x1a1f:0x5fc label=veneer_diplomatic_encounter */
/* @casm-thunk target=0x1a1f:0x60a label=veneer_clear_native_orders */
/* @casm-thunk target=0x1a1f:0x618 label=veneer_great_message */
/* @casm-thunk target=0x1a1f:0x626 label=veneer_ship_strength */
/* @casm-thunk target=0x1a1f:0x634 label=veneer_nearby_capabilities */
/* @casm-thunk target=0x1a1f:0x642 label=veneer_meekness_message */
/* @casm-thunk target=0x1a1f:0x650 label=veneer_set_peace */
/* @casm-thunk target=0x1a1f:0x65e label=veneer_update_relationship */
/* @casm-thunk target=0x1a1f:0x66c label=veneer_native_interaction */
/* @casm-thunk target=0x1a1f:0x67a label=veneer_evaluate_relationship */
/* @casm-pad bytes=1 byte=0x00 */
/* Handle a scout visiting a foreign colony. */
/* @casm-func addr=0x37FE seg=0x0000 size=511 cc=far-caller save-regs=si locals="int16_t colony_nation, int16_t reward_threshold, int16_t dialog_result, int16_t unused_frame_word_a, int16_t handled, int16_t unused_frame_word_b, int16_t unused_frame_word_c, int16_t unit_owner, int16_t unused_frame_word_d" label=ovl_15_thunk_26A2 pad-after=1 */
int16_t handle_scout_colony_visit(int16_t unit_index) {
  int16_t colony_nation;
  int16_t reward_threshold;
  int16_t dialog_result;
  int16_t unused_frame_word_a; /* Reserved original frame word. */
  int16_t handled;
  int16_t unused_frame_word_b; /* Reserved original frame word. */
  int16_t unused_frame_word_c; /* Reserved original frame word. */
  int16_t unit_owner;
  int16_t unused_frame_word_d; /* Reserved original frame word. */
  uint16_t record_offset;
  int16_t owner;
  uint8_t *record;
  /* @casm loc=cx */ uint16_t nation;
  uint16_t table_offset;
  uint16_t text_offset;
  int16_t delta_x;
  /* @casm loc=cx */ uint16_t unit_x;
  int16_t delta_y;
  /* @casm loc=dx */ uint16_t unit_y;
  int16_t value;
  handled = 0;
  record_offset = unit_index * UNIT_STRIDE;
  owner = (((uint16_t)ovl15_unit_owner_by_offset[record_offset] & NATION_INDEX_MASK));
  unit_owner = owner;
  record = (uint8_t *)current_colony;
  nation = record[26];
  colony_nation = nation;
  if (owner >= 4) goto default_choice;
  table_offset = owner * PLAYER_STRIDE;
  if (/* @casm form=dir-rm */ ovl15_player_control_by_offset[table_offset] != 0) goto default_choice;
#ifdef __CASM__
  /* @casm form=lea */ text_offset = (uint16_t)(uintptr_t)(record + 2);
  ovl_23_thunk_0416(0, (uint8_t far *)casm_ds_u8_ptr((uint16_t)(text_offset)));
#else
  ovl_23_thunk_0416(0, record + 2);
#endif
  dialog_result = scout_dialog_result(casm_ptr_to_ds16(dialog_key_scoutcolony_1a64), 3);
  /* @casm branch=short pad=nop */ goto check_choice;
default_choice:
  dialog_result = 3;
check_choice:
  if (dialog_result != 3) {
    handled = 1;
  }
  /* @casm branch=near */ if (dialog_result >= 3) goto finish;
  if (dialog_result == 1) {
    if (((uint8_t)game_options & 1) != 0) {
      turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_nomayorsduringrev_1a70), 1);
      /* @casm pad=nop */ return handled;
    }
    record = (uint8_t *)current_colony;
    delta_x = (uint8_t)record[0];
    table_offset = unit_index * UNIT_STRIDE;
    unit_x = ovl15_unit_x_by_offset[table_offset];
    delta_x -= unit_x;
    delta_y = record[1];
    unit_y = ovl15_unit_y_by_offset[table_offset];
    delta_y -= unit_y;
    (/* @casm order=rtl */ dispatch_diplomatic_encounter(unit_owner, colony_nation, unit_index, ovl_19_thunk_259C__far_1A1F_059C(delta_x, delta_y), 1));
    return handled;
  }
  value = count_colony_flag_chain(0);
  value += 6;
  value <<= 1;
  reward_threshold = value;
  if (Unit[unit_index].profession == 22) {
    reward_threshold >>= 1;
  }
  if (ovl15_active_nation >= EUROPEAN_NATION_COUNT) goto seed;
  record_offset = (uint16_t)ovl15_active_nation * PLAYER_STRIDE;
  if (ovl15_player_control_by_offset[record_offset] != 0) goto seed;
  value = difficulty;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  reward_threshold += value;
seed:
  /* This shared far entry restores the random seed for the scout visit. */
  call_palette_update(ovl15_random_seed);
  value = random_in_range(1, 36);
  if (value > reward_threshold) goto failed_roll;
  value = 1;
  /* @casm branch=short pad=nop */ goto test_roll;
failed_roll:
  /* @casm form=sub-zero */ value = 0;
test_roll:
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto reward;
  text_offset = casm_ptr_to_ds16(current_colony);
  /* @casm form=inc */ ++text_offset;
  /* @casm form=inc */ ++text_offset;
  ovl_23_thunk_0416(1, (uint8_t far *)casm_ds_u8_ptr((uint16_t)(text_offset)));
  report_tile_coordinate(0, 100);
  if (unit_owner < EUROPEAN_NATION_COUNT) {
    if (Player[unit_owner].control == PLAYER_CONTROL_HUMAN) {
      value = get_type_value_b_cached(colony_nation);
      report_tile_owner_value(0, value);
      (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_lostourscouts_1a82), 3));
      goto resolve_loss;
    }
  }
  if (colony_nation >= EUROPEAN_NATION_COUNT) goto resolve_loss;
  if (Player[colony_nation].control != PLAYER_CONTROL_HUMAN) goto resolve_loss;
  value = get_type_value_b_cached(unit_owner);
  report_tile_owner_value(0, value);
  (/* @casm form=shared-call order=rtl */ turn_overlay_status_text(casm_ptr_to_ds16(dialog_key_losttheirscouts_1a90), 3));
resolve_loss:
  current_colony->stock[8] += 100;
  delete_unit_from_array(unit_index);
  /* Refresh the colony view after the encounter. */
  set_related_1900C(1);
  return handled;
reward:
  diplomacy_event_active = 1;
  diplomacy_event_flag = 1;
  turn_overlay_expeditionary_force(current_colony_flag_id);
  diplomacy_event_active = 0;
finish:
  return handled;
}

/* Handle cargo selection, bargaining and exchange at a foreign colony. */
/* @casm-func addr=0x39FE seg=0x0000 size=1107 cc=far-caller save-regs=si locals="int16_t offered_cargo_type, int16_t colony_nation, int16_t purchased_quantity, uint8_t message_buffer[80], int16_t offer_amount, int16_t dialog_result, int16_t unit_price, uint8_t __far *menu_ptr, int16_t cargo_quantity, int16_t cargo_slot, int16_t scan_slot, int16_t handled, int16_t offer_value, int16_t cargo_type, int16_t saved_base_product, int16_t base_value, int16_t selected_slot, int16_t unit_owner" label=ovl_15_thunk_2694 pad-after=1 */
int16_t handle_colony_trade_visit(int16_t unit_index) {
  int16_t offered_cargo_type;
  int16_t colony_nation;
  int16_t purchased_quantity;
  uint8_t message_buffer[80];
  int16_t offer_amount;
  int16_t dialog_result;
  int16_t unit_price;
  uint8_t __far *menu_ptr;
  int16_t cargo_quantity;
  int16_t cargo_slot;
  int16_t scan_slot;
  int16_t handled;
  int16_t offer_value;
  int16_t cargo_type;
  int16_t saved_base_product;
  int16_t base_value;
  int16_t selected_slot;
  int16_t unit_owner;
  int16_t ax_val;
  /* @casm loc=cx init=uninit */ int16_t cx_val;
  int16_t commodity_bx;
  handled = 1;
  {
    int16_t u_off = unit_index * UNIT_STRIDE;
    uint16_t owner = (((uint16_t)ovl15_unit_owner_by_offset[u_off] & NATION_INDEX_MASK));
    unit_owner = owner;
    uint8_t *col = (uint8_t *)current_colony;
    /* @casm loc=cx form=sub-zero */ uint16_t c_nat = col[26];
    colony_nation = c_nat;
    /* @casm branch=near */ if ((int16_t)owner >= 4) goto finish_trade;
    int16_t p_off = (int16_t)owner * PLAYER_STRIDE;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ ovl15_player_control_by_offset[p_off] != 0) goto finish_trade;
    if (((uint8_t)colony_flag_byte_get((int16_t)owner, (int16_t)c_nat) & DIPLOMACY_PEACE_FLAG) != 0) goto check_trade_permission;
  }
  turn_overlay_dialog(/* @casm form=lea */ dialog_key_tradeatwar_1aa0);
  /* @casm pad=nop */ return handled;
check_trade_permission:
  {
    int16_t has_flag = get_nation_bit_flag(unit_owner, 4);
    if (/* @casm form=or */ has_flag != 0) goto check_cargo_available;
    dispatch_great_message(has_flag, casm_ptr_to_ds16(dialog_key_leader2_1aab), colony_nation);
    (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_trademercantilism_1ab3), colony_nation));
  }
return_trade_handled:
  return handled;
check_cargo_available:
  if (Unit[unit_index].holds_occupied != 0) goto choose_cargo;
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_tradenocargo_1ac5), colony_nation));
  /* @casm branch=short pad=nop */ goto return_trade_handled;
choose_cargo:
  cargo_slot = 0;
  /* @casm branch=near */ if (Unit[unit_index].holds_occupied <= 1) goto read_selected_cargo;
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = dialog_key_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *key = dialog_key_tradewhich_1ad2;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    uint8_t __far *mp = trade_menu_open(sec, key, zero);
    menu_ptr = mp;
    /* @casm branch=near */ if (/* @casm form=or */ mp == 0) goto finish_trade;
  }
  scan_slot = 0;
  goto test_cargo_menu;
scan_cargo_menu:
  cargo_type = get_sorted_pos(unit_index, scan_slot);
  (/* @casm order=rtl */ trade_itoa((cargo_quantity = (ax_val = get_nibble(unit_index, scan_slot))), message_buffer, 10));
  ovl_dispatch_50(message_buffer);
  (/* @casm order=rtl */ trade_append_format(message_buffer, cargo_resource_names[cargo_type]));
  (/* @casm order=rtl */ trade_menu_add_item(menu_ptr, (uint8_t __far *)message_buffer, (/* @casm form=inc */ scan_slot + 1)));
  /* @casm form=inc */ ++scan_slot;
test_cargo_menu:
  {
    int16_t u_off = unit_index * UNIT_STRIDE;
    int16_t holds = ovl15_unit_holds_by_offset[u_off];
    if (holds > scan_slot) goto scan_cargo_menu;
  }
  (/* @casm order=rtl */ trade_menu_add_item(menu_ptr, trade_find_nth_string(ovl15_cancel_resource_name), 99));
  dialog_result = trade_menu_run(menu_ptr);
  trade_menu_close(menu_ptr);
  /* @casm branch=near */ if (dialog_result == 0) goto finish_trade;
  /* @casm branch=near */ if (dialog_result == 99) goto finish_trade;
  {
    int16_t adjusted = dialog_result;
    /* @casm form=dec */ --adjusted;
    cargo_slot = adjusted;
  }
read_selected_cargo:
  cargo_type = get_sorted_pos(unit_index, cargo_slot);
  cargo_quantity = get_nibble(unit_index, cargo_slot);
  {
    int16_t nat_off = colony_nation;
    nat_off <<= 4;
    int16_t c_off = cargo_type;
    int16_t price = ovl15_trade_price_by_offset[c_off + nat_off];
    price *= cargo_quantity;
    base_value = price;
  }
  {
    int16_t n_off = colony_nation * DIPLOMACY_NATION_STRIDE;
    int16_t tax = ovl15_nation_tax_by_offset[n_off];
    /* @casm loc=cx */ int16_t tax_c = tax;
    int16_t prod = base_value;
    prod *= tax_c;
    prod = prod / 100;
    saved_base_product = prod;
#ifndef __CASM__
    (void)saved_base_product;
#endif
    prod -= base_value;
    prod = -prod;
    offer_amount = prod;
  }
  if (((uint8_t)game_options & 1) == 0) {
    if (((uint8_t)colony_flag_byte_get(unit_owner, colony_nation) & 2) != 0) {
      offer_amount >>= 1;
    }
  }
  if (((uint8_t)game_options & 1) == 0) goto calculate_offer;
  {
    int16_t nv = ovl15_independence_ally;
    if (colony_nation == nv) goto discount_offer;
  }
calculate_offer:
  {
    int16_t diff = difficulty;
    /* @casm form=inc */ ++diff;
    /* @casm loc=cx */ int16_t diff_c = diff;
    diff <<= 1;
    diff += diff_c;
    diff <<= 2;
    ax_val = random_in_range(10, diff);
    ax_val *= offer_amount;
    cx_val = -100;
    goto adjust_offer;
  }
discount_offer:
  ax_val = -5;
  {
    /* @casm loc=cx form=sub-zero */ int16_t diff = difficulty;
    ax_val -= diff;
  }
  ax_val *= offer_amount;
  cx_val = 100;
adjust_offer:
  ax_val = ax_val / cx_val;
  offer_amount += ax_val;
  ax_val = offer_amount;
  if (ax_val < 1) {
    ax_val = 1;
  }
  offer_amount = ax_val;
  {
    int16_t init_v = -1;
    selected_slot = init_v;
    offered_cargo_type = init_v;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    purchased_quantity = zero;
    scan_slot = zero;
    goto test_trade_candidate;
  }
initialize_trade_candidate:
  ax_val = scan_slot;
  if ((uint16_t)cargo_type != (uint16_t)ax_val) goto calculate_unit_price;
next_trade_candidate:
  /* @casm form=inc */ ++scan_slot;
test_trade_candidate:
  /* @casm branch=near */ if (scan_slot >= 16) goto check_trade_candidate;
  if (((uint8_t)game_options & 1) != 0) goto initialize_trade_candidate;
  if (scan_slot == 15) goto next_trade_candidate;
  if (scan_slot == 14) goto next_trade_candidate;
  if (scan_slot == 0) goto next_trade_candidate;
  if (scan_slot != 5) goto initialize_trade_candidate;
  /* @casm branch=short pad=nop */ goto next_trade_candidate;
calculate_unit_price:
  {
    int16_t s_off = ax_val;
    s_off <<= 1;
    uint8_t *col = (uint8_t *)current_colony;
    ax_val = *(int16_t *)(col + s_off + 0x9a);
    if (ax_val <= 100) goto store_unit_price;
    ax_val = 100;
  }
store_unit_price:
  unit_price = ax_val;
  if (((uint8_t)game_options & 1) == 0) goto calculate_offer_value;
  if (cargo_type == CARGO_MUSKETS) goto check_special_trade_context;
  if (cargo_type != CARGO_HORSES) goto calculate_offer_value;
check_special_trade_context:
  {
    int16_t nv = ovl15_independence_ally;
    if (colony_nation != nv) goto cap_trade_price;
  }
  unit_price = 100;
  /* @casm branch=short pad=nop */ goto calculate_offer_value;
cap_trade_price:
  {
    int16_t price = unit_price;
    if (price < 50) {
      price = 50;
    }
    unit_price = price;
  }
calculate_offer_value:
  {
    int16_t nat_off = colony_nation;
    nat_off <<= 4;
    commodity_bx = scan_slot;
    int16_t price = ovl15_trade_price_by_offset[commodity_bx + nat_off];
    price *= unit_price;
    offer_value = price;
    /* @casm branch=short pad=nop */ goto test_offer_value;
  }
lower_unit_price:
  /* @casm form=dec */ --unit_price;
  {
    int16_t nat_off = colony_nation;
    nat_off <<= 4;
    commodity_bx = scan_slot;
    int16_t price = ovl15_trade_price_by_offset[commodity_bx + nat_off];
    offer_value -= price;
  }
test_offer_value:
  {
    int16_t threshold = base_value;
    if (offer_value > threshold) goto lower_unit_price;
  }
  /* @casm branch=near */ if (unit_price <= 0) goto next_trade_candidate;
  ax_val = offer_value;
  if (selected_slot < ax_val) goto record_trade_candidate;
  /* @casm branch=near */ goto next_trade_candidate;
record_trade_candidate:
  selected_slot = ax_val;
  ax_val = unit_price;
  purchased_quantity = ax_val;
  ax_val = commodity_bx;
  offered_cargo_type = ax_val;
  goto next_trade_candidate;
check_trade_candidate:
  if (selected_slot >= 0) goto show_trade_offer;
  (/* @casm order=rtl */ report_tile_owner_value(0, cargo_resource_names[cargo_type]));
  report_tile_coordinate(0, (int32_t)cargo_quantity);
  (/* @casm form=shared-call order=rtl */ show_diplomatic_message(casm_ptr_to_ds16(dialog_key_tradenowant_1add), colony_nation));
  goto return_trade_handled;
show_trade_offer:
  (/* @casm order=rtl */ report_tile_owner_value(1, cargo_resource_names[cargo_type]));
  report_tile_coordinate(1, (int32_t)cargo_quantity);
  (/* @casm order=rtl */ report_tile_owner_value(0, cargo_resource_names[offered_cargo_type]));
  report_tile_coordinate(0, (int32_t)purchased_quantity);
  report_tile_coordinate(2, (int32_t)offer_amount);
  {
    int16_t res = show_diplomatic_message(6889, colony_nation);
    dialog_result = res;
    if (res > 2) goto finish_trade;
    if (res != 1) goto remove_traded_cargo;
  }
  set_nibble_pair(unit_index, cargo_slot, offered_cargo_type);
  set_nibble(unit_index, cargo_slot, purchased_quantity);
  /* @casm branch=short pad=nop */ goto update_colony_cargo;
remove_traded_cargo:
  sorted_list_reindex(unit_index, cargo_slot);
  {
    int32_t delta = offer_amount;
    Nation[unit_owner].gold += delta;
  }
update_colony_cargo:
  {
    int16_t qty = cargo_quantity;
    int16_t s_off = cargo_type;
    s_off <<= 1;
    uint8_t *col = (uint8_t *)current_colony;
    *(int16_t *)(col + s_off + 0x9a) += qty;
  }
finish_trade:
  return handled;
}

/* Dispatch a visiting unit to the appropriate colony interaction. */
/* @casm-func addr=0x3E52 seg=0x0000 size=213 cc=far-caller locals="int16_t initial_unit_count, int16_t handled" label=ovl_15_thunk_215E pad-after=1 */
int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index) {
  int16_t initial_unit_count;
  int16_t handled;
  handled = 0;
  {
    int16_t uc = unit_count;
    initial_unit_count = uc;
  }
  select_colony(colony_index);
  if (Unit[unit_index].type != 5) goto check_trade_capacity;
  handled = (/* @casm form=shared-call order=rtl */ dispatch_handle_scout_colony_visit(unit_index));
check_unit_count:
  {
    uint16_t uc = unit_count;
    if ((uint16_t)initial_unit_count == uc) goto check_revolution_visit;
  }
return_visit_handled:
  /* @casm pad=nop */ return handled;
check_trade_capacity:
  {
    /* @casm loc=bx */ uint16_t unit_type = (uint8_t)Unit[unit_index].type;
    if ((/* @casm form=shift-add */ UnitTypeProps[unit_type].cargo_capacity) == 0x0) goto check_unit_count;
  }
  handled = (/* @casm form=shared-call order=rtl */ dispatch_handle_colony_trade_visit(unit_index));
  goto check_unit_count;
check_revolution_visit:
  if (((uint8_t)game_options & 1) == 0) goto finish_visit;
  if (handled != 0) goto finish_visit;
  {
    uint8_t *col = (uint8_t *)current_colony;
    if (col[26] >= 4) goto check_colony_owner;
    uint16_t c_nat = col[26];
    int16_t p_off = (int16_t)c_nat * PLAYER_STRIDE;
    if (/* @casm form=dir-rm */ ovl15_player_control_by_offset[p_off] == 0) goto finish_visit;
  }
check_colony_owner:
  {
    uint8_t nation_byte = (uint8_t)display_lookup_secondary_index;
    uint8_t *col = (uint8_t *)current_colony;
    if (/* @casm form=dir-rm */ col[26] == nation_byte) goto finish_visit;
  }
  {
    uint8_t owner = Unit[unit_index].owner;
    owner &= NATION_INDEX_MASK;
    if (owner >= (uint8_t)0x4) goto finish_visit;
    uint16_t o_w = owner;
    int16_t p_off = (int16_t)o_w * PLAYER_STRIDE;
    if (/* @casm form=dir-rm */ ovl15_player_control_by_offset[p_off] != 0) goto finish_visit;
  }
  turn_overlay_dialog(/* @casm form=lea */ dialog_key_nowarsduringrev_1af3);
  handled = 1;
finish_visit:
  /* @casm branch=near */ if (handled == 0) goto return_visit_handled;
  (/* @casm form=keep-sp */ update_unit_field_02(unit_index));
  goto return_visit_handled;
}
/* @casm-thunk target=0x1a1f:0x694 label=veneer_colony_trade */
/* @casm-thunk target=0x1a1f:0x6a2 label=veneer_scout_visit */
/* @casm-pad bytes=14 byte=0x00 */
