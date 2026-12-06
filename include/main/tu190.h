/* header_harvest: hand-maintained (owner header of main/tu190; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU190_H
#define INCLUDE_MAIN_TU190_H

/* The atlas glyph drawers of main/tu190. */

#include "main/tu162.h"
#include "shared.h"

/* Draws the atlas glyph of glyphCode at drawTarget. */
void glyphDrawByCode(ScreenPoint *drawTarget, s32 glyphCode);
/* The same with the glyph's attribute row. */
void glyphDrawWithAttr(ScreenPoint *drawTarget, s32 glyphCode);
/* The same with the glyph's alternate attribute row. */
void glyphDrawWithAltAttr(ScreenPoint *drawTarget, s32 glyphCode);
/* Draws the half of pair cell pairNumber (1-based, 0 = none) at drawTarget. */
void glyphDrawPairSlot(ScreenPoint *drawTarget, s32 pairNumber);

#endif /* INCLUDE_MAIN_TU190_H */
