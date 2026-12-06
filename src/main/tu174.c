#include "common.h"
#include "main/tu156.h"
#include "main/tu161.h"
#include "main/tu162.h"
#include "main/tu174.h"
#include "main/tu188.h"

extern u8 gPendingGlyphActive;
extern u8 gPendingGlyphKind;
extern u8 gPendingGlyphFade;
extern u16 gPendingGlyphX;
extern u16 gPendingGlyphY;
extern const char *gSheetIndex;
extern s16 gSheetDrawLimit;
extern s8 gSheetOffset;
extern s8 gSheetTargetOffset;
extern s32 gSheetPanOffset;
extern s32 gSheetWidth;
extern s32 gSheetNeedsScroll;
extern s8 gVsyncsPerFrame;
/* The font escape printed at the origin before the sheet text. */
extern const char gSheetTextPrefix[];

/* Draws the help window at cell (x, y): with withBackground a dark band across the screen and a strip faded at both
   ends, then text and the corner glyph. reveal (clamped to 0..0x300) animates it: up to 0x100 the glyph slides in
   from the right and fades in, above 0x100 the text is uncovered left to right. Last the pending glyph row, which
   it consumes. */
void sheetDrawWindow(s32 x, s32 y, const char *text, s32 reveal, s32 withBackground) {
    u32 colours[2];
    FontRect rect;
    GlyphRect glyph;
    s32 fade;
    s32 glyphOffset;

    xglFontResetState();
    if (reveal > 0x300) {
        reveal = 0x300;
    } else if (reveal < 0) {
        reveal = 0;
    }
    if (reveal < 0x200) {
        fade = 0x80 - (reveal >> 2);
    } else {
        fade = 0;
    }
    /* reveal becomes the clip width; a separate local for it allocates other registers. */
    if (reveal > 0x100) {
        reveal -= 0x100;
    } else {
        reveal = 0;
    }
    if (withBackground != 0) {
        fontQueueColorState(0x80141414);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y_SNAPPED(y), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        colours[0] = 0x80AC5B5A;
        colours[1] = 0xAC5B5A;
        rect.left = CELL_GS_X(0x3B);
        /* The sum is shifted: CELL_GS_Y(y) + (n << 4) here and in the glyph shares one y << 4 with the sprite. */
        rect.top = CELL_GS_Y(y + 2);
        rect.right = CELL_GS_X(0x1C4);
        rect.bottom = CELL_GS_Y(y + 4);
        fontQueueRectFourColors(&rect, colours, 0);
        rect.left = CELL_GS_X(0xC);
        rect.right = CELL_GS_X(0x3B);
        fontQueueRectFourColors(&rect, colours, 0x1010);
        rect.left = CELL_GS_X(0x1C4);
        rect.right = CELL_GS_X(0x1F3);
        fontQueueRectFourColors(&rect, colours, 0x101);
    }
    xglFontPrintTitle();
    xglFontPrintEscapeByte(0xF);
    xglFontPrintIndexed(0, 0, gSheetTextPrefix);
    xglFontSetColor(0x70, 0x70, 0x70);
    if (text != 0) {
        xglFontPrintIndexed(x, y + 6, xglFontCopyWithSpaceBreaks(text));
    }
    glyphOffset = 0;
    if (fade >= 0x40) {
        if (fade < 0x80) {
            glyphOffset = (fade - 0x40) << 1; /* "* 2" is folded to fade * 2 - 0x80 and misses */
        } else {
            glyphOffset = 0x80;
        }
    }
    fontQueueColorState(((unsigned long long) (0x80 - glyphOffset) << 24) | 0x808080);
    glyph.screenX = CELL_GS_X(x + glyphOffset) - (0xF << 4);
    glyph.clutOffset = 0x33C;
    glyph.texU = 0xF20;
    glyph.texV = 0x570;
    glyph.screenY = CELL_GS_Y(y + 0xA);
    glyph.width = 0xE0;
    glyph.height = 0xD0;
    xglFontQueueGlyphRect(&glyph);
    fontQueueScissor(0, 0, reveal + 0x18, 0x1BF);
    xglFontResetState();
    if (gPendingGlyphActive != 0) {
        fontQueueColorState(((unsigned long long) gPendingGlyphFade << 24) | 0x808080);
        xglFontQueueFlaggedRow(CELL_GS_X_SNAPPED(gPendingGlyphX), CELL_GS_Y_SNAPPED(gPendingGlyphY),
                               1 << gPendingGlyphKind);
        gPendingGlyphActive = 0;
    }
    fontQueueFullScissor();
}

void sheetStateReset(void) {
    gSheetIndex = 0;
    gSheetDrawLimit = 0;
    gSheetOffset = 0;
    gSheetTargetOffset = 0;
    gSheetPanOffset = 0;
    gSheetWidth = 0;
    gSheetNeedsScroll = 0;
    gPendingGlyphX = 0;
    gPendingGlyphY = 0;
    gPendingGlyphKind = 0;
    gPendingGlyphFade = 0;
    gPendingGlyphActive = 0;
}

void sheetSetIndex(const char *newSheetIndex) {
    if (gSheetIndex != newSheetIndex) {
        gSheetIndex = newSheetIndex;
        if (gSheetDrawLimit >= 0x320) {
            gSheetDrawLimit = 0x320;
        }
        if (newSheetIndex != 0) {
            /* The button escapes of the sheet text are expanded in place. */
            xglFontExpandButtonEscapes((char *) newSheetIndex);
            gSheetTargetOffset = xglFontCountLines(newSheetIndex) * 0x14;
            gSheetWidth = xglFontGetMultilineWidth(newSheetIndex);
        } else {
            gPendingGlyphActive = 0;
            gSheetWidth = 0;
            gSheetTargetOffset = -0x18;
        }
        gSheetPanOffset = 0;
        if (gSheetWidth >= 0x1E1) {
            gSheetNeedsScroll = 1;
            return;
        }
        gSheetNeedsScroll = 0;
    }
}

/* Per-frame tick of the help window: grows gSheetDrawLimit by gVsyncsPerFrame (x16 up to 0x100, or up to 0x320 while
 * a sheet is set), pans a scrolling sheet and wraps it at gSheetWidth + 0x20, and eases gSheetOffset toward
 * gSheetTargetOffset by 4. */
void sheetUpdate(void) {
    if (gSheetIndex != 0 && gSheetDrawLimit < 0x320) {
        gSheetDrawLimit += gVsyncsPerFrame << 4;
    } else if (gSheetDrawLimit < 0x100) {
        gSheetDrawLimit += gVsyncsPerFrame << 4;
        if (gSheetDrawLimit > 0x100) {
            gSheetDrawLimit = 0x100;
        }
    } else if (gSheetNeedsScroll != 0) {
        if (gSheetDrawLimit >= 0x349) {
            gSheetPanOffset += gVsyncsPerFrame;
            if (gSheetWidth + 0x20 < gSheetPanOffset) {
                gSheetPanOffset = gSheetPanOffset - gSheetWidth - 0x20;
            }
        } else {
            gSheetDrawLimit += gVsyncsPerFrame;
        }
    }
    if (gSheetTargetOffset > gSheetOffset) {
        gSheetOffset += 4;
    }
    if (gSheetTargetOffset < gSheetOffset) {
        gSheetOffset -= 4;
    }
}

void sheetDrawFrame(s32 position) {
    if (gSheetNeedsScroll != 0) {
        sheetDrawWindow(0x18 - gSheetPanOffset, position - gSheetOffset, gSheetIndex, gSheetDrawLimit, 1);
        sheetDrawWindow((gSheetWidth - gSheetPanOffset) + 0x38, position - gSheetOffset, gSheetIndex, gSheetDrawLimit,
                        0);
        return;
    }
    sheetDrawWindow(0x18, position - gSheetOffset, gSheetIndex, gSheetDrawLimit, 1);
}

const char *sheetGetIndex(void) {
    return gSheetIndex;
}

void sheetLatchTarget(void) {
    gSheetOffset = gSheetTargetOffset;
}
