#ifndef INCLUDE_OV04_TU021_H
#define INCLUDE_OV04_TU021_H

#include "ov04/board.h"

/* Functions of ov04/tu021.c that other OV04 files call. */
s16 bestTimeInsert(s16 stage, s16 time);
s16 bestScoreInsert(s16 stage, s16 score);
void bestTimesFormat(s16 stage, char *text, s16 length);
void bestScoresFormat(s16 stage, char *text, s16 length);
void bestRecordsClear(void);

#endif
