/* Standalone polymorphic C99 source for ovl_24.c (text resource file parser).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2 and clean on 64-bit Clang. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* @casm-stub addr=0x181F:0x0018 cc=far-caller */
extern void ovl24_add_text_entry(uint8_t far *text);
/* @casm-stub addr=0x1A1F:0x0B3A cc=far-caller reg-args=bx */
extern uint16_t ovl24_parse_numeric_token(uint8_t *token);
/* @casm-stub addr=0x1A1F:0x0A94 cc=far-callee */
extern void ovl24_append_extension(uint8_t far *extension, uint8_t far *filename);
/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ovl24_open_formatted_filename(uint8_t *mode, uint8_t far *filename);
/* @casm-mem addr=0x2016 */
extern uint8_t ovl24_record_extension[4];
/* @casm-mem addr=0x201A */
extern uint8_t ovl24_record_open_mode[2];
/* @casm-mem addr=0x833C */
extern uint8_t ovl24_line_buffer[80];
/* @casm-mem addr=0xA5B8 */
extern uint8_t ovl24_token_buffer[80];
/* @casm-mem addr=0xA608 */
extern uint8_t *ovl24_text_cursor;
/* @casm-stub addr=0x023E seg=0x0000 cc=far-caller */
extern uint8_t *ovl24_next_line_trampoline(void);
/* @casm-stub addr=0x0243 seg=0x0000 cc=far-caller */
extern int16_t ovl24_seek_record_trampoline(uint8_t *filename, uint8_t *record_name);
/* @casm-stub addr=0x0248 seg=0x0000 cc=far-caller */
extern void ovl24_close_trampoline(void);
/* @casm-stub addr=0x024D seg=0x0000 cc=far-caller */
extern uint8_t *ovl24_next_token_trampoline(void);
/* @casm-mem addr=0x2014 */
extern struct CrtStream *ovl24_text_stream;

enum Ovl24Const {
  OVL24_STATUS_OK = 0,
  OVL24_STATUS_ERR = 1,
  OVL24_RECORD_PREFIX_CHAR = 0x40,
  OVL24_TOKEN_SEPARATOR = 0x2C,
  OVL24_UNDERSCORE_CHAR = 0x5F
};

static inline void ovl24_normalize_line(uint8_t *buf) {
  find_and_truncate_at_newline(buf);
  strip_leading_whitespace(buf);
}

static inline void ovl24_advance_cursor_to_line_end(void) {
  ovl24_text_cursor = ovl24_line_buffer + (/* @casm form=far */ crt_near_string_length(ovl24_line_buffer));
}

/* @casm-func addr=0x0000 seg=0x0000 size=26 cc=far-caller no-prologue label=ovl_24_thunk_1FB8 */
void ovl24_close_text_stream(void) {
  if (ovl24_text_stream != 0) {
    (/* @casm form=far */ file_close_impl(ovl24_text_stream));
    ovl24_text_stream = 0;
  }
  return;
}

/* @casm-func addr=0x001A seg=0x0000 size=236 save-regs=di,si locals="int16_t status, uint8_t marker[80], uint8_t path[80]" label=ovl_24_thunk_1928 */
int16_t ovl24_seek_record(uint8_t *filename, uint8_t *record_name) {
  /* @casm frame=enter save=di,si */
  int16_t status;
  uint8_t marker[80];
  uint8_t path[80];
  /* @casm loc=si */ uint8_t *file_si = filename;
  /* @casm loc=si */ uint16_t search_state;
  status = OVL24_STATUS_ERR;
  /* @casm loc=di form=sub-zero */ int16_t retry = 0;
  marker[0] = OVL24_RECORD_PREFIX_CHAR;
  marker[1] = ASCII_NUL;
  (/* @casm order=rtl */ crt_strcat(marker, record_name));
  crt_strupr(marker);
  if (/* @casm form=or */ file_si == 0) goto continue_stream;
  (/* @casm form=far */ ovl24_close_trampoline());
  (/* @casm order=rtl */ crt_strcpy(path, file_si));
  (/* @casm order=rtl */ ovl24_append_extension(ovl24_record_extension, path));
  /* @casm loc=ax */ struct CrtStream *stream = (/* @casm order=rtl form=lea */ ovl24_open_formatted_filename(ovl24_record_open_mode, path));
  ovl24_text_stream = stream;
  if (/* @casm form=or */ stream != 0) goto scan_record;
failed:
  search_state = (uint16_t)status;
  /* @casm branch=short pad=nop */ goto finished;
continue_stream:
  retry = 1;
scan_record:
  if (record_name == 0) goto found;
  /* @casm form=sub-zero */ search_state = 0;
next_record_line:
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_fgets(ovl24_line_buffer, TEXT_LINE_BUF_SIZE, ovl24_text_stream)) != 0) goto normalize;
  if (/* @casm form=or */ retry == 0) goto failed;
  retry -= retry;
  ovl24_line_buffer[0] = ASCII_NUL;
normalize:
  ovl24_normalize_line(ovl24_line_buffer);
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_strcmp(ovl24_line_buffer, marker)) != 0) goto test_match;
  search_state = 1;
test_match:
  if (/* @casm form=or */ search_state == 0) goto next_record_line;
  ovl24_advance_cursor_to_line_end();
found:
  /* @casm form=sub-zero */ search_state = 0;
finished:
  if (/* @casm form=or */ search_state == 0) goto done;
  (/* @casm form=far */ ovl24_close_trampoline());
done:
  return (int16_t)search_state;
}

/* @casm-func addr=0x0106 seg=0x0000 size=87 save-regs=si no-prologue label=ovl_24_thunk_191C pad-after=1 */
uint8_t *ovl24_next_line(void) {
  /* @casm frame=none save=si */
  /* @casm loc=si form=sub-zero */ uint8_t *line = 0;
  if (/* @casm form=or */ (/* @casm order=rtl */ crt_fgets(ovl24_line_buffer, TEXT_LINE_BUF_SIZE, ovl24_text_stream)) == 0) goto check_eof;
  ovl24_normalize_line(ovl24_line_buffer);
find_underscore:
  line = (/* @casm order=rtl */ crt_file_error_check(ovl24_line_buffer, OVL24_UNDERSCORE_CHAR));
  if (/* @casm form=or */ line == 0) goto test_line;
  *line = ASCII_SPACE;
test_line:
  if (/* @casm form=or */ line != 0) goto find_underscore;
  line = ovl24_line_buffer;
  ovl24_text_cursor = line;
check_eof:
  if (/* @casm form=or */ line != 0) goto done;
  (/* @casm form=far */ ovl24_close_trampoline());
done:
  return line;
}

/* @casm-func addr=0x015E seg=0x0000 size=58 save-regs=di,si no-prologue label=ovl_24_thunk_1FC4 */
uint8_t *ovl24_next_token(void) {
  /* @casm frame=none save=di,si */
  /* @casm loc=si */ uint8_t *cursor = ovl24_text_cursor;
  /* @casm loc=di */ uint8_t *output = ovl24_token_buffer;
  if (*cursor == ASCII_NUL) goto end_token;
copy_character:
  if (*cursor == OVL24_TOKEN_SEPARATOR) goto end_token;
  *output = *cursor;
  /* @casm form=inc */ output++;
  /* @casm form=inc */ cursor++;
  if (*cursor != ASCII_NUL) goto copy_character;
end_token:
  if (*cursor == ASCII_NUL) goto terminate;
  /* @casm form=inc */ cursor++;
terminate:
  ovl24_text_cursor = cursor;
  *output = ASCII_NUL;
  strip_leading_whitespace(ovl24_token_buffer);
  return ovl24_token_buffer;
}

/* @casm-func addr=0x0198 seg=0x0000 size=12 no-prologue label=ovl_24_thunk_288A */
uint16_t ovl24_read_number(void) {
  uint8_t *token = /* @casm form=far */ ovl24_next_token_trampoline();
  return ovl24_parse_numeric_token(token);
}

/* @casm-func addr=0x01A4 seg=0x0000 size=18 cc=far-caller no-prologue */
void ovl24_move_cursor_to_line_end(void) {
  ovl24_advance_cursor_to_line_end();
  return;
}

/* @casm-func addr=0x01B6 seg=0x0000 size=17 no-prologue label=ovl_24_thunk_2B16 pad-after=1 */
void ovl24_add_next_line(void) {
  (/* @casm form=far */ ovl24_next_line_trampoline());
  ovl24_add_text_entry(ovl24_line_buffer);
  return;
}

/* @casm-func addr=0x01C8 seg=0x0000 size=17 no-prologue label=ovl_24_thunk_2B22 pad-after=1 */
void ovl24_add_next_token(void) {
  (/* @casm form=far */ ovl24_next_token_trampoline());
  ovl24_add_text_entry(ovl24_token_buffer);
  return;
}

/* @casm-func addr=0x01DA seg=0x0000 size=46 save-regs=si locals="uint8_t accumulator[2]" label=ovl_24_thunk_2B2E */
uint8_t ovl24_read_binary_token(void) {
  /* @casm frame=enter save=si */
  uint8_t accumulator[2];
  accumulator[1] = 0;
  (/* @casm form=far */ ovl24_next_token_trampoline());
  /* @casm loc=si */ uint8_t *cursor = ovl24_token_buffer;
  while (*cursor == ASCII_DIGIT_ZERO || *cursor == ASCII_DIGIT_ONE) {
    accumulator[1] <<= 1;
    if (*cursor == ASCII_DIGIT_ONE) {
      /* @casm form=inc */ ++accumulator[1];
    }
    /* @casm form=inc */ cursor++;
  }
  return accumulator[1];
}

/* @casm-func addr=0x0208 seg=0x0000 size=53 save-regs=si locals=2 label=ovl_24_thunk_0422 pad-after=1 */
int16_t ovl24_skip_record_lines(uint8_t *filename, uint8_t *record_name, int16_t line_index) {
  /* @casm frame=enter save=si */
  /* @casm loc=si */ int16_t count = OVL24_STATUS_ERR;
  if (/* @casm form=or */ (/* @casm form=far order=rtl */ ovl24_seek_record_trampoline(filename, record_name)) != OVL24_STATUS_OK) goto finished;
  /* @casm loc=bx */ int16_t index = line_index;
  if (/* @casm form=or */ index < 0) goto success;
  count = /* @casm form=lea */ index + 1;
next_line:
  (/* @casm form=far */ ovl24_next_line_trampoline());
  if ((/* @casm form=dec */ --count) != 0) goto next_line;
success:
  count -= count;
finished:
  (/* @casm form=far */ ovl24_close_trampoline());
  return count;
}

#ifdef __CASM__
/* @casm-thunk target=0x191f:0x091c label=loc_023E */
/* @casm-thunk target=0x191f:0x0928 label=loc_0243 */
/* @casm-thunk target=0x191f:0x0fb8 label=loc_0248 */
/* @casm-thunk target=0x191f:0x0fc4 label=loc_024D */
/* @casm-pad bytes=14 byte=0x00 */
#endif
