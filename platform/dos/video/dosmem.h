#ifndef DOSMEM_H
#define DOSMEM_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <i86.h>
#include <dos.h>

#pragma pack(push, 1)
typedef struct {
    uint32_t edi, esi, ebp, reserved, ebx, edx, ecx, eax;
    uint16_t flags, es, ds, fs, gs, ip, cs, sp, ss;
} RMREGS;                                   /* 50 bytes, formato DPMI 0x0300 */
#pragma pack(pop)

int dpmi_dos_alloc(uint16_t paragraphs, uint16_t *seg, uint16_t *sel);
void dpmi_dos_free(uint16_t sel);
int dpmi_real_int(uint8_t intno, RMREGS *rm);
char *rm_ptr(uint32_t segoff);
#endif

