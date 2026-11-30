#ifndef INCLUDE_OV04_TU010_H
#define INCLUDE_OV04_TU010_H

#include "ov04/board.h"

/* Functions of ov04/tu010.c that other OV04 files call. */
void lightSetApproachTarget(void);
void lightSetTargetColor(s16 index, f32 x, f32 y, f32 z);
void segmentTableLoadPoints(s16 edgeTripleIndex);
void lightSetTargetDirection(s16 index, f32 x, f32 y, f32 z);

#endif
