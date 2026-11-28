#ifndef CASM_DOS_RELOCATION_H
#define CASM_DOS_RELOCATION_H

#include <stdint.h>

/* Return a packed DOS segment:offset, adding the executable's load
 * paragraph to link_segment modulo 65536. A native host provides the
 * loader context; this is not a host pointer conversion. */
uint32_t dos_relocated_address(uint16_t link_segment, uint16_t offset);

#endif
