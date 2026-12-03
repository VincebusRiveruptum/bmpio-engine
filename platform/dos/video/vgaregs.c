#include "vgaregs.h"

void unProtectCRTC(void) {
    int v;
    outp(CRTC_ADDR, 0x11);           // Index = 11h
    v = inp(CRTC_ADDR + 1);          // Read from 3d5h
    v = v & 0x7F;                        // Set bit 7 to 0
    outp(CRTC_ADDR, 0x11);           // Index = 11h again
    outpw(CRTC_ADDR, 0x11 | (v << 8)); // Write to unprotect
}

// Returns the value contained in the specified register.
unsigned char registerIn(int controller, char index) {
    unsigned char value;

    switch (controller) {
        case MISC_ADDR:
            value = inp(0x3cc);
            break;

        case ATTR_ADDR:
            inp(STATUS_ADDR);         // Reset flip-flop
            outp(ATTR_ADDR, index);
            value = inp(ATTR_ADDR + 1);
            break;

        case SEQU_ADDR:
        case GRAC_ADDR:
        case CRTC_ADDR:
        case CHIPSTECH_ADDR:
            outp(controller, index); // Set index
            value = inp(controller + 1);
            break;

        case VGAENABLE_ADDR:
        default:
            value = inp(controller); // Default case
            break;
    }

    outp(ATTR_ADDR, 0x20); // Allow screen writes
    return value;              // Return the value
}

// Writes the value to the specified register.
void registerOut(int controller, char index, unsigned char value) {
    switch (controller) {
        case ATTR_ADDR:
            inp(STATUS_ADDR);               // Reset flip-flop
            outp(ATTR_ADDR, index);
            outp(ATTR_ADDR, value);         // Write value
            break;

        case SEQU_ADDR:
            if (index == 1) {
                outpw(SEQU_ADDR, 0x0100);            // Reset sequencer
                outpw(SEQU_ADDR, (value << 8) | 1);  // Write value
                outpw(SEQU_ADDR, 0x0300);            // Restore sequencer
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
            outp(controller, value);  // Write to port
            break;
    }

    outp(ATTR_ADDR, 0x20);  // Allow screen writes
}

