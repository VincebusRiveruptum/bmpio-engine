#ifndef PLATFORM_DOS_TEXT_H
#define PLATFORM_DOS_TEXT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>

#include "vgaregs.h"

#ifndef __cplusplus
typedef enum bool { false, true } bool ;
#endif

#define _VIDREGS_LEN 8

typedef enum TextMode {
    MODE_80X25,
    MODE_80X43,
    MODE_80X50,
    MODE_80X60,
    MODE_132X25,
    MODE_132X43,
    MODE_132X50,
    MODE_132X60,
} TextMode;

char *mode_dict[_VIDREGS_LEN] = {
    "80x25",
    "80x43",
    "80x50",
    "80x60",
    "132x25",
    "132x43",
    "132x50",
    "132x60",
};

typedef struct {
    int eax_scanlines;
    int ebx_vertres; 
    int eax_fontsize;
    int cols;
    int rows;
} _vidTextRegs;

void setTextMode(TextMode textmode, bool clear);

#endif
