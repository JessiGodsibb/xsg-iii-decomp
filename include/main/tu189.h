/* header_harvest: hand-maintained (owner header of main/tu189; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU189_H
#define INCLUDE_MAIN_TU189_H

/* Functions of main/tu189 used by other TUs. */

#include "shared.h"

/* Draws the 13x17 font-texture cursor sprite at x + 2 * scale, y, scaled by scale. */
void xglFontQueueCursorSprite(u16 x, u16 y, s32 scale);
/* Draws the level gauge at (x, y): gaugeLevel (0 to 40) sets the width of the bar, gaugeRow (0 or 1) its height
   offset. */
void xglFontQueueLevelGauge(u16 x, u16 y, s32 gaugeLevel, s32 gaugeRow);
/* Upper cap of the box frame at (x, y). */
void xglFontQueueFrameCapUpper(s32 x, s32 y);
/* Lower cap of the box frame at (x, y). */
void xglFontQueueFrameCapLower(s32 x, s32 y);
/* Red bar at (x, y) for the given row count: an upper cap, the rows and a lower cap. */
void xglFontQueueBarRed(u16 x, u16 y, s32 barRows);
/* Blue bar: the same layout as xglFontQueueBarRed in the blue colour state. */
void xglFontQueueBarBlue(u16 x, u16 y, s32 barRows);
/* Alpha-blended shade sprite of width x height pixels at (x, y). */
void xglFontQueueShadeSprite(u16 x, u16 y, u16 width, u16 height);
/* Highlight panel at (x, y): a shade and a 48x352 sprite whose colour depends on alpha and highlighted. */
void xglFontQueueHighlightPanel(u16 x, u16 y, s32 highlighted, u8 alpha);

#endif /* INCLUDE_MAIN_TU189_H */
