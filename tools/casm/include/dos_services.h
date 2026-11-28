#ifndef CASM_DOS_SERVICES_H
#define CASM_DOS_SERVICES_H

#include <stdint.h>

/* Target DOS version query (INT 21h, AH=30h). Returns the target AX
 * word (AL major version, AH minor version). */
uint16_t dos_get_version(void);

/* Explicit direction flag selection. String primitives use the current
 * direction flag; restore the ABI's forward direction before returning. */
void dos_set_direction_flag(void);
void dos_clear_direction_flag(void);

/* DS/ES segment values must be established by the caller. Offsets are
 * 16-bit, and arithmetic wraps in the corresponding 16-bit register.
 * SCASB returns updated CX in the high word, updated DI in the low word.
 * LODSB returns updated SI in the high word, loaded byte (zero-extended)
 * in the low word. STOSB/STOSW return updated DI. */
uint32_t casm_repne_scasb(uint16_t offset, uint16_t count, uint8_t needle);
uint32_t casm_lodsb(uint16_t offset);
uint16_t casm_stosb(uint16_t offset, uint8_t value);
uint16_t casm_stosw(uint16_t offset, uint16_t value);

/* Explicit carry-in is the low bit of carry. Each operation returns the
 * resulting word; the rotate operations rotate exactly one bit.
 * Arithmetic flags are not exposed as C results. */
uint16_t casm_adc16(uint16_t lhs, uint16_t rhs, uint16_t carry);
uint16_t casm_sbb16(uint16_t lhs, uint16_t rhs, uint16_t carry);
uint16_t casm_rcl16(uint16_t value, uint16_t carry);
uint16_t casm_rcr16(uint16_t value, uint16_t carry);
/* Exchange a writable DS near uint16_t word and return its old value. */
uint16_t casm_xchg16(uint16_t *ptr, uint16_t value);

/* Typed target interrupt call. vector must be a compile-time literal
 * (0x10, 0x16, 0x1a, 0x21 or 0x33). AX, BX, CX, DX are the input
 * register words; AX is returned. Other outputs in BX, CX, DX, ES and
 * arithmetic flags are unspecified. Only services preserving SI, DI, BP,
 * DS, SS, DF and IF may be invoked through this ABI; services using other inputs/outputs require another ABI.
 * Native implementations simulate the service, not host interrupts. */
uint16_t dos_int86_ax(uint8_t vector, uint16_t ax, uint16_t bx,
                     uint16_t cx, uint16_t dx);
/* Typed target interrupt call whose service takes only AX as input
 * (e.g. INT 10h AH=00h video mode set, INT 16h/33h AX-only calls). */
uint16_t dos_int_ax(uint8_t vector, uint16_t ax);

#endif
