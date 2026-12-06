/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_TU362_H
#define INCLUDE_MAIN_TU362_H

#include "shared.h"

/* tu362 entry points still in asm; the return type is the one its callers use. */
s32 sceneSlotPairsUpdate(s32 mode);

/* The sheet text of the current entry of the enabled pack mode; 0 while neither mode is enabled. */
const char *mrPackCurrentValue(void);

#endif /* INCLUDE_MAIN_TU362_H */
