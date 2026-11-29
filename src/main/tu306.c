#include "common.h"

#include "shared.h"
#include "main/tu306.h"
#include "main/xgl_2.h"
void xglMatrixMul(Matrix4 productMatrix, Matrix4 left, Matrix4 right);

typedef struct SlotCurve {
    u8 unmodeled_00[0x8];
    u32 entryCount;
    int entryOffset[1]; /* self-relative offsets of the entries, from the curve start */
} SlotCurve;

typedef struct SlotCurveEntry {
    u8 unmodeled_00[0xC];
    float curveValue; /* +0x0C */
} SlotCurveEntry;

typedef struct SlotScaleBlock {
    AlignedVector4 unmodeled_00; /* +0x00 */
    float unmodeled_10;          /* +0x10 */
    float scale;                 /* +0x14 */
} SlotScaleBlock;

typedef struct SlotPlayback {
    u8 unmodeled_000[0xB0];
    Matrix4 baseMatrix;
    u8 unmodeled_0F0[0x514 - 0xF0];
    SlotCurve *firstCurve;  /* +0x514: slot indexes below 50 */
    SlotCurve *secondCurve; /* +0x518: slot indexes 50 and up */
    u8 unmodeled_51C[0x544 - 0x51C];
    Matrix4 *matrixTable;   /* +0x544 */
    u8 unmodeled_548[0x560 - 0x548];
    SlotScaleBlock scaleBlock; /* +0x560 */
} SlotPlayback;

/* Writes the translation column of baseMatrix * matrixTable[slotIndex + 1] into position, with w = 1. */
void slotPlaybackPositionGet(Vector4 *position, SlotPlayback *playback, int slotIndex) {
    Matrix4 productMatrix;

    xglMatrixMul(productMatrix, playback->baseMatrix, playback->matrixTable[slotIndex + 1]);
    position->x = productMatrix[3][0];
    position->y = productMatrix[3][1];
    position->z = productMatrix[3][2];
    position->w = 1.0f;
}

/* Returns the curve value of the slot, minus 3, from the curve that owns slotIndex; 0 when it is out of range. */
int slotPlaybackRangeEnd(SlotPlayback *playback, unsigned int slotIndex) {
    SlotCurve *curve;

    if (slotIndex >= 50) {
        curve = playback->secondCurve;
        slotIndex -= 50;
    } else {
        curve = playback->firstCurve;
    }
    if (curve == 0) {
        return 0;
    }
    if (slotIndex >= curve->entryCount) {
        return 0;
    }
    /* kept: the entry table is addressed from +12 so the address add keeps its operand order */
    return (int) ((SlotCurveEntry *) ((u8 *) curve + ((int *) ((u8 *) curve + 12))[slotIndex]))->curveValue - 3;
}

/* Focus value of the slot: the curve value over the scale of the slot and the default camera scale, halved and
   capped at 10.0f. Returns 10.0f when the slot has no curve entry or no scale. */
f32 slotPlaybackFocusValue(SlotPlayback *playback, u32 slotIndex) {
    SlotCurve *curve;
    XglCamera *camera;
    SlotCurveEntry *curveEntry;
    SlotScaleBlock *scaleBlock;
    f32 scale;
    f32 focusValue;

    scaleBlock = &playback->scaleBlock;
    if (slotIndex >= 50) {
        curve = playback->secondCurve;
        slotIndex -= 50;
    } else {
        curve = playback->firstCurve;
    }
    if (curve == 0) {
        return 10.0f;
    }
    if (slotIndex >= curve->entryCount) {
        return 10.0f;
    }
    camera = xglStudioGetCamera2(0);
    scale = scaleBlock->scale * camera->defaultScale;
    if (scale != 0.0f) {
        /* kept: same address spelling as slotPlaybackRangeEnd */
        curveEntry = (SlotCurveEntry *) ((u8 *) curve + ((int *) ((u8 *) curve + 12))[slotIndex]);
        focusValue = curveEntry->curveValue / scale * 0.5f;
        if (!(focusValue < 10.0f)) {
            focusValue = 10.0f;
        }
        return focusValue;
    }
    return 10.0f;
}
