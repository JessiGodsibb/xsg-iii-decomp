#include "common.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

#include "main/njPlane.h"

/* 0x1C-byte draw entry. DrawObject embeds three of them (leftEntry, middleEntry, rightEntry). */
typedef struct DrawEntry {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 spriteIndex;
    /* 0x0C */ f32 scale;
    /* 0x10 */ f32 spriteOffset;
    /* 0x14 */ f32 alpha;
    /* 0x18 */ s8 drawFlag;
    /* 0x19 */ u8 unk_19[0x3];
} DrawEntry;

/* 0x190-byte draw object: position, header string, draw mode, three draw entries, sprite ids and gauge maxima. */
typedef struct DrawObject {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unk_08[0x8];
    /* 0x010 */ u8 stringHeader[0x100];
    /* 0x110 */ s32 drawMode;
    /* 0x114 */ DrawEntry leftEntry;
    /* 0x130 */ DrawEntry middleEntry;
    /* 0x14C */ DrawEntry rightEntry;
    /* 0x168 */ s32 spriteIdA;
    /* 0x16C */ s32 gaugeMaxA;
    /* 0x170 */ s32 spriteIdB;
    /* 0x174 */ s32 gaugeMaxB;
    /* 0x178 */ s32 leftGaugeValue;
    /* 0x17C */ s32 leftGaugeMax;
    /* 0x180 */ s32 unmodeled_180;
    /* 0x184 */ u8 unmodeled_184[0xC];
} DrawObject;

/* One 0x190-byte record of the two draw tables (gDrawTableA, gDrawTableB). */
typedef struct DrawTableRecord {
    /* 0x00 */ s32 pairAFirst;
    /* 0x04 */ s32 pairASecond;
    /* 0x08 */ s32 pairBFirst;
    /* 0x0C */ s32 pairBSecond;
    /* 0x10 */ u8 unk_10[0x180];
} DrawTableRecord;

void drawEntryReset(DrawEntry *drawEntry) {
    drawEntry->y = 0;
    drawEntry->x = 0;
    drawEntry->spriteIndex = 0;
    drawEntry->alpha = 0;
    drawEntry->scale = 0;
    drawEntry->spriteOffset = 0;
    drawEntry->drawFlag = 0;
}

void drawEntrySetPosition(DrawEntry *drawEntry, s32 x, s32 y) {
    drawEntry->x = x;
    drawEntry->y = y;
}

void drawEntrySetValue(DrawEntry *drawEntry, s32 spriteIndex) {
    drawEntry->spriteIndex = spriteIndex;
    drawEntry->spriteOffset = spriteIndex - 2;
}

void drawEntrySetAlpha(DrawEntry *drawEntry, s32 alpha) {
    drawEntry->alpha = alpha;
}

void drawEntrySetScale(DrawEntry *drawEntry, s32 scale) {
    drawEntry->scale = scale;
}

void drawEntrySetFlag(DrawEntry *drawEntry, s8 drawFlag) {
    drawEntry->drawFlag = drawFlag;
}

#include "gs.h"
#include "main/pxy_packet_state.h"

extern u16 gRenderDepthBase[];
void njPlaneTintVectorSetRgba(f32 *color, s32 red, s32 green, s32 blue, s32 alpha);
void xglDirectQueueSubmitRef(void);

typedef struct GaugeGsRecord {
    u64 value;
    u64 address;
} GaugeGsRecord;

#define GAUGE_GS_PUT(cursor, registerValue, registerAddress) \
    (cursor)->value = (registerValue);                       \
    (cursor)->address = (registerAddress);                   \
    (cursor)++
#define GS_XYZF3 0x0D

/* Number of 16-byte GS records already queued in xglDirectQueueBuffer. */
static inline s32 gaugeQueueCount(void) {
    return QUEUE_COUNT;
}

/* Adds the quadwords written from queueStart up to recordCursor to the direct queue count. */
static inline void gaugeQueueCommit(GaugeGsRecord *recordCursor, GaugeGsRecord *queueStart) {
    QUEUE_COUNT += ((u32) recordCursor - (u32) queueStart) >> 4;
}

/* Draws one framed gauge bar entry into the direct GS queue: clamps its scale, picks the palette from drawFlag,
 * queues the background frame and inner fill/highlight primitives, and draws the filled portion when scale > 0. */
s32 hudGaugeBarDraw(DrawEntry *drawEntry) {
    f32 fillColor[4];
    f32 topColor[4];
    f32 bottomColor[4];
    s32 frameAlpha;
    GaugeGsRecord *gaugeRecord;

    if (drawEntry->scale > drawEntry->spriteOffset) {
        drawEntry->scale = drawEntry->spriteOffset;
    }
    if (drawEntry->scale < 1.0f) {
        drawEntry->scale = 1.0f;
    }
    frameAlpha = (s32) drawEntry->alpha;
    switch (drawEntry->drawFlag) {
    case 0:
        break;
    case 1:
        njPlaneTintVectorSetRgba(fillColor, 69, 129, 117, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 109, 167, 155, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 34, 64, 58, (s32) drawEntry->alpha);
        if (frameAlpha > 48) {
            frameAlpha = 48;
        }
        break;
    case 2:
        njPlaneTintVectorSetRgba(fillColor, 80, 82, 150, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 126, 128, 194, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 40, 41, 75, (s32) drawEntry->alpha);
        if (frameAlpha > 48) {
            frameAlpha = 48;
        }
        break;
    case 3:
        njPlaneTintVectorSetRgba(fillColor, 115, 71, 80, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 149, 88, 100, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 72, 50, 55, (s32) drawEntry->alpha);
        if (frameAlpha > 56) {
            frameAlpha = 56;
        }
        break;
    }
    nmlPacketGsInit();
    gaugeRecord = (GaugeGsRecord *) &xglDirectQueueBuffer[gaugeQueueCount()];
    {
        GaugeGsRecord *queueStart = gaugeRecord;
        s32 x;
        s32 y;
        s32 right;
        u64 fillRgb;
        u64 topRgb;
        u64 bottomRgb;
        u64 edgeX;
        u64 left;
        f32 scale;

        GAUGE_GS_PUT(gaugeRecord, GS_SET_SCISSOR(0, 0x1FF, 0, 0x1BF), GS_SCISSOR_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_CLAMP(GS_CLAMP, GS_CLAMP, 0, 0, 0, 0), GS_CLAMP_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1), GS_TEST_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_ZBUF(gRenderDepthBase[0], GS_PSMCT24, 0), GS_ZBUF_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_ALPHA_1);
        GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_RGBAQ(0, 0, 0, (u64) drawEntry->alpha, 1), GS_RGBAQ);
        x = drawEntry->x;
        y = drawEntry->y << 4;
        right = x + drawEntry->spriteIndex;
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((x << 4) + 0x7000, y + 0x7200, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x7000, y + 0x7280, 0xFFFF00), GS_XYZ2);
        left = (x << 4) + 0x7010;
        GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
        {
            u64 red = (u64) fillColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) fillColor[2] << 16;
            fillRgb = red | (blue | ((u64) fillColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, fillRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7270, 0xFFFF00), GS_XYZ2);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
        {
            u64 red = (u64) topColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) topColor[2] << 16;
            topRgb = red | (blue | ((u64) topColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, topRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7210, 0xFFFF00), GS_XYZ2);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
        {
            u64 red = (u64) bottomColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) bottomColor[2] << 16;
            bottomRgb = red | (blue | ((u64) bottomColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, bottomRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7270, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7270, 0xFFFF00), GS_XYZ2);
        scale = drawEntry->scale;
        if (scale > 0.0f) {
            GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, fillRgb | ((u64) fillColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
            edgeX = (u64) (((f32) (x + 1) + scale + 1792.0f) * 16.0f);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7270, 0xFFFF00), GS_XYZ2);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, topRgb | ((u64) topColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7220, 0xFFFF00), GS_XYZF3);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7220, 0xFFFF00), GS_XYZ2);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, bottomRgb | ((u64) bottomColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7260, 0xFFFF00), GS_XYZF3);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7260, 0xFFFF00), GS_XYZ2);
        }
        gaugeQueueCommit(gaugeRecord, queueStart);
    }
    xglDirectQueueSubmitRef();
}

#include "main/tu371.h"

void njPlaneInit(NjPlane *plane);
void njPlaneSetMode(NjPlane *plane, s32 count);
void njPlaneSetTintWord(void *plane, unsigned long long color);
void njStringReset(void *string);
void njStringSetFlags(void *string, s32 flags);

/* Initialises the HUD plane block gHudPlaneBlock: planes 0-8 (colour 0x80808080, slots 5-8 in mode 4), the tinted
 * planes 9-17 and the header string plane 18, then clears the clear vector and sets the 256x112 extent. */
void drawPlaneBlockInit(void) {
    DrawPlaneBlock *planeBlock;
    f32 zeroConst;

    planeBlock = &gHudPlaneBlock;
    zeroConst = 0.0f;
    planeBlock->extentY = zeroConst;
    planeBlock->extentX = zeroConst;
    njPlaneInit(&planeBlock->planeSlots[0].plane);
    njPlaneInit(&planeBlock->planeSlots[1].plane);
    njPlaneInit(&planeBlock->planeSlots[2].plane);
    njPlaneInit(&planeBlock->planeSlots[3].plane);
    njPlaneInit(&planeBlock->planeSlots[4].plane);
    njPlaneInit(&planeBlock->planeSlots[5].plane);
    njPlaneSetMode(&planeBlock->planeSlots[5].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[6].plane);
    njPlaneSetMode(&planeBlock->planeSlots[6].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[7].plane);
    njPlaneSetMode(&planeBlock->planeSlots[7].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[8].plane);
    njPlaneSetMode(&planeBlock->planeSlots[8].plane, 4);
    njPlaneSetTintWord(&planeBlock->planeSlots[0].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[1].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[2].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[3].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[4].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[5].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[6].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[7].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[8].plane, 0x80808080);
    njPlaneInit(&planeBlock->planeSlots[9].plane);
    njPlaneSetTint(&planeBlock->planeSlots[9].plane, 153.0f, 153.0f, 153.0f);
    njPlaneSetMode(&planeBlock->planeSlots[9].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[17].plane);
    njPlaneSetTint(&planeBlock->planeSlots[17].plane, 153.0f, 153.0f, 153.0f);
    njPlaneSetMode(&planeBlock->planeSlots[17].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[10].plane);
    njPlaneSetTint(&planeBlock->planeSlots[10].plane, 204.0f, 204.0f, 204.0f);
    njPlaneSetMode(&planeBlock->planeSlots[10].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[16].plane);
    njPlaneSetTint(&planeBlock->planeSlots[16].plane, 204.0f, 204.0f, 204.0f);
    njPlaneSetMode(&planeBlock->planeSlots[16].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[11].plane);
    njPlaneSetTint(&planeBlock->planeSlots[11].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[11].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[15].plane);
    njPlaneSetTint(&planeBlock->planeSlots[15].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[15].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[12].plane);
    njPlaneSetTint(&planeBlock->planeSlots[12].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[12].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[14].plane);
    njPlaneSetTint(&planeBlock->planeSlots[14].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[14].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[13].plane);
    njPlaneSetTint(&planeBlock->planeSlots[13].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[13].plane, 32);
    njStringReset(&planeBlock->planeSlots[18].plane);
    njStringSetFlags(&planeBlock->planeSlots[18].plane, 0x88C);
    planeBlock->clearVector[0] = zeroConst;
    planeBlock->clearVector[1] = zeroConst;
    planeBlock->clearVector[2] = zeroConst;
    planeBlock->clearVector[3] = zeroConst;
    planeBlock->stateWord = 0;
    planeBlock->extentX = 256.0f;
    planeBlock->extentY = 112.0f;
}

typedef struct SceneLayout {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ s32 cursorX;
    /* 0x00C */ s32 cursorStep;
    /* 0x010 */ u8 planes[18][0xC0];
    /* 0xD90 */ u8 stringBlock[0xE8B - 0xD90];
    /* 0xE8B */ u8 slotIndex;
    /* 0xE8C */ u8 unmodeled_E8C[0xE90 - 0xE8C];
    /* 0xE90 */ f32 level0;
    /* 0xE94 */ f32 level1;
    /* 0xE98 */ f32 level2;
    /* 0xE9C */ f32 level3;
    /* 0xEA0 */ s32 frame;
} SceneLayout;

#define gSceneLayout (*(SceneLayout *) &gHudPlaneBlock)

s32 njStringLayoutAll(void *);
s32 njStringSetCounter(u8 *, s32);
void njStringSetPosition(void *string, f32 x, f32 y);
void njPlaneSetOffset(void *plane, f32 x, f32 y);
void njPlaneSetOrigin(void *plane, f32 x, f32 y);

/* With visibleCount != 0, lays out the scene label block gHudPlaneBlock (gSceneLayout): sets the string counter,
 * centres the text from cursorX, places planes 0-8 and 9-17 (two groups of nine) around posX/posY, sets their
 * origins and tints, and clears the level values and frame. Does nothing when visibleCount is 0. */
void drawSceneLayoutSetText(s32 visibleCount) {
    if (visibleCount != 0) {
        njStringSetCounter(gSceneLayout.stringBlock, visibleCount);
        gSceneLayout.cursorX = njStringLayoutAll(gSceneLayout.stringBlock);
        if (gSceneLayout.cursorX & 1) {
            gSceneLayout.cursorX = gSceneLayout.cursorX - 1;
        }
        gSceneLayout.cursorX += 0x40;
        gSceneLayout.cursorStep = gSceneLayout.slotIndex * 0x18;
        njStringSetPosition(gSceneLayout.stringBlock, gSceneLayout.posX,
                            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[0],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             18.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[1],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             12.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[2],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             6.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[3],
            (gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
                10.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[5],
            (gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) - 4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[6],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             6.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[7],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             12.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[8],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             18.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[4],
            (gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) + 3.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOrigin(gSceneLayout.planes[0], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[1], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[2], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[3], 13.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[5], 13.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[6], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[7], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[8], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[4],
                         (f32) (gSceneLayout.cursorX - 7),
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOffset(
            gSceneLayout.planes[9],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             18.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[10],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             12.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[11],
            (((gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
              10.0f) -
             6.0f) +
                1.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[12],
            (gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) -
                10.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[14],
            (gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) - 4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[15],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             6.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[16],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             12.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[17],
            (((gSceneLayout.posX + (f32) (gSceneLayout.cursorX / 2)) -
              4.0f) +
             18.0f) -
                4.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOffset(
            gSceneLayout.planes[13],
            (gSceneLayout.posX - (f32) (gSceneLayout.cursorX / 2)) + 3.0f,
            gSceneLayout.posY - 12.0f);
        njPlaneSetOrigin(gSceneLayout.planes[9], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[10], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[11], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[12], 13.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[14], 13.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[15], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[16], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[17], 16.0f,
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetOrigin(gSceneLayout.planes[13],
                         (f32) (gSceneLayout.cursorX - 7),
                         (f32) gSceneLayout.cursorStep);
        njPlaneSetTintWord(gSceneLayout.planes[0], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[1], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[2], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[3], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[4], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[5], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[6], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[7], 0x80808080);
        njPlaneSetTintWord(gSceneLayout.planes[8], 0x80808080);
        njPlaneSetTint(gSceneLayout.planes[9], 153.0f, 153.0f, 153.0f);
        njPlaneSetTint(gSceneLayout.planes[17], 153.0f, 153.0f, 153.0f);
        njPlaneSetTint(gSceneLayout.planes[10], 204.0f, 204.0f, 204.0f);
        njPlaneSetTint(gSceneLayout.planes[16], 204.0f, 204.0f, 204.0f);
        njPlaneSetTint(gSceneLayout.planes[11], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gSceneLayout.planes[15], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gSceneLayout.planes[12], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gSceneLayout.planes[14], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gSceneLayout.planes[13], 255.0f, 255.0f, 255.0f);
        gSceneLayout.level0 = 0.0f;
        gSceneLayout.level1 = 0.0f;
        gSceneLayout.level2 = 0.0f;
        gSceneLayout.level3 = 0.0f;
        gSceneLayout.frame = 0;
    }
}

extern unsigned char gDrawFlagA[];

void drawSetFlagA(s32 drawFlag) {
    gDrawFlagA[0] = drawFlag;
}

extern unsigned char gDrawFlagB[];

void drawSetFlagB(s32 drawFlag) {
    gDrawFlagB[0] = drawFlag;
}

typedef struct LevelBlock {
    /* 0x000 */ u8 unmodeled_000[0xD90];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 level0;
    /* 0xE94 */ f32 level1;
    /* 0xE98 */ f32 level2;
    /* 0xE9C */ f32 level3;
    /* 0xEA0 */ s32 frame;
} LevelBlock;

#define gLevelBlock (*(LevelBlock *) &gHudPlaneBlock)

/* Per-frame level ramp of gHudPlaneBlock (gLevelBlock), run only while the header string is set: while frame is
 * below 60, level0 rises to 128, level1-3 follow frame with a 2-frame offset each and clamp to 0..128; then
 * frame advances. Once frame reaches 60 the four levels are cleared. */
void drawLevelRampUpdate(void) {
    if (njStringLayoutAll(gLevelBlock.header) == 0) {
        return;
    }
    if ((f32) gLevelBlock.frame < 60.0f) {
        gLevelBlock.level0 = gLevelBlock.level0 + 42.666668f;
        if (gLevelBlock.level0 > 128.0f) {
            gLevelBlock.level0 = 128.0f;
        }
        gLevelBlock.level1 =
            ((((f32) gLevelBlock.frame - 3.0f) - 0.0f) + 1.0f) * 64.0f;
        if (gLevelBlock.level1 < 0.0f) {
            gLevelBlock.level1 = 0.0f;
        }
        if (gLevelBlock.level1 > 128.0f) {
            gLevelBlock.level1 = 128.0f;
        }
        gLevelBlock.level2 =
            ((((f32) gLevelBlock.frame - 3.0f) - 2.0f) + 1.0f) * 64.0f;
        if (gLevelBlock.level2 < 0.0f) {
            gLevelBlock.level2 = 0.0f;
        }
        if (gLevelBlock.level2 > 128.0f) {
            gLevelBlock.level2 = 128.0f;
        }
        gLevelBlock.level3 =
            ((((f32) gLevelBlock.frame - 3.0f) - 4.0f) + 1.0f) * 64.0f;
        if (gLevelBlock.level3 < 0.0f) {
            gLevelBlock.level3 = 0.0f;
        }
        if (gLevelBlock.level3 > 128.0f) {
            gLevelBlock.level3 = 128.0f;
        }
        gLevelBlock.frame = gLevelBlock.frame + 1;
    } else {
        gLevelBlock.level0 = 0.0f;
        gLevelBlock.level1 = 0.0f;
        gLevelBlock.level2 = 0.0f;
        gLevelBlock.level3 = 0.0f;
    }
}

typedef struct GaugeMenu {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unmodeled_008[0x6C8];
    /* 0x6D0 */ u8 bars[9][0xC0];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 fade[4];
    /* 0xEA0 */ s32 stage;
    /* 0xEA4 */ s8 kind;
    /* 0xEA5 */ u8 kindByte;
} GaugeMenu;

#define gGaugeMenu (*(GaugeMenu *) &gHudPlaneBlock)

s32 fontQueueColorState(s32 value);
void njPlaneDrawGlyph(u8 *target, s32 a, s32 b);
float xglSin(float angle);

/* While gGaugeMenu.header is set: four passes compute sin(step * pi/6) (step = stage minus 9, 7, 5 or 3, clamped
 * to 0..6) scaled to an alpha byte and write the bar colours of kind 1, 2 or 0/other onto the bar pairs 0/8,
 * 1/7, 2/6 and 3/4/5, then njPlaneDrawGlyph runs on bars 0-8 with arguments 0x84-0x86. */
void drawGaugeBarsUpdate(void) {
    s32 sinStep;
    s32 alpha;

    if (njStringLayoutAll(gGaugeMenu.header) != 0) {
        fontQueueColorState(0x80808080);

        sinStep = (s32) (((f32) gGaugeMenu.stage - 6.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f * 0.6f);
        switch (gGaugeMenu.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenu.bars[0],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenu.bars[8],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenu.bars[0],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenu.bars[8],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenu.bars[0],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenu.bars[8],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) (((f32) gGaugeMenu.stage - 4.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f * 0.8f);
        switch (gGaugeMenu.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenu.bars[1],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenu.bars[7],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenu.bars[1],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenu.bars[7],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenu.bars[1],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenu.bars[7],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) (((f32) gGaugeMenu.stage - 2.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f);
        switch (gGaugeMenu.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenu.bars[2],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenu.bars[6],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenu.bars[2],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenu.bars[6],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenu.bars[2],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenu.bars[6],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) ((f32) gGaugeMenu.stage - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f);
        switch (gGaugeMenu.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenu.bars[3],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenu.bars[4],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenu.bars[5],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenu.bars[3],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenu.bars[5],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenu.bars[4],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenu.bars[3],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenu.bars[5],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenu.bars[4],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        njPlaneDrawGlyph(gGaugeMenu.bars[0], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[8], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[1], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[7], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[2], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[6], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[3], 0x85, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[5], 0x85, 0);
        njPlaneDrawGlyph(gGaugeMenu.bars[4], 0x84, 0);
    }
}

typedef struct GaugeMenuView {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unmodeled_008[0x8];
    /* 0x010 */ u8 rows[9][0xC0];
    /* 0x6D0 */ u8 bars[9][0xC0];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 fade[4];
    /* 0xEA0 */ s32 stage;
    /* 0xEA4 */ s8 kind;
    /* 0xEA5 */ s8 mode;
} GaugeMenuView;

#define gGaugeMenuView (*(GaugeMenuView *) &gHudPlaneBlock)

typedef struct DrawCallParams {
    s32 x;
    s32 y;
    s32 z;
    s32 iconSize;
    s32 unmodeled_10[4];
    f32 alpha;
    s32 icon;
} DrawCallParams;

s32 njStringDraw(u8 *);
void njStringSetAlpha(u8 *, s32);
void seVoiceLabelDraw(DrawCallParams *params);

/* While gGaugeMenuView.header is set: colours rows 0-8 (alpha from fade[3..0], palette from kind), sets the
 * header alpha, runs drawGaugeBarsUpdate and draws the mode icon (mode 1, 2 or 3 = icon 7, 8 or 9) at x = min(posX,
 * posX - (5 - stage) * 30), y = posY - 24. */
void drawGaugeMenuDraw(void) {
    s32 alpha;
    DrawCallParams iconParams;

    if (njStringLayoutAll(gGaugeMenuView.header) != 0) {
        fontQueueColorState(0x80808080);

        alpha = (s32) gGaugeMenuView.fade[3];
        if (0.6f * 0.8f * 128.0f < (f32) alpha) {
            alpha = 61;
        }
        switch (gGaugeMenuView.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenuView.rows[0],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenuView.rows[8],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenuView.rows[0],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenuView.rows[8],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenuView.rows[0],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenuView.rows[8],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gGaugeMenuView.fade[2];
        if (0.8f * 0.8f * 128.0f < (f32) alpha) {
            alpha = 81;
        }
        switch (gGaugeMenuView.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenuView.rows[1],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenuView.rows[7],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenuView.rows[1],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenuView.rows[7],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenuView.rows[1],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenuView.rows[7],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gGaugeMenuView.fade[1];
        if (0.8f * 128.0f < (f32) alpha) {
            alpha = 102;
        }
        switch (gGaugeMenuView.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenuView.rows[2],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenuView.rows[6],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenuView.rows[2],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenuView.rows[6],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenuView.rows[2],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenuView.rows[6],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gGaugeMenuView.fade[0];
        if (102.4f < (f32) alpha) {
            alpha = 102;
        }
        switch (gGaugeMenuView.kind) {
        case 1:
            njPlaneSetTintWord(gGaugeMenuView.rows[3],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenuView.rows[5],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gGaugeMenuView.rows[4],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gGaugeMenuView.rows[3],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenuView.rows[5],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gGaugeMenuView.rows[4],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gGaugeMenuView.rows[3],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenuView.rows[5],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gGaugeMenuView.rows[4],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        njStringSetAlpha(gGaugeMenuView.header,
                         (s32) gGaugeMenuView.fade[0]);
        njPlaneDrawGlyph(gGaugeMenuView.rows[0], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[8], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[1], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[7], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[2], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[6], 0x86, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[3], 0x85, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[5], 0x85, 0);
        njPlaneDrawGlyph(gGaugeMenuView.rows[4], 0x84, 0);
        njStringDraw(gGaugeMenuView.header);
        drawGaugeBarsUpdate();

        alpha = (s32) (gGaugeMenuView.posX -
                       ((5.0f - (f32) gGaugeMenuView.stage) * 30.0f));
        if (gGaugeMenuView.posX < (f32) alpha) {
            alpha = (s32) gGaugeMenuView.posX;
        }
        if (gGaugeMenuView.mode == 1) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gGaugeMenuView.posY - 24.0f);
            iconParams.z = 0;
            iconParams.iconSize = 18;
            iconParams.alpha = gGaugeMenuView.fade[0];
            iconParams.icon = 7;
            seVoiceLabelDraw(&iconParams);
        }
        if (gGaugeMenuView.mode == 2) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gGaugeMenuView.posY - 24.0f);
            iconParams.z = 0;
            iconParams.iconSize = 18;
            iconParams.alpha = gGaugeMenuView.fade[0];
            iconParams.icon = 8;
            seVoiceLabelDraw(&iconParams);
        }
        if (gGaugeMenuView.mode == 3) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gGaugeMenuView.posY - 24.0f);
            iconParams.icon = 9;
            iconParams.alpha = gGaugeMenuView.fade[0];
            iconParams.z = 0;
            iconParams.iconSize = 18;
            seVoiceLabelDraw(&iconParams);
        }
    }
}

void njStringSetZoom(u8 *stringHeader, s32 zoomX, s32 zoomY);

/* Resets a DrawObject to zero: position and sprite words, the header string (flags 2060, zoom 14x14) and the
 * three draw entries. */
void drawObjectReset(DrawObject *drawObject) {
    drawObject->posX = drawObject->posY = 0.0f;
    drawObject->leftGaugeMax = 0;
    drawObject->leftGaugeValue = 0;
    drawObject->gaugeMaxB = 0;
    drawObject->spriteIdB = 0;
    drawObject->gaugeMaxA = 0;
    drawObject->spriteIdA = 0;
    drawObject->unmodeled_180 = 0;
    njStringReset(drawObject->stringHeader);
    njStringSetFlags(drawObject->stringHeader, 2060);
    njStringSetZoom(drawObject->stringHeader, 14, 14);
    drawEntryReset(&drawObject->leftEntry);
    drawEntryReset(&drawObject->middleEntry);
    drawEntryReset(&drawObject->rightEntry);
}

/* Sets the draw object position (x, y) and rebuilds its three draw entries: left (sprite 54, flag 3) at x + 139,
 * middle (sprite 65, flag 1) at x + 199 and right (sprite 54, flag 2) at x + 270, all on the row y + 13. kept:
 * rowY is assigned inside the first call argument; splitting it out is NOTSTRICT. */
void drawObjectSetPosition(DrawObject *drawObject, f32 x, f32 y) {
    s32 rowY;

    drawObject->posX = x;
    drawObject->posY = y;
    njStringSetPosition(drawObject->stringHeader, x + 9.0f, y);
    drawEntrySetPosition(&drawObject->leftEntry, (s32) (x + 139.0f), rowY = (s32) (y + 13.0f));
    drawEntrySetValue(&drawObject->leftEntry, 54);
    drawEntrySetFlag(&drawObject->leftEntry, 3);
    drawEntryReset(&drawObject->middleEntry);
    drawEntrySetPosition(&drawObject->middleEntry, (s32) (x + 199.0f), rowY);
    drawEntrySetValue(&drawObject->middleEntry, 65);
    drawEntrySetFlag(&drawObject->middleEntry, 1);
    drawEntryReset(&drawObject->rightEntry);
    drawEntrySetPosition(&drawObject->rightEntry, (s32) (x + 270.0f), rowY);
    drawEntrySetValue(&drawObject->rightEntry, 54);
    drawEntrySetFlag(&drawObject->rightEntry, 2);
}

/* For each of the three draw entries whose gauge maximum is positive, sets its scale to value / max times its
 * bar length (54, 65, 54), at least 1. */
void drawObjectUpdateScales(DrawObject *drawObject) {
    f32 scale;
    f32 barValue;
    f32 barMax;

    if (drawObject->leftGaugeMax > 0) {
        barValue = (f32) drawObject->leftGaugeValue;
        barMax = (f32) drawObject->leftGaugeMax;
        scale = barValue / barMax * 54.0f;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        if (scale <= 0.0f) {
            scale = 0.0f;
        }
        drawEntrySetScale(&drawObject->leftEntry, (s32) scale);
    }
    if (drawObject->gaugeMaxA > 0) {
        barValue = (f32) drawObject->spriteIdA;
        barMax = (f32) drawObject->gaugeMaxA;
        scale = barValue / barMax * 65.0f;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        if (scale <= 0.0f) {
            scale = 0.0f;
        }
        drawEntrySetScale(&drawObject->middleEntry, (s32) scale);
    }
    if (drawObject->gaugeMaxB > 0) {
        barValue = (f32) drawObject->spriteIdB;
        barMax = (f32) drawObject->gaugeMaxB;
        scale = barValue / barMax * 54.0f;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        if (scale <= 0.0f) {
            scale = 0.0f;
        }
        drawEntrySetScale(&drawObject->rightEntry, (s32) scale);
    }
}

s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);
s32 xglFontDrawDigits(s32, s32, s32, s32);
void drawEntrySetAlpha(DrawEntry *drawEntry, s32 alpha);
/* Draws one framed gauge bar entry into the direct GS queue: clamps its scale, picks the palette from drawFlag, * queues the background frame and inner fill/highlight primitives, and draws the filled portion when scale > 0. */ s32 hudGaugeBarDraw(DrawEntry *drawEntry);
s32 sceneLinkLookupEntry(s32 index);

void drawObjectRefresh(DrawObject *drawObject) {
    DrawEntry *leftEntry;
    DrawEntry *middleEntry;
    u8 *stringHeader;
    DrawEntry *rightEntry;
    s32 leftSpriteIndex;
    s32 middleSpriteIndex;
    s32 rightSpriteIndex;

    leftEntry = &drawObject->leftEntry;
    middleEntry = &drawObject->middleEntry;
    stringHeader = drawObject->stringHeader;
    drawEntrySetAlpha(leftEntry, 0x80);
    rightEntry = &drawObject->rightEntry;
    drawEntrySetAlpha(middleEntry, 0x80);
    drawEntrySetAlpha(rightEntry, 0x80);
    hudGaugeBarDraw(leftEntry);
    hudGaugeBarDraw(middleEntry);
    hudGaugeBarDraw(rightEntry);
    fontQueueColorState(0x80322955);
    leftSpriteIndex = sceneLinkLookupEntry(2);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x78A8) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, leftSpriteIndex, 0xD);
    fontQueueColorState(0x80545934);
    middleSpriteIndex = sceneLinkLookupEntry(0);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x7C68) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, middleSpriteIndex, 0xD);
    fontQueueColorState(0x80562E2D);
    rightSpriteIndex = sceneLinkLookupEntry(1);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x80D8) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, rightSpriteIndex, 0xD);
    fontQueueColorState(0x80808080);
    xglFontDrawDigits((((s32) drawObject->posX * 0x10) + 0x8058) & 0xFFF8,
                      (((s32) drawObject->posY * 0x10) + 0x7208) & 0xFFF8, drawObject->spriteIdA, 0xF);
    xglFontDrawDigits((((s32) drawObject->posX * 0x10) + 0x8418) & 0xFFF8,
                      (((s32) drawObject->posY * 0x10) + 0x7208) & 0xFFF8, drawObject->spriteIdB, 0xF);
    njStringSetCounter(stringHeader, drawObject->drawMode);
    njStringDraw(stringHeader);
}

/* The draw object registry gNjPlaneRegistryStorage: plane offsets, the four draw objects and their active flags. */
typedef struct DrawObjectRegistry {
    /* 0x00000 */ u8 unk_00000[0x11010];
    /* 0x11010 */ f32 offsetX;
    /* 0x11014 */ f32 offsetY;
    /* 0x11018 */ u8 unk_11018[0x8];
    /* 0x11020 */ DrawObject drawObjects[4];
    /* 0x11660 */ s32 drawObjectActive[4];
} DrawObjectRegistry;

extern u8 gNjPlaneRegistryStorage[];

#define gDrawObjectRegistry (*(DrawObjectRegistry *) gNjPlaneRegistryStorage)

/* Sets the draw mode of draw object drawObjectIndex in the registry: a nonzero mode is stored and marks the
 * object active, zero marks it inactive. */
void drawObjectSetMode(s32 drawObjectIndex, s32 drawMode) {
    if (drawMode != 0) {
        gDrawObjectRegistry.drawObjects[drawObjectIndex].drawMode = drawMode;
        gDrawObjectRegistry.drawObjectActive[drawObjectIndex] = 1;
    } else {
        gDrawObjectRegistry.drawObjectActive[drawObjectIndex] = 0;
    }
}

extern DrawTableRecord gDrawTableA[];

void drawTableASetPairB(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gDrawTableA[drawTableIndex];
    drawTableRecord->pairBFirst = pairFirst;
    drawTableRecord->pairBSecond = pairSecond;
}

extern DrawTableRecord gDrawTableB[];

void drawTableBSetPairA(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gDrawTableB[drawTableIndex];
    drawTableRecord->pairAFirst = pairFirst;
    drawTableRecord->pairASecond = pairSecond;
}

void drawTableBSetPairB(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gDrawTableB[drawTableIndex];
    drawTableRecord->pairBFirst = pairFirst;
    drawTableRecord->pairBSecond = pairSecond;
}

/* Resets the four draw objects of the registry and clears its plane offsets. */
void drawObjectRegistryReset(void) {
    s32 drawObjectSlot;

    for (drawObjectSlot = 0; drawObjectSlot < 4; drawObjectSlot++) {
        drawObjectReset(&gDrawObjectRegistry.drawObjects[drawObjectSlot]);
    }
    gDrawObjectRegistry.offsetX = gDrawObjectRegistry.offsetY = 0.0f;
}

typedef struct DrawObjectPackCall {
    s32 drawMode;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 drawIndex;
} DrawObjectPackCall;

void mrPackClearStatusLatch(void);
void mrPackModeBAppendEntry(void *call);

/* Per frame: clears the status latch, then for every active draw object packs (index, draw mode) into a call,
 * sends it through mrPackModeBAppendEntry and updates its gauge scales with drawObjectUpdateScales. */
void drawObjectRegistryDraw(void) {
    DrawObjectPackCall drawCall;
    s32 drawObjectSlot;

    mrPackClearStatusLatch();
    for (drawObjectSlot = 0; drawObjectSlot < 4; drawObjectSlot++) {
        if (gDrawObjectRegistry.drawObjectActive[drawObjectSlot] != 0) {
            drawCall.drawIndex = drawObjectSlot;
            drawCall.drawMode = gDrawObjectRegistry.drawObjects[drawObjectSlot].drawMode;
            drawCall.unk_04 = 0;
            mrPackModeBAppendEntry(&drawCall);
            drawObjectUpdateScales(&gDrawObjectRegistry.drawObjects[drawObjectSlot]);
        }
    }
}

u8 D_005E1F00[352];
DrawTableRecord gDrawTableA[3];
u8 D_005E2540[16];
