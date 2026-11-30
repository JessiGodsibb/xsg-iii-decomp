#ifndef INCLUDE_OV04_GET_017_H
#define INCLUDE_OV04_GET_017_H

#include "shared.h"

/* Functions of ov04/get_017.c that other OV04 files call. */
float Get_Angle(const Vector4 *fromPoint, const Vector4 *toPoint);
float Get_Decimal_Surplus_for_Radius(float angle);
float Get_Distance(const Vector4 *fromPoint, const Vector4 *toPoint);

float Get_Distance3D(const Vector4 *fromPoint, const Vector4 *toPoint);

void Get_Point_By_Rotation(const Vector4 *basePosition, Vector4 *rotatedPoint, f32 rotationX, f32 rotationY, f32 offsetZ);

#endif
