#include "common.h"

typedef unsigned char u8;

typedef int s32;

typedef unsigned int u32;

extern unsigned char gUndulateActiveFlags[];

void undulateSetAllFlags(void)
{
    s32 index;
    u8 *cursor;

    if (gUndulateActiveFlags)
    {
        cursor = &gUndulateActiveFlags[0x1F];
    }
    else
    {
        cursor = &gUndulateActiveFlags[0x1F];
    }
    for (index = 0; index < 32; index++)
    {
        *cursor = 1;
        cursor -= 1;
    }
}

void undulateSetFlag(u32 index, s32 value) {
    if (index < 0x20U) {
        gUndulateActiveFlags[index] = value;
    }
}

extern s32 undulateFlagMask;

void undulateSetAllBits(void) {
    undulateFlagMask = -1;
}

/* Sets or clears bit `index` of the 32-bit flag mask undulateFlagMask, read by undulateMaskTestBit.
 * kept: the one-member struct view gives the store its own alias set; the plain global does not. */
/* kept: the plain global undulateFlagMask (no view) is NOTSTRICT; the one-word view decides the emitted order. */
typedef struct {
    s32 value;
} MaskWord;

void undulateMaskSetBit(u32 index, s32 value) {
    if (index < 0x20U) {
        if (value != 0) {
            ((MaskWord *) &undulateFlagMask)->value |= 1 << index;
        } else {
            ((MaskWord *) &undulateFlagMask)->value &= ~(1 << index);
        }
    }
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
unsigned char gUndulateActiveFlags[32];
