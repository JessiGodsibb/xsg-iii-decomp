#ifndef INCLUDE_OV04_TU003_H
#define INCLUDE_OV04_TU003_H

#include "ov04/board.h"

/* Functions of ov04/tu003.c that other OV04 files call. */
void boardClear(s16 boardIndex);
void boardModelsCreate(s16 boardIndex);
void boardShift(s16);

#endif
