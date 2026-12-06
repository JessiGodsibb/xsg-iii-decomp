#include "common.h"
#include "gs.h"

typedef long long s64;

typedef struct SingletonPacketWords {
    unsigned long doublewords[30];
} SingletonPacketWords;

typedef union SingletonPacketUnion {
    SingletonPacketWords p;
    unsigned long rawDoublewords[30];
} SingletonPacketUnion;

extern unsigned long gSingletonFrameTemplate[30];
s64 gsMakeFrame(s32);
s64 gsFramePageTexture(s32, s32);
s64 __fixunssfdi(f32);

typedef struct SingletonFrameItem {
    u32 ownerFlags;
    u8 unmodeled_04[0x1C];
    f32 coords[4];
    u8 unmodeled_30[4];
    f32 scale;
    f32 animationProgress;
    u32 flags;
} SingletonFrameItem;

/* Writes one 15-quadword singleton frame of the item: the frame and texture settings, the colour from the item
 * flags and its progress, the four corners and the pulse-offset vertices. Advances *count by 15 quadwords. */
void singletonPulseFrameWrite(unsigned long *records, s32 *count, SingletonFrameItem *item) {
    f32 *coords = item->coords;
    f32 progress = item->animationProgress;
    f32 pulse = (0.5f - __builtin_fabsf(0.5f - progress)) * (coords[3] - coords[1]);
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 fade;
    f32 pixelScale;
    f32 offset;
    u32 flags;
    s64 packedX;
    s64 packedY;
    s64 packedZ;
    s64 packedW;

    if (item->ownerFlags & 2) {
        fade = progress;
    } else {
        fade = 1.0f - progress;
    }
    offset = fade * 15.0f;
    gSingletonFrameTemplate[4] = gsMakeFrame(0);
    gSingletonFrameTemplate[6] = gsFramePageTexture(2, 1);
    flags = item->flags;
    gSingletonFrameTemplate[10] = ((s32) ((f32) (flags >> 24) * item->scale * item->animationProgress) << 24) | 0x808080;
    gSingletonFrameTemplate[20] = ((s32) ((f32) (item->flags >> 24) * item->scale * (1.0f - fade)) << 24) | 0x808080;
    pixelScale = 16.0f;
    x = coords[0];
    packedX = __fixunssfdi(x * pixelScale);
    y = coords[1];
    packedY = __fixunssfdi(y * pixelScale);
    gSingletonFrameTemplate[22] = packedX | (packedY << 16);
    gSingletonFrameTemplate[12] = packedX | (packedY << 16);
    z = coords[2];
    packedZ = __fixunssfdi(z * pixelScale);
    w = coords[3];
    packedW = __fixunssfdi(w * pixelScale);
    gSingletonFrameTemplate[26] = packedZ | (packedW << 16);
    gSingletonFrameTemplate[16] = packedZ | (packedW << 16);
    gSingletonFrameTemplate[14] = (s64) ((((s32) x) << 4) + 0x7000) | ((s64) ((((s32) (y + pulse)) << 4) + 0x7200) << 16) |
                     0xFFFFFFFF00000000ULL;
    gSingletonFrameTemplate[18] = (s64) ((((s32) z) << 4) + 0x7000) | ((s64) ((((s32) (w - pulse)) << 4) + 0x7200) << 16) |
                     0xFFFFFFFF00000000ULL;
    gSingletonFrameTemplate[24] = (s64) ((((s32) (x - offset)) << 4) + 0x7000) |
                     ((s64) ((((s32) (y - offset)) << 4) + 0x7200) << 16) | 0xFFFFFFFF00000000ULL;
    gSingletonFrameTemplate[28] = (s64) ((((s32) (z + offset)) << 4) + 0x7000) |
                     ((s64) ((((s32) (w + offset)) << 4) + 0x7200) << 16) | 0xFFFFFFFF00000000ULL;
    ((SingletonPacketUnion *) (records + *count * 2))->p = *(SingletonPacketWords *) gSingletonFrameTemplate;
    *count += 15;
}

extern unsigned long gSingletonInsetFrameTemplate[20];

typedef struct SingletonPacketWords20 {
    unsigned long doublewords[20];
} SingletonPacketWords20;

typedef union SingletonPacketUnion20 {
    SingletonPacketWords20 p;
    unsigned long rawDoublewords[20];
} SingletonPacketUnion20;

/* Writes one 15-quadword singleton frame of the item with the vertices pulled in by margin (20). Advances *count by 15. */
void singletonInsetFrameWrite(unsigned long *records, s32 *count, SingletonFrameItem *item) {
    f32 *coords = item->coords;
    f32 progress = item->animationProgress;
    f32 signedProgress = progress + progress - 1.0f;
    f32 pixelScale;
    f32 margin;
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    s64 retA;
    s64 retB;
    s64 retC;
    s64 retD;

    margin = 20.0f;
    gSingletonInsetFrameTemplate[4] = gsMakeFrame(0);
    gSingletonInsetFrameTemplate[6] = gsFramePageTexture(2, 1);
    gSingletonInsetFrameTemplate[10] = ((s32) ((f32) (item->flags >> 24) * signedProgress * item->scale) << 24) | 0x808080;
    pixelScale = 16.0f;
    x = coords[0];
    retA = __fixunssfdi(x * pixelScale);
    y = coords[1];
    retB = __fixunssfdi(y * pixelScale);
    gSingletonInsetFrameTemplate[12] = retA | (retB << 16);
    z = coords[2];
    retC = __fixunssfdi(z * pixelScale);
    w = coords[3];
    retD = __fixunssfdi((w - 1.0f) * pixelScale);
    gSingletonInsetFrameTemplate[16] = retC | (retD << 16);
    gSingletonInsetFrameTemplate[14] = (s64) ((((s32) (x - margin)) << 4) + 0x7000) |
                     ((s64) ((((s32) (y - margin)) << 4) + 0x7200) << 16) | 0xFFFFFFFF00000000ULL;
    gSingletonInsetFrameTemplate[18] = (s64) ((((s32) (z + margin)) << 4) + 0x7000) |
                     ((s64) ((((s32) (w + margin)) << 4) + 0x7200) << 16) | 0xFFFFFFFF00000000ULL;
    ((SingletonPacketUnion20 *) (records + *count * 2))->p = *(SingletonPacketWords20 *) gSingletonInsetFrameTemplate;
    *count += 15;
}

typedef int s32;

typedef float f32;

static s32 singletonFadePacketAppend(s32, s32, s64);

void movieFrameSetFade(s32 scratchQuads, s32 scratchQuadsUsed, f32 fadeAmount)
{
    singletonFadePacketAppend(scratchQuads, scratchQuadsUsed, __fixunssfdi(fadeAmount * 70.0f) << 0x18);
}

typedef struct FadePacketWords {
    unsigned long doublewords[14];
} FadePacketWords;

typedef union FadePacketUnion {
    FadePacketWords p;
    unsigned long rawDoublewords[14];
} FadePacketUnion;

extern unsigned long gSingletonFadeTemplate[14];

/* Writes the fade packet with the colour alpha taken from *fadeAmount (scaled by 105). */
void singletonFadePacketFromAmount(s32 packetOut, s32 recordsWritten, f32 *fadeAmount) {
    singletonFadePacketAppend(packetOut, recordsWritten, __fixunssfdi(*fadeAmount * 105.0f) << 0x18);
}

/* Appends the 7-quadword fade packet template gSingletonFadeTemplate at packetOut[*recordsWritten], colour word set to fadeColour. */
static s32 singletonFadePacketAppend(s32 packetOut, s32 recordsWritten, s64 fadeColour) {
    s32 *recordCount = (s32 *) recordsWritten;

    gSingletonFadeTemplate[8] = fadeColour;
    ((FadePacketUnion *) ((unsigned long *) packetOut + *recordCount * 2))->p = *(FadePacketWords *) gSingletonFadeTemplate;
    return *recordCount += 7;
}

extern u8 gFontBuffer[];
extern u8 gMovieActive;
void xglPacketTextureTrans(void *buffer);
struct XglTextureTransSet;
struct XglTextureTransSet *func_A9A9C0(void);
void xglTextureTransSetUpload(struct XglTextureTransSet *textureSet);

/* Prepares the singleton font texture for upload. Returns 0 when there is no font buffer, or no movie
 * texture while a movie is active; returns 1 otherwise. */
s32 singletonFontTexturePrepare(void) {
    void *texture = gFontBuffer;

    if (texture == 0) {
        return 0;
    }
    xglPacketTextureTrans(texture);
    if (gMovieActive != 0) {
        texture = func_A9A9C0();
        if (texture == 0) {
            return 0;
        }
        xglTextureTransSetUpload(texture);
    }
    return 1;
}

typedef union SingletonGifRecord {
    struct {
        u64 registerValue;
        u64 reg;
    } registerPair;
    u64 doublewords[2];
} SingletonGifRecord;

typedef struct SingletonScreenState {
    f32 offset[2];
    s32 mode;
} SingletonScreenState;

typedef struct SingletonIdPage {
    s32 originX;
    s32 originY;
    u16 clutOffset;
} SingletonIdPage;

typedef struct RgSingletonIdState {
    f32 corner[6][2];
    s32 uvAltA;
    s32 uvAltB;
    s32 visible;
    s32 colour;
    f32 wavePoint[4][4];
} RgSingletonIdState;

static RgSingletonIdState gSingletonIdState;
extern f32 gMovieParams[2];
extern unsigned long gSingletonIdPages[4];
extern unsigned short gFontClutBase[];
s32 rgSingletonIDTableGet(s32 row, s32 column);
void rgSingletonIDTableSet(s32 row, s32 column, s32 cellValue);
void rgSingletonIDTableRowAdd(s32 tableRow, s32 rowDelta);
void RgSingletonIDEntry(s32 id, void *idSource, s32 idKind);
void singletonIdOverlayWrite(SingletonGifRecord *records, s32 *count);
void cameraWavePointToScreen(f32 *screen, f32 *point);

/* Appends one GIF register write (data, register) and advances the record count. */
static inline void singletonGifPut(SingletonGifRecord *gifRecords, s32 *recordsWritten, u64 registerData, u64 reg) {
    gifRecords[*recordsWritten].registerPair.reg = reg;
    gifRecords[*recordsWritten].registerPair.registerValue = registerData;
    *recordsWritten += 1;
}

/* Draws one singleton ID box: sets the 4x4 ID table for rect with the page origin and the clut, writes
 * the GIF tag and the packed vertex pairs, then the ID entry and the visible-state overlay (singletonIdOverlayWrite). */
void singletonIdBoxWrite(SingletonGifRecord *gifRecords, s32 *recordsWritten, f32 *rect, void *idSource,
                   s32 idKind) {
    f32 width;
    f32 height;
    u16 clutBase;
    u32 clutPageOffset;
    u16 clutEnd;
    s32 column;
    s32 row;

    if (((SingletonScreenState *) gMovieParams)->mode == 0) {
        clutBase = gFontClutBase[0];
    } else {
        clutBase = gFontClutBase[1];
    }
    width = rect[2] - rect[0];
    height = rect[3] - rect[1];
    clutBase <<= 5;
    clutPageOffset = ((SingletonIdPage *) gSingletonIdPages)[((SingletonScreenState *) gMovieParams)->mode].clutOffset;
    clutEnd = clutBase + clutPageOffset;
    rgSingletonIDTableSet(0, 0, 0);
    rgSingletonIDTableSet(0, 1, 16);
    rgSingletonIDTableSet(0, 2, 32);
    rgSingletonIDTableSet(0, 3, 48);
    rgSingletonIDTableSet(1, 0, 0);
    rgSingletonIDTableSet(1, 1, 16);
    rgSingletonIDTableSet(1, 2, 32);
    rgSingletonIDTableSet(1, 3, 48);
    rgSingletonIDTableSet(2, 0, 0);
    rgSingletonIDTableSet(2, 1, 16);
    rgSingletonIDTableSet(2, 2, (s32) (width - 16.0f));
    rgSingletonIDTableSet(2, 3, (s32) width);
    rgSingletonIDTableSet(3, 0, 0);
    rgSingletonIDTableSet(3, 1, 16);
    rgSingletonIDTableSet(3, 2, (s32) (height - 16.0f));
    rgSingletonIDTableSet(3, 3, (s32) height);
    rgSingletonIDTableRowAdd(
        0, ((SingletonIdPage *) gSingletonIdPages)[((SingletonScreenState *) gMovieParams)->mode].originX);
    rgSingletonIDTableRowAdd(
        1, ((SingletonIdPage *) gSingletonIdPages)[((SingletonScreenState *) gMovieParams)->mode].originY);
    rgSingletonIDTableRowAdd(2, (s32) rect[0]);
    rgSingletonIDTableRowAdd(3, (s32) rect[1]);
    {
        u64 word = 0x29340000UL | clutBase | ((unsigned long) (clutEnd) << 37) | 0x2000000680000000UL;
        u64 tag = 6;
        gifRecords[*recordsWritten].registerPair.reg = tag;
        gifRecords[*recordsWritten].registerPair.registerValue = word;
        *recordsWritten += 1;
        tag = 278;
        gifRecords[*recordsWritten].registerPair.reg = 0;
        gifRecords[*recordsWritten].registerPair.registerValue = tag;
        *recordsWritten += 1;
    }
    singletonGifPut(gifRecords, recordsWritten, (u32) ((idKind & 0xFFFFFF) | 0x80000000), 1);
    for (row = 0; row < 3; row++) {
        for (column = 0; column < 3; column++) {
            gifRecords[*recordsWritten].registerPair.reg = 3;
            gifRecords[*recordsWritten].registerPair.registerValue =
                (rgSingletonIDTableGet(0, column) << 4) | ((u64) (rgSingletonIDTableGet(1, row) << 4) << 16);
            *recordsWritten += 1;
            gifRecords[*recordsWritten].registerPair.reg = 4;
            gifRecords[*recordsWritten].registerPair.registerValue =
                ((rgSingletonIDTableGet(2, column) << 4) + 0x7000) |
                ((u64) ((rgSingletonIDTableGet(3, row) << 4) + 0x7200) << 16);
            *recordsWritten += 1;
            gifRecords[*recordsWritten].registerPair.reg = 3;
            gifRecords[*recordsWritten].registerPair.registerValue =
                (rgSingletonIDTableGet(0, column + 1) << 4) |
                ((u64) (rgSingletonIDTableGet(1, row + 1) << 4) << 16);
            *recordsWritten += 1;
            gifRecords[*recordsWritten].registerPair.reg = 4;
            gifRecords[*recordsWritten].registerPair.registerValue =
                ((rgSingletonIDTableGet(2, column + 1) << 4) + 0x7000) |
                ((u64) ((rgSingletonIDTableGet(3, row + 1) << 4) + 0x7200) << 16);
            *recordsWritten += 1;
        }
    }
    RgSingletonIDEntry((s32) rect, idSource, idKind);
    if (gSingletonIdState.visible != 0) {
        singletonIdOverlayWrite(gifRecords, recordsWritten);
    }
}

/* Draws the singleton ID quad: four wave points mapped to screen, then the texture, colour, UV and
 * vertex records. */
void singletonIdQuadWrite(SingletonGifRecord *gifRecords, s32 *recordsWritten) {
    f32 topLeft[4];
    f32 bottomLeft[4];
    f32 topRight[4];
    f32 bottomRight[4];

    if (gSingletonIdState.visible != 0) {
        cameraWavePointToScreen(topLeft, gSingletonIdState.wavePoint[0]);
        cameraWavePointToScreen(bottomLeft, gSingletonIdState.wavePoint[2]);
        cameraWavePointToScreen(topRight, gSingletonIdState.wavePoint[1]);
        cameraWavePointToScreen(bottomRight, gSingletonIdState.wavePoint[3]);
        gifRecords[*recordsWritten].registerPair.reg = GS_TEX0_1;
        gifRecords[*recordsWritten].registerPair.registerValue =
            0x29340000UL | ((unsigned long) (gFontClutBase[0] << 5)) |
            ((unsigned long) ((gFontClutBase[0] << 5) + 936) << 37) | 0x2000000680000000UL;
        *recordsWritten += 1;
        singletonGifPut(gifRecords, recordsWritten, 0x15C, GS_PRIM);
        gifRecords[*recordsWritten].registerPair.reg = GS_RGBAQ;
        gifRecords[*recordsWritten].registerPair.registerValue =
            (u32) (gSingletonIdState.colour | 0x80000000);
        *recordsWritten += 1;
        if (gSingletonIdState.uvAltA == 0) {
            singletonGifPut(gifRecords, recordsWritten, 0x07902750, GS_UV);
        } else {
            singletonGifPut(gifRecords, recordsWritten, 0x07902830, GS_UV);
        }
        gifRecords[*recordsWritten].registerPair.reg = GS_XYZ3;
        gifRecords[*recordsWritten].registerPair.registerValue = GS_SET_XYZ(topLeft[0], topLeft[1], 0);
        *recordsWritten += 1;
        gifRecords[*recordsWritten].registerPair.reg = GS_XYZ3;
        gifRecords[*recordsWritten].registerPair.registerValue =
            GS_SET_XYZ(bottomRight[0], bottomRight[1], 0);
        *recordsWritten += 1;
        singletonGifPut(gifRecords, recordsWritten, 0x079027C0, GS_UV);
        gifRecords[*recordsWritten].registerPair.reg = GS_XYZF2;
        gifRecords[*recordsWritten].registerPair.registerValue = GS_SET_XYZ(topRight[0], topRight[1], 0);
        *recordsWritten += 1;
        if (gSingletonIdState.uvAltB == 0) {
            singletonGifPut(gifRecords, recordsWritten, 0x07902750, GS_UV);
        } else {
            singletonGifPut(gifRecords, recordsWritten, 0x07902830, GS_UV);
        }
        gifRecords[*recordsWritten].registerPair.reg = GS_XYZ3;
        gifRecords[*recordsWritten].registerPair.registerValue =
            GS_SET_XYZ(bottomRight[0], bottomRight[1], 0);
        *recordsWritten += 1;
        gifRecords[*recordsWritten].registerPair.reg = GS_XYZF2;
        gifRecords[*recordsWritten].registerPair.registerValue = GS_SET_XYZ(bottomLeft[0], bottomLeft[1], 0);
        *recordsWritten += 1;
    }
}

typedef unsigned char u8;

typedef struct SingletonGifPair {
    u64 data;
    u64 reg;
} SingletonGifPair;

/* The command block of the singleton ID backdrop: the VIF packet handle, then the 12 A+D records
 * (GIF tag, ZBUF, ALPHA, PRIM, colours and the four corners) that go out as one direct packet. */
typedef struct SingletonBoxCommand {
    void *packet;
    unsigned char unmodeled_04[0x2C];
    SingletonGifPair records[12];
} SingletonBoxCommand;

typedef union SingletonCoord {
    s32 coordinate;
    u32 bits;
} SingletonCoord;

typedef struct SingletonRect {
    s32 left;
    s32 top;
    u8 unmodeled_08[8];
    s32 right;
    s32 bottom;
} SingletonRect;

void sceVif1PkAddDirectDataN(void *packet, const void *data, unsigned int qwc);

/* Stores one GIF register/data pair. */
static inline void singletonPairPut(SingletonGifPair *pair, u64 reg, u64 data) {
    pair->reg = reg;
    pair->data = data;
}

/* Builds the GIF command of one singleton box from rect (x0, y0, x1, y1 in 12.4 fixed point with the
 * 0x7000/0x7200 origin) and sends it as a 12-record VIF direct packet. */
void singletonBoxCommandSend(SingletonBoxCommand *command, float *rect) {
    SingletonRect box;

    ((SingletonCoord *) &box.left)->coordinate = ((s32) rect[0] << 4) + 0x7000;
    ((SingletonCoord *) &box.top)->coordinate = ((s32) rect[1] << 4) + 0x7200;
    ((SingletonCoord *) &box.right)->coordinate = ((s32) rect[2] << 4) + 0x7000;
    ((SingletonCoord *) &box.bottom)->coordinate = ((s32) rect[3] << 4) + 0x7200;
    singletonPairPut(&command->records[0], GIF_AD, 0x1000000000008000ULL);
    singletonPairPut(&command->records[1], 0x4E, 0x131000000ULL);
    singletonPairPut(&command->records[2], 0x42, 0x44);
    singletonPairPut(&command->records[3], GS_PRIM, 0x4C);
    singletonPairPut(&command->records[4], GS_RGBAQ, 0x20A08080);
    singletonPairPut(&command->records[5], GS_XYZ3, GS_SET_XYZ(box.left, box.top, 0xFFFFFFFF));
    singletonPairPut(&command->records[6], GS_RGBAQ, 0x20A08080);
    singletonPairPut(&command->records[7], GS_XYZ3, GS_SET_XYZ(box.right, box.top, 0xFFFFFFFF));
    singletonPairPut(&command->records[8], GS_XYZF2, GS_SET_XYZ(box.left, box.bottom, 0xFFFFFFFF));
    singletonPairPut(&command->records[9], GS_RGBAQ, (s32) 0x80A08080);
    singletonPairPut(&command->records[10], GS_XYZF2, GS_SET_XYZ(box.right, box.bottom, 0xFFFFFFFF));
    singletonPairPut(&command->records[11], 0x4E, 0x31000000);
    ((SingletonGifRecord *) &command->records[0])->registerPair.registerValue += 11;
    sceVif1PkAddDirectDataN(command->packet, command->records, 12);
}

extern unsigned long gSingletonQuadTemplate[24];

typedef struct {
    unsigned long doublewords[24];
} SingletonQuadPacketWords;

typedef union {
    SingletonQuadPacketWords p;
    unsigned long rawDoublewords[24];
} SingletonQuadPacketUnion;

/* Writes one 12-quadword GIF packet of a singleton ID quad at pos into
 * packetOut at the current record count. A nonzero lowerBottomEdge lowers the bottom
 * edge by 1 pixel instead of raising it by 4. */
void singletonIdQuadPacketWrite(unsigned long *packetOut, s32 *recordsWritten, f32 *pos, s32 lowerBottomEdge) {
    s32 xPixel;
    s32 yPixel;
    s32 yBottomPixel;
    int *recordsWrittenPtr;
    yPixel = (s32) (pos[1] + 13.0f + gMovieParams[1]);
    xPixel = (s32) (pos[0] + 4.0f + gMovieParams[0]);
    gSingletonQuadTemplate[10] =
        ((unsigned long) (xPixel * 16 + 0x7000) | ((unsigned long) (yPixel * 16 + 0x7200) << 16)) |
        0xFFFFFFFF00000000UL;
    yBottomPixel = lowerBottomEdge != 0 ? yPixel + 1 : yPixel - 4;
    gSingletonQuadTemplate[6] = 0xFFFFFFFF80808080UL;
    gSingletonQuadTemplate[14] =
        ((unsigned long) (xPixel * 16 + 0x70B0) | ((unsigned long) (yPixel * 16 + 0x72B0) << 16)) |
        0xFFFFFFFF00000000UL;
    gSingletonQuadTemplate[18] =
        ((unsigned long) (xPixel * 16 + 0x7000) | ((unsigned long) (yBottomPixel * 16 + 0x7200) << 16)) |
        0xFFFFFFFF00000000UL;
    gSingletonQuadTemplate[22] =
        ((unsigned long) (xPixel * 16 + 0x70B0) | ((unsigned long) (yBottomPixel * 16 + 0x72B0) << 16)) |
        0xFFFFFFFF00000000UL;
    gSingletonQuadTemplate[0] = 0x29340000UL | ((unsigned long) (gFontClutBase[0] << 5)) |
                    ((unsigned long) ((gFontClutBase[0] << 5) + 816) << 37) | 0x2000000680000000UL;
    recordsWrittenPtr = recordsWritten;
    ((SingletonQuadPacketUnion *) (packetOut + *recordsWrittenPtr * 2))->p =
        *(SingletonQuadPacketWords *) gSingletonQuadTemplate;
    *recordsWrittenPtr += 12;
}

extern s32 gRgSingletonIdEnabled;

/* Converts a pixel row to the GS 12.4 Y coordinate of the singleton ID boxes. */
static inline s32 gsPrimitiveY(s32 pixelY) {
    pixelY <<= 4;
    pixelY += 0x7200;
    return pixelY;
}

/* Writes the GIF packet of one singleton ID box: a two-colour quad with a
 * middle band and outer side ticks. The colour pair follows
 * gRgSingletonIdEnabled. Used as the box callback of scratchBatchQueueCallback. */
void rgSingletonIDBoxPacket(SingletonGifRecord *gifRecords, s32 *recordsWritten, SingletonRect *rect) {
    s32 xLeft;
    s32 xLeftBorder;
    s32 xRight;
    s32 xRightBorder;
    s32 yTop;
    s32 yBottom;
    s32 xLeftScaled;
    s32 xRightScaled;
    s32 yMiddle;
    s32 yMiddleHigh;
    s32 yMiddleLow;
    u32 colourMidBand;
    u32 colourEdge;

    xLeftScaled = (s32) ((f32) rect->left + gMovieParams[0]) << 4;
    xLeft = xLeftScaled + 0x7000;
    xRightScaled = (s32) ((f32) rect->right + gMovieParams[0]) << 4;
    xRight = xRightScaled + 0x7000;
    yTop = gsPrimitiveY((s32) ((f32) rect->top + gMovieParams[1]));
    yBottom = gsPrimitiveY((s32) ((f32) rect->bottom + gMovieParams[1]));
    yMiddle = (yTop + yBottom) >> 1;
    yMiddleLow = yMiddle - 90;
    yMiddleHigh = yMiddle + 90;
    xLeftBorder = xLeftScaled + 0x7000 - 0x140;
    xRightBorder = xRightScaled + 0x7000 + 0x898;
    if (gRgSingletonIdEnabled == 0) {
        colourMidBand = 0xA0AA8C8C;
        colourEdge = 0x00DC0028;
    } else {
        colourMidBand = 0xA0646464;
        colourEdge = 0x00802828;
    }
    singletonGifPut(gifRecords, recordsWritten, 0x1000000000008000ULL, GIF_AD);
    singletonGifPut(gifRecords, recordsWritten, 0x4D, GS_PRIM);
    singletonGifPut(gifRecords, recordsWritten, colourMidBand, GS_RGBAQ);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xLeft, yMiddle, 0xFFFFFFFF), GS_XYZ3);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yMiddle, 0xFFFFFFFF), GS_XYZ3);
    singletonGifPut(gifRecords, recordsWritten, colourEdge, GS_RGBAQ);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yTop, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xLeft, yTop, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xLeftBorder, yMiddleLow, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xLeftBorder, yMiddleHigh, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xLeft, yBottom, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yBottom, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, colourMidBand, GS_RGBAQ);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yMiddle, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, 0x4D, GS_PRIM);
    singletonGifPut(gifRecords, recordsWritten, colourMidBand, GS_RGBAQ);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yMiddle, 0xFFFFFFFF), GS_XYZ3);
    singletonGifPut(gifRecords, recordsWritten, colourEdge, GS_RGBAQ);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yTop, 0xFFFFFFFF), GS_XYZ3);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRightBorder, yMiddleLow, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRightBorder, yMiddleHigh, 0xFFFFFFFF), GS_XYZF2);
    singletonGifPut(gifRecords, recordsWritten, GS_SET_XYZ(xRight, yBottom, 0xFFFFFFFF), GS_XYZF2);
}

/* Stores one GIF register/data pair and returns the next record. */
static inline SingletonGifRecord *singletonRecordNext(SingletonGifRecord *record, u64 reg, u64 data) {
    record->registerPair.reg = reg;
    record->registerPair.registerValue = data;
    return record + 1;
}

typedef struct SingletonBackdropRect {
    SingletonCoord left;
    SingletonCoord top;
    u64 unmodeled_08;
    SingletonCoord right;
    SingletonCoord bottom;
    u64 unmodeled_18;
} SingletonBackdropRect;

typedef struct SingletonBackdropCommand {
    void *packet;
    unsigned char unmodeled_04[0x2C];
    SingletonGifRecord records[42];
} SingletonBackdropCommand;

/* Builds and queues the 42-quadword direct VIF/GIF packet for the singleton ID
 * backdrop: an inset inner quad and four feathered outer glow bands derived
 * from rect. */
void singletonBackdropPacketSend(SingletonBackdropCommand *command, SingletonBackdropRect *rect) {
    SingletonGifRecord *base;
    SingletonGifRecord *cursor;
    SingletonBackdropRect outer;
    SingletonBackdropRect inner;

    inner = *rect;
    inner.left.coordinate += 60;
    inner.top.coordinate += 160;
    inner.right.coordinate -= 60;
    inner.bottom.coordinate -= 160;
    outer = inner;
    outer.left.coordinate -= 150;
    outer.top.coordinate -= 150;
    outer.right.coordinate += 150;
    outer.bottom.coordinate += 150;
    base = command->records;
    cursor = singletonRecordNext(base, GIF_AD, 0x1000000000008000ULL);
    cursor = singletonRecordNext(cursor, GS_ALPHA_1, 0x44);
    cursor = singletonRecordNext(cursor, GS_ZBUF_1, 0x131000000ULL);
    cursor = singletonRecordNext(cursor, GS_PRIM, 0x4D);
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x284080FF);
    cursor = singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.right.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.right.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_PRIM, 0x4D);
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x284080FF);
    cursor = singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.right.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x4080FF);
    cursor = singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.left.coordinate, outer.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.left.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.left.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_PRIM, 0x4D);
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x284080FF);
    cursor =
        singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x4080FF);
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.left.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.left.coordinate, outer.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.right.coordinate, outer.bottom.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_PRIM, 0x4D);
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x284080FF);
    cursor =
        singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.right.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.left.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x4080FF);
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.right.coordinate, outer.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.right.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.right.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_PRIM, 0x4D);
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x284080FF);
    cursor = singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.right.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZ3, GS_SET_XYZ(inner.right.coordinate, inner.bottom.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_RGBAQ, 0x4080FF);
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(outer.right.coordinate, inner.top.coordinate, 0xFFFFFFFF));
    cursor =
        singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.right.coordinate, outer.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_XYZF2, GS_SET_XYZ(inner.left.coordinate, outer.top.coordinate, 0xFFFFFFFF));
    cursor = singletonRecordNext(cursor, GS_ZBUF_1, 0x31000000);
    base->registerPair.registerValue += 41;
    sceVif1PkAddDirectDataN(command->packet, base, 42);
}

extern unsigned long gRgSingletonTagPacket[14];

typedef struct {
    unsigned long doublewords[14];
} PacketWords;

typedef union {
    PacketWords p;
    unsigned long rawDoublewords[14];
} PacketUnion;

/* Writes one 7-quadword GIF packet of a singleton ID tag at pos. tagKind
 * below 4 selects the short layout, 4 and up the long one. The packet is
 * built in gRgSingletonTagPacket and copied to packetOut at the current record count. */
void rgSingletonIDTagPacket(unsigned long *packetOut, s32 *recordsWritten, f32 *pos, s32 tagKind) {
    f32 xScreen;
    f32 yScreen;
    s32 xPixel;
    s32 yPixel;
    int *recordsWrittenPtr;

    xScreen = pos[0] + gMovieParams[0];
    yScreen = pos[1] + gMovieParams[1];
    xPixel = (s32) xScreen;
    yPixel = (s32) yScreen;
    gRgSingletonTagPacket[0] = 0x29340000UL | ((unsigned long) (gFontClutBase[0] << 5)) |
                                         ((unsigned long) ((gFontClutBase[0] << 5) + 820) << 37) |
                                         0x2000000680000000UL;
    if (tagKind < 4) {
        gRgSingletonTagPacket[6] = 0x09600000UL | (((tagKind << 3) + tagKind) << 5);
        tagKind = tagKind + 1;
        gRgSingletonTagPacket[10] = 0x0A900000UL | (unsigned long) ((((tagKind << 3) + tagKind) << 5) + 16);
        gRgSingletonTagPacket[8] =
            ((xPixel * 16 + 0x7000) | ((unsigned long) (yPixel * 16 + 0x7200) << 16)) |
            0xFFFFFFFF00000000UL;
        gRgSingletonTagPacket[12] =
            ((unsigned long) (xPixel * 16 + 0x7130) | ((unsigned long) (yPixel * 16 + 0x7330) << 16)) |
            0xFFFFFFFF00000000UL;
    } else {
        tagKind = tagKind - 4;
        gRgSingletonTagPacket[6] =
            0x09600000UL | (unsigned long) (((((((tagKind << 1) + tagKind) << 3) - tagKind) << 4)) + 1152);
        tagKind = tagKind + 1;
        gRgSingletonTagPacket[10] =
            0x0A900000UL | (unsigned long) (((((((tagKind << 1) + tagKind) << 3) - tagKind) << 4)) + 1168);
        gRgSingletonTagPacket[8] =
            ((unsigned long) (xPixel * 16 + 0x7000) | ((unsigned long) (yPixel * 16 + 0x7200) << 16)) |
            0xFFFFFFFF00000000UL;
        gRgSingletonTagPacket[12] =
            ((unsigned long) (xPixel * 16 + 0x7180) | ((unsigned long) (yPixel * 16 + 0x7330) << 16)) |
            0xFFFFFFFF00000000UL;
    }
    recordsWrittenPtr = recordsWritten;
    ((PacketUnion *) (packetOut + *recordsWrittenPtr * 2))->p = *(PacketWords *) gRgSingletonTagPacket;
    *recordsWrittenPtr += 7;
}

extern s32 gRgSingletonIdTable[][4];

/* Adds delta to the four cells of one row of the singleton ID table. */
void rgSingletonIDTableRowAdd(s32 tableRow, s32 rowDelta) {
    gRgSingletonIdTable[tableRow][0] += rowDelta;
    gRgSingletonIdTable[tableRow][1] += rowDelta;
    gRgSingletonIdTable[tableRow][2] += rowDelta;
    gRgSingletonIdTable[tableRow][3] += rowDelta;
}

void rgSingletonIDEnable(void) {
    gRgSingletonIdEnabled = 1;
}

void rgSingletonIDDisable(void) {
    gRgSingletonIdEnabled = 0;
}

f32 rgSingletonWriteRect(s32 spriteRect, f32 *coords, f32 offset);

typedef struct RgSingletonIDItem {
    u8 unk_00[0x20];
    f32 coords[4];
    u8 unk_30[0x8];
    f32 animationProgress;
} RgSingletonIDItem;

/* Writes the rect of a singleton ID sprite that collapses toward its middle:
 * the offset is half the box height times (1 - animationProgress). */
f32 rgSingletonIDUpdateCollapse(s32 spriteRect, RgSingletonIDItem *idSprite) {
    double halfHeight = (double) (idSprite->coords[3] - idSprite->coords[1]) * 0.5;
    f32 collapseOffset = (f32) (halfHeight * (1.0f - idSprite->animationProgress));
    return rgSingletonWriteRect(spriteRect, idSprite->coords, collapseOffset);
}

f32 sinf(f32);

void rgSingletonIDUpdateBob(s32 spriteRect, RgSingletonIDItem *idSprite)
{
  f32 bobOffset;
  bobOffset = (1.0f - sinf(idSprite->animationProgress * 1.57f)) * ((idSprite->coords[3] - idSprite->coords[1]) * 0.5f);
  rgSingletonWriteRect(spriteRect, idSprite->coords, bobOffset);
}

void rgSingletonIDUpdateSlideIn(s32 spriteRect, RgSingletonIDItem *idSprite) {
    rgSingletonWriteRect(spriteRect, idSprite->coords, (1.0f - idSprite->animationProgress) * -35.0f);
}

typedef struct XglTextureTransEntry {
    unsigned int widthAndBlocks;
    unsigned int height;
    unsigned int vramOffset;
    unsigned int quadwordCount;
    unsigned int pixelDataOffset;
} XglTextureTransEntry;

typedef struct XglTextureTransSet {
    unsigned char unmodeled_00[8];
    int textureCount;
    unsigned int textureTableOffset;
} XglTextureTransSet;

typedef struct RgSingletonRenderPages {
    unsigned char unmodeled_00[0x14];
    unsigned short textureBase;
} RgSingletonRenderPages;

typedef struct RgSingletonRender {
    unsigned char unmodeled_00[0x0A];
    RgSingletonRenderPages pages;
} RgSingletonRender;

extern RgSingletonRender sRender;
extern unsigned long gXglTextureUploadBlock[14];
void *xglPacketGetCurrent(void);
void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkAddDataN(void *packet, const void *data, unsigned int qwc);
void sceVif1PkRef(void *packet, void *data, unsigned int qwc, unsigned int a, unsigned int b, unsigned int c);

/* Queues the image uploads of one texture transfer set on the current VIF1
 * packet. Each entry gets a GS register block built in gXglTextureUploadBlock and a
 * reference to its pixel data. widthAndBlocks holds the width in its low half;
 * when that is the whole field the block count is derived from the width. */
void xglTextureTransSetUpload(XglTextureTransSet *textureSet) {
    XglTextureTransEntry *transEntry;
    int i;
    int blockWidth;
    int pixelWidth;
    void *vifPacket;

    vifPacket = xglPacketGetCurrent();
    transEntry = (XglTextureTransEntry *) ((unsigned char *) textureSet + textureSet->textureTableOffset);
    for (i = 0; i < textureSet->textureCount; i++) {
        pixelWidth = transEntry->widthAndBlocks & 0xFFFF;
        if (transEntry->widthAndBlocks == pixelWidth) {
            blockWidth = (pixelWidth + 63) / 64;
        } else {
            blockWidth = transEntry->widthAndBlocks >> 16;
        }
        gXglTextureUploadBlock[6] =
            ((unsigned long) (((((&sRender.pages)->textureBase) << 11) + transEntry->vramOffset) >> 6) << 32) |
            ((unsigned long) blockWidth << 48);
        gXglTextureUploadBlock[10] = pixelWidth | ((unsigned long) transEntry->height << 32);
        sceVif1PkCnt(vifPacket, 0);
        sceVif1PkAddDataN(vifPacket, gXglTextureUploadBlock, 28);
        sceVif1PkRef(vifPacket, (unsigned char *) textureSet + transEntry->pixelDataOffset, transEntry->quadwordCount, 0, 0, 0);
        transEntry++;
    }
}

s32 singletonIdStateBuild(void *state, s32 id, void *idSource, s32 idKind);

void RgSingletonIDEntry(s32 id, void *idSource, s32 idKind) {
    singletonIdStateBuild(&gSingletonIdState, id, idSource, idKind);
}

/* Converts a pixel row to the GS 12.4 Y coordinate of the singleton ID boxes. */
static inline s32 gsPrimitiveX(s32 x) {
    x <<= 4;
    x += 0x7000;
    return x;
}

/* Packs (x, y) into one GS XYZ word (12.4 fixed point with the 0x7000/0x7200 origin). */
static inline u64 singletonXy(f32 x, f32 y) {
    s32 px = ((s32) x << 4) + 0x7000;
    s32 py = ((s32) y << 4) + 0x7200;
    return (u64) px | ((u64) py << 16);
}

/* Clamps a coordinate to 0..0xFFFF. */
static inline s64 singletonClampU16(s64 coordinate) {
    s64 clamped = coordinate;
    if (clamped < 0) {
        clamped = 0;
    }
    if (clamped > 0xFFFF) {
        clamped = 0xFFFF;
    }
    return clamped;
}

/* Clamps the GS x and y of a point to 16 bits each and packs them into one XY word. */
static inline u64 singletonClampXy(f32 x, f32 y) {
    return (u64) singletonClampU16(gsPrimitiveX((s32) x)) |
           ((u64) singletonClampU16(gsPrimitiveY((s32) y)) << 16);
}

/* Writes the singleton ID overlay records: the corner vertices with their UV and colour, the clamped
 * wave-point vertex, then the corner vertices again. */
void singletonIdOverlayWrite(SingletonGifRecord *records, s32 *count) {
    singletonGifPut(records, count, 0x11C, GS_PRIM);
    if (gSingletonIdState.uvAltA == 0) {
        singletonGifPut(records, count, 0x07902750, GS_UV);
    } else {
        singletonGifPut(records, count, 0x07902830, GS_UV);
    }
    records[*count].registerPair.reg = GS_XYZ3;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[0][0], gSingletonIdState.corner[0][1]);
    *count += 1;
    records[*count].registerPair.reg = GS_XYZ3;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[1][0], gSingletonIdState.corner[1][1]);
    *count += 1;
    singletonGifPut(records, count, 0x079027C0, GS_UV);
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[2][0], gSingletonIdState.corner[2][1]);
    *count += 1;
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[3][0], gSingletonIdState.corner[3][1]);
    *count += 1;
    if (gSingletonIdState.uvAltB == 0) {
        singletonGifPut(records, count, 0x07902750, GS_UV);
    } else {
        singletonGifPut(records, count, 0x07902830, GS_UV);
    }
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[4][0], gSingletonIdState.corner[4][1]);
    *count += 1;
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[5][0], gSingletonIdState.corner[5][1]);
    *count += 1;
    {
        u64 clampWord =
            singletonClampXy(gSingletonIdState.wavePoint[3][0], gSingletonIdState.wavePoint[3][1]);
        singletonGifPut(records, count, 0x30003, GS_TEST_1);
        singletonGifPut(records, count, 0x11D, GS_PRIM);
        records[*count].registerPair.reg = GS_RGBAQ;
        records[*count].registerPair.registerValue = gSingletonIdState.colour & 0xFFFFFF;
        *count += 1;
        singletonGifPut(records, count, 0x079027C0, GS_UV);
        singletonGifPut(records, count, clampWord, GS_XYZ3);
    }
    records[*count].registerPair.reg = GS_XYZ3;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[0][0], gSingletonIdState.corner[0][1]);
    *count += 1;
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[2][0], gSingletonIdState.corner[2][1]);
    *count += 1;
    records[*count].registerPair.reg = GS_XYZF2;
    records[*count].registerPair.registerValue =
        singletonXy(gSingletonIdState.corner[4][0], gSingletonIdState.corner[4][1]);
    *count += 1;
}

void rgSingletonIDTableSet(s32 row, s32 column, s32 cellValue) {

    gRgSingletonIdTable[row][column] = cellValue;
}

s32 rgSingletonIDTableGet(s32 row, s32 column) {
    return gRgSingletonIdTable[row][column];
}

unsigned long gSingletonFrameTemplate[30] = {
    0x100000000000800EUL, 14, 68, 66, 0, 76, 0, 6,
    350, 0, 0, 1, 0, 3, 0, 12,
    0, 3, 0, 4, 0, 1, 0, 3,
    0, 12, 0, 3, 0, 4
};

unsigned long gSingletonInsetFrameTemplate[20] = {
    0x1000000000008009UL, 14, 68, 66, 0, 76, 0, 6,
    350, 0, 0, 1, 0, 3, 0, 12,
    0, 3, 0, 4
};

unsigned long gSingletonFadeTemplate[14] = {
    0x1000000000008006UL, 14, 0x131000000UL, 78, 68, 66, 78, 0,
    0, 1, 0xFFFFFFFF72007000UL, 12, 0xFFFFFFFF8E009000UL, 4
};

unsigned long gXglTextureUploadBlock[14] = {
    0, 0x5100000600000000UL, 0x5000000000008001UL, 0xEEEEEUL, 0, 63, 0, 80,
    0, 81, 0, 82, 0, 83
};

unsigned long gSingletonIdPages[4] = {
    0x7100000244UL, 0x5F000003A8UL, 0x33800000088UL, 0
};

unsigned long gSingletonQuadTemplate[24] = {
    0, 6, 0x3000DUL, 71, 350, 0, 0, 1,
    0x8700C40UL, 3, 0, 4, 0x9700D40UL, 3, 0, 4,
    0x8700B40UL, 3, 0, 4, 0x9700C40UL, 3, 0, 4
};

unsigned long gRgSingletonTagPacket[14] = {
    0, 6, 350, 0, 0x80808080UL, 1, 0, 3,
    0, 4, 0, 3, 0, 4
};

s32 gRgSingletonIdTable[4][4] = { 0 };
