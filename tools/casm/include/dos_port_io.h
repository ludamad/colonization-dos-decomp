#ifndef CASM_DOS_PORT_IO_H
#define CASM_DOS_PORT_IO_H

#include <stdint.h>

/* Abstract 16-bit I/O address space. Each invocation performs exactly one
 * device transaction of the indicated width. A portable host supplies these
 * functions with its simulated/emulated devices, not privileged host I/O. */
uint8_t dos_in8(uint16_t port);
uint16_t dos_in16(uint16_t port);
void dos_out8(uint16_t port, uint8_t value);
void dos_out16(uint16_t port, uint16_t value);
/* Model the emulated processor's interrupt-enable flag, not host flags. */
void dos_cli(void);
void dos_sti(void);

#endif
