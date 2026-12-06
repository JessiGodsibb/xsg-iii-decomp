#include "common.h"

typedef int s32;

typedef unsigned int u32;

typedef signed char s8;

typedef unsigned char u8;

#define ENVELOPE_STEP_CAP 0xA
#define offsetof(type, field) ((u32) &((type *) 0)->field)
#define CONTAINER_OF(member, type, field) ((type *) ((void *) (member) - offsetof(type, field)))

/* Counter with a [start, end) range (same layout as include/main/tu378.h). */
typedef struct WindowCursor {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 stepPosition;
    /* 0x08 */ s32 lastStepPosition;
    /* 0x0C */ s32 windowStart;
    /* 0x10 */ s32 windowEnd;
    /* 0x14 */ s32 windowLastIndex;
    /* 0x18 */ s32 savedStepPosition;
    /* 0x1C */ s32 flag_a;
    /* 0x20 */ s32 flag_b;
    /* 0x24 */ s8 flag_c;
} WindowCursor;

/* The per-context block (0x1DC4 bytes, cleared by seChannelBankClear in tu380.c). */
typedef struct EnvelopeStepRecord {
    s32 isActive; /* +0x00 */
    s32 hasMarker;   /* +0x04: the record flag tested by the envelope draw loop */
    u8 unk_08[0x14 - 0x08];
    s32 labelCount; /* +0x14 of the record: the count passed to njStringSetCounter */
    u8 unk_18[0x24 - 0x18];
} EnvelopeStepRecord;

typedef struct EnvelopeContext {
    s32 envelopeOutput; /* +0x00: the first word, read through the object by seVoiceEnvelopeUpdate */
    u8 unk_04[0x08 - 0x04];
    s32 limit_08; /* +0x08: the cap of the counter range in counterRangeSetup */
    u8 unk_0C[0x30 - 0x0C];
    EnvelopeStepRecord stepRecords[29]; /* +0x30: 36-byte records, indexed from the window start */
    u8 unk_444[0x44C - 0x444];
    s32 envelopeStepLevel; /* +0x44C: the table value of the current step */
    u8 unk_450[0x458 - 0x450];
    s32 windowEnd;         /* +0x458 */
    s32 envelopeStepIndex; /* +0x45C */
    s32 windowStart;       /* +0x460 */
    u8 unk_464[0x4A0 - 0x464];
    s32 envelopeStepTable[0x647]; /* +0x4A0: indexed by envelopeStepIndex */
    s32 envelopeMode;             /* +0x1DBC: 0 selects the first mode function, otherwise the second */
    u8 unk_1DC0[0x1DC4 - 0x1DC0];
} EnvelopeContext;

/* The sound-side object at gEnvelopeObject (0x1250 past the state block). */
typedef struct EnvelopeObject {
    float offset_x; /* +0x00: written first, reread after the plane calls */
    float offset_y; /* +0x04 */
    u8 unk_08[0x10 - 0x08];
    u8 plane_10[0xD0 - 0x10];  /* +0x10: njPlaneInit target */
    u8 plane_D0[0x190 - 0xD0]; /* +0xD0: njPlaneInit target */
    s32 limit_190;             /* +0x190: stored only when nonzero */
    s32 outputLevel;           /* +0x194 */
    s8 flag_198;               /* +0x198 */
    s8 flag_199;               /* +0x199 */
    u8 unk_19A[0x1A4 - 0x19A];
} EnvelopeObject;

/* The 16 bytes at gSeVoiceEnvelopeState: the context pointer and the rest of the block (unread here). */
/* The whole envelope work area of this file (0x1F60 bytes): the code reaches its parts as offsets from
   gSeVoiceEnvelopeState; gSeVoiceEnvelopeStrings, gSeVoiceEnvelopeObjects, gEnvelopeObject,
   gCapturedEnvelopeCursor, gEnvelopeCursor, D_00603AC0 and gSeVoiceFlag are labels inside it. */
typedef struct SeVoiceEnvelopeState {
    EnvelopeContext *envelopeContext;
    u8 unk_04[0x10 - 0x04];
    u8 unk_10[0x1F60 - 0x10];
} SeVoiceEnvelopeState;

/* The counter range at gEnvelopeCursor, followed by its unread tail (0x134 bytes in all). */
typedef struct EnvelopeCursor {
    WindowCursor cursor;
    u8 unk_28[0x134 - 0x28];
} EnvelopeCursor;

static SeVoiceEnvelopeState gSeVoiceEnvelopeState;
extern EnvelopeCursor gEnvelopeCursor;
extern WindowCursor gCapturedEnvelopeCursor;
extern EnvelopeObject gEnvelopeObject;
extern s32 gSeVoiceFlag[4];
extern unsigned char D_00402858[];

/* Offsets of the cursor and of the object inside the state block at gSeVoiceEnvelopeState. */
#define ENVELOPE_CURSOR_OFFSET 0x141C
#define ENVELOPE_OBJECT_OFFSET 0x1250
#define ENVELOPE_FLAG_OFFSET 0x1F50
#define gEnvelopeStateOfCursor (*(SeVoiceEnvelopeState *) ((u8 *) &gEnvelopeCursor.cursor - ENVELOPE_CURSOR_OFFSET))
#define gEnvelopeStateOfObject (*(SeVoiceEnvelopeState *) ((u8 *) &gEnvelopeObject - ENVELOPE_OBJECT_OFFSET))

void decodeCounterSetFlagC(WindowCursor *cursor, s8 value);
void decodeCounterSetFlagA(WindowCursor *cursor, s8 value);
void decodeCounterSetDecodedLastIndex(WindowCursor *cursor, s32 value);
void decodeCounterSetStart(WindowCursor *cursor, s32 value);
void decodeCounterSetEnd(WindowCursor *cursor, s32 value);
void decodeCounterClear(WindowCursor *cursor);
void decodeCounterSet(WindowCursor *cursor, s32 start, s32 end, s32 last);
s32 decodeCounterGetCount(WindowCursor *cursor);
s32 decodeCounterGetEnd(WindowCursor *cursor);
s32 decodeCounterGetStart(WindowCursor *cursor);
s32 counterRangeSnapshot(WindowCursor *cursor);
void sineWavesReset();

void seVoiceCounterNoop(void) {

}

void seVoiceEnvelopeBindContext(EnvelopeContext *envelopeContext) {
    gSeVoiceEnvelopeState.envelopeContext = envelopeContext;
}

void counterRangeLoadBounds(void) {
    SeVoiceEnvelopeState *envelopeState;

    envelopeState = &gEnvelopeStateOfCursor;
    decodeCounterSetEnd(&gEnvelopeCursor.cursor, envelopeState->envelopeContext->windowEnd);
    decodeCounterSetStart(&gEnvelopeCursor.cursor, envelopeState->envelopeContext->windowStart);
}

void counterRangeClearBounds(void) {
    decodeCounterSetEnd(&gEnvelopeCursor.cursor, 0);
    decodeCounterSetStart(&gEnvelopeCursor.cursor, 0);
}

s32 seVoiceGetFlag(void) {
    return gSeVoiceFlag[0];
}

/* The same block seen at its tail: the two words seVoiceEnvelopeRowsInit stores (offsets 0x13F0 and 0x1444 of gSeVoiceEnvelopeState). */
typedef struct SeVoiceStateTail {
    u8 unk_00[0x13F0];
    s32 flag_13F0;
    u8 unk_13F4[0x1444 - 0x13F4];
    s32 level_1444;
    u8 unk_1448[0x1F50 - 0x1448];
    s32 flag_1F50;
} SeVoiceStateTail;

extern u8 gSeVoiceEnvelopeStrings[512];
extern float seVoiceEnvelopeLayout[];
s32 seGetChannelHandle(s32 channel);
void njStringReset(void *string);
void njStringSetPosition(void *string, float x, float y);
void njStringSetFlags(void *string, s32 styleFlags);
void njStringSetCounter(void *string, s32 limit);
void njStringSetZoom(void *string, s32 zoomX, s32 zoomY);

/* Sets up the two channel-number strings of the envelope panel and resets its counter range; the cursor
 * sits at offset 0x13E4 of the block at gSeVoiceEnvelopeStrings. */
void seVoiceEnvelopePanelOpen(void) {
    u8 *stringBuffer;
    u8 *channelStringA;
    u8 *channelStringB;
    WindowCursor *cursor;

    stringBuffer = gSeVoiceEnvelopeStrings;
    channelStringA = stringBuffer;
    njStringReset(channelStringA);
    njStringSetFlags(channelStringA, 12);
    njStringSetZoom(channelStringA, 15, 15);
    njStringSetPosition(channelStringA, seVoiceEnvelopeLayout[20] + 28.0f, seVoiceEnvelopeLayout[21] + 1.0f);
    njStringSetCounter(channelStringA, seGetChannelHandle(47));
    channelStringB = stringBuffer + 256;
    njStringReset(channelStringB);
    njStringSetFlags(channelStringB, 12);
    njStringSetZoom(channelStringB, 15, 15);
    njStringSetPosition(channelStringB, seVoiceEnvelopeLayout[20] + 28.0f, seVoiceEnvelopeLayout[21] + 1.0f + 25.0f);
    njStringSetCounter(channelStringB, seGetChannelHandle(48));
    cursor = (WindowCursor *) (stringBuffer + 5092);
    decodeCounterClear(cursor);
    decodeCounterSetFlagC(cursor, 2);
    decodeCounterSetDecodedLastIndex(cursor, 2);
    decodeCounterSet(cursor, 0, 0, 2);
    decodeCounterSetFlagA(cursor, 0);
    decodeCounterSetStart(cursor, 0);
    decodeCounterSetEnd(cursor, ((SeVoiceEnvelopeState *) (stringBuffer - 16))->envelopeContext->envelopeMode);
}

void counterRangeCapture(void)
{
  WindowCursor *captureCursor;
  captureCursor = &gCapturedEnvelopeCursor;
  counterRangeSnapshot(&gCapturedEnvelopeCursor);
  decodeCounterGetEnd(&gCapturedEnvelopeCursor);
  captureCursor = &gCapturedEnvelopeCursor;
}

s32 xglFontGetColorIndex(void);
s32 xglFontGetStateMask(void);
void xglFontSetColorIndex(s32 index);
void xglFontFreeBuffer(void);
void fontQueueColorState(s32 colour);
u32 statusByte0Get(void);
void rectDrawLevelFrame(short *rect, u8 level, s32 flag);
void njStringDraw(void *string);

/* Draws the two envelope bars of the panel. The bar whose row is the captured end index gets the frame
 * with a level from statusByte0Get, the other one an empty frame. */
void seVoiceEnvelopeBarsDraw(void) {
    short rect[4];
    s32 i;
    s32 colorIndex;
    s32 stateMask;
    s32 x;
    s32 y;

    colorIndex = xglFontGetColorIndex();
    stateMask = xglFontGetStateMask();
    xglFontSetColorIndex(0x00FFFF01);
    xglFontFreeBuffer();
    for (i = 0; i < 2; i++) {
        x = ((s32) seVoiceEnvelopeLayout[20]) << 4;
        y = ((s32) seVoiceEnvelopeLayout[21] + i * 25) << 4;
        rect[0] = x + 28664;
        rect[1] = y + 29176;
        rect[2] = x + 31704;
        rect[3] = y + 29576;
        if (decodeCounterGetEnd(&gCapturedEnvelopeCursor) == i) {
            rectDrawLevelFrame(rect, (u8) (127 - (statusByte0Get() >> 1)), 0);
        } else {
            rectDrawLevelFrame(rect, 0, 0);
        }
        njStringDraw(gSeVoiceEnvelopeStrings + i * 256);
    }
    fontQueueColorState(stateMask);
    xglFontSetColorIndex(colorIndex);
}

void seVoiceEnvelopeReadCapturedStep(void) {
    decodeCounterGetCount(&gCapturedEnvelopeCursor);
}

extern const float D_0053E220[];
extern u8 gSeVoiceEnvelopeObjects[4160];
void seVoiceEnvelopeObjectInit(EnvelopeObject *envelopeObject);
void seVoiceEnvelopeObjectSetFlagB(EnvelopeObject *envelopeObject, s8 flagValue);
void seVoiceEnvelopeObjectPlace(EnvelopeObject *envelopeObject, float x, float y);

/* Builds the ten envelope rows of the first mode: initialises each row object and places it at its
 * seVoiceEnvelopeLayout position, then stores the panel level 223 and clears flag 13F0. */
void seVoiceEnvelopeRowsInit(void) {
    EnvelopeObject *envelopeObject;
    s32 i;

    for (i = 0; i < 10; i++) {
        envelopeObject = (EnvelopeObject *) (gSeVoiceEnvelopeObjects + i * 416);
        seVoiceEnvelopeObjectInit(envelopeObject);
        seVoiceEnvelopeObjectSetFlagB(envelopeObject, 0);
        seVoiceEnvelopeObjectPlace(envelopeObject, seVoiceEnvelopeLayout[i * 2], seVoiceEnvelopeLayout[i * 2 + 1]);
    }
    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->level_1444 = (s32) D_0053E220[0];
    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_13F0 = 0;
}

void planeHostInit(u8 *host);
void planeHostSetChannelHandle(u8 *host, s32 handle);
void planeHostSetWordFC(u8 *host, s32 value);
void planeHostSetLevel(u8 *host, float level);
void planeHostSetOffset(u8 *host, float x, float y);
void planeHostSetWordE4(u8 *host, s32 value);
void planeHostSetWordE0(u8 *host, s32 value);
void seVoiceHeaderSetPosition(u8 *host, float x, float y);

/* Builds the panel of the second mode: sets its level (16 less when the limit is 11 or more), initialises the
 * plane host at offset 5200, then places the ten row strings and raises flag 13F0. */
void seVoiceEnvelopePanelInit(void) {
    u8 *planeHost;
    u8 *rowString;
    s32 i;

    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->level_1444 = (s32) D_0053E220[0];
    if (gSeVoiceEnvelopeState.envelopeContext->limit_08 >= 11) {
        ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->level_1444 = (s32) (D_0053E220[0] - 16.0f);
    }
    planeHost = (u8 *) &gSeVoiceEnvelopeState + 5200;
    planeHostInit(planeHost);
    planeHostSetChannelHandle(planeHost, seGetChannelHandle(1));
    planeHostSetWordFC(planeHost, 10);
    planeHostSetLevel(planeHost, (float) ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->level_1444);
    planeHostSetOffset(planeHost, seVoiceEnvelopeLayout[0], seVoiceEnvelopeLayout[1]);
    planeHostSetWordE4(planeHost, 16);
    planeHostSetWordE0(planeHost, 22);
    seVoiceHeaderSetPosition(planeHost, 14.0f, 4.0f);
    for (i = 0; i < 10; i++) {
        rowString = (u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256;
        njStringReset(rowString);
        njStringSetPosition(rowString, seVoiceEnvelopeLayout[0] + 14.0f,
                            ((seVoiceEnvelopeLayout[1] + (float) (i * 22)) + 14.0f) + 2.0f);
        njStringSetZoom(rowString, 15, 15);
        njStringSetFlags(rowString, 12);
    }
    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_13F0 = 1;
}

void seVoiceEnvelopeRowsInit(void);
void seVoiceEnvelopePanelInit(void);

void counterRangeSetup(void) {
    SeVoiceEnvelopeState *envelopeState;
    s32 envelopeMode;
    s32 stepLimit;

    envelopeMode = gSeVoiceEnvelopeState.envelopeContext->envelopeMode;
    if (envelopeMode == 0) {
        seVoiceEnvelopeRowsInit();
    } else {
        seVoiceEnvelopePanelInit();
    }
    envelopeState = &gEnvelopeStateOfCursor;
    decodeCounterClear(&gEnvelopeCursor.cursor);
    decodeCounterSetFlagC(&gEnvelopeCursor.cursor, 2);
    decodeCounterSetFlagA(&gEnvelopeCursor.cursor, 0);
    stepLimit = envelopeState->envelopeContext->limit_08;
    if (stepLimit < ENVELOPE_STEP_CAP) {
        decodeCounterSetDecodedLastIndex(&gEnvelopeCursor.cursor, stepLimit);
        decodeCounterSet(&gEnvelopeCursor.cursor, 0, 0, envelopeState->envelopeContext->limit_08);
    } else {
        decodeCounterSetDecodedLastIndex(&gEnvelopeCursor.cursor, stepLimit);
        decodeCounterSet(&gEnvelopeCursor.cursor, 0, 0, ENVELOPE_STEP_CAP);
    }
    sineWavesReset();
}

void decodeCounterSetLastIndex(WindowCursor *cursor, s32 value);

/* Counts the active step records of the ten rows from the cursor start (a record is active while its first
 * word is nonzero) and stores the count as the cursor last index. */
void seVoiceEnvelopeCountActive(void) {
    s32 start;
    s32 stepIndex;
    s32 activeCount;
    s32 i;

    start = decodeCounterGetStart(&gEnvelopeCursor.cursor);
    activeCount = 0;
    stepIndex = start;
    for (i = 0; i < 10; i++) {
        if (gEnvelopeStateOfCursor.envelopeContext->stepRecords[stepIndex].isActive != 0) {
            activeCount++;
        }
        stepIndex++;
    }
    decodeCounterSetLastIndex(&gEnvelopeCursor.cursor, activeCount);
}

void counterObjectSetLimit(EnvelopeObject *envelopeObject, s32 limit);
void seVoiceEnvelopeObjectSetLevel(EnvelopeObject *envelopeObject, s32 outputLevel);
void seVoiceEnvelopeObjectSetFlagA(EnvelopeObject *envelopeObject, s8 flagValue);

/* Builds the step objects of the first mode for the ten records from the window start: each object gets its
 * state flag, its limit and its level, and flag 1F50 is set when the current step is active. The goto loop
 * is kept: its emitted order decides the match. */
void seVoiceEnvelopeObjectsUpdate(void) {
    WindowCursor *cursor;
    SeVoiceEnvelopeState *envelopeState;
    EnvelopeObject *envelopeObject;
    s32 windowStart;
    s32 stepRecordOffset;
    s32 activeProbeOffset;
    s32 levelProbeOffset;
    s32 index;

    cursor = (WindowCursor *) ((u8 *) &gSeVoiceEnvelopeState + 0x141C);
    index = 0;
    if (index == 0) {
        windowStart = decodeCounterGetStart(cursor);
    }
    envelopeState = &gSeVoiceEnvelopeState;
    stepRecordOffset = windowStart * 36;
    envelopeObject = (EnvelopeObject *) ((u8 *) cursor - 4620);
    levelProbeOffset = 32;
    activeProbeOffset = stepRecordOffset + 32;
nextStep: {
    if (*(s32 *) ((u8 *) envelopeState->envelopeContext + activeProbeOffset + 16) == 0) {
        seVoiceEnvelopeObjectSetFlagA(envelopeObject, 2);
    } else {
        seVoiceEnvelopeObjectSetFlagA(envelopeObject, 0);
    }
    activeProbeOffset += 36;
    if (index == gSeVoiceEnvelopeState.envelopeContext->envelopeStepLevel) {
        if (*(s32 *) ((u8 *) gSeVoiceEnvelopeState.envelopeContext + levelProbeOffset + 16) == 0) {
            seVoiceEnvelopeObjectSetFlagA(envelopeObject, 3);
        } else {
            seVoiceEnvelopeObjectSetFlagA(envelopeObject, 1);
            ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_1F50 = 1;
        }
    }
    levelProbeOffset += 36;
    counterObjectSetLimit(envelopeObject, *(s32 *) (stepRecordOffset + (u32) envelopeState->envelopeContext + 20));
    index++;
    seVoiceEnvelopeObjectSetLevel(envelopeObject, *(s32 *) (stepRecordOffset + (u32) envelopeState->envelopeContext + 48));
    envelopeObject = (EnvelopeObject *) ((u8 *) envelopeObject + 416);
    stepRecordOffset += 36;
}

    if (index < 10) {
        goto nextStep;
    }
    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_13F0 =
        gSeVoiceEnvelopeState.envelopeContext->envelopeMode;
}

void njStringSetTint(void *string, long value);
void seVoiceHeaderSetPlane(void *plane);

/* Refreshes the ten row strings of the second mode: each row shows its record counter, coloured by the
 * record state (grey when inactive, highlighted on the current step), then the header plane is flushed. */
void seVoiceEnvelopeRowsRefresh(void) {
    s32 start;
    s32 i;
    s32 recordIndex;

    start = decodeCounterGetStart((WindowCursor *) ((u8 *) &gSeVoiceEnvelopeState + ENVELOPE_CURSOR_OFFSET));
    for (i = 0; i < 10; i++) {
        recordIndex = gSeVoiceEnvelopeState.envelopeContext->envelopeStepTable[start + i];
        if (gSeVoiceEnvelopeState.envelopeContext->stepRecords[recordIndex].isActive == 0) {
            njStringSetTint((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256, 0x80323232);
        } else {
            njStringSetTint((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256, 0x80626262);
        }
        if (recordIndex == gSeVoiceEnvelopeState.envelopeContext->envelopeStepLevel) {
            if (gSeVoiceEnvelopeState.envelopeContext->stepRecords[recordIndex].isActive == 0) {
                njStringSetTint((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256, 0x80323232);
            } else {
                njStringSetTint((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256, 0x80767B5D);
                ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_1F50 = 1;
            }
        }
        if (i < gSeVoiceEnvelopeState.envelopeContext->limit_08) {
            njStringSetCounter((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256,
                               ((EnvelopeStepRecord *) gSeVoiceEnvelopeState.envelopeContext)[recordIndex].labelCount);
        } else {
            njStringSetCounter((u8 *) &gSeVoiceEnvelopeState + 5456 + i * 256, 0);
        }
    }
    ((SeVoiceStateTail *) &gSeVoiceEnvelopeState)->flag_13F0 =
        gSeVoiceEnvelopeState.envelopeContext->envelopeMode;
    seVoiceHeaderSetPlane((u8 *) &gSeVoiceEnvelopeState + 5200);
}

void seVoiceEnvelopeObjectsUpdate(void);
void seVoiceEnvelopeRowsRefresh(void);

void seVoiceEnvelopeUpdate(void) {
    SeVoiceEnvelopeState *envelopeState;
    WindowCursor *envelopeCursor;
    s32 gateWordOrWindowEnd;
    s32 windowStart;
    s32 envelopeStepLevel;
    s32 envelopeStepIndex;
    s32 envelopeMode;

    envelopeState = &gSeVoiceEnvelopeState;
    envelopeCursor = (WindowCursor *) ((u8 *) envelopeState + ENVELOPE_CURSOR_OFFSET);
    *(s32 *) ((u8 *) envelopeState + ENVELOPE_FLAG_OFFSET) = 0;
    envelopeState->envelopeContext->windowStart = 0;
    gateWordOrWindowEnd = D_00402858[0];
    if (!(gateWordOrWindowEnd & 1)) {
        counterRangeSnapshot(envelopeCursor);
    }
    gateWordOrWindowEnd = decodeCounterGetEnd(envelopeCursor);
    envelopeState->envelopeContext->windowEnd = gateWordOrWindowEnd;
    windowStart = decodeCounterGetStart(envelopeCursor);
    envelopeState->envelopeContext->windowStart = windowStart;
    envelopeStepIndex = envelopeState->envelopeContext->windowEnd + windowStart;
    envelopeMode = envelopeState->envelopeContext->envelopeMode;
    envelopeState->envelopeContext->envelopeStepIndex = envelopeStepIndex;
    envelopeStepLevel = envelopeState->envelopeContext->envelopeStepTable[envelopeStepIndex];
    envelopeState->envelopeContext->envelopeStepLevel = envelopeStepLevel;
    if (envelopeMode == 0) {
        seVoiceEnvelopeObjectsUpdate();
    } else {
        seVoiceEnvelopeRowsRefresh();
    }
    seVoiceEnvelopeObjectSetLevel(&gEnvelopeObject, gEnvelopeStateOfObject.envelopeContext->envelopeOutput);
}

void seVoiceEnvelopeRowDraw(EnvelopeObject *envelopeObject);
void seVoiceEnvelopeHeaderDraw(EnvelopeObject *envelopeObject);
void planeSineFadeDraw(s32 x, s32 y, s32 mode);
void xglFontFlush(void);

/* Draws the ten envelope rows of the first mode: each row is drawn, and when its step record flag is set a
 * sine fade marker is drawn beside it. The header plane is drawn last. */
void seVoiceEnvelopeRowsDraw(void) {
    EnvelopeObject *envelopeObject;
    u8 *envelopeRows;
    u8 **contextPointerSlot;
    u8 *envelopeContext;
    s32 stepRecordOffset;
    s32 rowOffset;
    s32 i;
    float markerOffsetY;

    envelopeRows = gSeVoiceEnvelopeObjects;
    contextPointerSlot = (u8 **) (envelopeRows - 528);
    envelopeObject = (EnvelopeObject *) envelopeRows;
    markerOffsetY = 2.0f;
    stepRecordOffset = 48;
    rowOffset = 0;
    i = 9;
    do {
        seVoiceEnvelopeRowDraw((EnvelopeObject *) ((u8 *) rowOffset + (u32) envelopeRows));
        rowOffset += 416;
        envelopeContext = *contextPointerSlot;
        if (*(s32 *) (envelopeContext + stepRecordOffset + 4) != 0) {
            planeSineFadeDraw((s32) envelopeObject->offset_x, (s32) (envelopeObject->offset_y + markerOffsetY), 1);
        }
        stepRecordOffset += 36;
        envelopeObject = (EnvelopeObject *) ((u8 *) envelopeObject + 416);
        i--;
    } while (i >= 0);
    xglFontFlush();
    seVoiceEnvelopeHeaderDraw(&gEnvelopeObject);
}

extern u8 D_00603AC0[2560];
void seVoiceHeaderSetPlane(void *host);
void fontQueueDepthTest(s32 enable);
void fontQueueRectTwoColors(void *rect, s32 colourA, s32 colourB, s32 flags);
u32 sineWaveValue32(void);
s32 planeHostGetSecondaryValue(u8 *host);
void scrollBarDraw(short *rect, s32 a, s32 b, s32 c);
void seVoiceHeaderDraw(u8 *p);

/* Draws the mode-1 step window: the ten rows with their markers, the two level bars in a blinking colour,
 * the limit bar when the limit is 11 or more, and the panel plane. */
void seVoiceEnvelopePanelDraw(void) {
    short rect[4];
    short rectB[4];
    SeVoiceEnvelopeState *envelopeState;
    float *panelOrigin;
    s32 windowStart;
    s32 windowEnd;
    s32 colorIndex;
    s32 rowY;
    s32 i;
    s32 recordIndex;
    s32 barLevel;
    s32 levelFifth;
    unsigned long long blinkAlpha;
    unsigned long long blinkColour;

    windowStart = decodeCounterGetStart(&gEnvelopeCursor.cursor);
    windowEnd = decodeCounterGetEnd(&gEnvelopeCursor.cursor);
    colorIndex = xglFontGetColorIndex();
    seVoiceHeaderDraw((u8 *) &gEnvelopeCursor + 52);
    rowY = 0;
    for (i = 0; i < 10; i++) {
        recordIndex = gEnvelopeStateOfCursor.envelopeContext->envelopeStepTable[windowStart + i];
        njStringDraw((u8 *) &gEnvelopeCursor + 308 + i * 256);
        if (gEnvelopeStateOfCursor.envelopeContext->stepRecords[recordIndex].hasMarker != 0) {
            if (i < gEnvelopeStateOfCursor.envelopeContext->limit_08) {
                planeSineFadeDraw((s32) seVoiceEnvelopeLayout[0], (s32) (seVoiceEnvelopeLayout[1] + 16.0f + (float) rowY), 1);
            }
        }
        rowY += 22;
    }
    envelopeState = &gSeVoiceEnvelopeState;
    fontQueueDepthTest(0);
    panelOrigin = seVoiceEnvelopeLayout;
    rect[0] = ((s32) panelOrigin[0] << 4) + 28664;
    levelFifth = ((SeVoiceStateTail *) envelopeState)->level_1444 / 5;
    rect[1] = ((s32) (panelOrigin[1] + (float) (windowEnd * 22) + 14.0f + 2.0f) << 4) + 29176;
    rect[3] = ((s32) (panelOrigin[1] + (float) (windowEnd * 22) + 14.0f + 2.0f + 22.0f) << 4) + 29176;
    rect[2] = ((s32) (panelOrigin[0] + (float) levelFifth) << 4) + 28664;
    xglFontSetColorIndex(0x00FFFFF0);
    blinkAlpha = ((sineWaveValue32() >> 1) & 0xff) + 42;
    blinkColour = (blinkAlpha << 24) | 0x00E3FF5F;
    fontQueueRectTwoColors(rect, 0x00E3FF5F, blinkColour, 257);
    barLevel = ((SeVoiceStateTail *) envelopeState)->level_1444;
    levelFifth = barLevel / 5;
    rect[2] = ((s32) (panelOrigin[0] + (float) barLevel) << 4) + 28664;
    rect[0] = ((s32) (panelOrigin[0] + (float) levelFifth) << 4) + 28664;
    blinkAlpha = ((sineWaveValue32() >> 1) & 0xff) + 42;
    blinkColour = (blinkAlpha << 24) | 0x00E3FF5F;
    fontQueueRectTwoColors(rect, blinkColour, 0x00E3FF5F, 257);
    xglFontSetColorIndex(colorIndex);
    if (envelopeState->envelopeContext->limit_08 >= 11) {
        s32 barRightX;
        s32 barLeftX;
        barRightX = (unsigned short) ((SeVoiceStateTail *) envelopeState)->level_1444 + (s32) panelOrigin[0];
        barLeftX = barRightX << 4;
        barLeftX += 28664;
        rectB[0] = barLeftX;
        rectB[1] = ((s32) panelOrigin[1] << 4) + 29176;
        rectB[2] = (barRightX << 4) + 28920;
        rectB[3] =
            ((s32) (panelOrigin[1] + (float) planeHostGetSecondaryValue((u8 *) envelopeState + 5200)) << 4) + 29176;
        xglFontFreeBuffer();
        scrollBarDraw(rectB, envelopeState->envelopeContext->limit_08, 10, windowStart);
    }
    seVoiceEnvelopeHeaderDraw((u8 *) envelopeState + 4688);
    xglFontFlush();
}

void seVoiceEnvelopeRowsDraw(void);
void seVoiceEnvelopePanelDraw(void);

void seVoiceEnvelopeUpdateByMode(void) {
    s32 envelopeMode;

    envelopeMode = gSeVoiceEnvelopeState.envelopeContext->envelopeMode;
    if (envelopeMode == 0) {
        seVoiceEnvelopeRowsDraw();
        return;
    }
    seVoiceEnvelopePanelDraw();
}

void seVoiceEnvelopeReadStep(void) {
    decodeCounterGetCount(&gEnvelopeCursor.cursor);
}

void njPlaneInit(void *element);

void seVoiceEnvelopeObjectInit(EnvelopeObject *envelopeObject)
{
  njPlaneInit(envelopeObject->plane_10);
  njPlaneInit(envelopeObject->plane_D0);
  envelopeObject->flag_198 = 0;
  envelopeObject->flag_199 = 0;
}

void counterObjectSetLimit(EnvelopeObject *envelopeObject, s32 limit) {
    if (limit != 0) {
        envelopeObject->limit_190 = limit;
    }
}

void seVoiceEnvelopeObjectSetLevel(EnvelopeObject *envelopeObject, s32 outputLevel) {
    envelopeObject->outputLevel = outputLevel;
}

extern const float seVoiceEnvelopePlaneOrigins[4];
void njPlaneSetOrigin(void *plane, float x, float y);
void njPlaneSetOffset(void *plane, float x, float y);
void njPlaneSetTintWord(void *plane, unsigned long long color);

/* Places one envelope row at (x, y): sets its offsets, the origins and offsets of its two planes, and their
 * tint word. */
void seVoiceEnvelopeObjectPlace(EnvelopeObject *envelopeObject, float x, float y) {
    const float *planeOrigins = seVoiceEnvelopePlaneOrigins;

    envelopeObject->offset_x = x;
    envelopeObject->offset_y = y;
    njPlaneSetOrigin(envelopeObject->plane_10, planeOrigins[0], planeOrigins[1]);
    njPlaneSetOrigin(envelopeObject->plane_D0, planeOrigins[2], planeOrigins[3]);
    njPlaneSetOffset(envelopeObject->plane_10, envelopeObject->offset_x, envelopeObject->offset_y);
    njPlaneSetOffset(envelopeObject->plane_D0, envelopeObject->offset_x + 152.0f, envelopeObject->offset_y);
    njPlaneSetTintWord(envelopeObject->plane_10, 0x73221E1D);
    njPlaneSetTintWord(envelopeObject->plane_D0, 0x73221E1D);
}

void seVoiceEnvelopeObjectSetFlagB(EnvelopeObject *envelopeObject, s8 flagValue) {
    envelopeObject->flag_199 = flagValue;
}

void seVoiceEnvelopeObjectSetFlagA(EnvelopeObject *envelopeObject, s8 flagValue) {
    envelopeObject->flag_198 = flagValue;
}

void njPlaneDrawBoxBlend(void *plane, s32 inset, u32 colour, u32 blendMode);
void njPlaneDrawDefault(void *plane, s32 level);
s32 xglFontDrawDigits(s32 x, s32 y, s32 value, s32 count);

/* Draws one envelope row: its bar box, the percent and limit texts, the row state colouring (flag_198)
 * and the output digits when flag_199 is clear. */
void seVoiceEnvelopeRowDraw(EnvelopeObject *envelopeObject) {
    u8 limitString[0x100];
    u8 percentString[0x100];
    short rect[4];
    s32 colourIndex;
    s32 rowState;

    colourIndex = xglFontGetColorIndex();
    rect[0] = (short) (((s32) ((float *) envelopeObject->plane_10)[0] << 4) + 28664);
    rect[1] = (short) (((s32) ((float *) envelopeObject->plane_10)[1] << 4) + 29176);
    rect[2] = (short) (((s32) (((float *) envelopeObject->plane_10)[0] + seVoiceEnvelopePlaneOrigins[0]) << 4) + 28664);
    rect[3] = (short) (((s32) (((float *) envelopeObject->plane_10)[1] + seVoiceEnvelopePlaneOrigins[1]) << 4) + 29176);
    njStringReset(percentString);
    njStringSetPosition(percentString, envelopeObject->offset_x + 194.0f, envelopeObject->offset_y + 1.0f);
    njStringSetFlags(percentString, 0xC);
    njStringSetCounter(percentString, (s32) "%");
    njStringReset(limitString);
    njStringSetPosition(limitString, envelopeObject->offset_x + 11.0f, envelopeObject->offset_y + 1.0f);
    njStringSetFlags(limitString, 4);
    njStringSetZoom(limitString, 15, 15);
    njStringSetCounter(limitString, envelopeObject->limit_190);
    njPlaneDrawBoxBlend(envelopeObject->plane_10, 0x22, 0x73312A29, 1);
    if (envelopeObject->flag_199 == 0) {
        njPlaneDrawDefault(envelopeObject->plane_D0, 0);
    }

    rowState = envelopeObject->flag_198;
    switch (rowState) {
    case 1:
        njStringSetTint(percentString, ((long) 0x8076 << 0x10) | 0x7B5D);
        njStringSetTint(limitString, ((long) 0x8076 << 0x10) | 0x7B5D);
        fontQueueDepthTest(0);
        xglFontSetColorIndex(0xFFFFF0);
        fontQueueRectTwoColors(rect, ((long) (((sineWaveValue32() >> 1) & 0xFF) + 10) << 24) | 0xE3FF5F,
                               0xE3FF5F, 257);
        fontQueueColorState(0x80767B5D);
        break;
    case 3:
        njStringSetTint(percentString, ((long) 0x8032 << 0x10) | 0x3232);
        njStringSetTint(limitString, ((long) 0x8032 << 0x10) | 0x3232);
        fontQueueDepthTest(0);
        xglFontSetColorIndex(0xFFFFF0);
        fontQueueRectTwoColors(rect, ((long) (((sineWaveValue32() >> 1) & 0xFF) + 10) << 24) | 0xE3FF5F,
                               0xE3FF5F, 257);
        fontQueueColorState(0x80323232);
        break;
    case 2:
        njStringSetTint(percentString, ((long) 0x8032 << 0x10) | 0x3232);
        njStringSetTint(limitString, ((long) 0x8032 << 0x10) | 0x3232);
        fontQueueColorState(0x80323232);
        break;
    case 0:
    default:
        njStringSetTint(percentString, ((long) 0x8065 << 0x10) | 0x6565);
        njStringSetTint(limitString, ((long) 0x8065 << 0x10) | 0x6565);
        fontQueueColorState(0x80656565);
        break;
    }

    if (envelopeObject->flag_199 == 0) {
        njStringDraw(percentString);
    }
    njStringDraw(limitString);
    xglFontFreeBuffer();
    xglFontSetColorIndex(0xFFFFF0);
    if (envelopeObject->flag_199 == 0) {
        xglFontDrawDigits((((s32) envelopeObject->offset_x << 4) + 31672) & 0xFFF8,
                          (((s32) envelopeObject->offset_y << 4) + 29224) & 0xFFF8,
                          envelopeObject->outputLevel, 16);
    }
    xglFontSetColorIndex(colourIndex);
}

void njPlaneSetTint(void *plane, float r, float g, float b);
void njPlaneSetLevel(void *plane, float level);
s32 xglFontDrawStringScaled(s32 x, s32 y, s32 channel, s32 scale);

/* Draws the header of an envelope object: its two planes, the percent label, the channel name and the
 * output digits. */
void seVoiceEnvelopeHeaderDraw(EnvelopeObject *envelopeObject) {
    u8 labelString[0x100];
    void *barPlaneLeft;
    void *barPlaneRight;
    const float *planeOrigins;
    s32 channel;

    planeOrigins = seVoiceEnvelopePlaneOrigins;
    barPlaneLeft = envelopeObject->plane_10;
    njPlaneInit(barPlaneLeft);
    barPlaneRight = envelopeObject->plane_D0;
    njPlaneInit(barPlaneRight);
    envelopeObject->offset_x = seVoiceEnvelopeLayout[22];
    envelopeObject->offset_y = seVoiceEnvelopeLayout[23];
    njPlaneSetOrigin(barPlaneLeft, planeOrigins[2], planeOrigins[3]);
    njPlaneSetOrigin(barPlaneRight, planeOrigins[2], planeOrigins[3]);
    njPlaneSetOffset(barPlaneLeft, envelopeObject->offset_x, envelopeObject->offset_y);
    njPlaneSetOffset(barPlaneRight, envelopeObject->offset_x + 71.0f, envelopeObject->offset_y);
    njPlaneSetTint(barPlaneLeft, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(barPlaneLeft, 115.0f);
    njPlaneSetTint(barPlaneRight, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel(barPlaneRight, 115.0f);
    njStringReset(labelString);
    njStringSetPosition(labelString, envelopeObject->offset_x + 113.0f, envelopeObject->offset_y);
    njStringSetFlags(labelString, 0xC);
    njStringSetCounter(labelString, (s32) "%");
    njStringSetTint(labelString, ((long) 0x8062 << 0x10) | 0x6262);
    njPlaneDrawBoxBlend(barPlaneLeft, 0x22, 0x73312A29, 1);
    njPlaneDrawDefault(barPlaneRight, 0);
    njStringDraw(labelString);
    xglFontFreeBuffer();
    xglFontSetColorIndex(0xFFFFF0);
    fontQueueColorState(-0x7FA9D1D3);
    channel = seGetChannelHandle(4);
    xglFontDrawStringScaled((((s32) envelopeObject->offset_x << 4) + 0x7088) & 0xFFF8,
                            (((s32) envelopeObject->offset_y << 4) + 0x7258) & 0xFFF8, channel, 0xE);
    fontQueueColorState(-0x7F9D9D9E);
    xglFontDrawDigits((((s32) envelopeObject->offset_x << 4) + 0x76D8) & 0xFFF8,
                      (((s32) envelopeObject->offset_y << 4) + 0x7228) & 0xFFF8, envelopeObject->outputLevel,
                      0x10);
}

extern u8 gSeVoiceEnvelopeStrings[512];
extern u8 gSeVoiceEnvelopeObjects[4160];
extern u8 D_00603AC0[2560];

const float seVoiceEnvelopePlaneOrigins[4] = {
    152.0f, 25.0f, 71.0f, 25.0f
};

const float D_0053E220[4] = {
    223.0f, 25.0f, 0.0f, 0.0f
};

float seVoiceEnvelopeLayout[24] = {
    32.0f, 47.0f, 32.0f, 72.0f, 32.0f, 97.0f, 32.0f, 122.0f,
    32.0f, 147.0f, 32.0f, 172.0f, 32.0f, 197.0f, 32.0f, 222.0f,
    32.0f, 247.0f, 32.0f, 272.0f, 16.0f, 47.0f, 113.0f, 346.0f
};

/* .bss, autobss: the uninitialized data of this file, in address order. */
static SeVoiceEnvelopeState gSeVoiceEnvelopeState;
