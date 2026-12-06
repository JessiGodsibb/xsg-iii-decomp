#include "common.h"
#include "main/tu175.h"

typedef enum StringLimitEnum {
    STRING_LIMIT_MAX = 0x7FFFFFFF
} StringLimitEnum;

struct PlaneRingLayout {
    float ringOriginX;
    float ringOriginY;
    unsigned char unmodeled_0008[0x0010 - 0x0008];
    unsigned char titleRecord[0x0100];
    unsigned char subtitleRecord[0x0100];
    unsigned char ringPlaneRecord[0x00C0];
    unsigned char planeRecords[20][0x00C0];
    unsigned char stringRecords[20][0x0100];
    int ringMode;
    int setupWordC;
    int ringPlaneY[20];
    int ringSpanFirst;
    int ringSpanStart;
    int ringSpanEnd;
    int drawCountBase;
    int fadeStep;
    int fadeLevel;
    int initCountA;
    int initCountB;
    int ringStep;
    int stringCounter;
    int rowCount;
    int ringDelta[20];
    StringLimitEnum stringLimit[20];
    unsigned char unmodeled_26F4[0x5048 - 0x26F4];
    int sequenceFlags;
};

typedef int s32;

extern struct PlaneRingLayout D_00609040;

typedef struct SetupPair {
    int high;
    int low;
} SetupPair;

typedef struct SetupRequest {
    int countA;
    int countB;
    int mode;
    int rowCount;
    int wordC;
    SetupPair pairs[22];
} SetupRequest;

extern s32 gPlaneRingRowCountAtSetup;
extern s32 D_00609030[];
void mcClearSetupStatus(void);

/* Copies a setup request into the plane ring block. It starts the ring when the row count goes from zero to non-zero and stops it the other way round. */
void planeRingSetup(SetupRequest *request) {
    int rowIndex;
    int stringCounterInit;
    int initCountA;
    int pairLow;
    int pairHigh;
    int stringsEndMode;

    D_00609040.rowCount = 0;
    D_00609040.setupWordC = 0;
    stringCounterInit = request->pairs[20].high;
    initCountA = request->countA;
    D_00609040.stringCounter = stringCounterInit;
    D_00609040.initCountA = initCountA;
    D_00609040.initCountB = request->countB;
    D_00609040.rowCount = request->rowCount;
    D_00609040.ringStep = request->pairs[20].low;
    memset(D_00609040.ringDelta, 0, 80);
    memset(D_00609040.stringLimit, 0, 440);
    for (rowIndex = 0; rowIndex < D_00609040.rowCount; rowIndex++) {
        D_00609040.ringDelta[rowIndex] = 0;
        pairLow = request->pairs[rowIndex].low;
        pairHigh = request->pairs[rowIndex].high;
        D_00609040.ringDelta[rowIndex] = pairLow;
        D_00609040.stringLimit[rowIndex] = pairHigh;
    }
    stringsEndMode = request->mode;
    D_00609040.setupWordC = request->wordC;
    D_00609040.ringMode = stringsEndMode;
    if (gPlaneRingRowCountAtSetup == 0 && D_00609040.rowCount > 0) {
        mcClearSetupStatus();
        keyGuideAddEntry(D_00609030[0], D_00609030[1]);
        keyGuideAddEntry(D_00609030[2], D_00609030[3]);
        keyGuideCommit();
    } else if (gPlaneRingRowCountAtSetup > 0 && D_00609040.rowCount == 0) {
        mcClearSetupStatus();
        keyGuideAddEntry(D_00609030[2], D_00609030[3]);
        keyGuideCommit();
    }
    gPlaneRingRowCountAtSetup = D_00609040.rowCount;
}

typedef float f32;

typedef unsigned char u8;

/* The word at gPublishMaskStorage (an unsized table in the original: kept unsized so the code keeps its addressing). */
#define gPublishMask (*(s32 *) gPublishMaskStorage)

extern unsigned char gPublishMaskStorage[];

void publishMaskSet(s32 publishEnabled) {
    if (publishEnabled != 0) {
        gPublishMask = 0xFFFF;
        return;
    }
    gPublishMask = 0;
}

/* Sets or clears sequence flag bit 0x0001 of the plane ring block. */
void planeRingSetFlag0001(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 1;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFFE;
}

/* Sets or clears one sequence flag group of the plane ring block: flagGroup 1, 2, 3 and 5 are the single bits 0x0200, 0x0400, 0x0800 and 0x1000; group 4 is the three bits 0x0E00. */
void planeRingSetFlagGroup(s32 flagGroup, s32 enable) {
    if (flagGroup == 4) {
        if (enable != 0) {
            D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0xE00;
            return;
        }
        D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xF1FF;
        return;
    }
    if (flagGroup == 1) {
        if (enable != 0) {
            D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x200;
            return;
        }
        D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFDFF;
        return;
    }
    if (flagGroup == 2) {
        if (enable != 0) {
            D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x400;
            return;
        }
        D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFBFF;
        return;
    }
    if (flagGroup == 3) {
        if (enable != 0) {
            D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x800;
            return;
        }
        D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xF7FF;
        return;
    }
    if (flagGroup != 5) {
        return;
    }
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x1000;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xEFFF;
}

/* Sets or clears sequence flag bit 0x0002 of the plane ring block. */
void planeRingSetFlag0002(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 2;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFFD;
}

/* Sets or clears sequence flag bit 0x0008 of the plane ring block. */
void planeRingSetFlag0008(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 8;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFF7;
}

s32 effectPoolModeSet(s32 a0);

/* Sets or clears sequence flag bit 0x0010. Setting returns the new flag word; clearing returns the result of effectPoolModeSet. */
s32 planeRingSetFlag0010(s32 enable) {
    s32 sequenceFlagWord;

    if (enable != 0) {
        sequenceFlagWord = D_00609040.sequenceFlags | 0x10;
        D_00609040.sequenceFlags = sequenceFlagWord;
        return sequenceFlagWord;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFEF;
    return effectPoolModeSet(enable);
}

/* Sets or clears sequence flag bit 0x0020 of the plane ring block. */
void planeRingSetFlag0020(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x20;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFDF;
}

/* Sets or clears sequence flag bit 0x0040 of the plane ring block. */
void planeRingSetFlag0040(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x40;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFFBF;
}

/* Sets or clears sequence flag bit 0x0080 of the plane ring block. */
void planeRingSetFlag0080(s32 enable) {
    if (enable != 0) {
        D_00609040.sequenceFlags = D_00609040.sequenceFlags | 0x80;
        return;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFF7F;
}

s32 planeSlotsReset(void);

/* Sets or clears sequence flag bit 0x0100. Setting returns the new flag word; clearing returns the result of planeSlotsReset. */
s32 planeRingSetFlag0100(s32 enable) {
    s32 sequenceFlagWord;

    if (enable != 0) {
        sequenceFlagWord = D_00609040.sequenceFlags | 0x100;
        D_00609040.sequenceFlags = sequenceFlagWord;
        return sequenceFlagWord;
    }
    D_00609040.sequenceFlags = D_00609040.sequenceFlags & 0xFEFF;
    return planeSlotsReset();
}

void slotUsedFlagSet(s32 slotId, s32 used);

void slotMarkUsed(s32 usedSlotId) {
    slotUsedFlagSet(usedSlotId, 1);
}

/* Clears the used flag of the twelve slots. */
void slotUsedFlagsClearAll(void) {
    s32 slotId;

    for (slotId = 0; slotId < 12; slotId++) {
        slotUsedFlagSet(slotId, 0);
    }
}

#define gPublishedCount (*(s32 *) gPublishedCountStorage)

extern unsigned char gPublishedCountStorage[];

void publishedCountSet(s32 newPublishedCount) {
    gPublishedCount = newPublishedCount;
}

static float gPlaneRingLevel;
extern float gPlaneRingPhase;
float xglSin(float angle);
double fptodp(float value);
double func_00309E20(double lhs, double rhs);
float dptofp(double value);

#include "main/njPlane.h"

void njPlaneInit(NjPlane *element);
void njPlaneSetOffset(NjPlane *element, float x, float y);
void njPlaneSetOrigin(NjPlane *element, float scale, float y);
void njPlaneSetLevel(NjPlane *element, float value);
void njPlaneSetMode(NjPlane *element, int count);
void njPlaneSubmitGsRecords(NjPlane *element);

/* One plane of the ring: the NjPlane record at +0x00, then 0x40 bytes this TU does not model (the ring stride is 0xC0). */
typedef struct PlaneRingSlot {
    NjPlane plane;
    unsigned char unmodeled_80[0x40];
} PlaneRingSlot;

void planeRingDraw(void)
{
    PlaneRingSlot planes[8];
    float spanLength;
    int planeIndex;

    gPlaneRingLevel = dptofp(func_00309E20(fptodp(xglSin(gPlaneRingPhase)), 1.5)) * 8.0f;
    spanLength = D_00609040.ringSpanEnd - D_00609040.ringSpanStart;
    if (!(spanLength < 0.0f)) {
        for (planeIndex = 0; planeIndex < 8; planeIndex++) {
            njPlaneInit(&planes[planeIndex].plane);
            njPlaneSetTint(&planes[planeIndex].plane, 89.0f, 232.0f, 209.0f);
            njPlaneSetLevel(&planes[planeIndex].plane, gPlaneRingLevel);
            njPlaneSetMode(&planes[planeIndex].plane, 32);
            njPlaneSetOrigin(&planes[planeIndex].plane, 6.0f, spanLength);
        }
        njPlaneSetOffset(&planes[0].plane, D_00609040.ringOriginX + 17.0f - 2.0f, D_00609040.ringSpanStart);
        njPlaneSetOffset(&planes[1].plane, D_00609040.ringOriginX + 17.0f, D_00609040.ringSpanStart - 2);
        njPlaneSetOffset(&planes[2].plane, D_00609040.ringOriginX + 17.0f + 2.0f, D_00609040.ringSpanStart);
        njPlaneSetOffset(&planes[3].plane, D_00609040.ringOriginX + 17.0f, D_00609040.ringSpanStart + 2);
        njPlaneSetOffset(&planes[4].plane, D_00609040.ringOriginX + 17.0f - 1.0f, D_00609040.ringSpanStart - 1);
        njPlaneSetOffset(&planes[5].plane, D_00609040.ringOriginX + 17.0f + 1.0f, D_00609040.ringSpanStart - 1);
        njPlaneSetOffset(&planes[6].plane, D_00609040.ringOriginX + 17.0f + 1.0f, D_00609040.ringSpanStart + 1);
        njPlaneSetOffset(&planes[7].plane, D_00609040.ringOriginX + 17.0f - 1.0f, D_00609040.ringSpanStart + 1);
        for (planeIndex = 0; planeIndex < 8; planeIndex++) {
            njPlaneSubmitGsRecords(&planes[planeIndex].plane);
        }
    }
}

#include "main/njString.h"

extern s32 D_00407A88[];
void njStringReset(NjString *string);

/* Resets the whole plane ring block, then sets up its title and subtitle strings, the ring plane and the twenty row planes and strings. */
void planeRingInit(void) {
    s32 recordIndex;

    memset(&D_00609040, 0, 9984);
    D_00609040.initCountA = 999;
    D_00609040.initCountB = 999;
    D_00609040.ringOriginX = (f32) D_00407A88[0];
    D_00609040.ringOriginY = (f32) D_00407A88[1];
    njStringReset((NjString *) D_00609040.titleRecord);
    njStringSetColor((NjString *) D_00609040.titleRecord, 186, 247, 236);
    njStringSetZoom((NjString *) D_00609040.titleRecord, 13, 14);
    njStringSetFlags((NjString *) D_00609040.titleRecord, 524);
    njStringReset((NjString *) D_00609040.subtitleRecord);
    njStringSetColor((NjString *) D_00609040.subtitleRecord, 186, 247, 236);
    njStringSetZoom((NjString *) D_00609040.subtitleRecord, 13, 14);
    njStringSetFlags((NjString *) D_00609040.subtitleRecord, 12);
    njPlaneInit((NjPlane *) D_00609040.ringPlaneRecord);
    njPlaneSetMode((NjPlane *) D_00609040.ringPlaneRecord, 34);
    for (recordIndex = 0; recordIndex < 20; recordIndex++) {
        njPlaneInit((NjPlane *) D_00609040.planeRecords[recordIndex]);
        njPlaneSetTint((NjPlane *) D_00609040.planeRecords[recordIndex], 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel((NjPlane *) D_00609040.planeRecords[recordIndex], 128.0f);
        njPlaneSetMode((NjPlane *) D_00609040.planeRecords[recordIndex], 2);
        njStringReset((NjString *) D_00609040.stringRecords[recordIndex]);
        njStringSetColor((NjString *) D_00609040.stringRecords[recordIndex], 186, 247, 236);
        njStringSetZoom((NjString *) D_00609040.stringRecords[recordIndex], 15, 15);
        njStringSetFlags((NjString *) D_00609040.stringRecords[recordIndex], 2060);
    }
    D_00609040.fadeLevel = 0;
}

/* Re-initialises the title, subtitle, ring plane, row planes and row strings without clearing the block, and zeroes the reset words. */
void planeRingResetStrings(void) {
    s32 recordIndex;

    D_00609040.ringOriginX = (f32) D_00407A88[0];
    D_00609040.ringOriginY = (f32) D_00407A88[1];
    njStringReset((NjString *) D_00609040.titleRecord);
    njStringSetColor((NjString *) D_00609040.titleRecord, 186, 247, 236);
    njStringSetZoom((NjString *) D_00609040.titleRecord, 13, 14);
    njStringSetFlags((NjString *) D_00609040.titleRecord, 524);
    njStringReset((NjString *) D_00609040.subtitleRecord);
    njStringSetColor((NjString *) D_00609040.subtitleRecord, 186, 247, 236);
    njStringSetZoom((NjString *) D_00609040.subtitleRecord, 13, 14);
    njStringSetFlags((NjString *) D_00609040.subtitleRecord, 12);
    njPlaneInit((NjPlane *) D_00609040.ringPlaneRecord);
    njPlaneSetMode((NjPlane *) D_00609040.ringPlaneRecord, 34);
    for (recordIndex = 0; recordIndex < 20; recordIndex++) {
        njPlaneInit((NjPlane *) D_00609040.planeRecords[recordIndex]);
        njPlaneSetTint((NjPlane *) D_00609040.planeRecords[recordIndex], 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel((NjPlane *) D_00609040.planeRecords[recordIndex], 128.0f);
        njPlaneSetMode((NjPlane *) D_00609040.planeRecords[recordIndex], 2);
        njStringReset((NjString *) D_00609040.stringRecords[recordIndex]);
        njStringSetColor((NjString *) D_00609040.stringRecords[recordIndex], 186, 247, 236);
        njStringSetZoom((NjString *) D_00609040.stringRecords[recordIndex], 15, 15);
        njStringSetFlags((NjString *) D_00609040.stringRecords[recordIndex], 2060);
    }
    D_00609040.fadeLevel = 0;
    D_00609040.fadeStep = 0;
    D_00609040.ringMode = 0;
}

typedef struct PlaneOrigin {
    float x;
    float y;
} PlaneOrigin;

/* Stores the ring origin (x, y) that the drawing functions offset from. */
void planeRingSetOrigin(PlaneOrigin origin) {
    D_00609040.ringOriginX = origin.x;
    D_00609040.ringOriginY = origin.y;
}

#define gRecordWord (*(s32 *) gRecordWordStorage)

extern unsigned char gRecordWordStorage[];

void recordWordSet(s32 value) {
    gRecordWord = value;
}

#include "shared.h"

void njStringSetTint(NjString *string, u64 rgba);
extern s32 gPlaneRingStringCounterPrev;
extern s32 gPlaneRingRowCountPrev;

/* Recomputes the ring span and the row positions for the current ringMode state (0: span only, 1: rows too), then moves the ring plane, the reset marker and the row-count plane and string. */
void planeRingUpdateSpans(void) {
    s32 originX;
    s32 originY;
    s32 rowIndex;
    s32 ringBaseX;
    f32 ringBaseXFloat;
    s32 colorAlpha;
    s32 columnX[2];
    unsigned char *firstStringRecord;
    unsigned char *rowString;

    originX = (s32) D_00609040.ringOriginX;
    originY = (s32) D_00609040.ringOriginY;
    D_00609040.drawCountBase = 0;
    switch (D_00609040.ringMode) {
    case 0:
        D_00609040.ringSpanStart = originY + 198 - 166 * D_00609040.initCountA / D_00609040.initCountB;
        return;
    case 1:
        rowIndex = 0;
        D_00609040.ringSpanStart = originY + 198 - 166 * D_00609040.initCountA / D_00609040.initCountB;
        if (D_00609040.rowCount > 0) {
            columnX[0] = originX + 37;
            columnX[1] = originX + 57;

            firstStringRecord = D_00609040.stringRecords[0];
            do {
                rowString = firstStringRecord + rowIndex * 256;
                D_00609040.drawCountBase += D_00609040.ringDelta[rowIndex];
                D_00609040.ringPlaneY[rowIndex] =
                    D_00609040.ringSpanStart + 166 * D_00609040.drawCountBase / D_00609040.initCountB;
                njPlaneSetLevel((NjPlane *) D_00609040.planeRecords[rowIndex], 128.0f);
                njStringSetTint((NjString *) rowString, 0x80AC5B5A);
                njPlaneSetOffset((NjPlane *) D_00609040.planeRecords[rowIndex], (f32) columnX[0],
                                 (f32) (D_00609040.ringPlaneY[rowIndex] - 10));
                njStringSetPosition((NjString *) rowString, (f32) columnX[1],
                                    (f32) (D_00609040.ringPlaneY[rowIndex] - 10));
                njStringSetCounter((NjString *) rowString, D_00609040.stringLimit[rowIndex]);
                rowIndex++;
            } while (rowIndex < D_00609040.rowCount);
        }
        break;
    default:
        return;
    }
    {
        s32 oldDrawCount;

        D_00609040.ringSpanFirst = originY + 198 - 166 * D_00609040.initCountA / D_00609040.initCountB;
        oldDrawCount = D_00609040.drawCountBase;
        D_00609040.ringSpanStart =
            originY + 198 - 166 * (D_00609040.initCountA - oldDrawCount) / D_00609040.initCountB;
        D_00609040.drawCountBase += D_00609040.ringStep;
        D_00609040.ringSpanEnd =
            D_00609040.ringSpanFirst + 166 * D_00609040.drawCountBase / D_00609040.initCountB;
    }
    if (D_00609040.ringStep != 0) {
        ringBaseX = originX + 37;
        D_00609040.fadeStep = D_00609040.fadeStep + 1;
        if (D_00609040.fadeStep >= 31) {
            D_00609040.fadeStep = 30;
        }
        if ((gPlaneRingStringCounterPrev == 0 && D_00609040.stringCounter != 0) || gPlaneRingRowCountPrev != D_00609040.rowCount) {
            D_00609040.fadeStep = 0;
        }
        ringBaseXFloat = (f32) ringBaseX;
        njPlaneSetOffset((NjPlane *) D_00609040.ringPlaneRecord, ringBaseXFloat, (f32) (D_00609040.ringSpanEnd - 10));
        colorAlpha = 192 - 32 * D_00609040.fadeStep;
        if (colorAlpha > 128) {
            colorAlpha = 128;
        }
        njPlaneSetLevel((NjPlane *) D_00609040.ringPlaneRecord, (f32) colorAlpha);
        if (D_00609040.fadeStep < 4) {
            ringBaseX += 5 * (4 - D_00609040.fadeStep);
        }
        njPlaneSetLevel((NjPlane *) D_00609040.planeRecords[D_00609040.rowCount],
                        (f32) (32 * D_00609040.fadeStep));
        colorAlpha = D_00609040.fadeStep << 4;
        if (colorAlpha > 128) {
            colorAlpha = 128;
        }
        njStringSetTint((NjString *) D_00609040.stringRecords[D_00609040.rowCount],
                      ((u64) colorAlpha << 24) | 0x00808080);
        njPlaneSetOffset((NjPlane *) D_00609040.planeRecords[D_00609040.rowCount], ringBaseXFloat,
                         (f32) (D_00609040.ringSpanEnd - 10));
        njStringSetPosition((NjString *) D_00609040.stringRecords[D_00609040.rowCount], (f32) (ringBaseX + 20),
                            (f32) (D_00609040.ringSpanEnd - 10));
        njStringSetCounter((NjString *) D_00609040.stringRecords[D_00609040.rowCount],
                           D_00609040.stringCounter);
    }
    gPlaneRingStringCounterPrev = D_00609040.stringCounter;
    gPlaneRingRowCountPrev = D_00609040.rowCount;
}

#include "gs.h"

s32 xglFontGetColorIndex(void);
s32 xglFontGetStateMask(void);
void planeRingSubmitFrame(void);
void planeRingSubmitSpanSprite(void);
void planeRingSubmitRows(void);
void xglFontSetColorIndex(s32 index);
void fontQueueColorState(s32 state);
void *sceneLinkLookupEntry(s32 index);
void xglFontDrawStringScaled(s32 x, s32 y, void *entry, s32 scale);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 digits);
s32 xglFontDrawUnsignedNumber(s32 baseX, s32 baseY, s32 number, s32 scale);
void xglFontQueueCursorSprite(s32 x, s32 y, s32 size);
void njPlaneDrawGlyph(NjPlane *plane, s32 glyph, s32 mode);

/* Draws the two bracket planes of the cursor, the counter digits (initCountA - drawCountBase and initCountB) and the cursor sprite. */
void planeRingDrawCursor(void) {
    PlaneRingSlot cursorPlanes[2];
    unsigned short cursorPosition[2];
    s32 rawTextY;
    s32 colorIndex;
    s32 stateMask;
    s32 originX;
    s32 originY;
    f32 planeX;
    void *titleEntry;

    colorIndex = xglFontGetColorIndex();
    stateMask = xglFontGetStateMask();
    originX = (s32) D_00609040.ringOriginX;
    originY = (s32) D_00609040.ringOriginY;
    planeRingSubmitFrame();
    switch (D_00609040.ringMode) {
    case 0:
        planeRingSubmitSpanSprite();
        break;
    case 1:
        planeRingSubmitRows();
        planeRingDraw();
        break;
    }
    njPlaneInit(&cursorPlanes[0].plane);
    njPlaneSetMode(&cursorPlanes[0].plane, 2);
    planeX = (f32) (originX + 15);
    njPlaneSetOffset(&cursorPlanes[0].plane, planeX, (f32) (originY + 18));
    njPlaneSetLevel(&cursorPlanes[0].plane, (f32) D_00609040.fadeLevel);
    njPlaneDrawGlyph(&cursorPlanes[0].plane, 40, 0);
    njPlaneInit(&cursorPlanes[1].plane);
    njPlaneSetMode(&cursorPlanes[1].plane, 2);
    njPlaneSetOffset(&cursorPlanes[1].plane, planeX, (f32) (originY + 205));
    njPlaneSetLevel(&cursorPlanes[1].plane, (f32) D_00609040.fadeLevel);
    njPlaneDrawGlyph(&cursorPlanes[1].plane, 41, 0);
    rawTextY = ((2043 + originY) << 4) - 8;
    fontQueueColorState(GS_SET_RGBAQ(0x2D, 0x2E, 0x56, D_00609040.fadeLevel, 0));
    titleEntry = sceneLinkLookupEntry(3);
    xglFontDrawStringScaled((((1805 + originX) << 4) - 8) & 0xFFF8, (((2047 + originY) << 4) - 8) & 0xFFF8,
                            titleEntry, 13);
    originY = (unsigned short) rawTextY;
    fontQueueColorState(GS_SET_RGBAQ(0xC4, 0xC4, 0xC4, D_00609040.fadeLevel, 0));
    xglFontDrawDigits((((1855 + originX) << 4) - 8) & 0xFFF8, originY,
                      D_00609040.initCountA - D_00609040.drawCountBase, 16);
    xglFontDrawUnsignedNumber((((1870 + originX) << 4) - 8) & 0xFFF8, originY, D_00609040.initCountB, 16);
    cursorPosition[0] = (unsigned short) (((1857 + originX) << 4) - 8);
    cursorPosition[1] = rawTextY;
    xglFontQueueCursorSprite(cursorPosition[0], originY, 16);
    fontQueueColorState(stateMask);
    xglFontSetColorIndex(colorIndex);
}

#include "main/xgl_direct_queue.h"

extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern int xglDirectQueueCount;
void nmlPacketGsInit(void);
void xglDirectQueueSubmitRef(void);

/* One A+D register write of the direct queue as this TU lays it out (the shared entry is a union, which is alias set 0). */
typedef struct GsQueueRecord {
    u64 registerValue;
    u64 registerAddress;
} GsQueueRecord;

/* Builds the ring frame as a GS packet list (one PRIM/RGBAQ/XYZ group per shape, with the XYZ3 and XYZ2 address registers) in the direct queue and submits it. */
void planeRingSubmitFrame(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int alpha;
    int gsXyz3Address = 0x0D;

    originX = (int) D_00609040.ringOriginX;
    originY = (int) D_00609040.ringOriginY;
    nmlPacketGsInit();
    queueWriteStart = record = (GsQueueRecord *) (xglDirectQueueBuffer + QUEUE_COUNT);
    record->registerValue = 5;
    record->registerAddress = 8;
    record++;
    record->registerValue = GS_SET_SCISSOR(0, 0x1FF, 0, 0x1BF);
    record->registerAddress = 64;
    record++;
    record->registerValue = 0x30003;
    record->registerAddress = 71;
    record++;
    originY = originY * 16;
    record->registerValue = 1;
    record->registerAddress = 70;
    record++;
    record->registerValue = 0x8000000044ULL;
    record->registerAddress = 66;
    record++;
    originX = originX * 16;
    alpha = D_00609040.fadeLevel;
    if (alpha >= 78) {
        alpha = 77;
    }
    record->registerValue = 76;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(14, 38, 34, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7200, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7310, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7F40, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x8050, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    alpha = D_00609040.fadeLevel;
    if (alpha >= 116) {
        alpha = 115;
    }
    record->registerValue = 74;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7200, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x8050, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7310, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7F40, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x81B0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x80E0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7710, originY + 0x80E0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    alpha = D_00609040.fadeLevel;
    if (alpha >= 129) {
        alpha = 128;
    }
    record->registerValue = 78;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(0, 0, 0, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7100, originY + 0x73D0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7180, originY + 0x7E80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = 78;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(72, 72, 72, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerAddress = gsXyz3Address;
    record->registerValue = GS_SET_XYZ(originX + 0x7110, originY + 0x7400, 0xFFFF00);
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7170, originY + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    xglDirectQueueCount = QUEUE_COUNT + (((unsigned int) record - (unsigned int) queueWriteStart) >> 4);
    xglDirectQueueSubmitRef();
}

/* Builds the short ring-span sprite packet (PRIM, RGBAQ, two XYZ) into the direct queue and submits it. */
void planeRingSubmitSpanSprite(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int alpha;
    int spanStart;

    originX = (int) D_00609040.ringOriginX;
    originY = (int) D_00609040.ringOriginY;
    alpha = D_00609040.fadeLevel;
    if (alpha > 128) {
        alpha = 128;
    }
    nmlPacketGsInit();
    spanStart = D_00609040.ringSpanStart;
    queueWriteStart = record = (GsQueueRecord *) (xglDirectQueueBuffer + xglDirectQueueCount);
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7110, spanStart * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, originY * 16 + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    QUEUE_COUNT = xglDirectQueueCount + (((unsigned int) record - (unsigned int) queueWriteStart) >> 4);
    xglDirectQueueSubmitRef();
}

void njStringDraw(NjString *string);

/* The next free record of the direct queue. */
static inline GsQueueRecord *queueBegin(void) {
    return (GsQueueRecord *) xglDirectQueueBuffer + QUEUE_COUNT;
}

/* Adds the records between queueWriteStart and record to the direct queue count. */
static inline void queueCommit(GsQueueRecord *record, GsQueueRecord *queueWriteStart) {
    QUEUE_COUNT += ((unsigned int) record - (unsigned int) queueWriteStart) >> 4;
}

/* Builds the ring's span and per-row plane packets into the direct queue, submits them, then draws the row glyphs and strings and the ring glyph. */
void planeRingSubmitRows(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int index;
    int spanEnd;
    int levelY;
    struct PlaneRingLayout *ringBlockPlus8;

    originX = (int) D_00609040.ringOriginX;
    originY = (int) D_00609040.ringOriginY;
    nmlPacketGsInit();
    spanEnd = D_00609040.ringSpanEnd;
    queueWriteStart = record = queueBegin();
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(59, 124, 113, 128, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue =
        GS_SET_XYZ(originX * 16 + 0x7110, D_00609040.ringSpanFirst * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, spanEnd * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    if (D_00609040.stringCounter != 0) {
        D_00609040.stringLimit[D_00609040.rowCount] = D_00609040.stringCounter;
    }
    /* Stores spanEnd at byte 9688 + rowCount * 4 of the block; this TU's struct does not name that word. */
    ringBlockPlus8 = (struct PlaneRingLayout *) ((char *) &D_00609040 + 8);
    *(int *) ((char *) ringBlockPlus8 + 9680 + D_00609040.rowCount * 4) = spanEnd;
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7110, D_00609040.ringSpanEnd * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, originY * 16 + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    for (index = 0; index < D_00609040.rowCount; index++) {
        record->registerValue = GS_SET_PRIM(1, 1, 0, 0, 1, 0, 0, 0, 0);
        record->registerAddress = GS_PRIM;
        record++;
        record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
        record->registerAddress = GS_RGBAQ;
        record++;
        levelY = D_00609040.ringPlaneY[index] * 16 + 0x7200;
        record->registerValue = GS_SET_XYZ(originX * 16 + 0x70D0, levelY, 0xFFFF00);
        record->registerAddress = 0x0D;
        record++;
        record->registerValue = GS_SET_XYZ(originX * 16 + 0x7230, levelY, 0xFFFF00);
        record->registerAddress = GS_XYZ2;
        record++;
    }
    if (D_00609040.ringStep != 0) {
        record->registerValue = GS_SET_PRIM(1, 1, 0, 0, 1, 0, 0, 0, 0);
        record->registerAddress = GS_PRIM;
        record++;
        record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
        record->registerAddress = GS_RGBAQ;
        record++;
        record->registerValue =
            GS_SET_XYZ(originX * 16 + 0x70D0, D_00609040.ringSpanEnd * 16 + 0x7200, 0xFFFF00);
        record->registerAddress = 0x0D;
        record++;
        record->registerValue =
            GS_SET_XYZ(originX * 16 + 0x7230, D_00609040.ringSpanEnd * 16 + 0x7200, 0xFFFF00);
        record->registerAddress = GS_XYZ2;
        record++;
    }
    queueCommit(record, queueWriteStart);
    xglDirectQueueSubmitRef();
    for (index = 0; index < D_00609040.rowCount; index++) {
        njPlaneDrawGlyph((NjPlane *) D_00609040.planeRecords[index], 123, 0);
        njStringDraw((NjString *) D_00609040.stringRecords[index]);
    }
    if (D_00609040.ringStep != 0) {
        njPlaneDrawGlyph((NjPlane *) D_00609040.planeRecords[D_00609040.rowCount], 126, 0);
        njStringDraw((NjString *) D_00609040.stringRecords[D_00609040.rowCount]);
        if (D_00609040.fadeStep < 4) {
            njPlaneDrawGlyph((NjPlane *) D_00609040.ringPlaneRecord, 126, 0);
        }
    }
}

/* .sdata: the three words the asm functions read and write through their symbols. */
s32 gPlaneRingRowCountAtSetup = 0;

s32 gPlaneRingStringCounterPrev = 0;

s32 gPlaneRingRowCountPrev = 0;

/* .bss: the buffers of the asm functions (guessed type: the code reads them only through the asm). */
unsigned char D_00609250[192];
unsigned char D_00609310[9068];
unsigned char gRecordWordStorage[10756];

/* .sbss, autobss: the uninitialized data of this file, in address order. */
float gPlaneRingPhase;
