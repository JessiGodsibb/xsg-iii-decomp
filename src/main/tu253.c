#include "common.h"
#include "main/find_native_method.h"

#include "shared.h"
/* Read-only data of the asm functions of this file, in address order. */
const char D_00530E70[8] = "Dmy3";

INCLUDE_ASM("asm/main/nonmatchings/tu253", func_00262278);

typedef int s32;

static s32 gSegmentPointTable;

typedef float f32;

typedef struct SegmentTable {
    s32 count;        /* 0x00 */
    s32 state;        /* 0x04: 2 builds the rows, 131 is printed */
    f32 lowKey;           /* 0x08 */
    f32 highKey;           /* 0x0C */
    s32 rowStep;      /* 0x10 */
    signed char kind; /* 0x14: 2 closes the loop */
    u8 unmodeled_15[0xB];
    Vector4 points[1]; /* 0x20, more rows follow */
} SegmentTable;

void *memset(void *destination, int value, unsigned int size);
void xglVectorScaleXYZ(Vector4 *scaledVector, const Vector4 *vector, float scale);
void segmentHermitePoint(Vector4 *destination, const Vector4 *p0, const Vector4 *m0, const Vector4 *p1, const Vector4 *m1, float t);

static inline void segmentVectorSub(Vector4 *destination, const Vector4 *left, const Vector4 *right) {
    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvsub.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"((void *) left), "r"((void *) right), "r"((void *) destination)
        : "memory");
}

static inline void segmentVectorAdd(Vector4 *destination, const Vector4 *left, const Vector4 *right) {
    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"((void *) left), "r"((void *) right), "r"((void *) destination)
        : "memory");
}

typedef union BoundSlot {
    Vector4 *rowPointer;
    s32 rowWord;
} BoundSlot;

/* Samples the spline at key: finds the row pair that brackets key; returns the exact row when key hits an end, else the Hermite point with end tangents. */
s32 segmentSplineSample(Vector4 *outPoint, f32 key) {
    BoundSlot bounds[2];
    Vector4 previousDelta;
    Vector4 currentDelta;
    Vector4 nextDelta;
    Vector4 startTangent;
    Vector4 endTangent;
    Vector4 *lowerRow;
    Vector4 *upperRow;
    s32 i;
    f32 fraction;

    if (key < ((SegmentTable *) gSegmentPointTable)->lowKey) {
        key = ((SegmentTable *) gSegmentPointTable)->lowKey;
    }
    if (((SegmentTable *) gSegmentPointTable)->highKey < key) {
        key = ((SegmentTable *) gSegmentPointTable)->highKey;
    }
    memset(bounds, 0, 8);
    for (i = 1; i < ((SegmentTable *) gSegmentPointTable)->count; i++) {
        lowerRow = &((Vector4 *) gSegmentPointTable)[i];
        upperRow = lowerRow + 2;
        lowerRow++;
        bounds[0].rowPointer = lowerRow;
        bounds[1].rowPointer = upperRow;
        if (key < bounds[0].rowPointer->w) {
            continue;
        }
        if (bounds[1].rowPointer->w < key) {
            continue;
        }
        if (bounds[0].rowPointer->w == key) {
            *outPoint = *bounds[0].rowPointer;
            return 1;
        }
        if (bounds[1].rowPointer->w == key) {
            *outPoint = *bounds[1].rowPointer;
            return 1;
        }
        fraction = (key - bounds[0].rowPointer->w) / (bounds[1].rowPointer->w - bounds[0].rowPointer->w);
        segmentVectorSub(&currentDelta, bounds[1].rowPointer, bounds[0].rowPointer);
        if (i >= 2) {
            segmentVectorSub(&previousDelta, bounds[0].rowPointer, bounds[0].rowPointer - 1);
        } else {
            if (((SegmentTable *) gSegmentPointTable)->kind == 2) {
                segmentVectorSub(
                    &previousDelta,
                    &((Vector4 *) gSegmentPointTable)[((SegmentTable *) gSegmentPointTable)->count + 1],
                    &((Vector4 *) gSegmentPointTable)[((SegmentTable *) gSegmentPointTable)->count]);
            } else {
                previousDelta = currentDelta;
            }
        }
        if (i < ((SegmentTable *) gSegmentPointTable)->count - 1) {
            segmentVectorSub(&nextDelta, bounds[1].rowPointer + 1, bounds[1].rowPointer);
        } else if (((SegmentTable *) gSegmentPointTable)->kind == 2) {
            segmentVectorSub(&nextDelta, &((Vector4 *) gSegmentPointTable)[3],
                             &((Vector4 *) gSegmentPointTable)[2]);
        } else {
            nextDelta = currentDelta;
        }
        segmentVectorAdd(&startTangent, &currentDelta, &previousDelta);
        xglVectorScaleXYZ(&startTangent, &startTangent, 0.5f);
        segmentVectorAdd(&endTangent, &nextDelta, &currentDelta);
        xglVectorScaleXYZ(&endTangent, &endTangent, 0.5f);
        ((void (*)(Vector4 *outPoint, float t, const Vector4 *start, const Vector4 *startTangent,
                   const Vector4 *end, const Vector4 *endTangent)) segmentHermitePoint)(
            outPoint, fraction, bounds[0].rowPointer, &startTangent, bounds[1].rowPointer, &endTangent);
        return 1;
    }
    return 0;
}

void xglPointClampToSegment(Vector4 *out, const Vector4 *a, const Vector4 *b, Vector4 *point);
void func_00262970(Vector4 *point);
void segmentKeepTwoNearest(Vector4 *source, s32 index, f32 distance);
s32 func_00262AD0(void *self, s32 first, s32 second);
float xglPointLength(Vector4 *a, Vector4 *b);

typedef struct SegmentTableView {
    s32 count; /* 0x00 */
    u8 unmodeled_04[4];
    f32 lowKey; /* 0x08 */
    f32 highKey; /* 0x0C */
    u8 unmodeled_10[4];
    signed char kind; /* 0x14: 2 closes the loop */
    u8 unmodeled_15[0xB];
    Vector4 points[1]; /* 0x20, more rows follow */
} SegmentTableView;

/* Projects point onto each segment of the table (distance kept by segmentKeepTwoNearest), then returns func_00262AD0's result for the three (first, second) pairs. */
s32 func_002626D0(void *self, Vector4 *point) {
    Vector4 closestPoint;
    s32 lastRow;
    s32 i;
    float segmentDistance;

    lastRow = ((SegmentTableView *) gSegmentPointTable)->count - 1;
    func_00262970(point);
    for (i = 1; i <= lastRow; i++) {
        xglPointClampToSegment(&closestPoint, &((Vector4 *) gSegmentPointTable)[i + 1],
                      &((Vector4 *) gSegmentPointTable)[i + 2], point);
        segmentDistance = xglPointLength(&closestPoint, point);
        segmentKeepTwoNearest(&closestPoint, i, segmentDistance);
    }
    if (func_00262AD0(self, 0, 0)) {
        return 1;
    }
    if (func_00262AD0(self, 1, 0)) {
        return 1;
    }
    return func_00262AD0(self, 0, 1) != 0;
}

void xglVectorLength(float *destination, const Vector4 *vector);
void xglVectorInner(float *destination, const Vector4 *left, const Vector4 *right);

/* Writes out = end + offset * ratio, where ratio is the solved coefficient of the direction line; returns 0 when its denominator is zero. */
s32 func_002627C0(Vector4 *outPoint, Vector4 *origin, Vector4 *direction, Vector4 *endPoint, Vector4 *offsetVector) {
    Vector4 delta;
    Vector4 scaled;
    float lengthDirection;
    float lengthOffset;
    float dotDirectionOffset;
    float dotDeltaDirection;
    float dotDeltaOffset;
    float numerator;
    float denominator;

    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvsub.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"((void *) endPoint), "r"((void *) origin), "r"((void *) &delta)
        : "memory");
    xglVectorLength(&lengthDirection, direction);
    xglVectorLength(&lengthOffset, offsetVector);
    xglVectorInner(&dotDirectionOffset, direction, offsetVector);
    xglVectorInner(&dotDeltaDirection, &delta, direction);
    xglVectorInner(&dotDeltaOffset, &delta, offsetVector);
    numerator = dotDirectionOffset * dotDeltaDirection - lengthDirection * lengthDirection * dotDeltaOffset;
    denominator = lengthDirection * lengthDirection * lengthOffset * lengthOffset -
                  dotDirectionOffset * dotDirectionOffset;
    if (denominator == 0.0f) {
        return 0;
    }
    scaled = *offsetVector;
    xglVectorScaleXYZ(&scaled, &scaled, numerator / denominator);
    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"((void *) endPoint), "r"((void *) &scaled), "r"((void *) outPoint)
        : "memory");
    return 1;
}

/* Ratio of the origin-to-testPoint distance over the origin-to-end distance; a zero end distance is replaced by 0.0001. */
float segmentRatioToEnd(Vector4 *origin, Vector4 *end, Vector4 *testPoint) {
    float distanceToTest = xglPointLength(origin, testPoint);
    float distanceToEnd = xglPointLength(origin, end);

    if (distanceToEnd == 0.0f) {
        distanceToEnd = 0.0001f;
    }
    return distanceToTest / distanceToEnd;
}

INCLUDE_ASM("asm/main/nonmatchings/tu253", func_00262970);

extern unsigned int D_003E3E50[20];

typedef struct PlanarNormal {
    f32 x;                          /* 0x0 */
    s32 y;                          /* 0x4 */
    f32 z;                          /* 0x8 */
    f32 w;                          /* 0xC */
} PlanarNormal;

typedef struct SegmentRecord {
    Vector4 point;        /* 0x00 */
    PlanarNormal normal; /* 0x10 */
    u8 unmodeled_20[4];
    union {
        u16 value;
        s16 signedValue;
    } sentinel24; /* 0x24 */
    union {
        u16 value;
        s16 signedValue;
    } sentinel26;    /* 0x26 */
    f32 sentinel28;  /* 0x28 */
    f32 sentinel2c;  /* 0x2C */
    Vector4 slot[2]; /* 0x30 */
    u8 unmodeled_50[0x60];
} SegmentRecord;

/* Keeps the two smallest distances (sentinel28 first, sentinel2c second) with their indices and source points. */
void segmentKeepTwoNearest(Vector4 *sourcePoint, s32 sourceRow, f32 distance) {
    SegmentRecord *nearestRecord = (SegmentRecord *) D_003E3E50;
    u16 previous;

    if (nearestRecord->sentinel2c < distance) {
        return;
    }
    if (nearestRecord->sentinel28 < distance) {
        nearestRecord->sentinel2c = distance;
        nearestRecord->sentinel26.value = sourceRow;
        nearestRecord->slot[1] = *sourcePoint;
        return;
    }
    nearestRecord->sentinel2c = nearestRecord->sentinel28;
    previous = nearestRecord->sentinel24.value;
    nearestRecord->slot[1] = nearestRecord->slot[0];
    nearestRecord->sentinel24.value = sourceRow;
    nearestRecord->sentinel28 = distance;
    nearestRecord->slot[0] = *sourcePoint;
    nearestRecord->sentinel26.value = previous;
}

INCLUDE_ASM("asm/main/nonmatchings/tu253", func_00262AD0);

s32 xglVectorNormal();

typedef struct SegmentTableAlt {
    s32 count; /* 0x00 */
    u8 unmodeled_04[0x10];
    signed char flag; /* 0x14 */
    u8 unmodeled_15[0xB];
    Vector4 head;    /* 0x20 */
    Vector4 slot[1]; /* 0x30 */
} SegmentTableAlt;

static inline SegmentTableAlt *segmentTable(void) {
    return (SegmentTableAlt *) gSegmentPointTable;
}

static inline void segmentVectorSubView(Vector4 *destination, const Vector4 *left, const Vector4 *right) {
    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvsub.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"(left), "r"(right), "r"(destination)
        : "memory");
}

static inline void segmentVectorAddView(Vector4 *destination, const Vector4 *left, const Vector4 *right) {
    __asm__ __volatile__(
        "lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)"
        :
        : "r"(left), "r"(right), "r"(destination)
        : "memory");
}

/* Vertex normal at index: the normalized XZ directions to the previous and next rows, summed; returns 0 when they cancel or a row end is missing. */
s32 segmentVertexNormal(Vector4 *outPoint, s32 rowIndex) {
    Vector4 previousDirection;
    Vector4 nextDirection;
    s32 previousIndex = rowIndex - 1;
    s32 nextRow = rowIndex + 1;

    if (previousIndex >= 0) {
        segmentVectorSubView(&previousDirection, &segmentTable()->head + rowIndex, &segmentTable()->head + previousIndex);
    } else {
        if (segmentTable()->flag == 2) {
            segmentVectorSubView(&previousDirection, (Vector4 *) segmentTable() + (segmentTable()->count + 1),
                                    (Vector4 *) segmentTable() + segmentTable()->count);
        } else {
            return 0;
        }
    }
    previousDirection.y = 0.0f;
    xglVectorNormal(&previousDirection, &previousDirection);

    if (nextRow < segmentTable()->count) {
        segmentVectorSubView(&nextDirection, &segmentTable()->head + rowIndex, &segmentTable()->head + nextRow);
    } else {
        if (segmentTable()->flag == 2) {
            segmentVectorSubView(&nextDirection, &segmentTable()->head, &segmentTable()->slot[0]);
        } else {
            return 0;
        }
    }
    nextDirection.y = 0.0f;
    xglVectorNormal(&nextDirection, &nextDirection);
    segmentVectorAddView(outPoint, &previousDirection, &nextDirection);

    if (outPoint->x > -0.0125 && outPoint->x < 0.0125 && outPoint->z > -0.0125 &&
        outPoint->z < 0.0125) {
        return 0;
    }
    xglVectorNormal(outPoint, outPoint);
    return 1;
}

/* Output of segmentPlanarNormalXZ: the XZ normal of a segment, stored as x, 0, z, 1. */

s32 segmentPlanarNormalXZ(PlanarNormal *segmentNormal, s32 segmentRow) {
    /* Kept as an integer offset: the typed row-pointer spellings change the emitted address code. */
    f32 (*segment)[4] = (f32 (*)[4]) (segmentRow * 0x10 + gSegmentPointTable);
    f32 direction[4];
    f32 negated_z;
    f32 x;

    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvsub.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%2)" :  : "r"((void *) segment[2]), "r"((void *) segment[1]), "r"(direction) : "memory");
    direction[1] = 0.0f;
    direction[3] = 1.0f;
    xglVectorNormal(&direction[0], &direction[0]);
    x = direction[0];
    negated_z = -direction[2];
    segmentNormal->w = 1.0f;
    segmentNormal->z = x;
    segmentNormal->y = 0;
    segmentNormal->x = negated_z;
    return 1;
}

void xglVectorScaleAddXYZ(Vector4 *destination, const Vector4 *source, float scale, const Vector4 *addend);

/* Cubic Hermite point: destination = weighted sum of startPoint, startTangent, endPoint and endTangent at splineT. */
void segmentHermitePoint(Vector4 *hermitePoint, const Vector4 *startPoint, const Vector4 *startTangent, const Vector4 *endPoint,
                   const Vector4 *endTangent, float splineT) {
    float weight[4];
    float oneMinusT = 1.0f - splineT;

    weight[0] = (splineT + splineT + 1.0f) * (oneMinusT * oneMinusT);
    weight[1] = splineT * (oneMinusT * oneMinusT);
    weight[2] = -(splineT * splineT) * oneMinusT;
    weight[3] = (splineT * splineT) * (3.0f - (splineT + splineT));

    xglVectorScaleXYZ(hermitePoint, startPoint, weight[0]);
    xglVectorScaleAddXYZ(hermitePoint, startTangent, weight[1], hermitePoint);
    xglVectorScaleAddXYZ(hermitePoint, endTangent, weight[2], hermitePoint);
    xglVectorScaleAddXYZ(hermitePoint, endPoint, weight[3], hermitePoint);
}

/* .data: scaffold tables of the asm functions of this file, in address order. */
unsigned int D_003E3E50[20] = { 0 };

unsigned int D_003E3EA0[4] = { 0 };

unsigned int D_003E3EB0[12] = { 0 };

unsigned int D_003E3EE0[4] = { 0 };

unsigned int D_003E3EF0[4] = { 0 };

extern char D_005508A0[];
int func_00265CB0();

/* The native table of this module: one row and the null end row (sbNativeOwnerAdd walks 12-byte rows). */
SbNativeMethod D_003E3F00[2] = {
    { D_005508A0, func_00265CB0, 2 },
    { 0, 0, 0 },
};
