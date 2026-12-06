#include "common.h"
#include "shared.h"

typedef float f32;

/* Clamps valueToClamp to the closed range [lowerBound, upperBound]. tu248.c clamps yaw and pitch with it. */
f32 floatClamp(f32 valueToClamp, f32 lowerBound, f32 upperBound) {
    f32 clampedValue = valueToClamp;

    if (valueToClamp < lowerBound) {
        clampedValue = lowerBound;
    } else if (upperBound < valueToClamp) {
        clampedValue = upperBound;
    }
    return clampedValue;
}

typedef int s32;

s32 D_0055A810[4];
void *memset(void *s, int c, unsigned int n);

void cameraBlockClear(void) {
    memset(D_0055A810, 0, 8);
}

extern void *gCameraSourcePointers[];
extern s32 D_0055A820[4];
extern s32 D_0055A830[4];
static f32 gCameraTargetFloat;

typedef struct CameraBlockState {
    s32 blockIndex;
    f32 frame;
} CameraBlockState;

/* The camera block state at D_0055A810 (a sized array in this file, so the view is a macro). */
#define gCameraBlock (*(CameraBlockState *) D_0055A810)

/* Copies the camera sources into the camera block: the block index, the frame value zeroed, the two source
 * vectors and the float source at index 2. */
void cameraBlockLoadSources(s32 blockIndex) {
    gCameraBlock.frame = 0.0f;
    *(Vector4 *) D_0055A820 = *(Vector4 *) gCameraSourcePointers[0];
    *(Vector4 *) D_0055A830 = *(Vector4 *) gCameraSourcePointers[1];
    gCameraBlock.blockIndex = blockIndex;
    gCameraTargetFloat = *(f32 *) gCameraSourcePointers[2];
}

typedef struct CameraBlock {
    unsigned char curveKind;  /* +0x00: the curve passed to cameraCurveProgress */
    unsigned char limit; /* +0x01: frame count of the block */
} CameraBlock;

typedef struct Vector3f {
    f32 x;
    f32 y;
    f32 z;
} Vector3f;

typedef struct CameraSlotPointers {
    struct Vector3f *lookAt;
    struct Vector3f *angles;
    f32 *cameraFloatSlot;
} CameraSlotPointers;

s32 D_0055A820[4];
s32 D_0055A830[4];

#define cameraSlots (*(CameraSlotPointers *) gCameraSourcePointers)
#define cameraActiveBlock (*(CameraBlock **) D_0055A810)

void vector3fLerp(Vector3f *outVector, Vector3f *startVector, Vector3f *endVector, f32 t);
void cameraAnglesLerp(f32 *outAngles, f32 *a, f32 *b, f32 t);
void floatLerp(f32 *outScalar, f32 startScalar, f32 endScalar, f32 t);
f32 cameraCurveProgress(s32 curveKind, f32 elapsedFrames, f32 durationFrames);
f32 sinf(f32 angle);
void slotSetupMode1(s32 slotIndex, s32 setupValue, s32 *values);

/* Advances the camera block in D_0055A810 by one frame: lerps the look-at, angles and float slot
 * toward its targets, ends the block when its curve reaches 1, and for mode 8 writes a sine bump. */
void cameraBlockUpdate(void) {
    s32 elapsedFrames;
    f32 curveT;
    s32 setupValues[15];

    if (cameraActiveBlock == 0) {
        return;
    }
    elapsedFrames = D_0055A810[1] + 1;
    D_0055A810[1] = elapsedFrames;
    if (elapsedFrames >= cameraActiveBlock->limit) {
        cameraActiveBlock = 0;
        return;
    }
    curveT = cameraCurveProgress(cameraActiveBlock->curveKind, elapsedFrames,
                           cameraActiveBlock->limit);
    if (curveT >= 1.0f) {
        cameraActiveBlock = 0;
        return;
    }
    vector3fLerp(cameraSlots.lookAt, (struct Vector3f *) D_0055A820, cameraSlots.lookAt, curveT);
    cameraAnglesLerp(cameraSlots.angles, (f32 *) D_0055A830, cameraSlots.angles, curveT);
    floatLerp(cameraSlots.cameraFloatSlot, gCameraTargetFloat, *cameraSlots.cameraFloatSlot, curveT);
    if (cameraActiveBlock->curveKind != 8) {
        return;
    }
    memset(setupValues, 0, 60);
    setupValues[0] = (s32) (sinf(curveT * 3.14f) * 75.0f);
    slotSetupMode1(32, 4, setupValues);
}

f32 cameraCurveEaseOut(s32 n);
f32 cameraCurveEaseInOut(s32 n);
f32 progressCurveQ15A(s32 n);
f32 progressCurveQ15B(s32 n);
f32 fixedQ15ToFloat(f32 value);
void scratchpadSendCmd0A(s32 *cmd);

/* Progress 0..1 of a curve of the given kind after elapsedFrames of durationFrames. Kind 1 (and
 * the default) is linear; 2 is ease-out; 3 and 8 are ease-in-out; 4 and 5 use progressCurveQ15A and
 * progressCurveQ15B; 6 is already done; 7 sends a scratchpad command while elapsedFrames <= 1. */
f32 cameraCurveProgress(s32 curveKind, f32 elapsedFrames, f32 durationFrames) {
    s32 progressQ15;

    if (durationFrames == 0.0f) {
        return 1.0f;
    }
    progressQ15 = (elapsedFrames * 32768.0f) / durationFrames;
    switch (curveKind) {
    default:
    case 1:
        return fixedQ15ToFloat(progressQ15);
    case 2:
        return cameraCurveEaseOut(progressQ15);
    case 3:
    case 8:
        return cameraCurveEaseInOut(progressQ15);
    case 4:
        return progressCurveQ15A(progressQ15);
    case 5:
        return progressCurveQ15B(progressQ15);
    case 6:
        return 1.0f;
    case 7:
        if (elapsedFrames <= 1.0f) {
            s32 cmd[2] = {durationFrames, 2};

            scratchpadSendCmd0A(cmd);
            return 0.0f;
        }
        return 1.0f;
    }
}

void vector3fLerp(Vector3f *outVector, Vector3f *startVector, Vector3f *endVector, f32 t) {
    f32 startX;
    f32 startY;
    f32 startZ;

    startX = startVector->x;
    outVector->x = ((endVector->x - startX) * t) + startX;
    startY = startVector->y;
    outVector->y = ((endVector->y - startY) * t) + startY;
    startZ = startVector->z;
    outVector->z = ((endVector->z - startZ) * t) + startZ;
}

/* Lerps the three angles a -> b by t. A difference above pi goes the other way round. */
void cameraAnglesLerp(f32 *outAngles, f32 *a, f32 *b, f32 t) {
    s32 i;
    s32 componentOffset;
    f32 startAngle;
    f32 endAngle;
    f32 angleDelta;
    f32 angleDistance;
    f32 wrappedDelta;

    for (i = 0; i < 3; i++) {
        componentOffset = i * 4;
        /* kept: the shared byte offset decides the emitted addressing of both loads */
        endAngle = *(f32 *) ((u8 *) b + componentOffset);
        startAngle = *(f32 *) ((u8 *) a + componentOffset);
        angleDelta = endAngle - startAngle;
        angleDistance = __builtin_fabsf(angleDelta);
        if (angleDistance < 3.1415903568267822f) {
            outAngles[i] = angleDelta * t + startAngle;
        } else {
            wrappedDelta = (6.2831807136535645f - angleDistance) * t;
            if (angleDelta > 0.0f) {
                outAngles[i] = startAngle - wrappedDelta;
            } else {
                outAngles[i] = startAngle + wrappedDelta;
            }
        }
    }
}

void floatLerp(f32 *outScalar, f32 startScalar, f32 endScalar, f32 t) {
    *outScalar = ((endScalar - startScalar) * t) + startScalar;
}

s32 cameraBlockGetFirst(void) {
    return D_0055A810[0];
}

/* Ease-out progress for the Q15 time n: a quadratic Bezier with control points a = 0.65 n,
 * b = 0.65 - 0.30 n and c = a + 0.35, evaluated at n and returned as a float in 0..1. */
f32 cameraCurveEaseOut(s32 n) {
    /* kept: the curve[] stores are never read but decide the emitted order */
    s32 curve[6];
    s32 bezierStartPoint;
    s32 bezierMiddlePoint;
    s32 bezierEndPoint;
    s32 firstLerp;
    s32 secondLerp;
    s32 curvePoint;
    f32 curveProgress;

    curveProgress = 0.0f;
    if (n > 0) {
        curveProgress = 1.0f;
        if (n <= 32767) {
            bezierStartPoint = (21312 * n) >> 15;
            bezierMiddlePoint = 21312 + ((-9856 * n) >> 15);
            bezierEndPoint = bezierStartPoint + 11456;
            curve[0] = bezierStartPoint;
            curve[1] = bezierMiddlePoint;
            curve[2] = bezierEndPoint;
            firstLerp = (((bezierMiddlePoint - bezierStartPoint) * n) >> 15) + bezierStartPoint;
            secondLerp = (((bezierEndPoint - bezierMiddlePoint) * n) >> 15) + bezierMiddlePoint;
            curve[4] = firstLerp;
            curve[5] = secondLerp;
            curvePoint = (((secondLerp - firstLerp) * n) >> 15) + firstLerp;
            curveProgress = curvePoint * 3.0517578125e-05f;
        }
    }
    return curveProgress;
}

/* Ease-in-out progress for the Q15 time n: the time is shifted by half a period, the same
 * quadratic Bezier as cameraCurveEaseOut is evaluated on it, and the result is recentred on 16384. */
f32 cameraCurveEaseInOut(s32 n) {
    /* kept: the curve[] stores are never read but decide the emitted order */
    s32 curve[6];
    s32 shiftedTime;
    s32 bezierStartPoint;
    s32 bezierMiddlePoint;
    s32 bezierEndPoint;
    s32 firstLerp;
    s32 secondLerp;
    s32 curvePoint;
    f32 curveProgress;

    shiftedTime = n;
    if (shiftedTime <= 0) {
        return 0.0f;
    }
    if (shiftedTime > 32767) {
        return 1.0f;
    }
    shiftedTime = n < 16384 ? n + 16384 : n - 16384;
    bezierStartPoint = ((shiftedTime * 3) << 13) >> 15;
    bezierMiddlePoint = 24576 + ((-(shiftedTime << 14)) >> 15);
    bezierEndPoint = bezierStartPoint + 8192;
    curve[1] = bezierMiddlePoint;
    curve[0] = bezierStartPoint;
    curve[2] = bezierEndPoint;
    firstLerp = (((bezierMiddlePoint - bezierStartPoint) * shiftedTime) >> 15) + bezierStartPoint;
    secondLerp = (((bezierEndPoint - bezierMiddlePoint) * shiftedTime) >> 15) + bezierMiddlePoint;
    curve[4] = firstLerp;
    curve[5] = secondLerp;
    curvePoint = (((secondLerp - firstLerp) * shiftedTime) >> 15) + firstLerp;
    curveProgress = curvePoint;
    if (shiftedTime > 16384) {
        curveProgress = curveProgress - 16384.0f;
    } else {
        curveProgress = curveProgress + 16384.0f;
    }
    return curveProgress * 3.0517578125e-05f;
}

/* .sbss, autobss: the uninitialized data of this file, in address order. */
static f32 gCameraTargetFloat;
