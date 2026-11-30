/* VROOMM module 04 — Europe port, market prices, shipping, recruitment,
 * royal taxation, boycotts and colonial unrest.
 * Original payload: VICEROY.EXE offset 0x30550 (25,664 bytes). */
#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void select_europe_nation(int16_t nation_index);
extern int16_t get_europe_adjusted_commodity_price(int16_t commodity);
extern int16_t get_europe_discounted_commodity_price(int16_t commodity);
extern void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter);
extern uint16_t is_commodity_boycotted(int16_t commodity);
extern int16_t count_europe_units(int16_t *count_output);
extern int16_t find_nth_europe_ship(int16_t ship_rank);
extern int16_t find_nth_europe_land_unit(int16_t unit_rank);
extern int16_t create_europe_unit(int16_t requested_type);
extern void update_europe_unit_selection(void);
extern void europe_routine_081c(void);
extern void copy_europe_display_rect(int16_t x, int16_t y, int16_t width, int16_t height);
extern void draw_europe_background(void);
extern void format_europe_unit_details(int16_t commodity);
extern void europe_routine_0a26(int16_t redraw);
extern void europe_routine_0b64(int16_t restore_clip);
extern void europe_routine_0d48(int16_t index, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height);
extern void draw_europe_unit_slots(int16_t unit, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *counter, int16_t color);
extern void europe_routine_0f5e(int16_t position_index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out);
extern void europe_routine_0f8c(int16_t redraw);
extern void europe_routine_127c(int16_t redraw);
extern void europe_routine_1382(int16_t redraw);
extern void europe_routine_1456(int16_t redraw);
extern void europe_routine_146c(int16_t index, int16_t base_x, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height);
extern void europe_routine_14e2(int16_t unit, int16_t base_x, int16_t *counter, int16_t color);
extern void europe_routine_15aa(int16_t redraw);
extern void europe_routine_1660(int16_t string_id, int16_t *width, int16_t *x, int16_t *height);
extern int16_t europe_routine_1696(int16_t text_index, int16_t x, int16_t y, int16_t flags);
extern void europe_routine_1878(int16_t redraw);
extern void europe_routine_18fc(void);
extern void refresh_europe_display(void);
extern void europe_routine_1960(void);
extern void wait_europe_timer(void);
extern void europe_routine_19d8(int16_t mode, int16_t delay_lo, int16_t delay_hi);
extern void append_unit_type_to_dialog(int16_t unit_type);
extern void europe_routine_1a0c(int16_t text_id_index, int16_t delay_lo, int16_t delay_hi);
extern void europe_routine_1a30(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity);
extern int16_t europe_routine_1aba(void);
extern void europe_routine_1b9e(int16_t commodity, int16_t quantity);
extern void europe_routine_1bd2(int16_t unit_index, int16_t drag_kind);
extern void europe_routine_1c64(int16_t unit, int16_t slot);
extern void europe_routine_1cac(int16_t unit, int16_t slot);
extern void erase_europe_cursor(void);
extern void increment_europe_market_price(int16_t good);
extern void decrement_europe_market_price(int16_t good);
extern int16_t europe_routine_1d44(int16_t amount);
extern void europe_routine_1d80(int16_t cargo, int16_t quantity);
extern void calculate_europe_trade_value(int16_t commodity, int16_t quantity);
extern int16_t europe_routine_1ebc(int16_t unit, int16_t commodity, int16_t requested);
extern int16_t europe_routine_1f0c(int16_t unit_index, int16_t cargo_slot, int16_t max_amount);
extern void prepare_europe_message_area(void);
extern void advance_europe_text_position(void);
extern void europe_routine_1f8e(void);
extern int16_t europe_routine_1fa2(int16_t unit, int16_t good, int16_t enabled, int16_t buying);
extern int16_t europe_routine_23c4(int16_t unit_index, int16_t commodity, int16_t ask_amount);
extern int16_t europe_routine_285c(int16_t from_unit, int16_t to_unit, int16_t cargo_index, int16_t interactive);
extern void europe_routine_2a92(int16_t ship_rank);
extern void show_europe_ship_options(int16_t ship, int16_t mode);
extern int16_t request_boycott_relief(int16_t commodity);
extern void europe_routine_2edc(void);
extern void europe_routine_30aa(void);
extern void europe_routine_31c6(void);
extern void europe_routine_3228(int16_t region);
extern void europe_routine_3502(void);
extern void europe_routine_3694(void);
extern void europe_routine_3c86(void);
extern void handle_tax_options(uint8_t *dialog_key, int16_t tax_delta);
extern void show_europe_transaction_dialog(void);
extern void handle_king_tax(void);
extern void handle_king_tax_change(void);
extern void europe_routine_462e(void);
extern void show_king_visit_menu(void);
extern uint8_t europe_routine_46d4(int16_t force_specialist);
extern void show_europe_trade_confirmation(int16_t lost_city, int16_t fountain);
extern void confirm_europe_purchase(void);
extern void europe_routine_4df4(void);
extern void clear_europe_drag_on_click(void);
extern void europe_routine_4e8e(void);
extern void europe_routine_4f6e(int16_t key);
extern void europe_routine_5580(void);
extern void europe_routine_55b6(int16_t nation, int16_t unit);
extern int16_t europe_routine_584a(int16_t nation, int16_t *status);
extern void handle_king_new_war(void);
extern int16_t handle_king_events(void);
extern void handle_colonial_unrest(int16_t nation_index);
extern void europe_routine_6024(void);
extern int16_t shift_word_with_feedback(uint16_t *input_word_ptr, int16_t feedback_mask);
#endif
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

/* Market table dimensions and original 16-bit nation record layout. */
enum EuropeMarketLayout {
  EUROPE_COMMODITY_COUNT = 16,
  EUROPE_NATION_RECORD_SIZE = 316
};

/* Europe/turn overlay DS names and observed far-call ABIs.
 * Distinct typed views and call veneers remain where the original register,
 * pointer width, or stack layout requires them. CASM directives preserve
 * those 8086 encodings while the C declarations remain host-compilable. */
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer set by select_europe_nation." */
extern struct Nation *europe_nation_record;
#else
#define europe_nation_record (((struct Nation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53EA */
extern int16_t europe_word_table_53ea[];
#else
#define europe_word_table_53ea (((int16_t *)(void *)(g_dos_ds + 0x53EA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x838C */
extern int16_t europe_word_table_838c[];
#else
#define europe_word_table_838c (((int16_t *)(void *)(g_dos_ds + 0x838C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x97C0 */
extern int16_t europe_word_table_97c0[];
#else
#define europe_word_table_97c0 (((int16_t *)(void *)(g_dos_ds + 0x97C0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D42 */
extern int16_t europe_word_table_8d42[];
#else
#define europe_word_table_8d42 (((int16_t *)(void *)(g_dos_ds + 0x8D42)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9800 */
extern int16_t europe_word_table_9800[];
#else
#define europe_word_table_9800 (((int16_t *)(void *)(g_dos_ds + 0x9800)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern int16_t europe_word_table_941c[];
#else
#define europe_word_table_941c (((int16_t *)(void *)(((uint8_t *)(void *)census_total_attack_words))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C8 */
extern int16_t europe_word_table_53c8[];
#else
#define europe_word_table_53c8 (((int16_t *)(void *)(((uint8_t *)(void *)nation_peace_timer))))
#endif
/* @casm-mem addr=0x089E address-space=far */
#ifdef __CASM__
extern struct uint8 *europe_font_metrics_89e;
#else
extern uint8_t *europe_font_metrics_89e;
#endif
/* @casm-mem addr=0x268A address-space=far */
#ifdef __CASM__
extern struct uint8 *europe_font_metrics_268a;
#else
extern uint8_t *europe_font_metrics_268a;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x014C */
extern int16_t europe_word_014c;
#else
#define europe_word_014c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x014C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0828 */
extern uint8_t europe_byte_0828;
#else
#define europe_byte_0828 ((*(uint8_t *)(void *)(g_dos_ds + 0x0828)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083A */
extern int16_t europe_word_083a;
#else
#define europe_word_083a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x083A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083C */
extern int16_t europe_word_083c;
#else
#define europe_word_083c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x083C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083E */
extern int16_t europe_word_083e;
#else
#define europe_word_083e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x083E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0840 */
extern int16_t europe_word_0840;
#else
#define europe_word_0840 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0840))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern int16_t europe_word_087c;
#else
#define europe_word_087c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x087C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0892 */
extern int16_t europe_word_0892;
#else
#define europe_word_0892 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0892))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x089E */
extern int16_t europe_word_089e;
#else
#define europe_word_089e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x089E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F9A */
extern int16_t europe_word_0f9a;
#else
#define europe_word_0f9a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0F9A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0F9E */
extern uint8_t europe_byte_0f9e;
#else
#define europe_byte_0f9e ((*(uint8_t *)(void *)(g_dos_ds + 0x0F9E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FA2 */
extern int16_t europe_word_0fa2;
#else
#define europe_word_0fa2 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FA2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FA4 */
extern int16_t europe_word_0fa4;
#else
#define europe_word_0fa4 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FA4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FA6 */
extern uint8_t europe_byte_0fa6;
#else
#define europe_byte_0fa6 ((*(uint8_t *)(void *)(g_dos_ds + 0x0FA6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FA7 */
extern uint8_t europe_byte_0fa7;
#else
#define europe_byte_0fa7 ((*(uint8_t *)(void *)(g_dos_ds + 0x0FA7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FC1 */
extern uint8_t europe_byte_0fc1;
#else
#define europe_byte_0fc1 ((*(uint8_t *)(void *)(g_dos_ds + 0x0FC1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FC8 */
extern int16_t europe_word_0fc8;
#else
#define europe_word_0fc8 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FC8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FCE */
extern int16_t europe_word_0fce;
#else
#define europe_word_0fce ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FCE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FDB */
extern int16_t europe_word_0fdb;
#else
#define europe_word_0fdb ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FDB))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FE6 */
extern int16_t europe_word_0fe6;
#else
#define europe_word_0fe6 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FE6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FF3 */
extern int16_t europe_word_0ff3;
#else
#define europe_word_0ff3 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FF3))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FFC */
extern int16_t europe_word_0ffc;
#else
#define europe_word_0ffc ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0FFC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1005 */
extern int16_t europe_word_1005;
#else
#define europe_word_1005 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1005))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1044 */
extern int16_t europe_word_1044;
#else
#define europe_word_1044 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1044))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x104A */
extern int16_t europe_word_104a;
#else
#define europe_word_104a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x104A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1073 */
extern int16_t europe_word_1073;
#else
#define europe_word_1073 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1073))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x107F */
extern uint8_t europe_byte_107f;
#else
#define europe_byte_107f ((*(uint8_t *)(void *)(g_dos_ds + 0x107F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1084 */
extern int16_t europe_word_1084;
#else
#define europe_word_1084 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1084))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x108B */
extern int16_t europe_word_108b;
#else
#define europe_word_108b ((((casm_u_i16 *)(void *)(g_dos_ds + 0x108B))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x109C */
extern int16_t europe_word_109c;
#else
#define europe_word_109c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x109C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10BC */
extern int16_t europe_word_10bc;
#else
#define europe_word_10bc ((((casm_u_i16 *)(void *)(g_dos_ds + 0x10BC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10F1 */
extern int16_t europe_word_10f1;
#else
#define europe_word_10f1 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x10F1))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10FB */
extern int16_t europe_word_10fb;
#else
#define europe_word_10fb ((((casm_u_i16 *)(void *)(g_dos_ds + 0x10FB))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1109 */
extern int16_t europe_word_1109;
#else
#define europe_word_1109 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1109))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1111 */
extern int16_t europe_word_1111;
#else
#define europe_word_1111 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1111))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x111A */
extern uint8_t europe_byte_111a;
#else
#define europe_byte_111a ((*(uint8_t *)(void *)(g_dos_ds + 0x111A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1129 */
extern int16_t europe_word_1129;
#else
#define europe_word_1129 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1129))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F5C */
extern int16_t europe_word_1f5c;
#else
#define europe_word_1f5c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F5C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F5E */
extern int16_t europe_word_1f5e;
#else
#define europe_word_1f5e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F5E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F66 */
extern int16_t europe_word_1f66;
#else
#define europe_word_1f66 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F66))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1F68 */
extern int16_t europe_word_1f68;
#else
#define europe_word_1f68 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1F68))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x268A */
extern int16_t europe_word_268a;
#else
#define europe_word_268a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x268A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DAC */
extern int16_t europe_word_2dac;
#else
#define europe_word_2dac ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DAC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DAE */
extern int16_t europe_word_2dae;
#else
#define europe_word_2dae ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DAE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DC0 */
extern int16_t europe_word_2dc0;
#else
#define europe_word_2dc0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DC0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DC8 */
extern int16_t europe_word_2dc8;
#else
#define europe_word_2dc8 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DC8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DCC */
extern int16_t europe_word_2dcc;
#else
#define europe_word_2dcc ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DCC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DCE */
extern int16_t europe_word_2dce;
#else
#define europe_word_2dce ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DCE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DD0 */
extern int16_t europe_word_2dd0;
#else
#define europe_word_2dd0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DD0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DD4 */
extern int16_t europe_word_2dd4;
#else
#define europe_word_2dd4 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DD4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DD6 */
extern int16_t europe_word_2dd6;
#else
#define europe_word_2dd6 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DD6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DE8 */
extern int16_t europe_word_2de8;
#else
#define europe_word_2de8 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2DE8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2EB2 */
extern int16_t europe_word_2eb2;
#else
#define europe_word_2eb2 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2EB2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2EB4 */
extern int16_t europe_word_2eb4;
#else
#define europe_word_2eb4 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2EB4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2EC0 */
extern int16_t europe_word_2ec0;
#else
#define europe_word_2ec0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2EC0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2EC8 */
extern int16_t europe_word_2ec8;
#else
#define europe_word_2ec8 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2EC8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ECA */
extern int16_t europe_word_2eca;
#else
#define europe_word_2eca ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ECA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ECC */
extern int16_t europe_word_2ecc;
#else
#define europe_word_2ecc ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ECC))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ECE */
extern int16_t europe_word_2ece;
#else
#define europe_word_2ece ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ECE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ED0 */
extern int16_t europe_word_2ed0;
#else
#define europe_word_2ed0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ED0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ED2 */
extern int16_t europe_word_2ed2;
#else
#define europe_word_2ed2 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ED2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2ED4 */
extern int16_t europe_word_2ed4;
#else
#define europe_word_2ed4 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2ED4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F5E */
extern int16_t europe_word_2f5e;
#else
#define europe_word_2f5e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2F5E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5380 */
extern uint8_t europe_byte_5380;
#else
#define europe_byte_5380 ((*(uint8_t *)(void *)(g_dos_ds + 0x5380)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5382 */
extern uint8_t europe_byte_5382;
#else
#define europe_byte_5382 (game_options_low)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5383 */
extern uint8_t europe_byte_5383;
#else
#define europe_byte_5383 (game_options_high)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5384 */
extern uint8_t europe_byte_5384;
#else
#define europe_byte_5384 ((*(uint8_t *)(void *)(g_dos_ds + 0x5384)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5387 */
extern uint8_t europe_byte_5387;
#else
#define europe_byte_5387 ((*(uint8_t *)(void *)(g_dos_ds + 0x5387)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x538E */
extern uint8_t europe_byte_538e;
#else
#define europe_byte_538e ((*(uint8_t *)(void *)(((uint8_t *)(void *)&turn))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A7 */
extern uint8_t europe_byte_53a7;
#else
#define europe_byte_53a7 ((*(uint8_t *)(void *)(g_dos_ds + 0x53A7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A8 */
extern uint8_t europe_byte_53a8;
#else
#define europe_byte_53a8 ((*(uint8_t *)(void *)(g_dos_ds + 0x53A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53C2 */
extern int16_t europe_word_53c2;
#else
extern uint16_t ovl03_endgame_active;
#define europe_word_53c2 (ovl03_endgame_active)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53D0 */
extern int16_t europe_word_53d0;
#else
#define europe_word_53d0 ((*(int16_t *)(void *)&rebel_percent_global))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x839E */
extern int16_t europe_word_839e;
#else
#define europe_word_839e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x839E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A0 */
extern int16_t europe_word_83a0;
#else
#define europe_word_83a0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x83A0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A2 */
extern int16_t europe_word_83a2;
#else
#define europe_word_83a2 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x83A2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A4 */
extern int16_t europe_word_83a4;
#else
#define europe_word_83a4 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x83A4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern int16_t europe_nation_offset;
#else
#define europe_nation_offset (CASM_DS_U16(0x84FC))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x93A0 */
extern int16_t europe_word_93a0;
#else
#define europe_word_93a0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x93A0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x93AA */
extern int16_t europe_word_93aa;
#else
#define europe_word_93aa ((((casm_u_i16 *)(void *)(g_dos_ds + 0x93AA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x93B0 */
extern int16_t europe_word_93b0;
#else
#define europe_word_93b0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x93B0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern int16_t europe_word_9cb0;
#else
#define europe_word_9cb0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB2 */
extern int16_t europe_word_9cb2;
#else
#define europe_word_9cb2 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9CB2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CC8 */
extern int16_t europe_word_9cc8;
#else
#define europe_word_9cc8 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9CC8))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E12 */
extern uint8_t europe_nation_index_low_byte;
#else
#define europe_nation_index_low_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x9E12)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E12 */
extern int16_t europe_nation_index;
#else
#define europe_nation_index ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E12))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E1C */
extern int16_t europe_word_9e1c;
#else
#define europe_word_9e1c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E1C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E1E */
extern int16_t europe_word_9e1e;
#else
#define europe_word_9e1e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E1E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E20 */
extern int16_t europe_word_9e20;
#else
#define europe_word_9e20 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E20))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E22 */
extern int16_t europe_word_9e22;
#else
#define europe_word_9e22 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E22))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E24 */
extern int16_t europe_word_9e24;
#else
#define europe_word_9e24 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E24))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E26 */
extern int16_t europe_word_9e26;
#else
#define europe_word_9e26 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E26))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E28 */
extern int16_t europe_word_9e28;
#else
#define europe_word_9e28 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E28))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E2A */
extern int16_t europe_word_9e2a;
#else
#define europe_word_9e2a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E2A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E2C */
extern int16_t europe_word_9e2c;
#else
#define europe_word_9e2c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E2C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E2E */
extern int16_t europe_word_9e2e;
#else
#define europe_word_9e2e ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E2E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E30 */
extern int16_t europe_word_9e30;
#else
#define europe_word_9e30 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E30))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E32 */
extern int16_t europe_word_9e32;
#else
#define europe_word_9e32 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E32))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E34 */
extern int16_t europe_word_9e34;
#else
#define europe_word_9e34 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E34))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E36 */
extern int16_t europe_word_9e36;
#else
#define europe_word_9e36 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E36))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E38 */
extern int16_t europe_word_9e38;
#else
#define europe_word_9e38 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E38))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E3A */
extern int16_t europe_word_9e3a;
#else
#define europe_word_9e3a ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E3A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E3C */
extern int16_t europe_word_9e3c;
#else
#define europe_word_9e3c ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E3C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E3E */
extern int16_t europe_cursor_visible;
#else
#define europe_cursor_visible ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E3E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E40 */
extern int16_t europe_word_9e40;
#else
#define europe_word_9e40 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E40))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E42 */
extern int16_t europe_word_9e42;
#else
#define europe_word_9e42 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E42))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E44 */
extern int16_t europe_word_9e44;
#else
#define europe_word_9e44 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E44))->v))
#endif
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void europe_append_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t europe_draw_text(uint8_t far *text, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void europe_draw_centered_text(uint8_t far *text, int16_t x, int16_t width, int16_t row, int16_t color);
#ifdef __CASM__
/* @casm-stub addr=0x62C3 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_19EA_62c3(int16_t commodity);
#else
#define europe_call_ovl_04_thunk_19EA_62c3 get_europe_discounted_commodity_price
#endif
/* @casm-stub addr=0x05FC seg=0x0000 cc=near-caller */
extern int16_t europe_local_05fc(int16_t count_output_offset);
/* @casm-stub addr=0x6322 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1BEA_6322(void);
#ifdef __CASM__
/* @casm-stub addr=0x6377 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CD8_6377(int16_t commodity);
#else
#define europe_call_ovl_04_thunk_1CD8_6377 is_commodity_boycotted
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6340 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C3E_6340(int16_t commodity);
#else
#define europe_call_ovl_04_thunk_1C3E_6340 get_europe_adjusted_commodity_price
#endif
/* @casm-stub addr=0x637C seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CE6_637c(int16_t x, int16_t y, int16_t width, int16_t height);
/* @casm-stub addr=0x634F seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C68_634f(int16_t index, int16_t base_x, int16_t threshold, int16_t spacing, int16_t row_offset, int16_t x_offset, int16_t y_offset, int16_t width_offset, int16_t height_offset);
/* @casm-stub addr=0x62F5 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B5E_62f5(int16_t position_index, int16_t x_offset, int16_t y_offset, int16_t width_offset, int16_t height_offset);
#ifdef __CASM__
/* @casm-stub addr=0x63B3 seg=0x0000 cc=far-caller */
extern int16_t find_nth_europe_ship_via_thunk(int16_t ship_rank);
#else
#define find_nth_europe_ship_via_thunk find_nth_europe_ship
#endif
/* @casm-stub addr=0x63DB seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DF0_63db(int16_t unit, int16_t base_x, int16_t threshold, int16_t spacing, int16_t counter_offset, int16_t color);
/* @casm-stub addr=0x63BD seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D9C_63bd(void);
/* @casm-stub addr=0x640D seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E7C_640d(void);
/* @casm-stub addr=0x633B seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C30_633b(int16_t index, int16_t base_x, int16_t row_offset, int16_t x_offset, int16_t y_offset, int16_t width_offset, int16_t height_offset);
/* @casm-stub addr=0x63A4 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D56_63a4(int16_t unit, int16_t base_x, int16_t counter_offset, int16_t color);
/* @casm-stub addr=0x1660 seg=0x0000 cc=near-caller */
extern int16_t europe_local_1660(int16_t string_id, int16_t width_offset, int16_t box_width_offset, int16_t height_offset);
#ifdef __CASM__
/* @casm-stub addr=0x1696 seg=0x0000 cc=near-caller */
extern int16_t europe_local_1696(int16_t string_id, int16_t x, int16_t y, int16_t flags);
#else
#define europe_local_1696 europe_routine_1696
#endif
/* @casm-stub addr=0x6354 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C76_6354(void);
/* @casm-stub addr=0x0B64 seg=0x0000 cc=near-caller */
extern int16_t europe_local_0b64(int16_t redraw);
/* @casm-stub addr=0x0A26 seg=0x0000 cc=near-caller */
extern int16_t europe_local_0a26(int16_t redraw);
/* @casm-stub addr=0x0F8C seg=0x0000 cc=near-caller */
extern int16_t europe_local_0f8c(int16_t redraw);
/* @casm-stub addr=0x6313 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1BC0_6313(int16_t redraw);
/* @casm-stub addr=0x63D6 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DE2_63d6(int16_t redraw);
/* @casm-stub addr=0x1878 seg=0x0000 cc=near-caller */
extern int16_t europe_local_1878(int16_t redraw);
/* @casm-stub addr=0x638B seg=0x0000 cc=far-caller */
extern int16_t europe_call_overlay_render_dispatch_1_638b(void);
/* @casm-stub addr=0x63D1 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DD4_63d1(void);
/* @casm-stub addr=0x6304 seg=0x0000 cc=far-caller */
extern int16_t append_unit_type_to_dialog_via_thunk(int16_t text_id_index);
/* @casm-stub addr=0x62F0 seg=0x0000 cc=far-caller */
extern int16_t show_europe_dialog_via_thunk(int16_t mode, int16_t delay_lo, int16_t delay_hi);
/* @casm-stub addr=0x63C7 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DB8_63c7(void);
/* @casm-stub addr=0x1D44 seg=0x0000 cc=near-caller */
extern int16_t europe_local_1d44(void);
/* @casm-stub addr=0x6331 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C14_6331(int16_t commodity, int16_t quantity);
/* @casm-stub addr=0x62C8 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1A2E_62c8(void);
#ifdef __CASM__
/* @casm-stub addr=0x63B8 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D8E_63b8(int16_t unit, int16_t commodity, int16_t requested);
#else
#define europe_call_ovl_04_thunk_1D8E_63b8 europe_routine_1ebc
#endif
/* @casm-stub addr=0x6408 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E6E_6408(void);
/* @casm-stub addr=0x6412 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E8A_6412(void);
/* @casm-stub addr=0x6421 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1EB4_6421(void);
/* @casm-stub addr=0x62DC seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B18_62dc(void);
/* @casm-stub addr=0x636D seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CBC_636d(int16_t update_mode, int16_t commodity_filter);
#ifdef __CASM__
/* @casm-stub addr=0x63CC seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DC6_63cc(int16_t unit, int16_t cargo_slot, int16_t max_amount);
#else
#define europe_call_ovl_04_thunk_1DC6_63cc europe_routine_1f0c
#endif
/* @casm-stub addr=0x631D seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1BDC_631d(void);
/* @casm-stub addr=0x62FF seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B88_62ff(int16_t ship_rank);
#ifdef __CASM__
/* @casm-stub addr=0x6386 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D02_6386(int16_t unit, int16_t commodity, int16_t ask_amount);
#else
#define europe_call_ovl_04_thunk_1D02_6386 europe_routine_23c4
#endif
/* @casm-stub addr=0x63F4 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E36_63f4(void);
#ifdef __CASM__
/* @casm-stub addr=0x632C seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C06_632c(int16_t commodity);
#else
#define europe_call_ovl_04_thunk_1C06_632c request_boycott_relief
#endif
#ifdef __CASM__
/* @casm-stub addr=0x62EB seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B42_62eb(int16_t unit, int16_t commodity, int16_t execute_trade, int16_t ask_amount);
#else
#define europe_call_ovl_04_thunk_1B42_62eb europe_routine_1fa2
#endif
/* @casm-stub addr=0x6390 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D1E_6390(int16_t unit, int16_t dock_menu);
/* @casm-stub addr=0x63E0 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DFE_63e0(void);
/* @casm-stub addr=0x63FE seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E52_63fe(int16_t unit, int16_t drag_kind);
/* @casm-stub addr=0x6336 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C22_6336(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity);
/* @casm-stub addr=0x63AE seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D72_63ae(int16_t commodity, int16_t quantity);
/* @casm-stub addr=0x6368 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CAE_6368(void);
/* @casm-stub addr=0x6417 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E98_6417(void);
/* @casm-stub addr=0x641C seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1EA6_641c(int16_t unit, int16_t drag_kind);
/* @casm-stub addr=0x639A seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D3A_639a(int16_t commodity);
#ifdef __CASM__
/* @casm-stub addr=0x63E5 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E0C_63e5(int16_t unit_rank);
#else
#define europe_call_ovl_04_thunk_1E0C_63e5 find_nth_europe_land_unit
#endif
/* @casm-stub addr=0x63C2 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1DAA_63c2(void);
/* @casm-stub addr=0x63EF seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E28_63ef(void);
#ifdef __CASM__
/* @casm-stub addr=0x62E1 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B26_62e1(int16_t requested_type);
#else
#define europe_call_ovl_04_thunk_1B26_62e1 create_europe_unit
#endif
/* @casm-stub addr=0x62CD seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1AE0_62cd(int16_t dialog_key_offset, int16_t tax_delta);
/* @casm-stub addr=0x62D2 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1AFC_62d2(int16_t force_specialist);
/* @casm-stub addr=0x6395 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1D2C_6395(int16_t from_lost_city, int16_t from_crosses);
/* @casm-stub addr=0x630E seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1BB2_630e(void);
/* @casm-stub addr=0x6372 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CCA_6372(void);
#ifdef __CASM__
/* @casm-stub addr=0x634A seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C5A_634a(void);
#else
#define europe_call_ovl_04_thunk_1C5A_634a europe_routine_1aba
#endif
/* @casm-stub addr=0x6403 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E60_6403(void);
/* @casm-stub addr=0x62BE seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_0582_62be(int16_t nation_index);
/* @casm-stub addr=0x63F9 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1E44_63f9(void);
/* @casm-stub addr=0x6363 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1CA0_6363(int16_t key);
/* @casm-stub addr=0x62D7 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B0A_62d7(void);
/* @casm-stub addr=0x5580 seg=0x0000 cc=near-caller */
extern int16_t europe_local_5580(void);
/* @casm-stub addr=0x62E6 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B34_62e6(int16_t nation_index, int16_t status_offset);
#ifdef __CASM__
/* @casm-stub addr=0x62FA seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1B7A_62fa(void);
#else
#define europe_call_ovl_04_thunk_1B7A_62fa handle_king_events
#endif
/* @casm-stub addr=0x6359 seg=0x0000 cc=far-caller */
extern int16_t europe_call_ovl_04_thunk_1C84_6359(void);

/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void europe_append_far_text(uint8_t far *text);
/* @casm-stub addr=0x181F:0x01AA cc=far-caller */
extern void europe_render_buffer_text(uint8_t far *text, int16_t x, int16_t y, int16_t col, int16_t row);

#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern int8_t *europe_nation_market_bytes;
#else
#define europe_nation_market_bytes (((int8_t *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9700 */
extern int8_t europe_trade_adjustment_bytes[];
#else
#define europe_trade_adjustment_bytes (((int8_t *)(void *)(g_dos_ds + 0x9700)))
#endif

/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern void europe_blit_rect(int16_t x, int16_t y, int16_t width, int16_t height, int16_t dest_height, int16_t dest_stride, int16_t dest_offset, int16_t dest_segment, int16_t src_height, int16_t src_stride, int16_t src_offset, int16_t src_segment);

#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void europe_draw_background_layer(int16_t sprite, int16_t mode, int16_t width, int16_t a, int16_t b, int16_t c, int16_t d);
#else
#define europe_draw_background_layer set_visitor_inner_18962
#endif

#ifdef __CASM__
/* @casm-stub addr=0x63BD seg=0x0000 cc=far-caller */
extern void europe_update_dialog_part_a(int16_t arg);
#else
#define europe_update_dialog_part_a europe_routine_127c
#endif
#ifdef __CASM__
/* @casm-stub addr=0x640D seg=0x0000 cc=far-caller */
extern void europe_update_dialog_part_b(int16_t arg);
#else
#define europe_update_dialog_part_b europe_routine_1382
#endif

/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void europe_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);

/* @casm-stub addr=0x181F:0x0114 cc=far-callee */
extern int16_t europe_measure_string(uint8_t far *text);

/* @casm-stub addr=0x181F:0x0AF6 cc=far-caller */
extern void europe_debit_nation(int16_t nation, int32_t cost);
/* @casm-stub addr=0x181F:0x0D58 cc=far-callee */
extern void europe_load_cargo(int16_t unit, int16_t commodity, int16_t quantity);

#ifdef __CASM__
/* @casm-mem addr=0x314C */
extern uint8_t europe_unit_flag_bytes[];
#else
#define europe_unit_flag_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3159 */
extern uint8_t europe_unit_cargo_bytes[];
#else
#define europe_unit_cargo_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x15)))
#endif

#ifdef __CASM__
/* @casm-mem addr=0x93D8 */
extern int16_t europe_menu_string_ids[];
#else
#define europe_menu_string_ids (((int16_t *)(void *)(g_dos_ds + 0x93D8)))
#endif

/* @casm-stub addr=0x181F:0x00B0 cc=far-caller */
extern void europe_render_dialog(int16_t redraw, uint8_t far *text);

#ifdef __CASM__
/* @casm-mem addr=0x8394 */
extern int16_t europe_difficulty_palette_ids[];
#else
#define europe_difficulty_palette_ids (((int16_t *)(void *)(g_dos_ds + 0x8394)))
#endif
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t europe_show_king_message(uint8_t *resource, uint8_t *key, int16_t variant);
#ifdef __CASM__
/* @casm-mem addr=0x93B2 */
extern int16_t europe_unit_type_text_ids[];
#else
#define europe_unit_type_text_ids (((int16_t *)(void *)(g_dos_ds + 0x93B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 note="Unit type byte, stride 28 per record." */
extern uint8_t europe_unit_type_bytes[];
#else
#define europe_unit_type_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5237 note="UnitTypeProps cargo capacity byte, stride 14 per type." */
extern uint8_t europe_unit_cargo_capacity_bytes[];
#else
#define europe_unit_cargo_capacity_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DBA */
extern int16_t europe_word_table_2dba[];
#else
#define europe_word_table_2dba (((int16_t *)(void *)(g_dos_ds + 0x2DBA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern int16_t europe_unit_type_name_table[];
#else
#define europe_unit_type_name_table (((int16_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5232 */
extern uint8_t europe_unit_type_sprite_bytes[];
#else
#define europe_unit_type_sprite_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5426 */
extern uint8_t europe_nation_names_5426[];
#else
#define europe_nation_names_5426 (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x18)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E30 */
extern uint32_t europe_timer_9e30;
#else
#define europe_timer_9e30 ((((casm_u_u32 *)(void *)(g_dos_ds + 0x9E30))->v))
#endif
/* @casm-stub addr=0x63C7 seg=0x0000 cc=far-caller */
extern int16_t europe_show_unit_event_1db8(int16_t unit_index, int16_t event_id);
/* @casm-stub addr=0x62C8 seg=0x0000 cc=far-caller */
extern int16_t europe_call_1a2e_2args(int16_t commodity, int16_t quantity);
/* @casm-stub addr=0x62F0 seg=0x0000 cc=far-caller */
extern int16_t show_europe_dialog_32(int16_t repaint, int32_t timeout);
#ifdef __CASM__
/* @casm-mem addr=0x07EE */
extern int16_t europe_word_07ee;
#else
#define europe_word_07ee ((((casm_u_i16 *)(void *)(g_dos_ds + 0x07EE))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t europe_str_game_087c[];
#else
#define europe_str_game_087c (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1046 */
extern uint8_t europe_str_lparen_1046[];
#else
#define europe_str_lparen_1046 (((uint8_t *)(void *)(g_dos_ds + 0x1046)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1048 */
extern uint8_t europe_str_rparen_1048[];
#else
#define europe_str_rparen_1048 (((uint8_t *)(void *)(g_dos_ds + 0x1048)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x109C */
extern uint8_t europe_str_kingnothing_109c[];
#else
#define europe_str_kingnothing_109c (((uint8_t *)(void *)(g_dos_ds + 0x109C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10A8 */
extern uint8_t europe_str_kinglower_10a8[];
#else
#define europe_str_kinglower_10a8 (((uint8_t *)(void *)(g_dos_ds + 0x10A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10B2 */
extern uint8_t europe_str_kingraise_10b2[];
#else
#define europe_str_kingraise_10b2 (((uint8_t *)(void *)(g_dos_ds + 0x10B2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3148 */
extern uint8_t europe_unit_order_bytes[];
#else
#define europe_unit_order_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x315B */
extern int8_t europe_unit_transport_bytes[];
#else
#define europe_unit_transport_bytes (((int8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x17)))
#endif
/* @casm-stub addr=0x181F:0x0056 cc=far-caller */
extern void europe_display_and_wait_1(int16_t arg);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0088 cc=far-caller */
extern void europe_call_181f_0088(void);
#else
#define europe_call_181f_0088 truncate_overlay_string_tail
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FC3 */
extern uint8_t europe_str_0fc3[];
#else
#define europe_str_0fc3 (((uint8_t *)(void *)(g_dos_ds + 0x0FC3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FC5 */
extern uint8_t europe_str_0fc5[];
#else
#define europe_str_0fc5 (((uint8_t *)(void *)(g_dos_ds + 0x0FC5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8864 */
extern int16_t europe_market_table_8864[];
#else
#define europe_market_table_8864 (((int16_t *)(void *)(((uint8_t *)(void *)Nation) + 0x5C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA2 */
extern int16_t europe_cargo_name_ids_8ea2[];
#else
#define europe_cargo_name_ids_8ea2 (((int16_t *)(void *)(g_dos_ds + 0x8EA2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern uint8_t europe_unit_x_bytes[];
#else
#define europe_unit_x_bytes (((uint8_t *)(void *)((uint8_t *)(void *)Unit)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x539C */
extern int16_t europe_unit_count_539c;
#else
#define europe_unit_count_539c ((*(int16_t *)(void *)&unit_count))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x539E */
extern int16_t europe_colony_count_539e;
#else
#define europe_colony_count_539e ((*(int16_t *)(void *)&colony_count))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D60 */
extern uint8_t europe_colony_nation_5d60[];
#else
#define europe_colony_nation_5d60 (((uint8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1A)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D65 */
extern int8_t europe_colony_pop_5d65[];
#else
#define europe_colony_pop_5d65 (((int8_t *)(void *)(((uint8_t *)(void *)Colony) + 0x1F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 */
extern uint8_t europe_nation_flags_8808[];
#else
#define europe_nation_flags_8808 (((uint8_t *)(void *)((uint8_t *)(void *)Nation)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F */
extern uint8_t europe_player_control_543f[];
#else
#define europe_player_control_543f (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif
/* @casm-stub addr=0x181F:0x0652 cc=far-caller */
extern int16_t europe_ovl_23_thunk_0652(uint16_t text_offset, int16_t mode);
#ifdef __CASM__
/* @casm-mem addr=0x1084 */
extern uint8_t europe_str_kingno_1084[];
#else
#define europe_str_kingno_1084 (((uint8_t *)(void *)(g_dos_ds + 0x1084)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x108B */
extern uint8_t europe_str_kingfund_108b[];
#else
#define europe_str_kingfund_108b (((uint8_t *)(void *)(g_dos_ds + 0x108B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9CB0 */
extern int32_t europe_dword_9cb0;
#else
#define europe_dword_9cb0 ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9CB0))->v))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1D44 seg=0x0000 cc=near-caller reg-args=ax */
extern int16_t europe_local_1d44_ax(int16_t arg);
#else
#define europe_local_1d44_ax europe_routine_1d44
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9704 */
extern uint8_t europe_shift_table_9704[];
#else
#define europe_shift_table_9704 (((uint8_t *)(void *)(g_dos_ds + 0x9704)))
#endif

/* Forward declarations for helpers used before their original declaration sites. */
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t euQ_text_width(int16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);
#ifdef __CASM__
/* @casm-mem addr=0x08A0 */
extern int16_t euQ_word_08a0;
#else
#define euQ_word_08a0 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x08A0))->v))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x035C cc=far-caller */
extern int16_t euM_clamp_value(int16_t limit, int16_t low, int16_t value);
#else
#define euM_clamp_value clamp_value
#endif
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,bx,dx */
extern void e1696_fill_rect(int16_t x, int16_t fill_width, int16_t y, uint8_t color, int16_t height, int16_t surface_height, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x62CD seg=0x0000 cc=far-caller */
extern int16_t euK_show_tax_event(uint8_t *text, int16_t amount);
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuropeUnitTypeEntry {
  uint16_t name_id;
  uint8_t sprite;
  uint8_t pad[11];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern struct EuropeUnitTypeEntry europe_unit_type_entry[];
#else
#define europe_unit_type_entry (((struct EuropeUnitTypeEntry *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif

/* Select the active European nation record (DS:0x84FC) and index (DS:0x9E12). */
/* @casm-func addr=0x0000 seg=0x0000 size=21 cc=far-caller label=ovl_04_thunk_0582 */
void select_europe_nation(int16_t nation_index) {
  /* @casm loc=ax */ int16_t nation = nation_index;
  europe_nation_index = nation;
#ifndef __CASM__
  if (nation >= 0 && nation < 4) current_nation = &Nation[nation];
#endif
  nation = nation * EUROPE_NATION_RECORD_SIZE;
  nation += 0x8808;
  europe_nation_offset = nation;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Return the buy (ask) price for `commodity` in the selected nation's European market. */
/* @casm-func addr=0x0016 seg=0x0000 size=42 cc=far-caller save-regs=si locals="uint8_t reserved_02[2]" label=ovl_04_thunk_1C3E */
int16_t get_europe_adjusted_commodity_price(int16_t commodity) {
  uint8_t reserved_02[2];
  /* @casm loc=bx */ int16_t scaled_commodity = commodity;
  int16_t price = scaled_commodity;
  scaled_commodity <<= 3;
  scaled_commodity += price;
  price = europe_trade_adjustment_bytes[scaled_commodity];
  {
    /* @casm loc=bx */ int8_t *market = europe_nation_market_bytes;
    /* @casm loc=si */ int16_t commodity_index = commodity;
    /* @casm loc=cx */ int16_t adjustment = price;
    price = market[commodity_index + 76];
    if ((price += adjustment) >= 0) goto done;
  }
  /* @casm form=sub-zero */ price = 0;
done:
  return price;
}

/* Return the sell (bid) price for `commodity` in the selected nation's European market. */
/* @casm-func addr=0x0040 seg=0x0000 size=24 cc=far-caller save-regs=si locals="uint8_t reserved_02[2]" label=ovl_04_thunk_19EA */
int16_t get_europe_discounted_commodity_price(int16_t commodity) {
  uint8_t reserved_02[2];
  /* @casm loc=bx */ int8_t *market = europe_nation_market_bytes;
  /* @casm loc=si */ int16_t commodity_index = commodity;
  /* @casm loc=ax */ int16_t price = market[commodity_index + 76];
  if ((/* @casm form=dec */ --price) < 0) {
    /* @casm form=sub-zero */ price = 0;
  }
  return price;
}
#ifdef __CASM__
/* @casm-mem addr=0x8904 */
extern int32_t euMarket_nation_totals[];
#else
#define euMarket_nation_totals (((int32_t *)(void *)(((uint8_t *)(void *)Nation) + 0xFC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x96FC */
extern int8_t euMarket_properties[];
#else
#define euMarket_properties (((int8_t *)(void *)(g_dos_ds + 0x96FC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x538A */
extern int16_t euMarket_word_538a;
#else
#define euMarket_word_538a ((*(int16_t *)(void *)&year))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84BC */
extern uint8_t euMarket_display_prices[];
#else
#define euMarket_display_prices (((uint8_t *)(void *)(((uint8_t *)(void *)cargo_price_bytes))))
#endif

/* Update European commodity prices and pressure accumulators for the active nation.
 *    `update_mode`: 0 = normal turn/trade update, non-zero = initialization/reclamp mode.
 *    `commodity_filter`: -1 = all commodities, >= 0 = only that commodity. */
/* @casm-func addr=0x0058 seg=0x0000 size=1424 cc=far-caller save-regs=di,si locals="int32_t current, uint8_t reserved_06[2], int32_t sum, uint8_t text_byte_0c, int32_t totals[16], int32_t ratio, int16_t price_changed, int16_t source_nation, int16_t price_direction, int32_t divisor, uint8_t text_byte_5c, int16_t commodity_index, uint8_t reserved_62[4], int16_t pressure_decay, int16_t price_midpoint" label=ovl_04_thunk_1CBC */
void update_europe_market_prices(int16_t update_mode, int16_t commodity_filter) {
  int32_t current, sum, ratio, divisor;
  int32_t totals[16];
  uint8_t reserved_06[2], reserved_62[4], text_byte_0c, text_byte_5c;
  int16_t price_changed, source_nation, price_direction, commodity_index, pressure_decay, price_midpoint;
  /* @casm loc=si */ int16_t good;
  /* @casm loc=ax */ int16_t direction;
  commodity_index = CARGO_FOOD;
collect_commodity_totals:
  {
    /* @casm loc=bx */ int16_t index = commodity_index;
    /* @casm wide=dx:ax */ int32_t value = (int32_t)europe_word_table_53ea[index];
    /* @casm loc=si */ int16_t offset = commodity_index;
    offset <<= 2;
    *(int32_t *)((uint8_t *)totals + offset) = value;
  }
  source_nation = 0;
accumulate_nation_trade:
  {
    /* @casm loc=bx */ int16_t index = source_nation * 79;
    index += commodity_index;
    /* @casm wide=dx:ax */ int32_t value = euMarket_nation_totals[index];
    if (/* @casm form=or */ (int16_t)(value >> 16) > 0) goto positive;
    /* @casm flags=reuse */ if ((int16_t)(value >> 16) >= 0) goto positive;
    {
      /* @casm loc=dx form=sub-zero */ uint16_t high = 0;
      /* @casm form=sub-zero */ uint16_t low = 0;
      value = (int32_t)casm_make32(high, low);
    }
positive:
    {
      /* @casm loc=si */ int16_t offset = commodity_index;
      offset <<= 2;
      *(int32_t *)((uint8_t *)totals + offset) += value;
    }
  }
  /* @casm form=inc */ ++source_nation;
  if (source_nation < EUROPEAN_NATION_COUNT) goto accumulate_nation_trade;
  if (update_mode != 0) goto next_total_commodity;
  if (europe_nation_index != NATION_ENGLISH) goto next_total_commodity;
  {
    /* @casm loc=si */ int16_t offset = commodity_index;
    offset <<= 2;
    /* @casm wide=dx:ax */ int32_t value = *(int32_t *)((uint8_t *)totals + offset);
    value >>= 1;
    value >>= 1;
    value >>= 1;
    value >>= 1;
    value >>= 1;
    value >>= 1;
    value >>= 1;
    europe_word_table_53ea[commodity_index] -= (int16_t)value;
  }
next_total_commodity:
  /* @casm form=inc */ ++commodity_index;
  /* @casm branch=near */ if (commodity_index < EUROPE_COMMODITY_COUNT) goto collect_commodity_totals;
  {
    /* @casm wide=dx:ax */ int32_t value = (*(int32_t *)((uint8_t *)totals + 36));
    value += (*(int32_t *)((uint8_t *)totals + 40));
    value += (*(int32_t *)((uint8_t *)totals + 44));
    value += (*(int32_t *)((uint8_t *)totals + 48));
    if (/* @casm form=or */ (int16_t)(value >> 16) > 0) goto sum_ready;
    /* @casm flags=reuse */ if ((int16_t)(value >> 16) < 0) goto sum_ready_clamp;
    if ((uint16_t)value >= 1) goto sum_ready;
sum_ready_clamp:
    {
      /* @casm loc=dx form=sub-zero */ uint16_t high = 0;
      /* @casm loc=ax */ uint16_t low = 1;
      value = (int32_t)casm_make32(high, low);
    }
sum_ready:
    sum = value;
  }
  commodity_index = CARGO_RUM;
  /* @casm branch=near pad=nop */ goto check_next_price;
finished_goods_nonpositive_direction:
  {
    if (/* @casm form=or */ direction < 0) goto finished_goods_negative_direction;
    /* @casm form=sub-zero */ direction = 0;
    goto store_finished_goods_direction;
finished_goods_negative_direction:
    direction = -1;
store_finished_goods_direction:
    price_direction = direction;
  }
  {
    /* @casm loc=bx */ int16_t index = good;
    /* @casm loc=ax */ int16_t copy = good;
    index <<= 3;
    index += copy;
    {
      /* @casm loc=ax */ int16_t midpoint = euMarket_properties[index + 6];
      /* @casm loc=cx */ int16_t saved = midpoint;
      midpoint = euMarket_properties[index + 5];
      midpoint += saved;
      midpoint = (/* @casm form=shift */ midpoint / 2);
      price_midpoint = midpoint;
    }
    if (update_mode == 0) goto adjust_finished_goods_pressure;
    {
      /* @casm wide=dx:ax */ int32_t minimum = (int32_t)euMarket_properties[index + 2];
      if (minimum >= ratio) goto min_ready;
      /* @casm order=hi-first */ minimum = ratio;
min_ready:
      ratio = minimum;
    }
    {
      /* @casm wide=dx:ax */ int32_t maximum = (int32_t)euMarket_properties[index + 3];
      if (maximum <= ratio) goto max_ready;
      /* @casm order=hi-first */ maximum = ratio;
max_ready:
      ratio = maximum;
      {
        int8_t price = (int8_t)maximum;
        /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
        record[good + 76] = price;
      }
    }
    goto next_commodity_price;
  }
adjust_finished_goods_pressure:
  {
    /* @casm loc=ax */ int16_t value = price_direction;
    value *= price_midpoint;
    value *= 100;
    good <<= 1;
    {
      /* @casm loc=bx */ uint8_t *record = (uint8_t *)europe_nation_market_bytes;
      *(int16_t *)(record + good + 92) += value;
    }
  }
next_commodity_price:
  /* @casm form=inc */ ++commodity_index;
check_next_price:
  if (commodity_index > CARGO_COATS) goto finish_finished_goods;
  if (commodity_filter < 0) goto next_finished_good;
  {
    /* @casm loc=ax */ int16_t filter = commodity_filter;
    if (/* @casm form=dir-rm */ commodity_index != filter) goto next_commodity_price;
  }
next_finished_good:
  {
    /* @casm loc=si */ int16_t offset = commodity_index;
    offset <<= 2;
    /* @casm wide=dx:ax */ int32_t value = *(int32_t *)((uint8_t *)totals + offset);
    if (/* @casm form=or */ (int16_t)(value >> 16) > 0) goto total_ready;
    /* @casm flags=reuse */ if ((int16_t)(value >> 16) < 0) goto total_ready_clamp;
    if ((uint16_t)value >= 1) goto total_ready;
total_ready_clamp:
    {
      /* @casm loc=dx form=sub-zero */ uint16_t high = 0;
      /* @casm loc=ax */ uint16_t low = 1;
      value = (int32_t)casm_make32(high, low);
    }
total_ready:
    *(int32_t *)((uint8_t *)totals + offset) = value;
    /* @casm wide=dx:ax */ int32_t computed = (/* @casm order=rtl */ crt_signed_long_divide((/* @casm form=shift-add */ sum * 3L), value));
    ratio = computed;
    /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
    good = commodity_index;
    /* @casm loc=cx */ int16_t old = (int16_t)computed;
    direction = *(record + good + 76);
    /* @casm loc=bx */ int16_t high = (int16_t)(computed >> 16);
    /* @casm wide=dx:ax */ int32_t saved_price = (int32_t)direction;
    current = saved_price;
    direction = (int16_t)saved_price - old;
    price_direction = direction;
    if (/* @casm form=or */ direction > 0) goto finished_goods_positive_direction;
    /* @casm branch=near */ goto finished_goods_nonpositive_direction;
finished_goods_positive_direction:
    direction = 1;
    /* @casm branch=near pad=nop2 */ goto store_finished_goods_direction;
  }
finish_finished_goods:
  /* @casm branch=near */ if (update_mode != 0) goto done;
  {
    /* @casm wide=dx:ax */ int32_t value = (*(int32_t *)((uint8_t *)totals + 16));
    value >>= 1;
    value += (*(int32_t *)((uint8_t *)totals + 4));
    value += (*(int32_t *)((uint8_t *)totals + 8));
    value += (*(int32_t *)((uint8_t *)totals + 12));
    if (/* @casm form=or */ (int16_t)(value >> 16) > 0) goto second_sum_ready;
    /* @casm flags=reuse */ if ((int16_t)(value >> 16) < 0) goto second_sum_ready_clamp;
    if ((uint16_t)value >= 1) goto second_sum_ready;
second_sum_ready_clamp:
    {
      /* @casm loc=dx form=sub-zero */ uint16_t high = 0;
      /* @casm loc=ax */ uint16_t low = 1;
      value = (int32_t)casm_make32(high, low);
    }
second_sum_ready:
    sum = value;
  }
  commodity_index = CARGO_SUGAR;
  goto check_raw_good;
raw_goods_nonpositive_direction:
  {
    if (/* @casm form=or */ direction < 0) goto raw_goods_negative_direction;
    /* @casm form=sub-zero */ direction = 0;
    goto store_raw_goods_direction;
raw_goods_negative_direction:
    direction = -1;
store_raw_goods_direction:
    price_direction = direction;
  }
  {
    /* @casm loc=bx */ int16_t index = good;
    /* @casm loc=ax */ int16_t copy = good;
    index <<= 3;
    index += copy;
    {
      /* @casm loc=ax */ int16_t midpoint = euMarket_properties[index + 6];
      /* @casm loc=cx */ int16_t saved = midpoint;
      midpoint = euMarket_properties[index + 5];
      midpoint += saved;
      midpoint = (/* @casm form=shift */ midpoint / 2);
      price_midpoint = midpoint;
      midpoint *= price_direction;
      good <<= 1;
      {
        /* @casm loc=bx */ uint8_t *record = (uint8_t *)europe_nation_market_bytes;
        *(int16_t *)(record + good + 92) += midpoint;
      }
    }
  }
next_raw_good:
  /* @casm form=inc */ ++commodity_index;
check_raw_good:
  /* @casm branch=near */ if (commodity_index > CARGO_FURS) goto begin_pressure_updates;
  if (commodity_filter < 0) goto calculate_raw_good_target;
  {
    /* @casm loc=ax */ int16_t filter = commodity_filter;
    if (/* @casm form=dir-rm */ commodity_index != filter) goto next_raw_good;
  }
calculate_raw_good_target:
  {
    /* @casm loc=si */ int16_t offset = commodity_index;
    offset <<= 2;
    /* @casm wide=dx:ax */ int32_t value = *(int32_t *)((uint8_t *)totals + offset);
    divisor = value;
    if (commodity_index == CARGO_FURS) {
      value >>= 1;
      divisor = value;
    }
    if (/* @casm form=or */ (int16_t)(value >> 16) > 0) goto divisor_ready;
    /* @casm flags=reuse */ if ((int16_t)(value >> 16) < 0) goto divisor_ready_clamp;
    if ((uint16_t)value >= 1) goto divisor_ready;
divisor_ready_clamp:
    {
      /* @casm loc=dx form=sub-zero */ uint16_t high = 0;
      /* @casm loc=ax */ uint16_t low = 1;
      value = (int32_t)casm_make32(high, low);
    }
divisor_ready:
    divisor = value;
    /* @casm wide=dx:ax */ int32_t computed = (/* @casm order=rtl */ crt_signed_long_divide((/* @casm form=shift-add */ sum * 3L), value));
    ratio = computed;
    if (commodity_index != CARGO_FURS) goto compare_raw_good_price;
    if (euMarket_word_538a >= 1700) goto check_early_fur_price;
    computed += 1L;
    ratio = computed;
  }
check_early_fur_price:
  if (euMarket_word_538a >= 1600) goto compare_raw_good_price;
  ratio += 1L;
compare_raw_good_price:
  {
    /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
    good = commodity_index;
    direction = *(record + good + 76);
    /* @casm wide=dx:ax */ int32_t saved_price = (int32_t)direction;
    current = saved_price;
    direction = (int16_t)saved_price - (int16_t)ratio;
    price_direction = direction;
    if (/* @casm form=or */ direction > 0) goto raw_goods_positive_direction;
    /* @casm branch=near */ goto raw_goods_nonpositive_direction;
raw_goods_positive_direction:
    direction = 1;
    /* @casm branch=near pad=nop */ goto store_raw_goods_direction;
  }
begin_pressure_updates:
  commodity_index = CARGO_FOOD;
filter_pressure_commodity:
  if (commodity_filter < 0) goto get_price_cap;
  {
    /* @casm loc=ax */ int16_t filter = commodity_filter;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ commodity_index != filter) goto next_pressure_commodity;
  }
get_price_cap:
  {
    /* @casm loc=bx */ int16_t index = commodity_index;
    /* @casm loc=ax */ int16_t copy = index;
    index <<= 3;
    index += copy;
    text_byte_5c = (uint8_t)euMarket_properties[index + 3];
  }
  if (commodity_index < CARGO_TOOLS) goto calculate_pressure_decay;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto ai_price_cap;
  if (Player[europe_nation_index].control == PLAYER_CONTROL_HUMAN) goto calculate_pressure_decay;
ai_price_cap:
  {
    /* @casm loc=ax */ int16_t year = turn;
    year -= 600;
    {
      /* @casm loc=cx */ int16_t hundred = 100;
      year = year / hundred;
    }
    {
      uint8_t extra = difficulty;
      extra -= 4;
      extra <<= 1;
      extra += (uint8_t)year;
      text_byte_5c += extra;
    }
  }
  if (commodity_filter >= 0) goto calculate_pressure_decay;
  {
    int8_t cap = (int8_t)text_byte_5c;
    /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
    /* @casm loc=si */ int16_t offset = commodity_index;
    if (/* @casm form=dir-rm */ *(record + offset + 76) <= cap) goto calculate_pressure_decay;
    /* @casm loc=si */ int16_t index = offset;
    /* @casm loc=ax */ int16_t copy = index;
    index <<= 3;
    index += copy;
    {
      /* @casm loc=ax */ int16_t adjustment = euMarket_properties[index + 6];
      adjustment *= 100;
      index = commodity_index;
      index <<= 1;
      *(int16_t *)(record + index + 92) += adjustment;
    }
  }
calculate_pressure_decay:
  price_changed = 0;
  {
    /* @casm loc=bx */ int16_t index = commodity_index;
    /* @casm loc=ax */ int16_t copy = index;
    index <<= 3;
    index += copy;
    {
      /* @casm loc=ax */ int16_t adjustment = euMarket_properties[index + 7];
      pressure_decay = adjustment;
      if (europe_nation_index != NATION_DUTCH) goto apply_pressure_decay;
      if ((europe_byte_538e & 1) == 0) goto apply_pressure_decay;
#ifdef __CASM__
      adjustment <<= 1;
#else
      adjustment = (int16_t)((uint16_t)adjustment << 1);
#endif
      pressure_decay = adjustment;
    }
  }
apply_pressure_decay:
  {
    /* @casm loc=bx */ int16_t index = commodity_index;
    /* @casm loc=ax */ int16_t copy = index;
    index <<= 3;
    index += copy;
    /* @casm loc=ax */ int16_t midpoint = (int16_t)((int8_t)-100 * euMarket_properties[index + 5]);
    price_midpoint = midpoint;
    /* @casm loc=cx */ int16_t adjust = pressure_decay;
    {
      /* @casm loc=si */ int16_t offset = commodity_index;
      offset <<= 1;
      {
        /* @casm loc=bx */ uint8_t *record = (uint8_t *)europe_nation_market_bytes;
        *(int16_t *)(record + offset + 92) += adjust;
        adjust = *(int16_t *)(record + offset + 92);
        if (midpoint < adjust) goto check_downward_pressure;
        adjust -= midpoint;
        *(int16_t *)(record + offset + 92) = adjust;
        {
          int8_t cap = (int8_t)text_byte_5c;
          /* @casm loc=di */ int16_t id = commodity_index;
          if (/* @casm form=dir-rm */ *(int8_t *)(record + id + 76) >= cap) goto check_downward_pressure;
          /* @casm form=inc */ ++*(uint8_t *)(record + id + 76);
          if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto check_downward_pressure;
          if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto check_downward_pressure;
          (/* @casm order=rtl */ ovl_23_thunk_0438(0, *(int16_t *)((uint8_t *)europe_word_table_97c0 + offset)));
          {
            /* @casm loc=bx */ int16_t nation = europe_nation_index;
            nation <<= 1;
            (/* @casm order=rtl */ ovl_23_thunk_0438(1, *(int16_t *)((uint8_t *)europe_word_table_838c + nation)));
          }
          ovl_23_thunk_09AE(0, (int32_t)europe_call_ovl_04_thunk_19EA_62c3(id));
          europe_ovl_23_thunk_0652(0x0fa8, 2);
        }
      }
    }
  }
check_downward_pressure:
  /* @casm branch=near */ if (price_changed != 0) goto finish_pressure_update;
  {
    /* @casm loc=bx */ int16_t index = commodity_index;
    /* @casm loc=ax */ int16_t copy = index;
    index <<= 3;
    index += copy;
    /* @casm loc=ax */ int16_t midpoint = (int16_t)((int8_t)100 * euMarket_properties[index + 6]);
    price_midpoint = midpoint;
    {
      /* @casm loc=si */ int16_t offset = commodity_index;
      offset <<= 1;
      /* @casm loc=cx */ int16_t saved_index = index;
      {
        /* @casm loc=bx */ uint8_t *record = (uint8_t *)europe_nation_market_bytes;
        if (midpoint > *(int16_t *)(record + offset + 92)) goto finish_pressure_update;
        *(int16_t *)(record + offset + 92) -= midpoint;
        {
          /* @casm loc=di */ int16_t id = saved_index;
          int8_t cap = *(euMarket_properties + id + 2);
          id = commodity_index;
          if (/* @casm form=dir-rm */ *(int8_t *)(record + id + 76) <= cap) goto finish_pressure_update;
          /* @casm form=dec */ --*(uint8_t *)(record + id + 76);
          if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto finish_pressure_update;
          if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto finish_pressure_update;
          (/* @casm order=rtl */ ovl_23_thunk_0438(0, *(int16_t *)((uint8_t *)europe_word_table_97c0 + offset)));
          {
            /* @casm loc=bx */ int16_t nation = europe_nation_index;
            nation <<= 1;
            (/* @casm order=rtl */ ovl_23_thunk_0438(1, *(int16_t *)((uint8_t *)europe_word_table_838c + nation)));
          }
          ovl_23_thunk_09AE(0, (int32_t)europe_call_ovl_04_thunk_19EA_62c3(id));
          europe_ovl_23_thunk_0652(0x0fb0, 2);
        }
      }
    }
  }
finish_pressure_update:
  if (commodity_filter >= 0) {
    {
      /* @casm loc=ax */ int16_t adjustment = pressure_decay;
      /* @casm loc=si */ int16_t offset = commodity_index;
      offset <<= 1;
      /* @casm loc=bx */ uint8_t *record = (uint8_t *)europe_nation_market_bytes;
      *(int16_t *)(record + offset + 92) -= adjustment;
    }
  }
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto choose_ai_cap;
  if (Player[europe_nation_index].control == PLAYER_CONTROL_HUMAN) goto cache_sell_price;
choose_ai_cap:
  text_byte_0c = 25;
  if (commodity_index == CARGO_MUSKETS) goto calculate_ai_cap;
  if (commodity_index == CARGO_TOOLS) goto calculate_ai_cap;
  if (commodity_index != CARGO_HORSES) goto cache_sell_price;
calculate_ai_cap:
  {
    /* @casm loc=ax */ int16_t value = (uint8_t)difficulty;
    value -= 4;
    value = -value;
    {
      /* @casm loc=cx */ int16_t copy = value;
      value <<= 1;
      value += copy;
      value >>= 1;
    }
    {
      int8_t cap = (int8_t)value;
      cap += 3;
      text_byte_0c = (uint8_t)cap;
      /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
      /* @casm loc=si */ int16_t offset = commodity_index;
      if (cap > *(record + offset + 76)) {
        cap = *(record + offset + 76);
      }
      *(record + offset + 76) = cap;
    }
  }
cache_sell_price:
  {
    /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
    /* @casm loc=si */ int16_t offset = commodity_index;
    /* @casm loc=ax */ int16_t price = *(record + offset + 76);
    /* @casm form=dec */ --price;
    if (price < 0) {
      /* @casm form=sub-zero */ price = 0;
    }
    {
      uint8_t low = (uint8_t)price;
      /* @casm loc=bx */ int16_t nation = europe_nation_index;
      nation <<= 4;
      euMarket_display_prices[nation + offset] = low;
    }
  }
next_pressure_commodity:
  /* @casm form=inc */ ++commodity_index;
  /* @casm branch=near */ if (commodity_index < EUROPE_COMMODITY_COUNT) goto filter_pressure_commodity;
done:
  return;
}

/* Return non-zero bitmask if `commodity` is boycotted by the selected nation. */
/* @casm-func addr=0x05E8 seg=0x0000 size=20 cc=far-caller label=ovl_04_thunk_1CD8 */
uint16_t is_commodity_boycotted(int16_t commodity) {
  /* @casm loc=ax */ uint16_t mask = 1;
  /* @casm loc=cl */ uint8_t shift = (uint8_t)commodity;
  mask <<= shift;
  {
    /* @casm loc=bx */ uint16_t *nation = casm_ds_u16_ptr((uint16_t)(europe_nation_offset));
    mask &= nation[16];
  }
  return mask;
}

/* Count ships in the Europe dock tile; also writes damaged-ship count to `*count_output`. */
/* @casm-func addr=0x05FC seg=0x0000 size=105 cc=near-caller locals="int16_t unit_count, int16_t unit_index" label=near_count_europe_units */
int16_t count_europe_units(int16_t *count_output) {
  int16_t unit_count, unit_index;
  /* @casm form=sub-zero */ int16_t current = 0;
  unit_count = current;
  *count_output = current;
  current = europe_nation_index;
  current -= 20;
  current = find_unit_at_tile(current, current);
  /* @casm pad=nop */ goto check;
next:
  {
    /* @casm loc=bx */ int16_t off = unit_index * UNIT_STRIDE;
    int16_t rec = off;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[off];
    /* @casm loc=cl form=wide-copy */ uint8_t unit_type = ut;
    /* @casm loc=bx form=sub-zero */ uint16_t scaled = ut;
    /* @casm loc=dx */ uint16_t base = scaled;
    scaled <<= 1;
    scaled += base;
    scaled <<= 1;
    scaled += base;
    scaled <<= 1;
    if (europe_unit_cargo_capacity_bytes[scaled] == 0) goto advance;
    {
      int16_t r = rec;
      if ((europe_unit_order_bytes[r] & 0x80) == 0) goto counted;
    }
    if (unit_type == 11) goto counted;

    /* @casm form=inc */
    ++*count_output;
  }
counted:
  /* @casm form=inc */ ++unit_count;
advance:
  current = get_unit_prev_idx(unit_index);
check:
  unit_index = current;
  if (/* @casm form=or */ current >= 0) goto next;
  return unit_count;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Return the unit index of the `ship_rank`-th ship in the Europe dock, or -1. */
/* @casm-func addr=0x0666 seg=0x0000 size=94 cc=far-caller locals="int16_t result_unit, int16_t ship_rank_cursor, int16_t unit_index" label=ovl_04_thunk_1D80 */
int16_t find_nth_europe_ship(int16_t ship_rank) {
  int16_t result_unit, ship_rank_cursor, unit_index;
  /* @casm loc=ax */ int16_t current = -1;
  ship_rank_cursor = current;
  result_unit = current;
  current = europe_nation_index;
  current -= 20;
  current = find_unit_at_tile(current, current);
  /* @casm loop=bottom-test */ while (/* @casm form=or */ (unit_index = current) >= 0) {
    {
      /* @casm loc=bx */ int16_t type = (uint8_t)Unit[unit_index].type;
      int16_t type_copy = type;
      type <<= 1;
      type += type_copy;
      type <<= 1;
      type += type_copy;
      type <<= 1;
      if (europe_unit_cargo_capacity_bytes[(uint16_t)type] == 0) goto advance;
    }
    {
      /* @casm loc=ax */ int16_t rank = ship_rank;
      /* @casm form=inc */ ++ship_rank_cursor;
      if (ship_rank_cursor != rank) goto advance;
      rank = unit_index;
      result_unit = rank;
    }
  advance:
    current = get_unit_prev_idx(unit_index);
  }
  return result_unit;
}

/* Return the unit index of the `unit_rank`-th non-ship land unit on the Europe dock, or -1. */
/* @casm-func addr=0x06C4 seg=0x0000 size=83 cc=far-caller locals="int16_t result_unit, int16_t unit_index, int16_t rank_cursor" label=ovl_04_thunk_1E0C */
int16_t find_nth_europe_land_unit(int16_t unit_rank) {
  int16_t result_unit, unit_index, rank_cursor;
  /* @casm loc=ax */ int16_t current = -1;
  rank_cursor = current;
  result_unit = current;
  current = europe_nation_index;
  current -= 20;
  current = find_unit_at_tile(current, current);
  /* @casm loop=bottom-test */ while (/* @casm form=or */ (unit_index = current) >= 0) {
    {
      /* @casm loc=bx */ int16_t offset = unit_index * UNIT_STRIDE;
      if (europe_unit_type_bytes[(uint16_t)offset] < UNIT_TYPE_SHIP_MIN) goto count;
      if (europe_unit_type_bytes[(uint16_t)offset] <= UNIT_TYPE_SHIP_MAX) goto advance;
    }
  count:
    {
      /* @casm loc=ax */ int16_t rank = unit_rank;
      /* @casm form=inc */ ++rank_cursor;
      if (rank_cursor != rank) goto advance;
      rank = unit_index;
      result_unit = rank;
    }
  advance:
    current = get_unit_prev_idx(unit_index);
  }
  return result_unit;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Create a new colonist/specialist unit on the Europe dock for `requested_type` profession. */
/* @casm-func addr=0x0718 seg=0x0000 size=174 cc=far-caller locals="int16_t unit_type, int16_t level, int16_t unit_index" label=ovl_04_thunk_1B26 */
int16_t create_europe_unit(int16_t requested_type) {
  int16_t unit_type, level, unit_index;
  /* @casm loc=ax */ int16_t current;
  unit_type = 0;
  if (requested_type == 20) {
    unit_type = 2;
  }
  if (requested_type == 24) {
    unit_type = 3;
  }
  if (requested_type == 22) {
    unit_type = 5;
  }
  if (requested_type != 21) goto create;
  unit_type = 1;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto default_level;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto default_level;
  current = (uint8_t)difficulty;
  level = current;
  goto randomize;
default_level:
  level = 1;
randomize:
  current = level;
  current += 4;
  if (/* @casm form=or */ random_in_range(0, current) != 0) goto create;
  unit_type = 4;
create:
  current = europe_nation_index;
  current -= 20;
  current = create_unit(unit_type, europe_nation_index, current, current);
  unit_index = current;
  if (/* @casm form=or */ current < 0) goto done;
  {
    /* @casm loc=bx */ int16_t offset = current * UNIT_STRIDE;
    europe_unit_flag_bytes[offset] = 1;
    unit_field_15[offset] = (uint8_t)requested_type;
    if (unit_type != 2) goto done;
    europe_unit_cargo_bytes[offset] = 100;
  }
done:
  return unit_index;
}

/* Recompute the number of dock land units and clamp the active land-unit cursor. */
/* @casm-func addr=0x07C6 seg=0x0000 size=86 cc=far-caller locals="int16_t unit_index" label=ovl_04_thunk_1BEA */
void update_europe_unit_selection(void) {
  int16_t unit_index;
  /* @casm loc=ax */ int16_t current;
  europe_word_9e2a = 0;
  current = europe_nation_index;
  current -= 20;
  current = find_unit_at_tile(current, current);
  /* @casm pad=nop */ goto check;
next:
  {
    /* @casm loc=bx */ int16_t offset = current * UNIT_STRIDE;
    if (europe_unit_type_bytes[(uint16_t)offset] < UNIT_TYPE_SHIP_MIN) goto count;
    if (europe_unit_type_bytes[(uint16_t)offset] <= UNIT_TYPE_SHIP_MAX) goto advance;
  }
count:
  /* @casm form=inc */ ++europe_word_9e2a;
advance:
  current = get_unit_prev_idx(unit_index);
check:
  unit_index = current;
  if (/* @casm form=or */ current >= 0) goto next;
  if (europe_word_9e2a == 0) goto done;
  current = europe_word_9e2a;
  if (europe_word_9e2c < current) goto done;
  europe_word_9e2c = 0;
done:
  return;
}

/* Refresh Europe ship count and land-unit selection counters. */
/* @casm-func addr=0x081C seg=0x0000 size=25 cc=far-caller no-prologue label=ovl_04_thunk_1C76 */
void europe_routine_081c(void) {
  europe_word_0fa2 = europe_local_05fc(0xfa4);
  /* @casm form=sub-zero */ int16_t first_unit = 0;
  europe_word_9e20 = first_unit;
  europe_word_9e1c = first_unit;
  europe_call_ovl_04_thunk_1BEA_6322();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Blit a rectangular slice from the Europe background buffer to the screen buffer. */
/* @casm-func addr=0x0836 seg=0x0000 size=54 cc=far-caller label=ovl_04_thunk_1CE6 */
void copy_europe_display_rect(int16_t x, int16_t y, int16_t width, int16_t height) {
  (/* @casm order=rtl */ europe_blit_rect(x, y, width, height, screen_height, screen_width, europe_word_2dac, europe_word_2dae, europe_word_839e, europe_word_83a0, europe_word_83a2, europe_word_83a4));
  return;
}

/* Load and render the Europe harbor background art into the offscreen buffer. */
/* @casm-func addr=0x086C seg=0x0000 size=56 cc=far-caller no-prologue label=ovl_04_thunk_1D10 */
void draw_europe_background(void) {
  if (/* @casm form=or */ ovl_27_thunk_187A__far_191F_087A(0xfba, europe_word_839e, europe_word_83a0, europe_word_83a2, europe_word_83a4, 0) != 0) {
    (/* @casm order=rtl */ europe_draw_background_layer(0xffad, 2, 43, 0, 0, 0, 0));
  }
  return;
}
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=ax,dx,bx */
extern void euF_render(int16_t x, int16_t y, uint16_t *surface, int16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);

/* Format and draw the commodity tooltip banner ("Name (Sell/Buy)" or "(Boycotted)"). */
/* @casm-func addr=0x08A4 seg=0x0000 size=385 cc=far-caller save-regs=si locals="uint8_t text_buffer[80], int16_t border_padding, int16_t banner_top, int16_t banner_x, int16_t banner_bottom, uint8_t reserved_5a[2], int16_t icon_center, uint8_t reserved_5e[2], int16_t banner_width, int16_t banner_height, int16_t measured_width" label=ovl_04_thunk_1D3A */
void format_europe_unit_details(int16_t commodity) {
  uint8_t text_buffer[80], reserved_5a[2], reserved_5e[2];
  int16_t border_padding, banner_top, banner_x, banner_bottom, icon_center, banner_width, banner_height, measured_width;
  /* @casm loc=si */ int16_t center;
  text_buffer[0] = 0;
  (/* @casm order=rtl */ europe_append_format(text_buffer, europe_word_table_97c0[commodity]));
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_5E(text_buffer);
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1CD8_6377(commodity)) == 0) goto show_bid_and_ask;
  europe_append_format(text_buffer, europe_word_2ec0);
  goto finish_tooltip_text;
show_bid_and_ask:
  europe_append_format(text_buffer, europe_word_2eb4);
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, europe_call_ovl_04_thunk_19EA_62c3(commodity)));
  ovl_dispatch_52(text_buffer);
  europe_append_format(text_buffer, europe_word_2eb2);
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, europe_call_ovl_04_thunk_1C3E_6340(commodity)));
finish_tooltip_text:
  ovl_dispatch_60(text_buffer);
  border_padding = 1;
  banner_top = 0xb5;
  {
    int16_t scaled_offset = commodity * 0x13;
    scaled_offset += 0xa;
    icon_center = scaled_offset;
set_icon_center:
    center = scaled_offset;
  }
  {
    /* @casm loc=ax */ int16_t width;
    /* @casm loc=cx */ uint8_t *text;
    width = (/* @casm order=rtl stage=after-push */ euQ_text_width(/* @casm form=sub-zero */ 0, (uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(text = text_buffer)), europe_word_089e, euQ_word_08a0));
    /* @casm form=dec */ --width;
    measured_width = width;
    /* @casm form=inc */ ++width;
    /* @casm form=inc */ ++width;
    banner_width = width;
    {
      /* @casm loc=cx */ int16_t copy = width;
      width -= 0x131;
      width = -width;
      int16_t limit = width;
      /* @casm loc=ax */ int16_t keep = copy;
      copy >>= 1;
      /* @casm loc=si */ int16_t saved = keep;
      banner_x = (/* @casm order=rtl stage=after-push */ euM_clamp_value((center -= copy), 0, limit));
      center = saved;
    }
  }
draw_tooltip_banner:
  {
    /* @casm loc=dx */ int16_t row = 0xc1;
    banner_bottom = row;
    /* @casm loc=bx */ int16_t w = center;
    /* @casm loc=ax */ int16_t x = banner_x;
    (/* @casm order=rtl stage=after-push */ e1696_fill_rect(x, w, row, 0, banner_height = (/* @casm loc=ax */ 7), screen_height, screen_width, europe_word_2dac, europe_word_2dae));
  }
  (/* @casm order=rtl stage=after-push */ set_font_colors(0xffff, 15, 15, 15));
  {
    /* @casm loc=ax */ int16_t x = banner_x;
    /* @casm form=inc */ ++x;
    /* @casm loc=bx form=lea */ uint16_t *surface = &screen_height;
    /* @casm loc=dx */ int16_t y = 0xc2;
    (/* @casm order=rtl stage=after-push */ euF_render(x, y, surface, 0, (uint8_t far *)text_buffer, europe_word_089e, euQ_word_08a0));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Render the top Europe status bar (port name, season/year, tax rate, and treasury). */
/* @casm-func addr=0x0A26 seg=0x0000 size=318 cc=near-caller locals="uint8_t text_buffer[80], uint8_t year_buffer[20]" label=near_draw_europe_status_bar */
void europe_routine_0a26(int16_t redraw) {
  uint8_t text_buffer[80], year_buffer[20];
  {
    /* @casm loc=bx */ int16_t nation = europe_nation_index;
    /* @casm wide=dx:ax */ uint8_t far *source = /* @casm order=rtl */ find_nth_string_in_buf(europe_word_table_838c[nation]);
    (/* @casm order=rtl */ crt_copy_far_string((uint8_t far *)text_buffer, source));
  }
  ovl_dispatch_52(text_buffer);
  {
    /* @casm loc=bx */ int16_t nation = europe_nation_index;
    /* @casm wide=dx:ax */ uint8_t far *source = /* @casm order=rtl */ find_nth_string_in_buf(europe_word_table_8d42[nation]);
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)text_buffer, source));
  }
  ovl_dispatch_58(text_buffer);
  {
    /* @casm loc=bx */ int16_t season = autumn;
    /* @casm wide=dx:ax */ uint8_t far *source = /* @casm order=rtl */ find_nth_string_in_buf(europe_word_table_9800[season]);
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)text_buffer, source));
  }
  ovl_dispatch_52(text_buffer);
  itoa(year, year_buffer, 10);
  (/* @casm order=rtl */ crt_strcat(text_buffer, year_buffer));
  ovl_dispatch_58(text_buffer);
  europe_append_format(text_buffer, europe_word_93b0);
  {
    /* @casm loc=ax */ int16_t rate = (int8_t)europe_nation_record->tax_rate;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text_buffer, rate));
  }
  ovl_dispatch_5C(text_buffer);
  ovl_dispatch_50(text_buffer);
  ovl_dispatch_50(text_buffer);
  europe_append_format(text_buffer, europe_word_93a0);
  ovl_dispatch_50(text_buffer);
  call_chain_63F4_01E8(europe_nation_index, text_buffer);
  (europe_render_dialog(redraw, (uint8_t far *)text_buffer));
  return;
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euQ_SpriteEntry {
  int16_t width_at[6];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euQ_SpriteSheet {
  uint8_t header[338];
  struct euQ_SpriteEntry entries[1];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083E */
extern struct euQ_SpriteSheet far *euQ_sprite_sheet;
#else
static struct euQ_SpriteSheet far * euQ_sprite_sheet = 0;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083E */
extern uint8_t far *euQ_sheet;
#else
static uint8_t far * euQ_sheet = 0;
#endif
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,dx,bx */
extern void euQ_draw_sprite(int16_t sprite, int16_t x, uint16_t *surface, int16_t y, struct euQ_SpriteSheet far *sheet);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,dx,bx */
extern void euQ_draw_rect_outline(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);

/* Draw the bottom 16-commodity market strip with prices, boycott overlays, and selection box. */
/* @casm-func addr=0x0B64 seg=0x0000 size=483 cc=near-caller save-regs=si locals="int16_t text_width, uint8_t text_buffer[80], uint8_t number_buffer[20], int16_t slot_x, int16_t slot_y, uint8_t frame_color, int16_t text_x, int16_t text_y, int16_t slot, int16_t sprite_x" label=near_draw_europe_market_strip */
void europe_routine_0b64(int16_t restore_clip) {
  int16_t text_width;
  uint8_t text_buffer[80];
  uint8_t number_buffer[20];
  int16_t slot_x, slot_y;
  uint8_t frame_color;
  int16_t text_x, text_y, slot, sprite_x;
  europe_call_ovl_04_thunk_1CE6_637c(0, 0xb3, 0x140, 21);
#ifndef __CASM__
  if (!euQ_sheet) return;
#endif
  slot_x = 1;
  slot_y = 0xb5;
  slot = 0;
next_slot:
  {
    /* @casm loc=ax */ int16_t index = slot;
    /* @casm loc=si */ int16_t offset = index;
    /* @casm loc=cx */ int16_t index_copy = index;
    /* @casm loc=dx */ int16_t x;
    /* @casm loc=cx */ int16_t half;
    offset <<= 1;
    offset += index_copy;
    offset <<= 2;
    index += 0x17;
    x = slot_x;
    half = *(int16_t far *)(euQ_sheet + offset + 0x152);
    half >>= 1;
    x -= half;
    x += 9;
    sprite_x = x;
    euQ_draw_sprite(index, x, /* @casm form=lea */ &screen_height, slot_y, euQ_sprite_sheet);
  }
  text_buffer[0] = 0;
  (/* @casm order=rtl */ crt_format_word_into_buffer(europe_call_ovl_04_thunk_19EA_62c3(slot), number_buffer, 10));
  {
    /* @casm loc=cx */ uint8_t *dst;
    (/* @casm order=rtl */ crt_strcat(dst = text_buffer, number_buffer));
  }
  (/* @casm order=rtl */ crt_strcat(text_buffer, &europe_byte_0fc1));
  (/* @casm order=rtl */ crt_format_word_into_buffer(europe_call_ovl_04_thunk_1C3E_6340(slot), number_buffer, 10));
  (/* @casm order=rtl */ crt_strcat(text_buffer, number_buffer));
  {
    /* @casm loc=ax */ int16_t value = (/* @casm order=rtl form=sub-zero */ euQ_text_width(0, (uint8_t far *)text_buffer, europe_word_089e, euQ_word_08a0));
    /* @casm form=inc */ ++value;
    text_width = value;
    value >>= 1;
    value -= slot_x;
    value = -value;
    value += 8;
    text_x = value;
    {
      /* @casm loc=cx */ int16_t y;
      (/* @casm order=rtl */ europe_draw_text((uint8_t far *)text_buffer, /* @casm form=inc */ ++value, text_y = (y = (uint16_t)0xc2), 0x2f));
    }
  }
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377(slot) != 0) {
    (/* @casm order=rtl */ euQ_draw_sprite(0x38, slot_x + 5, /* @casm form=lea */ &screen_height, slot_y + 3, euQ_sprite_sheet));
  }
  if ((uint8_t)europe_byte_0f9e == slot) {
    frame_color = 10;
    if (europe_word_07ee != 0 && europe_word_9e3a == 0) frame_color = 14;
    if (europe_word_0f9a == 0 && europe_word_9e40 != 0 && europe_byte_0fa7 == 0) frame_color = 14;
    {
      /* @casm loc=ax */ int16_t left = slot_x;
      /* @casm loc=bx */ int16_t right = left;
      /* @casm loc=dx */ int16_t top;
      /* @casm form=imm8 */ right += 18;
      /* @casm form=dec */ --left;
      top = slot_y;
      /* @casm form=dec */ --top;
      /* @casm form=dec */ --top;
      euQ_draw_rect_outline(left, top, right, frame_color, slot_y + 18,
        screen_height, screen_width, europe_word_2dac, europe_word_2dae);
    }
  }
  slot_x += 19;
  /* @casm form=inc */ ++slot;
  /* @casm branch=near */ if (slot < 16) goto next_slot;
  (/* @casm order=rtl */ europe_draw_text(find_nth_string_in_buf(europe_word_2f5e), 306, 179, 15));
  if (restore_clip != 0) {
    (/* @casm order=rtl */ europe_restore_clip(0, 0xb3, 0, 21, 0x140, 0xb3));
  }
}
/* @casm-pad bytes=1 byte=0x90 */

/* Compute the rectangle of a ship slot in a Europe panel. */
/* @casm-func addr=0x0D48 seg=0x0000 size=206 cc=far-caller locals="int16_t remaining, int16_t advance, int16_t side, int16_t column" label=ovl_04_thunk_1C68 */
void europe_routine_0d48(int16_t index, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height) {
  int16_t remaining, advance, side, column;
  /* @casm loc=ax */ int16_t current = index;
  remaining = current;
  {
    /* @casm loc=cx form=sub-zero */ int16_t zero = 0;
    column = zero;
    *row = zero;
  }
  if (current >= 4) goto second;
save_column:
  column = current;
  goto calculate;
second:
  /* @casm form=inc */ ++*row;
  remaining -= 4;
  if (remaining >= 8) goto third;
reload:
  current = remaining;
  goto save_column;
third:
  /* @casm form=inc */ ++*row;
  current = threshold;
  remaining -= 8;
  if (remaining < current) goto reload;
  /* @casm form=inc */ ++*row;
calculate:
  {
    /* @casm loc=bx */ int16_t *row_pointer = row;
    /* @casm loc=cl */ uint8_t shift = *(uint8_t *)row_pointer;
    current = 16;
    current >>= shift;
    side = current;
    advance = current;
    if (*row_pointer == 0) {
      current += spacing;
      advance = current;
    }
    if (*row_pointer != 2) goto dimensions;
    /* @casm form=inc */ ++advance;
  }
dimensions:
  current = side;
  *height = current;
  *width = current;
  current = column;
  current *= advance;
  current += base_x;
  *x = current;
  current = *row;
  /* @casm pad=nop */ goto select_row;
first_y:
  *y = 146;
  /* @casm pad=nop */ return;
second_y:
  *x += 2;
  *width -= 2;
  *y = 137;
  /* @casm pad=nop */ return;
third_y:
  /* @casm form=inc */ ++*x;
  /* @casm form=dec */ --*width;
  *y = 132;
  /* @casm pad=nop */ return;
select_row:
  if (/* @casm form=or */ current == 0) goto first_y;
  if ((/* @casm form=dec */ --current) == 0) goto second_y;
  if ((/* @casm form=dec */ --current) == 0) goto third_y;
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x3150 note="Unit holds_occupied byte (Unit +0x0C), stride 28 per record." */
extern uint8_t euS_unit_holds_bytes[];
#else
#define euS_unit_holds_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3146 note="Unit type byte, stride 28 per record." */
extern uint8_t euS_unit_type_bytes[];
#else
#define euS_unit_type_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5232 note="UnitTypeProps sprite byte, stride 14 per type." */
extern uint8_t euS_unit_type_sprite_bytes[];
#else
#define euS_unit_type_sprite_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x2)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void euS_render_unit_tile(int16_t unit, int16_t flags, int16_t x, int16_t scale, int16_t width, int16_t y);
#else
#define euS_render_unit_tile render_unit_tile
#endif
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void euS_draw_sprite(int16_t sprite, uint16_t *surface, int16_t x, int16_t y, struct euQ_SpriteSheet far *sheet);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=ax,dx,bx */
extern void euS_draw_sprite_scaled(int16_t sprite, int16_t x, uint16_t *surface, int16_t scale, int16_t y, struct euQ_SpriteSheet far *sheet);
#ifdef __CASM__
/* @casm-stub addr=0x634F seg=0x0000 cc=far-caller */
extern void euS_slot_layout(int16_t slot, int16_t mode, int16_t a, int16_t b, int16_t *layout, int16_t *x, int16_t *y, int16_t *w, int16_t *h);
#else
#define euS_slot_layout europe_routine_0d48
#endif

/* Draw one unit in a Europe ship or sea-lane slot. */
/* @casm-func addr=0x0E16 seg=0x0000 size=327 cc=far-caller locals="int16_t tile_x, int16_t layout, int16_t tile_y, int16_t box_w, int16_t box_h" label=ovl_04_thunk_1DF0 */
void draw_europe_unit_slots(int16_t unit, int16_t base_x, int16_t threshold, int16_t spacing, int16_t *counter, int16_t color) {
  int16_t tile_x;
  int16_t layout;
  int16_t tile_y;
  int16_t box_w;
  int16_t box_h;
  {
    /* @casm loc=cx */ int16_t *x_ref;
    /* @casm loc=dx */ int16_t *layout_ref;
    (/* @casm order=rtl */ euS_slot_layout(*counter, base_x, threshold, spacing, layout_ref = &layout, x_ref = &tile_x, &tile_y, &box_w, &box_h));
  }
  /* @casm branch=near */ if (layout >= 2) goto scaled;
  {
    int16_t adjust = (/* @casm pad=nop */ (layout == 1 ? 4 : /* @casm form=sub-zero */ 0));
    (/* @casm order=rtl */ euS_render_unit_tile(unit, /* @casm form=sub-zero */ 0,
      tile_x - adjust, 100 >> (int16_t)layout, 16, tile_y));
  }
  {
    /* @casm loc=bx */ int16_t rec = unit * UNIT_STRIDE;
    /* @casm branch=near */ if (euS_unit_type_bytes[rec] < 13) goto outline;
    /* @casm branch=near */ if (euS_unit_type_bytes[rec] > 18) goto outline;
    /* @casm branch=near */ if (layout != 0) goto outline;
    if (spacing >= 2) goto outline;
    if (euS_unit_holds_bytes[rec] == 0) goto outline;
  }
  (/* @casm order=rtl */ euS_draw_sprite(get_sorted_pos(unit, 0) + 23, /* @casm form=lea */ &screen_height, tile_x, tile_y, euQ_sprite_sheet));
  /* @casm pad=nop2 */ goto outline;
scaled:
  if (layout >= 3) goto outline;
  {
    /* @casm loc=bx */ int16_t ut = (uint8_t)Unit[unit].type;
    (/* @casm order=rtl */ euS_draw_sprite_scaled(/* @casm form=sub-zero */ (uint16_t)(/* @casm form=shift-add */ europe_unit_type_entry[ut].sprite),
        /* @casm form=dec */ ((box_w >> 1) + tile_x - 1), /* @casm form=lea */ &screen_height, 100 >> (int16_t)layout, /* @casm form=dec */ (box_h + tile_y - 1), euQ_sprite_sheet));
  }
outline:
  if (color < 0) goto done;
  if (layout >= 3) goto done;
  {
    /* @casm loc=ax */ int16_t left = tile_x;
    /* @casm loc=bx */ int16_t right = box_w;
    /* @casm loc=dx */ int16_t top;
    right += left;
    /* @casm form=dec */ --left;
    top = tile_y;
    /* @casm form=dec */ --top;
    euQ_draw_rect_outline(left, top, right, (uint8_t)color, box_h + tile_y,
      screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
done:
  /* @casm form=inc */ ++*counter;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Compute cargo hold box coordinates for hold index `position_index` (0..5) under harbor panel. */
/* @casm-func addr=0x0F5E seg=0x0000 size=46 cc=far-caller label=ovl_04_thunk_1B5E */
void europe_routine_0f5e(int16_t position_index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out) {
  /* @casm loc=ax */ int16_t x = position_index;
  /* @casm loc=cx */ int16_t initial_x = x;
  x <<= 1;
  x += initial_x;
  x <<= 2;
  x += 147;
  *x_out = x;
  *y_out = 165;
  *width_out = 10;
  *height_out = 12;
  return;
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euR_UnitTypeEntry {
  uint16_t name_id;
  uint8_t pad[5];
  uint8_t capacity;
  uint8_t tail[6];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern struct euR_UnitTypeEntry euR_unit_type[];
#else
#define euR_unit_type (((struct euR_UnitTypeEntry *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euR_SpriteEntry {
  int16_t width_at[6];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euR_SpriteSheet {
  uint8_t header[62];
  struct euR_SpriteEntry entries[1];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x083E */
extern struct euR_SpriteSheet far *euR_sheet;
#else
static struct euR_SpriteSheet far * euR_sheet = 0;
#endif
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void euR_draw_sprite(int16_t sprite, uint16_t *surface, int16_t x, int16_t y, struct euR_SpriteSheet far *sheet);
#ifdef __CASM__
/* @casm-stub addr=0x62F5 seg=0x0000 cc=far-caller */
extern void euR_slot_layout(int16_t slot, int16_t *x, int16_t *y, int16_t *w, int16_t *h);
#else
#define euR_slot_layout europe_routine_0f5e
#endif
#ifdef __CASM__
/* @casm-stub addr=0x63DB seg=0x0000 cc=far-caller */
extern void euR_draw_ship(int16_t ship, int16_t x, int16_t w, int16_t h, int16_t *cursor, int16_t color);
#else
#define euR_draw_ship draw_europe_unit_slots
#endif

/* Render the center harbor panel (ships in port and the selected ship's 6 cargo holds). */
/* @casm-func addr=0x0F8C seg=0x0000 size=752 cc=near-caller save-regs=si locals="int16_t ship_cursor, uint8_t text_buffer[80], int16_t cargo_amount, int16_t slot_x, int16_t slot_y, int16_t icon_width, int16_t slot_index, int16_t icon_base, int16_t slot_width, int16_t slot_height, int16_t cargo_type, int16_t ship_index, int16_t highlight_color" label=near_draw_europe_harbor_panel */
void europe_routine_0f8c(int16_t redraw) {
  int16_t ship_cursor;
  uint8_t text_buffer[80];
  int16_t cargo_amount;
  int16_t slot_x;
  int16_t slot_y;
  int16_t icon_width;
  int16_t slot_index;
  int16_t icon_base;
  int16_t slot_width;
  int16_t slot_height;
  int16_t cargo_type;
  int16_t ship_index;
  int16_t highlight_color;
  /* @casm loc=si */ int16_t sprite_base;

  (europe_call_ovl_04_thunk_1CE6_637c(0x8f, 118, 81, 60));
  if (europe_word_0fa2 != 0) goto ships;
  (/* @casm order=rtl */ europe_draw_centered_text(find_nth_string_in_buf(europe_word_2dd0), 143, 81, 120, 69));
  slot_index = 0;
  goto empty_test;
empty_next:
  /* @casm form=inc */ ++slot_index;
empty_test:
  /* @casm branch=near */ if (slot_index >= 6) goto finish;
  {
    /* @casm loc=cx */ int16_t *x_ref;
    (/* @casm order=rtl */ euR_slot_layout(slot_index, x_ref = &slot_x, &slot_y, &slot_width, &slot_height));
  }
  (/* @casm order=rtl */ euR_draw_sprite(123, /* @casm form=lea */ &screen_height, slot_x, slot_y, euR_sheet));
  goto empty_next;
ships:
  ship_index = find_nth_europe_ship_via_thunk(europe_word_9e1c);
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2de8);
  ovl_dispatch_55(text_buffer);
  {
    /* @casm loc=bx */ int16_t rec = ship_index * UNIT_STRIDE;
    if (europe_unit_type_bytes[rec] == 14) goto title;
    sprite_base = rec;
    (/* @casm order=rtl */ ovl_dispatch_50(text_buffer));
    {
      /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[sprite_base];
      /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
      (/* @casm order=rtl */ europe_append_format(text_buffer, /* @casm form=shift-add */ euR_unit_type[utw].name_id));
    }
  }
title:
  europe_draw_centered_text(text_buffer, 0x8f, 81, 120, 69);
  {
    /* @casm loc=bx */ int16_t rec = ship_index * UNIT_STRIDE;
    if (europe_unit_type_bytes[rec] != 14) goto list;
    text_buffer[0] = 0;
    {
      /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
      /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
      (/* @casm order=rtl */ europe_append_format(text_buffer, /* @casm form=shift-add */ euR_unit_type[utw].name_id));
    }
  }
  (/* @casm order=rtl */ europe_draw_centered_text((uint8_t __far *)text_buffer, 143, 81, ((uint8_t)(*europe_font_metrics_89e) + 121), 69));
list:
  slot_x = 0x92;
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    ship_cursor = zero;
    slot_index = zero;
  }
  /* @casm branch=near pad=nop */ goto list_test;
list_body:
  ship_index = find_nth_europe_ship_via_thunk(slot_index);
  highlight_color = 0xffff;
  {
    /* @casm loc=ax */ int16_t value = europe_word_9e1c;
    if (slot_index == value) goto highlight;
  }
  {
    /* @casm loc=ax */ int16_t value = europe_word_9e20;
    if (slot_index != value) goto draw_ship;
  }
highlight:
  {
    /* @casm loc=ax */ int16_t value = europe_word_9e1c;
    if (slot_index != value) goto check_drag;
  }
  highlight_color = 10;
check_drag:
  if (mouse_previous_buttons == 0) goto check_target;
  if (europe_word_9e3a != 1) goto check_target;
  if (europe_word_9e28 != 0) goto check_target;
  highlight_color = 15;
check_target:
  if (europe_word_0f9a != 1) goto draw_ship;
  if (europe_word_9e40 == 0) goto draw_ship;
  {
    /* @casm loc=ax */ int16_t value = europe_word_9e20;
    if (slot_index != value) goto draw_ship;
  }
  highlight_color = 15;
draw_ship:
  (/* @casm order=rtl */ euR_draw_ship(ship_index, slot_x, 5, 2, &ship_cursor, highlight_color));
  /* @casm form=inc */ ++slot_index;
list_test:
  {
    /* @casm loc=ax */ int16_t value = europe_word_0fa2;
    /* @casm branch=near */ if (slot_index < value) goto list_body;
  }
  ship_index = find_nth_europe_ship_via_thunk(europe_word_9e1c);
  slot_index = 0;
  /* @casm pad=nop */ goto cargo_test;
cargo_large:
  sprite_base = 39;
cargo_sprite:
  icon_base = sprite_base;
  sprite_base += cargo_type;
  {
    /* @casm loc=cx */ int16_t sprite = sprite_base;
    {
      int16_t tmp = sprite;
      sprite_base <<= 1;
      sprite_base += tmp;
    }
    sprite_base <<= 2;
    {
      /* @casm loc=ax */ int16_t w;
#ifndef __CASM__
      if (!euR_sheet) w = 16; else
#endif
      icon_width = w = *(int16_t far *)((uint8_t far *)euR_sheet + sprite_base + 62);
      {
        /* @casm loc=dx */ int16_t x;
        w >>= 1;
        x = slot_width;
        /* @casm form=dec */ --x;
        x >>= 1;
        x -= w;
        x += slot_x;
        /* @casm form=inc */ ++x;
        (/* @casm form=shared-call */ euR_draw_sprite(sprite, /* @casm form=lea */ &screen_height, x, slot_y, euR_sheet));
      }
    }
  }
  goto cargo_next;
cargo_empty:
  (/* @casm form=shared-call order=rtl */ euR_draw_sprite(123, /* @casm form=lea */ &screen_height, slot_x, slot_y, euR_sheet));
cargo_next:
  /* @casm form=inc */ ++slot_index;
cargo_test:
  if (slot_index >= 6) goto finish;
  {
    /* @casm loc=cx */ int16_t *y_ref;
    /* @casm loc=dx */ int16_t *x_ref;
    (/* @casm order=rtl */ euR_slot_layout(slot_index, x_ref = &slot_x, y_ref = &slot_y, &slot_width, &slot_height));
  }
  {
    /* @casm loc=bx */ int16_t rec = ship_index * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    /* @casm form=sub-zero */ int16_t cap = /* @casm form=shift-add */ euR_unit_type[utw].capacity;
    if (cap <= slot_index) goto cargo_empty;
  }
  cargo_type = get_sorted_pos(ship_index, slot_index);
  {
    /* @casm loc=ax */ int16_t amount;
    cargo_amount = amount = get_nibble(ship_index, slot_index);
    if (cargo_type < 0) goto cargo_next;
    /* @casm branch=near */ if (amount < 100) goto cargo_large;
  }
  sprite_base = 23;
  /* @casm branch=near */ goto cargo_sprite;
finish:
  if (redraw != 0) {
    europe_restore_clip(0x8f, 118, 0x8f, 60, 81, 118);
  }
  return;
}

/* Render the inbound sea-lane panel ("Inbound to <Country>"). */
/* @casm-func addr=0x127C seg=0x0000 size=261 cc=far-caller locals="int16_t slot_counter, uint8_t text_buffer[80], int16_t base_x, int16_t unit_index" label=ovl_04_thunk_1D9C */
void europe_routine_127c(int16_t redraw) {
  /* @casm init=uninit */ int16_t slot_counter;
  /* @casm init=uninit */ uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t base_x;
  /* @casm init=uninit */ int16_t unit_index;

  (europe_call_ovl_04_thunk_1CE6_637c(72, 118, 70, 51));
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2dce);
  europe_draw_centered_text((uint8_t __far *)text_buffer, 72, 70, 120, 69);
  text_buffer[0] = 0;
  {
    int16_t scaled_offset = europe_nation_index * 0x34;
    scaled_offset += 0x5426;
    crt_strcat(text_buffer, casm_ds_u8_ptr((uint16_t)(scaled_offset)));
  }
  (/* @casm order=rtl */ europe_draw_centered_text((uint8_t __far *)text_buffer, 72, 70, (int16_t)((uint8_t)(*europe_font_metrics_89e) + 121), 69));
  base_x = 73;
  slot_counter = 0;
  {
    /* @casm loc=ax */ int16_t x_val = europe_nation_index;
    x_val -= 28;
    /* @casm loc=dx */ int16_t y_val = x_val;
    /* @casm loc=ax */ int16_t unit = find_unit_at_tile(x_val, y_val);
    goto check_first_inbound_unit;
  draw_first_inbound_unit:
    (/* @casm order=rtl */ europe_call_ovl_04_thunk_1DF0_63db(unit_index, base_x, 13, 1, (int16_t)(uintptr_t)&slot_counter, -1));
    unit = get_unit_prev_idx(unit_index);
  check_first_inbound_unit:
    unit_index = unit;
    if (/* @casm form=or */ unit >= 0) goto draw_first_inbound_unit;

    x_val = europe_nation_index;
    x_val -= 24;
    y_val = x_val;
    unit = find_unit_at_tile(x_val, y_val);
    /* @casm pad=nop */ goto check_second_inbound_unit;
  draw_second_inbound_unit:
    (/* @casm order=rtl */ europe_call_ovl_04_thunk_1DF0_63db(unit_index, base_x, 13, 1, (int16_t)(uintptr_t)&slot_counter, -1));
    unit = get_unit_prev_idx(unit_index);
  check_second_inbound_unit:
    unit_index = unit;
    if (/* @casm form=or */ unit >= 0) goto draw_second_inbound_unit;
  }
  if (redraw != 0) {
    (/* @casm order=rtl */ europe_restore_clip(72, 118, 72, 51, 70, 118));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Render the outbound sea-lane panel ("Sail to New World"). */
/* @casm-func addr=0x1382 seg=0x0000 size=211 cc=far-caller locals="int16_t slot_counter, uint8_t text_buffer[80], int16_t base_x, int16_t unit_index" label=ovl_04_thunk_1E7C */
void europe_routine_1382(int16_t redraw) {
  int16_t slot_counter;
  uint8_t text_buffer[80];
  int16_t base_x, unit_index;
  /* @casm loc=ax */ int16_t current;
  europe_call_ovl_04_thunk_1CE6_637c(1, 118, 70, 51);
  {
    /* @casm wide=dx:ax */ uint8_t far *source = find_nth_string_in_buf(europe_word_2dcc);
    (/* @casm order=rtl */ crt_copy_far_string((uint8_t far *)text_buffer, source));
  }
  europe_draw_centered_text(text_buffer, 1, 70, 120, 69);
  base_x = 2;
  slot_counter = 0;
  current = europe_nation_index;
  current -= 16;
  current = find_unit_at_tile(current, current);
  goto check_first;
first:
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1DF0_63db(unit_index, base_x, 13, 1, (int16_t)(uintptr_t)&slot_counter, -1));
  current = get_unit_prev_idx(unit_index);
check_first:
  unit_index = current;
  if (/* @casm form=or */ current >= 0) goto first;
  current = europe_nation_index;
  current -= 12;
  current = find_unit_at_tile(current, current);
  /* @casm pad=nop */ goto check_second;
second:
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1DF0_63db(unit_index, base_x, 13, 1, (int16_t)(uintptr_t)&slot_counter, -1));
  current = get_unit_prev_idx(unit_index);
check_second:
  unit_index = current;
  if (/* @casm form=or */ current >= 0) goto second;
  if (redraw != 0) {
    (/* @casm order=rtl */ europe_restore_clip(1, 118, 1, 51, 70, 118));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Redraw both sea-lane panels (inbound and outbound). */
/* @casm-func addr=0x1456 seg=0x0000 size=21 cc=far-caller label=ovl_04_thunk_1BC0 */
void europe_routine_1456(int16_t redraw) {
  (/* @casm form=reset-sp */ europe_update_dialog_part_a(redraw));
  europe_update_dialog_part_b(redraw);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Compute the rectangle of a land-unit slot on the Europe docks. */
/* @casm-func addr=0x146C seg=0x0000 size=117 cc=far-caller locals="int16_t remaining, uint8_t reserved_06[4], int16_t column" label=ovl_04_thunk_1C30 */
void europe_routine_146c(int16_t index, int16_t base_x, int16_t *row, int16_t *x, int16_t *y, int16_t *width, int16_t *height) {
  int16_t remaining;
  uint8_t reserved_06[4];
  int16_t column;
  /* @casm loc=ax */ int16_t current = index;
  remaining = current;
  {
    /* @casm loc=cx form=sub-zero */ int16_t zero = 0;
    column = zero;
    *row = zero;
  }
  if (current >= 3) goto second_row;
save_column:
  column = current;
  goto dimensions;
second_row:
  /* @casm form=inc */ ++*row;
  remaining -= 3;
  if (remaining >= 5) goto third_row;
  current = remaining;
  goto save_column;
third_row:
  /* @casm form=inc */ ++*row;
dimensions:
  current = 16;
  *height = current;
  *width = current;
  current = column * 17;
  current += base_x;
  *x = current;
  current = *row;
  /* @casm pad=nop */ goto select_row;
first_y:
  *y = 138;
  /* @casm pad=nop */ return;
second_y:
  *y = 161;
  /* @casm pad=nop */ return;
select_row:
  if (/* @casm form=or */ current == 0) goto first_y;
  if ((/* @casm form=dec */ --current) == 0) goto second_y;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x3150 note="Unit holds_occupied byte (Unit +0x0C), stride 28 per record." */
extern uint8_t europe_unit_holds_bytes[];
#else
#define europe_unit_holds_bytes (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xC)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x633B seg=0x0000 cc=far-caller */
extern void euT_slot_layout(int16_t slot, int16_t mode, int16_t *layout, int16_t *x, int16_t *y, int16_t *w, int16_t *h);
#else
#define euT_slot_layout europe_routine_146c
#endif

/* Render one unit onto the Europe docks panel and advance `*slot_counter`. */
/* @casm-func addr=0x14E2 seg=0x0000 size=199 cc=far-caller locals="int16_t tile_x, int16_t layout, int16_t tile_y, int16_t box_w, int16_t box_h" label=ovl_04_thunk_1D56 */
void europe_routine_14e2(int16_t unit, int16_t base_x, int16_t *counter, int16_t color) {
  int16_t tile_x;
  int16_t layout;
  int16_t tile_y;
  int16_t box_w;
  int16_t box_h;
  {
    /* @casm loc=cx */ int16_t *x_ref;
    /* @casm loc=dx */ int16_t *layout_ref;
    (/* @casm order=rtl */ euT_slot_layout(*counter, base_x, layout_ref = &layout, x_ref = &tile_x, &tile_y, &box_w, &box_h));
  }
  if (layout >= 2) goto outline;
  (/* @casm order=rtl form=sub-zero */ euS_render_unit_tile(unit, 0, tile_x, 100, 16, tile_y));
  {
    /* @casm loc=bx */ int16_t rec = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[rec] < UNIT_TYPE_SHIP_MIN) goto outline;
    if (europe_unit_type_bytes[rec] > 18) goto outline;
    if (layout != 0) goto outline;
    if (europe_unit_holds_bytes[rec] == 0) goto outline;
  }
  (/* @casm order=rtl */ euS_draw_sprite(get_sorted_pos(unit, 0) + 23, /* @casm form=lea */ &screen_height, tile_x, tile_y, euQ_sprite_sheet));
outline:
  if (color < 0) goto done;
  if (layout >= 2) goto done;
  {
    /* @casm loc=ax */ int16_t left = tile_x;
    /* @casm loc=bx */ int16_t right = box_w;
    /* @casm loc=dx */ int16_t top;
    right += left;
    /* @casm form=dec */ --left;
    top = tile_y;
    /* @casm form=dec */ --top;
    euQ_draw_rect_outline(left, top, right, (uint8_t)color, box_h + tile_y,
      screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
done:
  /* @casm form=inc */ ++*counter;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Render the right-hand docks panel (land units waiting in Europe). */
/* @casm-func addr=0x15AA seg=0x0000 size=182 cc=far-caller locals="int16_t slot_counter, int16_t base_x, int16_t unit_index, int16_t highlight_color" label=ovl_04_thunk_1DE2 */
void europe_routine_15aa(int16_t redraw) {
  int16_t slot_counter, base_x, unit_index, highlight_color;
  /* @casm loc=ax */ int16_t current;
  europe_call_ovl_04_thunk_1CE6_637c(224, 120, 96, 59);
  base_x = 233;
  slot_counter = 0;
  current = europe_nation_index;
  current -= 20;
  current = find_unit_at_tile(current, current);
  /* @casm pad=nop */ goto check;
next:
  {
    /* @casm loc=bx */ int16_t offset = current * UNIT_STRIDE;
    if (europe_unit_type_bytes[(uint16_t)offset] < UNIT_TYPE_SHIP_MIN) goto draw;
    if (europe_unit_type_bytes[(uint16_t)offset] <= UNIT_TYPE_SHIP_MAX) goto advance;
  }
draw:
  highlight_color = -1;
  current = slot_counter;
  if (/* @casm form=dir-rm */ europe_word_9e2c != current) goto render;
  highlight_color = 10;
  if (mouse_previous_buttons == 0) goto timer;
  if (europe_word_9e3a != 4) goto timer;
  highlight_color = 15;
timer:
  if (europe_word_0f9a != 2) goto render;
  if (europe_word_9e40 == 0) goto render;
  highlight_color = 15;
render:
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1D56_63a4(unit_index, base_x, (int16_t)(uintptr_t)&slot_counter, highlight_color));
advance:
  current = get_unit_prev_idx(unit_index);
check:
  unit_index = current;
  if (/* @casm form=or */ current >= 0) goto next;
  if (redraw != 0) {
    (/* @casm order=rtl */ europe_restore_clip(224, 120, 224, 59, 96, 120));
  }
  return;
}

/* Measure a Europe action button's text width and fixed button box dimensions. */
/* @casm-func addr=0x1660 seg=0x0000 size=54 cc=near-caller locals="uint8_t reserved_02[2]" label=near_measure_europe_button */
void europe_routine_1660(int16_t string_id, int16_t *width, int16_t *x, int16_t *height) {
  uint8_t reserved_02[2];
  /* @casm loc=ax */ int16_t measured = europe_measure_string(find_nth_string_in_buf(string_id));
  {
    /* @casm loc=bx */ int16_t *output = width;
    *output = measured;
  }
  {
    /* @casm loc=ax */ int16_t line_height = (uint8_t) europe_font_metrics_89e[0];
    /* @casm form=dec */ --line_height;
    {
      /* @casm loc=bx */ int16_t *output = x;
      *output = 37;
    }
    line_height += 4;
    {
      /* @casm loc=bx */ int16_t *output = height;
      *output = line_height;
    }
  }
  return;
}
/* @casm-stub addr=0x191F:0x08BC cc=far-callee reg-args=ax,dx,bx */
extern void e1696_hline(int16_t first_x, int16_t last_x, int16_t row, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x191F:0x08B2 cc=far-callee reg-args=ax,dx,bx */
extern void e1696_vline(int16_t column, int16_t first_y, int16_t last_y, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t e1696_draw_text(uint8_t far *text, int16_t x, int16_t y, uint8_t color);

/* Render one beveled Europe action button (Recruit / Purchase / Train) and return its height. */
/* @casm-func addr=0x1696 seg=0x0000 size=481 cc=near-caller save-regs=di,si locals="uint8_t text_byte_02, int16_t text_end_x, int16_t measured_width, uint8_t text_buffer[80], uint8_t buffer_a6[80], uint8_t text_byte_a8, int16_t background_color, int16_t button_width, int16_t button_height, uint8_t text_byte_b0, uint8_t text_byte_b2, int16_t text_x, int16_t text_y" label=near_draw_europe_button */
int16_t europe_routine_1696(int16_t text_index, int16_t x, int16_t y, int16_t flags) {
  uint8_t text_byte_02;
  int16_t text_end_x, measured_width;
  uint8_t text_buffer[80], buffer_a6[80];
  uint8_t text_byte_a8;
  int16_t background_color, button_width, button_height;
  uint8_t text_byte_b0, text_byte_b2;
  int16_t text_x, text_y;
  /* @casm loc=si */ int16_t left;
  /* @casm loc=di */ int16_t top;
  {
    /* @casm loc=ax */ uint16_t bit;
    if ((bit = (((uint16_t)(uint8_t)flags & 1))) == 0) goto light;
  }
  text_byte_a8 = 0;
  background_color = 15;
  text_byte_b2 = 48;
  text_byte_02 = 57;
  text_byte_b0 = 7;
  /* @casm pad=nop */ goto measure;
light:
  text_byte_a8 = 15;
  background_color = -1;
  text_byte_b2 = 57;
  text_byte_02 = 48;
  text_byte_b0 = 14;
measure:
  {
    /* @casm loc=cx */ int16_t *box_width;
    /* @casm loc=dx */ int16_t *text_width;
    (/* @casm order=rtl */ europe_routine_1660(text_index, text_width = &measured_width, box_width = &button_width, &button_height));
  }
  text_x = ((button_width - measured_width) >> 1) + x;
  {
    /* @casm loc=ax */ int16_t row = y;
    /* @casm form=inc */ ++row;
    /* @casm form=inc */ ++row;
    text_y = row;
  }
  /* @casm branch=near */ if (((uint8_t)flags & 2) != 0) goto text;
  {
    /* @casm loc=ax */ int16_t first;
    /* @casm loc=dx */ int16_t last;
    /* @casm loc=bx */ int16_t row;
    first = x;
    last = button_width;
    last += first;
    row = button_height;
    row += y;
    /* @casm form=dec */ --row;
    /* @casm form=dec */ --last;
    left = first;
    e1696_hline(first, last, row, text_byte_02, screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
  {
    /* @casm loc=ax */ int16_t column;
    /* @casm loc=bx */ int16_t last;
    /* @casm loc=dx */ int16_t first;
    column = button_width;
    column += x;
    /* @casm form=dec */ --column;
    last = button_height;
    last += y;
    /* @casm form=dec */ --last;
    first = y;
    top = first;
    e1696_vline(column, first, last, text_byte_02, screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
  {
    /* @casm loc=bx */ int16_t row;
    /* @casm loc=ax */ int16_t first;
    /* @casm loc=dx */ int16_t last;
    row = top;
    first = left;
    last = button_width;
    last += x;
    /* @casm form=dec */ --last;
    e1696_hline(first, last, row, text_byte_b2, screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
  {
    /* @casm loc=ax */ int16_t column;
    /* @casm loc=bx */ int16_t last;
    /* @casm loc=dx */ int16_t first;
    column = left;
    last = button_height;
    last += y;
    /* @casm form=dec */ --last;
    first = top;
    e1696_vline(column, first, last, text_byte_b2, screen_height, screen_width, europe_word_2dac, europe_word_2dae);
  }
  if (background_color < 0) goto text;
  e1696_fill_rect(/* @casm form=inc */ (x + 1), /* @casm form=dec */ (button_width - 2), /* @casm form=inc */ (y + 1), (uint8_t)background_color, /* @casm form=dec */ (button_height - 2), screen_height, screen_width, europe_word_2dac, europe_word_2dae);
text:
  (/* @casm order=rtl */ crt_copy_far_string((uint8_t far *)text_buffer, find_nth_string_in_buf(text_index)));
  if (/* @casm form=or */ crt_util_0DA12(text_buffer) == 0) goto empty;
  (/* @casm order=rtl */ crt_strcpy(buffer_a6, &text_buffer[1]));
  goto split;
empty:
  buffer_a6[0] = 0;
split:
  text_buffer[1] = 0;
  text_end_x = (/* @casm order=rtl */ europe_draw_text((uint8_t far *)buffer_a6, text_end_x = e1696_draw_text((uint8_t far *)text_buffer, text_x, text_y, text_byte_b0), text_y, text_byte_a8));
  return button_height;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Render the 3-button Europe command column (Recruit, Purchase, Train). */
/* @casm-func addr=0x1878 seg=0x0000 size=132 cc=near-caller locals="int16_t x, int16_t y, int16_t index, int16_t selected, uint8_t reserved_0a[2]" label=near_draw_europe_command_column */
void europe_routine_1878(int16_t redraw) {
  int16_t x, y, index, selected;
  uint8_t reserved_0a[2];
  /* @casm loc=ax */ int16_t current;
  europe_call_ovl_04_thunk_1CE6_637c(281, 89, 37, 32);
  x = 281;
  y = 89;
  index = 0;
next:
  selected = 0;
  current = index;
  if (/* @casm form=dir-rm */ europe_word_9e2e != current) goto render;
  if (mouse_previous_buttons == 0) goto render;
  if (europe_word_9e3a != 5) goto render;
  selected = 1;
render:
  current = /* @casm order=rtl */ europe_local_1696(europe_menu_string_ids[current], x, y, selected);
  /* @casm form=inc */ ++current;
  /* @casm form=inc */ ++current;
  y += current;
  /* @casm form=inc */ ++index;
  if (index < 3) goto next;
  if (redraw != 0) {
    (/* @casm order=rtl */ europe_restore_clip(281, 89, 281, 32, 37, 89));
  }
  return;
}

/* Composite all Europe screen panels onto the offscreen surface and blit to screen. */
/* @casm-func addr=0x18FC seg=0x0000 size=90 cc=far-caller no-prologue label=ovl_04_thunk_1DD4 */
void europe_routine_18fc(void) {
  europe_call_ovl_04_thunk_1CE6_637c(0, 8, 320, 192);
  europe_call_ovl_04_thunk_1C76_6354();
  europe_local_0b64(0);
  europe_local_0a26(0);
  europe_local_0f8c(0);
  europe_call_ovl_04_thunk_1BC0_6313(0);
  europe_call_ovl_04_thunk_1DE2_63d6(0);
  europe_local_1878(0);
  (/* @casm order=rtl */ europe_restore_clip(0, 0, 0, 200, 320, 0));
  return;
}

/* Redraw the Europe background and all foreground panels. */
/* @casm-func addr=0x1956 seg=0x0000 size=9 cc=far-caller no-prologue label=ovl_04_thunk_1DFE */
void refresh_europe_display(void) {
  europe_call_overlay_render_dispatch_1_638b();
  europe_call_ovl_04_thunk_1DD4_63d1();
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Toggle the selection highlight blink phase and redraw the currently focused panel. */
/* @casm-func addr=0x1960 seg=0x0000 size=61 cc=far-caller no-prologue label=ovl_04_thunk_1E44 */
void europe_routine_1960(void) {
  /* @casm loc=ax */ int16_t mode;
  mode = -(int16_t)(europe_word_9e40 < 1u);
  europe_word_9e40 = -mode;
  mode = europe_word_0f9a;
  /* @casm pad=nop */ goto dispatch;
case_market:
  if (europe_byte_0fa7 != 0) goto done;
  (/* @casm form=shared-call order=rtl */ europe_local_0b64(1));
leave:
  return;
case_docks:
  (/* @casm form=shared-call order=rtl */ europe_local_0f8c(1));
  /* @casm pad=nop */ goto leave;
case_dialog:
  (/* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1DE2_63d6(1));
  goto leave;
dispatch:
  if (/* @casm form=or */ mode == 0) goto case_market;
  /* @casm switch=dec-chain */ switch (mode) {
    case 1: goto case_docks;
    case 2: goto case_dialog;
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Force highlight visible, refresh dynamic Europe panels, and schedule next blink tick. */
/* @casm-func addr=0x199E seg=0x0000 size=57 cc=far-caller no-prologue label=ovl_04_thunk_1B18 */
void wait_europe_timer(void) {
  /* @casm loc=ax */ int16_t one = 1;
  europe_word_9e40 = one;
  europe_local_0f8c(one);
  europe_local_0b64(1);
  europe_local_0a26(1);
  (europe_call_ovl_04_thunk_1DE2_63d6(1));
  /* @casm wide=dx:ax */ uint32_t t = get_timer_count_indirect();
  t += (uint32_t)0x14;
  europe_timer_9e30 = t;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Display the currently built bottom status line for a timed duration. */
/* @casm-func addr=0x19D8 seg=0x0000 size=32 cc=far-caller label=ovl_04_thunk_1B50 */
void europe_routine_19d8(int16_t mode, int16_t delay_lo, int16_t delay_hi) {
  (/* @casm form=reset-sp */ init_timer_deadline_body(mode, delay_lo, delay_hi));
  render_text_dialog(1, 0, 0);
  return;
}

/* Append a canned Europe status phrase from `europe_unit_type_text_ids` to the status bar. */
/* @casm-func addr=0x19F8 seg=0x0000 size=19 cc=far-caller label=ovl_04_thunk_1B96 */
void append_unit_type_to_dialog(int16_t unit_type) {
  /* @casm loc=bx */ int16_t index = unit_type;
  (/* @casm form=reset-sp order=rtl */ call_chain_0062_020E(europe_unit_type_text_ids[index]));
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Show a single canned Europe status message with a timed duration. */
/* @casm-func addr=0x1A0C seg=0x0000 size=35 cc=far-caller label=ovl_04_thunk_1BDC */
void europe_routine_1a0c(int16_t text_id_index, int16_t delay_lo, int16_t delay_hi) {
  (/* @casm form=reset-sp */ display_and_wait(1));
  (/* @casm form=reset-sp */ append_unit_type_to_dialog_via_thunk(text_id_index));
  show_europe_dialog_via_thunk(3, delay_lo, delay_hi);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Display a commodity buy/sell price preview in the bottom status bar. */
/* @casm-func addr=0x1A30 seg=0x0000 size=137 cc=far-caller label=ovl_04_thunk_1C22 */
void europe_routine_1a30(int16_t commodity, int16_t unit_price, int16_t is_buy, int16_t quantity) {
  (/* @casm form=reset-sp */ display_and_wait(1));
  /* @casm polarity=fallthrough-else */ if (is_buy == 0) {
    (/* @casm form=shared-call-keep-sp order=rtl */ append_unit_type_to_dialog_via_thunk(14));
  } else {
    (/* @casm form=shared-call-keep-sp order=rtl */ append_unit_type_to_dialog_via_thunk(13));
  }
  (/* @casm order=rtl */ call_chain_0062_020E(europe_word_table_97c0[commodity]));
  append_unit_type_to_dialog_via_thunk(12);
  format_and_print_int(quantity * unit_price);
  call_chain_0062_020E(europe_word_93a0);
  europe_append_far_text((uint8_t far *)europe_str_0fc3);
  call_chain_63F4_01FC(europe_nation_index);
  truncate_overlay_string_tail();
  europe_append_far_text((uint8_t far *)europe_str_0fc5);
  show_europe_dialog_via_thunk(1, 0, 0);
}
/* @casm-pad bytes=1 byte=0x90 */

/* Hit-test the current mouse coordinates against the Europe screen regions. */
/* @casm-func addr=0x1ABA seg=0x0000 size=227 cc=far-caller locals="int16_t region" label=ovl_04_thunk_1C5A */
int16_t europe_routine_1aba(void) {
  int16_t region;
  if (/* @casm form=or */ (/* @casm order=rtl */ check_rect_contains_07E8(305, 179, (region = 15), 21)) != 0) {
    region = 11;
    /* @casm pad=nop */ return region;
  }
  if (/* @casm form=or */ check_rect_contains_07E8(281, 89, 37, 32) != 0) {
    region = 5;
    /* @casm pad=nop */ return region;
  }
  if (/* @casm form=or */ check_rect_contains_07E8(0, 179, 305, 21) != 0) {
    region = 0;
    return region;
  }
  if (/* @casm form=or */ check_rect_contains_07E8(143, 118, 81, 60) != 0) {
    region = 1;
    /* @casm pad=nop */ return region;
  }
  if (/* @casm form=or */ check_rect_contains_07E8(72, 118, 70, 51) != 0) {
    region = 2;
    return region;
  }
  if (/* @casm form=or */ check_rect_contains_07E8(1, 118, 70, 51) == 0) goto check_right;
  region = 3;
  /* @casm pad=nop */ goto done;
check_right:
  if (/* @casm form=or */ check_rect_contains_07E8(224, 120, 96, 59) == 0) goto done;
  region = 4;
done:
  return region;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Begin dragging a commodity icon with a shadowed mouse cursor. */
/* @casm-func addr=0x1B9E seg=0x0000 size=51 cc=far-caller locals="uint8_t reserved_02[2]" label=ovl_04_thunk_1D72 */
void europe_routine_1b9e(int16_t commodity, int16_t quantity) {
  uint8_t reserved_02[2];
  (/* @casm order=rtl */ render_sprite_with_shadow((/* @casm pad=nop */ (quantity >= 100 ? 23 : 39)) + commodity, /* @casm form=sub-zero */ 0, europe_word_083e, europe_word_0840));
  europe_cursor_visible = 1;
  europe_word_9e3a = 10;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Show the status-bar hint describing an active unit drag operation. */
/* @casm-func addr=0x1BD2 seg=0x0000 size=146 cc=far-caller label=ovl_04_thunk_1DB8 */
void europe_routine_1bd2(int16_t unit_index, int16_t drag_kind) {
  /* @casm loc=ax */ int16_t mode;
  (/* @casm form=reset-sp */ europe_display_and_wait_1(1));
  (/* @casm form=reset-sp */ call_chain_0062_020E((/* @casm form=reset-sp */ get_type_value_b_cached(europe_nation_index))));
  {
    /* @casm loc=bx */ int16_t ut = (uint8_t)Unit[unit_index].type;
    (/* @casm form=reset-sp order=rtl */ call_chain_0062_020E(/* @casm form=shift-add */ europe_unit_type_entry[ut].name_id));
  }
  (/* @casm form=reset-sp order=rtl */ call_chain_0062_020E(europe_word_table_2dba[drag_kind]));
  mode = drag_kind;
  /* @casm pad=nop */ goto dispatch;
case_10:
  (/* @casm form=shared-call-reset-sp anchor=here */ europe_append_far_text((uint8_t far *)(europe_nation_names_5426 +  (europe_nation_index * 0x34))));
  /* @casm pad=nop */ goto done;
case_26:
  {
    /* @casm loc=bx */ int16_t n = europe_nation_index;
    (/* @casm form=shared-call-reset-sp order=rtl */ call_chain_0062_020E(europe_word_table_838c[n]));
  }
  /* @casm pad=nop */ goto done;
dispatch:
  /* @casm switch=dec-chain */ switch (mode) {
    case 10: goto case_10;
    case 26: goto case_26;
  }
done:
  show_europe_dialog_32(1, 0);
}

/* Begin dragging a ship sprite (drag state 8) and show its status hint. */
/* @casm-func addr=0x1C64 seg=0x0000 size=72 cc=far-caller locals="uint8_t reserved_02[2]" label=ovl_04_thunk_1E52 */
void europe_routine_1c64(int16_t unit, int16_t slot) {
  uint8_t reserved_02[2];
  {
    /* @casm loc=bx */ int16_t rec = unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ render_sprite_with_shadow((uint16_t)(/* @casm form=shift-add */ europe_unit_type_entry[utw].sprite), 1, europe_word_083e, europe_word_0840));
  }
  europe_cursor_visible = 1;
  europe_word_9e3a = 8;
  europe_show_unit_event_1db8(unit, slot);
}

/* Begin dragging a colonist/land-unit sprite (drag state 9) and show its status hint. */
/* @casm-func addr=0x1CAC seg=0x0000 size=72 cc=far-caller locals="uint8_t reserved_02[2]" label=ovl_04_thunk_1EA6 */
void europe_routine_1cac(int16_t unit, int16_t slot) {
  uint8_t reserved_02[2];
  {
    /* @casm loc=bx */ int16_t rec = unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ render_sprite_with_shadow((uint16_t)(/* @casm form=shift-add */ europe_unit_type_entry[utw].sprite), 1, europe_word_083e, europe_word_0840));
  }
  europe_cursor_visible = 1;
  europe_word_9e3a = 9;
  europe_show_unit_event_1db8(unit, slot);
}

/* Restore the background under the custom dragged-item cursor if visible. */
/* @casm-func addr=0x1CF4 seg=0x0000 size=30 cc=far-caller no-prologue label=ovl_04_thunk_1B0A */
void erase_europe_cursor(void) {
  /* @casm form=imm8 */ if (europe_cursor_visible != 0) {
    render_cursor_to_buffer(1, europe_word_083a, europe_word_083c);
    europe_cursor_visible = 0;
  }
  return;
}
/* Previously unclassified code: two adjacent market price update entry points. */

/* Increase the selected market price by one. */
/* @casm-func addr=0x1D12 seg=0x0000 size=22 cc=far-caller save-regs=si locals="int16_t scratch" */
void increment_europe_market_price(int16_t good) {
  int16_t scratch;
  /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
  /* @casm loc=si */ int16_t offset = good;
  uint8_t price = (uint8_t)*(record + offset + 76);
  /* @casm form=wide-inc */ ++price;
  int8_t low = (int8_t)price;
  *(record + offset + 76) = low;
}

/* Decrease the selected market price without going below zero. */
/* @casm-func addr=0x1D28 seg=0x0000 size=27 cc=far-caller save-regs=si locals="int16_t scratch" */
void decrement_europe_market_price(int16_t good) {
  int16_t scratch;
  /* @casm loc=bx */ int8_t *record = europe_nation_market_bytes;
  /* @casm loc=si */ int16_t offset = good;
  /* @casm loc=ax */ int16_t price = *(record + offset + 76);
  /* @casm form=dec */ --price;
  if (price < 0) {
    /* @casm form=sub-zero */ price = 0;
  }
  ;
  int8_t low = (int8_t)price;
  *(record + offset + 76) = low;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Scale a traded commodity volume by the difficulty-based market sensitivity adjustment. */
/* @casm-func addr=0x1D44 seg=0x0000 size=59 cc=near-caller reg-args=ax spill-args=amount locals="int16_t adjustment" label=near_scale_trade_volume */
int16_t europe_routine_1d44(int16_t amount) {
  int16_t adjustment;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto default_adjustment;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto default_adjustment;
  {
    /* @casm loc=ax */ int16_t level = (uint8_t)difficulty;
    /* @casm form=dec */ --level;
    /* @casm form=dec */ --level;
    adjustment = level;
  }
  goto scale;
default_adjustment:
  adjustment = -2;
scale:
#ifdef __CASM__
  adjustment <<= 4;
#else
  adjustment = (int16_t)((uint16_t)adjustment << 4);
#endif
  {
    /* @casm loc=ax */ int16_t result = adjustment;
    result *= amount;
    {
      /* @casm loc=cx */ int16_t divisor = 100;
      result = result / divisor;
    }
    return result;
  }
}
/* @casm-pad bytes=1 byte=0x90 */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct euB_NationMarket {
  uint8_t head[124];
  int32_t total_7c[16];
  int32_t total_bc[16];
  int32_t total_fc[16];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct euB_NationMarket *euB_nation_market_record;
#else
#define euB_nation_market_record (((struct euB_NationMarket *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8864 */
extern int16_t euB_nation_price_words[];
#else
#define euB_nation_price_words (((int16_t *)(void *)(((uint8_t *)(void *)Nation) + 0x5C)))
#endif

/* Record a European market purchase of `amount` units of `commodity` across all markets. */
/* @casm-func addr=0x1D80 seg=0x0000 size=121 cc=far-caller save-regs=si locals="uint8_t reserved_02[2], int16_t nation, uint8_t reserved_06[2]" label=ovl_04_thunk_1C14 */
void europe_routine_1d80(int16_t cargo, int16_t quantity) {
  uint8_t reserved_02[2];
  int16_t nation;
  uint8_t reserved_06[2];
  nation = 0;

  do {
    /* @casm loc=ax */ int16_t amount = europe_local_1d44_ax(quantity);
    {
      /* @casm loc=bx */ int16_t row = cargo;
      /* @casm loc=cx */ int16_t row_copy = row;
      /* @casm loc=cl */ uint8_t shift;
      row <<= 3;
      row += row_copy;
      shift = europe_shift_table_9704[row];
      /* @casm loc=dx */ int16_t extra = quantity;
      extra <<= shift;
      amount += extra;
    }
    {
      /* @casm loc=bx */ int16_t index = nation * 158;
      index += cargo;
      euB_nation_price_words[index] -= amount;
    }
    /* @casm form=inc */ ++nation;
  } while (nation < 4);
  {
    /* @casm wide=dx:ax */ int32_t delta = quantity;
    /* @casm loc=bx */ int16_t offset = cargo;
    /* @casm loc=cx */ int16_t saved;
    /* @casm loc=bx */ struct euB_NationMarket *record;
    offset <<= 2;
    saved = offset;
    record = (struct euB_NationMarket *)((uint8_t *)euB_nation_market_record + offset);
    record->total_bc[0] -= delta;
    record->total_fc[0] -= delta;
    {
      /* @casm loc=si */ int16_t record_offset = saved;
      /* @casm loc=ax */ int16_t value = (/* @casm order=rtl */ europe_call_ovl_04_thunk_1C3E_6340(cargo));
      /* @casm wide=dx:ax */ int32_t product = (int16_t)(value * quantity);
      /* @casm loc=bx */ uint8_t *base = (uint8_t *)euB_nation_market_record;
      *(int32_t *)(base + record_offset + 124) -= product;
    }
  }
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t euTrade_lmul(int32_t a, int32_t b);

/* Record a European market sale of `amount` units of `commodity` and accumulate net proceeds. */
/* @casm-func addr=0x1DFA seg=0x0000 size=194 cc=far-caller save-regs=di,si locals="uint8_t reserved_06[6], int16_t market_nation, uint8_t reserved_0a[2], int16_t adjusted_volume, uint8_t reserved_10[4]" label=ovl_04_thunk_1A2E */
void calculate_europe_trade_value(int16_t commodity, int16_t quantity) {
  uint8_t reserved_06[6], reserved_0a[2], reserved_10[4];
  int16_t market_nation, adjusted_volume;
  /* @casm loc=ax */ int16_t amount = europe_local_1d44_ax(quantity);
  {
    /* @casm loc=bx */ int16_t row = commodity;
    /* @casm loc=cx */ int16_t row_copy = row;
    /* @casm loc=cl */ uint8_t shift;
    row <<= 3;
    row += row_copy;
    shift = europe_shift_table_9704[row];
    /* @casm loc=dx */ int16_t extra = quantity;
    extra <<= shift;
    extra += amount;
    adjusted_volume = extra;
  }
  market_nation = 0;
  /* @casm pad=nop */ goto check_market_nation;
use_adjusted_volume:
  amount = adjusted_volume;
record_market_volume:
  {
    /* @casm loc=bx */ int16_t index = market_nation * 158;
    index += commodity;
    euB_nation_price_words[index] += amount;
  }
  /* @casm form=inc */ ++market_nation;
check_market_nation:
  if (market_nation >= EUROPEAN_NATION_COUNT) goto record_nation_sale;
  if (market_nation != 3) goto use_adjusted_volume;
  amount = adjusted_volume;
  amount <<= 1;
  {
    /* @casm loc=cx */ int16_t divisor = 3;
    amount = amount / divisor;
  }
  /* @casm pad=nop */ goto record_market_volume;
record_nation_sale:
  {
    /* @casm wide=dx:ax */ int32_t delta = (int32_t)quantity;
    /* @casm loc=bx */ int16_t offset = commodity;
    /* @casm loc=cx */ int16_t saved;
    /* @casm loc=bx */ struct euB_NationMarket *record;
    offset <<= 2;
    saved = offset;
    record = (struct euB_NationMarket *)((uint8_t *)euB_nation_market_record + offset);
    record->total_bc[0] += delta;
    record->total_fc[0] += delta;
    {
calculate_sale_price:
  ;
      /* @casm loc=si */ int16_t record_offset = saved;
      /* @casm loc=ax */ int16_t price = (/* @casm stage=after-push order=rtl */ europe_call_ovl_04_thunk_19EA_62c3(commodity));
      price *= quantity;
accumulate_sale_proceeds:
      {
        /* @casm loc=bx */ uint8_t *base = (uint8_t *)euB_nation_market_record;
        /* @casm loc=cx */ int16_t product = price;
        /* @casm wide=dx:ax */ int32_t tax = (int32_t)(int8_t)base[1];
        /* @casm loc=di */ int16_t hundred = 100;
        /* @casm loc=bx form=sub-zero */ int16_t zero = 0;
        /* @casm wide=bx:di */ int32_t untaxed = casm_make32(zero, hundred);
        untaxed -= tax;
        /* @casm wide=dx:ax */ int32_t proceeds = (/* @casm order=rtl stage=after-push */ crt_signed_long_divide((/* @casm order=rtl stage=after-push */ euTrade_lmul((int32_t)product, untaxed)), 100L));
        base = (uint8_t *)euB_nation_market_record;
        *(int32_t *)(base + record_offset + 124) += proceeds;
      }
    }
  }
  return;
}

/* Debit the active nation and load up to 100 units of `commodity` onto `unit`. */
/* @casm-func addr=0x1EBC seg=0x0000 size=80 cc=far-caller locals="int16_t cost, int16_t quantity" label=ovl_04_thunk_1D8E */
int16_t europe_routine_1ebc(int16_t unit, int16_t commodity, int16_t requested) {
  int16_t cost, quantity;
  /* @casm loc=ax */ int16_t price = europe_call_ovl_04_thunk_1C3E_6340(commodity);
  /* @casm loc=cx */ int16_t count = requested;
  if (count > 100) {
    count = 100;
  }
  quantity = count;
  price *= count;
  cost = price;
  {
    /* @casm wide=dx:ax */ int32_t signed_cost = (int32_t)price;
    europe_debit_nation(europe_nation_index, signed_cost);
  }
  europe_call_ovl_04_thunk_1C14_6331(commodity, quantity);
  europe_load_cargo(unit, commodity, quantity);
  return cost;
}

/* Unload up to `max_amount` of cargo from `unit_idx` hold `slot` and return gross sale value. */
/* @casm-func addr=0x1F0C seg=0x0000 size=90 cc=far-caller locals="int16_t gross_value, uint8_t reserved_04[2], int16_t commodity" label=ovl_04_thunk_1DC6 */
int16_t europe_routine_1f0c(int16_t unit_index, int16_t cargo_slot, int16_t max_amount) {
  /* @casm init=uninit */ int16_t gross_value;
  int16_t commodity;
  /* @casm loc=ax */ int16_t idx = sorted_list_reindex(unit_index, cargo_slot);
  commodity = idx;
#ifdef __CASM__
  /* The original failure path returns the untouched frame word. */
  if (/* @casm form=or */ idx < 0) goto done;
#else
  /* The native failure path uses the failed lookup's defined sentinel. */
  if (idx < 0) return idx;
#endif
  /* @casm loc=ax */ int16_t avail = nibble_table_base;
  if (avail > max_amount) {
    avail -= max_amount;
    distribute_cargo_to_unit(unit_index, commodity, avail);
    nibble_table_base = max_amount;
  }
  ;
  /* @casm loc=ax */ int16_t price = (europe_call_ovl_04_thunk_19EA_62c3(commodity));
  price = price * nibble_table_base;
  gross_value = price;
  (europe_call_1a2e_2args(commodity, nibble_table_base));
done:
  return gross_value;
}

/* Clear the upper Europe message banner region and reset its text cursor Y to 12. */
/* @casm-func addr=0x1F66 seg=0x0000 size=23 cc=far-caller no-prologue label=ovl_04_thunk_1E6E */
void prepare_europe_message_area(void) {
  europe_call_ovl_04_thunk_1CE6_637c(0, 8, 320, 80);
  europe_word_0fc8 = 12;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Advance the upper Europe message banner text cursor Y by one line. */
/* @casm-func addr=0x1F7E seg=0x0000 size=16 cc=far-caller no-prologue label=ovl_04_thunk_1E8A */
void advance_europe_text_position(void) {
  /* @casm loc=ax */ int16_t line_height = (uint8_t) europe_font_metrics_268a[0];
  /* @casm form=inc */ ++line_height;
  /* @casm form=inc */ ++line_height;
  europe_word_0fc8 += line_height;
  return;
}

/* Blit the upper Europe message banner region to the screen. */
/* @casm-func addr=0x1F8E seg=0x0000 size=20 cc=far-caller no-prologue label=ovl_04_thunk_1EB4 */
void europe_routine_1f8e(void) {
  (/* @casm order=rtl */ europe_restore_clip(0, 8, 0, 80, 320, 8));
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x0FCA */
extern uint8_t euM_text_0fca[];
#else
#define euM_text_0fca (((uint8_t *)(void *)(g_dos_ds + 0x0FCA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FCC */
extern uint8_t euM_text_0fcc[];
#else
#define euM_text_0fcc (((uint8_t *)(void *)(g_dos_ds + 0x0FCC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FCE */
extern uint8_t euM_str_howmuch4_0fce[];
#else
#define euM_str_howmuch4_0fce (((uint8_t *)(void *)(g_dos_ds + 0x0FCE)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FD7 */
extern uint8_t euM_text_0fd7[];
#else
#define euM_text_0fd7 (((uint8_t *)(void *)(g_dos_ds + 0x0FD7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FD9 */
extern uint8_t euM_text_0fd9[];
#else
#define euM_text_0fd9 (((uint8_t *)(void *)(g_dos_ds + 0x0FD9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FDB */
extern uint8_t euM_str_tutorial18_0fdb[];
#else
#define euM_str_tutorial18_0fdb (((uint8_t *)(void *)(g_dos_ds + 0x0FDB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 note="UnitTypeProps word, stride 14 per unit type." */
extern int16_t euM_unit_type_icon_5230[];
#else
#define euM_unit_type_icon_5230 (((int16_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0182 cc=far-caller */
extern void euM_append_int(uint8_t far *buffer, int16_t value);
#else
#define euM_append_int append_int_to_buf
#endif
/* @casm-stub addr=0x181F:0x00D8 cc=far-caller */
extern void euM_append_treasury(uint8_t far *buffer, int32_t value);
/* @casm-stub addr=0x181F:0x01C8 cc=far-caller */
extern int16_t euM_draw_centered_text(uint8_t far *text, int16_t x, int16_t width, int16_t color, int16_t y, int16_t h);
/* @casm-stub addr=0x181F:0x0074 cc=far-caller */
extern void euM_append_text_id(int16_t text_id);

/* Interactive purchase of `commodity` into `unit_idx` (with optional quantity prompt & receipt). */
/* @casm-func addr=0x1FA2 seg=0x0000 size=1057 cc=far-caller save-regs=si locals="uint8_t text_buffer[80], int16_t amount, int16_t cost, int16_t result, int16_t clamped" label=ovl_04_thunk_1B42 */
int16_t europe_routine_1fa2(int16_t unit, int16_t good, int16_t enabled, int16_t buying) {
  uint8_t text_buffer[80];
  int16_t amount, cost, result, clamped;
  /* @casm loc=si */ int16_t s;
  result = 1;
  if (europe_word_0892 == 0) goto normal;
  if (europe_word_0fa2 != 0) goto normal;
  display_and_wait(1);
  append_unit_type_to_dialog_via_thunk(5);
  (/* @casm order=rtl */ euM_append_text_id(europe_word_table_97c0[good]));
  truncate_overlay_string_tail();
  europe_append_far_text((uint8_t far *)euM_text_0fca);
  {
    /* @casm loc=ax */ int16_t t = -(int16_t)(europe_word_07ee < 1u);
     t &= 0x78;
    show_europe_dialog_32(3, (int32_t)t);
  }
  europe_word_9e3a = 15;
  /* @casm pad=nop */ return result;
normal:
  /* @casm branch=near */ if (enabled == 0) goto clear_result;
  if (/* @casm form=or */ calc_colony_slot_score(unit, good, &amount) == 0) {
    display_and_wait(1);
    append_unit_type_to_dialog_via_thunk(4);
    (/* @casm order=rtl */ euM_append_text_id(europe_word_table_97c0[good]));
    truncate_overlay_string_tail();
    europe_append_far_text((uint8_t far *)euM_text_0fcc);
    show_europe_dialog_via_thunk(3, 120, 0);
    /* @casm pad=nop */ return result;
  }
  {
    /* @casm loc=ax */ int16_t v = amount;
    if (v > 100) {
      v = 100;
    }
    amount = v;
  }
  /* @casm branch=near */ if (buying == 0) goto price;
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_97c0[good]));
  {
    /* @casm loc=bl */ uint8_t ty = Unit[unit].type;
    /* @casm loc=bx form=sub-zero */ int16_t value = ty;
    /* @casm loc=ax */ int16_t ax_work = value;
    value <<= 1;
    value += ax_work;
    value <<= 1;
    value += ax_work;
    value <<= 1;
    (/* @casm order=rtl */ draw_related_18628(1, *(int16_t *)((uint8_t *)euM_unit_type_icon_5230 + value)));
  }
  ovl_23_thunk_09AE(0, (int32_t)amount);
  ovl_23_thunk_09AE(1, (int32_t)europe_call_ovl_04_thunk_1C3E_6340(good));
  {
    /* @casm loc=ax */ int16_t r;
    {
      /* @casm loc=bx form=lea */ uint8_t *section = europe_str_game_087c;
      /* @casm form=lea */ uint8_t *file = euM_str_howmuch4_0fce;
      /* @casm loc=dx */ int16_t initial = amount;
      r = ovl_23_thunk_1436__far_191F_0436(file, initial, section);
    }
    /* @casm branch=near */ if (/* @casm form=or */ r != 0) goto done;
    r = euM_clamp_value(europe_word_9cc8, r, amount);
    clamped = r;
    if (r > amount) {
      r = amount;
    }
    amount = r;
    /* @casm branch=near */ if (/* @casm form=or */ r <= 0) goto done;
  }
price:
  {
    /* @casm loc=ax */ int16_t u = europe_call_ovl_04_thunk_1C3E_6340(good);
    u = u * amount;
    cost = u;
  }
  {
    /* @casm wide=dx:ax */ int32_t t = (int32_t)get_colony_treasury(europe_nation_index);
    /* @casm loc=cx */ uint16_t glo = (uint16_t)t;
    /* @casm loc=bx */ int16_t ghi;
    {
      /* @casm loc=ax */ int16_t cv = cost;
      ghi = (int16_t)(t >> 16);
      {
        /* @casm wide=dx:ax */ int32_t c = (int32_t)cv;
        /* @casm branch=near */ if (ghi > (int16_t)(c >> 16)) goto afford;
        /* @casm flags=reuse */ if (ghi < (int16_t)(c >> 16)) goto cant_afford;
        if (glo < (uint16_t)c) goto cant_afford;
        /* @casm branch=near */ goto afford;
      }
    }
  }
cant_afford:
  display_and_wait(1);
  {
    /* @casm loc=bx */ int16_t g = good;
    g <<= 1;
    (/* @casm stage=after-push order=rtl */ euM_append_text_id(*(int16_t *)((uint8_t *)europe_word_table_97c0 + (s = g))));
  }
  europe_append_far_text((uint8_t far *)euM_text_0fd7);
  truncate_overlay_string_tail();
  format_and_print_int(cost);
  truncate_overlay_string_tail();
  europe_append_far_text((uint8_t far *)euM_text_0fd9);
  append_unit_type_to_dialog_via_thunk(8);
  {
    /* @casm loc=ax */ int16_t t = -(int16_t)(europe_word_07ee < 1u);
     t &= 0x78;
    show_europe_dialog_32(3, (int32_t)t);
  }
  europe_word_9e3a = 15;
  /* @casm branch=near */ if (buying != 0) goto done;
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, *(int16_t *)((uint8_t *)europe_word_table_97c0 + s)));
  ovl_23_thunk_09AE(0, (int32_t)europe_call_ovl_04_thunk_1C3E_6340(good));
  (/* @casm order=rtl */ ovl_23_thunk_09AE(1, europe_nation_record->gold));
  (/* @casm form=lea */ turn_overlay_dialog(euM_str_tutorial18_0fdb));
  /* @casm pad=nop */ return result;
afford:
  cost = europe_call_ovl_04_thunk_1D8E_63b8(unit, good, amount);
  display_and_wait(1);
  {
    /* @casm loc=ax */ int16_t v = amount;
    if (v > 100) {
      v = 100;
    }
    format_and_print_int(v);
  }
  {
    /* @casm loc=bx */ int16_t g = good;
    g <<= 1;
    (/* @casm stage=after-push order=rtl */ euM_append_text_id(*(int16_t *)((uint8_t *)europe_word_table_97c0 + (s = g))));
  }
  append_unit_type_to_dialog_via_thunk(0);
  format_and_print_int(cost);
  show_europe_dialog_via_thunk(1, 120, 0);
  europe_call_ovl_04_thunk_1E6E_6408();
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2eca);
  ovl_dispatch_50(text_buffer);
  {
    /* @casm loc=ax */ int16_t v = amount;
    if (v > 100) {
      v = 100;
    }
    (/* @casm order=rtl */ euM_append_int((uint8_t far *)text_buffer, v));
  }
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ europe_append_format(text_buffer, *(int16_t *)((uint8_t *)europe_word_table_97c0 + s)));
  ovl_dispatch_50(text_buffer);
  europe_append_format(text_buffer, europe_word_2ecc);
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ euM_append_int((uint8_t far *)text_buffer, europe_call_ovl_04_thunk_1C3E_6340(good)));
  europe_append_format(text_buffer, europe_word_2ece);
  (/* @casm order=rtl */ euM_draw_centered_text((uint8_t far *)text_buffer, 0, 0x140, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2ed0);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ euM_append_treasury((uint8_t far *)text_buffer, (int32_t)cost));
  (/* @casm order=rtl */ euM_draw_centered_text((uint8_t far *)text_buffer, 0, 0x140, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  europe_call_ovl_04_thunk_1EB4_6421();
  if (europe_word_0892 != 0) {
    europe_call_ovl_04_thunk_1B18_62dc();
  }
  europe_call_ovl_04_thunk_1CBC_636d(0, good);
clear_result:
  result = 0;
done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-stub addr=0x181F:0x0ABA cc=far-caller */
extern void eu23_treasury(int16_t nation, int32_t delta);
#ifdef __CASM__
/* @casm-mem addr=0x0FE6 */
extern uint8_t eu23_howmuch5[];
#else
#define eu23_howmuch5 (((uint8_t *)(void *)(g_dos_ds + 0x0FE6)))
#endif

/* Interactive sale of `commodity` from `unit_idx` (with tax breakdown receipt). */
/* @casm-func addr=0x23C4 seg=0x0000 size=1175 cc=far-caller save-regs=di,si locals="uint8_t text_buffer[80], int16_t gross_value, int16_t result_saved, int16_t amount, int16_t cargo_slot, int16_t chosen_amount, int16_t net_value, int16_t tax_amount, int32_t net_copy, int16_t commodity_name_offset" label=ovl_04_thunk_1D02 */
int16_t europe_routine_23c4(int16_t unit_index, int16_t commodity, int16_t ask_amount) {
  uint8_t text_buffer[80];
  int16_t gross_value, result_saved, amount, cargo_slot, chosen_amount, net_value, tax_amount;
  int32_t net_copy;
  int16_t commodity_name_offset;
  /* @casm wide=di:si */ int32_t gross;
  result_saved = 1;
  amount = 100;
  {
    /* @casm loc=ax */ int16_t selected = find_scored_unit_by_id(unit_index, commodity);
    cargo_slot = selected;
    if (/* @casm form=or */ selected >= 0) goto prompt_sale_amount;
  }
  /* @casm branch=near */ if (europe_word_0892 == 0) goto done;
  display_and_wait(1);
  append_unit_type_to_dialog_via_thunk(9);
  (/* @casm order=rtl */ call_chain_0062_020E(europe_word_table_97c0[commodity]));
  append_unit_type_to_dialog_via_thunk(10);
  show_europe_dialog_via_thunk(3, 120, 0);
  /* @casm branch=near */ goto done;
prompt_sale_amount:
  /* @casm branch=near */ if (ask_amount == 0) goto execute_sale;
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]));
  {
    /* @casm loc=bl */ uint8_t ty = Unit[unit_index].type;
    /* @casm loc=bx form=sub-zero */ int16_t value = ty;
    /* @casm loc=ax */ int16_t ax_work = value;
    value <<= 1;
    value += ax_work;
    value <<= 1;
    value += ax_work;
    value <<= 1;
    (/* @casm order=rtl */ draw_related_18628(1, *(int16_t *)((uint8_t *)euM_unit_type_icon_5230 + value)));
  }
  {
    /* @casm loc=bx */ int16_t index = europe_nation_index;
    (/* @casm order=rtl */ ovl_23_thunk_0438(2, europe_word_table_838c[index]));
  }
  ovl_23_thunk_09AE(0, (int32_t)nibble_table_base);
  ovl_23_thunk_09AE(1, (int32_t)europe_call_ovl_04_thunk_19EA_62c3(commodity));
  {
    /* @casm loc=ax */ int16_t r;
    {
      /* @casm loc=bx form=lea */ uint8_t *section = europe_str_game_087c;
      /* @casm form=lea */ uint8_t *file = eu23_howmuch5;
      /* @casm loc=dx */ int16_t initial = amount;
      r = ovl_23_thunk_1436__far_191F_0436(file, initial, section);
    }
    if (/* @casm form=or */ r == 0) goto clamp_sale_amount;
    /* @casm branch=near */ goto done;
clamp_sale_amount:
    r = euM_clamp_value(europe_word_9cc8, r, amount);
    chosen_amount = r;
    if (r > amount) {
      r = amount;
    }
    amount = r;
    if (/* @casm form=or */ r > 0) goto execute_sale;
    /* @casm branch=near */ goto done;
  }
execute_sale:
  {
    /* @casm loc=ax */ int16_t price = (gross_value = europe_call_ovl_04_thunk_1DC6_63cc(unit_index, cargo_slot, amount));
    {
      /* @casm wide=dx:ax */ int32_t result = (/* @casm order=rtl stage=after-push */ crt_signed_long_divide((/* @casm order=rtl stage=after-push */ euTrade_lmul((int32_t)(int8_t)((uint8_t *)europe_nation_record)[1], gross = (int32_t)price)), 100L));
      /* @casm loc=ax */ int16_t deducted = (int16_t)result;
      tax_amount = deducted;
      deducted -= gross_value;
      deducted = -deducted;
      net_value = deducted;
      (/* @casm order=rtl */ eu23_treasury(europe_nation_index, (int32_t)deducted));
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t deducted = (int32_t)tax_amount;
    /* @casm loc=bx */ uint8_t *nation = (uint8_t *)europe_nation_record;
#ifdef __CASM__
    *(int32_t *)(nation + 34) += deducted;
#else
    ((casm_u_i32 *)(void *)(nation + 34))->v += deducted;
#endif
    {
      /* @casm wide=dx:ax */ int32_t net = (int32_t)net_value;
#ifdef __CASM__
      *(int32_t *)(nation + 38) += net;
#else
      ((casm_u_i32 *)(void *)(nation + 38))->v += net;
#endif
      net_copy = net;
    }
  }
  (/* @casm order=rtl stage=after-push */ display_and_wait(1));
  format_and_print_int(nibble_table_base);
  {
    /* @casm loc=bx */ int16_t offset = commodity;
    offset <<= 1;
    (/* @casm order=rtl stage=after-push */ call_chain_0062_020E(*(int16_t *)((uint8_t *)europe_word_table_97c0 + (commodity_name_offset = offset))));
  }
  append_unit_type_to_dialog_via_thunk(1);
  format_and_print_int(gross_value);
  truncate_overlay_string_tail();
  europe_append_far_text((uint8_t far *)dos_make_far_ptr(dos_get_ds(), 4079));
  format_and_print_int((int8_t)europe_nation_record->tax_rate);
  truncate_overlay_string_tail();
  append_unit_type_to_dialog_via_thunk(17);
  format_and_print_int(tax_amount);
  truncate_overlay_string_tail();
  append_unit_type_to_dialog_via_thunk(18);
  format_and_print_int(net_value);
  show_europe_dialog_via_thunk(1, 120, 0);
  europe_call_ovl_04_thunk_1E6E_6408();
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2ec8);
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ euM_append_int((uint8_t far *)text_buffer, nibble_table_base));
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ europe_append_format(text_buffer, *(int16_t *)((uint8_t *)europe_word_table_97c0 + commodity_name_offset)));
  ovl_dispatch_50(text_buffer);
  europe_append_format(text_buffer, europe_word_2ecc);
  ovl_dispatch_50(text_buffer);
  (/* @casm order=rtl */ euM_append_int((uint8_t far *)text_buffer, europe_call_ovl_04_thunk_19EA_62c3(commodity)));
  europe_append_format(text_buffer, europe_word_2ece);
  (/* @casm order=rtl */ euM_draw_centered_text((uint8_t far *)text_buffer, 0, 0x140, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2ed0);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 150, europe_word_0fc8, 48, 54));
  text_buffer[0] = 0;
  (/* @casm order=rtl */ euM_append_treasury((uint8_t far *)text_buffer, gross));
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 200, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  text_buffer[0] = 0;
  (/* @casm order=rtl */ euM_append_int((uint8_t far *)text_buffer, (int8_t)europe_nation_record->tax_rate));
  europe_append_format(text_buffer, europe_word_2ed2);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 150, europe_word_0fc8, 48, 54));
  text_buffer[0] = 0;
  (/* @casm order=rtl */ euM_append_treasury((uint8_t far *)text_buffer, (int32_t)(int16_t)-tax_amount));
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 200, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  {
    /* @casm loc=ax */ int16_t first = 100;
    /* @casm loc=dx */ int16_t last = 0xc8;
    /* @casm loc=bx */ int16_t row = europe_word_0fc8;
    (/* @casm order=rtl stage=after-push */ draw_hline_clipped(first, last, row, 0, screen_height, screen_width, europe_word_2dac, europe_word_2dae));
  }
  europe_word_0fc8 += 3;
  text_buffer[0] = 0;
  europe_append_format(text_buffer, europe_word_2ed4);
  ovl_dispatch_55(text_buffer);
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 150, europe_word_0fc8, 48, 54));
  text_buffer[0] = 0;
  (/* @casm order=rtl */ euM_append_treasury((uint8_t far *)text_buffer, net_copy));
  (/* @casm order=rtl */ europe_render_buffer_text((uint8_t far *)text_buffer, 200, europe_word_0fc8, 48, 54));
  europe_call_ovl_04_thunk_1E8A_6412();
  europe_call_ovl_04_thunk_1EB4_6421();
  if (europe_word_0892 != 0) {
    europe_call_ovl_04_thunk_1B18_62dc();
  }
  europe_call_ovl_04_thunk_1CBC_636d(0, commodity);
  result_saved = 0;
done:
  return result_saved;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x0FF1 */
extern uint8_t euC_str_0ff1[];
#else
#define euC_str_0ff1 (((uint8_t *)(void *)(g_dos_ds + 0x0FF1)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0FF3 */
extern uint8_t euC_str_howmuch3_0ff3[];
#else
#define euC_str_howmuch3_0ff3 (((uint8_t *)(void *)(g_dos_ds + 0x0FF3)))
#endif
/* @casm-stub addr=0x631D seg=0x0000 cc=far-caller */
extern int16_t euC_show_europe_dialog_631d(int16_t mode, int16_t delay_lo, int16_t delay_hi);

/* Transfer cargo between two ships in Europe harbor (from `src_unit` hold `src_slot` to `dst_unit`). */
/* @casm-func addr=0x285C seg=0x0000 size=566 cc=far-caller locals="int16_t amount, int16_t result, int16_t clamped, int16_t cargo_slot, int16_t sorted_pos" label=ovl_04_thunk_1E36 */
int16_t europe_routine_285c(int16_t from_unit, int16_t to_unit, int16_t cargo_index, int16_t interactive) {
  int16_t amount, result, clamped, cargo_slot, sorted_pos;
  result = 1;
  sorted_pos = get_sorted_pos(from_unit, cargo_index);
  if (/* @casm form=or */ (/* @casm order=rtl */ calc_colony_slot_score(to_unit, sorted_pos, &amount)) != 0) goto have_amount;
  {
    sorted_pos = get_sorted_pos(to_unit, cargo_index);
    display_and_wait(1);
    append_unit_type_to_dialog_via_thunk(4);
    {
      /* @casm loc=bx */ int16_t pos = sorted_pos;
      (/* @casm order=rtl */ call_chain_0062_020E(europe_word_table_97c0[pos]));
    }
    truncate_overlay_string_tail();
    europe_append_far_text((uint8_t far *)euC_str_0ff1);
    (/* @casm form=shared-call order=rtl */ show_europe_dialog_via_thunk(3, 120, 0));
    goto bail;
  }
bail:
  return result;
have_amount:
  {
    /* @casm loc=ax */ int16_t v = amount;
    if (v > 100) v = 100;
    amount = v;
  }
  if ((int16_t)get_nibble(from_unit, cargo_index) <= amount) {
    amount = (int16_t)get_nibble(from_unit, cargo_index);
  }
  /* @casm branch=near */ if (interactive == 0) goto transfer;
  {
    /* @casm loc=bx */ int16_t pos = get_sorted_pos(from_unit, cargo_index);
    cargo_slot = pos;
    (/* @casm order=rtl */ draw_related_18628(0, europe_word_table_97c0[pos]));
  }
  {
    /* @casm loc=bx */ int16_t rec = from_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(1, /* @casm form=shift-add */ europe_unit_type_entry[utw].name_id));
  }
  {
    /* @casm loc=bx */ int16_t rec = to_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(2, /* @casm form=shift-add */ europe_unit_type_entry[utw].name_id));
  }
  ovl_23_thunk_09AE(0, (int32_t)amount);
  {
    /* @casm loc=bx form=lea */ uint8_t *section = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *file = euC_str_howmuch3_0ff3;
    /* @casm loc=dx */ int16_t initial = amount;
    /* @casm loc=ax */ int16_t r = ovl_23_thunk_1436__far_191F_0436(file, initial, section);
    if (/* @casm form=or */ r != 0) {
      /* @casm branch=near */ goto finish;
    }
    r = clamp_value(europe_word_9cc8, r, amount);
    clamped = r;
    if (r > amount) r = amount;
    amount = r;
    if (/* @casm form=or */ r > 0) goto transfer;
    /* @casm branch=near */ goto finish;
  }
transfer:
  {
    /* @casm loc=ax */ int16_t s = sorted_list_reindex(from_unit, cargo_index);
    cargo_slot = s;
    if (/* @casm form=or */ s >= 0) goto have_slot;
  }
  (/* @casm form=shared-call order=rtl */ euC_show_europe_dialog_631d(11, 120, 0));
  goto bail;
have_slot:
  {
    /* @casm loc=ax */ int16_t v = nibble_table_base;
    if (/* @casm form=dir-rm */ amount < v) {
      v -= amount;
      distribute_cargo_to_unit(from_unit, cargo_slot, v);
      v = amount;
      nibble_table_base = v;
    }
    distribute_cargo_to_unit(to_unit, cargo_slot, v);
  }
  display_and_wait(1);
  format_and_print_int(nibble_table_base);
  {
    /* @casm loc=bx */ int16_t pos = cargo_slot;
    (/* @casm order=rtl */ call_chain_0062_020E(europe_word_table_97c0[pos]));
  }
  append_unit_type_to_dialog_via_thunk(2);
  {
    /* @casm loc=bx */ int16_t rec = to_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ call_chain_0062_020E(/* @casm form=shift-add */ europe_unit_type_entry[utw].name_id));
  }
  show_europe_dialog_via_thunk(1, 120, 0);
  europe_call_ovl_04_thunk_1B18_62dc();
  result = 0;
finish:
  return result;
}
/* @casm-stub addr=0x181F:0x0920 cc=far-caller */
extern void euD_assign_or_detach_unit(int16_t unit);
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,dx,ax */
extern uint32_t euD_load_dialog(uint8_t *section, uint16_t variant, uint8_t *key);
/* @casm-stub addr=0x181F:0x07EA cc=far-caller */
extern void euD_promote_unit_in_stack(int16_t unit, int16_t mode);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x02EE cc=far-caller reg-args=ax */
extern int16_t euD_find_unit_list_tail(int16_t unit);
#else
#define euD_find_unit_list_tail find_unit_chain_tail_a
#endif
/* @casm-stub addr=0x181F:0x02DA cc=far-caller reg-args=ax */
extern int16_t euD_get_unit_cargo_sprite(int16_t unit);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x02E4 cc=far-caller reg-args=ax */
extern int16_t euD_get_unit_prev_idx(int16_t unit);
#else
#define euD_get_unit_prev_idx get_unit_next_link
#endif
/* @casm-stub addr=0x191F:0x0230 cc=far-caller */
extern void euD_dialog_add_sprite(uint32_t dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c);
/* @casm-stub addr=0x181F:0x0948 cc=far-caller */
extern void euD_move_and_continue_unit(int16_t unit, int16_t x, int16_t y);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euD_run_dialog(uint32_t dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euD_free_dialog(uint32_t dialog);
#ifdef __CASM__
/* @casm-mem addr=0x0FFC */
extern uint8_t euD_str_sailaway_0ffc[];
#else
#define euD_str_sailaway_0ffc (((uint8_t *)(void *)(g_dos_ds + 0x0FFC)))
#endif

/* Confirm sending ship `ship_rank` to sail to the New World (shows loaded passengers & cargo). */
/* @casm-func addr=0x2A92 seg=0x0000 size=364 cc=far-caller locals="uint8_t reserved_02[2], uint32_t dialog, int16_t cursor, int16_t ship, uint8_t saved_order" label=ovl_04_thunk_1B88 */
void europe_routine_2a92(int16_t ship_rank) {
  uint8_t reserved_02[2];
  uint32_t dialog;
  int16_t cursor;
  int16_t ship;
  uint8_t saved_order;
  {
    /* @casm loc=ax */ int16_t found = find_nth_europe_ship_via_thunk(ship_rank);
    ship = found;
    {
      /* @casm loc=bx */ int16_t rec = found * UNIT_STRIDE;
      /* @casm loc=cl */ uint8_t order = europe_unit_flag_bytes[rec];
      saved_order = order;
      europe_unit_flag_bytes[rec] = 0;
    }
    euD_assign_or_detach_unit(found);
  }
  {
    /* @casm loc=dx form=sub-zero */ uint16_t zero = 0;
    europe_word_1f5e = zero;
    {
      /* @casm wide=dx:ax */ uint32_t dlg = (/* @casm form=lea */ euD_load_dialog(europe_str_game_087c, zero, euD_str_sailaway_0ffc));
      dialog = dlg;
      if (/* @casm form=or */ dlg != 0) goto have_dialog;
      /* @casm branch=near */ goto cleanup;
    }
  }
have_dialog:
  euD_promote_unit_in_stack(ship, 0);
  {
    /* @casm loc=ax */ int16_t current = euD_find_unit_list_tail(ship);
    goto cargo_check;
cargo_next:
    (/* @casm order=rtl */ euD_dialog_add_sprite(dialog, europe_word_083e, europe_word_0840, euD_get_unit_cargo_sprite(current), 0, 0, 0));
    current = euD_get_unit_prev_idx(cursor);
cargo_check:
    cursor = current;
    if (/* @casm form=or */ current >= 0) goto cargo_next;
  }
  cursor = 0;
  goto hold_check;
hold_next:
  (/* @casm order=rtl */ euD_dialog_add_sprite(dialog, europe_word_083e, europe_word_0840, (get_sorted_pos(ship, cursor) + 23), 0, 0, 0));
  /* @casm form=inc */ ++cursor;
hold_check:
  {
    /* @casm loc=ax */ int16_t holds = (uint8_t)Unit[ship].holds_occupied;
    if (holds > cursor) goto hold_next;
  }
  {
    /* @casm loc=ax */ int16_t value = europe_nation_index;
    value -= 20;
    euD_move_and_continue_unit(ship, value, value);
  }
  {
    /* @casm loc=ax */ int16_t choice = euD_run_dialog(dialog);
    /* @casm form=dec */ --choice;
    if (choice != 0) goto cleanup;
  }
  ovl_08_thunk_1EC2__far_191F_0EC2(ship);
  if (europe_word_0f9a != 1) goto check_mode_two;
  if (europe_word_0fa2 > 1) goto check_count;
  goto clear_mode;
check_mode_two:
  if (europe_word_0f9a != 2) goto check_count;
  europe_call_ovl_04_thunk_1BEA_6322();
  if (europe_word_9e2a != 0) goto check_count;
clear_mode:
  europe_word_0f9a = 0;
check_count:
  {
    /* @casm loc=ax */ int16_t value = europe_word_0fa2;
    value -= europe_word_0fa4;
    if (value > 1) goto keep_drag;
  }
  europe_word_9e38 = 0;
keep_drag:
  saved_order = 0;
cleanup:
  europe_word_1f5e = -1;
  {
    uint8_t order = saved_order;
    /* @casm loc=bx */ int16_t rec = ship * UNIT_STRIDE;
    europe_unit_flag_bytes[rec] = order;
  }
  if (/* @casm form=or */ dialog != 0) {
    euD_free_dialog(dialog);
  }
  europe_call_ovl_04_thunk_1DD4_63d1();
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuSDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x0416 cc=far-caller */
extern void euS_set_text(int16_t index, uint8_t __far *text);
#else
#define euS_set_text draw_display_viewport_inner_18606
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct EuSDialog __far *euS_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0230 cc=far-caller */
extern void euS_add_sprite(struct EuSDialog __far *dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void euS_add_item(struct EuSDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euS_run_dialog(struct EuSDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euS_free_dialog(struct EuSDialog __far *dialog);
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern int16_t euS_find_record(uint8_t *file, uint8_t *record);
#else
extern int16_t ovl24_seek_record(uint8_t *filename, uint8_t *record_name);
#define euS_find_record ovl24_seek_record
#endif
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern int16_t euS_next_text(void);
/* @casm-stub addr=0x191F:0x0910 cc=far-caller */
extern void euS_copy_text(int16_t text, uint8_t *output);
#ifdef __CASM__
/* @casm-mem addr=0x1005 */
extern uint8_t euS_str_shipclick_1005[];
#else
#define euS_str_shipclick_1005 (((uint8_t *)(void *)(g_dos_ds + 0x1005)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1015 */
extern uint8_t euS_str_1015[];
#else
#define euS_str_1015 (((uint8_t *)(void *)(g_dos_ds + 0x1015)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5230 */
extern int16_t euS_unit_type_icon_5230[];
#else
#define euS_unit_type_icon_5230 (((int16_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif

/* Show the popup options dialog for a ship clicked in Europe harbor. */
/* @casm-func addr=0x2BFE seg=0x0000 size=511 cc=far-caller locals="uint8_t text_buffer[80], int16_t pos, int16_t choice, uint32_t dialog, int16_t text, int16_t enabled, int16_t index, int16_t blocked" label=ovl_04_thunk_1D1E */
void show_europe_ship_options(int16_t ship, int16_t mode) {
  uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t pos;
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ struct EuSDialog __far *dialog;
  /* @casm init=uninit */ int16_t text;
  /* @casm init=uninit */ int16_t enabled;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t blocked;
  {
    /* @casm loc=bx */ int16_t type = (uint8_t)Unit[ship].type;
    /* @casm loc=ax */ int16_t t = type;
    type <<= 1;
    type += t;
    type <<= 1;
    type += t;
    type <<= 1;
    (/* @casm order=rtl */ draw_related_18628(0, *(int16_t *)((uint8_t *)euS_unit_type_icon_5230 + type)));
  }
  text_buffer[0] = 0;
  euS_set_text(1, (uint8_t __far *)text_buffer);
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = euS_str_shipclick_1005;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct EuSDialog __far *dlg = euS_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto finish;
  }
have_dialog:
  dialog->flags |= 3;
  {
    /* @casm loc=ax */ int16_t found = euS_find_record(europe_str_game_087c, euS_str_1015);
    if (/* @casm form=or */ found == 0) goto build;
    /* @casm branch=near */ goto finish;
build:
    (/* @casm order=rtl */ euS_add_sprite(dialog, europe_word_083e, europe_word_0840, ship, found, found, found));
  }
  index = 1;
  /* @casm pad=nop */ goto item_test;
case_two:
  if (mode != 0) goto disable;
  if ((Unit[ship].flags & 0x80) != 0) goto disable;
enable:
  enabled = 1;
add_item:
  if (enabled != 0) {
    (/* @casm order=rtl */ euS_add_item(dialog, (uint8_t __far *)text_buffer, index));
  }
  /* @casm form=inc */ ++index;
item_test:
  if (index > 4) goto run;
  (/* @casm order=rtl */ euS_copy_text(text = euS_next_text(), text_buffer));
  {
    /* @casm loc=ax */ int16_t sel = index;
    /* @casm switch=dec-chain */ switch (sel) {
      case 1: goto enable;
      case 2: goto case_two;
      case 3: goto case_three;
      case 4: goto enable;
    }
  }
  /* @casm pad=nop */ goto add_item;
case_three:
  if (Unit[ship].holds_occupied == 0) goto disable;
  /* @casm form=share-tail */ if (mode != 0) goto disable;
  /* @casm pad=nop */ goto enable;
disable:
  enabled = 0;
  /* @casm pad=nop */ goto add_item;
run:
  choice = euS_run_dialog(dialog);
  euS_free_dialog(dialog);
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuSDialog __far *)dos_make_far_ptr(z, z)));
  }
  /* @casm branch=near */ if (choice < 1) goto finish;
  /* @casm branch=near */ if (choice >= 4) goto finish;
  {
    /* @casm loc=ax */ int16_t sel = choice;
    /* @casm branch=near pad=nop */ goto dispatch;
case_one:
    place_unit_at_own_coords(ship);
    {
      /* @casm form=sub-zero */ int16_t z = 0;
      europe_word_9e20 = z;
      europe_word_9e1c = z;
    }
    /* @casm branch=near */ goto finish;
case_drop:
    (europe_call_ovl_04_thunk_1B88_62ff(europe_word_9e1c));
    /* @casm pad=nop */ goto finish;
case_cargo:
    {
      /* @casm loc=ax */ int16_t h = (uint8_t)Unit[ship].holds_occupied;
      /* @casm form=dec */ --h;
      index = h;
    }
    goto cargo_test;
cargo_blocked:
    blocked = 1;
cargo_prev:
    /* @casm form=dec */ --index;
cargo_test:
    if (index < 0) goto cargo_done;
    blocked = 0;
    {
      /* @casm loc=ax */ int16_t r = (europe_call_ovl_04_thunk_1CD8_6377(pos = get_sorted_pos(ship, index)));
      if (/* @casm form=or */ r != 0) goto cargo_blocked;
      if (/* @casm form=or */ (europe_call_ovl_04_thunk_1D02_6386(ship, pos, r)) == 0) goto cargo_prev;
    }
cargo_done:
    if (blocked == 0) goto finish;
    europe_ovl_23_thunk_0652(0x1027, 2);
    /* @casm pad=nop */ goto finish;
dispatch:
    /* @casm form=dec */ --sel;
    /* @casm branch=near */ if (sel == 0) goto case_one;
    /* @casm form=dec */ --sel;
    if (sel == 0) goto case_drop;
    /* @casm form=dec */ --sel;
    if (sel == 0) goto case_cargo;
  }
finish:
  (europe_call_ovl_04_thunk_1B18_62dc());
  if (/* @casm form=or */ dialog != 0) {
    euS_free_dialog(dialog);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Prompt the player to pay royal back taxes to lift a boycott on `commodity`. */
/* @casm-func addr=0x2DFE seg=0x0000 size=221 cc=far-caller locals="uint8_t reserved_02[2], int16_t fine_amount, int16_t accepted" label=ovl_04_thunk_1C06 */
int16_t request_boycott_relief(int16_t commodity) {
  /* @casm init=uninit */ int16_t fine_amount;
  /* @casm init=uninit */ int16_t accepted;

  accepted = 0;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto clear_all_boycotts;
  if (Player[europe_nation_index].control == PLAYER_CONTROL_HUMAN) goto offer_boycott_relief;
clear_all_boycotts:
  europe_nation_record->boycott_bitmap = 0;
  accepted = 1;
  /* @casm pad=nop */ return accepted;
offer_boycott_relief:
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_97c0[commodity]));
  {
    /* @casm loc=bx */ int16_t ni = europe_nation_index;
    (/* @casm order=rtl */ ovl_23_thunk_0438(1, europe_word_table_838c[ni]));
  }
  {
    /* @casm loc=ax */ int16_t unit_price = europe_call_ovl_04_thunk_1C3E_6340(commodity);
    unit_price *= 0x1f4;
    fine_amount = unit_price;
    ovl_23_thunk_09AE(0, (int32_t)unit_price);
  }
  if (europe_ovl_23_thunk_0652(0x1033, 2) != 2) goto done;
  {
    /* @casm wide=dx:ax */ int32_t fine = (int32_t)fine_amount;
    /* @casm loc=bx */ uint8_t *nation = (uint8_t *)europe_nation_record;
    if (*(int32_t *)(nation + 0x2a) >= fine) goto pay_boycott_fine;
    (/* @casm order=rtl */ ovl_23_thunk_09AE(0, *(int32_t *)(nation + 0x2a)));
    (/* @casm form=keep-sp */ europe_ovl_23_thunk_0652(0x103a, 2));
    /* @casm pad=nop */ return accepted;
  pay_boycott_fine:
    fine = (int32_t)(int16_t)fine;
    *(int32_t *)(nation + 0x2a) -= fine;
    *(int32_t *)(nation + 0x22) += fine;
    {
      /* @casm loc=cl */ uint8_t bit = (uint8_t)commodity;
      /* @casm loc=ax */ int16_t mask = 1;
      mask <<= bit;
      mask = ~mask;
      *(int16_t *)(nation + 0x20) &= mask;
    }
  }
done:
  return accepted;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-stub addr=0x634F seg=0x0000 cc=far-caller */
extern int16_t euB_query_ship_slot_rect(int16_t slot, int16_t base_y, int16_t columns, int16_t rows, int16_t *x, int16_t *y, int16_t *w, int16_t *h, int16_t *bottom);
#ifdef __CASM__
/* @casm-stub addr=0x63F4 seg=0x0000 cc=far-caller */
extern int16_t euB_swap_europe_ships(int16_t first_ship, int16_t second_ship, int16_t selected, int16_t shift_state);
#else
#define euB_swap_europe_ships europe_routine_285c
#endif

/* Handle mouse hover, click, and drag-drop interactions on ships in Europe harbor. */
/* @casm-func addr=0x2EDC seg=0x0000 size=462 cc=far-caller save-regs=si locals="int16_t first_ship, int16_t second_ship, int16_t rect_x, int16_t rect_y, int16_t rect_w, int16_t slot_index, int16_t rect_h, int16_t rect_bottom, int16_t hit_slot" label=ovl_04_thunk_1CAE */
void europe_routine_2edc(void) {
  /* @casm init=uninit */ int16_t first_ship;
  /* @casm init=uninit */ int16_t second_ship;
  /* @casm init=uninit */ int16_t rect_x;
  /* @casm init=uninit */ int16_t rect_y;
  /* @casm init=uninit */ int16_t rect_w;
  /* @casm init=uninit */ int16_t slot_index;
  /* @casm init=uninit */ int16_t rect_h;
  /* @casm init=uninit */ int16_t rect_bottom;
  /* @casm init=uninit */ int16_t hit_slot;
  hit_slot = -1;
  slot_index = 0;
  /* @casm pad=nop */ goto scan_test;
scan_next:
  {
    /* @casm loc=ax */ int16_t slot_count = europe_word_0fa2;
    if (/* @casm form=dir-rm */ slot_index >= slot_count) goto scan_done;
  }
  {
    /* @casm loc=si */ int16_t *y_ptr = &rect_y;
    /* @casm loc=bx */ int16_t *x_ptr = &rect_x;
    /* @casm loc=dx */ int16_t *w_ptr = &rect_w;
    /* @casm loc=cx */ int16_t *h_ptr = &rect_h;
    /* @casm loc=ax */ int16_t *bottom_ptr = &rect_bottom;
    (/* @casm order=rtl */ euB_query_ship_slot_rect(slot_index, 0x92, 5, 2, y_ptr, x_ptr, w_ptr, h_ptr, bottom_ptr));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(rect_x, rect_w, rect_h, rect_bottom) != 0) {
    hit_slot = slot_index;
  }
  /* @casm form=inc */ ++slot_index;
scan_test:
  if (hit_slot < 0) goto scan_next;
scan_done:
  /* @casm branch=near */ if (hit_slot < 0) goto done;
  /* @casm branch=near */ if (europe_word_9e3a != 10) goto not_drag;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  if (europe_word_9e22 != 0) goto paired_ship;
  first_ship = find_nth_europe_ship_via_thunk(europe_word_9e1c);
  second_ship = find_nth_europe_ship_via_thunk(hit_slot);
  {
    /* @casm loc=ax */ int16_t shift_state = read_keyboard_shift_state();
    (/* @casm form=shared-call order=rtl */ euB_swap_europe_ships(first_ship, second_ship, europe_word_9e1e, shift_state));
  }
  /* @casm pad=nop */ goto ship_done;
paired_ship:
  first_ship = find_nth_europe_ship_via_thunk(hit_slot);
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377(europe_word_9e24) != 0) {
    /* @casm branch=near */ if (/* @casm form=or */ europe_call_ovl_04_thunk_1C06_632c(europe_word_9e24) == 0) goto done;
  }
  (/* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1B42_62eb(first_ship, europe_word_9e24, 1, read_keyboard_shift_state()));
ship_done:
  /* @casm pad=nop */ return;
not_drag:
  if (mouse_click_event == 0) goto hover;
  if (mouse_button_selector == 0) {
    (/* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1D1E_6390(find_nth_europe_ship_via_thunk(hit_slot), 0));
    /* @casm branch=near */ goto done;
  }
  if (europe_word_0fa2 == 0) goto hover;
  {
    /* @casm loc=ax */ int16_t ship = find_nth_europe_ship_via_thunk(hit_slot);
    hit_slot = ship;
    ovl_22_thunk_1942__far_191F_0942((uint8_t)Unit[ship].type);
  }
  (europe_call_ovl_04_thunk_1DFE_63e0());
  /* @casm pad=nop */ return;
hover:
  if (europe_word_9e3a == 8) goto done;
  if (mouse_any_event == 0) goto done;
  if (mouse_new_press != 0) europe_word_1044 = europe_word_9e1c;
  europe_word_0f9a = 1;
  {
    /* @casm loc=ax */ int16_t slot = hit_slot;
    if (/* @casm form=dir-rm */ europe_word_9e1c != slot) goto changed;
    if (/* @casm form=dir-rm */ europe_word_9e20 == slot) goto refreshed;
changed:
    europe_word_9e20 = slot;
    europe_word_9e1c = slot;
    (europe_call_ovl_04_thunk_1B18_62dc());
  }
refreshed:
  if ((Unit[find_nth_europe_ship_via_thunk(hit_slot)].flags & 0x80) != 0) {
    if (Unit[find_nth_europe_ship_via_thunk(hit_slot)].type != 11) goto done;
  }
  (/* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1E52_63fe(find_nth_europe_ship_via_thunk(europe_word_9e1c), 26));
done:
  return;
}

/* Handle mouse click, drag start, and drop on the 6 cargo hold slots of the active ship. */
/* @casm-func addr=0x30AA seg=0x0000 size=283 cc=far-caller save-regs=si locals="uint8_t reserved_02[2], int16_t cargo_slot, int16_t commodity, int16_t ship_index" label=ovl_04_thunk_1E98 */
void europe_routine_30aa(void) {
  /* @casm init=uninit */ int16_t cargo_slot;
  /* @casm init=uninit */ int16_t commodity;
  /* @casm init=uninit */ int16_t ship_index;
  int16_t value;
  /* @casm loc=si */ int16_t saved_slot;

  /* @casm branch=near */ if (europe_word_0fa2 == 0) goto done;
  value = (/* @casm order=rtl */ clamp_value(mouse_x - 0x93, 0, 71));
  {
    /* @casm loc=cx */ int16_t d = 12;
    value = value / d;
  }
  cargo_slot = value;
  saved_slot = value;
  value = (/* @casm order=rtl */ find_nth_europe_ship_via_thunk(europe_word_9e1c));
  ship_index = value;
  value = get_sorted_pos(value, saved_slot);
  commodity = value;
  if (europe_word_9e3a != 10) goto check_hold_click;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (europe_word_9e22 != 1) goto done;
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377(europe_word_9e24) == 0) goto buy_into_hold;
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1C06_632c(europe_word_9e24) != 0) goto buy_into_hold;
  /* @casm branch=near */ goto done;
buy_into_hold:
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1B42_62eb(ship_index, europe_word_9e24, 1, read_bios_shift_keys()));
  /* @casm pad=nop */ return;
check_hold_click:
  if (mouse_button_selector == 0) goto check_drag_start;
  if (mouse_click_event == 0) goto done;
  if (/* @casm form=or */ value < 0) goto done;
  ovl_22_thunk_1934__far_191F_0934(value);
  europe_call_ovl_04_thunk_1DFE_63e0();
  return;
check_drag_start:
  if (mouse_new_press == 0) goto done;
  if (/* @casm form=or */ value < 0) goto done;
  europe_word_9e22 = 0;
  value = (uint8_t)commodity;
  europe_word_9e24 = value;
  value = (uint8_t)cargo_slot;
  europe_word_9e1e = value;
  value = get_nibble(ship_index, cargo_slot);
  value = (uint8_t)value;
  europe_word_9e26 = value;
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1C22_6336(commodity, europe_call_ovl_04_thunk_19EA_62c3(commodity), 0, value));
  europe_call_ovl_04_thunk_1D72_63ae(commodity, europe_word_9e26);
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Dispatch mouse interaction within the center harbor panel (ship area vs cargo hold strip). */
/* @casm-func addr=0x31C6 seg=0x0000 size=97 cc=far-caller locals="uint8_t text_byte_02" label=ovl_04_thunk_1BF8 */
void europe_routine_31c6(void) {
  uint8_t text_byte_02;
  /* @casm loc=ax */ int16_t selection;
  if (/* @casm form=or */ check_rect_contains_07E8(0x93, 0xa5, 72, 12) == 0) goto outside;
  text_byte_02 = 1;
  goto check_mouse;
outside:
  text_byte_02 = 0;
check_mouse:
  if (mouse_new_press != 0) goto save;
  if (europe_word_9e3a != 10) goto dispatch;
save:
  europe_word_9e28 = (uint8_t)text_byte_02;
dispatch:
  selection = europe_word_9e28;
  /* @casm pad=nop */ goto select;
clear:
  europe_call_ovl_04_thunk_1CAE_6368();
  return;
selected:
  selection = (uint8_t)text_byte_02;
  if (selection != europe_word_9e28) goto done;
  europe_call_ovl_04_thunk_1E98_6417();
  /* @casm pad=nop */ return;
select:
  if (/* @casm form=or */ selection == 0) goto clear;
  if ((/* @casm form=dec */ --selection) == 0) goto selected;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x5238 note="UnitTypeProps byte after cargo capacity, stride 14 per type." */
extern uint8_t europe_unit_type_prop_5238[];
#else
#define europe_unit_type_prop_5238 (((uint8_t *)(void *)(((uint8_t *)(void *)UnitTypeProps) + 0x8)))
#endif

/* Handle mouse clicks and drag-drops on the inbound/outbound sea-lane panels. */
/* @casm-func addr=0x3228 seg=0x0000 size=730 cc=far-caller save-regs=si locals="int16_t drag_kind, int16_t base_x, int16_t unit_count, int16_t panel_height, int16_t slot_index, int16_t hit_x, int16_t row_layout, int16_t hit_y, int16_t lane_index, int16_t hit_unit, int16_t hit_width, int16_t hit_height, int16_t remaining_capacity, int16_t lane_unit[1], int16_t tile_offsets[2], int16_t next_unit" label=ovl_04_thunk_1CF4 */
void europe_routine_3228(int16_t region) {
  int16_t drag_kind, base_x, unit_count, panel_height, slot_index, hit_x, row_layout, hit_y;
  int16_t lane_index, hit_unit, hit_width, hit_height, remaining_capacity;
  int16_t lane_unit[1];
  int16_t tile_offsets[2];
  int16_t next_unit;
  /* @casm loc=ax */ int16_t value;

  unit_count = 0;
  if (europe_word_9e3a != 8) goto check_dragged_unit;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  (europe_call_ovl_04_thunk_1B88_62ff(europe_word_9e1c));
  /* @casm pad=nop */ return;
check_dragged_unit:
  /* @casm branch=near */ if (europe_word_9e3a != 9) goto check_inbound_lane;
  /* @casm branch=near */ if (mouse_click_event == 0) goto check_inbound_lane;
  value = europe_word_9e42;
  lane_unit[0] = value;
  {
    /* @casm loc=bx */ int16_t rec = value * UNIT_STRIDE;
    europe_unit_flag_bytes[rec] = 0;
    value = europe_word_9e44;
    /* @casm branch=near */ if (region == value) goto redraw_lanes;
    {
      int16_t rec_copy = rec;
      /* @casm loc=bl */ uint8_t unit_type = europe_unit_type_bytes[rec];
      int16_t rec_si = rec_copy;
      /* @casm form=sub-zero */ uint16_t holds = europe_unit_holds_bytes[rec_si];
      /* @casm loc=bx form=sub-zero */ uint16_t scaled = unit_type;
      /* @casm loc=cx */ uint16_t base = scaled;
      scaled <<= 1;
      scaled += base;
      scaled <<= 1;
      scaled += base;
      scaled <<= 1;
      {
        /* @casm loc=cx form=sub-zero */ uint16_t capacity = europe_unit_cargo_capacity_bytes[scaled];
        capacity -= holds;
        remaining_capacity = capacity;
      }
    }
  }
scan_ship_passengers:
  if (lane_unit[0] < 0) goto finish_passenger_scan;
  next_unit = Unit[lane_unit[0]].prev_unit_idx;
  value = europe_word_9e42;
  /* @casm form=dir-rm */ if (lane_unit[0] != value) goto check_passenger_type;
  (/* @casm order=rtl */ move_unit_to_tile(lane_unit[0], -2, -2));
  goto next_passenger;
check_passenger_type:
  {
    /* @casm loc=bx */ int16_t rec = lane_unit[0] * UNIT_STRIDE;
    if (europe_unit_type_bytes[rec] < UNIT_TYPE_SHIP_MIN) goto check_passenger_capacity;
    if (europe_unit_type_bytes[rec] > 18) goto check_passenger_capacity;
  }
finish_passenger_scan:
  if (region != 2) goto choose_outbound_tile;
  value = europe_nation_index;
  value -= 24;
  goto move_dragged_unit;
check_passenger_capacity:
  {
    uint8_t limit = (uint8_t)remaining_capacity;
    /* @casm loc=bx */ int16_t rec = lane_unit[0] * UNIT_STRIDE;
    /* @casm loc=cx form=lea */ uint8_t *type_ptr = &europe_unit_type_bytes[rec];
    uint8_t *tp = type_ptr;
    /* @casm loc=bl */ uint8_t ut = *tp;
    /* @casm loc=bx form=sub-zero */ uint16_t scaled = ut;
    /* @casm loc=dx */ uint16_t base = scaled;
    scaled <<= 1;
    scaled += base;
    scaled <<= 1;
    scaled += base;
    scaled <<= 1;
    if (europe_unit_type_prop_5238[scaled] > limit) goto next_passenger;
    {
      /* @casm loc=si */ uint8_t *saved_type_ptr = type_ptr;
      (/* @casm order=rtl stage=after-push */ move_unit_to_tile(lane_unit[0], -2, -2));
      {
        /* @casm loc=bl */ uint8_t ut2 = *saved_type_ptr;
        /* @casm loc=bx form=sub-zero */ uint16_t scaled2 = ut2;
        uint16_t base2 = scaled2;
        scaled2 <<= 1;
        scaled2 += base2;
        scaled2 <<= 1;
        scaled2 += base2;
        scaled2 <<= 1;
        value = europe_unit_type_prop_5238[scaled2];
        remaining_capacity -= value;
      }
    }
  }
next_passenger:
  lane_unit[0] = next_unit;
  /* @casm branch=near */ goto scan_ship_passengers;
choose_outbound_tile:
  value = europe_nation_index;
  value -= 12;
move_dragged_unit:
  move_and_continue_unit(europe_word_9e42, value, value);
redraw_lanes:
  (europe_call_ovl_04_thunk_1DD4_63d1());
  /* @casm pad=nop */ return;
check_inbound_lane:
  if (europe_word_9e3a != 2) goto check_outbound_lane;
  tile_offsets[0] = -28;
  tile_offsets[1] = -24;
  base_x = 73;
  panel_height = 118;
  drag_kind = 10;
  goto count_lane_units;
check_outbound_lane:
  /* @casm branch=near */ if (europe_word_9e3a != 3) goto done;
  tile_offsets[0] = -16;
  tile_offsets[1] = -12;
  base_x = 2;
  panel_height = 118;
  drag_kind = 9;
count_lane_units:
  lane_index = 0;
  goto count_test;
count_next:
  value = get_unit_prev_idx(value);
count_store:
  lane_unit[0] = value;
  if (/* @casm form=or */ value < 0) goto count_inc;
  /* @casm form=inc */ ++unit_count;
  /* @casm pad=nop */ goto count_next;
count_inc:
  /* @casm form=inc */ ++lane_index;
count_test:
  if (lane_index >= 2) goto counted;
  value = tile_offsets[lane_index];
  value += europe_nation_index;
  value = find_unit_at_tile(value, value);
  goto count_store;
counted:
  value = unit_count;
  if (value > 25) {
    value = 25;
  }
  unit_count = value;
  if (/* @casm form=or */ value != 0) goto find_clicked_unit;
set_lane_hover:
  europe_word_9e3a = 15;
  /* @casm pad=nop */ return;
find_clicked_unit:
  hit_unit = -1;
  /* @casm form=sub-zero */ value = 0;
  slot_index = value;
  lane_index = value;
  /* @casm pad=nop */ goto hit_test;
hit_next:
  value = get_unit_prev_idx(lane_unit[0]);
hit_store:
  lane_unit[0] = value;
  if (/* @casm form=or */ value < 0) goto hit_inc;
  if (hit_unit >= 0) goto hit_inc;
  {
    /* @casm loc=si */ int16_t *e_ptr = &row_layout;
    /* @casm loc=bx */ int16_t *x_ptr = &hit_x;
    /* @casm loc=dx */ int16_t *y_ptr = &hit_y;
    /* @casm loc=cx */ int16_t *w_ptr = &hit_width;
    /* @casm loc=ax */ int16_t *h_ptr = &hit_height;
    (/* @casm order=rtl */ euB_query_ship_slot_rect(slot_index, base_x, 13, 1, e_ptr, x_ptr, y_ptr, w_ptr, h_ptr));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(hit_x, hit_y, hit_width, hit_height) != 0) {
    hit_unit = lane_unit[0];
  }
  /* @casm form=inc */ ++slot_index;
  /* @casm pad=nop */ goto hit_next;
hit_inc:
  /* @casm form=inc */ ++lane_index;
hit_test:
  if (lane_index >= 2) goto hit_done;
  value = tile_offsets[lane_index];
  value += europe_nation_index;
  value = find_unit_at_tile(value, value);
  goto hit_store;
hit_done:
  value = hit_unit;
  lane_unit[0] = value;
  if (mouse_button_selector == 0) goto check_clicked_unit_type;
  if (mouse_click_event == 0) goto done;
  if (/* @casm form=or */ value < 0) goto done;
  ovl_22_thunk_1942__far_191F_0942((uint8_t)Unit[value].type);
  (europe_call_ovl_04_thunk_1DFE_63e0());
  /* @casm pad=nop */ return;
check_clicked_unit_type:
  {
    /* @casm loc=bx */ int16_t rec = lane_unit[0] * UNIT_STRIDE;
    /* @casm branch=near */ if (europe_unit_type_bytes[rec] < UNIT_TYPE_SHIP_MIN) goto set_lane_hover;
    /* @casm branch=near */ if (europe_unit_type_bytes[rec] > 18) goto set_lane_hover;
    if ((europe_unit_order_bytes[rec] & 0x80) == 0) goto selected;
    if (europe_unit_type_bytes[rec] == 11) goto selected;
    /* @casm branch=near */ goto set_lane_hover;
  }
selected:
  if (mouse_any_event == 0) goto done;
  europe_word_9e44 = europe_word_9e3a;
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1EA6_641c(europe_word_9e42 = lane_unit[0], drag_kind));
done:
  return;
}

/* Handle mouse hover, click, boycott check, and drag start on the bottom commodity strip. */
/* @casm-func addr=0x3502 seg=0x0000 size=402 cc=far-caller locals="uint8_t reserved_04[4], int16_t ship_index, int16_t commodity" label=ovl_04_thunk_1C4C */
void europe_routine_3502(void) {
  /* @casm init=uninit */ int16_t ship_index;
  /* @casm init=uninit */ int16_t commodity;

  if (europe_word_9e3a != 10) goto get_hovered_commodity;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (europe_word_9e22 != 0) goto done;
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1CD8_6377(europe_word_9e24)) == 0) goto sell_dragged_cargo;
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1C06_632c(europe_word_9e24)) != 0) goto sell_dragged_cargo;
  /* @casm branch=near */ goto done;
sell_dragged_cargo:
  ship_index = find_nth_europe_ship_via_thunk(europe_word_9e1c);
  {
    /* @casm loc=ax */ int16_t shift = read_keyboard_shift_state();
    (/* @casm form=keep-sp */ europe_call_ovl_04_thunk_1D02_6386(ship_index, europe_word_9e24, shift));
  }
  return;
get_hovered_commodity:
  {
    /* @casm loc=ax */ int16_t col = clamp_value(mouse_x, 0, 0x131);
    /* @casm loc=cx */ int16_t divisor = 19;
    col = col / divisor;
    commodity = col;
    if (col < 0x10) goto check_market_mouse_event;
    /* @casm branch=near */ goto done;
  }
check_market_mouse_event:
  if (mouse_any_event != 0) goto check_commodity_drag;
  europe_byte_0fa7 = 1;
  {
    uint8_t al_work = (uint8_t)commodity;
    if (/* @casm form=dir-rm */ europe_byte_0fa6 != al_work) goto store_hovered_commodity;
    /* @casm branch=near */ goto done;
  store_hovered_commodity:
    europe_byte_0fa6 = al_work;
  }
  europe_local_0b64(0);
  (europe_call_ovl_04_thunk_1D3A_639a(commodity));
  (/* @casm order=rtl */ europe_restore_clip(0, 0xb3, 0, 21, 0x131, 0xb3));
  /* @casm pad=nop */ return;
check_commodity_drag:
  if (europe_word_0f9a != 0) goto clear_drag_state;
  {
    uint8_t byte_value = europe_byte_0f9e;
    if (/* @casm form=dir-rm */ (uint8_t)commodity == byte_value) goto check_commodity_click;
  }
clear_drag_state:
  europe_word_0f9a = 0;
  {
    uint8_t al_work = (uint8_t)commodity;
    europe_byte_0f9e = al_work;
  }
  (europe_call_ovl_04_thunk_1B18_62dc());
check_commodity_click:
  if (mouse_button_selector == 0) goto offer_boycott_relief;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  ovl_22_thunk_1934__far_191F_0934(commodity);
  (europe_call_ovl_04_thunk_1DFE_63e0());
  /* @casm pad=nop */ return;
offer_boycott_relief:
  if (mouse_click_event == 0) goto check_purchase_allowed;
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1CD8_6377(commodity)) == 0) goto check_purchase_allowed;
  (/* @casm form=keep-sp */ europe_call_ovl_04_thunk_1C06_632c(commodity));
  /* @casm pad=nop */ return;
check_purchase_allowed:
  {
    /* @casm loc=ax */ int16_t boycotted = europe_call_ovl_04_thunk_1CD8_6377(commodity);
    if (/* @casm form=or */ boycotted != 0) goto done;
    if (/* @casm form=or */ (/* @casm order=rtl */ europe_call_ovl_04_thunk_1B42_62eb(find_nth_europe_ship_via_thunk(europe_word_9e1c), commodity, boycotted, boycotted)) != 0) goto done;
  }
  europe_word_9e22 = 1;
  {
    /* @casm loc=ax */ int16_t ax_work = (uint8_t)commodity;
    europe_word_9e24 = ax_work;
  }
  europe_word_9e26 = 100;
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1C22_6336(commodity, europe_call_ovl_04_thunk_1C3E_6340(commodity), 1, 100));
  (europe_call_ovl_04_thunk_1D72_63ae(commodity, europe_word_9e26));
done:
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x5230 note="Byte view of europe_unit_type_entry (14-byte records; scaled by hand-written x14 shift-add)." */
extern uint8_t europe_unit_type_entry_raw[];
#else
#define europe_unit_type_entry_raw (((uint8_t *)(void *)((uint8_t *)(void *)UnitTypeProps)))
#endif

/* Show the currently selected Europe dock unit's nation, type, and profession in the status bar. */
/* @casm-func addr=0x3694 seg=0x0000 size=178 cc=far-caller save-regs=si locals="int16_t unit" label=ovl_04_thunk_1DAA */
void europe_routine_3694(void) {
  int16_t unit;
  /* @casm loc=si */ int16_t rec;
  unit = europe_call_ovl_04_thunk_1E0C_63e5(europe_word_9e2c);
  europe_display_and_wait_1(1);
  {
    /* @casm loc=bx */ int16_t nation = europe_nation_index;
    (/* @casm order=rtl */ call_chain_0062_020E(nation_display_words[nation]));
  }
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    /* @casm loc=ax */ int16_t keep = off;
    /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[off];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    /* @casm loc=cx */ uint16_t t = utw;
    utw <<= 1;
    utw += t;
    utw <<= 1;
    utw += t;
    utw <<= 1;
    rec = keep;
    (/* @casm order=rtl stage=after-push */ call_chain_0062_020E(*(uint16_t *)(europe_unit_type_entry_raw + utw)));
  }
  if (/* @casm form=or */ get_colony_owner_status(unit) >= 0) {
    if (europe_unit_transport_bytes[rec] != 28) {
      europe_append_far_text((uint8_t far *)europe_str_lparen_1046);
      (/* @casm order=rtl */ call_chain_0062_020E(UnitTypeTable[europe_unit_transport_bytes[rec]].base_name_resource_index));
      europe_append_far_text((uint8_t far *)europe_str_rparen_1048);
    }
  }
  show_europe_dialog_32(1, (int32_t)(-(europe_word_07ee < 1u) & 0x78));
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuAoDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuAoNation {
  uint8_t reserved_00[42];
  int32_t gold;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (arming view: +0x2A gold)." */
extern struct EuAoNation *euAo_nation;
#else
#define euAo_nation (((struct EuAoNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1054 */
extern uint8_t euAo_str_1054[];
#else
#define euAo_str_1054 (((uint8_t *)(void *)(g_dos_ds + 0x1054)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x104A */
extern uint8_t euAo_str_europearm_104a[];
#else
#define euAo_str_europearm_104a (((uint8_t *)(void *)(g_dos_ds + 0x104A)))
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct EuAoDialog __far *euAo_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x09AE cc=far-caller */
extern void euAo_report_number(int16_t index, int32_t number);
#else
#define euAo_report_number advance_turn_inner_18B9E
#endif
/* @casm-stub addr=0x191F:0x0230 cc=far-caller */
extern void euAo_dialog_add_sprite(struct EuAoDialog __far *dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t a, int16_t b, int16_t c);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void euAo_add_item(struct EuAoDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void euAo_set_item_state(struct EuAoDialog __far *dialog, int16_t id, int16_t state);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euAo_run_dialog(struct EuAoDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euAo_free_dialog(struct EuAoDialog __far *dialog);
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern uint8_t *euAo_next_text(void);
#else
#define euAo_next_text ovl_24_thunk_191C
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x0910 cc=far-caller */
extern void euAo_copy_text(uint8_t *text, uint8_t *output);
#else
#define euAo_copy_text ovl_23_thunk_1910
#endif

/* Show the Europe dock unit action / arming / equipping / missionary dialog. */
/* @casm-func addr=0x3746 seg=0x0000 size=1343 cc=far-caller locals="uint8_t text_buffer[80], int16_t choice, uint32_t dialog, uint8_t *item_text, int16_t horse_refund, int16_t tools_refund, int16_t musket_refund, int16_t horse_cost, int16_t tools_cost, int16_t musket_cost, int16_t enabled, int16_t index, int16_t price, int16_t unit" label=ovl_04_thunk_1E28 */
void show_arming_options(void) {
  uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ struct EuAoDialog __far *dialog;
  /* @casm init=uninit */ uint8_t *item_text;
  /* @casm init=uninit */ int16_t horse_refund;
  /* @casm init=uninit */ int16_t tools_refund;
  /* @casm init=uninit */ int16_t musket_refund;
  /* @casm init=uninit */ int16_t horse_cost;
  /* @casm init=uninit */ int16_t tools_cost;
  /* @casm init=uninit */ int16_t musket_cost;
  /* @casm init=uninit */ int16_t enabled;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t price;
  /* @casm init=uninit */ int16_t unit;
  int16_t work;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuAoDialog __far *)dos_make_far_ptr(z, z)));
  }
  /* @casm branch=near */
  if (/* @casm form=or */ (unit = europe_call_ovl_04_thunk_1E0C_63e5(europe_word_9e2c)) < 0) goto finish;
  work = europe_call_ovl_04_thunk_1C3E_6340(15) * 50;
  musket_cost = work;
  work = europe_call_ovl_04_thunk_1C3E_6340(14) * 100;
  tools_cost = work;
  work = europe_call_ovl_04_thunk_1C3E_6340(8) * 50;
  horse_cost = work;
  work = europe_call_ovl_04_thunk_19EA_62c3(15) * 50;
  musket_refund = work;
  work = europe_call_ovl_04_thunk_19EA_62c3(14) * 100;
  tools_refund = work;
  work = europe_call_ovl_04_thunk_19EA_62c3(8) * 50;
  horse_refund = work;
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = euAo_str_europearm_104a;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct EuAoDialog __far *dlg = euAo_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto finish;
  }
have_dialog:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 1) goto musket_refund_report;
    if (europe_unit_type_bytes[off] != 4) goto musket_cost_report;
  }
musket_refund_report:
  work = musket_refund;
  goto musket_report;
musket_cost_report:
  work = musket_cost;
musket_report:
  euAo_report_number(0, (int32_t)work);
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 2) goto tools_cost_report;
  }
  work = tools_refund;
  goto tools_report;
tools_cost_report:
  work = tools_cost;
tools_report:
  euAo_report_number(1, (int32_t)work);
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 5) goto horse_refund_report;
    if (europe_unit_type_bytes[off] != 4) goto horse_cost_report;
  }
horse_refund_report:
  work = horse_refund;
  /* @casm pad=nop */ goto horse_report;
horse_cost_report:
  work = horse_cost;
horse_report:
  euAo_report_number(2, (int32_t)work);
  dialog->flags |= 3;
  work = euS_find_record(europe_str_game_087c, euAo_str_1054);
  /* @casm branch=near */ if (/* @casm form=or */ work != 0) goto finish;
  euAo_dialog_add_sprite(dialog, europe_word_083e, europe_word_0840, unit, work, work, work);
  index = 1;
  /* @casm branch=near pad=nop */ goto item_test;
item_1:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_flag_bytes[off] == 1) goto item_on;
  }
item_off:
  /* @casm form=sub-zero */ work = 0;
item_set:
  enabled = work;
  /* @casm pad=nop */ goto item_add;
item_2:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_flag_bytes[off] == 1) goto item_off;
  }
  /* @casm pad=nop */ goto item_on;
item_3:
  if (europe_word_9e2c <= 0) goto item_off;
item_on:
  work = 1;
  goto item_set;
item_4:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 0) goto item_4_on;
    if (europe_unit_type_bytes[off] != 5) goto item_4_off;
  }
item_4_on:
  enabled = 1;
  /* @casm pad=nop */ goto item_4_ship;
item_4_off:
  enabled = 0;
item_4_ship:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_transport_bytes[off] != 27) goto item_4_price;
  }
  enabled = 0;
item_4_price:
  work = musket_cost;
  price = work;
muskets_check:
  work = /* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1CD8_6377(CARGO_MUSKETS);
  goto stock_test;
stock_test:
  /* @casm branch=near */ if (/* @casm form=or */ work == 0) goto item_add;
item_disable:
  enabled = 0;
  /* @casm pad=nop */ goto item_add;
item_5:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 1) goto item_5_on;
    if (europe_unit_type_bytes[off] != 4) goto item_5_off;
  }
item_5_on:
  enabled = 1;
  /* @casm pad=nop */ goto muskets_check;
item_5_off:
  enabled = 0;
  /* @casm pad=nop */ goto muskets_check;
item_6:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    work = (int16_t)(europe_unit_type_bytes[off] < 1);
    enabled = work;
    if (europe_unit_transport_bytes[off] != 27) goto item_6_tools;
  }
  enabled = 0;
item_6_tools:
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377(CARGO_TOOLS) != 0) {
    enabled = 0;
  }
  work = tools_cost;
  price = work;
  /* @casm pad=nop */ goto item_add;
item_7:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 2) goto item_7_off;
  }
  work = 1;
  goto item_7_set;
item_7_off:
  /* @casm form=sub-zero */ work = 0;
item_7_set:
  enabled = work;
  work = /* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1CD8_6377(CARGO_TOOLS);
  goto stock_test;
item_8:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 0) goto item_8_on;
    if (europe_unit_type_bytes[off] != 1) goto item_8_off;
  }
item_8_on:
  enabled = 1;
  /* @casm pad=nop */ goto item_8_price;
item_8_off:
  enabled = 0;
item_8_price:
  work = horse_cost;
  price = work;
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_transport_bytes[off] != 27) goto horses_check;
  }
horses_off:
  enabled = 0;
horses_check:
  work = /* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1CD8_6377(CARGO_HORSES);
  goto stock_test;
item_9:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] == 5) goto item_9_on;
    if (europe_unit_type_bytes[off] != 4) goto horses_off;
  }
item_9_on:
  enabled = 1;
  /* @casm pad=nop */ goto horses_check;
item_10:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    work = (int16_t)(europe_unit_type_bytes[off] < 1);
    enabled = work;
    if (europe_unit_transport_bytes[off] != 27) goto item_add;
  }
  /* @casm branch=near */ goto item_disable;
item_11:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    /* @casm branch=near */ if (europe_unit_type_bytes[off] != 3) goto item_disable;
    /* @casm branch=near */ if (europe_unit_transport_bytes[off] == 24) goto item_disable;
  }
item_12:
  enabled = 1;
  /* @casm pad=nop */ goto item_add;
item_dispatch:

  switch (work) {
    case 1: goto item_1;
    case 2: goto item_2;
    case 3: goto item_3;
    case 4: goto item_4;
    case 5: goto item_5;
    case 6: goto item_6;
    case 7: goto item_7;
    case 8: goto item_8;
    case 9: goto item_9;
    case 10: goto item_10;
    case 11: goto item_11;
    case 12: goto item_12;
    default: goto item_add;
  }
item_add:
  if (enabled == 0) goto item_next;
  euAo_add_item(dialog, (uint8_t __far *)text_buffer, index);
  if (price == 0) goto item_next;
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)price;
    if (euAo_nation->gold >= cost) goto item_next;
  }
  euAo_set_item_state(dialog, index, 1);
item_next:
  /* @casm form=inc */ ++index;
item_test:
  if (index > 12) goto run;
  (/* @casm order=rtl */ euAo_copy_text(item_text = euAo_next_text(), text_buffer));
  price = 0;
  work = index;
  /* @casm branch=near */ goto item_dispatch;
run:
  choice = euAo_run_dialog(dialog);
  euAo_free_dialog(dialog);
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuAoDialog __far *)dos_make_far_ptr(z, z)));
  }
  /* @casm branch=near */ if (choice < 1) goto finish;
  /* @casm branch=near */ if (choice >= 12) goto finish;
  work = choice;
  /* @casm branch=near pad=nop */ goto choice_dispatch;
choice_1:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_flag_bytes[off] = 0;
  }
  goto finish;
choice_2:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_flag_bytes[off] = 1;
  }
  goto finish;
choice_3:
  place_unit_at_own_coords(unit);
  europe_word_9e2c = 0;
  goto finish;
choice_4:
  decode_sound_flags(88);
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 5) goto choice_4_free;
    europe_unit_type_bytes[off] = 4;
  }
  goto choice_4_pay;
choice_4_free:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 1;
  }
choice_4_pay:
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)musket_cost;
    euAo_nation->gold -= cost;
  }
  (/* @casm form=shared-call order=rtl anchor=here */ europe_call_ovl_04_thunk_1C14_6331(15, 50));
arming_finish:
  /* @casm pad=nop */ goto finish;
choice_5:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 4) goto choice_5_free;
    europe_unit_type_bytes[off] = 5;
  }
  goto choice_5_pay;
choice_5_free:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 0;
  }
choice_5_pay:
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)musket_refund;
    euAo_nation->gold += cost;
  }
  (/* @casm form=shared-call order=rtl anchor=here */ europe_call_1a2e_2args(15, 50));
  /* @casm pad=nop */ goto arming_finish;
choice_6:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 2;
    europe_unit_cargo_bytes[off] = 100;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)tools_cost;
    euAo_nation->gold -= cost;
  }
  (/* @casm form=shared-call order=rtl */ europe_call_ovl_04_thunk_1C14_6331(14, 100));
  goto arming_finish;
choice_7:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 0;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)tools_refund;
    euAo_nation->gold += cost;
  }
  (/* @casm form=shared-call order=rtl */ europe_call_1a2e_2args(14, 100));
  /* @casm pad=nop */ goto arming_finish;
choice_8:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 1) goto choice_8_free;
    europe_unit_type_bytes[off] = 4;
  }
  goto choice_8_pay;
choice_8_free:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 5;
  }
choice_8_pay:
  decode_sound_flags(92);
  europe_call_ovl_04_thunk_1C14_6331(8, 50);
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)horse_cost;
    euAo_nation->gold -= cost;
  }
  goto finish;
choice_9:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    if (europe_unit_type_bytes[off] != 4) goto choice_9_free;
    europe_unit_type_bytes[off] = 1;
  }
  goto choice_9_pay;
choice_9_free:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 0;
  }
choice_9_pay:
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)horse_refund;
    euAo_nation->gold += cost;
  }
  (/* @casm form=shared-call order=rtl */ europe_call_1a2e_2args(8, 50));
  goto arming_finish;
choice_10:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 3;
  }
  decode_sound_flags(0x8024);
  /* @casm pad=nop */ goto finish;
choice_11:
  {
    /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
    europe_unit_type_bytes[off] = 0;
  }
  /* @casm pad=nop */ goto finish;
choice_dispatch:

  switch (work) {
    case 1: goto choice_1;
    case 2: goto choice_2;
    case 3: goto choice_3;
    case 4: goto choice_4;
    case 5: goto choice_5;
    case 6: goto choice_6;
    case 7: goto choice_7;
    case 8: goto choice_8;
    case 9: goto choice_9;
    case 10: goto choice_10;
    case 11: goto choice_11;
    default: goto finish;
  }
finish:
  if (/* @casm form=or */ dialog != 0) {
    euAo_free_dialog(dialog);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Handle mouse clicks and cargo drops on the right-hand Europe docks panel. */
/* @casm-func addr=0x3C86 seg=0x0000 size=322 cc=far-caller save-regs=si locals="int16_t hit_x, int16_t row_layout, int16_t hit_y, int16_t slot_index, int16_t hit_width, int16_t hit_height, int16_t hit_unit_or_slot" label=ovl_04_thunk_1BA4 */
void europe_routine_3c86(void) {
  /* @casm init=uninit */ int16_t hit_x;
  /* @casm init=uninit */ int16_t row_layout;
  /* @casm init=uninit */ int16_t hit_y;
  /* @casm init=uninit */ int16_t slot_index;
  /* @casm init=uninit */ int16_t hit_width;
  /* @casm init=uninit */ int16_t hit_height;
  /* @casm init=uninit */ int16_t hit_unit_or_slot;

  if (europe_word_9e3a != 10) goto begin_dock_hit_test;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (europe_word_9e22 != 0) goto done;
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1CD8_6377(europe_word_9e24)) == 0) goto sell_dragged_cargo;
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1C06_632c(europe_word_9e24)) != 0) goto sell_dragged_cargo;
  /* @casm branch=near */ goto done;
sell_dragged_cargo:
  hit_unit_or_slot = find_nth_europe_ship_via_thunk(europe_word_9e1c);
  {
    /* @casm loc=ax */ int16_t shift = read_keyboard_shift_state();
    (europe_call_ovl_04_thunk_1D02_6386(hit_unit_or_slot, europe_word_9e24, shift));
  }
  return;
begin_dock_hit_test:
  hit_unit_or_slot = (int16_t)0xffff;
  slot_index = 0;
  goto check_hit_test;
test_dock_slot:
  {
    /* @casm loc=ax */ int16_t count = europe_word_9e2a;
    if (slot_index >= count) goto handle_dock_hit;
  }
  {
    int16_t p_c;
    /* @casm loc=cx */ int16_t p_a;
    /* @casm loc=dx */ int16_t p_6;
    /* @casm loc=bx */ int16_t p_2;
    /* @casm loc=si */ int16_t p_4;
    (/* @casm order=rtl */ europe_call_ovl_04_thunk_1C30_633b(
      slot_index,
      0xe9,
      (p_4 = (int16_t)(uintptr_t)&row_layout),
      (p_2 = (int16_t)(uintptr_t)&hit_x),
      (p_6 = (int16_t)(uintptr_t)&hit_y),
      (p_a = (int16_t)(uintptr_t)&hit_width),
      (p_c = (int16_t)(uintptr_t)&hit_height)
    ));
  }
  if (/* @casm form=or */ check_rect_contains_07E8(hit_x, hit_y, hit_width, hit_height) != 0) {
    hit_unit_or_slot = slot_index;
  }
  /* @casm form=inc */ ++slot_index;
check_hit_test:
  if (hit_unit_or_slot < 0) goto test_dock_slot;
handle_dock_hit:
  if (hit_unit_or_slot < 0) goto done;
  if (mouse_any_event == 0) goto done;
  europe_word_0f9a = 2;
  europe_word_9e2c = hit_unit_or_slot;
  if (mouse_new_press != 0) {
    (europe_call_ovl_04_thunk_1DAA_63c2());
  }
  if (mouse_click_event == 0) goto refresh_docks;
  if (/* @casm form=or */ check_rect_contains_07E8(0xe0, 120, 96, 59) == 0) goto refresh_docks;
  if (mouse_button_selector != 0) goto show_clicked_unit;
  (europe_call_ovl_04_thunk_1E28_63ef());
  /* @casm pad=nop */ goto refresh_docks;
show_clicked_unit:
  if (europe_word_9e2a == 0) goto refresh_docks;
  {
    /* @casm loc=ax */ int16_t unit = europe_call_ovl_04_thunk_1E0C_63e5(europe_word_9e2c);
    hit_unit_or_slot = unit;
    /* @casm loc=bx */ int16_t unit_off = unit * 0x1c;
    /* @casm loc=ax */ int16_t unit_type = (uint8_t)europe_unit_type_bytes[(uint16_t)unit_off];
    ovl_22_thunk_1942__far_191F_0942(unit_type);
  }
  (europe_call_ovl_04_thunk_1DFE_63e0());
refresh_docks:
  (europe_call_ovl_04_thunk_1B18_62dc());
done:
  return;
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuTaxNation {
  uint8_t flags;
  int8_t rate;
  uint8_t reserved_02[30];
  uint16_t boycott;
  uint8_t reserved_22[154];
  int32_t volumes[16];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct EuTaxNation *euTax_nation;
#else
#define euTax_nation (((struct EuTaxNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuTaxColony {
  uint8_t name[24];
  uint8_t nation;
  uint8_t reserved_19;
  uint8_t flags;
  uint8_t reserved_1b[125];
  int16_t stock[16];
  uint8_t reserved_b8[8];
  uint32_t dividend;
  uint8_t reserved_c4[6];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5D48 */
extern struct EuTaxColony euTax_colonies[];
#else
#define euTax_colonies (((struct EuTaxColony *)(void *)(((uint8_t *)(void *)Colony) + 0x2)))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuTaxDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x833C */
extern uint8_t euTax_scratch[];
#else
#define euTax_scratch (((uint8_t *)(void *)(g_dos_ds + 0x833C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x105F */
extern uint8_t euTax_resource[];
#else
#define euTax_resource (((uint8_t *)(void *)(g_dos_ds + 0x105F)))
#endif
/* @casm-stub addr=0x0D1D:0x0DDC cc=far-caller */
extern int32_t euTax_labs(int32_t value);
/* @casm-stub addr=0x181F:0x0178 cc=far-caller */
extern void euTax_format(uint8_t *text);
/* @casm-stub addr=0x181F:0x03FE cc=far-caller reg-args=bx */
extern void euTax_notice(uint8_t *key);
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct EuTaxDialog far *euTax_open(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void euTax_add(struct EuTaxDialog far *dialog, uint8_t far *text, int16_t id);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euTax_run(struct EuTaxDialog far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euTax_free(struct EuTaxDialog far *dialog);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern void euTax_select_text(uint8_t *section, uint8_t *record);
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern void euTax_next_text(void);

/* Apply a royal tax rate change and offer the player a Boston Tea Party boycott option. */
/* @casm-func addr=0x3DC8 seg=0x0000 size=1030 cc=far-caller save-regs=di,si locals="int16_t selected, uint8_t text_buffer[80], int16_t choice, uint32_t dialog, int16_t weights[16], int16_t dumped, int32_t total_weight, int32_t roll, int16_t best_colony[16], uint16_t boycott, int16_t colony, int16_t overflow, int16_t good, int16_t best_stock[16], int16_t scan_colony, uint8_t reserved_ce[2]" label=ovl_04_thunk_1AE0 */
void handle_tax_options(uint8_t *dialog_key, int16_t tax_delta) {
  int16_t selected, choice, weights[16], dumped, best_colony[16], colony, overflow, good, best_stock[16], scan_colony;
  int32_t total_weight, roll;
  uint16_t boycott;
  uint8_t text_buffer[80], reserved_ce[2];
  struct EuTaxDialog far *dialog;
  if (tax_delta >= 0) goto apply_tax;
  /* @casm flags=reuse */ if (tax_delta <= 0) goto negative_byte;
  {
    int8_t absolute = (int8_t)tax_delta;
    /* @casm pad=nop */ goto check_lower;
negative_byte:
    absolute = (int8_t)tax_delta;
    absolute = (int8_t)~absolute;
    /* @casm form=inc */ ++absolute;
check_lower:
    {
      /* @casm loc=bx */ struct EuTaxNation *nation = euTax_nation;
      if (absolute <= nation->rate) goto apply_tax;
      /* @casm loc=ax */ int16_t clamp = (int16_t)nation->rate;
      clamp = -clamp;
      tax_delta = clamp;
    }
  }
apply_tax:
  {
    int8_t delta_byte = (int8_t)tax_delta;
    /* @casm loc=bx */ struct EuTaxNation *nation = euTax_nation;
    nation->rate += delta_byte;
    if (nation->rate <= 75) goto tax_ready;
    int8_t current = nation->rate;
    /* @casm loc=cl form=wide-copy */ int8_t saved = current;
    /* @casm loc=ax */ int16_t excess = current;
    excess -= 75;
    overflow = excess;
    saved -= (int8_t)excess;
    nation->rate = saved;
    excess = overflow;
    tax_delta -= excess;
  }
tax_ready:
  /* @casm branch=near */ if (tax_delta == 0) goto done;
  /* @casm branch=near */ if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto done;
  if (Player[europe_nation_index].control == PLAYER_CONTROL_HUMAN) goto human;
  /* @casm branch=near */ goto done;
human:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    /* @casm order=hi-first */ total_weight = (int32_t)casm_make32(zero, zero);
    good = zero;
  }
  do {
    {
      /* @casm loc=si */ int16_t off = good;
      off <<= 1;
      *(int16_t *)((uint8_t *)best_colony + off) = -1;
      *(int16_t *)((uint8_t *)best_stock + off) = 0;
      /* @casm loc=di */ int16_t volume_off = good;
      volume_off <<= 2;
      /* @casm loc=bx */ struct EuTaxNation *nation = euTax_nation;
      /* @casm loc=ax */ int16_t weight = (int16_t)(/* @casm order=rtl stage=after-push */ crt_signed_long_divide((/* @casm order=rtl stage=after-push */ euTax_labs(*(int32_t *)((uint8_t *)nation + volume_off + 188))), 100L));
      *(int16_t *)((uint8_t *)weights + off) = weight;
    }
    /* @casm form=inc */ ++good;
  } while (good < 16);
  weights[15] >>= 2;
  weights[8] >>= 2;
  weights[14] >>= 1;
  weights[0] >>= 1;
  boycott = euTax_nation->boycott;
  scan_colony = 0;
  /* @casm pad=nop */ goto colony_test;
next_good:
  /* @casm form=inc */ ++good;
good_test:
  if (good >= 16) goto next_colony;
  if ((boycott & (uint16_t)(1U << good)) != 0) goto next_good;
  {
    /* @casm loc=si */ int16_t off = good;
    off <<= 1;
    /* @casm loc=ax */ int16_t prior = *(int16_t *)((uint8_t *)best_stock + off);
    /* @casm loc=bx */ int16_t offset = scan_colony * 101;
    offset += good;
    offset <<= 1;
    if (*(int16_t *)((uint8_t *)euTax_colonies + offset + 152) <= prior) goto next_good;
    prior = *(int16_t *)((uint8_t *)euTax_colonies + offset + 152);
    *(int16_t *)((uint8_t *)best_stock + off) = prior;
    *(int16_t *)((uint8_t *)best_colony + off) = scan_colony;
  }
  /* @casm pad=nop */ goto next_good;
next_colony:
  /* @casm form=inc */ ++scan_colony;
colony_test:
  {
    /* @casm loc=ax */ int16_t c = scan_colony;
    if (/* @casm form=dir-rm */ europe_colony_count_539e <= c) goto total_start;
    /* @casm loc=bx */ int16_t off = c * 202;
    uint8_t owner = europe_nation_index_low_byte;
    if (/* @casm form=dir-rm */ *((uint8_t *)euTax_colonies + off + 24) != owner) goto next_colony;
    off = scan_colony * 202;
    if ((*((uint8_t *)euTax_colonies + off + 26) & 64) == 0) goto next_colony;
  }
  good = 0;
  goto good_test;
total_start:
  good = 0;
total_next:
  if ((boycott & (uint16_t)(1U << good)) != 0) goto total_skip;
  {
    /* @casm loc=si */ int16_t off = good;
    off <<= 1;
    if (*(int16_t *)((uint8_t *)best_stock + off) == 0) goto total_skip;
    total_weight += (int32_t)*(int16_t *)((uint8_t *)weights + off);
  }
total_skip:
  /* @casm form=inc */ ++good;
  if (good < 16) goto total_next;
  roll = (int32_t)random_in_range(1, (int16_t)total_weight);
  selected = -1;
  good = 0;
  /* @casm pad=nop */ goto choose_test;
choose_next:
  /* @casm form=inc */ ++good;
choose_test:
  if (good >= 16) goto report_tax;
  {
    /* @casm loc=si */ int16_t off = good;
    off <<= 1;
    if (*(int16_t *)((uint8_t *)best_stock + off) == 0) goto choose_next;
  }
  {
    /* @casm loc=si */ int16_t off = good;
    off <<= 1;
    total_weight -= (int32_t)*(int16_t *)((uint8_t *)weights + off);
  }
  if (total_weight > 0) goto choose_next;
  selected = good;
report_tax:
  {
    /* @casm loc=ax */ int16_t magnitude;
    if (tax_delta <= 0) goto magnitude_negative;
    magnitude = tax_delta;
    goto magnitude_ready;
magnitude_negative:
    magnitude = tax_delta;
    magnitude = ~magnitude;
    /* @casm form=inc */ ++magnitude;
magnitude_ready:
    (/* @casm order=rtl */ ovl_23_thunk_09AE(0, (int32_t)magnitude));
  }
  (/* @casm order=rtl */ ovl_23_thunk_09AE(1, (int32_t)euTax_nation->rate));
  if (selected < 0) goto plain_notice;
  if (tax_delta < 0) goto plain_notice;
  if ((boycott & (uint16_t)(1U << selected)) == 0) goto offer;
plain_notice:
  if (tax_delta >= 0) goto sound_raise;
  dispatch_music_track(2);
  goto show_notice;
sound_raise:
  decode_sound_flags(62);
show_notice:
  europe_word_1f5c = 8;
  euTax_notice(dialog_key);
  return;
offer:
  {
    /* @casm loc=si */ int16_t off = selected;
    off <<= 1;
    /* @casm loc=ax */ int16_t col = *(int16_t *)((uint8_t *)best_colony + off);
    colony = col;
    col *= 202;
    /* @casm loc=ax */ uint8_t *name = (uint8_t *)euTax_colonies + col;
    (/* @casm order=rtl */ crt_strcpy(text_buffer, name));
    euTax_format(text_buffer);
    (/* @casm order=rtl */ europe_append_format(text_buffer, *(uint16_t *)((uint8_t *)europe_word_table_97c0 + off)));
  }
  (/* @casm order=rtl */ euS_set_text(3, (uint8_t far *)text_buffer));
  europe_word_1f5c = 8;
  {
    /* @casm wide=dx:ax */ struct EuTaxDialog far *opened = euTax_open(/* @casm form=lea */ europe_str_game_087c, dialog_key, /* @casm form=sub-zero */ 0);
    dialog = opened;
#ifdef __CASM__
    /* The DOS far address occupies exactly two words; test the segment word last. */
    /* @casm loc=dx */ uint16_t bits = (uint16_t)((far_uintptr_t)opened >> 16);
    bits |= (uint16_t)(far_uintptr_t)opened;
    /* @casm branch=near flags=reuse */ if (bits == 0) goto done;
#else
    if (opened == 0) goto done;
#endif
  }
  euTax_select_text(europe_str_game_087c, euTax_resource);
  euTax_next_text();
  (/* @casm order=rtl */ euTax_add(dialog, (uint8_t far *)euTax_scratch, 1));
  euTax_next_text();
  euAo_copy_text(euTax_scratch, text_buffer);
  (/* @casm order=rtl */ euTax_add(dialog, (uint8_t far *)text_buffer, 2));
  decode_sound_flags(62);
  choice = euTax_run(dialog);
  euTax_free(dialog);
  init_display_and_redraw();
  /* @casm branch=near */ if (choice != 2) goto done;
  {
    int8_t delta_byte = (int8_t)tax_delta;
    /* @casm loc=bx */ struct EuTaxNation *nation = euTax_nation;
    nation->rate -= delta_byte;
  }
  {
    /* @casm loc=bx */ int16_t off = colony * 101;
    off += selected;
    off <<= 1;
    /* @casm loc=ax */ int16_t count = *(int16_t *)((uint8_t *)euTax_colonies + off + 152);
    if (count > 100) {
      count = 100;
    }
    dumped = count;
    *(int16_t *)((uint8_t *)euTax_colonies + off + 152) -= count;
  }
  {
    /* @casm wide=dx:ax */ int32_t count = (int32_t)dumped;
    /* @casm loc=bx */ int16_t off = colony * 202;
    *(uint32_t *)((uint8_t *)euTax_colonies + off + 192) += (uint32_t)count;
    /* @casm loc=si */ int16_t saved = off;
    (/* @casm order=rtl stage=after-push */ ovl_23_thunk_09AE(0, count));
    (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_97c0[selected]));
    /* @casm loc=si */ uint8_t *name = (uint8_t *)euTax_colonies + saved;
    (/* @casm order=rtl stage=before-push */ euS_set_text(1, (uint8_t far *)name));
  }
  {
    /* @casm loc=bx */ int16_t nation = europe_nation_index;
    nation <<= 1;
    (/* @casm order=rtl */ ovl_23_thunk_0438(2, *(int16_t *)((uint8_t *)europe_word_table_838c + nation)));
  }
  decode_sound_flags(86);
  europe_ovl_23_thunk_0652(0x106a, 1);
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)selected;
    /* @casm loc=ax */ uint16_t mask = 1;
    mask <<= shift;
    /* @casm loc=bx */ struct EuTaxNation *nation = euTax_nation;
    nation->boycott |= mask;
  }
done:
  return;
}

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuCTdDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
  uint8_t reserved_0b[23];
  int16_t columns;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuCTdNation {
  uint8_t reserved_00[42];
  int32_t gold;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (training view: +0x2A gold)." */
extern struct EuCTdNation *euC_td_nation;
#else
#define euC_td_nation (((struct EuCTdNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct EuCTdDialog __far *euC_td_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void euC_td_add_item(struct EuCTdDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void euC_td_set_item_state(struct EuCTdDialog __far *dialog, int16_t id, int16_t state);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euC_td_run_dialog(struct EuCTdDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euC_td_free_dialog(struct EuCTdDialog __far *dialog);
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax */
extern void euC_td_sort(int16_t count, int16_t __far *keys, uint8_t __far *order);
#ifdef __CASM__
/* @casm-mem addr=0x1073 */
extern uint8_t euC_str_train_1073[];
#else
#define euC_str_train_1073 (((uint8_t *)(void *)(g_dos_ds + 0x1073)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA4 note="Profession table, stride 8: +0 name format id, +4 training price." */
extern uint8_t euC_td_profession_bytes[];
#else
#define euC_td_profession_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8EA4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA8 */
extern uint8_t euC_td_price_bytes[];
#else
#define euC_td_price_bytes (((uint8_t *)(void *)(g_dos_ds + 0x8EA8)))
#endif

/* Show the Royal University training dialog (sorted by cost) and train a specialist. */
/* @casm-func addr=0x41CE seg=0x0000 size=725 cc=far-caller save-regs=si locals="int16_t page, int16_t sel_index, int16_t sel_copy, uint8_t text_buffer[80], int16_t choice, uint8_t number_buffer[20], int16_t page_count, uint32_t dialog, int16_t page_size, int16_t prices[28], int16_t profession, uint8_t order[28], int16_t row, int16_t price, int16_t index, int16_t count, int16_t new_unit, uint8_t reserved_d6[2]" label=ovl_04_thunk_1CCA */
void show_europe_transaction_dialog(void) {
  /* @casm init=uninit */ int16_t page;
  /* @casm init=uninit */ int16_t sel_index;
  /* @casm init=uninit */ int16_t sel_copy;
  uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t choice;
  uint8_t number_buffer[20];
  /* @casm init=uninit */ int16_t page_count;
  /* @casm init=uninit */ struct EuCTdDialog __far *dialog;
  /* @casm init=uninit */ int16_t page_size;
  int16_t prices[28];
  /* @casm init=uninit */ int16_t profession;
  uint8_t order[28];
  /* @casm init=uninit */ int16_t row;
  /* @casm init=uninit */ int16_t price;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t count;
  /* @casm init=uninit */ int16_t new_unit;
  uint8_t reserved_d6[2];
  /* @casm loc=si */ int16_t item_id;
  page_count = 1;
  page_size = 20;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuCTdDialog __far *)dos_make_far_ptr(z, z)));
    page = z;
    count = z;
    index = z;
  }
  /* @casm loop=bottom-test */ while (index < 28) {
    {
      /* @casm loc=bx */ int16_t off = index;
      off <<= 3;
      if (*(int16_t *)(euC_td_price_bytes + off) <= 0) goto collect_skip;
      {
        /* @casm loc=ax */ int16_t cost = *(int16_t *)(euC_td_price_bytes + off);
        /* @casm loc=si */ int16_t slot = count;
        slot <<= 1;
        *(int16_t *)((uint8_t *)prices + slot) = cost;
      }
      {
        uint8_t id = (uint8_t)index;
        /* @casm loc=si */ int16_t slot = count;
        order[slot] = id;
      }
      /* @casm form=inc */ ++count;
    }
  collect_skip:
    /* @casm form=inc */ ++index;
  }
  (/* @casm order=rtl */ euC_td_sort(count, (int16_t __far *)prices, (uint8_t __far *)order));
restart:
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = euC_str_train_1073;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct EuCTdDialog __far *dlg = euC_td_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto finish;
  }
have_dialog:
  dialog->flags |= 1;
  dialog->columns = 8;
  row = 0;
  if (page != 0) goto header_more;
  (/* @casm order=rtl */ euC_td_add_item(dialog, (/* @casm form=shared-call */ find_nth_string_in_buf(europe_word_2dc0)), 1));
  goto rows;
header_more:
  (/* @casm order=rtl */ euC_td_add_item(dialog, (/* @casm form=shared-call */ find_nth_string_in_buf(europe_word_93aa)), 0x62));
rows:
  index = 0;
  /* @casm branch=near pad=nop */ goto row_test;
row_next:
  {
    /* @casm loc=si */ int16_t slot = index;
    /* @casm form=sub-zero */ int16_t prof = order[slot];
    profession = prof;
  }
  /* @casm branch=near */ if (page * page_size > row) goto row_skip;
  /* @casm branch=near */ if ((/* @casm form=inc */ (page + 1)) * page_size <= row) goto row_skip;
  text_buffer[0] = 0;
  {
    /* @casm loc=bx */ int16_t off = profession;
    off <<= 3;
    item_id = off;
    (/* @casm order=rtl stage=after-push */ europe_append_format(text_buffer, *(int16_t *)(euC_td_profession_bytes + off)));
  }
  ovl_dispatch_50(text_buffer);
  crt_strcat(text_buffer, &europe_byte_107f);
  europe_append_format(text_buffer, europe_word_2dd4);
  ovl_dispatch_50(text_buffer);
  {
    /* @casm loc=cx */ int16_t cost;
    (/* @casm order=rtl */ itoa((price = cost = *(int16_t *)(euC_td_price_bytes + item_id)), number_buffer, 10));
  }
  crt_strcat(text_buffer, number_buffer);
  europe_append_format(text_buffer, europe_word_2dd6);
  {
    /* @casm loc=cx */ uint8_t *row_text;
    /* @casm loc=ax */ int16_t id = profession;
    /* @casm form=inc */ ++id;
    /* @casm form=inc */ ++id;
    item_id = id;
    (/* @casm order=rtl stage=after-push */ euC_td_add_item(dialog, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), id));
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)price;
    if (euC_td_nation->gold >= cost) goto row_skip;
  }
  euC_td_set_item_state(dialog, item_id, 1);
row_skip:
  /* @casm form=inc */ ++row;
  /* @casm form=inc */ ++index;
row_test:
  {
    /* @casm loc=ax */ int16_t n = count;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ index < n) goto row_next;
  }
  {
    /* @casm loc=ax */ int16_t last = page_count;
    /* @casm form=dec */ --last;
    if (last <= page) goto run;
  }
  (/* @casm order=rtl */ euC_td_add_item(dialog, find_nth_string_in_buf(europe_word_93aa), 0x63));
run:
  europe_word_1f66 = 1;
  choice = euC_td_run_dialog(dialog);
  euC_td_free_dialog(dialog);
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuCTdDialog __far *)dos_make_far_ptr(z, z)));
    /* @casm branch=near */ if (choice < 2) goto finish;
    if (choice == 0x62) {
      /* @casm form=dec */ --page;
    }
    if (choice == 0x63) {
      /* @casm form=inc */ ++page;
    }
    if (/* @casm form=dir-rm */ europe_word_1f68 == z) goto buy;
  }
  if (choice == 0x62) goto buy;
  if (choice == 0x63) goto buy;
  {
    /* @casm loc=ax */ int16_t prof = choice;
    /* @casm form=dec */ --prof;
    /* @casm form=dec */ --prof;
    ovl_22_thunk_18DE__far_191F_08DE(prof);
  }
  europe_call_ovl_04_thunk_1DFE_63e0();
  /* @casm branch=near pad=nop */ goto restart;
buy:
  if (choice < 0x62) goto purchase;
  /* @casm branch=near */ goto restart;
purchase:
  {
    /* @casm loc=bx */ int16_t off = choice;
    /* @casm form=dec */ --off;
    /* @casm form=dec */ --off;
    sel_index = off;
    off <<= 3;
    {
      /* @casm loc=ax */ int16_t cost = *(int16_t *)(euC_td_price_bytes + off);
      price = cost;
      cost = sel_index;
      sel_copy = cost;
      cost = europe_call_ovl_04_thunk_1B26_62e1(cost);
      new_unit = cost;
      if (/* @casm form=or */ cost < 0) goto finish;
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)price;
    euC_td_nation->gold -= cost;
  }
  europe_call_ovl_04_thunk_1BEA_6322();
  europe_call_ovl_04_thunk_1B18_62dc();
finish:
  if (/* @casm form=or */ dialog != 0) {
    euC_td_free_dialog(dialog);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuDNationTax {
  uint8_t flags;
  int8_t tax_rate;
  uint8_t reserved_02[3];
  uint8_t tax_raise_count;
  uint8_t reserved_06[36];
  int32_t gold;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (tax view: +5 raise counter, +0x2A gold)." */
extern struct EuDNationTax *euD_nation_tax;
#else
#define euD_nation_tax (((struct EuDNationTax *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif

/* Request royal treasury funds from the King in exchange for a tax rate increase. */
/* @casm-func addr=0x44A4 seg=0x0000 size=235 cc=far-caller locals="int16_t is_human, uint8_t reserved_04[2], int16_t amount, int16_t discount" label=ovl_04_thunk_1BCE */
void handle_king_tax(void) {
  int16_t is_human;
  uint8_t reserved_04[2];
  int16_t amount;
  int16_t discount;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto not_human;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto not_human;
  is_human = 1;
  goto check_rate;
not_human:
  is_human = 0;
check_rate:
  {
    /* @casm loc=bx */ struct EuDNationTax *nation = euD_nation_tax;
    if (nation->tax_rate < 60) goto compute;
  }
  /* @casm branch=near */ if (is_human == 0) goto done;
  {
    /* @casm loc=bx form=lea */ uint8_t *resource = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = europe_str_kingno_1084;
    /* @casm loc=dx form=sub-zero */ int16_t variant = 0;
    europe_show_king_message(resource, key, variant);
  }
  /* @casm pad=nop */ return;
compute:
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto no_discount;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto no_discount;
  {
    /* @casm form=sub-zero */ uint16_t level = difficulty;
    discount = level;
  }
  /* @casm pad=nop */ goto have_discount;
no_discount:
  discount = 0;
have_discount:
  {
    /* @casm loc=bx */ struct EuDNationTax *nation = euD_nation_tax;
    /* @casm loc=ax */ int16_t value = nation->tax_raise_count;
    /* @casm form=inc */ ++value;
    value >>= 1;
    value -= 6;
    value = -value;
    value -= discount;
    if (value < 1) {
      value = 1;
    }
    value = value * 100;
    amount = value;
    europe_dword_9cb0 = (int32_t)value;
  }
  if (is_human == 0) goto pay;
  {
    /* @casm loc=bx form=lea */ uint8_t *resource = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = europe_str_kingfund_108b;
    /* @casm loc=dx form=sub-zero */ int16_t variant = 0;
    /* @casm loc=ax */ int16_t answer = europe_show_king_message(resource, key, variant);
    /* @casm form=dec */ --answer;
    if (answer != 0) goto done;
  }
pay:
  {
    /* @casm wide=dx:ax */ int32_t delta = (int32_t)amount;
    /* @casm loc=bx */ struct EuDNationTax *nation = euD_nation_tax;
    nation->gold += delta;
    {
      /* @casm form=sub-zero */ uint16_t count = nation->tax_raise_count;
      /* @casm loc=cl */ uint8_t half = difficulty;
      half >>= 1;
      {
        /* @casm loc=cx form=sub-zero */ uint16_t half_word = half;
        count += half_word;
      }
      count += 5;
      europe_call_ovl_04_thunk_1AE0_62cd(0x1094, count);
    }
  }
  {
    /* @casm loc=bx */ struct EuDNationTax *nation = euD_nation_tax;
    /* @casm form=inc */ ++nation->tax_raise_count;
  }
  if (is_human == 0) goto done;
  europe_call_ovl_04_thunk_1B18_62dc();
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Petition the King for tax relief (may lower tax, do nothing, or provoke a tax hike). */
/* @casm-func addr=0x4590 seg=0x0000 size=158 cc=far-caller locals="uint8_t reserved_04[4], int16_t base_raise, int16_t raise_cap" label=ovl_04_thunk_1C92 */
void handle_king_tax_change(void) {
  uint8_t reserved_04[4];
  int16_t base_raise;
  int16_t raise_cap;
  /* @casm loc=bx */ struct EuDNationTax *nation = euD_nation_tax;
  if (nation->tax_rate <= 1) goto raise;
  {
    /* @casm loc=ax */ int16_t value = difficulty & 0xfe;
    value <<= 1;
    value += 4;
    base_raise = value;
  }
  {
    /* @casm loc=ax */ int16_t years = (int16_t)turn;
    /* @casm loc=cx */ int16_t divisor = 400;
    years = years / divisor;
    /* @casm loc=cx */ int16_t era = years;
    /* @casm form=inc */ ++era;
    /* @casm loc=ax */ int16_t cap = base_raise;
    cap = cap * era;
    raise_cap = cap;
    if ((int8_t)((uint8_t)cap + 5) >= nation->tax_rate) goto raise;
  }
  {
    int8_t cap_byte = (int8_t)raise_cap;
    if (nation->tax_rate <= cap_byte) goto nothing;
  }
  {
    /* @casm form=sub-zero */ uint16_t level = difficulty;
    /* @casm form=inc */ ++level;
    /* @casm loc=ax */ int16_t roll = random_in_range(1, level);
    /* @casm form=dec */ --roll;
    if (roll == 0) goto lower;
  }
nothing:
  {
    /* @casm loc=bx form=lea */ uint8_t *resource = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = europe_str_kingnothing_109c;
    /* @casm loc=dx form=sub-zero */ int16_t variant = 0;
    europe_show_king_message(resource, key, variant);
  }
  return;
lower:
  (/* @casm form=shared-call-reset-sp order=rtl */ euK_show_tax_event(europe_str_kinglower_10a8, -random_in_range(1, -((uint8_t)difficulty - 5))));
  /* @casm pad=nop */ return;
raise:
  (/* @casm form=shared-call-reset-sp order=rtl */ euK_show_tax_event(europe_str_kingraise_10b2, random_in_range(1, (uint8_t)difficulty) << 1));
}

/* Greet the player at the Royal Palace with the King's title and nation name. */
/* @casm-func addr=0x462E seg=0x0000 size=58 cc=far-caller no-prologue label=ovl_04_thunk_1D64 */
void europe_routine_462e(void) {
  /* @casm loc=bl */ uint8_t diff = difficulty;
  /* @casm loc=bx form=sub-zero */ int16_t index = diff;
  (/* @casm order=rtl */ turn_overlay_set_nation_palette(0, europe_difficulty_palette_ids[index]));
  {
    /* @casm loc=ax */ int16_t address = europe_nation_index * 52;
    address += 0x540e;
    draw_display_viewport_inner_18606(1, (uint8_t far *)casm_ds_u8_ptr((uint16_t)(address)));
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *resource = (uint8_t *)&europe_word_087c;
    /* @casm form=lea */ uint8_t *key = (uint8_t *)&europe_word_10bc;
    /* @casm loc=dx form=sub-zero */ int16_t variant = 0;
    europe_show_king_message(resource, key, variant);
  }
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x10C9 */
extern uint8_t euKing_visited_key[];
#else
#define euKing_visited_key (((uint8_t *)(void *)(g_dos_ds + 0x10C9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10D4 */
extern uint8_t euKing_menu_key[];
#else
#define euKing_menu_key (((uint8_t *)(void *)(g_dos_ds + 0x10D4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10DD */
extern uint8_t euKing_option_one_key[];
#else
#define euKing_option_one_key (((uint8_t *)(void *)(g_dos_ds + 0x10DD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10E7 */
extern uint8_t euKing_option_five_key[];
#else
#define euKing_option_five_key (((uint8_t *)(void *)(g_dos_ds + 0x10E7)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x63A9 seg=0x0000 cc=far-caller */
extern void euKing_menu_entry(void);
#else
#define euKing_menu_entry europe_routine_462e
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6318 seg=0x0000 cc=far-caller */
extern void euKing_menu_option_three(void);
#else
#define euKing_menu_option_three handle_king_tax
#endif
#ifdef __CASM__
/* @casm-stub addr=0x635E seg=0x0000 cc=far-caller */
extern void euKing_menu_option_four(void);
#else
#define euKing_menu_option_four handle_king_tax_change
#endif

/* Handle a royal audience at the palace. */
/* @casm-func addr=0x4668 seg=0x0000 size=108 cc=far-caller no-prologue */
void show_king_visit_menu(void) {
  /* @casm loc=bx */ uint8_t *nation = (uint8_t*)europe_nation_record;
  /* @casm loc=bx */ uint8_t *resource;
  /* @casm loc=ax */ uint8_t *key;
  if ((*nation & 32) == 0) goto first;
  /* @casm form=lea */ resource = europe_str_game_087c;
  /* @casm form=lea */ key = euKing_visited_key;
show_return:
  {
    /* @casm loc=dx form=sub-zero */ int16_t variant=0;
    europe_show_king_message(resource,key,variant);
  }
  /* @casm pad=nop */ return;
first:
  *nation |= 32;
  (euKing_menu_entry());
  /* @casm form=lea */ resource = europe_str_game_087c;
  /* @casm form=lea */ key = euKing_menu_key;
  {
    /* @casm loc=dx form=sub-zero */ int16_t variant=0;
    /* @casm loc=ax */ int16_t answer=europe_show_king_message(resource,key,variant);
    if (/* @casm form=or */ answer == 0) goto done;
    goto dispatch;
option_one:
    /* @casm form=lea */ resource = europe_str_game_087c;
    /* @casm form=lea */ key = euKing_option_one_key;
    goto show_return;
option_two:
    (europe_call_ovl_04_thunk_1CCA_6372());
    /* @casm pad=nop */ return;
option_three:
    (euKing_menu_option_three());
    /* @casm pad=nop */ return;
option_four:
    (euKing_menu_option_four());
    /* @casm pad=nop */ return;
option_five:
    /* @casm form=lea */ resource = europe_str_game_087c;
    /* @casm form=lea */ key = euKing_option_five_key;
    goto show_return;
dispatch:
    if ((/* @casm form=dec */ --answer) == 0) goto option_one;
    if ((/* @casm form=dec */ --answer) == 0) goto option_two;
    if ((/* @casm form=dec */ --answer) == 0) goto option_three;
    if ((/* @casm form=dec */ --answer) == 0) goto option_four;
    if ((/* @casm form=dec */ --answer) == 0) goto option_five;
  }
done:
  return;
}

/* Roll a new immigrant profession for the Europe docks (respecting William Brewster & LFSR pool). */
/* @casm-func addr=0x46D4 seg=0x0000 size=432 cc=far-caller save-regs=si locals="int16_t attempts, int16_t has_nonspecialist, int16_t pool_index, int16_t difficulty_weight, int16_t profession" label=ovl_04_thunk_1AFC */
uint8_t europe_routine_46d4(int16_t force_specialist) {
  /* @casm init=uninit */ int16_t attempts;
  /* @casm init=uninit */ int16_t has_nonspecialist;
  /* @casm init=uninit */ int16_t pool_index;
  /* @casm init=uninit */ int16_t difficulty_weight;
  /* @casm init=uninit */ int16_t profession;
  int16_t ax_val;
  /* @casm loc=bx */ uint8_t *nation;
  /* @casm loc=si */ int16_t si_value;

  attempts = 0;
  /* @casm branch=near */ if (force_specialist != 0) goto begin_pool_check;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto default_recruit_difficulty;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto default_recruit_difficulty;
  ax_val = (uint8_t)difficulty;
  difficulty_weight = ax_val;
  goto roll_first_recruit_type;
default_recruit_difficulty:
  difficulty_weight = 1;
roll_first_recruit_type:
  ax_val = random_in_range(1, 15);
  /* @casm form=inc */ ++difficulty_weight;
  {
    /* @casm loc=cx */ int16_t lim = difficulty_weight;
    /* @casm form=inc */ ++lim;
    /* @casm form=inc */ ++lim;
    lim >>= 1;
    if (lim < ax_val) goto roll_second_recruit_type;
  }
  ax_val = get_nation_bit_flag(europe_nation_index, 20);
  ax_val = -(int16_t)((uint16_t)ax_val < 1) & (int16_t)0xfffe;
return_special_recruit:
  ax_val += 0x1c;
  profession = ax_val;
  return (uint8_t)profession;
roll_second_recruit_type:
  ax_val = random_in_range(1, 10);
  {
    /* @casm loc=cx */ int16_t lim = difficulty_weight;
    /* @casm form=inc */ ++lim;
    /* @casm form=inc */ ++lim;
    lim >>= 1;
    if (lim < ax_val) goto roll_third_recruit_type;
  }
  ax_val = get_nation_bit_flag(europe_nation_index, 20);
  ax_val = -(int16_t)((uint16_t)ax_val < 1) & (int16_t)0xfffd;
  goto return_special_recruit;
roll_third_recruit_type:
  ax_val = random_in_range(1, 8);
  {
    /* @casm loc=cx */ int16_t lim = difficulty_weight;
    /* @casm form=inc */ ++lim;
    /* @casm form=inc */ ++lim;
    lim >>= 1;
    if (lim >= ax_val) goto return_default_recruit;
    /* @casm branch=near */ goto begin_pool_check;
  }
return_default_recruit:
  profession = PROF_FREE_COLONIST_ALT;
  /* @casm pad=nop */ return (uint8_t)profession;
check_recruit_pool:
  nation = (uint8_t *)europe_nation_record;
  si_value = pool_index;
  ax_val = (uint8_t)nation[(uint16_t)si_value + 2];
  ax_val = unit_type_check_c(ax_val);
  if (/* @casm form=or */ ax_val == 0) {
    has_nonspecialist = 1;
  }
  /* @casm form=inc */ ++pool_index;
check_pool_index:
  if (pool_index < 3) goto check_recruit_pool;
  if (has_nonspecialist == 0) goto return_default_recruit;
roll_profession:
  nation = (uint8_t *)europe_nation_record;
  ax_val = (uint8_t)nation[68];
  profession = ax_val;
#ifdef __CASM__
  ax_val = /* @casm order=rtl */ ovl_04_thunk_1EDA__far_191F_0EDA((int16_t)(uintptr_t)&profession, 20);
#else
  {
    uint16_t profession_u16 = (uint16_t)profession;
    ax_val = shift_word_with_feedback(&profession_u16, 20);
  }
#endif
  nation = (uint8_t *)europe_nation_record;
  nation[68] = (uint8_t)ax_val;
  nation = (uint8_t *)europe_nation_record;
  {
    uint8_t sum = nation[68];
    sum += nation[69];
    ax_val = ((uint16_t)sum & 0x1f);
  }
  profession = ax_val;
  if (/* @casm form=or */ ax_val < 0) goto roll_profession;
  if (ax_val >= 0x19) goto roll_profession;
  if (ax_val == 0x12) {
    profession = 13;
  }
  if (profession == PROF_FREE_COLONIST) {
    profession = 22;
  }
  if (profession == 1) {
    profession = 8;
  }
  if (profession == 2) {
    profession = 5;
  }
  if (profession == 3) {
    profession = 0;
  }
  if (profession == 4) {
    profession = 6;
  }
  if (profession == 23) {
    profession = 13;
  }
  /* @casm form=inc */ ++attempts;
  if (attempts > 100) goto done;
  pool_index = 0;
  /* @casm pad=nop */ goto check_duplicate_recruit;
next_duplicate_check:
  /* @casm form=inc */ ++pool_index;
check_duplicate_recruit:
  if (pool_index >= 3) goto done;
  si_value = pool_index;
  ax_val = (uint8_t)nation[(uint16_t)si_value + 2];
  if (ax_val != profession) goto next_duplicate_check;
begin_pool_check:
  /* @casm form=sub-zero */ ax_val = 0;
  has_nonspecialist = ax_val;
  pool_index = ax_val;
  /* @casm branch=near pad=nop */ goto check_pool_index;
done:
  return (uint8_t)profession;
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuXRecruitNation {
  uint8_t reserved_00[2];
  uint8_t recruit[3];
  uint8_t reserved_05;
  uint8_t recruit_count;
  uint8_t reserved_07[35];
  int32_t gold;
  int16_t crosses;
  int16_t cross_threshold;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (recruit view: +2 recruit pool, +6 recruit count, +0x2A gold, +0x2E crosses, +0x30 cross threshold)." */
extern struct EuXRecruitNation *euX_nation;
#else
#define euX_nation (((struct EuXRecruitNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1109 */
extern uint8_t euX_str_recruit_1109[];
#else
#define euX_str_recruit_1109 (((uint8_t *)(void *)(g_dos_ds + 0x1109)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10FB */
extern uint8_t euX_str_recruitchoose_10fb[];
#else
#define euX_str_recruitchoose_10fb (((uint8_t *)(void *)(g_dos_ds + 0x10FB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x10F1 */
extern uint8_t euX_str_lostcity_10f1[];
#else
#define euX_str_lostcity_10f1 (((uint8_t *)(void *)(g_dos_ds + 0x10F1)))
#endif

/* Show the Europe recruitment dialog (rush-recruit, Fountain of Youth, or Brewster cross choice). */
/* @casm-func addr=0x4884 seg=0x0000 size=715 cc=far-caller save-regs=di,si locals="int16_t min_price, int16_t pool_slot, uint8_t text_buffer[80], int16_t choice, uint32_t dialog, int16_t cost, int16_t index, int16_t profession, int16_t new_unit" label=ovl_04_thunk_1D2C */
void show_europe_trade_confirmation(int16_t lost_city, int16_t fountain) {
  /* @casm init=uninit */ int16_t min_price;
  /* @casm init=uninit */ int16_t pool_slot;
  uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ struct EuCTdDialog __far *dialog;
  /* @casm init=uninit */ int16_t cost;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t profession;
  /* @casm init=uninit */ int16_t new_unit;
  /* @casm loc=si */ int16_t price;
  /* @casm loc=bx */ uint8_t *section;
  /* @casm loc=ax */ uint8_t *key;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuCTdDialog __far *)dos_make_far_ptr(z, z)));
  }
  {
    /* @casm loc=bx */ struct EuXRecruitNation *nation = euX_nation;
    /* @casm loc=ax */ int16_t base = nation->recruit_count;
    {
      /* @casm loc=cx form=sub-zero */ uint16_t level = difficulty;
      base += level;
    }
    base += 7;
    base = base * 20;
    {
      /* @casm loc=cx */ int16_t divisor = 5;
      price = base;
      base = base / divisor;
    }
    if (base < 100) {
      base = 100;
     }
    min_price = base;
    {
      /* @casm wide=di:cx */ int32_t span;
      {
        /* @casm wide=dx:ax */ int32_t threshold = (int32_t)nation->cross_threshold;
        /* @casm loc=cx */ uint16_t lo = 0xffff;
        /* @casm loc=di */ uint16_t hi = lo;
        span = (int32_t)(((uint32_t)hi << 16) | lo);
        span -= threshold;
      }
      (price += (int16_t)(/* @casm order=rtl */ crt_signed_long_divide((int32_t)(price - min_price) * (int32_t)nation->crosses, span)));
    }
  }
  cost = price;
  {
    int16_t floor = price;
    if (floor < 10) {
      floor = 10;
     }
    cost = floor;
  }
  if (lost_city != 0) goto free_unit;
  if (fountain == 0) goto store_cost;
free_unit:
  cost = 0;
store_cost:
  europe_dword_9cb0 = (int32_t)cost;
restart:
  if (lost_city == 0) goto not_lost_city;
  europe_word_1f5e = 3;
  /* @casm form=lea */ section = europe_str_game_087c;
  /* @casm form=lea */ key = euX_str_lostcity_10f1;
  goto open;
not_lost_city:
  if (fountain == 0) goto plain_recruit;
  europe_word_1f5e = 4;
  {
    /* @casm loc=bx */ int16_t s = europe_nation_index;
    s <<= 1;
    (/* @casm order=rtl */ ovl_23_thunk_0438(0, *(int16_t *)((uint8_t *)europe_word_table_838c + s)));
  }
  /* @casm form=lea */ section = europe_str_game_087c;
  /* @casm form=lea */ key = euX_str_recruitchoose_10fb;
  goto open;
plain_recruit:
  europe_word_1f5e = 2;
  /* @casm form=lea */ section = europe_str_game_087c;
  /* @casm form=lea */ key = euX_str_recruit_1109;
open:
  {
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct EuCTdDialog __far *dlg = euC_td_open_dialog(section, key, zero);
    dialog = dlg;
    #ifdef __CASM__
    if (((uint16_t)((far_uintptr_t)dlg >> 16) | (uint16_t)(far_uintptr_t)dialog) != 0) goto have_dialog;
#else
    if (dlg != 0) goto have_dialog;
#endif
    /* @casm branch=near */ goto finish;
  }
have_dialog:
  if (lost_city != 0) goto set_columns;
  if (fountain != 0) goto set_columns;
  dialog->flags |= 1;
set_columns:
  dialog->columns = 8;
  if (lost_city != 0) goto list_pool;
  if (fountain != 0) goto list_pool;
  text_buffer[0] = 0;
  ovl_dispatch_5E(text_buffer);
  europe_append_format(text_buffer, europe_word_2dc0);
  ovl_dispatch_60(text_buffer);
  (/* @casm order=rtl */ euC_td_add_item(dialog, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), casm_ptr_to_ds16(text_buffer)), 0));
list_pool:
  index = 0;
pool_next:
  {
    /* @casm loc=bx */ struct EuXRecruitNation *nation = euX_nation;
    /* @casm loc=si */ int16_t slot = index;
    /* @casm form=sub-zero */ uint16_t kind = nation->recruit[slot];
    profession = kind;
    if (kind != 28) goto have_kind;
  }
  profession = PROF_FREE_COLONIST;
have_kind:
  text_buffer[0] = 0;
  {
    /* @casm loc=bx */ int16_t off = profession;
    off <<= 3;
    (/* @casm order=rtl */ europe_append_format(text_buffer, *(int16_t *)(euC_td_profession_bytes + off)));
  }
  {
    /* @casm loc=cx */ uint8_t *row_text;
    /* @casm loc=ax */ int16_t id = index;
    /* @casm form=inc */ ++id;
    price = id;
    (/* @casm order=rtl stage=after-push */ euC_td_add_item(dialog, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), id));
  }
  {
    /* @casm wide=dx:ax */ int32_t cost32 = (int32_t)cost;
    if (euX_nation->gold >= cost32) goto pool_skip;
  }
  euC_td_set_item_state(dialog, price, 1);
pool_skip:
  /* @casm form=inc */ ++index;
  if (index < 3) goto pool_next;
  europe_word_1f68 = 0;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto auto_pick;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto auto_pick;
  europe_word_1f66 = 1;
  {
    /* @casm loc=ax */ int16_t picked = euC_td_run_dialog(dialog);
    /* @casm form=dec */ --picked;
    choice = picked;
  }
  /* @casm pad=nop */ goto have_choice;
auto_pick:
  choice = 1;
have_choice:
  /* @casm branch=near */ if (choice < 0) goto finish;
  {
    /* @casm loc=bx */ struct EuXRecruitNation *nation;
    {
      /* @casm loc=ax */ uint16_t kind;
      price = choice;
      pool_slot = price;
      nation = euX_nation;
      kind = nation->recruit[price];
      profession = kind;
      if (europe_word_1f68 == 0) goto purchase;
      if (kind != 28) goto describe;
    }
    profession = PROF_FREE_COLONIST;
describe:
    ovl_22_thunk_18DE__far_191F_08DE(profession);
    europe_call_ovl_04_thunk_1DFE_63e0();
    /* @casm branch=near pad=nop */ goto restart;
purchase:
    if (lost_city != 0) goto buy;
    nation->crosses = 0;
  }
buy:
  {
    /* @casm loc=ax */ int16_t unit = europe_call_ovl_04_thunk_1B26_62e1(profession);
    new_unit = unit;
    if (/* @casm form=or */ unit < 0) goto finish;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost32 = (int32_t)cost;
    euX_nation->gold -= cost32;
  }
  {
    uint8_t refill = (uint8_t)europe_call_ovl_04_thunk_1AFC_62d2(0);
    /* @casm loc=bx */ struct EuXRecruitNation *nation = euX_nation;
    price = pool_slot;
    nation->recruit[price] = refill;
  }
  if (lost_city != 0) goto finish;
  if (fountain != 0) goto finish;
  {
    /* @casm loc=bx */ struct EuXRecruitNation *nation = euX_nation;
    /* @casm form=sub-zero */ uint16_t count = nation->recruit_count;
    /* @casm form=inc */ ++count;
    if ((int16_t)count > 180) {
      count = 180;
     }
    nation->recruit_count = (uint8_t)count;
  }
  europe_call_ovl_04_thunk_1BEA_6322();
  europe_call_ovl_04_thunk_1B18_62dc();
finish:
  europe_word_1f5e = -1;
  if (/* @casm form=or */ dialog != 0) {
    euC_td_free_dialog(dialog);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuCDialogHeader {
  uint8_t reserved_00[10];
  uint8_t flags;
  uint8_t reserved_0b[23];
  int16_t columns;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct EuCDialogHeader __far *euC_cp_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void euC_cp_add_item(struct EuCDialogHeader __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void euC_cp_set_item_state(struct EuCDialogHeader __far *dialog, int16_t id, int16_t state);
/* @casm-stub addr=0x181F:0x095C cc=far-caller */
extern int16_t euC_cp_create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y);
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuCNationBuy {
  uint8_t reserved_00[30];
  uint16_t artillery_purchased;
  uint8_t reserved_20[10];
  int32_t gold;
  uint8_t reserved_2e[4];
  uint8_t sea_entry_x;
  uint8_t sea_entry_y;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (purchase view: +0x1E artillery count, +0x2A gold, +0x32/+0x33 sea entry)." */
extern struct EuCNationBuy *euC_nation_buy;
#else
#define euC_nation_buy (((struct EuCNationBuy *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x978D */
extern uint8_t euC_purchase_type_bytes[];
#else
#define euC_purchase_type_bytes (((uint8_t *)(void *)(g_dos_ds + 0x978D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9790 */
extern uint8_t euC_purchase_price_bytes[];
#else
#define euC_purchase_price_bytes (((uint8_t *)(void *)(g_dos_ds + 0x9790)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314D */
extern uint8_t euC_unit_goto_x[];
#else
#define euC_unit_goto_x (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x9)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x314E */
extern uint8_t euC_unit_goto_y[];
#else
#define euC_unit_goto_y (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0xA)))
#endif
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t euC_cp_run_dialog(struct EuCDialogHeader __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void euC_cp_free_dialog(struct EuCDialogHeader __far *dialog);
#ifdef __CASM__
/* @casm-mem addr=0x1111 */
extern uint8_t euC_str_purchase_1111[];
#else
#define euC_str_purchase_1111 (((uint8_t *)(void *)(g_dos_ds + 0x1111)))
#endif

/* Show the Europe ship & artillery purchase dialog and create the purchased unit. */
/* @casm-func addr=0x4B50 seg=0x0000 size=676 cc=far-caller save-regs=si locals="int16_t choice_index, uint8_t text_buffer[80], int16_t choice, uint8_t number_buffer[20], uint32_t dialog, int16_t new_unit, int16_t price, int16_t index, int16_t unit_type" label=ovl_04_thunk_1BB2 */
void confirm_europe_purchase(void) {
  /* @casm init=uninit */ int16_t choice_index;
  uint8_t text_buffer[80];
  /* @casm init=uninit */ int16_t choice;
  uint8_t number_buffer[20];
  /* @casm init=uninit */ struct EuCDialogHeader __far *dialog;
  /* @casm init=uninit */ int16_t new_unit;
  /* @casm init=uninit */ int16_t price;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t unit_type;
  /* @casm loc=si */ int16_t item_id;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuCDialogHeader __far *)dos_make_far_ptr(z, z)));
  }
restart:
  europe_word_1f5e = 2;
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = europe_str_game_087c;
    /* @casm form=lea */ uint8_t *key = euC_str_purchase_1111;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct EuCDialogHeader __far *dlg = euC_cp_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto finish;
  }
have_dialog:
  dialog->flags |= 1;
  dialog->columns = 8;
  (/* @casm order=rtl */ euC_cp_add_item(dialog, find_nth_string_in_buf(europe_word_2dc0), 1));
  index = 0;
row_loop:
  {
    /* @casm loc=bx */ int16_t row = index;
    /* @casm loc=ax */ int16_t type = row;
    row <<= 1;
    row += type;
    row <<= 1;
    type = euC_purchase_type_bytes[row];
    unit_type = type;
    {
      /* @casm loc=cx */ int16_t cost = *(int16_t *)(euC_purchase_price_bytes + row);
      price = cost;
      if (type != 11) goto named;
      {
        int16_t surcharge = euC_nation_buy->artillery_purchased * 100;
        cost += surcharge;
        price = cost;
      }
    }
  }
named:
  (/* @casm order=rtl */ crt_far_strcpy((uint8_t __far *)text_buffer, find_nth_string_in_buf((/* @casm form=shift-add */ europe_unit_type_entry[unit_type].name_id))));
  ovl_dispatch_50(text_buffer);
  crt_strcat(text_buffer, &europe_byte_111a);
  europe_append_format(text_buffer, europe_word_2dd4);
  ovl_dispatch_50(text_buffer);
  itoa(price, number_buffer, 10);
  crt_strcat(text_buffer, number_buffer);
  europe_append_format(text_buffer, europe_word_2dd6);
  {
    /* @casm loc=cx */ uint8_t *row_text;
    /* @casm loc=ax */ int16_t id = index;
    /* @casm form=inc */ ++id;
    /* @casm form=inc */ ++id;
    item_id = id;
    (/* @casm order=rtl stage=after-push */ euC_cp_add_item(dialog, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(row_text = text_buffer)), id));
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)price;
    if (euC_nation_buy->gold >= cost) goto next_row;
  }
  euC_cp_set_item_state(dialog, item_id, 1);
next_row:
  /* @casm form=inc */ ++index;
  /* @casm branch=near */ if (index < 6) goto row_loop;
  europe_word_1f66 = 1;
  choice = euC_cp_run_dialog(dialog);
  euC_cp_free_dialog(dialog);
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct EuCDialogHeader __far *)dos_make_far_ptr(z, z)));
  }
  /* @casm branch=near */ if (choice < 2) goto finish;
  {
    /* @casm loc=bx */ int16_t sel = choice;
    /* @casm form=dec */ --sel;
    /* @casm form=dec */ --sel;
    choice_index = sel;
    {
      /* @casm loc=ax */ int16_t type = sel;
      sel <<= 1;
      sel += type;
      sel <<= 1;
      type = *(int16_t *)(euC_purchase_price_bytes + sel);
      price = type;
      type = euC_purchase_type_bytes[sel];
      unit_type = type;
      if (europe_word_1f68 == 0) goto buy;
      ovl_22_thunk_1942__far_191F_0942(type);
      europe_call_ovl_04_thunk_1DFE_63e0();
      /* @casm branch=near */ goto restart;
buy:
      if (type != 11) goto draw;
      {
        /* @casm loc=bx */ struct EuCNationBuy *nation = euC_nation_buy;
        int16_t surcharge = nation->artillery_purchased * 100;
        price += surcharge;
        /* @casm form=inc */ ++nation->artillery_purchased;
      }
    }
  }
draw:
  (/* @casm order=rtl */ draw_related_18628(0, (/* @casm form=shift-add */ europe_unit_type_entry[unit_type].name_id)));
  ovl_23_thunk_09AE(0, (int32_t)price);
  {
    /* @casm loc=ax */ int16_t answer = europe_ovl_23_thunk_0652(0x111f, 2);
    /* @casm form=dec */ --answer;
    if (answer != 0) goto finish;
  }
  {
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)price;
    euC_nation_buy->gold -= cost;
  }
  {
    /* @casm loc=ax */ int16_t pos = europe_nation_index;
    pos -= 20;
    pos = euC_cp_create_unit(unit_type, europe_nation_index, pos, pos);
    new_unit = pos;
    if (/* @casm form=or */ pos < 0) goto finish;
    {
      /* @casm loc=bx */ int16_t rec = pos * UNIT_STRIDE;
      if (europe_unit_type_bytes[rec] < UNIT_TYPE_SHIP_MIN) goto is_ship;
      if (europe_unit_type_bytes[rec] > 18) goto is_ship;
      europe_unit_flag_bytes[rec] = 0;
      goto set_dest;
    }
is_ship:
    Unit[pos].order = 1;
  }
set_dest:
  {
    /* @casm loc=bx */ struct EuCNationBuy *nation = euC_nation_buy;
    uint8_t coord = nation->sea_entry_x;
    /* @casm loc=si */ int16_t rec = new_unit * UNIT_STRIDE;
    euC_unit_goto_x[rec] = coord;
    coord = nation->sea_entry_y;
    euC_unit_goto_y[rec] = coord;
  }
  europe_call_ovl_04_thunk_1DD4_63d1();
finish:
  europe_word_1f5e = -1;
  if (/* @casm form=or */ dialog != 0) {
    euC_cp_free_dialog(dialog);
  }
  return;
}

/* Handle mouse clicks on the 3-button Europe command column (Recruit / Purchase / Train). */
/* @casm-func addr=0x4DF4 seg=0x0000 size=131 cc=far-caller no-prologue label=ovl_04_thunk_1D48 */
void europe_routine_4df4(void) {
  /* @casm loc=ax */ int16_t row = /* @casm order=rtl */ clamp_value(((mouse_y - 89)), 0, 32);
  {
    /* @casm loc=cx */ int16_t height = 11;
    row = row / height;
  }
  if (mouse_any_event == 0) goto done;
  if (mouse_new_press != 0) goto save;
  if (mouse_click_event != 0) goto save;
  if (row == europe_word_9e2e) goto check;
save:
  europe_word_9e2e = row;
  europe_local_1878(1);
check:
  if (mouse_click_event == 0) goto done;
  if (/* @casm form=or */ check_rect_contains_07E8(0x119, 89, 37, 32) == 0) goto done;
  row = europe_word_9e2e;
  goto dispatch;
first:
  europe_call_ovl_04_thunk_1D2C_6395(0, 0);
  return;
second:
  europe_call_ovl_04_thunk_1BB2_630e();
  /* @casm pad=nop */ return;
third:
  europe_call_ovl_04_thunk_1CCA_6372();
  /* @casm pad=nop */ return;
dispatch:
  if (/* @casm form=or */ row == 0) goto first;
  if ((/* @casm form=dec */ --row) == 0) goto second;
  if ((/* @casm form=dec */ --row) == 0) goto third;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Exit the Europe screen when clicking the Exit region (region 11). */
/* @casm-func addr=0x4E78 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_04_thunk_1E1A */
void clear_europe_drag_on_click(void) {
  if (europe_word_9e3a == 11) {
      if (mouse_click_event != 0) {
          europe_word_9e38 = 0;
      }
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-stub addr=0x63EA seg=0x0000 cc=far-caller */
extern void euA_call_63ea(void);
#else
#define euA_call_63ea clear_europe_drag_on_click
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6345 seg=0x0000 cc=far-caller */
extern void euA_call_6345(void);
#else
#define euA_call_6345 europe_routine_3502
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6327 seg=0x0000 cc=far-caller */
extern void euA_call_6327(void);
#else
#define euA_call_6327 europe_routine_31c6
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6381 seg=0x0000 cc=far-caller */
extern void euA_call_6381(int16_t action);
#else
#define euA_call_6381 europe_routine_3228
#endif
#ifdef __CASM__
/* @casm-stub addr=0x6309 seg=0x0000 cc=far-caller */
extern void euA_call_6309(void);
#else
#define euA_call_6309 europe_routine_3c86
#endif
#ifdef __CASM__
/* @casm-stub addr=0x639F seg=0x0000 cc=far-caller */
extern void euA_call_639f(void);
#else
#define euA_call_639f europe_routine_4df4
#endif

/* Top-level Europe screen mouse event router (region hit-testing and drag routing). */
/* @casm-func addr=0x4E8E seg=0x0000 size=224 cc=far-caller locals="int16_t action" label=ovl_04_thunk_1E60 */
void europe_routine_4e8e(void) {
  int16_t action;
  if (mouse_new_press != 0) goto refresh;
  if (mouse_any_event != 0) goto check_mode;
refresh:
  {
    /* @casm loc=ax */ int16_t value = europe_call_ovl_04_thunk_1C5A_634a();
    europe_word_9e3a = value;
    europe_word_9e3c = value;
  }
check_mode:
  {
    /* @casm loc=ax */ int16_t mode = europe_word_9e3a;
    action = mode;
    if (mode == 10) goto poll;
    if (mode == 8) goto poll;
    if (mode != 9) goto dispatch_check;
  }
poll:
  {
    /* @casm loc=ax */ int16_t value = europe_call_ovl_04_thunk_1C5A_634a();
    action = value;
    if (/* @casm form=or */ value == 0) goto poll_zero;
    /* @casm form=dec */ --value;
    if (/* @casm flags=reuse */ value == 0) goto poll_one;
    /* @casm form=dec */ --value;
    if (/* @casm flags=reuse */ value < 0) goto cancel;
    /* @casm form=dec */ --value;
    if (/* @casm flags=reuse */ value <= 0) goto poll_two;
    /* @casm pad=nop */ goto cancel;
  }
poll_one:
  if (europe_word_9e3a == 10) goto dispatch_check;
  if (europe_word_9e3a == 8) goto dispatch_check;
cancel:
  action = 15;
dispatch_check:
  if (mouse_any_event != 0) goto run_action;
  if (action != 0) goto done;
  if ((europe_byte_5384 & 1) == 0) goto run_action;
  /* @casm pad=nop */ return;
poll_zero:
  /* @casm form=share-tail */ if (europe_word_9e3a == 10) goto dispatch_check;
  /* @casm pad=nop */ goto cancel;
poll_two:
  if (europe_word_9e3a == 8) goto dispatch_check;
  /* @casm form=share-tail */ if (europe_word_9e3a == 9) goto dispatch_check;
  goto cancel;
run_action:
  {
    /* @casm loc=ax */ int16_t selected = action;
    /* @casm pad=nop */ goto dispatch;
case_open:
    euA_call_63ea();
    goto done;
case_zero:
    euA_call_6345();
    goto done;
case_one:
    euA_call_6327();
    return;
case_two:
    (/* @casm form=keep-sp */ euA_call_6381(action));
    return;
case_four:
    euA_call_6309();
    return;
case_five:
    euA_call_639f();
    return;
dispatch:
    /* @casm form=switch-head pad=nop */
    switch (selected) {
      case 0: goto case_zero;
      case 1: goto case_one;
      case 2: case 3: goto case_two;
      case 4: goto case_four;
      case 5: goto case_five;
      case 11: goto case_open;
      default: goto done;
    }
  }
done:
  return;
}

/* Handle keyboard input while inside the Europe screen (hotkeys, reports, cheats, navigation). */
/* @casm-func addr=0x4F6E seg=0x0000 size=1553 cc=far-caller locals="int16_t navigate_left, uint8_t reserved_06[4], int16_t refresh_required, int16_t key_handled, uint8_t reserved_0c[2], int16_t ask_amount" label=ovl_04_thunk_1CA0 */
void europe_routine_4f6e(int16_t key) {
  int16_t navigate_left;
  uint8_t reserved_06[4];
  int16_t refresh_required;
  int16_t key_handled;
  uint8_t reserved_0c[2];
  int16_t ask_amount;
  /* @casm loc=ax */ int16_t value;
  int8_t low;
  key_handled = 1;
  value = key;
  /* @casm branch=near */ if (value == 82) goto key_cancel;
  /* @casm flags=reuse branch=near */ if (value > 82) goto key_high;
  /* @casm branch=near */ if (value == 80) goto key_630e;
  /* @casm flags=reuse branch=near */ if ((uint16_t)value > 80) goto key_unknown;
  low = (int8_t)value;
  /* @casm branch=near */ if (low == 0x31) goto key_cancel;
  /* @casm flags=reuse branch=near */ if (low > 0x31) goto key_low_high;
  /* @casm branch=near */ if ((low -= 9) == 0) goto key_tab;
  if ((low -= 0x12) == 0) goto key_escape;

  /* @casm branch=near */
  if ((low -= 0x10) == 0) goto key_plus;
  /* @casm branch=near */
  if ((low -= 2) == 0) goto key_minus;
  /* @casm branch=near */ goto key_unknown;
key_escape:
  /* @casm form=sub-zero */ value = 0;
  europe_word_9e38 = value;
  key_handled = value;
loop_top:
  if (key_handled != 0) {
    (europe_call_ovl_04_thunk_1B18_62dc());
  }
  /* @casm branch=near */ if ((europe_byte_5383 & 32) == 0) goto mode_dispatch;
  value = key;
  /* @casm branch=near */ if (value == 0x5d) goto debug_tax_up;
  /* @casm flags=reuse branch=near */ if ((uint16_t)value > 0x5d) goto mode_dispatch;
  low = (int8_t)value;
  /* @casm branch=near */ if ((low -= 0x24) == 0) goto debug_gold;
  /* @casm branch=near */ if ((low -= 0x37) == 0) goto debug_tax_down;
  /* @casm branch=near pad=nop */ goto mode_dispatch;
key_info:
  value = europe_word_0f9a;
  if (/* @casm form=or */ value == 0) goto info_cargo;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto info_ship;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto info_unit;
  /* @casm pad=nop */ goto info_done;
info_cargo:
  (/* @casm form=shared-call anchor=here */ ovl_22_thunk_1934__far_191F_0934((uint8_t)europe_byte_0f9e));
info_done:
  (europe_call_ovl_04_thunk_1DFE_63e0());
  goto loop_top;
info_ship:
  if (europe_word_0fa2 == 0) goto info_done;
  value = (/* @casm form=shared-call */ find_nth_europe_ship_via_thunk(europe_word_9e1c));
  /* @casm pad=nop */ goto info_type;
info_unit:
  if (europe_word_9e2a == 0) goto info_done;
  value = (/* @casm form=shared-call */ europe_call_ovl_04_thunk_1E0C_63e5(europe_word_9e2c));
info_type:
  (/* @casm form=shared-call */ ovl_22_thunk_1942__far_191F_0942(Unit[value].type));
  /* @casm pad=nop */ goto info_done;
key_report:
  value = key;
  /* @casm pad=nop */ goto report_dispatch;
report_13c:
  (/* @casm form=shared-call anchor=here */ ovl_05_thunk_140C__far_191F_040C(europe_nation_index));
  /* @casm branch=near pad=nop */ goto report_done;
report_13d:
  (/* @casm form=shared-call */ ovl_05_thunk_13FE__far_191F_03FE(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_13e:
  (/* @casm form=shared-call */ ovl_05_thunk_13F0__far_191F_03F0(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_13f:
  (/* @casm form=shared-call */ ovl_05_thunk_13E2__far_191F_03E2(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_140:
  (/* @casm form=shared-call */ ovl_05_thunk_13D4__far_191F_03D4(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_141:
  (/* @casm form=shared-call */ ovl_05_thunk_13C6__far_191F_03C6(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_142:
  (/* @casm form=shared-call */ ovl_05_thunk_13B8__far_191F_03B8(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_143:
  (/* @casm form=shared-call */ ovl_05_thunk_141A__far_191F_041A(europe_nation_index));
  /* @casm pad=nop */ goto report_done;
report_144:
  if ((europe_byte_5383 & 32) == 0) goto report_144_dialog;
  advance_turn_inner_18764();
  goto report_done;
report_144_dialog:
  (/* @casm form=shared-call order=rtl */ ovl_05_thunk_13AA__far_191F_03AA(1));
  /* @casm pad=nop */ goto report_done;
report_dispatch:
  switch (value) {
    case 0x13c: goto report_13c;
    case 0x13d: goto report_13d;
    case 0x13e: goto report_13e;
    case 0x13f: goto report_13f;
    case 0x140: goto report_140;
    case 0x141: goto report_141;
    case 0x142: goto report_142;
    case 0x143: goto report_143;
    case 0x144: goto report_144;
    default: goto report_done;
  }
report_done:
  (europe_call_ovl_04_thunk_1DD4_63d1());
  /* @casm branch=near pad=nop */ goto loop_top;
key_tab:
  /* @casm form=inc */ ++europe_word_0f9a;
  if (europe_word_0f9a >= 3) {
    europe_word_0f9a = 0;
  }
  navigate_left = 1;
  value = europe_word_0f9a;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto tab_ship;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value != 0) goto tab_test;
  if (europe_word_9e2a != 0) goto tab_test;
tab_empty:
  navigate_left = 0;
tab_test:
  if (navigate_left == 0) goto key_tab;
refresh_loop:
  (europe_call_ovl_04_thunk_1B18_62dc());
  /* @casm branch=near */ goto loop_top;
tab_ship:
  /* @casm form=share-tail */ if (europe_word_0fa2 != 0) goto tab_test;
  /* @casm pad=nop */ goto tab_empty;
key_sail:
  /* @casm branch=near */ if (europe_word_0fa2 == 0) goto loop_top;
  (/* @casm order=rtl */ ovl_08_thunk_11D0__far_191F_01D0(find_nth_europe_ship_via_thunk(europe_word_9e1c), 1));
  goto refresh_loop;
key_minus:
  if (europe_word_0fa2 == 0) goto no_ship;
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377((uint8_t)europe_byte_0f9e) == 0) goto minus_go;
  /* @casm branch=near */ if (/* @casm form=or */ europe_call_ovl_04_thunk_1C06_632c((uint8_t)europe_byte_0f9e) == 0) goto done;
minus_go:
  if (key != 95) goto minus_zero;
  value = 1;
  /* @casm pad=nop */ goto minus_call;
minus_zero:
  /* @casm form=sub-zero */ value = 0;
minus_call:
  (/* @casm form=shared-call anchor=here order=rtl */ europe_call_ovl_04_thunk_1D02_6386(find_nth_europe_ship_via_thunk(europe_word_9e1c), (uint8_t)europe_byte_0f9e, value));
  /* @casm branch=near pad=nop */ goto loop_top;
key_plus:
  if (europe_word_0fa2 != 0) goto plus_ship;
no_ship:
  (/* @casm form=shared-call order=rtl */ euC_show_europe_dialog_631d(5, 0x78, 0));
  /* @casm pad=nop */ goto loop_top;
plus_ship:
  if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377((uint8_t)europe_byte_0f9e) == 0) goto plus_go;
  /* @casm branch=near */ if (/* @casm form=or */ europe_call_ovl_04_thunk_1C06_632c((uint8_t)europe_byte_0f9e) == 0) goto done;
plus_go:
  if (key == 43) goto plus_all;
  if (key != 76) goto plus_one;
plus_all:
  ask_amount = 1;
  goto plus_call;
plus_one:
  ask_amount = 0;
plus_call:
  (/* @casm order=rtl */ europe_call_ovl_04_thunk_1B42_62eb(find_nth_europe_ship_via_thunk(europe_word_9e1c), (uint8_t)europe_byte_0f9e, 1, ask_amount));
  /* @casm branch=near */ goto loop_top;
key_cancel:
  (europe_call_ovl_04_thunk_1D2C_6395(0, 0));
  /* @casm branch=near */ goto loop_top;
key_630e:
  (europe_call_ovl_04_thunk_1BB2_630e());
  /* @casm branch=near pad=nop */ goto loop_top;
key_6372:
  (europe_call_ovl_04_thunk_1CCA_6372());
  /* @casm branch=near pad=nop */ goto loop_top;
key_low_high:
  if ((low -= 0x32) == 0) goto key_630e;
  if ((/* @casm form=dec */ --low) == 0) goto key_6372;
  /* @casm branch=near */ if ((low -= 0xa) == 0) goto key_plus;
  /* @casm branch=near */ if ((low -= 8) == 0) goto key_escape;
  /* @casm branch=near */ if ((low -= 7) == 0) goto key_plus;
key_unknown:
  key_handled = 0;
  /* @casm branch=near pad=nop */ goto loop_top;
key_high:
  if (value == 0x70) goto key_630e;
  if (/* @casm flags=reuse */ value > 0x70) goto key_high2;
  /* @casm branch=near */ if (value == 0x6c) goto key_plus;
  if (/* @casm flags=reuse */ (uint16_t)value > 0x6c) goto key_unknown;
  low = (int8_t)value;
  if ((low -= 0x54) == 0) goto key_6372;

  /* @casm branch=near */
  if ((/* @casm form=dec */ --low) == 0) goto key_sail;
  /* @casm branch=near */ if ((low -= 0xa) == 0) goto key_minus;
  /* @casm branch=near */ if ((low -= 6) == 0) goto key_escape;
  goto key_unknown;
key_high2:
  /* @casm branch=near */ if (value == 0x75) goto key_sail;
  if (/* @casm flags=reuse */ value > 0x75) goto key_high3;
  if (((value -= 0x72)) == 0) goto key_cancel;
  /* @casm form=dec */ --value;
  if ((/* @casm form=dec */ --value) == 0) goto key_6372;
  /* @casm pad=nop */ goto key_unknown;
key_high3:
  /* @casm branch=near */ if ((value -= 0x13b) == 0) goto key_info;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value < 0) goto key_unknown;
  value -= 8;
  /* @casm flags=reuse branch=near */ if (value <= 0) goto key_report;
  /* @casm pad=nop */ goto key_unknown;
debug_gold:
  europe_nation_record->gold += 1000;
debug_refresh:
  (europe_call_ovl_04_thunk_1B18_62dc());
mode_dispatch:
  /* @casm branch=near */ if (europe_word_0f9a != 0) goto mode_1;
  value = key;
  if (value == 0x148) goto cargo_up;
  if (/* @casm flags=reuse */ value > 0x148) goto cargo_high;
  if (((value -= 0xd)) == 0) goto cargo_enter;
  if (((value -= 0x13)) == 0) goto cargo_enter;
  /* @casm pad=nop */ return;
debug_tax_down:
  /* @casm form=dec */ --europe_nation_record->tax_rate;
  /* @casm pad=nop */ goto debug_refresh;
debug_tax_up:
  /* @casm form=inc */ ++europe_nation_record->tax_rate;
  /* @casm pad=nop */ goto debug_refresh;
cargo_up:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=dec */ (europe_byte_0f9e - 1), 16));
  goto cargo_store;
cargo_down:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (europe_byte_0f9e + 1), 16));
cargo_store:
  europe_byte_0f9e = (uint8_t)value;
  /* @casm branch=near pad=nop */ goto refresh_done;
cargo_enter:
  /* @casm branch=near */ if (/* @casm form=or */ europe_call_ovl_04_thunk_1CD8_6377((uint8_t)europe_byte_0f9e) == 0) goto done;
  (/* @casm form=keep-sp */ europe_call_ovl_04_thunk_1C06_632c((uint8_t)europe_byte_0f9e));
  /* @casm pad=nop */ return;
cargo_high:
  if ((value -= 0x14b) == 0) goto cargo_up;
  /* @casm form=dec */ --value;
  if ((/* @casm form=dec */ --value) == 0) goto cargo_down;
  if (((value -= 3)) == 0) goto cargo_down;
  return;
mode_1:
  /* @casm branch=near */ if (europe_word_0f9a != 1) goto mode_2;
  value = key;
  /* @casm branch=near */ if (value == 0x73) goto ship_enter;
  /* @casm flags=reuse branch=near */ if (value > 0x73) goto ship_high;
  /* @casm branch=near */ if (value == 0x53) goto ship_enter;
  /* @casm flags=reuse branch=near */ if ((uint16_t)value > 0x53) goto done;
  low = (int8_t)value;
  /* @casm branch=near */ if ((low -= 0xd) == 0) goto ship_enter;
  /* @casm branch=near */ if ((low -= 0x13) == 0) goto ship_enter;
  /* @casm pad=nop */ return;
ship_down:
  if (europe_word_9e20 >= 4) goto ship_down_12;
  europe_word_9e20 += 4;
  goto ship_store;
ship_down_12:
  if (europe_word_9e20 >= 12) goto ship_down_25;
  europe_word_9e20 += 8;
  goto ship_store;
ship_down_25:
  if (europe_word_9e20 >= 25) goto ship_down_wrap;
  europe_word_9e20 -= 12;
  goto ship_store;
ship_down_wrap:
  europe_word_9e20 = 0;
ship_store:
  value = (/* @casm form=shared-call order=rtl */ validate_range(europe_word_9e20, europe_word_0fa2));
ship_store_value:
  europe_word_9e20 = value;
  europe_word_9e1c = value;
  /* @casm branch=near pad=nop */ goto refresh_done;
ship_up:
  if (europe_word_9e20 < 12) goto ship_up_8;
  europe_word_9e20 -= 8;
  goto ship_store;
ship_up_8:
  if (europe_word_9e20 < 8) goto ship_up_4;
  europe_word_9e20 = 3;
  /* @casm pad=nop */ goto ship_store;
ship_up_4:
  if (europe_word_9e20 < 4) goto ship_up_wrap;
  europe_word_9e20 -= 4;
  goto ship_store;
ship_up_wrap:
  europe_word_9e20 += 12;
  /* @casm pad=nop */ goto ship_store;
ship_left:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=dec */ (europe_word_9e20 - 1), europe_word_0fa2));
  goto ship_store_value;
ship_right:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (europe_word_9e20 + 1), europe_word_0fa2));
  /* @casm pad=nop */ goto ship_store_value;
ship_enter:
  value = europe_word_9e1c;
  if (/* @casm form=dir-rm */ europe_word_9e20 == value) goto ship_select;
  if (key == 13) goto ship_no_select;
ship_select:
  refresh_required = 1;
  goto ship_apply;
ship_no_select:
  refresh_required = 0;
ship_apply:
  if (/* @casm form=dir-rm */ europe_word_9e20 != value) {
    europe_word_9e1c = europe_word_9e20;
    (europe_call_ovl_04_thunk_1B18_62dc());
  }
  /* @casm branch=near */ if (refresh_required == 0) goto done;
  if ((Unit[find_nth_europe_ship_via_thunk(europe_word_9e1c)].flags & 0x80) == 0) goto ship_open_go;
  /* @casm branch=near */ if (Unit[find_nth_europe_ship_via_thunk(europe_word_9e1c)].type != 11) goto done;
ship_open_go:
  (/* @casm order=rtl form=keep-sp */ europe_call_ovl_04_thunk_1D1E_6390(find_nth_europe_ship_via_thunk(europe_word_9e1c), 0));
  return;
ship_high:
  /* @casm branch=near */ if ((value -= 0x148) == 0) goto ship_down;
  /* @casm branch=near */ if (((value -= 3)) == 0) goto ship_left;
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if ((/* @casm form=dec */ --value) == 0) goto ship_right;
  /* @casm branch=near */ if (((value -= 3)) == 0) goto ship_up;
  /* @casm branch=near */ goto done;
mode_2:
  /* @casm branch=near */ if (europe_word_0f9a != 2) goto done;
  value = key;
  /* @casm branch=near */ if (value == 0x73) goto unit_enter;
  /* @casm flags=reuse branch=near */ if (value > 0x73) goto unit_high;
  if (value == 0x53) goto unit_enter;
  /* @casm flags=reuse branch=near */ if ((uint16_t)value > 0x53) goto refresh_done;
  low = (int8_t)value;
  if ((low -= 0xd) == 0) goto unit_enter;
  if ((low -= 0x13) == 0) goto unit_enter;
  /* @casm branch=near pad=nop */ goto refresh_done;
unit_down:
  if (europe_word_9e2c < 6) goto unit_down_3;
  europe_word_9e2c = 2;
  /* @casm pad=nop */ goto unit_store;
unit_down_3:
  if (europe_word_9e2c >= 3) goto unit_sub3;
unit_add3:
  europe_word_9e2c += 3;
unit_store:
  value = (/* @casm form=shared-call order=rtl */ validate_range(europe_word_9e2c, europe_word_9e2a));
unit_store_value:
  europe_word_9e2c = value;
  /* @casm pad=nop */ goto refresh_done;
unit_up:
  if (europe_word_9e2c < 3) goto unit_add3;
  if (europe_word_9e2c >= 6) goto unit_up_wrap;
unit_sub3:
  europe_word_9e2c -= 3;
  /* @casm pad=nop */ goto unit_store;
unit_up_wrap:
  europe_word_9e2c = 0;
  goto unit_store;
unit_left:
  value = (/* @casm form=shared-call-anchor order=rtl */ validate_range(/* @casm form=dec */ (europe_word_9e2c - 1), europe_word_9e2a));
  /* @casm pad=nop */ goto unit_store_value;
unit_right:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (europe_word_9e2c + 1), europe_word_9e2a));
  goto unit_store_value;
unit_enter:
  (europe_call_ovl_04_thunk_1E28_63ef());
  goto refresh_done;
unit_high:
  if ((value -= 0x148) == 0) goto unit_down;
  if (((value -= 3)) == 0) goto unit_left;
  /* @casm form=dec */ --value;
  if ((/* @casm form=dec */ --value) == 0) goto unit_right;
  if (((value -= 3)) == 0) goto unit_up;
refresh_done:
  (europe_call_ovl_04_thunk_1B18_62dc());
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Dispatch Europe mouse frame and clear commodity hover tooltip when pointer leaves the bar. */
/* @casm-func addr=0x5580 seg=0x0000 size=54 cc=near-caller locals="uint8_t pending_message" label=near_dispatch_europe_mouse_frame */
void europe_routine_5580(void) {
  uint8_t pending_message;
  pending_message = europe_byte_0fa7;
  europe_byte_0fa7 = 0;
  (europe_call_ovl_04_thunk_1E60_6403());
  if (europe_byte_0fa7 != 0) goto recheck;
  if (pending_message == 0) goto recheck;
  europe_local_0b64(1);
recheck:
  if (europe_byte_0fa7 == 0) {
    europe_byte_0fa6 = 0xfe;
  }
  return;
}
#ifdef __CASM__
/* @casm-mem addr=0x8D0A */
extern uint8_t euC_nation_display_bytes_8d0a[];
#else
#define euC_nation_display_bytes_8d0a (((uint8_t *)(void *)(((uint8_t *)(void *)nation_display_words))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1129 */
extern uint8_t euC_str_tutorial17_1129[];
#else
#define euC_str_tutorial17_1129 (((uint8_t *)(void *)(g_dos_ds + 0x1129)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3147 */
extern uint8_t euC_unit_owner_bytes_3147[];
#else
#define euC_unit_owner_bytes_3147 (((uint8_t *)(void *)(((uint8_t *)(void *)Unit) + 0x3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E34 */
extern int32_t euC_timer_9e34;
#else
#define euC_timer_9e34 ((((casm_u_i32 *)(void *)(g_dos_ds + 0x9E34))->v))
#endif
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void euC_wait_mouse_release(int16_t mode, int16_t button_state);
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void euC_poll_mouse_input_state(int16_t mode);

/* Main entry point and modal event loop for the Europe harbor screen. */
/* @casm-func addr=0x55B6 seg=0x0000 size=660 cc=far-caller save-regs=si locals="int32_t start_time, int32_t now, int16_t key" label=ovl_04_thunk_05FA */
void europe_routine_55b6(int16_t nation, int16_t unit) {
  int32_t start_time, now;
  int16_t key;
  /* @casm loc=si */ int16_t rec;
  ovl_21_thunk_195E__far_191F_095E();
  europe_call_ovl_04_thunk_0582_62be(nation);
  display_and_wait(0);
  set_quad_2CCA(0, 0, 0x140, 7);
  europe_word_0892 = 1;
  europe_call_overlay_render_dispatch_1_638b();
  europe_call_ovl_04_thunk_1DD4_63d1();
  {
    /* @casm wide=dx:ax */ int32_t t = get_timer_count_indirect();
    t += 20;
    europe_timer_9e30 = t;
  }
  set_music_driver();
  europe_word_9e38 = 1;
  if (unit >= 0) {
    {
      /* @casm loc=ax */ int16_t u = unit;
      nation = u;
    }
    display_and_wait(0);
    {
      /* @casm loc=bx */ int16_t off = unit * UNIT_STRIDE;
      /* @casm loc=ax */ int16_t keep = off;
      /* @casm loc=bx */ uint16_t idx = /* @casm form=imm8 */ (euC_unit_owner_bytes_3147[off] & 15);
      idx <<= 1;
      rec = keep;
      (/* @casm order=rtl */ call_chain_0062_020E(*(int16_t *)(euC_nation_display_bytes_8d0a + idx)));
    }
    {
      /* @casm loc=bl */ uint8_t ut = europe_unit_type_bytes[rec];
      /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
      (/* @casm order=rtl */ call_chain_0062_020E(/* @casm form=shift-add */ europe_unit_type_entry[utw].name_id));
    }
    call_chain_0062_020E(europe_word_2dc8);
    {
      /* @casm loc=bx */ int16_t n = europe_nation_index;
      (/* @casm order=rtl */ call_chain_0062_020E(europe_word_table_838c[n]));
    }
    show_europe_dialog_via_thunk(1, 120, 0);
  }
  if ((europe_byte_5382 & 0x80) != 0 && (europe_byte_5380 & 0x20) == 0) {
    {
      /* @casm loc=bx */ int16_t n = europe_nation_index;
      (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_838c[n]));
    }
    ovl_23_thunk_1AC8__far_191F_0AC8(1, 0, europe_nation_index);
    {
      int16_t name = europe_nation_index * 52;
      name += 0x5426;
      draw_display_viewport_inner_18606(2, (uint8_t far *)casm_ds_u8_ptr((uint16_t)(name)));
    }
    (/* @casm form=lea */ turn_overlay_dialog(euC_str_tutorial17_1129));
    europe_byte_5380 |= 0x20;
  }
  if (europe_byte_0828 == 0) goto timed_loop;
  start_time = get_timer_count_indirect();
  do {
    select_music_for_state();
    (/* @casm form=sub-zero */ euC_poll_mouse_input_state(0));
    if (mouse_click_event != 0 || /* @casm form=or */ keyboard_buffer_has_key() != 0) {
      drain_AE7_queue();
      ovl_26_thunk_05B6(5);
      {
        /* @casm form=sub-zero */ int16_t z = 0;
        europe_word_9e38 = z;
        europe_word_53c2 = z;
      }
    }
    {
    /* @casm form=sub-zero */ int16_t mode = 0;
    euC_wait_mouse_release(mode, europe_word_9e38);
  }
    {
      /* @casm wide=dx:ax */ int32_t t = get_timer_count_indirect();
      now = t;
      t -= start_time;
      if (/* @casm form=or */ t < 600) goto check_done;
      europe_word_9e38 = 0;
check_done:;
    }
  } while (europe_word_9e38 != 0);
  /* @casm branch=near pad=nop2 */ goto finish;
timed_loop:
  select_music_for_state();
  (/* @casm form=sub-zero */ euC_poll_mouse_input_state(0));
  {
    /* @casm wide=dx:ax */ int32_t t = get_timer_count_indirect();
    now = t;
    if (mouse_new_press != 0) {
      t += 8;
      euC_timer_9e34 = t;
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t deadline = europe_timer_9e30;
    if (/* @casm form=dir-rm */ now < deadline) goto key_check;
  }
  europe_call_ovl_04_thunk_1E44_63f9();
  {
    /* @casm wide=dx:ax */ int32_t t = now;
    t += 20;
    europe_timer_9e30 = t;
  }
key_check:
  if (/* @casm form=or */ keyboard_buffer_has_key() != 0) {
    key = read_key();
    if (europe_word_9e40 != 0) europe_call_ovl_04_thunk_1E44_63f9();
    europe_call_ovl_04_thunk_1CA0_6363(key);
  }
  if (europe_cursor_visible != 0 && mouse_previous_buttons == 0) europe_call_ovl_04_thunk_1B0A_62d7();
  if (mouse_new_press != 0) {
    display_and_wait(0);
    europe_local_0a26(1);
  }
  if (/* @casm form=or */ poll_timer_deadline() != 0) europe_local_0a26(1);
  europe_local_5580();
  {
    /* @casm form=sub-zero */ int16_t mode = 0;
    euC_wait_mouse_release(mode, europe_word_9e38);
  }
  /* @casm branch=near */ if (europe_word_9e38 != 0) goto timed_loop;
finish:
  display_and_wait(0);
  ovl_21_thunk_196C__far_191F_096C();
  europe_word_0892 = 0;
  init_display_and_redraw();
}

/* Compute crosses needed for next European immigrant and dock immigration cross delta. */
/* @casm-func addr=0x584A seg=0x0000 size=229 cc=far-caller locals="int16_t total, int16_t index" label=ovl_04_thunk_1B34 */
int16_t europe_routine_584a(int16_t nation, int16_t *status) {
  int16_t total, index;
  /* @casm loc=ax */ int16_t cur;
  /* @casm loc=bx */ int16_t *p;
  p = status;
  *p = 2;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    total = z;
    index = z;
  }
  /* @casm pad=nop */ goto colony_test;
colony_next:
  {
    /* @casm loc=bx */ int16_t rec = cur * 202;
    uint8_t n = (uint8_t)nation;
    if (/* @casm form=dir-rm */ europe_colony_nation_5d60[rec] == n) {
      total += europe_colony_pop_5d65[rec];
    }
  }
  /* @casm form=inc */ ++index;
colony_test:
  cur = index;
  if (/* @casm form=dir-rm */ europe_colony_count_539e > cur) goto colony_next;
  index = 0;
  goto unit_test;
dec_status:
  *p -= 2;
unit_next:
  /* @casm form=inc */ ++index;
unit_test:
  cur = index;
  if (/* @casm form=dir-rm */ europe_unit_count_539c <= cur) goto done;
  {
    /* @casm loc=bx */ int16_t rec = cur * UNIT_STRIDE;
    /* @casm loc=cl */ uint8_t owner = euC_unit_owner_bytes_3147[rec];
    uint8_t who;
    owner &= 15;
    who = (uint8_t)nation;
    if (owner != who) goto unit_next;
    /* @casm form=inc */ ++total;
    who -= europe_unit_x_bytes[rec];
    who = -who;
    if (who != 0xec) goto unit_next;
  }
  if (/* @casm form=or */ get_colony_owner_status(cur) < 0) goto unit_next;
  if ((Nation[nation].flags & 0x40) == 0) goto unit_next;
  p = status;
  if (*p <= 0) goto dec_status;
  *p = -2;
  /* @casm pad=nop */ goto unit_next;
done:
  if (total < 4000) total <<= 1;
  total += 8;
  cur = total;
  if (cur > 4000) cur = 4000;
  total = cur;
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto scale;
  if (Player[europe_nation_index].control == PLAYER_CONTROL_HUMAN) goto skip;
scale:
  cur = 8;
  {
    /* @casm loc=cx form=sub-zero */ uint16_t diff = difficulty;
    cur -= diff;
  }
  cur = (cur * total) >> 3;
skip:
  if (europe_nation_index == NATION_ENGLISH) {
    cur <<= 1;
    cur = cur / 3;
  }
  return cur;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern int16_t euF_key_wait_83a6;
#else
#define euF_key_wait_83a6 ((((casm_u_i16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x942C */
extern uint8_t euF_nation_rank_942c[];
#else
#define euF_nation_rank_942c (((uint8_t *)(void *)(((uint8_t *)(void *)census_active_attack_strength))))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuFTreatyRecord {
  uint8_t bytes[16];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x94E6 */
extern struct EuFTreatyRecord euF_treaty_94e6[];
#else
#define euF_treaty_94e6 (((struct EuFTreatyRecord *)(void *)(g_dos_ds + 0x94E6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1134 */
extern uint8_t euF_str_kingwar_1134[];
#else
#define euF_str_kingwar_1134 (((uint8_t *)(void *)(g_dos_ds + 0x1134)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void euF_wait_key(int16_t delay);
#else
#define euF_wait_key call_palette_update
#endif

/* Check for European War of Succession events and grant royal war subsidies & soldiers. */
/* @casm-func addr=0x5930 seg=0x0000 size=696 cc=far-caller save-regs=di,si locals="uint8_t reserved_02[2], int16_t k, int16_t roll, int16_t sum_other, int16_t count, int16_t i, int16_t rebels, int16_t sum_self, int16_t other, uint8_t reserved_16[4], int16_t cost, int16_t nation, int16_t support" label=ovl_04_thunk_1C84 */
void handle_king_new_war(void) {
  uint8_t reserved_02[2];
  int16_t k, roll, sum_other, count, i, rebels, sum_self, other;
  uint8_t reserved_16[4];
  int16_t cost, nation, support;
  /* @casm wide=di:si */ int32_t gold;
  {
    /* @casm form=sub-zero */ int16_t z = 0;
    support = z;
    rebels = z;
    sum_other = z;
    sum_self = z;
  }
  {
    /* @casm loc=ax */ int16_t n = europe_nation_index;
    nation = n;
    /* @casm branch=near */ if (n >= 4) goto done;
    /* @casm branch=near */ if (Player[n].control != 0) goto done;
    /* @casm branch=near */ if (/* @casm form=or */ get_nation_bit_flag(n, 19) != 0) goto done;
  }
  {
    /* @casm loc=ax */ int16_t v = (uint8_t)difficulty;
    /* @casm form=inc */ ++v;
    /* @casm form=inc */ ++v;
    v = v * (int16_t)turn;
    /* @casm branch=near */ if (v < 800) goto done;
  }
  other = 0;
loop_other:
  {
    /* @casm loc=ax */ int16_t o = other;
    /* @casm branch=near */ if (nation == o) goto next_other;
    if (/* @casm form=dir-rm */ display_lookup_secondary_index == o) goto next_other;
    if ((Nation[o].flags & 4) != 0) goto next_other;
    colony_flag_byte_get(nation, o);
  }
  if (((uint8_t)colony_flag_byte_get(nation, other) & 0x40) != 0) /* @casm form=inc */ ++support;
  if ((uint8_t)((uint8_t)colony_flag_byte_get(nation, other) & 0x60) != 0x20) goto next_other;
  /* @casm form=inc */ ++rebels;
  k = 1;
loop_k:
  /* The original tests the computed 16-bit address, not the record byte. */
  if ((uintptr_t)(/* @casm form=shift */ euF_treaty_94e6[nation]).bytes == 0) goto next_k;
  if ((uintptr_t)(/* @casm form=shift */ euF_treaty_94e6[other]).bytes == 0) goto next_k;
  sum_other += europe_word_table_941c[other];
  sum_self += europe_word_table_941c[nation];
next_k:
  /* @casm form=inc */ ++k;
  if (k < 15) goto loop_k;
next_other:
  /* @casm form=inc */ ++other;
  /* @casm branch=near */ if (other < 4) goto loop_other;
  /* @casm branch=near */ if (support == 0) goto done;
  /* @casm branch=near */ if (rebels != 0) goto done;
  {
    /* @casm loc=ax */ int16_t v = sum_other;
    /* @casm branch=near */ if (sum_self < v) goto done;
  }
  euF_wait_key(euF_key_wait_83a6);
  {
    /* @casm loc=ax */ int16_t v = rebels;
    /* @casm form=inc */ ++v;
    /* @casm form=inc */ ++v;
    v <<= 1;
    v -= support;
    v = v * 20;
    roll = random_in_range(0, v);
  }
  {
    /* @casm loc=ax */ int16_t v = (uint8_t)difficulty;
    /* @casm branch=near */ if (v < roll) goto done;
  }
pick:
  {
    /* @casm loc=ax */ int16_t r = random_in_range(0, 3);
    other = r;
    if (nation == r) goto pick;
    if (((uint8_t)colony_flag_byte_get(nation, r) & 0x40) == 0) goto pick;
  }
  if ((Nation[other].flags & 4) != 0) goto pick;
  count = 1;
  {
    /* @casm loc=ax */ int16_t c = (uint8_t)difficulty;
    /* @casm form=inc */ ++c;
    c = c * 100;
    cost = c;
    {
      /* @casm loc=bx */ int16_t idx = other;
      /* @casm loc=cl */ uint8_t their = euF_nation_rank_942c[idx];
      idx = nation;
      if (euF_nation_rank_942c[idx] >= their) goto capped;
      {
        /* @casm loc=cx form=sub-zero */ int16_t diff = their;
        /* @casm loc=dx form=sub-zero */ int16_t mine = euF_nation_rank_942c[idx];
        diff -= mine;
        mine = diff;
        diff >>= 3;
        /* @casm form=inc */ ++diff;
        count = diff;
        diff = mine * 25;
        c += diff;
        cost = c;
      }
    }
  }
capped:
  {
    /* @casm loc=ax */ int16_t m = (uint8_t)difficulty;
    /* @casm loc=cx */ int16_t d = m;
    m -= 6;
    m = -m;
    if (m > count) m = count;
    count = m;
    m = d;
    d -= 5;
    d = -d;
    d = d * 500;
    if (d > cost) d = cost;
    cost = d;
    (/* @casm order=rtl */ draw_related_18628(0, europe_difficulty_palette_ids[m]));
  }
  draw_display_viewport_inner_18606(1, (uint8_t far *)&Player[nation]);
  draw_related_18628(2, get_type_value_b_cached(other));
  (/* @casm order=rtl */ ovl_23_thunk_09AE(0, gold = (int32_t)cost));
  ovl_23_thunk_09AE(1, (int32_t)count);
  ovl_23_thunk_1AD4__far_191F_0AD4(euF_str_kingwar_1134);
  europe_nation_record->gold += gold;
  i = 0;
  /* @casm pad=nop2 */ goto test_i;
body_i:
  {
    /* @casm loc=ax */ int16_t pos = nation;
    pos -= 20;
    pos = create_unit(1, nation, pos, pos);
    if (/* @casm form=or */ pos < 0) goto units_done;
     Unit[pos].profession = 0x15;
  }
  /* @casm form=inc */ ++i;
test_i:
  {
    /* @casm loc=ax */ int16_t n = count;
    if (i < n) goto body_i;
  }
units_done:
  colony_flag_and_clear(nation, other, 0x40);
  colony_flag_or_set(nation, other, 0x10);
  {
    /* @casm loc=ax */ int16_t t = turn;
    europe_word_table_53c8[other] = t;
  }
done:
  return;
}
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuKNation {
  uint8_t flags;
  int8_t tax_rate;
  uint8_t reserved_02[14];
  int16_t tax_event_amount;
  uint8_t reserved_12[24];
  uint16_t gold_lo;
  uint16_t gold_hi;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (king events: +1 tax rate, +0x10 last tax event, +0x2A gold)." */
extern struct EuKNation *euK_nation;
#else
#define euK_nation (((struct EuKNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A7 */
extern int8_t euK_tax_raise_events_53a7;
#else
#define euK_tax_raise_events_53a7 ((*(int8_t *)(void *)(g_dos_ds + 0x53A7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A8 */
extern int8_t euK_last_country_53a8;
#else
#define euK_last_country_53a8 ((*(int8_t *)(void *)(g_dos_ds + 0x53A8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9410 */
extern uint8_t euK_nation_bias_9410[];
#else
#define euK_nation_bias_9410 (((uint8_t *)(void *)(((uint8_t *)(void *)census_colony_population_clamped) + 0x4)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x113F */
extern uint8_t euK_str_113f[];
#else
#define euK_str_113f (((uint8_t *)(void *)(g_dos_ds + 0x113F)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x114B */
extern uint8_t euK_str_countries_114b[];
#else
#define euK_str_countries_114b (((uint8_t *)(void *)(g_dos_ds + 0x114B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1155 */
extern uint8_t euK_str_1155[];
#else
#define euK_str_1155 (((uint8_t *)(void *)(g_dos_ds + 0x1155)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x115E */
extern uint8_t euK_str_ordinal_115e[];
#else
#define euK_str_ordinal_115e (((uint8_t *)(void *)(g_dos_ds + 0x115E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1166 */
extern uint8_t euK_str_1166[];
#else
#define euK_str_1166 (((uint8_t *)(void *)(g_dos_ds + 0x1166)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x116E */
extern uint8_t euK_str_countries_116e[];
#else
#define euK_str_countries_116e (((uint8_t *)(void *)(g_dos_ds + 0x116E)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1178 */
extern uint8_t euK_str_kingnavact_1178[];
#else
#define euK_str_kingnavact_1178 (((uint8_t *)(void *)(g_dos_ds + 0x1178)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1183 */
extern uint8_t euK_str_kingstampact_1183[];
#else
#define euK_str_kingstampact_1183 (((uint8_t *)(void *)(g_dos_ds + 0x1183)))
#endif

/* Periodic royal tax / European royal event generator (returns 1 if a tax event fired). */
/* @casm-func addr=0x5BE8 seg=0x0000 size=617 cc=far-caller save-regs=si locals="uint8_t text_buffer[80], int16_t roll, uint8_t reserved_54[2], int16_t amount, int16_t result, int16_t country, int16_t period, uint8_t reserved_5e[2], int16_t divisor, int16_t bonus" label=ovl_04_thunk_1B7A */
int16_t handle_king_events(void) {
  uint8_t text_buffer[80];
  int16_t roll;
  uint8_t reserved_54[2];
  int16_t amount, result, country, period;
  uint8_t reserved_5e[2];
  int16_t divisor, bonus;
  result = 0;
  {
    /* @casm loc=bx */ int16_t n = europe_nation_index;
    /* @casm branch=near */ if (wagon_train_limit_by_nation[n] == 0) goto done;
    /* @casm branch=near */ if ((int16_t)turn < 30) goto done;
    period = 18;
    if ((int16_t)year > 1600) period = 15;
    if ((int16_t)year > 1700) period -= 3;
    if ((int16_t)year > 1750) period -= 3;
    if (n >= 4) goto no_bonus;
    if (Player[n].control != 0) goto no_bonus;
    {
      /* @casm form=sub-zero */ int16_t d = difficulty;
      /* @casm form=dec */ --d;
      /* @casm form=dec */ --d;
      bonus = d;
    }
    /* @casm pad=nop */ goto have_bonus;
  }
no_bonus:
  bonus = 0;
have_bonus:
  {
    /* @casm loc=ax */ int16_t t = (int16_t)turn;
    /* @casm loc=cx */ int16_t d = period;
    /* @casm loc=dx */ int16_t b = bonus;
    b <<= 1;
    d -= b;
    divisor = d;
    {
      /* @casm loc=dx */ int16_t rem = t % d;
      /* @casm branch=near */ if (/* @casm form=or */ rem != 0) goto done;
    }
  }
  /* @casm branch=near */ if (euK_nation->tax_rate > 85) goto done;
  roll = random_in_range(1, 1000);
  {
    /* @casm loc=ax */ int16_t q = (int16_t)(/* @casm order=rtl */ crt_signed_long_divide_words(euK_nation->gold_lo, euK_nation->gold_hi, 100, 0));
    /* @casm loc=bx */ struct EuKNation *p = euK_nation;
    /* @casm loc=cx */ int16_t qq = q;
    /* @casm loc=ax */ int16_t r = p->tax_rate;
    {
      /* @casm loc=bx */ int16_t acc = europe_word_53d0;
      acc <<= 1;
      acc -= r;
      r = acc;
      acc <<= 2;
      acc += r;
      acc += qq;
      {
        /* @casm loc=si */ int16_t n = europe_nation_index;
        /* @casm form=sub-zero */ r = euK_nation_bias_9410[n];
      }
      acc += r;
      r = (int16_t)turn;
      {
        /* @casm loc=cx */ int16_t th = 30;
        r = r / th;
      }
      acc += r;
      roll += acc;
    }
  }
  {
    /* @casm loc=bl */ uint8_t d8 = difficulty;
    {
      /* @casm loc=bx form=sub-zero */ uint16_t d = d8;
      (/* @casm order=rtl */ draw_related_18628(0, europe_difficulty_palette_ids[d]));
    }
  }
  draw_display_viewport_inner_18606(1, (uint8_t far *)&Player[europe_nation_index]);
  if (roll >= 100) goto try_ordinal;
  amount = random_in_range(2, 5);
  {
    /* @casm loc=ax */ int16_t r = euK_nation->tax_rate;
    if (r > amount) {
      r = amount;
    }
    amount = r;
    /* @casm branch=near */ if (/* @casm form=or */ r <= 0) goto done;
  }
  amount = -amount;
  crt_strcpy(text_buffer, euK_str_113f);
  {
    /* @casm loc=ax */ int16_t c = euK_last_country_53a8;
    /* @casm form=dec */ --c;
    (/* @casm form=shared-call order=rtl */ ovl_24_thunk_0422(europe_str_game_087c, euK_str_countries_114b, c));
  }
  draw_display_viewport_inner_18606(2, (uint8_t far *)euTax_scratch);
  goto to_finish;
to_finish:
  /* @casm branch=near */ goto finish;
try_ordinal:
  if (roll >= 650) goto try_country;
  if (euK_tax_raise_events_53a7 >= 30) goto try_country;
  amount = 1;
  crt_strcpy(text_buffer, euK_str_1155);
  {
    /* @casm loc=ax */ int16_t c = euK_tax_raise_events_53a7;
    /* @casm form=inc */ ++c;
    if (c < 1) {
      c = 1;
    }
    {
      int8_t b = (int8_t)c;
      euK_tax_raise_events_53a7 = b;
      c = b;
    }
    /* @casm form=dec */ --c;
    (/* @casm form=shared-call order=rtl */ ovl_24_thunk_0422(europe_str_game_087c, euK_str_ordinal_115e, c));
  }
  draw_display_viewport_inner_18606(2, (uint8_t far *)euTax_scratch);
  goto to_finish;
try_country:
  if (roll >= 950) goto try_navy;
  amount = 2;
  crt_strcpy(text_buffer, euK_str_1166);
pick:
  country = random_in_range(1, 8);
  {
    /* @casm loc=ax */ int16_t c = euK_last_country_53a8;
    if (c == country) goto pick;
  }
  {
    uint8_t b = (uint8_t)country;
    euK_last_country_53a8 = (int8_t)b;
  }
  {
    /* @casm loc=ax */ int16_t c = country;
    /* @casm form=dec */ --c;
    (/* @casm form=shared-call order=rtl */ ovl_24_thunk_0422(europe_str_game_087c, euK_str_countries_116e, c));
  }
  draw_display_viewport_inner_18606(2, (uint8_t far *)euTax_scratch);
  goto to_finish;
try_navy:
  if (roll >= 1100) goto try_stamp;
  amount = random_in_range(3, 4);
  (/* @casm form=shared-call order=rtl */ crt_strcpy(text_buffer, euK_str_kingnavact_1178));
  /* @casm pad=nop */ goto finish;
try_stamp:
  amount = random_in_range(5, 8);
  {
    int16_t off = europe_nation_index * 0x34;
    off += 0x5426;
    draw_display_viewport_inner_18606(2, dos_make_far_ptr(dos_get_ds(), off));
  }
  (/* @casm form=shared-call order=rtl */ crt_strcpy(text_buffer, euK_str_kingstampact_1183));
finish:
  {
    /* @casm loc=ax */ int16_t a = amount;
    /* @casm loc=bx */ struct EuKNation *p = euK_nation;
    p->tax_event_amount = a;
    euK_show_tax_event(text_buffer, a);
  }
  result = 1;
done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef __CASM__
/* @casm-mem addr=0x84FC */
extern struct EuUnrestNation *euU_nation;
#else
#define euU_nation (((struct EuUnrestNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuUnrestNation {
  uint8_t flags;
  uint8_t tax_rate;
  uint8_t recruit[3];
  uint8_t reserved_05[41];
  int16_t crosses;
  int16_t crosses_needed;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuUnrestProfession {
  uint16_t name;
  uint8_t reserved_02[6];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8EA4 */
extern struct EuUnrestProfession euU_professions[];
#else
#define euU_professions (((struct EuUnrestProfession *)(void *)(g_dos_ds + 0x8EA4)))
#endif
#ifdef __CASM__
/* @casm-stub addr=0x62E6 seg=0x0000 cc=far-caller */
extern int16_t euU_count_crosses(int16_t nation, int16_t *delta);
#else
#define euU_count_crosses europe_routine_584a
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x08BC cc=far-caller */
extern int16_t euU_chain_capability(int16_t unit, int16_t query);
#else
#define euU_chain_capability get_unit_type_capability
#endif

/* End-of-turn European processing: market drift, crosses/immigration, and King events. */
/* @casm-func addr=0x5E52 seg=0x0000 size=466 cc=far-caller save-regs=si locals="int16_t recruit_slot, int16_t needed, int16_t profession, int16_t unit, int16_t delta" label=ovl_04_thunk_1A90 */
void handle_colonial_unrest(int16_t nation_index) {
  int16_t recruit_slot, needed, profession, unit, delta;
  /* @casm branch=near */ if ((europe_byte_5382 & 1) != 0) goto done;
  (europe_call_ovl_04_thunk_0582_62be(nation_index));
  euF_wait_key(euF_key_wait_83a6);
  {
    /* @casm loc=bx */ struct EuUnrestNation *nation = euU_nation;
    nation->flags &= 223;
  }
  (europe_call_ovl_04_thunk_1CBC_636d(0, -1));
  {
    /* @casm loc=ax */ int16_t threshold = (/* @casm order=rtl */ euU_count_crosses(europe_nation_index, &delta));
    needed = threshold;
    /* @casm loc=bx */ struct EuUnrestNation *nation = euU_nation;
    nation->crosses_needed = threshold;
    /* @casm loc=cx */ int16_t accumulated = delta;
    nation->crosses += accumulated;
    accumulated = nation->crosses;
    if (/* @casm form=or */ accumulated < 0) {
      /* @casm form=sub-zero */ accumulated = 0;
    }
    nation->crosses = accumulated;
    /* @casm branch=near */ if (accumulated <= threshold) goto king_events;
  }
  if (nation_index >= 4) goto check_father;
  if (Player[nation_index].control != 0) goto check_father;
  set_word_009A(2);
  if (audio_paused != 0) goto check_father;
  set_music_track_with_notify(2);
check_father:
  if (/* @casm form=or */ get_nation_bit_flag(nation_index, 20) == 0) goto normal_recruit;
  (europe_call_ovl_04_thunk_1D2C_6395(0, 1));
  /* @casm branch=near */ goto check_dock;
normal_recruit:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    /* @casm loc=bx */ struct EuUnrestNation *nation = euU_nation;
    nation->crosses = zero;
    /* @casm loc=ax */ int16_t result = (/* @casm order=rtl stage=after-push */ random_in_range(zero, 2));
    recruit_slot = result;
    nation = euU_nation;
    /* @casm loc=si */ int16_t slot = result;
    profession = (uint16_t)nation->recruit[slot];
    {
      /* @casm loc=ax */ uint16_t mode = (((uint16_t)europe_byte_538e & 3));
      mode = (mode < 1);
      mode = (europe_call_ovl_04_thunk_1AFC_62d2(mode));
      uint8_t recruit = (uint8_t)mode;
      nation = euU_nation;
      nation->recruit[slot] = recruit;
    }
    result = (europe_call_ovl_04_thunk_1B26_62e1(profession));
    unit = result;
    /* @casm branch=near */ if (/* @casm form=or */ result < 0) goto check_dock;
    relink_unit_to_chain_head(result);
  }
  if (nation_index >= 4) goto dock_arrived;
  if (Player[nation_index].control != 0) goto dock_arrived;
  if (profession == PROF_FREE_COLONIST_ALT) {
    profession = PROF_FREE_COLONIST;
  }
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, europe_word_table_838c[nation_index]));
  (/* @casm order=rtl */ draw_related_18628(1, euU_professions[profession].name));
  europe_ovl_23_thunk_0652(0x1190, 4);
  if ((europe_byte_5382 & 0x80) == 0) goto dock_arrived;
  if ((europe_byte_5387 & 1) != 0) goto dock_arrived;
  europe_ovl_23_thunk_0652(0x1197, 0);
  europe_byte_5387 |= 1;
dock_arrived:
  {
    /* @casm loc=bx */ struct EuUnrestNation *nation = euU_nation;
    nation->flags |= 64;
  }
check_dock:
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto king_events;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto king_events;
  {
    /* @casm loc=ax */ int16_t tile = europe_nation_index;
    /* @casm loc=dx */ int16_t y = tile;
    y -= 20;
    tile = y;
    if (/* @casm form=or */ (/* @casm order=rtl stage=before-push */ euU_chain_capability(unit = find_unit_at_tile(tile, y), 14)) == 0) goto king_events;
    europe_word_014c = 1;
  }
king_events:
  if (/* @casm form=or */ (europe_call_ovl_04_thunk_1B7A_62fa()) != 0) goto done;
  (europe_call_ovl_04_thunk_1C84_6359());
done:
  return;
}

#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuLNation {
  uint8_t flags;
  uint8_t tax_rate;
  uint8_t b02;
  uint8_t b03;
  uint8_t b04;
  uint8_t b05;
  uint8_t b06;
  uint8_t bytes_07[5];
  uint16_t w0c;
  uint16_t w0e;
  uint16_t w10;
  uint16_t w12;
  uint8_t b14;
  uint8_t reserved_15;
  uint16_t w16;
  uint8_t b18;
  uint8_t b19;
  uint8_t b1a;
  uint8_t bytes_1b[3];
  uint16_t w1e;
  uint16_t w20;
  uint16_t w22;
  uint16_t w24;
  uint16_t w26;
  uint16_t w28;
  uint16_t gold_lo;
  uint16_t gold_hi;
  uint16_t w2e;
  uint8_t reserved_30[16];
  uint8_t b40[4];
  uint8_t b44;
  uint8_t b45;
  uint16_t w46;
  uint8_t b48;
  uint8_t b49;
  uint16_t w4a;
  uint8_t reserved_4c[16];
  uint16_t w5c[16];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuLRow {
  uint8_t reserved_00[124];
  uint16_t a_lo;
  uint16_t a_hi;
  uint8_t reserved_80[60];
  uint16_t b_lo;
  uint16_t b_hi;
  uint8_t reserved_c0[60];
  uint16_t c_lo;
  uint16_t c_hi;
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuLNationTable {
  uint8_t reserved_00[76];
  uint8_t prices[16];
  uint8_t reserved_5c[224];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifndef __CASM__
#pragma pack(push, 1)
#endif
struct EuLRange {
  int8_t lo;
  int8_t hi;
  uint8_t reserved_02[7];
};
#ifndef __CASM__
#pragma pack(pop)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x84FC note="Selected Nation record pointer (reset view)." */
extern struct EuLNation *euL_nation;
#else
#define euL_nation (((struct EuLNation *)(void *)casm_native_ds_ptr(CASM_DS_U16(0x84FC))))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8808 note="Nation records, stride 316; +0x4C 16 per-good bytes." */
extern struct EuLNationTable euL_nations[];
#else
#define euL_nations (((struct EuLNationTable *)(void *)((uint8_t *)(void *)Nation)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x96FC note="Per-good initial price range low byte, stride 9." */
extern int8_t euL_range_lo[];
#else
#define euL_range_lo (((int8_t *)(void *)(g_dos_ds + 0x96FC)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x96FD note="Per-good initial price range high byte, stride 9." */
extern int8_t euL_range_hi[];
#else
#define euL_range_hi (((int8_t *)(void *)(g_dos_ds + 0x96FD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8854 note="Nation[0].prices (+0x4C), stride 316." */
extern uint8_t euL_prices_8854[];
#else
#define euL_prices_8854 (((uint8_t *)(void *)(((uint8_t *)(void *)Nation) + 0x4C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x543F note="Player[0].control, stride 0x34." */
extern uint8_t euL_player_control_543f[];
#else
#define euL_player_control_543f (((uint8_t *)(void *)(((uint8_t *)(void *)Player) + 0x31)))
#endif

/* Initialize all 4 European nations' economic state, dock recruits, and starting market prices. */
/* @casm-func addr=0x6024 seg=0x0000 size=666 cc=far-caller save-regs=si locals="int16_t roll, int16_t value, int16_t nation, int16_t j, int16_t k, uint8_t reserved_0c[2]" label=ovl_04_thunk_1B6C */
void europe_routine_6024(void) {
  int16_t roll, value, nation, j, k;
  uint8_t reserved_0c[2];
  /* @casm loc=ax */ int16_t z;
  /* @casm loc=bx */ struct EuLNation *p;
  euF_wait_key(euF_key_wait_83a6);
  nation = 0;
  /* @casm branch=near pad=nop */ goto nation_test;
easy:
  if (difficulty != 1) goto reset;
  p = euL_nation;
  p->gold_lo = 300;
store_hi:
  p->gold_hi = z;
reset:
  p = euL_nation;
  p->b14 = 0;
  p->w12 = 0xffff;
  (/* @casm order=rtl */ crt_memset_and_labs(/* @casm form=lea */ (p->bytes_07), (p->w10 = (p->w0e = (p->w0c = z))), 4));
  p = euL_nation;
  p->w2e = 0;
  p->w4a = 0;
  {
    /* @casm form=sub-zero */ uint8_t zb = 0;
    p->b49 = zb;
    p->b48 = zb;
  }
  {
    uint8_t r = (uint8_t)random_in_range(1, 32);
    p = euL_nation;
    p->b44 = r;
  }
  z = random_in_range(0, 31);
  p = euL_nation;
  p->b45 = (uint8_t)z;
  p = euL_nation;
  p->b18 = 0;
  (/* @casm order=rtl */ crt_memset_and_labs(/* @casm form=lea */ (p->bytes_1b), (p->w46 = (z -= z)), 2));
  p = euL_nation;
  p->w20 = 0;
  {
    /* @casm form=sub-zero */ uint8_t zb = 0;
    p->b19 = zb;
    p->b1a = zb;
    p->w1e = 0;
    p->tax_rate = zb;
  }
  {
    uint8_t v;
    if (difficulty < 4) goto low_rank;
    v = 0x1a;
    goto have_rank;
low_rank:
    v = 0x19;
have_rank:
    p = euL_nation;
    p->b02 = v;
  }
  {
    uint8_t v;
    {
      /* @casm loc=ax */ int16_t arg;
      if (difficulty >= 3) goto hard;
      arg = 1;
      /* @casm pad=nop */ goto have_arg;
hard:
      /* @casm form=sub-zero */ arg = 0;
have_arg:
      v = (uint8_t)europe_call_ovl_04_thunk_1AFC_62d2(arg);
    }
    p = euL_nation;
    p->b03 = v;
  }
  {
    uint8_t v = (uint8_t)europe_call_ovl_04_thunk_1AFC_62d2(1);
    p = euL_nation;
    p->b04 = v;
  }
  if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto not_human;
  if (Player[europe_nation_index].control != PLAYER_CONTROL_HUMAN) goto not_human;
  if (difficulty != 0) goto check_one;
  p = euL_nation;
  p->b02 = 13;
  /* @casm pad=nop */ goto boost;
check_one:
  if (difficulty != 1) goto not_human;
  p = euL_nation;
boost:
  p->b03 = 0;
  p->b04 = 22;
not_human:
  if (europe_nation_index == 2) {
    p = euL_nation;
    p->b02 = 24;
  }
  p = euL_nation;
  /* @casm form=sub-zero */ z = 0;
  p->w24 = z;
  p->w22 = z;
  p->w28 = z;
  p->w26 = z;
  {
    /* @casm form=sub-zero */ uint8_t zb = 0;
    p->b05 = zb;
    p->b06 = zb;
  }
  /* @casm form=sub-zero */ z = 0;
  p->w16 = z;
  k = z;
  /* @casm loop=bottom-test */ while (k < 16) {
    {
      /* @casm loc=si */ int16_t w = k;
      w <<= 1;
      p = euL_nation;
      *(uint16_t *)((uint8_t *)p + w + 0x5c) = 0;
    }
    {
      z = k;
      z <<= 2;
      {
        /* @casm loc=bx */ struct EuLRow *row = (struct EuLRow *)((uint8_t *)p + z);
        /* @casm form=sub-zero */ z = 0;
        row->a_hi = z;
        row->a_lo = z;
        row->b_hi = z;
        row->b_lo = z;
        row->c_hi = z;
        row->c_lo = z;
      }
    }
    /* @casm form=inc */ ++k;
  }
  j = z;
  /* @casm loop=bottom-test */ while (j < 4) {
    p = euL_nation;
    {
      /* @casm loc=si */ int16_t w = j;
      p->b40[w] = 0;
    }
    /* @casm form=inc */ ++j;
  }
  /* @casm form=inc */ ++nation;
nation_test:
  if (nation >= 4) goto prices;
  europe_call_ovl_04_thunk_0582_62be(nation);
  p = euL_nation;
  p->flags = 0;
  /* @casm form=sub-zero */ z = 0;
  p->gold_hi = z;
  p->gold_lo = z;
  /* @casm branch=near */ if (europe_nation_index >= EUROPEAN_NATION_COUNT) goto reset;
  {
    /* @casm loc=si */ int16_t off = europe_nation_index * 0x34;
    /* @casm branch=near */ if (euL_player_control_543f[off] != 0) goto reset;
  }
  /* @casm branch=near */ if (difficulty != 0) goto easy;
  p->gold_lo = 1000;
  /* @casm branch=near pad=nop */ goto store_hi;
prices:
  k = 0;
  /* @casm pad=nop */ goto good_test;
nation_next:
  /* @casm form=inc */ ++nation;
nation_inner_test:
  if (nation >= 4) goto good_next;
  {
    uint8_t v = (uint8_t)value;
    /* @casm loc=si */ int16_t off = nation * 0x13c;
    /* @casm loc=bx */ int16_t g = k;
    euL_prices_8854[off + g] = v;
  }
  goto nation_next;
good_next:
  /* @casm form=inc */ ++k;
good_test:
  if (k >= 16) goto finish;
  {
    /* @casm loc=bx */ int16_t g = k;
    /* @casm loc=ax */ int16_t a = g;
    g <<= 3;
    g += a;
    {
      /* @casm loc=cx */ int16_t lo;
      a = euL_range_lo[g];
      lo = a;
      a = euL_range_hi[g];
      a -= lo;
      {
        /* @casm loc=si */ int16_t s = g;
        roll = (/* @casm order=rtl stage=after-push */ random_in_range(0, a));
        a = euL_range_lo[s];
        a += roll;
        value = a;
      }
    }
  }
  nation = 0;
  /* @casm pad=nop */ goto nation_inner_test;
finish:
  nation = 0;
  do {
    europe_call_ovl_04_thunk_0582_62be(nation);
    europe_call_ovl_04_thunk_1CBC_636d(1, -1);
    /* @casm form=inc */ ++nation;
  } while (nation < 4);
}
/* @casm-thunk target=0x181f:0x582 label=veneer_select_europe_nation */
/* @casm-thunk target=0x191f:0x9ea label=veneer_get_europe_discounted_commodity_price */
/* @casm-thunk target=0x191f:0xa2e label=veneer_calculate_europe_trade_value */
/* @casm-thunk target=0x191f:0xae0 label=veneer_handle_tax_options */
/* @casm-thunk target=0x191f:0xafc label=veneer_roll_immigrant_profession */
/* @casm-thunk target=0x191f:0xb0a label=veneer_erase_europe_cursor */
/* @casm-thunk target=0x191f:0xb18 label=veneer_wait_europe_timer */
/* @casm-thunk target=0x191f:0xb26 label=veneer_create_europe_unit */
/* @casm-thunk target=0x191f:0xb34 label=veneer_compute_immigration_crosses */
/* @casm-thunk target=0x191f:0xb42 label=veneer_purchase_commodity */
/* @casm-thunk target=0x191f:0xb50 label=veneer_show_timed_status */
/* @casm-thunk target=0x191f:0xb5e label=veneer_compute_cargo_hold_rect */
/* @casm-thunk target=0x191f:0xb7a label=veneer_handle_king_events */
/* @casm-thunk target=0x191f:0xb88 label=veneer_confirm_departure */
/* @casm-thunk target=0x191f:0xb96 label=veneer_append_unit_type_to_dialog */
/* @casm-thunk target=0x191f:0xba4 label=veneer_handle_dock_mouse */
/* @casm-thunk target=0x191f:0xbb2 label=veneer_confirm_europe_purchase */
/* @casm-thunk target=0x191f:0xbc0 label=veneer_draw_sea_lanes */
/* @casm-thunk target=0x191f:0xbce label=veneer_handle_king_tax */
/* @casm-thunk target=0x191f:0xbdc label=veneer_show_status_phrase */
/* @casm-thunk target=0x191f:0xbea label=veneer_update_europe_unit_selection */
/* @casm-thunk target=0x191f:0xbf8 label=veneer_handle_harbor_mouse */
/* @casm-thunk target=0x191f:0xc06 label=veneer_request_boycott_relief */
/* @casm-thunk target=0x191f:0xc14 label=veneer_record_purchase */
/* @casm-thunk target=0x191f:0xc22 label=veneer_preview_trade_price */
/* @casm-thunk target=0x191f:0xc30 label=veneer_compute_dock_slot_rect */
/* @casm-thunk target=0x191f:0xc3e label=veneer_get_europe_adjusted_commodity_price */
/* @casm-thunk target=0x191f:0xc4c label=veneer_handle_market_mouse */
/* @casm-thunk target=0x191f:0xc5a label=veneer_hit_test_region */
/* @casm-thunk target=0x191f:0xc68 label=veneer_compute_ship_slot_rect */
/* @casm-thunk target=0x191f:0xc76 label=veneer_refresh_unit_counts */
/* @casm-thunk target=0x191f:0xc84 label=veneer_handle_king_new_war */
/* @casm-thunk target=0x191f:0xc92 label=veneer_handle_king_tax_change */
/* @casm-thunk target=0x191f:0xca0 label=veneer_handle_keyboard */
/* @casm-thunk target=0x191f:0xcae label=veneer_handle_ship_mouse */
/* @casm-thunk target=0x191f:0xcbc label=veneer_update_europe_market_prices */
/* @casm-thunk target=0x191f:0xcca label=veneer_show_europe_transaction_dialog */
/* @casm-thunk target=0x191f:0xcd8 label=veneer_is_commodity_boycotted */
/* @casm-thunk target=0x191f:0xce6 label=veneer_copy_europe_display_rect */
/* @casm-thunk target=0x191f:0xcf4 label=veneer_handle_sea_lane_mouse */
/* @casm-thunk target=0x191f:0xd02 label=veneer_sell_commodity */
/* @casm-thunk target=0x191f:0xd10 label=veneer_draw_europe_background */
/* @casm-thunk target=0x191f:0xd1e label=veneer_show_europe_ship_options */
/* @casm-thunk target=0x191f:0xd2c label=veneer_show_europe_trade_confirmation */
/* @casm-thunk target=0x191f:0xd3a label=veneer_format_europe_unit_details */
/* @casm-thunk target=0x191f:0xd48 label=veneer_handle_command_mouse */
/* @casm-thunk target=0x191f:0xd56 label=veneer_draw_dock_unit */
/* @casm-thunk target=0x191f:0xd64 label=veneer_greet_king */
/* @casm-thunk target=0x191f:0xd72 label=veneer_drag_commodity */
/* @casm-thunk target=0x191f:0xd80 label=veneer_find_nth_europe_ship */
/* @casm-thunk target=0x191f:0xd8e label=veneer_load_purchased_cargo */
/* @casm-thunk target=0x191f:0xd9c label=veneer_draw_inbound_lane */
/* @casm-thunk target=0x191f:0xdaa label=veneer_show_dock_unit_details */
/* @casm-thunk target=0x191f:0xdb8 label=veneer_show_drag_hint */
/* @casm-thunk target=0x191f:0xdc6 label=veneer_unload_sold_cargo */
/* @casm-thunk target=0x191f:0xdd4 label=veneer_composite_display */
/* @casm-thunk target=0x191f:0xde2 label=veneer_draw_dock_panel */
/* @casm-thunk target=0x191f:0xdf0 label=veneer_draw_europe_unit_slots */
/* @casm-thunk target=0x191f:0xdfe label=veneer_refresh_europe_display */
/* @casm-thunk target=0x191f:0xe0c label=veneer_find_nth_europe_land_unit */
/* @casm-thunk target=0x191f:0xe1a label=veneer_clear_europe_drag_on_click */
/* @casm-thunk target=0x191f:0xe28 label=veneer_show_arming_options */
/* @casm-thunk target=0x191f:0xe36 label=veneer_transfer_ship_cargo */
/* @casm-thunk target=0x191f:0xe44 label=veneer_blink_selection */
/* @casm-thunk target=0x191f:0xe52 label=veneer_drag_ship */
/* @casm-thunk target=0x191f:0xe60 label=veneer_route_mouse_event */
/* @casm-thunk target=0x191f:0xe6e label=veneer_prepare_europe_message_area */
/* @casm-thunk target=0x191f:0xe7c label=veneer_draw_outbound_lane */
/* @casm-thunk target=0x191f:0xe8a label=veneer_advance_europe_text_position */
/* @casm-thunk target=0x191f:0xe98 label=veneer_handle_cargo_mouse */
/* @casm-thunk target=0x191f:0xea6 label=veneer_drag_land_unit */
/* @casm-thunk target=0x191f:0xeb4 label=veneer_blit_message_area */

/* Advance a 16-bit LFSR word right by one bit with XOR feedback when bit 0 shifts out. */
/* @casm-func addr=0x6426 seg=0x0000 size=24 cc=far-caller locals="int16_t input_word" label=ovl_04_thunk_1EDA */
int16_t shift_word_with_feedback(uint16_t *input_word_ptr, int16_t feedback_mask) {
  int16_t input_word;
  /* @casm loc=bx */ uint16_t *ptr = input_word_ptr;
  /* @casm loc=ax */ uint16_t shifted_word;
  uint16_t bit;
  shifted_word = *ptr;
  input_word = shifted_word;
  shifted_word = input_word;
  bit = shifted_word & 1; shifted_word >>= 1;
  if (bit) {
    shifted_word ^= feedback_mask;
  }
  return shifted_word;
}
/* @casm-pad bytes=2 byte=0x00 */
