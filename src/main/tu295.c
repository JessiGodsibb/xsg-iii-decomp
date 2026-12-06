#include "common.h"

typedef int s32;

typedef long long s64;

typedef signed char s8;

typedef unsigned char u8;

typedef float f32;

int scratchBackdropPacket[8] = { 32769, 268435456, 14, 0, 0, 0, 76, 0 };

s32 gScratchBatchPending[1] = { 0 };

char D_005508A0[4] = "Rat";

unsigned char D_005508A8[4] = "inv";

extern s32 gScratchBatchPending[];

/* Record passed to scratchWindowLoadRecord: value at 0x10, two flag bytes at 0xA8 and 0xA9. */
struct ScratchSourceWindow {
    unsigned int flags0;
    u8 unk_04[0xC];
    s64 loadedValue;
    u8 unk_18[0x90];
    u8 flagA;
    u8 flagB;
};

/* Block at gScratchWindows - 0x30 that scratchWindowLoadRecord fills from a record. */
struct ScratchHeaderWindow {
    u8 hasPreviousScratch;
    u8 unk_01[0x17];
    s64 loadedValue;
    u8 unk_20[0x28];
    s8 flagA;
    s8 flagB;
    u8 unk_4A[2];
    void *loadedFrom;
};

void scratchBatchPendingClear(void) {
    gScratchBatchPending[0] = 0;
}

union ScratchQuadWord {
    s64 whole;
};

enum ScratchGsReg {
    SCRATCH_GS_REG_PRIM = 0x00,
    SCRATCH_GS_REG_RGBAQ = 0x01,
    SCRATCH_GS_REG_UV = 0x03,
    SCRATCH_GS_REG_XYZF2 = 0x04,
    SCRATCH_GS_REG_TEX0_1 = 0x06,
    SCRATCH_GS_REG_XYZ3 = 0x0C,
    SCRATCH_GS_REG_TEX1_1 = 0x14,
    SCRATCH_GS_REG_SCISSOR_1 = 0x40,
    SCRATCH_GS_REG_ALPHA_1 = 0x42,
    SCRATCH_GS_REG_TEST_1 = 0x47,
    SCRATCH_GS_REG_FRAME_1 = 0x4C,
    SCRATCH_GS_REG_FOGCOL = 0x3D,
    SCRATCH_GIF_AD = 0x0E
};

void scratchTextRecordQueue();
void scratchBatchAppendText(void *gifQuads, s32 *gifQuadCount);

/*
 * Appends the header quads of a scratch batch to the GIF packet at *count:
 * an A+D quad, the GS_SCISSOR_1 quad, the GS_TEX1_1 quad, then either the
 * pending batch (scratchBatchAppendText) or a GS_TEST_1 quad. Then scratchTextRecordQueue writes
 * textStep and the batch is marked pending.
 */
void scratchBatchAppendHeader(void *quads, s32 *gifQuadCount, void *textStep) {
    union ScratchQuadWord *quadWords = (union ScratchQuadWord *) quads;

    quadWords[2 * *gifQuadCount + 1].whole = 0xE;
    quadWords[2 * *gifQuadCount].whole = 0x1000000000008000LL;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = 0x40; /* GS_SCISSOR_1 */
    quadWords[2 * *gifQuadCount].whole = 0x01BF000001FF0000LL;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = 0x14; /* GS_TEX1_1 */
    quadWords[2 * *gifQuadCount].whole = 0;
    *gifQuadCount = *gifQuadCount + 1;

    if (gScratchBatchPending[0]) {
        scratchBatchAppendText(quads, gifQuadCount);
    } else {
        quadWords[2 * *gifQuadCount + 1].whole = 0x47; /* GS_TEST_1 */
        quadWords[2 * *gifQuadCount].whole = 0x30000;
        *gifQuadCount = *gifQuadCount + 1;
    }

    scratchTextRecordQueue(quads, gifQuadCount, textStep);
    gScratchBatchPending[0] = 1;
}

typedef struct ScratchWindow {
    u8 unk_00[0x10];
    u8 pendingScratch[0x10];                   /* +0x10 */
    u8 previousScratch[0x10];                      /* +0x20 */
} ScratchWindow;

extern ScratchWindow gScratchWindows[];
void xglFontPrint(s32 x, s32 y, s32 color, const char *text);
void xglFontPrintExtFunc(s32 mode, void *callback, s32 data);
void scratchFontBackdropPacket(s32 *packetSlot);

/*
 * Prints the scratch header text in white at the header position (flagA, flagB).
 * With a highlight, the text line is raised 25 and the highlight is printed on
 * the header line. scratchFontBackdropPacket is the font-print callback that sends the
 * backdrop packet.
 */
void scratchHeaderPrintText(const char *text, const char *highlight) {
    struct ScratchHeaderWindow *headerWindow = (struct ScratchHeaderWindow *) &gScratchWindows[-1];
    float lineY = headerWindow->flagB;

    if (highlight != 0) {
        lineY += 25.0f;
    }
    xglFontPrintExtFunc(0, scratchFontBackdropPacket, 0);
    xglFontPrint(headerWindow->flagA, (s32) lineY, 0xFFFFFF, text);
    if (highlight != 0) {
        lineY -= 25.0f;
        xglFontPrint(headerWindow->flagA, (s32) lineY, 0xFFFFFF, highlight);
    }
}

extern unsigned short movieBackdropBasePage[];
void sceVif1PkAddDirectDataN(s32 packet, void *data, unsigned int qwc);

/*
 * Font-print callback: writes the movie backdrop base page into the third
 * qword of the scratchBackdropPacket packet template and sends two qwords as VIF direct data.
 */
void scratchFontBackdropPacket(s32 *packetSlot) {
    s64 *packetData = (s64 *) scratchBackdropPacket;

    packetData[2] = movieBackdropBasePage[0] | 0xFF00000000080000LL;
    sceVif1PkAddDirectDataN(*packetSlot, packetData, 2);
}

void xglPacketScratchFlush(void);
void xglPacketScratchGetBatch(void **quadsOut, s32 **countOut);
void xglPacketScratchAddQuad(s64 high, s64 low);
void xglPacketScratchBegin(void);

void scratchBatchFlushIfPending(void)
{
  void *quadsOut;
  s32 *quadBatchCountOut;
  if (gScratchBatchPending[0] != 0)
  {
    xglPacketScratchBegin();
    xglPacketScratchGetBatch(&quadsOut, &quadBatchCountOut);
    xglPacketScratchAddQuad(0xE, ((0x10000000LL) << 0x20) | 0x8000);
    xglPacketScratchAddQuad(0x14, 0);
    scratchBatchAppendText(quadsOut, quadBatchCountOut);
    xglPacketScratchFlush();
    gScratchBatchPending[0] = 0;
  }
}

struct ScratchPoint {
    f32 x;
    f32 y;
};

union ScratchPointPair {
    s64 bits;
    struct ScratchPoint point;
};

struct ScratchTextHeader {
    u8 hasPreviousScratch;
    u8 scratchByte01;
    u8 unmodeled_02[0x16];
    s64 loadedValue;
    u8 unmodeled_20[0x10];
    union ScratchPointPair rectOutMin;     /* +0x30 */
    union ScratchPointPair rectOutMax;     /* +0x38 */
    union ScratchPointPair pendingScratch; /* +0x40 */
    s8 flagA;
    s8 flagB;
    u8 unk_4A[2];
    void *loadedFrom;
};

/* Texture block of the header: uv at +0x10 and the rect at +0x30 (the header's own rect pair is at +0x30 too). */
struct ScratchTexBlock {
    u8 unk_00[0x10];
    f32 uv[4]; /* +0x10 */
    u8 unk_20[0x10];
    f32 rect[4]; /* +0x30 */
};

static struct ScratchTextHeader D_0055ABF0;
unsigned long long gsMakeFrame(int framePage, int unusedFlag);
s64 gsFramePageTexture(int framePage, int tex_cc);
s64 __fixunssfdi(f32 value);
void singletonIdQuadWrite(void *quads, s32 *count);
struct ScratchFadeParams;
void scratchBatchAppendFade(void *gifQuads, s32 *gifQuadCount, struct ScratchFadeParams *fadeParams);

/*
 * Appends the textured sprite quads of the loaded scratch text header (frame,
 * texture, test/alpha, prim, rgbaq, scaled UV and rect pairs), then the
 * singletonIdQuadWrite quads, and the fade quads when the source window has flags0 bit 0x200.
 */
void scratchBatchAppendText(void *gifQuads, s32 *gifQuadCount) {
    union ScratchQuadWord *quadWords = (union ScratchQuadWord *) gifQuads;
    struct ScratchTexBlock *texHeader = (struct ScratchTexBlock *) &D_0055ABF0;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_TEX1_1;
    /* kept: vanishing store-back orders the quad-0 index load after the constant setup so quad-0/quad-1 keep their register order */
    {
        s32 *headerPtr = (s32 *) &D_0055ABF0;
        s32 headerWord = *headerPtr;
        *headerPtr = headerWord;
    }
    quadWords[2 * *gifQuadCount].whole = 0x60;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_FRAME_1;
    quadWords[2 * *gifQuadCount].whole = ((unsigned long long (*)(int framePage)) gsMakeFrame)(0);
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_TEX0_1;
    quadWords[2 * *gifQuadCount].whole = gsFramePageTexture(2, 1);
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_TEST_1;
    quadWords[2 * *gifQuadCount].whole = 0x3000D;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_ALPHA_1;
    quadWords[2 * *gifQuadCount].whole = ((s64) D_0055ABF0.scratchByte01 << 32) | 100;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_PRIM;
    quadWords[2 * *gifQuadCount].whole = 342;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_RGBAQ;
    quadWords[2 * *gifQuadCount].whole = 0x80808080;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_UV;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole =
            __fixunssfdi(texHeader->uv[0] * 16.0f) | (__fixunssfdi(texHeader->uv[1] * 16.0f) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_XYZ3;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(D_0055ABF0.rectOutMin.point.x) |
                      (__fixunssfdi(D_0055ABF0.rectOutMin.point.y) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_UV;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole =
            __fixunssfdi(texHeader->uv[2] * 16.0f) | (__fixunssfdi(texHeader->uv[3] * 16.0f) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_XYZF2;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(D_0055ABF0.rectOutMax.point.x) |
                      (__fixunssfdi(D_0055ABF0.rectOutMax.point.y) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    singletonIdQuadWrite(gifQuads, gifQuadCount);

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_TEST_1;
    quadWords[2 * *gifQuadCount].whole = 0x30000;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_ALPHA_1;
    quadWords[2 * *gifQuadCount].whole = 68;
    *gifQuadCount = *gifQuadCount + 1;

    if (((struct ScratchSourceWindow *) D_0055ABF0.loadedFrom)->flags0 & 0x200) {
        scratchBatchAppendFade(gifQuads, gifQuadCount, D_0055ABF0.loadedFrom);
    }
}

struct ScratchRectRecord {
    unsigned int flags0;
    u8 unmodeled_04[0xC];
    s64 loadedValue;
    u8 unk_18[0x8];
    union ScratchPointPair rectMin; /* +0x20 */
    union ScratchPointPair rectMax; /* +0x28 */
    u8 unmodeled_30[0x4];
    f32 amplitude;          /* +0x34 */
    f32 progress;           /* +0x38 */
    unsigned int phaseBits; /* +0x3C */
    u8 unmodeled_40[0x4];
    unsigned int flags44; /* +0x44 */
    u8 unmodeled_48[0x48];
    f32 f90; /* +0x90 */
    f32 f94; /* +0x94 */
    u8 unmodeled_98[0x8];
    f32 fA0; /* +0xA0 */
    u8 unmodeled_A4[0x4];
    u8 flagA;
    u8 flagB;
};

typedef struct ScratchWindowRects {
    union ScratchPointPair rectOutMin; /* +0x00 */
    union ScratchPointPair rectOutMax; /* +0x08 */
    u8 pendingScratch[0x10];           /* +0x10 */
    u8 previousScratch[0x10];          /* +0x20 */
} ScratchWindowRects;

void xglStudioSetActiveCameraMatrices(void);
s32 xglProjectPointToGsScreen(f32 *outX, f32 *outY, const struct Vector4 *vertex);
void scratchWindowLoadRecord(struct ScratchSourceWindow *sourceWindow);

static inline int gsPrimitiveX(int x) {
    x <<= 4;
    x += 0x7000;
    return x;
}

static inline int gsPrimitiveY(int y) {
    y <<= 4;
    y += 0x7200;
    return y;
}

struct ScratchCentre {
    s64 align8[0];
    f32 x;
    f32 y;
};

/*
 * Fills the header block D_0055ABF0 from a rect record. flags44 bit 0x20 sets
 * hasPreviousScratch and the pending point (projected by xglProjectPointToGsScreen, or from
 * f90/f94 through gsPrimitive when flags44 bit 0x400 is set). flags0 bits 1 and
 * 2 select either the plain rect copy or the rect lerp about the centre by
 * progress. The phase amplitude byte is written in both cases, then the record
 * is loaded through scratchWindowLoadRecord.
 */
void scratchWindowRectsSet(struct ScratchRectRecord *rectRecord, f32 progress) {
    struct ScratchTextHeader *headerWindow;
    struct ScratchCentre centre;
    f32 phaseAmount;
    f32 scratchScale;
    s32 phaseTopBits;
    unsigned int phaseBits;

    struct ScratchTextHeader *headerRects = &D_0055ABF0;

    memset(headerRects, 0, 0x50);
    if (rectRecord->flags44 & 0x20) {
        headerRects->hasPreviousScratch = 1;
        if (rectRecord->flags44 & 0x400) {
            headerRects->pendingScratch.point.x = (f32) gsPrimitiveX((s32) rectRecord->f90);
            headerRects->pendingScratch.point.y = (f32) gsPrimitiveY((s32) rectRecord->f94);
        } else {
            xglStudioSetActiveCameraMatrices();
            if (xglProjectPointToGsScreen(&headerRects->pendingScratch.point.x, &headerRects->pendingScratch.point.y,
                              &rectRecord->f90) == 0) {
                headerRects->hasPreviousScratch = 0;
            }
        }
    }
    if (!(rectRecord->flags0 & 6)) {
        ((ScratchWindowRects *) &gScratchWindows)[0].rectOutMin = rectRecord->rectMin;
        ((ScratchWindowRects *) &gScratchWindows)[0].rectOutMax.bits = rectRecord->rectMax.bits;
        headerWindow = (struct ScratchTextHeader *) &gScratchWindows[-1];
        {
            unsigned int phaseBitsValue = rectRecord->phaseBits;
            s32 phaseSignedHigh = phaseBitsValue >> 24;
            if (phaseSignedHigh >= 0) {
                phaseAmount = (f32) phaseSignedHigh;
            } else {
                phaseAmount = (f32) (s32) ((phaseSignedHigh & 1) | (phaseBitsValue >> 25));
                phaseAmount = phaseAmount + phaseAmount;
            }
        }
        scratchScale = phaseAmount * rectRecord->amplitude;
        headerWindow->scratchByte01 = (unsigned int) scratchScale;
    } else {
        if (rectRecord->flags44 & 0x20) {
            {
                struct ScratchTextHeader *pendingHeader = &D_0055ABF0;
                centre = *(struct ScratchCentre *) &pendingHeader->pendingScratch;
            }
        } else {
            centre.x = (rectRecord->rectMax.point.x + rectRecord->rectMin.point.x) * 0.5f;
            centre.y = (rectRecord->rectMax.point.y + rectRecord->rectMin.point.y) * 0.5f;
        }
        {
            struct ScratchTextHeader *outHeaderRects = &D_0055ABF0;
            phaseBits = rectRecord->phaseBits;
            phaseTopBits = phaseBits >> 24;
            outHeaderRects->rectOutMin.point.x = (rectRecord->rectMin.point.x - centre.x) * rectRecord->progress + centre.x;
            outHeaderRects->rectOutMin.point.y = (rectRecord->rectMin.point.y - centre.y) * rectRecord->progress + centre.y;
            outHeaderRects->rectOutMax.point.x = (rectRecord->rectMax.point.x - centre.x) * rectRecord->progress + centre.x;
            outHeaderRects->rectOutMax.point.y = (rectRecord->rectMax.point.y - centre.y) * rectRecord->progress + centre.y;
            if (phaseTopBits >= 0) {
                phaseAmount = (f32) phaseTopBits;
            } else {
                phaseAmount = (f32) (s32) ((phaseTopBits & 1) | (phaseBits >> 25));
                phaseAmount = phaseAmount + phaseAmount;
            }
            scratchScale = phaseAmount * rectRecord->amplitude * progress;
            outHeaderRects->scratchByte01 = (unsigned int) scratchScale;
        }
    }
    scratchWindowLoadRecord(rectRecord);
}

struct ScratchSineRecord {
    u8 unk_00[0x10];
    s64 loadedValue;
    u8 unk_18[0x8];
    f32 f20;
    f32 f24;
    f32 f28;
    f32 f2C;
    u8 unk_30[0x4];
    f32 f34;
    u8 unk_38[0x4];
    unsigned int phaseBits;
    u8 unk_40[0x68];
    u8 flagA;
    u8 flagB;
};

struct ScratchTextHeaderRects {
    u8 hasPreviousScratch;
    u8 scratchByte01;
    u8 unk_02[0x16];
    s64 loadedValue;
    u8 unk_20[0x10];
    f32 h30;
    f32 h34;
    f32 h38;
    f32 h3C;
    u8 unk_40[0x8];
    s8 flagA;
    s8 flagB;
    u8 unk_4A[2];
    void *loadedFrom;
};

float sinf(float);
void scratchWindowRectSineSet(struct ScratchSineRecord *sineRecord, s32 spanTrim, f32 progress);

/*
 * Sets the four header rects from the sineRecord's f20..f2C around its centre; the
 * half span is trimmed by spanTrim and scaled by sin(progress * 3.14 - 1.57). The scratch
 * amount is written only once progress reaches 0.5. Then the sineRecord is loaded.
 */
void scratchWindowRectSineSet(struct ScratchSineRecord *sineRecord, s32 spanTrim, f32 progress) {
    struct ScratchTextHeaderRects *headerWindow = (struct ScratchTextHeaderRects *) &gScratchWindows[-1];
    f32 halfSpanWidth;
    f32 sine;
    f32 center;
    f32 sineOffset;
    f32 scratchAmount;

    memset(headerWindow, 0, 0x50);
    halfSpanWidth = ((sineRecord->f2C - sineRecord->f24) - (f32) spanTrim) * 0.5f;
    sine = sinf(progress * 3.14f - 1.57f);
    center = sineRecord->f2C - halfSpanWidth;
    sineOffset = halfSpanWidth * sine;
    headerWindow->h30 = sineRecord->f20;
    headerWindow->h38 = sineRecord->f28;
    headerWindow->h34 = center - sineOffset;
    headerWindow->h3C = center + sineOffset;
    if (progress >= 0.5f) {
        scratchAmount = (f32) (sineRecord->phaseBits >> 24) * sineRecord->f34 * sine;
        headerWindow->scratchByte01 = (u8) (unsigned int) scratchAmount;
    } else {
        headerWindow->scratchByte01 = 0;
    }
    scratchWindowLoadRecord(sineRecord);
}

void cameraWaveScreenMapSet(void *dest, void *source);
void cameraWaveScreenToWave(void *first, void *second);

void scratchWindowLoadRecord(struct ScratchSourceWindow *sourceWindow)
{
  s64 loadedValue;
  struct ScratchHeaderWindow *headerWindow;
  cameraWaveScreenMapSet(gScratchWindows, &sourceWindow->loadedValue);
  headerWindow = (struct ScratchHeaderWindow *) &gScratchWindows[-1];
  memset(&gScratchWindows[-1].pendingScratch, 0, 0x10);
  loadedValue = sourceWindow->loadedValue;
  headerWindow->loadedValue = loadedValue;
  if (headerWindow->hasPreviousScratch != 0)
  {
    cameraWaveScreenToWave(&gScratchWindows[-1].previousScratch, &gScratchWindows[0].pendingScratch);
  }
  headerWindow->flagA = sourceWindow->flagA;
  headerWindow->flagB = sourceWindow->flagB;
  headerWindow->loadedFrom = sourceWindow;
}

/* One GS queue qword: the data word, then the register address word. */
typedef union GifRecord {
    struct {
        unsigned long long value;
        unsigned long long reg;
    } fields;
    unsigned long long words[2];
} GifRecord;

struct ScratchQueueRecord {
    unsigned int flags0;
    u8 unmodeled_04[0x34];
    f32 progress;           /* +0x38 */
    unsigned int phaseBits; /* +0x3C */
    u8 unmodeled_40[0x60];
    f32 fA0; /* +0xA0 */
    u8 unmodeled_A4[0x3];
    u8 mode; /* +0xA7 */
};

void singletonIdBoxWrite(void *queue, s32 *queueCount, u8 *pending, u8 *previous, unsigned int phaseBits);
void slotFloatSet(s32 slotNumber, f32 value);
struct ScratchExpandRecord;
void scratchWindowRectExpandSet(struct ScratchExpandRecord *expandRecord, f32 progress);

/*
 * Writes one scratch text record into the GIF queue: first the shape update
 * chosen by flags0 (scratchWindowRectSineSet, scratchWindowRectExpandSet, slotFloatSet or scratchWindowRectsSet),
 * then the fixed register pairs (regs 0x14, 0x4C from gsMakeFrame(2), 0x00, 0x01,
 * 0x0C, 0x04) and singletonIdBoxWrite for the pending and previous scratch points.
 */
void scratchTextRecordQueue(GifRecord *packetQueue, s32 *queueCount, struct ScratchQueueRecord *queueRecord) {
    if (queueRecord->flags0 & 0x10) {
        if (queueRecord->fA0 < 0.5f) {
            scratchWindowRectSineSet((struct ScratchSineRecord *) queueRecord, queueRecord->mode, 1.0f - queueRecord->fA0);
        } else {
            scratchWindowRectSineSet((struct ScratchSineRecord *) queueRecord, 0, queueRecord->fA0);
        }
    } else if (queueRecord->flags0 & 6) {
        if (queueRecord->flags0 & 0x40) {
            scratchWindowRectExpandSet((struct ScratchExpandRecord *) queueRecord, queueRecord->progress);
        } else if (queueRecord->flags0 & 0x20) {
            slotFloatSet((s32) queueRecord, queueRecord->progress);
        } else {
            scratchWindowRectsSet((struct ScratchRectRecord *) queueRecord, queueRecord->progress);
        }
    } else {
        scratchWindowRectsSet((struct ScratchRectRecord *) queueRecord, 1.0f);
    }

    packetQueue[*queueCount].words[1] = 20;
    packetQueue[*queueCount].words[0] = 0;
    (*queueCount)++;
    packetQueue[*queueCount].words[1] = 76;
    packetQueue[*queueCount].words[0] = ((unsigned long long (*)(int framePage)) gsMakeFrame)(2);
    (*queueCount)++;
    packetQueue[*queueCount].words[1] = 0;
    packetQueue[*queueCount].words[0] = 6;
    (*queueCount)++;
    packetQueue[*queueCount].words[1] = 1;
    packetQueue[*queueCount].words[0] = 0;
    (*queueCount)++;
    packetQueue[*queueCount].words[1] = 12;
    packetQueue[*queueCount].words[0] = 0x71b06fb0;
    (*queueCount)++;
    packetQueue[*queueCount].words[1] = 4;
    packetQueue[*queueCount].words[0] = 0x8e009000ULL;
    (*queueCount)++;

    {
        /* kept: +0x10 and +0x20 are the pending and previous scratch bytes of the same block; typed gScratchWindows fields are NOTSTRICT */
        u8 *headerRects = &D_0055ABF0.hasPreviousScratch;

        singletonIdBoxWrite(packetQueue, queueCount, headerRects + 0x10, headerRects[0] ? headerRects + 0x20 : 0, queueRecord->phaseBits);
    }
}

struct ScratchFadeParams {
    u8 unmodeled_00[0x34];
    f32 scale; /* +0x34 */
    u8 unmodeled_38[0x4];
    unsigned int colour; /* +0x3C: the three fog channels, one per byte */
    u8 unmodeled_40[0x6A];
    s8 fadeTime; /* +0xAA */
};

static inline struct ScratchTexBlock *scratchTexBlock(void) {
    return (struct ScratchTexBlock *) &D_0055ABF0;
}

f32 cameraCurveEaseInOut(s32 value);

/* One fog channel: the byte already shifted left by 8, eased and mapped to 64..255. */
static inline unsigned int scratchFogChannel(s32 channelShifted) {
    return (unsigned int) (cameraCurveEaseInOut(channelShifted) * 192.0f) + 64;
}

/*
 * Appends the fade quads: the fog colour from the three channels of fadeParams->colour,
 * the alpha and the inset from the fade progress (1 - fadeTime / 12), and the four
 * UV and rect pairs of the scratch texture block.
 */
void scratchBatchAppendFade(void *gifQuads, s32 *gifQuadCount, struct ScratchFadeParams *fadeParams) {
    union ScratchQuadWord *quadWords = (union ScratchQuadWord *) gifQuads;
    f32 fade;
    unsigned int alpha;
    unsigned int colour;
    unsigned int red;
    unsigned int green;
    unsigned int blue;

    fade = 1.0f - fadeParams->fadeTime / 12.0f;
    alpha = (unsigned int) (fade * 96.0f * fadeParams->scale);
    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_TEX0_1;
    fade = 1.0f - fade * fade;
    fade = fade * 240.0f;
    quadWords[2 * *gifQuadCount].whole = gsFramePageTexture(2, 1);
    *gifQuadCount = *gifQuadCount + 1;

    colour = fadeParams->colour;
    green = colour & 0xff00;
    blue = (colour >> 8) & 0xff00;
    red = scratchFogChannel((colour & 0xff) << 8);
    green = scratchFogChannel(green);
    blue = scratchFogChannel(blue);
    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_FOGCOL;
    if (red >= 256) {
        red = 255;
    }
    if (green >= 256) {
        green = 255;
    }
    if (blue >= 256) {
        blue = 255;
    }
    quadWords[2 * *gifQuadCount].whole = (blue << 16) | (green << 8) | red;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_PRIM;
    quadWords[2 * *gifQuadCount].whole = 382;
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_RGBAQ;
    quadWords[2 * *gifQuadCount].whole = (unsigned int) (alpha << 24);
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_UV;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(scratchTexBlock()->uv[0] * 16.0f) |
                      (__fixunssfdi(scratchTexBlock()->uv[1] * 16.0f) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_XYZ3;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(scratchTexBlock()->rect[0] - fade) |
                      (__fixunssfdi(scratchTexBlock()->rect[1] - fade) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_UV;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(scratchTexBlock()->uv[2] * 16.0f) |
                      (__fixunssfdi(scratchTexBlock()->uv[3] * 16.0f) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_XYZF2;
    {
        union ScratchQuadWord *slot = (union ScratchQuadWord *) ((s32) (*gifQuadCount << 4) + (s32) quadWords);
        slot->whole = __fixunssfdi(scratchTexBlock()->rect[2] + fade) |
                      (__fixunssfdi(scratchTexBlock()->rect[3] + fade) << 16);
    }
    *gifQuadCount = *gifQuadCount + 1;

    quadWords[2 * *gifQuadCount + 1].whole = SCRATCH_GS_REG_FOGCOL;
    quadWords[2 * *gifQuadCount].whole = SCRATCH_GS_REG_PRIM;
    *gifQuadCount = *gifQuadCount + 1;
}

struct ScratchExpandRecord {
    unsigned int flags0;
    u8 unk_04[0xC];
    s64 loadedValue;
    u8 unk_18[0x8];
    f32 rectX0; /* +0x20 */
    f32 rectY0;
    f32 rectX1;
    f32 rectY1; /* +0x2C */
    u8 unk_30[0x4];
    f32 amplitude;          /* +0x34 */
    f32 progress;           /* +0x38 */
    unsigned int phaseBits; /* +0x3C */
    u8 unk_40[0x4];
    unsigned int flags44; /* +0x44 */
    u8 unk_48[0x48];
    f32 f90; /* +0x90 */
    f32 f94; /* +0x94 */
    u8 unk_98[8];
    f32 f_A0;
    u8 unk_A4[3];
    u8 modeA7;
    u8 flagA;
    u8 flagB;
};

struct ScratchTextHeaderExpand {
    u8 hasPreviousScratch;
    u8 scratchByte01;
    u8 unk_02[0x16];
    s64 loadedValue;
    u8 unk_20[0x10];
    f32 rectOutX0; /* +0x30 */
    f32 rectOutY0;
    f32 rectOutX1;
    f32 rectOutY1; /* +0x3C */
    f32 h40;
    f32 h44;
    s8 flagA;
    s8 flagB;
    u8 unk_4A[2];
    void *loadedFrom;
};

/*
 * Expands the header rect outwards by an offset that shrinks as progress grows
 * ((1 - progress)^2 * 640), writes the scratch byte from the phase amplitude,
 * then loads the record.
 */
void scratchWindowRectExpandSet(struct ScratchExpandRecord *expandRecord, f32 progress) {
    struct ScratchTextHeaderExpand *headerRects = &D_0055ABF0;
    unsigned int phaseBits;
    s32 phaseLow7;
    s32 phaseTopBits;
    f32 phaseScale;
    f32 scratchAmount;
    f32 rectInflate;
    s32 phaseAmountBits;

    memset(headerRects, 0, 0x50);
    phaseBits = expandRecord->phaseBits;
    phaseTopBits = phaseBits >> 24;
    if (phaseTopBits >= 0) {
        phaseScale = (f32) phaseTopBits;
    } else {
        phaseLow7 = phaseBits >> 25;
        phaseAmountBits = phaseTopBits & 1;
        phaseAmountBits |= phaseLow7;
        phaseScale = (f32) phaseAmountBits;
        phaseScale = phaseScale * 2.0f;
    }
    scratchAmount = phaseScale * expandRecord->progress * expandRecord->progress * expandRecord->amplitude;
    headerRects->scratchByte01 = (s8) (unsigned int) scratchAmount;
    rectInflate = 1.0f - expandRecord->progress;
    rectInflate = rectInflate * rectInflate;
    rectInflate = rectInflate * 640.0f;
    /* kept: the rect stores go through the global view; a headerRects pointer changes the emitted order */
    (*(struct ScratchTextHeaderExpand *) &D_0055ABF0).rectOutX0 = expandRecord->rectX0 - rectInflate;
    (*(struct ScratchTextHeaderExpand *) &D_0055ABF0).rectOutY0 = expandRecord->rectY0 - rectInflate;
    (*(struct ScratchTextHeaderExpand *) &D_0055ABF0).rectOutX1 = expandRecord->rectX1 + rectInflate;
    (*(struct ScratchTextHeaderExpand *) &D_0055ABF0).rectOutY1 = expandRecord->rectY1 + rectInflate;
    scratchWindowLoadRecord(expandRecord);
}

void slotFloatSet(s32 slotNumber, f32 value) {
    scratchWindowRectSineSet(slotNumber, 0, value);
}

void scratchEmptyHook(void) {

}

/* .bss, autobss: the uninitialized data of this file, in address order. */
static struct ScratchTextHeader D_0055ABF0;
