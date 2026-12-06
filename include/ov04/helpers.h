/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_HELPERS_H
#define INCLUDE_OV04_HELPERS_H

#include "ov04/board.h"

/* Functions of ov04/helpers.c that other OV04 files call. */
unsigned int colorScaleChannels(unsigned int color, float scale);
void scratchpadSetValueEnd(s16 scratchpadValue);
void scratchpadSetValueStart(s16 scratchpadValue);

#endif
