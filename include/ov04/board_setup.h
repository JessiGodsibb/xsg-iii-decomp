/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_BOARD_SETUP_H
#define INCLUDE_OV04_BOARD_SETUP_H

#include "ov04/board.h"

/* Functions of ov04/board_setup.c that other OV04 files call. */
void boardClear(s16 boardIndex);
void boardModelsCreate(s16 boardIndex);
void boardShift(s16);

#endif
