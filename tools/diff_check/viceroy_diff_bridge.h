#ifndef VICEROY_DIFF_BRIDGE_H
#define VICEROY_DIFF_BRIDGE_H
#include <stdint.h>
/* Single-threaded bridge. RAM must point to a complete 1 MiB image.
 * Entry IP is image-linear, CS image-relative. Register arguments: AX, DX,
 * BX, CX in that order. Return widths: 0=void, 1=AL, 2=AX, 4=DX:AX. */
int vdiff_load_ram(const uint8_t *ram_1mb, uint32_t ds_base);
int vdiff_export_ram(uint8_t *ram_1mb, uint32_t ds_base);
int vdiff_func_count(void);
const char *vdiff_func_name(int idx);
uint32_t vdiff_func_dos_ip(int idx);
uint16_t vdiff_func_dos_cs(int idx);
int vdiff_func_nargs(int idx);
int vdiff_func_call_conv(int idx);
int vdiff_func_return_width(int idx);
int32_t vdiff_call(int idx, const int16_t *args, int nargs);
#endif
