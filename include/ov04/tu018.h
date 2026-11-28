#ifndef INCLUDE_OV04_TU018_H
#define INCLUDE_OV04_TU018_H

#include "shared.h"

/* Functions of ov04/tu018.c that other OV04 files call. */
f32 floatApproach(f32 approachFrom, f32 approachTo, f32 stepDivisor);
int intMaxCapped(int leftValue, int rightValue, int limit);
f32 angleApproach(f32 current, f32 target, f32 divisor);

#endif
