/*
 * OV04 original TU 18: 0x00a9fb30..0x00a9fe40 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov04/tu018.h"

typedef int s32;

/* Moves approachFrom toward approachTo by one stepDivisor-th of the remaining distance (returns approachFrom when equal). */
f32 floatApproach(f32 approachFrom, f32 approachTo, f32 stepDivisor) {
    if (approachFrom == approachTo) {
        return approachFrom;
    }
    return approachFrom + ((approachTo - approachFrom) / stepDivisor);
}

f32 angleApproach(f32 current, f32 target, f32 divisor)
{
    if (current == target) {
        return current;
    }
    target -= current;
    if (__builtin_fabsf(target) < 3.1415927f) {
        current += target / divisor;
    } else if (target < -3.1415927f) {
        current += (target + 6.2831855f) / divisor;
    } else {
        current -= (6.2831855f - target) / divisor;
    }
    if (current <= -3.1415927f) {
        current += 6.2831855f;
    }
    if (current >= 3.1415927f) {
        current -= 6.2831855f;
    }
    return current;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu018", func_00A9FC88);

s32 intMaxCapped(s32 leftValue, s32 rightValue, s32 limit) {
    s32 larger;

    larger = leftValue;
    if (leftValue < rightValue) {
        larger = rightValue;
    }
    return (limit < larger) ? limit : larger;
}

void OuterProduct(const Vector4 *a, const Vector4 *b, Vector4 *out)
{
    DoublewordAlignedVector4 cross;

    cross.x = a->y * b->z - a->z * b->y;
    cross.y = a->z * b->x - a->x * b->z;
    cross.z = a->x * b->y - a->y * b->x;
    *out = cross;
}
