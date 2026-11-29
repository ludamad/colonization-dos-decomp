/* Standalone polymorphic C99 source for ovl_29.c (fatal diagnostics & error reporting).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2 and clean on 64-bit Clang. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* @casm-mem addr=0x257C */
extern uint8_t ovl29_warn_general[11];
/* @casm-mem addr=0x2587 */
extern uint8_t ovl29_warn_special[11];
/* @casm-mem addr=0x246A */
extern uint8_t ovl29_lookup_mode[3];
/* @casm-stub addr=0x046B seg=0x0000 cc=far-caller reg-args=bx */
extern void ovl29_print_warning_file(uint8_t *filename);
/* @casm-mem addr=0x24CF */
extern uint8_t ovl29_error_prefix[8];
/* @casm-mem addr=0x24D7 */
extern uint8_t ovl29_module_prefix[14];
/* @casm-mem addr=0x24E5 */
extern uint8_t ovl29_data_prefix[9];
/* @casm-mem addr=0x24EE */
extern uint8_t ovl29_separator[2];
/* @casm-stub addr=0x1A1F:0x0F26 cc=far-callee reg-args=ax */
extern void ovl29_write_diagnostic(uint16_t append_newline, uint8_t far *text);
/* @casm-mem addr=0x2478 */
extern uint8_t ovl29_additional_error_text[1];
/* @casm-mem addr=0x2527 */
extern uint8_t ovl29_blank_report_line[2];
/* @casm-mem addr=0x257A */
extern uint8_t ovl29_blank_warning_line[2];
/* @casm-mem addr=0x24CB */
extern uint8_t ovl29_line_delimiter[4];
/* @casm-mem addr=0x24C8 */
extern uint8_t ovl29_report_mode[3];
/* @casm-mem addr=0x2592 */
extern uint8_t ovl29_errors_db[11];
/* @casm-mem addr=0x259D */
extern uint8_t ovl29_modules_db[12];
/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ovl29_open_diagnostic_stream(uint8_t *mode, uint8_t far *filename);
/* @casm-stub addr=0x0D1D:0x0916 cc=far-caller */
extern uint8_t *ovl29_format_long_into_buffer(uint32_t value, uint8_t *buffer, int16_t radix);
/* @casm-stub addr=0x181F:0x04DE cc=far-caller */
extern void ovl29_set_shutdown_hook(int16_t hook);
/* @casm-stub addr=0x181F:0x05C4 cc=far-caller */
extern void ovl29_set_mouse_mode(int16_t active, int16_t mode);
/* @casm-stub addr=0x181F:0x08BC cc=far-caller */
extern int16_t ovl29_read_stack_indicator(void);
/* @casm-stub addr=0x0466 seg=0x0000 cc=far-caller */
extern void ovl29_shutdown_video_thunk(void);
/* @casm-stub addr=0x191F:0x027A cc=far-caller */
extern uint32_t ovl29_max_available_memory(void);
/* @casm-mem addr=0x2472 */
extern void (far *ovl29_cleanup_callback)(void);
/* @casm-mem addr=0x2474 */
extern uint16_t ovl29_cleanup_segment;
/* @casm-mem addr=0x2472 */
extern uint16_t ovl29_cleanup_offset;
/* @casm-mem addr=0x246E */
extern void (far *ovl29_final_callback)(void);
/* @casm-mem addr=0x2470 */
extern uint16_t ovl29_final_segment;
/* @casm-mem addr=0x246E */
extern uint16_t ovl29_final_offset;

enum Ovl29Const {
  OVL29_STATUS_OK = 0,
  OVL29_STATUS_ERR = 1,
  OVL29_LOOKUP_READ_MAX = 36,
  OVL29_REPORT_READ_MAX = 79,
  OVL29_DELIMITER_LEN = 3,
  OVL29_DIAG_APPEND_NEWLINE = 1,
  OVL29_MOUSE_DISABLE = 0,
  OVL29_ERR_SPECIAL_WARNING = -20,
  OVL29_FATAL_EXIT_CODE = 3
};

static inline void ovl29_emit_diag_line(uint8_t far *text) {
  (/* @casm form=far */ ovl29_write_diagnostic(OVL29_DIAG_APPEND_NEWLINE, text));
}

static inline void ovl29_append_and_emit_diag(uint8_t *message, uint8_t *value_text) {
  (/* @casm form=far */ crt_strcat(message, value_text));
  ovl29_emit_diag_line((uint8_t far *)message);
}

static inline void ovl29_format_decimal_word(int16_t value, uint8_t *buf) {
  (/* @casm form=far */ crt_format_word_into_buffer(value, buf, RADIX_DECIMAL));
}

static inline void ovl29_format_decimal_long_words(int16_t lo, int16_t hi, uint8_t *buf) {
  (/* @casm form=far */ crt_format_long_words_into_buffer(lo, hi, buf, RADIX_DECIMAL));
}

/* @casm-func addr=0x0000 seg=0x0000 size=164 cc=near-caller reg-args=dx,ax,bx spill-args=line_number,filename,destination save-regs=si locals="int8_t line[40], int16_t status, int16_t line_index, struct CrtStream *stream" label=loc_0000,.loc_0000 */
int16_t ovl29_lookup_error_text(int16_t line_number, uint8_t *filename, uint8_t *destination) {
  /* @casm frame=enter save=si ret=leave */
  int8_t line[40];
  int16_t status;
  int16_t line_index;
  struct CrtStream *stream;
  /* @casm loc=ax */ int16_t requested_line;
  /* @casm loc=si */ int16_t character_index;
  status = OVL29_STATUS_ERR;
  /* @casm loc=ax */ struct CrtStream *opened = (/* @casm form=lea */ ovl29_open_diagnostic_stream(ovl29_lookup_mode, (uint8_t far *)filename));
  stream = opened;
  if (/* @casm form=or */ opened == 0) goto cleanup;
  line_index = 1;
  /* @casm branch=short */ goto check_line;
next_line:
  /* @casm form=inc */ ++line_index;
check_line:
  requested_line = line_number;
  if (line_index > requested_line) goto trim_start;
  /* @casm loc=bx */ struct CrtStream *file = stream;
  if ((file->flags & CRT_FLAG_EOF) != 0) goto cleanup;
  if (/* @casm form=or */ (/* @casm form=far */ crt_fgets((uint8_t *)line, OVL29_LOOKUP_READ_MAX, file)) != 0) goto next_line;
  /* @casm branch=short pad=nop */ goto cleanup;
trim_start:
  line_index = 0;
  /* @casm branch=short pad=nop */ goto trim_test;
trim_body:
  character_index = line_index;
  if (line[character_index] >= ASCII_SPACE) goto trim_next;
  line[character_index] = ASCII_NUL;
trim_next:
  /* @casm form=inc */ ++line_index;
trim_test:
  if ((int16_t)(/* @casm form=far */ crt_near_string_length((uint8_t *)line)) > line_index) goto trim_body;
  (/* @casm form=far */ crt_strcpy(destination, (uint8_t *)line));
  status = OVL29_STATUS_OK;
cleanup:
  if (stream != 0) (/* @casm form=far */ file_close_impl(stream));
  return status;
}

/* @casm-mem addr=0x24F0 */
extern uint8_t ovl29_tried_to_allocate_prefix[19];
/* @casm-mem addr=0x2503 */
extern uint8_t ovl29_bytes_when_only_infix[18];
/* @casm-mem addr=0x2515 */
extern uint8_t ovl29_bytes_were_free_suffix[18];
/* @casm-mem addr=0x2529 */
extern uint8_t ovl29_recent_memory_check_prefix[27];
/* @casm-mem addr=0x2544 */
extern uint8_t ovl29_recent_dos_error_prefix[27];
/* @casm-mem addr=0x255F */
extern uint8_t ovl29_stack_use_indicator_prefix[27];
/* @casm-mem addr=0x2476 */
extern int16_t ovl29_min_report_severity;
/* @casm-mem addr=0x264F */
extern int8_t ovl29_has_alloc_failure;
/* @casm-mem addr=0x2652 */
extern int16_t ovl29_alloc_requested_lo;
/* @casm-mem addr=0x2654 */
extern int16_t ovl29_alloc_requested_hi;
/* @casm-mem addr=0x2656 */
extern int16_t ovl29_alloc_free_lo;
/* @casm-mem addr=0x2658 */
extern int16_t ovl29_alloc_free_hi;
/* @casm-mem addr=0x27AC */
extern int16_t ovl29_last_dos_error;

/* @casm-func addr=0x00A4 seg=0x0000 size=169 cc=far-caller reg-args=bx spill-args=filename save-regs=si locals="int8_t line[80], int16_t status, int16_t keep_reading, int16_t index, struct CrtStream *stream" label=ovl_29_thunk_2F1A pad-after=1 */
void ovl29_print_error_file(uint8_t *filename) {
  /* @casm frame=enter save=si ret=leave */
  int8_t line[80];
  int16_t status;
  int16_t keep_reading;
  int16_t index;
  struct CrtStream *stream;
  /* @casm loc=bx */ struct CrtStream *file;
  /* @casm loc=si */ int16_t character_index;
  status = OVL29_STATUS_ERR;
  /* @casm loc=ax */ struct CrtStream *opened = (/* @casm form=lea */ ovl29_open_diagnostic_stream(ovl29_report_mode, (uint8_t far *)filename));
  stream = opened;
  if (/* @casm form=or */ opened == 0) goto cleanup;
  keep_reading = 1;
read_loop:
  file = stream;
  if ((file->flags & CRT_FLAG_EOF) != 0) goto cleanup;
  if (/* @casm form=or */ (/* @casm form=far */ crt_fgets((uint8_t *)line, OVL29_REPORT_READ_MAX, file)) == 0) goto cleanup;
  index = 0;
  /* @casm branch=short pad=nop */ goto trim_test;
trim_body:
  character_index = index;
  if (line[character_index] >= ASCII_SPACE) goto trim_next;
  line[character_index] = ASCII_NUL;
trim_next:
  /* @casm form=inc */ ++index;
trim_test:
  if ((int16_t)(/* @casm form=far */ crt_near_string_length((uint8_t *)line)) > index) goto trim_body;
  /* @casm loc=ax */ int16_t delimiter_comparison = (/* @casm form=far */ crt_strncmp((uint8_t *)line, ovl29_line_delimiter, OVL29_DELIMITER_LEN));
  if (/* @casm form=or */ delimiter_comparison != 0) goto emit_line;
  keep_reading = delimiter_comparison;
  /* @casm branch=short pad=nop */ goto next_iter;
emit_line:
  ovl29_emit_diag_line((uint8_t far *)line);
next_iter:
  if (keep_reading != 0) goto read_loop;
cleanup:
  if (stream != 0) (/* @casm form=far */ file_close_impl(stream));
}

/* @casm-func addr=0x014E seg=0x0000 size=49 cc=far-caller label=ovl_29_thunk_03D4 pad-after=1 */
void ovl29_shutdown_video_and_timer(void) {
  /* @casm frame=bp ret=leave */
  if (/* @casm form=or */ (int16_t)get_keyboard_mode() != 0) {
    (/* @casm form=reset-sp */ ovl29_set_shutdown_hook(0));
    overlay_dispatch();
  }
  uninstall_timer_isr();
  (/* @casm form=reset-sp */ ovl29_set_mouse_mode(OVL29_MOUSE_DISABLE, BIOS_VIDEO_MODE_TEXT_80X25));
  bios_set_video_mode(BIOS_VIDEO_MODE_TEXT_80X25);
}

/* @casm-func addr=0x0180 seg=0x0000 size=590 cc=near-callee reg-args=bx,ax,dx spill-args=detail_text,module_text,error_text save-regs=di,si locals="uint8_t message[80], uint8_t *error_name" label=loc_0180,.loc_0180 */
void ovl29_report_fatal_error(uint8_t *error_text, uint8_t *module_text, uint8_t *detail_text, int16_t code, uint32_t memory_check, uint8_t *extra_text) {
  /* @casm frame=enter save=di,si ret=leave */
  uint8_t message[80];
  uint8_t *error_name;
  /* @casm loc=si */ uint8_t *module_name = module_text;
  /* @casm loc=di */ uint8_t *data_name = detail_text;
  error_name = error_text;
  (/* @casm form=far */ ovl29_shutdown_video_thunk());
  /* @casm branch=near */ if (code == OVL29_ERR_SPECIAL_WARNING) goto special_warning;
  (/* @casm form=far */ crt_strcpy(message, ovl29_error_prefix));
  (/* @casm form=far */ crt_strcat(message, error_name));
  (/* @casm form=far */ crt_strcat(message, ovl29_module_prefix));
  (/* @casm form=far */ crt_strcat(message, module_name));
  (/* @casm form=far */ crt_strcat(message, ovl29_data_prefix));
  (/* @casm form=far */ crt_strcat(message, data_name));
  (/* @casm form=far */ crt_strcat(message, ovl29_separator));
  (/* @casm form=far */ crt_strcat(message, extra_text));
  ovl29_emit_diag_line((uint8_t far *)message);
  if (/* @casm form=or */ (/* @casm form=far */ crt_near_string_length(ovl29_additional_error_text)) != 0) {
    ovl29_emit_diag_line((uint8_t far *)ovl29_additional_error_text);
  }
  if (ovl29_has_alloc_failure != 0) goto print_alloc_failure;
  /* @casm branch=near */ goto print_diagnostics;
print_alloc_failure:
  ovl29_format_decimal_long_words(ovl29_alloc_requested_lo, ovl29_alloc_requested_hi, detail_text);
  ovl29_format_decimal_long_words(ovl29_alloc_free_lo, ovl29_alloc_free_hi, extra_text);
  (/* @casm form=far */ crt_strcpy(message, ovl29_tried_to_allocate_prefix));
  (/* @casm form=far */ crt_strcat(message, detail_text));
  (/* @casm form=far */ crt_strcat(message, ovl29_bytes_when_only_infix));
  (/* @casm form=far */ crt_strcat(message, extra_text));
  (/* @casm form=far */ crt_strcat(message, ovl29_bytes_were_free_suffix));
  ovl29_emit_diag_line((uint8_t far *)message);
print_diagnostics:
  ovl29_emit_diag_line((uint8_t far *)ovl29_blank_report_line);
  (/* @casm form=far */ crt_strcpy(message, ovl29_recent_memory_check_prefix));
  (/* @casm form=far */ ovl29_format_long_into_buffer(memory_check, detail_text, RADIX_DECIMAL));
  ovl29_append_and_emit_diag(message, detail_text);
  (/* @casm form=far */ crt_strcpy(message, ovl29_recent_dos_error_prefix));
  ovl29_format_decimal_word(ovl29_last_dos_error, detail_text);
  ovl29_append_and_emit_diag(message, detail_text);
  (/* @casm form=far */ crt_strcpy(message, ovl29_stack_use_indicator_prefix));
  (/* @casm form=far order=rtl */ crt_format_word_into_buffer(ovl29_read_stack_indicator(), detail_text, RADIX_DECIMAL));
  ovl29_append_and_emit_diag(message, detail_text);
  ovl29_emit_diag_line((uint8_t far *)ovl29_blank_warning_line);
  /* @casm loc=bx form=lea */ uint8_t *warnings = ovl29_warn_general;
  /* @casm branch=short pad=nop */ goto print_warning;
special_warning:
  /* @casm form=lea */ warnings = ovl29_warn_special;
print_warning:
  (/* @casm form=far */ ovl29_print_warning_file(warnings));
  if (/* @casm order=rtl */ ovl29_cleanup_callback != 0) ovl29_cleanup_callback();
  if (/* @casm order=rtl */ ovl29_final_callback != 0) ovl29_final_callback();
  (/* @casm form=far */ crt_exit_normal(OVL29_FATAL_EXIT_CODE));
}

/* @casm-func addr=0x03CE seg=0x0000 size=152 cc=far-callee reg-args=bx,dx,ax spill-args=saved_bx,saved_dx,saved_ax save-regs=di,si locals="int16_t unused_slot, uint8_t detail_text[12], uint8_t extra_text[12], uint8_t error_text[40], uint8_t module_text[40]" label=ovl_29_thunk_0772 */
void ovl29_format_and_report_error(int16_t saved_bx, int16_t saved_dx, int16_t saved_ax, int16_t extra_lo, int16_t extra_hi, int16_t detail_lo, int16_t detail_hi) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t unused_slot;
  uint8_t detail_text[12];
  uint8_t extra_text[12];
  uint8_t error_text[40];
  uint8_t module_text[40];
  /* @casm loc=di */ int16_t module_index = saved_bx;
  /* @casm loc=si */ int16_t error_code = saved_ax;
  unused_slot = 0;
  /* @casm loc=ax form=moffs */ int16_t threshold = ovl29_min_report_severity;
  if (saved_dx < threshold) goto done;
  ovl29_format_decimal_word(error_code, error_text);
  ovl29_format_decimal_word(module_index, module_text);
  ovl29_format_decimal_long_words(detail_lo, detail_hi, detail_text);
  ovl29_format_decimal_long_words(extra_lo, extra_hi, extra_text);
  /* @casm loc=dx */ int16_t lookup_index = error_code;
  /* Two's-complement negate error_code (1-based lookup line index). */
  lookup_index = ~lookup_index;
  /* @casm form=inc */ ++lookup_index;
  /* @casm loc=bx */ uint8_t *err_dest = error_text;
  (/* @casm form=lea */ ovl29_lookup_error_text(lookup_index, ovl29_errors_db, err_dest));
  /* @casm loc=dx */ int16_t mod_num = module_index;
  /* @casm loc=bx */ uint8_t *mod_dest = module_text;
  (/* @casm form=lea */ ovl29_lookup_error_text(mod_num, ovl29_modules_db, mod_dest));
  (/* @casm order=rtl */ ovl29_report_fatal_error(error_text, module_text, detail_text, error_code, ovl29_max_available_memory(), extra_text));
done:
  return;
}

#ifdef __CASM__
/* @casm-thunk target=0x181f:0x03d4 label="loc_0466,.loc_0466" */
/* @casm-thunk target=0x1a1f:0x0f1a label="loc_046B,.loc_046B" */
#endif
