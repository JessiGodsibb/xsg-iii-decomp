#include "common.h"

#include "gs.h"
INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_0026F370);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_0026F700);

typedef int s32;

typedef long long s64;

typedef float f32;

s32 func_0026FA00(s32, s32, s64);
s64 func_003098D0(f32);

void movieFrameSetFade(s32 scratchQuads, s32 scratchQuadsUsed, f32 fadeAmount)
{
    func_0026FA00(scratchQuads, scratchQuadsUsed, func_003098D0(fadeAmount * 70.0f) << 0x18);
}

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_0026F9B0);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_0026FA70);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_0026FAD0);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_00270028);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_002703E8);

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_002705E0);

extern s32 gRgSingletonIdEnabled;

typedef union SingletonGifRecord {
    struct {
        u64 registerValue;
        u64 reg;
    } registerPair;
    u64 doublewords[2];
} SingletonGifRecord;

typedef unsigned char u8;

typedef struct SingletonRect {
    s32 left;
    s32 top;
    u8 unmodeled_08[8];
    s32 right;
    s32 bottom;
} SingletonRect;

extern f32 D_003E3D30[2];

/* Converts a pixel row to the GS 12.4 Y coordinate of the singleton ID boxes. */
static inline s32 gsPrimitiveY(s32 pixelY) {
    pixelY <<= 4;
    pixelY += 0x7200;
    return pixelY;
}

/* Appends one GIF register write (data, register) and advances the record count. */
static inline void singletonGifPut(SingletonGifRecord *gifRecords, s32 *recordsWritten, u64 registerData, u64 reg) {
    gifRecords[*recordsWritten].registerPair.reg = reg;
    gifRecords[*recordsWritten].registerPair.registerValue = registerData;
    *recordsWritten += 1;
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

    xLeftScaled = (s32) ((f32) rect->left + D_003E3D30[0]) << 4;
    xLeft = xLeftScaled + 0x7000;
    xRightScaled = (s32) ((f32) rect->right + D_003E3D30[0]) << 4;
    xRight = xRightScaled + 0x7000;
    yTop = gsPrimitiveY((s32) ((f32) rect->top + D_003E3D30[1]));
    yBottom = gsPrimitiveY((s32) ((f32) rect->bottom + D_003E3D30[1]));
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

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_00270C88);

extern unsigned short gFontClutBase[];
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

    xScreen = pos[0] + D_003E3D30[0];
    yScreen = pos[1] + D_003E3D30[1];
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

static unsigned char gSingletonIdState[56];
s32 singletonIdStateBuild(void *state, s32 id, void *idSource, s32 idKind);

void RgSingletonIDEntry(s32 id, void *idSource, s32 idKind) {
    singletonIdStateBuild(gSingletonIdState, id, idSource, idKind);
}

INCLUDE_ASM("asm/main/nonmatchings/rg_singleton_id", func_00271780);

void rgSingletonIDTableSet(s32 row, s32 column, s32 cellValue) {

    gRgSingletonIdTable[row][column] = cellValue;
}

s32 rgSingletonIDTableGet(s32 row, s32 column) {
    return gRgSingletonIdTable[row][column];
}

unsigned long D_003E38E0[30] = {
    0x100000000000800EUL, 14, 68, 66, 0, 76, 0, 6,
    350, 0, 0, 1, 0, 3, 0, 12,
    0, 3, 0, 4, 0, 1, 0, 3,
    0, 12, 0, 3, 0, 4
};

unsigned long D_003E39D0[20] = {
    0x1000000000008009UL, 14, 68, 66, 0, 76, 0, 6,
    350, 0, 0, 1, 0, 3, 0, 12,
    0, 3, 0, 4
};

unsigned long D_003E3A70[14] = {
    0x1000000000008006UL, 14, 0x131000000UL, 78, 68, 66, 78, 0,
    0, 1, 0xFFFFFFFF72007000UL, 12, 0xFFFFFFFF8E009000UL, 4
};

unsigned long gXglTextureUploadBlock[14] = {
    0, 0x5100000600000000UL, 0x5000000000008001UL, 0xEEEEEUL, 0, 63, 0, 80,
    0, 81, 0, 82, 0, 83
};

unsigned long D_003E3B50[4] = {
    0x7100000244UL, 0x5F000003A8UL, 0x33800000088UL, 0
};

unsigned long D_003E3B70[24] = {
    0, 6, 0x3000DUL, 71, 350, 0, 0, 1,
    0x8700C40UL, 3, 0, 4, 0x9700D40UL, 3, 0, 4,
    0x8700B40UL, 3, 0, 4, 0x9700C40UL, 3, 0, 4
};

unsigned long gRgSingletonTagPacket[14] = {
    0, 6, 350, 0, 0x80808080UL, 1, 0, 3,
    0, 4, 0, 3, 0, 4
};

s32 gRgSingletonIdTable[4][4] = { 0 };

unsigned char D_0055AB28[72];
