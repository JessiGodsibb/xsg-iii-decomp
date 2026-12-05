#include "common.h"

#include "main/tu173.h"
#include "main/tu185.h"
#include "main/tu172.h"

typedef unsigned char u8;
typedef unsigned short u16;

void xglFontSetColorScale(u8 colorScale);
void fontQueueColorState(int mask);
void fontDrawRectOfCell(u16 x, u16 y, int cell);
u8 statusByte1Get(void);
void fontDrawRotatedSpriteU143(TiFramePos *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);
void fontDrawPanelFrame(TiFramePos *pos, u16 offsetX, u16 offsetY);

/* Draws the entries of a PagedTable as a centred row of cells at (x, y), the left and right arrows beside it
   and one panel frame per entry, tinted by the entry's slot byte. */
void pagedTableDrawCellRow(s32 x, s32 y, PagedTable *table) {
    TiFramePos pos;
    u16 count;
    s32 i;

    if (table == 0) {
        return;
    }
    count = table->filledEntryCount;
    pos.x = x * 16 - count * 240 + 0x6FF8;
    for (i = 0; i < count; i++) {
        xglFontSetColorScale((pagedTableGetSlotByte(table, i) >> 1) + 0x40);
        fontQueueColorState(0x80808080);
        fontDrawRectOfCell(pos.x, y * 16 + 0x71F8, (int) pagedTableGetEntryAt(table, i));
        pos.x += 0x1E0;
    }
    xglFontSetColorScale(statusByte1Get() + 0x40);
    pos.x = (x - count * 15 - 17) * 16 + 0x6FF8;
    pos.y = ((y + 7) << 4) + 0x71F8;
    fontQueueColorState(0x80562E2D);
    fontDrawRotatedSpriteU143(&pos, 3, 0x110, 0x110);
    pos.x = (x + count * 15) * 16 + 0x6FF8;
    fontDrawRotatedSpriteU143(&pos, 1, 0x110, 0x110);
    xglFontSetColorScale(0x80);
    pos.x = x * 16 - count * 240 + 0x6FF8;
    pos.y = y * 16 + 0x71F8;
    for (i = 0; i < count; i++) {
        fontQueueColorState(((unsigned long long) pagedTableGetSlotByte(table, i) << 24) | 0x71802F);
        fontDrawPanelFrame(&pos, 0x1E0, 0x200);
        pos.x += 0x1E0;
    }
}

/* Copies the filled entry count and the pending row of a PagedTable into a sheet's entry count and frame base. */
void tiSheetCopyFields(TiFrameSheet *destSheet, PagedTable *sourceTable) {
    destSheet->entryCount = sourceTable->filledEntryCount;
    destSheet->frameBase = sourceTable->pending;
}

/* Copies only the pending row into the frame base. */
void tiSheetCopyTrailingField(TiFrameSheet *destSheet, PagedTable *sourceTable) {
    destSheet->frameBase = sourceTable->pending;
}

INCLUDE_ASM("asm/main/nonmatchings/tu172", func_0021FCE0);
