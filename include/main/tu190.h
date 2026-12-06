/* header_harvest: hand-maintained (owner header of main/tu190; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU190_H
#define INCLUDE_MAIN_TU190_H

/* The glyph drawers of main/tu190. */

#include "main/tu162.h"
#include "shared.h"

/* Draw the glyph of glyphCode at drawTarget: plain, with its attribute, or with its alternate attribute. */
void glyphDrawByCode(ScreenPoint *drawTarget, s32 glyphCode);
void glyphDrawWithAttr(ScreenPoint *drawTarget, s32 glyphCode);
void glyphDrawWithAltAttr(ScreenPoint *drawTarget, s32 glyphCode);
/* Draws glyph pair slot pairNumber at drawTarget. */
void glyphDrawPairSlot(ScreenPoint *drawTarget, s32 pairNumber);

#endif /* INCLUDE_MAIN_TU190_H */
