#include "common.h"

#include "shared.h"
#include "vu0_macro.h"
typedef unsigned char u8;

typedef int s32;

typedef float f32;

typedef struct PointRef {
    void *targetPoint;
    u8 pad_04[4];
    f32 *scale;
} PointRef;

typedef struct EffcamNative {
    const char *name;
    void (*method)();
    s32 argCount;
} EffcamNative;

extern EffcamNative gEffcamNativeTable[];
s32 sbNativeOwnerAdd(const char *name, void *methods);

void cameraRegisterEffcamNatives(void) {
    sbNativeOwnerAdd("effcam", gEffcamNativeTable);
}

typedef struct RawBlock16 {
    unsigned char bytes[16];
} RawBlock16;

typedef struct DoublewordVectorBlock {
    DoublewordAlignedVector4 vector;
} DoublewordVectorBlock;

extern unsigned char gObjectPendingFlag[];
unsigned char D_0055A840[16];
void cameraPendingEntry(void);
void xglVectorLength(float *length, const Vector4 *vector);
void xglVectorNormal(Vector4 *a, Vector4 *b);
void xglVectorScaleAdd(Vector4 *scaledSum, const Vector4 *vector, float scale, const Vector4 *addend);
f32 cameraDistanceSmooth(f32 a);

/* Clamps the view against the pending view D_0055A840 to the smoothed distance from cameraDistanceSmooth and moves the view by the clamped offset; a negative distance copies the pending view instead. */
void cameraViewClampDistance(unsigned char *view, f32 distance) {
    Vector4 offsetToPending;
    f32 offsetLength;
    f32 smoothedDistance;

    if ((signed char) gObjectPendingFlag[0] == -1) {
        *(RawBlock16 *) D_0055A840 = *(RawBlock16 *) view;
    }
    cameraPendingEntry();
    if (distance != 0.0f) {
        smoothedDistance = cameraDistanceSmooth(distance);
        Vu0SubVector(&offsetToPending, D_0055A840, view);
        xglVectorLength(&offsetLength, &offsetToPending);
        xglVectorNormal(&offsetToPending, &offsetToPending);
        if (smoothedDistance <= offsetLength) {
            xglVectorScaleAdd((Vector4 *) D_0055A840, &offsetToPending, smoothedDistance, (Vector4 *) view);
            offsetLength = smoothedDistance;
        }
        if (0.0f <= distance) {
            xglVectorScaleAdd((Vector4 *) view, &offsetToPending, -offsetLength, (Vector4 *) view);
        } else {
            *(DoublewordVectorBlock *) view = *(DoublewordVectorBlock *) D_0055A840;
        }
    }
}

extern unsigned char gCameraSourcePointers[];

#define gPointRef (*(PointRef *) gCameraSourcePointers)

static f32 D_0055139C;
static f32 gCameraRefDistance;
static f32 gCameraRefScale;
f32 xglPointLength(void *cameraPoint, void *to);

void cameraUpdateRefDistance(void *cameraPoint) {
    f32 length;
    f32 scale;

    length = xglPointLength(cameraPoint, gPointRef.targetPoint);
    gCameraRefDistance = length;
    scale = *gPointRef.scale;
    gCameraRefScale = scale;
}

void cameraViewportDirection(Vector4 *v, f32 scale);

/* Smooths the camera distance: the target value from distance and the reference values is blended half-way with the previous value in D_0055139C, which is stored and returned (reset to 0 while the pending flag is -1). */
f32 cameraDistanceSmooth(f32 distance) {
    Vector4 viewDir;
    f32 smoothed;

    if ((signed char) gObjectPendingFlag[0] == -1) {
        f32 zero = 0.0f;

        D_0055139C = zero;
        return zero;
    }
    cameraViewportDirection(&viewDir, gCameraRefScale);
    smoothed = (((__builtin_fabsf(distance) * viewDir.x * (gCameraRefDistance / -viewDir.z)) - D_0055139C) * 0.5f) + D_0055139C;
    D_0055139C = smoothed;
    return smoothed;
}

typedef union RowUnion {
    RawBlock16 raw;
    Vector4 vector;
} RowUnion;

extern unsigned char gCameraCornerTables[256];

void *memset(void *, int, unsigned int);

/* Fills the 16 corner rows in the 256-byte block cornerBlockIndex of gCameraCornerTables from the view direction of cameraViewportDirection, copying the mirrored rows as raw blocks; returns the table and 16 in cornerRowsOut and cornerCountOut. */
void cameraViewportCornerTablesBuild(void **cornerRowsOut, s32 *cornerCountOut, s32 cornerBlockIndex, f32 scale) {
    Vector4 viewDir;
    Vector4 *cornerRows;

    cornerRows = ((Vector4 *) gCameraCornerTables) + cornerBlockIndex * 16;
    cameraViewportDirection(&viewDir, scale);
    memset(cornerRows, 0, 256);
    cornerRows[0].w = 1.0f;
    cornerRows[0].z = viewDir.z;
    cornerRows[0].x = -viewDir.x;
    cornerRows[0].y = -viewDir.y;
    cornerRows[1].x = viewDir.x;
    cornerRows[1].y = -viewDir.y;
    cornerRows[1].z = viewDir.z;
    cornerRows[1].w = 1.0f;
    ((RowUnion *) &cornerRows[2])->raw = ((RowUnion *) &cornerRows[1])->raw;
    cornerRows[3].x = viewDir.x;
    cornerRows[3].y = viewDir.y;
    cornerRows[3].z = viewDir.z;
    cornerRows[3].w = 1.0f;
    ((RowUnion *) &cornerRows[4])->raw = ((RowUnion *) &cornerRows[3])->raw;
    cornerRows[5].x = -viewDir.x;
    cornerRows[5].y = viewDir.y;
    cornerRows[5].z = viewDir.z;
    cornerRows[5].w = 1.0f;
    ((RowUnion *) &cornerRows[6])->raw = ((RowUnion *) &cornerRows[5])->raw;
    ((RowUnion *) &cornerRows[7])->raw = ((RowUnion *) &cornerRows[0])->raw;
    cornerRows[14].w = 1.0f;
    ((RowUnion *) &cornerRows[12])->raw = ((RowUnion *) &cornerRows[14])->raw;
    ((RowUnion *) &cornerRows[10])->raw = ((RowUnion *) &cornerRows[12])->raw;
    ((RowUnion *) &cornerRows[8])->raw = ((RowUnion *) &cornerRows[10])->raw;
    ((RowUnion *) &cornerRows[9])->raw = ((RowUnion *) &cornerRows[0])->raw;
    cornerRows[11] = cornerRows[2];
    *cornerRowsOut = cornerRows;
    ((RowUnion *) &cornerRows[13])->raw = ((RowUnion *) &cornerRows[4])->raw;
    ((RowUnion *) &cornerRows[15])->raw = ((RowUnion *) &cornerRows[6])->raw;
    *cornerCountOut = 16;
}

double dpmul(double lhs, double rhs);
float dptofp(double value);
float tanf(float x);

/* Builds the view direction of a 4:3 viewport: x = 4/3, y = 1, z = -1 / tan(scale * 0.5), then normalizes it. */
void cameraViewportDirection(Vector4 *viewDir, f32 scale) {
    viewDir->x = 1.33333333f;
    viewDir->y = 1.0f;
    viewDir->z = -1.0f / tanf(dptofp(dpmul(scale, 0.5)));
    xglVectorNormal(viewDir, viewDir);
}

extern const char gEffcamNameLook[];
extern const char gEffcamNameLookAct[];
extern const char gEffcamNameAngXY[];
extern const char gEffcamNameAngZ[];
extern const char gEffcamNamePosCircle[];
extern const char gEffcamNamePers[];
extern char gEffcamNamePos[4];
void effcamNativeLook();
void effcamNativeLookAct();
void effcamNativeAngXY();
void effcamNativeAngZ();
void effcamNativePos();
void effcamNativePosCircle();
void sbNativeSetScaledPair();

char gEffcamNamePos[4] = "Pos";

EffcamNative gEffcamNativeTable[] = {
    { gEffcamNameLook, effcamNativeLook, 5 },
    { gEffcamNameLookAct, effcamNativeLookAct, 3 },
    { gEffcamNameAngXY, effcamNativeAngXY, 4 },
    { gEffcamNameAngZ, effcamNativeAngZ, 3 },
    { gEffcamNamePos, effcamNativePos, 5 },
    { gEffcamNamePosCircle, effcamNativePosCircle, 5 },
    { gEffcamNamePers, sbNativeSetScaledPair, 3 },
    { 0, 0, 0 },
};

unsigned char gCameraCornerTables[256] = { 0 };

/* .sbss, autobss: the uninitialized data of this file, in address order. */
static f32 D_0055139C;
