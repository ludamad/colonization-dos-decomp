/* Mechanically extracted readable C89 source for ovl_28.c.
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

enum Ovl28Const {
  OVL28_MODE_READ_CHAR = 0x72,
  OVL28_FILENAME_MAX = 13,
  OVL28_DGROUP_SEG = 0x1B5A,
  OVL28_RAW_CHUNK_SIZE = 4096,
  OVL28_SEG_CARRY_SHIFT = 12,
  OVL28_WS_DECODE_A = 29118,
  OVL28_WS_ENCODE_DIRECT = 4,
  OVL28_WS_ENCODE_MEMORY = 2080,
  OVL28_WS_ENCODE_A = 14380,
  OVL28_WS_ENCODE_B = 12574,
  OVL28_TRANSFER_SHORT_READ = 4,
  OVL28_ERR_MISSING_CODEC = -29,
  OVL28_ERR_CODEC_FAILED = -28,
  OVL28_ERR_SEVERITY = 3,
  OVL28_ERR_CLASS = 24
};

/* @casm-mem addr=0x244C */
extern uint8_t ovl28_filename[13];
/* @casm-mem addr=0x240A */
extern uint8_t ovl28_header_signature[12];
/* @casm-mem addr=0x2418 */
extern uint8_t ovl28_new_header_signature[];
/* @casm-mem addr=0x242E */
extern uint32_t ovl28_open_count;
/* @casm-mem addr=0x245A */
extern uint32_t ovl28_external_workspace;
/* @casm-mem addr=0x245E */
extern uint32_t ovl28_workspace_release_callback;
/* @casm-mem addr=0x245E */
extern uint16_t ovl28_workspace_release_callback_low;
/* @casm-mem addr=0x2460 */
extern uint16_t ovl28_workspace_release_callback_high;
/* @casm-mem addr=0x245E */
extern void (far *ovl28_workspace_release_proc)(void);
/* @casm-mem addr=0x2462 */
extern uint8_t ovl28_workspace_name[];
/* @casm-mem addr=0x26CA */
extern uint16_t ovl28_codec_kind;
/* @casm-mem addr=0x26C6 */
extern uint16_t ovl28_codec_state;
/* @casm-mem addr=0x26D4 */
extern uint32_t ovl28_codec_decode_a;
/* @casm-mem addr=0x26D4 */
extern int16_t (far pascal *ovl28_codec_decode_a_fn)(uint16_t far *buf_size, uint16_t far *state, uint32_t workspace, uint32_t output_cb, uint32_t input_cb);
/* @casm-mem addr=0x26CC */
extern uint32_t ovl28_codec_decode_b;
/* @casm-mem addr=0x26CC */
extern int16_t (far pascal *ovl28_codec_decode_b_fn)(uint16_t far *buf_size, uint16_t far *state, uint32_t workspace, uint32_t output_cb, uint32_t input_cb);
/* @casm-mem addr=0x26D8 */
extern uint32_t ovl28_codec_encode_a;
/* @casm-mem addr=0x26D8 */
extern int16_t (far pascal *ovl28_codec_encode_a_fn)(uint32_t workspace, uint32_t output_cb, uint32_t input_cb);
/* @casm-mem addr=0x26D0 */
extern uint32_t ovl28_codec_encode_b;
/* @casm-mem addr=0x26D0 */
extern int16_t (far pascal *ovl28_codec_encode_b_fn)(uint32_t workspace, uint32_t output_cb, uint32_t input_cb);
/* @casm-mem addr=0x26DC */
extern uint32_t ovl28_codec_encode_memory;
/* @casm-mem addr=0x26DC */
extern int16_t (far pascal *ovl28_codec_encode_memory_fn)(uint32_t workspace, uint32_t output_buf, uint32_t input_cb);
/* @casm-mem addr=0x26E0 */
extern uint32_t ovl28_codec_encode_direct;
/* @casm-mem addr=0x26E0 */
extern int16_t (far pascal *ovl28_codec_encode_direct_fn)(uint32_t workspace, uint32_t output_buf, uint32_t input_buf);
/* @casm-mem addr=0xA622 */
extern uint32_t ovl28_workspace;
/* @casm-mem addr=0xA626 */
extern uint16_t ovl28_chunk_size;
/* @casm-mem addr=0xA628 */
extern int32_t ovl28_written;
/* @casm-mem addr=0xA62C */
extern int32_t ovl28_write_remaining;
/* @casm-mem addr=0xA630 */
extern int32_t ovl28_read_remaining;
/* @casm-mem addr=0xA634 */
extern int32_t ovl28_read_count;
/* @casm-mem addr=0xA638 */
extern uint16_t ovl28_output_handle;
/* @casm-mem addr=0xA63A */
extern uint32_t ovl28_output_callback;
/* @casm-mem addr=0xA63A */
extern int16_t (far pascal *ovl28_output_callback_fn)(int16_t far *chunk_len, uint32_t workspace);
/* @casm-mem addr=0xA63E */
extern uint32_t ovl28_output_buffer;
/* @casm-mem addr=0xA642 */
extern uint16_t ovl28_input_handle;
/* @casm-mem addr=0xA644 */
extern uint32_t ovl28_input_callback;
/* @casm-mem addr=0xA644 */
extern int16_t (far pascal *ovl28_input_callback_fn)(int16_t far *chunk_len, uint32_t workspace);
/* @casm-mem addr=0xA648 */
extern uint32_t ovl28_input_buffer;
/* @casm-mem addr=0x242E */
extern int16_t ovl28_open_count_low;
/* @casm-mem addr=0x245A */
extern int16_t ovl28_external_workspace_low;
/* @casm-mem addr=0x245C */
extern int16_t ovl28_external_workspace_high;
/* @casm-mem addr=0x26CC */
extern int16_t ovl28_codec_decode_b_low;
/* @casm-mem addr=0x26CE */
extern int16_t ovl28_codec_decode_b_high;
/* @casm-mem addr=0x26D0 */
extern int16_t ovl28_codec_encode_b_low;
/* @casm-mem addr=0x26D2 */
extern int16_t ovl28_codec_encode_b_high;
/* @casm-mem addr=0x26D4 */
extern int16_t ovl28_codec_decode_a_low;
/* @casm-mem addr=0x26D6 */
extern int16_t ovl28_codec_decode_a_high;
/* @casm-mem addr=0x26D8 */
extern int16_t ovl28_codec_encode_a_low;
/* @casm-mem addr=0x26DA */
extern int16_t ovl28_codec_encode_a_high;
/* @casm-mem addr=0x26DC */
extern int16_t ovl28_codec_encode_memory_low;
/* @casm-mem addr=0x26DE */
extern int16_t ovl28_codec_encode_memory_high;
/* @casm-mem addr=0x26E0 */
extern int16_t ovl28_codec_encode_direct_low;
/* @casm-mem addr=0x26E2 */
extern int16_t ovl28_codec_encode_direct_high;
/* @casm-mem addr=0xA622 */
extern int16_t ovl28_workspace_low;
/* @casm-mem addr=0xA624 */
extern int16_t ovl28_workspace_high;
/* @casm-mem addr=0xA628 */
extern int16_t ovl28_written_low;
/* @casm-mem addr=0xA62A */
extern int16_t ovl28_written_high;
/* @casm-mem addr=0xA62C */
extern int16_t ovl28_write_remaining_low;
/* @casm-mem addr=0xA62E */
extern int16_t ovl28_write_remaining_high;
/* @casm-mem addr=0xA630 */
extern int16_t ovl28_read_remaining_low;
/* @casm-mem addr=0xA632 */
extern int16_t ovl28_read_remaining_high;
/* @casm-mem addr=0xA634 */
extern int16_t ovl28_read_count_low;
/* @casm-mem addr=0xA636 */
extern int16_t ovl28_read_count_high;
/* @casm-mem addr=0xA63A */
extern int16_t ovl28_output_callback_low;
/* @casm-mem addr=0xA63C */
extern int16_t ovl28_output_callback_high;
/* @casm-mem addr=0xA63E */
extern int16_t ovl28_output_buffer_low;
/* @casm-mem addr=0xA640 */
extern int16_t ovl28_output_buffer_high;
/* @casm-mem addr=0xA644 */
extern int16_t ovl28_input_callback_low;
/* @casm-mem addr=0xA646 */
extern int16_t ovl28_input_callback_high;
/* @casm-mem addr=0xA648 */
extern int16_t ovl28_input_buffer_low;
/* @casm-mem addr=0xA64A */
extern int16_t ovl28_input_buffer_high;
/* @casm-stub addr=0x1A1F:0x0EBA cc=far-callee reg-args=ax,dx,bx */
extern int32_t ovl28_encode_or_decode(int16_t codec, int16_t source, int16_t target, int16_t output_offset, int16_t output_segment, int16_t input_offset, int16_t input_segment, int32_t length);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern int16_t ovl28_free_buffer(int16_t buffer_offset, int16_t buffer_segment);
/* @casm-stub addr=0x1A1F:0x0C9C cc=far-callee reg-args=bx,dx,ax */
extern int32_t ovl28_write_items(int16_t stream, int16_t item_size_high, int16_t item_size_low, int16_t count_low, int16_t count_high, int16_t buffer_offset, int16_t buffer_segment);
/* @casm-stub addr=0x1A1F:0x0EE4 cc=far-caller reg-args=ax,dx */
extern int16_t ovl28_invoke_codec(int16_t command, int16_t mode);
/* @casm-stub addr=0x1A1F:0x0E90 cc=far-callee reg-args=dx,ax */
extern uint32_t ovl28_alloc_named_workspace(int16_t size_high, int16_t size_low, uint8_t far *name);
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void ovl28_report_codec_failure(int16_t code, int16_t severity, int16_t message_class, int32_t codec, int32_t mode);
/* @casm-stub addr=0x0D1D:0x03F4 cc=far-caller */
extern int16_t ovl28_close_stream(uint16_t stream);
/* @casm-stub addr=0x0D1D:0x09A2 cc=far-caller */
extern int16_t ovl28_fgetpos(uint16_t stream, int32_t *pos_out);
/* @casm-stub addr=0x0D1D:0x0A3E cc=far-caller */
extern int16_t ovl28_fseek(uint16_t stream, int32_t offset, int16_t origin);
/* @casm-stub addr=0x0D1D:0x0ABE cc=far-caller */
extern int16_t ovl28_fsetpos(uint16_t stream, int32_t *pos_ptr);
/* @casm-stub addr=0x0D1D:0x0AD8 cc=far-caller */
extern void ovl28_rewind_stream(uint16_t stream);
/* @casm-stub addr=0x0D1D:0x0B1C cc=far-caller */
extern int16_t ovl28_set_stream_mode(struct CrtStream *stream, int16_t mode);
/* @casm-stub addr=0x0D1D:0x0C56 cc=far-caller */
extern int16_t ovl28_strchr_mode(uint16_t str, int16_t ch);
/* @casm-stub addr=0x0D1D:0x0D46 cc=far-caller */
extern uint16_t ovl28_strlwr(uint16_t str);
/* @casm-stub addr=0x0D1D:0x0E9D cc=far-caller */
extern int16_t ovl28_dos_write_chunk(int16_t handle, uint16_t buf_off, uint16_t buf_seg, uint16_t count, uint16_t *written_out);
/* @casm-stub addr=0x0D1D:0x0F60 cc=far-callee */
extern int32_t ovl28_lmul(int32_t a, int32_t b);
/* @casm-stub addr=0x0D1D:0x0EC6 cc=far-callee */
extern int32_t ovl28_ldiv(int32_t num, int32_t den);
/* @casm-stub addr=0x0D1D:0x1084 cc=far-caller */
extern int16_t ovl28_far_strncmp(uint16_t s1_off, uint16_t s1_seg, uint8_t far *s2, int16_t n);
/* @casm-stub addr=0x0D1D:0x10C0 cc=far-caller */
extern void ovl28_far_strncpy(uint8_t far *dst, uint16_t src_off, uint16_t src_seg, int16_t n);
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void ovl28_far_strcpy(uint16_t dst_off, uint16_t dst_seg, uint8_t far *src);
/* @casm-stub addr=0x181F:0x029A cc=far-callee reg-args=ax,dx */
extern uint32_t ovl28_alloc_temp_buf(int16_t size_lo, int16_t size_hi);
/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern uint16_t ovl28_open_stream(uint16_t mode_str, uint16_t name_off, uint16_t name_seg);
/* @casm-stub addr=0x1A1F:0x0CB4 cc=far-callee reg-args=bx,dx,ax */
extern int32_t ovl28_read_file_items(int16_t stream, int16_t item_size_high, int16_t item_size_low, int16_t count_low, int16_t count_high, int16_t buffer_offset, int16_t buffer_segment);
/* @casm-stub addr=0x0792 seg=0x0000 cc=far-caller */
extern void ovl28_release_workspace_local(void);
/* @casm-stub addr=0x0797 seg=0x0000 cc=far-caller */
extern uint16_t ovl28_stream_ptr_offset_local(uint16_t off, uint16_t seg);
/* @casm-stub addr=0x0A1C seg=0x0000 cc=far-caller */
extern int16_t ovl28_transfer_chunks_local(void);

/* @casm-func addr=0x0000 seg=0x0000 size=521 cc=far-callee reg-args=ax,bx spill-args=mode_byte,mode_str save-regs=di,si locals="int16_t is_read, int16_t unused_04, int16_t status, int32_t file_pos, uint16_t prefix_seg, uint16_t prefix_off" label=ovl_28_thunk_2E9E pad-after=1 */
int16_t open_packed_resource(int16_t mode_byte, uint16_t mode_str, uint16_t name_off, uint16_t name_seg, uint16_t hdr_off_arg, uint16_t hdr_seg_arg) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t is_read;
  int16_t unused_04;
  int16_t status;
  int32_t file_pos;
  uint16_t prefix_seg;
  uint16_t prefix_off;
  /* @casm loc=si */ uint16_t fname_off = name_off;
  /* @casm loc=di */ uint16_t hdr_off = hdr_off_arg;
  status = 1;
  unused_04 = -1;
  ovl28_far_strncpy(ovl28_filename, fname_off, name_seg, OVL28_FILENAME_MAX);
  dos_set_es(hdr_seg_arg);
  dos_es_store16(hdr_off, 0);
  {
    /* @casm loc=ax */ int16_t has_r = (/* @casm order=rtl */ ovl28_strchr_mode(ovl28_strlwr(mode_str), OVL28_MODE_READ_CHAR));
    /* @casm loc=ax */ int16_t rd_flag = branchless_is_nonzero_i16((uint16_t)has_r);
    is_read = rd_flag;
  }
  dos_set_es(hdr_seg_arg);
  es_store8_off(hdr_off, PACK_HDR_RESERVED_04, 0);
  es_store16_off(hdr_off, PACK_HDR_ACTIVE_SLOT, (uint16_t)-1);
  {
    /* @casm loc=si */ uint16_t saved_es;
    {
      /* @casm loc=ax */ uint16_t nseg = name_seg;
      /* @casm loc=bx */ uint16_t mstr = mode_str;
      saved_es = dos_get_es();
      /* @casm loc=ax */ uint16_t st = ovl28_open_stream(mstr, fname_off, nseg);
      dos_set_es(saved_es);
      es_store16_off(hdr_off, PACK_HDR_STREAM, st);
      if (/* @casm form=or */ st == 0) {
        /* @casm branch=near */ goto fail_close;
      }
    }
    dos_set_es(hdr_seg_arg);
    es_store16_off(hdr_off, PACK_HDR_ITEM_POS, 0);
    {
      /* @casm loc=ax */ int16_t rd = is_read;
      es_store16_off(hdr_off, PACK_HDR_IS_READ, (uint16_t)rd);
      if (/* @casm form=or */ rd == 0) {
        /* @casm branch=near */ goto init_write_mode;
      }
    }
    dos_set_es(hdr_seg_arg);
    saved_es = dos_get_es();
    (/* @casm order=rtl */ ovl28_fgetpos(es_load16_off(hdr_off, PACK_HDR_STREAM), &file_pos));
    {
      /* @casm loc=ax form=lea */ uint16_t p_off = (uint16_t)(hdr_off + PACK_HDR_SIGNATURE);
      dos_set_es(saved_es);
      /* @casm loc=bx */ uint16_t sh = es_load16_off(hdr_off, PACK_HDR_STREAM);
      /* @casm wide=dx:ax */ int32_t got = (/* @casm form=far */ ovl28_read_file_items((int16_t)sh, 0, PACK_DISK_PREFIX_BYTES, 1, 0, (int16_t)p_off, (int16_t)saved_es));
      if (/* @casm form=or */ got == 0) {
        /* @casm branch=near */ goto fail_close;
      }
    }
    {
      /* @casm loc=ax */ uint16_t p_off = hdr_off;
      /* @casm loc=dx */ uint16_t p_seg = hdr_seg_arg;
      p_off += PACK_HDR_SIGNATURE;
      if (/* @casm form=or */ (/* @casm order=rtl */ ovl28_far_strncmp(p_off, p_seg, ovl28_header_signature, PACK_SIGNATURE_LEN)) != 0) {
        /* @casm branch=near */ goto fail_close;
      }
    }
    {
      /* @casm loc=ax */ uint16_t e_off = hdr_off;
      /* @casm loc=dx */ uint16_t e_seg = hdr_seg_arg;
      e_off += PACK_HDR_ENTRIES;
      dos_set_es(e_seg);
      /* @casm loc=si */ uint16_t base_si = hdr_off;
      /* @casm loc=ax */ uint16_t cnt = es_load16_off(base_si, PACK_HDR_ENTRY_COUNT);
      /* @casm loc=dx */ uint16_t cnt_copy = cnt;
      cnt <<= 2;
      /* @casm form=dir-r */ cnt += cnt_copy;
      cnt <<= 1;
      /* @casm loc=dx form=sub-zero */ int16_t z_hi = 0;
      /* @casm loc=bx */ uint16_t sh = es_load16_off(base_si, PACK_HDR_STREAM);
      /* @casm wide=dx:ax */ int32_t got = ovl28_read_file_items((int16_t)sh, z_hi, (int16_t)cnt, 1, 0, (int16_t)e_off, (int16_t)e_seg);
      if (/* @casm form=or */ got == 0) {
        /* @casm branch=near */ goto fail_close;
      }
    }
    file_pos += PACK_DISK_HEADER_BYTES;
    dos_set_es(hdr_seg_arg);
    saved_es = dos_get_es();
    (/* @casm order=rtl */ ovl28_fsetpos(es_load16_off(hdr_off, PACK_HDR_STREAM), &file_pos));
    dos_set_es(saved_es);
    {
      /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
      es_store16_off(hdr_off, PACK_HDR_LOGICAL_SIZE_HI, (uint16_t)zero);
      es_store16_off(hdr_off, PACK_HDR_LOGICAL_SIZE_LO, (uint16_t)zero);
      is_read = zero;
      if (/* @casm form=dir-rm */ (int16_t)es_load16_off(hdr_off, PACK_HDR_ENTRY_COUNT) <= zero) {
        /* @casm branch=near */ goto mark_open;
      }
    }
    {
      dos_set_ds(hdr_seg_arg);
      /* @casm loc=ax */ uint16_t cur = hdr_off;
      /* @casm loc=dx */ uint16_t ds_seg = dos_get_ds();
      /* @casm form=imm16 */ cur += PACK_HDR_FIRST_LOGICAL_SIZE_LO;
      /* @casm loc=bx */ uint16_t ent_ptr = cur;
      dos_set_es(ds_seg);
      /* @casm loc=cx */ uint16_t cnt_cx = ds_load16_off(hdr_off, PACK_HDR_ENTRY_COUNT);
      /* @casm loop=bottom-test */ do {
        /* @casm loc=si */ uint16_t item_si = ent_ptr;
        ent_ptr += PACK_ENTRY_SIZE;
        /* @casm loc=ax */ uint16_t lo = dos_es_load16(item_si);
        /* @casm loc=dx */ uint16_t hi = es_load16_off(item_si, 2);
        ds_add32_field_u32(hdr_off, 5, lo, hi);
      } while ((/* @casm form=dec */ --cnt_cx) != 0);
      {
        /* @casm loc=ax */ uint16_t dgroup = OVL28_DGROUP_SEG;
        dos_set_ds(dgroup);
      }
      /* @casm branch=short */ goto mark_open;
    }
init_write_mode:
    dos_set_es(hdr_seg_arg);
    es_store16_off(hdr_off, PACK_HDR_ENTRY_COUNT, 0);
    {
      /* @casm loc=al */ uint8_t mb = (uint8_t)mode_byte;
      es_store8_off(hdr_off, PACK_HDR_ENTRIES, mb);
    }
    {
      /* @casm loc=ax form=lea */ uint16_t p_off = (uint16_t)(hdr_off + PACK_HDR_SIGNATURE);
      /* @casm loc=si */ uint16_t p_si = p_off;
      prefix_off = p_si;
      prefix_seg = dos_get_es();
      saved_es = dos_get_es();
      (/* @casm order=rtl */ ovl28_far_strcpy(p_off, dos_get_es(), ovl28_new_header_signature));
      dos_set_es(saved_es);
      /* @casm loc=bx */ uint16_t sh = es_load16_off(hdr_off, PACK_HDR_STREAM);
      /* @casm wide=dx:ax */ int32_t wrote = (/* @casm form=far */ ovl28_write_items((int16_t)sh, 0, PACK_DISK_HEADER_BYTES, 1, 0, (int16_t)prefix_off, (int16_t)prefix_seg));
      if (/* @casm form=or */ wrote == 0) goto fail_close;
    }
    dos_set_es(hdr_seg_arg);
    {
      /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
      es_store16_off(hdr_off, PACK_HDR_LOGICAL_SIZE_HI, (uint16_t)zero);
      es_store16_off(hdr_off, PACK_HDR_LOGICAL_SIZE_LO, (uint16_t)zero);
    }
  }
mark_open:
  ovl28_open_count += 1;
  dos_set_es(hdr_seg_arg);
  dos_es_store16(hdr_off, 1);
  status = 0;
fail_close:
  if (status != 0) {
    dos_set_es(hdr_seg_arg);
    if (es_load16_off(hdr_off, PACK_HDR_STREAM) != 0) {
      ovl28_close_stream(es_load16_off(hdr_off, PACK_HDR_STREAM));
    }
  }
  return status;
}

/* @casm-func addr=0x020A seg=0x0000 size=18 cc=far-callee reg-args=ax save-regs=si */
void set_first_packed_entry_flags(uint16_t flags, uint8_t far *header) {
  /* @casm frame=bp-r save=si ret=leave */
  /* @casm loc=bx */ uint16_t f = flags;
  /* @casm loc=bl */ uint8_t fb = (uint8_t)f;
  /* @casm loc=si */ uint16_t off = (uint16_t)(uint32_t)header;
  dos_set_es((uint16_t)((uint32_t)header >> 16));
  es_store8_off(off, PACK_HDR_FIRST_ENTRY_FLAGS, fb);
}

/* @casm-func addr=0x021C seg=0x0000 size=148 cc=far-callee save-regs=di,si label=ovl_28_thunk_2EAC */
int16_t close_packed_resource(struct Ovl28PackHeader far *header) {
  /* @casm frame=bp-r save=di,si ret=leave */
  /* @casm loc=si */ uint16_t hdr_off = (uint16_t)(uint32_t)header;
  dos_set_es((uint16_t)((uint32_t)header >> 16));
  /* @casm loc=di form=sub-zero */ int16_t status = 0;
  if (/* @casm form=dir-rm */ (int16_t)dos_es_load16(hdr_off) == status) goto done;
  if (es_load8_off(hdr_off, PACK_HDR_RESERVED_04) == PACK_STATE_MEMORY_A || es_load8_off(hdr_off, PACK_HDR_RESERVED_04) == PACK_STATE_MEMORY_B) goto mark_mem;
  if (/* @casm form=dir-rm */ (int16_t)es_load16_off(hdr_off, PACK_HDR_IS_READ) != status) goto close_stream;
  {
    /* @casm loc=di */ uint16_t hdr_seg = dos_get_es();
    ovl28_rewind_stream(es_load16_off(hdr_off, PACK_HDR_STREAM));
    /* @casm loc=ax */ uint16_t prefix_off = hdr_off;
    /* @casm loc=dx */ uint16_t prefix_seg = hdr_seg;
    /* @casm form=imm16 */ prefix_off += PACK_HDR_SIGNATURE;
    dos_set_es(hdr_seg);
    /* @casm loc=bx */ uint16_t stream_h = hdr_off;
    stream_h = es_load16_off(stream_h, PACK_HDR_STREAM);
    /* @casm wide=dx:ax */ int32_t wrote = (/* @casm form=far */ ovl28_write_items((int16_t)stream_h, 0, PACK_DISK_HEADER_BYTES, 1, 0, (int16_t)prefix_off, (int16_t)prefix_seg));
    if (/* @casm form=or */ wrote != 0) goto write_ok;
    status = 1;
    /* @casm branch=short pad=nop2 */ goto close_stream;
  }
write_ok:
  /* @casm form=sub-zero */ status = 0;
close_stream:
  dos_set_es((uint16_t)((uint32_t)header >> 16));
  ovl28_close_stream(es_load16_off(hdr_off, PACK_HDR_STREAM));
  /* @casm branch=short pad=nop */ goto done;
mark_mem:
  es_store16_off(hdr_off, PACK_HDR_END_MARKER_LO, (uint16_t)-1);
  es_store16_off(hdr_off, PACK_HDR_END_MARKER_HI, 16384);
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    es_store16_off(hdr_off, PACK_HDR_POS_HI, (uint16_t)zero);
    es_store16_off(hdr_off, PACK_HDR_POS_LO, (uint16_t)zero);
  }
done:
  dos_set_es((uint16_t)((uint32_t)header >> 16));
  dos_es_store16(hdr_off, 0);
  return status;
}

/* @casm-func addr=0x02B0 seg=0x0000 size=441 cc=far-callee reg-args=dx,ax spill-args=item_size_hi,item_size_lo save-regs=di,si locals="int32_t total, int32_t stored_size, int16_t codec_cmd, int32_t decoded, uint16_t reserved_10[2], int16_t used_temp, uint16_t temp_buf_seg, uint16_t temp_buf_off, int32_t file_pos, uint16_t saved_hdr_seg, uint16_t saved_hdr_off" label=ovl_28_thunk_2E82 pad-after=1 */
int32_t read_packed_items(int16_t item_size_hi, int16_t item_size_lo, struct Ovl28PackHeader far *header, int32_t count, uint16_t out_off, uint16_t out_seg) {
  /* @casm frame=enter save=di,si ret=leave */
  int32_t total;
  int32_t stored_size;
  int16_t codec_cmd;
  int32_t decoded;
  int16_t used_temp;
  uint16_t temp_buf_seg;
  uint16_t temp_buf_off;
  int32_t file_pos;
  uint16_t saved_hdr_seg;
  uint16_t saved_hdr_off;
  /* @casm loc=dx */ int16_t hi_in = item_size_hi;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (decoded = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
    temp_buf_seg = (uint16_t)zero;
    temp_buf_off = (uint16_t)zero;
    used_temp = zero;
  }
  /* @casm loc=ax */ int16_t ret_lo;
  {
    /* @casm loc=ax */ uint16_t sz_check = (uint16_t)hi_in;
    sz_check |= (uint16_t)item_size_lo;
    if (sz_check == 0) {
      /* @casm form=sub-zero */ ret_lo = 0;
ret_lo_zero_hi:
      {
        /* @casm loc=dx form=sub-zero */ int16_t ret_hi = 0;
        return (int32_t)(((uint32_t)(uint16_t)ret_hi << 16) | (uint16_t)ret_lo);
      }
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t tot;
    if (count == 1) {
      tot = (int32_t)(((uint32_t)(uint16_t)hi_in << 16) | (uint16_t)item_size_lo);
      /* @casm branch=short pad=nop */ goto store_total;
    }
    tot = ovl28_lmul(count, (int32_t)(((uint32_t)(uint16_t)hi_in << 16) | (uint16_t)item_size_lo));
store_total:
    total = tot;
  }
  /* @casm loc=si */ uint16_t hdr_off = (uint16_t)(uint32_t)header;
  dos_set_es((uint16_t)((uint32_t)header >> 16));
  /* @casm loc=di */ uint16_t cur_idx = es_load16_off(hdr_off, PACK_HDR_ITEM_POS);
  es_inc16_off(hdr_off, PACK_HDR_ITEM_POS);
  /* @casm loc=di */ uint16_t buf_off;
  if (es_load8_off(hdr_off, PACK_HDR_RESERVED_04) == PACK_STATE_MEMORY_A) goto load_buf_and_free;
  if (es_load8_off(hdr_off, PACK_HDR_RESERVED_04) == PACK_STATE_MEMORY_B) {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (decoded = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
load_buf_and_free:
    buf_off = temp_buf_off;
    /* @casm branch=near */ goto free_and_finish;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (decoded = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
  }
  {
    /* @casm loc=bx */ uint16_t entry_off = hdr_off;
    /* @casm loc=ax */ uint16_t scaled = cur_idx;
    scaled <<= 2;
    /* @casm form=dir-r */ scaled += cur_idx;
    scaled <<= 1;
    /* @casm form=dir-r */ entry_off += scaled;
    /* @casm loc=ax form=sub-zero */ uint16_t kind = (uint8_t)es_load8_off(entry_off, PACK_HDR_ENTRIES);
    /* @casm form=moffs */ ovl28_codec_kind = kind;
    /* @casm loc=cx */ int16_t st_lo = (int16_t)es_load16_off(entry_off, PACK_HDR_FIRST_STORED_SIZE_LO);
    /* @casm loc=dx */ int16_t st_hi = (int16_t)es_load16_off(entry_off, PACK_HDR_FIRST_STORED_SIZE_HI);
    stored_size = (int32_t)(((uint32_t)(uint16_t)st_hi << 16) | (uint16_t)st_lo);
    /* @casm loc=ax */ int16_t cmd_val = branchless_zero_mask_i16(kind, 1);
    /* @casm form=inc */ ++cmd_val;
    codec_cmd = cmd_val;
    /* @casm form=dec */ --cmd_val;
    if (cmd_val != 0) {
      /* @casm branch=near */ goto skip_temp;
    }
    /* @casm wide=dx:ax */ uint32_t alloc_buf = ovl28_alloc_temp_buf(st_lo, st_hi);
    buf_off = (uint16_t)alloc_buf;
    temp_buf_seg = (uint16_t)(alloc_buf >> 16);
    if (/* @casm form=or */ alloc_buf == 0) goto check_direct;
  }
  {
    dos_set_es((uint16_t)((uint32_t)header >> 16));
    /* @casm loc=bx */ uint16_t sh = es_load16_off(hdr_off, PACK_HDR_STREAM);
    /* @casm loc=ax */ int16_t slo = (int16_t)stored_size;
    /* @casm loc=dx */ int16_t shi = (int16_t)(stored_size >> 16);
    /* @casm wide=dx:ax */ int32_t got = ovl28_read_file_items((int16_t)sh, shi, slo, 1, 0, (int16_t)buf_off, (int16_t)temp_buf_seg);
    if (/* @casm form=or */ got == 0) {
      /* @casm branch=near */ goto free_and_finish;
    }
  }
  {
    decoded = ovl28_encode_or_decode(codec_cmd, PACK_IO_MEMORY, PACK_IO_MEMORY, (int16_t)out_off, (int16_t)out_seg, (int16_t)buf_off, (int16_t)temp_buf_seg, total);
    used_temp = 1;
  }
check_direct:
  if (used_temp == 0) {
    dos_set_es((uint16_t)((uint32_t)header >> 16));
    saved_hdr_off = hdr_off;
    saved_hdr_seg = dos_get_es();
    (/* @casm order=rtl */ ovl28_fgetpos(es_load16_off(hdr_off, PACK_HDR_STREAM), &file_pos));
    {
      /* @casm loc=bx */ uint16_t sh_base = saved_hdr_off;
      dos_set_es(saved_hdr_seg);
      decoded = (/* @casm order=rtl */ ovl28_encode_or_decode(codec_cmd, PACK_IO_STREAM, PACK_IO_MEMORY, (int16_t)out_off, (int16_t)out_seg, (int16_t)es_load16_off(sh_base, PACK_HDR_STREAM), (int16_t)dos_get_ds(), total));
    }
    if (codec_cmd == PACK_CODEC_ENCODE) {
      dos_set_es((uint16_t)((uint32_t)header >> 16));
      (/* @casm order=rtl */ ovl28_fseek(es_load16_off(hdr_off, PACK_HDR_STREAM), stored_size + file_pos, 0));
    }
  }
free_and_finish:
  {
    /* @casm loc=ax */ uint16_t buf_check = temp_buf_seg;
    buf_check |= buf_off;
    if (buf_check != 0) {
      /* @casm loc=ax */ uint16_t fseg = temp_buf_seg;
      ovl28_free_buffer((int16_t)buf_off, (int16_t)fseg);
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t dec = decoded;
    if ((/* @casm form=dir-rm */ (int32_t)(((uint32_t)(uint16_t)item_size_hi << 16) | (uint16_t)item_size_lo) == dec)) {
      ret_lo = 1;
      /* @casm branch=near */ goto ret_lo_zero_hi;
    }
    goto do_div;
skip_temp:
    buf_off = temp_buf_off;
    /* @casm branch=near */ goto check_direct;
do_div:
    return ovl28_ldiv(dec, (int32_t)(((uint32_t)(uint16_t)item_size_hi << 16) | (uint16_t)item_size_lo));
  }
}

/* @casm-func addr=0x046A seg=0x0000 size=10 cc=far-caller label=ovl_28_thunk_2ED6 */
uint16_t packed_stream_pointer_offset(uint8_t far *stream) {
  /* @casm frame=bp-r ret=leave */
  /* @casm loc=bx */ uint16_t off = (uint16_t)(uint32_t)stream;
  dos_set_es((uint16_t)((uint32_t)stream >> 16));
  return off;
}

/* @casm-func addr=0x0474 seg=0x0000 size=21 cc=far-caller save-regs=di label=ovl_28_thunk_2EC8 pad-after=1 */
void release_external_workspace(void) {
  /* @casm frame=bp-r save=di ret=leave */
  /* @casm loc=di */ uint16_t cb_off = ovl28_workspace_release_callback_low;
  dos_set_es(ovl28_workspace_release_callback_high);
  if ((dos_get_es() | cb_off) != 0) {
    ovl28_workspace_release_proc();
  }
}

/* @casm-func addr=0x048A seg=0x0000 size=31 cc=far-caller pad-after=1 */
void ovl_28_set_external_workspace(uint32_t workspace, uint32_t release_callback) {
  /* @casm frame=bp-r */
  /* @casm wide=dx:ax */ uint32_t value = workspace;
  ovl28_external_workspace = value;
  value = release_callback;
  ovl28_workspace_release_callback = value;
  return;
}

/* @casm-func addr=0x04AA seg=0x0000 size=744 cc=far-callee reg-args=bx,dx,ax spill-args=target,source,codec save-regs=di,si locals="int32_t *result_ptr, int16_t mode, int32_t *rem_ptr" label=ovl_28_thunk_2EBA */
int32_t process_packed_stream(int16_t target, int16_t source, int16_t codec, uint16_t out_off, uint16_t out_seg, uint16_t in_off, uint16_t in_seg, int32_t length) {
  /* @casm frame=enter save=di,si ret=leave */
  int32_t *result_ptr;
  int16_t mode;
  int32_t *rem_ptr;
  /* @casm loc=dx */ int16_t src_in = source;
  mode = 0;
  if (/* @casm form=or */ src_in == 0) {
    ovl28_input_callback_low = 0x0F10;
    ovl28_input_callback_high = 0x1A1F;
    {
      /* @casm wide=dx:ax */ uint32_t in_buf = ((uint32_t)in_seg << 16) | in_off;
      ovl28_input_buffer = in_buf;
    }
    /* @casm branch=short pad=nop */ goto setup_output;
  }
  ovl28_input_callback_low = 0x0F06;
  ovl28_input_callback_high = 0x1A1F;
  /* @casm form=moffs */ ovl28_input_handle = (/* @casm order=rtl */ ovl28_stream_ptr_offset_local(in_off, in_seg));
setup_output:
  if (target == PACK_IO_DIRECT) goto init_counts;
  if (target == PACK_IO_MEMORY) {
    ovl28_output_callback_low = 0x0EFC;
    ovl28_output_callback_high = 0x1A1F;
    {
      /* @casm wide=dx:ax */ uint32_t out_buf = ((uint32_t)out_seg << 16) | out_off;
      ovl28_output_buffer = out_buf;
    }
    /* @casm branch=short pad=nop */ goto init_counts;
  }
  ovl28_output_callback_low = 0x0EF2;
  ovl28_output_callback_high = 0x1A1F;
  /* @casm form=moffs */ ovl28_output_handle = (/* @casm order=rtl */ ovl28_stream_ptr_offset_local(out_off, out_seg));
init_counts:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    /* @casm form=moffs */ ovl28_written_high = zero;
    /* @casm form=moffs */ ovl28_written_low = zero;
    /* @casm form=moffs */ ovl28_read_count_high = zero;
    /* @casm form=moffs */ ovl28_read_count_low = zero;
  }
  {
    /* @casm loc=ax */ int16_t c = codec;
    if (/* @casm form=or */ c == PACK_CODEC_DECODE) goto mode_decode;
    /* @casm form=dec */ --c;
    if (c == 0) {
      /* @casm branch=near */ goto mode_encode;
    }
  }
  ovl28_chunk_size = OVL28_RAW_CHUNK_SIZE;
  {
    /* @casm wide=dx:ax */ int32_t len = length;
    ovl28_read_remaining = len;
    ovl28_write_remaining = len;
  }
  rem_ptr = &ovl28_read_remaining;
  result_ptr = &ovl28_written;
  /* @casm branch=near */ goto alloc_workspace;
mode_decode:
  {
    /* @casm loc=ax */ uint16_t has_fn;
    if (ovl28_codec_kind == PACK_CODEC_KIND_PRIMARY) {
      ovl28_chunk_size = OVL28_WS_DECODE_A;
      has_fn = (uint16_t)ovl28_codec_decode_a_high;
      has_fn |= (uint16_t)ovl28_codec_decode_a_low;
    } else {
      ovl28_chunk_size = 0x89B8U;
      has_fn = (uint16_t)ovl28_codec_decode_b_high;
      has_fn |= (uint16_t)ovl28_codec_decode_b_low;
    }
    if (has_fn == 0) {
      (/* @casm order=rtl */ ovl28_report_codec_failure(OVL28_ERR_MISSING_CODEC, OVL28_ERR_SEVERITY, OVL28_ERR_CLASS, (int32_t)(int16_t)ovl28_codec_kind, (int32_t)codec));
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t len = length;
    ovl28_read_remaining = len;
  }
  ovl28_write_remaining_low = -1;
  ovl28_write_remaining_high = -1;
  rem_ptr = &ovl28_read_remaining;
  result_ptr = &ovl28_read_count;
  /* @casm branch=near pad=nop */ goto alloc_workspace;
mode_encode:
  ovl28_read_remaining_low = -1;
  ovl28_read_remaining_high = -1;
  {
    /* @casm wide=dx:ax */ int32_t len = length;
    ovl28_write_remaining = len;
  }
  rem_ptr = &ovl28_write_remaining;
  {
    /* @casm loc=ax */ uint16_t has_fn;
    if (ovl28_codec_kind != PACK_CODEC_KIND_PRIMARY) goto encode_other;
    if (source == PACK_IO_MEMORY && target == PACK_IO_MEMORY) {
      /* @casm loc=ax */ uint16_t direct_fn = (uint16_t)ovl28_codec_encode_direct_high;
      direct_fn |= (uint16_t)ovl28_codec_encode_direct_low;
      if (direct_fn != 0) {
        result_ptr = &length;
        ovl28_chunk_size = OVL28_WS_ENCODE_DIRECT;
        mode = PACK_ENCODE_MODE_DIRECT;
        /* @casm branch=short pad=nop */ goto alloc_workspace;
      }
    }
    if (target != PACK_IO_STREAM && target != PACK_IO_DIRECT) {
      result_ptr = &length;
      ovl28_chunk_size = OVL28_WS_ENCODE_MEMORY;
      mode = PACK_ENCODE_MODE_MEMORY;
      has_fn = (uint16_t)ovl28_codec_encode_memory_high;
      has_fn |= (uint16_t)ovl28_codec_encode_memory_low;
      /* @casm branch=short */ goto check_encode_fn;
    }
    result_ptr = &ovl28_written;
    ovl28_chunk_size = OVL28_WS_ENCODE_A;
    mode = PACK_ENCODE_MODE_STREAM;
    has_fn = (uint16_t)ovl28_codec_encode_a_high;
    has_fn |= (uint16_t)ovl28_codec_encode_a_low;
    /* @casm branch=short pad=nop */ goto check_encode_fn;
encode_other:
    result_ptr = &ovl28_written;
    ovl28_chunk_size = OVL28_WS_ENCODE_B;
    has_fn = (uint16_t)ovl28_codec_encode_b_high;
    has_fn |= (uint16_t)ovl28_codec_encode_b_low;
check_encode_fn:
    if (has_fn == 0) {
      (/* @casm order=rtl */ ovl28_report_codec_failure(OVL28_ERR_MISSING_CODEC, OVL28_ERR_SEVERITY, OVL28_ERR_CLASS, (int32_t)(int16_t)ovl28_codec_kind, (int32_t)codec));
    }
  }
alloc_workspace:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    /* @casm form=moffs */ ovl28_workspace_high = zero;
    /* @casm form=moffs */ ovl28_workspace_low = zero;
  }
  {
    /* @casm loc=ax */ uint16_t ext_ws = (uint16_t)ovl28_external_workspace_high;
    ext_ws |= (uint16_t)ovl28_external_workspace_low;
    if (ext_ws == 0) {
      /* @casm loc=ax form=moffs */ int16_t sz_lo = (int16_t)ovl28_chunk_size;
      /* @casm loc=dx form=sub-zero */ int16_t sz_hi = 0;
      /* @casm wide=dx:ax */ uint32_t ws = ovl28_alloc_named_workspace(sz_hi, sz_lo, ovl28_workspace_name);
      ovl28_workspace = ws;
      {
        /* @casm loc=ax */ uint16_t ws_ok = (uint16_t)(ws >> 16);
        ws_ok |= (uint16_t)ovl28_workspace_low;
        if (ws_ok == 0) {
          /* @casm loc=bx */ int32_t *rp = result_ptr;
          /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
          ((int16_t *)rp)[1] = zero;
          ((int16_t *)rp)[0] = zero;
          /* @casm branch=near pad=nop */ goto cleanup;
        }
      }
    } else {
      ovl28_workspace = ovl28_external_workspace;
    }
  }
  if (codec == PACK_CODEC_ENCODE && target == PACK_IO_MEMORY) {
    /* @casm loc=si */ int16_t err = ovl28_invoke_codec(codec, mode);
    if (/* @casm form=or */ err == 0) goto cleanup;
    {
      /* @casm loc=bx */ int32_t *rp = result_ptr;
      /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
      ((int16_t *)rp)[1] = zero;
      ((int16_t *)rp)[0] = zero;
    }
    (/* @casm order=rtl form=shared-call */ ovl28_report_codec_failure(OVL28_ERR_CODEC_FAILED, OVL28_ERR_SEVERITY, OVL28_ERR_CLASS, (int32_t)err, (int32_t)((/* @casm form=imul */ codec * 1000) + mode)));
    goto cleanup;
  }
  {
    /* @casm loc=si */ int32_t *remp = rem_ptr;
    /* @casm loc=di */ int16_t cmd = codec;
    while (1) {
      if (*remp <= 0) break;
      {
        /* @casm loc=ax */ int16_t cmd_arg = cmd;
        /* @casm loc=dx form=sub-zero */ int16_t zero_mode = 0;
        /* @casm loc=ax */ int16_t err = ovl28_invoke_codec(cmd_arg, zero_mode);
        if (/* @casm form=or */ err != 0) {
          /* @casm loc=bx */ int32_t *rp = result_ptr;
          /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
          ((int16_t *)rp)[1] = zero;
          ((int16_t *)rp)[0] = zero;
          (/* @casm order=rtl form=shared-call */ ovl28_report_codec_failure(OVL28_ERR_CODEC_FAILED, OVL28_ERR_SEVERITY, OVL28_ERR_CLASS, (int32_t)target, (int32_t)cmd));
          break;
        }
      }
    }
  }
cleanup:
  {
    /* @casm loc=ax */ uint16_t ext_ws = (uint16_t)ovl28_external_workspace_high;
    ext_ws |= (uint16_t)ovl28_external_workspace_low;
    if (ext_ws == 0) {
      /* @casm loc=ax */ uint16_t cur_ws = (uint16_t)ovl28_workspace_high;
      cur_ws |= (uint16_t)ovl28_workspace_low;
      if (cur_ws != 0) {
        ovl28_free_buffer(ovl28_workspace_low, ovl28_workspace_high);
      }
    } else {
      ovl28_release_workspace_local();
    }
  }
  {
    /* @casm loc=bx */ int32_t *rp = result_ptr;
    return *rp;
  }
}

/* @casm-thunk target=0x1a1f:0xec8 label=loc_0792,.loc_0792 */
/* @casm-thunk target=0x1a1f:0xed6 label=loc_0797,.loc_0797 */

/* @casm-func addr=0x079C seg=0x0000 size=263 cc=far-callee reg-args=bx,dx,ax spill-args=stream,item_size_hi,item_size_lo save-regs=di,si locals="int32_t total, int32_t attempted, int32_t written, uint16_t actual" label=ovl_28_thunk_2C9C pad-after=1 */
int32_t write_resource_items(struct CrtStream *stream, int16_t item_size_hi, int16_t item_size_lo, int32_t count, uint16_t buf_off, uint16_t buf_seg) {
  /* @casm frame=enter save=di,si ret=leave */
  int32_t total;
  int32_t attempted;
  int32_t written;
  uint16_t actual;
  /* @casm loc=di */ struct CrtStream *sp = stream;
  /* @casm loc=dx */ int16_t hi_in = item_size_hi;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (written = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
    (/* @casm order=rtl */ (attempted = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
  }
  /* @casm wide=dx:ax */ int32_t ret_val;
  {
    /* @casm loc=ax */ uint16_t sz_check = (uint16_t)hi_in;
    sz_check |= (uint16_t)item_size_lo;
    if (sz_check == 0) {
      ret_val = (int32_t)(((uint32_t)(uint16_t)hi_in << 16) | sz_check);
      /* @casm branch=near */ goto done_ret;
    }
  }
  if ((sp->flags & CRT_FLAG_UNBUFFERED) == 0) {
    (/* @casm order=rtl */ ovl28_set_stream_mode(sp, 0));
  }
  {
    /* @casm wide=dx:ax */ int32_t tot;
    if (count == 1) {
      tot = (int32_t)(((uint32_t)(uint16_t)item_size_hi << 16) | (uint16_t)item_size_lo);
    } else {
      tot = ovl28_lmul((int32_t)(((uint32_t)(uint16_t)item_size_hi << 16) | (uint16_t)item_size_lo), count);
    }
    total = tot;
    if (/* @casm form=or */ tot <= 0) goto finish;
  }
  stream = sp;
  do {
    /* @casm loc=si */ uint16_t chunk;
    {
      /* @casm wide=dx:ax */ int32_t rem = total - written;
      if (/* @casm form=or */ rem <= 61440L) goto use_rem;
      rem = (int32_t)(((uint32_t)(uint16_t)((uint32_t)rem >> 16) << 16) | 61440U);
use_rem:
      chunk = (uint16_t)rem;
    }
    if (/* @casm form=or */ (/* @casm order=rtl */ ovl28_dos_write_chunk((int8_t)sp->handle, buf_off, buf_seg, chunk, &actual)) != 0) goto finish;
    {
      /* @casm loc=ax */ uint16_t act = actual;
      /* @casm loc=dx form=sub-zero */ uint16_t act_hi = 0;
      written += (((uint32_t)act_hi << 16) | act);
      /* @casm loc=bx form=sub-zero */ uint16_t seg_carry = 0;
      /* @casm loc=cx */ uint16_t delta_lo = act;
      {
        uint32_t off_sum = (((uint32_t)seg_carry << 16) | buf_off) + (((uint32_t)act_hi << 16) | delta_lo);
        buf_off = (uint16_t)off_sum;
        seg_carry = (uint16_t)(off_sum >> 16);
      }
      {
        /* @casm loc=cx */ uint16_t shift_amt = OVL28_SEG_CARRY_SHIFT;
        seg_carry <<= shift_amt;
      }
      buf_seg += seg_carry;
    }
    {
      /* @casm wide=dx:ax */ int32_t tot_cur = total;
      /* @casm loc=cx form=sub-zero */ uint16_t chunk_hi = 0;
      attempted += (((uint32_t)chunk_hi << 16) | chunk);
      if (/* @casm form=dir-rm */ attempted < tot_cur) continue;
      break;
    }
  } while (1);
finish:
  {
    /* @casm wide=dx:ax */ int32_t isz = (int32_t)(((uint32_t)(uint16_t)item_size_hi << 16) | (uint16_t)item_size_lo);
    if (/* @casm form=dir-rm */ written == isz) {
      /* @casm loc=ax */ int16_t one = 1;
      return (int32_t)one;
    } else {
      ret_val = ovl28_ldiv(written, isz);
    }
  }
done_ret:
  return ret_val;
}

/* @casm-func addr=0x08A4 seg=0x0000 size=125 cc=far-caller save-regs=di,si locals="int16_t chunk_len" label=ovl_28_thunk_2FE8 pad-after=1 */
int16_t transfer_workspace_chunks(void) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t chunk_len;
  /* @casm loc=si form=sub-zero */ int16_t status = 0;
  if (/* @casm form=dir-rm */ (int32_t)ovl28_read_remaining <= (int32_t)(((uint32_t)(uint16_t)status << 16) | (uint16_t)status)) goto done;
loop_body:
  if (/* @casm form=or */ status != 0) goto done;
  {
    /* @casm loc=ax form=moffs */ uint16_t chunk_lo = ovl28_chunk_size;
    /* @casm loc=dx form=sub-zero */ uint16_t chunk_hi = 0;
    if ((int32_t)(((uint32_t)chunk_hi << 16) | chunk_lo) <= ovl28_read_remaining) goto use_chunk;
    chunk_hi = (uint16_t)ovl28_read_remaining_high;
    /* @casm form=moffs */ chunk_lo = (uint16_t)ovl28_read_remaining_low;
use_chunk:
    chunk_len = (int16_t)chunk_lo;
  }
  {
    /* @casm loc=di */ int16_t got = ovl28_input_callback_fn(&chunk_len, ovl28_workspace);
    if (got != chunk_len) {
      status = OVL28_TRANSFER_SHORT_READ;
      /* @casm branch=short pad=nop2 */ goto check_more;
    }
  }
  ovl28_output_callback_fn(&chunk_len, ovl28_workspace);
check_more:
  if (ovl28_read_remaining > 0) goto loop_body;
done:
  return status;
}

/* @casm-func addr=0x0922 seg=0x0000 size=250 cc=far-caller reg-args=dx,ax spill-args=mode,command locals="int16_t buf_size" label=ovl_28_thunk_2EE4 */
int16_t dispatch_codec(int16_t mode, int16_t command) {
  /* @casm frame=enter ret=leave */
  int16_t buf_size;
  /* @casm loc=dx */ int16_t mode_reg = mode;
  /* @casm loc=cx */ int16_t cmd_copy = command;
  /* @casm loc=ax */ int16_t cmd = command;
  if (/* @casm form=or */ cmd == PACK_CODEC_DECODE) goto decode;
  /* @casm form=dec */ --cmd;
  if (cmd == 0) goto encode;
  cmd = ovl28_transfer_chunks_local();
  /* @casm branch=near */ goto done;
decode:
  buf_size = OVL28_RAW_CHUNK_SIZE;
  if (ovl28_codec_kind == PACK_CODEC_KIND_PRIMARY) {
    /* @casm pad=nop */ return ovl28_codec_decode_a_fn((uint16_t __far *)&buf_size, (uint16_t __far *)&ovl28_codec_state, ovl28_workspace, ovl28_output_callback, ovl28_input_callback);
  }
  /* @casm pad=nop */ return ovl28_codec_decode_b_fn((uint16_t __far *)&buf_size, (uint16_t __far *)&ovl28_codec_state, ovl28_workspace, ovl28_output_callback, ovl28_input_callback);
encode:
  if (ovl28_codec_kind != PACK_CODEC_KIND_PRIMARY) goto encode_b;
  {
    /* @casm loc=ax */ int16_t m = mode_reg;
    /* @casm form=dec */ --m;
    if (m == 0) goto encode_mem;
    /* @casm form=dec */ --m;
    if (m == 0) goto encode_direct;
    /* @casm pad=nop */ return ovl28_codec_encode_a_fn(ovl28_workspace, ovl28_output_callback, ovl28_input_callback);
  }
encode_mem:
  return ovl28_codec_encode_memory_fn(ovl28_workspace, ovl28_output_buffer, ovl28_input_callback);
encode_direct:
  return ovl28_codec_encode_direct_fn(ovl28_workspace, ovl28_output_buffer, ovl28_input_buffer);
encode_b:
  cmd = ovl28_codec_encode_b_fn(ovl28_workspace, ovl28_output_callback, ovl28_input_callback);
done:
  return cmd;
}
