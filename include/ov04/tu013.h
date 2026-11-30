#ifndef INCLUDE_OV04_TU013_H
#define INCLUDE_OV04_TU013_H

#include "ov04/board.h"

/* Functions of ov04/tu013.c that other OV04 files call. */
void optionUnlocksUpdate(signed char unlockAll);
void indexBitSetSecond(s16 bitIndex);
s32 indexBitTest(s16 bitIndex);
s32 indexBitTestSecond(s16 bitIndex);
s32 indexBitRangeAllSet(s16 firstBit, s16 lastBit);
void indexBitClearSecond(s16 bitIndex);
void optionStateInitDefaults(void);
void boardSetDefaultCamera(s16 board);
void indexBitSet(s16 bitIndex);
void optionStateSave(void);
void optionStateLoad(void);

#endif
