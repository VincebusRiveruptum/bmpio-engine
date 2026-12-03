#ifndef PLATFORM_DOS_TEXT_H
#define PLATFORM_DOS_TEXT_H

#include "../../../hal/hal_txt.h"
#include "../../../hal/hal_vid.h"
#include "vgaregs.h"

void hal_vid_setTextMode(struct TextMode textmode, bool reset);

#ifndef true
    #define true 1
#endif 

#ifndef false
    #define false 0
#endif
#endif