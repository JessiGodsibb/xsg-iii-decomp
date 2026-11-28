#include "common.h"
#include "shared.h"

typedef int s32;

typedef float f32;

/* One 0xD0-byte effect slot of the table at effectSlotTable (24 entries; the caller of effectSlotRelease tests active). */
typedef struct EffectSlot {
    s32 active;                     /* +0x00: 1 while the slot is live */
    unsigned char unk_04[0xC];
    s32 tagFlags;                   /* +0x10: bit 0 is tested by the caller; stepStateResetToPending sets 0x800 */
    s32 tagRef;                     /* +0x14: cleared by stepStateResetToPending */
    unsigned char unk_18[0xC0 - 0x18];
    s32 effectKind;                 /* +0xC0 */
    f32 level;                      /* +0xC4 */
    f32 alpha;                      /* +0xC8 */
    f32 unk_CC;                     /* +0xCC: 1000.0f on start */
} EffectSlot;

s32 rgDispModelGetActorId(void);

void effectSlotStart(EffectSlot *effectSlot, s32 effectKind)
{
  EffectSlot **slotAlias;
  effectSlot->effectKind = effectKind;
  slotAlias = &effectSlot;
  (*slotAlias)->active = 1;
  (*slotAlias)->level = 5.0f;
  effectSlot->alpha = 1.0f;
  (*slotAlias)->unk_CC = 1000.0f;
  /* the original call passes effectKind; the definition is src/main/tu103.c:64 */
  ((s32 (*)(s32 slotNumber)) rgDispModelGetActorId)(effectKind);
}

extern f32 D_0054F3A0;
extern void *gCameraSourcePointers[];
f32 xglAtan2(f32 y, f32 x);
void xglProjectPointToScreen(f32 *x, f32 *y, Vector4 *point);
void xglStudioSetActiveCameraMatrices(void);
void xglStudioCameraPlaneOffset(f32 *point, f32 x, f32 y);
void textStepSetPosition(void *state, Vector4 *vec);
void movieSlotSetRectFromVector(void *state, Vector4 *vec, f32 *scale);
void textStepUpdateFrame(void *state);
void stepStateFetchOffset(f32 *a, f32 *b, void *state);
void stepStateSetBaseScale(void *state, f32 scale);
void stepStateSetSecondaryScale(void *state, f32 scale);
void vec2Scale(f32 *dst, f32 *src, f32 scale);
f32 cosf(f32 angle);
f32 sinf(f32 angle);
f32 xglPointLength(Vector4 *a, Vector4 *b);

static inline void VuAddVector4(Vector4 *sum, Vector4 *first, Vector4 *second) {
    __asm__ __volatile__(
        "lqc2 $vf20,0(%1)\n lqc2 $vf21,0(%2)\n vadd.xyzw $vf20,$vf20,$vf21\n sqc2 $vf20,0(%0)"
        :
        : "r"(sum), "r"(first), "r"(second)
        : "memory");
}

struct EffectSource;
struct EffectPoint;
void effectSourceAnchorGet(DoublewordAlignedVector4 *anchorPoint, const struct EffectSource *effectSource);
f32 effectPointFalloffAt(f32 falloffRadius, struct EffectPoint *originPoint, struct EffectPoint *sourcePoint);

/* effectPointFalloffAt is called with a fourth argument (the anchored point) that its three-parameter definition ignores. */
typedef f32 (*EffectFalloffFn)(f32, struct EffectPoint *, struct EffectPoint *, Vector4 *);

/*
 * Per-frame update of one movie effect slot (movieUpdateSlots in tu282 calls it
 * for each active slot). Projects the slot anchor, positions the step block and
 * sets its scale values from the camera distance.
 */
void effectSlotUpdate(EffectSlot *effectSlot) {
    Vector4 offsetVector;
    DoublewordAlignedVector4 slotWorldPos;
    Vector4 anchoredPos;
    f32 scaledOffset[2];
    f32 halfScaledOffset[2];
    f32 falloffStrength;
    f32 cameraDistance;
    f32 stepRatio;
    f32 stepSpeed;
    struct EffectPoint *actorPoint;
    struct EffectSource *effectSource;
    f32 cosAngle;
    f32 sinAngle;
    s32 *effectStepBlock;

    effectStepBlock = &effectSlot->tagFlags;
    /* the original calls pass a slot number; the definition is src/main/tu103.c:64 */
    actorPoint = (struct EffectPoint *) ((s32 (*)(s32 slotNumber)) rgDispModelGetActorId)(0);
    effectSource = (struct EffectSource *) ((s32 (*)(s32 slotNumber)) rgDispModelGetActorId)(effectSlot->effectKind);
    effectSourceAnchorGet(&slotWorldPos, effectSource);

    if (effectSlot->unk_CC == 1000.0f) {
        xglStudioSetActiveCameraMatrices();
        xglProjectPointToScreen(&offsetVector.x, &offsetVector.y, &slotWorldPos);
        effectSlot->unk_CC = xglAtan2(-offsetVector.y * 0.5f, 320.0f - offsetVector.x);
    }
    cosAngle = cosf(effectSlot->unk_CC);
    sinAngle = sinf(effectSlot->unk_CC);
    xglStudioCameraPlaneOffset(&offsetVector, cosAngle * 0.25f, sinAngle * -0.25f);
    VuAddVector4(&anchoredPos, &offsetVector, &slotWorldPos);
    textStepSetPosition(effectStepBlock, &anchoredPos);
    vec2Scale(scaledOffset, (f32 *) &effectSlot->unk_18[0x20 - 0x18], effectSlot->alpha * D_0054F3A0);
    vec2Scale(halfScaledOffset, scaledOffset, 0.5f);
    xglStudioCameraPlaneOffset(&offsetVector, (halfScaledOffset[0] * cosAngle) - halfScaledOffset[0], scaledOffset[1] + 0.25f);
    VuAddVector4(&offsetVector, &anchoredPos, &offsetVector);
    movieSlotSetRectFromVector(effectStepBlock, &offsetVector, scaledOffset);
    stepStateFetchOffset(&stepRatio, &stepSpeed, effectStepBlock);
    stepSpeed = stepSpeed * (effectSlot->alpha * 1.25f);
    stepRatio = ((((f32 *) effectStepBlock)[11]) - (((f32 *) effectStepBlock)[9])) / (stepSpeed * 16.0f);
    if (stepRatio > 1.0f) {
        stepRatio = 1.0f / stepRatio;
        vec2Scale(scaledOffset, scaledOffset, stepRatio);
        vec2Scale(halfScaledOffset, scaledOffset, 0.5f);
        xglStudioCameraPlaneOffset(&offsetVector, (halfScaledOffset[0] * cosAngle) - halfScaledOffset[0], scaledOffset[1] + (stepRatio * 0.25f));
        VuAddVector4(&offsetVector, &anchoredPos, &offsetVector);
        movieSlotSetRectFromVector(effectStepBlock, &offsetVector, scaledOffset);
    }
    falloffStrength = ((EffectFalloffFn) effectPointFalloffAt)(
        effectSlot->level, actorPoint, (struct EffectPoint *) effectSource, &anchoredPos);
    stepStateSetSecondaryScale(effectStepBlock, falloffStrength);
    cameraDistance = xglPointLength((Vector4 *) &slotWorldPos, gCameraSourcePointers[0]);
    stepStateSetBaseScale(effectStepBlock, cameraDistance);
    textStepUpdateFrame(effectStepBlock);
}

s32 stepStateResetToPending(void *);
void *memset(void *destination, s32 value, unsigned int size);

void effectSlotRelease(EffectSlot *effectSlot) {
    stepStateResetToPending(&effectSlot->tagFlags);
    memset(effectSlot, 0, 0xD0);
}

void effectSlotSetLevel(EffectSlot *effectSlot, f32 newLevel) {
    effectSlot->level = newLevel;
}

void effectSlotSetAlpha(EffectSlot *effectSlot, f32 newAlpha) {
    effectSlot->alpha = newAlpha;
}

f32 effectPulseCurve(f32 pulsePhase) {
    f32 rampValue;

    rampValue = (pulsePhase * 1.5f) - 0.25f;
    if (rampValue <= 0.0f) {
        rampValue = 0.0f;
    }
    if (rampValue >= 1.0f) {
        rampValue = 1.0f;
    }
    return (2.0f * (1.0f - (rampValue * rampValue))) - 1.0f;
}

/* Pulse envelope: the clamped phase ramp is squared, then mapped to sin((1 - ramp^2) * pi) * 0.5. */
f32 effectPulseSinCurve(f32 pulsePhase) {
    f32 rampValue;

    rampValue = (pulsePhase * 1.5f) - 0.25f;
    if (rampValue <= 0.0f) {
        rampValue = 0.0f;
    }
    if (rampValue >= 1.0f) {
        rampValue = 1.0f;
    }
    rampValue = rampValue * rampValue;
    return sinf((1.0f - rampValue) * 3.141592f) * 0.5f;
}

typedef struct EffectSource {
    unsigned char unk_00[0x10];
    Vector4 pos;
    DoublewordAlignedVector4 saved;
} EffectSource;

/* Anchor point of an effect source: its saved point, lowered by 0.95 of pos.y. */
void effectSourceAnchorGet(DoublewordAlignedVector4 *anchorPoint, const EffectSource *effectSource) {
    *anchorPoint = effectSource->saved;
    anchorPoint->y += effectSource->pos.y * 0.95f;
}

typedef struct EffectPoint {
    unsigned char unk_00[0x20];
    Vector4 pos;
    unsigned char unk_30[0x68];
    f32 strength;
} EffectPoint;

/* Strength of sourcePoint at originPoint: zero beyond falloffRadius, linear fade over the 1.5 units inside it. */
f32 effectPointFalloffAt(f32 falloffRadius, EffectPoint *originPoint, EffectPoint *sourcePoint) {
    f32 pointStrength;
    f32 pointDistance;

    pointStrength = sourcePoint->strength;
    pointDistance = xglPointLength(&originPoint->pos, &sourcePoint->pos);
    if (falloffRadius < pointDistance) {
        return 0.0f;
    }
    if ((falloffRadius - 1.5f) <= pointDistance) {
        pointStrength = pointStrength * (-(pointDistance - falloffRadius) / 1.5f);
    }
    return pointStrength;
}
