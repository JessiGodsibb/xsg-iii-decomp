/* header_harvest: hand-maintained (owner header of main/tu166; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU166_H
#define INCLUDE_MAIN_TU166_H

/* Types owned by main/tu166 and shared with other TUs. */

#include "shared.h"

/* One row of the cell colour table: the colours of four cells, then the colour of the whole row. */
typedef struct CellColourRow {
    u32 cellColours[4];  /* +0x00 */
    u32 rowColour;       /* +0x10 */
} CellColourRow;

extern CellColourRow gCellColourRows[];

/* The icon cell drawn before each caption of iconCaptionDraw, indexed by captionId. */
extern signed char gCaptionIconCells[8];

#endif /* INCLUDE_MAIN_TU166_H */
