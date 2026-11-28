#ifndef INCLUDE_OV04_TU011_H
#define INCLUDE_OV04_TU011_H

#include "ov04/board.h"

/* Functions of ov04/tu011.c that other OV04 files call. */
unsigned int colorScale(unsigned int color, float scale);
void ov04SetValueNotifyA(s16 scratchpadValue);
void ov04SetValueNotifyB(s16 scratchpadValue);

#endif
