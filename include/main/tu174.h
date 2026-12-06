/* header_harvest: hand-maintained (owner header of main/tu174; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU174_H
#define INCLUDE_MAIN_TU174_H

/* Functions of main/tu174 used by other TUs. */

#include "shared.h"

/* Clears the help-window sheet state: no sheet, draw limit and offsets zero, no pending glyph. */
void sheetStateReset(void);
/* Sets the sheet text the help window shows (0 = none) and measures its lines and width. */
void sheetSetIndex(const char *newSheetIndex);
/* Per-frame tick of the help window: grows the draw limit, pans a scrolling sheet and eases its offset. */
void sheetUpdate(void);
/* Draws the sheet at screen row position (twice, side by side, while it scrolls). */
void sheetDrawFrame(s32 position);
/* The sheet text set by sheetSetIndex. */
const char *sheetGetIndex(void);

#endif /* INCLUDE_MAIN_TU174_H */
