#include "common.h"

#include "main/xenoActor.h"
#include "main/tu307.h"
void XenoActorSetChannelValue(XenoActor *actor, float value);
void XenoActorEnableChannel(XenoActor *actor);
void XenoActorSetModeInSlot(XenoActor *actor, u32 index, int slot);

/* Motion ids from 50 up select table 1 (slot = id - 50); lower ids select table 0.
   A changed motion restarts the channel with the given scale. */
void XenoActorSetMotion(XenoActor *actor, float scale, int motion) {
    int motionTable;
    int motionSlot;

    if ((u32) motion >= 50) {
        motionSlot = motion - 50;
        motionTable = 1;
    } else {
        motionSlot = motion;
        motionTable = 0;
    }
    if (actor->currentMotionSlot != motionSlot || actor->currentMotionTable != motionTable) {
        XenoActorSetChannelValue(actor, scale);
        XenoActorEnableChannel(actor);
        XenoActorSetModeInSlot(actor, motionTable, motionSlot);
    }
}

/* Returns 1 when the actor already plays motion id, decoded like XenoActorSetMotion. */
int XenoActorIsMotion(XenoActor *actor, int motion) {
    int motionTable;
    int motionSlot;

    if ((u32) motion >= 50) {
        motionSlot = motion - 50;
        motionTable = 1;
    } else {
        motionSlot = motion;
        motionTable = 0;
    }
    if (actor->currentMotionSlot == motionSlot) {
        if (actor->currentMotionTable == motionTable) {
            return 1;
        }
    }
    return 0;
}

typedef int s32;

typedef float f32;

void xzNoopCallback(void) {

}

s32 xzSegmentRangeTest(f32 *distanceRange, f32 *unitDirection, f32 *sweepFrom, f32 *sweepTo)
{
  __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(distanceRange) : "memory");
  __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(sweepFrom) : "memory");
  __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(sweepTo) : "memory");
  __asm__ __volatile__("vmul.xyzw vf21, vf20, vf20" : : : "memory");
  __asm__ __volatile__("vsub.xyz vf11, vf1, vf2" : : : "memory");
  __asm__ __volatile__("vmul.xyz vf12, vf11, vf11" : : : "memory");
  __asm__ __volatile__("vaddz.x vf12, vf12, vf12z" : : : "memory");
  __asm__ __volatile__("vaddx.x vf20, vf0, vf12x" : : : "memory");
  __asm__ __volatile__("vaddz.y vf20, vf0, vf21z" : : : "memory");
  __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(distanceRange) : "memory");
  if (!(distanceRange[1] >= distanceRange[0]))
  {
    return 0;
  }
  __asm__ __volatile__("vsqrt Q, vf12x" : : : "memory");
  __asm__ __volatile__("vwaitq" : : : "memory");
  __asm__ __volatile__("vaddq.z vf13, vf0, Q" : : : "memory");
  __asm__ __volatile__("vdiv Q, vf0w, vf13z" : : : "memory");
  __asm__ __volatile__("vwaitq" : : : "memory");
  __asm__ __volatile__("vmulq.xyz vf3, vf11, Q" : : : "memory");
  __asm__ __volatile__("vsub.xyz vf14, vf20, vf13" : : : "memory");
  __asm__ __volatile__("vmulz.xyz vf4, vf3, vf14z" : : : "memory");
  __asm__ __volatile__("sqc2 vf4, 0(%0)" : : "r"(distanceRange) : "memory");
  __asm__ __volatile__("sqc2 vf3, 0(%0)" : : "r"(unitDirection) : "memory");
  return 1;
}

void xglMatrixStackUnit(void);
void xglMatrixStackRotY(float angle);
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);

/* Box push test. Rotates the from-to delta into the box frame and clamps it to the box
   half extents. Outside the box it writes the world-space push to out and returns 1;
   a rejected box returns 0. out->x holds the squared xz length of from-to and out->w
   holds box->w squared, which the early reject compares. */
int xzBoxSegmentPush(Vector4 *out, Vector4 *unitDirection, const Vector4 *box, const Vector4 *from,
                  const Vector4 *to, float radius) {
    AlignedVector4 offset;
    AlignedVector4 clampedDelta;
    AlignedVector4 pushVector;
    int isInsideBox;
    double penetrationX;
    double penetrationZ;
    double boxWidth;
    double boxDepth;
    double absDeltaX;
    double absDeltaZ;
    double deltaX;
    double deltaZ;

    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(box) : "memory");
    __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(from) : "memory");
    __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(to) : "memory");
    __asm__ __volatile__("vmul.xyzw vf21, vf20, vf20" : : : "memory");
    __asm__ __volatile__("vsub.xyz vf11, vf1, vf2" : : : "memory");
    __asm__ __volatile__("vmul.xyz vf12, vf11, vf11" : : : "memory");
    __asm__ __volatile__("vaddz.x vf12, vf12, vf12z" : : : "memory");
    __asm__ __volatile__("vaddx.x vf21, vf0, vf12x" : : : "memory");
    __asm__ __volatile__("sqc2 vf21, 0(%0)" : : "r"(out) : "memory");
    if (out->w < out->x) {
        return 0;
    }
    isInsideBox = 1;
    __asm__ __volatile__("vrsqrt Q, vf0w, vf21x" : : : "memory");
    __asm__ __volatile__("vwaitq" : : : "memory");
    __asm__ __volatile__("vmulq.xyz vf3, vf11, Q" : : : "memory");
    __asm__ __volatile__("sqc2 vf11, 0(%0)" : : "r"(&offset) : "memory");
    __asm__ __volatile__("sqc2 vf3, 0(%0)" : : "r"(unitDirection) : "memory");

    xglMatrixStackUnit();
    xglMatrixStackRotY(-box->y);
    xglMatrixStackMulVector(&offset, &offset);

    pushVector.x = box->x * 0.5f;
    pushVector.z = box->z * 0.5f;
    if (offset.x < -pushVector.x) {
        clampedDelta.x = -pushVector.x;
        isInsideBox = 0;
    } else if (pushVector.x < offset.x) {
        clampedDelta.x = pushVector.x;
        isInsideBox = 0;
    } else {
        clampedDelta.x = offset.x;
    }
    if (offset.z < -pushVector.z) {
        clampedDelta.z = -pushVector.z;
        isInsideBox = 0;
    } else if (pushVector.z < offset.z) {
        clampedDelta.z = pushVector.z;
        isInsideBox = 0;
    } else {
        clampedDelta.z = offset.z;
    }

    if (isInsideBox != 0) {
        boxWidth = box->x;
        deltaX = offset.x;
        absDeltaX = deltaX;
        if (deltaX < 0.0) {
            absDeltaX = 0.0 - deltaX;
        }
        penetrationX = boxWidth - absDeltaX;
        boxDepth = box->z;
        deltaZ = offset.z;
        absDeltaZ = deltaZ;
        if (deltaZ < 0.0) {
            absDeltaZ = 0.0 - deltaZ;
        }
        penetrationZ = boxDepth - absDeltaZ;
        if (penetrationX < penetrationZ) {
            if (0.0f < offset.x) {
                pushVector.x = (pushVector.x - offset.x) + radius;
            } else {
                pushVector.x = (-pushVector.x - offset.x) - radius;
            }
            pushVector.z = 0.0f;
        } else {
            if (0.0f < offset.z) {
                pushVector.z = (pushVector.z - offset.z) + radius;
            } else {
                pushVector.z = (-pushVector.z - offset.z) - radius;
            }
            pushVector.x = 0.0f;
        }
    } else {
        f32 zeroComponent = 0.0f;
        pushVector.z = radius;
        clampedDelta.y = zeroComponent;
        offset.y = zeroComponent;
        if (xzSegmentRangeTest(&pushVector.x, &clampedDelta.x, &offset.x, &clampedDelta.x) == 0) {
            return 0;
        }
    }

    xglMatrixStackUnit();
    xglMatrixStackRotY(box->y);
    xglMatrixStackMulVector(out, &pushVector);
    return 1;
}
