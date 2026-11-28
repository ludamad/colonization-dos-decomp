#ifndef CASM_IDIOMS_H
#define CASM_IDIOMS_H

#include <stdint.h>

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
static inline uint32_t casm_make32(uint16_t hi, uint16_t lo) {
  return ((uint32_t)hi << 16) | (uint32_t)lo;
}
#endif

#ifdef __CASM__
static inline void ds_add32_field_u32(uint16_t base, uint16_t index, uint16_t lo, uint16_t hi) {
  ((uint32_t *)base)[index] += (((uint32_t)hi << 16) | lo);
}

static inline uint8_t far *casm_far_ptr_from_u32(uint32_t v) {
  return (uint8_t far *)v;
}
#endif

#endif
