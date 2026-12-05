/*
 *  VGA-VESA Simple DOS Driver library 
 *  Vincebus Riveruptum - 2026
 *  
 *  Free to use. Currently on a experimental stage.
 *
 *  The author is not responsible for any damages caused by
 *  misuse of this program.
*/

#include "vidlib.h"

/* GLOBALS ================================================================= */

VbeInfoStructure *vbe_info = NULL;

static uint16_t vbe_seg = 0;   /* buffer real-mode segment  */
static uint16_t vbe_sel = 0;   /* selector used to free it  */

unsigned short *textmemptr = (unsigned short *)0xB8000;
unsigned char *graphmemptr = (unsigned char *)0xA0000;

unsigned char VIDEO_COLS = 80;
unsigned char VIDEO_ROWS = 25;
unsigned char currentCursorX = 0;
unsigned char currentCursorY = 0;

unsigned char current_mode = MODE_80X25;

bool enable_page_flipping = true;
unsigned char currentPage = 0;
unsigned char nextPage = 1;
unsigned long pageOffsets[NUM_PAGES];

union REGS regs;

char *mode_dict[_VIDREGS_LEN] = {
    "80x25",
    "80x43",
    "80x50",
    "80x60",
    "132x25",
    "132x43",
    "132x50",
    "132x60",
    "Mode 13h",
    "Mode X",
};

/* FUNCTIONS =============================================================== 
    0x1114 -> 8x8 font 
    0x1112 -> 8x16 font
*/

_vidTextRegs _vidregs[_VIDREGS_LEN] = {
    {0x1202, 0x30, 0x1114, 80, 25},     /* 80x25*/
    {0x1201, 0x30, 0x1112, 80, 43},     /* 80x43*/
    {0x1202, 0x30, 0x1112, 80, 50},     /* 80x50*/
    {0x1202, 0x30, 0x1112, 80, 60},     /* 80x60*/
    {0x4F02, 0x8109, 0x1112, 135, 25},  /* 135x25*/
    {0x4F02, 0x810A, 0x1112, 135, 43},  /* 135x43*/
    {0x4F02, 0x810B, 0x1112, 135, 50},  /* 135x50*/
    {0x4F02, 0x810C, 0x1112, 135, 60}   /* 135x60*/
};

_vidTextRegs * _get_txt_mode_regs(VideoMode videomode){
    switch(videomode){
        case MODE_80X25:
            return &_vidregs[0];
        case MODE_80X43:
            return &_vidregs[1];
        case MODE_80X50:
            return &_vidregs[2];
        case MODE_80X60:
            return &_vidregs[3];
        case MODE_132X25:
            return &_vidregs[4];
        case MODE_132X43:
            return &_vidregs[5];
        case MODE_132X50:
            return &_vidregs[6];
        case MODE_132X60:
            return &_vidregs[7];
        default:
            return &_vidregs[0];
    }

    return &_vidregs[0];
}

_vidTextRegs * _get_current_txt_mode(){
    return &_vidregs[0];
}

void unProtectCRTC(void) {
    int v;
    outp(CRTC_ADDR, 0x11);           /* Index = 11h */
    v = inp(CRTC_ADDR + 1);          /* Read from 3d5h */
    v = v & 0x7F;                    /* Set bit 7 to 0 */
    outp(CRTC_ADDR, 0x11);           /* Index = 11h again */
    outpw(CRTC_ADDR, 0x11 | (v << 8)); /* Write to unprotect */
}

/* Returns the value contained in the specified register. */
unsigned char registerIn(int controller, char index) {
    unsigned char value;

    switch (controller) {
        case MISC_ADDR:
            value = inp(0x3cc);
            break;

        case ATTR_ADDR:
            inp(STATUS_ADDR);         /* Reset flip-flop */
            outp(ATTR_ADDR, index);
            value = inp(ATTR_ADDR + 1);
            break;

        case SEQU_ADDR:
        case GRAC_ADDR:
        case CRTC_ADDR:
        case CHIPSTECH_ADDR:
            outp(controller, index); /* Set index */
            value = inp(controller + 1);
            break;

        case VGAENABLE_ADDR:
        default:
            value = inp(controller); /* Default case */
            break;
    }

    outp(ATTR_ADDR, 0x20); /* Allow screen writes */
    return value;          /* Return the value */
}

/* Writes the value to the specified register.*/
void registerOut(int controller, char index, unsigned char value) {
    switch (controller) {
        case ATTR_ADDR:
            inp(STATUS_ADDR);               /* Reset flip-flop */
            outp(ATTR_ADDR, index);
            outp(ATTR_ADDR, value);         /* Write value */
            break;

        case SEQU_ADDR:
            if (index == 1) {
                outpw(SEQU_ADDR, 0x0100);            /* Reset sequencer */
                outpw(SEQU_ADDR, (value << 8) | 1);  /* Write value */
                outpw(SEQU_ADDR, 0x0300);            /* Restore sequencer */
                break;
            }
        case GRAC_ADDR:
        case CRTC_ADDR:
        case CHIPSTECH_ADDR:
            outpw(controller, (index | (value << 8)));
            break;

        case MISC_ADDR:
        case VGAENABLE_ADDR:
        default:
            outp(controller, value);  /* Write to port */
            break;
    }

    outp(ATTR_ADDR, 0x20);  /* Allow screen writes */
}

unsigned short getBufferSize(void){
    return (unsigned short)(VIDEO_COLS * VIDEO_ROWS);
}

/* Retrives current adapter VBE info. */
int get_vbe_info(void) {
    RMREGS rm;
    VbeInfoStructure *buf;

    vbe_info = NULL;

    if (!vbe_seg && !dpmi_dos_alloc(512 / 16, &vbe_seg, &vbe_sel))
        return 0;

    /* DOS/4GW: the first MB is identity-mapped (1:1) in the flat model. */
    buf = (VbeInfoStructure *)((uint32_t)vbe_seg << 4);

    memset(buf, 0, 512);
    memcpy(buf->signature, "VBE2", 4);   /* request extended VBE 2.0+ info */

    memset(&rm, 0, sizeof rm);
    rm.eax = 0x4F00;
    rm.es  = vbe_seg;
    rm.edi = 0;

    if (!dpmi_real_int(0x10, &rm) ||
        (rm.eax & 0xFFFF) != 0x004F ||
        memcmp(buf->signature, "VESA", 4) != 0) {
        return 0;                              /* no VBE support */
    }

    vbe_info = buf;                            /* publish only if valid */
    return 1;
}

void display_vbe_info(void){
    if(vbe_info == NULL){
        fprintf(stderr, "No VBE info available yet.\n");
        return;
    }

    printf("\nVersion : %u.%u", vbe_info->version >> 8, vbe_info->version & 0xFF);
    printf("\nOEM : %s", rm_ptr(vbe_info->oem));
    printf("\nVideo memory : %u KB", (unsigned)vbe_info->video_memory * 64);
    if (vbe_info->version >= 0x0200) {
        printf("\nSoftware Rev. : %04X", vbe_info->software_rev);
        printf("\nVendor : %s", rm_ptr(vbe_info->vendor));
        printf("\nProduct Name : %s", rm_ptr(vbe_info->product_name));
        printf("\nProduct Rev. : %s", rm_ptr(vbe_info->product_rev));
    }
}

/* ======================================================== */
/* *
    Mode 13 and X stuff                                     */
/* ======================================================== */

int setVideoMode13(){
    regs.x.eax = 0x0013;
    int386(0x10, &regs, &regs);

    /* TODO: Return cflag status */
    return 1;
}

int setVideoModeX(void){
    int i = 0;

    setVideoMode13();

    outpw(CRTC_ADDR, 0x0011);
    outpw(SEQU_ADDR, 0x0604);
    outpw(CRTC_ADDR, 0xE317);
    outpw(CRTC_ADDR, 0x0014);
    outpw(SEQU_ADDR, 0x0F02);

    for (i = 0; i < NUM_PAGES; i++) {
        pageOffsets[i] = (unsigned long)i * PAGE_SIZE;
    }

    modex_clearScreen();

    /* TODO: Return cflag status */
    return 1;
}

void setPage(unsigned char page){
    unsigned short start_addr = 0;

    start_addr = (unsigned short)pageOffsets[page];

    outpw(CRTC_ADDR, (unsigned short)(0x0C | (start_addr & 0xFF00)));
    outpw(
        CRTC_ADDR,
        (unsigned short)(0x0D | ((start_addr << 8) & 0xFF00))
    );
}

void modex_flipPage(void){
    waitVsync();
    setPage(nextPage);
    currentPage = nextPage;
    nextPage = (currentPage + 1) % NUM_PAGES;
}

void modex_clearScreen(void){
    /* Map Mask = 0Fh: all 4 planes at once. 64KB per plane covers
       every page (NUM_PAGES * PAGE_SIZE = 48000 bytes). */
    outpw(SEQU_ADDR, 0x0F02);
    memset(graphmemptr, 0, 0x10000);
}

void modex_selectPlane(unsigned char plane){
    outp(SEQU_ADDR, 0x02);
    outp(SEQU_ADDR + 1, (unsigned char)(0x01 << plane));
}

void modex_putPixel(int x, int y, char color){
    unsigned long offs = 0;

    modex_selectPlane((unsigned char)(x & 3));

    if (enable_page_flipping == 1) {
        offs = (unsigned long)((y << 6) + (y << 4) + (x >> 2)) +
            pageOffsets[nextPage];
    } else {
        offs = (unsigned long)((y << 6) + (y << 4) + (x >> 2));
    }

    /*v_putPixelASM(offs, (unsigned char)color);*/
    *(graphmemptr + offs) = (unsigned char) color;
}

unsigned char modex_getPixel(int x, int y){
    unsigned long offs; 

    if (enable_page_flipping == 1) {
        offs = (unsigned long)((y << 6) + (y << 4) + (x >> 2)) +
            pageOffsets[nextPage];
    } else {
        offs = (unsigned long)((y << 6) + (y << 4) + (x >> 2));
    }

    return *(graphmemptr + offs);
}

void modex_drawRect(
    unsigned int x1,
    unsigned int y1,
    unsigned int x2,
    unsigned int y2,
    unsigned char color
) {
    unsigned int i = 0;
    unsigned int j = 0;
    unsigned long offs = 0;

    /* TODO: Refactor for a 1D planar version */
    for (j = y1; j < y2; j++) {
        for (i = x1; i < x2; i++) {
            if (enable_page_flipping == 1) {
                offs = (unsigned long)((j << 6) + (j << 4) + (i >> 2)) +
                    pageOffsets[nextPage];
            } else {
                offs = (unsigned long)((j << 6) + (j << 4) + (i >> 2));
            }

            outp(SEQU_ADDR, 0x02);
            outp(SEQU_ADDR + 1, 0x0F);
            
            /*v_putPixelASM(offs, (unsigned char)color);*/
            *(graphmemptr + offs) = (unsigned char) color;

        }
    }
}

void modex_fillRect(
    unsigned int x1,
    unsigned int y1,
    unsigned int x2,
    unsigned int y2,
    unsigned char color
) {
    unsigned int y = 0;
    unsigned int width_pixels = 0;
    unsigned int width_bytes = 0;
    unsigned int start_x_byte = 0;
    unsigned long page_offs = 0;
    unsigned long row_offs = 0;

    width_pixels = x2 - x1;
    width_bytes = width_pixels >> 2;
    start_x_byte = x1 >> 2;
    page_offs = pageOffsets[nextPage];

    outp(SEQU_ADDR, 0x02);
    outp(SEQU_ADDR + 1, 0x0F);

    for (y = y1; y < y2; y++) {
        row_offs = page_offs + (y << 6) + (y << 4) + start_x_byte;
        
        memset((void*)(graphmemptr + row_offs), color, width_bytes);
    }
}

void waitVsync(void){
    _waitVsync_asm();
}

void setPal(
    char color,
    unsigned char r,
    unsigned char g,
    unsigned char b
    
) {
    outp(0x3C8, (unsigned char)color);
    outp(0x3C9, r);
    outp(0x3C9, g);
    outp(0x3C9, b);
}

/* ======================================================== */
/* TOP LAYER FUNCTIONS                                      */
/* ======================================================== */

void clearBuffer(unsigned short *buffer){
    int i = 0;
    int size = 0;

    if (!buffer) {
        return;
    }

    size = (int)getBufferSize();
    while (i < size) {
        buffer[i] = ' ';
        i++;
    }
}

int setTextMode(VideoMode videomode, bool clear){

    _vidTextRegs *regsdata = NULL;

    regsdata = _get_txt_mode_regs(videomode);

    /* Set function AH=12h, AL=02h for 400 scandlines 
    regs.x.eax = 0x1202;
    */
    regs.x.eax = regsdata->eax_scanlines;

    /* Set BL=30h for Select Vertical Res. subroutine. 
    regs.h.bl = 0x1202;
    */
    regs.x.ebx = regsdata->ebx_vertres;

    int386(0x10, &regs, &regs);
    
    /* AX=0003h -> Clear screen, 0083h -> Do not clear. */
    if(videomode < 5){
        regs.x.eax = 
        (clear == true) ? 0x0003 : 0x0083;
        int386(0x10, &regs, &regs);
    }
    
    /* AH=11h, AL=14h, Load 8x16h ROM font. */
    regs.x.eax = regsdata->eax_fontsize;

    /* BL=0h Font block zero. */
    regs.h.bl = 0x0;
    int386(0x10, &regs, &regs);

    /* Set row and col sizes for metadata*/
    VIDEO_COLS = regsdata->cols;
    VIDEO_ROWS = regsdata->rows;

    current_mode = videomode;

    return 1;
}

void putCursor(unsigned char x, unsigned char y){
    unsigned short temp = 0;

    currentCursorX = x;
    currentCursorY = y;
    temp = (unsigned short)(currentCursorY * VIDEO_COLS + currentCursorX);

    outp(0x3D4, 14);
    outp(0x3D5, (unsigned char)(temp >> 8));
    outp(0x3D4, 15);
    outp(0x3D5, (unsigned char)temp);
}

int setVideoMode(VideoMode videomode, bool clear){
    int cflag;

    if(videomode <= MODE_132X60){
        cflag = setTextMode(videomode, clear);
    }else{
        switch(videomode){
            case MODE_13h:
                cflag = setVideoMode13();
                break;
            case MODE_X:
                cflag = setVideoModeX();
                break;
            default:
                cflag = -1;
                break;
        }
    }

    if(cflag){
        current_mode = videomode;
    }else{
        current_mode = 255;
    }

    return 1;
}

/* ==================================================================*/
/* ==================================================================*/
/* ==================================================================*/

#ifdef STANDALONE

int main(){
    char key = 0;
    int i=0;
    int cflag = 0;

    printf("\nText mode testing routine, by Vincebus Riveruptum. 2026");
    
    if (!get_vbe_info())
        fprintf(stderr, "\nVBE not available.");

    display_vbe_info();
    
    printf("\nPress any key to cycle text mode...");
    
    while(key != 27 ){ /* ESC*/
        i = i % _VIDREGS_LEN;

        printf("\nMode %s - [%d]", mode_dict[i], i);

        key = getch();

        if(key == 27) continue;
        
        cflag = setVideoMode(i,false);

        if(!cflag){
            fprintf(stderr, "\nMode not supported.");
        }

        i++;
    }

    setTextMode(MODE_80X25, true);

    printf("\n Test finished.");

    return 0;
}

#endif
