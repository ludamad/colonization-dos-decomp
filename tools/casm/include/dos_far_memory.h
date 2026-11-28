#ifndef CASM_DOS_FAR_MEMORY_H
#define CASM_DOS_FAR_MEMORY_H

#include <stdint.h>

/*
 * Read an explicitly addressed 16-bit target segment and offset.
 * The host must implement these declarations using a simulated memory
 * backend. These are not host pointer conversions or OS/physical-memory
 * reads. The complete access must fit in the 64 KiB target segment.
 *
 * The 32-bit operation performs the equivalent of a 16-bit low-word
 * read followed by a 16-bit high-word read at offset+2. It need not be
 * an atomic snapshot; the simulated device determines observations.
 */
uint8_t dos_far_read8(uint16_t segment, uint16_t offset);
uint16_t dos_far_read16(uint16_t segment, uint16_t offset);
uint32_t dos_far_read32(uint16_t segment, uint16_t offset);

/* Explicit typed far-pointer transfer: set the simulated ES to the target
 * pointer's segment and return its 16-bit offset. The CASM compiler accepts
 * a declared far pointer, not an arbitrary numeric address. For native
 * fixtures, the ordinary pointer must be resolved through the fixture's
 * registered simulated segment/offset mapping (never by interpreting host
 * pointer bits as a target address). No host segment register is changed. */
uint16_t dos_load_es_offset(const void *typed_target_pointer);

#endif
