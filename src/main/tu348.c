#include "common.h"
#include "shared.h"

typedef signed char s8;
typedef unsigned char u8;
typedef int s32;
typedef float f32;

typedef struct UndulatePointSet {
  Vector4 points[16];
  u8 vectorFlags[16];
} UndulatePointSet;

extern Vector4 gUndulatePointSet[16];

/* The point table viewed with its vector flags, which lie in the storage right after the points (gUndulateVectorFlags). */
#define gUndulatePoints ((UndulatePointSet *) gUndulatePointSet)

f32 xglSin(f32 angle);
f32 xglCos(f32 angle);
void xglVectorScaleXYZ(Vector4 *destination, const Vector4 *source, float scale);

/* Clears every undulate point to (0, 0, 0, 1) and every vector flag to 0. */
void undulateResetVectors(void) {
    s32 i;
    UndulatePointSet *pointSet;
    u8 *flagCursor;
    Vector4 *pointCursor;

    pointSet = gUndulatePoints;
    flagCursor = pointSet->vectorFlags;
    pointCursor = pointSet->points;
    for (i = 0; i < 16; i++) {
        pointCursor->x = 0;
        pointCursor->y = 0;
        pointCursor->z = 0;
        pointCursor->w = 1.0f;
        pointCursor += 1;
        *flagCursor = 0;
        flagCursor += 1;
    }
}

/* Sets the undulate point at pointIndex from three integer arguments: pointArgValues[0] is the angle in hundredths of a degree, pointArgValues[1] and pointArgValues[2] are scaled by 0.01; the flag becomes 2 (input-scaled mode, see undulatePointTransform). */
void undulateVectorSetInScale(s32 pointIndex, s32 *pointArgValues) {
    f32 inputScale = 0.01f;
    f32 piValue = 3.14159274f;
    f32 angle;
    f32 sinValue;

    angle = (f32) pointArgValues[0] * inputScale * piValue / 180.0f;
    sinValue = xglSin(angle);
    gUndulatePointSet[pointIndex].x = sinValue;
    gUndulatePointSet[pointIndex].y = xglCos(angle);
    gUndulatePointSet[pointIndex].z = (f32) pointArgValues[1] * inputScale;
    gUndulatePointSet[pointIndex].w = (f32) pointArgValues[2] * inputScale;
    gUndulatePoints->vectorFlags[pointIndex] = 2;
}

/* Sets the undulate point at pointIndex like undulateVectorSetInScale, but divides the z term by 30 and sets the flag to 1 (point-scaled mode, see undulatePointTransform). */
void undulateVectorSetPointScale(s32 pointIndex, s32 *pointArgValues) {
    f32 inputScale = 0.01f;
    f32 piValue = 3.14159274f;
    f32 angle;
    f32 sinValue;

    angle = (f32) pointArgValues[0] * inputScale * piValue / 180.0f;
    sinValue = xglSin(angle);
    gUndulatePointSet[pointIndex].x = sinValue;
    gUndulatePointSet[pointIndex].y = xglCos(angle);
    gUndulatePointSet[pointIndex].z = (f32) pointArgValues[1] * inputScale / 30.0f;
    gUndulatePointSet[pointIndex].w = (f32) pointArgValues[2] * inputScale;
    gUndulatePoints->vectorFlags[pointIndex] = 1;
}

extern unsigned char gUndulateVectorFlags[];

/* Clears bit 2 of the flags of undulate vector vectorIndex when isEnabled is set, and sets it otherwise. */
void undulateSetVectorEnabled(s32 vectorIndex, s32 isEnabled) {
    u8 *enabledFlag;
    u8 *disabledFlag;

    if (isEnabled != 0) {
        enabledFlag = &gUndulateVectorFlags[vectorIndex];
        *enabledFlag &= 0xFB;
        return;
    }
    disabledFlag = &gUndulateVectorFlags[vectorIndex];
    *disabledFlag |= 4;
}

/* Writes outVector from inputVector through the undulate point at pointIndex: the point offset (x, 0, y, 1) scaled by its z term, plus inputVector scaled by its w term. Flag 2 also scales the offset by inputVector.w, flag 1 keeps the offset alone, and with neither flag outVector is a copy of inputVector. */
void undulatePointTransform(Vector4 *outVector, Vector4 *inputVector, s32 pointIndex) {
    DoublewordAlignedVector4 scaledPointVector;
    DoublewordAlignedVector4 scaledInput;
    s32 pointFlags;
    unsigned char pointScale;
    f32 unitW = 1.0f;
    UndulatePointSet *pointSet = gUndulatePoints;

    /* scaledInput first holds the point's (x, 0, y, 1) vector, which scaledPointVector copies. */
    scaledInput.x = pointSet->points[pointIndex].x;
    scaledInput.y = 0.0f;
    scaledInput.z = pointSet->points[pointIndex].y;
    scaledInput.w = unitW;
    scaledPointVector = scaledInput;
    pointFlags = pointSet->vectorFlags[pointIndex];
    if ((pointFlags & 2) != 0) {
        xglVectorScaleXYZ(&scaledPointVector, &scaledPointVector, inputVector->w * pointSet->points[pointIndex].z);
        xglVectorScaleXYZ(&scaledInput, inputVector, pointSet->points[pointIndex].w);
        outVector->y = 0.0f;
        outVector->w = unitW;
        outVector->x = scaledInput.x + scaledPointVector.x;
        outVector->z = scaledInput.z + scaledPointVector.z;
    } else if ((pointScale = pointFlags & 1) != 0) { /* kept: the assignment in the test decides the emitted order */
        xglVectorScaleXYZ(&scaledPointVector, &scaledPointVector, pointSet->points[pointIndex].z);
        xglVectorScaleXYZ(&scaledInput, inputVector, pointSet->points[pointIndex].w);
        outVector->y = 0.0f;
        outVector->w = unitW;
        outVector->x = scaledInput.x + scaledPointVector.x;
        outVector->z = scaledInput.z + scaledPointVector.z;
    } else {
        *outVector = *inputVector;
    }
}

/* Writes the undulate point at pointIndex into outPoint as (x, 0, y, 0): the point's y term goes to z. */
void undulatePointOffsetGet(Vector4 *outPoint, s32 pointIndex) {
    f32 zeroComponent = 0.0f;
    f32 pointY;

    outPoint->x = gUndulatePointSet[pointIndex].x;
    pointY = gUndulatePointSet[pointIndex].y;
    outPoint->w = zeroComponent;
    outPoint->y = zeroComponent;
    outPoint->z = pointY;
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
Vector4 gUndulatePointSet[16];
unsigned char gUndulateVectorFlags[16];
