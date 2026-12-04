#ifndef PLATFORM_DOS_TEXT_H
#define PLATFORM_DOS_TEXT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <stdint.h>

#include <dos.h>
#include <conio.h>

#include "dosmem.h"

#ifndef __cplusplus
typedef enum bool { false, true } bool ;
#endif

#define _VIDREGS_LEN 8

typedef enum VideoMode {
    MODE_80X25,
    MODE_80X43,
    MODE_80X50,
    MODE_80X60,
    MODE_132X25,
    MODE_132X43,
    MODE_132X50,
    MODE_132X60,
} VideoMode;

extern char *mode_dict[_VIDREGS_LEN];

typedef struct {
    int eax_scanlines;
    int ebx_vertres; 
    int eax_fontsize;
    int cols;
    int rows;
} _vidTextRegs;

/* VESA */
#pragma pack(push, 1)
typedef struct {
	char signature[4];	    /* must be "VESA" to indicate valid VBE support */
	uint16_t version;		/* VBE version; high byte is major version, low byte is minor version */
	uint32_t oem;			/* segment:offset pointer to OEM */
	uint32_t capabilities;  /* bitfield that describes card capabilities */
	uint32_t video_modes;	/* segment:offset pointer to list of supported video modes */
	uint16_t video_memory;	/* amount of video memory in 64KB blocks */
	uint16_t software_rev;	/* software revision */
	uint32_t vendor;		/* segment:offset to card vendor string */
	uint32_t product_name;	/* segment:offset to card model name */
	uint32_t product_rev;	/* segment:offset pointer to product revision */
	char reserved[222];		/* reserved for future expansion */
	char oem_data[256];		/* OEM BIOSes store their strings in this area */
} VbeInfoStructure;         /* 512 bytes, layout fijo VBE */
#pragma pack(pop)

extern VbeInfoStructure *vbe_info;

/* CONSTANTS ===========================================================================*/
/* VGA Regs */
#define ATTR_ADDR 0x3c0
#define MISC_ADDR 0x3c2
#define VGAENABLE_ADDR 0x3c3
#define SEQU_ADDR 0x3c4
#define GRAC_ADDR 0x3ce
#define CRTC_ADDR 0x3d4
#define STATUS_ADDR 0x3da
#define CHIPSTECH_ADDR 0x3d6
#define VIDEO_BUFFER_ADDR 0xB8000

/* PROTOYPES ===========================================================================*/

int setTextMode(VideoMode textmode, bool clear);

void unProtectCRTC(void);
unsigned char registerIn(int, char);
void registerOut(int, char, unsigned char);

#endif
