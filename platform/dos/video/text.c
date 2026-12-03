#include "text.h"

/* GLOBALS ================================================================= */

unsigned short *textmemptr = NULL;
unsigned short *backbuffer = NULL;

unsigned char VIDEO_COLS = 80;
unsigned char VIDEO_ROWS = 25;

unsigned char currentCursorX = 0;
unsigned char currentCursorY = 0;

/* FUNCTIONS =============================================================== */
/* Text-mode ASM Pragmas */
typedef struct {
    int eax_scanlines;
    int ebx_vertres; 
    int eax_fontsize;
    int cols;
    int rows;
} _vidTextRegs;

/*
    0x1114 -> 8x8 font 
    0x1112 -> 8x16 font
*/
#define _VIDREGS_LEN 8

_vidTextRegs _vidregs[_VIDREGS_LEN] = {
    {0x1202, 0x30, 0x1114, 80, 25},             /* 80x25*/
    {0x1201, 0x30, 0x1112, 80, 43},             /* 80x43*/
    {0x1202, 0x30, 0x1112, 80, 50},           /* 80x50*/
    {0x1202, 0x30, 0x1112, 80, 60},           /* 80x60*/
    {0x4F02, 0x8109, 0x1112, 135, 25},           /* 135x25*/
    {0x4F02, 0x810A, 0x1112, 135, 43},           /* 135x43*/
    {0x4F02, 0x810A, 0x1112, 135, 50},           /* 135x50*/
    {0x4F02, 0x810A, 0x1112, 135, 60}            /* 135x60*/
};

_vidTextRegs * _get_txt_mode_regs(TextMode textmode){
    switch(textmode){
        case HAL_VID_80X25:
            return &_vidregs[0];
        case HAL_VID_80X43:
            return &_vidregs[1];
        case HAL_VID_80X50:
            return &_vidregs[2];
        case HAL_VID_80X60:
            return &_vidregs[3];
        case HAL_VID_132X25:
            return &_vidregs[4];
        case HAL_VID_132X43:
            return &_vidregs[5];
        case HAL_VID_132X50:
            return &_vidregs[6];
        case HAL_VID_132X60:
            return &_vidregs[7];
        default:
            return &_vidregs[0];
    }

    return &_vidregs[0];
}

_vidTextRegs * _get_current_txt_mode(){
    return &_vidregs[0];
}

void hal_vid_setTextMode(TextMode textmode, bool clear){
    union REGS regs;
    _vidTextRegs *regsdata = NULL;

    regsdata = _get_txt_mode_regs(textmode);

    /* Set function AH=12h, AL=02h for 400 scandlines 
    regs.x.eax = 0x1202;
    */
    regs.x.eax = regsdata->eax_scanlines;

    /* Set BL=30h for Select Vertical Res. subroutine. 
    regs.h.bl = 0x1202;
    */
    regs.h.bl = regsdata->ebx_vertres;

    int386(0x10, &regs, &regs);
    
    /* AX=0003h -> Clear screen, 0083h -> Do not clear. */
    regs.x.eax = 
        (clear == true) ? 0x0003 : 0x0083;
    int386(0x10, &regs, &regs);
    
    /* AH=11h, AL=14h, Load 8x16h ROM font. */
    regs.x.eax = regsdata->eax_fontsize;

    /* BL=0h Font block zero. */
    regs.h.bl = 0x0;
    int386(0x10, &regs, &regs);

    /* Set row and col sizes for metadata*/
    VIDEO_COLS = regsdata->cols;
    VIDEO_ROWS = regsdata->rows;
}

void hal_txt_init(void)
{
    hal_vid_setTextMode(HAL_VID_80X25, false);
    textmemptr = (unsigned short *)0xB8000;
}

void hal_txt_close(void)
{
    hal_vid_setTextMode(HAL_VID_80X25, false);
}

unsigned short hal_txt_getBufferSize(void)
{
    return (unsigned short)(VIDEO_COLS * VIDEO_ROWS);
}

void hal_txt_clearBuffer(unsigned short *buffer)
{
    int i = 0;
    int size = 0;

    if (!buffer) {
        return;
    }

    size = (int)hal_txt_getBufferSize();
    while (i < size) {
        buffer[i] = ' ';
        i++;
    }
}

void hal_txt_refresh(void)
{
    /* DOS writing to textmemptr (0xB8000) is direct */
}

void hal_txt_putCursor(unsigned char x, unsigned char y)
{
    unsigned short temp = 0;

    currentCursorX = x;
    currentCursorY = y;
    temp = (unsigned short)(currentCursorY * VIDEO_COLS + currentCursorX);

    outp(0x3D4, 14);
    outp(0x3D5, (unsigned char)(temp >> 8));
    outp(0x3D4, 15);
    outp(0x3D5, (unsigned char)temp);
}

#ifndef STANDALONE

int main(){
    char key,
    int i=0;
    _vidTextRegs *current_mode = _get_current_mode();

    printf("\nText mode testing routine, by Vincebus Riveruptum. 2026");
    printf("\n\n Press any key to switch cycle text mode...");
    

    while(key != 1 ){ /* ESC*/
        key = getch();

        if(key == 1){
            getch();
            continue;
        }

        i = i % _VIDREGS_LEN;
        hal_vid_setTextMode(i);
        i++;
    }

    return 0;
}

#endif