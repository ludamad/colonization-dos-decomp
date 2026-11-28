#ifndef CASM_DOS_SEGMENT_STORE_H
#define CASM_DOS_SEGMENT_STORE_H

#include <stdint.h>

/* Read or store to the current target DS, CS, ES, or SS at an absolute
 * 16-bit offset within that segment.
 * Native implementations must use an explicit simulated memory backend,
 * not a host pointer. Words use little-endian bytes and the entire access
 * must fit inside the target's 64 KiB segment. The callbacks model memory
 * effects only. A lowered region copy may borrow AX under the explicit
 * scratch-register contract; target flags are unchanged for literal stores
 * and copies. An ordinary same-address load/modify/store can lower to a
 * single instruction only with explicit dead-flags and ordinary-memory
 * contracts, including no asynchronous observations between load/store. */
uint8_t dos_ds_load8(uint16_t offset);
uint16_t dos_ds_load16(uint16_t offset);
uint8_t dos_cs_load8(uint16_t offset);
uint16_t dos_cs_load16(uint16_t offset);
uint8_t dos_es_load8(uint16_t offset);
uint16_t dos_es_load16(uint16_t offset);
uint8_t dos_ss_load8(uint16_t offset);
uint16_t dos_ss_load16(uint16_t offset);
void dos_ds_store8(uint16_t offset, uint8_t value);
void dos_ds_store16(uint16_t offset, uint16_t value);
void dos_cs_store8(uint16_t offset, uint8_t value);
void dos_cs_store16(uint16_t offset, uint16_t value);
void dos_es_store8(uint16_t offset, uint8_t value);
void dos_es_store16(uint16_t offset, uint16_t value);
void dos_ss_store8(uint16_t offset, uint8_t value);
void dos_ss_store16(uint16_t offset, uint16_t value);

/* Explicit current target segment state for real-mode DOS code. Reads
 * expose the architectural 16-bit segment value; DS/ES writes select the
 * context used by subsequent segment-memory callbacks. These do not modify
 * host segments, stack state, general registers, or flags. A nested load
 * argument is evaluated using the previous segment state, before the write.
 * SS/CS setters are intentionally not supported. */
uint16_t dos_get_ds(void);
uint16_t dos_get_es(void);
uint16_t dos_get_cs(void);
uint16_t dos_get_ss(void);
void dos_set_ds(uint16_t segment);
void dos_set_es(uint16_t segment);

/* Explicit target stack word effects. PUSH evaluates its value first,
 * decrements the target SP modulo 65536, and writes through current SS; POP
 * reads through current SS at old SP, then increments SP modulo 65536.
 * The word access must fit in the target segment. These calls represent
 * architectural effects, not host stack manipulation or callable frames.
 * Nested segment getters/setters represent a single source instruction. */
void dos_stack_push16(uint16_t value);
uint16_t dos_stack_pop16(void);

/* Current simulated target SP. The region compiler accepts an explicit
 * same-SP unsigned mask for dos_set_sp (with dead arithmetic flags), not
 * arbitrary stack rewrites. Neither callback accesses the host stack. */
uint16_t dos_get_sp(void);
void dos_set_sp(uint16_t target_sp);

/* Explicit target direction-flag effect (CLD). Native implementations
 * update simulated DF, never the host CPU flags. */
void dos_clear_direction_flag(void);

/* Explicit interrupt-local unsigned memory update on the current target
 * segment. These denote one architectural instruction boundary on the
 * single executing CPU; a target interrupt handler can observe the value
 * before or after, not a software load/store gap. They do not mask IRQs,
 * imply LOCK, guarantee host/SMP/DMA/bus/device atomicity, or change IF/DF.
 * The caller must supply valid writable memory (no executing-code alias),
 * and the compiler requires a dead-arithmetic-flags contract. No ordinary
 * memory isolation is inferred. Native test callbacks model one event,
 * not actual atomic host memory access. */
void dos_ds_irq_local_or8(uint16_t offset, uint8_t literal);
void dos_ds_irq_local_or16(uint16_t offset, uint16_t literal);
void dos_ds_irq_local_and8(uint16_t offset, uint8_t literal);
void dos_ds_irq_local_and16(uint16_t offset, uint16_t literal);
void dos_ds_irq_local_xor8(uint16_t offset, uint8_t literal);
void dos_ds_irq_local_xor16(uint16_t offset, uint16_t literal);
void dos_ds_irq_local_add8(uint16_t offset, uint8_t literal);
void dos_ds_irq_local_add16(uint16_t offset, uint16_t literal);
void dos_ds_irq_local_sub8(uint16_t offset, uint8_t literal);
void dos_ds_irq_local_sub16(uint16_t offset, uint16_t literal);

void dos_cs_irq_local_or8(uint16_t offset, uint8_t literal);
void dos_cs_irq_local_or16(uint16_t offset, uint16_t literal);
void dos_cs_irq_local_and8(uint16_t offset, uint8_t literal);
void dos_cs_irq_local_and16(uint16_t offset, uint16_t literal);
void dos_cs_irq_local_xor8(uint16_t offset, uint8_t literal);
void dos_cs_irq_local_xor16(uint16_t offset, uint16_t literal);
void dos_cs_irq_local_add8(uint16_t offset, uint8_t literal);
void dos_cs_irq_local_add16(uint16_t offset, uint16_t literal);
void dos_cs_irq_local_sub8(uint16_t offset, uint8_t literal);
void dos_cs_irq_local_sub16(uint16_t offset, uint16_t literal);

void dos_es_irq_local_or8(uint16_t offset, uint8_t literal);
void dos_es_irq_local_or16(uint16_t offset, uint16_t literal);
void dos_es_irq_local_and8(uint16_t offset, uint8_t literal);
void dos_es_irq_local_and16(uint16_t offset, uint16_t literal);
void dos_es_irq_local_xor8(uint16_t offset, uint8_t literal);
void dos_es_irq_local_xor16(uint16_t offset, uint16_t literal);
void dos_es_irq_local_add8(uint16_t offset, uint8_t literal);
void dos_es_irq_local_add16(uint16_t offset, uint16_t literal);
void dos_es_irq_local_sub8(uint16_t offset, uint8_t literal);
void dos_es_irq_local_sub16(uint16_t offset, uint16_t literal);

#endif
