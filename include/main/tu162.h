/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_TU162_H
#define INCLUDE_MAIN_TU162_H

#include "shared.h"

/* Screen rectangle in GS coordinates: left/top corner and right/bottom corner. */
typedef struct FontRect {
    u16 left;
    u16 top;
    u16 right;
    u16 bottom;
} FontRect;

/* Screen position in GS coordinates. */
typedef struct ScreenPoint {
    u16 x;
    u16 y;
} ScreenPoint;

/* GS coordinate of a screen cell: 16 sub-pixel units per cell, origin offset 0x6FF8 / 0x71F8. The snapped variants
   clear the low 3 bits (the 8-unit grid xglFontDrawStringScaled and xglFontDrawDigits position text on). */
#define GS_PIXEL_MASK 0xFFF8
#define CELL_GS_X(cellX) (((cellX) << 4) + 0x6FF8)
#define CELL_GS_Y(cellY) (((cellY) << 4) + 0x71F8)
#define CELL_GS_X_SNAPPED(cellX) (CELL_GS_X(cellX) & GS_PIXEL_MASK)
#define CELL_GS_Y_SNAPPED(cellY) (CELL_GS_Y(cellY) & GS_PIXEL_MASK)

/* Draws the tinted box of rect, then either its inner rect (blendMode set) or a sprite fill of the same rect.
   inset packs the x inset (high bits) and the y inset (low nibble). */
void xglFontDrawBoxBlend(FontRect *rect, int inset, u32 colour, u32 blendMode);

/* Draws rect as a framed rectangle at overlay level `level` with the default overlay colour. */
void xglFontDrawDefault(FontRect *rect, s32 level);

/* Same queue as fontQueueSpriteReset with another TEST record (ZTST 1, ALPHA 2 blend), an RGBAQ of 0 and one sprite. */
void fontQueueSpriteBlack(void);

void xglFontSetAlphaScale(s32 alphaScale);

void fontQueueColorState(int mask);
void fontQueueDepthTest(int depthTest);

/* Queues a SCISSOR record for the given GS pixel bounds. */
void fontQueueScissor(int scissorLeft, int scissorTop, int scissorRight, int scissorBottom);
/* Queues the scissor of the whole screen. */
void fontQueueFullScissor(void);

/* Queue one line or one sprite between two GS points in the current font colour. */
void fontQueueLine(u16 startX, u16 startY, u16 endX, u16 endY);
void fontQueueSprite(u16 startX, u16 startY, u16 endX, u16 endY);

/* Queues rect as a sprite shaded with two colours: one bit per corner of colourNibbles picks secondColour. */
void fontQueueRectTwoColors(FontRect *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);

/* Draws a framed rect: the two-colour bevel frame, then the inner rect filled with colour (blend set) or as a sprite. */
void fontDrawFramedRect(FontRect *rect, int inset, u32 colour, u32 blend);

#endif /* INCLUDE_MAIN_TU162_H */
