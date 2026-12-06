#include "common.h"

#include "main/tu160.h"
#include "main/tu162.h"
#include "main/tu172.h"
#include "main/tu188.h"
#include "main/tu191.h"


/* Draws the entries of a PagedTable as a centred row of cells at (x, y), the left and right arrows beside it
   and one panel frame per entry, tinted by the entry's slot byte. */
void pagedTableDrawCellRow(s32 x, s32 y, PagedTable *table) {
    ScreenPoint pos;
    u16 count;
    s32 i;

    if (table == 0) {
        return;
    }
    count = table->filledEntryCount;
    pos.x = CELL_GS_X(x) - count * 240;
    for (i = 0; i < count; i++) {
        xglFontSetColorScale((pagedTableGetSlotByte(table, i) >> 1) + 0x40);
        fontQueueColorState(0x80808080);
        fontDrawRectOfCell(pos.x, CELL_GS_Y(y), (int) pagedTableGetEntryAt(table, i));
        pos.x += 0x1E0;
    }
    xglFontSetColorScale(statusByte1Get() + 0x40);
    pos.x = CELL_GS_X(x - count * 15 - 17);
    pos.y = CELL_GS_Y(y + 7);
    fontQueueColorState(0x80562E2D);
    fontDrawRotatedSpriteU143(&pos, 3, 0x110, 0x110);
    pos.x = CELL_GS_X(x + count * 15);
    fontDrawRotatedSpriteU143(&pos, 1, 0x110, 0x110);
    xglFontSetColorScale(0x80);
    pos.x = CELL_GS_X(x) - count * 240;
    pos.y = CELL_GS_Y(y);
    for (i = 0; i < count; i++) {
        fontQueueColorState(((unsigned long long) pagedTableGetSlotByte(table, i) << 24) | 0x71802F);
        fontDrawPanelFrame(&pos, 0x1E0, 0x200);
        pos.x += 0x1E0;
    }
}

/* Copies the filled entry count and the pending row of a PagedTable into a sheet's entry count and frame base. */
void tiSheetCopyFields(TiFrameSheet *destSheet, PagedTable *sourceTable) {
    destSheet->entryCount = sourceTable->filledEntryCount;
    destSheet->scrollEntry = sourceTable->pending;
}

/* Copies only the pending row into the frame base. */
void tiSheetCopyTrailingField(TiFrameSheet *destSheet, PagedTable *sourceTable) {
    destSheet->scrollEntry = sourceTable->pending;
}

/* Sets the frame-sheet text colour and returns the left edge of text centred on centreX. A plain u16 local for this
   edge zero-extends the sum before xglFontTextWidth and does not match. */
static inline u16 sheetFrameTextLeft(u16 centreX, const char *text) {
    centreX -= xglFontTextWidth(text, 0xD) * 8;
    fontQueueColorState(0x80562E2D);
    return centreX;
}

/* Draws the grid of a frame sheet: per column three cells of widths cellWidthA/B/C, each a blended box with one
   separator line per row and one below the last, and the three texts on top (title at a fixed offset, the other
   two centred in their cells). */
void sheetFrameDrawGrid(TiFrameSheet *sheet) {
    FontRect rect;
    s32 column;
    s32 row;
    u16 lineY;
    s32 height; /* sheet->originY + (rows * 0x160 + 0x1F0) in one expression swaps two registers */

    height = sheet->rows * 0x160 + 0x1F0;
    rect.top = sheet->originY;
    rect.right = sheet->originX;
    rect.bottom = sheet->originY + height;
    for (column = 0; column < sheet->columns; column++) {
        rect.left = rect.right;
        rect.right += sheet->cellWidthA;
        if (sheet->cellWidthA != 0) {
            fontQueueColorState(0x73221E1D);
            xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
            lineY = sheet->originY + 0xF0;
            fontQueueColorState(0x73423732);
            for (row = 0; row < sheet->rows + 1; row++) {
                fontQueueLine(rect.left + 0x20, lineY, rect.right - 0x20, lineY);
                lineY += 0x160;
            }
        }
        if (sheet->title != 0) {
            fontQueueColorState(0x80562E2D);
            xglFontDrawStringScaled(sheet->originX + 0x90, sheet->originY + 0x20, sheet->title, 0xD);
        }
        rect.left = rect.right;
        rect.right += sheet->cellWidthB;
        if (sheet->cellWidthB != 0) {
            fontQueueColorState(0x73221E1D);
            xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
            lineY = sheet->originY + 0xF0;
            fontQueueColorState(0x73423732);
            for (row = 0; row < sheet->rows + 1; row++) {
                fontQueueLine(rect.left + 0x20, lineY, rect.right - 0x20, lineY);
                lineY += 0x160;
            }
        }
        if (sheet->messageText != 0) {
            xglFontDrawStringScaled(sheetFrameTextLeft(rect.left + (sheet->cellWidthB >> 1), sheet->messageText) - 0x10,
                                    sheet->originY + 0x20, sheet->messageText, 0xD);
        }
        rect.left = rect.right;
        rect.right += sheet->cellWidthC;
        if (sheet->cellWidthC != 0) {
            fontQueueColorState(0x73221E1D);
            xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
            lineY = sheet->originY + 0xF0;
            fontQueueColorState(0x73423732);
            for (row = 0; row < sheet->rows + 1; row++) {
                fontQueueLine(rect.left + 0x20, lineY, rect.right - 0x20, lineY);
                lineY += 0x160;
            }
        }
        if (sheet->textB != 0) {
            xglFontDrawStringScaled(sheetFrameTextLeft(rect.left + (sheet->cellWidthC >> 1), sheet->textB) - 0x10,
                                    sheet->originY + 0x20, sheet->textB, 0xD);
        }
    }
}
