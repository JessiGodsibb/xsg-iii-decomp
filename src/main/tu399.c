#include "common.h"

typedef int s32;

extern s32 gTimingTable[];

s32 timingTableGet(s32 timingIndex) {
    return gTimingTable[timingIndex];
}

struct TimingState;
extern struct TimingState *gTimingStateHandle[];

void timingStateSetHandle(struct TimingState *timingState) {
    gTimingStateHandle[0] = timingState;
}

/* The timing state that gTimingStateHandle points to; the fields are the last sampled total, the total before it and their difference. */
typedef struct TimingFrame {
    s32 rowCount;
    s32 value;
    unsigned char unmodeled_08[4];
    s32 planeWord;
    s32 rowBase;
    s32 selectedRow;
    s32 savedWord1;
    s32 firstRow;
    s32 unmodeled_20;
} TimingFrame;

typedef struct TimingVoice {
    short unmodeled_00;
    short value;
} TimingVoice;

typedef struct TimingState {
    s32 unmodeled_0000[2];
    TimingFrame frames[30];
    unsigned char unmodeled_0440[0xC];
    s32 sampledTotal;
    s32 endRow;
    unsigned char unmodeled_0454[4];
    s32 previousSampledTotal;
    s32 lastSampledTotal;
    s32 sampledDelta;
    s32 selectedRow;
    s32 savedWord1;
    s32 firstRow;
    unsigned char unmodeled_0470[0x24];
    s32 planeWordA;
    s32 planeWordB;
    unsigned char unmodeled_049C[4];
    s32 totalTable[30];
    TimingVoice voices[1024];
    s32 voiceIndex[1024];
} TimingState;

typedef struct VoiceRecord {
    s32 unmodeled_00;
    s32 flagIndex;
    unsigned char unmodeled_08[0xC];
    s32 count;
    unsigned char unmodeled_18[0xC];
    unsigned char *labels[3];
    unsigned char unmodeled_30[0x98];
} VoiceRecord;

typedef struct DecodeCounter {
    s32 voiceStartPending;
    s32 decodedCount;
    s32 decodedLastIndex;
    s32 decodeStartIndex;
    s32 decodeEndIndex;
    s32 decodeLastIndex;
    s32 decodedCountSaved;
    s32 maskPairIndex;
    s32 stepSource;
    signed char wrapMode;
} DecodeCounter;

typedef struct TimingRow {
    s32 active;
    unsigned char unmodeled_04[32];
} TimingRow;

typedef struct TimingRows {
    unsigned char unmodeled_00[0x30];
    TimingRow rows[64];
} TimingRows;

s32 decodeCounterGetStart(DecodeCounter *decodeCounter);
void decodeCounterSetLastIndex(DecodeCounter *decodeCounter, s32 newDecodeCount);
extern struct TimingBlock gTimingBlock;
extern DecodeCounter gDecodeCounters[2];
#define D_00608FE0 (gDecodeCounters[0])
#define D_00609008 (gDecodeCounters[1])

#define D_00607CC0 ((unsigned char *) &gTimingBlock + 0xBC0)

#define D_00608CC0 ((unsigned char *) &gTimingBlock + 0x1BC0)
extern unsigned char D_00402858[];
void decodeCounterSetStart(DecodeCounter *decodeCounter, s32 value);
void decodeCounterSetEnd(DecodeCounter *decodeCounter, s32 value);
void decodeCounterSetDecodedLastIndex(DecodeCounter *decodeCounter, s32 newDecodedCount);
void decodeCounterSet(DecodeCounter *decodeCounter, s32 newDecodeStart, s32 newDecodeEnd, s32 newDecodeCount);
s32 seVoiceThresholdsLoad(void *record, s32 bank, s32 sound);
void njStringSetCounter(void *string, s32 value);
void njStringSetText(unsigned char *string, unsigned char *text);
s32 seGetChannelHandle(s32 channel);
void planeHostInit(unsigned char *plane);
void planeHostSetChannelHandle(unsigned char *plane, s32 channel);
void planeHostSetWordFC(unsigned char *plane, s32 value);
void planeHostSetLevel(unsigned char *plane, float level);
void planeHostSetOffset(unsigned char *plane, float x, float y);
void planeHostSetWordE4(unsigned char *plane, s32 value);
void planeHostSetWordE0(unsigned char *plane, s32 value);
void seVoiceHeaderSetPosition(unsigned char *plane, float x, float y);
void njStringReset(unsigned char *text);
void njStringResetWindow(unsigned char *text);
void njStringSetPosition(unsigned char *text, float x, float y);
void njStringSetFlags(unsigned char *text, s32 flags);
void njStringSetZoom(unsigned char *text, s32 x, s32 y);
void njStringSetPositionB(unsigned char *text, float x, float y);
void njStringSetZoomB(unsigned char *text, s32 x, s32 y);
void njStringSetFlagsB(unsigned char *text, s32 flags);
void njStringSetColorB(unsigned char *text, s32 r, s32 g, s32 b);
void njStringSetVisibleLineSpan(unsigned char *text, s32 span);
void njStringSetWordFC(unsigned char *text, s32 value);
void decodeCounterClear(DecodeCounter *decodeCounter);
void decodeCounterSetFlagA(DecodeCounter *decodeCounter, s32 value);
void decodeCounterSetFlagB(DecodeCounter *decodeCounter, s32 value);
void decodeCounterSetFlagC(DecodeCounter *decodeCounter, s32 value);
void sineWavesReset(void);
void sineWavesSetPhase(s32 phase);
extern float gTimingLayoutPositions[];

/* Sets up the timing panels: the 15-row list plane with its strings, the detail plane with its text and decode counter 0 (window clamped to 10 rows), and the summary plane. */
void timingPanelsInit(void) {
    unsigned char *listPlane;
    unsigned char *detailPlane;
    unsigned char *listText;
    unsigned char *detailText;
    unsigned char *planeC;
    s32 i;
    s32 channel;
    s32 decodeCount;
    TimingState **timingHandleSlot;

    listPlane = D_00607CC0;
    listText = listPlane + 256;
    planeHostInit(listPlane);
    channel = seGetChannelHandle(1);
    planeHostSetChannelHandle(listPlane, channel);
    planeHostSetWordFC(listPlane, 15);
    planeHostSetLevel(listPlane, 290.0f);
    planeHostSetOffset(listPlane, gTimingLayoutPositions[0], gTimingLayoutPositions[1]);
    planeHostSetWordE4(listPlane, 16);
    planeHostSetWordE0(listPlane, 22);
    seVoiceHeaderSetPosition(listPlane, 14.0f, 4.0f);
    for (i = 0; i < 15; i++) {
        njStringReset(listText);
        njStringSetPosition(listText, gTimingLayoutPositions[2 * i + 2], gTimingLayoutPositions[2 * i + 3]);
        njStringSetFlags(listText, 12);
        njStringSetZoom(listText, 15, 15);
        listText += 256;
    }

    detailPlane = D_00608CC0;
    detailText = detailPlane + 256;
    planeC = detailPlane + 528;
    planeHostInit(detailPlane);
    channel = seGetChannelHandle(0);
    planeHostSetChannelHandle(detailPlane, channel);
    planeHostSetWordFC(detailPlane, 7);
    planeHostSetLevel(detailPlane, 172.0f);
    planeHostSetOffset(detailPlane, gTimingLayoutPositions[32], gTimingLayoutPositions[33]);
    planeHostSetWordE4(detailPlane, 16);
    planeHostSetWordE0(detailPlane, 22);
    seVoiceHeaderSetPosition(detailPlane, 9.0f, 4.0f);
    njStringResetWindow(detailText);
    njStringSetPositionB(detailText, gTimingLayoutPositions[34], gTimingLayoutPositions[35]);
    njStringSetZoomB(detailText, 13, 13);
    njStringSetFlagsB(detailText, 100);
    njStringSetColorB(detailText, 196, 196, 196);
    njStringSetVisibleLineSpan(detailText, 7);
    njStringSetWordFC(detailText, 170);
    planeHostInit(planeC);
    planeHostSetWordFC(planeC, 2);
    planeHostSetLevel(planeC, 172.0f);
    planeHostSetOffset(planeC, gTimingLayoutPositions[38], gTimingLayoutPositions[39]);
    planeHostSetWordE4(planeC, 16);
    planeHostSetWordE0(planeC, 22);

    decodeCounterClear(&D_00608FE0);
    decodeCounterSetFlagC(&D_00608FE0, 2);
    decodeCounterSetFlagA(&D_00608FE0, 2);
    /* kept: the handle is read from the block base (detailPlane - 0x1BC0); a direct gTimingStateHandle read changes the load order. */
    timingHandleSlot = (TimingState **) (detailPlane - 7104);
    decodeCount = ((s32 *) timingHandleSlot[0])[2];
    if (decodeCount < 10) {
        decodeCounterSetDecodedLastIndex(&D_00608FE0, decodeCount);
        decodeCounterSet(&D_00608FE0, 0, 0, ((s32 *) timingHandleSlot[0])[2]);
    } else {
        decodeCounterSetDecodedLastIndex(&D_00608FE0, decodeCount);
        decodeCounterSet(&D_00608FE0, 0, 0, 10);
    }
    decodeCounterClear(&D_00609008);
    decodeCounterSetFlagC(&D_00609008, 2);
    decodeCounterSet(&D_00609008, 0, 0, 15);
    decodeCounterSetFlagA(&D_00609008, 0);
    decodeCounterSetFlagB(&D_00609008, 3);
    sineWavesReset();
    sineWavesSetPhase(96);
}

/* One 36-byte entry of the timing table; entry sampledTotal + 1 is read by the draw routine. */

typedef struct DetailText {
    unsigned char unmodeled_00[0x106];
    short markerIndex;
    unsigned char unmodeled_108[8];
} DetailText;

/* The block at gTimingStateHandle: the timing handle, label records, the voice header, string rows and the detail panel. */
typedef struct TimingBlock {
    TimingState *timingState;
    VoiceRecord labelRecords[15];
    unsigned char unmodeled_0BBC[4];
    unsigned char voiceHeader[256];
    unsigned char stringRows[3840];
    unsigned char detailPlane[256];
    DetailText detailText;
    float planeCOffset[2];
    unsigned char unmodeled_0210[0xF8];
    signed char rowFlags[16];
} TimingBlock;

extern DecodeCounter gDecodeCounters[2];
extern TimingBlock gTimingBlock;
void scrollBarDraw(short *rect, s32 count, s32 depth, s32 value);
void scaleRecordDrawLabel(s32 x, s32 y, s32 alpha, unsigned char *record);
s32 sineWaveValue64(void);
s32 sineWaveValue32(void);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 count);
void xglFontDrawRightAligned16(s32 x, s32 y, s32 channel, s32 count);
void xglFontSetAlphaScale(s32 alphaScale);
void xglFontFlush(void);
void xglFontFreeBuffer(void);
void fontQueueColorState(s32 mask);
void fontQueueRectTwoColors(short *rect, s32 colourA, s32 colourB, s32 depth);
void fontQueueDepthTest(s32 depthTest);
void xglFontSetColorIndex(s32 colourIndex);
s32 xglFontGetColorIndex(void);
void seVoiceHeaderDraw(void *voiceHeader);
void njStringDrawWindow(unsigned char *stringHeader);
void njStringDraw(unsigned char *stringHeader);
extern s32 gTimingShownTotal[1];
void seVoiceHeaderSetPlane(void *plane);
void njStringSetTint(void *text, unsigned long color);
s32 decodeCounterGetEnd(DecodeCounter *decodeCounter);
void counterRangeSnapshot(DecodeCounter *decodeCounter);

/* Refreshes the timing panel for the sampled total: restores the frame's selection, rebuilds decode counter 1 over the visible rows, fills the row labels and flag levels, and sets the detail text. */
void timingRowsRefresh(void) {
    s32 sampledTotal;
    s32 rowCount;
    s32 firstRow;
    s32 i;
    s32 labelFlags;
    s32 labelIndex;

    sampledTotal = gTimingBlock.timingState->sampledTotal;
    rowCount = gTimingBlock.timingState->frames[sampledTotal + 1].rowCount;
    decodeCounterSetStart(&gDecodeCounters[0], gTimingBlock.timingState->sampledDelta);
    decodeCounterSetEnd(&gDecodeCounters[0], gTimingBlock.timingState->previousSampledTotal);
    gTimingBlock.timingState->selectedRow = gTimingBlock.timingState->frames[sampledTotal].selectedRow;
    gTimingBlock.timingState->savedWord1 = gTimingBlock.timingState->frames[sampledTotal].savedWord1;
    gTimingBlock.timingState->firstRow = gTimingBlock.timingState->frames[sampledTotal].firstRow;
    decodeCounterSetDecodedLastIndex(&gDecodeCounters[1], rowCount);
    if (rowCount >= 16) {
        decodeCounterSet(&gDecodeCounters[1], gTimingBlock.timingState->firstRow,
                         gTimingBlock.timingState->selectedRow, 15);
    } else {
        decodeCounterSet(&gDecodeCounters[1], gTimingBlock.timingState->firstRow,
                         gTimingBlock.timingState->selectedRow, rowCount);
    }
    firstRow = gTimingBlock.timingState->firstRow;
    for (i = 0; i < 15 && firstRow + i < rowCount; i++) {
        seVoiceThresholdsLoad(&gTimingBlock.labelRecords[i], sampledTotal, firstRow + i);
        njStringSetCounter(&gTimingBlock.stringRows[256 * i], gTimingBlock.labelRecords[i].count);
        labelFlags = D_00402858[gTimingBlock.labelRecords[i].flagIndex];
        if (labelFlags & 8) {
            gTimingBlock.rowFlags[i] = 3;
        } else if (labelFlags & 4) {
            gTimingBlock.rowFlags[i] = 2;
        } else if (labelFlags & 2) {
            gTimingBlock.rowFlags[i] = 1;
        } else {
            gTimingBlock.rowFlags[i] = 0;
        }
    }
    labelIndex = gTimingBlock.rowFlags[gTimingBlock.timingState->selectedRow] - 1;
    if (labelIndex < 0) {
        labelIndex = 0;
    }
    gTimingBlock.detailText.markerIndex = -1;
    njStringSetText(&gTimingBlock.detailText,
                    gTimingBlock.labelRecords[gTimingBlock.timingState->selectedRow].labels[labelIndex]);
}

/* Counts the active rows of the decode window (rows decodeStart..decodeStart+9) and stores the count as the last index of decode counter 0. */
void timingActiveRowsCount(void) {
    s32 decodeStart;
    s32 activeCount;
    s32 i;
    TimingRows *rowTable;

    decodeStart = decodeCounterGetStart(&D_00608FE0);
    activeCount = 0;
    rowTable = (TimingRows *) gTimingStateHandle[0];
    for (i = 0; i < 10; i++) {
        if (rowTable->rows[decodeStart + i].active != 0) {
            activeCount++;
        }
    }
    decodeCounterSetLastIndex(&D_00608FE0, activeCount);
}

/* Per-frame timing update: snapshots decode counters 0 and 1, derives the sampled total from the totals table, refreshes the row strings, flags and detail text when the total changed, and redraws the planes. */
void timingFrameUpdate(void) {
    s32 sampledTotal;
    s32 frameIndex;
    s32 rowCount;
    s32 i;
    s32 labelFlags;
    s32 labelIndex;
    s32 snapshotEnd;
    s32 voiceValue;
    unsigned char *frameBytes;
    s32 saveOffset;
    s32 shownTotal;
    s32 previousTotal;
    s32 selected;

    counterRangeSnapshot(&gDecodeCounters[0]);
    gTimingBlock.timingState->sampledDelta = decodeCounterGetStart(&gDecodeCounters[0]);
    previousTotal = decodeCounterGetEnd(&gDecodeCounters[0]);
    /* kept: frameBytes addresses the frame table one word off (+12); the reads below are the frame fields. */
    frameBytes = (unsigned char *) gTimingBlock.timingState + 12;
    shownTotal = gTimingShownTotal[0];
    gTimingBlock.timingState->previousSampledTotal = previousTotal;
    gTimingBlock.timingState->lastSampledTotal =
        gTimingBlock.timingState->previousSampledTotal + gTimingBlock.timingState->sampledDelta;
    sampledTotal = gTimingBlock.timingState->totalTable[gTimingBlock.timingState->lastSampledTotal];
    gTimingBlock.timingState->sampledTotal = sampledTotal;
    frameIndex = sampledTotal;
    rowCount = ((s32 *) (frameBytes + 36 * sampledTotal))[8];
    saveOffset = 36 * sampledTotal + 16;
    gTimingBlock.timingState->selectedRow = *(s32 *) (frameBytes + saveOffset);
    gTimingBlock.timingState->savedWord1 = gTimingBlock.timingState->frames[sampledTotal].savedWord1;
    gTimingBlock.timingState->firstRow = gTimingBlock.timingState->frames[sampledTotal].firstRow;
    if (shownTotal != sampledTotal) {
        decodeCounterSetDecodedLastIndex(&gDecodeCounters[1], rowCount);
        if (rowCount >= 16) {
            decodeCounterSet(&gDecodeCounters[1], gTimingBlock.timingState->firstRow,
                             gTimingBlock.timingState->selectedRow, 15);
        } else {
            decodeCounterSet(&gDecodeCounters[1], gTimingBlock.timingState->firstRow,
                             gTimingBlock.timingState->selectedRow, rowCount);
        }
        for (i = 0; i < 15; i++) {
            njStringSetCounter(&gTimingBlock.stringRows[256 * i], 0);
        }
    }
    counterRangeSnapshot(&gDecodeCounters[1]);
    snapshotEnd = decodeCounterGetEnd(&gDecodeCounters[1]);
    gTimingBlock.timingState->selectedRow = snapshotEnd;
    gTimingBlock.timingState->firstRow = decodeCounterGetStart(&gDecodeCounters[1]);
    gTimingBlock.timingState->savedWord1 =
        gTimingBlock.timingState->selectedRow + gTimingBlock.timingState->firstRow;
    gTimingBlock.timingState->endRow = gTimingBlock.timingState->savedWord1;
    gTimingBlock.timingState->frames[frameIndex].selectedRow = gTimingBlock.timingState->selectedRow;
    gTimingBlock.timingState->frames[frameIndex].savedWord1 = gTimingBlock.timingState->savedWord1;
    gTimingBlock.timingState->frames[frameIndex].firstRow = gTimingBlock.timingState->firstRow;
    {
        s32 firstRowCopy;
        firstRowCopy = gTimingBlock.timingState->firstRow;
        for (i = 0; i < 15 && i < rowCount; i++) {
            if (i == gTimingBlock.timingState->selectedRow) {
                njStringSetTint(&gTimingBlock.stringRows[256 * i], 0x80767b5dUL);
            } else {
                njStringSetTint(&gTimingBlock.stringRows[256 * i], 0x80626262UL);
            }
            voiceValue = gTimingBlock.timingState
                        ->voices[gTimingBlock.timingState
                                     ->voiceIndex[gTimingBlock.timingState->frames[frameIndex].rowBase + firstRowCopy + i]]
                        .value;
            seVoiceThresholdsLoad(&gTimingBlock.labelRecords[i], frameIndex, voiceValue);
            njStringSetCounter(&gTimingBlock.stringRows[256 * i], gTimingBlock.labelRecords[i].count);
            labelFlags = D_00402858[gTimingBlock.labelRecords[i].flagIndex];
            if (labelFlags & 8) {
                gTimingBlock.rowFlags[i] = 3;
            } else if (labelFlags & 4) {
                gTimingBlock.rowFlags[i] = 2;
            } else if (labelFlags & 2) {
                gTimingBlock.rowFlags[i] = 1;
            } else {
                gTimingBlock.rowFlags[i] = 0;
            }
        }
    }
    labelIndex = gTimingBlock.rowFlags[gTimingBlock.timingState->selectedRow] - 1;
    if (labelIndex < 0) {
        labelIndex = 0;
    }
    gTimingBlock.detailText.markerIndex = -1;
    njStringSetText(&gTimingBlock.detailText,
                    gTimingBlock.labelRecords[gTimingBlock.timingState->selectedRow].labels[labelIndex]);
    selected = gTimingBlock.timingState->selectedRow;
    gTimingShownTotal[0] = frameIndex;
    gTimingBlock.timingState->planeWordA =
        ((s32 *) ((unsigned char *) gTimingBlock.timingState + 36 * frameIndex))[5];
    gTimingBlock.timingState->planeWordB = gTimingBlock.labelRecords[selected].count;
    seVoiceHeaderSetPlane(gTimingBlock.voiceHeader);
    seVoiceHeaderSetPlane(gTimingBlock.detailPlane);
    seVoiceHeaderSetPlane(&gTimingBlock.planeCOffset);
}

s32 gTimingShownTotal[1] = { 0 };
/* Draws the timing panel: the two header strings, the highlight and bar rectangles, the detail and summary planes, the counters and digits, then the scaled label records. */
void timingPanelDraw(void) {
    unsigned char stringHeaderA[0x100];
    unsigned char stringHeaderB[0x100];
    short highlightRect[4];
    short barRect[4];
    s32 sampledTotal;
    s32 rowCount;
    s32 decodeEndIndex;
    s32 savedColourIndex;
    s32 pulseAlpha;
    s32 drawCount;
    s32 channel;
    s32 i;
    TimingBlock *timing;
    TimingBlock *timingCopy;
    unsigned char *detailPlane;

    /* kept: timingCopy is a second pointer to gTimingBlock; the compiler keeps both. */
    timing = &gTimingBlock;
    sampledTotal = timing->timingState->sampledTotal;
    rowCount = timing->timingState->frames[sampledTotal + 1].rowCount;

    njStringReset(stringHeaderA);
    njStringSetPosition(stringHeaderA, timing->planeCOffset[0] + 144.0f, timing->planeCOffset[1] + 17.0f);
    njStringSetFlags(stringHeaderA, 12);
    njStringSetCounter(stringHeaderA, (s32) "%");

    njStringReset(stringHeaderB);
    njStringSetPosition(stringHeaderB, timing->planeCOffset[0] + 144.0f, timing->planeCOffset[1] + 39.0f);
    njStringSetFlags(stringHeaderB, 12);
    njStringSetCounter(stringHeaderB, (s32) "%");

    /* kept: the coordinates below are 12.4 fixed point (value << 4, masked to 8 bytes); the mask is the emitted form. */
    seVoiceHeaderDraw(timing->voiceHeader);

    if (rowCount > 0) {
        decodeEndIndex = decodeCounterGetEnd(&gDecodeCounters[1]);
        savedColourIndex = xglFontGetColorIndex();
        fontQueueDepthTest(0);
        highlightRect[0] = ((s32) gTimingLayoutPositions[0] << 4) + 0x6FF8;
        highlightRect[1] = ((s32) gTimingLayoutPositions[3 + 2 * decodeEndIndex] << 4) + 0x71F8;
        highlightRect[2] = ((s32) (gTimingLayoutPositions[0] + 80.0f) << 4) + 0x6FF8;
        highlightRect[3] = ((s32) (gTimingLayoutPositions[3 + 2 * decodeEndIndex] + 22.0f) << 4) + 0x71F8;
        xglFontSetColorIndex(0xFFFFF0);
        pulseAlpha = (((unsigned int) sineWaveValue32() >> 1) & 0xFF) + 0x2A;
        fontQueueRectTwoColors(highlightRect, 0xE3FF5F, (s32) (((long) pulseAlpha << 24) | 0xE3FF5F), 257);
        highlightRect[0] = ((s32) gTimingLayoutPositions[0] << 4) + 0x74F8;
        highlightRect[2] = ((s32) (gTimingLayoutPositions[0] + 290.0f) << 4) + 0x6FF8;
        pulseAlpha = (((unsigned int) sineWaveValue32() >> 1) & 0xFF) + 0x2A;
        fontQueueRectTwoColors(highlightRect, (s32) (((long) pulseAlpha << 24) | 0xE3FF5F), 0xE3FF5F, 257);
        xglFontSetColorIndex(savedColourIndex);
    }

    for (i = 0; i < 15; i++) {
        njStringDraw(&gTimingBlock.stringRows[256 * i]);
    }

    detailPlane = gTimingBlock.detailPlane;
    seVoiceHeaderDraw(detailPlane);
    timingCopy = &gTimingBlock;
    njStringDrawWindow(detailPlane + 256);
    detailPlane += 528;
    seVoiceHeaderDraw(detailPlane);
    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);

    channel = seGetChannelHandle(3);
    xglFontDrawRightAligned16(((((s32) timingCopy->planeCOffset[0]) << 4) + 0x7678) & 0xFFF8,
                              ((((s32) timingCopy->planeCOffset[1]) << 4) + 0x7368) & 0xFFF8, channel, 14);
    channel = seGetChannelHandle(4);
    xglFontDrawRightAligned16(((((s32) timingCopy->planeCOffset[0]) << 4) + 0x7678) & 0xFFF8,
                              ((((s32) timingCopy->planeCOffset[1]) << 4) + 0x74A8) & 0xFFF8, channel, 14);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(((((s32) timingCopy->planeCOffset[0]) << 4) + 0x78B8) & 0xFFF8,
                      ((((s32) timingCopy->planeCOffset[1]) << 4) + 0x7318) & 0xFFF8,
                      timingCopy->timingState->frames[sampledTotal + 1].value, 16);
    xglFontDrawDigits(((((s32) timingCopy->planeCOffset[0]) << 4) + 0x78B8) & 0xFFF8,
                      ((((s32) timingCopy->planeCOffset[1]) << 4) + 0x7498) & 0xFFF8,
                      timingCopy->timingState->unmodeled_0000[0], 16);

    njStringDraw(stringHeaderA);
    njStringDraw(stringHeaderB);

    barRect[0] = ((s32) gTimingLayoutPositions[40] << 4) + 0x6FF8;
    barRect[1] = ((s32) gTimingLayoutPositions[41] << 4) + 0x71F8;
    barRect[2] = ((s32) (gTimingLayoutPositions[40] + 16.0f) << 4) + 0x6FF8;
    barRect[3] = ((s32) (gTimingLayoutPositions[41] + 362.0f) << 4) + 0x71F8;
    scrollBarDraw(barRect, rowCount, 15, timingCopy->timingState->firstRow);
    xglFontFlush();

    drawCount = timingCopy->timingState->frames[timingCopy->timingState->sampledTotal + 1].rowCount;
    drawCount = (drawCount < 16) ? drawCount : 15;
    if (drawCount > 0) {
        unsigned char *labelRecord = (unsigned char *) timingCopy->labelRecords;
        float *labelPos = &gTimingLayoutPositions[3];
        i = drawCount;
        do {
            pulseAlpha = ((unsigned int) sineWaveValue64() >> 1) & 0xFF;
            i--;
            scaleRecordDrawLabel((s32) labelPos[-1], (s32) labelPos[0], pulseAlpha, labelRecord);
            labelPos += 2;
            labelRecord += 200;
        } while (i != 0);
    }
    xglFontSetAlphaScale(0x80);
}

void timingStateUpdate(void)
{
    TimingState *timingState;
    s32 sampledTotal;
    s32 sampledDelta;
    s32 previousSampledTotal;
    s32 lastSampledTotal;

    timingState = gTimingStateHandle[0];
    sampledTotal = timingState->sampledTotal;
    sampledDelta = sampledTotal - timingState->lastSampledTotal;
    previousSampledTotal = sampledTotal - sampledDelta;
    timingState->sampledDelta = sampledDelta;
    timingState->previousSampledTotal = previousSampledTotal;
    lastSampledTotal = previousSampledTotal + sampledDelta;
    timingState->lastSampledTotal = lastSampledTotal;
}

float gTimingLayoutPositions[42] = {
    13.0f, 47.0f, 27.0f, 64.0f, 27.0f, 86.0f, 27.0f, 108.0f,
    27.0f, 130.0f, 27.0f, 152.0f, 27.0f, 174.0f, 27.0f, 196.0f,
    27.0f, 218.0f, 27.0f, 240.0f, 27.0f, 262.0f, 27.0f, 284.0f,
    27.0f, 306.0f, 27.0f, 328.0f, 27.0f, 350.0f, 27.0f, 372.0f,
    327.0f, 47.0f, 336.0f, 64.0f, 428.0f, 294.0f, 327.0f, 333.0f,
    303.0f, 47.0f
};

s32 D_00407A88[32] = {
    0, 74, 26, 131, 26, 219, 80, 30,
    108, 30, 136, 30, 164, 30, 192, 30,
    220, 30, 248, 30, 276, 30, 304, 30,
    332, 30, 360, 30, 447, 30, 0, 101
};

s32 gTimingTable[6];
s32 gDecodeFlagDStorage[9];
s32 gDecodeSecondaryFlagStorage[18];
unsigned char gDecodeObjectBlock[8];
/* 414 words: gDecodeFlagCStorage is the last word (an inner label). */
s32 gVmHandleStorage[414];
s32 gDecodeStatusStorage[12];
/* gTimingStateHandle is the first word of the timing block. */
TimingBlock gTimingBlock;
DecodeCounter gDecodeCounters[2];
unsigned char D_00609030[16];
unsigned char D_00609040[528];
