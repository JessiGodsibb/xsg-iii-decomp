/* header_harvest: hand-maintained (owner header of main/tu188; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU188_H
#define INCLUDE_MAIN_TU188_H

/* Functions of main/tu188 used by other TUs. */

#include "shared.h"

void xglFontQueueTextureBind(u8 *fontBuffer);

/* Draws one character at GS position (x, y): a digit as a scaled digit, any other glyph as a textured sprite.
   Returns the advance in pixels. */
s32 xglFontDrawCharScaled(u16 x, u16 y, s8 character, s32 scale);
/* Draws text from GS position (x, y) at the given scale and returns its width in pixels. */
s32 xglFontDrawStringScaled(u16 x, u16 y, s8 *text, s32 scale);
/* Draws text right-aligned at baseX (it starts 16 times its width to the left) and returns its width in pixels. */
s32 xglFontDrawRightAligned16(s32 baseX, s32 baseY, s8 *text, s32 scale);
/* Draws text right-aligned at baseX with half a glyph cell of shift (it starts 8 times its width to the left)
   and returns its width in pixels. */
s32 xglFontDrawRightAlignedHalfCell(s32 baseX, s32 baseY, s8 *text, s32 scale);
/* Draws the digits of number leftwards from GS position (x, y), least significant first; returns the total
   advance in pixels. */
s32 xglFontDrawDigits(u16 x, u16 y, u32 number, s32 scale);
/* Like xglFontDrawDigits, but always draws at least two digit positions (a leading zero is drawn). */
s32 xglFontDrawDigitsMinTwo(u16 x, u16 y, u32 number, s32 scale);

#endif /* INCLUDE_MAIN_TU188_H */
