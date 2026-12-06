/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_BACKGROUND_H
#define INCLUDE_OV04_BACKGROUND_H

#include "ov04/board.h"

/* Functions of ov04/background.c that other OV04 files call. */
void backgroundModelSet(short kind);
void backgroundFadeUpdate(void);
void edgeBuffersReset(void);

#endif
