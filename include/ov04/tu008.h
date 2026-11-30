#ifndef INCLUDE_OV04_TU008_H
#define INCLUDE_OV04_TU008_H

#include "shared.h"

typedef struct LineColor {
    int red;
    int green;
    int blue;
    int alpha;
} LineColor;

extern f32 gGridColor[4];       /* the colour of the background grid (red, green, blue, 128) */
extern f32 gGridColorTarget[4]; /* what it approaches (setGlobalVec3) */

/* Functions of ov04/tu008.c that other OV04 files call. */
void backgroundGridImpulse(s16 row, s16 column, f32 strength);
void recordTextShowEntry(s16 text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void placedRecordSetup(s16 record, s16 kind, s16 x, s16 y, f32 scale, u8 offset, s16 lifetime);
void placedRecordFadeOutRange(s16 first, s16 last);
void placedRecordSetScale(s16 recordNumber, f32 targetScale, f32 speed);
void placedRecordSetTarget(s16 recordNumber, s16 targetX, s16 targetY, f32 speedX, f32 speedY);
void placedRecordSetAlpha(s16 recordNumber, f32 targetAlpha, f32 speed);
void backgroundGridReset(void);
void recordTextShow(char *text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void scoreAdd(s16 player, s16 points);
void setGlobalVec3(f32 x, f32 y, f32 z);

void hudShowComboCount(s16 count, Vector4 *position, signed char showScore);
void hudChangeDisplayCount(s16 change);
void globalVec3SetPreset(s16 index);
void hudDrawCounters(void);
void hudAddProgress(s16 change);
void backgroundGridUpdate(void);
void worldLineDraw(Vector4 *start, Vector4 *end, LineColor *lineColor);
void initPlacedRecordTable(void);
void backgroundGridDraw(void);
void globalVec3Reset(void);
void hudUpdateTimer(void);
void hudShowComboMessage(void);

#endif
