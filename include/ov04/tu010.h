#ifndef INCLUDE_OV04_TU010_H
#define INCLUDE_OV04_TU010_H

#include "ov04/board.h"

/* Functions of ov04/tu010.c that other OV04 files call. */
void func_00A9A640(void);
void func_00A9A810(s16 index, f32 x, f32 y, f32 z);
void segmentTableLoadPoints(s16 edgeTripleIndex);
void func_00A9A768(s16 index, f32 x, f32 y, f32 z);

#endif
