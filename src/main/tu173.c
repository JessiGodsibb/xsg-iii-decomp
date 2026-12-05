#include "common.h"
#include "main/tu173.h"
#include "main/tu162.h"

typedef signed char s8;
typedef int s32;

typedef struct TiFrameBox {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
} TiFrameBox;

s32 sheetFramePosition(TiFramePos *position, TiFrameSheet *sheet, s32 animationTick) {
    s32 frame;
    s32 columns;

    frame = animationTick - sheet->frameBase;
    if ((frame < 0) || (columns = sheet->columns, ((frame < (columns * sheet->rows)) == 0))) {
        return 0;
    }
    if (position != 0) {
        position->x = (sheet->originX + ((frame % columns) * (sheet->cellWidthA + sheet->cellWidthB + sheet->cellWidthC)) + 0x20);
        position->y = (sheet->originY + ((frame / sheet->columns) * 0x160) + 0xF0);
    }
    return 1;
}

void fontQueueRectTwoColors(FontRect *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);

/* The colour bytes of a 0xAABBGGRR mask, without its alpha byte. */
#define COLOUR_RGB_BITS 0xFFFFFF

/* Highlights one cell: two half-width rectangles side by side, 0x170 high, each blended between
   mask and its colour without alpha (flags 0x1010, then 0x101). */
void sheetFrameDrawHighlight(TiFrameSheet *sheet, s32 index, s32 mask)
{
  FontRect rect;
  u32 halfWidth;
  u32 rgb;

  /* sheetFramePosition writes x/y straight into the rectangle's left/top halfwords (same layout).
     The plain form, a local TiFramePos copied into rect.left/top, adds a stack slot and two stores
     (frame 0x30 -> 0x40) and misses. */
  if (sheetFramePosition((TiFramePos *) &rect, sheet, index) != 0)
  {
    rgb = mask & COLOUR_RGB_BITS;
    halfWidth = (u16) ((sheet->cellWidthC + (sheet->cellWidthA + sheet->cellWidthB)) - 0x40) >> 1;
    rect.right = rect.left + halfWidth;
    rect.bottom = rect.top + 0x170;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x1010);
    rect.left = rect.right;
    rect.right += halfWidth;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x101);
  }
}

s32 xglFontSetColor();
s32 xglFontPrintEscapeByte();
s32 xglFontPrintExtendedColor();
s32 xglFontPrintTitle();
s32 xglFontPrintIndexed();

void sheetFrameDrawText(TiFrameSheet *sheet, s32 animationTick, u32 color, const char *text)
{
  TiFramePos pos;
  s32 offsetX;
  u32 packedColor;

  packedColor = color;
  if ((text != 0) && (sheetFramePosition(&pos, sheet, animationTick) != 0))
  {
    xglFontPrintTitle();
    xglFontPrintEscapeByte(0xF);
    xglFontPrintExtendedColor(0, 0, 0);
    xglFontSetColor(packedColor & 0xFF, (packedColor >> 8) & 0xFF, (packedColor >> 0x10) & 0xFF);
    offsetX = pos.x - 0x6FF8;
    xglFontPrintIndexed((offsetX >> 4) + 7, (pos.y - 0x71F8) >> 4, text);
  }
}

void fontQueueColorState(int mask);
s32 xglFontDrawDigitsLower();

void sheetFrameDrawValue(TiFrameSheet *sheet, s32 animationTick, s32 mask, s32 displayValue)
{
  TiFramePos pos;
  s32 middleCellWidth;
  int shift;

  if (sheetFramePosition(&pos, sheet, animationTick) != 0)
  {
    fontQueueColorState(mask);
    middleCellWidth = sheet->cellWidthB;
    shift = 1;
    xglFontDrawDigitsLower((((pos.x + ((sheet->valueColumn) * 0x50)) + (sheet->cellWidthA + (middleCellWidth >> shift))) - 0x40) & 0xFFFF, (pos.y + 0x20) & 0xFFFF, displayValue, 0x10);
  }
}

/* Same shape as sheetFrameDrawValue, but reads the second value column (+0x0F)
 * instead of the first (+0x0E), and splits the middle widths differently. The shift count is a
 * variable as in sheetFrameDrawValue (the original shifts with srl). */
void sheetFrameDrawValueB(TiFrameSheet *sheet, s32 animationTick, s32 mask, s32 displayValue)
{
  TiFramePos pos;
  s32 middleCellWidth;
  s32 widthSum;
  int shift;

  if (sheetFramePosition(&pos, sheet, animationTick) != 0)
  {
    fontQueueColorState(mask);
    widthSum = sheet->cellWidthB + sheet->cellWidthA;
    middleCellWidth = sheet->cellWidthC;
    shift = 1;
    xglFontDrawDigitsLower((((pos.x + (sheet->valueColumnB * 0x50)) + widthSum) + (middleCellWidth >> shift) - 0x40)
                               & 0xFFFF,
                           (pos.y + 0x20) & 0xFFFF, displayValue, 0x10);
  }
}

s32 func_0021B740();

void sheetFrameDrawBox(TiFrameSheet *sheet)
{
  TiFrameBox box;
  s8 rows;
  u16 top;
  s32 left;
  s32 yOffset;
  s16 frameBase;

  rows = sheet->rows;
  top = sheet->originY;
  left = sheet->originX + ((sheet->cellWidthA + sheet->cellWidthB + sheet->cellWidthC) * sheet->columns);
  box.right = left + 0x100;
  yOffset = (rows * 0x160) + 0x1F0;
  box.bottom = top + yOffset;
  frameBase = sheet->frameBase;
  box.left = left;
  box.top = top;
  func_0021B740(&box.left, sheet->entryCount, rows, frameBase);
}

void fontQueueLine(u16 startX, u16 startY, u16 endX, u16 endY);
void fontQueueSprite(u16 startX, u16 startY, u16 endX, u16 endY);

/* Draws the label column left of the grid (originX - 0x100 .. originX - 0x50): a blended box,
   one separator line above each row and one below the last, then a sprite over the column. */
void sheetFrameDrawLabelColumn(TiFrameSheet *sheet)
{
  FontRect rect;
  s8 rows;
  u16 originX;
  u16 top;
  u16 left;
  u16 right;
  s32 yOffset;
  s32 row;
  s32 lineY;

  rows = sheet->rows;
  originX = sheet->originX;
  top = sheet->originY;
  left = originX - 0x100;
  right = originX - 0x50;
  rect.top = top;
  rect.right = right;
  yOffset = rows * 0x160 + 0x1F0;
  rect.left = left;
  rect.bottom = top + yOffset;
  fontQueueColorState(0x73221E1D);
  xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
  lineY = sheet->originY + 0xF0;
  fontQueueColorState(0x73423732);
  for (row = 0; row < sheet->rows + 1; row++)
  {
    fontQueueLine(rect.left + 0x20, lineY, rect.right - 0x20, lineY);
    lineY += 0x160;
  }
  fontQueueColorState(0x80000000);
  fontQueueSprite(sheet->originX - 0x50, sheet->originY, sheet->originX, rect.bottom);
}

s32 xglFontQueueHighlightPanel();

void sheetFrameDrawMarker(TiFrameSheet *sheet, s32 animationTick) {
    TiFramePos pos;

    if (sheetFramePosition(&pos, sheet, animationTick) != 0) {
        xglFontQueueHighlightPanel((sheet->originX + 0xFFC0) & 0xFFFF, (pos.y + 0x20) & 0xFFFF, 0, 0x80);
    }
}
