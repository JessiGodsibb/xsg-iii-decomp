/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_OPTIONS_H
#define INCLUDE_OV04_OPTIONS_H

#include "ov04/board.h"

/* Functions of ov04/options.c that other OV04 files call. */
void optionUnlocksUpdate(signed char unlockAll);
void optionStageBitSet(s16 bitIndex);
s32 optionCharacterBitTest(s16 bitIndex);
s32 optionStageBitTest(s16 bitIndex);
s32 optionStageBitRangeAllSet(s16 firstBit, s16 lastBit);
void optionStageBitClear(s16 bitIndex);
void optionStateInitDefaults(void);
void boardSetDefaultCamera(s16 board);
void optionCharacterBitSet(s16 bitIndex);
void optionStateSave(void);
void optionStateLoad(void);

#endif
