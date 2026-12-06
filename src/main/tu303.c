#include "common.h"
#include "shared.h"

typedef int s32;

typedef float f32;

typedef unsigned short u16;

/* Returns 1 when the XZ segments start..end and otherStart..otherEnd cross, with the crossing inside both. */
s32 segmentsCrossXZ();

s32 hasMotionSolverWork(void) {
    return segmentsCrossXZ() != 0;
}

s32 isSquaredDistanceOrdered(Vector4 *origin, Vector4 *pointA, Vector4 *pointB, Vector4 *pointC) {
    f32 squaredDistances[4];

    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(origin) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(pointA) : "memory");
    __asm__ __volatile__("lqc2 vf3, 0(%0)" : : "r"(pointB) : "memory");
    __asm__ __volatile__("lqc2 vf4, 0(%0)" : : "r"(pointC) : "memory");
    __asm__ __volatile__("vsub.xyz vf12, vf2, vf1" : : : "memory");
    __asm__ __volatile__("vsub.xyz vf13, vf4, vf1" : : : "memory");
    __asm__ __volatile__("vsub.xyz vf14, vf3, vf1" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf18, vf12, vf12" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf19, vf13, vf13" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf20, vf14, vf14" : : : "memory");
    __asm__ __volatile__("vaddz.x vf18, vf18, vf18z" : : : "memory");
    __asm__ __volatile__("vaddz.x vf19, vf19, vf19z" : : : "memory");
    __asm__ __volatile__("vaddz.x vf20, vf20, vf20z" : : : "memory");
    __asm__ __volatile__("vaddx.z vf18, vf0, vf19x" : : : "memory");
    __asm__ __volatile__("vaddx.y vf18, vf0, vf20x" : : : "memory");
    __asm__ __volatile__("sqc2 vf18, 0(%0)" : : "r"(squaredDistances) : "memory");
    if (!(!(squaredDistances[0] < squaredDistances[2]) || !(squaredDistances[1] < squaredDistances[0]))) {
        return 1;
    }
    return 0;
}

s32 isSquaredDistanceAtLeast(Vector4 *origin, Vector4 *pointA, Vector4 *pointB)
{
  f32 squaredDistances[4];
  __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(origin) : "memory");
  __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(pointA) : "memory");
  __asm__ __volatile__("lqc2 vf3, 0(%0)" : : "r"(pointB) : "memory");
  __asm__ __volatile__("vsub.xyz vf12, vf2, vf1" : : : "memory");
  __asm__ __volatile__("vsub.xyz vf13, vf3, vf1" : : : "memory");
  __asm__ __volatile__("vmul.xyz vf18, vf12, vf12" : : : "memory");
  __asm__ __volatile__("vmul.xyz vf19, vf13, vf13" : : : "memory");
  __asm__ __volatile__("vaddz.x vf18, vf18, vf18z" : : : "memory");
  __asm__ __volatile__("vaddz.x vf19, vf19, vf19z" : : : "memory");
  __asm__ __volatile__("vaddx.z vf18, vf0, vf19x" : : : "memory");
  __asm__ __volatile__("sqc2 vf18, 0(%0)" : : "r"(squaredDistances) : "memory");
  if (squaredDistances[0] >= squaredDistances[2])
  {
    return 1;
  }
  return 0;
}

/* Returns 1 when point projects inside the segment from the mirror of target (about origin) to target, and lies
   closer to that segment than the distance from origin to target. */
s32 isPointNearMirroredSegment(Vector4 *origin, Vector4 *target, Vector4 *point) {
    Vector4 mirrorTarget;
    f32 segX;
    f32 segZ;
    f32 negSegZ;
    f32 segmentT;
    f32 offsetSquared;
    f32 radiusSquared;

    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(origin) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(target) : "memory");
    __asm__ __volatile__("vsub.xyz vf12, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vadd.xyz vf12, vf1, vf12" : : : "memory");
    __asm__ __volatile__("sqc2 vf12, 0(%0)" : : "r"(&mirrorTarget) : "memory");

    segX = target->x - mirrorTarget.x;
    segZ = target->z - mirrorTarget.z;
    negSegZ = -segZ;
    segmentT = (negSegZ * ((mirrorTarget.z - point->z) - segX) - segX * ((mirrorTarget.x - point->x) - negSegZ)) /
        (segX * segX - segZ * negSegZ);
    if (0.0f <= segmentT) {
        if (segmentT <= 1.0f) {
            segX = point->x - (mirrorTarget.x + segX * segmentT);
            segZ = point->z - (mirrorTarget.z + segZ * segmentT);
            offsetSquared = segX * segX + segZ * segZ;
            /* kept: the mirror slot holds the origin-to-target vector too; a separate local changes the register order */
            mirrorTarget.x = origin->x - target->x;
            mirrorTarget.z = origin->z - target->z;
            radiusSquared = mirrorTarget.x * mirrorTarget.x + mirrorTarget.z * mirrorTarget.z;
            if (offsetSquared < radiusSquared) {
                return 1;
            }
        }
    }
    return 0;
}

/* Returns 1 when point is within the reach of the mirrored segment of isPointNearMirroredSegment and otherPoint is not. */
s32 isPointNearMirroredSegmentOnly(Vector4 *origin, Vector4 *target, Vector4 *point, Vector4 *otherPoint) {
    Vector4 mirrorTarget;
    Vector4 radiusVector;
    f32 segX;
    f32 segZ;
    f32 negSegZ;
    f32 segmentT;
    f32 offsetSquared;
    f32 radiusSquared;
    f32 invDenom;
    f32 nearestX;
    f32 distZ;

    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(origin) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(target) : "memory");
    __asm__ __volatile__("vsub.xyz vf12, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vadd.xyz vf12, vf1, vf12" : : : "memory");
    __asm__ __volatile__("sqc2 vf12, 0(%0)" : : "r"(&mirrorTarget) : "memory");

    segX = target->x - mirrorTarget.x;
    segZ = target->z - mirrorTarget.z;
    negSegZ = -segZ;
    invDenom = 1.0f / (segX * segX - segZ * negSegZ);
    segmentT = (negSegZ * ((mirrorTarget.z - point->z) - segX) - segX * ((mirrorTarget.x - point->x) - negSegZ)) * invDenom;
    if (0.0f <= segmentT) {
        if (segmentT <= 1.0f) {
            nearestX = mirrorTarget.x + segX * segmentT;
            distZ = point->z - (mirrorTarget.z + segZ * segmentT);
            offsetSquared = (point->x - nearestX) * (point->x - nearestX) + distZ * distZ;
            radiusVector.x = origin->x - target->x;
            radiusVector.z = origin->z - target->z;
            radiusSquared = radiusVector.x * radiusVector.x + radiusVector.z * radiusVector.z;
            if (offsetSquared < radiusSquared) {
                segmentT = (negSegZ * ((mirrorTarget.z - otherPoint->z) - segX) - segX * ((mirrorTarget.x - otherPoint->x) - negSegZ)) *
                    invDenom;
                if (0.0f <= segmentT) {
                    if (segmentT <= 1.0f) {
                        nearestX = mirrorTarget.x + segX * segmentT;
                        distZ = otherPoint->z - (mirrorTarget.z + segZ * segmentT);
                        offsetSquared = (otherPoint->x - nearestX) * (otherPoint->x - nearestX) + distZ * distZ;
                        if (offsetSquared < radiusSquared) {
                            return 0;
                        }
                    }
                }
                return 1;
            }
        }
    }
    return 0;
}

extern u16 gObjectFlagMask[];

/* The per-object motion record: the angle pair (sin, cos), flags and the extent of the object. */
typedef struct MotionRecord {
    unsigned char unk_00[0x4];
    f32 center_y;           /* 0x04: vertical centre of the object's extent box */
    unsigned char unk_08[0x18];
    f32 half_angle_weight;  /* 0x20: cos(angle / 2) + 1 */
    f32 angle;              /* 0x24 */
    f32 sin_value;          /* 0x28 */
    f32 cos_value;          /* 0x2C */
    f32 extent;             /* 0x30 */
    s32 objectFlagBits;              /* 0x34 */
    s32 motionState;              /* 0x38 */
    s32 cleared;            /* 0x3C */
} MotionRecord;

s32 isObjectFlagged(MotionRecord *motionRecord) {
    return (gObjectFlagMask[0] & motionRecord->objectFlagBits) != 0;
}

s32 isCoordinateInRange(MotionRecord *motionRecord, Vector4 *point)
{
  f32 center;
  f32 radius;
  f32 coord;
  center = motionRecord->center_y;
  radius = motionRecord->extent;
  coord = point->y;
  if ((center + radius) < coord)
  {
    return 0;
  }
  if (!(coord < (center - radius)))
  {
    return 1;
  }
  return 0;
}

typedef struct Vector4Pair {
    Vector4 position;
    Vector4 offset;
} Vector4Pair;

/* Copies position and offset into the pair (the spawn callers pass a spawn position and its offset). */
void positionOffsetPairSet(Vector4Pair *positionPair, Vector4 *sourcePosition, Vector4 *sourceOffset) {
    positionPair->position = *sourcePosition;
    positionPair->offset = *sourceOffset;
}

void motionRecordSetState(MotionRecord *motionRecord, s32 motionState) {
    motionRecord->cleared = 0;
    motionRecord->motionState = motionState;
}

void motionRecordSetFlags(MotionRecord *motionRecord, s32 objectFlagBits) {
    motionRecord->objectFlagBits = objectFlagBits;
}

f32 xglCos(f32);

void setRotationAngle(MotionRecord *motionRecord, f32 angle) {
    motionRecord->angle = angle;
    motionRecord->half_angle_weight = xglCos(angle * 0.5f) + 1.0f;
}

f32 xglSin();

void setSinCosFields(MotionRecord *motionRecord, f32 angle) {
    motionRecord->sin_value = xglSin();
    motionRecord->cos_value = xglCos(angle);
}

void motionRecordSetExtent(MotionRecord *motionRecord, f32 extent) {
    motionRecord->extent = extent;
}

extern s32 gScenePair[];
s32 sceneBit1Get();

void storeValueWithSceneBit(s32 sceneValue) {
    s32 secondary_value;
    s32 primary_value;

    primary_value = sceneValue;
    gScenePair[0] = primary_value;
    secondary_value = sceneBit1Get();
    gScenePair[1] = secondary_value;
}

typedef struct MotionProbeModel {
    unsigned char unmodeled_00[0x10];
    f32 radius; /* +0x10 */
    unsigned char unmodeled_14[0x0C];
    DoublewordAlignedVector4 position; /* +0x20 */
    unsigned char unmodeled_30[0x24];
    f32 angle; /* +0x54 */
} MotionProbeModel;

s32 isPointNearSegmentXZ(Vector4 *segmentStart, Vector4 *segmentEnd, Vector4 *point, f32 radius);
s32 xzDotWithinLimit(Vector4 *firstDirection, Vector4 *secondDirection, f32 threshold);
Vector4 *MMathNormalizeVector2(Vector4 *destination, const Vector4 *source);

// destination.xyz = left.xyz - right.xyz (VU0 vsub.xyz); destination.w is left.w.
static inline void vectorSubtractXYZ(Vector4 *destination, Vector4 *left, Vector4 *right) {
    __asm__ __volatile__("lqc2 $vf1,0(%5)\n"
                         "lqc2 $vf2,0(%6)\n"
                         "vsub.xyz $vf1,$vf1,$vf2\n"
                         "sqc2 $vf1,0(%4)\n"
                         : "=m"(destination->x), "=m"(destination->y), "=m"(destination->z),
                           "=m"(destination->w)
                         : "r"(destination), "r"(left), "r"(right));
}

// Motion probe test: returns 1 when the model satisfies the probe picked by motionRecord->motionState (0..12),
// 0 otherwise; scale stretches the probe forward by the model angle (states 2 and 12).
s32 motionProbeTest(MotionProbeModel *model, Vector4 *probeOrigin, f32 scale) {
    MotionRecord *motionRecord;
    DoublewordAlignedVector4 direction;
    DoublewordAlignedVector4 facing;
    DoublewordAlignedVector4 probe;
    DoublewordAlignedVector4 heading;

    motionRecord = (MotionRecord *) gScenePair[0];
    if (gScenePair[1] != 0) {
        return 0;
    }
    switch (motionRecord->motionState) {
    case 0:
        return 0;
    case 1:
        direction.x = model->position.x - probeOrigin->x;
        direction.z = model->position.z - probeOrigin->z;
        direction.y = direction.w = 0.0f;
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            break;
        }
        if (!((s32 (*)(MotionRecord *, Vector4 *, Vector4 *, Vector4 *)) hasMotionSolverWork)(
                motionRecord, (Vector4 *) motionRecord + 1, &model->position, probeOrigin)) {
            break;
        }
        probe.x = motionRecord->sin_value;
        probe.y = 0.0f;
        probe.z = motionRecord->cos_value;
        probe.w = 1.0f;
        facing = probe;
        MMathNormalizeVector2(&direction, &direction);
        if (xzDotWithinLimit(&facing, &direction, motionRecord->half_angle_weight)) {
            return 1;
        }
        break;
    case 2:
        if (!isObjectFlagged(motionRecord)) {
            break;
        }
        direction.x = ((f32 (*)(f32)) xglSin)(model->angle);
        direction.z = xglCos(model->angle);
        direction.y = direction.w = 0.0f;
        probe = model->position;
        probe.x += direction.x * scale;
        probe.z += direction.z * scale;
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (!((s32 (*)(MotionRecord *, Vector4 *, Vector4 *, Vector4 *)) hasMotionSolverWork)(
                motionRecord, (Vector4 *) motionRecord + 1, &model->position, &probe)) {
            break;
        }
        heading.x = motionRecord->sin_value;
        heading.y = 0.0f;
        heading.z = motionRecord->cos_value;
        heading.w = 1.0f;
        facing = heading;
        if (xzDotWithinLimit(&facing, &direction, motionRecord->half_angle_weight)) {
            return 1;
        }
        break;
    case 12:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (!isPointNearSegmentXZ((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position,
                                  model->radius)) {
            break;
        }
        if (isPointNearSegmentXZ((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, probeOrigin, model->radius)) {
            return 0;
        }
        probe.x = motionRecord->sin_value;
        probe.y = 0.0f;
        probe.z = motionRecord->cos_value;
        probe.w = 1.0f;
        heading = probe;
        direction.x = ((f32 (*)(f32)) xglSin)(model->angle);
        direction.z = xglCos(model->angle);
        direction.y = direction.w = 0.0f;
        probe = model->position;
        probe.x += direction.x * scale;
        probe.z += direction.z * scale;
        if (xzDotWithinLimit(&heading, &direction, motionRecord->half_angle_weight)) {
            return 1;
        }
        break;
    case 3:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isSquaredDistanceOrdered((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position, probeOrigin)) {
            return 1;
        }
        break;
    case 4:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (!isObjectFlagged(motionRecord)) {
            break;
        }
        if (isSquaredDistanceAtLeast((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position)) {
            return 1;
        }
        break;
    case 5:
        if (!isObjectFlagged(motionRecord)) {
            break;
        }
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (!isSquaredDistanceAtLeast((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position)) {
            break;
        }
        vectorSubtractXYZ(&heading, (Vector4 *) motionRecord, &model->position);
        MMathNormalizeVector2(&heading, &heading);
        direction.x = ((f32 (*)(f32)) xglSin)(model->angle);
        direction.z = xglCos(model->angle);
        direction.y = direction.w = 0.0f;
        if (xzDotWithinLimit(&heading, &direction, motionRecord->half_angle_weight)) {
            return 1;
        }
        break;
    case 6:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isSquaredDistanceAtLeast((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position)) {
            return 1;
        }
        break;
    case 7:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isPointNearMirroredSegmentOnly((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position,
                                           probeOrigin)) {
            return 1;
        }
        break;
    case 9:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isPointNearMirroredSegment((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position)) {
            return 1;
        }
        break;
    case 8:
        if (!isObjectFlagged(motionRecord)) {
            break;
        }
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (!isPointNearMirroredSegment((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, &model->position)) {
            break;
        }
        probe.x = motionRecord->sin_value;
        probe.y = 0.0f;
        probe.z = motionRecord->cos_value;
        probe.w = 1.0f;
        heading = probe;
        direction.x = ((f32 (*)(f32)) xglSin)(model->angle);
        direction.z = xglCos(model->angle);
        direction.y = direction.w = 0.0f;
        if (xzDotWithinLimit(&heading, &direction, motionRecord->half_angle_weight)) {
            return 1;
        }
        break;
    case 10:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isSquaredDistanceOrdered((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, probeOrigin, &model->position)) {
            return 1;
        }
        break;
    case 11:
        if (!isCoordinateInRange(motionRecord, &model->position)) {
            return 0;
        }
        if (isPointNearMirroredSegmentOnly((Vector4 *) motionRecord, (Vector4 *) motionRecord + 1, probeOrigin,
                                           &model->position)) {
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

s32 segmentsCrossXZ(Vector4 *start, Vector4 *end, Vector4 *otherStart, Vector4 *otherEnd) {
    Vector4 dir1;
    Vector4 dir2;
    f32 denominator;
    f32 t;
    double absX;
    double absZ;

    dir1.x = end->x - start->x;
    dir1.z = end->z - start->z;
    dir2.x = otherEnd->x - otherStart->x;
    dir2.z = otherEnd->z - otherStart->z;
    denominator = (dir2.x * dir1.z) - (dir2.z * dir1.x);
    if (denominator == 0.0f) {
        return 0;
    }
    t = ((dir1.x * (otherStart->z - start->z)) - (dir1.z * (otherStart->x - start->x))) / denominator;
    if (!(0.0f <= t)) {
        return 0;
    }
    if (!(t <= 1.0f)) {
        return 0;
    }
    absX = dir1.x;
    if (absX < 0.0) {
        absX = 0.0 - absX;
    }
    absZ = dir1.z;
    if (absZ < 0.0) {
        absZ = 0.0 - absZ;
    }
    if (absX > absZ) {
        t = ((otherStart->x + (dir2.x * t)) - start->x) / dir1.x;
    } else {
        t = ((otherStart->z + (dir2.z * t)) - start->z) / dir1.z;
    }
    if (!(0.0f <= t)) {
        return 0;
    }
    if (t <= 1.0f) {
        return 1;
    }
    return 0;
}

/* Returns 1 when point is closer than radius to the XZ segment segmentStart..segmentEnd (tu104 uses it as the clear test). */
s32 isPointNearSegmentXZ(Vector4 *segmentStart, Vector4 *segmentEnd, Vector4 *point, f32 radius) {
    f32 startX;
    f32 startZ;
    f32 segmentDx;
    f32 segmentDz;
    f32 offsetX;
    f32 offsetZ;
    f32 segmentRatio;

    startX = segmentStart->x;
    startZ = segmentStart->z;
    segmentDx = segmentEnd->x - startX;
    segmentDz = segmentEnd->z - startZ;
    offsetX = point->x - startX;
    offsetZ = point->z - startZ;
    segmentRatio = ((segmentDx * offsetX) + (segmentDz * offsetZ)) / ((segmentDx * segmentDx) + (segmentDz * segmentDz));
    if (segmentRatio < 0.0f) {
        segmentRatio = 0.0f;
    }
    if (segmentRatio > 1.0f) {
        segmentRatio = 1.0f;
    }
    offsetX = point->x - ((segmentDx * segmentRatio) + startX);
    offsetZ = point->z - ((segmentDz * segmentRatio) + startZ);
    if (((offsetX * offsetX) + (offsetZ * offsetZ)) < (radius * radius)) {
        return 1;
    }
    return 0;
}

void projectPointOntoSegment(Vector4 *projected, Vector4 *segmentEndpointA, Vector4 *segmentEndpointB, Vector4 *point)
{
  f32 t;
  f32 point_y;
  f32 delta_x;
  f32 proj_x;
  f32 delta_z;
  f32 proj_z;
  f32 start_z;
  f32 start_x;
  start_x = segmentEndpointA->x;
  delta_x = segmentEndpointB->x - start_x;
  start_z = segmentEndpointA->z;
  delta_z = segmentEndpointB->z - start_z;
  t = ((delta_x * (point->x - start_x)) + (delta_z * (point->z - start_z))) / ((delta_x * delta_x) + (delta_z * delta_z));
  proj_x = (delta_x * t) + start_x;
  projected->x = proj_x;
  proj_z = (delta_z * t) + segmentEndpointA->z;
  projected->z = proj_z;
  point_y = point->y;
  projected->w = 1.0f;
  projected->y = point_y;
}

typedef unsigned char u8;

typedef unsigned int u32;

typedef struct SampleRow {
    u8 unmodeled_00[8];
    u16 vertexA;
    u16 vertexB;
    u16 vertexC;
    u8 unmodeled_0E[2];
} SampleRow;

typedef struct SampleTable {
    u16 count;
    u8 unmodeled_02[2];
    Vector4 *vertices;
    u8 unmodeled_08[8];
    SampleRow rows[0];
} SampleTable;

u32 xglSRand(void);
void xglVectorScale(Vector4 *destination, const Vector4 *source, float scale);

/* Writes the average of the three vertices of a random row of table to destination (the sum scaled by 1/3). */
void sampleRowRandomAverage(Vector4 *destination, SampleTable *sampleTable) {
    Vector4 vertexSum;
    SampleRow *sampleRow;
    Vector4 *vertices;
    Vector4 *vertexB;
    Vector4 *vertexC;

    if (sampleTable == 0) {
        return;
    }
    sampleRow = &sampleTable->rows[xglSRand() % sampleTable->count];
    vertices = sampleTable->vertices;
    /* kept: the 16-byte stride is written as a shift and u32 vertexSum; the pointer form changes the code */
    vertexB = (Vector4 *) (((u32) sampleRow->vertexB << 4) + (u32) vertices);
    vertexSum = vertices[sampleRow->vertexA];
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(&vertexSum) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(vertexB) : "memory");
    __asm__ __volatile__("vadd.xyz vf1, vf1, vf2" : : : "memory");
    __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(&vertexSum) : "memory");
    vertexC = (Vector4 *) (((u32) sampleRow->vertexC << 4) + (u32) vertices);
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(&vertexSum) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(vertexC) : "memory");
    __asm__ __volatile__("vadd.xyz vf1, vf1, vf2" : : : "memory");
    __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(&vertexSum) : "memory");
    xglVectorScale(destination, &vertexSum, 0.33333334f);
}

/* Returns 1 when the squared XZ distance between the two vectors exceeds radius squared (radius > 0). */
s32 isOutsideRadiusXZ(void *targetPosition, void *objectPosition, f32 radius) {
    f32 distanceSquared;

    if (radius <= 0.0f) {
        return 0;
    }
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(targetPosition) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(objectPosition) : "memory");
    __asm__ __volatile__("vsub.xyzw vf11, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf11, vf11, vf11" : : : "memory");
    __asm__ __volatile__("vaddz.x vf11, vf11, vf11z" : : : "memory");
    __asm__ __volatile__("qmfc2.ni $8, vf11\n\tmtc1 $8, %0" : "=f"(distanceSquared) :  : "$8", "memory");
    if ((radius * radius) < distanceSquared) {
        return 1;
    }
    return 0;
}

/* Returns 1 when the squared 3D distance between the two vectors exceeds radius squared (radius > 0). */
s32 isOutsideRadius3D(void *targetPosition, void *objectPosition, f32 radius) {
    f32 distanceSquared;

    if (radius <= 0.0f) {
        return 0;
    }
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(targetPosition) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(objectPosition) : "memory");
    __asm__ __volatile__("vsub.xyzw vf11, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf11, vf11, vf11" : : : "memory");
    __asm__ __volatile__("vaddz.x vf11, vf11, vf11z" : : : "memory");
    __asm__ __volatile__("vaddy.x vf11, vf11, vf11y" : : : "memory");
    __asm__ __volatile__("qmfc2.ni $8, vf11\n\tmtc1 $8, %0" : "=f"(distanceSquared) :  : "$8", "memory");
    if ((radius * radius) < distanceSquared) {
        return 1;
    }
    return 0;
}

typedef struct PlanarFactors {
    f32 x;
    f32 z;
    f32 scale;
    f32 aspect;
} PlanarFactors;

void xglMatrixStackUnit(void);
void xglMatrixStackRotY(float angle);
void xglMatrixStackMulVector(Vector4 *transformedVector, const Vector4 *vector);
f32 atan2f(f32, f32);

/* Returns 1 when point lies inside the ellipse centred at factors->x/z, turned by angle, with radii scale and
   aspect * scale. */
s32 isPointInsideRotatedEllipse(Vector4 *point, PlanarFactors *factors, f32 angle) {
    Vector4 pointOffset;
    Vector4 rotatedOffset;
    f32 heading;
    f32 offsetSquared;
    f32 rotatedSquared;

    pointOffset.x = factors->x;
    pointOffset.z = factors->z;
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(point) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(&pointOffset) : "memory");
    __asm__ __volatile__("vsub.xyz vf1, vf1, vf2" : : : "memory");
    __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(&pointOffset) : "memory");

    xglMatrixStackUnit();
    xglMatrixStackRotY(-angle);
    xglMatrixStackMulVector(&rotatedOffset, &pointOffset);
    rotatedOffset.x = rotatedOffset.x * factors->aspect;
    heading = atan2f(rotatedOffset.z, rotatedOffset.x);
    rotatedOffset.x = factors->scale * xglCos(heading);
    rotatedOffset.z = factors->aspect * factors->scale * ((f32 (*)(f32 angle)) xglSin)(heading);
    rotatedOffset.y = 0.0f;
    xglMatrixStackUnit();
    xglMatrixStackRotY(angle);
    xglMatrixStackMulVector(&rotatedOffset, &rotatedOffset);

    rotatedSquared = (rotatedOffset.x * rotatedOffset.x) + (rotatedOffset.z * rotatedOffset.z);
    offsetSquared = (pointOffset.x * pointOffset.x) + (pointOffset.z * pointOffset.z);
    if (offsetSquared < rotatedSquared) {
        return 1;
    }
    return 0;
}

/* Returns 1 when the XZ distance between selfCenter and otherCenter is at most box->w, and otherCenter lies in the
   box (box->x by box->z, turned by box->y). */
s32 isOtherCenterInRotatedBox(Vector4 *selfCenter, Vector4 *otherCenter, Vector4 *box) {
    Vector4 localOffset;
    Vector4 halfExtents;

    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(box) : "memory");
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(selfCenter) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(otherCenter) : "memory");
    __asm__ __volatile__("vmul.xyzw vf21, vf20, vf20" : : : "memory");
    __asm__ __volatile__("vsub.xyz vf11, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf12, vf11, vf11" : : : "memory");
    __asm__ __volatile__("vaddz.x vf12, vf12, vf12z" : : : "memory");
    __asm__ __volatile__("vaddx.x vf21, vf0, vf12x" : : : "memory");
    __asm__ __volatile__("sqc2 vf21, 0(%0)" : : "r"(&localOffset) : "memory");
    if (localOffset.w < localOffset.x) {
        return 0;
    }
    __asm__ __volatile__("sqc2 vf11, 0(%0)" : : "r"(&localOffset) : "memory");
    xglMatrixStackUnit();
    xglMatrixStackRotY(-box->y);
    xglMatrixStackMulVector(&localOffset, &localOffset);
    halfExtents.x = box->x * 0.5f;
    halfExtents.z = box->z * 0.5f;
    if (localOffset.x < -halfExtents.x) {
        return 0;
    }
    if (halfExtents.x < localOffset.x) {
        return 0;
    }
    if (localOffset.z < -halfExtents.z) {
        return 0;
    }
    if (halfExtents.z < localOffset.z) {
        return 0;
    }
    return 1;
}

/* Writes into out the point on the ellipse with radii param->z and param->z * param->w, centred at (param->x, param->y)
   and turned by angle, in the direction of base; out->y is base->y. */
void positionOnRotatedEllipse(Vector4 *outPosition, Vector4 *basePosition, Vector4 *ellipseParam, f32 angle) {
    Vector4 paramOffset;
    Vector4 rotatedOffset;
    f32 heading;
    f32 sinHeading;

    paramOffset.x = ellipseParam->x;
    paramOffset.z = ellipseParam->y;
    __asm__ __volatile__("lqc2 vf1, 0(%0)"
                         :
                         : "r"(basePosition), "m"(basePosition->x), "m"(basePosition->y), "m"(basePosition->z), "m"(basePosition->w)
                         : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(&paramOffset) : "memory");
    __asm__ __volatile__("vsub.xyz vf1, vf1, vf2" : : : "memory");
    __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(&paramOffset) : "memory");
    xglMatrixStackUnit();
    xglMatrixStackRotY(-angle);
    xglMatrixStackMulVector(&rotatedOffset, &paramOffset);
    rotatedOffset.x = rotatedOffset.x * ellipseParam->w;
    heading = atan2f(rotatedOffset.z, rotatedOffset.x);
    rotatedOffset.x = ellipseParam->z * xglCos(heading);
    sinHeading = ((f32 (*)(f32)) xglSin)(heading);
    rotatedOffset.y = 0.0f;
    rotatedOffset.z = ellipseParam->w * ellipseParam->z * sinHeading;
    xglMatrixStackUnit();
    xglMatrixStackRotY(angle);
    xglMatrixStackMulVector(outPosition, &rotatedOffset);
    outPosition->x = outPosition->x + ellipseParam->x;
    outPosition->z = outPosition->z + ellipseParam->y;
    outPosition->y = basePosition->y;
}

void vecDiffAngleXZ(void *vecA, void *vecB) {
    f32 deltaVec[4];

    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(vecA) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(vecB) : "memory");
    __asm__ __volatile__("vsub.xyz vf1, vf1, vf2" : : : "memory");
    __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(deltaVec) : "memory");
    atan2f(deltaVec[2], deltaVec[0]);
}

s32 gScenePair[2] = { 0 };
