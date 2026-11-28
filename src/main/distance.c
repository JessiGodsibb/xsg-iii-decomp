#include "common.h"
#include "shared.h"

void vec2Scale(Vector4 *outVec, const Vector4 *inVec, f32 scale) {
    outVec->x = inVec->x * scale;
    outVec->y = inVec->y * scale;
}

float CheckDist2DXY(const Vector4 *fromPos, const Vector4 *toPos)
{
    return __builtin_sqrtf((toPos->x - fromPos->x) * (toPos->x - fromPos->x)
                           + (toPos->y - fromPos->y) * (toPos->y - fromPos->y));
}

void vec2Add(Vector4 *outVec, const Vector4 *lhsVec, const Vector4 *rhsVec) {
    outVec->x = lhsVec->x + rhsVec->x;
    outVec->y = lhsVec->y + rhsVec->y;
}

void vec2Sub(Vector4 *outVec, const Vector4 *lhsVec, const Vector4 *rhsVec) {
    outVec->x = lhsVec->x - rhsVec->x;
    outVec->y = lhsVec->y - rhsVec->y;
}

void vec2Scale(Vector4 *outVec, const Vector4 *inVec, f32 scale);
void vec2Length(f32 *outLength, Vector4 *inVec);

void vec2Normalize(Vector4 *outVec, Vector4 *inVec) {
    f32 length;

    vec2Length(&length, inVec);
    vec2Scale(outVec, inVec, 1.0f / length);
}

/* Length of the XY part of inVec, written through outLength (used to normalize in vec2Normalize). */
void vec2Length(f32 *outLength, Vector4 *inVec) {
    *outLength = __builtin_sqrtf(inVec->x * inVec->x + inVec->y * inVec->y);
}

void vec2ScaleAdd(Vector4 *outVec, const Vector4 *scaledVec, const Vector4 *addVec, f32 scale) {
    outVec->x = scaledVec->x * scale + addVec->x;
    outVec->y = scaledVec->y * scale + addVec->y;
}
