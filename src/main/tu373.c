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

/* The state block at D_005EA640 (0x550 bytes). Fields named by offset: their roles are not proven yet. */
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


extern Tu373State D_005EA640;
extern s32 gDigitDisplayTable[14];

/* Resets the state block at D_005EA640: stores the flag, loads the table words gDigitDisplayTable into the
 * offset fields and initialises the six planes of the block. */
void digitDisplayInit(s8 altLayout) {
    s32 planeIndex;

    D_005EA640.field_542 = altLayout;
    if (altLayout == 0) {
        D_005EA640.field_000 = gDigitDisplayTable[2];
        D_005EA640.field_004 = gDigitDisplayTable[3];
    } else {
        f32 leadValue;
        leadValue = gDigitDisplayTable[0];
        D_005EA640.field_004 = gDigitDisplayTable[1];
        D_005EA640.field_010 = gDigitDisplayTable[2];
        D_005EA640.field_014 = gDigitDisplayTable[3];
        D_005EA640.field_000 = leadValue;
    }
    D_005EA640.field_020 = gDigitDisplayTable[4];
    D_005EA640.field_024 = gDigitDisplayTable[5];
    for (planeIndex = 0; planeIndex < 6; planeIndex++) {
        njPlaneInit(&D_005EA640.planes[planeIndex].plane);
        njPlaneSetMode(&D_005EA640.planes[planeIndex].plane, 2);
        D_005EA640.pairs[planeIndex][0] = (gDigitDisplayTable[10] + planeIndex * 20);
        D_005EA640.pairs[planeIndex][1] = (gDigitDisplayTable[11] + 4);
    }
    D_005EA640.field_520 = 0;
    D_005EA640.field_530 = 0;
    memset(D_005EA640.field_53C, 0, 6);
    D_005EA640.field_500 = 0;
    D_005EA640.field_538 = 0;
    D_005EA640.field_534 = 0;
    D_005EA640.field_4FC = 0;
    D_005EA640.field_4F8 = 0;
    D_005EA640.field_50C = 0;
    D_005EA640.field_508 = 0;
    D_005EA640.field_518 = 0;
    D_005EA640.field_514 = 0;
    D_005EA640.field_504 = 0;
    /* kept: do-while(0) block (a reset macro) holds the 510/51C stores last */
    do {
        D_005EA640.field_510 = 0;
        D_005EA640.field_51C = 0;
    } while (0);
}


/* Sets the phase flag at 0x504 and clears the two counters at 0x4F8 and 0x4FC. */
void digitDisplayStartPhase(void) {
    D_005EA640.field_504 = 1;
    D_005EA640.field_4FC = 0;
    D_005EA640.field_4F8 = 0;
}


/* Stores the two values, then counts the decimal digits of the first one into field 0x528 (at most 6). */
void digitDisplayCountDigits(s32 number, s32 secondNumber) {
    s32 digitIndex;
    s32 remaining;

    D_005EA640.field_524 = number;
    D_005EA640.field_52C = secondNumber;
    if (number < 0 || secondNumber < 0) {
        D_005EA640.field_51C = 0;
        return;
    }
    if (D_005EA640.field_51C == 0) {
        D_005EA640.field_514 = 0;
        D_005EA640.field_51C = 1;
        D_005EA640.field_518 = 0;
    }
    D_005EA640.field_528 = 0;
    remaining = D_005EA640.field_524;
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        remaining /= 10;
        D_005EA640.field_528++;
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

    D_005EA640.field_538 = 1;
    D_005EA640.field_530 = layoutKind;
    D_005EA640.field_520 = 0;
    D_005EA640.field_534 = 0;
    remaining = number;
    radix = 10;
    for (digitIndex = 5; digitIndex >= 0; digitIndex--) {
        D_005EA640.field_53C[digitIndex] = remaining % radix;
        remaining = remaining / radix;
    }
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        if (D_005EA640.field_53C[digitIndex] > 0) {
            D_005EA640.field_534 = digitIndex;
            break;
        }
    }
    if (number == 0) {
        D_005EA640.field_534 = 5;
    } else {
        for (digitIndex = 0; digitIndex < 6 - D_005EA640.field_534; digitIndex++) {
            D_005EA640.field_53C[digitIndex] =
                D_005EA640
                    .field_53C[D_005EA640.field_534 + digitIndex];
        }
    }
    D_005EA640.field_534 = 6 - D_005EA640.field_534;
    if (D_005EA640.field_504 == 0 && altLayout == 0) {
        D_005EA640.field_4F8 = 0;
        D_005EA640.field_4FC = 0;
        D_005EA640.field_504 = 1;
    }
    D_005EA640.field_500 = storedWord;
    D_005EA640.field_510 = 0;
    if (D_005EA640.field_530 >= 2) {
        D_005EA640.field_510 = 1;
    }
    if (altLayout == 0) {
        D_005EA640.field_510 = 0;
    }
    if (D_005EA640.field_510 == 0) {
        D_005EA640.field_508 = 0;
        D_005EA640.field_50C = 0;
        D_005EA640.field_510 = 0;
    }
}

void stateTailReset(void)
{
    D_005EA640.field_538 = 0;
    memset(D_005EA640.field_53C, 0, 6);
    D_005EA640.field_520 = 0;
    D_005EA640.field_51C = 0;
}

void njPlaneSetOrigin(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetLevel(NjPlane *plane, f32 level);
double func_0030A358(s32 value);
double func_00309EE0(double lhs, double rhs);
double func_00309E20(double lhs, double rhs);
float func_0030A4E0(double value);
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

    if (D_005EA640.field_538 != 0) {
        D_005EA640.field_520 = D_005EA640.field_520 + 1;
        if (D_005EA640.field_504 != 0) {
            D_005EA640.field_4FC =
                D_005EA640.field_4FC + 1;
        }
        if (D_005EA640.field_510 != 0) {
            D_005EA640.field_50C =
                D_005EA640.field_50C + 1;
        }
        if (D_005EA640.field_51C != 0) {
            D_005EA640.field_518 =
                D_005EA640.field_518 + 1;
        }
    }
    if (D_005EA640.field_520 >= 101) {
        D_005EA640.field_520 = 100;
    }
    if (D_005EA640.field_4FC >= 101) {
        D_005EA640.field_4FC = 100;
    }
    if (D_005EA640.field_50C >= 101) {
        D_005EA640.field_50C = 100;
    }
    if (D_005EA640.field_518 >= 101) {
        D_005EA640.field_518 = 100;
    }
    for (planeIndex = 0, planeStride = 0; planeIndex < 6; planeIndex++, planeStride += 20) {
        njPlaneSetMode(&D_005EA640.planes[planeIndex].plane, 0);
        age = D_005EA640.field_520 - planeIndex;
        D_005EA640.field_4E0[planeIndex] =
            func_0030A4E0(func_00309EE0(func_0030A358(age - 2), 128.0));
        if (128.0f < D_005EA640.field_4E0[planeIndex]) {
            D_005EA640.field_4E0[planeIndex] = 128.0f;
        }
        if (D_005EA640.field_4E0[planeIndex] < 0.0f) {
            D_005EA640.field_4E0[planeIndex] = 0.0f;
        }
        width = 48 - 12 * age;
        if (width < 0) {
            width = 0;
        }
        halfWidth = width >> 1;
        D_005EA640.pairs[planeIndex][0] = (gDigitDisplayTable[10] + planeStride - halfWidth);
        D_005EA640.pairs[planeIndex][1] = (gDigitDisplayTable[11] - halfWidth + 2);
        width += 36;
        njPlaneSetOrigin(&D_005EA640.planes[planeIndex].plane, width, width);
        levelCounter = D_005EA640.field_50C;
        D_005EA640.field_508 =
            func_0030A410(func_00309EE0(func_0030A358(levelCounter), 64.0));
        if (D_005EA640.field_508 >= 129) {
            D_005EA640.field_508 = 128;
        }
        if (D_005EA640.field_508 < 0) {
            D_005EA640.field_508 = 0;
        }
        phaseCounter = D_005EA640.field_4FC;
        D_005EA640.field_4F8 =
            func_0030A410(func_00309EE0(func_0030A358(phaseCounter), 64.0));
        if (D_005EA640.field_4F8 >= 129) {
            D_005EA640.field_4F8 = 128;
        }
        if (D_005EA640.field_4F8 < 0) {
            D_005EA640.field_4F8 = 0;
        }
        if (D_005EA640.field_542 == 0) {
            capValue = gDigitDisplayTable[2];
            D_005EA640.field_000 = func_0030A4E0(
                func_00309E20(func_0030A358(capValue), func_00309EE0(func_0030A358(levelCounter - 2), 10.0)));
            if (capValue < D_005EA640.field_000) {
                D_005EA640.field_000 = capValue;
            }
            limitValue = gDigitDisplayTable[4];
            D_005EA640.field_020 = func_0030A4E0(
                func_00309E20(func_0030A358(limitValue), func_00309EE0(func_0030A358(phaseCounter - 2), 10.0)));
            if (limitValue < D_005EA640.field_020) {
                D_005EA640.field_020 = limitValue;
            }
        } else {
            capValue = gDigitDisplayTable[0];
            D_005EA640.field_000 = func_0030A4E0(
                func_00309E20(func_0030A358(capValue), func_00309EE0(func_0030A358(levelCounter - 2), 10.0)));
            if (capValue < D_005EA640.field_000) {
                D_005EA640.field_000 = capValue;
            }
            limitValue = gDigitDisplayTable[4];
            D_005EA640.field_020 = func_0030A4E0(
                func_00309E20(func_0030A358(limitValue), func_00309EE0(func_0030A358(phaseCounter - 2), 10.0)));
            if (limitValue < D_005EA640.field_020) {
                D_005EA640.field_020 = limitValue;
            }
            secondCounter = D_005EA640.field_518;
            D_005EA640.field_514 =
                func_0030A410(func_00309EE0(func_0030A358(secondCounter), 64.0));
            if (D_005EA640.field_514 >= 129) {
                D_005EA640.field_514 = 128;
            }
            if (D_005EA640.field_514 < 0) {
                D_005EA640.field_514 = 0;
            }
            capValue = gDigitDisplayTable[2];
            D_005EA640.field_010 = func_0030A4E0(
                func_00309E20(func_0030A358(capValue), func_00309EE0(func_0030A358(secondCounter - 2), 10.0)));
            if (capValue < D_005EA640.field_010) {
                D_005EA640.field_010 = capValue;
            }
        }
        njPlaneSetTint(&D_005EA640.planes[planeIndex].plane, 196.0f, 196.0f, 196.0f);
        njPlaneSetLevel(&D_005EA640.planes[planeIndex].plane,
                        D_005EA640.field_4E0[planeIndex]);
        njPlaneSetOffset(&D_005EA640.planes[planeIndex].plane,
                         D_005EA640.pairs[planeIndex][0],
                         D_005EA640.pairs[planeIndex][1]);
    }
}

INCLUDE_ASM("asm/main/nonmatchings/tu373", func_002C2630);

/* .data: table of word pairs read by the asm functions above. */
s32 gDigitDisplayTable[14] = {
    0, 282, 0, 312, 0, 342, 95, 278,
    89, 308, 89, 334, 24, 24
};

/* .bss: the uninitialized data of this file, in address order. */
Tu373State D_005EA640;
