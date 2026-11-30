#ifndef INCLUDE_OV04_TU008_H
#define INCLUDE_OV04_TU008_H

#include "shared.h"

/* Functions of ov04/tu008.c that other OV04 files call. */
void backgroundGridImpulse(s16 row, s16 column, f32 strength);
void recordTextShowEntry(s16 text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void placedRecordSetup(s16 record, s16 kind, s16 x, s16 y, f32 scale, u8 offset, s16 lifetime);
void placedRecordFadeOutRange(s16 first, s16 last);
void recordSetScaleXY(s16 recordNumber, f32 scaleX, f32 scaleY);
void setRecordPosition(s16 recordNumber, s16 posX, s16 posY, f32 valueX, f32 valueY);
void recordSetOffsetXY(s16 recordNumber, f32 offsetX, f32 offsetY);
void backgroundGridReset(void);
void recordTextShow(char *text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void scoreAdd(s16 player, s16 points);
void setGlobalVec3(f32 x, f32 y, f32 z);

void hudShowComboCount(s16 count, Vector4 *position, signed char showScore);
void hudChangeDisplayCount(s16 change);
void globalVec3SetPreset(s16 index);
void hudDrawCounters(void);
void hudAddProgress(s16 change);

#endif
