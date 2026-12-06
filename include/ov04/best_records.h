/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_BEST_RECORDS_H
#define INCLUDE_OV04_BEST_RECORDS_H

#include "ov04/board.h"

/* Functions of ov04/best_records.c that other OV04 files call. */
s16 bestTimeInsert(s16 stage, s16 time);
s16 bestScoreInsert(s16 stage, s16 score);
void bestTimesFormat(s16 stage, char *text, s16 length);
void bestScoresFormat(s16 stage, char *text, s16 length);
void bestRecordsClear(void);

#endif
