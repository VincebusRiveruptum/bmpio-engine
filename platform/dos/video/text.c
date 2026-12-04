#include "text.h"

/* GLOBALS ================================================================= */

unsigned short *textmemptr = (unsigned short *)0xB8000;;

unsigned char VIDEO_COLS = 80;
unsigned char VIDEO_ROWS = 25;

unsigned char currentCursorX = 0;
unsigned char currentCursorY = 0;

/* FUNCTIONS =============================================================== */
/* Text-mode ASM Pragmas */

/*
    0x1114 -> 8x8 font 
    0x1112 -> 8x16 font
*/

_vidTextRegs _vidregs[_VIDREGS_LEN] = {
    {0x1202, 0x30, 0x1114, 80, 25},             /* 80x25*/
    {0x1201, 0x30, 0x1112, 80, 43},             /* 80x43*/
    {0x1202, 0x30, 0x1112, 80, 50},           /* 80x50*/
    {0x1202, 0x30, 0x1112, 80, 60},           /* 80x60*/
    {0x4F02, 0x8109, 0x1112, 135, 25},           /* 135x25*/
    {0x4F02, 0x810A, 0x1112, 135, 43},           /* 135x43*/
    {0x4F02, 0x810B, 0x1112, 135, 50},           /* 135x50*/
    {0x4F02, 0x810C, 0x1112, 135, 60}            /* 135x60*/
};

_vidTextRegs * _get_txt_mode_regs(TextMode textmode){
    switch(textmode){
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

void setTextMode(TextMode textmode, bool clear){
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
    regs.x.ebx = regsdata->ebx_vertres;

    int386(0x10, &regs, &regs);
    
    /* AX=0003h -> Clear screen, 0083h -> Do not clear. */
    if(textmode < 5){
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
}

unsigned short getBufferSize(void){
    return (unsigned short)(VIDEO_COLS * VIDEO_ROWS);
}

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

void refresh(void){
    /* DOS writing to textmemptr (0xB8000) is direct */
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

#ifdef STANDALONE

int main(){
    char key;
    int i=0;
    _vidTextRegs *current_mode = _get_current_txt_mode();

    printf("\nText mode testing routine, by Vincebus Riveruptum. 2026");
    printf("\nPress any key to cycle text mode...");
    
    while(key != 27 ){ /* ESC*/
        i = i % _VIDREGS_LEN;

        printf("\nMode %s - [%d]", mode_dict[i], i);

        key = getch();

        if(key == 27) continue;
        
        setTextMode(i,false);

        i++;
    }

    setTextMode(current_mode, true);

    printf("\n Test finished.");

    return 0;
}

#endif