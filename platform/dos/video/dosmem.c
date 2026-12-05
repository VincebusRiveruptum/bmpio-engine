/* DPMI real-mode memory managmenet helpers */

#include "dosmem.h"

int dpmi_dos_alloc(uint16_t paragraphs, uint16_t *seg, uint16_t *sel) {
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0100;
    r.w.bx = paragraphs;
    int386(0x31, &r, &r);
    if (r.w.cflag) return 0;
    *seg = r.w.ax;
    *sel = r.w.dx;
    return 1;
}

void dpmi_dos_free(uint16_t sel) {
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0101;
    r.w.dx = sel;
    int386(0x31, &r, &r);
}

int dpmi_real_int(uint8_t intno, RMREGS *rm) {
    union REGS r;
    struct SREGS s;
    segread(&s);                 /* ES = DS (flat model) */
    memset(&r, 0, sizeof r);
    r.w.ax  = 0x0300;
    r.h.bl  = intno;
    r.h.bh  = 0;
    r.w.cx  = 0;                 /* do not copy anything from the stack */
    r.x.edi = (uint32_t)rm;      /* ES:EDI -> RMREGS structure */
    int386x(0x31, &r, &r, &s);
    return !r.w.cflag;
}

/* Converts real mode pointer seg:off to flat pointer  */
char *rm_ptr(uint32_t segoff) {
    if (segoff == 0) return "(null)";
    return (const char *)(((segoff >> 16) << 4) + (segoff & 0xFFFF));
}
