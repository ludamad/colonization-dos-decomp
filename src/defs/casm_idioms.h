#ifndef CASM_IDIOMS_H
#define CASM_IDIOMS_H

#include <stdint.h>
#include "col_patches.h"

/* Shared zero-overhead `static inline` helpers for recurring Borland C89
 * idioms across VICEROY.EXE modules. Expanded hygienically at AST level by
 * CASM v2, preserving 100% byte identity while keeping game logic readable. */

static inline int16_t branchless_select_if_zero_i16(uint16_t value, int16_t zero_delta_mask, int16_t nonzero_value) {
  return ((-(int16_t)(/* @casm form=imm16 */ value < 1)) & zero_delta_mask) + nonzero_value;
}

static inline int16_t branchless_select_if_zero_imm8_i16(uint16_t value, int16_t zero_delta_mask, int16_t nonzero_value) {
  return ((-(int16_t)(/* @casm form=imm8 */ value < 1)) & zero_delta_mask) + nonzero_value;
}

static inline int16_t branchless_dec_if_zero_i16(uint16_t value, int16_t nonzero_value) {
  return (-(int16_t)(value < 1)) + nonzero_value;
}

static inline int16_t branchless_zero_mask_i16(uint16_t value, int16_t mask) {
  return (-(int16_t)(/* @casm form=imm16 */ value < 1)) & mask;
}

static inline int16_t branchless_nonzero_mask_i16(uint16_t value, int16_t mask) {
  return (-(int16_t)(/* @casm form=imm16 */ value >= 1)) & mask;
}

static inline uint8_t branchless_nonzero_mask_u8(uint16_t value, uint8_t mask) {
  return ((uint8_t)(-(int16_t)(/* @casm form=imm16 */ value >= 1))) & mask;
}

static inline uint8_t branchless_nonzero_mask_imm8_u8(uint16_t value, uint8_t mask) {
  return ((uint8_t)(-(int16_t)(value >= 1))) & mask;
}

static inline int16_t branchless_is_nonzero_i16(uint16_t value) {
  return (int16_t)(/* @casm form=imm16 */ value >= 1);
}

static inline int16_t clamp_max_i16(int16_t value, int16_t upper) {
  if (value > upper) value = upper;
  return value;
}

static inline int16_t clamp_min_i16(int16_t value, int16_t lower) {
  if (value < lower) value = lower;
  return value;
}

static inline int16_t clamp_nonneg_sub_i16(int16_t value) {
  if (/* @casm form=or */ value < 0) value -= value;
  return value;
}

static inline void bios_set_video_mode(uint16_t mode) {
  dos_int_ax(0x10, mode);
}

static inline uint16_t es_load16_off(uint16_t base, uint16_t offset) {
  return dos_es_load16((uint16_t)(base + offset));
}

static inline void es_store16_off(uint16_t base, uint16_t offset, uint16_t value) {
  dos_es_store16((uint16_t)(base + offset), value);
}

static inline uint8_t es_load8_off(uint16_t base, uint16_t offset) {
  return dos_es_load8((uint16_t)(base + offset));
}

static inline void es_store8_off(uint16_t base, uint16_t offset, uint8_t value) {
  dos_es_store8((uint16_t)(base + offset), value);
}

static inline void es_inc16_off(uint16_t base, uint16_t offset) {
  dos_es_store16((uint16_t)(base + offset), (uint16_t)((/* @casm form=inc */ (dos_es_load16((uint16_t)(base + offset)) + 1))));
}

static inline uint16_t ds_load16_off(uint16_t base, uint16_t offset) {
  return dos_ds_load16((uint16_t)(base + offset));
}

#ifndef __CASM__
static inline uint16_t casm_make16(uint8_t hi, uint8_t lo) {
  return (uint16_t)(((uint16_t)hi << 8) | (uint16_t)lo);
}

static inline uint16_t casm_xchg_al_ah(uint16_t v) {
  return (uint16_t)(((v & 0x00FFU) << 8) | ((v >> 8) & 0x00FFU));
}

static inline void dos_push_ds(void) {}
static inline void dos_pop_ds(void) {}
static inline void dos_ds_from_es(void) {}
static inline void dos_ds_from_cs(void) {}

static uint16_t casm_saved_word_stack[16];
static int casm_saved_word_sp = 0;
static inline void dos_stack_push16(uint16_t v) {
  if (casm_saved_word_sp < 16) casm_saved_word_stack[casm_saved_word_sp++] = v;
}
static inline uint16_t dos_stack_pop16(void) {
  return casm_saved_word_sp > 0 ? casm_saved_word_stack[--casm_saved_word_sp] : 0;
}

static inline uint32_t casm_make32(uint16_t hi, uint16_t lo) {
  return ((uint32_t)hi << 16) | (uint32_t)lo;
}

static inline uint8_t casm_shr_round8(uint8_t val, uint16_t count) {
  uint8_t shifted = (uint8_t)(val >> count);
  uint8_t carry = (uint8_t)((count > 0 && count <= 8) ? ((val >> (count - 1U)) & 1U) : 0U);
  return (uint8_t)(shifted + carry);
}
#endif

/* A DOS far address is a segment:offset value, not a host pointer's bits.
 * Native conversions use the simulated memory backend (see portable_casm.h).
 * Each CASM branch preserves the original cast and register semantics. */
#ifdef __CASM__
static inline uint32_t casm_far_address(void far *ptr) {
  return (uint32_t)ptr;
}

static inline uint16_t casm_far_offset(void far *ptr) {
  return (uint16_t)(uint32_t)ptr;
}

static inline uint16_t casm_far_segment(void far *ptr) {
  return (uint16_t)((uint32_t)ptr >> 16);
}

static inline uint8_t far *casm_stack_far_ptr(uint8_t *ptr) {
  return dos_make_far_ptr(dos_get_ss(), (uint16_t)ptr);
}
#else
static inline uint32_t casm_far_address(const void *ptr) {
  uint16_t saved_es, offset, segment;
  if (ptr == NULL) return 0;
  saved_es = dos_get_es();
  offset = dos_load_es_offset(ptr);
  segment = dos_get_es();
  dos_set_es(saved_es);
  return casm_make32(segment, offset);
}

static inline uint16_t casm_far_offset(const void *ptr) {
  return (uint16_t)casm_far_address(ptr);
}

static inline uint16_t casm_far_segment(const void *ptr) {
  return (uint16_t)(casm_far_address(ptr) >> 16);
}

static inline uint8_t *casm_stack_far_ptr(uint8_t *ptr) {
  return ptr;
}
#endif

#ifdef __CASM__
static inline void ds_add32_field_u32(uint16_t base, uint16_t index, uint16_t lo, uint16_t hi) {
  ((uint32_t *)base)[index] += (((uint32_t)hi << 16) | lo);
}

static inline uint8_t far *casm_far_ptr_from_u32(uint32_t v) {
  return (uint8_t far *)v;
}

static inline uint8_t *casm_ds_u8_ptr(uint16_t off) {
  return (uint8_t *)off;
}

static inline uint16_t *casm_ds_u16_ptr(uint16_t off) {
  return (uint16_t *)off;
}

static inline int16_t *casm_ds_i16_ptr(uint16_t off) {
  return (int16_t *)off;
}

static inline uint16_t casm_ptr_to_ds16(void *ptr) {
  return (uint16_t)ptr;
}
#else
/* Unified 64 KB DOS Data Segment backing + packed unaligned scalar accessors
 * for single-source dual-target builds (16-bit DOS CASM + 64-bit native C99). */
extern uint8_t g_dos_ds[65536];
extern uint8_t *casm_native_ds_ptr(uint16_t off);
extern uint16_t casm_native_ptr_to_ds16(const void *ptr);

#pragma pack(push, 1)
typedef struct { int16_t v; } casm_u_i16;
typedef struct { uint16_t v; } casm_u_u16;
typedef struct { int32_t v; } casm_u_i32;
typedef struct { uint32_t v; } casm_u_u32;
#pragma pack(pop)

#define CASM_DS_U8(addr)     (*(uint8_t *)(void *)(g_dos_ds + (uint16_t)(addr)))
#define CASM_DS_I8(addr)     (*(int8_t *)(void *)(g_dos_ds + (uint16_t)(addr)))
#define CASM_DS_U16(addr)    (((casm_u_u16 *)(void *)(g_dos_ds + (uint16_t)(addr)))->v)
#define CASM_DS_I16(addr)    (((casm_u_i16 *)(void *)(g_dos_ds + (uint16_t)(addr)))->v)
#define CASM_DS_U32(addr)    (((casm_u_u32 *)(void *)(g_dos_ds + (uint16_t)(addr)))->v)
#define CASM_DS_I32(addr)    (((casm_u_i32 *)(void *)(g_dos_ds + (uint16_t)(addr)))->v)
#define CASM_DS_ARR(T, addr) ((T *)(void *)(g_dos_ds + (uint16_t)(addr)))

static inline uint8_t *casm_ds_u8_ptr(uint16_t off) {
  return casm_native_ds_ptr(off);
}

static inline uint16_t *casm_ds_u16_ptr(uint16_t off) {
  return (uint16_t *)(void *)casm_native_ds_ptr(off);
}

static inline int16_t *casm_ds_i16_ptr(uint16_t off) {
  return (int16_t *)(void *)casm_native_ds_ptr(off);
}

static inline uint16_t casm_ptr_to_ds16(const void *ptr) {
  return casm_native_ptr_to_ds16(ptr);
}
#endif

#endif
