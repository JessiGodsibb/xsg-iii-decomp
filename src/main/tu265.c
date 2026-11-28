#include "common.h"
#include "shared.h"
#include "vu0_macro.h"
#include "main/xgl_2.h"

typedef struct Vector2 {
    float x;
    float y;
} Vector2;

typedef unsigned char u8;

extern u8 D_0055AF80[16];
extern u8 D_0055AF90[16];

typedef int s32;

/* Camera wave screen mapping state set by cameraWaveScreenMapSet. The symbol names stay: static
   data names reach the object file, so a rename breaks the byte-identical gate.
   D_005513D8 scale x, D_005513DC scale y, D_005513E0 inverse scale x,
   D_005513E4 inverse scale y, D_005513E8 origin x, D_005513EC origin y. */
static float D_005513D8;
static float D_005513DC;
static float D_005513E0;
static float D_005513E4;
static float D_005513E8;
static float D_005513EC;

/* Stores the viewport rectangle (dest: origin xy, far corner zw), its
   scale from the source size, and the source size itself. */
void cameraWaveScreenMapSet(DoublewordVector4 *viewportRect, const Vector2 *sourceExtent) {
    float scaleX;
    float scaleY;

    /* kept: the int subtraction, then the float conversion, is the emitted order */
    scaleX = sourceExtent->x / __builtin_fabsf((float) ((int) viewportRect->vector.z - (int) viewportRect->vector.x));
    scaleY = sourceExtent->y / __builtin_fabsf((float) ((int) viewportRect->vector.w - (int) viewportRect->vector.y));
    D_005513E8 = viewportRect->vector.x;
    D_005513EC = viewportRect->vector.y;
    ((u64 *) D_0055AF80)[0] = viewportRect->words[0];
    ((u64 *) D_0055AF80)[1] = viewportRect->words[1];
    D_005513D8 = scaleX;
    D_005513DC = scaleY;
    D_005513E0 = 1.0f / scaleX;
    D_005513E4 = 1.0f / scaleY;
    *(Vector2 *) D_0055AF90 = *sourceExtent;
}

/* Maps a screen point to wave space: origin-relative, scaled by D_005513D8/D_005513DC. */
void cameraWaveScreenToWave(Vector2 *wavePoint, const Vector2 *screenPoint) {
    wavePoint->x = (screenPoint->x - D_005513E8) * D_005513D8;
    wavePoint->y = (screenPoint->y - D_005513EC) * D_005513DC;
}

extern float D_0055AF88[2];
extern float D_0055AF8C[2];

/* Maps a wave point back to the screen; the source-size and zero
   coordinates are the two edge cases that use saved values. */
void cameraWavePointToScreen(Vector2 *screenPoint, const Vector2 *wavePoint) {
    if (wavePoint->x == ((Vector2 *) D_0055AF90)->x) {
        screenPoint->x = D_0055AF88[0];
    } else if (wavePoint->x == 0.0f) {
        screenPoint->x = ((Vector4 *) D_0055AF80)->x;
    } else {
        screenPoint->x = wavePoint->x * D_005513E0 + D_005513E8;
    }
    if (wavePoint->y == ((Vector2 *) D_0055AF90)->y) {
        screenPoint->y = D_0055AF8C[0];
    } else if (wavePoint->y == 0.0f) {
        screenPoint->y = ((Vector4 *) D_0055AF80)->y;
    } else {
        screenPoint->y = wavePoint->y * D_005513E4 + D_005513EC;
    }
}

typedef signed char s8;

typedef float f32;

typedef struct CameraWaveSlot {
    s8 waveMode;
    u8 unmodeled_01[3];
    f32 cycleLength;
    f32 duration;
    f32 phaseDelay;
    f32 elapsed;
    f32 blend;
    u8 unmodeled_18[8];
    AlignedVector4 startVector;
    AlignedVector4 endVector;
    Vector4 blendCurrent;
    Vector4 jitterOffset;
} CameraWaveSlot;

extern CameraWaveSlot gCameraSlots[6];
void *memset(void *, int, unsigned int);

void cameraSlotsClear(void) {
    memset(gCameraSlots, 0, 0x240);
}

s32 cameraPendingSave();
s32 cameraWaveSlotStep();

void cameraSlotsUpdate(void)
{
  s32 cameraSlotIndex;
  CameraWaveSlot *cameraSlot;
  cameraSlot = gCameraSlots;
  for (cameraSlotIndex = 0; cameraSlotIndex < 6; cameraSlotIndex++)
  {
    if (cameraSlot->waveMode != 0)
    {
      cameraPendingSave();
      if (cameraWaveSlotStep(cameraSlot) != 0)
      {
        cameraSlot->waveMode = 0;
      }
    }
    cameraSlot++;
  }

}

void cameraSlotsClear();

void cameraSlotsReset(void) {
    cameraSlotsClear();
}

/* Starts wave slot `waveSlotIndex` with a new mode, its start and end vectors and a
   zeroed phase and timing; ignored when the slot or a size is out of range. */
void cameraWaveSlotStart(s32 waveSlotIndex, s32 waveKind, Vector4 *waveStart, Vector4 *waveEnd, s32 sourceWidth, s32 sourceHeight) {
    if ((u32) waveSlotIndex >= 6) {
        return;
    }
    if (waveKind >= 14) {
        return;
    }
    if (waveKind < 0) {
        return;
    }
    if ((f32) sourceWidth <= 0.0f) {
        return;
    }
    if ((f32) sourceHeight <= 0.0f) {
        return;
    }
    gCameraSlots[waveSlotIndex].waveMode = waveKind;
    gCameraSlots[waveSlotIndex].startVector = *waveStart;
    gCameraSlots[waveSlotIndex].endVector = *waveEnd;
    gCameraSlots[waveSlotIndex].cycleLength = (f32) sourceWidth;
    gCameraSlots[waveSlotIndex].duration = (f32) sourceHeight;
    gCameraSlots[waveSlotIndex].phaseDelay = 0.0f;
    gCameraSlots[waveSlotIndex].elapsed = 0.0f;
    gCameraSlots[waveSlotIndex].blend = 9999.0f;
    memset(&gCameraSlots[waveSlotIndex].blendCurrent, 0, 16);
}

f32 floatWrapToPeriod(f32 value, f32 period);

/* Updates wave slot `waveSlotIndex` in place: wraps the running phase into the source
   width (or clears it), then stores the new mode and vectors. */
void cameraWaveSlotUpdate(s32 waveSlotIndex, s32 waveKind, Vector4 *waveStart, Vector4 *waveEnd, s32 sourceWidth, s32 sourceHeight) {
    CameraWaveSlot *waveSlot;
    CameraWaveSlot *slotArray;
    CameraWaveSlot *waveSlotRef;

    if ((u32) waveSlotIndex >= 6) {
        return;
    }
    if (waveKind >= 14) {
        return;
    }
    if (waveKind < 0) {
        return;
    }
    if ((f32) sourceWidth <= 0.0f) {
        return;
    }
    if ((f32) sourceHeight <= 0.0f) {
        return;
    }
    slotArray = gCameraSlots;
    waveSlot = slotArray + waveSlotIndex;
    if (waveSlot->cycleLength != 0.0f) {
        waveSlot->phaseDelay = floatWrapToPeriod(waveSlot->phaseDelay + gCameraSlots[waveSlotIndex].elapsed, waveSlot->cycleLength);
    } else {
        waveSlot->phaseDelay = 0.0f;
    }
    waveSlotRef = gCameraSlots + waveSlotIndex;
    gCameraSlots[waveSlotIndex].waveMode = waveKind;
    gCameraSlots[waveSlotIndex].startVector = *waveStart;
    gCameraSlots[waveSlotIndex].endVector = *waveEnd;
    waveSlotRef->cycleLength = (f32) sourceWidth;
    waveSlotRef->duration = (f32) sourceHeight;
    gCameraSlots[waveSlotIndex].elapsed = 0.0f;
}

f32 floatWrapToPeriod(f32 unwrapped, f32 period) {
    f32 remainder;

    remainder = unwrapped;
    if (period <= remainder) {
        do {
            remainder -= period;
        } while (period <= remainder);
    }
    return remainder;
}

typedef struct Vector3 {
    float x;
    float y;
    float z;
} Vector3;

void cameraWaveAddToSourceSlotOne(int unused, const Vector3 *a, const Vector3 *b);
void cameraWaveAddToSourceSlotZero(int unused, const Vector3 *a, const Vector3 *b);
void cameraWaveAddWorldOffset(int unused, const Vector3 *a, const Vector3 *b);
void vector3fLerp(Vector4 *out, const Vector4 *a, const Vector4 *b, f32 t);
u32 xglSRand(void);
f32 sinf(f32);
f32 cosf(f32);

/* Advances wave slot `waveSlot` by one frame: lerps the wave position, adds the
   per-kind wave offset, then applies it with cameraWaveAddToSourceSlotOne/cameraWaveAddToSourceSlotZero/cameraWaveAddWorldOffset.
   Returns nonzero when the slot has run its duration. */
s32 cameraWaveSlotStep(CameraWaveSlot *waveSlot) {
    f32 floatWrapToPeriod(f32 value, f32 period);
    Vector4 wavePosition;
    Vector4 waveOffset;
    f32 timeStep;
    f32 cyclePhase;
    f32 blendWeight;
    f32 previousTime;
    f32 waveSample;

    timeStep = xglStudioGetCamera2(0)->defaultScale;
    waveSlot->elapsed += timeStep;
    vector3fLerp(&wavePosition, &waveSlot->startVector, &waveSlot->endVector, waveSlot->elapsed / waveSlot->duration);
    if (waveSlot->waveMode < 4) {
        cyclePhase = floatWrapToPeriod(waveSlot->elapsed + waveSlot->phaseDelay, waveSlot->cycleLength) / waveSlot->cycleLength;
        waveOffset.x = cyclePhase;
        waveSample = sinf(cyclePhase * 6.283184f);
        waveOffset.x = waveSample;
        waveOffset.z = waveSample;
        waveOffset.y = waveSample;
    } else if (waveSlot->waveMode < 7) {
        cyclePhase = floatWrapToPeriod(waveSlot->elapsed + waveSlot->phaseDelay, waveSlot->cycleLength) / waveSlot->cycleLength;
        waveOffset.x = cyclePhase;
        waveSample = sinf(cyclePhase * 3.141592f);
        waveOffset.x = waveSample;
        waveOffset.z = waveSample;
        waveOffset.y = waveSample;
    } else {
        previousTime = waveSlot->elapsed - timeStep;
        if (previousTime + waveSlot->phaseDelay == 0.0f) {
            memset(&waveSlot->blendCurrent, 0, 32);
        }
        blendWeight = floatWrapToPeriod(previousTime + waveSlot->phaseDelay, waveSlot->cycleLength) / waveSlot->cycleLength;
        blendWeight = (1.0f - cosf(blendWeight * 3.14f)) * 0.5f;
        if (blendWeight <= waveSlot->blend) {
            waveSlot->blendCurrent = waveSlot->jitterOffset;
            if (waveSlot->duration <= previousTime + waveSlot->cycleLength) {
                memset(&waveSlot->jitterOffset, 0, 16);
            } else {
                waveSlot->jitterOffset.x = ((s32) (xglSRand() % 200) - 100) * 0.01f;
                waveSlot->jitterOffset.y = ((s32) (xglSRand() % 200) - 100) * 0.01f;
                waveSlot->jitterOffset.z = ((s32) (xglSRand() % 200) - 100) * 0.01f;
            }
        }
        vector3fLerp(&waveOffset, &waveSlot->blendCurrent, &waveSlot->jitterOffset, blendWeight);
        waveSlot->blend = blendWeight;
    }
    switch (waveSlot->waveMode) {
    case 1:
    case 4:
    case 11:
        cameraWaveAddToSourceSlotOne(waveSlot, &wavePosition, &waveOffset);
        break;
    case 2:
    case 5:
    case 12:
        cameraWaveAddToSourceSlotZero(waveSlot, &wavePosition, &waveOffset);
        break;
    case 3:
    case 6:
    case 13:
        cameraWaveAddWorldOffset(waveSlot, &wavePosition, &waveOffset);
        break;
    default:
        return 1;
    }
    return waveSlot->duration <= waveSlot->elapsed;
}

/* One-member union: the view of a source vector slot that the wave adds into. */
typedef union WaveSourceVector {
    Vector3 v;
} WaveSourceVector;

extern WaveSourceVector *gCameraSourcePointers[];

/* Adds the componentwise product of the wave position and offset to source slot 1. */
void cameraWaveAddToSourceSlotOne(int unused, const Vector3 *wavePosition, const Vector3 *waveOffset) {
    gCameraSourcePointers[1]->v.x += wavePosition->x * waveOffset->x;
    gCameraSourcePointers[1]->v.y += wavePosition->y * waveOffset->y;
    gCameraSourcePointers[1]->v.z += wavePosition->z * waveOffset->z;
}

/* Same as cameraWaveAddToSourceSlotOne, into source slot 0. */
void cameraWaveAddToSourceSlotZero(int unused, const Vector3 *wavePosition, const Vector3 *waveOffset) {
    gCameraSourcePointers[0]->v.x += wavePosition->x * waveOffset->x;
    gCameraSourcePointers[0]->v.y += wavePosition->y * waveOffset->y;
    gCameraSourcePointers[0]->v.z += wavePosition->z * waveOffset->z;
}

void xglStudioCameraVectorFromScale(Vector4 *dst, const Vector4 *src);

/* Scales the wave position by the wave offset, transforms the product with
   xglStudioCameraVectorFromScale, and adds it to source slot 0 with a VU0 vector add. */
void cameraWaveAddWorldOffset(int unused, const Vector3 *wavePosition, const Vector3 *waveOffset) {
    AlignedVector4 worldOffset;
    AlignedVector4 scaledOffset;

    scaledOffset.x = wavePosition->x * waveOffset->x;
    scaledOffset.y = wavePosition->y * waveOffset->y;
    scaledOffset.z = wavePosition->z * waveOffset->z;
    scaledOffset.w = 1.0f;
    xglStudioCameraVectorFromScale(&worldOffset, &scaledOffset);
    Vu0AddVector(gCameraSourcePointers[0], gCameraSourcePointers[0], &worldOffset);
}

extern s32 gCameraLastActorSlot[1];

void battleClearFlag(void) {
    gCameraLastActorSlot[0] = 0;
}

typedef struct CameraAnim {
    u8 unmodeled_00[16];
    Vector4 position;
    u8 unmodeled_20[4];
    s32 lookAtActorSlot;
    s32 cameraActorSlot;
    f32 radiusBase;
    Vector4 endAngles;
    Vector4 startAngles;
    s32 transitionStep;
    s32 started;
} CameraAnim;

extern s8 D_003E0174[];
extern Vector4 *D_003E3354[];
void actorSlotGetVector();
void cameraAnglesBetween();
void cameraAnglesWrapPi();
void cameraSourcesCopyFromObject();
f32 progressCurveQ15A(s32 index);
void cameraAnglesLerp(f32 *outAngles, f32 *a, f32 *b, f32 t);
f32 actorSlotGetRadius();
void textTagPlaceOffset(CameraAnim *anim, Vector4 *a, Vector4 *b, f32 r);

/* Camera anim update: aims from the camera actor (lowered 10 units) at the look-at
   actor (raised 2 units) and lerps the position from startAngles to endAngles over
   16 steps, then places the text tag and records the look-at actor. */
void cameraAnimUpdate(CameraAnim *anim) {
    Vector4 lookAtTarget;
    Vector4 cameraSubject;
    s32 lerpWeight;
    f32 actorRadius;
    s32 *lastActorSlot = gCameraLastActorSlot;

    actorSlotGetVector(&lookAtTarget, anim->lookAtActorSlot, 0);
    lookAtTarget.y = lookAtTarget.y + 2.0f;
    if (anim->started == 0) {
        actorSlotGetVector(&cameraSubject, anim->cameraActorSlot, 1);
        cameraSubject.y = cameraSubject.y + -10.0f;
        cameraAnglesBetween(&anim->endAngles, &cameraSubject, &lookAtTarget);
        cameraAnglesWrapPi(&anim->endAngles);
        anim->startAngles = *D_003E3354[0];
        cameraAnglesWrapPi(&anim->startAngles);
        if (!(D_003E0174[0] == 3 && *lastActorSlot == anim->lookAtActorSlot)) {
            anim->transitionStep = 15;
        } else {
            anim->transitionStep = 0;
        }
        anim->started = 1;
    }
    if (anim->transitionStep < 15) {
        anim->transitionStep = anim->transitionStep + 1;
    }
    if (anim->transitionStep < 16) {
        lerpWeight = (s32) ((f32) anim->transitionStep / 15.0f * 32768.0f);
        /* the anim fields are Vector4 and the lerp takes float arrays: the casts only change the pointer type */
        cameraAnglesLerp((f32 *) &anim->position, (f32 *) &anim->startAngles, (f32 *) &anim->endAngles, progressCurveQ15A(lerpWeight));
        actorRadius = actorSlotGetRadius(anim->lookAtActorSlot);
        textTagPlaceOffset(anim, &lookAtTarget, &anim->position, anim->radiusBase + actorRadius);
    }
    if (anim->transitionStep == 15) {
        anim->transitionStep = 9999;
    }
    cameraSourcesCopyFromObject(anim);
    *lastActorSlot = anim->lookAtActorSlot;
}

CameraWaveSlot gCameraSlots[6];
u8 gTextLineBuffer[16];

s32 gCameraLastActorSlot[1] = { 0 };
