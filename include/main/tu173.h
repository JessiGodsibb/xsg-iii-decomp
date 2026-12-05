/* header_harvest: hand-maintained (owner header of main/tu173; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU173_H
#define INCLUDE_MAIN_TU173_H

/* Types owned by main/tu173 and shared with other TUs. */

#include "shared.h"

/* Screen position a sheet frame is drawn at (sheetFramePosition). */
typedef struct TiFramePos {
    u16 x;                          /* +0x00 */
    u16 y;                          /* +0x02 */
} TiFramePos;

/* Frame sheet header: a grid of frames drawn from a sheet's origin, with per-column cell widths. */
typedef struct TiFrameSheet {
    const char *title;              /* +0x00 */
    /* +0x04: the message drawn in the sheet; the s32 view is the form seVoicePanelDraw (tu187) reads it
       in; without the union it schedules its two halfword copies differently */
    union {
        const char *messageText;
        s32 messageValue;
    };
    const char *textB;              /* +0x08 */
    signed char columns;            /* +0x0C */
    signed char rows;               /* +0x0D */
    u8 valueColumn;                 /* +0x0E: scales the x offset by 0x50 */
    u8 valueColumnB;                /* +0x0F: second value column, scales the x offset by 0x50 */
    u16 originX;                    /* +0x10 */
    u16 originY;                    /* +0x12 */
    u16 cellWidthA;                 /* +0x14 */
    u16 cellWidthB;                 /* +0x16 */
    u16 cellWidthC;                 /* +0x18 */
    s16 entryCount;                 /* +0x1A: passed to the box draw */
    s16 frameBase;                  /* +0x1C: subtracted from the tick */
} TiFrameSheet;

/* Writes the position of frame animationTick - frameBase to position (when non-null); returns 0 when that frame is
   outside the grid. */
s32 sheetFramePosition(TiFramePos *position, TiFrameSheet *sheet, s32 animationTick);
/* The colour bytes of a 0xAABBGGRR mask, without its alpha byte. */
#define COLOUR_RGB_MASK 0xFFFFFF

void sheetFrameDrawHighlight(TiFrameSheet *sheet, s32 index, s32 mask);
void sheetFrameDrawText(TiFrameSheet *sheet, s32 animationTick, u32 color, const char *text);
void sheetFrameDrawValue(TiFrameSheet *sheet, s32 animationTick, s32 mask, s32 displayValue);
void sheetFrameDrawValueB(TiFrameSheet *sheet, s32 animationTick, s32 mask, s32 displayValue);
void sheetFrameDrawBox(TiFrameSheet *sheet);
void sheetFrameDrawLabelColumn(TiFrameSheet *sheet);
void sheetFrameDrawMarker(TiFrameSheet *sheet, s32 animationTick);

#endif /* INCLUDE_MAIN_TU173_H */
