#include "common.h"

typedef float f32;

typedef int s32;

void blendWeightSetFull(f32 *blendWeight) {
    *blendWeight = 1.0f;
}

/* Steps a follow slot's blend weight down by 0.15 per call and adds 3.5 back
 * once it passes -3.5. Called for each active slot by followSlotsUpdate (tu274.c). */
void followBlendStep(f32 *blendWeight) {
    f32 steppedWeight;

    steppedWeight = *blendWeight - 0.15f;
    *blendWeight = steppedWeight;
    if (steppedWeight < -3.5f) {
        *blendWeight = steppedWeight + 3.5f;
    }
}

s32 fractionSquareTo30(f32 *fraction) {
    f32 fractionValue;

    fractionValue = *fraction;
    if (fractionValue <= 0.0f) {
        return 0;
    }
    return fractionValue * fractionValue * 30.0f;
}

s32 fractionInvSquareTo128(f32 *fraction) {
    f32 squareComplement;

    if (*fraction <= 0.0f) {
        return 0x80;
    }
    squareComplement = *fraction * *fraction;
    squareComplement = 1.0f - squareComplement;
    return squareComplement * 128.0f;
}

extern f32 sinf(f32 angle);

/* Returns a 0..128 pulse while the blend weight is negative, |sin(-weight * 6.28 / 7)| * 128,
 * and 0 otherwise. The constant 0.89714294 is 6.28 / 7 as written in the original. */
s32 followBlendPulse(f32 *blendWeight) {
    if (0.0f <= *blendWeight) {
        return 0;
    }
    return __builtin_fabsf(sinf(-*blendWeight * 0.89714294f)) * 128.0f;
}
