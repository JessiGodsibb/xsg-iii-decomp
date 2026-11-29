#include "common.h"

#include "shared.h"
float atan2f(float y, float x);

/* Turns currentAngle toward the heading of (deltaX, deltaY) by at most maxStep, the short way round the circle.
   Returns the heading itself when one step reaches it. Returns currentAngle unchanged when the delta is zero. */
float angleTurnTowardHeading(float deltaY, float deltaX, float currentAngle, float maxStep) {
    float headingTarget;
    float fromWrapped;
    float toWrapped;
    float newAngle;

    newAngle = currentAngle;
    if (deltaY != 0.0f || deltaX != 0.0f) {
        headingTarget = atan2f(deltaY, deltaX);
        fromWrapped = headingTarget;
        toWrapped = currentAngle;
        if (headingTarget < 0.0f) {
            fromWrapped = headingTarget + 3.1415927f + 3.1415927f;
        }
        if (currentAngle < 0.0f) {
            toWrapped = currentAngle + 3.1415927f + 3.1415927f;
        }
        if (__builtin_fabsf(fromWrapped - toWrapped) < 3.1415927f) {
            if (toWrapped - fromWrapped < 0.0f) {
                toWrapped = toWrapped + maxStep;
                newAngle = currentAngle + maxStep;
                if (fromWrapped < toWrapped) {
                    newAngle = headingTarget;
                }
            } else {
                toWrapped = toWrapped - maxStep;
                newAngle = currentAngle - maxStep;
                if (toWrapped < fromWrapped) {
                    newAngle = headingTarget;
                }
            }
        } else if (toWrapped - fromWrapped < 0.0f) {
            newAngle = currentAngle - maxStep;
            toWrapped = toWrapped - maxStep;
            if (toWrapped < 0.0f) {
                toWrapped = toWrapped + 6.2831855f;
                if (toWrapped < fromWrapped) {
                    newAngle = headingTarget;
                }
            }
        } else {
            newAngle = currentAngle + maxStep;
            toWrapped = toWrapped + maxStep;
            if (6.2831855f < toWrapped) {
                toWrapped = toWrapped - 6.2831855f;
                if (fromWrapped < toWrapped) {
                    newAngle = headingTarget;
                }
            }
        }
    }
    return newAngle;
}

/* Moves fromAngle toward toAngle by at most maxStep, the short way round the circle, and returns the new angle. */
float angleStepTowardTarget(float fromAngle, float toAngle, float maxStep) {
    float fromWrapped;
    float toWrapped;

    if (fromAngle == toAngle) {
        return toAngle;
    }
    fromWrapped = fromAngle;
    toWrapped = toAngle;
    if (fromAngle < 0.0f) {
        fromWrapped = fromAngle + 3.1415927f + 3.1415927f;
    }
    if (toAngle < 0.0f) {
        toWrapped = toAngle + 3.1415927f + 3.1415927f;
    }
    if (__builtin_fabsf(fromWrapped - toWrapped) < 3.1415927f) {
        if (toWrapped - fromWrapped < 0.0f) {
            toWrapped = toWrapped + maxStep;
            toAngle = toAngle + maxStep;
            if (fromWrapped < toWrapped) {
                toAngle = fromAngle;
            }
        } else {
            toWrapped = toWrapped - maxStep;
            toAngle = toAngle - maxStep;
            if (toWrapped < fromWrapped) {
                toAngle = fromAngle;
            }
        }
    } else if (toWrapped - fromWrapped < 0.0f) {
        toAngle = toAngle - maxStep;
        toWrapped = toWrapped - maxStep;
        if (toWrapped < 0.0f) {
            toWrapped = toWrapped + 6.2831855f;
            if (toWrapped < fromWrapped) {
                toAngle = fromAngle;
            }
        }
    } else {
        toAngle = toAngle + maxStep;
        toWrapped = toWrapped + maxStep;
        if (6.2831855f < toWrapped) {
            toWrapped = toWrapped - 6.2831855f;
            if (fromWrapped < toWrapped) {
                toAngle = fromAngle;
            }
        }
    }
    return toAngle;
}

u32 xglSRand(void);
float xglSin(float angle);
float xglCos(float angle);

/* Writes src moved by radius in XZ along a random direction (whole degrees from xglSRand) into dst. */
void vectorRandomOffsetXZ(Vector4 *dst, const Vector4 *src, float radius) {
    float angle;

    angle = (float) (int) (xglSRand() % 360) * 3.1415927f / 180.0f;
    *dst = *src;
    dst->x += radius * xglSin(angle);
    dst->z += radius * xglCos(angle);
}

typedef struct VectorSet {
    u8 unmodeled_00[8];
    u16 vectorIndex[3]; /* indexes of 16-byte vectors in VectorSetList.vectorTable */
    u16 unmodeled_0E;
} VectorSet;

typedef struct VectorSetList {
    u16 vectorSetCount;
    u8 unmodeled_02[2];
    u8 *vectorTable;
    u8 unmodeled_08[8];
    VectorSet vectorSets[1];
} VectorSetList;

extern float gVectorSetScale;
int isOutsideRadiusXZ(const Vector4 *point, int channel, float radius);
void xglVectorScale(Vector4 *destination, const Vector4 *source, float scale);

/* Picks a random vector set of list, sums its three vectors and scales the sum by gVectorSetScale, and writes it to dst when it is
   not outside the radius of the channel. Tries each vector set once and writes nothing when every try is outside. */
void vectorSetPickRandomPoint(Vector4 *dst, int channel, VectorSetList *list, float radius) {
    AlignedVector4 scaled;
    VectorSet *vectorSet;
    u8 *vectorTable;
    int vectorSetIndex;
    int tryCount;
    int isOutside;

    if (list != 0) {
        tryCount = 0;
        vectorSetIndex = (u16) (xglSRand() % list->vectorSetCount);
        if (list->vectorSetCount != 0) {
            do {
                vectorSet = list->vectorSets + vectorSetIndex;
                vectorTable = list->vectorTable;
                scaled = *(const AlignedVector4 *) ((u8 *) ((int) vectorSet->vectorIndex[0] * 16 + (int) vectorTable));
                __asm__ __volatile__("lqc2 $vf1, 0(%0)\n"
                                     "lqc2 $vf2, 0(%1)\n"
                                     "vadd.xyz $vf1, $vf1, $vf2\n"
                                     "sqc2 $vf1, 0(%0)\n"
                                     :
                                     : "r"(&scaled), "r"((u8 *) ((int) vectorSet->vectorIndex[1] * 16 + (int) vectorTable))
                                     : "memory");
                __asm__ __volatile__("lqc2 $vf1, 0(%0)\n"
                                     "lqc2 $vf2, 0(%1)\n"
                                     "vadd.xyz $vf1, $vf1, $vf2\n"
                                     "sqc2 $vf1, 0(%0)\n"
                                     :
                                     : "r"(&scaled), "r"((u8 *) ((int) vectorSet->vectorIndex[2] * 16 + (int) vectorTable))
                                     : "memory");
                vectorSetIndex = vectorSetIndex + 1;
                xglVectorScale(&scaled, &scaled, gVectorSetScale);
                tryCount += 1;
                isOutside = isOutsideRadiusXZ(&scaled, channel, radius);
                if (isOutside == 0) {
                    *dst = scaled;
                    return;
                }
                vectorSetIndex = vectorSetIndex % list->vectorSetCount;
            } while (tryCount < list->vectorSetCount);
        }
    }
}

INCLUDE_ASM("asm/main/nonmatchings/tu305", func_002861C8);

INCLUDE_ASM("asm/main/nonmatchings/tu305", func_002863F8);
