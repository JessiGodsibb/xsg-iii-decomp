/* header_harvest: hand-maintained (owner header of main/tu172; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU172_H
#define INCLUDE_MAIN_TU172_H

/* Functions of main/tu172 used by other TUs. */

#include "main/tu173.h"
#include "main/tu185.h"

/* Draws the entries of a PagedTable as a centred row of cells at (x, y) with the arrows and panel frames. */
void pagedTableDrawCellRow(s32 x, s32 y, PagedTable *table);
void tiSheetCopyFields(TiFrameSheet *destSheet, PagedTable *sourceTable);
void tiSheetCopyTrailingField(TiFrameSheet *destSheet, PagedTable *sourceTable);
/* Draws the grid of a frame sheet: the boxes of its cells, the separator lines and the texts of each column. */
void sheetFrameDrawGrid(TiFrameSheet *sheet);

#endif /* INCLUDE_MAIN_TU172_H */
