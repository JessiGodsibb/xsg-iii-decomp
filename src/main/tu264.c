#include "common.h"

#include "shared.h"
typedef float f32;

typedef unsigned char u8;

typedef int s32;

typedef long long s64;

extern f32 gXglScaleX;
extern f32 gXglScaleY;

void xglScaleSetXY(f32 scaleX, f32 scaleY) {
    gXglScaleX = scaleX;
    gXglScaleY = scaleY;
}

/* The two angles at the start of the caller's record: X at +0, Y at +4. */
typedef struct AngleXY {
    f32 x;
    f32 y;
} AngleXY;

void xglMatrixStackRotateVector(AngleXY *angles);
void xglCommitDefaultState(void);
void xglScaleVectorTable(s32 destinationVector, f32 scale);
void textFindNameExtremes(const char **xRange, const char **yRange, const char (*names)[16], s32 nameCount);
void cameraNameDepthProbe(f32 *bestDepth, Vector4 *cameraOffset, f32 *angles, const char *name, s32 axis, f32 scale);

/* Call type of cameraNameDepthProbe as the caller spells it: scale before axis. */
typedef void (*CameraProbeFn)(f32 *bestDepth, Vector4 *cameraOffset, f32 *angles, const char *name, f32 scale,
                              s32 axis);

/* Up to 50 passes: probes the four name-range extremes for the deepest hit, scales the vector table by it, and clamps cameraOffset->y to at least 0.1. */
void func_00266B40(Vector4 *cameraOffset, f32 *angles, const char (*names)[16], s32 nameCount, s32 keepFirst,
                   f32 scale) {
    const char *xRange[2];
    const char *yRange[2];
    f32 bestDepth;
    f32 scaleDepth;
    s32 i;

    xglMatrixStackRotateVector(angles);
    for (i = 0; i < 50; i++) {
        ((void (*)(Vector4 *cameraOffset, f32 *angles, f32 scale)) xglCommitDefaultState)(cameraOffset,
                                                                                          angles, scale);
        textFindNameExtremes(xRange, yRange, names, nameCount);
        scaleDepth = -9999.0f;
        bestDepth = scaleDepth;
        /* kept: the probe is called with scale before axis, so it goes through this type. */
        ((CameraProbeFn) cameraNameDepthProbe)(&bestDepth, cameraOffset, angles, xRange[0], scale, 0);
        ((CameraProbeFn) cameraNameDepthProbe)(&bestDepth, cameraOffset, angles, xRange[1], scale, 0);
        ((CameraProbeFn) cameraNameDepthProbe)(&bestDepth, cameraOffset, angles, yRange[0], scale, 1);
        ((CameraProbeFn) cameraNameDepthProbe)(&bestDepth, cameraOffset, angles, yRange[1], scale, 1);
        /* kept: the two arms stay separate blocks; the match needs this branch shape. */
        if (keepFirst == 0) {
            if (bestDepth < 0.1f) {
                break;
            }
            scaleDepth = bestDepth;
        } else {
            scaleDepth = bestDepth;
        }
        xglScaleVectorTable((s32) cameraOffset, scaleDepth);
        keepFirst = 0;
    }
    if (cameraOffset->y < 0.1f) {
        cameraOffset->y = 0.1f;
    }
}

void func_0025C408(Vector4 *cameraOffset, float *angles);
void textFormatHanTag(f32 *outText, const char *name);
void cameraViewportDirection(f32 *offset, f32 scale);
s32 xglPointOffsetAlongDirection(f32 *result, f32 *first, f32 *second, f32 *tagVector, f32 *offset);
extern f32 D_003E3830[4];

extern f32 D_003E3840[4];

/* Probes one name's tag on one axis (0 = x, 1 = y) against the scale table and raises *bestDepth to its depth when it is deeper. */
void cameraNameDepthProbe(f32 *bestDepth, Vector4 *cameraOffset, f32 *angles, const char *name, s32 axis,
                   f32 scale) {
    f32 tagVector[2];
    f32 scaledOffset[2];
    f32 probeResult[4];

    func_0025C408(cameraOffset, angles);
    textFormatHanTag(tagVector, name);
    if (axis == 0) {
        tagVector[1] = 0.0f;
        tagVector[0] = __builtin_fabsf(tagVector[0]);
    } else {
        tagVector[0] = 0.0f;
        tagVector[1] = __builtin_fabsf(tagVector[1]);
    }
    cameraViewportDirection(scaledOffset, scale);
    if (axis == 0) {
        scaledOffset[1] = 0.0f;
        scaledOffset[0] = scaledOffset[0] * gXglScaleX;
    } else {
        scaledOffset[0] = 0.0f;
        scaledOffset[1] = scaledOffset[1] * gXglScaleY;
    }
    if (xglPointOffsetAlongDirection(probeResult, D_003E3830, D_003E3840, tagVector, scaledOffset) != 0) {
        if (*bestDepth < probeResult[2]) {
            *bestDepth = probeResult[2];
        }
    }
}

static unsigned char gXglTransformedVector[16];
void xglVectorScaleAdd(s32 destination, u8 *first, s32 addend, f32 scale);

void xglScaleVectorTable(s32 destinationVector, f32 scale) {
    xglVectorScaleAdd(destinationVector, gXglTransformedVector, destinationVector, scale);
}

void cameraAnglesBetween(Vector4 *angles, const Vector4 *from, const Vector4 *to);
void cameraAnglesWrapPi(Vector4 *angles);

/* Grows the min/max box with the angle from `from` to `to`; the first call (max->w == 0) seeds both boxes. */
void cameraAngleBoxGrow(Vector4 *boxMin, Vector4 *boxMax, const Vector4 *fromVector, const Vector4 *toVector) {
    DoublewordAlignedVector4 angles;

    cameraAnglesBetween(&angles, fromVector, toVector);
    cameraAnglesWrapPi(&angles);
    if (boxMax->w == 0.0f) {
        angles.z = 0.0f;
        angles.w = 1.0f;
        *boxMax = angles;
        *boxMin = *boxMax;
        return;
    }
    if (angles.x < boxMin->x) {
        boxMin->x = angles.x;
    }
    if (angles.y < boxMin->y) {
        boxMin->y = angles.y;
    }
    if (boxMax->x < angles.x) {
        boxMax->x = angles.x;
    }
    if (boxMax->y < angles.y) {
        boxMax->y = angles.y;
    }
}

void xglCommitDefaultState(void) {
    /* the original call passes no arguments; the definition is src/main/tu238.c:15 */
    ((void (*)(void)) func_0025C408)();
}

void xglVectorScale(f32 *dst, f32 *src, f32 scale);

/* Finds which name holds the lowest and highest normalized tag x (xRange) and y (yRange) over nameCount names. */
void textFindNameExtremes(const char **xRange, const char **yRange, const char (*names)[16], s32 nameCount) {
    f32 tag[3];
    f32 minX;
    f32 maxX;
    f32 minY;
    f32 maxY;
    s32 i;

    if (nameCount > 0) {
        xRange[1] = names[0];
        xRange[0] = names[0];
        yRange[1] = names[0];
        yRange[0] = names[0];
        textFormatHanTag(tag, names[0]);
        if (tag[2] != 0.0f) {
            xglVectorScale(tag, tag, 1.0f / tag[2]);
        }
        maxX = tag[0];
        minX = tag[0];
        maxY = tag[1];
        minY = tag[1];
        for (i = 1; i < nameCount; i++) {
            textFormatHanTag(tag, names[i]);
            if (tag[2] != 0.0f) {
                xglVectorScale(tag, tag, 1.0f / tag[2]);
            }
            if (tag[0] < minX) {
                xRange[0] = names[i];
                minX = tag[0];
            }
            if (maxX < tag[0]) {
                xRange[1] = names[i];
                maxX = tag[0];
            }
            if (tag[1] < minY) {
                yRange[0] = names[i];
                minY = tag[1];
            }
            if (maxY < tag[1]) {
                yRange[1] = names[i];
                maxY = tag[1];
            }
        }
    }
}

/* The 16-byte seed vector (0, 0, 1, 1) of the matrix stack, read by the struct cast below. */
const float gXglMatrixStackSeedVector[4] = {
    0.0f, 0.0f, 1.0f, 1.0f
};

void xglMatrixStackMulVector();
void xglMatrixStackRotX(f32);
void xglMatrixStackRotY(f32);
void xglMatrixStackUnit();

/* A 16-byte vector, copied as two doublewords. */
typedef struct DoublewordPair {
    s64 xy;
    s64 zw;
} DoublewordPair;

/* gXglMatrixStackSeedVector is the 16-byte seed vector of the matrix stack, read as one DoublewordPair. */
#define gMatrixStackSeedVector (*(DoublewordPair *) gXglMatrixStackSeedVector)

void xglMatrixStackRotateVector(AngleXY *angles) {
    DoublewordPair vector;

    vector.xy = gMatrixStackSeedVector.xy;
    vector.zw = gMatrixStackSeedVector.zw;
    xglMatrixStackUnit();
    xglMatrixStackRotY(angles->y);
    xglMatrixStackRotX(angles->x);
    xglMatrixStackMulVector(gXglTransformedVector, &vector.xy);
}

/* .data and .sdata: scaffold items of the asm function and of the scale setter, in address order. */
f32 D_003E3830[4] = {
    0.0f, 0.0f, 0.0f, 1.0f
};

f32 D_003E3840[4] = {
    0.0f, 0.0f, -1.0f, 1.0f
};

f32 gXglScaleX = 1.0f;

f32 gXglScaleY = 1.0f;
