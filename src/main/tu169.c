#include "common.h"
#include "main/tu156.h"
#include "main/battle_stats.h"
#include "ov02/battle_unit_slots.h"
#include "main/tu169.h"
#include "main/tu162.h"
#include "main/tu166.h"
#include "main/tu185.h"
#include "main/tu173.h"
#include "main/tu191.h"
#include "ov04/main_calls.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_00219C30);

typedef int s32;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
void fontQueueSprite(u16 startX, u16 startY, u16 endX, u16 endY);
void fontQueueLine(u16 startX, u16 startY, u16 endX, u16 endY);
void fontQueueRectTwoColors(FontRect *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);
void fontQueueScissor(int scissorLeft, int scissorTop, int scissorRight, int scissorBottom);
void fontQueueFullScissor(void);
s32 xglFontGetStateMask(void);
s32 xglFontScaleAlpha(s32 alpha);
void xglFontColorIndexAdd(s32 delta);
void xglFontResetState(void);
void xglFontPrintTitle(void);
void xglFontPrintEscapeByte(int escapeArgument);
void xglFontPrintExtendedColor(int red, int green, int blue);
void xglFontPrintAlphaCommand(int alphaMode, int alphaIndex, int alpha);
void xglFontSetColor(int red, int green, int blue);
void xglFontPrintIndexed(s32 x, s32 y, const char *text);
void xglFontPrintTitledText(s32 x, s32 y, char *text, s32 labelValue);
void xglFontDrawFramedRect(FontRect *rect, s32 overlayLevel, s32 overlayColour);
void xglFontQueueHighlightPanel(u16 x, u16 y, s32 highlighted, u8 alpha);
s32 xglFontDrawStringScaled(u16 x, u16 y, char *text, s32 size);
s32 xglFontDrawDigits(u16 x, u16 y, s32 value, s32 size);
void glyphDrawPairSlot(TiFramePos *drawTarget, s32 pairNumber);
char *messageTextGet(int index);
char *func_00A84C68(s32 entryNumber, s32 field);

void lookupEntryByKind(s32 context, s32 tag, s32 lookupTableId, s32 lookupEntryKey) {
    u8 *foundText;

    foundText = 0;
    switch (lookupTableId) {                                 /* irregular */
    case 2:
        foundText = func_00A84A90(lookupEntryKey, 1);
        break;
    case 1:
        foundText = func_00A84B08(lookupEntryKey, 1);
        break;
    case 0:
        foundText = func_00A84C68(lookupEntryKey, 1);
        break;
    case 3:
        foundText = func_00A84B78(lookupEntryKey, 1);
        break;
    }
    fontQueueColorState(0x80626262);
    func_0021EA68(context, tag, foundText, 0xE0);
}

void fontDrawRectOfCell(u16 x, u16 y, int cell);
extern signed char D_003E72B0[8];
s32 xglFontDrawCharScaled(u16 x, u16 y, s8 character, s32 scale);
void xglFontDrawDefault(FontRect *rect, s32 level);

void xglFontIconCaptionDraw(s32 x, s32 y, s32 captionId) {
    FontRect rect;
    s32 captionTop;
    s32 textY;
    u16 captionLeft;

    rect.left = (x << 4) + 0x6FF8;
    rect.top = (y << 4) + 0x71F8;
    rect.right = (x << 4) + 0x7288;
    rect.bottom = (y << 4) + 0x73B8;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = rect.right;
    rect.right += 0xB70;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    captionLeft = CELL_GS_X(x + 0x2D);
    captionTop = ((y + 4) << 4) + 0x71F8;
    rect.top = captionTop;
    rect.right = ((x + 0x2D) << 4) + 0x7AF8;
    rect.left = captionLeft;
    rect.bottom = ((y + 4) << 4) + 0x7338;
    textY = ((y + 7) << 4) + 0x71F8;
    fontQueueRectTwoColors(&rect, 0x803A2827, 0x3A2827, 0x101);
    fontQueueColorState(0x80808080);
    fontDrawRectOfCell(CELL_GS_X_SNAPPED(x + 6), captionTop & GS_PIXEL_MASK, D_003E72B0[captionId]);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x30), textY & GS_PIXEL_MASK,
                            messageTextGet(captionId + 0xFF), 0x10);
}

void xglFontSkillPointsPanelDraw(s32 x, s32 y, s32 unitId) {
    FontRect rect;
    BattleStats *stats;

    stats = unitGetValueById(unitId);
    rect.left = (x << 4) + 0x6FF8;
    rect.top = (y << 4) + 0x71F8;
    rect.right = ((x + 0xC0) << 4) + 0x6FF8;
    rect.bottom = ((y + 0x18) << 4) + 0x71F8;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = ((x + 4) << 4) + 0x6FF8;
    rect.top = ((y + 4) << 4) + 0x71F8;
    rect.right = ((x + 0xBC) << 4) + 0x6FF8;
    rect.bottom = ((y + 0x14) << 4) + 0x71F8;
    fontQueueRectTwoColors(&rect, 0x803A2827, 0x3A2827, 0x101);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 7), CELL_GS_Y(y + 6), messageTextGet(0x12B), 0xD);
    xglFontDrawCharScaled(CELL_GS_X_SNAPPED(x + 0x78), CELL_GS_Y(y + 6), ':', 0xD);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(CELL_GS_X_SNAPPED(x + 0xB0), CELL_GS_Y_SNAPPED(y + 5), stats->skillPoints, 0xD);
}

void xglFontCenteredTextWindowDraw(s32 x, s32 y, const char *titleText, const char *bodyText) {
    FontRect rect;
    s32 titleWidth;
    s32 bodyWidth;
    s32 width;
    s32 left;

    titleWidth = 0;
    bodyWidth = 0;
    if (titleText != 0) {
        titleWidth = xglFontGetFormattedWidth(titleText);
    }
    if (bodyText != 0) {
        bodyWidth = xglFontGetFormattedWidth(bodyText);
    }
    width = (bodyWidth < titleWidth) ? titleWidth : bodyWidth;
    width += 0x20;
    left = CELL_GS_X(x - (width >> 1));
    rect.left = left;
    rect.top = CELL_GS_Y(y);
    rect.right = left + (width << 4);
    rect.bottom = CELL_GS_Y(y) + 0x3D0;
    fontQueueColorState(0x73272120);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x80554643);
    fontQueueSprite(rect.left + 0x40, rect.top + 0x40, rect.right - 0x40, rect.top + 0x1B0);
    xglFontPrintTitle();
    xglFontPrintEscapeByte(0x10);
    xglFontPrintExtendedColor(0, 0, 0);
    xglFontPrintAlphaCommand(0x44, 0, 0x80);
    if (titleText != 0) {
        xglFontSetColor(0x2D, 0x2D, 0x56);
        xglFontPrintIndexed(x - (titleWidth >> 1), y + 4, titleText);
    }
    if (bodyText != 0) {
        xglFontSetColor(0x62, 0x62, 0x62);
        xglFontPrintIndexed(x - (bodyWidth >> 1), y + 0x1E, bodyText);
    }
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021A990);

void xglFontHelpBarDraw(s32 x, s32 y, const char *text, s32 minWidth) {
    FontRect rect;
    s32 width;
    s32 textWidth;
    s32 left;

    width = (minWidth != 0) ? minWidth : 0x90;
    if (text != 0) {
        textWidth = (xglFontGetFormattedWidth(text) * 14 >> 4) + 0x20;
        if (width < textWidth) {
            width = textWidth;
        }
    }
    left = ((x + 0x20) << 4) + 0x6FF8;
    rect.left = left;
    rect.top = (y << 4) + 0x71F8;
    rect.right = left + (width << 4);
    rect.bottom = (y << 4) + 0x7388;
    xglFontDrawDefault(&rect, 0);
    rect.left = (x << 4) + 0x6FF8;
    rect.right = (x << 4) + 0x71A8;
    fontQueueColorState(0x73514442);
    xglFontDrawBoxBlend(&rect, 2, 0x734B3E3E, 1);
    fontQueueColorState(0x80000000);
    fontQueueSprite(CELL_GS_X_SNAPPED(x + 0x1B), rect.top, left & GS_PIXEL_MASK, rect.bottom);
    xglFontQueueHighlightPanel(CELL_GS_X_SNAPPED(x + 0x1C), CELL_GS_Y_SNAPPED(y + 3), 1, 0x80);
    if (text != 0) {
        xglFontPrintTitle();
        xglFontPrintEscapeByte(0xE);
        xglFontPrintExtendedColor(0, 0, 0);
        xglFontPrintIndexed(x + 0x2C, y + 2, text);
    }
}

extern s32 D_00550C74;

void setPendingValue(s32 value) {
    D_00550C74 = value;
}

void flushPendingValue(void) {
    if (D_00550C74 != 0) {
        xglFontHelpBarDraw(0, 0xB, (const char *)D_00550C74, 0);
    }
}


/* The colour bits of a font state mask. */
#define COLOUR_RGB_MASK 0xFFFFFF


void rectDrawLevelFrame(FontRect *rect, s32 level, s32 mode)
{
  FontRect rectCopy;
  s32 shiftedX;
  u16 rectY;
  u16 rectWidth;
  u16 rectHeight;
  u16 rectX;
  u16 left;
  u16 top;
  u32 levelByte;
  levelByte = level & 0xFF;
  rectY = rect->top;
  rectWidth = rect->right;
  rectHeight = rect->bottom;
  shiftedX = rect->left + 0x100;
  rectCopy.left = shiftedX;
  rectCopy.top = rectY;
  rectCopy.right = rectWidth;
  rectCopy.bottom = rectHeight;
  xglFontDrawFramedRect(&rectCopy, levelByte >> 1, ((mode != 0) ? (0xF98980) : (0xA8B234)));
  rectX = rect->left;
  rectCopy.left = rectX;
  rectCopy.right = rectX + 0xB0;
  fontQueueColorState(0x73514442);
  xglFontDrawBoxBlend(&rectCopy, 2, 0x734B3E3E, 1);
  fontQueueColorState(0x80000000);
  left = rect->left;
  top = rect->top;
  fontQueueSprite((left + 0xB0) & 0xFFFF, top, (left + 0x110) & 0xFFFF, (top + 0x190) & 0xFFFF);
  xglFontQueueHighlightPanel((rect->left + 0xC0) & 0xFFFF, (rect->top + 0x30) & 0xFFFF, mode, levelByte);
}

void rectDrawLevelFrameFixed(FontRect *rect, s32 level, s32 mode)
{
  FontRect rectCopy;
  s32 shiftedX;
  u16 rectHeight;
  u16 rectWidth;
  u16 rectY;
  u16 rectX;
  u16 left;
  u16 top;
  u32 levelByte;
  rectY = rect->top;
  levelByte = level & 0xFF;
  rectWidth = rect->right;
  rectHeight = rect->bottom;
  shiftedX = rect->left + 0x100;
  rectCopy.left = shiftedX;
  rectCopy.top = rectY;
  rectCopy.right = rectWidth;
  rectCopy.bottom = rectHeight;
  xglFontDrawFramedRect(&rectCopy, levelByte >> 1, ((mode != 0) ? (0xF98980) : (0xA8B234)));
  rectX = rect->left;
  rectCopy.left = rectX;
  rectCopy.right = rectX + 0xB0;
  fontQueueColorState(0x73514442);
  xglFontDrawBoxBlend(&rectCopy, 2, 0x734B3E3E, 1);
  fontQueueColorState(0x80000000);
  left = rect->left;
  top = rect->top;
  fontQueueSprite((left + 0xB0) & 0xFFFF, top, (left + 0x110) & 0xFFFF, (top + 0x190) & 0xFFFF);
  xglFontQueueHighlightPanel((rect->left + 0xC0) & 0xFFFF, (rect->top + 0x30) & 0xFFFF, mode, 0x80);
}


/* Draws the page of a PagedTable at cell (x, y) plus its text box origin: a level frame and the text of each entry,
 * fading the entries in one after the other as reveal grows (each entry starts 4 steps later per row of distance
 * from the cursor). Entries are laid out in a row when altPageSize has bit 3 set, else in a column, wrapping after
 * a page; a key with PAGED_TABLE_KEY_RULE leaves an extra gap after its entry. */
void pagedTableDrawPage(PagedTable *table, s32 x, s32 y, s32 reveal) {
    s32 i;
    s32 startX;
    s32 startY;
    s32 rowIndex;
    s32 pageLength;
    s32 entry;
    s32 delay;
    s32 textFade;
    s32 highlightFade;
    s32 frameFade;
    u8 level;
    u8 green;
    u8 blue;
    char *text;
    FontRect rect;

    if (table->capacity == 0) {
        return;
    }
    rowIndex = 0;
    x += table->textBox[0];
    y += table->textBox[1];
    entry = table->pending;
    pageLength = pagedTableGetPageLength(table);
    startX = x;
    startY = y;
    xglFontSetAlphaScale(xglFontScaleAlpha(reveal < 0x10 ? (u8) (reveal << 3) : 0x80));
    for (i = 0; i < pageLength; i++, entry++) {
        delay = (entry - table->cursor < 0 ? table->cursor - entry : entry - table->cursor) * 4;
        if (entry >= table->filledEntryCount) {
            break;
        }
        if (reveal < delay + 0x10) {
            textFade = 0;
        } else if (reveal < delay + 0x20) {
            textFade = reveal - delay - 0x10;
        } else {
            textFade = 0x10;
        }
        if (reveal < delay + 0x20) {
            highlightFade = 0;
        } else if (reveal < delay + 0x30) {
            highlightFade = reveal - delay - 0x20;
        } else {
            highlightFade = 0x10;
        }
        frameFade = reveal - pagedTableGetPageLength(table) * 4 - 8;
        if (frameFade < 0) {
            frameFade = 0;
        } else if (frameFade > 0x10) {
            frameFade = 0x10;
        }
        rect.left = CELL_GS_X(x);
        rect.top = CELL_GS_Y(y);
        rect.right = rect.left + (table->headerSize << 4);
        rect.bottom = rect.top + (table->headerOffset << 4);
        switch (table->entryKeys[entry].flags & PAGED_TABLE_KEY_KIND_MASK) {
        case 1:
        default:
            text = table->entryPointers[entry];
            break;
        case 5:
            text = messageTextGet((s32) table->entryPointers[entry]);
            break;
        }
        if (!(table->entryKeys[entry].flags & PAGED_TABLE_KEY_HIDDEN)) {
            if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_FIXED_FRAME) {
                level = (pagedTableGetSlotByte(table, entry) * frameFade) >> 4;
                rectDrawLevelFrameFixed(&rect, level,
                                        table->cursor != entry ||
                                            (table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED));
            } else {
                level = (pagedTableGetSlotByte(table, entry) * frameFade) >> 4;
                rectDrawLevelFrame(&rect, level, table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED);
            }
        }
        xglFontColorIndexAdd(2);
        if (text != 0 && !(table->entryKeys[entry].flags & PAGED_TABLE_KEY_HIDDEN)) {
            xglFontPrintTitle();
            xglFontPrintEscapeByte(0x10);
            xglFontPrintExtendedColor(0, 0, 0);
            xglFontPrintAlphaCommand(0x44, 0, (u8) (((textFade << 3) * pagedTableGetFlagByte(table, entry)) >> 7));
            if (highlightFade != 0) {
                if (entry == table->cursor) {
                    if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED) {
                        xglFontSetColor(0x40, 0x44, 0x7C);
                    } else {
                        green = ((pagedTableGetSlotByte(table, entry) * 0x19) >> 7) + 0x62;
                        blue = ((pagedTableGetSlotByte(table, entry) * 0x14) >> 7) + 0x62;
                        xglFontSetColor(0x62, green, blue);
                    }
                } else {
                    xglFontSetColor(0x62, 0x62, 0x62);
                }
            } else {
                xglFontSetColor(0x70, 0x70, 0x80);
            }
            xglFontPrintIndexed(x + 0x1C, y + 1, text);
            if (table->cursor < entry) {
                fontQueueScissor(x, y, x + table->headerSize - 1, y + ((table->headerOffset * textFade) >> 4) - 1);
            } else if (entry < table->cursor) {
                fontQueueScissor(x, y + ((table->headerOffset * (0x10 - textFade)) >> 4), x + table->headerSize - 1,
                                 y + table->headerOffset - 1);
            } else if (textFade == 0) {
                fontQueueScissor(0, 0, 0, 0);
            }
            if (reveal < 0x80) {
                xglFontResetState();
            }
            fontQueueFullScissor();
        }
        rowIndex++;
        if (table->altPageSize & 8) {
            if (rowIndex == pagedTableGetPageLength(table)) {
                rowIndex = 0;
                x = startX;
            } else {
                x += table->headerSize;
                if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_RULE) {
                    x += table->headerOffset;
                }
            }
        } else {
            if (rowIndex == pagedTableGetPageLength(table)) {
                rowIndex = 0;
                y = startY;
            } else {
                y += table->headerOffset;
                if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_RULE) {
                    y += table->headerOffset;
                }
            }
        }
    }
    xglFontSetAlphaScale(0x80);
    fontQueueDepthTest(0);
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021B518);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021B740);


/* Caption box at cell (x, y) with message 0x5B and up to two glyph pair slots. */
void rectDrawCaptionPairBox(s32 x, s32 y, s32 firstPair, s32 secondPair) {
    FontRect rect;
    char *caption;

    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xAC);
    rect.bottom = CELL_GS_Y(y + 0x2A);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 0x23, 0, 0);
    fontQueueColorState(0x80545934);
    caption = messageTextGet(0x5B);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x11), CELL_GS_Y_SNAPPED(y + 0xF), caption, 0xD);
    fontQueueColorState(0x80808080);
    rect.top = CELL_GS_Y(y + 5);
    if (secondPair > 0) {
        rect.left = CELL_GS_X(x + 0x4F);
    } else {
        rect.left = CELL_GS_X(x + 0x66);
    }
    /* The pair slot position is the rect's first two halfwords: left and top. */
    glyphDrawPairSlot((TiFramePos *) &rect, firstPair);
    if (secondPair != 0) {
        rect.left = CELL_GS_X(x + 0x7F);
        glyphDrawPairSlot((TiFramePos *) &rect, secondPair);
    }
}


/* Draws a boxed value at cell (cellX, cellY): the number, then message 0x5C as its label beside it. */
void labelledValueBoxDraw(s32 cellX, s32 cellY, s32 value) {
    FontRect box;
    char *label;
    box.left = CELL_GS_X(cellX);
    box.top = CELL_GS_Y(cellY);
    box.right = CELL_GS_X(cellX + 0xAC);
    box.bottom = CELL_GS_Y(cellY + 0x1D);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&box, 0x23, 0, 0);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(CELL_GS_X_SNAPPED(cellX + 0x91), CELL_GS_Y_SNAPPED(cellY + 7), value, 0x10);
    label = messageTextGet(0x5C);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(cellX + 0x95), CELL_GS_Y_SNAPPED(cellY + 9), label, 0x10);
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021BB68);

extern signed char D_00550C78;

void setPendingByte(signed char value) {
    D_00550C78 = value;
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021BD10);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021C5E8);

s32 func_0021BD10();
s32 func_0021C5E8(s32, s32, s32, s32);

void dispatchCodeRange(s32 targetId, u32 messageCode, s32 value, s32 messageFlags) {
    if (messageCode - 1 < 0xCU) {
        func_0021BD10();
    }
    if (messageCode - 0xD >= 5U) {
        return;
    }
    func_0021C5E8(targetId, messageCode, value, messageFlags);
}

/* Column x of roster entry index: entries 0-2 start at 0x2F, later ones at 0x4D (wide layout, spaced 73 apart)
   or 0x34 (narrow layout, spaced 48 apart). */
s32 rosterColumnXGet(s32 wideLayout, s32 index) {
    s32 columnX;
    columnX = 0x2F;
    if (index >= 3) {
        columnX = 0x4D;
        if (wideLayout == 0) {
            columnX = 0x34;
        }
    }
    if (wideLayout != 0) {
        columnX += index * 73;
    } else {
        columnX += index * 48;
    }
    return columnX;
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021CB90);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021CFF0);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021D420);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021D620);


/* Draws a stat value at (x, y) coloured by its comparison with a reference: above it in 0x80713F37 with arrow
   sprite 0, below it in 0x8016164A with arrow sprite 2, equal in grey with no arrow. */
void statValueDraw(u16 x, u16 y, s32 value, s32 reference) {
    TiFramePos arrowPosition;
    if (reference < value) {
        fontQueueColorState(0x80713F37);
        arrowPosition.x = x + 0x20;
        arrowPosition.y = y;
        fontDrawRotatedSpriteU160(&arrowPosition, 0, 0xD0, 0x110);
    } else if (value < reference) {
        fontQueueColorState(0x8016164A);
        arrowPosition.x = x + 0x20;
        arrowPosition.y = y;
        fontDrawRotatedSpriteU160(&arrowPosition, 2, 0xD0, 0x110);
    } else {
        fontQueueColorState(0x80626262);
    }
    xglFontDrawDigits(x, y, value, 0x10);
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021DA38);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021DF40);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021E390);


/* Highlight bar of the font state's colour over the box at (x, y): two half-width rectangles side by side,
   the left blended with flags 0x1010, the right with 0x101, the second colour being the mask without alpha. */
void highlightBarDraw(u16 x, u16 y, u16 width, u16 height) {
    FontRect rect;
    u32 mask;
    u32 rgb;
    u32 halfWidth;
    mask = xglFontGetStateMask();
    halfWidth = width >> 1;
    rgb = mask & COLOUR_RGB_MASK;
    rect.left = x;
    rect.top = y;
    rect.right = x + halfWidth;
    rect.bottom = height + y;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x1010);
    rect.left = rect.right;
    rect.right += halfWidth;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x101);
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021EA68);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021EBD0);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021ED38);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021EE90);

/* Draws row index of the slot list at cell (x, y): a framed box, on the first row the "slot" caption bar, five
 * separator lines, then the name and the description of pool entry itemNumber (nothing when it is 0). */
void poolEntryRowDraw(s32 x, s32 y, s32 index, u8 itemNumber) {
    FontRect rect;
    s32 row;
    s32 height;
    s32 cellY;
    s32 i;

    cellY = y + index * 0x77;
    height = (index != 0) ? 0x64 : 0x77;
    rect.left = CELL_GS_X(x);
    if (index >= 2) {
        rect.top = CELL_GS_Y(cellY - 0x13);
    } else {
        rect.top = CELL_GS_Y(cellY);
    }
    rect.right = CELL_GS_X(x + 0xE0);
    rect.bottom = rect.top + height * 16;
    fontQueueColorState(0x7A272120);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    if (index == 0) {
        fontQueueColorState(0x80554643);
        fontQueueSprite((rect.left + 0x40) & 0xFFFF, (rect.top + 0x40) & 0xFFFF, (rect.right - 0x40) & 0xFFFF,
                        (rect.top + 0x160) & 0xFFFF);
        fontQueueColorState(0x80562E2D);
        xglFontDrawStringScaled(rect.left + 0x90, rect.top + 0x70, messageTextGet(0xF7), 0xD);
        rect.top += 0x130;
    }
    row = (rect.top - 0x71F8) >> 4;
    rect.top += 0x50;
    fontQueueColorState(0x7A423732);
    for (i = 4; i >= 0; i--) {
        fontQueueLine((rect.left + 0x20) & 0xFFFF, rect.top, (rect.right - 0x20) & 0xFFFF, rect.top);
        rect.top += 0x160;
    }
    if (itemNumber != 0) {
        xglFontPrintTitle();
        xglFontPrintEscapeByte(0x10);
        xglFontPrintExtendedColor(0, 0, 0);
        xglFontSetColor(0x80, 0x46, 0x28);
        xglFontPrintIndexed(x + 8, row + 5, func_00A84C68(itemNumber, 0));
        fontQueueColorState(0x80626262);
        xglFontPrintTitledText(x + 8, row + 0x1C, func_00A84C68(itemNumber, 1), 0xE0);
    }
}

/* Draws the slot list of a target (kind 3) or motion (kind 7) entry: one row per pool entry number, up to four,
 * stopping at the first empty one; an empty row when the entry is missing. */
void poolEntryListDraw(s32 x, s32 y, s32 kind, s32 entryNumber) {
    EquipRecord *record;
    s32 i;

    record = 0;
    if (kind == 3) {
        record = battleTargetEntryGet(entryNumber);
    }
    if (kind == 7) {
        record = battleMotionEntryGet(entryNumber);
    }
    if (record != 0) {
        for (i = 0; i < 4 && (i == 0 || record->items[i] != 0); i++) {
            poolEntryRowDraw(x, y, i, record->items[i]);
        }
    } else {
        poolEntryRowDraw(x, y, 0, 0);
    }
}

/* Colour of a cell in a row: with useRowColour the row's own colour, otherwise 0x7D6A5A for kind 7 and else the
   row's colour for the cell's index within its group of four. */
u32 cellColourGet(s32 cellIndex, s32 kind, s32 useRowColour, s32 row) {
    u32 colour;
    if (useRowColour != 0) {
        colour = gCellColourRows[row].rowColour;
    } else {
        colour = 0x7D6A5A;
        if (kind != 7) {
            colour = gCellColourRows[row].cellColours[cellIndex & 3];
        }
    }
    return colour;
}

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021F3D0);

INCLUDE_ASM("asm/main/nonmatchings/tu169", func_0021F6E0);
