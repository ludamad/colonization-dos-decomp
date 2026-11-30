/* Portable C89/C99 compatibility layer for Sid Meier's Colonization overlays.
 * Provides standard fixed-width types and portable definitions for 16-bit
 * Borland/DOS qualifiers and CASM intrinsics when compiling with a modern
 * host compiler (clang/gcc on 64-bit platforms). */
#ifndef COLONIZE_PORTABLE_CASM_H
#define COLONIZE_PORTABLE_CASM_H

#ifdef __BORLANDC__
/* Borland C++ 3.1 (16-bit DOS, C89) fixed-width types and inline shim. */
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef long int32_t;
typedef unsigned long uint32_t;
typedef uint32_t far_uintptr_t;
#include <stddef.h>
#define COLONIZE_INLINE
#else
#include <stdint.h>
#include <stddef.h>
typedef uintptr_t far_uintptr_t;
#define COLONIZE_INLINE inline
#endif

#if !defined(__CASM__) && !defined(__BORLANDC__)
#ifndef far
#define far
#endif
#ifndef __far
#define __far
#endif
#ifndef near
#define near
#endif
#ifndef __near
#define __near
#endif
#ifndef pascal
#define pascal
#endif
#ifndef __pascal
#define __pascal
#endif
#endif

#ifndef __CASM__

/* Portable helpers for explicit bit-packing and bulk memory operations. */
extern uint16_t dos_int_ax(uint8_t irq, uint16_t ax);
extern uint16_t dos_int86_ax(uint8_t irq, uint16_t ax, uint16_t bx, uint16_t cx, uint16_t dx);
extern uint16_t dos_get_version(void);
extern uint8_t casm_in8(uint16_t port);
extern void casm_out8(uint16_t port, uint8_t value);
extern void casm_cli(void);
extern void casm_sti(void);
extern uint16_t casm_save_flags(void);
extern void casm_restore_flags(uint16_t flags);
extern uint8_t casm_atomic_xchg8(uint8_t *ptr, uint8_t value);
extern uint16_t dos_alloc_paragraphs(uint16_t paragraphs);
extern uint16_t dos_free_block(const void *block);
extern uint16_t dos_resize_block(const void *block, uint16_t paragraphs);
extern uint32_t dos_query_max_conventional_bytes(void);
extern uint32_t dos_relocated_address(uint16_t seg, uint16_t off);
extern uint8_t *dos_make_far_ptr(uint16_t seg, uint16_t off);
extern uint8_t *dos_far_ptr_from_u32(uint32_t v);
/* Resolve a real host pointer through the native runtime's simulated
 * segment mapping, setting simulated ES and returning the target offset.
 * Same contract as tools/casm/include/dos_far_memory.h. */
extern uint16_t dos_load_es_offset(const void *typed_target_pointer);
extern uint16_t dos_get_ds(void);
extern uint16_t dos_get_ss(void);
extern uint16_t dos_get_es(void);
extern uint16_t dos_get_cs(void);
extern void dos_set_es(uint16_t seg);
extern void dos_set_ds(uint16_t seg);
extern uint16_t dos_lds_ds(uint16_t off);
extern uint16_t dos_lds_es(uint16_t off);
extern uint8_t dos_ss_load8(uint16_t off);
extern uint16_t dos_ss_load16(uint16_t off);
extern uint8_t dos_es_load8(uint16_t off);
extern uint16_t dos_es_load16(uint16_t off);
extern void dos_es_store8(uint16_t off, uint8_t value);
extern void dos_es_store16(uint16_t off, uint16_t value);
extern uint8_t dos_ds_load8(uint16_t off);
extern uint16_t dos_ds_load16(uint16_t off);
extern void dos_ds_store8(uint16_t off, uint8_t value);
extern void dos_ds_store16(uint16_t off, uint16_t value);
extern void dos_ds_add32(uint16_t off, uint32_t delta);
extern uint8_t dos_cs_load8(uint16_t off);
extern uint16_t dos_cs_load16(uint16_t off);
extern uint32_t dos_far_read32(uint16_t seg, uint16_t off);
extern void dos_far_write32(uint16_t seg, uint16_t off, uint32_t value);
extern void dos_clear_direction_flag(void);
extern void dos_set_direction_flag(void);

#include "../defs/casm_idioms.h"

static inline void ds_add32_field_u32(uint16_t base, uint16_t index, uint16_t lo, uint16_t hi) {
  dos_ds_add32((uint16_t)(base + (uint16_t)(index * 4)), casm_make32(hi, lo));
}

static inline uint8_t *casm_far_ptr_from_u32(uint32_t v) {
  return dos_far_ptr_from_u32(v);
}

static COLONIZE_INLINE void casm_memcpy_bytes(void *dst, const void *src, uint16_t count) {
#ifdef NATIVE39_BUILD
    if ((uintptr_t)dst < 0x10000u) dst = dos_make_far_ptr(dos_get_es(), (uint16_t)(uintptr_t)dst);
    if ((uintptr_t)src < 0x10000u) src = dos_make_far_ptr(dos_get_ds(), (uint16_t)(uintptr_t)src);
#endif
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    uint16_t i;
    for (i = 0; i < count; ++i) d[i] = s[i];
}

static COLONIZE_INLINE void casm_memcpy_words(void *dst, const void *src, uint16_t word_count) {
#ifdef NATIVE39_BUILD
    if ((uintptr_t)dst < 0x10000u) dst = dos_make_far_ptr(dos_get_es(), (uint16_t)(uintptr_t)dst);
    if ((uintptr_t)src < 0x10000u) src = dos_make_far_ptr(dos_get_ds(), (uint16_t)(uintptr_t)src);
#endif
    uint16_t *d = (uint16_t *)dst;
    const uint16_t *s = (const uint16_t *)src;
    uint16_t i;
    for (i = 0; i < word_count; ++i) d[i] = s[i];
}

static COLONIZE_INLINE void casm_memset_bytes(void *dst, uint8_t value, uint16_t count) {
#ifdef NATIVE39_BUILD
    if ((uintptr_t)dst < 0x10000u) dst = dos_make_far_ptr(dos_get_es(), (uint16_t)(uintptr_t)dst);
#endif
    uint8_t *d = (uint8_t *)dst;
    uint16_t i;
    for (i = 0; i < count; ++i) d[i] = value;
}

static COLONIZE_INLINE void casm_memset_words(void *dst, uint16_t value, uint16_t word_count) {
#ifdef NATIVE39_BUILD
    if ((uintptr_t)dst < 0x10000u) dst = dos_make_far_ptr(dos_get_es(), (uint16_t)(uintptr_t)dst);
#endif
    uint16_t *p = (uint16_t *)dst;
    uint16_t i;
    for (i = 0; i < word_count; ++i) p[i] = value;
}

static COLONIZE_INLINE uint16_t casm_strlen_far(const uint8_t *s) {
    uint16_t n = 0;
    while (s[n] != 0) ++n;
    return n;
}

#endif /* !__CASM__ */
#endif /* COLONIZE_PORTABLE_CASM_H */
