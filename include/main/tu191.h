/* header_harvest: hand-maintained (owner header of main/tu191; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU191_H
#define INCLUDE_MAIN_TU191_H

/* Screen position types and the rotated-sprite drawers of main/tu191. */

#include "shared.h"

/* A screen position in GS coordinates. */
typedef struct ScreenPoint {
    u16 x;
    u16 y;
} ScreenPoint;

/* Textured quad over the rectangle pos .. pos + (offsetX, offsetY), atlas cell at u 143..159, v 32..48;
 * cornerIndex rotates the corner order. */
void fontDrawRotatedSpriteU143(ScreenPoint *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);

void fontDrawRotatedSpriteU160(ScreenPoint *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);

#endif /* INCLUDE_MAIN_TU191_H */
