#ifndef INCLUDE_OV04_TU007_H
#define INCLUDE_OV04_TU007_H

#include "shared.h"

/* Functions of ov04/tu007.c that other OV04 files call. */
void actorTableStartChannelSelector(s16 actorIndex, s16 actorSelector);
void transformSlotSetup(s16 slot, s16 kind, const Vector4 *position, f32 scale);
void transformParticleSpawn(s16 kind, Vector4 *position, f32 x, f32 y, f32 z, f32 scale);
void actorTableStartChannelValue(s16 actorIndex, s16 actorSelector, f32 channelValue);

void textTemplatesInit(void);

/* The texts textTemplatesInit builds from entries 0x376..0x379 of the text table, and where their digits start. */
extern char gBoardStatusText[];
extern char gBoardCursorText[];
extern char gBestTimesText[];                    /* the best times of a stage */
extern char gBestScoresText[];                    /* the best scores of a stage */
extern s16 gBestTimesDigitOffsets[5][3];
extern s16 gBestScoresDigitOffsets[5];
extern s16 gBoardStatusDigitOffsets[6];
extern s16 gBoardCursorDigitOffsets[3];
void placedRecordsDraw(void);
void transformPoolInit(void);

#endif
