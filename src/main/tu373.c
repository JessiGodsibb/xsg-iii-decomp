#include "common.h"

typedef signed char s8;

typedef float f32;

typedef unsigned char u8;

typedef int s32;

#include "main/njPlane.h"

void njPlaneInit(NjPlane *plane);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void *memset(void *, int, unsigned int);

typedef struct Tu373PlaneSlot {
    NjPlane plane;
    u8 unk_080[0x40];
} Tu373PlaneSlot;

/* The state block at gDigitReadoutState (0x550 bytes). Fields named by offset: their roles are not proven yet. */
typedef struct Tu373State {
    f32 field_000; /* 0x000 */
    f32 field_004; /* 0x004 */
    u8 unk_008[0x10 - 0x08];
    f32 field_010; /* 0x010 */
    f32 field_014; /* 0x014 */
    u8 unk_018[0x20 - 0x18];
    f32 field_020; /* 0x020 */
    f32 field_024; /* 0x024 */
    u8 unk_028[0x30 - 0x28];
    f32 pairs[6][2];          /* 0x030, pairs[i][0] at 0x30 + 8 * i */
    Tu373PlaneSlot planes[6]; /* 0x060, 0xC0 bytes per slot */
    f32 field_4E0[6];         /* 0x4E0 */
    s32 field_4F8;            /* 0x4F8 */
    s32 field_4FC;            /* 0x4FC */
    s32 field_500;            /* 0x500 */
    s32 field_504;            /* 0x504 */
    s32 field_508;            /* 0x508 */
    s32 field_50C;            /* 0x50C */
    s32 field_510;            /* 0x510 */
    s32 field_514;            /* 0x514 */
    s32 field_518;            /* 0x518 */
    s32 field_51C;            /* 0x51C */
    s32 field_520;            /* 0x520 */
    s32 field_524;            /* 0x524 */
    s32 field_528;            /* 0x528 */
    s32 field_52C;            /* 0x52C */
    s32 field_530;            /* 0x530 */
    s32 field_534;            /* 0x534 */
    s32 field_538;            /* 0x538 */
    s8 field_53C[6];          /* 0x53C */
    s8 field_542;             /* 0x542 */
    u8 unk_543[0x550 - 0x543];
} Tu373State;

extern Tu373State gDigitReadoutState;
extern s32 gDigitDisplayTable[14];

/* Resets the state block at gDigitReadoutState: stores the flag, loads the table words gDigitDisplayTable into the
 * offset fields and initialises the six planes of the block. */
void digitDisplayInit(s8 altLayout) {
    s32 planeIndex;

    gDigitReadoutState.field_542 = altLayout;
    if (altLayout == 0) {
        gDigitReadoutState.field_000 = gDigitDisplayTable[2];
        gDigitReadoutState.field_004 = gDigitDisplayTable[3];
    } else {
        f32 leadValue;
        leadValue = gDigitDisplayTable[0];
        gDigitReadoutState.field_004 = gDigitDisplayTable[1];
        gDigitReadoutState.field_010 = gDigitDisplayTable[2];
        gDigitReadoutState.field_014 = gDigitDisplayTable[3];
        gDigitReadoutState.field_000 = leadValue;
    }
    gDigitReadoutState.field_020 = gDigitDisplayTable[4];
    gDigitReadoutState.field_024 = gDigitDisplayTable[5];
    for (planeIndex = 0; planeIndex < 6; planeIndex++) {
        njPlaneInit(&gDigitReadoutState.planes[planeIndex].plane);
        njPlaneSetMode(&gDigitReadoutState.planes[planeIndex].plane, 2);
        gDigitReadoutState.pairs[planeIndex][0] = (gDigitDisplayTable[10] + planeIndex * 20);
        gDigitReadoutState.pairs[planeIndex][1] = (gDigitDisplayTable[11] + 4);
    }
    gDigitReadoutState.field_520 = 0;
    gDigitReadoutState.field_530 = 0;
    memset(gDigitReadoutState.field_53C, 0, 6);
    gDigitReadoutState.field_500 = 0;
    gDigitReadoutState.field_538 = 0;
    gDigitReadoutState.field_534 = 0;
    gDigitReadoutState.field_4FC = 0;
    gDigitReadoutState.field_4F8 = 0;
    gDigitReadoutState.field_50C = 0;
    gDigitReadoutState.field_508 = 0;
    gDigitReadoutState.field_518 = 0;
    gDigitReadoutState.field_514 = 0;
    gDigitReadoutState.field_504 = 0;
    /* kept: do-while(0) block (a reset macro) holds the 510/51C stores last */
    do {
        gDigitReadoutState.field_510 = 0;
        gDigitReadoutState.field_51C = 0;
    } while (0);
}

/* Sets the phase flag at 0x504 and clears the two counters at 0x4F8 and 0x4FC. */
void digitDisplayStartPhase(void) {
    gDigitReadoutState.field_504 = 1;
    gDigitReadoutState.field_4FC = 0;
    gDigitReadoutState.field_4F8 = 0;
}

/* Stores the two values, then counts the decimal digits of the first one into field 0x528 (at most 6). */
void digitDisplayCountDigits(s32 number, s32 secondNumber) {
    s32 digitIndex;
    s32 remaining;

    gDigitReadoutState.field_524 = number;
    gDigitReadoutState.field_52C = secondNumber;
    if (number < 0 || secondNumber < 0) {
        gDigitReadoutState.field_51C = 0;
        return;
    }
    if (gDigitReadoutState.field_51C == 0) {
        gDigitReadoutState.field_514 = 0;
        gDigitReadoutState.field_51C = 1;
        gDigitReadoutState.field_518 = 0;
    }
    gDigitReadoutState.field_528 = 0;
    remaining = gDigitReadoutState.field_524;
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        remaining /= 10;
        gDigitReadoutState.field_528++;
        if (remaining == 0) {
            break;
        }
    }
}

/* Writes the six decimal digits of value into digit slots 0x53C, trims the leading zeros and updates the mode flags. */
void digitDisplaySetValue(s32 number, s32 layoutKind, s8 altLayout, s32 storedWord) {
    s32 remaining;
    s32 digitIndex;
    s32 radix;

    gDigitReadoutState.field_538 = 1;
    gDigitReadoutState.field_530 = layoutKind;
    gDigitReadoutState.field_520 = 0;
    gDigitReadoutState.field_534 = 0;
    remaining = number;
    radix = 10;
    for (digitIndex = 5; digitIndex >= 0; digitIndex--) {
        gDigitReadoutState.field_53C[digitIndex] = remaining % radix;
        remaining = remaining / radix;
    }
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        if (gDigitReadoutState.field_53C[digitIndex] > 0) {
            gDigitReadoutState.field_534 = digitIndex;
            break;
        }
    }
    if (number == 0) {
        gDigitReadoutState.field_534 = 5;
    } else {
        for (digitIndex = 0; digitIndex < 6 - gDigitReadoutState.field_534; digitIndex++) {
            gDigitReadoutState.field_53C[digitIndex] =
                gDigitReadoutState
                    .field_53C[gDigitReadoutState.field_534 + digitIndex];
        }
    }
    gDigitReadoutState.field_534 = 6 - gDigitReadoutState.field_534;
    if (gDigitReadoutState.field_504 == 0 && altLayout == 0) {
        gDigitReadoutState.field_4F8 = 0;
        gDigitReadoutState.field_4FC = 0;
        gDigitReadoutState.field_504 = 1;
    }
    gDigitReadoutState.field_500 = storedWord;
    gDigitReadoutState.field_510 = 0;
    if (gDigitReadoutState.field_530 >= 2) {
        gDigitReadoutState.field_510 = 1;
    }
    if (altLayout == 0) {
        gDigitReadoutState.field_510 = 0;
    }
    if (gDigitReadoutState.field_510 == 0) {
        gDigitReadoutState.field_508 = 0;
        gDigitReadoutState.field_50C = 0;
        gDigitReadoutState.field_510 = 0;
    }
}

void stateTailReset(void)
{
    gDigitReadoutState.field_538 = 0;
    memset(gDigitReadoutState.field_53C, 0, 6);
    gDigitReadoutState.field_520 = 0;
    gDigitReadoutState.field_51C = 0;
}

void njPlaneSetOrigin(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetLevel(NjPlane *plane, f32 level);
double func_0030A358(s32 value);
double dpmul(double lhs, double rhs);
double func_00309E20(double lhs, double rhs);
float dptofp(double value);
s32 func_0030A410(double value);

/* Per-frame update: advances the counters, then recomputes the six planes and the pair offsets from the tables. */
void digitDisplayUpdate(void) {
    s32 planeIndex;
    s32 planeStride;
    s32 age;
    s32 width;
    s32 halfWidth;
    s32 levelCounter;
    s32 secondCounter;
    s32 phaseCounter;
    s32 capValue;
    s32 limitValue;

    if (gDigitReadoutState.field_538 != 0) {
        gDigitReadoutState.field_520 = gDigitReadoutState.field_520 + 1;
        if (gDigitReadoutState.field_504 != 0) {
            gDigitReadoutState.field_4FC =
                gDigitReadoutState.field_4FC + 1;
        }
        if (gDigitReadoutState.field_510 != 0) {
            gDigitReadoutState.field_50C =
                gDigitReadoutState.field_50C + 1;
        }
        if (gDigitReadoutState.field_51C != 0) {
            gDigitReadoutState.field_518 =
                gDigitReadoutState.field_518 + 1;
        }
    }
    if (gDigitReadoutState.field_520 >= 101) {
        gDigitReadoutState.field_520 = 100;
    }
    if (gDigitReadoutState.field_4FC >= 101) {
        gDigitReadoutState.field_4FC = 100;
    }
    if (gDigitReadoutState.field_50C >= 101) {
        gDigitReadoutState.field_50C = 100;
    }
    if (gDigitReadoutState.field_518 >= 101) {
        gDigitReadoutState.field_518 = 100;
    }
    for (planeIndex = 0, planeStride = 0; planeIndex < 6; planeIndex++, planeStride += 20) {
        njPlaneSetMode(&gDigitReadoutState.planes[planeIndex].plane, 0);
        age = gDigitReadoutState.field_520 - planeIndex;
        gDigitReadoutState.field_4E0[planeIndex] =
            dptofp(dpmul(func_0030A358(age - 2), 128.0));
        if (128.0f < gDigitReadoutState.field_4E0[planeIndex]) {
            gDigitReadoutState.field_4E0[planeIndex] = 128.0f;
        }
        if (gDigitReadoutState.field_4E0[planeIndex] < 0.0f) {
            gDigitReadoutState.field_4E0[planeIndex] = 0.0f;
        }
        width = 48 - 12 * age;
        if (width < 0) {
            width = 0;
        }
        halfWidth = width >> 1;
        gDigitReadoutState.pairs[planeIndex][0] = (gDigitDisplayTable[10] + planeStride - halfWidth);
        gDigitReadoutState.pairs[planeIndex][1] = (gDigitDisplayTable[11] - halfWidth + 2);
        width += 36;
        njPlaneSetOrigin(&gDigitReadoutState.planes[planeIndex].plane, width, width);
        levelCounter = gDigitReadoutState.field_50C;
        gDigitReadoutState.field_508 =
            func_0030A410(dpmul(func_0030A358(levelCounter), 64.0));
        if (gDigitReadoutState.field_508 >= 129) {
            gDigitReadoutState.field_508 = 128;
        }
        if (gDigitReadoutState.field_508 < 0) {
            gDigitReadoutState.field_508 = 0;
        }
        phaseCounter = gDigitReadoutState.field_4FC;
        gDigitReadoutState.field_4F8 =
            func_0030A410(dpmul(func_0030A358(phaseCounter), 64.0));
        if (gDigitReadoutState.field_4F8 >= 129) {
            gDigitReadoutState.field_4F8 = 128;
        }
        if (gDigitReadoutState.field_4F8 < 0) {
            gDigitReadoutState.field_4F8 = 0;
        }
        if (gDigitReadoutState.field_542 == 0) {
            capValue = gDigitDisplayTable[2];
            gDigitReadoutState.field_000 = dptofp(
                func_00309E20(func_0030A358(capValue), dpmul(func_0030A358(levelCounter - 2), 10.0)));
            if (capValue < gDigitReadoutState.field_000) {
                gDigitReadoutState.field_000 = capValue;
            }
            limitValue = gDigitDisplayTable[4];
            gDigitReadoutState.field_020 = dptofp(
                func_00309E20(func_0030A358(limitValue), dpmul(func_0030A358(phaseCounter - 2), 10.0)));
            if (limitValue < gDigitReadoutState.field_020) {
                gDigitReadoutState.field_020 = limitValue;
            }
        } else {
            capValue = gDigitDisplayTable[0];
            gDigitReadoutState.field_000 = dptofp(
                func_00309E20(func_0030A358(capValue), dpmul(func_0030A358(levelCounter - 2), 10.0)));
            if (capValue < gDigitReadoutState.field_000) {
                gDigitReadoutState.field_000 = capValue;
            }
            limitValue = gDigitDisplayTable[4];
            gDigitReadoutState.field_020 = dptofp(
                func_00309E20(func_0030A358(limitValue), dpmul(func_0030A358(phaseCounter - 2), 10.0)));
            if (limitValue < gDigitReadoutState.field_020) {
                gDigitReadoutState.field_020 = limitValue;
            }
            secondCounter = gDigitReadoutState.field_518;
            gDigitReadoutState.field_514 =
                func_0030A410(dpmul(func_0030A358(secondCounter), 64.0));
            if (gDigitReadoutState.field_514 >= 129) {
                gDigitReadoutState.field_514 = 128;
            }
            if (gDigitReadoutState.field_514 < 0) {
                gDigitReadoutState.field_514 = 0;
            }
            capValue = gDigitDisplayTable[2];
            gDigitReadoutState.field_010 = dptofp(
                func_00309E20(func_0030A358(capValue), dpmul(func_0030A358(secondCounter - 2), 10.0)));
            if (capValue < gDigitReadoutState.field_010) {
                gDigitReadoutState.field_010 = capValue;
            }
        }
        njPlaneSetTint(&gDigitReadoutState.planes[planeIndex].plane, 196.0f, 196.0f, 196.0f);
        njPlaneSetLevel(&gDigitReadoutState.planes[planeIndex].plane,
                        gDigitReadoutState.field_4E0[planeIndex]);
        njPlaneSetOffset(&gDigitReadoutState.planes[planeIndex].plane,
                         gDigitReadoutState.pairs[planeIndex][0],
                         gDigitReadoutState.pairs[planeIndex][1]);
    }
}

typedef short s16;

typedef struct Tu373Vec2 {
    f32 x;
    f32 y;
} Tu373Vec2;

typedef struct Tu373Pairs {
    Tu373Vec2 pairA;
    Tu373Vec2 pairB;
} Tu373Pairs;

typedef struct Tu373Cursor {
    s32 x;
    s32 y;
    s32 zero;
    s32 scale;
    s32 link;
    Tu373Pairs pairs;
} Tu373Cursor;

typedef struct Tu373Rect {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} Tu373Rect;

s32 xglFontGetStateMask();
void njPlaneSetTintWord(NjPlane *plane, long long colour);
void xglFontFreeBuffer();
s32 sceneLinkLookupEntry(s32 key);
void fontQueueRectTwoColors(Tu373Rect *rect, s32 colour, s32 unk1, s32 unk2);
void njPlaneDrawNumberCentred(NjPlane *plane, s32 value, s32 unk);
void njPlaneDrawNumberEndingAt(NjPlane *plane, s32 value, s32 unk);
void njPlaneDrawTextRecord(Tu373Cursor *cursor);
void njPlaneDrawGlyph(NjPlane *plane, s32 value, s32 unk);
void fontQueueColorState(s32 value);

/* Draws the numeric readout rows of the gDigitReadoutState state block (enabled by field_538, field_504, field_510 and field_51C), then restores the font state mask. */
void digitReadoutDraw(void) {
    Tu373Cursor textCursor;
    Tu373Pairs textTint;
    Tu373Rect fontRect;
    Tu373PlaneSlot planeA;
    Tu373PlaneSlot planeB;
    Tu373PlaneSlot planeC;
    Tu373PlaneSlot planeD;
    s32 colourIndex;
    s32 stateMask;
    s32 index;

    stateMask = xglFontGetStateMask();
    if (gDigitReadoutState.field_538 != 0) {
        if (gDigitReadoutState.field_510 != 0) {
            textTint.pairB.x = 196.0f;
            textTint.pairB.y = (f32) gDigitReadoutState.field_508;
            textTint.pairA.y = 196.0f;
            textTint.pairA.x = 196.0f;
            njPlaneInit(&planeA.plane);
            if (gDigitReadoutState.field_542 == 0) {
                njPlaneSetOffset(&planeA.plane, (f32) (gDigitDisplayTable[8] + 0x18),
                                 (f32) (gDigitDisplayTable[9] + 2));
            } else {
                njPlaneSetOffset(&planeA.plane, (f32) (gDigitDisplayTable[6] + 0x18),
                                 (f32) (gDigitDisplayTable[7] + 2));
            }
            njPlaneSetTintWord(&planeA.plane, ((long long) gDigitReadoutState.field_508 << 0x18) | 0x7E7EC5);
            xglFontFreeBuffer();
            textCursor.scale = 0x12;
            textCursor.zero = 0;
            textCursor.y = (s32) gDigitReadoutState.field_004;
            textCursor.x = (s32) (gDigitReadoutState.field_000 + 21.0f);
            textCursor.link = sceneLinkLookupEntry(14);
            textTint.pairA.x = 70.0f;
            textTint.pairA.y = 71.0f;
            textTint.pairB.x = 133.0f;
            textCursor.pairs = textTint;
            if (gDigitReadoutState.field_530 >= 2) {
                fontRect.x0 = (s16) (((s32) gDigitReadoutState.field_000 * 0x10) + 0x6FF8);
                fontRect.y0 = (s16) (((s32) gDigitReadoutState.field_004 * 0x10) + 0x71F8);
                fontRect.x1 = (s16) (((s32) (gDigitReadoutState.field_000 + 196.0f) * 0x10) + 0x6FF8);
                fontRect.y1 = (s16) (((s32) (gDigitReadoutState.field_004 + 19.0f) * 0x10) + 0x71F8);
                colourIndex = gDigitReadoutState.field_508;
                if (colourIndex >= 0x61) {
                    colourIndex = 0x60;
                }
                fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
                njPlaneDrawNumberCentred(&planeA.plane, gDigitReadoutState.field_530, 24);
                njPlaneDrawTextRecord(&textCursor);
            }
        }
        if (gDigitReadoutState.field_51C != 0) {
            textTint.pairB.x = 196.0f;
            textTint.pairB.y = (f32) gDigitReadoutState.field_514;
            textTint.pairA.y = 196.0f;
            textTint.pairA.x = 196.0f;
            njPlaneInit(&planeB.plane);
            njPlaneSetOffset(&planeB.plane, (f32) (gDigitDisplayTable[8] + 0x14),
                             (f32) (gDigitDisplayTable[9] + 2));
            njPlaneSetTintWord(&planeB.plane, ((long long) gDigitReadoutState.field_514 << 0x18) | 0xA0C5A0);
            njPlaneInit(&planeD.plane);
            njPlaneSetOffset(&planeD.plane,
                             (f32) (gDigitDisplayTable[8] + (gDigitReadoutState.field_528 * 0x10) + 0x14),
                             (f32) gDigitDisplayTable[9]);
            njPlaneSetTintWord(&planeD.plane, ((long long) gDigitReadoutState.field_514 << 0x18) | 0xA0C5A0);
            njPlaneSetMode(&planeD.plane, 2);
            njPlaneInit(&planeC.plane);
            njPlaneSetOffset(&planeC.plane,
                             (f32) (gDigitDisplayTable[8] + (gDigitReadoutState.field_528 * 0x10) + 0x2C),
                             (f32) (gDigitDisplayTable[9] + 2));
            njPlaneSetTintWord(&planeC.plane, ((long long) gDigitReadoutState.field_514 << 0x18) | 0xA0C5A0);
            xglFontFreeBuffer();
            textCursor.scale = 0x12;
            textCursor.zero = 0;
            textCursor.y = (s32) gDigitReadoutState.field_014;
            textCursor.x = (s32) (gDigitReadoutState.field_010 + 8.0f);
            textCursor.link = sceneLinkLookupEntry(50);
            textTint.pairA.x = 70.0f;
            textTint.pairA.y = 71.0f;
            textTint.pairB.x = 133.0f;
            textCursor.pairs = textTint;
            fontRect.x0 = (s16) (((s32) gDigitReadoutState.field_010 * 0x10) + 0x6FF8);
            fontRect.y0 = (s16) (((s32) gDigitReadoutState.field_014 * 0x10) + 0x71F8);
            fontRect.x1 = (s16) (((s32) (gDigitReadoutState.field_010 + 196.0f) * 0x10) + 0x6FF8);
            fontRect.y1 = (s16) (((s32) (gDigitReadoutState.field_014 + 19.0f) * 0x10) + 0x71F8);
            colourIndex = gDigitReadoutState.field_514;
            if (colourIndex >= 0x61) {
                colourIndex = 0x60;
            }
            fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
            if (gDigitReadoutState.field_52C > 0) {
                njPlaneDrawGlyph(&planeD.plane, 0x8A, 0);
            }
            njPlaneDrawNumberEndingAt(&planeB.plane, gDigitReadoutState.field_524, 24);
            njPlaneDrawNumberEndingAt(&planeC.plane, gDigitReadoutState.field_52C, 24);
            njPlaneDrawTextRecord(&textCursor);
        }
        if (gDigitReadoutState.field_504 != 0) {
            textCursor.y = (s32) gDigitReadoutState.field_024;
            textCursor.x = (s32) (gDigitReadoutState.field_020 + 12.0f);
            textCursor.link = sceneLinkLookupEntry(15);
            textTint.pairA.x = 72.0f;
            textTint.pairA.y = 119.0f;
            textTint.pairB.x = 114.0f;
            textTint.pairB.y = (f32) gDigitReadoutState.field_4F8;
            textCursor.scale = 0x12;
            textCursor.zero = 0;
            textCursor.pairs = textTint;
            fontRect.x0 = (s16) (((s32) gDigitReadoutState.field_020 * 0x10) + 0x6FF8);
            fontRect.y0 = (s16) (((s32) gDigitReadoutState.field_024 * 0x10) + 0x71F8);
            fontRect.x1 = (s16) (((s32) (gDigitReadoutState.field_020 + 196.0f) * 0x10) + 0x6FF8);
            fontRect.y1 = (s16) (((s32) (gDigitReadoutState.field_024 + 19.0f) * 0x10) + 0x71F8);
            colourIndex = gDigitReadoutState.field_4F8;
            if (colourIndex >= 0x61) {
                colourIndex = 0x60;
            }
            fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
            xglFontFreeBuffer();
            njPlaneDrawTextRecord(&textCursor);
            {
                for (index = 0; index < gDigitReadoutState.field_534; index++) {
                    switch (gDigitReadoutState.field_500) {
                    case 1:
                        njPlaneSetTint(&gDigitReadoutState.planes[index].plane, 68.0f, 203.0f, 68.0f);
                        break;
                    case 2:
                        njPlaneSetTint(&gDigitReadoutState.planes[index].plane, 68.0f, 203.0f, 183.0f);
                        break;
                    default:
                        njPlaneSetTint(&gDigitReadoutState.planes[index].plane, 196.0f, 196.0f, 196.0f);
                        break;
                    }
                    njPlaneDrawGlyph(&gDigitReadoutState.planes[index].plane, (s8) gDigitReadoutState.field_53C[index] + 0x2B,
                                     0);
                }
            }
        }
    }
    fontQueueColorState(stateMask);
}

/* .data: table of word pairs read by the asm functions above. */
s32 gDigitDisplayTable[14] = {
    0, 282, 0, 312, 0, 342, 95, 278,
    89, 308, 89, 334, 24, 24
};

/* .bss: the uninitialized data of this file, in address order. */
Tu373State gDigitReadoutState;