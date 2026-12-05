/* header_harvest: hand-maintained (owner header of main/tu191; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU191_H
#define INCLUDE_MAIN_TU191_H

/* The rotated-sprite drawers of main/tu191; positions are TiFramePos (main/tu173.h). */

#include "shared.h"
#include "main/tu173.h"

/* Textured quad over the rectangle pos .. pos + (offsetX, offsetY), atlas cell at u 143..159, v 32..48;
 * cornerIndex rotates the corner order. */
void fontDrawRotatedSpriteU143(TiFramePos *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);

/* Draws atlas cell `cell` with its top left corner at GS position (x, y). */
void fontDrawRectOfCell(u16 x, u16 y, int cell);

void fontDrawRotatedSpriteU160(TiFramePos *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);

#endif /* INCLUDE_MAIN_TU191_H */
