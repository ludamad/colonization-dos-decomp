#ifndef CASM_DOS_ATOMIC_EFFECTS_H
#define CASM_DOS_ATOMIC_EFFECTS_H

#include <stdint.h>

/* The portable host models target state; it never changes host CPU flags.
 * The uint16_t value is a linear local token in the CASM source subset:
 * restore it exactly once, LIFO, without copying, inspecting or escaping.
 * On the target it lives on the saved-flags stack, not in a C register. */
uint16_t dos_irq_save_disable(void);
void dos_irq_restore(uint16_t token);

/* One indivisible target byte read/exchange, returning the previous byte.
 * The host supplies a suitable simulation of this single transaction.
 * The current lowering supports only direct DS byte objects. */
uint8_t dos_atomic_exchange8(volatile uint8_t *address, uint8_t replacement);

#endif
