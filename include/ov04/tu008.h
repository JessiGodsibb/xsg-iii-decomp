#ifndef INCLUDE_OV04_TU008_H
#define INCLUDE_OV04_TU008_H

#include "shared.h"

/* Functions of ov04/tu008.c that other OV04 files call. */
void backgroundGridImpulse(s16 row, s16 column, f32 strength);
void func_00A989B0(s16 text, s16 record, s16 x, s16 y, s16 width, signed char flags, s16 frames, f32 scale);
void placedRecordFadeOutRange(s16 first, s16 last);
void recordSetScaleXY(s16 recordNumber, f32 scaleX, f32 scaleY);
void backgroundGridReset(void);
void recordTextShow(char *text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void scoreAdd(s16 player, s16 points);
void setGlobalVec3(f32 x, f32 y, f32 z);

#endif
