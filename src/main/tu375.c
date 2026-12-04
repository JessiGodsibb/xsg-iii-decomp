#include "common.h"
#include "main/xc_decode.h"

#include "shared.h"
#include "main/njPlane.h"
typedef signed char s8;

typedef int s32;

typedef unsigned char u8;

typedef float f32;

/* Scene link state: the two endpoints of the link and its frame counters. */
typedef struct SceneLinkState {
    /* 0x00 */ f32 fromX;
    /* 0x04 */ f32 fromY;
    /* 0x08 */ u8 unk_08[0x8];
    /* 0x10 */ f32 toX;
    /* 0x14 */ f32 toY;
    /* 0x18 */ s32 slideStepCount;
    /* 0x1C */ s32 fadeLevel;
    /* 0x20 */ s32 enabled;
    /* 0x24 */ s8 linkModeId;
    /* 0x25 */ s8 linkPhaseSelect;
} SceneLinkState;

extern unsigned char gSceneLinkStateStorage[];

#define gSceneLinkState (*(SceneLinkState *) &gSceneLinkStateStorage)

void sceneLinkStateClear(void) {
    gSceneLinkState.fromX = 0;
    gSceneLinkState.fromY = 0;
    gSceneLinkState.slideStepCount = 0;
    gSceneLinkState.fadeLevel = 0;
    gSceneLinkState.enabled = 0;
    gSceneLinkState.linkPhaseSelect = 0;
    gSceneLinkState.linkModeId = 0;
}

void sceneLinkStateSetEnabled(void)
{
    gSceneLinkState.slideStepCount = 0;
    gSceneLinkState.fadeLevel = 0;
    gSceneLinkState.enabled = 1;
}

void sceneLinkStateClearCounters(void)
{
    gSceneLinkState.slideStepCount = 0;
    gSceneLinkState.fadeLevel = 0;
    gSceneLinkState.enabled = 0;
}

extern s8 gSceneLinkPhase[];

void sceneLinkSetFlag45(s8 sceneStage) {
    gSceneLinkPhase[0] = sceneStage;
}

extern s8 gSceneLinkMode[];

void sceneLinkSetFlag44(s8 sceneLinkSetting) {
    gSceneLinkMode[0] = sceneLinkSetting;
}

/* Scene link slide: while enabled, counterLo counts up; for the first 4 steps the endpoints move toward the
 * positions in sceneLinkPositionTable, and the link disables itself after 0x1F steps. */
extern s32 sceneLinkPositionTable[8];

void sceneLinkSlideUpdate(void) {
    s32 slideStep;
    s32 columnOffset;

    if (gSceneLinkState.enabled == 0) {
        return;
    }
    slideStep = gSceneLinkState.slideStepCount + 1;
    gSceneLinkState.slideStepCount = slideStep;
    if (slideStep < 5) {
        gSceneLinkState.fadeLevel = slideStep << 5;
        columnOffset = (4 - slideStep) * 10;
        gSceneLinkState.fromX = (f32) (sceneLinkPositionTable[0] + columnOffset);
        gSceneLinkState.toX = (f32) (sceneLinkPositionTable[2] + columnOffset);
        gSceneLinkState.fromY = (f32) sceneLinkPositionTable[1];
        gSceneLinkState.toY = (f32) sceneLinkPositionTable[3];
    }
    if (gSceneLinkState.slideStepCount >= 0x1F) {
        gSceneLinkState.enabled = 0;
        return;
    }
}

typedef long long s64;

void njPlaneInit(NjPlane *plane);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void njPlaneSetTintWord(NjPlane *plane, u64 value);
void njPlaneDrawGlyph(NjPlane *plane, s32 id, s32 flags);
s32 njPlaneDrawTextRecordRight(s32 *packetWords);
s32 func_00A85028(s32 id);
void fontQueueRectTwoColors(u16 *rect, s32 x, s32 y, s32 color);

typedef struct SceneLinkFrame {
    s32 packetWords[12];
    NjPlane plane;
    u8 planeMatrix[0x40];
    u16 rect[4];
} SceneLinkFrame;

/* Scene x and y to the screen coordinates of the link rects. */
static __inline__ s32 sceneLinkScreenX(s32 x) {
    return x * 16 + 0x6FF8;
}

static __inline__ s32 sceneLinkScreenY(s32 y) {
    y <<= 4;
    y += 0x71F8;
    return y;
}

/* Draws the scene link while enabled: two font rects and a GS packet built from the link state; returns 0
 * when the link is disabled, else the packet submit result. */
s32 sceneLinkDraw(void) {
    SceneLinkFrame frame;
    s32 drawStatus;
    s32 halfFadeWord;
    u16 *positionHalfwords;

    drawStatus = gSceneLinkState.enabled;
    /* kept: the do/while(0) with break keeps the early-exit order. */
    do {
        if (drawStatus == 0) {
            break;
        }
        njPlaneInit(&frame.plane);
        njPlaneSetOffset(&frame.plane, gSceneLinkState.fromX + 10.0f, gSceneLinkState.fromY);
        njPlaneSetMode(&frame.plane, 2);
        njPlaneSetTintWord(&frame.plane, ((s64) gSceneLinkState.fadeLevel << 0x18) | 0x545934);
        halfFadeWord = (gSceneLinkState.fadeLevel / 2) << 0x18;
        frame.rect[1] = sceneLinkScreenY((s32) gSceneLinkState.toY);
        frame.rect[0] = sceneLinkScreenX((s32) gSceneLinkState.toX);
        frame.rect[2] = sceneLinkScreenX((s32) gSceneLinkState.toX + 64);
        positionHalfwords = (u16 *) sceneLinkPositionTable;
        frame.rect[3] = sceneLinkScreenY(positionHalfwords[10] + (s32) gSceneLinkState.toY);
        fontQueueRectTwoColors(frame.rect, 0, halfFadeWord, 0x101);
        frame.rect[0] = sceneLinkScreenX((s32) gSceneLinkState.toX + 64);
        frame.rect[2] = sceneLinkScreenX(positionHalfwords[8] + (s32) gSceneLinkState.toX);
        fontQueueRectTwoColors(frame.rect, halfFadeWord, halfFadeWord, 0x101);
        *(f32 *) &frame.packetWords[5] = 45.0f;
        *(f32 *) &frame.packetWords[6] = 46.0f;
        *(f32 *) &frame.packetWords[7] = 86.0f;
        *(f32 *) &frame.packetWords[8] = (f32) gSceneLinkState.fadeLevel;
        frame.packetWords[0] = (s32) gSceneLinkState.fromX;
        frame.packetWords[1] = (s32) gSceneLinkState.fromY;
        frame.packetWords[3] = 18;
        frame.packetWords[2] = 0;
        if (gSceneLinkState.linkPhaseSelect == 0) {
            frame.packetWords[4] = func_00A85028(74);
        } else {
            frame.packetWords[4] = func_00A85028(75);
        }
        njPlaneDrawGlyph(&frame.plane, gSceneLinkState.linkModeId + 0x35, 0);
        drawStatus = njPlaneDrawTextRecordRight(frame.packetWords);
    } while (0);
    return drawStatus;
}

static unsigned char sceneLinkTable[1024];
void xglCdWaitQueueDrain();
void xcBlockClear(void *block);

/* Submits the scene link load command for sceneLinkTable. */
void sceneLinkSubmitPacket(void) {
    XcLoadCommand packet;

    xcBlockClear(&packet);
    packet.key = 0x09000005;
    packet.buffer = sceneLinkTable;
    xcLoadFile(&packet);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord();
s32 func_002C7C50();

/* Finds key in the subtable that the table word at index 1 points to. */
s32 sceneLinkLookupEntry(s32 key) {
    s32 subtableOffset;
    subtableOffset = tableGetWord(sceneLinkTable, 1);
    return func_002C7C50(&sceneLinkTable[subtableOffset], key);
}

void vecSetXYZ(f32 *vector, f32 x, f32 y, f32 z) {
    vector[0] = x;
    vector[1] = y;
    vector[2] = z;
}

typedef struct SceneLinkVectors {
    Vector4 vectors[3];
} SceneLinkVectors;

/* Copies three vectors into dstVectors; the copy goes through a local array, which decides the emitted stores. */
void sceneLinkVectorsCopy(SceneLinkVectors *dstVectors, Vector4 *firstVector, Vector4 *secondVector, Vector4 *thirdVector) {
    SceneLinkVectors vectors;

    vectors.vectors[0] = *firstVector;
    {
        Vector4 *secondVectorSlot = &vectors.vectors[1];

        *secondVectorSlot = *secondVector;
    }
    /* kept: the empty do/while(0) between the two copies decides the emitted order. */
    do {
    } while (0);
    {
        Vector4 *thirdVectorSlot = &vectors.vectors[2];

        *thirdVectorSlot = *thirdVector;
    }
    dstVectors->vectors[0] = vectors.vectors[0];
    dstVectors->vectors[1] = vectors.vectors[1];
    dstVectors->vectors[2] = vectors.vectors[2];
}

/* .data: sceneLinkPositionTable is read by the asm functions above; D_00402700 is read by fallbackBubbleLayout (another TU). */
s32 sceneLinkPositionTable[8] = {
    462, 200, 296, 200, 216, 22, 0, 0
};

f32 D_00402700[4] = {
    0.0f, -70.0f, 0.0f, 0.0f
};
