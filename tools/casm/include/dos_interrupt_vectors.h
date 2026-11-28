#ifndef CASM_DOS_INTERRUPT_VECTORS_H
#define CASM_DOS_INTERRUPT_VECTORS_H
#include <stdint.h>

/* Simulated target DOS vector-table and current-CS memory effects only.
 * These are not native operating-system calls and must never manipulate host
 * interrupts, host segment registers, host vectors or host stacks.
 * Slots are separate in-segment, two-byte static code-segment data words,
 * disjoint from executing code and the active simulated stack. The target
 * service returns in balanced state; DS is restored after set/restore.
 * The backend models query/write/read/set order and segment selection. */
void dos_save_interrupt_vector_cs(uint8_t vector, uint16_t offset_slot, uint16_t segment_slot);
void dos_set_interrupt_vector_cs(uint8_t vector, uint16_t handler_offset);
void dos_restore_interrupt_vector_cs(uint8_t vector, uint16_t offset_slot, uint16_t segment_slot);

#endif
