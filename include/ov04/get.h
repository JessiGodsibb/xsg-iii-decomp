/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_GET_H
#define INCLUDE_OV04_GET_H

#include "shared.h"

/* Functions of ov04/get.c that other OV04 files call. */
float Get_Angle(const Vector4 *fromPoint, const Vector4 *toPoint);
float Get_Decimal_Surplus_for_Radius(float angle);
float Get_Distance(const Vector4 *fromPoint, const Vector4 *toPoint);

float Get_Distance3D(const Vector4 *fromPoint, const Vector4 *toPoint);

void Get_Point_By_Rotation(const Vector4 *basePosition, Vector4 *rotatedPoint, f32 rotationX, f32 rotationY, f32 offsetZ);

f32 floatApproach(f32 approachFrom, f32 approachTo, f32 stepDivisor);
int intMaxCapped(int leftValue, int rightValue, int limit);
f32 angleApproach(f32 current, f32 target, f32 divisor);

int Get_Rnd(int minimum, int maximum);
float Get_ParaboraValue(float startValue, float endValue, short stepIndex, short stepCount, float height);

void Get_MiddlePoint(const Vector4 *fromPoint, const Vector4 *toPoint,
                     short point_index, short point_count, Vector4 *interpolated);

int Check_CrossingOver(const Vector4 *firstLineStart, const Vector4 *firstLineEnd,
                       const Vector4 *secondLineStart, const Vector4 *secondLineEnd);

#endif
